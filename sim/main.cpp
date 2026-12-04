// Simulador de PC de TamaPoke: ejecuta el sketch real (las pestañas .ino unidas por gen_sketch.py)
// con un Arduino_Canvas verdadero, una ventana SDL2 y el raton como tactil.
//
//   tamapoke_sim [--scale N] [--sd DIR] [--save FILE] [--reset] [--shots DIR]
//                [--headless (--cmd "A;B;C" | --script FILE | --stdin)] [--seed N]
//
// La consola serie es stdin/stdout con los mismos comandos de console.ino, mas unos del simulador
// (README.md): WAIT, CLICK, DRAG, HOLD, SHOT [nombre], ADVANCE, QUIT...
#include <Arduino.h>
#include <Preferences.h>
#include <Arduino_GFX_Library.h>
#include <TouchDrvCSTXXX.hpp>
#include <atomic>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include "pin_config.h"
#include "png.h"
#include "sim.h"
#include "window.h"

// del sketch
extern Arduino_Canvas *gfx;
void setup();
void loop();
void render();
void simDemo();  // demo.cpp
// de platform.cpp
extern bool simRealtime;
extern std::string simSdRoot;
extern std::string simSdWrite;
void simTouchInterrupt();
uint32_t simTicks();  // window.cpp

namespace stdfs = std::filesystem;

// ---------------------------------------------------------------- estado
static bool sHeadless = false;
static std::string sShotDir = "shots";
static std::string sSavePath;
static int sShotN = 0;
static bool sQuit = false;
static bool sPwrPress = false;
static std::atomic<int> sFrames{0};
static bool sRec = false;  // FRAMES: cada flush() va a un PNG
static std::string sRecName;
static int sRecN = 0;
static uint32_t sLastNvsRev = 0;
static uint32_t sLastNvsSave = 0;

// ---------------------------------------------------------------- Serial
static std::mutex sInMx;
static std::deque<std::string> sInLines;  // lo que lee el juego (handleSerial)
static std::deque<std::string> sRawLines;  // lo que llega de stdin, aun sin traducir (hilo principal)

static void serialSink(const char *s, size_t n) {
  fwrite(s, 1, n, stdout);
  fflush(stdout);
}
size_t MockSerial::write(const uint8_t *b, size_t n) { serialSink((const char *)b, n); return n; }
size_t MockSerial::write(uint8_t c) { serialSink((const char *)&c, 1); return 1; }
void MockSerial::flush() {}
int MockSerial::available() {
  std::lock_guard<std::mutex> g(sInMx);
  return sInLines.empty() ? 0 : (int)sInLines.front().size() + 1;
}
int MockSerial::read() { return -1; }
String MockSerial::readStringUntil(char) {
  std::lock_guard<std::mutex> g(sInMx);
  if (sInLines.empty()) return String();
  String s(sInLines.front().c_str());
  sInLines.pop_front();
  return s;
}
bool simTakePwrPress() { bool p = sPwrPress; sPwrPress = false; return p; }

// ---------------------------------------------------------------- captura
static std::string shotPath(const std::string &name) {
  std::error_code ec;
  stdfs::create_directories(sShotDir, ec);
  char b[64];
  std::string n = name;
  if (n.empty()) { snprintf(b, sizeof b, "shot-%03d", ++sShotN); n = b; }
  return (stdfs::path(sShotDir) / (n + ".png")).string();
}
static void doShot(const std::string &name) {
  render();  // un frame fresco, como el SHOT de la placa
  std::string p = shotPath(name);
  if (pngWriteRgb565(p.c_str(), gfx->getFramebuffer(), LCD_WIDTH, LCD_HEIGHT)) printf("SHOT %d %d %s\n", LCD_WIDTH, LCD_HEIGHT, p.c_str());
  else printf("SHOT fallo: no se pudo escribir %s\n", p.c_str());
  fflush(stdout);
}

// ---------------------------------------------------------------- eventos con hora
enum EvKind { EV_DEMO, EV_REC, EV_SERIAL, EV_DOWN, EV_MOVE, EV_UP, EV_SHOT, EV_SKIP, EV_SKIPTO, EV_QUIT, EV_NOP };
struct Ev {
  uint32_t at;
  EvKind k;
  int x = 0, y = 0;
  std::string s;
  int64_t n = 0;
};
static std::deque<Ev> sEv;
static uint32_t sTail = 0;  // cuando acaba lo ya encolado

static void push(EvKind k, uint32_t at, int x = 0, int y = 0, const std::string &s = "", int64_t n = 0) {
  Ev e{at, k, x, y, s, n};
  sEv.push_back(e);
  if (at > sTail) sTail = at;
}

static void ptr(bool down, int x, int y) {
  simPointer.x = (int16_t)x;
  simPointer.y = (int16_t)y;
  if (down && !simPointer.down) { simPointer.down = true; simTouchInterrupt(); }
  else simPointer.down = down;
}

static void runEvent(const Ev &e) {
  switch (e.k) {
    case EV_SERIAL: { std::lock_guard<std::mutex> g(sInMx); sInLines.push_back(e.s); break; }
    case EV_DOWN: ptr(true, e.x, e.y); break;
    case EV_MOVE: ptr(true, e.x, e.y); break;
    case EV_UP: ptr(false, e.x, e.y); break;
    case EV_SHOT: doShot(e.s); break;
    case EV_SKIP: simClockSkip(e.n); printf("reloj +%lld s\n", (long long)e.n); fflush(stdout); break;
    case EV_SKIPTO: simClockSkipTo((int)e.n); printf("reloj: proxima %02d:%02d\n", (int)(e.n / 3600), (int)(e.n % 3600 / 60)); fflush(stdout); break;
    case EV_QUIT: sQuit = true; break;
    case EV_DEMO: simDemo(); break;
    case EV_REC: sRec = e.n != 0; sRecName = e.s; sRecN = 0; break;
    case EV_NOP: break;
  }
}

// segundos de "90", "30s", "15m", "2h", "1d"
static bool parseSpan(const std::string &t, int64_t &secs) {
  if (t.empty()) return false;
  char *end = nullptr;
  double v = strtod(t.c_str(), &end);
  if (end == t.c_str()) return false;
  std::string u = end;
  double m = 1;
  if (u == "" || u == "s") m = 1;
  else if (u == "m") m = 60;
  else if (u == "h") m = 3600;
  else if (u == "d") m = 86400;
  else return false;
  secs = (int64_t)(v * m);
  return true;
}

// una linea de consola: la del simulador se traduce a eventos; el resto va tal cual al juego
static void enqueueCommand(const std::string &raw) {
  std::string line = raw;
  while (!line.empty() && (line.back() == '\r' || line.back() == '\n' || line.back() == ' ')) line.pop_back();
  size_t a = line.find_first_not_of(' ');
  if (a == std::string::npos) return;
  line = line.substr(a);
  if (line[0] == '#') return;
  uint32_t now = millis();
  if (sTail < now) sTail = now;
  std::istringstream is(line);
  std::string cmd;
  is >> cmd;
  if (cmd == "WAIT") {
    long ms = 0; is >> ms;
    push(EV_NOP, sTail + (uint32_t)(ms < 0 ? 0 : ms));
  } else if (cmd == "CLICK") {
    int x = 0, y = 0, ms = 100; is >> x >> y >> ms;
    if (ms < 60) ms = 60;
    push(EV_DOWN, sTail, x, y);
    push(EV_UP, sTail + ms, x, y);
    push(EV_NOP, sTail + 120);
  } else if (cmd == "HOLD") {
    int x = 0, y = 0, ms = 1000; is >> x >> y >> ms;
    push(EV_DOWN, sTail, x, y);
    uint32_t t0 = sTail;
    for (int t = 100; t < ms; t += 100) push(EV_MOVE, t0 + t, x, y);  // sigue "apoyado": el juego lo vigila por INT
    push(EV_UP, t0 + ms, x, y);
    push(EV_NOP, sTail + 120);
  } else if (cmd == "DRAG") {
    int x1 = 0, y1 = 0, x2 = 0, y2 = 0, ms = 300; is >> x1 >> y1 >> x2 >> y2 >> ms;
    if (ms < 40) ms = 40;
    uint32_t t0 = sTail;
    push(EV_DOWN, t0, x1, y1);
    int steps = ms / 20;
    for (int i = 1; i <= steps; i++) push(EV_MOVE, t0 + (uint32_t)(i * 20), x1 + (x2 - x1) * i / steps, y1 + (y2 - y1) * i / steps);
    push(EV_UP, t0 + (uint32_t)ms + 20, x2, y2);
    push(EV_NOP, sTail + 150);
  } else if (cmd == "SHOT") {
    std::string name; is >> name;
    push(EV_SHOT, sTail, 0, 0, name);
  } else if (cmd == "ADVANCE" || cmd == "SIMSKIP") {
    std::string t; is >> t;
    int64_t s = 0;
    if (!parseSpan(t, s)) { printf("uso: ADVANCE <n>[s|m|h|d]   (adelanta el RTC; p. ej. ADVANCE 2h)\n"); fflush(stdout); return; }
    push(EV_SKIP, sTail, 0, 0, "", s);
    push(EV_NOP, sTail + 100);
  } else if (cmd == "ADVANCETO") {  // ADVANCETO HH:MM: adelanta el RTC hasta la proxima vez que sean esas HH:MM
    int hh = -1, mm = 0;
    std::string t;
    is >> t;
    if (sscanf(t.c_str(), "%d:%d", &hh, &mm) < 1 || hh < 0 || hh > 23 || mm < 0 || mm > 59) { printf("uso: ADVANCETO HH:MM\n"); fflush(stdout); return; }
    push(EV_SKIPTO, sTail, 0, 0, "", hh * 3600 + mm * 60);
    push(EV_NOP, sTail + 100);
  } else if (cmd == "DEMO") {
    push(EV_DEMO, sTail);
    push(EV_NOP, sTail + 200);
  } else if (cmd == "FRAMES") {  // FRAMES nombre: guarda cada fotograma que dibuje el juego (p. ej. un replay); FRAMES off
    std::string n; is >> n;
    push(EV_REC, sTail, 0, 0, n, (n == "off" || n.empty()) ? 0 : 1);
  } else if (cmd == "QUIT" || cmd == "EXIT") {
    push(EV_QUIT, sTail);
  } else if (cmd == "SIMHELP") {
    puts("simulador: WAIT ms | CLICK x y [ms] | HOLD x y ms | DRAG x1 y1 x2 y2 [ms] | SHOT [nombre] | FRAMES nombre|off | DEMO | ADVANCE n[s|m|h|d] | ADVANCETO HH:MM | QUIT");
    puts("ademas, todos los de console.ino (WAKE, TAP, SWIPE, STATS, IDLE, IDLESIM h, TEAM, GYMBATTLE r k...)");
    fflush(stdout);
  } else {
    push(EV_SERIAL, sTail, 0, 0, line);
    push(EV_NOP, sTail + 60);
  }
}

static void enqueueMany(const std::string &text) {  // varias ordenes separadas por ';' o saltos de linea
  std::string cur;
  for (char c : text) {
    if (c == ';' || c == '\n') { enqueueCommand(cur); cur.clear(); }
    else cur += c;
  }
  enqueueCommand(cur);
}

// ---------------------------------------------------------------- ventana
void simPresent(const uint16_t *fb, int w, int h) {
  sFrames++;
  if (sRec && sRecN < 400) {
    char b[16];
    snprintf(b, sizeof b, "-%03d", sRecN++);
    pngWriteRgb565(shotPath(sRecName + b).c_str(), fb, w, h);
  }
  if (!sHeadless) winPresent(fb, w, h);
}

static std::thread sStdin;
static void startStdin() {
  sStdin = std::thread([] {
    std::string l;
    while (std::getline(std::cin, l)) {
      std::lock_guard<std::mutex> g(sInMx);
      sRawLines.push_back(l);  // la traduce enqueueCommand en el hilo principal
    }
  });
  sStdin.detach();
}
static void drainStdin() {
  std::deque<std::string> mine;
  {
    std::lock_guard<std::mutex> g(sInMx);
    mine.swap(sRawLines);
  }
  for (auto &l : mine) enqueueMany(l);
}

static void autosave(bool force) {
  if (sSavePath.empty()) return;
  uint32_t rev = mockNvsRevision();
  if (rev == sLastNvsRev) return;
  if (!force && millis() - sLastNvsSave < 1000) return;
  mockNvsSave(sSavePath.c_str());
  sLastNvsRev = rev;
  sLastNvsSave = millis();
}

static void usage() {
  puts("uso: tamapoke_sim [--scale N] [--sd DIR] [--save FILE] [--reset] [--shots DIR] [--seed N]\n"
       "                  [--headless (--cmd \"A;B\" | --script FILE | --stdin)]\n"
       "ver sim/README.md");
}

int main(int argc, char **argv) {
  std::string cmds, scriptFile;
  bool useStdin = false, reset = false, sdWriteSet = false;
  int scale = 1;
  long seed = 1;
#ifdef SIM_SD_DEFAULT
  simSdRoot = SIM_SD_DEFAULT;
#endif
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : ""; };
    if (a == "--headless") sHeadless = true;
    else if (a == "--cmd") cmds += next() + ";";
    else if (a == "--script") scriptFile = next();
    else if (a == "--stdin") useStdin = true;
    else if (a == "--scale") scale = atoi(next().c_str());
    else if (a == "--sd") simSdRoot = next();
    else if (a == "--sdwrite") simSdWrite = next(), sdWriteSet = true;
    else if (a == "--save") sSavePath = next();
    else if (a == "--reset") reset = true;
    else if (a == "--shots") sShotDir = next();
    else if (a == "--seed") seed = atol(next().c_str());
    else { usage(); return a == "--help" || a == "-h" ? 0 : 2; }
  }
  if (!sHeadless && sSavePath.empty()) sSavePath = "tamapoke_save.bin";  // con ventana el save persiste
  if (sHeadless && !cmds.size() && scriptFile.empty() && !useStdin) { puts("--headless pide --cmd, --script o --stdin"); return 2; }

  if (!sdWriteSet) simSdWrite = sHeadless ? "sim-sd-headless" : "sim-sd";
  if (sHeadless || reset) { std::error_code ec; stdfs::remove_all(simSdWrite, ec); }  // headless: siempre limpio y reproducible
  mockSerialSilence(false);
  mockSerialSink = serialSink;
  simRealtime = !sHeadless;
  randomSeed((unsigned long)seed);
  mockSetMillis(1000);

  if (!sSavePath.empty()) {
    if (reset) { std::error_code ec; stdfs::remove(sSavePath, ec); printf("save borrado: %s\n", sSavePath.c_str()); }
    else if (mockNvsLoad(sSavePath.c_str())) printf("save cargado: %s\n", sSavePath.c_str());
    sLastNvsRev = mockNvsRevision();
  }
  printf("tarjeta SD: %s (lo escrito: %s)\n", simSdRoot.c_str(), simSdWrite.c_str());
  if (!sHeadless && !winOpen(scale, "TamaPoke sim")) { fprintf(stderr, "no se pudo abrir la ventana SDL\n"); return 1; }

  setup();

  if (!scriptFile.empty()) {
    std::ifstream f(scriptFile);
    if (!f) { fprintf(stderr, "no se puede leer %s\n", scriptFile.c_str()); return 1; }
    std::string l;
    while (std::getline(f, l)) enqueueCommand(l);
  }
  if (!cmds.empty()) enqueueMany(cmds);
  if (useStdin || !sHeadless) startStdin();

  WinInput in;
  uint32_t base = 1000;
  uint32_t t0 = 0;
  bool prevDown = false;
  int idleLoops = 0;
  while (!sQuit) {
    if (sHeadless) {
      mockAdvanceMillis(10);
      if (useStdin) drainStdin();
    } else {
      winPoll(in);
      if (in.quit) break;
      if (!t0) t0 = 1;
      static uint32_t sdl0 = 0;
      uint32_t tk = simTicks();
      if (!sdl0) sdl0 = tk;
      uint32_t want = base + (tk - sdl0);
      if (want > millis()) mockSetMillis(want);
      drainStdin();
      if (in.pwrPressed) sPwrPress = true;
      if (in.shotPressed) enqueueCommand("SHOT");
      // el raton es el dedo
      if (in.mouseDown != prevDown) { ptr(in.mouseDown, in.mx, in.my); prevDown = in.mouseDown; }
      else if (in.mouseDown) ptr(true, in.mx, in.my);
    }
    while (!sEv.empty() && sEv.front().at <= millis()) {
      Ev e = sEv.front();
      sEv.pop_front();
      runEvent(e);
    }
    loop();
    autosave(false);
    if (sHeadless && sEv.empty() && !useStdin) {
      if (++idleLoops > 20) break;  // deja que el juego procese lo ultimo
    } else idleLoops = 0;
    if (!sHeadless) delay(4);
  }
  autosave(true);
  if (!sHeadless) winClose();
  return 0;
}

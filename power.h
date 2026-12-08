#pragma once
#include <stdint.h>

// Politica de consumo. Todo lo que decide cuanto trabaja la placa vive aqui como
// funciones puras (sin hardware), para poder probarlas en el PC (test/test_power.cpp).
//
// Donde se gasta la bateria: la pantalla AMOLED (brillo y contenido), la CPU mientras
// dibuja y vuelca el lienzo por QSPI (~70 ms de cada 100 a 10 fps), el amplificador del
// altavoz si esta encendido sin sonar, y los despertares del bucle principal.

// Escalones de inactividad (ms desde el ultimo toque o evento visible)
#define POWER_CALM_MS 60000UL   // pasado este tiempo, se dibuja algo menos
#define POWER_DIM1_MS 90000UL   // pantalla atenuada
#define POWER_DIM2_MS 300000UL  // pantalla casi apagada

enum DimStage : uint8_t { DIM_AWAKE = 0, DIM_LOW = 1, DIM_OFF = 2 };

// Repouso visual da tela (PET_ONLY): opcoes de tempo e deslocamento anti-retencao
#define REST_OPTS 4
#define REST_DEFAULT 2  // 10 min
#define REST_SHIFT_MS 60000UL

struct PowerCtx {
  uint32_t idleMs;    // ms sin interaccion
  bool screenOff;     // apagada con el boton PWR
  bool sleeping;      // el bicho duerme
  bool usb;           // alimentacion externa
  bool charging;
  int batPct;         // 0-100, -1 si no hay bateria
  uint8_t userDim;    // nivel de brillo elegido en ajustes: 0 = alto (el de siempre), 1 = medio, 2 = bajo
  uint8_t restOpt = REST_DEFAULT;  // indice 0..3 da opcao "Tela" (chave NVS "rest")
  bool restBlocked = false;  // fora da tela inicial nao ha repouso (nao cobre menus, jogos nem lutas)
};

// niveles de brillo de ajustes (portado de socquique#34): el porcentaje se
// aplica a todos los brillos de abajo, incluido el reloj de espera
#define BRIGHT_LEVELS 3
inline uint8_t userBrightPct(uint8_t userDim) { return userDim == 1 ? 60 : userDim >= 2 ? 30 : 100; }

// ms desde `last`, sin desbordar si `last` es posterior a `now` (un toque atendido despues de
// leer el reloj al principio del bucle): se tomaba como 49 dias de inactividad y el panel
// pasaba un instante a brillo 8 en cada toque
inline uint32_t idleSince(uint32_t now, uint32_t last) {
  int32_t d = (int32_t)(now - last);
  return d < 0 && d > -1000 ? 0 : now - last;  // solo un adelanto de unos ms cuenta como "ahora"; 25 dias sin tocar siguen siendo 25 dias
}

inline uint8_t restOptSanitize(uint8_t opt) { return opt < REST_OPTS ? opt : REST_DEFAULT; }

inline uint32_t restTimeoutMs(uint8_t opt) {
  static const uint32_t MS[REST_OPTS] = { 3000UL, 60000UL, 600000UL, 3600000UL };
  return MS[restOptSanitize(opt)];
}

inline uint8_t dimStageFor(uint32_t idleMs) {
  return idleMs > POWER_DIM2_MS ? DIM_OFF : idleMs > POWER_DIM1_MS ? DIM_LOW : DIM_AWAKE;
}

// Quando o dono escolhe repouso de 10 min ou 1 h, nao atenuamos nem apagamos
// a tela antes desse prazo (mantem o comportamento classico para 3 s e 1 min).
inline uint8_t dimStageFor(const PowerCtx &c) {
  uint32_t restMs = restTimeoutMs(c.restOpt);
  uint32_t dim1 = restMs > POWER_DIM1_MS ? restMs : POWER_DIM1_MS;
  uint32_t dim2 = restMs > POWER_DIM1_MS ? (restMs + (POWER_DIM2_MS - POWER_DIM1_MS)) : POWER_DIM2_MS;
  return c.idleMs > dim2 ? DIM_OFF : c.idleMs > dim1 ? DIM_LOW : DIM_AWAKE;
}

// bateria baja: se ahorra mas (solo si de verdad depende de la bateria)
inline bool batteryLow(const PowerCtx &c) { return c.batPct >= 0 && c.batPct < 20 && !c.charging && !c.usb; }
inline bool batteryCritical(const PowerCtx &c) { return c.batPct >= 0 && c.batPct < 10 && !c.charging && !c.usb; }

// reloj de espera: enchufado y sin tocar (90 s ou apos o prazo de repouso),
// la pantalla pasa a un reloj grande en vez de atenuarse hasta casi apagarse
inline bool standbyClock(const PowerCtx &c) {
  return c.usb && !c.screenOff && dimStageFor(c) >= DIM_LOW;
}

inline bool isRestTimeout(uint32_t idleMs, uint8_t opt) {
  return idleMs > restTimeoutMs(opt);
}

inline bool restActive(const PowerCtx &c) {
  return !c.screenOff && !c.restBlocked && isRestTimeout(c.idleMs, c.restOpt);
}

struct RestOffset { int16_t dx, dy; };
inline RestOffset restSpriteOffset(uint32_t nowMs) {
  static const int8_t DX[12] = { 0, 28, -32, 40, -18, 36, -44, 14, -28, 44, -12, -38 };
  static const int8_t DY[12] = { 0, -24, 30, 18, -36, -12, 8, 40, -20, -28, 34, -8 };
  uint32_t slot = (nowMs / REST_SHIFT_MS) % 12;
  return { DX[slot], DY[slot] };
}

// Brilho do repouso visual (PET_ONLY): baixo, respeita bateria critica e userDim
inline uint8_t restBrightness(const PowerCtx &c) {
  if (c.screenOff) return 0;
  uint8_t t = c.sleeping ? 10 : (c.usb ? 25 : 20);
  if (batteryCritical(c) && t > 12) t = 12;
  if (c.userDim) {
    t = (uint8_t)((uint16_t)t * userBrightPct(c.userDim) / 100);
    if (t < 2) t = 2;
  }
  return t;
}

// brillo del panel (0-255): el de siempre, con un tope cuando queda poca bateria
// y escalado por el nivel elegido en ajustes
inline uint8_t brightnessFor(const PowerCtx &c) {
  if (c.screenOff) return 0;
  if (restActive(c)) {  // nunca mais claro do que a tela estaria sem o repouso
    PowerCtx n = c;
    n.restBlocked = true;
    uint8_t r = restBrightness(c), v = brightnessFor(n);
    return r < v ? r : v;
  }
  uint8_t t;
  if (standbyClock(c)) {
    t = c.sleeping ? 12 : 45;  // reloj: legible, y de noche muy suave
  } else {
    uint8_t stage = dimStageFor(c);
    t = c.sleeping ? 25 : (c.usb ? 180 : 145);
    if (stage == DIM_LOW) t = c.sleeping ? 10 : 60;
    else if (stage == DIM_OFF) t = 8;
    if (batteryCritical(c) && t > 60) t = 60;
    else if (batteryLow(c) && t > 100) t = 100;
  }
  if (c.userDim) {  // el nivel elegido escala todo, sin bajar de 2 (0 seria pantalla apagada)
    t = (uint8_t)((uint16_t)t * userBrightPct(c.userDim) / 100);
    if (t < 2) t = 2;
  }
  return t;
}

// ms entre frames; 0 = no se dibuja (pantalla apagada). Cada frame cuesta un render
// completo y el volcado del lienzo por QSPI, y el panel solo cambia si se redibuja.
inline uint32_t frameIntervalMs(const PowerCtx &c) {
  if (c.screenOff) return 0;
  if (restActive(c)) {
    uint32_t ms = dimStageFor(c) == DIM_OFF ? 1000 : 500;
    if (batteryLow(c)) ms *= 2;
    return ms;
  }
  uint32_t ms;
  uint8_t stage = dimStageFor(c.idleMs);
  if (stage == DIM_OFF) ms = 1000;
  else if (c.sleeping && c.idleMs > POWER_CALM_MS) ms = 500;  // dormido y sin tocar: casi nada se mueve
  else if (stage == DIM_LOW) ms = 250;
  else ms = c.idleMs > POWER_CALM_MS ? 150 : 100;
  if (batteryLow(c)) ms *= 2;
  return ms;
}

// el amplificador del altavoz consume en reposo: solo se tiene encendido mientras
// alguien puede estar jugando
inline bool amplifierWanted(const PowerCtx &c) {
  return !c.screenOff && !c.sleeping && dimStageFor(c) == DIM_AWAKE;
}

// pausa del bucle principal en un pase que no dibuja
inline uint32_t idleDelayMs(const PowerCtx &c) { return c.screenOff ? 20 : 1; }

// con la pantalla apagada, o casi apagada (5 min sin tocar), y sin USB se duerme la CPU (light
// sleep) entre frames y sondeos; con USB no: se perderia el puerto serie de la tarjeta SD
inline bool lightSleepAllowed(const PowerCtx &c) {
  return !c.usb && (c.screenOff || dimStageFor(c) == DIM_OFF);
}
#define POWER_SLEEP_MS 200  // duracion de cada sueno; el toque despierta antes

// la red se queda conectada (el movil da puntos y pasos, Stack-chan habla con ella): con USB siempre;
// con bateria mientras la placa este despierta, es decir, justo cuando no puede hacer light sleep.
// En cuanto puede dormir (casi apagada o apagada con PWR) la radio se apaga: nunca las dos cosas
inline bool netStayOnline(const PowerCtx &c) { return !lightSleepAllowed(c); }

// el tactil despierta la CPU y enciende la pantalla, salvo si se apago con el boton PWR (o boca
// abajo): en el bolsillo se encendia sola y gastaba bateria. Entonces solo el boton la enciende
inline bool touchWakes(const PowerCtx &c) { return !c.screenOff; }

// con bateria y 5 min sin tocarla (ya casi apagada) la pantalla se apaga sola, igual que con el
// boton PWR: el bicho se duerme (dormido casi no pierde estado) y solo el boton la vuelve a
// encender. Enchufada no: se queda el reloj de espera. `noUsbMs` = cuanto lleva sin USB seguido:
// un "sin USB" suelto puede ser una lectura fallida del PMU
#define POWER_AUTO_OFF_BAT_MS 30000UL
inline bool autoScreenOff(const PowerCtx &c, uint32_t noUsbMs) {
  return !c.usb && !c.screenOff && noUsbMs >= POWER_AUTO_OFF_BAT_MS && dimStageFor(c) == DIM_OFF;
}

// boton PWR: `reg` es el registro de avisos del PMU donde va la pulsacion corta (-1 si la lectura
// por I2C fallo) y `mask` su bit. Una lectura fallida no es una pulsacion: la libreria la guardaba
// como 0xFF, todos los avisos a la vez, y la pantalla se encendia (o se apagaba) sola
inline bool pwrShortFromIrq(int reg, uint8_t mask) { return reg >= 0 && (reg & mask); }

// cada cuanto se lee la bateria por I2C
inline uint32_t powerCacheMs(const PowerCtx &c) {
  return (c.screenOff || dimStageFor(c) == DIM_OFF) ? 10000 : 2000;
}

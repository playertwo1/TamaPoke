// Pantallas de la granja y del album de recuerdos.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

// ---------- granja: compañeros guardados en la SD ----------

// aviso breve arriba (lo usan la pantalla principal y la granja)
void drawToast() {
  if (!toastMsg || !timeLeft(toastUntil)) return;
  setSize(2);
  int w = textW(toastMsg, 2) + 32;
  gfx->fillRoundRect(CX - w / 2, 92, w, 40, 12, UI_INK);
  gfx->setTextColor(UI_WHITE);
  setCur(CX - w / 2 + 16, 104);
  printT(toastMsg);
}

// Confirmar antes de gastar puntos (tienda, ocio): que (l1) y cuanto (l2), SI / NO. Como el
// de restaurar la copia. askTap: 1 = SI, 0 = NO o fuera (se cancela)
void drawAskBox(const char *l1, const char *l2) {
  gfx->fillRoundRect(ASK_BOX_X, ASK_BOX_Y, ASK_BOX_W, ASK_BOX_H, 16, UI_WHITE);
  gfx->drawRoundRect(ASK_BOX_X, ASK_BOX_Y, ASK_BOX_W, ASK_BOX_H, 16, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(l1, 2), 184);
  printT(l1);
  setCur(centerX(l2, 2), 214);
  printT(l2);
  gfx->fillRoundRect(ASK_YES_X, ASK_BTN_Y, ASK_BTN_W, ASK_BTN_H, 12, UI_BAR_OK);
  gfx->fillRoundRect(ASK_NO_X, ASK_BTN_Y, ASK_BTN_W, ASK_BTN_H, 12, UI_BAR_BAD);
  gfx->setTextColor(UI_WHITE);
  setCur(ASK_YES_X + (ASK_BTN_W - textW(T(S_YES), 2)) / 2, ASK_BTN_Y + 18);
  printT(T(S_YES));
  setCur(ASK_NO_X + (ASK_BTN_W - textW(T(S_NO), 2)) / 2, ASK_BTN_Y + 18);
  printT(T(S_NO));
}
int askTap(int16_t x, int16_t y) { return ASK_IN(x, y, ASK_YES_X) ? 1 : 0; }

// ---------- favoritos (issue #17) ----------

// corazon de medio ancho r en (cx, cy): dos lobulos y un triangulo; in > 0, el mismo in px
// mas adentro (para dejar solo el contorno)
static void heartFill(int cx, int cy, int r, int in, uint16_t c) {
  int a = (r * 5 + 4) / 9, d = r * 4 / 9, ly = cy - r * 7 / 18;  // lobulos: radio, separacion y altura
  int w = d + a - in, by = ly + a / 3 - in;                        // base del triangulo
  gfx->fillCircle(cx - d, ly, a - in, c);
  gfx->fillCircle(cx + d, ly, a - in, c);
  gfx->fillTriangle(cx - w, by, cx + w, by, cx, cy + r * 17 / 18 - in * 3 / 2, c);
}

// el corazon de los favoritos: grande en la ficha de la granja (lleno o solo el contorno, sobre
// el fondo de dia) y chico (r 6) arriba a la izquierda de las casillas de elegir (a la derecha
// ya van el shiny y la estrella del gimnasio). El rosa de los corazones de los gestos
void drawFavHeart(int cx, int cy, int r, bool on) {
  heartFill(cx, cy, r, 0, C565(0xe8, 0x40, 0x68));
  if (!on) heartFill(cx, cy, r, 3, UI_BG_DAY);
}

// las listas de elegir de la granja (gimnasios, ocio): en order (sitio para PET_DEX_MAX) sus
// indices en la granja, los favoritos primero; devuelve cuantos (0: sin memoria)
int farmFavOrder(int *order) {
  static int16_t *dex = nullptr;  // en PSRAM, como la granja
  if (!dex) dex = (int16_t *)ps_malloc(PET_DEX_MAX * sizeof(int16_t));
  if (!dex) return 0;
  int n = farmCount();
  for (int i = 0; i < n; i++) dex[i] = farmAt(i).speciesId;
  return favFirst(pet, dex, n, order);
}

// despedida (al final de su ciclo): se va a vivir a la granja, no desaparece. Antes se iba del
// todo y un toque sin querer a "despedirse" lo perdia. Si no se puede guardar, no se despide
void farewellToFarm() {
  if (pet.isEgg() || pet.ceremony) return;
  if (!farmReady()) { toast(T(S_NEED_SD)); return; }
  // uno por especie (issue #20): farmPut pisaria al de alli. Se queda; se puede soltar
  if (pet.inFarm(pet.speciesId)) { toast(T(S_FARM_HAS_ONE)); return; }
  if (!farmEnsureRoom(farewellToFarm)) return;  // 9.A: granja llena: elegir a quien soltar
  PetRec r;
  pet.exportRec(r);
  r.farDeclinedAge = r.ageMinutes + 1440;  // si vuelve a salir, no lo pide enseguida
  if (!farmPut(pet, r)) { toast(T(S_NEED_SD)); return; }
  pet.startFarewell();
}

// RECOGER: guarda al compañero tal cual en la granja y se despide hacia alla
void collectCurrent() {
  if (pet.isEgg() || pet.ceremony) return;
  if (!farmReady()) { toast(T(S_NEED_SD)); return; }
  if (pet.inFarm(pet.speciesId)) { toast(T(S_FARM_HAS_ONE)); return; }  // como en la despedida
  if (!farmEnsureRoom(collectCurrent)) return;  // 9.A
  PetRec r;
  pet.exportRec(r);
  if (farmPut(pet, r)) pet.startCollect();
}

// ---------- actividades: la pagina a la izquierda de la principal ----------
// Filas de actividades a lo ancho de la pantalla.
#define HUB_ROW_X UI_M
#define HUB_ROW_W UI_TEXT_W
#define HUB_ROW_H (HUB_ROW_STEP - 6)
#define HUB_ROW_Y0 80
#define HUB_ROW_STEP ((SCR_H - UI_M - 42 - HUB_ROW_Y0) / HUB_ROWS)
enum { HUB_FARM, HUB_ROUTES, HUB_GYMS, HUB_FUN, HUB_CUP, HUB_ROWS };  // MENU.md: 5 filas

void openHub() {
  if (pet.ceremony) return;
  hubOpen = true;
}

// por que no se puede competir ahora (nullptr = si se puede)
const char *sportsBlocked() {
  if (pet.vacant || pet.isEgg()) return T(S_NO_PARTNER);
  if (pet.sleeping) return T(S_ASLEEP);
  if (pet.sick) return T(S_SICK);
  if (pet.evolving()) return T(S_EVOLVING);
  if (pet.questAway()) return T(S_AWAY);
  if (pet.energy < 15) return T(S_TOO_TIRED);
  return nullptr;
}

// una fila de alto h en y (la pagina del amigo tiene una fila mas y las pone mas juntas)
static void hubRowAt(int y, int h, uint16_t fill, const char *const *icon, bool on, const char *title, const char *sub) {
  gfx->fillRoundRect(HUB_ROW_X, y, HUB_ROW_W, h, 18, on ? fill : UI_TRACK);
  gfx->drawRoundRect(HUB_ROW_X, y, HUB_ROW_W, h, 18, UI_INK);
  drawMap(icon, 16, HUB_ROW_X + 14, y + (h - 48) / 2, 3, !on);
  int dy = (h - 56) / 2;  // una fila mas baja: el texto, centrado igual
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(HUB_ROW_X + 76, y + 5 + dy);
  printT(title);
  setSize(2);
  setCur(HUB_ROW_X + 76, y + 34 + dy);
  printT(sub);
}

static void hubRow(int row, uint16_t fill, const char *const *icon, bool on, const char *title, const char *sub) {
  hubRowAt(HUB_ROW_Y0 + row * HUB_ROW_STEP, HUB_ROW_H, fill, icon, on, title, sub);
}

void renderHub() {
  uiBg(UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_HUB_TITLE), 3), 50);
  printT(T(S_HUB_TITLE));
  char n[24];
  snprintf(n, sizeof(n), T(S_FARM_SUB_FMT), (unsigned)farmCount());
  hubRow(HUB_FARM, 0xB6F2, SPR_ICON_FARM, true, T(S_HUB_FARM), farmReady() ? n : T(S_NEED_SD));
  const char *why = routesBlocked();
  hubRow(HUB_ROUTES, 0xFF2E, SPR_ICON_LINK, true, T(S_HUB_ROUTES), why ? why : T(S_HUB_ROUTES_HINT));
  char b[32];
  snprintf(b, sizeof(b), T(S_BADGES_TOTAL_FMT), (unsigned)pet.totalBadges());
  hubRow(HUB_GYMS, 0xAEFF, SPR_ICON_GYM, true, T(S_GYMS), b);  // la lista sirve tambien de vitrina
  hubRow(HUB_FUN, C565(0xf8, 0xd0, 0xc8), SPR_ICON_FUN, true, T(S_HUB_FUN), T(S_HUB_FUN_HINT));
  bool copa = false;  // alguna liga abierta (las 8 medallas de una region abierta)
  for (int r = 0; r < pet.unlockedRegions(); r++) copa |= pet.leagueOpen(r);
  hubRow(HUB_CUP, C565(0xd8, 0xd8, 0xf8), SPR_ICON_TROPHY, copa, T(S_HUB_CUP), copa ? T(S_HUB_CUP_HINT) : T(S_LEAGUE_LOCKED));
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_SWIPE_R_BACK), 2), SCR_H - UI_M - 20);
  printT(T(S_SWIPE_R_BACK));
  drawToast();
  gfx->flush();
}

void hubTap(int16_t x, int16_t y) {
  if (x < HUB_ROW_X || x >= HUB_ROW_X + HUB_ROW_W || y < HUB_ROW_Y0) return;
  int row = (y - HUB_ROW_Y0) / HUB_ROW_STEP;
  if (row >= HUB_ROWS || y - HUB_ROW_Y0 - row * HUB_ROW_STEP > HUB_ROW_H) return;  // entre filas
  if (row == HUB_FARM) {
    sfxPlay(SFX_TAP);
    openFarm();
  } else if (row == HUB_ROUTES) {
    sfxPlay(SFX_TAP);
    openRoutes();
  } else if (row == HUB_GYMS) {
    sfxPlay(SFX_TAP);
    openGyms();
  } else if (row == HUB_FUN) {
    sfxPlay(SFX_TAP);
    openFun();
  } else {
    bool copa = false;
    for (int r = 0; r < pet.unlockedRegions(); r++) copa |= pet.leagueOpen(r);
    if (!copa) { toast(T(S_LEAGUE_LOCKED)); return; }
    sfxPlay(SFX_TAP);
    openCup();
  }
}

void hubSwipe(int dir) {
  if (dir > 0) hubOpen = false;  // a la derecha: vuelta a la principal
}

// 8.19: la escena viva (farm_scene.h): los bichos de la pagina, sus pasos y el reloj del ultimo cuadro
static FsMover farmMv[FS_PER_PAGE];
static int farmMvN = -1, farmMvPage = -1;  // -1: hay que repartirlos de nuevo (se abre la granja, cambia la pagina o el numero)
static uint32_t farmMvT = 0;

// 8.21: despues de evolver uno (cambian los indices): la escena vuelve a repartir a los bichos
void farmSceneReset() { farmMvN = -1; farmDirty = true; }

// icono de "puede evolucionar" de cada bicho de la pagina (donde se dibujo el ultimo cuadro; lo usa farmTap)
static int16_t farmEvoX[FS_PER_PAGE], farmEvoY[FS_PER_PAGE];
static bool farmEvoOn[FS_PER_PAGE];
#define FARM_EVO_R 18
// 8.22: el mismo icono en las fichas de la granja (estado y cuidar), arriba a la derecha
#define FD_EVO_X (SCR_W - UI_M - 26)
#define FD_EVO_Y 46
#define FD_EVO_R 22
static bool farmDetailCanEvolve() { return farmDetail >= 0 && farmDetail < farmCount() && farmEvoReady(farmAt(farmDetail)); }
void farmDetailEvoDraw() {
  if (farmDetailCanEvolve()) drawEvoIcon(FD_EVO_X, FD_EVO_Y, FD_EVO_R, millis());
}
// true si el toque cayo en el icono (y abre la escena de evolucion)
bool farmDetailEvoTap(int x, int y) {
  if (!farmDetailCanEvolve()) return false;
  const int dx = x - FD_EVO_X, dy = y - FD_EVO_Y;
  if (dx * dx + dy * dy > (FD_EVO_R + 14) * (FD_EVO_R + 14)) return false;
  evoSceneStartFarm(farmDetail);
  return true;
}

// 9.A: la granja de 30. Con la granja llena (o un save viejo con mas de FARM_MAX) se entra en "soltar": se toca a quien
// sale, se confirma, y despues sigue lo que estaba esperando (despedida, recoger, abrir un huevo con companero).
static bool farmRel = false;               // modo soltar
static void (*farmRelRetry)() = nullptr;   // lo que sigue al tener sitio (nullptr = solo bajar de FARM_MAX)
static int farmRelIdx = -1;                // el elegido, esperando el SI

void openFarm() {
  if (pet.ceremony) return;
  if (farmCount() > FARM_MAX && !farmRel) {  // save de antes del limite: se pide soltar hasta FARM_MAX (D21); copia de la partida antes
    backupSave(pet.lastSeenEpoch);
    farmRel = true;
    farmRelRetry = nullptr;
    farmRelIdx = -1;
  }
  farmOpen = true;
  farmPage = 0;
  farmDetail = -1;
  farmDirty = true;
  farmMvN = -1;  // 8.19: la escena vuelve a repartir a los bichos
  memset(farmEvoOn, 0, sizeof(farmEvoOn));
}

void closeFarm() {
  farmOpen = false;
  farmRel = false;  // 9.A: salir del modo soltar
  farmRelRetry = nullptr;
  farmRelIdx = -1;
  breedOpen = false;
  albumOpen = false;
  colOpen = false;
  farmDetail = -1;
  galleryPmd.unload();
}

// rejilla de la granja: 3 x 3 casillas grandes (miniaturas a x3)
#define FARM_COLS 3
#define FARM_PER_PAGE 9
#define FARM_CELL ((SCR_H - UI_M - 58 - FARM_Y0) / 3)
#define FARM_SLOT_W (UI_TEXT_W / FARM_COLS)
#define FARM_X0 (CX - FARM_COLS * FARM_SLOT_W / 2)
#define FARM_Y0 70
static int farmPages() { return farmCount() > 0 ? (farmCount() + FARM_PER_PAGE - 1) / FARM_PER_PAGE : 1; }

// ya ha entrado: a la principal, a verlo (issue #14: la granja se abre desde las actividades, y al
// cerrarla sola se volvia a ellas; parecia que no habia funcionado y se repetia)
static void swappedIn() {
  closeFarm();
  hubOpen = false;
}

// sacar al elegido: el compañero actual entra en la granja en su lugar. Sin compañero
// (hueco) sale sin mas: antes el hueco contaba como huevo y no dejaba sacar a nadie
void farmSwapIn(int idx) {
  if (!pet.canTakeFromFarm()) { toast(T(S_HATCH_FIRST)); return; }
  if (pet.ceremony || idx < 0 || idx >= farmCount()) return;
  int16_t dex = farmAt(idx).speciesId;
  PetRec cur, sale;
  // se lee sin sacarlo y se borra de la granja lo ultimo, ya guardado el cambio (importRec guarda en
  // la NVS): si algo falla o se va la luz en medio, como mucho queda repetido, nunca se pierde
  if (!farmPeek(dex, sale)) return;
  if (pet.vacant) {
    pet.importRec(sale);
    farmTake(pet, dex, sale);
    swappedIn();
    return;
  }
  pet.exportRec(cur);
  if (cur.speciesId != dex && pet.inFarm(cur.speciesId)) {  // ya hay otro de su especie: no se pisa
    toast(T(S_FARM_HAS_ONE));
    return;
  }
  farmSetAllowOver(true);  // 9.A: con la granja llena el cambio es uno por uno: primero entra el actual, luego sale el otro
  if (!farmPut(pet, cur)) {  // no se pudo guardar al actual: todo sigue como estaba
    farmSetAllowOver(false);
    toast(T(S_NEED_SD));
    return;
  }
  pet.importRec(sale);
  if (cur.speciesId != dex) farmTake(pet, dex, sale);  // misma especie: su fichero ya es el del que entro
  farmSetAllowOver(false);
  swappedIn();
}

void farmSwipe(int dir) {
  if (colOpen) { colOpen = false; farmDirty = true; return; }  // 9.B: cualquier deslizar vuelve
  if (breedOpen) {
    breedSwipe(dir);
    return;
  }
  if (albumOpen) {
    albumSwipe(dir);
    return;
  }
  if (farmDetail >= 0) {  // en detalle: de cuidarlo al estado, y de ahi a la rejilla
    if (farmCare) {
      farmCare = false;
      return;
    }
    farmDetail = -1;
    galleryPmd.unload();
    farmDirty = true;
    return;
  }
  int np = farmPage - dir;  // deslizar a la izquierda avanza pagina
  if (np < 0) { closeFarm(); return; }  // retroceder desde la primera = salir
  if (np > fsPages(farmCount()) - 1) np = fsPages(farmCount()) - 1;  // 8.19: la escena lleva FS_PER_PAGE por pagina
  if (np != farmPage) {
    farmPage = np;
    farmDirty = true;
  }
}

#define FARM_BTN_X (CX - FARM_BTN_W / 2)
#define FARM_BTN_Y 352
#define FARM_BTN_W 180
#define FARM_BTN_H 48

#define ALBUM_BTN_X (CX - ALBUM_BTN_W / 2)
#define ALBUM_BTN_Y (SCR_H - UI_M - ALBUM_BTN_H)
#define ALBUM_BTN_W 120
#define ALBUM_BTN_H 48
// 7.15: el boton de criar, a la derecha del album
#define BREED_BTN_X (ALBUM_BTN_X + ALBUM_BTN_W + 12)
#define BREED_BTN_W 96

// frutas para los de la granja: la misma regla que el compañero (FRUITS_PER_DAY al dia,
// en su ficha); alli no pasan hambre, asi que pasado el tope no se gasta
#define FF_Y 128
#define FAV_X (CX + 150)  // el corazon de favorito, a la derecha (entre las frutas y el boton)
#define FAV_Y 200
static PetRec farmRec;        // la ficha (SD) del que se esta viendo: tipo y capacidades
static bool farmRecOk = false;
static PetRec farmUndo;       // la ficha de antes de la ultima fruta (consola FARMUNDO, pruebas)
static bool farmUndoOk = false;
// sigue megaevolucionado en la granja (issue #18: sus 24 h no se paran al entrar)
static bool farmRecMega() { return farmRecOk && recIsMega(farmRec, pet.lastSeenEpoch); }
static int fruitRowX(int k) { return CX - 96 + k * 64; }
static bool hasStatFruit() {
  for (int k = 0; k < 4; k++)
    if (pet.bag[ITEM_FRUIT_STA + k]) return true;
  return false;
}
static void feedFarmFruit(int idx, uint8_t item) {
  if (pet.bag[item] == 0) { toast(T(S_NONE_LEFT)); return; }
  PetRec r;
  if (!farmPeek(farmAt(idx).speciesId, r)) return;
  uint8_t hoy = (uint8_t)(pet.dayNow() & 0xFF);
  if (r.fruitDay8 != hoy) { r.fruitDay8 = hoy; r.fruitCnt = 0; }
  if (r.fruitCnt >= FRUITS_PER_DAY) { toast(T(S_FRUIT_FULL)); return; }
  if (!fruitRaise(item, r.trAtk, r.trDef, r.trSpe)) { toast(T(S_MAXED)); return; }
  farmUndo = farmRec;  // como estaba (farmRec: leida al abrir la ficha)
  farmUndoOk = farmRecOk;
  r.fruitCnt++;
  if (!farmPut(pet, r)) return;
  farmRec = r;
  pet.bag[item]--;
  pet.markDirty();
  toast(T(fruitUpMsg(item)));
  sfxPlay(SFX_EAT);
}

// true = hay sitio; false = la granja esta llena: abre el modo soltar y, al soltar uno, llama a retry
bool farmEnsureRoom(void (*retry)()) {
  if (!farmFull()) return true;
  hubOpen = false;
  openFarm();
  farmRel = true;
  farmRelRetry = retry;
  farmRelIdx = -1;
  farmPage = 0;
  farmDirty = true;
  return false;
}

// soltar al elegido: borra su ficha de la SD (la Pokedex lo recuerda). Si ya hay sitio, sigue lo que esperaba
static void farmRelDo() {
  const int idx = farmRelIdx;
  farmRelIdx = -1;
  if (idx < 0 || idx >= farmCount()) return;
  const int16_t dex = farmAt(idx).speciesId;
  static char msg[48];
  snprintf(msg, sizeof(msg), T(S_RELEASED_FMT), farmAt(idx).nick[0] ? farmAt(idx).nick : dexName(dex));
  PetRec out;
  if (!farmTake(pet, dex, out)) { toast(T(S_NEED_SD)); return; }
  pet.markDirty();
  farmSceneReset();
  toast(msg);
  const bool listo = farmRelRetry ? !farmFull() : farmCount() <= FARM_MAX;
  if (!listo) return;
  void (*fn)() = farmRelRetry;
  farmRel = false;
  farmRelRetry = nullptr;
  if (fn) {
    closeFarm();
    fn();
  }
}

static void farmRelTap(int16_t x, int16_t y) {
  if (farmRelIdx >= 0) {
    if (askTap(x, y)) farmRelDo();
    else farmRelIdx = -1;
    return;
  }
  if (y < FARM_Y0) { farmRel = false; farmRelRetry = nullptr; closeFarm(); return; }  // cancelar: no entra el nuevo
  const int n = fsPageCount(farmCount(), farmPage);
  if (farmMvPage != farmPage || farmMvN != n) return;
  const int hit = fsHit(farmMv, n, x, y);
  if (hit >= 0 && fsPageFirst(farmPage) + hit < farmCount()) farmRelIdx = fsPageFirst(farmPage) + hit;
}

#define COL_BTN_X UI_M
#define COL_BTN_W 78
void farmTap(int16_t x, int16_t y) {
  if (colOpen) { if (y < 72) { colOpen = false; farmDirty = true; } return; }  // 9.B: la cabecera vuelve a la granja
  if (breedOpen) {
    breedTap(x, y);
    return;
  }
  if (albumOpen) {
    albumTap(x, y);
    return;
  }
  if (farmRel && farmDetail < 0) { farmRelTap(x, y); return; }  // 9.A: modo soltar
  if (farmDetail < 0 && x >= COL_BTN_X && x < COL_BTN_X + COL_BTN_W && y >= ALBUM_BTN_Y && y < ALBUM_BTN_Y + ALBUM_BTN_H) {
    sfxPlay(SFX_TAP);
    colOpen = true;  // 9.B: boton TIPOS (coleccion)
    farmDirty = true;
    return;
  }
  if (farmDetail < 0 && x >= BREED_BTN_X && x <= BREED_BTN_X + BREED_BTN_W && y >= ALBUM_BTN_Y && y < ALBUM_BTN_Y + ALBUM_BTN_H) {
    sfxPlay(SFX_TAP);
    openBreed();  // boton CRIAR (7.15), a la derecha del album
    return;
  }
  if (farmDetail < 0 && x >= ALBUM_BTN_X && x <= ALBUM_BTN_X + ALBUM_BTN_W && y >= ALBUM_BTN_Y && y < ALBUM_BTN_Y + ALBUM_BTN_H) {
    albumOpen = true;  // boton del album, abajo
    albumPage = 0;
    farmDirty = true;
    return;
  }
  if (farmDetail >= 0 && farmDetailEvoTap(x, y)) return;  // 8.22: el icono de evolucion de las dos fichas
  if (farmDetail >= 0 && !farmCare) {  // pantalla de estado (status_ui.ino)
    if (statusFarmTap(x, y)) return;
    farmDetail = -1;  // fuera de las filas y del boton: volver a la rejilla
    galleryPmd.unload();
    farmDirty = true;
    return;
  }
  if (farmDetail >= 0) {
    if (x >= FARM_BTN_X && x <= FARM_BTN_X + FARM_BTN_W && y >= FARM_BTN_Y && y <= FARM_BTN_Y + FARM_BTN_H) {
      farmSwapIn(farmDetail);
      return;
    }
    if (hasStatFruit() && abs(y - FF_Y) <= 26) {  // fila de frutas: darle una
      for (int k = 0; k < 4; k++)
        if (abs(x - fruitRowX(k)) <= 28) {
          feedFarmFruit(farmDetail, ITEM_FRUIT_STA + k);
          return;
        }
    }
    int dx = x - FAV_X, dy = y - FAV_Y;
    if (dx * dx + dy * dy <= 28 * 28 && farmDetail < farmCount()) {  // el corazon: favorito o no
      int16_t d = farmAt(farmDetail).speciesId;
      pet.setFav(d, !pet.isFav(d));
      sfxPlay(SFX_TAP);
      return;
    }
    farmCare = false;  // fuera del boton: volver a su pantalla de estado
    return;
  }
  if (y < FARM_Y0) { closeFarm(); return; }  // tocar la cabecera = salir
  int n = fsPageCount(farmCount(), farmPage);
  if (farmMvPage != farmPage || farmMvN != n) return;  // la escena aun no esta repartida (no se ha dibujado)
  for (int i = 0; i < n; i++) {  // 8.21: el icono de evolucion va antes que el cuerpo
    if (!farmEvoOn[i]) continue;
    const int dx = x - farmEvoX[i], dy = y - farmEvoY[i];
    if (dx * dx + dy * dy <= (FARM_EVO_R + 10) * (FARM_EVO_R + 10)) { evoSceneStartFarm(fsPageFirst(farmPage) + i); return; }
  }
  int hit = fsHit(farmMv, n, x, y);
  if (hit < 0) return;
  int idx = fsPageFirst(farmPage) + hit;
  if (idx >= farmCount()) return;
  farmDetail = idx;
  farmCare = false;
  const FarmEntry &e = farmAt(idx);
  farmRecOk = farmPeek(e.speciesId, farmRec);  // antes que el sprite: dice si sigue Mega
  bool mega = farmRecMega();
  galleryPmd.load(e.speciesId, e.shiny, mega);
  if (mega && !galleryPmd.loaded) galleryPmd.load(e.speciesId, e.shiny);  // sin sprite Mega en la SD: el normal
}

// 8.17: la Bolsa cambio la ficha del que se esta viendo: se vuelve a leer
void farmReloadRec() {
  if (farmDetail < 0 || farmDetail >= farmCount()) return;
  farmRecOk = farmPeek(farmAt(farmDetail).speciesId, farmRec);
}

// consola FARMUNDO: deja como estaba al ultimo de la granja al que se le dio una fruta
bool farmUndoFruit() {
  if (!farmUndoOk) return false;
  farmUndoOk = false;
  if (!farmPut(pet, farmUndo)) return false;
  farmRec = farmUndo;
  return true;
}

// ---------- 8.19: la escena de la fazenda ----------

// fase de la luz: la de la pantalla principal (consola PHASE la fuerza)
static uint8_t farmPhase() { return gPhaseForce >= 0 ? (uint8_t)gPhaseForce : gPhase; }

// 8.20: el cenario es la arte aprobada (docs/arte/fazenda/fundos, 480x480, empaquetada en farm_art.h por tools/gen_farm_art.py):
// RLE de 16 colores por fase, descomprimido fila a fila y volcado de un golpe con draw16bitRGBBitmap. Encima van los adornos
// (docs/arte/fazenda/props, a 2x): el arbol que se mece (solo de dia: la arte de tarde/noche tiene otros colores), el comedero
// y la pelota. Dibuja la pantalla ENTERA (no hace falta uiBg antes). Los botones y los bichos se dibujan despues.
static void farmDrawBackground(uint8_t phase) {
  const uint8_t *rle = FARM_BG_DIA;
  const uint16_t *pal = FARM_BG_PAL_DIA;
  size_t n = sizeof(FARM_BG_DIA);
  if (phase == PH_TWILIGHT) { rle = FARM_BG_TARDE; pal = FARM_BG_PAL_TARDE; n = sizeof(FARM_BG_TARDE); }
  else if (phase == PH_NIGHT) { rle = FARM_BG_NOITE; pal = FARM_BG_PAL_NOITE; n = sizeof(FARM_BG_NOITE); }
  static uint16_t row[480];
  int x = 0, y = 0;
  for (size_t k = 0; k + 1 < n && y < 480; k += 2) {
    const uint16_t c = pal[rle[k] & 15];
    for (int len = rle[k + 1] + 1; len > 0 && y < 480; --len) {
      row[x] = c;
      if (++x == 480) {
        gfx->draw16bitRGBBitmap(0, y++, row, 480, 1);
        x = 0;
      }
    }
  }
  if (phase == PH_DAY || phase > PH_NIGHT) artDrawP(FA_TREE[(millis() / 700) & 1], FARM_PAL, 40, 90, 2);  // sobre el arbol del fondo (mismo sitio)
  artDrawP(FA_FEEDER[0], FARM_PAL, 20, 296, 2);
  artDrawP(FA_BALL[0], FARM_PAL, 262, 380, 2);
}

// una miniatura de espejo (flip) o normal, por los pies: (cx, footY) = centro y suelo; s = escala. Sin heap ni SD (thumbs.bin ya
// esta en PSRAM). La base es la ultima fila con pixeles (la miniatura tiene margen); devuelve el alto dibujado
static int drawThumbFeet(const uint8_t *b, int cx, int footY, int s, bool flip) {
  const int w = b[0], h = b[1], n = b[2];
  const uint8_t *pal = b + 3, *d = pal + n * 2;
  int last = h - 1;
  while (last > 0) {
    bool any = false;
    for (int c = 0; c < w && !any; c++) any = d[last * w + c] != 0xFF;
    if (any) break;
    last--;
  }
  int ox = cx - w * s / 2, oy = footY - (last + 1) * s;
  for (int r = 0; r <= last; r++) {
    const uint8_t *row = d + r * w;
    forRuns(w, [&](int c) { return indexedKey(row[c], false); },
            [&](int c0, int len, int k) {
              uint16_t col = (uint16_t)(pal[k * 2] | (pal[k * 2 + 1] << 8));
              int x = flip ? ox + (w - c0 - len) * s : ox + c0 * s;
              gfx->fillRect(x, oy + r * s, len * s, s, col);
            });
  }
  return (last + 1) * s;
}

// los bichos de la pagina: avanzan con el reloj, sombra, miran hacia donde andan y los de delante tapan a los de atras
static void farmDrawScene() {
  const int total = farmCount(), n = fsPageCount(total, farmPage);
  const uint32_t now = millis();
  if (farmMvN != n || farmMvPage != farmPage) {
    for (int i = 0; i < n; i++) fsInit(farmMv[i], i, n, 0x7A11u + (uint32_t)farmPage * 977u);
    farmMvN = n;
    farmMvPage = farmPage;
    farmMvT = now;
  }
  fsStep(farmMv, n, now - farmMvT);
  farmMvT = now;
  uint8_t order[FS_PER_PAGE];
  fsDrawOrder(farmMv, n, order);
  for (int o = 0; o < n; o++) {
    const int i = order[o];
    const FsMover &m = farmMv[i];
    const FarmEntry &e = farmAt(fsPageFirst(farmPage) + i);
    const int x = m.x / FS_FP, y = m.y / FS_FP;
    artDrawP(FA_SHADOW[0], FARM_PAL, x - 32, y - 14, 2);  // sombra de la arte: xadrez 32x12 ampliado 2x, pies en el centro
    const uint8_t *t = thumbs.get(e.speciesId);
    int top = y - 40;
    if (t) {
      // la miniatura de frente: al andar a la derecha se invierte (por defecto mira a la izquierda)
      const int hh = drawThumbFeet(t, x, y - 2 - fsBob(m, i, now), 2, m.dir > 0);
      top = y - 2 - hh;
    }
    if (e.shiny) {
      gfx->setTextColor(UI_BAR_WARN);
      setSize(2);
      setCur(x + 20, top - 4);
      printT("*");
    }
    if (pet.isFav(e.speciesId)) drawFavHeart(x - 24, top + 4, 6, true);
    farmEvoOn[i] = farmEvoReady(e);  // 8.21: icono para evolucionarlo (lo toca el dueño; ya no evoluciona solo)
    if (farmEvoOn[i]) {
      farmEvoX[i] = (int16_t)(x + 36);
      farmEvoY[i] = (int16_t)(top + 10);
      drawEvoIcon(farmEvoX[i], farmEvoY[i], FARM_EVO_R, now);
    }
    if (pet.breedIsParentOf(e.speciesId)) {  // 7.15: padre de la criacion en marcha: un huevito a la izquierda de los pies
      gfx->fillCircle(x - 30, y - 6, 9, UI_WHITE);
      gfx->fillCircle(x - 30, y - 6, 6, C565(0xe8, 0x40, 0x68));
    }
  }
}

// consola FARMEVO i (pruebas, 8.21): toca el icono de evolucion del bicho i de la pagina (si lo tiene)
bool farmEvoTapMover(int i) {
  if (!farmOpen || farmMvPage != farmPage || i < 0 || i >= farmMvN || !farmEvoOn[i]) return false;
  farmTap(farmEvoX[i], farmEvoY[i]);
  return true;
}

// consola FARMTAP i (pruebas, 8.19): toca el cuerpo del bicho i de la pagina, donde este ahora
bool farmTapMover(int i) {
  if (!farmOpen || farmMvPage != farmPage || i < 0 || i >= farmMvN) return false;
  farmTap((int16_t)(farmMv[i].x / FS_FP), (int16_t)(farmMv[i].y / FS_FP - 20));
  return true;
}

void renderFarm() {
  if (breedOpen) {
    renderBreed();
    return;
  }
  if (colOpen) {
    renderCollection();
    return;
  }
  if (albumOpen) {
    renderAlbum();
    return;
  }
  if (farmDetail >= 0 && farmDetail < farmCount() && !farmCare) {  // estado y habilidades
    renderFarmStatus();
    return;
  }
  if (farmDetail >= 0 && farmDetail < farmCount()) {  // cuidarlo: animado, se repinta siempre
    const FarmEntry &e = farmAt(farmDetail);
    const DexEntry &d = DEX_TBL[e.speciesId];
    uiBg(UI_BG_DAY);
    char head[48], nb[40];
    const char *nm = e.nick[0] ? e.nick : dexName(e.speciesId);
    const MegaForm *m = farmRecMega() ? megaFor(e.speciesId) : nullptr;
    if (m) {  // megaevolucionado: "MEGA ... X", como petName (render.ino)
      char tag[4] = "";
      if (m->tag[0]) snprintf(tag, sizeof(tag), " %s", m->tag);
      snprintf(nb, sizeof(nb), T(S_MEGA_NAME_FMT), nm, tag);
      nm = nb;
    }
    snprintf(head, sizeof(head), "%s%s", e.shiny ? "*" : "", nm);
    gfx->setTextColor(d.accent);
    setSize(3);
    int ts = (textW(head, 3) <= 260) ? 3 : 2;
    setSize(ts);
    setCur(centerX(head, ts), 52);
    printT(head);
    // nivel y tipo en una linea; abajo, sus capacidades (lo que cuenta en gimnasios y torneo)
    char lv[16];
    snprintf(lv, sizeof(lv), T(S_LVL_FMT), farmLevel(e, pet.lastSeenEpoch));
    uint8_t ty = typeOf(e.speciesId);
    const char *tn = T((StrId)(S_TY_NORMAL + ty));
    setSize(2);
    int wl = textW(lv, 2), x0 = CX - (wl + 16 + textW(tn, 2)) / 2;
    gfx->setTextColor(UI_INK);
    setCur(x0, 92);
    printT(lv);
    gfx->setTextColor(TYPE_COL[ty]);
    setCur(x0 + wl + 16, 92);
    printT(tn);
    if (farmRecOk) {
      char tr[48];
      snprintf(tr, sizeof(tr), T(S_TRAIN_FMT), farmRec.trAtk, farmRec.trDef, farmRec.trSpe);
      gfx->setTextColor(UI_INK);
      setCur(centerX(tr, 2), 326);
      printT(tr);
    }
    if (galleryPmd.loaded) drawPmdActM(galleryPmd, PMD_IDLE, CX, 320, millis(), true, false, 5);
    drawFavHeart(FAV_X, FAV_Y, 16, pet.isFav(e.speciesId));  // encima del bicho: siempre se ve
    if (hasStatFruit())  // las frutas de la mochila: tocar una se la da
      for (int k = 0; k < 4; k++) {
        uint8_t it = ITEM_FRUIT_STA + k;
        drawFruitIcon(it, fruitRowX(k) - 8, FF_Y, 13, pet.bag[it] == 0);
        char n[8];
        snprintf(n, sizeof(n), "x%u", pet.bag[it]);
        gfx->setTextColor(UI_INK);
        setSize(2);
        setCur(fruitRowX(k) + 8, FF_Y - 7);
        printT(n);
      }
    farmDetailEvoDraw();  // 8.22
    gfx->fillRoundRect(FARM_BTN_X, FARM_BTN_Y, FARM_BTN_W, FARM_BTN_H, 12, UI_BAR_OK);
    gfx->setTextColor(UI_WHITE);
    setSize(2);
    setCur(FARM_BTN_X + (FARM_BTN_W - textW(T(S_SWAP), 2)) / 2, FARM_BTN_Y + 16);
    printT(T(S_SWAP));
    drawToast();
    gfx->flush();
    return;
  }

  // 8.19: la escena se repinta en cada cuadro (los bichos andan); el fondo y los pasos, en farm_scene.h / abajo
  char head[48];
  snprintf(head, sizeof(head), T(S_FARM_FMT), (unsigned)farmCount());
  int headSz = 3;
  if (farmRel) {  // 9.A: modo soltar: la cabecera pide a quien soltar
    if (farmCount() > FARM_MAX) snprintf(head, sizeof(head), T(S_FARM_OVER_FMT), (unsigned)(farmCount() - FARM_MAX));
    else snprintf(head, sizeof(head), "%s", T(S_FARM_REL_HEAD));
    headSz = textW(head, 3) <= UI_TEXT_W ? 3 : 2;
  }
  const bool noche = farmPhase() == PH_NIGHT;
  farmDrawBackground(farmPhase());
  gfx->setTextColor(noche ? UI_WHITE : UI_INK);
  setSize(headSz);
  setCur(centerX(head, headSz), headSz == 3 ? 36 : 40);
  printT(head);
  if (!farmReady() || farmCount() == 0) {
    const char *m = farmReady() ? T(S_FARM_EMPTY) : T(S_NEED_SD);
    setSize(2);
    int w = textW(m, 2) + 24;
    gfx->fillRoundRect(CX - w / 2, CY - 22, w, 44, 12, UI_WHITE);
    gfx->setTextColor(UI_INK);
    setCur(centerX(m, 2), CY - 8);
    printT(m);
  }
  farmDrawScene();
  if (fsPages(farmCount()) > 1) {  // pagina, a la izquierda del boton del album
    char pg[24];
    snprintf(pg, sizeof(pg), "%d/%d", farmPage + 1, fsPages(farmCount()));
    gfx->setTextColor(UI_WHITE);
    setSize(2);
    setCur(ALBUM_BTN_X - 12 - textW(pg, 2), ALBUM_BTN_Y + (ALBUM_BTN_H - 16) / 2);
    printT(pg);
  }
  // 9.B: boton TIPOS (coleccion), abajo a la izquierda
  gfx->fillRoundRect(COL_BTN_X, ALBUM_BTN_Y, COL_BTN_W, ALBUM_BTN_H, 10, 0x8A73);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(COL_BTN_X + (COL_BTN_W - textW(T(S_COL_BTN), 2)) / 2, ALBUM_BTN_Y + (ALBUM_BTN_H - 16) / 2);
  printT(T(S_COL_BTN));
  // boton del album de recuerdos
  gfx->fillRoundRect(ALBUM_BTN_X, ALBUM_BTN_Y, ALBUM_BTN_W, ALBUM_BTN_H, 10, 0x4C98);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(ALBUM_BTN_X + (ALBUM_BTN_W - textW(T(S_ALBUM), 2)) / 2, ALBUM_BTN_Y + (ALBUM_BTN_H - 16) / 2);
  printT(T(S_ALBUM));
  // boton de criar (7.15): verde mientras hay una criacion en marcha
  gfx->fillRoundRect(BREED_BTN_X, ALBUM_BTN_Y, BREED_BTN_W, ALBUM_BTN_H, 10, pet.breedActive() ? UI_BAR_OK : C565(0xe8, 0x40, 0x68));
  gfx->setTextColor(UI_WHITE);
  setCur(BREED_BTN_X + (BREED_BTN_W - textW(T(S_BREED_BTN), 2)) / 2, ALBUM_BTN_Y + (ALBUM_BTN_H - 16) / 2);
  printT(T(S_BREED_BTN));
  if (farmRel && farmRelIdx >= 0 && farmRelIdx < farmCount()) {  // 9.A: confirmar a quien se suelta
    char q[40];
    snprintf(q, sizeof(q), T(S_RELEASE_FMT), farmAt(farmRelIdx).nick[0] ? farmAt(farmRelIdx).nick : dexName(farmAt(farmRelIdx).speciesId));
    drawAskBox(q, T(S_FARM_REL_NOTE));
  }
  drawToast();
  gfx->flush();
}

// ---------- album de recuerdos: una fila por compañero que acabo ----------

#define ALBUM_ROWS 4
#define ALBUM_X UI_M
#define ALBUM_Y 78
#define ALBUM_W UI_TEXT_W
#define ALBUM_RH ((SCR_H - UI_M - 32 - ALBUM_Y) / ALBUM_ROWS)

static int albumPages() {
  int n = memoirCount();
  return n > 0 ? (n + ALBUM_ROWS - 1) / ALBUM_ROWS : 1;
}

static void albumDate(uint32_t e, char *out, size_t cap) {
  if (!e) { snprintf(out, cap, "?"); return; }
  time_t t = e;
  struct tm tm;
  gmtime_r(&t, &tm);
  snprintf(out, cap, "%d/%02d/%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
}

// 9.B: la coleccion por tipo: 18 filas (nombre, barra hasta 12, bonus actual)
void renderCollection() {
  bool avisando = toastMsg && timeLeft(toastUntil);
  if (!farmDirty && !avisando) return;
  farmDirty = avisando;
  uiBg(UI_BG_DAY);
  uint8_t n[TY_COUNT];
  collectionCount(n);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_COL_HEAD), 3), 14);
  printT(T(S_COL_HEAD));
  setSize(1);
  gfx->setTextColor(UI_HINT);
  char sub[48];
  snprintf(sub, sizeof(sub), T(S_COL_LV_FMT), COL_MIN_LEVEL);
  setCur(centerX(sub, 1), 44);
  printT(sub);
  setCur(centerX(T(S_COL_HINT), 1), 56);
  printT(T(S_COL_HINT));
  const int y0 = 72, rh = 21, nameW = 120, barX = 146, barW = 220;
  for (int t = 0; t < TY_COUNT; ++t) {
    const int y = y0 + t * rh;
    setSize(2);
    gfx->setTextColor(TYPE_COL[t]);
    setCur(UI_M, y + 2);
    printT(T((StrId)(S_TY_NORMAL + t)));
    (void)nameW;
    gfx->fillRoundRect(barX, y + 3, barW, 12, 4, 0xDEDB);
    const int c = n[t] > 12 ? 12 : n[t];
    if (c) gfx->fillRoundRect(barX, y + 3, barW * c / 12, 12, 4, TYPE_COL[t]);
    for (int s = 0; s < COL_TIERS; ++s) gfx->drawFastVLine(barX + barW * COL_STEP[s] / 12 - 1, y + 1, 16, UI_INK);
    char b[12];
    const uint8_t tn = colTenths(n[t]);
    if (tn) snprintf(b, sizeof(b), "+%u.%u", tn / 10, tn % 10);
    else snprintf(b, sizeof(b), "%u", n[t]);
    gfx->setTextColor(tn ? UI_BAR_OK : UI_HINT);
    setCur(SCR_W - UI_M - textW(b, 2), y + 2);
    printT(b);
  }
  drawToast();
  gfx->flush();
}

void renderAlbum() {
  bool avisando = toastMsg && timeLeft(toastUntil);
  if (!farmDirty && !avisando) return;
  farmDirty = avisando;
  uiBg(UI_BG_DAY);
  int n = memoirCount();
  char head[24];
  snprintf(head, sizeof(head), T(S_ALBUM_FMT), n);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(head, 3), 36);
  printT(head);
  if (n == 0) {
    const char *m = farmReady() ? T(S_ALBUM_EMPTY) : T(S_NEED_SD);
    setSize(2);
    setCur(centerX(m, 2), CY - 8);
    printT(m);
  }
  static const uint16_t END_COL[4] = { UI_BAR_OK, 0x8410, UI_BAR_BAD, 0x4C98 };
  for (int k = 0; k < ALBUM_ROWS; k++) {
    MemRec r;
    if (!memoirGet(albumPage * ALBUM_ROWS + k, r)) break;
    int y = ALBUM_Y + k * ALBUM_RH;
    gfx->fillRoundRect(ALBUM_X, y, ALBUM_W, ALBUM_RH - 6, 10, UI_WHITE);
    const uint8_t *t = thumbs.get(r.speciesId);
    if (t) drawThumb(t, ALBUM_X + 4, y + 3, 2, false);
    char l1[48];
    snprintf(l1, sizeof(l1), "%s%s Lv.%u", r.shiny ? "*" : "", r.nick[0] ? r.nick : dexName(r.speciesId), r.level);
    gfx->setTextColor(DEX_TBL[r.speciesId].accent);
    setSize(2);
    setCur(ALBUM_X + 76, y + 6);
    printT(l1);
    uint8_t e = (r.endType >= CER_FAREWELL && r.endType <= CER_COLLECT) ? r.endType : CER_FAREWELL;
    gfx->setTextColor(END_COL[e - CER_FAREWELL]);
    setCur(ALBUM_X + 76, y + 28);
    printT(T((StrId)(S_END_FAREWELL + e - CER_FAREWELL)));
    int medals = __builtin_popcount(r.medals & ~MED_RETIRED);
    if (medals) {  // estrella + numero de medallas
      drawMap(SPR_ICON_STAR, 16, ALBUM_X + ALBUM_W - 64, y + 26, 1, false);
      char m[8];
      snprintf(m, sizeof(m), "%d", medals);
      gfx->setTextColor(UI_INK);
      setCur(ALBUM_X + ALBUM_W - 44, y + 28);
      printT(m);
    }
    char d0[40], d1[40], l3[96];
    albumDate(r.bornEpoch, d0, sizeof(d0));
    albumDate(r.endEpoch, d1, sizeof(d1));
    snprintf(l3, sizeof(l3), "%s - %s", d0, d1);
    gfx->setTextColor(0x8410);
    const int ds = textW(l3, 2) <= ALBUM_W - 76 - 8 ? 2 : 1;  // 8.18: las fechas a 2 si caben
    setSize(ds);
    setCur(ALBUM_X + 76, y + (ds == 2 ? 50 : 52));
    printT(l3);
  }
  if (albumPages() > 1) {
    char pg[16];
    snprintf(pg, sizeof(pg), "%d/%d", albumPage + 1, albumPages());
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(centerX(pg, 2), 396);
    printT(pg);
  }
  drawToast();
  gfx->flush();
}

void albumSwipe(int dir) {
  int np = albumPage - dir;  // izquierda avanza
  if (np < 0) {              // retroceder desde la primera = volver a la granja
    albumOpen = false;
    farmDirty = true;
    return;
  }
  if (np > albumPages() - 1) np = albumPages() - 1;
  if (np != albumPage) {
    albumPage = np;
    farmDirty = true;
  }
}

void albumTap(int16_t x, int16_t y) {
  if (y < 72) {  // la cabecera vuelve a la granja
    albumOpen = false;
    farmDirty = true;
  }
}

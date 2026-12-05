// Fase 7.15: pantalla de criacion (se abre desde la granja, boton CRIAR). Elegir 2 de la granja y empezar; con una
// criacion en marcha, los 2 padres y lo que falta para el huevo. La logica esta en breed.h y Pet (pet.cpp).
// (pestaña de TamaPoke.ino; el nombre la deja despues de farm_ui.ino, de donde salen FARM_CELL, farmPages...)

static int16_t breedSel[2] = { 0, 0 };  // los 2 elegidos (especie), 0 = hueco
static int breedPick = 0;               // pagina de la rejilla de elegir

#define BREED_START_W 150
#define BREED_START_X (SCR_W - UI_M - BREED_START_W)
#define BREED_START_Y ALBUM_BTN_Y
#define BREED_START_H ALBUM_BTN_H

// 8.15: lo que el huevo traera (golpe y pasiva heredados; el brillo se ve aparte) como una linea corta; vacia si no hereda nada
static const char *breedMoveName(uint8_t saved) { return gLang == LANG_PT ? BMOVE_NAME_PT[saved - 1] : BMOVE_NAME_EN[saved - 1]; }
static const char *breedPasName(uint8_t pas) { return T((StrId)(S_REPLAY_HELPING_HAND + pas - 1)); }
void breedInheritLine(const BredEgg &e, char *out, size_t cap) {
  char m[28] = "", p[28] = "";
  if (e.mv >= 1 && e.mv <= BMOVE_COUNT) snprintf(m, sizeof(m), T(S_BREED_MOVE_FMT), breedMoveName(e.mv));
  if (e.pas) snprintf(p, sizeof(p), T(S_BREED_PAS_FMT), breedPasName(e.pas));
  snprintf(out, cap, "%s%s%s", m, m[0] && p[0] ? "  " : "", p);
}

// bonus de brillo de la pareja elegida (0 = ninguno): lee las 2 fichas una vez por pareja
static uint8_t breedPickDen() {
  static int16_t ca = 0, cb = 0;
  static uint8_t den = 0;
  if (breedSel[0] != ca || breedSel[1] != cb) {
    ca = breedSel[0]; cb = breedSel[1];
    den = 0;
    PetRec ra, rb;
    if (ca && cb && farmPeek(ca, ra) && farmPeek(cb, rb)) den = breedShinyDen(breedParentOf(ra), breedParentOf(rb));
  }
  return den;
}

static int breedSelCount() { return (breedSel[0] != 0) + (breedSel[1] != 0); }

void openBreed() {
  breedOpen = true;
  breedSel[0] = breedSel[1] = 0;
  breedPick = 0;
  farmDirty = true;
}

void closeBreed() {
  breedOpen = false;
  farmDirty = true;
}

void breedSwipe(int dir) {
  if (pet.breedActive()) {  // sin rejilla: cualquier deslizar a la derecha vuelve
    if (dir > 0) closeBreed();
    return;
  }
  int np = breedPick - dir;  // izquierda avanza
  if (np < 0) { closeBreed(); return; }
  if (np > farmPages() - 1) np = farmPages() - 1;
  if (np != breedPick) {
    breedPick = np;
    farmDirty = true;
  }
}

// START: lee las dos fichas y empieza (Pet::breedStart guarda y comprueba reloj, limite del dia y huevos sin abrir)
static void breedStartTap() {
  if (breedSelCount() < 2) { toast(T(S_BREED_NEED_TWO)); return; }
  PetRec ra, rb;
  if (!farmPeek(breedSel[0], ra) || !farmPeek(breedSel[1], rb)) { toast(T(S_NEED_SD)); return; }
  switch (pet.breedStart(ra, rb)) {
    case BREED_OK:
      sfxPlay(SFX_MEDAL);
      toast(T(S_BREED_STARTED));
      breedSel[0] = breedSel[1] = 0;
      break;
    case BREED_LIMIT: toast(T(S_BREED_LIMIT)); break;
    case BREED_FULL: toast(T(S_BREED_FULL)); break;
    case BREED_NO_CLOCK: toast(T(S_BREED_NO_CLOCK)); break;
    default: toast(T(S_BREED_NEED_TWO)); break;
  }
  farmDirty = true;
}

void breedTap(int16_t x, int16_t y) {
  if (pet.breedActive()) {
    if (y < FARM_Y0) closeBreed();  // la cabecera vuelve a la granja
    return;
  }
  if (x >= BREED_START_X && x < BREED_START_X + BREED_START_W && y >= BREED_START_Y && y < BREED_START_Y + BREED_START_H) {
    sfxPlay(SFX_TAP);
    breedStartTap();
    return;
  }
  if (y < FARM_Y0) { closeBreed(); return; }
  if (x < FARM_X0) return;
  int c = (x - FARM_X0) / FARM_SLOT_W, r = (y - FARM_Y0) / FARM_CELL;
  if (c >= FARM_COLS || r >= FARM_COLS) return;
  int idx = breedPick * FARM_PER_PAGE + r * FARM_COLS + c;
  if (idx >= farmCount()) return;
  int16_t d = farmAt(idx).speciesId;
  sfxPlay(SFX_TAP);
  if (breedSel[0] == d) breedSel[0] = breedSel[1], breedSel[1] = 0;  // tocar uno elegido lo quita
  else if (breedSel[1] == d) breedSel[1] = 0;
  else if (!breedSel[0]) breedSel[0] = d;
  else if (!breedSel[1]) breedSel[1] = d;
  else breedSel[1] = d;  // con 2 elegidos, el nuevo sustituye al segundo
  farmDirty = true;
}

// un padre grande (miniatura x3 y su nombre) con su esquina en (x, y)
static void breedParentCard(int16_t dex, int x, int y) {
  const uint8_t *t = thumbs.get(dex);
  if (t) drawThumbIn(t, x, y, 3, false, FARM_CELL);
  const char *nm = dexName(dex);
  gfx->setTextColor(DEX_TBL[dex].accent);
  setSize(2);
  setCur(x + FARM_CELL / 2 - textW(nm, 2) / 2, y + FARM_CELL + 4);
  printT(nm);
}

void renderBreed() {
  bool avisando = toastMsg && timeLeft(toastUntil);
  const bool activa = pet.breedActive();
  static int8_t modo = -1;  // la criacion acaba con la pantalla abierta: de la cuenta atras a la rejilla de elegir
  if (modo != (int8_t)activa) {
    modo = (int8_t)activa;
    farmDirty = true;
  }
  if (!activa && !farmDirty && !avisando) return;
  static uint32_t pintada = 0;  // con la criacion en marcha, la cuenta se repinta cada 10 s
  if (activa && !farmDirty && !avisando && pintada && millis() - pintada < 10000) return;
  pintada = millis();
  farmDirty = avisando;
  uiBg(UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_BREED_TITLE), 3), 36);
  printT(T(S_BREED_TITLE));
  if (activa) {
    const BreedState &b = pet.breedState();
    const int gap = 24, x0 = CX - FARM_CELL - gap / 2;
    breedParentCard(b.a.dex, x0, 84);
    breedParentCard(b.b.dex, x0 + FARM_CELL + gap, 84);
    uint32_t left = pet.breedRemainingSec();
    char l[32];
    snprintf(l, sizeof(l), T(S_BREED_LEFT_FMT), (unsigned)(left / 3600), (unsigned)((left % 3600) / 60));
    gfx->setTextColor(UI_INK);
    setSize(3);
    setCur(centerX(l, 3), 252);
    printT(l);
    // barra: lo que ya paso de las 12 h
    const int bw = UI_TEXT_W - 40, bx = CX - bw / 2, by = 292;
    gfx->fillRoundRect(bx, by, bw, 18, 9, UI_TRACK);
    const int fw = (int)((uint64_t)bw * (BREED_WAIT_SEC - left) / BREED_WAIT_SEC);
    if (fw > 0) gfx->fillRoundRect(bx, by, fw < 18 ? 18 : fw, 18, 9, UI_BAR_OK);
    gfx->drawRoundRect(bx, by, bw, 18, 9, UI_INK);
    if (b.stockN) {
      char s[24];
      snprintf(s, sizeof(s), T(S_BREED_STOCK_FMT), (unsigned)b.stockN);
      setSize(2);
      setCur(centerX(s, 2), 330);
      printT(s);
    }
    // 8.15: lo que traera (sale de los padres y la hora de inicio: el mismo huevo que llegara)
    const BredEgg egg = breedMakeEgg(b.a, b.b, b.start);
    const uint8_t den = breedShinyDen(b.a, b.b);
    char s1[64];
    setSize(2);
    gfx->setTextColor(UI_INK);
    int yy = 362;
    if (egg.mv >= 1 && egg.mv <= BMOVE_COUNT) {
      snprintf(s1, sizeof(s1), T(S_BREED_MOVE_FMT), breedMoveName(egg.mv));
      setCur(centerX(s1, 2), yy); printT(s1); yy += 22;
    }
    if (egg.pas) {
      snprintf(s1, sizeof(s1), T(S_BREED_PAS_FMT), breedPasName(egg.pas));
      setCur(centerX(s1, 2), yy); printT(s1); yy += 22;
    }
    if (den) {
      gfx->setTextColor(UI_BAR_WARN);
      snprintf(s1, sizeof(s1), T(S_BREED_RARE_FMT), (unsigned)den);
      setCur(centerX(s1, 2), yy); printT(s1);
    }
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(T(S_SWIPE_R_BACK), 2), SCR_H - UI_M - 20);
    printT(T(S_SWIPE_R_BACK));
    drawToast();
    gfx->flush();
    return;
  }
  // elegir: la rejilla de la granja, con los elegidos marcados 1 y 2
  if (!farmReady() || farmCount() < 2) {
    const char *m = farmReady() ? T(S_BREED_NEED_FARM) : T(S_NEED_SD);
    setSize(2);
    setCur(centerX(m, 2), CY - 8);
    printT(m);
    drawToast();
    gfx->flush();
    return;
  }
  for (int i = 0; i < FARM_PER_PAGE; i++) {
    int idx = breedPick * FARM_PER_PAGE + i;
    if (idx >= farmCount()) break;
    const FarmEntry &e = farmAt(idx);
    int x = FARM_X0 + (i % FARM_COLS) * FARM_SLOT_W + (FARM_SLOT_W - FARM_CELL) / 2, y = FARM_Y0 + (i / FARM_COLS) * FARM_CELL;
    const uint8_t *t = thumbs.get(e.speciesId);
    if (t) drawThumbIn(t, x, y, 3, false, FARM_CELL);
    int k = breedSel[0] == e.speciesId ? 1 : breedSel[1] == e.speciesId ? 2 : 0;
    if (k) {
      gfx->drawRoundRect(x + 2, y + 2, FARM_CELL - 4, FARM_CELL - 4, 12, UI_BAR_OK);
      gfx->drawRoundRect(x + 3, y + 3, FARM_CELL - 6, FARM_CELL - 6, 11, UI_BAR_OK);
      gfx->fillCircle(x + 16, y + 16, 13, UI_BAR_OK);
      char n[2] = { (char)('0' + k), 0 };
      gfx->setTextColor(UI_WHITE);
      setSize(2);
      setCur(x + 16 - textW(n, 2) / 2, y + 8);
      printT(n);
    }
  }
  const bool dos = breedSelCount() == 2;
  gfx->fillRoundRect(BREED_START_X, BREED_START_Y, BREED_START_W, BREED_START_H, 12, dos ? UI_BAR_OK : UI_TRACK);
  gfx->setTextColor(dos ? UI_WHITE : UI_HINT);
  setSize(2);
  setCur(BREED_START_X + (BREED_START_W - textW(T(S_BREED_START), 2)) / 2, BREED_START_Y + (BREED_START_H - 16) / 2);
  printT(T(S_BREED_START));
  char pk[24];
  snprintf(pk, sizeof(pk), T(S_BREED_PICKED_FMT), (unsigned)breedSelCount());
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(UI_M, BREED_START_Y + (BREED_START_H - 16) / 2 - 10);
  printT(pk);
  setCur(UI_M, BREED_START_Y + (BREED_START_H - 16) / 2 + 12);
  gfx->setTextColor(UI_HINT);
  if (pet.breedEggCount()) {  // huevos criados esperando (se abren en el hueco, sin companero)
    char st[24];
    snprintf(st, sizeof(st), T(S_BREED_STOCK_FMT), (unsigned)pet.breedEggCount());
    printT(st);
  } else if (dos && breedPickDen()) {  // 8.15: pareja rara
    char rr[40];
    snprintf(rr, sizeof(rr), T(S_BREED_RARE_FMT), (unsigned)breedPickDen());
    printT(rr);
  } else {
    printT(T(S_BREED_HINT));
  }
  if (farmPages() > 1) {
    char pg[16];
    snprintf(pg, sizeof(pg), "%d/%d", breedPick + 1, farmPages());
    gfx->setTextColor(UI_INK);
    setCur(CX + 24 - textW(pg, 2) / 2, BREED_START_Y + (BREED_START_H - 16) / 2);
    printT(pg);
  }
  drawToast();
  gfx->flush();
}

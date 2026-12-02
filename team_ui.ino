// Celebracion de un Pokemon que entra en la granja (docs/battle/TEAM.md): el trio inicial y los
// reclutas de la ruta. Pantalla completa, solo dibujo a partir de millis() - inicio: clarazo,
// rayos que giran, silueta que se revela, confeti, destellos y una cinta con el texto. Una por
// Pokemon pendiente, antes del panel del relatorio (idle_ui.ino).
// (pestaña de TamaPoke.ino: Arduino la une al final del principal; team.ino va antes)

#define TC_CY 200          // centro del sprite y de los rayos
#define TC_RIBBON_Y 318
#define TC_RIBBON_H 62
#define TC_MIN_TAP_MS 1200  // antes de esto el toque no cierra (un dedo despistado)
#define TC_RAYS 14
#define TC_CONFETTI 44

static uint32_t tcStart = 0;      // millis() del primer frame de la celebracion de turno (0 = no empezo)
static uint8_t tcFakeN = 0;       // TEAM CELEB: celebraciones de prueba (no tocan gTeam)
static TeamPend tcFake = {25, 12, TEAM_KIND_RECRUIT};

// la celebracion de turno: la de prueba o la primera de la cola
static bool tcFront(TeamPend &out) {
  if (tcFakeN) {
    out = tcFake;
    return true;
  }
  if (!gTeam.pendN) return false;
  out = gTeam.pend[0];
  return true;
}

bool teamCelebVisible() {
  const bool vis = (tcFakeN || (gTeam.pendN && !screenOff && dimStage == 0)) && mainScreenFree() &&  // la de prueba (consola) no espera a la pantalla
                   !pet.ceremony && !pet.evolving();
  if (!tcFakeN && (screenOff || dimStage)) tcStart = 0;  // si se apaga la pantalla, vuelve a empezar al despertar
  return vis;
}

// consola: TEAM CELEB [dex [0 trio | 1 recluta]]
void teamCelebFake(int16_t dex, uint8_t kind) {
  tcFake = {dex >= 1 && dex <= DEX_COUNT ? dex : (int16_t)25, 12, kind ? TEAM_KIND_RECRUIT : TEAM_KIND_STARTER};
  tcFakeN = 1;
  tcStart = 0;
  wakeUI();
}

static void teamCelebDone() {
  if (tcFakeN) {
    tcFakeN = 0;
  } else {
    teamPop(gTeam);
    teamSave();
  }
  tcStart = 0;
  sfxPlay(SFX_TAP);
}

void teamCelebTap() {
  if (tcStart && millis() - tcStart >= TC_MIN_TAP_MS) teamCelebDone();
}

static const uint16_t TC_COLORS[6] = {
  C565(0xff, 0xd0, 0x40), C565(0xff, 0x60, 0x80), C565(0x60, 0xd0, 0xff),
  C565(0x80, 0xe0, 0x70), C565(0xc0, 0x80, 0xff), C565(0xff, 0xff, 0xff)};

// destello de 4 puntas
static void tcSpark(int x, int y, int r, uint16_t c) {
  gfx->fillTriangle(x - r, y, x, y - r / 3, x, y + r / 3, c);
  gfx->fillTriangle(x + r, y, x, y - r / 3, x, y + r / 3, c);
  gfx->fillTriangle(x, y - r, x - r / 3, y, x + r / 3, y, c);
  gfx->fillTriangle(x, y + r, x - r / 3, y, x + r / 3, y, c);
}

static void tcText(const char *s, int y, uint16_t col, int maxSize) {
  int ts = maxSize;
  while (ts > 1 && textW(s, ts) > SCR_W - 2 * UI_M) ts--;
  gfx->setTextColor(col);
  setSize(ts);
  setCur(centerX(s, ts), y);
  printT(s);
}

void renderTeamCelebration() {
  TeamPend it;
  if (!tcFront(it)) return;
  const uint32_t now = millis();
  if (!tcStart) {
    tcStart = now;
    sfxPlay(SFX_HATCH);
  }
  const uint32_t t = now - tcStart;

  if (t < 130) {  // clarazo
    gfx->fillRect(0, 0, SCR_W, SCR_H, UI_WHITE);
    return;
  }
  // fondo: azul noche con un halo que late
  gfx->fillRect(0, 0, SCR_W, SCR_H, C565(0x14, 0x10, 0x3c));
  const int pulse = (int)(10 * sinf(t / 260.0f));
  gfx->fillCircle(CX, TC_CY, 230 + pulse, C565(0x24, 0x1c, 0x5c));
  gfx->fillCircle(CX, TC_CY, 160 + pulse, C565(0x3a, 0x2c, 0x84));

  // rayos que giran (alternan dorado y naranja), crecen en los primeros 500 ms
  const float grow = t < 630 ? (t - 130) / 500.0f : 1.0f;
  const float rot = t / 1900.0f;
  const int R = (int)(340 * grow);
  for (int i = 0; i < TC_RAYS; i++) {
    const float a0 = rot + i * (6.2832f / TC_RAYS), a1 = a0 + 0.2f;
    gfx->fillTriangle(CX, TC_CY, CX + (int)(R * cosf(a0)), TC_CY + (int)(R * sinf(a0)),
                      CX + (int)(R * cosf(a1)), TC_CY + (int)(R * sinf(a1)),
                      (i & 1) ? C565(0xff, 0xb0, 0x30) : C565(0xff, 0xe0, 0x70));
  }
  // disco claro detras del sprite, con anillo dorado
  const int disc = 118 + (int)(4 * sinf(t / 170.0f));
  gfx->fillCircle(CX, TC_CY, disc + 8, C565(0xff, 0xc8, 0x40));
  gfx->fillCircle(CX, TC_CY, disc, C565(0xff, 0xf6, 0xd8));

  // sprite: silueta que salta de 3x a 6x y se revela a color a los 450 ms; luego flota
  const uint8_t *th = thumbs.get(it.dex);
  if (th) {
    const int big = 200 / (th[0] > th[1] ? th[0] : th[1]);  // llena el disco: 200 px de lado
    const int sc = t < 230 ? big * 3 / 5 : t < 380 ? big * 4 / 5 : t < 520 ? big * 6 / 5 : big;
    const int bob = t < 520 ? 0 : (int)(5 * sinf((t - 520) / 230.0f));
    drawThumbIn(th, CX - 100, TC_CY - 100 + bob, sc, t < 450, 200);
  }

  // destellos alrededor, titilando
  for (int i = 0; i < 9; i++) {
    const uint32_t h = idleHash(i * 7727u + 11u);
    const float a = (h % 628) / 100.0f;
    const int rad = 128 + (int)(h >> 8) % 70;
    const int ph = (int)((t / 5 + (h >> 16)) % 120);
    const int r = ph < 60 ? ph / 4 + 3 : (120 - ph) / 4 + 3;  // crece y encoge
    if (t > 350) tcSpark(CX + (int)(rad * cosf(a)), TC_CY + (int)(rad * sinf(a)), r, UI_WHITE);
  }

  // confeti que cae (posiciones fijas por particula; velocidad propia)
  if (t > 300)
    for (int i = 0; i < TC_CONFETTI; i++) {
      const uint32_t h = idleHash(i * 2654435u + 5u);
      const int x = (int)(h % SCR_W) + (int)(14 * sinf((t + (h >> 12)) / 400.0f));
      const int speed = 90 + (int)(h >> 20) % 120;  // px/s
      const int y = (int)((((h >> 4) % (SCR_H + 40)) + (t - 300) * speed / 1000) % (SCR_H + 40)) - 20;
      const int s = 5 + (int)(h >> 26) % 6;
      gfx->fillRect(x, y, s, s + 3, TC_COLORS[(h >> 8) % 6]);
    }

  // cinta del titulo: entra desde la izquierda a partir de los 500 ms
  const int slide = t < 500 ? SCR_W : t < 900 ? (int)((900 - t) * (900 - t) / 400.0f * SCR_W / 400.0f) : 0;
  const int rx = -slide;
  gfx->fillRect(rx, TC_RIBBON_Y, SCR_W, TC_RIBBON_H, C565(0xe0, 0x3c, 0x5c));
  gfx->fillRect(rx, TC_RIBBON_Y, SCR_W, 5, UI_WHITE);
  gfx->fillRect(rx, TC_RIBBON_Y + TC_RIBBON_H - 5, SCR_W, 5, UI_WHITE);
  {
    const char *title = T(it.kind == TEAM_KIND_STARTER ? S_TEAM_GIFT : S_TEAM_NEW_FRIEND);
    int ts = 4;
    while (ts > 1 && textW(title, ts) > SCR_W - 2 * UI_M) ts--;
    gfx->setTextColor(UI_WHITE);
    setSize(ts);
    setCur(centerX(title, ts) + rx, TC_RIBBON_Y + (TC_RIBBON_H - 7 * ts) / 2);
    printT(title);
  }
  if (t > 900) {  // nombre, "se une a la granja" y nivel
    char line[96];
    snprintf(line, sizeof(line), T(S_TEAM_JOINED_FMT), dexName(it.dex));
    tcText(line, TC_RIBBON_Y + TC_RIBBON_H + 20, UI_WHITE, 3);
    snprintf(line, sizeof(line), T(S_LVL_FMT), (unsigned)it.level);
    tcText(line, TC_RIBBON_Y + TC_RIBBON_H + 62, C565(0xff, 0xd0, 0x40), 3);
  }
  if (t > TC_MIN_TAP_MS && ((t / 500) & 1) == 0) tcText(T(S_TAP_NEXT), SCR_H - 36, UI_HINT, 2);
}

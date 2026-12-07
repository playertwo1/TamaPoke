// Tela de configuracoes de TELA: orientacao (Lado carregador) e repouso visual (PET_ONLY).
// (pestana de TamaPoke.ino: Arduino a une ao principal)

#define SCREEN_BTN_W   186
#define SCREEN_BTN_H   50
#define SCREEN_GAP_X   16
#define SCREEN_GAP_Y   12
#define SCREEN_GRID_X0 (CX - SCREEN_BTN_W - SCREEN_GAP_X / 2)

#define ROT_TITLE_Y    32
#define ROT_GRID_Y0    70
#define REST_TITLE_Y   214
#define REST_GRID_Y0   252

static const StrId ROT_LABELS[CHARGER_POS_COUNT] = {
  S_ROT_RIGHT, S_ROT_BOTTOM, S_ROT_LEFT, S_ROT_TOP
};

static const StrId REST_LABELS[REST_OPTS] = {
  S_REST_3S, S_REST_1M, S_REST_10M, S_REST_1H
};

static void screenGridRect(int y0, uint8_t i, int &bx, int &by) {
  uint8_t col = i & 1;
  uint8_t row = i >> 1;
  bx = SCREEN_GRID_X0 + col * (SCREEN_BTN_W + SCREEN_GAP_X);
  by = y0 + row * (SCREEN_BTN_H + SCREEN_GAP_Y);
}

static void screenDrawGrid(int titleY, StrId titleId, int gridY0,
                           const StrId *labels, uint8_t count, uint8_t activeIdx) {
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(titleId), 3), titleY);
  printT(T(titleId));

  for (uint8_t i = 0; i < count; i++) {
    int bx, by;
    screenGridRect(gridY0, i, bx, by);
    bool sel = (activeIdx == i);
    gfx->fillRoundRect(bx, by, SCREEN_BTN_W, SCREEN_BTN_H, 14, sel ? UI_BAR_OK : UI_WHITE);
    gfx->drawRoundRect(bx, by, SCREEN_BTN_W, SCREEN_BTN_H, 14, UI_INK);
    gfx->setTextColor(sel ? UI_BG_DAY : UI_INK);
    const char *lab = T(labels[i]);
    setSize(2);
    setCur(bx + (SCREEN_BTN_W - textW(lab, 2)) / 2, by + (SCREEN_BTN_H - 14) / 2);
    printT(lab);
  }
}

static int8_t screenHitGrid(int gridY0, uint8_t count, int16_t x, int16_t y) {
  for (uint8_t i = 0; i < count; i++) {
    int bx, by;
    screenGridRect(gridY0, i, bx, by);
    if (x >= bx && x < bx + SCREEN_BTN_W && y >= by && y < by + SCREEN_BTN_H) {
      return (int8_t)i;
    }
  }
  return -1;
}

void restSettingsRender() {
  uiBg(UI_BG_DAY);
  screenDrawGrid(ROT_TITLE_Y, S_ROT_TITLE, ROT_GRID_Y0, ROT_LABELS, CHARGER_POS_COUNT, gChargerPos);
  screenDrawGrid(REST_TITLE_Y, S_REST_TITLE, REST_GRID_Y0, REST_LABELS, REST_OPTS, restOpt);

  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_BACK), 2), SCR_H - UI_M - 32);
  printT(T(S_BACK));
  gfx->flush();
}

// Retorna true se o toque pede para fechar a tela (Voltar / fora dos botoes),
// false se apenas selecionou uma opcao (atualiza gChargerPos ou restOpt e grava na NVS).
bool restSettingsTap(int16_t x, int16_t y) {
  int8_t rotHit = screenHitGrid(ROT_GRID_Y0, CHARGER_POS_COUNT, x, y);
  if (rotHit >= 0) {
    setChargerPos((uint8_t)rotHit);
    sfxPlay(SFX_TAP);
    return false;
  }

  int8_t restHit = screenHitGrid(REST_GRID_Y0, REST_OPTS, x, y);
  if (restHit >= 0) {
    restOpt = (uint8_t)restHit;
    Preferences p;
    p.begin("tamapoke", false);
    p.putUChar("rest", restOpt);
    p.end();
    sfxPlay(SFX_TAP);
    return false;
  }

  return true;
}

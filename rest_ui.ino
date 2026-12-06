// Tela de escolha do tempo para o repouso visual (PET_ONLY).
// (pestana de TamaPoke.ino: Arduino a une ao principal)

#define REST_BTN_W 260
#define REST_BTN_H 52
#define REST_BTN_X (CX - REST_BTN_W / 2)
#define REST_BTN_Y0 112
#define REST_BTN_STEP 64

static const StrId REST_LABELS[REST_OPTS] = {
  S_REST_3S, S_REST_1M, S_REST_10M, S_REST_1H
};

void restSettingsRender() {
  uiBg(UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_REST_TITLE), 3), 50);
  printT(T(S_REST_TITLE));

  for (uint8_t i = 0; i < REST_OPTS; i++) {
    int y = REST_BTN_Y0 + i * REST_BTN_STEP;
    bool sel = (restOpt == i);
    gfx->fillRoundRect(REST_BTN_X, y, REST_BTN_W, REST_BTN_H, 14, sel ? UI_BAR_OK : UI_WHITE);
    gfx->drawRoundRect(REST_BTN_X, y, REST_BTN_W, REST_BTN_H, 14, UI_INK);
    gfx->setTextColor(sel ? UI_BG_DAY : UI_INK);
    const char *lab = T(REST_LABELS[i]);
    setSize(3);
    setCur(CX - textW(lab, 3) / 2, y + (REST_BTN_H - 21) / 2);
    printT(lab);
  }

  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_BACK), 2), SCR_H - UI_M - 32);
  printT(T(S_BACK));
  gfx->flush();
}

// Retorna true se o toque pede para fechar a tela (Voltar / fora dos botoes),
// false se apenas selecionou uma opcao (atualiza restOpt e grava na NVS).
bool restSettingsTap(int16_t x, int16_t y) {
  if (x >= REST_BTN_X && x < REST_BTN_X + REST_BTN_W) {
    for (uint8_t i = 0; i < REST_OPTS; i++) {
      int by = REST_BTN_Y0 + i * REST_BTN_STEP;
      if (y >= by && y < by + REST_BTN_H) {
        restOpt = i;
        Preferences p;
        p.begin("tamapoke", false);
        p.putUChar("rest", restOpt);
        p.end();
        sfxPlay(SFX_TAP);
        return false;
      }
    }
  }
  return true;
}

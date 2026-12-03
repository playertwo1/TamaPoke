// Panel del relatorio de las luchas idle (Fase 5, docs/battle/IDLE.md): una caja encima de la
// pantalla principal. El estado y los textos vienen de idle.ino / i18n.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal; idle.ino va antes)

#define IDLE_PANEL_X UI_M
#define IDLE_PANEL_Y 84
#define IDLE_PANEL_W UI_TEXT_W
#define IDLE_PANEL_H 312

// el panel solo se ve en la pantalla principal: sin otra pantalla, dialogo, ceremonia ni evolucion
bool idleReportVisible() {
  return idleShowReport && mainScreenFree() && !pet.ceremony && !pet.evolving() && !teamCelebVisible();
}

// cualquier capa encima de la principal (celebracion de un recluta o relatorio): solo toca el toque
bool idleOverlayVisible() { return teamCelebVisible() || idleReportVisible(); }

// una linea centrada: tamano 2, o 1 si no cabe
static void idleLine(const char *s, int y, uint16_t col) {
  int ts = textW(s, 2) <= IDLE_PANEL_W - 24 ? 2 : 1;
  gfx->setTextColor(col);
  setSize(ts);
  setCur(centerX(s, ts), y + (ts == 2 ? 0 : 4));
  printT(s);
}

void renderIdleReport() {
  const IdleState &s = idleReportState();
  gfx->fillRoundRect(IDLE_PANEL_X, IDLE_PANEL_Y, IDLE_PANEL_W, IDLE_PANEL_H, 16, UI_WHITE);
  gfx->drawRoundRect(IDLE_PANEL_X, IDLE_PANEL_Y, IDLE_PANEL_W, IDLE_PANEL_H, 16, UI_INK);
  char t[64];
  const char *title = T(S_IDLE_TITLE);
  int ts = textW(title, 3) <= IDLE_PANEL_W - 24 ? 3 : 2;
  gfx->setTextColor(UI_INK);
  setSize(ts);
  setCur(centerX(title, ts), IDLE_PANEL_Y + 24);
  printT(title);
  int y = IDLE_PANEL_Y + 84;
  snprintf(t, sizeof(t), T(S_IDLE_FIGHTS_FMT), (unsigned)s.repFights, (unsigned)s.repWins);
  idleLine(t, y, UI_INK);
  y += 40;
  snprintf(t, sizeof(t), T(S_IDLE_POINTS_FMT), (unsigned)s.repPoints);
  idleLine(t, y, UI_BAR_WARN);
  y += 40;
  snprintf(t, sizeof(t), T(S_IDLE_TRAIN_FMT), (unsigned)s.repTrain[0], (unsigned)s.repTrain[1],
           (unsigned)s.repTrain[2]);
  idleLine(t, y, UI_INK);
  y += 40;
  if (s.region != IDLE_OFF && s.region < REGION_COUNT) {
    snprintf(t, sizeof(t), T(S_IDLE_ROUTE_FMT), T((StrId)(S_REGION_1 + s.region)), (unsigned)s.routeLv);
    idleLine(t, y, UI_BAR_OK);
    y += 34;
    snprintf(t, sizeof(t), T(S_IDLE_TRAIL_FMT), (unsigned)trailNode(s, s.region) + 1u, (unsigned)s.repItems,
             (unsigned)s.repLeaders);  // onde esta a trilha da rota e o que ela deu (FASE6-MAPA.md)
    idleLine(t, y, UI_INK);
  }
  idleLine(T(S_TAP_NEXT), IDLE_PANEL_Y + IDLE_PANEL_H - 40, UI_HINT);
}

void idleReportTap() { idleCloseReport(); }

// Lista da Fazenda: todos os Pokemon (o companheiro e os da fazenda) em linhas, com ordem a escolher.
// (aba de TamaPoke.ino; o nome a deixa depois de farm_ui.ino, de onde saem os botoes e a ficha)

static uint8_t flSortBy = FL_LEVEL;
static int flPage = 0, flN = 0;
static FlItem *flItems = nullptr;  // PSRAM, cresce com a fazenda
static int flCap = 0;

#define FL_TAB_Y 60
#define FL_TAB_H 44
#define FL_TAB_W ((UI_TEXT_W - 3 * 6) / FL_SORTS)
#define FL_TAB_X(k) (UI_M + (k) * (FL_TAB_W + 6))
#define FL_ROW_Y 112
#define FL_ROW_H 58
#define FL_NAV_Y (SCR_H - UI_M - FL_NAV_H)
#define FL_NAV_W 96
#define FL_NAV_H 48

static void flBuild() {
  const int need = farmCount() + 1;
  if (need > flCap) {
    FlItem *p = (FlItem *)ps_realloc(flItems, need * sizeof(FlItem));
    if (!p) { flN = 0; return; }
    flItems = p;
    flCap = need;
  }
  flN = 0;
  if (!pet.isEgg() && !pet.vacant)
    flItems[flN++] = { pet.nick[0] ? pet.nick : dexName(pet.speciesId), pet.speciesId, -1,
                       (uint8_t)pet.level(), typeOf(pet.speciesId), pet.isFav(pet.speciesId) };
  for (int i = 0; i < farmCount(); i++) {
    const FarmEntry &e = farmAt(i);
    flItems[flN++] = { e.nick[0] ? e.nick : dexName(e.speciesId), e.speciesId, (int16_t)i, (uint8_t)farmLevel(e),
                       typeOf(e.speciesId), pet.isFav(e.speciesId) };
  }
  flSort(flItems, flN, flSortBy);
  if (flPage >= flPages(flN)) flPage = flPages(flN) - 1;
}

void openFarmList() {
  farmListOpen = true;
  flPage = 0;
  farmDirty = true;
}

static void flButton(int x, int y, int w, int h, const char *t, uint16_t bg, uint16_t fg) {
  gfx->fillRoundRect(x, y, w, h, 10, bg);
  gfx->setTextColor(fg);
  setSize(2);
  setCur(x + (w - textW(t, 2)) / 2, y + (h - 16) / 2);
  printT(t);
}

void renderFarmList() {
  const bool avisando = toastMsg && timeLeft(toastUntil);
  if (!farmDirty && !avisando) return;
  farmDirty = avisando;
  flBuild();
  uiBg(UI_BG_DAY);
  char t[40];
  snprintf(t, sizeof(t), T(S_FL_HEAD_FMT), (unsigned)flN);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(t, 3), 24);
  printT(t);
  for (int k = 0; k < FL_SORTS; k++)
    flButton(FL_TAB_X(k), FL_TAB_Y, FL_TAB_W, FL_TAB_H, T((StrId)(S_FL_LEVEL + k)), k == flSortBy ? UI_INK : UI_TRACK,
             k == flSortBy ? UI_WHITE : UI_INK);
  for (int r = 0; r < FL_ROWS; r++) {
    const int i = flPage * FL_ROWS + r;
    if (i >= flN) break;
    const FlItem &it = flItems[i];
    const int y = FL_ROW_Y + r * FL_ROW_H;
    const bool mine = it.idx < 0;
    gfx->fillRoundRect(UI_M, y, UI_TEXT_W, FL_ROW_H - 6, 10, UI_WHITE);
    gfx->drawRoundRect(UI_M, y, UI_TEXT_W, FL_ROW_H - 6, 10, mine ? UI_BAR_OK : UI_TRACK);
    const uint8_t *th = thumbs.get(it.dex);
    if (th) drawThumbFeet(th, UI_M + 34, y + FL_ROW_H - 10, 2, false);
    const bool shiny = mine ? pet.shiny : farmAt(it.idx).shiny;
    snprintf(t, sizeof(t), "%s%s", shiny ? "*" : "", it.name);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(UI_M + 72, y + 8);
    printT(t);
    const char *tn = T((StrId)(S_TY_NORMAL + it.type));
    gfx->setTextColor(TYPE_COL[it.type]);
    setCur(UI_M + 72, y + 30);
    printT(tn);
    if (mine) {
      gfx->setTextColor(UI_HINT);
      setCur(UI_M + 72 + textW(tn, 2) + 16, y + 30);
      printT(T(S_FL_MINE));
    }
    snprintf(t, sizeof(t), T(S_LVL_FMT), (unsigned)it.lv);
    gfx->setTextColor(UI_INK);
    setCur(SCR_W - UI_M - 12 - textW(t, 2), y + 18);
    printT(t);
    if (it.fav) drawFavHeart(SCR_W - UI_M - 116, y + 26, 10, true);
  }
  flButton(UI_M, FL_NAV_Y, FL_NAV_W, FL_NAV_H, T(S_FL_BACK), 0x4C98, UI_WHITE);
  if (flPages(flN) > 1) {
    snprintf(t, sizeof(t), "%d/%d", flPage + 1, flPages(flN));
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(centerX(t, 2), FL_NAV_Y + 16);
    printT(t);
    const bool prev = flPage > 0, next = flPage < flPages(flN) - 1;
    flButton(SCR_W - UI_M - 2 * 64 - 8, FL_NAV_Y, 64, FL_NAV_H, "<", prev ? UI_INK : UI_TRACK, prev ? UI_WHITE : UI_HINT);
    flButton(SCR_W - UI_M - 64, FL_NAV_Y, 64, FL_NAV_H, ">", next ? UI_INK : UI_TRACK, next ? UI_WHITE : UI_HINT);
  }
  drawToast();
  gfx->flush();
}

static void flClose() {
  farmListOpen = false;
  farmDirty = true;
}

static void flGo(int page) {
  if (page < 0 || page >= flPages(flN)) return;
  flPage = page;
  farmDirty = true;
}

void farmListSwipe(int dir) {
  if (dir > 0 && flPage == 0) flClose();  // voltar desde a primeira = a cena
  else flGo(flPage - dir);
}

void farmListTap(int16_t x, int16_t y) {
  if (y < FL_TAB_Y - 4) { flClose(); return; }
  if (y < FL_TAB_Y + FL_TAB_H) {
    const int k = (x - UI_M) / (FL_TAB_W + 6);
    if (x < UI_M || k >= FL_SORTS) return;
    sfxPlay(SFX_TAP);
    flSortBy = (uint8_t)k;
    flGo(0);
    return;
  }
  if (y >= FL_NAV_Y) {
    if (x < UI_M + FL_NAV_W) flClose();
    else if (x >= SCR_W - UI_M - 64) flGo(flPage + 1);
    else if (x >= SCR_W - UI_M - 2 * 64 - 8) flGo(flPage - 1);
    return;
  }
  const int r = (y - FL_ROW_Y) / FL_ROW_H, i = flPage * FL_ROWS + r;
  if (y < FL_ROW_Y || r >= FL_ROWS || i >= flN) return;
  const int idx = flItems[i].idx;
  if (idx < 0) { toast(T(S_FL_MINE)); return; }
  if (idx >= farmCount() || farmAt(idx).speciesId != flItems[i].dex) { farmDirty = true; return; }  // a fazenda mudou: refaz
  sfxPlay(SFX_TAP);
  farmShowDetail(idx);
}

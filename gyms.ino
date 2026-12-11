// Gimnasios y Torneo (docs/battle/MENU.md): luchas 3 contra 3 contra la CPU (battle.h). gyms.h trae
// lideres, medallas y equipos de cada region. Ginasios: 8 por region, en orden, solo en regiones
// abiertas. Torneo (la liga): alto mando y campeon, cinco luchas seguidas con la vida que queda,
// con las 8 medallas. Un intento al dia por gimnasio (y por liga). Las Rotas, en routes.ino, usan
// la misma maquinaria de luchas y de replay (gyms_battle.ino).
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

enum : uint8_t { GY_LIST = 0, GY_DETAIL, GY_TEAM, GY_END, GY_REPLAY, GY_BATTLE, GY_ROUTES, GY_CUP };
enum : uint8_t { GM_GYMS = 0, GM_CUP, GM_ROUTES };  // que lista abrio el menu de actividades
static uint8_t gyStage = GY_LIST, gyMode = GM_GYMS, gyRegion = 0, gySel = 0;  // gySel 0..7 gimnasio, 8 liga
static bool gyLeague = false;            // la lucha de ahora es del Torneo (liga)
static uint8_t lgMember = 0;             // liga: 0..3 alto mando, 4 campeon
static Athlete teamA[3];                 // 0 = el compañero, 1 y 2 de la granja
static int16_t gyFarmDex[2];  // los 2 de la granja de este intento (por especie: los indices cambian al evolucionar)
static int16_t gyEvoFrom, gyEvoTo;  // uno de la granja evoluciono en esta lucha (0 = nadie)
static int16_t farmPick[2] = { -1, -1 };  // indices en la granja (pasan de 127)
static uint8_t gyPage = 0;
static int *gyOrder = nullptr;           // la granja al elegir: indices, los favoritos primero (PSRAM)
static int gyOrderN = 0;
static bool gyWon = false;
static uint8_t gyItem = 0xFF;            // regalo con la medalla, o el premio de la Copa
static bool gyNewBadge = false;
static uint8_t gyRewardItem = 0xFF;     // 7.14: premio de lider de este gimnasio (0xFF: ninguno, ya lo tenia)
static uint8_t gyRewardsN = 0, gyRewardLast = 0xFF;  // 7.14: Copa: cuantos premios de lider cayeron en este intento y el ultimo
static char gyRewardMsg[48];            // el aviso "Premio: ..." (toast guarda el puntero)
static uint32_t gyEndAt = 0;
static bool gyPractice = false;         // consola GYM: sin gastar el intento ni ganar nada
static int16_t gyFoeTeam[3];            // los rivales de la lucha de ahora (gimnasio, Copa o Rota)
static char gyFoeTitle[40];             // y como se llaman (el lider, el miembro o la region)
static bool gyRematch = false;
static uint8_t gyRematchTier = 1;
static bool gyRematchPtsCap = false;
static uint8_t gyRematchFoeLv = 0;

static void beginGymBattle();
static void renderGymBattleResult();
static void gymBattleResultTap();
static void renderGymReplay();
static void gymReplayTap();
static void finishGymReplay();
static void renderGymBattleRewards();
static void renderRoutes();
static void routesTap(int16_t x, int16_t y);
static void routesSwipe(int dir);

static const GymPerson &foe() { return gyLeague ? LEAGUE[gyRegion][lgMember] : GYMS[gyRegion][gySel].leader; }
static const char *foeName() { return gyLeague ? leagueName(gyRegion, lgMember) : gymLeaderName(gyRegion, gySel); }
static uint8_t foeDifficulty() {
  return gyLeague ? leagueDifficulty(gyRegion, lgMember) : gymDifficulty(gyRegion, gySel);
}

// Orden de los ocho lideres de Kanto, igual al de GYMS[0] en gyms.h.
static bool f10Gym() { return gyMode == GM_GYMS && !gyLeague && gyRegion < REGION_COUNT && gySel < GYMS_PER_REGION; }
static uint8_t f10GymType() { return GYMS[gyRegion][gySel].leader.type; }

// Pose del lider detras de su equipo; sin el archivo SD se conserva el piloto de Kanto.
static void f10KantoLeader(uint8_t pose, int x, int footY) {
  const uint8_t p = pose < 4 ? pose : 0;
  if (f10Gym() && gymSdLoad(f10GymType())) gymSdDraw(f10GymType(), p, x - 48, footY - 92, 2);
  else if (f10Gym() && gyRegion == 0) f10Art(F10_LEADER[gySel * 4 + p], x - 48, footY - 92);
}

void openGyms() {
  if (pet.ceremony) return;
  gymsOpen = true;
  gyPractice = false;
  gyRematch = false;
  gyMode = GM_GYMS;
  gyStage = GY_LIST;
  // la primera region abierta en la que aun falte algo
  gyRegion = 0;
  for (int r = 0; r < pet.unlockedRegions(); r++)
    if (!pet.leagueChampion(r)) { gyRegion = r; break; }
}

// el Torneo: la lista de las ligas, empezando por una que ya se pueda jugar
void openCup() {
  if (pet.ceremony) return;
  gymsOpen = true;
  gyPractice = false;
  gyRematch = false;
  gyMode = GM_CUP;
  gyStage = GY_CUP;
  gyLeague = true;
  gyRegion = 0;
  for (int r = 0; r < pet.unlockedRegions(); r++)
    if (pet.leagueOpen(r)) { gyRegion = r; break; }
}

static void closeGyms() { gymsOpen = false; routePicking = false; gyRematch = false; }

// 7.14: aviso al ganar un premio de lider
static void rewardNote(uint8_t item) {
  if (item >= ITEM_COUNT) return;
  snprintf(gyRewardMsg, sizeof(gyRewardMsg), T(S_LEADER_PRIZE_WON_FMT), T(ITEM_NAME[item]));
  toast(gyRewardMsg);
}

// 7.14: el premio de un lider en la ficha: "Premio: Placa de Fogo" (a ganar) o "... - recebido" (entregado)
static void drawRewardLine(uint8_t idx, uint8_t item, int y) {
  if (item >= ITEM_COUNT) return;
  const bool got = pet.rewardGiven(idx);
  char t[48];
  snprintf(t, sizeof(t), T(got ? S_LEADER_PRIZE_GOT_FMT : S_LEADER_PRIZE_FMT), T(ITEM_NAME[item]));
  const int ts = textW(t, 2) <= UI_TEXT_W ? 2 : 1;
  gfx->setTextColor(got ? UI_BAR_OK : UI_INK);
  setSize(ts);
  setCur(centerX(t, ts), y);
  printT(t);
}

// a donde se vuelve desde la ficha, el equipo o el final
// el XP de la lucha puede haber subido al companero a su nivel de evolucion (XP.md): en la hora, sale a la
// pantalla principal con la misma pregunta que el boton rojo (el usuario ve la transformacion). false = nada
static bool gymOfferEvolve() {
  if (gyPractice || !pet.canEvolveNow() || !pet.wantEvolveButton()) return false;
  gymsOpen = false;  // 8.21: sale a la principal, donde el icono junto al bicho le deja evolucionar cuando quiera
  return true;
}

static uint8_t gyHome() { return gyMode == GM_CUP ? GY_CUP : GY_LIST; }

// ---------- medallas ----------

// una medalla: aro dorado, el color del tipo dentro y un rombo brillante en medio; sin
// ganar, solo el contorno
void drawBadge(int cx, int cy, int r, uint8_t type, bool won) {
  uint16_t col = TYPE_COL[type < TY_COUNT ? type : 0];
  if (!won) {
    gfx->drawCircle(cx, cy, r, UI_TRACK);
    gfx->drawCircle(cx, cy, r - 1, UI_TRACK);
    return;
  }
  gfx->fillCircle(cx, cy, r, 0xE5CC);  // aro
  gfx->drawCircle(cx, cy, r, UI_INK);
  int ri = r * 3 / 4, d = ri * 2 / 3;
  gfx->fillCircle(cx, cy, ri, col);
  gfx->drawCircle(cx, cy, ri, UI_INK);
  gfx->fillTriangle(cx, cy - d, cx - d / 2, cy, cx + d / 2, cy, UI_WHITE);  // rombo: arriba claro,
  gfx->fillTriangle(cx, cy + d, cx - d / 2, cy, cx + d / 2, cy, 0xC618);    // abajo en sombra
  gfx->fillCircle(cx - r * 3 / 5, cy - r * 3 / 5, r / 8 + 1, UI_WHITE);     // brillo del aro
}

static void drawGymLock(int cx, int cy) {
  gfx->fillRoundRect(cx - 8, cy - 2, 16, 13, 3, UI_INK);
  gfx->drawCircle(cx, cy - 4, 6, UI_INK);
  gfx->drawCircle(cx, cy - 4, 5, UI_INK);
}

// ---------- lista: los 8 de una region (es tambien la vitrina de medallas) ----------

#define GL_Y0 96
#define GL_H 56
#define GL_CARD_W ((UI_TEXT_W - 8) / 2)
#define GL_CARD_H 48
#define GY_ACTION_W UI_TEXT_W
#define GY_ACTION_H 48
#define GY_DETAIL_Y 300
#define GY_VS_Y 384
#define GY_VS_H 46
#define GY_THUMB_STEP (UI_TEXT_W / 3)
#define GY_THUMB_X(i) (CX - 32 + ((i) - 1) * GY_THUMB_STEP)
#define FT_NEXT_Y 340

static void renderGymList() {
  uiBg(UI_BG_DAY);
  bool abierta = gyRegion < pet.unlockedRegions();
  char t[48];
  snprintf(t, sizeof(t), T(S_GYMS_TITLE_FMT), T((StrId)(S_REGION_1 + gyRegion)));
  gfx->setTextColor(abierta ? UI_INK : UI_HINT);
  setSize(3);
  setCur(centerX(t, 3), 34);
  printT(t);
  snprintf(t, sizeof(t), T(S_BADGES_FMT), (unsigned)pet.badgeCount(gyRegion));
  setSize(2);
  setCur(centerX(t, 2), 70);
  printT(t);
  for (int k = 0; k < GYMS_PER_REGION; k++) {
    int col = k % 2, row = k / 2;
    int x = col ? CX + 4 : UI_M, y = GL_Y0 + row * GL_H;
    const GymInfo &g = GYMS[gyRegion][k];
    bool won = pet.hasBadge(gyRegion, k), open = pet.gymOpen(gyRegion, k);
    gfx->fillRoundRect(x, y, GL_CARD_W, GL_CARD_H, 12, won ? 0xFFDF : UI_WHITE);
    gfx->drawRoundRect(x, y, GL_CARD_W, GL_CARD_H, 12, UI_TRACK);
    if (won && gymSdLoad(g.leader.type)) gymSdDraw(g.leader.type, 4, x + 10, y + 8, 2);
    else if (won && gyRegion == 0 && k < 8) f10Art(F10_GYM_BADGE[k], x + 10, y + 8);
    else drawBadge(x + 26, y + 24, 16, g.leader.type, won);
    if (!open && !won) drawGymLock(x + 26, y + 26);
    gfx->setTextColor(open || won ? UI_INK : UI_HINT);
    const char *n = gymLeaderName(gyRegion, k);
    int ts = textW(n, 2) <= GL_CARD_W - 100 ? 2 : 1;  // "Professor Kukui", "Crasher Wake"...
    setSize(ts);
    setCur(x + 50, y + (ts == 2 ? 8 : 12));
    printT(n);
    const uint8_t ri = rewardGymItem(gyRegion, k);  // 7.14: su premio: en verde si ya se entrego, gris si falta
    if (ri < ITEM_COUNT) {
      const char *rn = T(ITEM_NAME[ri]);
      gfx->setTextColor(pet.rewardGiven(rewardGymIndex(gyRegion, k)) ? UI_BAR_OK : UI_HINT);
      setSize(1);
      setCur(x + 50, y + 30);
      printT(rn);
    }
    char lv[12];  // o nivel fixo do lider, a direita do nome
    snprintf(lv, sizeof(lv), T(S_LVL_FMT), (unsigned)progGymLevel(gyRegion, k));
    gfx->setTextColor(open || won ? UI_INK : UI_HINT);
    setSize(1);
    setCur(x + GL_CARD_W - 8 - textW(lv, 1), y + 12);
    printT(lv);
    const uint8_t vsW = won ? vsGymWins(gVs, gyRegion, k) : 0;
    if (vsW > 0) {
      char tag[8];
      snprintf(tag, sizeof(tag), T(S_VS_TAG_FMT), (unsigned)vsW);
      gfx->setTextColor(0xBC23);
      setSize(1);
      setCur(x + GL_CARD_W - 8 - textW(tag, 1), y + 30);
      printT(tag);
    }
  }
  const bool vsRdy = vsReady(gVs);
  if (vsRdy) snprintf(t, sizeof(t), "%s", T(S_VS_LIST_READY));
  else snprintf(t, sizeof(t), T(S_VS_LIST_CHARGE_FMT), (unsigned)gVs.steps);
  gfx->fillRoundRect(UI_M, 336, UI_TEXT_W, 40, 12, vsRdy ? UI_BAR_OK : UI_TRACK);
  gfx->setTextColor(vsRdy ? UI_WHITE : UI_HINT);
  const int vts = textW(t, 2) <= UI_TEXT_W - 16 ? 2 : 1;
  setSize(vts);
  setCur(centerX(t, vts), 336 + (40 - vts * 8) / 2);
  printT(t);
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_GYMS_HINT), 2), 444);
  printT(T(S_GYMS_HINT));
  drawToast();
}

static void gymListTap(int16_t x, int16_t y) {
  if (x < UI_M || x >= SCR_W - UI_M) return;
  if (y < GL_Y0 || y >= GL_Y0 + 4 * GL_H) return;
  if ((y - GL_Y0) % GL_H >= GL_CARD_H || (x >= CX - 4 && x < CX + 4)) return;
  int row = (y - GL_Y0) / GL_H, k = row * 2 + (x >= CX ? 1 : 0);
  gySel = k;
  gyLeague = false;
  gyStage = GY_DETAIL;
  sfxPlay(SFX_TAP);
}

// ---------- ficha de un gimnasio ----------

// por que no se puede retar ahora (nullptr = si se puede); el Torneo lo usa con gyLeague
static const char *gymBlocked() {
  if (gyPractice) return farmCount() < 2 ? T(S_NEED_FARM2) : nullptr;
  const char *s = sportsBlocked();
  if (s) return s;
  if (gyRegion >= pet.unlockedRegions()) return T(S_REGION_LOCKED);
  if (gyLeague) {
    if (!pet.leagueOpen(gyRegion)) return T(S_LEAGUE_LOCKED);
    if (pet.leagueTriedToday(gyRegion)) return T(S_GYM_TRIED);
  } else {
    if (!pet.gymOpen(gyRegion, gySel)) return T(S_GYM_NEED_BADGE);
    if (pet.gymTriedToday(gyRegion, gySel)) return T(S_GYM_TRIED);
  }
  if (farmCount() < 2) return T(S_NEED_FARM2);
  return nullptr;
}

static const char *vsGymBlocked() {
  const char *s = sportsBlocked();
  if (s) return s;
  if (gyRegion >= pet.unlockedRegions()) return T(S_REGION_LOCKED);
  if (!pet.hasBadge(gyRegion, gySel)) return T(S_GYM_NEED_BADGE);
  if (farmCount() < 2) return T(S_NEED_FARM2);
  if (!vsReady(gVs)) {
    static char vsBlkMsg[48];
    snprintf(vsBlkMsg, sizeof(vsBlkMsg), T(S_VS_NEED_STEPS_FMT), (unsigned)vsStepsLeft(gVs));
    return vsBlkMsg;
  }
  return nullptr;
}

static void drawTeamThumbs(const int16_t dex[3], int y) {
  for (int i = 0; i < 3; i++) {
    if (dex[i] < 1) continue;
    const uint8_t *t = thumbs.get(dex[i]);
    if (t) drawThumb(t, GY_THUMB_X(i), y, 2, false);
  }
}

static void renderGymDetail() {
  const bool pilot = f10Gym();
  if (pilot) f10Bg(F10_BG_ARENA);
  else uiBg(UI_BG_DAY);
  const GymPerson &p = foe();
  uint8_t type = p.type < TY_COUNT ? p.type : TY_NORMAL;
  char t[64];
  snprintf(t, sizeof(t), "%s", gymCityName(gyRegion, gySel));
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(t, 2), 34);
  printT(t);
  int ns = textW(foeName(), 3) <= UI_TEXT_W ? 3 : 2;  // "Wellenbrecher Marinus", "Professeur Euphorbe"
  setSize(ns);
  setCur(centerX(foeName(), ns), ns == 3 ? 60 : 64);
  printT(foeName());
  if (p.type < TY_COUNT) {
    gfx->setTextColor(TYPE_COL[type]);
    setSize(2);
    char lv[12];  // o nivel do lider e fixo (progress.h)
    snprintf(lv, sizeof(lv), T(S_LVL_FMT), (unsigned)progGymLevel(gyRegion, gySel));
    snprintf(t, sizeof(t), "%s  %s", T((StrId)(S_TY_NORMAL + type)), lv);
    if (pilot && gyRegion == 0) f10Art(F10_GYM_TYPE[gySel], centerX(t, 2) - 28, 93);
    setCur(centerX(t, 2), 98);
    printT(t);
  }
  bool won = pet.hasBadge(gyRegion, gySel);  // su medalla
  const bool hasGymArt = pilot && gymSdLoad(type);
  if (hasGymArt) {
    gymSdDraw(type, 3, 52, 76, 2);
    gymSdDraw(type, 4, CX - 106, 124, 2);
  } else {
    if (pilot && gyRegion == 0) f10Art(F10_LEADER[gySel * 4 + 3], 52, 76);
    if (gyRegion == 0) f10Art(F10_GYM_BADGE[gySel], CX - 106, 124);
    else drawBadge(CX - 90, 140, 14, type, true);
  }
  gfx->setTextColor(won ? UI_BAR_OK : UI_INK);
  setSize(2);
  setCur(CX - 68, 132);
  printT(gymBadgeName(gyRegion, gySel));
  drawTeamThumbs(p.team, 176);
  drawRewardLine(rewardGymIndex(gyRegion, gySel), rewardGymItem(gyRegion, gySel), 262);  // 7.14
  const char *no = gymBlocked();
  bool repetir = won;
  gfx->fillRoundRect(UI_M, GY_DETAIL_Y, GY_ACTION_W, GY_ACTION_H, 14, no ? UI_TRACK : UI_BAR_OK);
  gfx->setTextColor(no ? UI_HINT : UI_WHITE);
  setSize(2);
  const char *b = T(repetir ? S_REMATCH : S_CHALLENGE);
  setCur(CX - textW(b, 2) / 2, 315);
  printT(b);
  if (no) {
    gfx->setTextColor(UI_BAR_BAD);
    setCur(centerX(no, 2), 360);
    printT(no);
  }
  if (won && !gyPractice) {
    const char *vsNo = vsGymBlocked();
    const uint8_t nextTier = vsNextTier(vsGymWins(gVs, gyRegion, gySel));
    snprintf(t, sizeof(t), T(S_VS_GYM_BTN_FMT), (unsigned)nextTier);
    gfx->fillRoundRect(UI_M, GY_VS_Y, GY_ACTION_W, GY_VS_H, 14, vsNo ? UI_TRACK : UI_BAR_OK);
    gfx->setTextColor(vsNo ? UI_HINT : UI_WHITE);
    const int bts = textW(t, 2) <= GY_ACTION_W - 16 ? 2 : 1;
    setSize(bts);
    setCur(centerX(t, bts), GY_VS_Y + (GY_VS_H - bts * 8) / 2);
    printT(t);
    if (!vsNo) {
      snprintf(t, sizeof(t), "%s", T(S_VS_GYM_SUB_READY));
      gfx->setTextColor(UI_BAR_OK);
    } else if (!vsReady(gVs)) {
      snprintf(t, sizeof(t), T(S_VS_LIST_CHARGE_FMT), (unsigned)gVs.steps);
      gfx->setTextColor(UI_HINT);
    } else {
      snprintf(t, sizeof(t), "%s", vsNo);
      gfx->setTextColor(UI_BAR_BAD);
    }
    const int sts = textW(t, 2) <= UI_TEXT_W - 12 ? 2 : 1;
    const int stw = textW(t, sts);
    gfx->fillRoundRect(centerX(t, sts) - 6, 434, stw + 12, sts * 8 + 8, 8, UI_TRACK);  // pilula: legivel sobre a arena
    gfx->setTextColor(!vsNo ? UI_INK : (vsReady(gVs) ? UI_BAR_BAD : UI_HINT));
    setSize(sts);
    setCur(centerX(t, sts), 438);
    printT(t);
  }
  drawToast();
}

// a elegir de la granja: en el orden de la lista (los favoritos primero), fijo mientras se elige
static void openTeam() {
  if (!gyOrder) gyOrder = (int *)ps_malloc(PET_DEX_MAX * sizeof(int));
  gyOrderN = gyOrder ? farmFavOrder(gyOrder) : 0;
  farmPick[0] = farmPick[1] = -1;
  gyPage = 0;
  gyStage = GY_TEAM;
}

// 10.A: la misma pantalla de equipo, para elegir el de las Rotas (se guarda la especie; 0..2 elegidos, ninguno = automatico)
static void openRouteTeamPicker() {
  openTeam();
  routePicking = true;
  for (int k = 0; k < 2; ++k)
    for (int i = 0; i < farmCount() && routeTeamDex[k] > 0; ++i)
      if (farmAt(i).speciesId == routeTeamDex[k]) { farmPick[k] = i; break; }
  if (rtIsManual(routeTeamDex) && (farmPick[0] < 0 && routeTeamDex[0] > 0 || farmPick[1] < 0 && routeTeamDex[1] > 0)) toast(T(S_RT_MISSING));
}

static void gymDetailTap(int16_t x, int16_t y) {
  if (abs(x - CX) < GY_ACTION_W / 2 && y >= GY_DETAIL_Y && y < GY_DETAIL_Y + GY_ACTION_H) {
    const char *no = gymBlocked();
    if (no) { toast(no); return; }
    gyRematch = false;
    sfxPlay(SFX_TAP);
    openTeam();
    return;
  }
  if (pet.hasBadge(gyRegion, gySel) && !gyPractice &&
      abs(x - CX) < GY_ACTION_W / 2 && y >= GY_VS_Y && y < GY_VS_Y + GY_VS_H) {
    const char *no = vsGymBlocked();
    if (no) { toast(no); return; }
    gyRematch = true;
    sfxPlay(SFX_TAP);
    openTeam();
    return;
  }
  gyRematch = false;
  gyStage = GY_LIST;
}

// ---------- el Torneo: la liga de una region, cinco luchas seguidas ----------

#define CUP_Y0 100
#define CUP_H 44
#define CUP_BTN_Y 340

static void renderCup() {
  uiBg(UI_BG_DAY);
  const bool abierta = gyRegion < pet.unlockedRegions();
  const bool liga = pet.leagueOpen(gyRegion), campeon = pet.leagueChampion(gyRegion);
  char t[48];
  snprintf(t, sizeof(t), T(S_CUP_TITLE_FMT), T((StrId)(S_REGION_1 + gyRegion)));
  gfx->setTextColor(abierta ? UI_INK : UI_HINT);
  int ts = textW(t, 3) <= UI_TEXT_W ? 3 : 2;
  setSize(ts);
  setCur(centerX(t, ts), 34);
  printT(t);
  if (campeon) snprintf(t, sizeof(t), "%s", T(S_CHAMPION));
  else snprintf(t, sizeof(t), T(S_BADGES_FMT), (unsigned)pet.badgeCount(gyRegion));
  setSize(2);
  gfx->setTextColor(campeon ? 0xBC23 : UI_INK);
  setCur(centerX(t, 2), 70);
  printT(t);
  for (int m = 0; m < LEAGUE_SIZE; m++) {  // los cinco rivales, en orden
    const GymPerson &p = LEAGUE[gyRegion][m];
    const int y = CUP_Y0 + m * CUP_H;
    gfx->fillRoundRect(UI_M, y, UI_TEXT_W, CUP_H - 6, 10, liga ? UI_WHITE : UI_TRACK);
    gfx->drawRoundRect(UI_M, y, UI_TEXT_W, CUP_H - 6, 10, UI_TRACK);
    drawBadge(UI_M + 22, y + (CUP_H - 6) / 2, 12, p.type < TY_COUNT ? p.type : TY_DRAGON, liga);
    gfx->setTextColor(liga ? UI_INK : UI_HINT);
    const char *n = leagueName(gyRegion, m);
    setSize(2);
    setCur(UI_M + 46, y + 10);
    printT(n);
    char role[40], lv[12];
    snprintf(lv, sizeof(lv), T(S_LVL_FMT), (unsigned)progCupLevel(gyRegion, m));
    snprintf(role, sizeof(role), "%s  %s", T(m < 4 ? S_ELITE : S_CHAMP_ROLE), lv);
    setSize(1);
    setCur(SCR_W - UI_M - 8 - textW(role, 1), y + 7);
    printT(role);
    const uint8_t ri = rewardLeagueItem(gyRegion, m);  // 7.14: su premio: en verde si ya se entrego
    if (ri < ITEM_COUNT) {
      const char *rn = T(ITEM_NAME[ri]);
      gfx->setTextColor(pet.rewardGiven(rewardLeagueIndex(gyRegion, m)) ? UI_BAR_OK : UI_HINT);
      setCur(SCR_W - UI_M - 8 - textW(rn, 1), y + 21);
      printT(rn);
    }
  }
  const char *no = gymBlocked();
  gfx->fillRoundRect(UI_M, CUP_BTN_Y, GY_ACTION_W, GY_ACTION_H, 14, no ? UI_TRACK : UI_BAR_OK);
  gfx->setTextColor(no ? UI_HINT : UI_WHITE);
  setSize(2);
  const char *b = T(campeon ? S_REMATCH : S_CHALLENGE);
  setCur(CX - textW(b, 2) / 2, CUP_BTN_Y + 16);
  printT(b);
  if (no) {
    gfx->setTextColor(UI_BAR_BAD);
    setCur(centerX(no, 2), CUP_BTN_Y + GY_ACTION_H + 14);
    printT(no);
  }
  drawToast();
}

static void cupTap(int16_t x, int16_t y) {
  if (y < CUP_BTN_Y || y >= CUP_BTN_Y + GY_ACTION_H || abs(x - CX) >= GY_ACTION_W / 2) return;
  gyLeague = true;
  lgMember = 0;
  const char *no = gymBlocked();
  if (no) { toast(no); return; }
  sfxPlay(SFX_TAP);
  openTeam();
}

// ---------- equipo: el compañero y dos de la granja ----------

#define FT_X0 (CX - 3 * FT_CELL / 2)
#define FT_Y0 150
#define FT_CELL (UI_TEXT_W / 3)
#define FT_CELL_H 92
static int farmPages9() { return (farmCount() + 5) / 6; }  // 6 por pagina (3 x 2)
// la casilla k (contando las paginas de antes) -> su indice en la granja (-1: ninguno)
static int teamAt(int k) { return k < gyOrderN && gyOrder[k] < farmCount() ? gyOrder[k] : -1; }

// en una casilla de lado w: su tipo (punto, abajo a la izquierda)
static void drawFitMarks(int16_t dex, int x, int y, int w) {
  uint8_t ty = typeOf(dex);
  gfx->fillCircle(x + 12, y + w - 12, 6, TYPE_COL[ty]);
  gfx->drawCircle(x + 12, y + w - 12, 6, UI_INK);
}

// 7.6: la dica de ventaja contra el equipo del rival: triangulo verde (ventaja) o rojo (riesgo); nada si es parejo
static void drawTeamHint(int16_t dex, int x, int y) {
  const int score = teamHintScore(dex, foe().team);
  if (score > 0) gfx->fillTriangle(x, y + 12, x + 12, y + 12, x + 6, y, UI_BAR_OK);
  else if (score < 0) gfx->fillTriangle(x, y, x + 12, y, x + 6, y + 12, UI_BAR_BAD);
}

static void renderGymTeam() {
  uiBg(UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  const char *h = routePicking ? T(S_RT_PICK_HINT) : T(S_PICK_TWO);
  setSize(routePicking && textW(h, 3) > UI_TEXT_W ? 2 : 3);
  setCur(centerX(h, routePicking && textW(h, 3) > UI_TEXT_W ? 2 : 3), 34);
  printT(h);
  setSize(1);
  gfx->setTextColor(UI_HINT);
  setCur(centerX(T(S_TEAM_HINT), 1), 62);
  printT(T(S_TEAM_HINT));
  // el compañero siempre va
  int xc = CX - 32;
  const uint8_t *t = thumbs.get(pet.speciesId);
  if (t) drawThumb(t, xc, 74, 2, false);
  drawFitMarks(pet.speciesId, xc - 8, 74, 80);
  drawTeamHint(pet.speciesId, xc + 86, 78);
  for (int i = 0; i < 6; i++) {
    int idx = teamAt(gyPage * 6 + i);
    if (idx < 0) continue;
    int x = FT_X0 + (i % 3) * FT_CELL, y = FT_Y0 + (i / 3) * FT_CELL_H;
    bool sel = farmPick[0] == idx || farmPick[1] == idx;
    if (sel) gfx->fillRoundRect(x, y, FT_CELL - 6, FT_CELL_H - 6, 12, 0xB6F2);
    gfx->drawRoundRect(x, y, FT_CELL - 6, FT_CELL_H - 6, 12, sel ? UI_BAR_OK : UI_TRACK);
    const uint8_t *th = thumbs.get(farmAt(idx).speciesId);
    if (th) drawThumbIn(th, x + (FT_CELL - FT_CELL_H) / 2, y, 2, false, FT_CELL_H - 6);
    drawFitMarks(farmAt(idx).speciesId, x, y, FT_CELL - 6);
    drawTeamHint(farmAt(idx).speciesId, x + FT_CELL - 26, y + 10);
    if (farmPick[1] == idx) {  // 7.9: el segundo elegido va atras (la mitad del dano fisico)
      setSize(1);
      gfx->setTextColor(UI_INK);
      setCur(x + 8, y + FT_CELL_H - 22);
      printT(T(S_POS_BACK));
    }
    if (pet.isFav(farmAt(idx).speciesId)) drawFavHeart(x + 12, y + 12, 6, true);
  }
  bool listo = routePicking || (farmPick[0] >= 0 && farmPick[1] >= 0);  // 10.A: para las Rotas vale con 0, 1 o 2
  gfx->fillRoundRect(UI_M, FT_NEXT_Y, GY_ACTION_W, GY_ACTION_H, 14, listo ? UI_BAR_OK : UI_TRACK);
  gfx->setTextColor(listo ? UI_WHITE : UI_HINT);
  setSize(2);
  const char *go = routePicking ? T(S_RT_SAVE) : T(S_START);
  setCur(CX - textW(go, 2) / 2, 353);
  printT(go);
  drawToast();
}

// 9.B: la cuenta de la coleccion de la granja (por tipo principal, nivel >= COL_MIN_LEVEL) y el bonus de una especie
void collectionCount(uint8_t n[TY_COUNT]) {
  int16_t dex[FARM_MAX + 8];
  uint16_t lv[FARM_MAX + 8];
  int c = farmCount();
  if (c > FARM_MAX + 8) c = FARM_MAX + 8;
  for (int i = 0; i < c; ++i) { dex[i] = farmAt(i).speciesId; lv[i] = farmLevel(farmAt(i), pet.lastSeenEpoch); }
  colCount(n, dex, lv, c);
}
uint8_t collectionTenths(int16_t dex) {
  uint8_t n[TY_COUNT];
  collectionCount(n);
  return colBonusOf(n, dex);
}

// el atleta de uno de la granja: sus genes y su entrenamiento (de su ficha en la SD)
static Athlete farmAthlete(int idx, uint8_t *bond) {
  if (bond) *bond = 0;
  PetRec r;
  Athlete a = athleteOf(farmAt(idx).speciesId);
  a.col = collectionTenths(a.dex);  // 9.B
  if (farmPeek(farmAt(idx).speciesId, r)) {
    if (bond) *bond = r.bond;
    a.geneAtk = r.geneAtk;
    a.geneDef = r.geneDef;
    a.geneSpe = r.geneSpe;
    a.trAtk = r.trAtk;
    a.trDef = r.trDef;
    a.trSpe = r.trSpe;
    a.geneHp = r.geneHp; a.geneSpA = r.geneSpA; a.geneSpD = r.geneSpD;
    a.trHp = r.trHp; a.trSpA = r.trSpA; a.trSpD = r.trSpD;
    a.nat = r.natReal;
    a.held = r.heldItem;
    a.mega = recIsMega(r, pet.lastSeenEpoch);
    if (r.ver >= 6) {  // habilidades elegidas (STATUS.md C6)
      a.supportSel = skillAthleteSel(r.speciesId, r.supportSel, r.skillDisc, false);
      a.passiveSel = skillAthleteSel(r.speciesId, r.passiveSel, r.skillDisc, true);
    }
    athleteApplyMoves(a, farmLevel(farmAt(idx), pet.lastSeenEpoch), r.moves, r.eggMove);  // 7.5: sus 4 golpes
  }
  return a;
}

static void gymTeamTap(int16_t x, int16_t y) {
  if (y >= FT_NEXT_Y && y < FT_NEXT_Y + GY_ACTION_H && abs(x - CX) < GY_ACTION_W / 2) {
    if (routePicking) {  // 10.A: guarda la especie de las fichas elegidas (0,0 = automatico) y vuelve a las Rotas
      sfxPlay(SFX_TAP);
      routeTeamDex[0] = farmPick[0] >= 0 ? farmAt(farmPick[0]).speciesId : 0;
      routeTeamDex[1] = farmPick[1] >= 0 ? farmAt(farmPick[1]).speciesId : 0;
      if (!routeTeamDex[0] && routeTeamDex[1]) { routeTeamDex[0] = routeTeamDex[1]; routeTeamDex[1] = 0; }
      routePicking = false;
      routeTeamSave();
      gyStage = GY_ROUTES;
      routesRefresh();
      return;
    }
    if (farmPick[0] < 0 || farmPick[1] < 0) { toast(T(S_PICK_TWO)); return; }
    sfxPlay(SFX_TAP);
    beginGymBattle();
    return;
  }
  if (x < FT_X0 || y < FT_Y0) return;
  int c = (x - FT_X0) / FT_CELL, r = (y - FT_Y0) / FT_CELL_H;
  if (c > 2 || r > 1) return;
  int idx = teamAt(gyPage * 6 + r * 3 + c);
  if (idx < 0) return;
  sfxPlay(SFX_TAP);
  if (farmPick[0] == idx) farmPick[0] = -1;       // otra vez: se quita
  else if (farmPick[1] == idx) farmPick[1] = -1;
  else if (farmPick[0] < 0) farmPick[0] = idx;
  else if (farmPick[1] < 0) farmPick[1] = idx;
  else farmPick[1] = idx;                          // ya habia dos: cambia el segundo
}

// ---------- el intento, el final y la liga ----------

static bool gymStartAttempt() {
  if (gyRematch) {
    const VsState snap = gVs;
    if (!vsConsumeCharge(gVs) || !vsSave()) {
      gVs = snap;
      toast(T(S_VS_SAVE_ERR));
      return false;
    }
    return true;
  }
  const bool ok = gyPractice || (gyLeague ? (lgMember > 0 || pet.startLeague(gyRegion)) : pet.startGym(gyRegion, gySel));
  if (!ok) toast(T(S_GYM_TRIED));
  return ok;
}

static bool gymAdvanceLeague() {
  if (!gyLeague || lgMember >= LEAGUE_SIZE - 1) return false;
  ++lgMember;
  return true;
}

static void finishGym(bool won) {
  gyWon = won;
  gyItem = 0xFF;
  gyNewBadge = false;
  gyRewardItem = 0xFF;
  if (gyRematch) {
    sfxPlay(gyWon ? SFX_MEDAL : SFX_TAP);
    gyEndAt = millis();
    gyStage = GY_END;
    Serial.printf("revanche_ginasio r=%u g=%u tier=%u %s\n",
                  gyRegion, gySel, gyRematchTier, gyWon ? "gana" : "pierde");
    return;
  }
  if (!gyPractice && gyWon) {
    if (gyLeague) pet.winLeague(gyRegion, esp_random(), gyItem);  // cada Copa ganada da un premio (los de lider se dieron en cada lucha)
    else {
      gyNewBadge = pet.winGym(gyRegion, gySel, gyItem);
      gyRewardItem = rewardOnGymWin(pet, gyRegion, gySel, gyNewBadge);  // 7.14: solo con la medalla nueva
      rewardNote(gyRewardItem);
    }
  }
  if (!gyPractice) pet.sportsDone(gyWon);  // lo que cansa y alegra luchar (8.21: los de la granja ya no evolucionan solos: icono en la granja)
  sfxPlay(gyWon ? SFX_MEDAL : SFX_TAP);
  gyEndAt = millis();
  gyStage = GY_END;
  Serial.printf("gimnasio r=%u g=%u liga=%d %s medalla=%d regalo=%d\n", gyRegion, gySel, gyLeague, gyWon ? "gana" : "pierde",
                gyNewBadge, gyItem);
}

static void renderGymEnd() {
  uiBg(UI_BG_DAY);
  char t[64];
  if (gyRematch) {
    if (!gyWon) {
      snprintf(t, sizeof(t), T(S_VS_END_LOST_FMT), (unsigned)gyRematchTier);
      gfx->setTextColor(UI_BAR_BAD);
      const int ts = textW(t, 2) <= UI_TEXT_W ? 2 : 1;
      setSize(ts);
      setCur(centerX(t, ts), 84);
      printT(t);
      drawTeamThumbs(gyFoeTeam, 120);
    } else {
      const GymInfo &g = GYMS[gyRegion][gySel];
      if (f10Gym() && gymSdLoad(g.leader.type)) gymSdDraw(g.leader.type, 4, CX - 32, 118, 4);
      else if (gyRegion == 0 && gySel < 8) f10Art(F10_GYM_BADGE[gySel], CX - 32, 118, 4);
      else drawBadge(CX, 150, 40, g.leader.type, true);
      snprintf(t, sizeof(t), T(S_VS_END_WON_FMT), (unsigned)gyRematchTier);
      gfx->setTextColor(UI_BAR_OK);
      const int ts = textW(t, 3) <= UI_TEXT_W ? 3 : 2;
      setSize(ts);
      setCur(centerX(t, ts), 220);
      printT(t);
      if (gyRematchPtsCap) {
        const char *cap = T(S_VS_DAILY_CAP);
        const int cts = textW(cap, 2) <= UI_TEXT_W ? 2 : 1;
        gfx->setTextColor(UI_HINT);
        setSize(cts);
        setCur(centerX(cap, cts), 260);
        printT(cap);
      }
    }
  } else if (!gyWon) {  // con quien se perdio
    gfx->setTextColor(UI_INK);
    setSize(2);
    const char *m = T(gyLeague ? S_LEAGUE_LOST : S_GYM_LOST);
    setCur(centerX(m, 2), 84);
    printT(m);
    drawTeamThumbs(gyFoeTeam, 120);
  } else if (gyLeague) {
    drawBadge(CX, 150, 40, TY_DRAGON, true);
    gfx->setTextColor(0xBC23);  // oro oscuro: se lee sobre el fondo claro
    setSize(3);
    setCur(centerX(T(S_LEAGUE_WON), 3), 220);
    printT(T(S_LEAGUE_WON));
    if (gyRewardsN) {  // 7.14: premios de lider de este intento (el del ultimo, o cuantos)
      if (gyRewardsN == 1) snprintf(t, sizeof(t), T(S_LEADER_PRIZE_WON_FMT), T(ITEM_NAME[gyRewardLast]));
      else snprintf(t, sizeof(t), T(S_LEADER_PRIZES_WON_FMT), (unsigned)gyRewardsN);
      gfx->setTextColor(0xBC23);
      setSize(2);
      setCur(centerX(t, 2), 248);
      printT(t);
    }
    if (gyItem != 0xFF) {  // el premio sorteado de esta Copa
      gfx->setTextColor(UI_BAR_OK);
      setSize(2);
      snprintf(t, sizeof(t), T(S_ALSO_GOT_FMT), T(ITEM_NAME[gyItem]));
      setCur(centerX(t, 2), 270);
      printT(t);
    }
  } else {
    const GymInfo &g = GYMS[gyRegion][gySel];
    if (f10Gym() && gymSdLoad(g.leader.type)) gymSdDraw(g.leader.type, 4, CX - 32, 118, 4);
    else if (gyRegion == 0 && gySel < 8) f10Art(F10_GYM_BADGE[gySel], CX - 32, 118, 4);
    else drawBadge(CX, 150, 40, g.leader.type, true);
    snprintf(t, sizeof(t), T(S_GOT_BADGE_FMT), gymBadgeName(gyRegion, gySel));
    gfx->setTextColor(UI_INK);
    int ts = gyNewBadge && textW(t, 3) <= UI_TEXT_W ? 3 : 2;
    setSize(ts);
    setCur(centerX(t, ts), 220);
    printT(t);
    if (gyRewardItem != 0xFF) {  // 7.14: el premio del lider, junto a la medalla nueva
      snprintf(t, sizeof(t), T(S_LEADER_PRIZE_WON_FMT), T(ITEM_NAME[gyRewardItem]));
      gfx->setTextColor(0xBC23);
      setSize(2);
      setCur(centerX(t, 2), 248);
      printT(t);
    }
    if (gyItem != 0xFF) {
      snprintf(t, sizeof(t), T(S_ALSO_GOT_FMT), T(ITEM_NAME[gyItem]));
      gfx->setTextColor(UI_BAR_OK);
      setSize(2);
      setCur(centerX(t, 2), 270);
      printT(t);
    }
  }
  renderGymBattleRewards();
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_TAP_NEXT), 2), 372);
  printT(T(S_TAP_NEXT));
  drawToast();
}

// consola: la ficha de un gimnasio (k = 8: la liga) para probar, sin requisitos ni premios
void gymsPractice(uint8_t r, uint8_t k) {
  if (r >= REGION_COUNT || k > 8) return;
  hubOpen = gymsOpen = true;
  gyPractice = true;
  gyRematch = false;
  gyMode = k == 8 ? GM_CUP : GM_GYMS;
  gyRegion = r;
  gySel = k;
  gyLeague = k == 8;
  lgMember = 0;
  gyStage = k == 8 ? GY_CUP : GY_DETAIL;
}

// ---------- pantalla, toques y deslizar ----------

void renderGyms() {
  switch (gyStage) {
    case GY_LIST: renderGymList(); break;
    case GY_DETAIL: renderGymDetail(); break;
    case GY_TEAM: renderGymTeam(); break;
    case GY_REPLAY: renderGymReplay(); break;
    case GY_BATTLE: renderGymBattleResult(); break;
    case GY_ROUTES: renderRoutes(); break;
    case GY_CUP: renderCup(); break;
    default: renderGymEnd();
  }
  gfx->flush();
}

void gymsTap(int16_t x, int16_t y) {
  switch (gyStage) {
    case GY_LIST: gymListTap(x, y); break;
    case GY_DETAIL: gymDetailTap(x, y); break;
    case GY_TEAM: gymTeamTap(x, y); break;
    case GY_REPLAY: gymReplayTap(); break;
    case GY_BATTLE: gymBattleResultTap(); break;
    case GY_ROUTES: routesTap(x, y); break;
    case GY_CUP: cupTap(x, y); break;
    default:
      if (millis() - gyEndAt < 1500) break;  // no con un toque que aun llega
      gyRematch = false;
      if (gymOfferEvolve()) break;
      gyStage = gyHome();
  }
}

// en la lista: izquierda/derecha cambia de region (de la primera, a la derecha, se sale);
// en las demas pantallas, a la derecha se vuelve atras
void gymsSwipe(int dir) {
  if (gyStage == GY_REPLAY) {
    if (dir > 0) finishGymReplay();
    return;
  }
  if (gyStage == GY_ROUTES) {
    routesSwipe(dir);
    return;
  }
  if (gyStage == GY_LIST || gyStage == GY_CUP) {
    int r = (int)gyRegion + (dir > 0 ? -1 : 1);
    if (r < 0) { closeGyms(); return; }
    if (r < REGION_COUNT) gyRegion = r;
    return;
  }
  if (dir <= 0) {
    if (gyStage == GY_TEAM && farmPages9() > 1) gyPage = (gyPage + 1) % farmPages9();
    return;
  }
  if (gyStage == GY_DETAIL) { gyRematch = false; gyStage = GY_LIST; }
  else if (gyStage == GY_END) { gyRematch = false; gyStage = gyHome(); }
  else if (gyStage == GY_TEAM && routePicking) { routePicking = false; gyStage = GY_ROUTES; }  // 10.A: sin guardar
  else if (gyStage == GY_TEAM) { gyRematch = false; gyStage = gyMode == GM_CUP ? GY_CUP : GY_DETAIL; }
}

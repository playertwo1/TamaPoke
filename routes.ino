// Rotas (docs/battle/MENU.md; 10.C, docs/battle/fase10/F10-C-ENERGIA.md): una fila por region abierta.
// Tocar la fila lucha ya, con replay, contra los rivales de la ruta (mismas reglas que la ruta automatica:
// nivel del equipo, puntos, entrenamiento, reclutas; 2 de la reserva de Rotas, sin gastar pet.energy).
// El boton AUTO de cada fila enciende o apaga la ruta automatica de esa region (cada 2 h, idle.ino).
// Usa la misma pantalla de luchas que los gimnasios.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal; va despues de idle.ino y
// gyms*.ino, de los que usa idleBuildPet, idleApply y el replay)

#define RT_Y0 84
#define RT_STEP 56
#define RT_H 50
#define RT_PER_PAGE 6
#define RT_AUTO_W 96
#define RT_MORE_W 44  // 10.B: el boton ">" (lista de rutas)

#define RT_MARK_STEP 31  // paso entre las 10 marcas de la trilla (FASE6-MAPA.md)

static uint8_t routeHave = 1;   // cuantos del equipo hay (el tamaño de la lucha de la trilla depende de ello)
static uint8_t routeTeamMiss = 0;  // 10.A: ranuras elegidas cuya ficha ya no esta
static uint8_t routeAvgLv = 1;   // 10.B: nivel medio del equipo (las faixas piden uno)
static int8_t routeSub = -1;     // 10.B: region cuya lista de rutas esta abierta (-1 = la lista de regiones)
static uint8_t routeFoeLv = 1;  // nivel de los rivales de ahora (leer el equipo toca la SD: solo al abrir y tras luchar)

#define RT_TEAM_Y 40
#define RT_TEAM_W 168
#define RT_TEAM_H 30
#define RT_VS_Y 408
#define RT_VS_H 36

// 10.C: por que nao pode lutar nas Rotas agora (usa a reserva de Rotas, nao pet.energy < 15)
const char *routesBlocked() {
  if (pet.vacant || pet.isEgg()) return T(S_NO_PARTNER);
  if (pet.sleeping) return T(S_ASLEEP);
  if (pet.sick) return T(S_SICK);
  if (pet.evolving()) return T(S_EVOLVING);
  if (pet.questAway()) return T(S_AWAY);
  return nullptr;
}

static void routeToastNoEnergy() {
  energyToastLack(false, ENERGY_ROUTE_FIGHT_COST);
}

// 10.C: badge de energia de Rotas no topo direito (saldo n/20 + proxima recarga), simetrica ao botao de time
#define RT_EN_W 150
#define RT_EN_H 48
static void routesDrawEnergyBadge(int y) {
  energySync();
  const int x = SCR_W - UI_M - RT_EN_W;
  const bool low = !energyCanSpend(gEnergy.routes, ENERGY_ROUTE_FIGHT_COST);
  const bool full = gEnergy.routes.cur >= gEnergy.routes.cap;
  gfx->fillRoundRect(x, y, RT_EN_W, RT_EN_H, 10, UI_WHITE);
  gfx->drawRoundRect(x, y, RT_EN_W, RT_EN_H, 10, low ? UI_BAR_BAD : UI_TRACK);
  char bal[16];
  snprintf(bal, sizeof(bal), "%u/%u", (unsigned)gEnergy.routes.cur, (unsigned)gEnergy.routes.cap);
  const int bw = 28 + textW(bal, 2);
  const int bx = x + (RT_EN_W - bw) / 2;
  f10Art(F10_ENERGY[low ? 0 : 1], bx, y + 2);
  gfx->setTextColor(low ? UI_BAR_BAD : UI_INK);
  setSize(2);
  setCur(bx + 28, y + 6);
  printT(bal);
  char nx[24];
  if (full) {
    snprintf(nx, sizeof(nx), "%s", T(S_EN_FULL));
  } else {
    char tm[16];
    energyFormatNext(tm, sizeof(tm), energyPoolNextSecs(false));
    snprintf(nx, sizeof(nx), T(S_EN_NEXT_FMT), (unsigned)gEnergy.routes.regen, tm);
  }
  const int ns = textW(nx, 2) <= RT_EN_W - 8 ? 2 : 1;
  gfx->setTextColor(full ? UI_BAR_OK : UI_HINT);
  setSize(ns);
  setCur(x + (RT_EN_W - textW(nx, ns)) / 2, y + (ns == 2 ? 27 : 31));
  printT(nx);
}

static void routesRefresh() {
  IdlePet p;
  idleBuildPet(p);
  routeFoeLv = idleFoeLevel(p, gIdle);
  routeAvgLv = idleTeamLevel(p);
  routeHave = 0;
  for (int i = 0; i < 3; ++i) routeHave += p.team[i].dex >= 1;
  routeTeamMiss = p.teamMissing;
}

void openRoutes() {
  if (pet.ceremony) return;
  gymsOpen = true;
  gyPractice = false;
  gyLeague = false;
  gyMode = GM_ROUTES;
  gyStage = GY_ROUTES;
  gyPage = 0;
  routeSub = (pet.unlockedRegions() <= 1) ? 0 : -1;
  energySync();
  routesRefresh();
}

// la trilla de la region r: una marca por nodo (F10-H.3: arte por tipo y estado; el item, un rombo de codigo).
// Anillo = el nodo de ahora.
static void routesDrawTrail(int x0, int cy, uint8_t r, bool locked) {
  uint8_t lay[TRAIL_LEN];
  trailLayout(r, trailLap(gIdle, r), lay);
  const uint8_t cur = trailNode(gIdle, r);
  for (int i = 0; i < TRAIL_LEN; i++) {
    const int cx = x0 + i * RT_MARK_STEP;
    const int st = locked || i > cur ? 0 : i == cur ? 1 : 2;  // pendiente, actual, hecho
    const int kind = lay[i] == NODE_WILD ? 0 : lay[i] == NODE_LEADER ? 2 : lay[i] == NODE_ITEM ? -1 : 1;
    if (kind >= 0) f10Art(F10_MARK[kind * 3 + st], cx - 8, cy - 8);
    else if (lay[i] == NODE_ITEM) f10Art(F10_ITEM_MARK[st], cx - 8, cy - 8);
    if (i == cur && !locked) gfx->drawCircle(cx, cy, 10, UI_INK);
  }
}

// ---------- 10.B: la lista de rutas de una region (faixas de nivel -> varias rutas) ----------
#define RL_HDR0 74
#define RL_HDR1 242
#define RL_CARD0 96
#define RL_CARD1 264
#define RL_CARD_STEP 48
#define RL_CARD_H 44

static int routeCardY(uint8_t band, int k) { return (band ? RL_CARD1 : RL_CARD0) + k * RL_CARD_STEP; }

static const char *routeName(const RouteDef *d) { return T((StrId)(S_RN_0 + d->nameIdx)); }

static uint8_t routeNodeOf(const RouteDef *d) {
  return routeIsLegacy(d->id) ? trailNode(gIdle, d->region) : (uint8_t)(gRouteProg.trail[d->id - ROUTE_ID_EXTRA] & 15);
}
static uint8_t routeLapOf(const RouteDef *d) {
  return routeIsLegacy(d->id) ? trailLap(gIdle, d->region) : (uint8_t)(gRouteProg.trail[d->id - ROUTE_ID_EXTRA] >> 4);
}

static void routesDrawTeamButton(int y) {  // 10.A: boton del equipo (automatico o elegido)
  const bool man = rtIsManual(routeTeamDex);
  const char *tl = T(man ? S_RT_TEAM_SET : S_RT_TEAM_AUTO);
  gfx->fillRoundRect(UI_M, y, RT_TEAM_W, RT_TEAM_H, 10, routeTeamMiss ? UI_BAR_WARN : man ? UI_BAR_OK : UI_WHITE);
  if (!man && !routeTeamMiss) gfx->drawRoundRect(UI_M, y, RT_TEAM_W, RT_TEAM_H, 10, UI_TRACK);
  gfx->setTextColor(man || routeTeamMiss ? UI_WHITE : UI_HINT);
  f10Art(F10_TEAM[man ? 1 : 0], UI_M + 4, y + 3);
  const int ts = textW(tl, 2) <= RT_TEAM_W - 36 ? 2 : 1;
  setSize(ts);
  setCur(UI_M + 30 + (RT_TEAM_W - 32 - textW(tl, ts)) / 2, y + (ts == 2 ? 7 : 11));
  printT(tl);
}

// 11.C: a faixa do surto (aviso ou ativo) no pe da tela; false = sem surto, quem chama desenha a dica de sempre
static bool routesDrawOutbreak(int y) {
  char t[64];
  if (!obBanner(t, sizeof(t))) return false;
  const bool on = obPhase(gOb, obNow()) == OB_ACTIVE;
  gfx->fillRoundRect(UI_M, y, UI_TEXT_W, 24, 8, on ? UI_BAR_OK : UI_BAR_WARN);
  const int ts = textW(t, 2) <= UI_TEXT_W - 12 ? 2 : 1;
  gfx->setTextColor(on ? UI_WHITE : UI_INK);
  setSize(ts);
  setCur(centerX(t, ts), y + (24 - ts * 8) / 2);
  printT(t);
  return true;
}

static void renderRouteList() {
  const uint8_t r = (uint8_t)routeSub;
  bool art = false;
  art = f10Bg(f10RegionBg(r));  // si falta el fondo en la SD, f10Bg dibuja el fondo diurno
  if (art) f10Pill(CX, 28, textW(T((StrId)(S_REGION_1 + r)), 3), 36);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T((StrId)(S_REGION_1 + r)), 3), 34);
  printT(T((StrId)(S_REGION_1 + r)));
  routesDrawTeamButton(RT_TEAM_Y);
  routesDrawEnergyBadge(22);
  const uint8_t liveWx = battleWxLive();
  const uint8_t wx = liveWx != BW_NONE ? liveWx : dpRegionWx(r, obNow() / 86400u);
  const StrId wxStr = wx == BW_SUN ? S_RWX_SUN : wx == BW_RAIN ? S_RWX_RAIN : wx == BW_SNOW ? S_RWX_SNOW
                    : wx == BW_STORM ? S_RWX_STORM : STR_COUNT;
  char dpw[40];
  if (wxStr != STR_COUNT) snprintf(dpw, sizeof(dpw), "%s - %s", T((StrId)(S_DP_0 + obDaypart())), T(wxStr));
  else snprintf(dpw, sizeof(dpw), "%s", T((StrId)(S_DP_0 + obDaypart())));
  const int dpX = SCR_W - UI_M - 4 - textW(dpw, 2);  // na linha da "Faixa 1", a direita
  if (art) f10Pill(dpX + textW(dpw, 2) / 2, RL_HDR0 - 3, textW(dpw, 2), 22);
  gfx->setTextColor(art ? UI_INK : UI_HINT);
  setSize(2);
  setCur(dpX, RL_HDR0);
  printT(dpw);
  const bool bloqueado = routesBlocked() != nullptr;
  for (uint8_t b = 0; b < ROUTE_BANDS; b++) {
    char hd[32];
    snprintf(hd, sizeof(hd), T(S_RT_BAND_FMT), (int)b + 1, (int)routeBandMinLv(b));
    if (art) f10Pill(UI_M + 4 + textW(hd, 2) / 2, (b ? RL_HDR1 : RL_HDR0) - 3, textW(hd, 2), 22);
    gfx->setTextColor(art ? UI_INK : UI_HINT);
    setSize(2);
    setCur(UI_M + 4, b ? RL_HDR1 : RL_HDR0);
    printT(hd);
    for (int k = 0; k < ROUTE_PER_BAND; k++) {
      const RouteDef *d = routeAt(r, b, k);
      if (!d) break;
      const int y = routeCardY(b, k);
      const bool lock = routeAvgLv < routeBandMinLv(b);
      gfx->fillRoundRect(UI_M, y, UI_TEXT_W, RL_CARD_H, 12, lock || bloqueado ? UI_TRACK : UI_WHITE);
      const int ter = f10Terrain(d->biome);
      if (ter >= 0 && !lock && !bloqueado) f10Strip(F10_STRIP[ter], UI_M, y, UI_TEXT_W, RL_CARD_H, 12);
      gfx->drawRoundRect(UI_M, y, UI_TEXT_W, RL_CARD_H, 12, UI_TRACK);
      if (lock) f10Art(F10_LOCK[0], UI_M + 12, y + 10);
      else if (ter >= 0) f10Art(F10_TERRAIN[ter], UI_M + 8, y + 6);
      const int tx = UI_M + (lock || ter >= 0 ? 48 : 12);
      gfx->setTextColor(lock || bloqueado ? UI_HINT : UI_INK);
      setSize(2);
      setCur(tx, y + 4);
      printT(routeName(d));
      char pr[24];
      snprintf(pr, sizeof(pr), T(S_RT_NODE_FMT), (unsigned)routeNodeOf(d) + 1u, (unsigned)routeLapOf(d));
      gfx->setTextColor(UI_HINT);
      setCur(SCR_W - UI_M - 12 - textW(pr, 2), y + 4);
      printT(pr);
      char l2[48];
      if (lock) snprintf(l2, sizeof(l2), T(S_RT_LOCK_FMT), (int)routeBandMinLv(b));
      else if (d->favItem >= 0)
        snprintf(l2, sizeof(l2), "%s  +%s", T((StrId)(S_BIOME_0 + d->biome)), T((StrId)(S_ITEM_CANDY + d->favItem)));
      else snprintf(l2, sizeof(l2), "%s", T(d->biome >= 0 ? (StrId)(S_BIOME_0 + d->biome) : S_BIOME_ANY));
      gfx->setTextColor(lock ? UI_BAR_WARN : UI_HINT);
      setSize(1);
      setCur(tx, y + 28);
      printT(l2);
    }
  }
  const uint8_t nextTier = vsNextTier(vsRouteWins(gVs, r));
  const bool vsRdy = vsReady(gVs);
  const bool vsGreen = vsRdy && vsRegionUnlocked(r) && !bloqueado;
  char vst[40];
  if (vsRdy) snprintf(vst, sizeof(vst), T(S_VS_READY_FMT), (unsigned)nextTier);
  else snprintf(vst, sizeof(vst), T(S_VS_CHARGE_FMT), (unsigned)gVs.steps, (unsigned)nextTier);
  gfx->fillRoundRect(UI_M, RT_VS_Y, UI_TEXT_W, RT_VS_H, 10, vsGreen ? UI_BAR_OK : UI_TRACK);
  if (!vsGreen) gfx->drawRoundRect(UI_M, RT_VS_Y, UI_TEXT_W, RT_VS_H, 10, UI_HINT);
  gfx->setTextColor(vsGreen ? UI_WHITE : UI_HINT);
  const int vts = textW(vst, 2) <= UI_TEXT_W - 16 ? 2 : 1;
  setSize(vts);
  setCur(centerX(vst, vts), RT_VS_Y + (RT_VS_H - vts * 8) / 2);
  printT(vst);
  char rc[32];
  snprintf(rc, sizeof(rc), T(S_EN_ROUTE_COST_FMT), (unsigned)ENERGY_ROUTE_FIGHT_COST);
  if (gOb.region == r && routesDrawOutbreak(448)) { drawToast(); return; }
  const char *h = T(S_RT_SUB_HINT);
  if (art) f10Pill(CX, 447, UI_TEXT_W - 16, 14);
  gfx->setTextColor(UI_INK);
  setSize(1);
  setCur(UI_M, 450);
  printT(rc);
  gfx->setTextColor(UI_HINT);
  setCur(SCR_W - UI_M - textW(h, 1), 450);
  printT(h);
  drawToast();
}

static int routesPages() { return (pet.unlockedRegions() + RT_PER_PAGE - 1) / RT_PER_PAGE; }

static void renderRoutes() {
  if (routeSub >= 0) { renderRouteList(); return; }
  uiBg(UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_ROUTES_TITLE), 3), 34);
  printT(T(S_ROUTES_TITLE));
  const bool bloqueado = routesBlocked() != nullptr;
  const int n = pet.unlockedRegions();
  routesDrawTeamButton(RT_TEAM_Y);
  routesDrawEnergyBadge(28);
  const char *dp = T((StrId)(S_DP_0 + obDaypart()));
  const int dpGap = (SCR_W - UI_M - RT_EN_W) - (UI_M + RT_TEAM_W) - 8;
  const int dps = textW(dp, 2) <= dpGap ? 2 : 1;
  gfx->setTextColor(UI_HINT);
  setSize(dps);
  setCur(centerX(dp, dps), 64);
  printT(dp);
  const uint8_t obPh = obPhase(gOb, obNow());
  int vsW = UI_TEXT_W;
  if (routesPages() > 1) {
    char pg[12];
    snprintf(pg, sizeof(pg), "%u/%u", (unsigned)gyPage + 1, (unsigned)routesPages());
    const int pw = textW(pg, 2);
    vsW = UI_TEXT_W - pw - 8;
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(SCR_W - UI_M - pw, 421);
    printT(pg);
  }
  const bool vsRdy = vsReady(gVs);
  char vst[48];
  if (vsRdy) snprintf(vst, sizeof(vst), "%s", T(S_VS_RT_LIST_READY));
  else snprintf(vst, sizeof(vst), T(S_VS_LIST_CHARGE_FMT), (unsigned)gVs.steps);
  gfx->fillRoundRect(UI_M, 418, vsW, 22, 8, vsRdy ? UI_BAR_OK : UI_TRACK);
  gfx->setTextColor(vsRdy ? UI_WHITE : UI_HINT);
  const int vts = textW(vst, 2) <= vsW - 12 ? 2 : 1;
  setSize(vts);
  setCur(UI_M + (vsW - textW(vst, vts)) / 2, 418 + (22 - vts * 8) / 2);
  printT(vst);
  for (int i = 0; i < RT_PER_PAGE; i++) {
    const int r = gyPage * RT_PER_PAGE + i;
    if (r >= n) break;
    const int y = RT_Y0 + i * RT_STEP;
    const bool multi = routeCount((uint8_t)r) > 1;  // 10.B: tiene varias rutas: boton ">" al lado de AUTO
    const int autoW = multi ? RT_AUTO_W - 16 : RT_AUTO_W;
    const int wFight = UI_TEXT_W - autoW - 6 - (multi ? RT_MORE_W + 6 : 0);
    gfx->fillRoundRect(UI_M, y, wFight, RT_H, 12, bloqueado ? UI_TRACK : UI_WHITE);
    gfx->drawRoundRect(UI_M, y, wFight, RT_H, 12, (obPh == OB_ACTIVE && gOb.region == (uint8_t)r) ? UI_BAR_OK : UI_TRACK);
    char t[48];
    snprintf(t, sizeof(t), T(S_ROUTE_ROW_FMT), T((StrId)(S_REGION_1 + r)), (unsigned)routeFoeLv);
    const unsigned sz = idleTrailSize((uint8_t)r, trailLap(gIdle, (uint8_t)r), routeHave);
    if (sz && sz < 3) snprintf(t + strlen(t), sizeof(t) - strlen(t), " %uv%u", sz, sz);  // la trilla de inicio: 1v1, 2v2
    gfx->setTextColor(bloqueado ? UI_HINT : UI_INK);
    const int ts = textW(t, 2) <= wFight - 24 ? 2 : 1;
    setSize(ts);
    setCur(UI_M + 14, y + (ts == 2 ? 5 : 9));
    printT(t);
    routesDrawTrail(UI_M + (wFight - 9 * RT_MARK_STEP) / 2, y + 36, (uint8_t)r, bloqueado);
    const bool on = idleRouteRegion() == r;  // la automatica de esta region
    const int xa = SCR_W - UI_M - autoW;
    gfx->fillRoundRect(xa, y, autoW, RT_H, 12, on ? UI_BAR_OK : UI_WHITE);
    if (!on) gfx->drawRoundRect(xa, y, autoW, RT_H, 12, UI_TRACK);
    gfx->setTextColor(on ? UI_WHITE : UI_HINT);
    setSize(2);
    setCur(xa + (autoW - textW(T(S_ROUTE_AUTO), 2)) / 2, y + 17);
    printT(T(S_ROUTE_AUTO));
    if (multi) {  // 10.B
      const int xm = xa - 6 - RT_MORE_W;
      gfx->fillRoundRect(xm, y, RT_MORE_W, RT_H, 12, UI_BAR_WARN);
      gfx->setTextColor(UI_WHITE);
      setSize(3);
      setCur(xm + (RT_MORE_W - textW(">", 3)) / 2, y + 13);
      printT(">");
    }
  }
  if (routesDrawOutbreak(444)) { drawToast(); return; }
  gfx->setTextColor(UI_HINT);
  const char *h = T(S_ROUTES_HINT);
  const int hs = textW(h, 2) <= UI_TEXT_W ? 2 : 1;
  setSize(hs);
  setCur(centerX(h, hs), 444);
  printT(h);
  drawToast();
}

static void routesFillXpUi(const IdlePet &p, uint8_t lvBefore[3], uint8_t mask, uint32_t xpEach) {
  gyXpEach = xpEach;  // lo que mostrara el resultado (idleApply pone los contadores a cero)
  for (int i = 0; i < 3; ++i) {
    uint32_t into = 0, span = 0;
    xpProgress(p.curve[i], p.xp[i], into, span);
    gyXpLvBefore[i] = lvBefore[i];
    const bool in = (mask >> i) & 1;  // solo los que lucharon (1v1 / 2v2)
    if (!in) lvBefore[i] = 0;
    gyXpLvAfter[i] = lvBefore[i] ? (uint8_t)p.levels[i] : 0;
    gyXpPct[i] = span ? (uint8_t)(100 * into / span) : 100;
    gyXpDexOf[i] = p.team[i].dex;
    memset(gyXpDelta[i], 0, sizeof(gyXpDelta[i]));
    gyXpNewN[i] = 0;
    if (lvBefore[i] && p.levels[i] > lvBefore[i]) {  // 8.8: golpes nuevos de la subida (tambien los anota para la ficha)
      BMoveId nm[40];
      gyXpNewN[i] = battleNoteNewMoves(p.team[i].dex, lvBefore[i], p.levels[i], nm);
      memcpy(gyXpNew[i], nm, sizeof(gyXpNew[i]));
    }
    if (lvBefore[i] && p.levels[i] > lvBefore[i]) {  // lo que cambia con los niveles que subio (la misma cuenta de las luchas)
      uint16_t a[5], b[5];
      const int hpA = battleStatsOf(p.team[i], lvBefore[i], a), hpB = battleStatsOf(p.team[i], p.levels[i], b);
      gyXpDelta[i][0] = hpB - hpA;
      for (int k = 0; k < 5; ++k) gyXpDelta[i][1 + k] = (int)b[k] - (int)a[k];
    }
  }
}

// 11.B: revanche por passos (Buscador / Vs. Seeker) contra treinador regional em 5 niveis crescentes.
// Nunca debita gEnergy.routes, pet.energy, mealKind, battleKit, gIdle.trail ou gRouteProg, nem recruta.
static void routeRematch(uint8_t region) {
  const char *why = routesBlocked();
  if (why) { toast(why); return; }
  if (region >= pet.unlockedRegions()) return;
  if (!vsRegionUnlocked(region)) { toast(T(S_VS_ROUTE_LOCKED)); return; }
  if (!vsReady(gVs)) {
    static char msg[32];
    snprintf(msg, sizeof(msg), T(S_VS_NEED_STEPS_FMT), (unsigned)vsStepsLeft(gVs));
    toast(msg);
    return;
  }
  energySync();
  const uint32_t now = energyClockNow();
  IdlePet p;
  idleBuildPet(p);
  if (p.team[0].dex < 1) { toast(T(S_NO_PARTNER)); return; }
  const VsState vsSnap = gVs;
  if (!vsConsumeCharge(gVs) || !vsSave()) {
    gVs = vsSnap;
    toast(T(S_VS_SAVE_ERR));
    return;
  }
  const uint8_t tier = vsNextTier(vsRouteWins(gVs, region));
  const uint8_t teamAvg = idleTeamLevel(p);
  const uint8_t avgTr = idleFoeTraining(p);
  const uint8_t foeLv = vsRouteFoeLevel(teamAvg, tier);
  const uint8_t foeGenes = vsRouteFoeGenes(tier);
  const uint8_t foeTr = vsRouteFoeTrain(avgTr, tier);
  const uint32_t seed = esp_random();
  int16_t foes[3] = {};
  idleTrainer(region, seed, foes);
  Athlete rivals[3];
  for (int i = 0; i < 3; ++i) {
    rivals[i] = athleteOf(foes[i]);
    rivals[i].geneAtk = rivals[i].geneDef = rivals[i].geneSpe = foeGenes;
    rivals[i].trAtk = rivals[i].trDef = rivals[i].trSpe = foeTr;
  }
  Athlete side[3] = {};
  uint16_t sideLv[3] = {1, 1, 1};
  uint8_t sideBond[3] = {};
  uint8_t lvBefore[3] = {};
  for (int i = 0; i < 3; ++i) {
    if (p.team[i].dex < 1) continue;
    side[i] = p.team[i];
    side[i].kit = 0;
    sideLv[i] = p.levels[i];
    sideBond[i] = p.bonds[i];
    lvBefore[i] = (uint8_t)p.levels[i];
  }
  const uint8_t diff = idleDifficultyFor(region, gIdle.routeLv);
  battleGymInit(gyBattleState, side, sideLv, sideBond, foes, diff, idleHash(seed + 1), foeLv, rivals, nullptr,
                battleWxLive(), true, true);
  gyBattleLog.n = 0;
  gyBattleLog.overflow = false;
  battleRun(gyBattleState, gyBattleLog);
  const bool won = gyBattleState.winner == 0;
  uint8_t pts = 0;
  bool xpOk = false;
  uint8_t tierFought = tier;
  vsApplyResult(gVs, false, region, 0, won, now, &pts, &xpOk, &tierFought);
  vsSave();
  IdleFight f = {};
  f.fought = true;
  f.won = won;
  f.mask = idleFightMask(p, 3);
  if (xpOk) idleGiveXp(p, f, (uint32_t)foeLv, XPK_ROUTE);
  routesFillXpUi(p, lvBefore, f.mask, f.xp);
  gyEvoFrom = gyEvoTo = 0;
  idleApply(p, pts);
  pet.flushSave();
  gyMode = GM_ROUTES;
  gyLeague = false;
  gyRewardPts = pts;
  memset(gyRouteTrain, 0, sizeof(gyRouteTrain));
  gyRouteRecruit = 0;
  gyRouteBonus = false;
  gyRouteItem = -1;
  gyRouteItem2 = -1;
  gyRouteNote = 0;
  snprintf(gyFoeTitle, sizeof(gyFoeTitle), "%s - R%u", T((StrId)(S_REGION_1 + region)), (unsigned)tierFought);
  gymBattleBegin(nullptr);
  Serial.printf("revanche_rota: region=%u tier=%u nv=%u %s pts=%u xp=%lu\n", region, (unsigned)tierFought,
                (unsigned)foeLv, won ? "gana" : "pierde", (unsigned)pts, (unsigned long)f.xp);
  routesRefresh();
}

// una lucha facil ya, en la region r: lo mismo que una de la ruta automatica (idleFightRun), pero con el
// replay en pantalla. Orden de grabacion: ficha en la SD (recluta) -> energia -> tpidle -> tpteam -> el pet.
static void routeFight(uint8_t region, uint8_t routeId = 0xFF) {
  const char *why = routesBlocked();
  if (why) { toast(why); return; }
  if (region >= pet.unlockedRegions()) return;
  const RouteDef *rd = routeId != 0xFF && !routeIsLegacy(routeId) ? routeById(routeId) : nullptr;
  if (routeId != 0xFF && !routeIsLegacy(routeId) && (!rd || rd->region != region)) return;
  if (rd && routeAvgLv < routeBandMinLv(rd->band)) {  // 10.B: la faixa aun esta cerrada
    static char lk[32];
    snprintf(lk, sizeof(lk), T(S_RT_LOCK_FMT), (int)routeBandMinLv(rd->band));
    toast(lk);
    return;
  }
  energySync();
  const uint32_t now = energyClockNow();
  IdlePet p;
  idleBuildPet(p);
  if (p.team[0].dex < 1) { toast(T(S_NO_PARTNER)); return; }
  // 10.C: valida saldo de Rotas antes de consumir kit/comida ou avancar trilha
  if (!energyCanSpend(gEnergy.routes, ENERGY_ROUTE_FIGHT_COST)) {
    routeToastNoEnergy();
    return;
  }
  p.wxFixed = battleWxLive();  // "Luchar ya": solo el clima en vivo (sin datos de hace 4 h = sin clima), no el ultimo conocido
  p.mealKind = pet.mealKind;  // la comida de la cocina vale para esta lucha (la automatica nunca la usa)
  p.mealPct = pet.mealPct;
  idleRollDay(gIdle, now);  // el tope de treino del dia es el mismo que el de la automatica
  IdleState s = gIdle;
  const uint8_t kit = pet.takeBattleKit();  // bayas y ataque X: solo en "Luchar ya" (D11)
  p.team[0].kit = kit;
  uint8_t lvBefore[3];
  for (int i = 0; i < 3; ++i) lvBefore[i] = p.team[i].dex >= 1 ? (uint8_t)p.levels[i] : 0;
  const bool wasFull = gEnergy.routes.cur >= gEnergy.routes.cap;
  const EnergyPool enSnap = gEnergy.routes;
  const RouteProg rpSnap = gRouteProg;
  const IdleFight f = idleFightRun(s, p, gEnergy.routes, region, now, esp_random(), gyBattleState, gyBattleLog, true, routeId, &gRouteProg);
  if (!f.fought) { pet.returnBattleKit(kit); routeToastNoEnergy(); return; }
  energyNoteSpend(false, wasFull);
  // 10.C: persiste a reserva antes de consolidar a luta; se falhar, desfaz sem cobrar nem avancar
  if (!energySave()) {
    gEnergy.routes = enSnap;
    gRouteProg = rpSnap;
    pet.returnBattleKit(kit);
    toast(T(S_EN_SAVE_ERR));
    return;
  }
  if (pet.mealKind) {  // se gasto en esta lucha
    pet.mealKind = pet.mealPct = 0;
    pet.markDirty();
  }
  // lo que comparte con la automatica; la region, la agenda, el contador del dia y el relato no se tocan
  gIdle.routeLv = s.routeLv;
  gIdle.trail[region] = s.trail[region];  // el nodo (y la vuelta) de ESTA region; las otras no se tocan
  memcpy(gIdle.itemDone, s.itemDone, sizeof(gIdle.itemDone));
  gIdle.streak = s.streak;
  gIdle.trainRot = s.trainRot;
  gIdle.trainToday = s.trainToday;
  teamCommitRecruits(p, now);  // un recluta, a la granja (SD) antes de grabar nada
  idleSave();                  // tpidle...
  teamSave();                  // ...luego tpteam...
  routesFillXpUi(p, lvBefore, f.mask, f.xp);
  if (f.won && vsMarkRouteBeat(gVs, region)) vsSave();
  gyEvoFrom = gyEvoTo = 0;
  idleApply(p, f.points);      // energia, entrenamiento, puntos y XP al pet y a la granja
  pet.flushSave();             // ...y por ultimo el pet
  gyMode = GM_ROUTES;
  gyLeague = false;
  gyRewardPts = f.points;
  memset(gyRouteTrain, 0, sizeof(gyRouteTrain));
  if (f.trainStat >= 0) gyRouteTrain[f.trainStat] = 1;
  gyRouteRecruit = f.recruit;
  gyRouteBonus = f.obBonus;
  gyRouteItem = f.itemKind >= 0 ? (int16_t)IDLE_ITEM_ID[f.itemKind] : -1;
  gyRouteItem2 = f.itemKind2 >= 0 ? (int16_t)IDLE_ITEM_ID[f.itemKind2] : -1;
  if (f.egg) {  // el ovo garantido de la trilla de inicio se anota como un objeto mas
    if (gyRouteItem >= 0) gyRouteItem2 = gyRouteItem;
    gyRouteItem = ITEM_EGG_COMMON;
  }
  gyRouteNote = f.node == NODE_LEADER && f.won ? 1 : f.won ? 0 : 2;  // lider vencido / volta ao nodo 1
  snprintf(gyFoeTitle, sizeof(gyFoeTitle), "%s - %s", rd ? routeName(rd) : T((StrId)(S_REGION_1 + region)),
           T((StrId)(S_TRAIL_NODE_TRAINER + f.node)));
  gymBattleBegin(nullptr);
  Serial.printf("rota: region=%u ruta=%u nv=%u %s pts=%u energia=%u/%u\n", region, rd ? rd->id : region, routeFoeLv,
                f.won ? "gana" : "pierde", f.points, (unsigned)gEnergy.routes.cur, (unsigned)gEnergy.routes.cap);
  routesRefresh();
}

static void routesTap(int16_t x, int16_t y) {
  if (x >= UI_M && x < UI_M + RT_TEAM_W && y >= RT_TEAM_Y && y < RT_TEAM_Y + RT_TEAM_H) {  // 10.A: elegir el equipo
    sfxPlay(SFX_TAP);
    openRouteTeamPicker();
    return;
  }
  if (routeSub >= 0) {  // 10.B: la lista de rutas de la region
    for (uint8_t b = 0; b < ROUTE_BANDS; b++)
      for (int k = 0; k < ROUTE_PER_BAND; k++) {
        const RouteDef *d = routeAt((uint8_t)routeSub, b, k);
        const int cy = routeCardY(b, k);
        if (d && x >= UI_M && x < SCR_W - UI_M && y >= cy && y < cy + RL_CARD_H) {
          sfxPlay(SFX_TAP);
          routeFight(d->region, d->id);
          return;
        }
      }
    if (x >= UI_M && x < SCR_W - UI_M && y >= RT_VS_Y && y < RT_VS_Y + RT_VS_H) {
      sfxPlay(SFX_TAP);
      routeRematch((uint8_t)routeSub);
      return;
    }
    return;
  }
  if (y < RT_Y0 || x < UI_M || x >= SCR_W - UI_M) return;
  const int i = (y - RT_Y0) / RT_STEP;
  if (i >= RT_PER_PAGE || (y - RT_Y0) % RT_STEP >= RT_H) return;
  const int r = gyPage * RT_PER_PAGE + i;
  if (r >= pet.unlockedRegions()) return;
  const bool multi = routeCount((uint8_t)r) > 1;
  const int autoW = multi ? RT_AUTO_W - 16 : RT_AUTO_W;
  if (x >= SCR_W - UI_M - autoW) {  // AUTO: enciende o apaga la ruta automatica de esa region
    if (idleToggleRoute(r)) sfxPlay(SFX_TAP);
    routesRefresh();
    return;
  }
  sfxPlay(SFX_TAP);
  if (multi) {  // 10.B: qualquer ponto da faixa abre a lista de rutas da regiao
    routeSub = (int8_t)r;
    return;
  }
  routeFight(r);
}

static void routesSwipe(int dir) {
  if (routeSub >= 0) {  // 10.B: de la lista de rutas a la de regiones (ou sai direto se so ha 1 regiao)
    if (pet.unlockedRegions() <= 1) {
      if (dir > 0) closeGyms();
    } else {
      routeSub = -1;
    }
    return;
  }
  if (dir > 0) {
    if (gyPage > 0) gyPage--;
    else closeGyms();
  } else if (gyPage + 1 < routesPages()) {
    gyPage++;
  }
}

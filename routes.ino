// Rotas (docs/battle/MENU.md): una fila por region abierta. Tocar la fila lucha ya, con replay, contra
// los rivales faciles de la ruta (mismas reglas que la ruta automatica: nivel del equipo, puntos,
// entrenamiento, reclutas; 10 de energia). El boton AUTO de cada fila enciende o apaga la ruta
// automatica de esa region (cada 2 h, idle.ino). Usa la misma pantalla de luchas que los gimnasios.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal; va despues de idle.ino y
// gyms*.ino, de los que usa idleBuildPet, idleApply y el replay)

#define RT_Y0 84
#define RT_STEP 56
#define RT_H 50
#define RT_PER_PAGE 6
#define RT_AUTO_W 96

static uint8_t routeFoeLv = 1;  // nivel de los rivales de ahora (leer el equipo toca la SD: solo al abrir y tras luchar)

static void routesRefresh() {
  IdlePet p;
  idleBuildPet(p);
  routeFoeLv = idleFoeLevel(p, gIdle);
}

void openRoutes() {
  if (pet.ceremony) return;
  gymsOpen = true;
  gyPractice = false;
  gyLeague = false;
  gyMode = GM_ROUTES;
  gyStage = GY_ROUTES;
  gyPage = 0;
  routesRefresh();
}

static int routesPages() { return (pet.unlockedRegions() + RT_PER_PAGE - 1) / RT_PER_PAGE; }

static void renderRoutes() {
  uiBg(UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_ROUTES_TITLE), 3), 34);
  printT(T(S_ROUTES_TITLE));
  const bool bloqueado = sportsBlocked() != nullptr;
  const int n = pet.unlockedRegions();
  if (routesPages() > 1) {
    char pg[12];
    snprintf(pg, sizeof(pg), "%u/%u", (unsigned)gyPage + 1, (unsigned)routesPages());
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(SCR_W - UI_M - textW(pg, 2), 44);
    printT(pg);
  }
  for (int i = 0; i < RT_PER_PAGE; i++) {
    const int r = gyPage * RT_PER_PAGE + i;
    if (r >= n) break;
    const int y = RT_Y0 + i * RT_STEP;
    const int wFight = UI_TEXT_W - RT_AUTO_W - 6;
    gfx->fillRoundRect(UI_M, y, wFight, RT_H, 12, bloqueado ? UI_TRACK : UI_WHITE);
    gfx->drawRoundRect(UI_M, y, wFight, RT_H, 12, UI_TRACK);
    char t[48];
    snprintf(t, sizeof(t), T(S_ROUTE_ROW_FMT), T((StrId)(S_REGION_1 + r)), (unsigned)routeFoeLv);
    gfx->setTextColor(bloqueado ? UI_HINT : UI_INK);
    const int ts = textW(t, 2) <= wFight - 24 ? 2 : 1;
    setSize(ts);
    setCur(UI_M + 14, y + (ts == 2 ? 17 : 21));
    printT(t);
    const bool on = idleRouteRegion() == r;  // la automatica de esta region
    const int xa = SCR_W - UI_M - RT_AUTO_W;
    gfx->fillRoundRect(xa, y, RT_AUTO_W, RT_H, 12, on ? UI_BAR_OK : UI_WHITE);
    if (!on) gfx->drawRoundRect(xa, y, RT_AUTO_W, RT_H, 12, UI_TRACK);
    gfx->setTextColor(on ? UI_WHITE : UI_HINT);
    setSize(2);
    setCur(xa + (RT_AUTO_W - textW(T(S_ROUTE_AUTO), 2)) / 2, y + 17);
    printT(T(S_ROUTE_AUTO));
  }
  gfx->setTextColor(UI_HINT);
  const char *h = T(S_ROUTES_HINT);
  const int hs = textW(h, 2) <= UI_TEXT_W ? 2 : 1;
  setSize(hs);
  setCur(centerX(h, hs), 444);
  printT(h);
  drawToast();
}

// una lucha facil ya, en la region r: lo mismo que una de la ruta automatica (idleFightRun), pero con el
// replay en pantalla. Orden de grabacion: ficha en la SD (recluta) -> tpidle -> tpteam -> el pet.
static void routeFight(uint8_t region) {
  const char *why = sportsBlocked();
  if (why) { toast(why); return; }
  if (region >= pet.unlockedRegions()) return;
  const uint32_t now = pet.lastSeenEpoch;
  IdlePet p;
  idleBuildPet(p);
  if (p.team[0].dex < 1) { toast(T(S_NO_PARTNER)); return; }
  p.wxFixed = battleWxLive();  // "Luchar ya": solo el clima en vivo (sin datos de hace 4 h = sin clima), no el ultimo conocido
  p.mealKind = pet.mealKind;  // la comida de la cocina vale para esta lucha (la automatica nunca la usa)
  p.mealPct = pet.mealPct;
  idleRollDay(gIdle, now);  // el tope de treino del dia es el mismo que el de la automatica
  IdleState s = gIdle;
  const IdleFight f = idleFightRun(s, p, region, now, false, esp_random(), gyBattleState, gyBattleLog);
  if (!f.fought) { toast(T(S_TOO_TIRED)); return; }
  if (pet.mealKind) {  // se gasto en esta lucha
    pet.mealKind = pet.mealPct = 0;
    pet.markDirty();
  }
  // lo que comparte con la automatica; la region, la agenda, el contador del dia y el relato no se tocan
  gIdle.routeLv = s.routeLv;
  gIdle.streak = s.streak;
  gIdle.trainRot = s.trainRot;
  gIdle.trainToday = s.trainToday;
  teamCommitRecruits(p, now);  // un recluta, a la granja (SD) antes de grabar nada
  idleSave();                  // tpidle...
  teamSave();                  // ...luego tpteam...
  idleApply(p, f.points);      // energia, entrenamiento y puntos al pet
  pet.flushSave();             // ...y por ultimo el pet
  gyMode = GM_ROUTES;
  gyLeague = false;
  gyRewardPts = f.points;
  gyRewardEgg = false;
  memset(gyRouteTrain, 0, sizeof(gyRouteTrain));
  if (f.trainStat >= 0) gyRouteTrain[f.trainStat] = 1;
  snprintf(gyFoeTitle, sizeof(gyFoeTitle), "%s", T((StrId)(S_REGION_1 + region)));
  gymBattleBegin(nullptr);
  Serial.printf("rota: region=%u nv=%u %s pts=%u energia=%u\n", region, routeFoeLv,
                f.won ? "gana" : "pierde", f.points, pet.energy);
  routesRefresh();
}

static void routesTap(int16_t x, int16_t y) {
  if (y < RT_Y0 || x < UI_M || x >= SCR_W - UI_M) return;
  const int i = (y - RT_Y0) / RT_STEP;
  if (i >= RT_PER_PAGE || (y - RT_Y0) % RT_STEP >= RT_H) return;
  const int r = gyPage * RT_PER_PAGE + i;
  if (r >= pet.unlockedRegions()) return;
  if (x >= SCR_W - UI_M - RT_AUTO_W) {  // AUTO: enciende o apaga la ruta automatica de esa region
    if (idleToggleRoute(r)) sfxPlay(SFX_TAP);
    routesRefresh();
    return;
  }
  sfxPlay(SFX_TAP);
  routeFight(r);
}

static void routesSwipe(int dir) {
  if (dir > 0) {
    if (gyPage > 0) gyPage--;
    else closeGyms();
  } else if (gyPage + 1 < routesPages()) {
    gyPage++;
  }
}

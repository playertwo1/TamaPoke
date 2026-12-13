// Luchas 3v3 de ginasio, Torneo y Rotas: ejecucion, replay, resultado y premios (MENU.md).
// El resultado sale de battle.h (battleRun) y el replay se pinta desde su log (battle_replay.h).
#include "battle_gym.h"
#include "battle_menu.h"
#include "battle_bg.h"
#include "battle_fb.h"
#include "battle_replay.h"
#include "battle_vfx.h"

static BattleState gyBattleState;
static BattleLog gyBattleLog;
static uint16_t gyBattleLevels[3];
static uint8_t gyBattleBonds[3];
static uint8_t gyFoeLv;                  // nivel do lider da luta de agora (progress.h)
static uint16_t gyRewardPts;             // puntos de lo que se acaba de ganar (la Copa los suma)
static bool gyRewardEgg;                 // ... y si salio un huevo raro
static int16_t gyRouteRecruit = 0;       // dex do recruta do nodo selvaje (0 = nenhum)
static bool gyRouteBonus = false;        // 11.C: vaga bonus do surto raro
static int16_t gyRouteItem2 = -1;         // ... y el segundo, si el nodo de item y el lider dieron uno cada uno
static int16_t gyRouteItem = -1;          // Rotas: objeto ganado en la lucha de ahora (ITEM_*), -1 = ninguno
static uint8_t gyRouteNote;               // Rotas: 1 = lider vencido, 2 = perdio y vuelve al nodo 1
static uint8_t gyRouteTrain[3];          // Rotas: el entrenamiento ganado en la lucha de ahora
static uint32_t gyXpEach;                // XP que gano cada uno de los 3 en la lucha de ahora (0 = no se muestra)
static uint8_t gyXpLvBefore[3], gyXpLvAfter[3], gyXpPct[3];  // nivel antes/despues y % hacia el siguiente
static int16_t gyXpDelta[3][6];                 // lo que subieron al subir de nivel: HP, Atq, Def, AtqE, DefE, Vel
static uint8_t gyXpNewN[3];                       // 8.8: golpes nuevos de la subida (cuantos y los 2 primeros)
static BMoveId gyXpNew[3][2];
static int16_t gyXpDexOf[3];                    // su especie, para el nombre
#define GY_REPLAY_CELL 120  // casilla de cada miniatura (40x40 a 3x)
static Replay gyReplay;
static uint8_t gyReplayPrevHp[6], gyReplaySpeed;
static uint16_t gyReplayHead, gyReplayFrames, gyReplayActionMs;
static uint32_t gyReplayStart, gyReplayClockAt, gyReplayElapsed;

static void gymBattleLabel(int y, const char *label) {
  setSize(2);
  setCur(centerX(label, 2), y);
  printT(label);
}

// el compañero como atleta: su especie, genes, entrenamiento y si esta mega
Athlete petAthlete() {
  Athlete a = athleteOf(pet.speciesId);
  a.col = collectionTenths(a.dex);  // 9.B: bonus de la coleccion de la granja
  a.geneAtk = pet.geneAtk;
  a.geneDef = pet.geneDef;
  a.geneSpe = pet.geneSpe;
  a.geneHp = pet.geneHp; a.geneSpA = pet.geneSpA; a.geneSpD = pet.geneSpD;
  a.trAtk = pet.trAtk;
  a.trDef = pet.trDef;
  a.trSpe = pet.trSpe;
  a.trHp = pet.trHp; a.trSpA = pet.trSpA; a.trSpD = pet.trSpD;
  a.nat = pet.natReal;
  a.held = pet.heldItem;
  a.mega = pet.isMega();
  a.supportSel = skillAthleteSel(pet.speciesId, pet.supportSel, pet.skillDisc, false);
  a.passiveSel = skillAthleteSel(pet.speciesId, pet.passiveSel, pet.skillDisc, true);
  athleteApplyMoves(a, pet.level(), pet.moves, pet.eggMove);  // 7.5: los 4 golpes (el padrao si nunca los toco)
  return a;
}

// con el resultado ya calculado en gyBattleState/gyBattleLog (gimnasio, Copa o Rota): los rivales,
// el replay y a pintarlo. hp0 = la vida con que empezo cada puesto (0..255; nullptr = llena)
static void gymBattleBegin(const uint8_t *hp0) {
  bool present[6];
  for (int slot = 0; slot < 6; ++slot) {
    present[slot] = battleSlot(gyBattleState, slot).maxHp > 0;
    if (slot >= 3) gyFoeTeam[slot - 3] = battleSlot(gyBattleState, slot).dex;
  }
  gymSpritesLoad();
  replayInit(gyReplay, gyBattleLog, present, hp0, &gyBattleState);
  gyReplayActionMs = vfxReplayActionMs(gyReplay.actions, gymVfxLoaded());
  gyReplayStart = gyReplayClockAt = millis();
  gyReplayElapsed = gyReplayFrames = 0;
  gyReplaySpeed = 1;
  gyStage = GY_REPLAY;
}

// la comida de la cocina (LAZER.md): el gimnasio la toma en su lucha; la Copa, en la 1a de las 5, y vale las 5
static MealCarry gyMeal = {{MEAL_NONE, 0}, 0};
static uint32_t gyRun = 0;  // intento en curso: la comida de otro no vale (mealTake)

// 8.9 (consola BATFORCE): objeto (HELD_*), baya (KIT_BERRY_*) y semilla que se fuerzan en la proxima practica; 0 = sin forzar
static uint8_t gyForceHeld, gyForceKit;
static uint32_t gyForceSeed;
static BMoveId gyForceMoves[4];  // 8.13 (consola BATMOVES): los 4 golpes (indice de BMOVES + 1; 0 = vacio) de los tres de la proxima practica; todo 0 = sin forzar
void gymsPracticeForce(uint8_t held, uint8_t kit, uint32_t seed) {
  gyForceHeld = held;
  gyForceKit = kit;
  gyForceSeed = seed;
}
void gymsPracticeForceMoves(const BMoveId moves[4]) {
  for (int k = 0; k < 4; ++k) gyForceMoves[k] = moves[k];
}

static void startGymBattle() {
  const uint8_t difficulty = foeDifficulty();
  int16_t dex[3] = { teamA[0].dex, teamA[1].dex, teamA[2].dex };
  const uint8_t avg = menuTeamLevel(gyBattleLevels, dex);
  const uint8_t avgTr = menuTeamTraining(teamA);
  uint8_t foeLv = gyLeague ? progCupLevel(gyRegion, lgMember) : progGymLevel(gyRegion, gySel);
  if (gyRematch) {  // a revanche por passos acompanha o time, mas nunca abaixo do nivel fixo do lider
    const uint8_t scaled = menuGymFoeLevel(avg, gySel, gyRegion);
    const uint8_t baseLv = scaled > foeLv ? scaled : foeLv;
    gyRematchTier = vsNextTier(vsGymWins(gVs, gyRegion, gySel));
    foeLv = vsGymFoeLevel(baseLv, gyRematchTier);
    gyRematchFoeLv = foeLv;
  }
  gyFoeLv = foeLv;
  uint8_t foeLvs[3];
  for (int i = 0; i < 3; ++i) foeLvs[i] = gyRematch ? foeLv : progSlotLevel(foeLv, i, gyLeague);
  Athlete rivals[3];  // Copa: sin entrenar; ginasio: o lider, nivel e treino fixos (progress.h)
  for (int i = 0; i < 3; ++i) {  // 7.12a: los 4 golpes, pasiva, objeto y baya de gyms_plans.h (sin datos: el conjunto automatico)
    rivals[i] = gyLeague ? menuCupRivalAt(gyRegion, lgMember, i, foe().team[i], foeLv)
              : gyRematch ? menuGymRival(gyRegion, gySel, i, foe().team[i], difficulty, avgTr, avg, foeLv)
                          : progGymRival(gyRegion, gySel, i, foe().team[i], difficulty, foeLvs[i]);
    if (gyRematch) {
      const uint8_t tr = vsGymFoeTrain(rivals[i].trAtk, gyRematchTier);
      rivals[i].trAtk = tr;
      rivals[i].trDef = tr;
      rivals[i].trSpe = tr;
    }
  }
  // la Copa cura al equipo entero antes de cada lucha (Q-D21): sin startHp
  battleGymInit(gyBattleState, teamA, gyBattleLevels, gyBattleBonds, foe().team, difficulty,
                gyForceSeed ? gyForceSeed : esp_random(), foeLv, rivals, nullptr, battleWxLive(), true, true,  // status y golpes automaticos
                gyLeague && lgMember == LEAGUE_SIZE - 1 ? (int)gyRegion : -1, foeLvs);  // 8.14: la fase 2 del campeon
  if (!gyPractice && !gyRematch) {  // (la practica de la consola y la revanche ni toman ni gastan la comida)
    const Meal m = mealTake(gyMeal, gyRun, pet.mealKind, pet.mealPct, gyLeague && lgMember > 0);
    pet.markDirty();
    battleApplyMeal(gyBattleState, m.kind, m.pct);  // antes de calcular hp0 y de luchar
  }
  uint8_t hp0[6];
  for (int slot = 0; slot < 6; ++slot) hp0[slot] = battleHpValue(battleSlot(gyBattleState, slot));
  gyBattleLog.n = 0;
  gyBattleLog.overflow = false;
  battleRun(gyBattleState, gyBattleLog);
  snprintf(gyFoeTitle, sizeof(gyFoeTitle), "%s", foeName());
  gymBattleBegin(hp0);
  Serial.printf("batalla r=%u g=%u liga=%d miembro=%u nv=%u ganador=%u turnos=%u\n",
                gyRegion, gySel, gyLeague, lgMember, foeLv, gyBattleState.winner, gyBattleState.turn);
}

// el equipo (el compañero y los dos elegidos de la granja) y la primera lucha
static void beginGymBattle() {
  if (!gymStartAttempt()) return;
  ++gyRun;  // intento nuevo: la comida que sobro de otro no vale
  teamA[0] = petAthlete();
  teamA[0].kit = gyRematch ? 0 : pet.takeBattleKit();  // bayas y ataque X: solo en el gimnasio / "Luchar ya" (D11); sirven a todo el intento
  gyBattleLevels[0] = pet.level();
  gyBattleBonds[0] = pet.bond;
  for (int i = 0; i < 2; ++i) {
    teamA[i + 1] = farmAthlete(farmPick[i], &gyBattleBonds[i + 1]);
    gyBattleLevels[i + 1] = farmLevel(farmAt(farmPick[i]), pet.lastSeenEpoch);
  }
  gyRewardPts = 0;
  gyRewardEgg = false;
  gyRematchPtsCap = false;
  gyRewardsN = 0;
  gyRewardLast = 0xFF;
  gyXpEach = 0;
  gyEvoFrom = gyEvoTo = 0;
  for (int i = 0; i < 2; ++i) gyFarmDex[i] = farmAt(farmPick[i]).speciesId;
  startGymBattle();
}

// XP de una lucha de gimnasio o Copa (XP.md): un tercio para cada uno de los 3, tambien perdiendo (20 %);
// el pet a su NVS (la graba el autoguardado) y los 2 de la granja a su ficha de la SD
static void gymGiveXp(bool won) {
  const int16_t dex[3] = { teamA[0].dex, teamA[1].dex, teamA[2].dex };
  const bool repeat = gyLeague ? pet.leagueChampion(gyRegion) : pet.hasBadge(gyRegion, gySel);
  const uint32_t each = progGymXp(gyFoeLv, menuTeamLevel(gyBattleLevels, dex), won, repeat, gyLeague ? XPK_CUP : XPK_GYM);
  gyXpEach += each;
  for (int i = 0; i < 2; ++i) idleFarmXp(gyFarmDex[i], each);
  pet.addXp(each);
}

// consola (GYMBATTLE r k): lucha de prueba con el pet y los 2 primeros de la granja; con menos
// de 2 en la granja, el pet ocupa los tres puestos (solo prueba: no toca la granja ni da premios)
void gymsPracticeBattle(uint8_t region, uint8_t gym, uint8_t member) {
  gymsPractice(region, gym);
  if (gyLeague && member < LEAGUE_SIZE) lgMember = member;  // 8.14: el campeon (4) para ver su fase 2
  gyRewardPts = 0;
  gyRewardEgg = false;
  teamA[0] = petAthlete();
  gyBattleLevels[0] = pet.level();
  gyBattleBonds[0] = pet.bond;
  for (int i = 1; i < 3; ++i) {
    if (farmCount() >= 2) {
      teamA[i] = farmAthlete(i - 1, &gyBattleBonds[i]);
      gyBattleLevels[i] = farmLevel(farmAt(i - 1), pet.lastSeenEpoch);
    } else {
      teamA[i] = petAthlete();
      gyBattleLevels[i] = pet.level();
      gyBattleBonds[i] = pet.bond;
    }
  }
  const bool forcedMoves = gyForceMoves[0] || gyForceMoves[1] || gyForceMoves[2] || gyForceMoves[3];
  for (int i = 0; i < 3; ++i) {  // BATFORCE: los tres llevan ese objeto y esa baya
    if (gyForceHeld) teamA[i].held = gyForceHeld;
    if (gyForceKit) teamA[i].kit = gyForceKit;
    if (forcedMoves) memcpy(teamA[i].moves, gyForceMoves, sizeof(gyForceMoves));  // BATMOVES
  }
  const bool forced = gyForceHeld || gyForceKit || gyForceSeed || forcedMoves;
  startGymBattle();
  if (forced) {  // BATFORCE: en que accion del replay sale cada BE_ITEM (para sincronizar las capturas)
    uint16_t action = 0;
    for (uint16_t pos = 0; pos < gyBattleLog.n; pos = replayActionEnd(gyBattleLog, pos), ++action)
      for (uint16_t i = pos; i < replayActionEnd(gyBattleLog, pos); ++i) {
        if (gyBattleLog.ev[i].type == BE_ITEM) Serial.printf("item accion=%u/%u codigo=%u puesto=%u\n", (unsigned)action, (unsigned)gyReplay.actions, (unsigned)gyBattleLog.ev[i].value, (unsigned)(gyBattleLog.ev[i].actor & 15));
        if (gyBattleLog.ev[i].type == BE_MOVE && battleIsRechargeMove(gyBattleLog.ev[i].value)) Serial.printf("golpe_recarga accion=%u/%u golpe=%u puesto=%u\n", (unsigned)action, (unsigned)gyReplay.actions, (unsigned)gyBattleLog.ev[i].value, (unsigned)(gyBattleLog.ev[i].actor & 15));
        if (gyBattleLog.ev[i].type == BE_TERRAIN) Serial.printf("terreno accion=%u/%u terreno=%u puesto=%u\n", (unsigned)action, (unsigned)gyReplay.actions, (unsigned)gyBattleLog.ev[i].value, (unsigned)(gyBattleLog.ev[i].actor & 15));
        if (gyBattleLog.ev[i].type == BE_PHASE) Serial.printf("fase accion=%u/%u campeon=%u puesto=%u turno=%u\n", (unsigned)action, (unsigned)gyReplay.actions, (unsigned)gyBattleLog.ev[i].value, (unsigned)(gyBattleLog.ev[i].actor & 15), (unsigned)gyBattleLog.ev[i].turn);
        if (gyBattleLog.ev[i].type == BE_RECHARGE) Serial.printf("recarga accion=%u/%u golpe=%u puesto=%u\n", (unsigned)action, (unsigned)gyReplay.actions, (unsigned)gyBattleLog.ev[i].value, (unsigned)(gyBattleLog.ev[i].actor & 15));
      }
    Serial.printf("ms por accion=%u\n", (unsigned)gyReplayActionMs);
  }
  gyForceHeld = gyForceKit = 0;
  gyForceSeed = 0;
  memset(gyForceMoves, 0, sizeof(gyForceMoves));
}

static void renderGymBattleResult() {
  drawBattleBg();
  const bool won = gyBattleState.winner == 0;
  char t[64];
  if (won) snprintf(t, sizeof(t), T(S_BATTLE_WON_FMT), (unsigned)gyBattleState.turn);
  else snprintf(t, sizeof(t), T(S_BATTLE_LOST_FMT), (unsigned)gyBattleState.turn);
  gfx->setTextColor(won ? UI_BAR_OK : UI_BAR_BAD);
  gymBattleLabel(76, t);
  int16_t mine[3];
  for (int i = 0; i < 3; ++i) mine[i] = battleSlot(gyBattleState, i).dex;
  for (int i = 0; i < 3; ++i) {  // quien subio de nivel salta (tabla de docs/arte/xp/LEIAME.md)
    const uint8_t *th = mine[i] >= 1 ? thumbs.get(mine[i]) : nullptr;
    if (!th) continue;
    const bool hop = gyMode == GM_ROUTES && gyXpEach && gyXpLvAfter[i] > gyXpLvBefore[i] && gyXpLvBefore[i];
    drawThumb(th, GY_THUMB_X(i), 112 + (hop ? artJumpDy(millis() - gyEndAt) : 0), 2, false);
  }
  gfx->setTextColor(UI_INK);
  gymBattleLabel(205, gyFoeTitle);
  drawTeamThumbs(gyFoeTeam, 232);
  for (int slot = 0; slot < 6; ++slot) {
    if (battleSlot(gyBattleState, slot).hp || battleSlot(gyBattleState, slot).maxHp == 0) continue;
    const int x = GY_THUMB_X(slot % 3);
    const int y = slot < 3 ? 112 : 232;
    gfx->drawLine(x + 8, y + 8, x + 55, y + 55, UI_BAR_BAD);
    gfx->drawLine(x + 8, y + 55, x + 55, y + 8, UI_BAR_BAD);
  }
  if (gyMode == GM_ROUTES) {
    renderGymBattleRewards();  // la Rota ya cobro: puntos y entrenamiento
    renderXpBars();            // y el XP: barra al siguiente nivel bajo cada uno de los 3
    renderFarmEvoNote(396);
    renderLevelUpFx();
  }
  gfx->setTextColor(UI_HINT);
  gymBattleLabel(372, T(S_TAP_NEXT));
  drawToast();
}

static void gymBattleResultTap() {
  if (millis() - gyEndAt < 1500) return;
  if (gyMode == GM_ROUTES) {  // una Rota: de vuelta a la lista (el premio ya se cobro)
    if (gymOfferEvolve()) return;
    gyStage = GY_ROUTES;
    return;
  }
  const bool won = gyBattleState.winner == 0;
  if (gyRematch) {
    uint8_t pts = 0, tier = gyRematchTier;
    bool xpOk = false;
    vsApplyResult(gVs, true, gyRegion, gySel, won, energyClockNow(), &pts, &xpOk, &tier);
    gyRematchTier = tier;
    vsSave();
    gyRematchPtsCap = won && pts == 0;
    if (pts > 0) {
      pet.earn(pts, PT_REWARD);
      gyRewardPts += pts;
    }
    if (xpOk) {
      const uint32_t each = xpShare(xpFightPool(gyRematchFoeLv, won, XPK_GYM));
      gyXpEach += each;
      for (int i = 0; i < 2; ++i) idleFarmXp(gyFarmDex[i], each);
      pet.addXp(each);
    }
    finishGym(won);
    return;
  }
  if (!gyPractice) gymGiveXp(won);
  if (won && !gyPractice) {  // cada lucha ganada paga puntos; el huevo raro, solo en los gimnasios
    const BattleReward r = battleReward(foeDifficulty(), esp_random());
    pet.earn(r.points, PT_REWARD);
    gyRewardPts += r.points;
    if (!gyLeague && r.rareEgg && pet.bag[ITEM_EGG_RARE] < 999) {
      ++pet.bag[ITEM_EGG_RARE];
      pet.markDirty();
      gyRewardEgg = true;
    }
  }
  if (gyLeague) {  // 7.14: premio del miembro de la liga que se acaba de vencer (solo la primera vez)
    const uint8_t ri = rewardOnLeagueWin(pet, gyRegion, lgMember, won, gyPractice);
    if (ri != 0xFF) { ++gyRewardsN; gyRewardLast = ri; rewardNote(ri); }
  }
  if (won && gymAdvanceLeague()) {
    startGymBattle();
    return;
  }
  finishGym(won);
}

// aviso de que uno de la granja evoluciono en esta lucha (XP.md)
static void renderFarmEvoNote(int y) {
  if (!gyEvoTo) return;
  char t[64];
  snprintf(t, sizeof(t), T(S_FARM_EVOLVED_FMT), dexName(gyEvoFrom), dexName(gyEvoTo));
  gfx->setTextColor(UI_BAR_OK);
  gymBattleLabel(y, t);
}

// XP de la lucha (XP.md): bajo cada miniatura propia, "Nv" y la barra al siguiente nivel; quien subio, en dorado
static void renderXpBars() {
  if (!gyXpEach) return;
  for (int i = 0; i < 3; ++i) {
    if (!gyXpLvAfter[i]) continue;
    const int x = GY_THUMB_X(i), y = 112 + 66;
    const bool up = gyXpLvAfter[i] > gyXpLvBefore[i];
    char t[24];
    if (up) snprintf(t, sizeof(t), "%u>%u", (unsigned)gyXpLvBefore[i], (unsigned)gyXpLvAfter[i]);
    else snprintf(t, sizeof(t), "Lv.%u", (unsigned)gyXpLvAfter[i]);
    gfx->setTextColor(up ? UI_BAR_OK : UI_HINT);
    setSize(2);  // 8.18: nivel a tamano 2 (cabe: "12>13" son 60 px en 64)
    setCur(x + (64 - textW(t, 2)) / 2, y);
    printT(t);
    artXpBar(x, y + 17, gyXpPct[i], up);
  }
  if (gyXpEach) {
    char t[40];
    snprintf(t, sizeof(t), T(S_XP_EACH_FMT), (unsigned)gyXpEach);
    gfx->setTextColor(UI_INK);
    gymBattleLabel(93, t);
  }
  // lo que cambia en los atributos de quien subio (comemoracion): hasta 3 lineas, icono + cambio de cada atributo
  int rows = 0, learnRows = 0;  // 8.8: cada uno que aprendio golpes gana una linea mas; si no cabe, el bloque sube
  for (int i = 0; i < 3; ++i) {
    if (gyXpLvAfter[i] <= gyXpLvBefore[i] || !gyXpLvBefore[i] || !gyXpDexOf[i]) continue;
    ++rows;
    if (gyXpNewN[i]) ++learnRows;
  }
  int ly = 412;
  if (ly + rows * 16 + learnRows * 18 > SCR_H - 4) ly = SCR_H - 4 - rows * 16 - learnRows * 18;
  for (int i = 0; i < 3; ++i) {
    if (gyXpLvAfter[i] <= gyXpLvBefore[i] || !gyXpLvBefore[i] || !gyXpDexOf[i]) continue;
    char head[48], num[6][8];
    snprintf(head, sizeof(head), "%s %u>%u", dexName(gyXpDexOf[i]), (unsigned)gyXpLvBefore[i], (unsigned)gyXpLvAfter[i]);
    setSize(1);  // 8.18: el nombre a 1 (secundario) y los cambios de atributos (numeros) a 2
    int w = textW(head, 1) + 6;
    for (int k = 0; k < 6; ++k) {
      snprintf(num[k], sizeof(num[k]), "%+d", gyXpDelta[i][k]);
      w += 14 + textW(num[k], 2) + 6;
    }
    int cx = (SCR_W - w) / 2;
    gfx->setTextColor(UI_INK);
    setCur(cx, ly + 4);
    printT(head);
    cx += textW(head, 1) + 6;
    setSize(2);
    for (int k = 0; k < 6; ++k) {
      artDraw(ART_ATTR[k], cx, ly + 1, 1);
      gfx->setTextColor(gyXpDelta[i][k] > 0 ? UI_BAR_OK : UI_HINT);
      setCur(cx + 14, ly);
      printT(num[k]);
      cx += 14 + textW(num[k], 2) + 6;
    }
    ly += 16;
    if (gyXpNewN[i]) {  // "Charmander aprendeu Slash!": los 2 primeros golpes y "+N" (battleNewMovesText); si no cabe, solo el primero
      char list[40], line[96];
      int sz = 2;
      for (int shown = 2; shown >= 1; --shown) {
        battleNewMovesText(list, sizeof(list), gyXpNew[i], gyXpNewN[i], true, shown);
        snprintf(line, sizeof(line), T(S_MOVE_LEARNED_FMT), dexName(gyXpDexOf[i]), list);
        setSize(2);
        if (textW(line, 2) <= UI_TEXT_W) break;
        if (shown == 1) sz = 1;  // ni con uno cabe a tamano 2
      }
      gfx->setTextColor(UI_BAR_OK);
      setSize(sz);
      setCur(centerX(line, sz), ly);
      printT(line);
      ly += 18;
    }
  }
}

// comemoracion de nivel (docs/arte/xp): faja arriba, estrella con brillo, medalla de hito y confeti sobre quien subio
static bool gyLeveled(int i) { return gyXpLvAfter[i] > gyXpLvBefore[i] && gyXpLvBefore[i]; }

static void renderLevelUpFx() {
  if (gyMode != GM_ROUTES || !gyXpEach) return;
  const uint32_t ms = millis() - gyEndAt;
  int top = 0, topFrom = 0;
  bool round10 = false;
  for (int i = 0; i < 3; ++i) {
    if (!gyLeveled(i)) continue;
    if (gyXpLvAfter[i] > top) { top = gyXpLvAfter[i]; topFrom = gyXpLvBefore[i]; }
    if (gyXpLvAfter[i] % 10 == 0) round10 = true;
  }
  if (!top) return;
  artDraw(ART_BANNER[gyEvoTo ? 2 : round10 ? 1 : 0], (SCR_W - 240) / 2, 36, 1);
  char t[40];
  snprintf(t, sizeof(t), T(S_LEVEL_UP_FMT), (unsigned)topFrom, (unsigned)top);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(t, 2), 44);
  printT(t);
  for (int i = 0; i < 3; ++i) {
    if (!gyLeveled(i)) continue;
    const int x = GY_THUMB_X(i), y = 112;
    artDraw(ART_STAR[1], x + 44, y - 12, 1);
    artDraw(artFrame(ART_SPARK, 4, ms, 120, true), x + 44, y - 12, 1);
    const int lv = gyXpLvAfter[i];
    const int cross = lv >= 100 ? 2 : lv >= 50 ? 1 : lv >= 25 ? 0 : -1;
    if (cross >= 0 && gyXpLvBefore[i] < (cross == 2 ? 100 : cross == 1 ? 50 : 25)) artDraw(ART_MEDAL[cross], x - 8, y - 12, 1);
    const uint32_t cyc = ms % 3000;  // el confeti se repite cada 3 s
    if (cyc < 896) artDraw(artFrame(ART_CONFETTI, 8, cyc, 112, false), x - 40, y - 40, 3);
  }
}

// Rotas (FASE6-MAPA.md): nota de la trilla, puntos, entrenamiento y objeto; hasta 4 lineas de 18 px bajo las miniaturas
static void renderRouteRewards() {
  char t[64];
  int y = 300;
  if (gyRouteNote) {
    gfx->setTextColor(gyRouteNote == 1 ? UI_BAR_OK : UI_BAR_BAD);
    gymBattleLabel(y, T(gyRouteNote == 1 ? S_TRAIL_LEADER_WON : S_TRAIL_BACK));
    y += 18;
  }
  gfx->setTextColor(UI_BAR_OK);
  if (gyRouteRecruit) {
    snprintf(t, sizeof(t), T(gyRouteBonus ? S_OB_JOINED_FMT : S_TEAM_JOINED_FMT), dexName(gyRouteRecruit));
    gymBattleLabel(y, t);
    y += 18;
  }
  if (gyRewardPts) {
    snprintf(t, sizeof(t), T(S_BATTLE_POINTS_FMT), (unsigned)gyRewardPts);
    gymBattleLabel(y, t);
    y += 18;
  }
  if (gyRouteTrain[0] + gyRouteTrain[1] + gyRouteTrain[2]) {
    snprintf(t, sizeof(t), T(S_IDLE_TRAIN_FMT), (unsigned)gyRouteTrain[0], (unsigned)gyRouteTrain[1],
             (unsigned)gyRouteTrain[2]);
    gymBattleLabel(y, t);
    y += 18;
  }
  if (gyRouteItem >= 0 && gyRouteItem < ITEM_COUNT) {
    char nm[40];  // dos objetos en una linea: "A, B"
    if (gyRouteItem2 >= 0 && gyRouteItem2 < ITEM_COUNT)
      snprintf(nm, sizeof(nm), "%s, %s", T(ITEM_NAME[gyRouteItem2]), T(ITEM_NAME[gyRouteItem]));
    else
      snprintf(nm, sizeof(nm), "%s", T(ITEM_NAME[gyRouteItem]));
    snprintf(t, sizeof(t), T(S_ALSO_GOT_FMT), nm);
    gymBattleLabel(y, t);
  }
}

static void renderGymBattleRewards() {
  if (gyMode == GM_ROUTES) {
    renderRouteRewards();
    return;
  }
  char t[64];
  gfx->setTextColor(UI_BAR_OK);
  if (gyXpEach) {  // lo que gano cada uno de los 3 en todas las luchas del intento
    snprintf(t, sizeof(t), T(S_XP_EACH_FMT), (unsigned)gyXpEach);
    gymBattleLabel(300, t);
  }
  renderFarmEvoNote(396);
  if (!gyRewardPts) return;
  snprintf(t, sizeof(t), T(S_BATTLE_POINTS_FMT), (unsigned)gyRewardPts);
  gymBattleLabel(324, t);
  if (gyRewardEgg) {
    snprintf(t, sizeof(t), T(S_ALSO_GOT_FMT), T(ITEM_NAME[ITEM_EGG_RARE]));
    gymBattleLabel(348, t);
  }
}

static void gymReplayClock(uint32_t now) {
  gyReplayElapsed += (now - gyReplayClockAt) * gyReplaySpeed;
  gyReplayClockAt = now;
}

static bool gymReplayHeld(uint32_t now) {
  return wasPressed && !gestureMoved && now - tStart >= 700;
}

static void gymReplayTap() {
  const uint32_t now = millis();
  // El toque de soltar puede llegar antes del primer frame tras los 700 ms.
  if (gymReplayHeld(now)) {
    finishGymReplay();
    return;
  }
  gymReplayClock(now);
  gyReplaySpeed = gyReplaySpeed == 1 ? 3 : 1;
}

static void finishGymReplay() {
  gymSpritesFree();
  while (replayNext(gyReplay, gyReplayHead)) {}
  gyEndAt = millis();
  gyStage = GY_BATTLE;
  const uint32_t elapsed = gyEndAt - gyReplayStart;
  Serial.printf("replay acoes=%u frames=%u ms=%lu fps=%.1f heap=%u psram=%u\n",
                (unsigned)gyReplay.done, (unsigned)gyReplayFrames, (unsigned long)elapsed,
                elapsed ? 1000.0 * gyReplayFrames / elapsed : 0.0,
                (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
}

static const char *gymReplayEffect(uint8_t effect) {
  if (battleIsTerrainEffect(effect))  // 8.13: los terrenos (31..34) no estan en la serie contigua de efectos
    return T(static_cast<StrId>(S_BT_ELECTRIC + battleTerrainOfEffect(effect) - BT_ELECTRIC));
  return T(static_cast<StrId>(S_REPLAY_HELPING_HAND + effect));
}

static void gymReplayText(int y, const char *line, uint16_t color, uint8_t size) {
  if (textW(line, size) > UI_TEXT_W) size = 1;
  gfx->setTextColor(color);
  setSize(size);
  setCur(centerX(line, size), y);
  printT(line);
}

// Los textos del replay usan {1} y {2} para insertar nombres localizados.
static void gymReplayFormat(char *line, size_t size, StrId id, const char *first,
                            const char *second) {
  const char *format = T(id);
  size_t used = 0;
  while (*format && used + 1 < size) {
    if (format[0] == '{' && (format[1] == '1' || format[1] == '2') && format[2] == '}') {
      const char *name = format[1] == '1' ? first : second;
      while (*name && used + 1 < size) line[used++] = *name++;
      format += 3;
    } else {
      line[used++] = *format++;
    }
  }
  line[used] = 0;
}

// el golpe de esta accion fue critico (el BE_CRIT va tras el evento del golpe)
static bool gymReplayCrit() {
  const uint16_t end = replayActionEnd(gyBattleLog, gyReplayHead);
  for (uint16_t i = gyReplayHead; i < end; ++i)
    if (gyBattleLog.ev[i].type == BE_CRIT) return true;
  return false;
}

// 8.7: el golpe que lanzo esta accion (BE_MOVE tras el evento del golpe); BATTLE_MOVE_STD = el estandar, sin nombre
static BMoveId gymReplayMove() {
  const uint16_t end = replayActionEnd(gyBattleLog, gyReplayHead);
  for (uint16_t i = gyReplayHead; i < end; ++i)
    if (gyBattleLog.ev[i].type == BE_MOVE && gyBattleLog.ev[i].value < BMOVE_COUNT) return gyBattleLog.ev[i].value;
  return BATTLE_MOVE_STD;
}

static StrId gymReplayItemName(uint8_t item) {
  switch (item) {
    case BI_SASH: return S_ITEM_HELD_SASH;
    case BI_LEFTOVERS: return S_ITEM_HELD_LEFTOVERS;
    case BI_BERRY_HEAL: return S_ITEM_BERRY_HEAL;
    case BI_BERRY_CURE: return S_ITEM_BERRY_CURE;
    default: return static_cast<StrId>(S_ITEM_BERRY_RESIST_FIRE + (item - BI_BERRY_FIRE));
  }
}

// 8.9: texto del objeto o baya que actuo en esta accion (BE_ITEM va tras el evento de la accion). Si hubo varios
// manda el que cambia la lucha (Faixa, bayas) sobre las Sobras, que salen casi cada turno. Falso si no hubo.
static bool gymReplayItemText(char *out, size_t size) {
  const uint16_t end = replayActionEnd(gyBattleLog, gyReplayHead);
  int pick = -1;
  for (uint16_t i = gyReplayHead; i < end; ++i) {
    const BattleEvent &e = gyBattleLog.ev[i];
    if (e.type != BE_ITEM || (e.actor & 15) >= 6 || e.value < BI_SASH || e.value > BI_BERRY_CURE) continue;
    if (pick < 0 || (gyBattleLog.ev[pick].value == BI_LEFTOVERS && e.value != BI_LEFTOVERS)) pick = i;
  }
  if (pick < 0) {  // 10.E: sin objeto, el recuo del golpe va en la misma pastilla
    for (uint16_t i = gyReplayHead; i < end; ++i) {
      const BattleEvent &r = gyBattleLog.ev[i];
      if ((r.type != BE_RECOIL && r.type != BE_HITS) || (r.actor & 15) >= 6) continue;
      char n[8];
      snprintf(n, sizeof(n), "%u", (unsigned)r.value);
      gymReplayFormat(out, size, r.type == BE_HITS ? S_REPLAY_HITS : S_REPLAY_RECOIL, dexName(battleSlot(gyBattleState, r.actor & 15).dex), n);
      return true;
    }
    return false;
  }
  const BattleEvent &e = gyBattleLog.ev[pick];
  StrId fmt = S_REPLAY_ITEM_RESIST, name = gymReplayItemName(e.value);
  if (e.value == BI_SASH) fmt = S_REPLAY_ITEM_SASH;
  else if (e.value == BI_LEFTOVERS) fmt = S_REPLAY_ITEM_LEFTOVERS;
  else if (e.value == BI_BERRY_HEAL) fmt = S_REPLAY_ITEM_HEAL;
  else if (e.value == BI_BERRY_CURE) fmt = S_REPLAY_ITEM_CURE;
  gymReplayFormat(out, size, fmt, dexName(battleSlot(gyBattleState, e.actor & 15).dex), T(name));
  return true;
}

// 8.14: el campeon entro en su fase 2 en esta accion (BE_PHASE va tras el evento que lo bajo del 50 %): el aviso "{nombre} entra en la fase 2!"
// y la frase de ese campeon (por region). Falso si no hubo.
static bool gymReplayPhaseText(char *title, size_t size, const char **phrase) {
  const uint16_t end = replayActionEnd(gyBattleLog, gyReplayHead);
  for (uint16_t i = gyReplayHead; i < end; ++i) {
    const BattleEvent &e = gyBattleLog.ev[i];
    if (e.type != BE_PHASE || e.value >= CHAMPION_PHASE_COUNT) continue;
    gymReplayFormat(title, size, S_REPLAY_PHASE, foeName(), "");
    *phrase = T(static_cast<StrId>(S_PHASE_KANTO + e.value));
    return true;
  }
  return false;
}

static void gymReplayActionText(int actor, int target, uint16_t color) {
  const BattleEvent &event = gyBattleLog.ev[gyReplayHead];
  char line[160];
  const char *a = actor < 6 ? dexName(battleSlot(gyBattleState, actor).dex) : "";
  const char *b = target < 6 ? dexName(battleSlot(gyBattleState, target).dex) : "";
  char item[96];
  const bool hasItem = gymReplayItemText(item, sizeof(item));  // 8.9
  char phaseTitle[72];
  const char *phrase = "";
  const bool hasPhase = gymReplayPhaseText(phaseTitle, sizeof(phaseTitle), &phrase);  // 8.14
  char tail[48] = "";  // eficacia + critico: si con el nombre del golpe no cabe en una linea, va en una segunda
  if (event.type >= BE_ATTACK && event.type < BE_FAINT) {
    const int quarters = event.type - BE_ATTACK;
    const BMoveId move = gymReplayMove();
    if (move == BATTLE_MOVE_STD) gymReplayFormat(line, sizeof(line), S_REPLAY_ATTACK, a, b);
    else gymReplayFormat(line, sizeof(line), S_REPLAY_USE, a, BMOVE_NAME_PT[move]);
    if (quarters != 4) snprintf(tail, sizeof(tail), "%s", T(!quarters ? S_REPLAY_IMMUNE : quarters < 4 ? S_REPLAY_WEAK : S_REPLAY_SUPER) + 1);
    if (gymReplayCrit()) {
      const size_t used = strlen(tail);
      snprintf(tail + used, sizeof(tail) - used, "%s%s", used ? " " : "", T(S_REPLAY_CRIT));
    }
    if (hasItem || hasPhase) *tail = 0;  // con aviso de objeto o de fase la eficacia la dice solo la pastilla del dano
    if (*tail && textW(line, 2) + textW(" ", 2) + textW(tail, 2) <= UI_TEXT_W) {  // cabe todo junto
      const size_t len = strlen(line);
      snprintf(line + len, sizeof(line) - len, " %s", tail);
      *tail = 0;
    } else if (*tail && textW(line, 1) + textW(" ", 1) + textW(tail, 1) <= UI_TEXT_W) {
      const size_t len = strlen(line);
      snprintf(line + len, sizeof(line) - len, " %s", tail);
      *tail = 0;
    }
  } else if (event.type == BE_MISS) {
    const BMoveId move = gymReplayMove();
    if (move == BATTLE_MOVE_STD) gymReplayFormat(line, sizeof(line), S_REPLAY_MISS, a, b);
    else gymReplayFormat(line, sizeof(line), S_REPLAY_MOVE_MISS, a, BMOVE_NAME_PT[move]);
  } else if (event.type >= BE_FAINT && event.type < BE_HEAL) {
    gymReplayFormat(line, sizeof(line), S_REPLAY_KO, a, b);
  } else if (event.type == BE_SUPPORT || event.type == BE_INTIMIDATE) {
    gymReplayFormat(line, sizeof(line), S_REPLAY_USE, a, gymReplayEffect(event.value));
    if (event.type == BE_SUPPORT && battleIsTerrainEffect(event.value))  // 8.13: "Electric Terrain!" / "Terreno eletrico ativo!"
      gymReplayFormat(tail, sizeof(tail), S_REPLAY_TERRAIN, gymReplayEffect(event.value), "");
  } else if (event.type == BE_RECHARGE) {
    gymReplayFormat(line, sizeof(line), S_REPLAY_RECHARGE, a, "");
  } else if (event.type == BE_STATUS_SKIP) {
    gymReplayFormat(line, sizeof(line), event.value == BS_PARALYSIS ? S_REPLAY_SKIP_PAR
                    : event.value == BS_SLEEP ? S_REPLAY_SKIP_SLEEP : S_REPLAY_SKIP_FREEZE, a, "");
  } else if (event.type == BE_STATUS_END) {
    gymReplayFormat(line, sizeof(line), event.value == BS_SLEEP ? S_REPLAY_END_SLEEP : S_REPLAY_END_FREEZE, a, "");
  } else if (event.type == BE_STATUS_DMG) {  // el status sigue en la vista aunque el golpe lo derribe
    gymReplayFormat(line, sizeof(line), gyReplay.view.status[actor < 6 ? actor : 0] == BS_BURN ? S_REPLAY_DMG_BURN
                    : S_REPLAY_DMG_POISON, a, "");
  } else if (event.type == BE_PASSIVE) {
    gymReplayFormat(line, sizeof(line), S_REPLAY_USE, a, gymReplayEffect(event.value));
  } else if (event.type == BE_BLOCK) {
    gymReplayFormat(line, sizeof(line), S_REPLAY_BLOCK, a, b);
  } else if (event.type == BE_TERRAIN) {  // (solo si una accion empieza por el: no ocurre, BE_TERRAIN sigue al BE_SUPPORT)
    gymReplayFormat(line, sizeof(line), S_REPLAY_TERRAIN, T(static_cast<StrId>(S_BT_ELECTRIC + (event.value ? event.value - BT_ELECTRIC : 0))), "");
  } else if (event.type == BE_WEATHER) {
    gymReplayFormat(line, sizeof(line), S_REPLAY_WEATHER, T(static_cast<StrId>(S_BW_RAIN + (event.value ? event.value - 1 : 0))), "");
  } else if (event.type == BE_TIMER_END) {
    gymReplayFormat(line, sizeof(line), S_REPLAY_EXPIRED, gymReplayEffect(event.value), "");
  } else if (event.type == BE_HEAL || event.type == BE_STAGE) {
    gymReplayFormat(line, sizeof(line), event.type == BE_HEAL ? S_REPLAY_HP : S_REPLAY_STATS, b, "");
  } else if (event.type == BE_END) {
    snprintf(line, sizeof(line), T(event.value == 0 ? S_BATTLE_WON_FMT : S_BATTLE_LOST_FMT),
             (unsigned)event.turn);
  } else {
    snprintf(line, sizeof(line), "%s", T(S_REPLAY_START));
  }
  if (hasPhase) {  // 8.14: dos pastillas bajo la linea de la accion: el aviso de la fase y la frase del campeon (mandan sobre el objeto)
    const int ms = textW(line, 2) <= UI_TEXT_W ? 2 : 1;
    gymReplayText(CY - 4 * ms - 14, line, color, ms);
    const int y = CY - 4 * ms - 4 + 8 * ms;
    const int w1 = textW(phaseTitle, 1) + 14, w2 = textW(phrase, 1) + 14;
    gfx->fillRoundRect(CX - w1 / 2, y, w1, 17, 6, UI_INK);
    gymReplayText(y + 5, phaseTitle, UI_BAR_WARN, 1);
    gfx->fillRoundRect(CX - w2 / 2, y + 20, w2, 17, 6, UI_INK);
    gymReplayText(y + 25, phrase, UI_INK_NIGHT, 1);
    return;
  }
  if (hasItem) {  // 8.9: el objeto o baya, en una pastilla oscura bajo la linea de la accion (cabe: <= 74 letras de size 1)
    const int ms = textW(line, 2) <= UI_TEXT_W ? 2 : 1;
    gymReplayText(CY - 4 * ms - 6, line, color, ms);
    const int y = CY - 4 * ms + 4 + 8 * ms, w = textW(item, 1) + 14;
    gfx->fillRoundRect(CX - w / 2, y, w, 17, 6, UI_INK);
    gymReplayText(y + 5, item, UI_BAR_WARN, 1);
    return;
  }
  const int size = textW(line, 2) <= UI_TEXT_W ? 2 : 1;
  if (*tail) {  // dos lineas (nombre largo): la segunda debajo
    gymReplayText(CY - 4 * size - 6, line, color, size);
    gymReplayText(CY - 4 * size + 6 + 8 * size, tail, color, 1);
    return;
  }
  gymReplayText(CY - 4 * size, line, color, size);
}

static void gymReplaySide(int side, int y) {
  const ReplayView &view = gyReplay.view;
  const char *labels[] = {
    view.reflectT[side] ? gymReplayEffect(EFF_BARRIER) : "",
    view.tailwindT[side] ? gymReplayEffect(EFF_TAILWIND) : "",
    view.followSlot[side] < 6 ? gymReplayEffect(EFF_REDIRECT) : ""
  };
  char line[128];
  snprintf(line, sizeof(line), "%s%s%s%s%s", labels[0],
           *labels[0] && *labels[1] ? " / " : "", labels[1],
           (*labels[0] || *labels[1]) && *labels[2] ? " / " : "", labels[2]);
  gymReplayText(y, line, UI_HINT, 1);
}

static void gymReplayMon(int slot, int actor, int target, unsigned progress, uint16_t color) {
  const int dex = battleSlot(gyBattleState, slot).dex;
  if (dex < 1 || dex > BATTLE_COUNT) return;
  const int x = (2 * (slot % 3) + 1) * SCR_W / 6;
  const int y = slot < 3 ? 270 : 60;  // rival arriba, el jugador abajo
  const int hp = gyReplay.view.hp[slot];
  const int before = gyReplayPrevHp[slot];
  const int animated = before + (hp - before) * (int)progress / gyReplayActionMs;
  drawBattlePlatform(x, y);
  const uint8_t *thumb = thumbs.get(dex);
  const BattleEvent &hit = gyBattleLog.ev[gyReplayHead];
  const bool strike = ((hit.type >= BE_ATTACK && hit.type < BE_HEAL) || hit.type == BE_MISS) && progress * 10 < gyReplayActionMs * 7u;
  const uint8_t act = !strike ? PMD_IDLE : slot == actor ? PMD_ATTACK : slot == target ? PMD_HURT : PMD_IDLE;
  if (!gymSpriteDraw(slot, act, x, y + 95, progress, gyReplayActionMs * 7u / 10, animated <= 0) && thumb)
    drawThumbIn(thumb, x - GY_REPLAY_CELL / 2, y, 3, animated <= 0, GY_REPLAY_CELL);
  if (slot == actor || slot == target) {
    const bool flash = slot == target && progress * 2 < gyReplayActionMs;
    const int half = GY_REPLAY_CELL / 2;
    if (flash) {
      gfx->drawRoundRect(x - half + 2, y + 2, 2 * half - 4, GY_REPLAY_CELL - 4, 8, UI_INK);
      gfx->drawRoundRect(x - half + 3, y + 3, 2 * half - 6, GY_REPLAY_CELL - 6, 7, UI_INK);
    }
    if (slot == actor) {
      gfx->drawRoundRect(x - half, y, 2 * half, GY_REPLAY_CELL, 10, color);
      gfx->drawRoundRect(x - half + 1, y + 1, 2 * half - 2, GY_REPLAY_CELL - 2, 9, color);
    }
  }
  if (slot % 3 == 2 && gyReplay.view.hp[slot - 2] + gyReplay.view.hp[slot - 1] > 0) {  // 7.9: atras mientras haya alguien al frente
    setSize(1);
    gfx->setTextColor(UI_INK);
    setCur(x - GY_REPLAY_CELL / 2 + 2, y + 2);
    printT(T(S_POS_BACK));
  }
  const int barY = y + GY_REPLAY_CELL + 4;
  gfx->fillRect(x - 60, barY, 120, 16, UI_TRACK);  // 8.18: barra de 16 px para el HP real a tamano 2
  if (animated > 0) {
    const uint16_t hpColor = animated > 127 ? UI_BAR_OK : animated > 51 ? UI_BAR_WARN : UI_BAR_BAD;
    gfx->fillRect(x - 60, barY, (120 * animated + 254) / 255, 16, hpColor);
  }
  setSize(2);
  const int maxHp = battleSlot(gyBattleState, slot).maxHp;
  if (maxHp > 0) {  // HP real dentro de la barra (el log guarda 0..255)
    char hpTxt[16];
    snprintf(hpTxt, sizeof(hpTxt), "%d/%d", (animated * maxHp + 127) / 255, maxHp);
    gfx->setTextColor(UI_INK);
    setCur(x - textW(hpTxt, 2) / 2, barY + 1);
    printT(hpTxt);
  }
  const BattleEvent &ev = gyBattleLog.ev[gyReplayHead];
  if (slot == target && ev.type >= BE_ATTACK && ev.type < BE_HEAL && before > hp && maxHp > 0) {
    // dano del golpe (HP real) sube y se desvanece sobre el objetivo, con la eficacia debajo
    const int dmg = max(1, ((before - hp) * maxHp + 127) / 255);
    const int quarters = ev.type >= BE_FAINT ? ev.type - BE_FAINT : ev.type - BE_ATTACK;
    char dmgTxt[16];
    snprintf(dmgTxt, sizeof(dmgTxt), "-%d", dmg);
    const int fy = y + 40 - (int)(progress * 24 / gyReplayActionMs);
    const char *eff = quarters == 4 ? "" : T(!quarters ? S_REPLAY_IMMUNE : quarters < 4 ? S_REPLAY_WEAK : S_REPLAY_SUPER) + 1;  // sin el espacio inicial
    const int w = max(textW(dmgTxt, 2), textW(eff, 1)) + 14, h = *eff ? 40 : 24;
    gfx->fillRoundRect(x - w / 2, fy - 4, w, h, 6, UI_INK);  // pastilla oscura: legible sobre cualquier sprite
    setSize(2);
    gfx->setTextColor(0xFFFF);
    setCur(x - textW(dmgTxt, 2) / 2, fy);
    printT(dmgTxt);
    if (*eff) {
      setSize(1);
      gfx->setTextColor(!quarters ? UI_BAR_BAD : quarters < 4 ? UI_HINT : UI_BAR_WARN);
      setCur(x - textW(eff, 1) / 2, fy + 22);
      printT(eff);
    }
    setSize(1);
  }
  if (slot == target && (ev.type == BE_MISS || gymReplayCrit())) {  // "Errou!" o "Critico!" sobre el objetivo
    const char *tag = ev.type == BE_MISS ? T(S_MISS_TAG) : T(S_REPLAY_CRIT);
    const int w = textW(tag, 1) + 14;
    setSize(1);
    gfx->fillRoundRect(x - w / 2, y + 62, w, 17, 6, UI_INK);
    gfx->setTextColor(ev.type == BE_MISS ? UI_HINT : UI_BAR_BAD);
    setCur(x - textW(tag, 1) / 2, y + 67);
    printT(tag);
  }
  const uint16_t actionEnd = replayActionEnd(gyBattleLog, gyReplayHead);
  for (uint16_t i = gyReplayHead; i < actionEnd; ++i) {  // pasiva de este puesto que actuo en la accion: cinta con su nombre
    const BattleEvent &pe = gyBattleLog.ev[i];
    if (pe.type != BE_PASSIVE || (pe.actor & 15) != slot) continue;
    char tag[40];
    snprintf(tag, sizeof(tag), "%s!", gymReplayEffect(pe.value));
    const int w = textW(tag, 1) + 14;
    setSize(1);
    gfx->fillRoundRect(x - w / 2, y + 90, w, 17, 6, UI_INK);
    gfx->setTextColor(UI_BAR_WARN);
    setCur(x - textW(tag, 1) / 2, y + 95);
    printT(tag);
    break;
  }
  const uint8_t status = gyReplay.view.status[slot];
  if (status >= BS_POISON && status <= BS_FREEZE && animated > 0) {  // marcador del status en la esquina de la miniatura
    static const uint16_t STATUS_COLOR[] = {C565(0x8a, 0x4f, 0xb0), C565(0xe0, 0x70, 0x20), C565(0xd8, 0xb0, 0x20),
                                            C565(0x6a, 0x7a, 0xa8), C565(0x40, 0xa8, 0xd0)};
    const char *tag = T(static_cast<StrId>(S_BS_TAG_POISON + status - BS_POISON));
    const int tx = x - GY_REPLAY_CELL / 2 + 3, ty = y + 3;
    gfx->fillRoundRect(tx, ty, textW(tag, 1) + 6, 13, 3, STATUS_COLOR[status - BS_POISON]);
    gfx->setTextColor(UI_INK);
    setCur(tx + 3, ty + 3);
    printT(tag);
    if (gyReplay.view.statusT[slot]) {
      char turns[8];
      // Sono tem duracao sorteada e gelo pode acabar antes do limite.
      snprintf(turns, sizeof(turns), "<=%u", (unsigned)gyReplay.view.statusT[slot]);
      const int tw = textW(turns, 1) + 6;
      gfx->fillRoundRect(tx, ty + 15, tw, 13, 3, UI_INK);
      gfx->setTextColor(0xFFFF);
      setCur(tx + 3, ty + 18);
      printT(turns);
    }
  }
  if (slot >= 3) {  // F10-G.3: habilidade e item do rival so depois de revelados no replay
    setSize(1);
    if (gyReplay.view.revealedPassive[slot]) {
      const char *ab = gymReplayEffect(gyReplay.view.revealedPassive[slot]);
      const int aw = textW(ab, 1) + 6;
      const int ax = x + GY_REPLAY_CELL / 2 - aw, ay = y + 3;
      gfx->fillRoundRect(ax, ay, aw, 13, 3, UI_INK);
      gfx->setTextColor(UI_BAR_WARN);
      setCur(ax + 3, ay + 3);
      printT(ab);
    }
    if (gyReplay.view.revealedItem[slot]) {
      const char *it = T(gymReplayItemName(gyReplay.view.revealedItem[slot]));
      const int iw = textW(it, 1) + 6;
      const int ix = x - iw / 2, iy = y + GY_REPLAY_CELL - 14;
      gfx->fillRoundRect(ix, iy, iw, 13, 3, UI_INK);
      gfx->setTextColor(0xFFFF);
      setCur(ix + 3, iy + 3);
      printT(it);
    }
  }
  for (int stat = 0; stat < 5; ++stat) {
    const int stage = gyReplay.view.stage[slot][stat];
    if (!stage) continue;
    const int sx = x - 57 + stat * 23, sy = barY + 20;
    const uint16_t statColor = stage > 0 ? UI_BAR_OK : UI_BAR_BAD;
    gfx->setTextColor(statColor);
    setCur(sx, sy);
    printT("ADadV"[stat]);
    for (int i = 0; i < abs(stage); ++i) {
      const int tx = sx + 11 + i * 7;
      const int tip = stage > 0 ? sy + 1 : sy + 7;
      const int base = stage > 0 ? sy + 7 : sy + 1;
      gfx->fillTriangle(tx, tip, tx - 3, base, tx + 3, base, statColor);
    }
  }
}

static void renderGymReplay() {
  const uint32_t now = millis();
  if (gymReplayHeld(now) || gyReplay.actions == 0) {
    finishGymReplay();
    renderGymBattleResult();
    return;
  }
  gymReplayClock(now);
  while (gyReplay.done < gyReplay.actions &&
         gyReplayElapsed >= (uint32_t)gyReplay.done * gyReplayActionMs) {
    memcpy(gyReplayPrevHp, gyReplay.view.hp, sizeof(gyReplayPrevHp));
    replayNext(gyReplay, gyReplayHead);
  }
  if (gyReplayElapsed >= (uint32_t)gyReplay.actions * gyReplayActionMs) {
    finishGymReplay();
    renderGymBattleResult();
    return;
  }

  ++gyReplayFrames;
  const BattleEvent &event = gyBattleLog.ev[gyReplayHead];
  const int actor = event.actor & 15, target = event.actor >> 4;
  const uint16_t color = actor < 3 ? C565(0x19, 0x54, 0x9a)
                       : actor < 6 ? C565(0xa1, 0x37, 0x22) : UI_INK;
  const unsigned progress = gyReplayElapsed - (uint32_t)(gyReplay.done - 1) * gyReplayActionMs;
  const bool pilot = f10Gym() && (gymSdLoad(f10GymType()) || gyRegion == 0);
  if (!pilot || !drawBattleBgArt(F10_BG_ARENA)) drawBattleBg();
  if (pilot) {  // F10-H.3: el lider entre su 1.o y 2.o Pokemon, antes de ellos (el HP queda encima)
    const bool strike = ((event.type >= BE_ATTACK && event.type < BE_HEAL) || event.type == BE_MISS) && progress * 10 < gyReplayActionMs * 7u;
    const bool hits = event.type >= BE_ATTACK && event.type < BE_HEAL;
    f10KantoLeader(strike && actor >= 3 && actor < 6 ? 1 : strike && hits && target >= 3 && target < 6 ? 2 : 0, 160, 178);
  }
  gymReplayText(20, gyFoeTitle, UI_INK, 2);
  char turn[72];
  int tn = snprintf(turn, sizeof(turn), "T%u", (unsigned)event.turn);
  if (gyLeague) {  // Copa: que lucha de las cinco
    tn += snprintf(turn + tn, sizeof(turn) - tn, "  ");
    snprintf(turn + tn, sizeof(turn) - tn, T(S_CUP_FIGHT_FMT), (unsigned)lgMember + 1);
  }
  if (gyReplay.view.wx)  // el clima de la lucha, junto al turno
    snprintf(turn + strlen(turn), sizeof(turn) - strlen(turn), "  %s %u/%u",
             T(static_cast<StrId>(S_BW_RAIN + gyReplay.view.wx - 1)), (unsigned)gyReplay.view.wxT,
             (unsigned)(gyReplay.view.wxT ? BATTLE_WX_TURNS : 0));
  if (gyReplay.view.terrain)  // 8.13: el terreno activo, tambien junto al turno
    snprintf(turn + strlen(turn), sizeof(turn) - strlen(turn), "  %s %u/%u",
             T(static_cast<StrId>(S_BT_ELECTRIC + gyReplay.view.terrain - BT_ELECTRIC)),
             (unsigned)gyReplay.view.terrainT, (unsigned)gyReplay.view.terrainTotal);
  gymReplayText(47, turn, UI_HINT, 1);
  for (int slot = 0; slot < 6; ++slot) gymReplayMon(slot, actor, target, progress, color);
  gymReplaySide(1, 214);
  gymReplaySide(0, 428);
  if (gyReplay.view.trickRoom) gymReplayText(258, gymReplayEffect(EFF_TRICK_ROOM), UI_HINT, 1);
  gymVfxDrawAction(gyReplayHead, actor, target, progress);
  gymReplayActionText(actor, target, color);
  gymReplayText(SCR_H - 32, T(S_REPLAY_HINT), UI_HINT, 1);
  drawToast();  // 7.14: "Premio: ..." al vencer a un miembro de la liga (la proxima lucha ya empezo)
}

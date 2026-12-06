// Lazer nuevo (docs/battle/LAZER.md): Dojo, Quien es ese Pokemon?, Cocina y Zona Safari. La logica pura esta en
// lazer.h; esta pestaña son sus pantallas. Entran por fun.ino (lista, toques, deslizar y la confirmacion de
// gastar puntos), que va antes por orden alfabetico, e idle.ino (gIdle) tambien va antes que esta.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

static uint8_t lzSt = 0;            // sub-etapa de cada actividad (ver cada una)
static uint8_t lzPage = 0;
static uint8_t lzSel = 0;           // dojo: quien; cocina: la receta
static int16_t dojoCand[64];        // dojo: -1 = el compañero, si no la especie (dex) en la granja: los indices envejecen
static uint8_t dojoN = 0, dojoStat = 0;
static QuizQ lzQuiz[QUIZ_ROUNDS];
static uint8_t lzQi = 0, lzHits = 0, lzPicked = 0, lzPts = 0;
static uint32_t lzAt = 0;           // millis de la ultima respuesta (para no saltar con un toque que aun llega)
static int16_t lzDex = 0;           // safari: el encuentro del dia
static uint8_t lzReg = 0;
static bool lzCaught = false;
static LazerSession lzSess = {};    // 10.C: ID de sessao para debito unico na reserva de Lazer
static uint32_t lzSessSeq = 0;
static bool lzQuizPaid = false;     // 10.C: garante que o premio do Quiz so e pago uma vez


static void lzMarkDone(uint8_t act) { pet.lzDay[act - FUN_DOJO] = (uint16_t)pet.dayFull(); }
static bool quizHas(int16_t dex) { return thumbs.get(dex) != nullptr; }

static void lzDeny(const char *msg) {
  toast(msg);
  sfxPlay(SFX_DENY);
}

// 10.C: valida saldo na reserva de Lazer antes de abrir a confirmacao (sem debitar)
static bool lzHasEnergy(uint8_t act) {
  const uint8_t cost = funEnergyCost(act);
  if (!cost) return true;
  energySync();
  if (energyCanSpend(gEnergy.lazer, cost)) return true;
  energyToastLack(true, cost);
  sfxPlay(SFX_DENY);
  return false;
}

// 10.C: debita 1 vez na reserva de Lazer e grava energySave() antes dos outros saves.
// Falha de saldo ou de persistencia informa erro e nao consolida a atividade.
static bool lzCommitEnergy(uint8_t act, EnergyPool &enBackup) {
  energySync();
  bool wasFull = false;
  const uint32_t now = gEnergyClockOk ? energyClockNow() : 0u;
  const LazerCommitRes res =
      lazerSessionCharge(lzSess, gEnergy.lazer, act, now, energySave, &wasFull, &enBackup);
  if (res == LZ_COMMIT_OK) {
    energyNoteSpend(true, wasFull);
    return true;
  }
  if (res == LZ_COMMIT_NO_ENERGY) {
    energyToastLack(true, funEnergyCost(act));
    sfxPlay(SFX_DENY);
  } else if (res == LZ_COMMIT_SAVE_ERR) {
    lzDeny(T(S_EN_SAVE_ERR));
  }
  return false;
}

// ---------- entrar ----------

// desde la lista: false (con su aviso) si hoy no se puede; true = ya esta en fnStage FN_PLAY
bool lazerStart(uint8_t act) {
  if (!pet.dayFull()) { lzDeny(T(S_TIME_UNSET)); return false; }
  if (lzUsed(act)) { lzDeny(T(S_LZ_DONE)); return false; }
  lzSt = 0;
  lzPage = 0;
  const uint32_t now = pet.lastSeenEpoch;
  if (act == FUN_DOJO) {
    dojoN = 0;
    if (!pet.vacant && !pet.isEgg()) dojoCand[dojoN++] = -1;
    static int *ord = nullptr;
    if (!ord) ord = (int *)ps_malloc(PET_DEX_MAX * sizeof(int));
    int n = (ord && farmReady()) ? farmFavOrder(ord) : 0;
    for (int k = 0; k < n && dojoN < 64; k++) dojoCand[dojoN++] = farmAt(ord[k]).speciesId;
    if (!dojoN) { lzDeny(T(S_NO_PARTNER)); return false; }
    idleRollDay(gIdle, now);
    if (gIdle.trainToday >= IDLE_TRAIN_MAX_DAY) { lzDeny(T(S_DOJO_CAP)); return false; }
  } else if (act == FUN_QUIZ) {
    if (!quizBuild(esp_random(), pet.unlockedRegions(), quizHas, lzQuiz)) { lzDeny(T(S_LZ_NEED_SD)); return false; }
  } else if (act == FUN_SAFARI) {
    if (!farmLoadOk()) { lzDeny(T(S_LZ_NEED_SD)); return false; }
    if (safariRecent(pet.lzSaf, now) >= SAFARI_CAP) { lzDeny(T(S_SAFARI_CAP)); return false; }
    lzDex = safariSpecies(pet.luckSeed, pet.dayFull(), pet.unlockedRegions(), pet.farmReg, pet.speciesId, lzReg);
    if (!lzDex) { lzDeny(T(S_SAFARI_NONE)); return false; }
  }
  fnAct = act;
  fnMine = false;
  fnStage = FN_PLAY;
  energySync();
  lazerSessionBegin(lzSess, lzSessSeq);
  lzQuizPaid = false;
  sfxPlay(SFX_TAP);
  return true;
}

// deslizar a la derecha: true = vuelve a la lista; false = se queda (en el dojo, de la eleccion del atributo a la del Pokemon)
bool lazerSwipe() {
  if (fnAct == FUN_DOJO && lzSt == 1) { lzSt = 0; return false; }
  if (fnAct == FUN_QUIZ && (lzSt == 1 || lzSt == 2)) return false;  // ya pagado: se acaba la ronda
  return true;
}

static void lzBack() {
  fnStage = FN_LIST;
  countWho();
}

// ---------- dibujos comunes ----------

static void lzText(const char *t, int y, int size, uint16_t col) {
  gfx->setTextColor(col);
  while (size > 1 && textW(t, size) > UI_TEXT_W) size--;
  setSize(size);
  setCur(centerX(t, size), y);
  printT(t);
}

static void lzThumb(int16_t dex, int x, int y, int cell, int scale, bool sil) {
  const uint8_t *th = thumbs.get(dex);
  if (th) drawThumbIn(th, x, y, scale, sil, cell);
}

// ---------- Dojo ----------

static void renderDojo() {
  uiBg(UI_BG_DAY);
  if (lzSt == 0) {
    funHeader(T(S_DOJO_PICK), UI_INK);
    for (int i = 0; i < 6; i++) {
      int k = lzPage * 6 + i;
      if (k >= dojoN) break;
      int x = FP_X0 + (i % 3) * FP_CELL, y = FP_Y0 + (i / 3) * FP_CELL_H;
      gfx->drawRoundRect(x, y, FP_CELL - 6, FP_CELL_H - 6, 12, UI_TRACK);
      int16_t dex = dojoCand[k] < 0 ? pet.speciesId : dojoCand[k];
      const uint8_t *th = thumbs.get(dex);
      if (th) drawThumbIn(th, x + (FP_CELL - FP_CELL_H) / 2, y, 2, false, FP_CELL_H - 6);
    }
    lzText(T(S_SWIPE_R_BACK), 330, 2, UI_HINT);
    return;
  }
  const int16_t dex = dojoCand[lzSel] < 0 ? pet.speciesId : dojoCand[lzSel];
  funHeader(T(S_DOJO_STAT), UI_INK);
  lzThumb(dex, CX - 48, 92, 96, 2, false);
  uint8_t cur[3];
  if (dojoCand[lzSel] < 0) {
    cur[0] = pet.trAtk; cur[1] = pet.trDef; cur[2] = pet.trSpe;
  } else {
    PetRec r;
    memset(cur, 0, sizeof(cur));
    if (farmPeek(dex, r)) { cur[0] = r.trAtk; cur[1] = r.trDef; cur[2] = r.trSpe; }
  }
  static const StrId NM[3] = { S_STAT_ATK, S_STAT_DEF, S_STAT_SPE };
  for (int s = 0; s < 3; s++) {
    char b[40];
    snprintf(b, sizeof(b), "%s  %u/100", T(NM[s]), (unsigned)cur[s]);
    funButton(206 + s * 60, b, cur[s] >= 100 ? UI_TRACK : UI_BAR_OK);
  }
  char e[16], c[16], l[56];
  snprintf(e, sizeof(e), T(S_EN_COST_FMT), (unsigned)funEnergyCost(FUN_DOJO));
  snprintf(c, sizeof(c), T(S_PTS_COST_FMT), (unsigned)FUN_COST[FUN_DOJO]);
  snprintf(l, sizeof(l), "+1  %s  %s  %u/%u", e, c, (unsigned)gIdle.trainToday, (unsigned)IDLE_TRAIN_MAX_DAY);
  lzText(l, 396, 2, UI_INK);
}

static void dojoTap(int16_t x, int16_t y) {
  if (lzSt == 0) {
    if (x < FP_X0 || y < FP_Y0) return;
    int c = (x - FP_X0) / FP_CELL, r = (y - FP_Y0) / FP_CELL_H;
    if (c > 2 || r > 1) return;
    int k = lzPage * 6 + r * 3 + c;
    if (k >= dojoN) return;
    lzSel = k;
    lzSt = 1;
    sfxPlay(SFX_TAP);
    return;
  }
  for (int s = 0; s < 3; s++) {
    if (!inButton(x, y, 206 + s * 60)) continue;
    idleRollDay(gIdle, pet.lastSeenEpoch);
    uint8_t cur = 0;
    if (dojoCand[lzSel] < 0) {
      cur = s == 0 ? pet.trAtk : s == 1 ? pet.trDef : pet.trSpe;
    } else {
      PetRec r;
      if (!farmPeek(dojoCand[lzSel], r)) { lzDeny(T(S_LZ_NEED_SD)); return; }
      cur = s == 0 ? r.trAtk : s == 1 ? r.trDef : r.trSpe;
    }
    if (gIdle.trainToday >= IDLE_TRAIN_MAX_DAY) { lzDeny(T(S_DOJO_CAP)); return; }
    if (cur >= 100) { lzDeny(T(S_DOJO_MAXED)); return; }
    if (!lzHasEnergy(FUN_DOJO)) return;
    if (!canPay(FUN_COST[FUN_DOJO])) return;
    dojoStat = s;
    fnAsk = ASK_DOJO;
    return;
  }
}

static int16_t dojoFarmDexAt(int i) { return farmAt(i).speciesId; }

// confirmado: valida tudo -> energia (energySave) -> SD (granja) -> pontos -> tpidle -> pet
static void dojoDo() {
  if (lzUsed(FUN_DOJO)) { lzDeny(T(S_LZ_DONE)); return; }
  idleRollDay(gIdle, pet.lastSeenEpoch);
  uint8_t hoy = gIdle.trainToday;
  uint8_t tr;
  PetRec r;
  const bool mine = dojoCand[lzSel] < 0;
  if (!mine && !dojoFarmHas(farmCount(), dojoFarmDexAt, dojoCand[lzSel])) { lzBack(); lzDeny(T(S_SAFARI_ERR)); return; }
  if (mine) {
    tr = dojoStat == 0 ? pet.trAtk : dojoStat == 1 ? pet.trDef : pet.trSpe;
  } else {
    if (!farmPeek(dojoCand[lzSel], r)) { lzDeny(T(S_LZ_NEED_SD)); return; }
    tr = dojoStat == 0 ? r.trAtk : dojoStat == 1 ? r.trDef : r.trSpe;
  }
  if (!dojoTrain(hoy, tr)) { lzDeny(T(S_DOJO_CAP)); return; }
  if (!canPay(FUN_COST[FUN_DOJO])) return;
  EnergyPool enBackup;
  if (!lzCommitEnergy(FUN_DOJO, enBackup)) return;
  if (!mine) {
    (dojoStat == 0 ? r.trAtk : dojoStat == 1 ? r.trDef : r.trSpe) = tr;
    if (!farmPut(pet, r)) {
      lazerSessionRollback(lzSess, gEnergy.lazer, enBackup, energySave);
      lzDeny(T(S_SAFARI_ERR));
      return;
    }
  }
  if (!funPay(FUN_COST[FUN_DOJO])) {
    lazerSessionRollback(lzSess, gEnergy.lazer, enBackup, energySave);
    return;
  }
  if (mine) (dojoStat == 0 ? pet.trAtk : dojoStat == 1 ? pet.trDef : pet.trSpe) = tr;
  gIdle.trainToday = hoy;
  lzMarkDone(FUN_DOJO);
  idleSave();
  pet.markDirty();
  pet.flushSave();
  static const StrId NM[3] = { S_STAT_ATK, S_STAT_DEF, S_STAT_SPE };
  static char msg[32];
  snprintf(msg, sizeof(msg), T(S_DOJO_UP_FMT), T(NM[dojoStat]));
  sfxPlay(SFX_MEDAL);
  lzBack();
  toast(msg);
}

// ---------- Quien es ese Pokemon? ----------

#define QZ_BTN_W ((UI_TEXT_W - 8) / 2)
#define QZ_BTN_Y 300
static void renderQuiz() {
  uiBg(UI_BG_DAY);
  char t[40];
  if (lzSt == 0) {
    funHeader(T(S_QUIZ_TITLE), UI_INK);
    lzText(T(S_QUIZ_RULES), 150, 2, UI_INK);
    lzText("?", 200, 8, UI_BAR_WARN);
    char b[40];
    costLabel(b, sizeof(b), S_ASK_QUIZ, FUN_QUIZ);
    funButton(360, b, UI_BAR_OK);
    return;
  }
  if (lzSt == 3) {
    funHeader(T(S_QUIZ_TITLE), UI_INK);
    snprintf(t, sizeof(t), T(S_QUIZ_SCORE_FMT), (unsigned)lzHits);
    lzText(t, 170, 3, UI_INK);
    snprintf(t, sizeof(t), T(S_QUIZ_GAIN_FMT), (unsigned)lzPts);
    lzText(t, 230, 3, lzPts ? UI_BAR_OK : UI_HINT);
    lzText(T(S_TAP_NEXT), 380, 2, UI_HINT);
    return;
  }
  const QuizQ &q = lzQuiz[lzQi];
  snprintf(t, sizeof(t), T(S_QUIZ_Q_FMT), (unsigned)lzQi + 1);
  funHeader(t, UI_INK);
  lzThumb(q.dex, CX - 96, 90, 192, 3, lzSt == 1);  // silueta; al contestar, con sus colores
  for (int i = 0; i < 4; i++) {
    int x = UI_M + (i % 2) * (QZ_BTN_W + 8), y = QZ_BTN_Y + (i / 2) * 56;
    uint16_t fill = UI_BAR_OK;
    if (lzSt == 2) fill = i == q.right ? UI_BAR_OK : i == lzPicked ? UI_BAR_BAD : UI_TRACK;
    else fill = 0x4C98;
    gfx->fillRoundRect(x, y, QZ_BTN_W, 48, 14, fill);
    gfx->drawRoundRect(x, y, QZ_BTN_W, 48, 14, UI_INK);
    const char *nm = dexName(q.opt[i]);
    int ts = textW(nm, 2) <= QZ_BTN_W - 12 ? 2 : 1;
    gfx->setTextColor(UI_WHITE);
    setSize(ts);
    setCur(x + (QZ_BTN_W - textW(nm, ts)) / 2, y + (ts == 2 ? 17 : 21));
    printT(nm);
  }
  if (lzSt == 2) {
    if (lzPicked == q.right) {
      lzText(T(S_QUIZ_RIGHT), 250, 3, UI_BAR_OK);
    } else {
      snprintf(t, sizeof(t), T(S_QUIZ_WAS_FMT), dexName(q.dex));
      lzText(t, 250, 3, UI_BAR_BAD);
    }
  }
}

static void quizTap(int16_t x, int16_t y) {
  if (lzSt == 0) {
    if (!inButton(x, y, 360)) return;
    if (!lzHasEnergy(FUN_QUIZ) || !canPay(FUN_COST[FUN_QUIZ])) return;
    fnAsk = ASK_QUIZ;
    return;
  }
  if (lzSt == 3) {
    if (millis() - lzAt < 800) return;
    lzBack();
    return;
  }
  if (lzSt == 2) {
    if (millis() - lzAt < 700) return;
    if (++lzQi >= QUIZ_ROUNDS) {  // se acabo: los puntos (pagados uma unica vez)
      if (!lzQuizPaid) {
        lzQuizPaid = true;
        lzPts = quizPoints(lzHits);
        if (lzPts) pet.earn(lzPts, PT_OTHER);
        pet.markDirty();
        pet.flushSave();
      }
      lzSt = 3;
      lzAt = millis();
      sfxPlay(lzPts ? SFX_MEDAL : SFX_TAP);
    } else {
      lzSt = 1;
    }
    return;
  }
  for (int i = 0; i < 4; i++) {
    int bx = UI_M + (i % 2) * (QZ_BTN_W + 8), by = QZ_BTN_Y + (i / 2) * 56;
    if (x < bx || x > bx + QZ_BTN_W || y < by || y > by + 48) continue;
    lzPicked = i;
    if (i == lzQuiz[lzQi].right) lzHits++;
    lzSt = 2;
    lzAt = millis();
    sfxPlay(i == lzQuiz[lzQi].right ? SFX_PLAY : SFX_DENY);
    return;
  }
}

static void quizDo() {
  if (lzUsed(FUN_QUIZ)) { lzDeny(T(S_LZ_DONE)); return; }
  if (!canPay(FUN_COST[FUN_QUIZ])) return;
  EnergyPool enBackup;
  if (!lzCommitEnergy(FUN_QUIZ, enBackup)) return;  // 10.C: debita energia e grava antes de iniciar
  if (!funPay(FUN_COST[FUN_QUIZ])) {
    lazerSessionRollback(lzSess, gEnergy.lazer, enBackup, energySave);
    return;
  }
  lzQuizPaid = false;
  lzMarkDone(FUN_QUIZ);
  pet.markDirty();
  pet.flushSave();
  lzQi = lzHits = 0;
  lzSt = 1;
  sfxPlay(SFX_TAP);
}

// ---------- Cocina ----------

#define CK_Y0 112
#define CK_STEP 76
#define CK_H 66
static void renderCook() {
  uiBg(UI_BG_DAY);
  funHeader(T(S_FUN_COOK), UI_INK);
  char t[48];
  if (pet.mealKind >= MEAL_ATK && pet.mealKind <= MEAL_ALL) {
    lzText(T(S_COOK_ACTIVE), 94, 2, UI_BAR_OK);
  } else {
    lzText(T(S_COOK_RULES), 94, 2, UI_INK);
  }
  const bool busy = pet.mealKind != 0;
  for (int i = 0; i < KITCHEN_RECIPES; i++) {
    const uint8_t rc = i + 1;
    const int y = CK_Y0 + i * CK_STEP;
    const bool ok = !busy && kitchenCan(pet.bag, rc);
    gfx->fillRoundRect(UI_M, y, UI_TEXT_W, CK_H, 14, ok ? FUN_COL[FUN_COOK] : UI_TRACK);
    gfx->drawRoundRect(UI_M, y, UI_TEXT_W, CK_H, 14, UI_INK);
    drawItemIcon(kitchenFruit(rc), UI_M + 4, y + 4);
    snprintf(t, sizeof(t), "%s +%u%%", T(MEAL_NAME[i]), (unsigned)kitchenPct(rc));
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(UI_M + 68, y + 10);
    printT(t);
    snprintf(t, sizeof(t), "%ux %s (%u)  1x %s (%u)", (unsigned)kitchenFruitQty(rc), T(ITEM_NAME[kitchenFruit(rc)]),
             (unsigned)pet.bag[kitchenFruit(rc)], T(ITEM_NAME[ITEM_FISH]), (unsigned)pet.bag[ITEM_FISH]);
    const int cs = textW(t, 2) <= UI_TEXT_W - 68 - 8 ? 2 : 1;  // 8.18: cantidades a 2 si caben
    setSize(cs);
    setCur(UI_M + 68, y + (cs == 2 ? 36 : 40));
    printT(t);
  }
  energySync();
  char e[16], c[16], bal[24], foot[56];
  snprintf(e, sizeof(e), T(S_EN_COST_FMT), (unsigned)funEnergyCost(FUN_COOK));
  snprintf(c, sizeof(c), T(S_PTS_COST_FMT), (unsigned)FUN_COST[FUN_COOK]);
  snprintf(bal, sizeof(bal), T(S_EN_BAL_FMT), (unsigned)gEnergy.lazer.cur, (unsigned)gEnergy.lazer.cap);
  snprintf(foot, sizeof(foot), "%s  %s   %s", e, c, bal);
  lzText(foot, 424, 2, UI_HINT);
}

static void cookTap(int16_t x, int16_t y) {
  if (y < CK_Y0 || x < UI_M || x > UI_M + UI_TEXT_W) return;
  int i = (y - CK_Y0) / CK_STEP;
  if (i >= KITCHEN_RECIPES || (y - CK_Y0) % CK_STEP >= CK_H) return;
  const uint8_t rc = i + 1;
  if (pet.mealKind) { lzDeny(T(S_COOK_ACTIVE)); return; }
  if (!kitchenCan(pet.bag, rc)) { lzDeny(T(S_COOK_LACKS)); return; }
  if (!lzHasEnergy(FUN_COOK)) return;
  if (!canPay(FUN_COST[FUN_COOK])) return;
  lzSel = rc;
  fnAsk = ASK_COOK;
}

static void cookDo() {
  if (lzUsed(FUN_COOK)) { lzDeny(T(S_LZ_DONE)); return; }
  if (pet.mealKind) { lzDeny(T(S_COOK_ACTIVE)); return; }
  if (!kitchenCan(pet.bag, lzSel)) { lzDeny(T(S_COOK_LACKS)); return; }
  if (!canPay(FUN_COST[FUN_COOK])) return;
  EnergyPool enBackup;
  if (!lzCommitEnergy(FUN_COOK, enBackup)) return;
  if (!funPay(FUN_COST[FUN_COOK])) {
    lazerSessionRollback(lzSess, gEnergy.lazer, enBackup, energySave);
    return;
  }
  const Meal m = kitchenCook(pet.bag, lzSel);
  pet.mealKind = m.kind;
  pet.mealPct = m.pct;
  lzMarkDone(FUN_COOK);
  pet.markDirty();
  pet.flushSave();
  static char msg[40];
  snprintf(msg, sizeof(msg), T(S_COOK_DONE_FMT), T(MEAL_NAME[m.kind - 1]));
  sfxPlay(SFX_MEDAL);
  lzBack();
  toast(msg);
}

// ---------- Zona Safari ----------

static void renderSafari() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillRect(0, 0, SCR_W, 200, C565(0xa8, 0xdc, 0xf8));
  gfx->fillRect(0, 200, SCR_W, SCR_H - 200, C565(0x78, 0xc0, 0x60));
  funHeader(T(S_FUN_SAFARI), UI_INK);
  char t[48];
  if (lzSt == 1) {
    lzThumb(lzDex, CX - 96, 96, 192, 3, !lzCaught);
    if (lzCaught) snprintf(t, sizeof(t), T(S_SAFARI_WON_FMT), dexName(lzDex));
    else snprintf(t, sizeof(t), "%s", T(S_SAFARI_LOST));
    lzText(t, 330, 3, UI_INK);  // sobre la hierba el verde/rojo no se lee
    lzText(T(S_TAP_NEXT), 400, 2, UI_INK);
    return;
  }
  lzText(T((StrId)(S_REGION_1 + lzReg)), 92, 2, UI_INK);
  lzThumb(lzDex, CX - 96, 110, 192, 3, false);
  lzText(dexName(lzDex), 312, 3, UI_INK);
  snprintf(t, sizeof(t), T(S_SAFARI_CHANCE_FMT), (unsigned)safariChancePct(pet.luck()));
  lzText(t, 342, 2, UI_INK);
  char b[40];
  costLabel(b, sizeof(b), S_SAFARI_TRY, FUN_SAFARI);
  funButton(380, b, UI_BAR_OK);
}

static void safariTap(int16_t x, int16_t y) {
  if (lzSt == 1) {
    if (millis() - lzAt < 800) return;
    lzBack();
    return;
  }
  if (!inButton(x, y, 380)) return;
  if (!lzHasEnergy(FUN_SAFARI) || !canPay(FUN_COST[FUN_SAFARI])) return;
  fnAsk = ASK_SAFARI;
}

// confirmado: valida tudo -> energia (energySave) -> tirada e SD -> pontos -> pet
static void safariDo() {
  if (lzUsed(FUN_SAFARI)) { lzDeny(T(S_LZ_DONE)); return; }
  const uint32_t now = pet.lastSeenEpoch;
  if (!now || safariRecent(pet.lzSaf, now) >= SAFARI_CAP) { lzDeny(T(S_SAFARI_CAP)); return; }
  if (!farmLoadOk()) { lzDeny(T(S_LZ_NEED_SD)); return; }
  if (!canPay(FUN_COST[FUN_SAFARI])) return;
  EnergyPool enBackup;
  if (!lzCommitEnergy(FUN_SAFARI, enBackup)) return;
  const bool got = safariRoll(esp_random(), pet.luck());
  if (got && !teamSafariAdmit(lzDex, (uint8_t)pet.level(), now)) {
    lazerSessionRollback(lzSess, gEnergy.lazer, enBackup, energySave);
    lzDeny(T(S_SAFARI_ERR));
    return;
  }
  if (!funPay(FUN_COST[FUN_SAFARI])) {
    lazerSessionRollback(lzSess, gEnergy.lazer, enBackup, energySave);
    return;
  }
  lzMarkDone(FUN_SAFARI);
  if (got) safariStamp(pet.lzSaf, now);
  pet.markDirty();
  pet.flushSave();
  lzCaught = got;
  lzSt = 1;
  lzAt = millis();
  sfxPlay(got ? SFX_MEDAL : SFX_DENY);
  Serial.printf("safari: dex=%d region=%u %s\n", lzDex, lzReg, got ? "capturado" : "fugio");
}

// ---------- entradas desde fun.ino ----------

void lazerRender() {
  switch (fnAct) {
    case FUN_DOJO: renderDojo(); break;
    case FUN_QUIZ: renderQuiz(); break;
    case FUN_COOK: renderCook(); break;
    default: renderSafari();
  }
}

void lazerTap(int16_t x, int16_t y) {
  switch (fnAct) {
    case FUN_DOJO: dojoTap(x, y); break;
    case FUN_QUIZ: quizTap(x, y); break;
    case FUN_COOK: cookTap(x, y); break;
    default: safariTap(x, y);
  }
}

// el jugador dijo SI a gastar los puntos de la pregunta a
void lazerAsk(uint8_t a) {
  if (a == ASK_DOJO) dojoDo();
  else if (a == ASK_QUIZ) quizDo();
  else if (a == ASK_COOK) cookDo();
  else safariDo();
}

// pagina siguiente de la eleccion del dojo (deslizar a la izquierda)
void lazerNextPage() {
  if (fnAct == FUN_DOJO && lzSt == 0 && dojoN > 6) lzPage = (lzPage + 1) % ((dojoN + 5) / 6);
}

// el icono de cada una en una caja de 48x48 (los de las cuatro de siempre estan en fun.ino)
void drawLazerIcon(uint8_t a, int x, int y) {
  switch (a) {
    case FUN_DOJO:  // pesa
      gfx->fillRect(x + 12, y + 22, 24, 5, C565(0x60, 0x60, 0x68));
      gfx->fillRoundRect(x + 4, y + 12, 9, 25, 3, UI_INK);
      gfx->fillRoundRect(x + 35, y + 12, 9, 25, 3, UI_INK);
      gfx->fillRoundRect(x + 11, y + 16, 7, 17, 2, C565(0x60, 0x60, 0x68));
      gfx->fillRoundRect(x + 30, y + 16, 7, 17, 2, C565(0x60, 0x60, 0x68));
      break;
    case FUN_QUIZ:  // silueta con interrogante
      gfx->fillCircle(x + 24, y + 24, 20, UI_INK);
      gfx->setTextColor(UI_WHITE);
      setSize(4);
      setCur(x + 14, y + 10);
      printT("?");
      break;
    case FUN_COOK:  // olla con vapor
      gfx->fillRoundRect(x + 6, y + 22, 36, 20, 6, C565(0x70, 0x70, 0x78));
      gfx->fillRect(x + 4, y + 20, 40, 4, UI_INK);
      gfx->drawFastVLine(x + 16, y + 6, 10, UI_WHITE);
      gfx->drawFastVLine(x + 24, y + 4, 12, UI_WHITE);
      gfx->drawFastVLine(x + 32, y + 6, 10, UI_WHITE);
      break;
    default:  // pokeball
      for (int dy = -20; dy <= 20; dy++) {
        int hw = (int)sqrtf((float)(400 - dy * dy));
        gfx->drawFastHLine(x + 24 - hw, y + 24 + dy, 2 * hw + 1, dy < 0 ? UI_BAR_BAD : UI_WHITE);
      }
      gfx->drawCircle(x + 24, y + 24, 20, UI_INK);
      gfx->drawFastHLine(x + 4, y + 24, 41, UI_INK);
      gfx->fillCircle(x + 24, y + 24, 6, UI_WHITE);
      gfx->drawCircle(x + 24, y + 24, 6, UI_INK);
  }
}

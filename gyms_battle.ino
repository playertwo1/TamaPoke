// Batalha de gimnasio: combate automatico y resultado, sin animacion.
#include "battle_gym.h"

static BattleState gyBattleState;
static BattleLog gyBattleLog;
static uint16_t gyBattleLevels[3];
static uint8_t gyBattleBonds[3];
static BattleReward gyBattleReward;

static uint8_t *gymBattleFarmBond(int slot) { return &gyBattleBonds[slot]; }

static bool gymBattleAvailable() { return gyFriend < 0 && !gyHelper; }

static void gymBattleLabel(int y, const char *label) {
  setSize(2);
  setCur(centerX(label, 2), y);
  printT(label);
}

static void renderGymBattleMode() {
  gfx->fillRoundRect(CX - 76, 166, 152, 30, 10, UI_BAR_OK);
  gfx->setTextColor(UI_WHITE);
  gymBattleLabel(173, T(S_GYM_BATTLE));
}

static void startGymBattle() {
  const uint8_t difficulty = foeDifficulty();
  battleGymInit(gyBattleState, teamA, gyBattleLevels, gyBattleBonds,
                foe().team, difficulty, esp_random());
  gyBattleLog.n = 0;
  gyBattleLog.overflow = false;
  battleRun(gyBattleState, gyBattleLog);
  gyEndAt = millis();
  gyStage = GY_BATTLE;
  Serial.printf("batalla r=%u g=%u liga=%d miembro=%u ganador=%u turnos=%u\n",
                gyRegion, gySel, gyLeague, lgMember, gyBattleState.winner, gyBattleState.turn);
}

static void beginGymBattle() {
  if (!gymStartAttempt()) return;
  gyBattleLevels[0] = pet.level();
  gyBattleBonds[0] = pet.bond;
  for (int i = 0; i < 2; ++i)
    gyBattleLevels[i + 1] = farmLevel(farmAt(farmPick[i]), pet.lastSeenEpoch);
  startGymBattle();
}

static void renderGymBattleResult() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  const bool won = gyBattleState.winner == 0;
  char t[64];
  if (won) snprintf(t, sizeof(t), T(S_BATTLE_WON_FMT), (unsigned)gyBattleState.turn);
  else snprintf(t, sizeof(t), T(S_BATTLE_LOST_FMT), (unsigned)gyBattleState.turn);
  gfx->setTextColor(won ? UI_BAR_OK : UI_BAR_BAD);
  gymBattleLabel(76, t);
  drawTeamThumbs(teamDex, 112);
  gfx->setTextColor(UI_INK);
  gymBattleLabel(203, foeName());
  drawTeamThumbs(foe().team, 232);
  for (int slot = 0; slot < 6; ++slot) {
    if (battleSlot(gyBattleState, slot).hp) continue;
    const int x = CX - 140 + (slot % 3) * 100;
    const int y = slot < 3 ? 112 : 232;
    gfx->drawLine(x + 8, y + 8, x + 55, y + 55, UI_BAR_BAD);
    gfx->drawLine(x + 8, y + 55, x + 55, y + 8, UI_BAR_BAD);
  }
  gfx->setTextColor(UI_HINT);
  gymBattleLabel(372, T(S_TAP_NEXT));
}

static void gymBattleResultTap() {
  if (millis() - gyEndAt < 1500) return;
  const bool won = gyBattleState.winner == 0;
  if (won && gymAdvanceLeague()) {
    startGymBattle();
    return;
  }
  finishGym(won);
  gyBattleReward = {};
  if (!gyPractice && won) {
    gyBattleReward = battleReward(foeDifficulty(), esp_random());
    pet.earn(gyBattleReward.points, PT_REWARD);
    if (gyBattleReward.rareEgg && pet.bag[ITEM_EGG_RARE] < 999) {
      ++pet.bag[ITEM_EGG_RARE];
      pet.markDirty();
    } else {
      gyBattleReward.rareEgg = false;
    }
  }
}

static void renderGymBattleRewards() {
  if (!gyBattleReward.points) return;
  char t[64];
  gfx->setTextColor(UI_BAR_OK);
  snprintf(t, sizeof(t), T(S_BATTLE_POINTS_FMT), (unsigned)gyBattleReward.points);
  gymBattleLabel(324, t);
  if (gyBattleReward.rareEgg) {
    snprintf(t, sizeof(t), T(S_ALSO_GOT_FMT), T(ITEM_NAME[ITEM_EGG_RARE]));
    gymBattleLabel(348, t);
  }
}

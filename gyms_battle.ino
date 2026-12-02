// Batalha de ginásio: combate automático, replay e resultado.
#include "battle_gym.h"
#include "battle_replay.h"

static BattleState gyBattleState;
static BattleLog gyBattleLog;
static uint16_t gyBattleLevels[3];
static uint8_t gyBattleBonds[3];
static BattleReward gyBattleReward;
#define GY_REPLAY_CELL 120  // casilla de cada miniatura (40x40 a 3x)
static Replay gyReplay;
static uint8_t gyReplayPrevHp[6], gyReplaySpeed;
static uint16_t gyReplayHead, gyReplayFrames, gyReplayActionMs;
static uint32_t gyReplayStart, gyReplayClockAt, gyReplayElapsed;

static uint8_t *gymBattleFarmBond(int slot) { return &gyBattleBonds[slot]; }

static bool gymBattleAvailable() { return gyFriend < 0 && !gyHelper; }

static void gymBattleLabel(int y, const char *label) {
  setSize(2);
  setCur(centerX(label, 2), y);
  printT(label);
}

static void renderGymBattleMode() {
  gfx->fillRoundRect(UI_M, GY_BATTLE_Y, GY_ACTION_W, GY_ACTION_H, 10, UI_BAR_OK);
  gfx->setTextColor(UI_WHITE);
  gymBattleLabel(GY_BATTLE_Y + 16, T(S_GYM_BATTLE));
}

static void startGymBattle() {
  const uint8_t difficulty = foeDifficulty();
  battleGymInit(gyBattleState, teamA, gyBattleLevels, gyBattleBonds,
                foe().team, difficulty, esp_random());
  gyBattleLog.n = 0;
  gyBattleLog.overflow = false;
  battleRun(gyBattleState, gyBattleLog);
  bool present[6];
  for (int slot = 0; slot < 6; ++slot)
    present[slot] = battleSlot(gyBattleState, slot).maxHp > 0;
  replayInit(gyReplay, gyBattleLog, present);
  gyReplayActionMs = replayActionMs(gyReplay.actions);
  gyReplayStart = gyReplayClockAt = millis();
  gyReplayElapsed = gyReplayFrames = 0;
  gyReplaySpeed = 1;
  gyStage = GY_REPLAY;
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

// consola (GYMBATTLE r k): lucha de prueba con el pet y los 2 primeros de la granja; con menos
// de 2 en la granja, el pet ocupa los tres puestos (solo prueba: no toca la granja ni da premios)
void gymsPracticeBattle(uint8_t region, uint8_t gym) {
  gymsPractice(region, gym);
  gyHelper = false;
  gyBattle = true;
  if (farmCount() >= 2) {
    farmPick[0] = 0;
    farmPick[1] = 1;
    toOrder();
    return;
  }
  for (int i = 0; i < 3; ++i) {
    teamDex[i] = pet.speciesId;
    teamA[i] = petAthlete();
    gyBattleLevels[i] = pet.level();
    gyBattleBonds[i] = pet.bond;
  }
  startGymBattle();
}

static void renderGymBattleResult() {
  uiBg(UI_BG_DAY);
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
    const int x = GY_THUMB_X(slot % 3);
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

static void gymReplayActionText(int actor, int target, uint16_t color) {
  const BattleEvent &event = gyBattleLog.ev[gyReplayHead];
  char line[160];
  const char *a = actor < 6 ? dexName(battleSlot(gyBattleState, actor).dex) : "";
  const char *b = target < 6 ? dexName(battleSlot(gyBattleState, target).dex) : "";
  if (event.type >= BE_ATTACK && event.type < BE_FAINT) {
    const int quarters = event.type - BE_ATTACK;
    gymReplayFormat(line, sizeof(line), S_REPLAY_ATTACK, a, b);
    const size_t len = strlen(line);
    if (quarters != 4) {
      const char *suffix = T(!quarters ? S_REPLAY_IMMUNE : quarters < 4 ? S_REPLAY_WEAK : S_REPLAY_SUPER);
      snprintf(line + len, sizeof(line) - len, "%s", suffix);
    }
  } else if (event.type >= BE_FAINT && event.type < BE_HEAL) {
    gymReplayFormat(line, sizeof(line), S_REPLAY_KO, a, b);
  } else if (event.type == BE_SUPPORT || event.type == BE_INTIMIDATE) {
    gymReplayFormat(line, sizeof(line), S_REPLAY_USE, a, gymReplayEffect(event.value));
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
  const int size = textW(line, 2) <= UI_TEXT_W ? 2 : 1;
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
  const uint8_t *thumb = thumbs.get(dex);
  if (thumb) drawThumbIn(thumb, x - GY_REPLAY_CELL / 2, y, 3, animated <= 0, GY_REPLAY_CELL);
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
  const int barY = y + GY_REPLAY_CELL + 4;
  gfx->fillRect(x - 60, barY, 120, 10, UI_TRACK);
  if (animated > 0) {
    const uint16_t hpColor = animated > 127 ? UI_BAR_OK : animated > 51 ? UI_BAR_WARN : UI_BAR_BAD;
    gfx->fillRect(x - 60, barY, (120 * animated + 254) / 255, 10, hpColor);
  }
  setSize(1);
  for (int stat = 0; stat < 5; ++stat) {
    const int stage = gyReplay.view.stage[slot][stat];
    if (!stage) continue;
    const int sx = x - 57 + stat * 23, sy = barY + 14;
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
  uiBg(UI_BG_DAY);
  gymReplayText(20, foeName(), UI_INK, 2);
  char turn[8];
  snprintf(turn, sizeof(turn), "T%u", (unsigned)event.turn);
  gymReplayText(47, turn, UI_HINT, 1);
  for (int slot = 0; slot < 6; ++slot) gymReplayMon(slot, actor, target, progress, color);
  gymReplaySide(1, 214);
  gymReplaySide(0, 428);
  if (gyReplay.view.trickRoom) gymReplayText(258, gymReplayEffect(EFF_TRICK_ROOM), UI_HINT, 1);
  gymReplayActionText(actor, target, color);
  gymReplayText(SCR_H - 32, T(S_REPLAY_HINT), UI_HINT, 1);
}

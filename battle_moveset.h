#pragma once
#include <string.h>
#include "battle.h"
#include "battle_moves.h"

namespace battle_moveset_detail {

constexpr int LEARNED_MAX = 40;

static inline bool isDamage(uint8_t move) {
  return move < BMOVE_COUNT && BMOVES[move].cat != 2 && BMOVES[move].power > 0;
}

static inline bool contains(const uint8_t moves[], int count, uint8_t move) {
  for (int i = 0; i < count; ++i)
    if (moves[i] == move) return true;
  return false;
}

static inline uint8_t legacySupport(uint8_t supportSel) {
  const int effect = int(supportSel) - 1;
  if (!battleIsSupportId(effect)) return BATTLE_MOVE_STD;
  const int move = battleStatusMoveOfEffect(effect);
  if (move < 0) return BATTLE_MOVE_STD;
  return move;
}

static inline uint8_t fallbackAttack(uint8_t type) {
  uint8_t weakest = BATTLE_MOVE_STD;
  for (int i = 0; i < BMOVE_COUNT; ++i) {
    if (BMOVES[i].type != type || !isDamage(i)) continue;
    if (weakest == BATTLE_MOVE_STD || BMOVES[i].power < BMOVES[weakest].power) weakest = i;
  }
  if (weakest != BATTLE_MOVE_STD) return weakest;
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (isDamage(i) && strcmp(BMOVE_NAME_EN[i], "Tackle") == 0) return i;
  return BATTLE_MOVE_STD;
}

// Devuelve la posicion en learned. Los empates conservan el orden de aprendizaje.
static inline int bestAttack(const uint8_t learned[], const int scores[], int count,
                             const uint8_t chosen[4], uint8_t skipType = BATTLE_TYPE_NONE) {
  int best = -1, bestScore = 0;
  for (int i = 0; i < count; ++i) {
    const uint8_t move = learned[i];
    if (scores[i] <= bestScore || BMOVES[move].type == skipType || contains(chosen, 4, move)) continue;
    best = i;
    bestScore = scores[i];
  }
  return best;
}

}  // namespace battle_moveset_detail

static inline int battleLearned(uint16_t dex, uint16_t level, uint8_t out[40]) {
  using battle_moveset_detail::LEARNED_MAX;
  if (dex < 1 || dex > BMOVE_SPECIES) return 0;
  bool seen[BMOVE_COUNT] = {};
  int count = 0;
  for (int i = BLEARN_START[dex - 1]; i < BLEARN_START[dex]; ++i) {
    const BLearn& entry = BLEARN[i];
    if (entry.level > level) break;
    if (entry.move >= BMOVE_COUNT || seen[entry.move]) continue;
    seen[entry.move] = true;
    if (count == LEARNED_MAX) {
      memmove(out, out + 1, LEARNED_MAX - 1);
      --count;
    }
    out[count++] = entry.move;
  }
  return count;
}

static inline void battleAutoMoves(uint16_t dex, uint16_t level, uint8_t supportSel, uint8_t out[4]) {
  using namespace battle_moveset_detail;
  for (int i = 0; i < 4; ++i) out[i] = BATTLE_MOVE_STD;

  uint8_t learned[LEARNED_MAX];
  const int count = battleLearned(dex, level, learned);
  const bool validDex = dex >= 1 && dex <= BATTLE_COUNT;
  const uint8_t type1 = validDex ? battleType1(dex) : uint8_t(BATTLE_TYPE_NONE);
  const uint8_t type2 = validDex ? battleType2(dex) : uint8_t(BATTLE_TYPE_NONE);
  uint8_t support = legacySupport(supportSel);
  for (int i = count - 1; support == BATTLE_MOVE_STD && i >= 0; --i) {
    if (battleIsSupportId(BMOVES[learned[i]].eff)) support = learned[i];
  }

  int scores[LEARNED_MAX] = {};
  for (int i = 0; i < count; ++i) {
    if (!isDamage(learned[i])) continue;
    const BMove& move = BMOVES[learned[i]];
    const int stab = move.type == type1 || move.type == type2 ? 3 : 2;
    // Valor multiplicado por 200 para comparar sin perder precision.
    scores[i] = move.power * stab * (move.acc ? move.acc : 100);
  }

  const int primary = bestAttack(learned, scores, count, out);
  out[0] = primary >= 0 ? learned[primary] : fallbackAttack(type1);
  int used = 1;
  if (primary >= 0) {
    const int coverage = bestAttack(learned, scores, count, out, BMOVES[out[0]].type);
    if (coverage >= 0 && 2 * scores[coverage] >= scores[primary]) out[used++] = learned[coverage];
  }
  while (used < 4) {
    if (used == 3 && support != BATTLE_MOVE_STD && !contains(out, used, support)) break;
    const int next = bestAttack(learned, scores, count, out);
    if (next < 0) break;
    out[used++] = learned[next];
  }
  if (used < 4 && support != BATTLE_MOVE_STD && !contains(out, used, support)) out[used] = support;
}

static inline void battleResolveMoves(uint16_t dex, uint16_t level, const uint8_t saved[4],
                                      uint8_t supportSel, uint8_t out[4]) {
  using namespace battle_moveset_detail;
  if (!saved[0] && !saved[1] && !saved[2] && !saved[3]) {
    battleAutoMoves(dex, level, supportSel, out);
    return;
  }

  uint8_t learned[LEARNED_MAX];
  const int count = battleLearned(dex, level, learned);
  const uint8_t support = legacySupport(supportSel);
  int used = 0;
  bool hasDamage = false;
  for (int i = 0; i < 4; ++i) {
    if (saved[i] < 1 || saved[i] > BMOVE_COUNT) continue;
    const uint8_t move = saved[i] - 1;
    if (move != support && !contains(learned, count, move)) continue;
    if (contains(out, used, move)) continue;
    out[used++] = move;
    hasDamage |= isDamage(move);
  }
  for (int i = used; i < 4; ++i) out[i] = BATTLE_MOVE_STD;
  if (!hasDamage) {
    uint8_t automatic[4];
    battleAutoMoves(dex, level, supportSel, automatic);
    out[used < 4 ? used : 3] = automatic[0];
  }
}

static inline uint8_t battleNextMove(uint16_t dex, uint16_t level, const uint8_t cur[4],
                                     int slot, uint8_t supportSel) {
  using namespace battle_moveset_detail;
  if (slot < 0 || slot >= 4) return BATTLE_MOVE_STD;

  uint8_t choices[LEARNED_MAX + 2];
  int count = battleLearned(dex, level, choices);
  const uint8_t support = legacySupport(supportSel);
  if (support != BATTLE_MOVE_STD && !contains(choices, count, support)) choices[count++] = support;
  if (slot != 0) choices[count++] = BATTLE_MOVE_STD;

  uint8_t others[3];
  int used = 0;
  bool otherDamage = false;
  for (int i = 0; i < 4; ++i) {
    if (i == slot) continue;
    others[used++] = cur[i];
    otherDamage |= isDamage(cur[i]);
  }
  int start = 0;
  for (int i = 0; i < count; ++i) {
    if (choices[i] != cur[slot]) continue;
    start = i + 1;
    break;
  }
  for (int offset = 0; offset < count; ++offset) {
    const uint8_t move = choices[(start + offset) % count];
    if (!otherDamage && !isDamage(move)) continue;
    if (move != BATTLE_MOVE_STD && contains(others, used, move)) continue;
    return move;
  }
  if (otherDamage || isDamage(cur[slot])) return cur[slot];

  uint8_t automatic[4];
  battleAutoMoves(dex, level, supportSel, automatic);
  return automatic[0];
}

static inline void battleEncodeMoves(const uint8_t idx[4], uint8_t saved[4]) {
  for (int i = 0; i < 4; ++i) saved[i] = idx[i] == BATTLE_MOVE_STD ? 0 : idx[i] + 1;
}

// Atleta del jugador (companero o granja): el conjunto guardado, validado; si nunca lo toco, el padrao
// automatico. supportSel = el del atleta (efecto + 1). Los rivales NO lo usan (7.12 les monta los suyos).
static inline void athleteApplyMoves(Athlete& a, uint16_t level, const uint8_t saved[4]) {
  uint8_t idx[4];
  battleResolveMoves(a.dex, level, saved, a.supportSel, idx);
  battleEncodeMoves(idx, a.moves);
}

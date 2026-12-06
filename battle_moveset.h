#pragma once
#include <stdio.h>
#include <string.h>
#include "battle.h"
#include "battle_moves.h"

namespace battle_moveset_detail {

constexpr int LEARNED_MAX = 40;

static inline bool isDamage(BMoveId move) {
  return move < BMOVE_COUNT && BMOVES[move].cat != 2 && BMOVES[move].power > 0;
}

static inline bool contains(const BMoveId moves[], int count, BMoveId move) {
  for (int i = 0; i < count; ++i)
    if (moves[i] == move) return true;
  return false;
}

static inline BMoveId legacySupport(uint8_t supportSel) {
  const int effect = int(supportSel) - 1;
  if (!battleIsSupportId(effect)) return BATTLE_MOVE_STD;
  const int move = battleStatusMoveOfEffect(effect);
  if (move < 0) return BATTLE_MOVE_STD;
  return (BMoveId)move;
}

static inline BMoveId fallbackAttack(uint8_t type) {
  BMoveId weakest = BATTLE_MOVE_STD;
  for (int i = 0; i < 162; ++i) {  // 10.E: solo los 162 de antes (BMOVE_LEGACY, definido mas abajo)
    if (BMOVES[i].type != type || !isDamage(i) || battleIsRechargeMove(i)) continue;
    if (weakest == BATTLE_MOVE_STD || BMOVES[i].power < BMOVES[weakest].power) weakest = (BMoveId)i;
  }
  if (weakest != BATTLE_MOVE_STD) return weakest;
  for (int i = 0; i < 162; ++i)
    if (isDamage(i) && strcmp(BMOVE_NAME_EN[i], "Tackle") == 0) return (BMoveId)i;
  return BATTLE_MOVE_STD;
}

// Devuelve la posicion en learned. Los empates conservan el orden de aprendizaje.
static inline int bestAttack(const BMoveId learned[], const int scores[], int count,
                             const BMoveId chosen[4], uint8_t skipType = BATTLE_TYPE_NONE,
                             bool allowRecharge = true) {
  int best = -1, bestScore = 0;
  for (int i = 0; i < count; ++i) {
    const BMoveId move = learned[i];
    if (!allowRecharge && battleIsRechargeMove(move)) continue;
    if (scores[i] <= bestScore || BMOVES[move].type == skipType || contains(chosen, 4, move)) continue;
    best = i;
    bestScore = scores[i];
  }
  return best;
}

}  // namespace battle_moveset_detail

// 10.E: los golpes con indice >= BMOVE_LEGACY (fatias nuevas del catalogo) no entran en lo automatico (rivales, lideres,
// Copa, rutas, conjunto automatico del pet): el equilibrio de las fases 7-9 no cambia. Solo el jugador los elige en
// Escolher golpe (all = true). Los BMOVE_LEGACY primeros son identicos a los de antes.
constexpr int BMOVE_LEGACY = 162;

static inline int battleLearned(uint16_t dex, uint16_t level, BMoveId out[40], bool all = false) {
  using battle_moveset_detail::LEARNED_MAX;
  if (dex < 1 || dex > BMOVE_SPECIES) return 0;
  bool seen[BMOVE_COUNT] = {};
  int count = 0;
  for (int i = BLEARN_START[dex - 1]; i < BLEARN_START[dex]; ++i) {
    const BLearn& entry = BLEARN[i];
    if (entry.level > level) break;
    if (entry.move >= (all ? BMOVE_COUNT : BMOVE_LEGACY) || seen[entry.move]) continue;
    seen[entry.move] = true;
    if (count == LEARNED_MAX) {
      memmove(out, out + 1, (LEARNED_MAX - 1) * sizeof(BMoveId));
      --count;
    }
    out[count++] = entry.move;
  }
  return count;
}

// 8.8: golpes que la especie aprende al subir de oldLevel a newLevel (salta niveles sin problema). Es la
// diferencia de battleLearned(newLevel) menos battleLearned(oldLevel): respeta el tope de la lista y
// no repite lo ya sabido. Orden de aprendizaje; devuelve cuantos (0 si no sube, dex sin tabla...).
static inline int battleNewMoves(uint16_t dex, uint16_t oldLevel, uint16_t newLevel, BMoveId out[40]) {
  if (newLevel <= oldLevel) return 0;
  BMoveId before[40], after[40];
  const int nb = battleLearned(dex, oldLevel, before);
  const int na = battleLearned(dex, newLevel, after);
  int n = 0;
  for (int i = 0; i < na; ++i) {
    bool known = false;
    for (int j = 0; j < nb && !known; ++j) known = before[j] == after[i];
    if (!known) out[n++] = after[i];
  }
  return n;
}

// Texto de la lista de golpes nuevos: regla 8.8 = los 2 primeros, y "+N" con el resto
// ("Slash" / "Slash, Flamethrower" / "Slash, Flamethrower +2"). maxShown 1 deja solo el primero ("Slash +2").
static inline void battleNewMovesText(char *out, size_t cap, const BMoveId moves[], int count, bool pt, int maxShown = 2) {
  out[0] = 0;
  if (!cap) return;
  const int shown = count < maxShown ? count : maxShown;
  size_t len = 0;
  for (int i = 0; i < shown && moves[i] < BMOVE_COUNT; ++i) {
    const int w = snprintf(out + len, cap - len, "%s%s", i ? ", " : "", pt ? BMOVE_NAME_PT[moves[i]] : BMOVE_NAME_EN[moves[i]]);
    if (w < 0 || size_t(w) >= cap - len) return;
    len += w;
  }
  if (count > shown) snprintf(out + len, cap - len, " +%d", count - shown);
}

// Golpes nuevos de la sesion (RAM; no se guardan, no cambian el save): la ficha los marca. 16 pares, el mas viejo sale primero.
struct BNewMoveLog { uint16_t dex[16]; BMoveId move[16]; uint8_t count, head; };
static inline BNewMoveLog &battleNewMoveLog() { static BNewMoveLog log; return log; }

static inline bool battleIsNewMove(uint16_t dex, BMoveId move) {
  const BNewMoveLog &l = battleNewMoveLog();
  for (int i = 0; i < l.count; ++i)
    if (l.dex[i] == dex && l.move[i] == move) return true;
  return false;
}

// Calcula los golpes nuevos de la subida, los anota para la ficha y los devuelve (como battleNewMoves).
static inline int battleNoteNewMoves(uint16_t dex, uint16_t oldLevel, uint16_t newLevel, BMoveId out[40]) {
  const int n = battleNewMoves(dex, oldLevel, newLevel, out);
  BNewMoveLog &l = battleNewMoveLog();
  for (int i = 0; i < n; ++i) {
    if (battleIsNewMove(dex, out[i])) continue;
    l.dex[l.head] = dex;
    l.move[l.head] = out[i];
    l.head = (l.head + 1) % 16;
    if (l.count < 16) ++l.count;
  }
  return n;
}

static inline void battleAutoMoves(uint16_t dex, uint16_t level, uint8_t supportSel, BMoveId out[4]) {
  using namespace battle_moveset_detail;
  for (int i = 0; i < 4; ++i) out[i] = BATTLE_MOVE_STD;

  BMoveId learned[LEARNED_MAX];
  const int count = battleLearned(dex, level, learned);
  const bool validDex = dex >= 1 && dex <= BATTLE_COUNT;
  const uint8_t type1 = validDex ? battleType1(dex) : uint8_t(BATTLE_TYPE_NONE);
  const uint8_t type2 = validDex ? battleType2(dex) : uint8_t(BATTLE_TYPE_NONE);
  BMoveId support = legacySupport(supportSel);
  for (int i = count - 1; support == BATTLE_MOVE_STD && i >= 0; --i) {
    // 8.13: un golpe de terreno no es el apoyo automatico (no quita un ataque del conjunto de nadie): ver el final de la funcion
    if (battleIsSupportId(BMOVES[learned[i]].eff) && !battleIsTerrainEffect(BMOVES[learned[i]].eff)) support = learned[i];
  }

  const int atkBase = validDex ? battleBase(dex, BATTLE_ATK) : 100;
  const int spaBase = validDex ? battleBase(dex, BATTLE_SPA) : 100;
  const int bestStat = atkBase >= spaBase ? atkBase : spaBase;
  int scores[LEARNED_MAX] = {};
  for (int i = 0; i < count; ++i) {
    if (!isDamage(learned[i])) continue;
    const BMove& move = BMOVES[learned[i]];
    const int stab = move.type == type1 || move.type == type2 ? 3 : 2;
    // Valor base para comparar sin perder precision. 8.12: un golpe con recarga pierde el turno siguiente (~2/3 de valor
    // sostenido) y pondera por el ataque que usa frente al mejor de la especie (evita Hyper Beam especial en Gyarados).
    int s = move.power * stab * (move.acc ? move.acc : 100);
    if (battleIsRechargeMove(learned[i])) {
      const int useStat = move.cat == 0 ? atkBase : spaBase;
      s = int(int64_t(s) * 2 * (useStat > 0 ? useStat : 1) / (3 * (bestStat > 0 ? bestStat : 1)));
    }
    scores[i] = s;
  }

  // 8.12: el ataque principal y la cobertura son siempre golpes sin recarga; entra como mucho uno de recarga.
  const int primary = bestAttack(learned, scores, count, out, BATTLE_TYPE_NONE, false);
  out[0] = primary >= 0 ? learned[primary] : fallbackAttack(type1);
  int used = 1;
  if (primary >= 0) {
    const int coverage = bestAttack(learned, scores, count, out, BMOVES[out[0]].type, false);
    if (coverage >= 0 && 2 * scores[coverage] >= scores[primary]) out[used++] = learned[coverage];
  }
  bool hasRecharge = false;
  while (used < 4) {
    if (used == 3 && support != BATTLE_MOVE_STD && !contains(out, used, support)) break;
    const int next = bestAttack(learned, scores, count, out, BATTLE_TYPE_NONE, !hasRecharge);
    if (next < 0) break;
    hasRecharge |= battleIsRechargeMove(learned[next]);
    out[used++] = learned[next];
  }
  if (used < 4 && support != BATTLE_MOVE_STD && !contains(out, used, support)) out[used] = support;
  // 8.13: el terreno entra en el ultimo hueco (el libre o, si no hay, el del cuarto ataque) solo si la especie no tiene otro apoyo y
  // el conjunto lo aprovecha: el terreno que aprendio al nivel mas alto, de Electrico, Relvado o Psiquico, con 2+ golpes de dano de ese
  // tipo entre los tres primeros (la Nevoa y el resto son de eleccion manual: su valor depende del rival). Ver TERRENOS-8-13.md
  if (support == BATTLE_MOVE_STD) {
    const int slot = used < 4 ? used : 3;
    for (int i = count - 1; i >= 0; --i) {
      const uint8_t type = battleIsTerrainEffect(BMOVES[learned[i]].eff) ? battleTerrainBoostType(battleTerrainOfEffect(BMOVES[learned[i]].eff)) : uint8_t(BATTLE_TYPE_NONE);
      if (type == BATTLE_TYPE_NONE) continue;
      int same = 0;
      for (int k = 0; k < slot; ++k) same += isDamage(out[k]) && BMOVES[out[k]].type == type;
      if (same >= 2) {
        out[slot] = learned[i];
        break;
      }
    }
  }
}

// 8.15: `extra` = golpe heredado de la cria (indice de BMOVES + 1; 0 = ninguno): vale aunque la especie no lo aprenda por nivel
static inline void battleResolveMoves(uint16_t dex, uint16_t level, const BMoveId saved[4],
                                      uint8_t supportSel, BMoveId out[4], BMoveId extra = 0) {
  using namespace battle_moveset_detail;
  if (!saved[0] && !saved[1] && !saved[2] && !saved[3]) {
    battleAutoMoves(dex, level, supportSel, out);
    return;
  }

  BMoveId learned[LEARNED_MAX];
  const int count = battleLearned(dex, level, learned, true);
  const BMoveId support = legacySupport(supportSel);
  const BMoveId extraMove = extra >= 1 && extra <= BMOVE_COUNT ? BMoveId(extra - 1) : BMoveId(BATTLE_MOVE_STD);
  int used = 0;
  bool hasDamage = false;
  for (int i = 0; i < 4; ++i) {
    if (saved[i] < 1 || saved[i] > BMOVE_COUNT) continue;
    const BMoveId move = saved[i] - 1;
    if (move != support && move != extraMove && !contains(learned, count, move)) continue;
    if (contains(out, used, move)) continue;
    out[used++] = move;
    hasDamage |= isDamage(move);
  }
  for (int i = used; i < 4; ++i) out[i] = BATTLE_MOVE_STD;
  if (!hasDamage) {
    BMoveId automatic[4];
    battleAutoMoves(dex, level, supportSel, automatic);
    out[used < 4 ? used : 3] = automatic[0];
  }
}

static inline bool battleIsDamageMove(BMoveId move) {
  return battle_moveset_detail::isDamage(move);
}

static inline uint8_t battleMoveLearnLevel(uint16_t dex, BMoveId move) {
  if (dex < 1 || dex > BMOVE_SPECIES || move >= BMOVE_COUNT) return 0;
  for (int i = BLEARN_START[dex - 1]; i < BLEARN_START[dex]; ++i)
    if (BLEARN[i].move == move) return BLEARN[i].level;
  return 0;
}

static inline int battleEligibleMoves(uint16_t dex, uint16_t level, uint8_t supportSel, BMoveId extra,
                                      BMoveId out[battle_moveset_detail::LEARNED_MAX + 2], bool all = true) {
  using namespace battle_moveset_detail;
  int count = battleLearned(dex, level, out, all);
  const BMoveId support = legacySupport(supportSel);
  if (support != BATTLE_MOVE_STD && !contains(out, count, support)) out[count++] = support;
  if (extra >= 1 && extra <= BMOVE_COUNT && !contains(out, count, BMoveId(extra - 1))) out[count++] = BMoveId(extra - 1);  // 8.15
  return count;
}

static inline BMoveId battleNextMove(uint16_t dex, uint16_t level, const BMoveId cur[4],
                                     int slot, uint8_t supportSel, BMoveId extra = 0) {
  using namespace battle_moveset_detail;
  if (slot < 0 || slot >= 4) return BATTLE_MOVE_STD;

  BMoveId choices[LEARNED_MAX + 3];
  int count = battleEligibleMoves(dex, level, supportSel, extra, choices, false);  // el ciclo antiguo sigue en los 162 de antes
  if (slot != 0) choices[count++] = BATTLE_MOVE_STD;

  BMoveId others[3];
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
    const BMoveId move = choices[(start + offset) % count];
    if (!otherDamage && !isDamage(move)) continue;
    if (move != BATTLE_MOVE_STD && contains(others, used, move)) continue;
    return move;
  }
  if (otherDamage || isDamage(cur[slot])) return cur[slot];

  BMoveId automatic[4];
  battleAutoMoves(dex, level, supportSel, automatic);
  return automatic[0];
}

static inline void battleEncodeMoves(const BMoveId idx[4], BMoveId saved[4]) {
  for (int i = 0; i < 4; ++i) saved[i] = idx[i] == BATTLE_MOVE_STD ? 0 : idx[i] + 1;
}

// Conjunto guardado validado; cuatro ceros piden el padrao automatico al nivel del atleta.
// supportSel = el del atleta (efecto + 1).
static inline void athleteApplyMoves(Athlete& a, uint16_t level, const BMoveId saved[4], BMoveId extra = 0) {
  BMoveId idx[4];
  battleResolveMoves(a.dex, level, saved, a.supportSel, idx, extra);
  battleEncodeMoves(idx, a.moves);
}

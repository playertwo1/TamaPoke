#pragma once
// Equipos rivales explicitos de los lideres (Fase 7.12a, docs/battle/PLANO-FASE7-RESTO.md): cada Pokemon de un
// gimnasio, del alto mando o del campeon trae sus 4 golpes, pasiva, objeto y baya (tabla RIVAL_PLANS de gyms_plans.h,
// que genera tools/gen_gyms.py). Logica pura: se prueba en el PC (test/test_rivals.cpp).
//
// Un lider sin datos (todo en 0) no cambia nada: battleGymInit le monta el conjunto automatico de la 7.7, igual que a
// los entrenadores de las Rotas (idleFightRun no pasa por aqui).
#include "battle_moveset.h"
#include "gyms_plans.h"

static inline bool rivalPlanEmpty(const RivalMon& p) {
  return !p.moves[0] && !p.moves[1] && !p.moves[2] && !p.moves[3] && !p.passive && !p.held && !p.kit;
}

// Los datos del puesto `slot` (0..2) de un lider: league = false, index 0..7 gimnasio; league = true, index 0..4
// (alto mando y campeon). nullptr si no hay (fuera de rango o sin datos).
static inline const RivalMon* rivalPlan(uint8_t region, bool league, uint8_t index, uint8_t slot) {
  if (region >= 9 || slot >= 3 || index >= (league ? 5 : 8)) return nullptr;
  const RivalMon& p = RIVAL_PLANS[region][league ? RIVAL_PLAN_LEAGUE + index : index][slot];
  return rivalPlanEmpty(p) ? nullptr : &p;
}

static inline bool rivalLeagueMoveCurated(int16_t dex, uint8_t move) {
  for (const LeagueCuratedMove& entry : LEAGUE_CURATED_MOVES)
    if (entry.dex == dex && entry.move == move) return true;
  return false;
}

// Aplica el plan a un rival que lucha a `level`. Los golpes del plan que la especie aun NO sabe a ese nivel (BLEARN)
// se pierden y sus huecos (y los que el plan deja vacios) se completan con el conjunto automatico; sin ningun golpe de
// dano queda el primero del automatico. Pasiva, objeto y baya pasan tal cual (la baya, solo las de lucha).
// La liga tambien admite los pares especie/golpe curados de la tabla generada.
static inline void rivalApplyPlan(Athlete& a, const RivalMon& plan, uint16_t level, bool league = false) {
  if (a.dex < 1 || a.dex > BATTLE_COUNT) return;
  level = battleClamp(level, 1, 100);
  using namespace battle_moveset_detail;
  uint8_t learned[LEARNED_MAX];
  const int count = battleLearned(a.dex, level, learned);
  uint8_t out[4];
  int used = 0;
  bool hasDamage = false;
  for (int i = 0; i < 4; ++i) {
    if (plan.moves[i] < 1 || plan.moves[i] > BMOVE_COUNT) continue;
    const uint8_t move = plan.moves[i] - 1;
    if (contains(out, used, move)) continue;
    if (!contains(learned, count, move) && !(league && rivalLeagueMoveCurated(a.dex, move))) continue;
    out[used++] = move;
    hasDamage |= isDamage(move);
  }
  if (used < 4 || !hasDamage) {
    uint8_t automatic[4];
    battleAutoMoves(a.dex, level, a.supportSel, automatic);
    for (int i = 0; i < 4 && used < 4; ++i)
      if (automatic[i] != BATTLE_MOVE_STD && !contains(out, used, automatic[i]) &&
          (isDamage(automatic[i]) || hasDamage)) {
        out[used++] = automatic[i];
        hasDamage |= isDamage(automatic[i]);
      }
    if (!hasDamage) {  // el automatico siempre trae uno de dano
      if (used == 4) --used;
      out[used++] = automatic[0];
    }
  }
  for (int i = used; i < 4; ++i) out[i] = BATTLE_MOVE_STD;
  battleEncodeMoves(out, a.moves);
  a.passiveSel = plan.passive;
  a.held = heldSane(plan.held);
  a.kit = plan.kit & KIT_BERRIES_IN_BATTLE;
}

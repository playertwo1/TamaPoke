#pragma once
// Logica pura da tela Escolher golpe (F10-D.3): monta a lista ordenada de golpes
// aprendidos elegiveis para o slot + preview dos bloqueados por nivel, valida a
// troca mantendo ao menos um golpe de dano e sem repetir os outros 3 slots, e
// devolve texto de efeito apenas para efeitos realmente executados por battle.h.
#include "battle_moveset.h"
#include "i18n.h"

constexpr int MP_MAX = 64;

enum : uint8_t {
  MP_OK = 0,        // aprendido e pode entrar no slot
  MP_EQUIPPED = 1,  // atualmente equipado neste slot
  MP_LOCKED = 2,    // aprendido em nivel maior que o atual
};

struct MovePickItem {
  BMoveId move;
  uint8_t state;    // MP_OK, MP_EQUIPPED, MP_LOCKED
  uint8_t learnLv;  // nivel em BLEARN (0 se legado/ovo)
};

struct MovePickList {
  MovePickItem items[MP_MAX];
  int count;
  int learnedCount;  // primeiros learnedCount sao aprendidos; o restante e preview bloqueado
};

// Monta a lista para editar `slot` (0..3) do conjunto `cur`.
// - Aprendidos (battleEligibleMoves): exclui os ja equipados nos outros 3 slots;
//   se nenhum dos outros 3 slots causa dano, exclui golpes sem dano para preservar
//   a regra de ao menos 1 ataque de dano.
// - Bloqueados: entradas de BLEARN para `dex` com level > atual, sem duplicatas.
static inline MovePickList battlePickBuild(uint16_t dex, uint16_t level, const BMoveId cur[4],
                                           int slot, uint8_t supportSel, BMoveId extra = 0) {
  using namespace battle_moveset_detail;
  MovePickList list = {};
  if (slot < 0 || slot >= 4) return list;

  BMoveId others[3] = {BATTLE_MOVE_STD, BATTLE_MOVE_STD, BATTLE_MOVE_STD};
  int used = 0;
  bool otherDamage = false;
  for (int i = 0; i < 4; ++i) {
    if (i == slot) continue;
    others[used++] = cur[i];
    if (battleIsDamageMove(cur[i])) otherDamage = true;
  }

  BMoveId elig[LEARNED_MAX + 2];
  const int nElig = battleEligibleMoves(dex, level, supportSel, extra, elig);
  bool seen[BMOVE_COUNT] = {};
  for (int i = 0; i < nElig; ++i) {
    const BMoveId mv = elig[i];
    if (mv >= BMOVE_COUNT) continue;
    seen[mv] = true;
    if (contains(others, used, mv)) continue;
    if (!otherDamage && !battleIsDamageMove(mv)) continue;
    if (list.count < MP_MAX) {
      list.items[list.count++] = {
        mv,
        uint8_t(mv == cur[slot] ? MP_EQUIPPED : MP_OK),
        battleMoveLearnLevel(dex, mv)
      };
    }
  }
  list.learnedCount = list.count;

  if (dex >= 1 && dex <= BMOVE_SPECIES) {
    for (int i = BLEARN_START[dex - 1]; i < BLEARN_START[dex]; ++i) {
      const BLearn &entry = BLEARN[i];
      if (entry.level <= level || entry.move >= BMOVE_COUNT) continue;
      if (seen[entry.move]) continue;
      seen[entry.move] = true;
      if (list.count < MP_MAX) {
        list.items[list.count++] = { entry.move, MP_LOCKED, entry.level };
      }
    }
  }
  return list;
}

// Verifica se `move` pode ser gravado em `cur[slot]` sem repetir os outros 3 slots
// e mantendo ao menos um golpe de dano no conjunto.
static inline bool battlePickCanApply(uint16_t dex, uint16_t level, const BMoveId cur[4],
                                      int slot, BMoveId move, uint8_t supportSel, BMoveId extra = 0) {
  using namespace battle_moveset_detail;
  if (slot < 0 || slot >= 4 || move >= BMOVE_COUNT) return false;
  BMoveId elig[LEARNED_MAX + 2];
  const int nElig = battleEligibleMoves(dex, level, supportSel, extra, elig);
  if (!contains(elig, nElig, move)) return false;
  bool otherDamage = false;
  for (int i = 0; i < 4; ++i) {
    if (i == slot) continue;
    if (cur[i] == move) return false;
    if (battleIsDamageMove(cur[i])) otherDamage = true;
  }
  return otherDamage || battleIsDamageMove(move);
}

static inline bool battlePickApply(uint16_t dex, uint16_t level, BMoveId cur[4],
                                   int slot, BMoveId move, uint8_t supportSel, BMoveId extra = 0) {
  if (!battlePickCanApply(dex, level, cur, slot, move, supportSel, extra)) return false;
  cur[slot] = move;
  return true;
}

// Texto curto de efeito apenas quando `battle.h` realmente executa o efeito
// (BMF_RECHARGE ou EFF_* tratado em battleSupportTarget/battleSupportAction).
static inline StrId battlePickEffectStr(BMoveId move) {
  if (move >= BMOVE_COUNT) return STR_COUNT;
  const BMove &m = BMOVES[move];
  if (m.fl & BMF_RECHARGE) return S_MP_FX_RECHARGE;
  if (m.fl & BMF_RECOIL_50) return S_MP_FX_RECOIL_H;  // 10.E
  if (m.fl & BMF_RECOIL_33) return S_MP_FX_RECOIL_T;
  if (m.fl & BMF_RECOIL_25) return S_MP_FX_RECOIL_Q;
  if (m.fl & BMF_HITS_2_5) return S_MP_FX_HITS25;
  if (m.fl & BMF_HITS_2) return S_MP_FX_HITS2;
  if (m.fl & BMF_DRAIN) return S_MP_FX_DRAIN;
  if (m.fl & BMF_SELF) {  // 10.E fatia 4: el cambio de atributo del propio atacante (primer estadio distinto de 0)
    for (int i = 0; i < BSELF_COUNT; ++i) {
      if (BSELF[i].move != move) continue;
      for (int stat = 0; stat < 5; ++stat) {
        const int d = BSELF[i].d[stat];
        if (!d) continue;
        return stat == 0 ? S_MP_FX_SELF_ATK_UP : stat == 2 ? S_MP_FX_SELF_SPA_DOWN : d < 0 ? S_MP_FX_SELF_SPE_DOWN : S_MP_FX_SELF_SPE_UP;
      }
    }
  }
  if (m.eff == EFF_NONE) return STR_COUNT;
  if (m.eff <= EFF_INTIMIDATE || (m.eff >= EFF_PROTECT && m.eff <= EFF_CHARM) ||
      (m.eff >= EFF_POISON && m.eff <= EFF_FREEZE)) {
    return (StrId)(S_SK_FX0 + m.eff);
  }
  switch (m.eff) {
    case EFF_ELECTRIC_TERRAIN: return S_MP_FX_T_ELEC;
    case EFF_GRASSY_TERRAIN:   return S_MP_FX_T_GRASS;
    case EFF_MISTY_TERRAIN:    return S_MP_FX_T_MISTY;
    case EFF_PSYCHIC_TERRAIN:  return S_MP_FX_T_PSYCH;
    default:                   return STR_COUNT;
  }
}

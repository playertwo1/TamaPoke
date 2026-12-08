#pragma once
#include "battle_data.h"
#include "battle_moves.h"
#include "sport.h"
#include "nature.h"
#include "collection.h"  // 9.B: bonus de coleccion (colApply)
#include "battle_wx.h"
#include "battle_status.h"
#include "gyms_plans.h"  // 8.14: CHAMPION_PHASES (la fase 2 de los 9 campeones)
#include "battle_weight.h"
#include "battle_moves_var.h"
#include "battle_moves_turn.h"
#include "battle_moves_ctrl.h"

enum : uint8_t { EFF_BMV_BASE = 35, EFF_BMT_BASE = 90, EFF_BMC_BASE = 120 };

// Golpe estandar (lo de antes de la Fase 7): poder 60, el tipo principal, fisico o especial segun su mejor ataque,
// sin STAB y sin precision propia (falla solo por BATTLE_MISS_PCT).
enum : BMoveId { BATTLE_MOVE_STD = 0xFFFF };
enum : uint8_t { BATTLE_STD_POWER = 60 };

struct BattleMon {
  int16_t dex;
  uint8_t lv;
  uint8_t held;  // Fase 7.10: objeto que lleva (HELD_*); ocupa el relleno que ya habia (el tamano no cambia). La Faixa Focal lo vacia al usarse
  uint16_t hp, maxHp, st[5];  // Atq, Def, Atq Esp, Def Esp, Vel.
  uint8_t type1, type2, support, passive;
  int8_t stage[5];
  uint8_t cooldown, coaching[2];
  uint8_t supportPct = 100, helpPct = 100;
  bool helped, flinched;
  uint8_t protectT, tauntT;  // Fase 6: Proteger (solo el turno de uso), Provocar (turnos que quedan)
  uint8_t status, statusT;   // Fase 6 paso 2: BS_* (battle_status.h) y acciones que aun pierde (sueno, congelacion)
  uint8_t item;              // bayas de esta lucha (KIT_BERRY_*): se gastan al actuar
  // 8.12: golpe fuerte con recarga. recharge = acciones que aun pierde (1 tras usarlo; la pierde en battleStep y vuelve a 0);
  // rechargeMove = el golpe (indice de BMOVES) que lo causo, para el evento BE_RECHARGE.
  uint8_t recharge;
  BMoveId move = BATTLE_MOVE_STD;  // Fase 7: golpe elegido (indice de BMOVES); BATTLE_MOVE_STD = el golpe estandar de siempre
  BMoveId moves[4] = {BATTLE_MOVE_STD, BATTLE_MOVE_STD, BATTLE_MOVE_STD, BATTLE_MOVE_STD};
  BMoveId rechargeMove;
  uint16_t subHp, lastDmg;
  BMoveId chargeMove = BATTLE_MOVE_STD;
  uint8_t trap, leechBy, confuseT, miscFlags, encore, disable;
};

struct BattleSide {
  BattleMon mon[3];
  uint8_t reflectT, tailwindT, followIdx, followT;
  uint8_t hazards, wishT, wishVal, lightScreenT;
};

// El puesto 2 queda atras mientras siga en pie algun aliado del frente.
static inline bool battleIsBack(const BattleSide& side, int slot) {
  return slot == 2 && side.mon[2].hp && (side.mon[0].hp || side.mon[1].hp);
}

// Penalizacion de precision contra el puesto 2 (backline) mientras algun aliado del frente (0 o 1) sigue en pie:
// multiplica la precision (> 0) por 60/100 (-40%). Golpes que nunca fallan (acc <= 0) o en otros puestos no cambian.
static inline int battleBacklineAcc(int acc, const BattleSide& defSide, int defSlot) {
  if (acc <= 0 || defSlot != 2) return acc;
  if (!defSide.mon[0].hp && !defSide.mon[1].hp) return acc;
  const int scaled = acc * 60 / 100;
  return scaled ? scaled : 1;
}

struct BattleState {
  BattleSide side[2];
  // Clima (Fase 6): el actual, el del mundo, turnos que quedan del temporal (0 = dura la lucha), el efecto que lo
  // puso (para el fin) y quien lo invoco al inicio (slot + 1; 0 = nadie). Ordenados sin relleno: el test compara bytes.
  uint8_t turn, trickRoomT, winner, wx;
  uint32_t rng;
  uint8_t wxBase, wxT, wxSrc, wxBy;
  // 8.13 (D9): terreno de campo (BT_*, battle_wx.h): el actual, turnos que quedan (el de uso incluido), el efecto del golpe que lo
  // puso (para el fin) y quien lo uso (slot + 1). Sin terreno son cuatro ceros: la lucha no cambia ni gasta rng. 4 B, sin relleno.
  uint8_t terrain, terrainT, terrainSrc, terrainBy;
  // 8.14 (D10): fase 2 del campeon. phase = campeon + 1 de CHAMPION_PHASES (0 = ninguna: las demas luchas no cambian ni gastan rng), phaseSlot =
  // el puesto (0..5) del as al que vigila, phaseDone = ya entro en la fase (una vez por lucha), phaseTurn = el turno en que entro. 4 B, sin relleno.
  uint8_t phase, phaseSlot, phaseDone, phaseTurn;
  uint8_t futureT[2];
  uint8_t futureSrc[2];
};

// Las variantes de ataque y KO codifican eficacia en cuartos: 0, 1, 2, 4, 8, 16.
enum BattleEventType : uint8_t {
  BE_START, BE_INTIMIDATE, BE_ATTACK = 2, BE_FAINT = 19, BE_HEAL = 36,
  BE_SUPPORT, BE_STAGE, BE_TIMER_END, BE_END,
  BE_WEATHER,  // value = BW_*; actor = quien lo invoco, BATTLE_NO_SLOT = el del mundo
  BE_BLOCK,    // el ataque de actor (bajo) a target (alto) lo paro Proteger; value = EFF_PROTECT
  // Status (FASE6-STATUS.md 2.4)
  BE_STATUS,       // actor (bajo) dio el status value (BS_*) a target (alto)
  BE_STATUS_SKIP,  // actor pierde la accion por el status value
  BE_STATUS_END,   // se acabo el status value de actor (desperto, descongelo)
  BE_STATUS_DMG,   // actor perdio vida por veneno o quemadura; value = battleHpValue (0 = cayo)
  BE_PASSIVE,      // la pasiva value (EFF_*) de actor actuo; solo informa, sigue al evento de la accion (replay)
  BE_CRIT,         // el golpe de actor (bajo) a target (alto) fue critico (x1.5); sigue al evento del golpe
  BE_MISS,         // el golpe de actor (bajo) a target (alto) fallo: no hace dano; es la cabeza de su accion
  BE_MOVE,         // 8.7: value = indice en BMOVES del golpe elegido; sigue al evento del golpe/fallo/bloqueo (solo informa, replay)
  BE_ITEM,         // 8.9: el objeto/baya value (BI_*) de actor actuo; solo informa, se pega a la accion en curso (replay)
  BE_RECHARGE,     // 8.12: actor pierde su accion por la recarga de un golpe fuerte; value = indice en BMOVES de ese golpe. Es la cabeza de
                   // su propia accion (como BE_STATUS_SKIP): no va en replayActionEnd. Solo existe en luchas con un golpe de recarga
  BE_TERRAIN,      // 8.13: actor activa el terreno value (BT_*); sigue al BE_SUPPORT de su golpe (va en replayActionEnd, como BE_WEATHER).
                   // El fin del terreno es un BE_TIMER_END con el EFF_*_TERRAIN. Solo existe en luchas con un golpe de terreno
  BE_PHASE         // 8.14: el campeon actor entra en su fase 2; value = region del campeon (0..8, indice de CHAMPION_PHASES). Sigue al evento del golpe
                   // (o del dano de status) que lo bajo del 50 % y va en replayActionEnd (como BE_ITEM): lo que gana viene como BE_HEAL, BE_STAGE,
                   // BE_WEATHER y BE_TERRAIN. Solo existe en la lucha del campeon, una vez, y no gasta rng
  ,
  BE_RECOIL        // 10.E: el golpe con recuo de actor le quito vida a el mismo; value = battleHpValue (0 = cayo). Sigue al evento del golpe
                   // (va en replayActionEnd) y no gasta rng. Solo existe en luchas con un golpe de recuo
  ,
  BE_HITS          // 10.E: el golpe multiple de actor acerto value veces (2..5); sigue al evento del golpe (va en replayActionEnd)
};
// 8.9: que objeto o baya aparece en BE_ITEM (actor = quien lo lleva)
enum : uint8_t { BI_SASH = 1, BI_LEFTOVERS, BI_BERRY_FIRE, BI_BERRY_WATER, BI_BERRY_GRASS, BI_BERRY_HEAL, BI_BERRY_CURE };
// 10.D1: turn (0..30) y type empaquetados para dar 10 bits a value (hasta 1023 golpes) sin salir de 4 B.
struct BattleEvent { uint32_t turn : 6, actor : 8, type : 8, value : 10; };  // actor = bajo (4 bits) + alto (4 bits); 8 bits de tipo de evento; value hasta 1023 (golpes y valores)
constexpr int BATTLE_LOG_MAX = 511;

// Calibracion de la Fase 6 (test/sim_battle.cpp, FASE6-EFEITOS.md "Medidas")
// el clima de suporte solo se usa si mejora el marcador al menos esto (calibrado en test/sim_battle.cpp)
constexpr int BATTLE_WX_MARGIN = 1;
// recarga tras usar el suporte (turnos, el de uso incluido): Proteger espera mas (calibrado en la simulacion)
constexpr uint8_t BATTLE_COOLDOWN = 4, BATTLE_PROTECT_COOLDOWN = 4;
// cura de Recuperar (% del HP max, antes del vinculo)
constexpr int BATTLE_RECOVER_PCT = 50;
// turnos del clima de golpe o de Invocador (el de uso incluido)
constexpr uint8_t BATTLE_WX_TURNS = 5;

// 8.12 (golpe fuerte con recarga, D8): la IA solo lo usa si derriba al blanco, o si el rival esta tan flojo que perder la accion
// siguiente no cuesta: lo que le queda de vida a todo su equipo (los tres puestos) es <= este % de su maximo y, ademas, entre
// todos no pueden derribar a quien lo lanza. No gasta rng.
constexpr int BATTLE_RECHARGE_WEAK_PCT = 35;

// 8.13 (terrenos, D9): la IA solo abre un terreno en los primeros turnos de la lucha (como el clima, que usa turno <= 2) y solo con un
// puesto al que le cuesta poco gastar su accion (battleIsLowImpact): medido en test/sim_terrain.cpp, ver docs/battle/TERRENOS-8-13.md
constexpr int BATTLE_TERRAIN_MAX_TURN = 2, BATTLE_TERRAIN_LOWIMPACT_PCT = 25;

// critico y fallo salen de la MISMA tirada del dano (no gastan rng: las demas luchas no cambian de camino):
// 8 % de critico (x1.5) y 4 % de fallo, que se compensan (+4 % y -4 % de dano medio)
constexpr int BATTLE_CRIT_PCT = 8, BATTLE_MISS_PCT = 4;

constexpr uint8_t BATTLE_NO_SLOT = 15, BATTLE_ONGOING = 2;
struct BattleLog { BattleEvent ev[BATTLE_LOG_MAX]; uint16_t n; bool overflow; };
static_assert(sizeof(BattleEvent) == 4 && sizeof(BattleLog) <= 2048, "Tamano del log");
static_assert(BMOVE_COUNT <= 1023, "BattleEvent::value tiene 10 bits");
static_assert(sizeof(BattleMon) == 64, "BattleMon: 52 + 12 B de F10-I.2");
static_assert(sizeof(BattleSide) == 200, "BattleSide: 3*64 + 8 B de F10-I.2");
static_assert(sizeof(BattleState) == 424, "BattleState: 2*200 + 24 B de F10-I.2");

// 8.12: golpe fuerte tras el que el Pokemon pierde la accion del turno siguiente (BMF_RECHARGE de battle_moves.h)
static inline bool battleIsRechargeMove(BMoveId move) { return move < BMOVE_COUNT && (BMOVES[move].fl & BMF_RECHARGE); }
// 10.E fatia 2: % del dano causado que el atacante recibe de recuo (0 = el golpe no tiene)
static inline int battleRecoilPct(BMoveId move) {
  if (move >= BMOVE_COUNT) return 0;
  const uint8_t fl = BMOVES[move].fl;
  return fl & BMF_RECOIL_50 ? 50 : fl & BMF_RECOIL_33 ? 33 : fl & BMF_RECOIL_25 ? 25 : 0;
}

static inline void battleEmit(BattleState& s, BattleLog& log, int actor, int target,
                              int type, int value) {
  if (log.n >= BATTLE_LOG_MAX) {
    log.overflow = true;
    return;
  }
  log.ev[log.n++] = {s.turn, uint8_t(actor | (target << 4)), uint8_t(type), uint16_t(value)};
}

static inline uint32_t battleRandom(uint32_t& rng) {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return rng;
}

static inline int battleClamp(int value, int low, int high) {
  return value < low ? low : (value > high ? high : value);
}

static inline BattleMon& battleSlot(BattleState& s, int slot) {
  return s.side[slot / 3].mon[slot % 3];
}
static inline const BattleMon& battleSlot(const BattleState& s, int slot) {
  return s.side[slot / 3].mon[slot % 3];
}

// ids de efecto validos por hueco (FASE6-EFEITOS.md 3.1): suporte 0..9 y 12..19; pasiva 9..11 y 20..23
// Fase 7.3: los suportes son golpes (de estado; Fake Out es de dano con efecto). El golpe (indice de BMOVES) cuyo efecto es effect, o -1.
static inline int battleStatusMoveOfEffect(int effect) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (BMOVES[i].eff == effect) return i;
  return -1;
}

static inline bool battleIsSupportId(int id) {
  return (id >= 0 && id <= EFF_INTIMIDATE) || (id >= EFF_PROTECT && id <= EFF_CHARM) || (id >= EFF_POISON && id <= EFF_FREEZE) ||
         (id >= EFF_ELECTRIC_TERRAIN && id <= EFF_PSYCHIC_TERRAIN);
}
static inline bool battleIsPassiveId(int id) {
  return (id >= EFF_INTIMIDATE && id <= EFF_MOXIE) || (id >= EFF_WEATHER_ABILITY && id <= EFF_ARMOR) || id == EFF_CONTACT;
}
static inline uint8_t battleBmvKind(BMoveId move) {
  if (move >= BMOVE_COUNT) return BMV_NONE;
  const uint8_t eff = BMOVES[move].eff;
  return (eff > int(EFF_BMV_BASE) && eff < int(EFF_BMV_BASE) + int(BMV_COUNT)) ? uint8_t(eff - EFF_BMV_BASE) : uint8_t(BMV_NONE);
}
static inline uint8_t battleBmtKind(BMoveId move) {
  if (move >= BMOVE_COUNT) return BMT_NONE;
  const uint8_t eff = BMOVES[move].eff;
  return (eff > int(EFF_BMT_BASE) && eff <= int(EFF_BMT_BASE) + int(BMT_POPULATION_BOMB)) ? uint8_t(eff - EFF_BMT_BASE) : uint8_t(BMT_NONE);
}
static inline uint8_t battleBmcKind(BMoveId move) {
  if (move >= BMOVE_COUNT) return BMC_NONE;
  const uint8_t eff = BMOVES[move].eff;
  return (eff > int(EFF_BMC_BASE) && eff <= int(EFF_BMC_BASE) + int(BMC_QUASH)) ? uint8_t(eff - EFF_BMC_BASE) : uint8_t(BMC_NONE);
}
static inline bool battleIsBmcSupport(BMoveId move) {
  return move < BMOVE_COUNT && BMOVES[move].cat == 2 && battleBmcKind(move) != BMC_NONE;
}

// clima que invoca la pasiva Invocador de una especie: su tabla; si la eligio con el disco, por el tipo
static inline uint8_t battleWxInvoked(uint16_t dex, uint8_t type1) {
  const uint8_t k = battleWxAbilityOf(dex);
  if (k) return k;
  return type1 == TY_FIRE ? BW_SUN : type1 == TY_ICE ? BW_SNOW : BW_RAIN;
}

static inline void battleSetBoost(BattleState& s, int slot, bool on) {
  battleSlot(s, slot).supportPct = on ? 110 : 100;
}

// Efecto de apoyo de la especie: el suyo o, si no tiene, el del tipo principal.
static inline uint8_t battleSupportOf(uint16_t dex) {
  if (dex < 1 || dex > BATTLE_COUNT) return EFF_NONE;
  const uint8_t s = battleSupport(dex);
  return s == EFF_NONE ? battleDefaultSupport(battleType1(dex)) : s;
}

// Vida maxima (valor devuelto) y Atq, Def, AtqEsp, DefEsp, Vel de un atleta al nivel lv (1..100):
// la cuenta de SPEC.md, la misma de la luchas y de la pantalla de estado. dex valido.
static inline uint16_t battleStatsOf(const Athlete& a, int lv, uint16_t st[5]) {
  lv = battleClamp(lv, 1, 100);
  const int genes[] = {a.geneAtk, a.geneDef, a.geneSpA ? a.geneSpA : a.geneAtk, a.geneSpD ? a.geneSpD : a.geneDef, a.geneSpe};
  const int training[] = {a.trAtk, a.trDef, a.trAtk + a.trSpA, a.trDef + a.trSpD, a.trSpe};
  for (int stat = 0; stat < 5; ++stat) {
    int base = 2 * battleBase(a.dex, BATTLE_ATK + stat) * battleClamp(genes[stat], 90, 110) / 100;
    int trained = (base * lv / 100 + 5) * (200 + battleClamp(training[stat], 0, 100)) / 200;
    trained = trained * natureMulPct(a.nat, stat) / 100;  // naturaleza real: +10 % / -10 % (D9)
    if (a.held == HELD_POWER && (stat == 0 || stat == 2)) trained = trained * 110 / 100;  // faja de poder
    if (a.mega) trained = trained * 115 / 100;
    st[stat] = colApply(trained, a.col);  // 9.B: bonus de coleccion (decimas de %)
  }
  const int geneHp = a.geneHp ? a.geneHp : a.geneDef;
  return colApply((2 * battleBase(a.dex, BATTLE_HP) * battleClamp(geneHp, 90, 110) / 100) * lv / 100 * (200 + battleClamp(a.trHp, 0, 100)) / 200 + lv + 10, a.col);
}

// startHp (opcional, 3 valores): HP inicial del lado 0, para la Copa (el dano pasa de una lucha a la
// siguiente). hp 0 = ya cayo: no actua ni aplica Intimidate. nullptr = todos con la vida llena.
static inline void battleInit(BattleState& s, const Athlete team[2][3],
                              const uint8_t lv[2][3], uint32_t seed,
                              const uint16_t* startHp = nullptr, uint8_t wx = BW_NONE, bool rivalStatus = false) {
  s = {};
  s.wx = s.wxBase = wx < BW_COUNT ? wx : (uint8_t)BW_NONE;
  s.rng = seed ? seed : 0x9e3779b9u;
  s.winner = BATTLE_ONGOING;
  for (int side = 0; side < 2; ++side) {
    for (int i = 0; i < 3; ++i) {
      const Athlete& a = team[side][i];
      BattleMon& m = s.side[side].mon[i];
      m.dex = a.dex;
      m.lv = battleClamp(lv[side][i], 1, 100);
      m.support = m.passive = EFF_NONE;
      m.item = a.kit & KIT_BERRIES_IN_BATTLE;
      m.held = heldSane(a.held);  // fuera de rango = ninguno
      for (int k = 0; k < 4; ++k)
        if (a.moves[k] >= 1 && a.moves[k] <= BMOVE_COUNT) m.moves[k] = a.moves[k] - 1;
      if (a.kit & KIT_X_ATTACK) m.stage[0] = 1;  // ataque X: +1 etapa al empezar
      if (a.dex < 1 || a.dex > BATTLE_COUNT) continue;
      m.hp = m.maxHp = battleStatsOf(a, m.lv, m.st);
      m.type1 = battleType1(a.dex);
      m.type2 = battleType2(a.dex);
      m.support = battleSupportOf(a.dex);
      m.passive = battlePassive(a.dex);
      // escolha del jugador (ya validada por quien monto el Athlete): suporte 0..9 y 12..19, pasiva 9..11 y 20..23
      // un save viejo (supportSel = efecto + 1) vale como el golpe de estado de ese efecto (7.3: ya es un golpe)
      BMoveId statusSel = a.statusSel;
      if (!statusSel && a.supportSel >= 1 && battleIsSupportId(a.supportSel - 1))
        statusSel = (BMoveId)(battleStatusMoveOfEffect(a.supportSel - 1) + 1);
      if (statusSel >= 1 && statusSel <= BMOVE_COUNT && battleIsSupportId(BMOVES[statusSel - 1].eff))
        m.support = BMOVES[statusSel - 1].eff;
      else if (a.supportSel >= 1 && battleIsSupportId(a.supportSel - 1))  // sin golpe equivalente (congelar): como siempre
        m.support = a.supportSel - 1;
      if (a.passiveSel >= 1 && battleIsPassiveId(a.passiveSel - 1)) m.passive = a.passiveSel - 1;
      // rival (battleGymInit): su suporte por tipo pasa a ser un status si la especie aprende alguno (FASE6-STATUS.md 4)
      if (rivalStatus && side == 1 && !a.supportSel && battleSupport(a.dex) == EFF_NONE) {
        const uint8_t status = battleRivalStatusSupport(a.dex);
        if (status != EFF_NONE) m.support = status;
      }
      if (side == 0 && startHp && startHp[i] < m.maxHp) m.hp = startHp[i];
    }
  }
  for (int slot = 0; slot < 6; ++slot) {  // Invocador: clima de 5 turnos (el ultimo slot gana); igual al del mundo = toda la lucha
    const BattleMon& m = battleSlot(s, slot);
    if (m.passive != EFF_WEATHER_ABILITY || !m.hp) continue;
    const uint8_t kind = battleWxInvoked(m.dex, m.type1);
    if (kind == s.wxBase) {
      s.wx = kind;
      s.wxT = s.wxBy = 0;
    } else {
      s.wx = kind;
      s.wxT = BATTLE_WX_TURNS;
      s.wxSrc = EFF_WEATHER_ABILITY;
      s.wxBy = slot + 1;
    }
  }
  for (int slot = 0; slot < 6; ++slot) {
    if (battleSlot(s, slot).passive != EFF_INTIMIDATE || !battleSlot(s, slot).hp) continue;
    for (BattleMon& enemy : s.side[1 - slot / 3].mon) {
      if (enemy.hp && enemy.stage[0] > -2) --enemy.stage[0];
    }
  }
}

// Comida de la cocina (docs/battle/LAZER.md): sube pct % unos atributos del lado 0 (los tres). kind: 1 Atq y AtqEsp,
// 2 Def y DefEsp, 3 Vel, 4 los cinco; 0 o fuera de rango no hace nada. La vida y el log no se tocan. Llamar tras
// battleInit y antes de battleRun.
static inline void battleApplyMeal(BattleState& s, uint8_t kind, uint8_t pct) {
  if (kind < 1 || kind > 4 || !pct) return;
  static const uint8_t MASK[5] = {0, 0b00101, 0b01010, 0b10000, 0b11111};  // bit i = st[i]
  for (BattleMon& m : s.side[0].mon) {
    if (m.maxHp == 0) continue;
    for (int i = 0; i < 5; ++i)
      if (MASK[kind] >> i & 1) m.st[i] = (uint16_t)battleClamp(m.st[i] * (100 + pct) / 100, 0, 65535);
  }
}

static inline int battleStage(const BattleMon& m, int stat) {
  int stage = m.stage[stat];
  if (stat < 2) stage += (m.coaching[0] != 0) + (m.coaching[1] != 0);
  return battleClamp(stage, -2, 2);
}

// El ataque que lanza a: su golpe elegido (de dano) o el estandar.
struct BattleAtk { uint8_t type, power, acc; bool physical, stab; };
static inline BattleAtk battleAtkOf(const BattleMon& a) {
  if (a.move < BMOVE_COUNT && BMOVES[a.move].cat != 2) {
    const BMove& m = BMOVES[a.move];
    return {m.type, m.power, m.acc, m.cat == 0, m.type == a.type1 || m.type == a.type2};
  }
  return {a.type1, BATTLE_STD_POWER, 0, a.st[0] >= a.st[2], false};
}

static inline BattleAtk battleAtkOf(const BattleState& s, const BattleMon& a, const BattleMon& d) {
  BattleAtk atk = battleAtkOf(a);
  if (a.move >= BMOVE_COUNT || BMOVES[a.move].cat == 2) return atk;
  const uint8_t bmv = battleBmvKind(a.move);
  const uint8_t bmt = battleBmtKind(a.move);
  const uint8_t bmc = battleBmcKind(a.move);
  int p = atk.power;
  switch (bmv) {
    case BMV_WEATHER_BALL: atk.type = bmvWeatherBallType(s.wx); p = bmvWeatherBallPower(s.wx); break;
    case BMV_TERRAIN_PULSE: atk.type = bmvTerrainPulseType(s.terrain); p = bmvTerrainPulsePower(s.terrain); break;
    case BMV_WEIGHT_TARGET: p = bmvPowerWeightTarget(bmvWeightHg(d.dex)); break;
    case BMV_WEIGHT_RATIO: p = bmvPowerWeightRatio(bmvWeightHg(a.dex), bmvWeightHg(d.dex)); break;
    case BMV_FLAIL: p = bmvPowerFlail(a.hp, a.maxHp); break;
    case BMV_ERUPTION: p = bmvPowerEruption(a.hp, a.maxHp); break;
    case BMV_CRUSH_GRIP: p = bmvPowerCrushGrip(d.hp, d.maxHp); break;
    case BMV_GYRO_BALL: p = bmvPowerGyroBall(a.st[4], d.st[4]); break;
    case BMV_ELECTRO_BALL: p = bmvPowerElectroBall(a.st[4], d.st[4]); break;
    case BMV_FACADE: case BMV_HEX: case BMV_VENOSHOCK: case BMV_BRINE:
    case BMV_SMELLING_SALTS: case BMV_WAKE_UP_SLAP: case BMV_DREAM_EATER: case BMV_SNORE:
      p = bmvPowerStatus(bmv, atk.power, a.status, d.status, d.hp, d.maxHp); break;
    case BMV_STORED_POWER: p = bmvPowerStoredPower(a.stage, atk.power); break;
    case BMV_PUNISHMENT: p = bmvPowerPunishment(d.stage); break;
    case BMV_RISING_VOLTAGE: p = bmvPowerRisingVoltage(s.terrain, atk.power); break;
    case BMV_EXPANDING_FORCE: p = bmvPowerExpandingForce(s.terrain, atk.power); break;
    case BMV_PSYBLADE: p = bmvPowerPsyblade(s.terrain, atk.power); break;
    case BMV_HYDRO_STEAM: p = bmvPowerHydroSteam(s.wx, atk.power); break;
    case BMV_ACROBATICS: p = bmvPowerAcrobatics(a.held, atk.power); break;
    default: break;
  }
  if (bmt == BMT_AUTOKO_MISTY) p = bmtAutoKoPower(bmt, uint16_t(p), s.terrain);
  else if (bmt == BMT_CHARGE_SOLAR) p = bmtChargeWeatherPower(bmt, uint16_t(p), s.wx);
  if (bmc == BMC_KNOCK_OFF) p = bmcKnockOffPower(uint16_t(p), d.held);
  atk.power = uint8_t(p > 255 ? 255 : p);
  atk.stab = atk.type == a.type1 || atk.type == a.type2;
  return atk;
}

// Eficacia en cuartos (0, 1, 2, 4, 8, 16) de un ataque de tipo atkType contra los dos tipos de d.
static inline int battleEffectivenessT(uint8_t atkType, const BattleMon& d) {
  const int quarters[] = {0, 1, 2, 4};
  return quarters[battleTypeEffectiveness(atkType, d.type1)] *
         quarters[d.type2 == BATTLE_TYPE_NONE ? 2 : battleTypeEffectiveness(atkType, d.type2)];
}

static inline int battleEffectiveness(const BattleMon& a, const BattleMon& d) {
  return battleEffectivenessT(battleAtkOf(a).type, d);
}

// tipo que refuerza cada placa (HELD_PLATE_*), o -1 si no es una placa
static inline int battlePlateType(uint8_t held) {
  switch (held) {
    case HELD_PLATE_FIRE: return TY_FIRE;
    case HELD_PLATE_WATER: return TY_WATER;
    case HELD_PLATE_GRASS: return TY_GRASS;
    case HELD_PLATE_ELECTRIC: return TY_ELECTRIC;
  }
  return -1;
}

// 9.C: capa del tiempo: el clima que la activa y el tipo que refuerza (x11/10, encima del x3/2 del clima); 0 = no es una capa
static inline uint8_t battleCapeWx(uint8_t held) {
  switch (held) {
    case HELD_CAPE_RAIN: return BW_RAIN;
    case HELD_CAPE_SUN: return BW_SUN;
    case HELD_CAPE_SNOW: return BW_SNOW;
    case HELD_CAPE_STORM: return BW_STORM;
  }
  return BW_NONE;
}
static inline int battleCapeType(uint8_t wx) {
  return wx == BW_RAIN ? TY_WATER : wx == BW_SUN ? TY_FIRE : wx == BW_SNOW ? TY_ICE : wx == BW_STORM ? TY_ELECTRIC : -1;
}
// 9.C: turnos que dura un terreno creado por quien lleva el cristal (8) o cualquiera (BATTLE_TERRAIN_TURNS)
static inline uint8_t battleTerrainTurnsOf(const BattleState& s, int slot) {
  return slot >= 0 && slot < 6 && battleSlot(s, slot).held == HELD_CRYSTAL ? (uint8_t)BATTLE_TERRAIN_CRYSTAL_TURNS : (uint8_t)BATTLE_TERRAIN_TURNS;
}

// Factor de dano de clima, terreno (8.13), pasivas (Fuerza x11/10, Coraza x9/10) y objetos que se llevan (Placa x12/10 del atacante en su
// tipo; Colete x8/10 del defensor segun la categoria) como fraccion num/den (1/1 sin nada: mismo redondeo de siempre).
// Lo usan el golpe y la estimacion de la IA: las dos ven los objetos.
static inline void battleFx(const BattleState& s, const BattleMon& a, const BattleMon& d, int& num, int& den) {
  const BattleAtk atk = battleAtkOf(a);
  if (a.held == HELD_UMBRELLA || d.held == HELD_UMBRELLA) num = den = 1;  // 9.C: la sombrinilla: para el que la lleva no hay clima (ni su bonus ni su castigo)
  else battleWxMul(s.wx, atk.type, num, den);
  battleTerrainMul(s.terrain, atk.type, num, den);  // 8.13: se multiplica con el clima; sin terreno no toca num/den
  if (a.passive == EFF_POWER) { num *= 11; den *= 10; }
  if (d.passive == EFF_ARMOR) { num *= 9; den *= 10; }
  if (battlePlateType(a.held) == atk.type) { num *= 12; den *= 10; }
  if (s.wx != BW_NONE && battleCapeWx(a.held) == s.wx && battleCapeType(s.wx) == atk.type && d.held != HELD_UMBRELLA) { num *= 11; den *= 10; }  // 9.C: capa
  if (d.held == (atk.physical ? HELD_GUARD_PHYS : HELD_GUARD_SPEC)) { num *= 8; den *= 10; }
  if (a.status == BS_BURN && atk.physical) den *= 2;  // quemado: el ataque fisico va a la mitad
}

static inline int battleDamageWithAtk(const BattleMon& a, const BattleMon& d, const BattleAtk& atk, bool barrier, int roll,
                                      int fxNum = 1, int fxDen = 1) {
  int effectiveness = battleEffectivenessT(atk.type, d);
  if (!effectiveness || !atk.power) return 0;
  const uint8_t bmv = battleBmvKind(a.move);
  int attack = (bmv == BMV_BODY_PRESS) ? 1 : (atk.physical ? 0 : 2);
  int defense = (bmv == BMV_PSYSHOCK) ? 1 : (atk.physical ? 1 : 3);
  const int stageDen[] = {9, 3, 1, 2, 4};
  const int stageNum[] = {4, 2, 1, 3, 9};
  int as = battleStage(a, attack) + 2;
  int ds = (bmv == BMV_IGNORE_DEF_STAGE) ? 2 : (battleStage(d, defense) + 2);
  uint32_t numerator = (2 * a.lv / 5 + 2) * atk.power * a.st[attack] * stageNum[as] * stageDen[ds];
  uint32_t denominator = 50 * d.st[defense] * stageDen[as] * stageNum[ds];
  uint32_t base = numerator / denominator + 2;
  // Mantiene el mismo redondeo cuando el apoyo no tiene bonificacion.
  int help = a.helped ? 3 * a.helpPct / 2 : 100;
  const int stab = atk.stab ? 3 : 2, stabDen = atk.stab ? 2 : 2;  // STAB x1.5 (3/2); sin STAB x1 (2/2, mismo redondeo)
  int damage = uint64_t(base) * 3 * effectiveness * help * roll * fxNum * stab / (uint64_t(80000) * (barrier ? 2 : 1) * fxDen * stabDen);
  return damage ? damage : 1;
}

static inline int battleDamage(const BattleMon& a, const BattleMon& d, bool barrier, int roll,
                               int fxNum = 1, int fxDen = 1) {
  return battleDamageWithAtk(a, d, battleAtkOf(a), barrier, roll, fxNum, fxDen);
}

static inline int battleHpValue(const BattleMon& m) {
  if (!m.hp) return 0;
  if (m.hp == m.maxHp) return 255;
  return battleClamp(255 * m.hp / m.maxHp, 1, 254);
}

// ---- terrenos (8.13, D9; docs/battle/TERRENOS-8-13.md) ----
static inline bool battleIsTerrainEffect(int effect) { return effect >= EFF_ELECTRIC_TERRAIN && effect <= EFF_PSYCHIC_TERRAIN; }
static inline uint8_t battleTerrainOfEffect(int effect) { return battleIsTerrainEffect(effect) ? uint8_t(BT_ELECTRIC + effect - EFF_ELECTRIC_TERRAIN) : uint8_t(BT_NONE); }

// El terreno impide el status: el Electrico solo el sueno; la Nevoa todos. Con BT_NONE nunca (mismo camino de siempre).
static inline bool battleTerrainBlocksStatus(uint8_t terrain, uint8_t status) {
  return (terrain == BT_ELECTRIC && status == BS_SLEEP) || terrain == BT_MISTY;
}

// El Psiquico: los golpes con prioridad (> 0) no entran. Un golpe de la tabla de BMOVES; el estandar no tiene prioridad.
static inline bool battleTerrainStopsPriority(uint8_t terrain, BMoveId move) {
  return terrain == BT_PSYCHIC && move < BMOVE_COUNT && BMOVES[move].prio > 0;
}

// Tipo que refuerza el terreno (TY_*), o BATTLE_TYPE_NONE: el de la regla de la IA ("el equipo tiene 2+ golpes de ese tipo")
static inline uint8_t battleTerrainBoostType(uint8_t terrain) {
  return terrain == BT_ELECTRIC ? uint8_t(TY_ELECTRIC) : terrain == BT_GRASSY ? uint8_t(TY_GRASS)
       : terrain == BT_PSYCHIC ? uint8_t(TY_PSYCHIC) : uint8_t(BATTLE_TYPE_NONE);
}

// Golpes de dano de tipo type que llevan los puestos en pie de un lado (los suyos, 4 como mucho cada uno)
static inline int battleSideMovesOfType(const BattleState& s, int side, uint8_t type) {
  int count = 0;
  for (const BattleMon& m : s.side[side].mon) {
    if (!m.hp) continue;
    for (BMoveId move : m.moves)
      if (move < BMOVE_COUNT && BMOVES[move].cat != 2 && BMOVES[move].type == type) ++count;
  }
  return count;
}

// Puestos en pie de un lado con un golpe de prioridad o con Susto (la pasiva de suporte Fake Out): lo que corta el terreno Psiquico
static inline int battleSidePriorityUsers(const BattleState& s, int side) {
  int count = 0;
  for (const BattleMon& m : s.side[side].mon) {
    if (!m.hp) continue;
    bool prio = m.support == EFF_FAKE_OUT;
    for (BMoveId move : m.moves)
      if (move < BMOVE_COUNT && (BMOVES[move].prio > 0 && BMOVES[move].cat != 2)) prio = true;
    count += prio;
  }
  return count;
}

// Puestos en pie de un lado que pueden dar un status (suporte o golpe de estado con efecto de status); status BS_NONE = cualquiera
static inline int battleSideStatusUsers(const BattleState& s, int side, uint8_t status = BS_NONE) {
  int count = 0;
  for (const BattleMon& m : s.side[side].mon) {
    if (!m.hp) continue;
    bool can = battleStatusOfEffect(m.support) != BS_NONE && (status == BS_NONE || battleStatusOfEffect(m.support) == status);
    for (BMoveId move : m.moves) {
      const uint8_t st = move < BMOVE_COUNT ? battleStatusOfEffect(BMOVES[move].eff) : uint8_t(BS_NONE);
      if (st != BS_NONE && (status == BS_NONE || st == status)) can = true;
    }
    count += can;
  }
  return count;
}

// el ataque que usa m: 0 (Atq) o 2 (AtqEsp), la misma regla de battleDamage
static inline int battleAtkStat(const BattleMon& m) { return m.st[0] >= m.st[2] ? 0 : 2; }

// IA (8.13): la regla de valor de un terreno para el lado side, sin mirar si ya esta activo. Simple y medida (TERRENOS-8-13.md):
//  - Electrico, Relvado, Psiquico: el equipo propio lleva 2+ golpes de dano del tipo reforzado y mas que el rival;
//  - Electrico (proteccion): algun rival puede dar sueno y el equipo propio menos puestos que pueden darlo;
//  - Nevoa (proteccion): algun rival puede dar un status (mas puestos que el equipo propio) y el equipo propio no lleva mas golpes de Dragon que el rival;
//  - Psiquico (proteccion): el rival tiene mas puestos con golpe de prioridad (o Susto) que el equipo propio.
static inline bool battleTerrainValue(const BattleState& s, int side, uint8_t terrain) {
  const uint8_t type = battleTerrainBoostType(terrain);
  if (type != BATTLE_TYPE_NONE) {
    const int own = battleSideMovesOfType(s, side, type);
    if (own >= 2 && own > battleSideMovesOfType(s, 1 - side, type)) return true;
  }
  switch (terrain) {
    case BT_ELECTRIC: return battleSideStatusUsers(s, 1 - side, BS_SLEEP) > battleSideStatusUsers(s, side, BS_SLEEP);
    case BT_MISTY:
      return battleSideStatusUsers(s, 1 - side) > battleSideStatusUsers(s, side) &&
             battleSideMovesOfType(s, side, TY_DRAGON) <= battleSideMovesOfType(s, 1 - side, TY_DRAGON);
    case BT_PSYCHIC: return battleSidePriorityUsers(s, 1 - side) > battleSidePriorityUsers(s, side);
  }
  return false;
}

// Lo usa si la regla se cumple, no esta ya activo (no repite mientras dura) y no pisa un terreno que tambien le conviene
static inline bool battleTerrainWanted(const BattleState& s, int side, uint8_t terrain) {
  if (terrain == BT_NONE || s.terrain == terrain) return false;
  if (s.terrain != BT_NONE && battleTerrainValue(s, side, s.terrain)) return false;
  return battleTerrainValue(s, side, terrain);
}

struct BattleAction {
  int actor, target, effect, priority, speed;
  uint32_t tie;
  BMoveId move = BATTLE_MOVE_STD;
};

static inline int battleFollowTarget(const BattleState& s, int enemySide) {
  const BattleSide& enemies = s.side[enemySide];
  if (enemies.followT && enemies.mon[enemies.followIdx].hp)
    return enemySide * 3 + enemies.followIdx;
  return -1;
}

static inline int battlePositionDamage(int damage, bool physical, const BattleSide& defenders, int slot) {
  return physical && battleIsBack(defenders, slot) ? (damage + 1) / 2 : damage;
}

static inline int battleSpecialDamage(const BattleMon& a, const BattleMon& d, int effectiveness, uint32_t draw) {
  const uint8_t bmv = battleBmvKind(a.move);
  if (bmv == BMV_OHKO) return bmvOhkoAcc(a.lv, d.lv, d.passive, effectiveness) ? d.hp : 0;
  if (bmv >= BMV_FIXED_LEVEL && bmv <= BMV_PSYWAVE) return bmvFixedDamage(bmv, a.lv, effectiveness, draw);
  if (bmv >= BMV_HALF_HP && bmv <= BMV_FINAL_GAMBIT) return bmvFractionDamage(bmv, a.hp, d.hp, effectiveness);
  if (bmv >= BMV_COUNTER && bmv <= BMV_METAL_BURST) {
    return bmvCounterDamage(bmv, a.lastDmg, bmcUnpackMiscFlags(a.miscFlags).lastWasSpec, effectiveness);
  }
  return -1;
}

static inline int battleEstimateDamage(const BattleState& s, const BattleMon& a, int target) {
  const BattleSide& defenders = s.side[target / 3];
  const int slot = target % 3;
  const BattleMon& d = defenders.mon[slot];
  const BattleAtk atk = battleAtkOf(s, a, d);
  const int eff = battleEffectivenessT(atk.type, d);
  const int spec = battleSpecialDamage(a, d, eff, 50);
  if (spec >= 0) return spec;
  int fxn, fxd;
  battleFx(s, a, d, fxn, fxd);
  const bool screen = (defenders.reflectT != 0) || (!atk.physical && defenders.lightScreenT != 0);
  const int damage = battleDamageWithAtk(a, d, atk, screen, 85, fxn, fxd);
  return battlePositionDamage(damage, atk.physical, defenders, slot);
}

// mejor dano esperado (85 %) de un puesto contra cualquier rival en pie con cualquiera de sus golpes de dano (o el estandar)
static inline int battleBestDamageOf(const BattleState& s, int slot) {
  BattleMon a = battleSlot(s, slot);
  int best = 0;
  const int foeSide = 1 - slot / 3;
  for (int f = 0; f < 3; ++f) {
    if (!s.side[foeSide].mon[f].hp) continue;
    bool any = false;
    for (BMoveId mv : battleSlot(s, slot).moves) {
      if (mv >= BMOVE_COUNT || BMOVES[mv].cat == 2) continue;
      a.move = mv;
      any = true;
      const int d = battleEstimateDamage(s, a, foeSide * 3 + f);
      if (d > best) best = d;
    }
    if (!any) {
      a.move = BATTLE_MOVE_STD;
      const int d = battleEstimateDamage(s, a, foeSide * 3 + f);
      if (d > best) best = d;
    }
  }
  return best;
}

// 8.13: gastar la accion en el terreno cuesta un turno de ataque (en la simulacion, ~13 puntos de victorias si es el primero de un
// atacante normal). La IA solo lo hace si su mejor golpe quita menos de BATTLE_TERRAIN_LOWIMPACT_PCT % de la vida media de los rivales en pie.
static inline bool battleIsLowImpact(const BattleState& s, int actor) {
  int hp = 0, n = 0;
  for (const BattleMon& m : s.side[1 - actor / 3].mon)
    if (m.hp) {
      hp += m.hp;
      ++n;
    }
  return n && battleBestDamageOf(s, actor) * 100 < BATTLE_TERRAIN_LOWIMPACT_PCT * (hp / n);
}

static inline int battleAttackTarget(BattleState& s, int actor, const BattleMon& a) {
  const int enemySide = 1 - actor / 3;
  const int follow = battleFollowTarget(s, enemySide);
  if (follow >= 0) return follow;
  const BattleSide& enemies = s.side[enemySide];
  int best = -1, bestDamage = -1;
  bool bestKo = false;
  for (int i = 0; i < 3; ++i) {
    const BattleMon& d = enemies.mon[i];
    if (!d.hp) continue;
    int damage = battleEstimateDamage(s, a, enemySide * 3 + i);
    bool ko = damage >= d.hp;
    if ((ko && !bestKo) || (ko == bestKo && damage > bestDamage)) {
      best = enemySide * 3 + i;
      bestDamage = damage;
      bestKo = ko;
    }
  }
  return best;
}

static inline int battleAttackTarget(BattleState& s, int actor) {
  return battleAttackTarget(s, actor, battleSlot(s, actor));
}

// 8.12: el rival esta tan flojo que perder la accion que sigue a un golpe con recarga no importa: lo que le queda de vida a su
// equipo es <= BATTLE_RECHARGE_WEAK_PCT % del maximo (cuentan los tres puestos: los caidos suman su maximo y 0 de vida) y
// los rivales en pie, todos juntos, no pueden derribar a actor (estimacion al 85 %, como la IA del Proteger).
static inline bool battleRechargeAffordable(const BattleState& s, int actor) {
  const BattleSide& foes = s.side[1 - actor / 3];
  int hp = 0, maxHp = 0, threat = 0;
  for (const BattleMon& m : foes.mon) {
    hp += m.hp;
    maxHp += m.maxHp;
  }
  if (!maxHp || 100 * hp > BATTLE_RECHARGE_WEAK_PCT * maxHp) return false;
  for (const BattleMon& m : foes.mon)
    if (m.hp) threat += battleEstimateDamage(s, m, actor);
  return threat < battleSlot(s, actor).hp;
}

static inline void battleChooseAttack(BattleState& s, BattleAction& action) {
  BattleMon a = battleSlot(s, action.actor);
  const int enemySide = 1 - action.actor / 3;
  const int follow = battleFollowTarget(s, enemySide);
  int64_t bestDamage = -1;
  bool bestKo = false;
  action.target = -1;
  action.effect = EFF_NONE;
  action.move = BATTLE_MOVE_STD;
  action.priority = 0;
  for (BMoveId move : a.moves) {
    if (move >= BMOVE_COUNT || BMOVES[move].cat == 2 || battleIsRechargeMove(move)) continue;  // 8.12: los de recarga, abajo
    if (battleTerrainStopsPriority(s.terrain, move)) continue;  // 8.13: en el Psiquico no entran los golpes con prioridad
    a.move = move;
    const int baseAcc = BMOVES[move].acc;
    for (int slot = enemySide * 3; slot < enemySide * 3 + 3; ++slot) {
      const BattleMon& d = battleSlot(s, slot);
      if (!d.hp || (follow >= 0 && follow != slot)) continue;
      const int damage = battleEstimateDamage(s, a, slot);
      const bool ko = damage >= d.hp;
      const int accuracy = baseAcc ? battleBacklineAcc(baseAcc, s.side[enemySide], slot % 3) : 100;
      const int64_t expected = int64_t(damage) * accuracy;
      if (ko == bestKo) {
        if (expected < bestDamage) continue;
        if (expected == bestDamage &&
            (move > action.move || (move == action.move && slot >= action.target))) continue;
      } else if (!ko) {
        continue;
      }
      action.target = slot;
      action.move = move;
      action.priority = BMOVES[move].prio;
      bestDamage = expected;
      bestKo = ko;
    }
  }
  // 8.12: golpes fuertes con recarga (D8). Solo se miran si el mejor golpe normal no derriba ya a nadie, y entran si derriban
  // al blanco o, sin derribar, si el rival esta flojo (battleRechargeAffordable) y pegan mas que el mejor normal.
  if (!bestKo) {
    int64_t chargeDamage = -1;
    bool chargeKo = false, affordable = false, affordableKnown = false;
    BMoveId chargeMove = BATTLE_MOVE_STD;
    int chargeTarget = -1;
    for (BMoveId move : a.moves) {
      if (!battleIsRechargeMove(move)) continue;
      a.move = move;
      const int baseAcc = BMOVES[move].acc;
      for (int slot = enemySide * 3; slot < enemySide * 3 + 3; ++slot) {
        const BattleMon& d = battleSlot(s, slot);
        if (!d.hp || (follow >= 0 && follow != slot)) continue;
        const int damage = battleEstimateDamage(s, a, slot);
        const bool ko = damage >= d.hp;
        const int accuracy = baseAcc ? battleBacklineAcc(baseAcc, s.side[enemySide], slot % 3) : 100;
        const int64_t expected = int64_t(damage) * accuracy;
        if (!ko) {
          if (expected <= bestDamage) continue;
          if (!affordableKnown) {
            affordable = battleRechargeAffordable(s, action.actor);
            affordableKnown = true;
          }
          if (!affordable) continue;
        }
        if (chargeMove != BATTLE_MOVE_STD) {
          if (ko != chargeKo) {
            if (!ko) continue;
          } else if (expected < chargeDamage ||
                     (expected == chargeDamage && (move > chargeMove || (move == chargeMove && slot >= chargeTarget)))) {
            continue;
          }
        }
        chargeMove = move;
        chargeTarget = slot;
        chargeDamage = expected;
        chargeKo = ko;
      }
    }
    if (chargeMove != BATTLE_MOVE_STD) {
      action.target = chargeTarget;
      action.move = chargeMove;
      action.priority = BMOVES[chargeMove].prio;
      return;
    }
  }
  if (action.target < 0) {
    a.move = BATTLE_MOVE_STD;
    action.target = battleAttackTarget(s, action.actor, a);
  }
}

// Quien gana o pierde con un clima: +1 por tipo favorecido, -1 por penalizado, aliados menos rivales.
static inline int battleWxScore(const BattleState& s, int side, uint8_t wx) {
  int score = 0;
  for (int sd = 0; sd < 2; ++sd) {
    for (const BattleMon& m : s.side[sd].mon) {
      if (!m.hp) continue;
      int num, den;
      battleWxMul(wx, m.type1, num, den);
      score += (sd == side ? 1 : -1) * (num > den ? 1 : den > num ? -1 : 0);
    }
  }
  return score;
}

static inline uint8_t battleWxOfEffect(int effect) {
  return effect == EFF_RAIN ? BW_RAIN : effect == EFF_SUN ? BW_SUN : BW_SNOW;
}

// ---- status (FASE6-STATUS.md 2.2) ----
static inline bool battleCanInflict(const BattleMon& m, uint8_t status, uint8_t terrain = BT_NONE) {
  return status != BS_NONE && m.hp && !m.subHp && m.status == BS_NONE && !battleStatusImmune(m.type1, m.type2, status) &&
         !battleTerrainBlocksStatus(terrain, status);  // 8.13: Electrico (sueno) y Nevoa (todos)
}

// da el status a target (ya comprobado con battleCanInflict); el sueno gasta una rolagem del rng
static inline void battleInflict(BattleState& s, BattleLog& log, int source, int target, uint8_t status) {
  BattleMon& m = battleSlot(s, target);
  if (m.subHp || bmcUnpackHazards(s.side[target / 3].hazards).safeguard) return;
  if (m.item & KIT_BERRY_CURE) {  // la baya antiestado: el estado no entra y se gasta
    m.item &= ~KIT_BERRY_CURE;
    battleEmit(s, log, target, BATTLE_NO_SLOT, BE_ITEM, BI_BERRY_CURE);
    return;
  }
  m.status = status;
  m.statusT = status == BS_SLEEP ? 1 + (battleRandom(s.rng) % 100 < BATTLE_SLEEP_LONG_PCT) : status == BS_FREEZE ? BATTLE_FREEZE_MAX : 0;
  battleEmit(s, log, source, target, BE_STATUS, status);
}

static inline void battleStatusEnd(BattleState& s, BattleLog& log, int slot) {
  BattleMon& m = battleSlot(s, slot);
  battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_STATUS_END, m.status);
  m.status = BS_NONE;
  m.statusT = 0;
}

// true si la recarga o el status le quitan la accion a slot en este momento (recarga, sueno, congelacion, paralisis)
static inline bool battleActionBlocked(BattleState& s, BattleLog& log, int slot) {
  BattleMon& m = battleSlot(s, slot);
  if (m.recharge) {  // 8.12: pierde la accion del turno siguiente al golpe fuerte, sin gastar rng
    --m.recharge;
    battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_RECHARGE, m.rechargeMove);
    return true;
  }
  if (m.confuseT) {
    const BmcConfusionStep cs = bmcStepConfusion(m.confuseT, m.hp, m.lv, m.st[0], m.st[1], s.rng);
    if (cs.cured) {
      battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_STATUS_END, 0);
    } else if (cs.hitSelf) {
      battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_STATUS_DMG, battleHpValue(m));
      return true;
    }
  }
  switch (m.status) {
    case BS_SLEEP:
      if (m.statusT) {
        --m.statusT;
        battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_STATUS_SKIP, BS_SLEEP);
        return true;
      }
      battleStatusEnd(s, log, slot);
      return false;
    case BS_FREEZE: {
      const bool thaw = battleRandom(s.rng) % 100 < BATTLE_THAW_PCT || !m.statusT;
      if (thaw) {
        battleStatusEnd(s, log, slot);
        return false;
      }
      --m.statusT;
      battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_STATUS_SKIP, BS_FREEZE);
      return true;
    }
    case BS_PARALYSIS:
      if (battleRandom(s.rng) % 100 < BATTLE_PARA_SKIP_PCT) {
        battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_STATUS_SKIP, BS_PARALYSIS);
        return true;
      }
      return false;
  }
  return false;
}

// fin de turno: veneno y quemadura quitan vida (pueden derribar)
static inline void battleStatusTick(BattleState& s, BattleLog& log, int slot) {
  BattleMon& m = battleSlot(s, slot);
  if (!m.hp || (m.status != BS_POISON && m.status != BS_BURN)) return;
  const int div = m.status == BS_POISON ? BATTLE_POISON_DIV : BATTLE_BURN_DIV;
  const int damage = m.maxHp / div ? m.maxHp / div : 1;
  m.hp = damage >= m.hp ? 0 : m.hp - damage;
  battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_STATUS_DMG, battleHpValue(m));
}

static inline int battleSupportTarget(BattleState& s, int actor, int effect) {
  int side = actor / 3, own = side * 3, enemy = (1 - side) * 3;
  const BattleMon& a = battleSlot(s, actor);
  int target = -1;
  int weakest = -1, lowest = 1001, strongest = -1;
  for (int i = own; i < own + 3; ++i) {
    const BattleMon& m = battleSlot(s, i);
    if (!m.hp) continue;
    int ratio = 1000 * m.hp / m.maxHp;
    if (ratio < lowest) {
      weakest = i;
      lowest = ratio;
    }
    if (i != actor && (strongest < 0 || m.st[0] > battleSlot(s, strongest).st[0]))
      strongest = i;
  }

  switch (effect) {
    case EFF_HEAL_PULSE:
    case EFF_LIFE_DEW:
      if (lowest < 400) target = weakest;
      break;
    case EFF_FAKE_OUT:
    case EFF_INTIMIDATE:
      if (s.turn == 1 && !(effect == EFF_FAKE_OUT && s.terrain == BT_PSYCHIC)) {
        int best = -1;
        for (int i = enemy; i < enemy + 3; ++i) {
          const BattleMon& m = battleSlot(s, i);
          if (!m.hp || (effect == EFF_INTIMIDATE && m.stage[0] == -2)) continue;
          int power = effect == EFF_FAKE_OUT && m.st[2] > m.st[0] ? m.st[2] : m.st[0];
          if (power > best) {
            best = power;
            target = i;
          }
        }
      }
      break;
    case EFF_BARRIER:
    case EFF_TAILWIND:
    case EFF_TRICK_ROOM:
      if (s.turn == 1) target = actor;
      break;
    case EFF_HELPING_HAND:
    case EFF_COACHING:
      if (strongest >= 0) {
        const BattleMon& m = battleSlot(s, strongest);
        if (!m.helped && !m.coaching[0] && !m.coaching[1])
          target = strongest;
      }
      break;
    case EFF_REDIRECT:
      if (lowest < 500 && weakest != actor) target = actor;
      break;
    case EFF_PROTECT:  // si algun ataque rival lo derribaria (estimacion al 85%)
      for (int i = enemy; i < enemy + 3 && target < 0; ++i) {
        const BattleMon& e = battleSlot(s, i);
        if (!e.hp || e.recharge) continue;
        if (battleEstimateDamage(s, e, actor) >= a.hp) target = actor;
      }
      break;
    case EFF_RAIN:
    case EFF_SUN:
    case EFF_SNOW: {
      const uint8_t want = battleWxOfEffect(effect);
      if (s.turn <= 2 && s.wx != want && battleWxScore(s, side, want) >= battleWxScore(s, side, s.wx) + BATTLE_WX_MARGIN)
        target = actor;
      break;
    }
    case EFF_ELECTRIC_TERRAIN:
    case EFF_GRASSY_TERRAIN:
    case EFF_MISTY_TERRAIN:
    case EFF_PSYCHIC_TERRAIN:
      if (s.turn <= BATTLE_TERRAIN_MAX_TURN && battleTerrainWanted(s, side, battleTerrainOfEffect(effect)) && battleIsLowImpact(s, actor)) target = actor;
      break;
    case EFF_SHARPEN:
      if (s.turn <= 4 && a.stage[battleAtkStat(a)] < 2 && 100 * a.hp > 60 * a.maxHp) target = actor;
      break;
    case EFF_RECOVER:
      if (2 * a.hp < a.maxHp) target = actor;
      break;
    case EFF_TAUNT:
      if (s.turn <= 3) {
        for (int i = enemy; i < enemy + 3 && target < 0; ++i) {
          const BattleMon& m = battleSlot(s, i);
          if (m.hp && m.support != EFF_NONE && !m.cooldown && !m.tauntT) target = i;
        }
      }
      break;
    case EFF_CHARM: {
      int best = -1;
      for (int i = enemy; i < enemy + 3; ++i) {
        const BattleMon& m = battleSlot(s, i);
        const int power = m.st[battleAtkStat(m)];
        if (m.hp && m.stage[battleAtkStat(m)] > -2 && power > best) {
          best = power;
          target = i;
        }
      }
      break;
    }
    case EFF_POISON: case EFF_BURN: case EFF_PARALYZE: case EFF_SLEEP: case EFF_FREEZE: {
      // status: el enemigo que puede recibirlo y aun tiene al menos la mitad de la vida; el que mas vale segun el status
      const uint8_t status = battleStatusOfEffect(effect);
      int best = 0;
      for (int i = enemy; i < enemy + 3; ++i) {
        const BattleMon& m = battleSlot(s, i);
        if (!battleCanInflict(m, status, s.terrain) || 2 * m.hp < m.maxHp) continue;
        const int power = status == BS_POISON ? m.maxHp : status == BS_PARALYSIS ? m.st[4]
                          : status == BS_BURN ? (m.st[0] >= m.st[2] ? m.st[0] : 0) : m.st[battleAtkStat(m)];
        if (power > best) {
          best = power;
          target = i;
        }
      }
      break;
    }
    default: {
      if (effect > int(EFF_BMC_BASE) && effect <= int(EFF_BMC_BASE) + int(BMC_QUASH)) {
        const uint8_t bmc = uint8_t(effect - int(EFF_BMC_BASE));
        if (bmc == BMC_SUBSTITUTE || bmc == BMC_SHED_TAIL) {
          if (!a.subHp && a.hp > a.maxHp / 4) target = actor;
        } else if (bmc == BMC_REST) {
          if (2 * a.hp < a.maxHp) target = actor;
        } else if (bmc == BMC_WISH) {
          if (!s.side[side].wishT && a.hp < a.maxHp) target = actor;
        } else if (bmc == BMC_HAZARD_CLEAR) {
          if (s.side[side].hazards & 0x3F) target = actor;
        } else if (bmc == BMC_BELLY_DRUM) {
          if (a.stage[0] < 2 && a.hp > a.maxHp / 2) target = actor;
        } else if ((bmc >= BMC_PROTECT && bmc <= BMC_ENDURE) || bmc == BMC_HAZE || bmc == BMC_SHELL_SMASH ||
                   bmc == BMC_PERISH_SONG || bmc == BMC_DESTINY_BOND || bmc == BMC_LIGHT_SCREEN ||
                   bmc == BMC_SAFEGUARD || bmc == BMC_MIST || bmc == BMC_COURT_CHANGE ||
                   bmc == BMC_BATON_PASS || bmc == BMC_ALLY_SWITCH || bmc == BMC_TELEPORT) {
          target = actor;
        } else {
          for (int i = enemy; i < enemy + 3; ++i) {
            if (battleSlot(s, i).hp) { target = i; break; }
          }
        }
      }
      break;
    }
  }
  return target;
}

static inline BattleAction battleChoose(BattleState& s, int actor) {
  const BattleSide& allies = s.side[actor / 3];
  const BattleMon& a = battleSlot(s, actor);
  BattleAction action = {actor, -1, EFF_NONE, 0,
                         a.st[4] * (allies.tailwindT ? 2 : 1) / (a.status == BS_PARALYSIS ? 2 : 1), battleRandom(s.rng)};
  if (a.recharge) return action;  // 8.12: pierde este turno a prioridad 0
  if (a.chargeMove != BATTLE_MOVE_STD && a.chargeMove < BMOVE_COUNT) {
    BattleMon tmp = a;
    tmp.move = a.chargeMove;
    action.move = a.chargeMove;
    action.priority = BMOVES[a.chargeMove].prio;
    action.target = battleAttackTarget(s, actor, tmp);
    return action;
  }
  const bool canSupport = !a.cooldown && !a.tauntT;
  bool hasMoves = false;
  for (int mi = 0; mi < 4; ++mi) {
    const BMoveId move = a.moves[mi];
    if (move == BATTLE_MOVE_STD) continue;
    hasMoves = true;
    if (!canSupport || move >= BMOVE_COUNT) continue;
    if ((a.encore || a.disable) && bmcIsMoveBlocked(a.encore, a.disable, a.tauntT, uint8_t(mi), BMOVES[move].cat)) continue;
    const int effect = BMOVES[move].eff;
    if (!battleIsSupportId(effect) && !battleIsBmcSupport(move)) continue;
    const int target = battleSupportTarget(s, actor, effect);
    if (target < 0) continue;
    action.target = target;
    action.effect = effect;
    action.move = move;
    action.priority = BMOVES[move].prio;
    return action;
  }
  if (hasMoves) {
    battleChooseAttack(s, action);
  } else if (canSupport) {
    action.target = battleSupportTarget(s, actor, a.support);
    if (action.target >= 0) {
      action.effect = a.support;
      if (a.support == EFF_HELPING_HAND) action.priority = 5;
      if (a.support == EFF_FAKE_OUT) action.priority = 3;
      if (a.support == EFF_PROTECT) action.priority = 4;
    }
  }
  return action;
}

static inline void battleLogStage(BattleState& s, BattleLog& log, int actor, int target, int stat) {
  battleEmit(s, log, actor, target, BE_STAGE, stat * 8 + battleStage(battleSlot(s, target), stat) + 2);
}

// Avisa de que la pasiva de slot actuo. Las constantes (Potencia, Armadura) se avisan una vez por lucha y puesto,
// para no llenar el log; no gasta rng ni cambia el resultado.
static inline void battlePassiveNote(BattleState& s, BattleLog& log, int slot, int id, bool once = false) {
  if (once)
    for (uint16_t i = 0; i < log.n; ++i)
      if (log.ev[i].type == BE_PASSIVE && (log.ev[i].actor & 15) == slot && log.ev[i].value == id) return;
  battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_PASSIVE, id);
}

static inline void battleHeal(BattleState& s, BattleLog& log, int actor, int target, int percent) {
  BattleMon& m = battleSlot(s, target);
  int hp = battleClamp(m.hp + m.maxHp * percent / 100, 0, m.maxHp);
  if (hp == m.hp) return;
  m.hp = hp;
  battleEmit(s, log, actor, target, BE_HEAL, battleHpValue(m));
}

// cura una cantidad fija (Regenerar: 1/16); mismo evento que battleHeal
static inline void battleHealAbs(BattleState& s, BattleLog& log, int slot, int amount) {
  BattleMon& m = battleSlot(s, slot);
  const int hp = battleClamp(m.hp + amount, 0, m.maxHp);
  if (hp == m.hp) return;
  m.hp = hp;
  battleEmit(s, log, slot, slot, BE_HEAL, battleHpValue(m));
}

// ---- fase 2 de los campeones (8.14, D10; docs/battle/CAMPEOES-8-14.md) ----
// battleGymInit la arma con el campeon (0..8) de la Copa; sin armar (phase 0) battlePhaseCheck no hace nada. Vigila al as del equipo rival
// (CHAMPION_PHASES[].slot): la primera vez que su vida queda por debajo del 50 % (y sigue en pie) entra en la fase 2. No gasta rng.
static inline void battlePhaseArm(BattleState& s, int champion) {
  if (champion < 0 || champion >= CHAMPION_PHASE_COUNT) return;
  const int slot = 3 + CHAMPION_PHASES[champion].slot;
  if (!battleSlot(s, slot).maxHp) return;
  s.phase = uint8_t(champion + 1);
  s.phaseSlot = uint8_t(slot);
}

static inline void battlePhaseCheck(BattleState& s, BattleLog& log, int slot) {
  if (!s.phase || s.phaseDone || slot != s.phaseSlot) return;
  BattleMon& m = battleSlot(s, slot);
  if (!m.hp || m.hp * 2 >= m.maxHp) return;
  const ChampionPhase& p = CHAMPION_PHASES[s.phase - 1];
  s.phaseDone = 1;
  s.phaseTurn = s.turn;
  battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_PHASE, s.phase - 1);
  if (p.to) {  // golpe unico: sustituye al que dice from (o, si no lo lleva, al de dano mas flojo)
    const BMoveId to = p.to - 1;
    int pick = -1;
    bool has = false;
    for (int k = 0; k < 4; ++k) {
      const BMoveId mv = m.moves[k];
      has |= mv == to;
      if (mv >= BMOVE_COUNT || BMOVES[mv].cat == 2) continue;
      if (p.from && mv == p.from - 1) { pick = k; break; }
      if (!p.from && (pick < 0 || BMOVES[mv].power < BMOVES[m.moves[pick]].power)) pick = k;
    }
    if (pick < 0 && p.from)  // no lleva el golpe del plan (el nivel aun no lo aprende): el de dano mas flojo
      for (int k = 0; k < 4; ++k) {
        const BMoveId mv = m.moves[k];
        if (mv < BMOVE_COUNT && BMOVES[mv].cat != 2 && (pick < 0 || BMOVES[mv].power < BMOVES[m.moves[pick]].power)) pick = k;
      }
    if (!has && pick >= 0) m.moves[pick] = to;
  }
  if (p.heal) battleHeal(s, log, slot, slot, p.heal);
  for (int stat = 0; stat < 5; ++stat) {
    if (!p.stage[stat] || m.stage[stat] >= 2) continue;
    m.stage[stat] = int8_t(battleClamp(m.stage[stat] + p.stage[stat], -2, 2));
    battleLogStage(s, log, slot, slot, stat);
  }
  if (p.wx && p.wx < BW_COUNT && s.wx != p.wx) {  // clima de 5 turnos, como el de un golpe de clima
    s.wx = p.wx;
    s.wxT = BATTLE_WX_TURNS;
    s.wxSrc = p.wx == BW_RAIN ? EFF_RAIN : p.wx == BW_SUN ? EFF_SUN : EFF_SNOW;
    battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_WEATHER, s.wx);
  }
  if (p.terrain && p.terrain < BT_COUNT && s.terrain != p.terrain) {  // terreno de 5 turnos, como el de un golpe de terreno
    s.terrain = p.terrain;
    s.terrainT = battleTerrainTurnsOf(s, slot);
    s.terrainSrc = uint8_t(EFF_ELECTRIC_TERRAIN + p.terrain - BT_ELECTRIC);
    s.terrainBy = uint8_t(slot + 1);
    battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_TERRAIN, s.terrain);
  }
}

// 10.E fatia 3: golpe multiple (BMF_HITS_*): cuantos acertos hace este turno. Solo ellos gastan UNA tirada de rng mas (las
// demas luchas no cambian de camino): 2 fijos, o 2..5 (35 % 2, 35 % 3, 15 % 4, 15 % 5, como el juego original).
static inline int battleHitsOf(BattleState& s, BMoveId move) {
  if (move >= BMOVE_COUNT) return 1;
  const uint8_t fl = BMOVES[move].fl;
  if (fl & BMF_HITS_2) return 2;
  if (!(fl & BMF_HITS_2_5)) return 1;
  const uint32_t r = battleRandom(s.rng) % 100;
  return r < 35 ? 2 : r < 70 ? 3 : r < 85 ? 4 : 5;
}
// 8.7: que golpe lanzo actor, tras el evento de su accion. Sin golpe elegido (estandar) no hay evento: el log no crece.
static inline void battleNoteMove(BattleState& s, BattleLog& log, int actor, int target) {
  const BMoveId move = battleSlot(s, actor).move;
  if (move < BMOVE_COUNT) battleEmit(s, log, actor, target, BE_MOVE, move);
}

static inline void battleAttackAt(BattleState& s, BattleLog& log, int actor, int target) {
  BattleMon& a = battleSlot(s, actor);
  BattleMon& d = battleSlot(s, target);
  const uint8_t bmv = battleBmvKind(a.move);
  const uint8_t bmt = battleBmtKind(a.move);
  const uint8_t bmc = battleBmcKind(a.move);
  if (d.protectT) {  // Proteger: el golpe no entra (no gasta rng)
    a.helped = false;
    battleEmit(s, log, actor, target, BE_BLOCK, EFF_PROTECT);
    battleNoteMove(s, log, actor, target);
    if (d.protectT > 1 && a.move < BMOVE_COUNT && BMOVES[a.move].cat == 0) {
      const BmcEffect shieldEff = BmcEffect(BMC_KINGS_SHIELD + (d.protectT - 2));
      bmcResolveProtectContact(shieldEff, true, a.hp, a.maxHp, a.stage[0], a.stage[1], a.stage[4],
                               a.status, a.type1, a.type2, -2);
    }
    return;
  }
  if (battleTerrainStopsPriority(s.terrain, a.move)) {  // 8.13: Terreno Psiquico: un golpe con prioridad no entra (no gasta rng)
    a.helped = false;
    battleEmit(s, log, actor, target, BE_BLOCK, EFF_PSYCHIC_TERRAIN);
    battleNoteMove(s, log, actor, target);
    return;
  }
  if (bmt == BMT_FUTURE_SIGHT) {
    BmtFutureSlot fs{s.futureT[target / 3], s.futureSrc[target / 3], a.move};
    if (bmtFutureStart(fs, uint8_t(actor), a.move)) {
      s.futureT[target / 3] = fs.turns;
      s.futureSrc[target / 3] = fs.srcSlot;
    }
    return;
  }
  if (bmtIsChargeMove(bmt)) {
    if (a.chargeMove == a.move) {
      BmtChargeState cs{a.chargeMove, bmt, bmtInvulnOf(bmt)};
      bmtResolveCharge(cs, a.stage);
      for (int st = 0; st < 5; ++st) a.stage[st] = int8_t(battleClamp(a.stage[st], -2, 2));
      a.chargeMove = BATTLE_MOVE_STD;
      if (bmt == BMT_CHARGE_GEOMANCY) return;
    } else {
      BmtChargeState cs{BATTLE_MOVE_STD, BMT_NONE, BMT_INV_NONE};
      const bool instant = bmtStartCharge(cs, a.move, bmt, s.wx, a.stage);
      for (int st = 0; st < 5; ++st) a.stage[st] = int8_t(battleClamp(a.stage[st], -2, 2));
      if (!instant) {
        a.chargeMove = cs.move;
        return;
      }
    }
  }
  if (d.chargeMove != BATTLE_MOVE_STD && bmtInvulnOf(battleBmtKind(d.chargeMove)) != BMT_INV_NONE) {
    a.helped = false;
    battleEmit(s, log, actor, target, BE_MISS, 0);
    battleNoteMove(s, log, actor, target);
    return;
  }
  const uint32_t draw = battleRandom(s.rng);
  int roll = 85 + draw % 16;
  const int luck = draw / 16 % 100;
  const BattleAtk atk = battleAtkOf(s, a, d);
  const int eff = battleEffectivenessT(atk.type, d);
  // fallo: el golpe estandar por BATTLE_MISS_PCT; un golpe elegido por su precision (acc 0 = no falla)
  int acc = atk.acc;
  if (bmv == BMV_OHKO) acc = bmvOhkoAcc(a.lv, d.lv, d.passive, eff);
  if (actor / 3 != target / 3 && !(bmv == BMV_OHKO && acc == 0))
    acc = battleBacklineAcc(acc, s.side[target / 3], target % 3);
  const bool miss = (bmv == BMV_OHKO && acc == 0) ||
                    (acc ? draw / 1600 % 100 >= (uint32_t)acc
                         : luck >= BATTLE_CRIT_PCT && luck < BATTLE_CRIT_PCT + BATTLE_MISS_PCT);
  if (miss) {  // no entra
    a.helped = false;
    battleEmit(s, log, actor, target, BE_MISS, 0);
    battleNoteMove(s, log, actor, target);
    if (bmtIsAutoKo(bmt)) {
      bmtAutoKoSelfSacrifice(a.hp, false);
      battleEmit(s, log, actor, BATTLE_NO_SLOT, BE_RECOIL, 0);
    }
    return;
  }
  bool crit = luck < BATTLE_CRIT_PCT;
  const BattleSide& defenders = s.side[target / 3];
  int fxn, fxd;
  battleFx(s, a, d, fxn, fxd);
  const bool screen = (defenders.reflectT != 0) || (!atk.physical && defenders.lightScreenT != 0);
  int damage = 0;
  int hits = 1;
  if (bmt >= BMT_TRIPLE_KICK && bmt <= BMT_POPULATION_BOMB) {
    const BmtMultiHitResult mh = bmtRollMultiHits(bmt, atk.power, uint8_t(acc), s.rng);
    hits = mh.hits ? mh.hits : 1;
    crit = bmtMultiAlwaysCrit(bmt);
    for (int hi = 0; hi < mh.hits; ++hi) {
      BattleAtk hatk = atk;
      hatk.power = uint8_t(mh.hitPowers[hi] > 255 ? 255 : mh.hitPowers[hi]);
      int hd = battleDamageWithAtk(a, d, hatk, screen, roll, fxn, fxd);
      if (crit || mh.crits[hi]) hd = hd * 3 / 2;
      damage += battlePositionDamage(hd, atk.physical, defenders, target % 3);
    }
  } else {
    const int spec = battleSpecialDamage(a, d, eff, draw);
    if (spec >= 0) {
      damage = spec;
      crit = false;
    } else {
      damage = battleDamageWithAtk(a, d, atk, screen, roll, fxn, fxd);
      if (crit) damage = damage * 3 / 2;
      damage = battlePositionDamage(damage, atk.physical, defenders, target % 3);
    }
    hits = battleHitsOf(s, a.move);  // 10.E: cada acerto hace el dano del golpe
    if (hits > 1) damage *= hits;
  }
  if (bmv == BMV_FALSE_SWIPE) damage = bmvClampFalseSwipe(damage, d.hp);
  // 7.11: baya de resistencia: un golpe superefectivo del tipo de la baya hace la mitad (minimo 1) y la baya se gasta
  uint8_t usedItem = 0;  // 8.9: BI_* que se gasto en este golpe; se anota tras el evento del golpe (no gasta rng)
  if (d.item & (KIT_BERRY_RESIST_FIRE | KIT_BERRY_RESIST_WATER | KIT_BERRY_RESIST_GRASS)) {
    const uint8_t bit = atk.type == TY_FIRE ? KIT_BERRY_RESIST_FIRE : atk.type == TY_WATER ? KIT_BERRY_RESIST_WATER
                      : atk.type == TY_GRASS ? KIT_BERRY_RESIST_GRASS : 0;
    if (bit && (d.item & bit) && battleEffectivenessT(atk.type, d) > 4) {
      d.item &= ~bit;
      usedItem = bit == KIT_BERRY_RESIST_FIRE ? BI_BERRY_FIRE : bit == KIT_BERRY_RESIST_WATER ? BI_BERRY_WATER : BI_BERRY_GRASS;
      damage = damage / 2 ? damage / 2 : 1;
    }
  }
  a.helped = false;
  if (d.subHp > 0 && damage > 0) {
    bool brokeSub = false;
    damage = bmcAbsorbSubstitute(d.subHp, uint16_t(damage > 65535 ? 65535 : damage), brokeSub);
  }
  const bool endured = bmcUnpackMiscFlags(d.miscFlags).endure && damage >= d.hp && d.hp > 0;
  if (endured) damage = d.hp - 1;
  const bool sturdy = !endured && damage >= d.hp && d.passive == EFF_STURDY && d.hp == d.maxHp;
  if (sturdy) damage = d.hp - 1;
  // Faixa Focal: con la vida llena, un golpe que lo derribaria lo deja con 1 PS; se gasta (solo en esta lucha).
  // El golpe ya lleva la vida que queda (1); 8.9: ademas se anota BE_ITEM tras el golpe
  if (!endured && !sturdy && damage >= d.hp && d.held == HELD_SASH && d.hp == d.maxHp) {
    damage = d.hp - 1;
    d.held = HELD_NONE;
    usedItem = BI_SASH;
  }
  const int dealt = damage >= d.hp ? d.hp : damage;  // 10.E: el dano que de verdad quito (base del recuo)
  d.hp = damage >= d.hp ? 0 : d.hp - damage;
  if (dealt > 0) {
    d.lastDmg = uint16_t(dealt);
    BmcMiscFlags mf = bmcUnpackMiscFlags(d.miscFlags);
    mf.lastWasSpec = !atk.physical;
    d.miscFlags = bmcPackMiscFlags(mf);
  }
  int effectiveness = eff;
  if (effectiveness && battleIsRechargeMove(a.move)) {  // 8.12: si entro y hizo dano, recarga el turno siguiente
    a.recharge = 1;
    a.rechargeMove = a.move;
  }
  battleEmit(s, log, actor, target, (d.hp ? BE_ATTACK : BE_FAINT) + effectiveness, battleHpValue(d));
  battleNoteMove(s, log, actor, target);
  if (hits > 1 && effectiveness) battleEmit(s, log, actor, target, BE_HITS, hits);
  if (usedItem) battleEmit(s, log, target, BATTLE_NO_SLOT, BE_ITEM, usedItem);
  if (crit && effectiveness) battleEmit(s, log, actor, target, BE_CRIT, 0);  // sin efecto no hay golpe que sea critico
  if (sturdy) battlePassiveNote(s, log, target, EFF_STURDY);
  if (a.passive == EFF_POWER) battlePassiveNote(s, log, actor, EFF_POWER, true);
  if (d.passive == EFF_ARMOR) battlePassiveNote(s, log, target, EFF_ARMOR, true);
  if (bmtIsAutoKo(bmt)) {
    bmtAutoKoSelfSacrifice(a.hp, false);
    battleEmit(s, log, actor, BATTLE_NO_SLOT, BE_RECOIL, 0);
  } else if (bmv == BMV_FINAL_GAMBIT && effectiveness && dealt > 0) {
    a.hp = 0;
    battleEmit(s, log, actor, BATTLE_NO_SLOT, BE_RECOIL, 0);
  }
  if (effectiveness && dealt > 0) {  // 10.E: recuo = % del dano causado (minimo 1); puede derribar al atacante
    const int pct = battleRecoilPct(a.move);
    if (pct && a.hp) {
      const int recoil = dealt * pct / 100 ? dealt * pct / 100 : 1;
      a.hp = recoil >= a.hp ? 0 : a.hp - recoil;
      battleEmit(s, log, actor, BATTLE_NO_SLOT, BE_RECOIL, battleHpValue(a));
    }
  }
  if (effectiveness && dealt > 0 && a.hp && a.move < BMOVE_COUNT && (BMOVES[a.move].fl & BMF_SELF)) {
    // 10.E fatia 4: tras causar dano, quien lanza el golpe gana/pierde estadios (-2..+2); no gasta rng
    for (int i = 0; i < BSELF_COUNT; ++i) {
      if (BSELF[i].move != a.move) continue;
      for (int stat = 0; stat < 5; ++stat) {
        const int next = battleClamp(a.stage[stat] + BSELF[i].d[stat], -2, 2);
        if (!BSELF[i].d[stat] || next == a.stage[stat]) continue;
        a.stage[stat] = int8_t(next);
        battleLogStage(s, log, actor, actor, stat);
      }
      break;
    }
  }
  if (effectiveness && dealt > 0 && a.hp && a.hp < a.maxHp && a.move < BMOVE_COUNT && (BMOVES[a.move].fl & BMF_DRAIN)) {
    // 10.E fatia 5: dreno = cura la mitad del dano causado (minimo 1, sin pasar del maximo); no gasta rng
    const int heal = dealt / 2 ? dealt / 2 : 1;
    a.hp = a.hp + heal > a.maxHp ? a.maxHp : a.hp + heal;
    battleEmit(s, log, actor, actor, BE_HEAL, battleHpValue(a));
  }
  if (effectiveness && d.hp && bmt == BMT_TRAP) {
    bmtTrapApply(d.trap, uint8_t(actor), s.rng);
  }
  if (effectiveness && dealt > 0) {
    if (bmc == BMC_CLEAR_SMOG && d.hp) bmcResetStages(d.stage);
    else if (bmc == BMC_KNOCK_OFF && d.hp) bmcKnockOffRemove(d.held);
    else if (bmc == BMC_THIEF && a.hp) bmcThiefSteal(a.held, d.held);
    else if (bmc == BMC_PHAZE && d.hp) bmcPhazeTarget(d.stage, d.chargeMove);
    else if (bmc == BMC_HAZARD_CLEAR && a.hp) bmcClearHazards(s.side[actor / 3].hazards);
  }
  if (!d.hp) {
    bmcResolveDestinyBond(d.miscFlags, d.hp, a.hp);
  }
  if (!d.hp && a.hp && a.passive == EFF_MOXIE && a.stage[0] < 2) {
    battlePassiveNote(s, log, actor, EFF_MOXIE);
    ++a.stage[0];
    battleLogStage(s, log, actor, actor, 0);
  }
  if (d.hp) battlePhaseCheck(s, log, target);  // 8.14: el campeon que baja del 50 % entra en la fase 2 (antes de que la baya lo cure)
  if (d.hp && (d.item & KIT_BERRY_HEAL) && d.hp * 2 <= d.maxHp) {  // baya de cura: el 50 % una vez
    d.item &= ~KIT_BERRY_HEAL;
    battleEmit(s, log, target, BATTLE_NO_SLOT, BE_ITEM, BI_BERRY_HEAL);
    battleHeal(s, log, target, target, BATTLE_RECOVER_PCT);
  }
  if (d.hp) {
    if (d.status == BS_FREEZE && atk.type == TY_FIRE) battleStatusEnd(s, log, target);  // el fuego descongela
    if (d.passive == EFF_CONTACT) {  // Contagio: el atacante puede recibir un status segun los tipos del dueno
      const uint8_t status = battleContactStatus(d.type1, d.type2);
      if (battleCanInflict(a, status, s.terrain) && battleRandom(s.rng) % 100 < BATTLE_CONTACT_PCT) {
        battlePassiveNote(s, log, target, EFF_CONTACT);
        battleInflict(s, log, target, actor, status);
      }
    }
  }
}

static inline void battleAttack(BattleState& s, BattleLog& log, int actor) {
  const int target = battleAttackTarget(s, actor);
  if (target >= 0) battleAttackAt(s, log, actor, target);
}

static inline void battleAttack(BattleState& s, BattleLog& log, const BattleAction& action) {
  const int actor = action.actor;
  if (action.target < 0) {
    battleAttack(s, log, actor);
    return;
  }
  BattleMon& a = battleSlot(s, actor);
  const BMoveId previous = a.move;
  a.move = action.move;
  // El Senuelo puede aparecer durante este turno, y un aliado puede haber derribado al blanco.
  int target = battleFollowTarget(s, 1 - actor / 3);
  if (target < 0)
    target = battleSlot(s, action.target).hp ? action.target : battleAttackTarget(s, actor);
  if (target >= 0) battleAttackAt(s, log, actor, target);
  a.move = previous;
}

static inline void battleSupportFallback(BattleState& s, BattleLog& log, BattleAction action) {
  if (action.move == BATTLE_MOVE_STD) {
    battleAttack(s, log, action.actor);
    return;
  }
  battleChooseAttack(s, action);
  battleAttack(s, log, action);
}

static inline void battleSupportAction(BattleState& s, BattleLog& log, const BattleAction& action) {
  int actor = action.actor, target = action.target, effect = action.effect;
  BattleMon& a = battleSlot(s, actor);
  BattleSide& allies = s.side[actor / 3];
  if (effect == EFF_NONE) {
    battleAttack(s, log, action);
    return;
  }
  if (!battleSlot(s, target).hp) {
    battleSupportFallback(s, log, action);
    return;
  }
  BattleMon& m = battleSlot(s, target);
  if ((effect == EFF_HELPING_HAND && m.helped) ||
      (effect == EFF_INTIMIDATE && m.stage[0] == -2) ||
      ((effect == EFF_RAIN || effect == EFF_SUN || effect == EFF_SNOW) && s.wx == battleWxOfEffect(effect)) ||
      (effect == EFF_SHARPEN && m.stage[battleAtkStat(m)] >= 2) ||
      (effect == EFF_CHARM && m.stage[battleAtkStat(m)] <= -2) ||
      (effect == EFF_TAUNT && m.tauntT) ||
      (battleStatusOfEffect(effect) && !battleCanInflict(m, battleStatusOfEffect(effect), s.terrain)) ||
      (battleIsTerrainEffect(effect) && s.terrain == battleTerrainOfEffect(effect)) ||  // 8.13: ya esta ese terreno
      (effect == EFF_FAKE_OUT && s.terrain == BT_PSYCHIC)) {  // 8.13: Susto (prioridad 3) no entra en el Psiquico
    battleSupportFallback(s, log, action);
    return;
  }

  a.cooldown = effect == EFF_PROTECT ? BATTLE_PROTECT_COOLDOWN : BATTLE_COOLDOWN;
  battleEmit(s, log, actor, target, BE_SUPPORT, effect);
  switch (effect) {
    case EFF_HELPING_HAND: m.helped = true; m.helpPct = a.supportPct; break;
    case EFF_COACHING:
      for (int i = 0; i < 3; ++i) {
        int slot = actor / 3 * 3 + i;
        BattleMon& ally = allies.mon[i];
        if (slot == actor || !ally.hp) continue;
        uint8_t& timer = ally.coaching[ally.coaching[0] ? 1 : 0];
        timer = 3;
        battleLogStage(s, log, actor, slot, 0);
        battleLogStage(s, log, actor, slot, 1);
      }
      break;
    case EFF_HEAL_PULSE: battleHeal(s, log, actor, target, 50 * a.supportPct / 100); break;
    case EFF_LIFE_DEW:
      for (int i = 0; i < 3; ++i) {
        if (allies.mon[i].hp) battleHeal(s, log, actor, actor / 3 * 3 + i, 15 * a.supportPct / 100);
      }
      break;
    case EFF_REDIRECT: allies.followIdx = actor % 3; allies.followT = 2; break;
    case EFF_BARRIER: allies.reflectT = 3; break;
    case EFF_TAILWIND: allies.tailwindT = 4; break;
    case EFF_TRICK_ROOM: s.trickRoomT = s.trickRoomT ? 0 : 5; break;
    case EFF_FAKE_OUT: m.flinched = true; break;
    case EFF_INTIMIDATE:
      --m.stage[0];
      battleLogStage(s, log, actor, target, 0);
      break;
    case EFF_PROTECT: a.protectT = 1; break;
    case EFF_RAIN:
    case EFF_SUN:
    case EFF_SNOW:
      s.wx = battleWxOfEffect(effect);
      s.wxT = BATTLE_WX_TURNS;
      s.wxSrc = effect;
      battleEmit(s, log, actor, BATTLE_NO_SLOT, BE_WEATHER, s.wx);
      break;
    case EFF_ELECTRIC_TERRAIN:
    case EFF_GRASSY_TERRAIN:
    case EFF_MISTY_TERRAIN:
    case EFF_PSYCHIC_TERRAIN:  // 8.13: el nuevo reemplaza al anterior; 5 turnos como el clima, el de uso incluido
      s.terrain = battleTerrainOfEffect(effect);
      s.terrainT = battleTerrainTurnsOf(s, actor);
      s.terrainSrc = effect;
      s.terrainBy = actor + 1;
      battleEmit(s, log, actor, BATTLE_NO_SLOT, BE_TERRAIN, s.terrain);
      break;
    case EFF_SHARPEN: {
      const int stat = battleAtkStat(a);
      ++a.stage[stat];
      battleLogStage(s, log, actor, actor, stat);
      break;
    }
    case EFF_RECOVER: battleHeal(s, log, actor, actor, BATTLE_RECOVER_PCT * a.supportPct / 100); break;
    case EFF_TAUNT: m.tauntT = 4; break;  // 3 turnos de bloqueo: el tick de este turno resta 1
    case EFF_CHARM: {
      const int stat = battleAtkStat(m);
      --m.stage[stat];
      battleLogStage(s, log, actor, target, stat);
      break;
    }
    case EFF_POISON: case EFF_BURN: case EFF_PARALYZE: case EFF_SLEEP: case EFF_FREEZE:
      battleInflict(s, log, actor, target, battleStatusOfEffect(effect));
      break;
    default: {
      if (effect > int(EFF_BMC_BASE) && effect <= int(EFF_BMC_BASE) + int(BMC_QUASH)) {
        const BmcEffect bmc = BmcEffect(effect - int(EFF_BMC_BASE));
        BattleSide& foes = s.side[1 - actor / 3];
        switch (bmc) {
          case BMC_STEALTH_ROCK: case BMC_SPIKES: case BMC_TOXIC_SPIKES: case BMC_STICKY_WEB:
            bmcApplyHazard(foes.hazards, bmc);
            break;
          case BMC_SAFEGUARD: case BMC_MIST:
            bmcApplyHazard(allies.hazards, bmc);
            break;
          case BMC_HAZARD_CLEAR:
            bmcClearHazards(allies.hazards);
            break;
          case BMC_COURT_CHANGE: {
            BmcSideField fa{allies.hazards, allies.reflectT, allies.lightScreenT, allies.tailwindT};
            BmcSideField fb{foes.hazards, foes.reflectT, foes.lightScreenT, foes.tailwindT};
            bmcCourtChange(fa, fb);
            allies.hazards = fa.hazards; allies.reflectT = fa.reflectT; allies.lightScreenT = fa.lightScreenT; allies.tailwindT = fa.tailwindT;
            foes.hazards = fb.hazards; foes.reflectT = fb.reflectT; foes.lightScreenT = fb.lightScreenT; foes.tailwindT = fb.tailwindT;
            break;
          }
          case BMC_SUBSTITUTE: case BMC_SHED_TAIL:
            bmcCreateSubstitute(a.hp, a.maxHp, a.subHp);
            break;
          case BMC_LEECH_SEED:
            if (!m.subHp) bmcApplyLeechSeed(m.leechBy, uint8_t(actor + 1), m.type1, m.type2);
            break;
          case BMC_WISH: {
            uint16_t wh = 0;
            if (bmcStartWish(allies.wishT, wh, a.maxHp)) {
              allies.wishVal = uint8_t((wh + 3) / 4 > 255 ? 255 : (wh + 3) / 4);
            }
            break;
          }
          case BMC_REST:
            bmcUseRest(a.hp, a.maxHp, a.status, a.statusT);
            break;
          case BMC_PAIN_SPLIT:
            bmcPainSplit(a.hp, a.maxHp, m.hp, m.maxHp);
            break;
          case BMC_PROTECT:
            a.protectT = 1;
            break;
          case BMC_KINGS_SHIELD: case BMC_SPIKY_SHIELD: case BMC_BANEFUL_BUNKER:
          case BMC_OBSTRUCT: case BMC_SILK_TRAP: case BMC_BURNING_BULWARK:
            a.protectT = uint8_t(2 + (bmc - BMC_KINGS_SHIELD));
            break;
          case BMC_ENDURE: {
            BmcMiscFlags mf = bmcUnpackMiscFlags(a.miscFlags);
            mf.endure = true;
            a.miscFlags = bmcPackMiscFlags(mf);
            break;
          }
          case BMC_ENCORE:
            bmcApplyEncore(m.encore, 0, m.moves[0] != BATTLE_MOVE_STD);
            break;
          case BMC_DISABLE:
            bmcApplyDisable(m.disable, 0, m.moves[0] != BATTLE_MOVE_STD);
            break;
          case BMC_TAUNT:
            bmcApplyTaunt(m.tauntT);
            break;
          case BMC_HAZE:
            for (int sl = 0; sl < 6; ++sl) bmcResetStages(battleSlot(s, sl).stage);
            break;
          case BMC_TOPSY_TURVY:
            bmcTopsyTurvy(m.stage);
            break;
          case BMC_HEART_SWAP:
            bmcHeartSwap(a.stage, m.stage);
            break;
          case BMC_PSYCH_UP:
            bmcPsychUp(a.stage, m.stage);
            break;
          case BMC_BELLY_DRUM:
            bmcBellyDrum(a.hp, a.maxHp, a.stage[0], 2);
            break;
          case BMC_SHELL_SMASH:
            bmcShellSmash(a.stage, -2, 2);
            break;
          case BMC_PERISH_SONG:
            for (int sl = 0; sl < 6; ++sl) {
              BattleMon& pm = battleSlot(s, sl);
              bmcStartPerishSong(pm.miscFlags, pm.hp);
            }
            break;
          case BMC_DESTINY_BOND:
            bmcSetDestinyBond(a.miscFlags, true);
            break;
          case BMC_CURSE:
            bmcUseCurse(a.hp, a.maxHp, a.type1, a.type2, a.stage, m.miscFlags, -2, 2);
            break;
          case BMC_CONFUSE:
            if (!m.subHp) bmcApplyConfusion(m.confuseT, s.rng);
            break;
          case BMC_SWAGGER:
            if (!m.subHp) {
              bmcApplyConfusion(m.confuseT, s.rng);
              m.stage[0] = int8_t(battleClamp(m.stage[0] + 2, -2, 2));
            }
            break;
          case BMC_FLATTER:
            if (!m.subHp) {
              bmcApplyConfusion(m.confuseT, s.rng);
              m.stage[2] = int8_t(battleClamp(m.stage[2] + 1, -2, 2));
            }
            break;
          case BMC_TRICK:
            bmcTrickSwap(a.held, m.held);
            break;
          case BMC_LIGHT_SCREEN:
            allies.lightScreenT = 5;
            break;
          case BMC_PHAZE:
            bmcPhazeTarget(m.stage, m.chargeMove);
            break;
          case BMC_BATON_PASS:
            for (int i = 0; i < 3; ++i) {
              if (actor / 3 * 3 + i == actor || !allies.mon[i].hp) continue;
              if (bmcBatonPass(a.stage, allies.mon[i].stage, allies.mon[i].hp, -2, 2)) break;
            }
            break;
          case BMC_ALLY_SWITCH:
            allies.followIdx = actor % 3;
            allies.followT = 1;
            break;
          case BMC_TELEPORT:
            a.trap = 0;
            a.confuseT = 0;
            battleHeal(s, log, actor, actor, 25);
            break;
          case BMC_QUASH:
            m.flinched = true;
            break;
          default:
            break;
        }
      }
      break;
    }
  }
}

static inline void battleTick(BattleState& s, BattleLog& log, uint8_t& timer, int slot, int effect) {
  if (timer && !--timer) battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_TIMER_END, effect);
}

static inline bool battleFinish(BattleState& s, BattleLog& log) {
  int alive[2] = {}, score[2] = {};
  for (int side = 0; side < 2; ++side) {
    for (const BattleMon& m : s.side[side].mon) {
      if (!m.hp) continue;
      ++alive[side];
      score[side] += 1000 * m.hp / m.maxHp;
    }
  }
  if (alive[0] && alive[1] && s.turn < 30) return false;
  s.winner = alive[0] && (!alive[1] || score[0] > score[1]) ? 0 : 1;
  battleEmit(s, log, BATTLE_NO_SLOT, BATTLE_NO_SLOT, BE_END, s.winner);
  return true;
}

static inline bool battleBefore(const BattleAction& a, const BattleAction& b, bool trickRoom) {
  if (a.priority != b.priority) return a.priority > b.priority;
  if (a.speed != b.speed) return trickRoom ? a.speed < b.speed : a.speed > b.speed;
  return a.tie > b.tie;
}

static inline bool battleStep(BattleState& s, BattleLog& log) {
  if (s.winner != BATTLE_ONGOING) return false;
  if (!s.turn) {
    battleEmit(s, log, BATTLE_NO_SLOT, BATTLE_NO_SLOT, BE_START, 0);
    if (s.wxBase != BW_NONE) battleEmit(s, log, BATTLE_NO_SLOT, BATTLE_NO_SLOT, BE_WEATHER, s.wxBase);
    if (s.wxBy) battleEmit(s, log, s.wxBy - 1, BATTLE_NO_SLOT, BE_WEATHER, s.wx);
    for (int slot = 0; slot < 6; ++slot)  // ataque X: la etapa inicial tambien se ve (flechas en el replay)
      if (battleSlot(s, slot).stage[0] && battleSlot(s, slot).hp) battleLogStage(s, log, slot, slot, 0);
    for (int slot = 0; slot < 6; ++slot) {
      if (battleSlot(s, slot).passive == EFF_INTIMIDATE && battleSlot(s, slot).hp)
        battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_INTIMIDATE, EFF_INTIMIDATE);
    }
    if (battleFinish(s, log)) return false;
  }

  ++s.turn;
  BattleAction order[6];
  int count = 0;
  for (int slot = 0; slot < 6; ++slot) {
    if (!battleSlot(s, slot).hp) continue;
    BattleAction next = battleChoose(s, slot);
    int pos = count++;
    while (pos && battleBefore(next, order[pos - 1], s.trickRoomT != 0)) {
      order[pos] = order[pos - 1];
      --pos;
    }
    order[pos] = next;
  }
  for (int i = 0; i < count; ++i) {
    BattleMon& m = battleSlot(s, order[i].actor);
    if (!m.hp) continue;
    if (m.flinched) { m.recharge = 0; continue; }
    if (!battleActionBlocked(s, log, order[i].actor)) battleSupportAction(s, log, order[i]);
  }

  for (int side = 0; side < 2; ++side) {
    BattleSide& team = s.side[side];
    battleTick(s, log, team.reflectT, side * 3, EFF_BARRIER);
    if (team.lightScreenT) --team.lightScreenT;
    battleTick(s, log, team.tailwindT, side * 3, EFF_TAILWIND);
    battleTick(s, log, team.followT, side * 3 + team.followIdx, EFF_REDIRECT);
    if (team.wishT) {
      uint16_t wh = uint16_t(team.wishVal) * 4;
      for (int i = 0; i < 3; ++i) {
        if (!team.mon[i].hp) continue;
        const uint16_t healed = bmcTickWish(team.wishT, wh, team.mon[i].hp, team.mon[i].maxHp);
        if (!team.wishT) team.wishVal = 0;
        if (healed > 0) battleEmit(s, log, side * 3 + i, side * 3 + i, BE_HEAL, battleHpValue(team.mon[i]));
        break;
      }
      if (team.wishT && !team.mon[0].hp && !team.mon[1].hp && !team.mon[2].hp) {
        --team.wishT;
        if (!team.wishT) team.wishVal = 0;
      }
    }
    if (s.futureT[side]) {
      BmtFutureSlot fs{s.futureT[side], s.futureSrc[side], BATTLE_MOVE_STD};
      uint16_t fmove = BATTLE_MOVE_STD;
      uint8_t fsrc = 0;
      if (bmtFutureTick(fs, fmove, fsrc)) {
        s.futureT[side] = 0;
        s.futureSrc[side] = 0;
        for (int i = 0; i < 3; ++i) {
          if (!team.mon[i].hp) continue;
          const uint16_t dmg = team.mon[i].maxHp / 3 ? team.mon[i].maxHp / 3 : 1;
          team.mon[i].hp = dmg >= team.mon[i].hp ? 0 : team.mon[i].hp - dmg;
          battleEmit(s, log, fsrc, side * 3 + i, (team.mon[i].hp ? BE_ATTACK : BE_FAINT) + 4, battleHpValue(team.mon[i]));
          break;
        }
      } else {
        s.futureT[side] = fs.turns;
      }
    }
    for (int i = 0; i < 3; ++i) {
      BattleMon& m = team.mon[i];
      if (m.cooldown) --m.cooldown;
      m.helped = m.flinched = false;
      m.protectT = 0;
      m.lastDmg = 0;
      if (m.miscFlags) {
        BmcMiscFlags mf = bmcUnpackMiscFlags(m.miscFlags);
        mf.endure = false;
        mf.destinyBond = false;
        m.miscFlags = bmcPackMiscFlags(mf);
      }
      battleTick(s, log, m.tauntT, side * 3 + i, EFF_TAUNT);
      if (m.encore || m.disable) {
        uint8_t dummyTaunt = 0;
        bmcTickActionControls(m.encore, m.disable, dummyTaunt);
      }
      if (m.hp && m.passive == EFF_REGEN && m.hp < m.maxHp) battlePassiveNote(s, log, side * 3 + i, EFF_REGEN);
      if (m.hp && m.passive == EFF_REGEN) battleHealAbs(s, log, side * 3 + i, m.maxHp / 16 ? m.maxHp / 16 : 1);
      // Sobras: 1/16 (minimo 1) al final de cada turno si sigue vivo; el mismo evento de cura que Regenerar (sin aviso de pasiva)
      // 8.9: BE_ITEM solo cuando la cura es efectiva (con la vida llena no hay evento)
      if (m.hp && m.held == HELD_LEFTOVERS && m.hp < m.maxHp) battleEmit(s, log, side * 3 + i, BATTLE_NO_SLOT, BE_ITEM, BI_LEFTOVERS);
      if (m.hp && m.held == HELD_LEFTOVERS) battleHealAbs(s, log, side * 3 + i, m.maxHp / 16 ? m.maxHp / 16 : 1);
      // 8.13: Terreno Relvado cura 1/16 (minimo 1) a todo el que sigue en pie; el mismo evento de cura que Sobras/Regenerar
      if (m.hp && s.terrain == BT_GRASSY) battleHealAbs(s, log, side * 3 + i, m.maxHp / 16 ? m.maxHp / 16 : 1);
      battleStatusTick(s, log, side * 3 + i);
      if (m.hp && bmtTrapTurns(m.trap)) {
        const uint8_t by = bmtTrapBy(m.trap);
        const bool alive = by >= 1 && by <= 6 && battleSlot(s, by - 1).hp > 0;
        if (bmtTrapTick(m.trap, m.hp, m.maxHp, alive) > 0) {
          battleEmit(s, log, side * 3 + i, BATTLE_NO_SLOT, BE_STATUS_DMG, battleHpValue(m));
        }
      }
      if (m.hp && m.leechBy >= 1 && m.leechBy <= 6) {
        BattleMon& caster = battleSlot(s, m.leechBy - 1);
        const uint16_t drained = bmcTickLeechSeed(m.leechBy, m.hp, m.maxHp, caster.hp, caster.maxHp);
        if (drained > 0) {
          battleEmit(s, log, side * 3 + i, BATTLE_NO_SLOT, BE_STATUS_DMG, battleHpValue(m));
          battleEmit(s, log, m.leechBy - 1, m.leechBy - 1, BE_HEAL, battleHpValue(caster));
        }
      }
      if (m.hp && m.miscFlags) {
        if (bmcUnpackMiscFlags(m.miscFlags).curse) {
          const uint16_t cdmg = m.maxHp / 4 ? m.maxHp / 4 : 1;
          m.hp = cdmg >= m.hp ? 0 : m.hp - cdmg;
          battleEmit(s, log, side * 3 + i, BATTLE_NO_SLOT, BE_STATUS_DMG, battleHpValue(m));
        }
        if (m.hp && bmcTickPerishSong(m.miscFlags, m.hp)) {
          battleEmit(s, log, side * 3 + i, BATTLE_NO_SLOT, BE_STATUS_DMG, 0);
        }
      }
      battlePhaseCheck(s, log, side * 3 + i);  // 8.14: el veneno o la quemadura tambien pueden bajarlo del 50 %
      bool expired = false;
      for (uint8_t& timer : m.coaching) {
        if (timer && !--timer) expired = true;
      }
      if (expired) {
        int slot = side * 3 + i;
        battleLogStage(s, log, slot, slot, 0);
        battleLogStage(s, log, slot, slot, 1);
      }
    }
  }
  battleTick(s, log, s.trickRoomT, BATTLE_NO_SLOT, EFF_TRICK_ROOM);
  if (s.wxT && !--s.wxT) {  // acaba el clima temporal: vuelve el del mundo
    s.wx = s.wxBase;
    battleEmit(s, log, BATTLE_NO_SLOT, BATTLE_NO_SLOT, BE_TIMER_END, s.wxSrc);
  }
  if (s.terrainT && !--s.terrainT) {  // 8.13: acaba el terreno (el clima sigue su propio plazo)
    s.terrain = BT_NONE;
    battleEmit(s, log, BATTLE_NO_SLOT, BATTLE_NO_SLOT, BE_TIMER_END, s.terrainSrc);
  }
  battleFinish(s, log);
  return true;
}

static inline uint8_t battleRun(BattleState& s, BattleLog& log) {
  while (battleStep(s, log)) {}
  return s.winner;
}

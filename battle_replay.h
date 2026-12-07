#pragma once
#include "battle.h"

struct ReplayView {
  uint8_t hp[6];
  int8_t stage[6][5];
  uint8_t reflectT[2], tailwindT[2], followSlot[2];
  bool trickRoom;
  uint8_t status[6];  // BS_* de cada puesto (battle_status.h), 0 = ninguno
  uint8_t statusT[6]; // turnos de accion restantes; el log no revela la tirada inicial del sueno
  uint8_t wx, wxBase;  // clima de la lucha (BW_*) y el del mundo, al que vuelve el temporal
  uint8_t wxT;         // turnos restantes; 0 = clima permanente
  uint8_t terrain;     // 8.13: terreno activo (BT_*, 0 = ninguno); BE_TERRAIN lo pone y el BE_TIMER_END de su efecto lo quita
  uint8_t terrainT, terrainTotal;
  uint8_t terrainCrystalSlots;
  uint8_t revealedPassive[6]; // EFF_* revelado en el replay (0 = oculto)
  uint8_t revealedItem[6];    // BI_* revelado en el replay (0 = oculto)
  uint8_t lastTurn;
};

struct Replay {
  const BattleLog* log;
  uint16_t pos, actions, done;
  ReplayView view;
};

// BE_STATUS_SKIP y BE_RECHARGE (8.12) son cabezas de su propia accion, asi que no entran aqui. BE_PHASE (8.14) sigue a la accion que bajo al campeon del 50 %.
static inline uint16_t replayActionEnd(const BattleLog& log, uint16_t head) {
  uint16_t pos = head + 1;
  while (pos < log.n && log.ev[pos].turn == log.ev[head].turn &&
         (log.ev[pos].type == BE_HEAL || log.ev[pos].type == BE_STAGE || log.ev[pos].type == BE_WEATHER ||
          log.ev[pos].type == BE_STATUS || log.ev[pos].type == BE_PASSIVE || log.ev[pos].type == BE_CRIT || log.ev[pos].type == BE_MOVE || log.ev[pos].type == BE_ITEM || log.ev[pos].type == BE_TERRAIN || log.ev[pos].type == BE_PHASE || log.ev[pos].type == BE_RECOIL || log.ev[pos].type == BE_HITS)) ++pos;
  return pos;
}

static inline uint16_t replayCountActions(const BattleLog& log) {
  uint16_t actions = 0;
  for (uint16_t pos = 0; pos < log.n; pos = replayActionEnd(log, pos)) ++actions;
  return actions;
}

// startHp (opcional): battleHpValue de cada puesto ANTES de la lucha (Copa: HP que viene de la anterior)
static inline void replayInit(Replay& r, const BattleLog& log, const bool present[6],
                              const uint8_t* startHp = nullptr, const BattleState* state = nullptr) {
  r = {};
  r.log = &log;
  r.actions = replayCountActions(log);
  for (int slot = 0; slot < 6; ++slot)
    r.view.hp[slot] = !present[slot] ? 0 : startHp ? startHp[slot] : 255;
  r.view.terrainTotal = BATTLE_TERRAIN_TURNS;
  if (state) {
    // Cristal nao e consumido, entao o estado final identifica quem o carregava.
    for (int slot = 0; slot < 6; ++slot)
      if (battleSlot(*state, slot).held == HELD_CRYSTAL)
        r.view.terrainCrystalSlots |= 1u << slot;
  }
  r.view.followSlot[0] = r.view.followSlot[1] = BATTLE_NO_SLOT;
}

static inline void replayApply(ReplayView& view, const BattleEvent& event) {
  const int actor = event.actor & 15, target = event.actor >> 4;
  const int side = actor / 3;
  if (event.turn > view.lastTurn) {
    const uint8_t elapsed = event.turn - view.lastTurn;
    if (view.wxT) view.wxT = elapsed >= view.wxT ? 0 : view.wxT - elapsed;
    if (view.terrainT) view.terrainT = elapsed >= view.terrainT ? 0 : view.terrainT - elapsed;
    view.lastTurn = event.turn;
  }
  if (event.type >= BE_ATTACK && event.type <= BE_HEAL) {
    if (target < 6) view.hp[target] = event.value;
  } else if (event.type == BE_STAGE) {
    const int stat = event.value / 8;
    if (target < 6 && stat < 5) view.stage[target][stat] = event.value % 8 - 2;
  } else if (event.type == BE_STATUS) {
    if (target < 6) {
      view.status[target] = event.value;
      view.statusT[target] = event.value == BS_SLEEP ? 2 : event.value == BS_FREEZE ? BATTLE_FREEZE_MAX : 0;
    }
  } else if (event.type == BE_STATUS_SKIP) {
    if (actor < 6 && view.statusT[actor]) --view.statusT[actor];
  } else if (event.type == BE_STATUS_END) {
    if (actor < 6) { view.status[actor] = 0; view.statusT[actor] = 0; }
  } else if (event.type == BE_STATUS_DMG || event.type == BE_RECOIL) {
    if (actor < 6) view.hp[actor] = event.value;  // 0 = cayo
  } else if (event.type == BE_WEATHER) {
    view.wx = event.value;
    if (actor == BATTLE_NO_SLOT) { view.wxBase = event.value; view.wxT = 0; }
    else {
      view.wxT = BATTLE_WX_TURNS;
      if (event.turn == 0 && actor < 6) view.revealedPassive[actor] = EFF_WEATHER_ABILITY;
    }
  } else if (event.type == BE_TERRAIN) {
    view.terrain = event.value;
    view.terrainTotal = actor < 6 && (view.terrainCrystalSlots & (1u << actor))
        ? BATTLE_TERRAIN_CRYSTAL_TURNS : BATTLE_TERRAIN_TURNS;
    view.terrainT = view.terrainTotal;
  } else if (event.type == BE_INTIMIDATE && actor < 6) {
    view.revealedPassive[actor] = EFF_INTIMIDATE;
    const int first = (1 - side) * 3;
    for (int slot = first; slot < first + 3; ++slot)
      if (view.hp[slot] && view.stage[slot][0] > -2) --view.stage[slot][0];
  } else if (event.type == BE_PASSIVE && actor < 6) {
    if (battleIsPassiveId(event.value)) view.revealedPassive[actor] = event.value;
  } else if (event.type == BE_ITEM && actor < 6) {
    if (event.value >= BI_SASH && event.value <= BI_BERRY_CURE) view.revealedItem[actor] = event.value;
  } else if (event.type == BE_SUPPORT || event.type == BE_TIMER_END) {
    const bool start = event.type == BE_SUPPORT;
    if (!start && (event.value == EFF_RAIN || event.value == EFF_SUN || event.value == EFF_SNOW ||
                   event.value == EFF_WEATHER_ABILITY)) {
      view.wx = view.wxBase;  // acabo el clima temporal
      view.wxT = 0;
    }
    if (!start && battleIsTerrainEffect(event.value)) { view.terrain = BT_NONE; view.terrainT = 0; }  // acabo el terreno
    if (event.value == EFF_TRICK_ROOM) view.trickRoom = start && !view.trickRoom;
    if (actor >= 6) return;
    switch (event.value) {
      case EFF_BARRIER: view.reflectT[side] = start ? 3 : 0; break;
      case EFF_TAILWIND: view.tailwindT[side] = start ? 4 : 0; break;
      case EFF_REDIRECT: view.followSlot[side] = start ? actor : BATTLE_NO_SLOT; break;
    }
  }
}

static inline bool replayNext(Replay& r, uint16_t& head) {
  if (r.pos >= r.log->n) return false;
  head = r.pos;
  const uint16_t end = replayActionEnd(*r.log, head);
  while (r.pos < end) replayApply(r.view, r.log->ev[r.pos++]);
  ++r.done;
  return true;
}

static inline uint16_t replayActionMs(uint16_t actions) {
  // velocidade 0,5x da original (era 12000 ms, 60..600 ms por acao): tempo / 0,5
  const unsigned ms = actions ? 24000u / actions : 1200u;
  return ms < 120 ? 120 : ms > 1200 ? 1200 : ms;
}

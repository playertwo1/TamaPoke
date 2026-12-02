#pragma once
// Status de las luchas 3v3 (docs/battle/FASE6-STATUS.md): veneno, quemadura, paralisis, sueno y congelacion.
// Logica pura de tablas y constantes, sin BattleMon (el estado lo lleva battle.h). Se prueba en el PC.
#include <stdint.h>
#include "battle_data.h"
#include "sport.h"

enum : uint8_t { BS_NONE = 0, BS_POISON, BS_BURN, BS_PARALYSIS, BS_SLEEP, BS_FREEZE, BS_COUNT };

// Calibracion (test/sim_status.cpp, FASE6-STATUS.md "Medidas")
constexpr int BATTLE_POISON_DIV = 8;        // el veneno quita maxHp / 8 al final de cada turno (minimo 1)
constexpr int BATTLE_BURN_DIV = 16;         // la quemadura quita maxHp / 16 (minimo 1) y reduce a la mitad el ataque fisico
constexpr int BATTLE_PARA_SKIP_PCT = 25;    // % de perder la accion con paralisis (y la Vel va a la mitad)
constexpr int BATTLE_THAW_PCT = 25;         // % de descongelarse en cada intento de actuar
constexpr uint8_t BATTLE_FREEZE_MAX = 3;    // acciones que como mucho pierde el congelado
constexpr int BATTLE_SLEEP_LONG_PCT = 35;   // el sueno hace perder 1 accion, o 2 con este % (calibrado: con 1..3 acciones era dominante)
constexpr int BATTLE_CONTACT_PCT = 30;      // % de Contagio al recibir un ataque

// status que da un suporte (EFF_POISON..EFF_FREEZE); BS_NONE si el efecto no es de status
static inline uint8_t battleStatusOfEffect(int effect) {
  return effect >= EFF_POISON && effect <= EFF_FREEZE ? (uint8_t)(effect - EFF_POISON + BS_POISON) : (uint8_t)BS_NONE;
}

// inmunidad por tipo (cada tipo del defensor, sea type1 o type2): veneno: Veneno y Acero; quemadura: Fuego;
// paralisis: Electrico; congelacion: Hielo; el sueno no tiene
static inline bool battleStatusImmune(uint8_t type1, uint8_t type2, uint8_t status) {
  for (uint8_t type : {type1, type2}) {
    switch (status) {
      case BS_POISON: if (type == TY_POISON || type == TY_STEEL) return true; break;
      case BS_BURN: if (type == TY_FIRE) return true; break;
      case BS_PARALYSIS: if (type == TY_ELECTRIC) return true; break;
      case BS_FREEZE: if (type == TY_ICE) return true; break;
    }
  }
  return false;
}

// status que da Contagio segun los tipos del dueno: Fuego quema, Electrico paraliza, Hielo congela, Planta duerme, otro envenena
static inline uint8_t battleContactStatus(uint8_t type1, uint8_t type2) {
  static const struct { uint8_t type, status; } MAP[] = {
    {TY_FIRE, BS_BURN}, {TY_ELECTRIC, BS_PARALYSIS}, {TY_ICE, BS_FREEZE}, {TY_GRASS, BS_SLEEP}};
  for (const auto& m : MAP)
    if (type1 == m.type || type2 == m.type) return m.status;
  return BS_POISON;
}

// suporte de status que usa un RIVAL (solo battleGymInit con rivalStatus): el primero de este orden que la especie
// aprende (mascara de battle_data.h). Vacio = el rival no usa status.
static const uint8_t BATTLE_RIVAL_STATUS_ORDER[] = {EFF_PARALYZE, EFF_BURN, EFF_POISON, EFF_SLEEP, EFF_FREEZE};
static inline uint8_t battleRivalStatusSupport(uint16_t dex) {
  const uint32_t mask = battleSupportMask(dex);
  for (uint8_t effect : BATTLE_RIVAL_STATUS_ORDER)
    if (mask >> (effect - 6) & 1) return effect;  // bit del suporte 24..28 en la mascara compacta: id - 6
  return EFF_NONE;
}

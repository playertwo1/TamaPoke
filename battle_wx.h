#pragma once
// Clima de las luchas 3v3 (docs/battle/FASE6-EFEITOS.md): del tiempo real (weather.h) al clima de la
// lucha, y lo que hace al dano. Logica pura, sin pantalla ni NVS: se prueba en el PC (test_battle_wx.cpp).
#include <stdint.h>
#include "sport.h"
#include "weather.h"

enum : uint8_t { BW_NONE = 0, BW_RAIN, BW_SUN, BW_SNOW, BW_STORM, BW_COUNT };

#define WXSNAP_MAX_AGE_S (24UL * 60 * 60)  // el ultimo clima conocido vale como mucho 24 h (decision del usuario)

// Lo que se sabe del mundo: el tiempo, el sol y cuando se midio.
struct WxSnap {
  uint8_t kind = WX_UNKNOWN;
  bool valid = false;
  int16_t sunriseMin = -1, sunsetMin = -1;  // minuto del dia local, -1 = no se sabe
  uint32_t stamp = 0;                       // epoch local (s) de la ultima lectura valida; 0 = en vivo (sin limite)
};

// WX_* + fase del dia -> BW_* (tabla 2.1). El cielo despejado solo es sol de dia (no al amanecer ni de noche).
static inline uint8_t battleWxOf(const WxSnap& w, int minuteOfDay) {
  if (!w.valid) return BW_NONE;
  switch (w.kind) {
    case WX_RAIN: return BW_RAIN;
    case WX_SNOW: return BW_SNOW;
    case WX_STORM: return BW_STORM;
    case WX_CLEAR: return dayPhase(minuteOfDay, w.sunriseMin, w.sunsetMin) == PH_DAY ? BW_SUN : BW_NONE;
    default: return BW_NONE;
  }
}

// El clima de una lucha en el instante t (epoch local, s). Con stamp != 0 y mas de 24 h de antiguedad: sin clima.
// t == 0 (sin reloj): las 13:00, como petWeather().
static inline uint8_t battleWxAt(const WxSnap& w, uint32_t t) {
  if (w.stamp && t > w.stamp && t - w.stamp > WXSNAP_MAX_AGE_S) return BW_NONE;
  return battleWxOf(w, t ? (int)((t / 60) % 1440) : 13 * 60);
}

// Lo guardado en NVS (tpidle/"wx", uint64): bajo = tiempo + sol (cuantizado a 5 min), alto = stamp.
static inline uint64_t wxPack(const WxSnap& w) {
  if (!w.valid || w.kind > WX_STORM) return 0;
  const uint32_t rise = w.sunriseMin >= 0 && w.sunriseMin < 1440 ? (uint32_t)(w.sunriseMin / 5) : 0x3FF;
  const uint32_t set = w.sunsetMin >= 0 && w.sunsetMin < 1440 ? (uint32_t)(w.sunsetMin / 5) : 0x3FF;
  const uint32_t lo = (uint32_t)w.kind | (1u << 3) | (rise << 4) | (set << 14);
  return (uint64_t)w.stamp << 32 | lo;
}
static inline WxSnap wxUnpack(uint64_t v) {
  WxSnap w;
  const uint32_t lo = (uint32_t)v;
  if (!(lo >> 3 & 1) || (lo & 7) > WX_STORM) return w;
  w.valid = true;
  w.kind = lo & 7;
  const uint32_t rise = lo >> 4 & 0x3FF, set = lo >> 14 & 0x3FF;
  w.sunriseMin = rise == 0x3FF ? -1 : (int16_t)(rise * 5);
  w.sunsetMin = set == 0x3FF ? -1 : (int16_t)(set * 5);
  w.stamp = (uint32_t)(v >> 32);
  return w;
}

// Factor de dano del clima para un golpe de tipo moveType: num/den (tabla 2.2).
static inline void battleWxMul(uint8_t wx, uint8_t moveType, int& num, int& den) {
  num = den = 1;
  switch (wx) {
    case BW_RAIN: if (moveType == TY_WATER) { num = 3; den = 2; } else if (moveType == TY_FIRE) { den = 2; } break;
    case BW_SUN: if (moveType == TY_FIRE) { num = 3; den = 2; } else if (moveType == TY_WATER) { den = 2; } break;
    case BW_SNOW: if (moveType == TY_ICE) { num = 3; den = 2; } break;
    case BW_STORM: if (moveType == TY_ELECTRIC) { num = 3; den = 2; } break;
  }
}

// Fase 8.13 (D9): terrenos de campo. Un terreno activo a la vez, coexistiendo con el clima (BW_*).
// Duracion fija de 5 turnos (el de uso incluido), igual que BATTLE_WX_TURNS.
enum : uint8_t { BT_NONE = 0, BT_ELECTRIC, BT_GRASSY, BT_MISTY, BT_PSYCHIC, BT_COUNT };
constexpr uint8_t BATTLE_TERRAIN_TURNS = 5;
constexpr uint8_t BATTLE_TERRAIN_CRYSTAL_TURNS = 8;  // 9.C: el terreno que crea quien lleva el cristal

// Factor multiplicativo del terreno sobre num/den ya inicializados:
// Electrico: Electrico +30 %; Relvado: Planta +30 %; Nevoa: Dragao -50 %; Psiquico: Psiquico +30 %.
// Con BT_NONE no toca num/den (mismo redondeo exacto en luchas sin terreno).
static inline void battleTerrainMul(uint8_t terrain, uint8_t moveType, int& num, int& den) {
  switch (terrain) {
    case BT_ELECTRIC: if (moveType == TY_ELECTRIC) { num *= 13; den *= 10; } break;
    case BT_GRASSY: if (moveType == TY_GRASS) { num *= 13; den *= 10; } break;
    case BT_MISTY: if (moveType == TY_DRAGON) { den *= 2; } break;
    case BT_PSYCHIC: if (moveType == TY_PSYCHIC) { num *= 13; den *= 10; } break;
  }
}

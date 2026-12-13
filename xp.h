#pragma once
// XP de verdade (docs/battle/XP.md): curvas, nivel por XP, XP por luta y su division por 3.
// Logica pura (testada en test/test_xp.cpp). Aun no esta conectada al guardado ni a las lutas (fase 1).
#include <stdint.h>

constexpr uint8_t XP_LEVEL_MAX = 100;
enum : uint8_t { XPC_FAST = 0, XPC_MEDIUM, XPC_SLOW, XPC_COUNT };
// tipo de luta: multiplica el XP (D4 del cuestionario de la presentacion)
enum : uint8_t { XPK_ROUTE = 0, XPK_LEADER, XPK_GYM, XPK_CUP, XPK_COUNT };

// curva de la linea por la rareza de su forma basica (dex.h: R_COMUN=1, R_RARO=2, R_LEGENDARIO=3): comun
// sube rapido, legendario despacio, el resto medio
static inline uint8_t xpCurveOf(uint8_t baseRarity) {
  return baseRarity == 1 ? XPC_FAST : baseRarity == 3 ? XPC_SLOW : XPC_MEDIUM;
}

// XP total para ESTAR en el nivel lv (1 = 0; techo 100): 4n^3/5, n^3 o 5n^3/4
static inline uint32_t xpForLevel(uint8_t curve, uint32_t lv) {
  if (lv <= 1) return 0;
  if (lv > XP_LEVEL_MAX) lv = XP_LEVEL_MAX;
  const uint32_t cube = lv * lv * lv;
  return curve == XPC_FAST ? cube * 4 / 5 : curve == XPC_SLOW ? cube * 5 / 4 : cube;
}

static inline uint8_t xpLevelOf(uint8_t curve, uint32_t xp) {
  uint8_t lv = 1;
  while (lv < XP_LEVEL_MAX && xpForLevel(curve, (uint32_t)lv + 1) <= xp) ++lv;
  return lv;
}

// XP del nivel actual al siguiente: into = ya ganado dentro del nivel, span = lo que cuesta el nivel
// (0 y 0 en el nivel maximo)
static inline void xpProgress(uint8_t curve, uint32_t xp, uint32_t& into, uint32_t& span) {
  const uint8_t lv = xpLevelOf(curve, xp);
  if (lv >= XP_LEVEL_MAX) { into = span = 0; return; }
  const uint32_t a = xpForLevel(curve, lv);
  into = xp - a;
  span = xpForLevel(curve, (uint32_t)lv + 1) - a;
}

// reserva de XP de uma luta (se divide entre os 3 do time): 27 * nivelRival ganhando (9 por nivel por cabeca),
// 20 % perdendo; lider, ginasio e copa pagam o dobro. Subir um nivel custa ~3n^2, entao sao ~n/3 vitorias por nivel
// (docs/battle/PROGRESSAO.md). Antes crescia com n^2: sempre meio nivel por vitoria, em qualquer nivel.
constexpr uint32_t XP_POOL_PER_LEVEL = 27;
static inline uint32_t xpFightPool(uint32_t foeLevel, bool won, uint8_t kind) {
  const uint32_t n = foeLevel > XP_LEVEL_MAX ? XP_LEVEL_MAX : foeLevel;
  uint32_t pool = XP_POOL_PER_LEVEL * n;
  if (!won) pool = pool / 5;
  return kind == XPK_ROUTE ? pool : pool * 2;
}

// un tercio para cada uno de los 3, incluido quien cayo; el resto de la division se pierde
static inline uint32_t xpShare(uint32_t pool) { return pool / 3; }

// el XP que le toca a quien ya esta en el nivel lv de su curva (los guardados de antes: nivel de hoy)
static inline uint32_t xpFromLegacyLevel(uint8_t curve, uint32_t lv) { return xpForLevel(curve, lv); }

// suma sin pasar del XP del nivel maximo
static inline uint32_t xpAdd(uint8_t curve, uint32_t xp, uint32_t gain) {
  const uint32_t top = xpForLevel(curve, XP_LEVEL_MAX);
  return gain >= top - (xp < top ? xp : top) ? top : xp + gain;
}

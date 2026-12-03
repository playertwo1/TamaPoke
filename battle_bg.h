#pragma once
// Fundos das lutas (rotas, ginasios, copa): so a escolha da paleta, logica pura (test/test_battle_bg.cpp).
// O desenho fica em battle_bg.ino. Cores em RGB 0xRRGGBB; todas claras para o texto escuro seguir legivel.
#include <stdint.h>

enum : uint8_t {
  BBG_PRADERA, BBG_PLAYA, BBG_BOSQUE, BBG_VOLCAN, BBG_MONTANA, BBG_NIEVE,  // = DEX_TBL[].biome 0..5
  BBG_GIMNASIO, BBG_COPA, BBG_COUNT
};

struct BattleBg {
  uint32_t sky0;    // topo do ceu
  uint32_t sky1;    // horizonte
  uint32_t ground;  // chao
  uint32_t plat;    // plataforma sob cada Pokemon
  uint32_t accent;  // detalhe do chao (pontos, linhas)
};

static const BattleBg BATTLE_BG[BBG_COUNT] = {
  {0xA8D8F0, 0xE6F3DC, 0x9BCB6B, 0x7EAF52, 0x86B95A},  // pradera
  {0x98D4F0, 0xF4EFCF, 0xEAD79B, 0xCDB77A, 0xF6EBC4},  // playa
  {0xB4D3A0, 0xDCE8C6, 0x6FA05B, 0x57854A, 0x5C8F4C},  // bosque
  {0xEDB48C, 0xF6DDBB, 0xB06B50, 0x8E5440, 0xE0793C},  // volcan
  {0xB7C3D8, 0xE4E7EE, 0xA3A3A8, 0x85858C, 0x8F8F96},  // montana
  {0xD8E6F4, 0xF8FBFF, 0xF2F7FC, 0xC9D9EA, 0xFFFFFF},  // nieve
  {0xD9CDB5, 0xEFE6D2, 0xB59B72, 0x967F5B, 0x9C8460},  // ginasio (arena)
  {0xDCCFEA, 0xF1E9F7, 0xC9BCDF, 0xA89BC4, 0xE3B93C},  // copa (arena com dourado)
};

// biome: bioma do rival (DEX_TBL[].biome, 0..5); outro valor cai na pradera.
static inline uint8_t battleBgPick(bool league, bool route, int biome) {
  if (league) return BBG_COPA;
  if (!route) return BBG_GIMNASIO;
  return (biome >= 0 && biome <= BBG_NIEVE) ? (uint8_t)biome : (uint8_t)BBG_PRADERA;
}

// mistura linear de a para b, t em 0..255
static inline uint32_t battleBgMix(uint32_t a, uint32_t b, uint8_t t) {
  uint32_t out = 0;
  for (int sh = 16; sh >= 0; sh -= 8) {
    const int ca = (a >> sh) & 255, cb = (b >> sh) & 255;
    out |= (uint32_t)(ca + (cb - ca) * t / 255) << sh;
  }
  return out;
}

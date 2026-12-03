#include "framework.h"
#include "../battle_bg.h"

TEST(fundo, escolha_por_contexto) {
  CHECK_EQ(battleBgPick(true, true, 3), BBG_COPA);       // copa vence tudo
  CHECK_EQ(battleBgPick(false, false, 3), BBG_GIMNASIO);  // ginasio ignora o bioma
  for (int b = 0; b < 6; ++b) CHECK_EQ(battleBgPick(false, true, b), b);  // rota: o bioma do rival
  CHECK_EQ(battleBgPick(false, true, 9), BBG_PRADERA);   // bioma invalido
  CHECK_EQ(battleBgPick(false, true, -1), BBG_PRADERA);
}

TEST(fundo, paletas_distintas_e_claras) {
  for (int i = 0; i < BBG_COUNT; ++i) {
    for (int j = i + 1; j < BBG_COUNT; ++j)
      CHECK(BATTLE_BG[i].ground != BATTLE_BG[j].ground || BATTLE_BG[i].sky0 != BATTLE_BG[j].sky0);
    // ceu claro: cada canal do horizonte >= 0xB0, para o texto escuro ler
    for (int sh = 0; sh <= 16; sh += 8) CHECK(((BATTLE_BG[i].sky1 >> sh) & 255) >= 0xB0);
  }
}

TEST(fundo, mistura) {
  CHECK_EQ(battleBgMix(0x000000, 0xFFFFFF, 0), 0x000000u);
  CHECK_EQ(battleBgMix(0x000000, 0xFFFFFF, 255), 0xFFFFFFu);
  CHECK_EQ(battleBgMix(0x102030, 0x102030, 128), 0x102030u);
  CHECK_EQ(battleBgMix(0xFF0000, 0x0000FF, 255), 0x0000FFu);
}

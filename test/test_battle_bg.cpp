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

// ---- fundos de arte (battle_fb.h): ficheiros gerados por tools/make_fightbg.py em tools/sdcard/mons ----
#include "../battle_fb.h"
#include <vector>

static std::vector<uint8_t> lerFundo(int id) {
  char p[64];
  snprintf(p, sizeof(p), "../tools/sdcard/mons/fight%d.bin", id);
  std::vector<uint8_t> v;
  if (FILE *f = fopen(p, "rb")) {
    uint8_t b[4096];
    size_t n;
    while ((n = fread(b, 1, sizeof(b), f)) > 0) v.insert(v.end(), b, b + n);
    fclose(f);
  }
  return v;
}

TEST(fundo, caminho_por_fundo) {
  char p[24];
  fbPath(BBG_COPA, p, sizeof(p));
  CHECK_EQ(std::string(p), std::string("/mons/fight7.bin"));
  fbPath(BBG_PRADERA, p, sizeof(p));
  CHECK_EQ(std::string(p), std::string("/mons/fight0.bin"));
}

TEST(fundo, os_oito_ficheiros_sao_validos) {
  for (int id = 0; id < BBG_COUNT; ++id) {
    std::vector<uint8_t> v = lerFundo(id);
    CHECK_EQ(v.size(), (size_t)FB_FILE_SIZE);
    const uint8_t n = fbHeadColors(v.data(), (uint32_t)v.size());
    CHECK(n >= 1 && n <= FB_COLORS);
    CHECK(fbIndexesOk(v.data() + FB_HEAD, FB_W * FB_H, n));
    uint16_t pal[16];
    memcpy(pal, v.data() + 10, sizeof(pal));
    // o canto de cima (ceu) nunca e preto: a arte e opaca e clara
    CHECK(pal[v.data()[FB_HEAD]] != 0);
  }
}

TEST(fundo, cabecalho_invalido_e_recusado) {
  std::vector<uint8_t> v = lerFundo(0);
  CHECK(fbHeadColors(v.data(), (uint32_t)v.size() - 1) == 0);  // tamanho errado
  std::vector<uint8_t> m = v;
  m[0] = 'X';
  CHECK(fbHeadColors(m.data(), (uint32_t)m.size()) == 0);      // magic
  m = v;
  m[8] = 0;
  CHECK(fbHeadColors(m.data(), (uint32_t)m.size()) == 0);      // 0 cores
  m[8] = 17;
  CHECK(fbHeadColors(m.data(), (uint32_t)m.size()) == 0);      // mais de 16
  m = v;
  m[4] = 120;                                                  // largura 120
  CHECK(fbHeadColors(m.data(), (uint32_t)m.size()) == 0);
  uint8_t idx[4] = { 0, 1, 2, 3 };
  CHECK(fbIndexesOk(idx, 4, 4));
  CHECK(!fbIndexesOk(idx, 4, 3));  // indice 3 sem cor
}

TEST(fundo, ampliacao_2x_nearest_neighbor) {
  const uint16_t pal[16] = { 0x1111, 0x2222, 0x3333, 0x4444 };
  uint8_t src[FB_W];
  for (int x = 0; x < FB_W; ++x) src[x] = (uint8_t)(x % 4);
  uint16_t out[4 * FB_W];
  fbRow2x(src, pal, out);
  for (int x = 0; x < FB_W; ++x)
    for (int k = 0; k < 4; ++k) CHECK_EQ(out[(k >> 1) * 2 * FB_W + 2 * x + (k & 1)], pal[x % 4]);
  // com o ficheiro real: o pixel (x,y) da arte ocupa exatamente (2x..2x+1, 2y..2y+1), sem mistura
  std::vector<uint8_t> v = lerFundo(BBG_PRADERA);
  uint16_t p[16];
  memcpy(p, v.data() + 10, sizeof(p));
  for (int y : { 0, 125, 239 }) {
    fbRow2x(v.data() + FB_HEAD + y * FB_W, p, out);
    for (int x = 0; x < FB_W; ++x) {
      const uint16_t c = p[v[FB_HEAD + y * FB_W + x]];
      CHECK_EQ(out[2 * x], c);
      CHECK_EQ(out[2 * x + 1], c);
      CHECK_EQ(out[2 * FB_W + 2 * x], c);
      CHECK_EQ(out[2 * FB_W + 2 * x + 1], c);
    }
  }
}

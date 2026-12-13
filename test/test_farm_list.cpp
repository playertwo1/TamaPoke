#include "framework.h"
#include "../farm_list.h"

TEST(farm_list, ordena_por_nivel_nome_tipo_e_favorito) {
  const FlItem base[4] = {{"pidgey", 16, 0, 12, 9, false}, {"Abra", 63, 1, 30, 10, false},
                          {"Charmander", 4, 2, 12, 1, true}, {"Vulpix", 37, -1, 20, 1, false}};
  const int16_t want[FL_SORTS][4] = {{63, 37, 4, 16}, {63, 4, 16, 37}, {37, 4, 16, 63}, {4, 63, 37, 16}};
  for (uint8_t s = 0; s < FL_SORTS; ++s) {
    FlItem v[4];
    for (int i = 0; i < 4; ++i) v[i] = base[i];
    flSort(v, 4, s);
    for (int i = 0; i < 4; ++i) CHECK_EQ(v[i].dex, want[s][i]);
  }
}

TEST(farm_list, paginas) {
  CHECK_EQ(flPages(0), 1);
  CHECK_EQ(flPages(5), 1);
  CHECK_EQ(flPages(6), 2);
  CHECK_EQ(flPages(31), 7);
}

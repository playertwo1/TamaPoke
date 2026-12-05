// Herramienta de la 8.13 (no entra en el make): imprime la huella de lutas sin terreno de terrain_golden.h.
// Se compila contra el arbol de la 8.12 (git archive de la rama antes de la 8.13) y contra el de la 8.13 y deben coincidir.
// `golden_terrain sets` imprime los conjuntos automaticos (con -DHAS_TERRAIN en la 8.13). Compilar:
// g++ -std=c++17 -O1 -include win_compat.h -I shim -I ../sim/third_party/ArduinoJson/src -o build/golden_terrain golden_terrain.cpp
//     shim/shim.cpp ../pet.cpp ../i18n.cpp ../weather.cpp ../holiday.cpp ../stackchan.cpp
#include <cstdio>
#include <cstring>
#include "terrain_golden.h"

int main(int argc, char** argv) {
  if (argc > 1 && !std::strcmp(argv[1], "sets")) {  // una linea por (especie, nivel): "dex lv hash conTerreno" (conTerreno = 0 en la 8.12)
    for (uint16_t dex = 1; dex <= BMOVE_SPECIES; ++dex)
      for (uint16_t lv : TERRAIN_SET_LEVELS) {
        uint8_t m[4];
        battleAutoMoves(dex, lv, 0, m);
        int terreno = 0;
#ifdef HAS_TERRAIN
        for (uint8_t x : m) terreno += x != BATTLE_MOVE_STD && battleIsTerrainEffect(BMOVES[x].eff);
#endif
        std::printf("%u %u %016llx %d\n", dex, lv, (unsigned long long)terrainSetHash(dex, lv, m), terreno);
      }
    return 0;
  }
  const TerrainGolden g = terrainGoldenRun(1500);
  std::printf("fights=%d hash=0x%016llxull winners=%u/%u maxLog=%d\n", g.fights, (unsigned long long)g.hash, g.winners[0], g.winners[1], g.maxLog);
  return 0;
}

// Golpes curados y aprendizaje por nivel (battle_moves.h, generado por tools/gen_moves.py).
#include "framework.h"
#include "../battle_data.h"
#include "../battle_moves.h"
#include <string.h>

static int idxDe(const char *nombre) {
  for (int i = 0; i < BMOVE_COUNT; i++) if (!strcmp(BMOVE_NAME_EN[i], nombre)) return i;
  return -1;
}

// nivel al que la especie aprende el golpe, o -1
static int nivelDe(int dex, const char *nombre) {
  const int m = idxDe(nombre);
  for (int i = BLEARN_START[dex - 1]; i < BLEARN_START[dex]; i++) if (BLEARN[i].move == m) return BLEARN[i].level;
  return -1;
}

TEST(moves, la_lista_tiene_unos_150_golpes_con_datos_validos) {
  CHECK(BMOVE_COUNT >= 140 && BMOVE_COUNT <= 160);
  for (int i = 0; i < BMOVE_COUNT; i++) {
    const BMove &m = BMOVES[i];
    CHECK(m.type < 18);
    CHECK(m.cat <= 2);
    CHECK((m.cat == 2) == (m.power == 0));
    CHECK(m.prio >= -7 && m.prio <= 5);
    CHECK(BMOVE_NAME_EN[i][0] && BMOVE_NAME_PT[i][0]);
  }
}

TEST(moves, charizard_aprende_lanzallamas_por_nivel) {
  CHECK_EQ(nivelDe(6, "Flamethrower"), 30);
  CHECK(nivelDe(25, "Thunderbolt") > 0);
  const BMove &m = BMOVES[idxDe("Flamethrower")];
  CHECK_EQ((int)m.type, 1);  // fuego en el orden del juego
  CHECK_EQ((int)m.cat, 1);
}

TEST(moves, cada_especie_tiene_golpes_ordenados_por_nivel_y_al_menos_uno_de_dano) {
  CHECK_EQ((int)BLEARN_START[0], 0);
  for (int d = 1; d <= BMOVE_SPECIES; d++) {
    CHECK(BLEARN_START[d] > BLEARN_START[d - 1]);
    bool dano = false;
    for (int i = BLEARN_START[d - 1]; i < BLEARN_START[d]; i++) {
      CHECK(BLEARN[i].move < BMOVE_COUNT);
      CHECK(BLEARN[i].level >= 1);
      if (i > BLEARN_START[d - 1]) CHECK(BLEARN[i].level >= BLEARN[i - 1].level);
      if (BMOVES[BLEARN[i].move].cat != 2) dano = true;
    }
    CHECK_MSG(dano, "especie sin golpe de dano: " + std::to_string(d));
  }
}

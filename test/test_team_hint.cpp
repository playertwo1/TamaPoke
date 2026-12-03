// Dica de ventaja del equipo (team_hint.h): 10 combinaciones de tipo con la respuesta de los juegos.
#include "framework.h"
#include "../team_hint.h"

static int hint(uint16_t cand, int16_t a, int16_t b, int16_t c) {
  const int16_t foe[3] = {a, b, c};
  return teamHintScore(cand, foe);
}

TEST(team_hint, fuego_contra_planta_es_ventaja_y_planta_contra_fuego_riesgo) {
  CHECK_EQ(hint(4, 1, 1, 1), 3);    // Charmander contra Bulbasaur x3
  CHECK_EQ(hint(1, 4, 4, 4), -3);   // Bulbasaur contra Charmander x3
}

TEST(team_hint, agua_y_electrico) {
  CHECK_EQ(hint(7, 25, 25, 25), -3);  // Squirtle contra Pikachu x3: pierde
  CHECK_EQ(hint(25, 7, 7, 7), 3);     // Pikachu contra Squirtle x3: gana
}

TEST(team_hint, tierra_anula_electrico_y_pega_a_electrico) {
  CHECK_EQ(hint(25, 74, 74, 74), -3);  // Pikachu contra Geodude x3: no le hace nada y recibe tierra
  CHECK_EQ(hint(74, 25, 25, 25), 3);   // Geodude contra Pikachu x3
}

TEST(team_hint, lucha_contra_normal_y_fantasma_sin_ventaja) {
  CHECK_EQ(hint(66, 143, 143, 143), 3);  // Machop contra Snorlax x3: ventaja, sin riesgo
  CHECK_EQ(hint(92, 143, 143, 143), 0);  // Gastly contra Snorlax x3: ni pega ni recibe (inmunidades mutuas)
}

TEST(team_hint, doble_debilidad_y_mezclas) {
  CHECK_EQ(hint(129, 74, 74, 74), 3);    // Magikarp (agua) contra Geodude x3: x4
  CHECK_EQ(hint(95, 7, 7, 7), -3);       // Onix contra Squirtle x3: agua le pega x4
  CHECK_EQ(hint(4, 1, 7, 25), 0);        // Charmander: gana a Bulbasaur, pierde con Squirtle (+1 -1), Pikachu neutro
  CHECK_EQ(hint(74, 4, 25, 7), 1);       // Geodude: gana a Charmander y Pikachu (+2), pierde con Squirtle (-1)
}

TEST(team_hint, entradas_raras_no_rompen) {
  CHECK_EQ(hint(4, 0, 0, 0), 0);
  CHECK_EQ(hint(0, 1, 1, 1), 0);
  CHECK_EQ(hint(9999, 1, 1, 1), 0);
}

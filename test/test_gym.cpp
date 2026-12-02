// Gimnasios (gym.h): dificultad y rivales cada vez mas fuertes.
#include "framework.h"
#include "../gym.h"

TEST(gym, los_lideres_son_cada_vez_mas_fuertes) {
  Athlete a = leaderAthlete(95, gymDifficulty(0, 0));  // Onix del primer gimnasio
  Athlete b = leaderAthlete(95, gymDifficulty(0, 7));
  Athlete c = leaderAthlete(95, leagueDifficulty(0, 4));
  CHECK(athleteRating(b, EV_LIFT) > athleteRating(a, EV_LIFT));
  CHECK(athleteRating(c, EV_LIFT) > athleteRating(b, EV_LIFT));
  Athlete z = leaderAthlete(95, 200);
  CHECK(z.trAtk <= 100 && z.geneAtk <= 110);  // con topes
}

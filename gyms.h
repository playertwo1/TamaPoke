#pragma once
// GENERADO por tools/gen_gyms.py desde tools/gyms_data.json - no editar.
// Gimnasios de las 9 regiones (8 cada una) y sus ligas (alto mando + campeon), con
// los nombres oficiales de cada idioma y equipos del anime.
#include <stdint.h>
#include "i18n.h"
#include "sport.h"

struct GymPerson {
  const char *en;
  uint8_t type;      // TY_* (0xFF: de varios tipos)
  int16_t team[3];   // gimnasios: el mas fuerte, el ultimo; liga (7.13): el 3o queda atras (apoyo/fragil)
};
struct GymInfo {
  GymPerson leader;
  const char *cityEn, *badgeEn;
};

static const GymInfo GYMS[9][8] = {
  {  // kanto
    { { "Brock", TY_ROCK, { 74, 185, 95 } }, "Pewter City", "Boulder Badge" },
    { { "Misty", TY_WATER, { 54, 130, 121 } }, "Cerulean City", "Cascade Badge" },
    { { "Lt. Surge", TY_ELECTRIC, { 100, 25, 26 } }, "Vermilion City", "Thunder Badge" },
    { { "Erika", TY_GRASS, { 114, 70, 44 } }, "Celadon City", "Rainbow Badge" },
    { { "Koga", TY_POISON, { 42, 49, 110 } }, "Fuchsia City", "Soul Badge" },
    { { "Sabrina", TY_PSYCHIC, { 93, 122, 64 } }, "Saffron City", "Marsh Badge" },
    { { "Blaine", TY_FIRE, { 38, 112, 126 } }, "Cinnabar Island", "Volcano Badge" },
    { { "Giovanni", TY_GROUND, { 53, 76, 112 } }, "Viridian City", "Earth Badge" },
  },
  {  // johto
    { { "Falkner", TY_FLYING, { 163, 85, 18 } }, "Violet City", "Zephyr Badge" },
    { { "Bugsy", TY_BUG, { 167, 11, 123 } }, "Azalea Town", "Hive Badge" },
    { { "Whitney", TY_NORMAL, { 35, 30, 241 } }, "Goldenrod City", "Plain Badge" },
    { { "Morty", TY_GHOST, { 92, 93, 94 } }, "Ecruteak City", "Fog Badge" },
    { { "Chuck", TY_FIGHTING, { 57, 67, 62 } }, "Cianwood City", "Storm Badge" },
    { { "Jasmine", TY_STEEL, { 181, 81, 208 } }, "Olivine City", "Mineral Badge" },
    { { "Pryce", TY_ICE, { 86, 87, 221 } }, "Mahogany Town", "Glacier Badge" },
    { { "Clair", TY_DRAGON, { 130, 148, 230 } }, "Blackthorn City", "Rising Badge" },
  },
  {  // hoenn
    { { "Roxanne", TY_ROCK, { 74, 141, 299 } }, "Rustboro City", "Stone Badge" },
    { { "Brawly", TY_FIGHTING, { 307, 67, 297 } }, "Dewford Town", "Knuckle Badge" },
    { { "Wattson", TY_ELECTRIC, { 100, 82, 310 } }, "Mauville City", "Dynamo Badge" },
    { { "Flannery", TY_FIRE, { 218, 219, 324 } }, "Lavaridge Town", "Heat Badge" },
    { { "Norman", TY_NORMAL, { 287, 288, 289 } }, "Petalburg City", "Balance Badge" },
    { { "Winona", TY_FLYING, { 277, 227, 334 } }, "Fortree City", "Feather Badge" },
    { { "Tate & Liza", TY_PSYCHIC, { 178, 337, 338 } }, "Mossdeep City", "Mind Badge" },
    { { "Wallace", TY_WATER, { 340, 364, 350 } }, "Sootopolis City", "Rain Badge" },
  },
  {  // sinnoh
    { { "Roark", TY_ROCK, { 74, 95, 409 } }, "Oreburgh City", "Coal Badge" },
    { { "Gardenia", TY_GRASS, { 420, 387, 407 } }, "Eterna City", "Forest Badge" },
    { { "Maylene", TY_FIGHTING, { 307, 67, 448 } }, "Veilstone City", "Cobble Badge" },
    { { "Crasher Wake", TY_WATER, { 130, 195, 419 } }, "Pastoria City", "Fen Badge" },
    { { "Fantina", TY_GHOST, { 94, 426, 429 } }, "Hearthome City", "Relic Badge" },
    { { "Byron", TY_STEEL, { 436, 208, 411 } }, "Canalave City", "Mine Badge" },
    { { "Candice", TY_ICE, { 215, 459, 460 } }, "Snowpoint City", "Icicle Badge" },
    { { "Volkner", TY_ELECTRIC, { 135, 466, 405 } }, "Sunyshore City", "Beacon Badge" },
  },
  {  // unova
    { { "Cilan", TY_GRASS, { 618, 558, 511 } }, "Striaton City", "Trio Badge" },
    { { "Lenora", TY_NORMAL, { 507, 115, 505 } }, "Nacrene City", "Basic Badge" },
    { { "Burgh", TY_BUG, { 557, 544, 542 } }, "Castelia City", "Insect Badge" },
    { { "Elesa", TY_ELECTRIC, { 602, 587, 523 } }, "Nimbasa City", "Bolt Badge" },
    { { "Clay", TY_GROUND, { 552, 536, 530 } }, "Driftveil City", "Quake Badge" },
    { { "Skyla", TY_FLYING, { 528, 521, 581 } }, "Mistralton City", "Jet Badge" },
    { { "Brycen", TY_ICE, { 583, 615, 614 } }, "Icirrus City", "Freeze Badge" },
    { { "Iris", TY_DRAGON, { 443, 149, 612 } }, "Opelucid City", "Legend Badge" },
  },
  {  // kalos
    { { "Viola", TY_BUG, { 283, 284, 666 } }, "Santalune City", "Bug Badge" },
    { { "Grant", TY_ROCK, { 95, 698, 696 } }, "Cyllage City", "Cliff Badge" },
    { { "Korrina", TY_FIGHTING, { 67, 620, 448 } }, "Shalour City", "Rumble Badge" },
    { { "Ramos", TY_GRASS, { 189, 70, 673 } }, "Coumarine City", "Plant Badge" },
    { { "Clemont", TY_ELECTRIC, { 82, 695, 405 } }, "Lumiose City", "Voltage Badge" },
    { { "Valerie", TY_FAIRY, { 303, 122, 700 } }, "Laverre City", "Fairy Badge" },
    { { "Olympia", TY_PSYCHIC, { 561, 199, 678 } }, "Anistar City", "Psychic Badge" },
    { { "Wulfric", TY_ICE, { 872, 713, 460 } }, "Snowbelle City", "Iceberg Badge" },
  },
  {  // alola
    { { "Ilima", TY_NORMAL, { 235, 115, 133 } }, "Verdant Cavern", "Normalium Z" },
    { { "Hala", TY_FIGHTING, { 57, 740, 297 } }, "Iki Town", "Fightinium Z" },
    { { "Lana", TY_WATER, { 746, 752, 730 } }, "Brooklet Hill", "Waterium Z" },
    { { "Kiawe", TY_FIRE, { 105, 6, 776 } }, "Wela Volcano Park", "Firium Z" },
    { { "Mallow", TY_GRASS, { 765, 754, 763 } }, "Lush Jungle", "Grassium Z" },
    { { "Sophocles", TY_ELECTRIC, { 737, 738, 777 } }, "Hokulani Observatory", "Electrium Z" },
    { { "Nanu", TY_DARK, { 302, 553, 53 } }, "Malie City", "Darkinium Z" },
    { { "Hapu", TY_GROUND, { 330, 623, 750 } }, "Vast Poni Canyon", "Groundium Z" },
  },
  {  // galar
    { { "Milo", TY_GRASS, { 831, 829, 830 } }, "Turffield", "Grass Badge" },
    { { "Nessa", TY_WATER, { 118, 846, 834 } }, "Hulbury", "Water Badge" },
    { { "Kabu", TY_FIRE, { 38, 59, 851 } }, "Motostoke", "Fire Badge" },
    { { "Bea", TY_FIGHTING, { 67, 865, 68 } }, "Stow-on-Side", "Fighting Badge" },
    { { "Opal", TY_FAIRY, { 303, 468, 869 } }, "Ballonlea", "Fairy Badge" },
    { { "Gordie", TY_ROCK, { 213, 838, 839 } }, "Circhester", "Rock Badge" },
    { { "Piers", TY_DARK, { 812, 849, 862 } }, "Spikemuth", "Dark Badge" },
    { { "Raihan", TY_DRAGON, { 330, 706, 884 } }, "Hammerlocke", "Dragon Badge" },
  },
  {  // paldea
    { { "Katy", TY_BUG, { 917, 920, 217 } }, "Cortondo", "Gym Badge (Bug)" },
    { { "Brassius", TY_GRASS, { 548, 928, 185 } }, "Artazon", "Gym Badge (Grass)" },
    { { "Iono", TY_ELECTRIC, { 940, 404, 939 } }, "Levincia", "Gym Badge (Electric)" },
    { { "Kofu", TY_WATER, { 961, 976, 740 } }, "Cascarrafa", "Gym Badge (Water)" },
    { { "Larry", TY_NORMAL, { 820, 982, 398 } }, "Medali", "Gym Badge (Normal)" },
    { { "Ryme", TY_GHOST, { 778, 972, 849 } }, "Montenevera", "Gym Badge (Ghost)" },
    { { "Tulip", TY_PSYCHIC, { 282, 956, 671 } }, "Alfornada", "Gym Badge (Psychic)" },
    { { "Grusha", TY_ICE, { 974, 975, 334 } }, "Glaseado Mountain", "Gym Badge (Ice)" },
  },
};

// alto mando (4) y campeon de cada region
static const GymPerson LEAGUE[9][5] = {
  {  // kanto
    { "Lorelei", TY_ICE, { 87, 124, 91 } },
    { "Bruno", TY_FIGHTING, { 107, 68, 95 } },
    { "Agatha", TY_GHOST, { 93, 94, 42 } },
    { "Lance", TY_DRAGON, { 130, 149, 148 } },
    { "Blue", 0xFF, { 197, 59, 9 } },
  },
  {  // johto
    { "Will", TY_PSYCHIC, { 124, 178, 80 } },
    { "Koga", TY_POISON, { 49, 169, 89 } },
    { "Bruno", TY_FIGHTING, { 237, 68, 107 } },
    { "Karen", TY_DARK, { 197, 229, 198 } },
    { "Lance", TY_DRAGON, { 621, 149, 130 } },
  },
  {  // hoenn
    { "Sidney", TY_DARK, { 262, 359, 275 } },
    { "Phoebe", TY_GHOST, { 354, 356, 302 } },
    { "Glacia", TY_ICE, { 364, 365, 362 } },
    { "Drake", TY_DRAGON, { 372, 373, 334 } },
    { "Steven", TY_STEEL, { 346, 376, 306 } },
  },
  {  // sinnoh
    { "Aaron", TY_BUG, { 267, 416, 452 } },
    { "Bertha", TY_GROUND, { 472, 76, 450 } },
    { "Flint", TY_FIRE, { 467, 392, 136 } },
    { "Lucian", TY_PSYCHIC, { 65, 203, 437 } },
    { "Cynthia", 0xFF, { 442, 445, 350 } },
  },
  {  // unova
    { "Shauntal", TY_GHOST, { 593, 609, 563 } },
    { "Grimsley", TY_DARK, { 553, 625, 510 } },
    { "Caitlin", TY_PSYCHIC, { 579, 576, 518 } },
    { "Marshal", TY_FIGHTING, { 539, 534, 538 } },
    { "Alder", 0xFF, { 589, 637, 626 } },
  },
  {  // kalos
    { "Malva", TY_FIRE, { 668, 229, 663 } },
    { "Siebold", TY_WATER, { 693, 689, 9 } },
    { "Wikstrom", TY_STEEL, { 212, 589, 681 } },
    { "Drasna", TY_DRAGON, { 691, 334, 715 } },
    { "Diantha", 0xFF, { 699, 282, 706 } },
  },
  {  // alola
    { "Molayne", TY_STEEL, { 462, 51, 707 } },
    { "Olivia", TY_ROCK, { 76, 745, 476 } },
    { "Acerola", TY_GHOST, { 778, 781, 770 } },
    { "Kahili", TY_FLYING, { 741, 733, 227 } },
    { "Professor Kukui", 0xFF, { 395, 727, 628 } },
  },
  {  // galar
    { "Marnie", TY_DARK, { 877, 861, 510 } },
    { "Hop", TY_NORMAL, { 143, 832, 845 } },
    { "Bede", TY_FAIRY, { 78, 282, 859 } },
    { "Allister", TY_GHOST, { 778, 94, 864 } },
    { "Leon", 0xFF, { 815, 6, 887 } },
  },
  {  // paldea
    { "Rika", TY_GROUND, { 340, 980, 51 } },
    { "Poppy", TY_STEEL, { 462, 879, 959 } },
    { "Larry", TY_FLYING, { 398, 973, 741 } },
    { "Hassel", TY_DRAGON, { 840, 998, 443 } },
    { "Geeta", 0xFF, { 983, 970, 969 } },
  },
};

// los nombres en los demas idiomas, como en GYMS y LEAGUE (nullptr: el ingles)
struct GymNames {
  const char *leader[9][8], *city[9][8], *badge[9][8];
  const char *league[9][5];
};

// los del idioma de la placa (nullptr: todos en ingles)
static inline const GymNames *gymNames() {
  switch (gLang) {
    default: return nullptr;
  }
}

// nombres en el idioma de la placa; el que no tiene, en ingles
static inline const char *gymLeaderName(uint8_t r, uint8_t g) {
  const GymNames *n = gymNames();
  return n && n->leader[r][g] ? n->leader[r][g] : GYMS[r][g].leader.en;
}
static inline const char *gymCityName(uint8_t r, uint8_t g) {
  const GymNames *n = gymNames();
  return n && n->city[r][g] ? n->city[r][g] : GYMS[r][g].cityEn;
}
static inline const char *gymBadgeName(uint8_t r, uint8_t g) {
  const GymNames *n = gymNames();
  return n && n->badge[r][g] ? n->badge[r][g] : GYMS[r][g].badgeEn;
}
// m: 0..3 alto mando, 4 campeon
static inline const char *leagueName(uint8_t r, uint8_t m) {
  const GymNames *n = gymNames();
  return n && n->league[r][m] ? n->league[r][m] : LEAGUE[r][m].en;
}

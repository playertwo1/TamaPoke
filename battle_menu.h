#pragma once
// Menu novo (docs/battle/MENU.md): nivel de los rivales de gimnasio y de la Copa, nivel medio del
// equipo y premio de la Copa. Logica pura: sin Pet, Arduino ni pantalla (test/test_menu.cpp).
#include "battle_gym.h"
#include "battle_rival.h"  // equipos rivales explicitos de los lideres (7.12a)
#include "cup.h"  // premio de la Copa (tambien lo usa pet.cpp, sin traer el motor)

// 7.12b: con los equipos rivales explicitos (4 golpes, pasiva, objeto, baya) el rival vale unos 2 niveles mas que el
// automatico de la 7.7; el bonus pasa de +2 a +0 para volver a la faixa (docs/battle/ROADMAP-FASE7.md, 7.12b).
constexpr uint8_t MENU_GYM_BONUS_FIRST = 0;   // gimnasio 1: media del equipo + 0 ... gimnasio 8: + 7
constexpr uint8_t CUP_FIGHTS = 5;             // alto mando (4) + campeon
// Copa (Q-D21): diferencia base de nivel para cada combate.
static const uint8_t MENU_CUP_BONUS[CUP_FIGHTS] = {6, 7, 7, 8, 9};
constexpr uint8_t MENU_GYM_TRAIN_PCT = 15;    // el lider entrena al menos: entrenamiento del equipo + nivel * 15 %

// 8.4: ajuste de nivel por region (docs/battle/EQUILIBRIO-8-4.md). Cada region tiene ajustes en niveles medios del equipo
// de Nv30/Nv60 (gimnasios) y de Nv30/Nv50/Nv70 (Copa), con interpolacion lineal entre ellos; por debajo de Nv30 vale el
// primero y por encima del ultimo sigue la pendiente del ultimo tramo. `member` suma al MENU_CUP_BONUS de cada combate.
// La 7.12b usaba -4 +1 cada 5 niveles en la Copa de todas las regiones ({-4, 0, +4}).
constexpr uint8_t MENU_REGIONS = 9;
struct MenuRegionTune {
  int8_t gym[2];            // ajuste del nivel del rival de gimnasio con el equipo en Nv30 y Nv60
  int8_t cup[3];            // ajuste del nivel del rival de la Copa con el equipo en Nv30, Nv50 y Nv70
  int8_t member[CUP_FIGHTS];  // delta por combate de la Copa (alto mando 0..3, campeon 4)
};
static const MenuRegionTune MENU_REGION_TUNE[MENU_REGIONS] = {
  {{-3, -7}, {-6, 0, 3}, {0, 0, -1, 0, 1}},    // 0 Kanto
  {{-2, -4}, {-4, 0, 4}, {0, 0, 0, 0, 0}},     // 1 Johto
  {{-4, -8}, {-4, -1, 2}, {0, 0, 0, 0, 0}},    // 2 Hoenn
  {{-3, -7}, {-4, 0, 4}, {0, 0, 0, 0, 0}},     // 3 Sinnoh
  {{-5, -12}, {-2, 0, 4}, {0, 0, 0, 0, 0}},    // 4 Unova
  {{-6, -13}, {-3, 3, 6}, {0, 1, 1, 0, -1}},   // 5 Kalos
  {{-7, -13}, {-3, -1, 0}, {0, 0, 0, 0, 0}},   // 6 Alola
  {{-9, -15}, {-4, 0, -1}, {0, -1, 0, 0, 0}},  // 7 Galar
  {{-11, -18}, {-2, -1, 1}, {0, 0, 0, 0, 0}},  // 8 Paldea
};

static inline const MenuRegionTune& menuRegionTune(uint8_t region) {
  return MENU_REGION_TUNE[region < MENU_REGIONS ? region : 0];
}

static inline int menuFloorDiv(int a, int b) {  // b > 0
  return a / b - ((a % b) < 0 ? 1 : 0);
}

// Interpolacion entre `n` anclas separadas `step` niveles a partir de Nv30 (ver MenuRegionTune).
static inline int menuAnchorAdj(const int8_t* anchors, int n, int step, int teamAvg) {
  if (teamAvg <= 30) return anchors[0];
  int seg = (teamAvg - 30) / step;
  if (seg > n - 2) seg = n - 2;
  const int t = teamAvg - 30 - seg * step;
  return anchors[seg] + menuFloorDiv(2 * (anchors[seg + 1] - anchors[seg]) * t + step, 2 * step);
}

// Nivel medio, redondeado, de los puestos con dex >= 1; 1 si no hay nadie; 1..100.
static inline uint8_t menuTeamLevel(const uint16_t levels[3], const int16_t dex[3]) {
  uint32_t sum = 0, n = 0;
  for (int i = 0; i < 3; ++i)
    if (dex[i] >= 1) {
      sum += levels[i];
      ++n;
    }
  if (!n) return 1;
  const uint32_t avg = (sum + n / 2) / n;
  return avg < 1 ? 1 : avg > 100 ? 100 : (uint8_t)avg;
}

// Entrenamiento medio (de las tres capacidades) de los puestos con dex >= 1; 0 si no hay nadie.
static inline uint8_t menuTeamTraining(const Athlete team[3]) {
  uint32_t sum = 0, n = 0;
  for (int i = 0; i < 3; ++i)
    if (team[i].dex >= 1) {
      sum += team[i].trAtk + team[i].trDef + team[i].trSpe;
      n += 3;
    }
  return n ? (uint8_t)(sum / n) : 0;
}

static inline uint8_t menuClampLevel(int level) {
  return level < 1 ? 1 : level > 100 ? 100 : (uint8_t)level;
}

// Rival de gimnasio (gym 0..7): media + MENU_GYM_BONUS_FIRST + gym + ajuste de la region (8.4). Ya no hay suelo: la
// dificultad de la region la pone el lider (genes y entrenamiento de leaderAthlete) y el ajuste de MENU_REGION_TUNE.
static inline uint8_t menuGymFoeLevel(uint8_t teamAvg, uint8_t gym, uint8_t region) {
  return menuClampLevel((int)teamAvg + MENU_GYM_BONUS_FIRST + (gym > 7 ? 7 : gym) +
                        menuAnchorAdj(menuRegionTune(region).gym, 2, 30, teamAvg));
}

// Pokemon del lider: los de siempre, y con al menos el entrenamiento del equipo + nivel * 15 %.
static inline Athlete menuGymLeader(int16_t dex, uint8_t difficulty, uint8_t teamAvgTr, uint8_t teamAvgLv) {
  Athlete a = leaderAthlete(dex, difficulty);
  int tr = (int)teamAvgTr + (int)teamAvgLv * MENU_GYM_TRAIN_PCT / 100;
  if (tr > 100) tr = 100;
  if (tr > a.trAtk) a.trAtk = a.trDef = a.trSpe = (uint8_t)tr;
  return a;
}

// Pokemon del lider con su plan (7.12a): menuGymLeader + 4 golpes, pasiva, objeto y baya de RIVAL_PLANS (puesto `slot` del
// gimnasio `gym` de la region); foeLv = el nivel al que luchara. Sin datos, el mismo que menuGymLeader (golpes automaticos).
static inline Athlete menuGymRival(uint8_t region, uint8_t gym, uint8_t slot, int16_t dex, uint8_t difficulty,
                                   uint8_t teamAvgTr, uint8_t teamAvgLv, uint8_t foeLv) {
  Athlete a = menuGymLeader(dex, difficulty, teamAvgTr, teamAvgLv);
  if (const RivalMon* plan = rivalPlan(region, false, gym, slot)) rivalApplyPlan(a, *plan, foeLv);
  return a;
}

// La Copa conserva la progresion entre rondas: media del equipo + MENU_CUP_BONUS del combate + delta del combate en la region +
// ajuste de la region (8.4, MENU_REGION_TUNE). 7.12b: -4 y +1 cada 5 niveles medios por encima de 30 en todas las regiones
// (los rivales con equipo explicito pegan mas que el automatico); 8.4 lo pasa a una tabla por region (Kalos, Alola y Galar
// quedaban fuera de la faixa 12-40 %).
static inline uint8_t menuCupFoeLevel(uint8_t teamAvg, uint8_t member, uint8_t region) {
  const MenuRegionTune& tune = menuRegionTune(region);
  const uint8_t m = member >= CUP_FIGHTS ? CUP_FIGHTS - 1 : member;
  return menuClampLevel((int)teamAvg + MENU_CUP_BONUS[m] + tune.member[m] + menuAnchorAdj(tune.cup, 3, 20, teamAvg));
}

// Pokemon de la Copa: sin entrenar y con los genes mas bajos (Q-D21: el nivel es lo que los pone por encima).
static inline Athlete menuCupRival(int16_t dex) {
  Athlete a = athleteOf(dex);
  a.geneAtk = a.geneDef = a.geneSpe = 90;
  a.trAtk = a.trDef = a.trSpe = 0;
  return a;
}

// Lo mismo, con el plan del miembro `member` (0..3 alto mando, 4 campeon) de la region (7.12a).
static inline Athlete menuCupRivalAt(uint8_t region, uint8_t member, uint8_t slot, int16_t dex, uint8_t foeLv) {
  Athlete a = menuCupRival(dex);
  if (const RivalMon* plan = rivalPlan(region, true, member, slot)) rivalApplyPlan(a, *plan, foeLv, true);
  return a;
}

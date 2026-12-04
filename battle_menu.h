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
constexpr int MENU_CUP_ADJ_BASE = 4;           // ajuste de nivel de la Copa: -4 ...  (7.12b; 7.7: -2)
constexpr int MENU_CUP_ADJ_STEP = 5;           // ... y +1 por cada 5 niveles medios por encima de 30 (7.7: cada 4)
constexpr uint8_t MENU_GYM_TRAIN_PCT = 55;    // el lider entrena al menos: entrenamiento del equipo + nivel * 55 %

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

// Rival de gimnasio (gym 0..7): media + 2 + gym. Ya no hay suelo: la dificultad de la region la pone
// el lider (genes y entrenamiento de leaderAthlete), no el nivel (MENU.md, simulaciones).
static inline uint8_t menuGymFoeLevel(uint8_t teamAvg, uint8_t gym) {
  return menuClampLevel((int)teamAvg + MENU_GYM_BONUS_FIRST + (gym > 7 ? 7 : gym));
}

// Pokemon del lider: los de siempre, y con al menos el entrenamiento del equipo + nivel * 55 %.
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

// La Copa conserva la progresion entre rondas. Desde Nv30 el ajuste sube un nivel por cada MENU_CUP_ADJ_STEP niveles
// medios del equipo, y arranca en -MENU_CUP_ADJ_BASE. 7.7: -2 y cada 4 niveles; 7.12b: -4 y cada 5 (los rivales con
// equipo explicito pegan mas que el automatico y la Copa de Kanto con entrenamiento 40 caia por debajo del 12 %).
static inline uint8_t menuCupFoeLevel(uint8_t teamAvg, uint8_t member) {
  const int above30 = teamAvg > 30 ? teamAvg - 30 : 0;
  const int adjustment = above30 / MENU_CUP_ADJ_STEP - MENU_CUP_ADJ_BASE;
  return menuClampLevel((int)teamAvg + MENU_CUP_BONUS[member >= CUP_FIGHTS ? CUP_FIGHTS - 1 : member] + adjustment);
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

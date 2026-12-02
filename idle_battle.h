#pragma once
// Lutas idle em rotas (Fase 5, docs/battle/IDLE.md): agenda a cada 2 h, recuperacao pelo RTC,
// treino e relatorio. Logica pura: sem Pet, Arduino nem tela (testada em test/test_idle.cpp).
#include "battle_gym.h"
#include "idle_trainer.h"
#include "team.h"  // recrutas (docs/battle/TEAM.md)

constexpr uint8_t IDLE_OFF = 0xFF, IDLE_VER = 1, IDLE_MAX_PER_DAY = 12, IDLE_ENERGY = 10,
                  IDLE_TRAIN_MAX_DAY = 6, IDLE_ROUTE_MAX = 23,
                  IDLE_ROUTE_START = 3,  // routeLv neutro: rival = media del equipo (TEAM.md)
                  IDLE_WINS_UP = 3,      // victorias seguidas que suben routeLv
                  IDLE_LOSSES_DOWN = 1,  // derrotas seguidas que lo bajan (ruta facil, TEAM.md)
                  IDLE_FOE_OVER_MAX = 2,  // el rival nunca pasa de la media + 2
                  IDLE_STEP_DIV = 10;     // niveles por escalon de routeLv: 1 + media / 10
constexpr uint32_t IDLE_INTERVAL_S = 7200, IDLE_OFFLINE_MIN_S = 7200, IDLE_WINDOW_S = 7 * 86400;
constexpr uint16_t IDLE_CATCHUP_MAX = 84;

struct IdleState {            // persistido inteiro (blob); zerar com {} antes de usar (padding)
  uint8_t ver;                // IDLE_VER
  uint8_t region;             // rota ativa, IDLE_OFF = desligada
  uint8_t routeLv;            // 0..IDLE_ROUTE_MAX
  int8_t streak;              // >0 vitorias seguidas, <0 derrotas seguidas
  uint32_t nextAt;            // epoch local (s) da proxima luta; 0 = sem agenda
  uint32_t day;               // dia local (epoch/86400) dos contadores
  uint8_t foughtToday, trainToday, trainRot;  // trainRot 0 Atq, 1 Def, 2 Vel
  uint8_t repFights, repWins; // relatorio ainda nao visto (saturam)
  uint8_t repTrain[3];        // +treino por stat (satura)
  uint16_t repPoints;         // satura
};
static_assert(sizeof(IdleState) == 24, "IdleState muda o blob do NVS: suba IDLE_VER");

struct IdlePet {              // o que a logica precisa do pet
  bool eligible;              // avaliado uma vez com o estado de agora
  uint8_t energy;             // 0..100; a logica desconta aqui
  Athlete team[3];            // pet + 2 (dex 0 = vaga vazia); o treino atualiza team[0].tr*
  uint16_t levels[3];
  uint8_t bonds[3];
  // recrutas (TEAM.md): tstate == nullptr = sin reclutas. farmReg es una copia de Pet::farmReg que
  // la logica va marcando; rec[] sale con quienes entran en la granja (el .ino los guarda)
  TeamState* tstate;
  bool farmOk;                // hay SD
  int16_t petDex;
  uint8_t farmReg[TEAM_REG_BYTES];
  TeamRec rec[TEAM_PEND_MAX];
  uint8_t nRec;
  uint8_t mealKind, mealPct;  // comida de la cocina (LAZER.md): la aplica idleFightRun; 0 = ninguna. La ruta automatica la deja en 0
  WxSnap wx;                  // lo que se sabe del tiempo (FASE6-EFEITOS.md 3.5): idleFightRun saca el clima de la lucha en t
  uint8_t wxFixed = 0xFF;     // != 0xFF: clima BW_* ya decidido ("Luchar ya", en vivo); manda sobre wx
};

struct IdleFight { bool fought, won; uint8_t points; int8_t trainStat; };  // -1 = sem treino

static inline void idleSat8(uint8_t& v) { if (v < 255) ++v; }

static inline void idleDefaults(IdleState& s) {
  s = {};
  s.ver = IDLE_VER;
  s.region = IDLE_OFF;
  s.routeLv = IDLE_ROUTE_START;
}

static inline bool idleValid(const IdleState& s) {
  return s.ver == IDLE_VER && (s.region == IDLE_OFF || s.region < REGION_COUNT) &&
         s.routeLv <= IDLE_ROUTE_MAX && s.trainRot < 3;
}

static inline void idleEnable(IdleState& s, uint8_t region, uint32_t now) {
  if (region >= REGION_COUNT || !now) return;
  s.region = region;
  s.streak = 0;
  s.nextAt = now + IDLE_INTERVAL_S;
}

static inline void idleDisable(IdleState& s) {
  s.region = IDLE_OFF;
  s.nextAt = 0;
}

static inline uint8_t idleDifficultyFor(uint8_t region, uint8_t routeLv) {
  if (region >= REGION_COUNT) return 0;
  const int diff = region * 8 + routeLv;
  return diff > 88 ? 88 : diff;
}

static inline uint8_t idleDifficulty(const IdleState& s) { return idleDifficultyFor(s.region, s.routeLv); }

// Cambio de dia local: los contadores del dia solo se ponen a cero cuando el dia avanza.
static inline void idleRollDay(IdleState& s, uint32_t t) {
  if (t / 86400 > s.day) {
    s.day = t / 86400;
    s.foughtToday = s.trainToday = 0;
  }
}

// Nivel medio del equipo (puestos con dex >= 1), redondeado; 1 si no hay nadie.
static inline uint8_t idleTeamLevel(const IdlePet& p) {
  uint32_t sum = 0, n = 0;
  for (int i = 0; i < 3; ++i)
    if (p.team[i].dex >= 1) {
      sum += p.levels[i];
      ++n;
    }
  if (!n) return 1;
  const uint32_t avg = (sum + n / 2) / n;
  return avg < 1 ? 1 : avg > 100 ? 100 : (uint8_t)avg;
}

// Nivel de los rivales de la ruta: media del equipo + (routeLv - IDLE_ROUTE_START), con tope de
// IDLE_FOE_OVER_MAX por encima de la media, 1..100.
static inline uint8_t idleFoeLevel(const IdlePet& p, const IdleState& s) {
  const int avg = idleTeamLevel(p);
  const int step = 1 + avg / IDLE_STEP_DIV;  // un escalon de routeLv pesa mas con niveles altos
  int off = ((int)s.routeLv - (int)IDLE_ROUTE_START) * step;
  if (off > (int)IDLE_FOE_OVER_MAX * step) off = IDLE_FOE_OVER_MAX * step;
  const int lv = avg + off;
  return lv < 1 ? 1 : lv > 100 ? 100 : (uint8_t)lv;
}

// Entrenamiento de los rivales de la ruta: la media del de los del equipo (ni crece con la
// region ni es de lider de gimnasio).
static inline uint8_t idleFoeTraining(const IdlePet& p) {
  uint32_t sum = 0, n = 0;
  for (int i = 0; i < 3; ++i)
    if (p.team[i].dex >= 1) {
      sum += p.team[i].trAtk + p.team[i].trDef + p.team[i].trSpe;
      n += 3;
    }
  return n ? (uint8_t)(sum / n) : 0;
}

// Uma luta na regiao `region` no horario t (a automatica usa s.region; a luta na hora das Rotas,
// a regiao tocada, MENU.md). `salt` entra na semente (0 = a da automatica; a luta na hora passa um
// numero aleatorio). Sem energia (ligada) nao luta. Atualiza routeLv, streak, rep*, trainRot,
// trainToday e team[0].tr*; nao mexe em foughtToday, nextAt nem day. O resultado fica em
// state/log (o replay da tela le dali).
static inline IdleFight idleFightRun(IdleState& s, IdlePet& p, uint8_t region, uint32_t t,
                                     bool offline, uint32_t salt, BattleState& state,
                                     BattleLog& log) {
  IdleFight f = {false, false, 0, -1};
  if (region >= REGION_COUNT || p.team[0].dex < 1) return f;
  if (!offline) {
    if (p.energy < IDLE_ENERGY) return f;
    p.energy -= IDLE_ENERGY;
  }
  const uint32_t seed = idleHash(t ^ (uint32_t(uint16_t(p.team[0].dex)) << 16) ^ region ^ salt);
  int16_t foes[3];
  idleTrainer(region, seed, foes);
  const uint8_t diff = idleDifficultyFor(region, s.routeLv);
  const uint8_t foeLv = idleFoeLevel(p, s);
  Athlete rivals[3];  // treinadores comuns: genes 100 e el entrenamiento medio del equipo
  const uint8_t foeTr = idleFoeTraining(p);
  for (int i = 0; i < 3; ++i) {
    rivals[i] = athleteOf(foes[i]);
    rivals[i].geneAtk = rivals[i].geneDef = rivals[i].geneSpe = 100;
    rivals[i].trAtk = rivals[i].trDef = rivals[i].trSpe = foeTr;
  }
  battleGymInit(state, p.team, p.levels, p.bonds, foes, diff, idleHash(seed + 1), foeLv, rivals, nullptr,
                p.wxFixed != 0xFF ? p.wxFixed : battleWxAt(p.wx, t), true);  // true: los rivales usan status
  battleApplyMeal(state, p.mealKind, p.mealPct);
  log.n = 0;
  log.overflow = false;
  battleRun(state, log);

  f.fought = true;
  f.won = state.winner == 0;
  idleSat8(s.repFights);
  if (f.won) {
    idleSat8(s.repWins);
    f.points = 3 + diff / 8;
    s.repPoints = s.repPoints > 65535 - f.points ? 65535 : s.repPoints + f.points;
    if (p.tstate && p.nRec < TEAM_PEND_MAX) {  // puede pedir entrar en la granja (TEAM.md)
      const int16_t dex = teamRecruitRoll(*p.tstate, t, foes, seed, p.farmOk, p.petDex, p.farmReg);
      if (dex) p.rec[p.nRec++] = {dex, foeLv, TEAM_KIND_RECRUIT};
    }
    s.streak = s.streak > 0 ? s.streak + 1 : 1;
    if (s.streak >= (int8_t)IDLE_WINS_UP) {
      if (s.routeLv < IDLE_ROUTE_MAX) ++s.routeLv;
      s.streak = 0;
    }
    if (s.trainToday < IDLE_TRAIN_MAX_DAY) {
      for (int k = 0; k < 3; ++k) {
        const int stat = (s.trainRot + k) % 3;
        uint8_t& v = stat == 0 ? p.team[0].trAtk : stat == 1 ? p.team[0].trDef : p.team[0].trSpe;
        if (v >= 100) continue;
        ++v;
        f.trainStat = stat;
        s.trainRot = (stat + 1) % 3;
        ++s.trainToday;
        idleSat8(s.repTrain[stat]);
        break;
      }
    }
  } else {
    s.streak = s.streak < 0 ? s.streak - 1 : -1;
    if (s.streak <= -(int8_t)IDLE_LOSSES_DOWN) {
      if (s.routeLv) --s.routeLv;
      s.streak = 0;
    }
  }
  return f;
}

// A luta automatica: regiao da rota, sem sal, com o estado fora da pilha do loop (~2 KB com o log).
static inline IdleFight idleFight(IdleState& s, IdlePet& p, uint32_t t, bool offline) {
  static BattleState state;
  static BattleLog log;
  return idleFightRun(s, p, s.region, t, offline, 0, state, log);
}

// Processa os horarios devidos ate now (no maximo maxSlots horarios). Devolve as lutas que
// rodaram e soma os pontos em *points. Ver "Recuperacao pelo RTC" em docs/battle/IDLE.md.
static inline uint16_t idleAdvance(IdleState& s, IdlePet& p, uint32_t now, bool offline,
                                   uint16_t maxSlots, uint32_t* points) {
  if (s.region >= REGION_COUNT || !s.nextAt || !now) return 0;
  if (s.nextAt > now + IDLE_INTERVAL_S) s.nextAt = now + IDLE_INTERVAL_S;  // o relogio voltou
  if (now > IDLE_WINDOW_S) {  // so os 7 dias mais recentes
    const uint32_t floor = now - IDLE_WINDOW_S;
    if (s.nextAt < floor)
      s.nextAt += (floor - s.nextAt + IDLE_INTERVAL_S - 1) / IDLE_INTERVAL_S * IDLE_INTERVAL_S;
  }
  uint16_t fights = 0, slots = 0;
  while (s.nextAt <= now && slots < maxSlots) {
    const uint32_t t = s.nextAt;
    s.nextAt += IDLE_INTERVAL_S;
    ++slots;
    idleRollDay(s, t);  // so quando o dia avanca
    if (!p.eligible || s.foughtToday >= IDLE_MAX_PER_DAY) continue;
    const IdleFight f = idleFight(s, p, t, offline);
    if (!f.fought) continue;
    ++s.foughtToday;
    ++fights;
    if (points) *points += f.points;
  }
  // a recuperacao bateu no limite: o que sobrou e descartado
  if (s.nextAt <= now && slots >= IDLE_CATCHUP_MAX)
    s.nextAt += ((now - s.nextAt) / IDLE_INTERVAL_S + 1) * IDLE_INTERVAL_S;
  return fights;
}

// Para o loop: atraso maior que um intervalo = o relogio saltou para frente (NTP). Descarta
// sem lutas e devolve true.
static inline bool idleSkipJump(IdleState& s, uint32_t now) {
  if (s.region >= REGION_COUNT || !s.nextAt || !now || now <= s.nextAt ||
      now - s.nextAt <= IDLE_INTERVAL_S)
    return false;
  s.nextAt += ((now - s.nextAt) / IDLE_INTERVAL_S + 1) * IDLE_INTERVAL_S;
  return true;
}

static inline bool idleReportPending(const IdleState& s) { return s.repFights > 0; }

static inline void idleReportClear(IdleState& s) {
  s.repFights = s.repWins = 0;
  s.repTrain[0] = s.repTrain[1] = s.repTrain[2] = 0;
  s.repPoints = 0;
}

#pragma once
// Lutas idle em rotas (Fase 5, docs/battle/IDLE.md; F10-C, docs/battle/fase10/F10-C-ENERGIA.md):
// agenda a cada 2 h com a placa ligada (sem lutas offline), reserva de Rotas (energy.h), treino e
// relatorio. Logica pura: sem Pet, Arduino nem tela (testada em test/test_idle.cpp e test_energy.cpp).
#include <stddef.h>
#include <string.h>
#include "battle_gym.h"
#include "idle_trainer.h"
#include "xp.h"
#include "routes_cat.h"  // 10.B: catalogo de rutas
#include "energy.h"      // 10.C: reservas de energia (Rotas e Lazer)
#include "team.h"  // recrutas (docs/battle/TEAM.md); inclui idle_trail.h (FASE6-MAPA.md)
#include "daypart.h"
#include "outbreak.h"

constexpr uint8_t IDLE_OFF = 0xFF, IDLE_VER = 2,  // v2: trilha de nos (FASE6-MAPA.md); v1 = 24 B
                  IDLE_MAX_PER_DAY = 12,
                  IDLE_TRAIN_MAX_DAY = 6, IDLE_ROUTE_MAX = 23,
                  IDLE_ROUTE_START = 3,  // routeLv neutro: rival = media del equipo (TEAM.md)
                  IDLE_WINS_UP = 6,      // vitorias seguidas que sobem routeLv (era 3 antes da trilha: FASE6-MAPA.md 8)
                  IDLE_WIN_BASE = 2,     // pontos de uma vitoria comum: IDLE_WIN_BASE + diff / IDLE_WIN_DIFF_DIV
                  IDLE_WIN_DIFF_DIV = 9, // premio como sempre (decisao do dono 2026-12-06: manter os pontos, nao encolher o premio para caber na faixa)
                  IDLE_LOSSES_DOWN = 1,  // derrotas seguidas que lo bajan (ruta facil, TEAM.md)
                  IDLE_FOE_OVER_MAX = 2,  // el rival nunca pasa de la media + 2
                  IDLE_STEP_DIV = 10,     // niveles por escalon de routeLv: 1 + media / 10
                  IDLE_ITEM_EGG_PCT = 5,     // % de huevo raro en el nodo de item
                  IDLE_LEADER_EGG_PCT = 20;  // y en el premio del lider
constexpr size_t IDLE_V1_BYTES = 22;  // bytes utiles del blob v1 (24 con el padding)
constexpr size_t IDLE_V1_SIZE = 24;
constexpr uint32_t IDLE_INTERVAL_S = 7200;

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
  // v2 (FASE6-MAPA.md): trilha de nos por regiao
  uint8_t trail[REGION_COUNT];  // nibble baixo = no atual 0..9 (0 = no 1), nibble alto = volta 0..15
  uint8_t repItems, repLeaders; // itens e lideres do relatorio (saturam)
  uint8_t itemDone[2];        // bitmask por regiao: o item do no de item desta volta ja foi pago
  uint8_t pad;                // zero
};
static_assert(sizeof(IdleState) == 36, "IdleState muda o blob do NVS: suba IDLE_VER");
static_assert(offsetof(IdleState, repPoints) + 2 == IDLE_V1_BYTES, "o prefixo v1 nao pode mudar");

struct IdlePet {              // o que a logica precisa do pet
  bool eligible;              // avaliado uma vez com o estado de agora
  uint8_t energy;             // 0..100 (cuidado do pet; 10.C: lutas de rota NAO descontam aqui)
  Athlete team[3];            // pet + 2 (dex 0 = vaga vazia); o treino atualiza team[0].tr*
  uint16_t levels[3];
  uint8_t bonds[3];
  uint8_t teamMissing;        // 10.A: ranuras del equipo elegido de las Rotas cuya ficha ya no esta (0 = todo bien o automatico)
  // XP (docs/battle/XP.md): idle.ino da o XP e a curva de cada um; cada luta da 1/3 da reserva a cada um dos 3
  // (dex != 0) e recalcula levels[]; xpGain[] e o ganho desde o ultimo idleApply (idle.ino o grava)
  uint32_t xp[3];
  uint8_t curve[3];
  uint32_t xpGain[3];
  // recrutas (TEAM.md): tstate == nullptr = sin reclutas. farmReg es una copia de Pet::farmReg que
  // la logica va marcando; rec[] sale con quienes entran en la granja (el .ino los guarda)
  TeamState* tstate;
  bool farmOk;                // hay SD
  int16_t petDex;
  uint8_t farmReg[TEAM_REG_BYTES];
  TeamRec rec[TEAM_PEND_MAX];
  uint8_t nRec;
  uint8_t mealKind, mealPct;  // comida de la cocina (LAZER.md): la aplica idleFightRun; 0 = ninguna. La ruta automatica la deja en 0
  uint8_t eggGain = 0;        // ovos comuns garantidos (lider das voltas 1 e 2 de Kanto) desde o ultimo idleApply
  uint8_t itemGain[IDLE_ITEM_KINDS];  // itens ganhos desde o ultimo idleApply (idle.ino os poe na mochila)
  WxSnap wx;                  // lo que se sabe del tiempo (FASE6-EFEITOS.md 3.5): idleFightRun saca el clima de la lucha en t
  uint8_t wxFixed = 0xFF;     // != 0xFF: clima BW_* ya decidido ("Luchar ya", en vivo); manda sobre wx
  uint8_t daypart = DP_DAY;   // F11-C: faixa do dia (DP_DAY = comportamento legado)
  uint32_t wxDay = 0;         // F11-C: dia local para clima regional quando wx da luta == BW_NONE (0 = desligado)
  uint8_t obRegion = 0xFF;    // F11-C: regiao do surto ativo (0xFF = nenhum)
  int16_t obDex = 0;          // F11-C: especie do surto ativo (0 = nenhum)
  bool obBonus = false;       // F11-C: vaga bonus disponivel nesta luta
};

// bag do pet de cada tipo de item do premio (trailItemRoll)
static const uint8_t IDLE_ITEM_ID[IDLE_ITEM_KINDS] = {ITEM_CANDY, ITEM_MEDICINE, ITEM_POTION_STR,
                                                      ITEM_POTION_SPD, ITEM_EGG_RARE};

struct IdleFight {
  bool fought, won;
  uint8_t points;
  int8_t trainStat;  // -1 = sem treino
  uint8_t node;      // NODE_* do no lutado (valido se fought)
  uint8_t items;     // itens recolhidos nesta chamada (item do no + premio do lider), 0..2
  int8_t itemKind;   // ultimo item (indice 0..IDLE_ITEM_KINDS-1), -1 = nenhum
  int8_t itemKind2;  // o item anterior se houve 2 (item do no + premio do lider), -1 = nenhum
  int16_t recruit;   // dex do recruta do no selvagem, 0 = nenhum
  uint32_t xp;       // XP que cada um dos 3 ganhou na luta (1/3 da reserva), 0 = nao lutou
  uint8_t mask;      // bit i = team[i] lutou (a trilha de Kanto comeca 1v1 e depois 2v2)
  bool egg;          // o lider das duas primeiras voltas de Kanto da um ovo comum garantido
  bool obBonus;      // F11-C: recrutou pela vaga bonus do surto
};

static inline void idleSat8(uint8_t& v) { if (v < 255) ++v; }

static inline void idleDefaults(IdleState& s) {
  s = {};
  s.ver = IDLE_VER;
  s.region = IDLE_OFF;
  s.routeLv = IDLE_ROUTE_START;
}

static inline bool idleValid(const IdleState& s) {
  if (s.ver != IDLE_VER || !(s.region == IDLE_OFF || s.region < REGION_COUNT) ||
      s.routeLv > IDLE_ROUTE_MAX || s.trainRot >= 3 || s.itemDone[1] >= 2)
    return false;
  for (int r = 0; r < REGION_COUNT; ++r)
    if ((s.trail[r] & 15) >= TRAIL_LEN) return false;
  return true;
}

// Formato antigo (v1, 24 B, ver 1): o prefixo util de 22 B e o mesmo; a trilha comeca no no 1 de
// todas as regioes. Os 2 bytes finais do v1 sao padding e NAO podem entrar em trail[].
static inline bool idleMigrateV1(IdleState& out, const uint8_t* blob24) {
  out = {};
  memcpy(&out, blob24, IDLE_V1_BYTES);
  if (out.ver != 1) return false;
  out.ver = IDLE_VER;
  return true;
}

static inline uint8_t trailNode(const IdleState& s, uint8_t region) {
  const uint8_t n = region < REGION_COUNT ? (uint8_t)(s.trail[region] & 15) : 0;
  return n < TRAIL_LEN ? n : 0;
}
static inline uint8_t trailLap(const IdleState& s, uint8_t region) {
  return region < REGION_COUNT ? (uint8_t)(s.trail[region] >> 4) : 0;
}
static inline void trailSet(IdleState& s, uint8_t region, uint8_t node, uint8_t lap) {
  if (region < REGION_COUNT) s.trail[region] = (uint8_t)((lap & 15) << 4 | (node & 15));
}
static inline bool trailItemTaken(const IdleState& s, uint8_t region) {
  return region < REGION_COUNT && (s.itemDone[region >> 3] >> (region & 7) & 1);
}
static inline void trailItemMark(IdleState& s, uint8_t region, bool on) {
  if (region >= REGION_COUNT) return;
  if (on) s.itemDone[region >> 3] |= (uint8_t)(1u << (region & 7));
  else s.itemDone[region >> 3] &= (uint8_t)~(1u << (region & 7));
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

// Um item ganho: soma em p.itemGain e anota em f (e no relatorio)
static inline void idleGiveItem(IdleState& s, IdlePet& p, IdleFight& f, uint32_t rnd, uint8_t eggPct,
                                int8_t favItem = -1) {
  uint8_t k = trailItemRoll(rnd, eggPct);
  if (favItem >= 0 && k != IDLE_ITEM_KINDS - 1 && (rnd >> 12 & 1)) k = (uint8_t)favItem;  // 10.B: la recompensa de la ruta (mitad de las veces)
  if (p.itemGain[k] < 255) ++p.itemGain[k];
  idleSat8(s.repItems);
  ++f.items;
  f.itemKind2 = f.itemKind;
  f.itemKind = (int8_t)k;
}

// Quantos lutam de cada lado na trilha (a regiao 0, Kanto, ensina: volta 1 = 1v1, volta 2 = 2v2, depois 3v3; as outras
// regioes sempre 3v3), limitado pelos que o jogador tem. Devolve pelo menos 1 se ha alguem.
static inline uint8_t idleTrailSize(uint8_t region, uint8_t lap, int have) {
  const int want = region == 0 ? (lap >= 2 ? 3 : lap + 1) : 3;
  return (uint8_t)(have < want ? have : want);
}

// Os `size` primeiros do equipo (dex >= 1): bit i = team[i] luta.
static inline uint8_t idleFightMask(const IdlePet& p, int size) {
  uint8_t m = 0;
  int n = 0;
  for (int i = 0; i < 3 && n < size; ++i)
    if (p.team[i].dex >= 1) {
      m |= (uint8_t)(1u << i);
      ++n;
    }
  return m;
}

// O XP da luta (XP.md): 1/3 da reserva (pelo nivel do rival; ganhar paga mais que perder) para cada um dos
// 3 do equipo, mesmo quem caiu; o nivel de cada um sobe na hora (a proxima luta ja o ve).
static inline void idleGiveXp(IdlePet& p, IdleFight& f, uint32_t foeLevel, uint8_t xpKind) {
  f.xp = xpShare(xpFightPool(foeLevel, f.won, xpKind));
  for (int i = 0; i < 3; ++i) {
    if (p.team[i].dex < 1 || (f.mask && !(f.mask >> i & 1))) continue;  // so quem lutou (mask 0 = todos)
    const uint32_t atLevel = xpForLevel(p.curve[i], p.levels[i]);  // nunca abaixo do nivel que ja tinha
    p.xp[i] = xpAdd(p.curve[i], p.xp[i] < atLevel ? atLevel : p.xp[i], f.xp);
    p.xpGain[i] += f.xp;
    p.levels[i] = xpLevelOf(p.curve[i], p.xp[i]);
  }
}

// Uma luta na regiao `region` no horario t (a automatica usa s.region; a luta na hora das Rotas,
// a regiao tocada, MENU.md): luta o no atual da trilha dessa regiao (FASE6-MAPA.md 3.4). Se o no
// atual e o item, ele e recolhido (uma vez por volta) e a mesma chamada luta o no seguinte; o item
// nao gasta energia nem horario. `salt` entra na semente (0 = a da automatica; a luta na hora passa
// um numero aleatorio). 10.C: debita ENERGY_ROUTE_FIGHT_COST (2) de `pool` (reserva de Rotas, nunca
// pet.energy), vitoria ou derrota, chefe incluso; sem saldo nao luta e NAO muda nada. Atualiza
// trail, routeLv, streak, rep*, trainRot, trainToday e team[0].tr*; nao mexe em foughtToday, nextAt
// nem day. O resultado fica em state/log (o replay da tela le dali).
static inline IdleFight idleFightRun(IdleState& s, IdlePet& p, EnergyPool& pool, uint8_t region,
                                     uint32_t t, uint32_t salt, BattleState& state,
                                     BattleLog& log, bool rivalMoves = true, uint8_t routeId = 0xFF,
                                     RouteProg* rp = nullptr) {
  IdleFight f = {false, false, 0, -1, NODE_TRAINER, 0, -1, -1, 0, 0, 0, false, false};
  if (region >= REGION_COUNT || p.team[0].dex < 1) return f;
  // 10.B: una ruta nueva (routeId >= ROUTE_ID_EXTRA) lleva su propio progreso (rp) y su terreno/recompensa;
  // la trilha legada (routeId == 0xFF o la region) es identica a antes
  const RouteDef* rd = routeId != 0xFF && !routeIsLegacy(routeId) ? routeById(routeId) : nullptr;
  if (routeId != 0xFF && !routeIsLegacy(routeId) && (!rd || !rp || rd->region != region)) return f;
  if (routeId != 0xFF && routeIsLegacy(routeId) && routeId != region) return f;  // la legada de otra region no es de esta
  const uint8_t rid = rd ? rd->id : region;  // la identidad de la ruta: entra en el layout y en la semente
  const uint8_t slot = rd ? (uint8_t)(rd->id - ROUTE_ID_EXTRA) : 0;
  if (rd && slot >= ROUTE_EXTRA_N) return f;
  // 10.C: validar e debitar da reserva de Rotas antes do no de item (sem saldo nada muda)
  if (!energySpend(pool, ENERGY_ROUTE_FIGHT_COST, t)) return f;
  const uint8_t oriTrail = rd ? s.trail[region] : 0;  // la ruta nueva presta su progreso a la region mientras dura la luta
  const bool oriItem = rd ? trailItemTaken(s, region) : false;
  if (rd) {
    s.trail[region] = rp->trail[slot];
    trailItemMark(s, region, (rp->itemDone[slot >> 3] >> (slot & 7)) & 1);
  }
  uint8_t node = trailNode(s, region);
  uint8_t lap = trailLap(s, region);
  uint8_t lay[TRAIL_LEN];
  trailLayout(rid, lap, lay);
  const uint32_t base = t ^ (uint32_t(uint16_t(p.team[0].dex)) << 16) ^ rid ^ salt;
  if (lay[node] == NODE_ITEM) {  // nunca e o ultimo: o lider fecha a trilha
    ++node;
    if (!trailItemTaken(s, region)) {
      trailItemMark(s, region, true);
      idleGiveItem(s, p, f, idleHash(base ^ 0x17E3), IDLE_ITEM_EGG_PCT, rd ? rd->favItem : (int8_t)-1);
    }
  }
  const uint8_t kind = lay[node];
  f.node = kind;
  const uint32_t seed = idleHash(base ^ (uint32_t(node + 1) << 24));
  int16_t foes[3];
  idleTrainer(region, kind == NODE_WILD ? seed ^ 0x57174Du : seed, foes, rd ? rd->biome : (int8_t)-1);
  if (kind == NODE_WILD) {
    dpApply(p.daypart, region, rd ? rd->biome : (int8_t)-1, idleHash(seed ^ 0xDA11u), foes);
    if (p.obDex && p.obRegion == region && (idleHash(seed ^ 0x0B0Bu) % 100u) < OB_ENC_PCT &&
        foes[0] != p.obDex && foes[1] != p.obDex && foes[2] != p.obDex) {
      foes[0] = p.obDex;
    }
  }
  int have = 0;
  for (int i = 0; i < 3; ++i) have += p.team[i].dex >= 1;
  const uint8_t size = rd ? (uint8_t)(have < 3 ? have : 3) : idleTrailSize(region, lap, have);  // las rutas nuevas: siempre 3v3
  f.mask = idleFightMask(p, size);
  for (int i = size; i < 3; ++i) foes[i] = 0;  // 1v1 / 2v2: os rivais sobrando nao entram
  const uint8_t diff = idleDifficultyFor(region, s.routeLv);
  int foeLv = idleFoeLevel(p, s);
  if (rd) foeLv = foeLv + rd->foeAdj > 100 ? 100 : foeLv + rd->foeAdj;  // 10.B: la dificultad propia de la ruta
  Athlete rivals[3];  // treinadores comuns: genes 100 e el entrenamiento medio del equipo
  const uint8_t foeTr = idleFoeTraining(p);
  for (int i = 0; i < 3; ++i) {
    rivals[i] = athleteOf(foes[i]);
    rivals[i].geneAtk = rivals[i].geneDef = rivals[i].geneSpe = 100;
    rivals[i].trAtk = rivals[i].trDef = rivals[i].trSpe = foeTr;
  }
  Athlete side[3] = {};  // quem nao luta fica como vaga vazia (dex 0)
  uint16_t sideLv[3] = {1, 1, 1};
  uint8_t sideBond[3] = {};
  for (int i = 0; i < 3; ++i)
    if (f.mask >> i & 1) {
      side[i] = p.team[i];
      sideLv[i] = p.levels[i];
      sideBond[i] = p.bonds[i];
    }
  uint8_t wx = p.wxFixed != 0xFF ? p.wxFixed : battleWxAt(p.wx, t);
  if (wx == BW_NONE && p.wxDay) wx = dpRegionWx(region, p.wxDay);
  battleGymInit(state, side, sideLv, sideBond, foes, diff, idleHash(seed + 1), (uint8_t)foeLv, rivals, nullptr,
                wx, true, rivalMoves);
  battleApplyMeal(state, p.mealKind, p.mealPct);
  log.n = 0;
  log.overflow = false;
  battleRun(state, log);

  f.fought = true;
  f.won = state.winner == 0;
  idleSat8(s.repFights);
  idleGiveXp(p, f, (uint32_t)foeLv, kind == NODE_LEADER ? XPK_LEADER : XPK_ROUTE);
  if (f.won) {
    idleSat8(s.repWins);
    f.points = kind == NODE_LEADER ? battleReward(diff, 0).points : IDLE_WIN_BASE + diff / IDLE_WIN_DIFF_DIV;
    if (kind == NODE_WILD && p.tstate && p.nRec < TEAM_PEND_MAX) {  // D9: solo el nodo selvaje recluta
      bool hitOb = false;
      if (p.obBonus && p.farmOk && p.obDex && p.obDex != p.petDex && !teamFarmHas(p.farmReg, p.obDex)) {
        for (int i = 0; i < 3; ++i)
          if (foes[i] == p.obDex) { hitOb = true; break; }
      }
      if (hitOb) {
        teamFarmMark(p.farmReg, p.obDex);
        p.rec[p.nRec++] = {p.obDex, (uint8_t)foeLv, TEAM_KIND_RECRUIT,
                           (uint8_t)(TEAM_SP_OUTBREAK | TEAM_SP_BONUS)};
        p.obBonus = false;
        f.obBonus = true;
        f.recruit = p.obDex;
        f.points = 0;
      } else if (!rd) {  // 10.B: sin reclutas dobles en las rutas nuevas
        const int16_t dex = teamRecruitWild(*p.tstate, t, foes, p.farmOk, p.petDex, p.farmReg);
        if (dex) {
          const uint8_t sp = (p.obDex && dex == p.obDex) ? TEAM_SP_OUTBREAK : 0;
          p.rec[p.nRec++] = {dex, (uint8_t)foeLv, TEAM_KIND_RECRUIT, sp};
          f.recruit = dex;
          f.points = 0;  // el recluta en vez de los puntos
        }
      }
    }
    s.repPoints = s.repPoints > 65535 - f.points ? 65535 : s.repPoints + f.points;
    if (kind == NODE_LEADER) {  // la trilla vuelve al nodo 1, con rivales +1 nivel (D7)
      node = 0;
      if (!rd && region == 0 && lap < 2) {  // (solo la legada) as duas primeiras voltas de Kanto: um ovo comum garantido
        f.egg = true;
        if (p.eggGain < 255) ++p.eggGain;
      }
      lap = (lap + 1) & 15;
      trailItemMark(s, region, false);
      if (s.routeLv < IDLE_ROUTE_MAX) ++s.routeLv;
      s.streak = 0;
      idleSat8(s.repLeaders);
      idleGiveItem(s, p, f, idleHash(base ^ 0x1EAD), IDLE_LEADER_EGG_PCT, rd ? rd->favItem : (int8_t)-1);
    } else {
      ++node;
      s.streak = s.streak > 0 ? s.streak + 1 : 1;
      if (s.streak >= (int8_t)IDLE_WINS_UP) {
        if (s.routeLv < IDLE_ROUTE_MAX) ++s.routeLv;
        s.streak = 0;
      }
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
    node = 0;  // D8: perder num no (treinador, selvagem ou lider) volta ao no 1
    s.streak = s.streak < 0 ? s.streak - 1 : -1;
    if (s.streak <= -(int8_t)IDLE_LOSSES_DOWN) {
      if (s.routeLv) --s.routeLv;
      s.streak = 0;
    }
  }
  trailSet(s, region, node, lap);
  if (rd) {  // devuelve el progreso de la ruta a su sitio y deja intacta la trilha legada de la region
    rp->trail[slot] = s.trail[region];
    if (trailItemTaken(s, region)) rp->itemDone[slot >> 3] |= (uint8_t)(1u << (slot & 7));
    else rp->itemDone[slot >> 3] &= (uint8_t)~(1u << (slot & 7));
    s.trail[region] = oriTrail;
    trailItemMark(s, region, oriItem);
  }
  return f;
}

// A luta automatica: regiao da rota, sem sal, com o estado fora da pilha do loop (~2 KB com o log).
static inline IdleFight idleFight(IdleState& s, IdlePet& p, EnergyPool& pool, uint32_t t) {
  static BattleState state;
  static BattleLog log;
  return idleFightRun(s, p, pool, s.region, t, 0, state, log);
}

// Boot / retorno apos desligamento (10.C, D3): SEM lutas offline.
// Descarta todos os horarios vencidos ate `now` e agenda apenas o proximo horario futuro na
// cadencia normal (IDLE_INTERVAL_S). Mantem a rota automatica ligada se estava ligada.
static inline bool idleDiscardOverdue(IdleState& s, uint32_t now) {
  if (s.region >= REGION_COUNT || !s.nextAt || !now) return false;
  const uint32_t prev = s.nextAt;
  if (s.nextAt > now + IDLE_INTERVAL_S) {
    s.nextAt = now + IDLE_INTERVAL_S;  // o relogio voltou
  } else if (s.nextAt <= now) {
    s.nextAt += ((now - s.nextAt) / IDLE_INTERVAL_S + 1u) * IDLE_INTERVAL_S;
  }
  return s.nextAt != prev;
}

// Com a placa ligada: processa no maximo 1 horario devido na cadencia normal (IDLE_INTERVAL_S),
// debitando ENERGY_ROUTE_FIGHT_COST da reserva `pool`. Se houver mais de um horario vencido
// (desligamento, salto ou interrupcao), descarta todos os vencidos sem lutar (sem fila nem lutas
// offline). Sem saldo no horario: pula sem fila nem cobranca. `tickPool = false` permite ao loop
// usar tempo monotonico quando o RTC nao esta validado.
static inline uint16_t idleAdvance(IdleState& s, IdlePet& p, EnergyPool& pool, uint32_t now,
                                   uint32_t* points = nullptr, bool tickPool = true) {
  if (s.region >= REGION_COUNT || !s.nextAt || !now) return 0;
  if (tickPool) energyTick(pool, now);
  if (s.nextAt > now + IDLE_INTERVAL_S) {
    s.nextAt = now + IDLE_INTERVAL_S;  // o relogio voltou
    return 0;
  }
  if (s.nextAt > now) return 0;
  if (now - s.nextAt >= IDLE_INTERVAL_S) {
    idleDiscardOverdue(s, now);  // 10.C: descarta vencidos sem lutar nem criar fila
    return 0;
  }
  const uint32_t t = s.nextAt;
  s.nextAt += IDLE_INTERVAL_S;
  idleRollDay(s, t);  // so quando o dia avanca
  if (!p.eligible || s.foughtToday >= IDLE_MAX_PER_DAY) return 0;
  const bool wasFull = pool.cur >= pool.cap;
  const IdleFight f = idleFight(s, p, pool, t);
  if (!f.fought) return 0;  // sem saldo: pula sem fila nem cobranca
  if (wasFull && pool.cur < pool.cap) pool.stamp = tickPool ? now : 0;  // nova hora comeca ao gastar
  ++s.foughtToday;
  if (points) *points += f.points;
  return 1;
}

// Para o loop: atraso >= um intervalo = o relogio saltou para frente (NTP). Descarta
// sem lutas e devolve true.
static inline bool idleSkipJump(IdleState& s, uint32_t now) {
  if (s.region >= REGION_COUNT || !s.nextAt || !now || now <= s.nextAt ||
      now - s.nextAt < IDLE_INTERVAL_S)
    return false;
  return idleDiscardOverdue(s, now);
}

static inline bool idleReportPending(const IdleState& s) { return s.repFights > 0; }

static inline void idleReportClear(IdleState& s) {
  s.repFights = s.repWins = 0;
  s.repTrain[0] = s.repTrain[1] = s.repTrain[2] = 0;
  s.repPoints = 0;
  s.repItems = s.repLeaders = 0;
}

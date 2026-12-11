#pragma once
// Time inicial de 3 e recrutas da rota (docs/battle/TEAM.md). Logica pura: sem Arduino, tela
// nem SD (testada en test/test_team.cpp). El estado va a la NVS "tpteam" desde team.ino.
#include <stdint.h>
#include <string.h>
#include "dex.h"
#include "pet.h"
#include "idle_trainer.h"
#include "idle_trail.h"
#include "outbreak.h"

constexpr uint8_t TEAM_VER = 1, TEAM_PEND_MAX = 6, TEAM_KIND_STARTER = 0, TEAM_KIND_RECRUIT = 1,
                  TEAM_CAP = 3;               // recrutas en cualquier ventana de 7 dias
constexpr uint8_t TEAM_SP_OUTBREAK = 1u << 0, TEAM_SP_BONUS = 1u << 1;
constexpr uint32_t TEAM_WINDOW_S = 7u * 86400u;
constexpr int TEAM_REG_BYTES = PET_DEX_BYTES;  // el bitmap de Pet::farmReg
constexpr uint32_t TEAM_MAX_AGE_MIN = 60u * 24u * 60u;  // el tope de ageForLevel (60 dias)

struct TeamPend { int16_t dex; uint8_t level; uint8_t kind; };  // una celebracion pendiente

struct TeamState {            // blob entero en la NVS; poner a cero con {} antes de usar (padding)
  uint8_t ver;                // TEAM_VER; blob ausente = save sin esta etapa (migracion)
  uint8_t starterDone;        // 1: el trio ya se dio o se descarto, nunca mas
  uint8_t pendN;              // celebraciones pendientes, 0..TEAM_PEND_MAX
  uint8_t pad;
  uint32_t seed;              // semilla del trio; 0 = aun sin sortear
  uint32_t recAt[3];          // hora local (s) de los 3 ultimos reclutas; 0 = vacio
  TeamPend pend[TEAM_PEND_MAX];  // cola FIFO: la primera en mostrarse es pend[0]
};
static_assert(sizeof(TeamState) == 44, "TeamState es el blob de la NVS tpteam: suba TEAM_VER");

struct TeamRec { int16_t dex; uint8_t level; uint8_t kind; uint8_t special = 0; };  // alguien que entra en la granja

static inline void teamDefaults(TeamState& t) {
  t = {};
  t.ver = TEAM_VER;
}

static inline bool teamValid(const TeamState& t) {
  return t.ver == TEAM_VER && t.pendN <= TEAM_PEND_MAX && t.starterDone <= 1;
}

static inline bool teamFarmHas(const uint8_t* reg, int16_t dex) {
  return dex >= 1 && dex <= PET_DEX_MAX && (reg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
}
static inline void teamFarmMark(uint8_t* reg, int16_t dex) {
  if (dex >= 1 && dex <= PET_DEX_MAX) reg[(dex - 1) >> 3] |= (uint8_t)(1 << ((dex - 1) & 7));
}

// ---------- cola de celebraciones ----------

static inline void teamPush(TeamState& t, int16_t dex, uint8_t level, uint8_t kind) {
  if (t.pendN >= TEAM_PEND_MAX) {  // llena: se pierde solo la animacion mas vieja
    memmove(&t.pend[0], &t.pend[1], sizeof(TeamPend) * (TEAM_PEND_MAX - 1));
    t.pendN = TEAM_PEND_MAX - 1;
  }
  t.pend[t.pendN++] = {dex, level, kind};
}

static inline void teamPop(TeamState& t) {
  if (!t.pendN) return;
  memmove(&t.pend[0], &t.pend[1], sizeof(TeamPend) * (TEAM_PEND_MAX - 1));
  t.pend[TEAM_PEND_MAX - 1] = {};
  --t.pendN;
}

// ---------- trio inicial (Q-D2, Q-D3) ----------

// candidato al trio: Kanto, comun (sale de huevo), no el pet, no esta en la granja, no tomado
static inline bool teamStarterOk(int16_t dex, int16_t petDex, const uint8_t* farmReg,
                                 const int16_t* taken, int nTaken) {
  if (!idleTrainerOk(0, dex) || DEX_TBL[dex].rarity != R_COMUN || dex == petDex) return false;
  if (teamFarmHas(farmReg, dex)) return false;
  for (int i = 0; i < nTaken; ++i)
    if (taken[i] == dex) return false;
  return true;
}

// Sortea hasta 2 especies distintas entre si y del pet: comunes de Kanto fuera de la granja,
// de un bioma con al menos 2 (como idleTrainer), o de la region entera si ninguno lo tiene.
// Determinista en (seed, petDex, farmReg). Devuelve cuantas sorteo (0..2).
static inline int teamStarters(uint32_t seed, int16_t petDex, const uint8_t* farmReg,
                               int16_t out[2]) {
  out[0] = out[1] = 0;
  const int16_t lo = REGIONS[0].first, hi = REGIONS[0].last;
  int cnt[6] = {0, 0, 0, 0, 0, 0};
  for (int16_t d = lo; d <= hi; ++d)
    if (teamStarterOk(d, petDex, farmReg, nullptr, 0) && DEX_TBL[d].biome < 6) ++cnt[DEX_TBL[d].biome];
  int valid = 0;
  for (int b = 0; b < 6; ++b)
    if (cnt[b] >= 2) ++valid;
  uint32_t r = idleHash(seed);
  int biome = -1;
  if (valid > 0) {
    int pick = (int)(r % (uint32_t)valid);
    for (int b = 0; b < 6 && biome < 0; ++b)
      if (cnt[b] >= 2 && pick-- == 0) biome = b;
  }
  int n = 0;
  for (int k = 0; k < 2; ++k) {
    r = idleHash(r);
    int total = 0;
    for (int16_t d = lo; d <= hi; ++d)
      if (teamStarterOk(d, petDex, farmReg, out, n) && (biome < 0 || DEX_TBL[d].biome == biome)) ++total;
    if (!total) break;
    int idx = (int)(r % (uint32_t)total);
    for (int16_t d = lo; d <= hi; ++d)
      if (teamStarterOk(d, petDex, farmReg, out, n) && (biome < 0 || DEX_TBL[d].biome == biome) &&
          idx-- == 0) {
        out[n++] = d;
        break;
      }
  }
  return n;
}

// el trio esta pendiente: nunca dado, pet vivo (ni huevo ni vacante), SD lista
static inline bool teamStarterDue(const TeamState& t, bool petAlive, bool sdReady) {
  return !t.starterDone && petAlive && sdReady;
}

// ---------- reclutas de la ruta (Q-D7..Q-D11) ----------

// forma basica de la linea (Pidgeot -> Pidgey); 0 si esa base no sirve (legendaria o sin rareza)
static inline int16_t teamBaseForm(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return 0;
  int16_t d = dex;
  for (int guard = 0; guard < 8; ++guard) {
    const int16_t p = prevForm(d);
    if (!p) break;
    d = p;
  }
  const uint8_t ra = DEX_TBL[d].rarity;
  return (ra == R_LEGENDARIO || ra == R_NONE) ? 0 : d;
}

// reclutas dentro de la ventana de 7 dias que acaba en t. Entradas de un futuro absurdo
// (RTC loco) no cuentan; las del futuro cercano (reloj que volvio atras) si.
static inline uint8_t teamRecentCount(const TeamState& s, uint32_t t) {
  uint8_t n = 0;
  for (int i = 0; i < 3; ++i) {
    const uint32_t a = s.recAt[i];
    if (a && a + TEAM_WINDOW_S > t && a <= t + TEAM_WINDOW_S) ++n;
  }
  return n;
}

// anota un recluta en t: ocupa primero una entrada que ya no cuenta (vacia, vencida o de un
// futuro absurdo); si las 3 cuentan, la mas antigua (no pasa: el tope lo impide)
static inline void teamStampRecruit(TeamState& s, uint32_t t) {
  int slot = -1;
  for (int i = 0; i < 3 && slot < 0; ++i) {
    const uint32_t a = s.recAt[i];
    if (!a || a + TEAM_WINDOW_S <= t || a > t + TEAM_WINDOW_S) slot = i;
  }
  if (slot < 0) {
    slot = 0;
    for (int i = 1; i < 3; ++i)
      if (s.recAt[i] < s.recAt[slot]) slot = i;
  }
  s.recAt[slot] = t ? t : 1;
}

// Tras vencer el nodo SELVAJE en la hora t contra foes[3] (FASE6-MAPA.md, D9): entra el mas fuerte
// de los tres (trailStrongestOrder), en su forma basica; si esa no sirve (ya esta en la granja, es el
// pet o no tiene forma basica valida), el siguiente. Sin sorteo de probabilidad. farmReg se actualiza
// (no se repite en una misma recuperacion); s.recAt tambien. Devuelve la especie reclutada o 0:
// sin SD, con el tope lleno o sin candidatos no recluta ni cuenta para el tope (la victoria da puntos).
static inline int16_t teamRecruitWild(TeamState& s, uint32_t t, const int16_t foes[3], bool farmOk,
                                      int16_t petDex, uint8_t* farmReg) {
  if (!farmOk || !t) return 0;
  if (teamRecentCount(s, t) >= TEAM_CAP) return 0;
  uint8_t order[3];
  trailStrongestOrder(foes, order);
  for (int k = 0; k < 3; ++k) {
    const int16_t b = teamBaseForm(foes[order[k]]);
    if (!b || b == petDex || teamFarmHas(farmReg, b)) continue;
    teamFarmMark(farmReg, b);
    teamStampRecruit(s, t);
    return b;
  }
  return 0;
}

// ---------- la ficha del recien llegado ----------

// PetRec de un Pokemon de forma basica al nivel pedido (evoCount 0), entrando en la granja
// en la hora local now. seed da genes y naturaleza. Cuidados como un recien nacido.
static inline void teamMakeRec(PetRec& r, int16_t dex, uint16_t level, uint32_t seed, uint32_t now) {
  memset(&r, 0, sizeof(r));
  r.ver = PET_REC_VER;
  r.speciesId = dex;
  r.fullness = r.joy = r.energy = 80;
  r.hygiene = 100;
  uint32_t h = idleHash(seed ^ ((uint32_t)dex << 8));
  r.geneAtk = (uint8_t)(90 + h % 21);
  h = idleHash(h);
  r.geneDef = (uint8_t)(90 + h % 21);
  h = idleHash(h);
  r.geneSpe = (uint8_t)(90 + h % 21);
  h = idleHash(h);
  r.nature = (uint8_t)(h % NAT_COUNT);
  h = idleHash(h);
  r.natReal = (uint8_t)(1 + h % NATURE_COUNT);  // naturaleza real (nature.h)
  h = idleHash(h);
  r.geneHp = (uint8_t)(90 + h % 21);
  h = idleHash(h);
  r.geneSpA = (uint8_t)(90 + h % 21);
  h = idleHash(h);
  r.geneSpD = (uint8_t)(90 + h % 21);
  if (level < 1) level = 1;
  uint32_t age = ageForLevel(dex, 0, level);
  r.ageMinutes = age == UINT32_MAX ? TEAM_MAX_AGE_MIN : age;
  r.xp = xpForLevel(xpCurveOfDex(dex), level);  // el nivel del recluta, ya por XP (docs/battle/XP.md)
  r.bornEpoch = now;
  r.farmEpoch = now;  // desde ahora crece alli (a 1/FARM_GROWTH_DIV)
  r.evoCount = 0;
}

// Genes de surto (OB_GENE_MIN..110) e chance de shiny (1/OB_SHINY_DEN) sobre ficha de teamMakeRec.
static inline void teamMakeSpecial(PetRec& r, uint32_t seed) {
  uint32_t h = idleHash(seed ^ ((uint32_t)r.speciesId << 8) ^ 0x0B50EC1Au);
  const uint8_t span = (uint8_t)(110 - OB_GENE_MIN + 1);
  r.geneAtk = (uint8_t)(OB_GENE_MIN + h % span);
  h = idleHash(h);
  r.geneDef = (uint8_t)(OB_GENE_MIN + h % span);
  h = idleHash(h);
  r.geneSpe = (uint8_t)(OB_GENE_MIN + h % span);
  h = idleHash(h);
  r.geneHp = (uint8_t)(OB_GENE_MIN + h % span);
  h = idleHash(h);
  r.geneSpA = (uint8_t)(OB_GENE_MIN + h % span);
  h = idleHash(h);
  r.geneSpD = (uint8_t)(OB_GENE_MIN + h % span);
  h = idleHash(h);
  r.shiny = (uint8_t)((h % OB_SHINY_DEN) == 0);
}

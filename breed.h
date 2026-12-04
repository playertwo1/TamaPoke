#pragma once
// Fase 7.15: criacion en la granja (docs/battle/CRIACAO-7-15.md). Se eligen 2 de la granja, se esperan 12 h de reloj del
// juego y llega 1 huevo que hereda la naturaleza real de uno de los padres y 3 de sus 6 genes. Todo lo de aqui es puro y
// determinista (sin Arduino ni NVS): la misma pareja y la misma hora de inicio dan siempre el mismo huevo.
//
// Los padres se copian al empezar (BreedParent): la criacion no depende de que sigan en la granja. Un huevo criado se
// guarda en BreedState.stock hasta que se abre (pantalla de elegir huevo, igual que los huevos de region), y al
// eclosionar Pet::hatch() aplica lo heredado; lo que no se hereda se sortea como en un huevo comun.
#include <stdint.h>
#include <string.h>
#include "dex.h"
#include "nature.h"

#define BREED_WAIT_SEC (12UL * 3600UL)  // espera de una criacion
#define BREED_STOCK_MAX 3               // huevos criados esperando a abrirse (con 3 llenos no se empieza otra)
#define BREED_LIM_N 8                   // parejas recordadas para el limite de 1 huevo por dia y pareja
#define BREED_GENES 6                   // Atq, Def, Vel, PS, AtqEsp, DefEsp (el orden de gene[])
#define BREED_INHERIT_GENES 3           // genes que se copian de los padres
#define BREED_STATE_VER 1

enum : uint8_t { GEN_ATK = 0, GEN_DEF, GEN_SPE, GEN_HP, GEN_SPA, GEN_SPD };

// resultado de empezar una criacion
enum : uint8_t { BREED_OK = 0, BREED_BAD, BREED_BUSY, BREED_FULL, BREED_LIMIT, BREED_NO_CLOCK };

struct BreedParent {  // lo que cuenta de un padre, al empezar (genes ya resueltos: 90..110)
  uint16_t dex;
  uint8_t nat;  // natureza real 1..25
  uint8_t gene[BREED_GENES];
  uint8_t pad;
};
struct BredEgg {  // un huevo criado: especie y lo heredado
  uint16_t dex;
  uint8_t nat;   // natureza real heredada (1..25)
  uint8_t mask;  // bit i: el gene[i] es heredado (3 bits); los demas se sortean al eclosionar
  uint8_t gene[BREED_GENES];  // 0 donde no se hereda
};
struct BreedPair { uint16_t lo, hi, day; };  // pareja (dex menor y mayor) y dia (today() & 0xFFFF) en que empezo
struct BreedState {
  uint8_t ver;
  uint8_t active;  // hay una criacion en marcha
  uint8_t stockN;  // huevos criados esperando
  uint8_t limPos;  // siguiente hueco del anillo de parejas
  uint32_t start;  // hora (epoch) en que empezo la activa
  BreedParent a, b;  // a: la de dex menor
  BredEgg stock[BREED_STOCK_MAX];
  BreedPair lim[BREED_LIM_N];
};
static_assert(sizeof(BreedParent) == 10 && sizeof(BredEgg) == 10 && sizeof(BreedPair) == 6, "BreedState: tamanos de la NVS");
static_assert(sizeof(BreedState) == 108, "BreedState: la clave \"brd\" de la NVS mide 108 bytes");

// ---------- forma base de una linea ----------

// la especie de la que sale `dex` por evolucion (la de menor numero si hubiera varias; 0 = nadie)
static inline uint16_t breedPrevOf(uint16_t dex) {
  uint16_t best = 0;
  for (uint16_t i = 1; i <= DEX_COUNT; i++)
    if (DEX_TBL[i].evolvesTo == dex) { best = i; break; }
  for (int i = 0; i < NUM_DEX_BRANCHES; i++)
    if (DEX_BRANCHES[i].to == dex && (best == 0 || DEX_BRANCHES[i].from < best)) best = DEX_BRANCHES[i].from;
  return best;
}

// la forma base de la linea de `dex`: se sube por la cadena hasta quien no tiene anterior. Una forma anterior sin sprite
// (R_NONE: ni huevo ni evolucion) no sirve de base: se queda la de debajo. Linea de 1, 2 o 3 etapas.
static inline uint16_t breedBaseOf(uint16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return 0;
  uint16_t cur = dex;
  for (int guard = 0; guard < 6; guard++) {
    const uint16_t p = breedPrevOf(cur);
    if (p == 0 || DEX_TBL[p].rarity == R_NONE) break;
    cur = p;
  }
  return cur;
}

// ---------- semilla y azar ----------

static inline uint32_t breedMix(uint32_t h) {  // mezcla de 32 bits (finalizador de murmur)
  h ^= h >> 16; h *= 0x85ebca6bu;
  h ^= h >> 13; h *= 0xc2b2ae35u;
  h ^= h >> 16;
  return h;
}
// la semilla de una criacion: los dos dex (en orden, menor primero) y la hora de inicio
static inline uint32_t breedSeed(uint16_t loDex, uint16_t hiDex, uint32_t start) {
  return breedMix(breedMix(((uint32_t)loDex << 16 | hiDex) ^ 0x9e3779b9u) ^ start);
}
struct BreedRng {
  uint32_t s;
  uint32_t next() { s = breedMix(s + 0x9e3779b9u); return s; }
  uint32_t below(uint32_t n) { return next() % n; }
};

// ---------- el huevo ----------

// padres (a.dex < b.dex) + hora de inicio -> el huevo. Orden de los sorteos (fijo): padre de la especie, padre de la
// naturaleza, 3 posiciones de gen (Fisher-Yates) y el padre de cada una.
static inline BredEgg breedMakeEgg(const BreedParent &a, const BreedParent &b, uint32_t start) {
  BreedRng rng{ breedSeed(a.dex, b.dex, start) };
  const BreedParent *par[2] = { &a, &b };
  BredEgg e;
  memset(&e, 0, sizeof(e));
  e.dex = breedBaseOf(par[rng.below(2)]->dex);
  e.nat = par[rng.below(2)]->nat;
  uint8_t pos[BREED_GENES] = { 0, 1, 2, 3, 4, 5 };
  for (int i = 0; i < BREED_INHERIT_GENES; i++) {
    const int j = i + (int)rng.below(BREED_GENES - i);
    const uint8_t t = pos[i]; pos[i] = pos[j]; pos[j] = t;
    const uint8_t g = pos[i];
    e.gene[g] = par[rng.below(2)]->gene[g];
    e.mask |= (uint8_t)(1u << g);
  }
  return e;
}

// ---------- la maquina de estados (sobre BreedState, sin Pet) ----------

static inline bool breedParentOk(const BreedParent &p) {
  if (p.dex < 1 || p.dex > DEX_COUNT || p.nat < 1 || p.nat > NATURE_COUNT) return false;
  for (int i = 0; i < BREED_GENES; i++)
    if (p.gene[i] < 90 || p.gene[i] > 110) return false;
  return true;
}
static inline bool breedEggOk(const BredEgg &e) {
  if (e.dex < 1 || e.dex > DEX_COUNT || e.nat < 1 || e.nat > NATURE_COUNT) return false;
  int n = 0;
  for (int i = 0; i < BREED_GENES; i++) {
    const bool inh = (e.mask >> i) & 1;
    if (inh != (e.gene[i] != 0) || (inh && (e.gene[i] < 90 || e.gene[i] > 110))) return false;
    n += inh;
  }
  return e.mask < 64 && n == BREED_INHERIT_GENES;
}
// un BreedState leido de la NVS: ¿es de fiar? (si no, se descarta entero: sin criacion)
static inline bool breedStateOk(const BreedState &s) {
  if (s.ver != BREED_STATE_VER || s.active > 1 || s.stockN > BREED_STOCK_MAX || s.limPos >= BREED_LIM_N) return false;
  if (s.active && (!breedParentOk(s.a) || !breedParentOk(s.b) || s.a.dex >= s.b.dex)) return false;
  for (int i = 0; i < s.stockN; i++)
    if (!breedEggOk(s.stock[i])) return false;
  return true;
}
static inline void breedStateInit(BreedState &s) {
  memset(&s, 0, sizeof(s));
  s.ver = BREED_STATE_VER;
}

// ¿esta pareja ya empezo una criacion en este dia?
static inline bool breedPairUsedToday(const BreedState &s, uint16_t d1, uint16_t d2, uint32_t today) {
  const uint16_t lo = d1 < d2 ? d1 : d2, hi = d1 < d2 ? d2 : d1;
  for (int i = 0; i < BREED_LIM_N; i++)
    if (s.lim[i].lo == lo && s.lim[i].hi == hi && s.lim[i].day == (uint16_t)today) return true;
  return false;
}
// ¿es uno de los dos padres de la criacion en marcha? (los padres quedan marcados)
static inline bool breedIsParent(const BreedState &s, uint16_t dex) {
  return s.active && (s.a.dex == dex || s.b.dex == dex);
}

// empieza una criacion (now: hora del juego; 0 = sin reloj). No toca nada si devuelve != BREED_OK
static inline uint8_t breedBegin(BreedState &s, const BreedParent &pa, const BreedParent &pb, uint32_t now) {
  if (!breedParentOk(pa) || !breedParentOk(pb) || pa.dex == pb.dex) return BREED_BAD;
  if (s.active) return BREED_BUSY;
  if (s.stockN >= BREED_STOCK_MAX) return BREED_FULL;
  if (now == 0) return BREED_NO_CLOCK;
  const uint32_t today = now / 86400;
  if (breedPairUsedToday(s, pa.dex, pb.dex, today)) return BREED_LIMIT;
  const bool swap = pa.dex > pb.dex;
  s.a = swap ? pb : pa;
  s.b = swap ? pa : pb;
  s.start = now;
  s.active = 1;
  int slot = -1;  // la misma pareja pisa su entrada; si no, la mas vieja del anillo
  for (int i = 0; i < BREED_LIM_N; i++)
    if (s.lim[i].lo == s.a.dex && s.lim[i].hi == s.b.dex) slot = i;
  if (slot < 0) { slot = s.limPos; s.limPos = (uint8_t)((s.limPos + 1) % BREED_LIM_N); }
  s.lim[slot] = BreedPair{ s.a.dex, s.b.dex, (uint16_t)today };
  return BREED_OK;
}

// segundos que faltan (0 = ya, o no hay criacion); nunca mas de la espera entera (si el reloj retrocedio)
static inline uint32_t breedRemaining(const BreedState &s, uint32_t now) {
  if (!s.active) return 0;
  if (now <= s.start) return BREED_WAIT_SEC;
  const uint32_t done = now - s.start;
  return done >= BREED_WAIT_SEC ? 0 : BREED_WAIT_SEC - done;
}

// pasadas las 12 h, el huevo llega al stock. true si acaba de llegar
static inline bool breedFinish(BreedState &s, uint32_t now) {
  if (!s.active || now == 0 || now < s.start || now - s.start < BREED_WAIT_SEC || s.stockN >= BREED_STOCK_MAX) return false;
  s.stock[s.stockN++] = breedMakeEgg(s.a, s.b, s.start);
  s.active = 0;
  return true;
}
// saca el huevo criado mas antiguo del stock
static inline bool breedTakeEgg(BreedState &s, BredEgg &out) {
  if (s.stockN == 0) return false;
  out = s.stock[0];
  for (int i = 1; i < s.stockN; i++) s.stock[i - 1] = s.stock[i];
  memset(&s.stock[--s.stockN], 0, sizeof(BredEgg));
  return true;
}

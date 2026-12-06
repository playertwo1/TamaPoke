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
#include "skills.h"          // 8.15: pasivas validas de la cria
#include "battle_moveset.h"  // 8.15: golpes que la especie aprende por nivel

#define BREED_WAIT_SEC (12UL * 3600UL)  // espera de una criacion
#define BREED_STOCK_MAX 3               // huevos criados esperando a abrirse (con 3 llenos no se empieza otra)
#define BREED_LIM_N 8                   // parejas recordadas para el limite de 1 huevo por dia y pareja
#define BREED_GENES 6                   // Atq, Def, Vel, PS, AtqEsp, DefEsp (el orden de gene[])
#define BREED_INHERIT_GENES 3           // genes que se copian de los padres
#define BREED_STATE_VER 3               // v1 = 7.15 (108 B); v2 = 8.15 (124 B); v3 = 10.D1 (140 B): golpes en 16 bits
// 8.15 (docs/battle/HERANCA-8-15.md)
#define BREED_MOVE_POW_MAX 80           // el golpe heredado: potencia maxima
#define BREED_PAS_PCT 50                // % de que la cria herede la pasiva de un padre (si le vale)
#define BREED_SHINY_DEN_RARE 24         // pareja rara (2 lineas R_RARO+, o un padre shiny): el huevo es shiny con 1/24 extra
#define BREED_SHINY_DEN_BOTH 12         // las dos cosas: 1/12 extra

enum : uint8_t { GEN_ATK = 0, GEN_DEF, GEN_SPE, GEN_HP, GEN_SPA, GEN_SPD };

// resultado de empezar una criacion
enum : uint8_t { BREED_OK = 0, BREED_BAD, BREED_BUSY, BREED_FULL, BREED_LIMIT, BREED_NO_CLOCK };

enum : uint8_t { BP_SHINY = 1 };  // BreedParent.flags
enum : uint8_t { BM_SHINY = 0x40, BM_GENES = 0x3F };  // BredEgg.mask: bit 6 = brillo del bonus de pareja rara; bits 0..5 = genes heredados
struct BreedParent {  // lo que cuenta de un padre, al empezar (genes ya resueltos: 90..110)
  uint16_t dex;
  uint8_t nat;  // natureza real 1..25
  uint8_t gene[BREED_GENES];
  uint8_t pas;  // 8.15: su pasiva en uso como sel (efecto + 1; 0 = ninguna)
  uint8_t flags;  // 8.15: BP_SHINY
  uint8_t pad;
  BMoveId mv[4];  // 10.D1: sus 4 golpes montados (indice de BMOVES + 1; 0 = hueco / golpe estandar)
};
struct BredEgg {  // un huevo criado: especie y lo heredado
  uint16_t dex;
  uint8_t nat;   // natureza real heredada (1..25)
  uint8_t mask;  // bits 0..5: el gene[i] es heredado (3 bits); bit 6 (BM_SHINY): sale shiny; los demas genes se sortean al eclosionar
  uint8_t gene[BREED_GENES];  // 0 donde no se hereda
  uint8_t pas;   // 8.15: pasiva heredada como sel (efecto + 1; 0 = la de la especie)
  uint8_t pad;
  BMoveId mv;    // 10.D1: golpe heredado (indice de BMOVES + 1; 0 = ninguno)
};
// formatos de la 7.15 (v1) y 8.15 (v2) (solo para leer una NVS vieja y convertirla)
struct BreedParentV1 { uint16_t dex; uint8_t nat; uint8_t gene[BREED_GENES]; uint8_t pad; };
struct BredEggV1 { uint16_t dex; uint8_t nat; uint8_t mask; uint8_t gene[BREED_GENES]; };
struct BreedParentV2 { uint16_t dex; uint8_t nat; uint8_t gene[BREED_GENES]; uint8_t pas; uint8_t mv[4]; uint8_t flags; uint8_t pad; };
struct BredEggV2 { uint16_t dex; uint8_t nat; uint8_t mask; uint8_t gene[BREED_GENES]; uint8_t pas; uint8_t mv; };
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
  uint16_t pad;  // sin relleno sin nombre al final
};
struct BreedStateV1 {  // 7.15, 108 bytes
  uint8_t ver, active, stockN, limPos;
  uint32_t start;
  BreedParentV1 a, b;
  BredEggV1 stock[BREED_STOCK_MAX];
  BreedPair lim[BREED_LIM_N];
};
struct BreedStateV2 {  // 8.15, 124 bytes
  uint8_t ver, active, stockN, limPos;
  uint32_t start;
  BreedParentV2 a, b;
  BredEggV2 stock[BREED_STOCK_MAX];
  BreedPair lim[BREED_LIM_N];
};
static_assert(sizeof(BreedParent) == 20 && sizeof(BredEgg) == 14 && sizeof(BreedPair) == 6, "BreedState: tamanos de la NVS");
static_assert(sizeof(BreedState) == 140, "BreedState: la clave \"brd\" de la NVS mide 140 bytes (124 en 8.15, 108 en 7.15)");
static_assert(sizeof(BreedParentV2) == 16 && sizeof(BredEggV2) == 12 && sizeof(BreedStateV2) == 124, "BreedState v2: 124 bytes");
static_assert(sizeof(BreedParentV1) == 10 && sizeof(BredEggV1) == 10 && sizeof(BreedStateV1) == 108, "BreedState v1: 108 bytes");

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

// ---------- 8.15: herencia de golpe, pasiva y brillo ----------

// ¿la especie aprende `move` (indice de BMOVES) por nivel, a cualquier nivel? (battleLearned recorta a 40: aqui se mira la tabla entera)
static inline bool breedSpeciesLearns(uint16_t dex, BMoveId move) {
  if (dex < 1 || dex > BMOVE_SPECIES) return false;
  for (int i = BLEARN_START[dex - 1]; i < BLEARN_START[dex]; ++i)
    if (BLEARN[i].move == move) return true;
  return false;
}
// ¿puede heredar la cria de `childDex` este golpe (indice de BMOVES + 1, como se guarda)? Esta en BMOVES; es de dano, de potencia
// <= BREED_MOVE_POW_MAX y del tipo de la especie o Normal; la especie no lo aprende por nivel; no es de recarga (8.12) ni de terreno
// (8.13). La potencia y el tipo acotan el efecto en las luchas: ver docs/battle/HERANCA-8-15.md (medido con test/sim_heranca.cpp).
static inline bool breedMoveOk(uint16_t childDex, BMoveId saved) {
  if (saved < 1 || saved > BMOVE_COUNT || childDex < 1 || childDex > BATTLE_COUNT) return false;
  const BMoveId m = (BMoveId)(saved - 1);
  const BMove &mv = BMOVES[m];
  if (mv.cat == 2 || mv.power == 0 || mv.power > BREED_MOVE_POW_MAX) return false;
  if (mv.type != 0 && mv.type != battleType1(childDex) && mv.type != battleType2(childDex)) return false;
  if (battleIsRechargeMove(m) || battleIsTerrainEffect(mv.eff)) return false;
  return !breedSpeciesLearns(childDex, m);
}
// ¿le vale a la cria de `childDex` esta pasiva (sel = efecto + 1)? Las reglas de siempre (skills.h) sin el disco, y que no sea ya la suya
static inline bool breedPassiveOk(uint16_t childDex, uint8_t pas) {
  if (pas < 1 || skillPassiveBit(pas - 1) < 0) return false;
  return skillResolvePassive(childDex, pas, false) == pas - 1 && (pas - 1) != skillPassiveDefault(childDex);
}
// ¿es de linea rara la especie? (la forma base de su linea es R_RARO o R_LEGENDARIO: las evoluciones son R_EVO)
static inline bool breedLineRare(uint16_t dex) {
  const uint16_t b = breedBaseOf(dex);
  return b >= 1 && DEX_TBL[b].rarity >= R_RARO && DEX_TBL[b].rarity < R_NONE;
}
// 0 = sin bonus; si no, el huevo es shiny con 1/den ademas del sorteo comun. Pareja rara: las 2 lineas raras o un padre shiny (den 24);
// las dos cosas, 12.
static inline uint8_t breedShinyDen(const BreedParent &a, const BreedParent &b) {
  const bool lines = breedLineRare(a.dex) && breedLineRare(b.dex);
  const bool shiny = ((a.flags | b.flags) & BP_SHINY) != 0;
  return lines && shiny ? BREED_SHINY_DEN_BOTH : (lines || shiny) ? BREED_SHINY_DEN_RARE : 0;
}

// padres (a.dex < b.dex) + hora de inicio -> el huevo. Orden de los sorteos (fijo): padre de la especie, padre de la
// naturaleza, 3 posiciones de gen (Fisher-Yates) y el padre de cada una; 8.15, a continuacion: brillo de pareja rara, golpe
// (padre y posicion) y pasiva (tirada y padre). Los de la 7.15 salen igual que antes con la misma semilla.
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
  // brillo
  const uint8_t den = breedShinyDen(a, b);
  const uint32_t rs = rng.next();
  if (den && rs % den == 0) e.mask |= BM_SHINY;
  // golpe: los elegibles del padre sorteado; si no hay, los del otro. Uno al azar (sin repetidos)
  const uint32_t pm = rng.below(2), rm = rng.next();
  for (int k = 0; k < 2 && !e.mv; k++) {
    BMoveId cand[4];
    int n = 0;
    for (int i = 0; i < 4; i++) {
      const BMoveId m = par[(pm + k) & 1]->mv[i];
      bool dup = false;
      for (int c = 0; c < n; c++) dup |= cand[c] == m;
      if (!dup && breedMoveOk(e.dex, m)) cand[n++] = m;
    }
    if (n) e.mv = cand[rm % n];
  }
  // pasiva: con BREED_PAS_PCT %, la del padre sorteado si le vale a la cria; si no, la del otro
  const uint32_t pp = rng.below(2), roll = rng.below(100);
  if (roll < BREED_PAS_PCT)
    for (int k = 0; k < 2 && !e.pas; k++)
      if (breedPassiveOk(e.dex, par[(pp + k) & 1]->pas)) e.pas = par[(pp + k) & 1]->pas;
  return e;
}

// ---------- la maquina de estados (sobre BreedState, sin Pet) ----------

static inline bool breedParentOk(const BreedParent &p) {
  if (p.dex < 1 || p.dex > DEX_COUNT || p.nat < 1 || p.nat > NATURE_COUNT) return false;
  for (int i = 0; i < BREED_GENES; i++)
    if (p.gene[i] < 90 || p.gene[i] > 110) return false;
  if (p.pas && skillPassiveBit(p.pas - 1) < 0) return false;
  for (int i = 0; i < 4; i++)
    if (p.mv[i] > BMOVE_COUNT) return false;
  return (p.flags & ~BP_SHINY) == 0;
}
static inline bool breedEggOk(const BredEgg &e) {
  if (e.dex < 1 || e.dex > DEX_COUNT || e.nat < 1 || e.nat > NATURE_COUNT) return false;
  int n = 0;
  for (int i = 0; i < BREED_GENES; i++) {
    const bool inh = (e.mask >> i) & 1;
    if (inh != (e.gene[i] != 0) || (inh && (e.gene[i] < 90 || e.gene[i] > 110))) return false;
    n += inh;
  }
  if (e.pas && skillPassiveBit(e.pas - 1) < 0) return false;  // vale para la especie lo comprueba el eclosionar
  if (e.mv > BMOVE_COUNT) return false;
  return (e.mask & ~(BM_GENES | BM_SHINY)) == 0 && n == BREED_INHERIT_GENES;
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

// ---------- 8.15 / 10.D1: leer la NVS (formato de ahora o el de la 8.15 / 7.15) ----------

// una criacion de la 7.15 (108 B) pasa al formato nuevo: los padres sin golpes, pasiva ni brillo conocidos (no heredan eso); lo demas igual
static inline void breedStateFromV1(const BreedStateV1 &o, BreedState &s) {
  memset(&s, 0, sizeof(s));
  s.ver = BREED_STATE_VER;
  s.active = o.active; s.stockN = o.stockN; s.limPos = o.limPos; s.start = o.start;
  auto par = [](const BreedParentV1 &p, BreedParent &q) { q.dex = p.dex; q.nat = p.nat; memcpy(q.gene, p.gene, sizeof(q.gene)); };
  par(o.a, s.a);
  par(o.b, s.b);
  for (int i = 0; i < BREED_STOCK_MAX; i++) {
    s.stock[i].dex = o.stock[i].dex; s.stock[i].nat = o.stock[i].nat; s.stock[i].mask = o.stock[i].mask;
    memcpy(s.stock[i].gene, o.stock[i].gene, sizeof(s.stock[i].gene));
  }
  memcpy(s.lim, o.lim, sizeof(s.lim));
}
// una criacion de la 8.15 (124 B) pasa al formato nuevo: ensancha golpes de 8 a 16 bits
static inline void breedStateFromV2(const BreedStateV2 &o, BreedState &s) {
  memset(&s, 0, sizeof(s));
  s.ver = BREED_STATE_VER;
  s.active = o.active; s.stockN = o.stockN; s.limPos = o.limPos; s.start = o.start;
  auto par = [](const BreedParentV2 &p, BreedParent &q) {
    q.dex = p.dex; q.nat = p.nat; memcpy(q.gene, p.gene, sizeof(q.gene));
    q.pas = p.pas; q.flags = p.flags;
    for (int i = 0; i < 4; ++i) q.mv[i] = p.mv[i];
  };
  par(o.a, s.a);
  par(o.b, s.b);
  for (int i = 0; i < BREED_STOCK_MAX; i++) {
    s.stock[i].dex = o.stock[i].dex; s.stock[i].nat = o.stock[i].nat; s.stock[i].mask = o.stock[i].mask;
    memcpy(s.stock[i].gene, o.stock[i].gene, sizeof(s.stock[i].gene));
    s.stock[i].pas = o.stock[i].pas; s.stock[i].mv = o.stock[i].mv;
  }
  memcpy(s.lim, o.lim, sizeof(s.lim));
}
// los n bytes de la clave "brd" -> el estado. false (y `out` sin criacion) si el largo no es de ninguna version o el contenido no es de fiar
static inline bool breedStateLoad(const void *buf, size_t n, BreedState &out) {
  breedStateInit(out);
  BreedState t;
  if (n == sizeof(BreedState)) {
    memcpy(&t, buf, sizeof(t));
  } else if (n == sizeof(BreedStateV2)) {
    BreedStateV2 o;
    memcpy(&o, buf, sizeof(o));
    if (o.ver != 2) return false;
    breedStateFromV2(o, t);
  } else if (n == sizeof(BreedStateV1)) {
    BreedStateV1 o;
    memcpy(&o, buf, sizeof(o));
    if (o.ver != 1) return false;
    breedStateFromV1(o, t);
  } else {
    return false;
  }
  if (!breedStateOk(t)) return false;
  out = t;
  return true;
}
// la clave "ebr": el huevo criado de ahora (14 B, 12 B de la 8.15, o 10 B de la 7.15). false si no es de fiar
static inline bool breedEggLoad(const void *buf, size_t n, BredEgg &out) {
  memset(&out, 0, sizeof(out));
  BredEgg t;
  memset(&t, 0, sizeof(t));
  if (n == sizeof(BredEgg)) {
    memcpy(&t, buf, sizeof(t));
  } else if (n == sizeof(BredEggV2)) {
    BredEggV2 o;
    memcpy(&o, buf, sizeof(o));
    t.dex = o.dex; t.nat = o.nat; t.mask = o.mask;
    memcpy(t.gene, o.gene, sizeof(t.gene));
    t.pas = o.pas; t.mv = o.mv;
  } else if (n == sizeof(BredEggV1)) {
    BredEggV1 o;
    memcpy(&o, buf, sizeof(o));
    t.dex = o.dex; t.nat = o.nat; t.mask = o.mask;
    memcpy(t.gene, o.gene, sizeof(t.gene));
  } else {
    return false;
  }
  if (!breedEggOk(t)) return false;
  out = t;
  return true;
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

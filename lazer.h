#pragma once
// Lazer nuevo (docs/battle/LAZER.md, D14 y D15): Dojo, Quien es ese Pokemon?, Cocina y Zona Safari.
// Logica pura (sin Arduino, pantalla ni SD): test/test_lazer.cpp. Las pantallas viven en fun.ino.
#include "idle_battle.h"  // IDLE_TRAIN_MAX_DAY, idleHash, regiones, team.h
#include "pet.h"

// ---------- una vez al dia ----------
// lastDay = Pet::lzDay[i] (today() % 65536); today = Pet::today() (0 = sin reloj: no se puede)
static inline bool lazerAvail(uint16_t lastDay, uint32_t today) {
  return today != 0 && lastDay != (uint16_t)today;
}

// ---------- Dojo: +1 en un atributo de lucha ----------
// trainToday es el de IdleState (el mismo tope de +6 al dia que las rutas; antes idleRollDay).
static inline bool dojoTrain(uint8_t& trainToday, uint8_t& tr) {
  if (trainToday >= IDLE_TRAIN_MAX_DAY || tr >= 100) return false;
  ++tr;
  ++trainToday;
  return true;
}

// ---------- Quien es ese Pokemon? ----------
constexpr uint8_t QUIZ_ROUNDS = 5;
struct QuizQ { int16_t dex; int16_t opt[4]; uint8_t right; };  // right: indice de opt con la respuesta
static inline uint8_t quizPoints(uint8_t hits) { return (uint8_t)(hits * 2 + (hits >= QUIZ_ROUNDS ? 3 : 0)); }

// 5 especies distintas de las regiones abiertas (< unlocked) que pasen has (nullptr = todas); 3 falsas
// distintas de la misma region. false si no hay donde elegir.
static inline bool quizBuild(uint32_t seed, uint8_t unlocked, bool (*has)(int16_t), QuizQ out[QUIZ_ROUNDS]) {
  if (unlocked < 1) return false;
  if (unlocked > REGION_COUNT) unlocked = REGION_COUNT;
  uint32_t r = idleHash(seed);
  for (int q = 0; q < QUIZ_ROUNDS; ++q) {
    r = idleHash(r);
    const uint8_t reg = (uint8_t)(r % unlocked);
    const int16_t lo = REGIONS[reg].first, hi = REGIONS[reg].last > BATTLE_COUNT ? BATTLE_COUNT : REGIONS[reg].last;
    int16_t taken[QUIZ_ROUNDS + 3];
    int n = 0;
    for (int k = 0; k < q; ++k) taken[n++] = out[k].dex;
    auto pick = [&](int16_t* dst) {
      int total = 0;
      for (int16_t d = lo; d <= hi; ++d) {
        bool bad = (has && !has(d)) || d < 1;
        for (int i = 0; i < n && !bad; ++i) bad = taken[i] == d;
        if (!bad) ++total;
      }
      if (!total) return false;
      r = idleHash(r);
      int k = (int)(r % (uint32_t)total);
      for (int16_t d = lo; d <= hi; ++d) {
        bool bad = (has && !has(d)) || d < 1;
        for (int i = 0; i < n && !bad; ++i) bad = taken[i] == d;
        if (!bad && k-- == 0) { *dst = d; return true; }
      }
      return false;
    };
    QuizQ& Q = out[q];
    if (!pick(&Q.dex)) return false;
    taken[n++] = Q.dex;
    int16_t wrong[3];
    for (int w = 0; w < 3; ++w) {
      if (!pick(&wrong[w])) return false;
      taken[n++] = wrong[w];
    }
    r = idleHash(r);
    Q.right = (uint8_t)(r % 4);
    for (int i = 0, w = 0; i < 4; ++i) Q.opt[i] = i == Q.right ? Q.dex : wrong[w++];
  }
  return true;
}

// ---------- Cocina: fruta + pescado -> comida para la proxima lucha ----------
enum : uint8_t { MEAL_NONE = 0, MEAL_ATK, MEAL_DEF, MEAL_SPE, MEAL_ALL, MEAL_KINDS };
struct Meal { uint8_t kind, pct; };
constexpr uint8_t KITCHEN_RECIPES = 4;  // receta r = 1..4 = MEAL_ATK..MEAL_ALL
static inline uint8_t kitchenFruit(uint8_t recipe) {
  return recipe == MEAL_ATK ? ITEM_FRUIT_STA : recipe == MEAL_DEF ? ITEM_FRUIT_RES
       : recipe == MEAL_SPE ? ITEM_FRUIT_VIT : ITEM_FRUIT_GOLD;
}
static inline uint8_t kitchenFruitQty(uint8_t recipe) { return recipe == MEAL_ALL ? 1 : 2; }
static inline uint8_t kitchenPct(uint8_t recipe) { return recipe == MEAL_ALL ? 6 : 10; }
static inline bool kitchenCan(const uint16_t bag[], uint8_t recipe) {
  if (recipe < MEAL_ATK || recipe > MEAL_ALL) return false;
  return bag[kitchenFruit(recipe)] >= kitchenFruitQty(recipe) && bag[ITEM_FISH] >= 1;
}
// gasta los ingredientes y devuelve la comida; kind 0 (y nada gastado) si faltan
static inline Meal kitchenCook(uint16_t bag[], uint8_t recipe) {
  if (!kitchenCan(bag, recipe)) return {MEAL_NONE, 0};
  bag[kitchenFruit(recipe)] -= kitchenFruitQty(recipe);
  bag[ITEM_FISH] -= 1;
  return {recipe, kitchenPct(recipe)};
}

// La comida vale solo para la proxima lucha empezada despues de cocinar. petKind/petPct = la del pet (se gasta al
// tomarla); carry = la que lleva la Copa en curso, marcada con el intento (run) que la tomo. Lo que sobra de otro
// intento (Copa retomada, otra Copa, un gimnasio) no vale; lo cocinado entre dos luchas de la Copa, si.
struct MealCarry { Meal m; uint32_t run; };
static inline Meal mealTake(MealCarry& carry, uint32_t run, uint8_t& petKind, uint8_t& petPct, bool continuing) {
  if (!continuing || carry.run != run) carry = {{MEAL_NONE, 0}, run};
  if (petKind) {
    carry.m = {petKind, petPct};
    petKind = petPct = 0;
  }
  return carry.m;
}

// ---------- Dojo: la fila de la granja se busca por especie al confirmar (los indices pueden haber cambiado) ----------
static inline bool dojoFarmHas(int n, int16_t (*dexAt)(int), int16_t dex) {
  if (dex < 1) return false;
  for (int i = 0; i < n; ++i)
    if (dexAt(i) == dex) return true;
  return false;
}

// ---------- Zona Safari ----------
constexpr uint8_t SAFARI_CAP = 2;  // capturas en cualquier ventana de 7 dias (aparte del TEAM_CAP de los reclutas)
static inline uint8_t safariChancePct(uint8_t luck) { return luck >= LUCK_WON ? 70 : luck >= LUCK_PLAYED ? 55 : 40; }
static inline bool safariRoll(uint32_t r, uint8_t luck) { return r % 100 < safariChancePct(luck); }
static inline uint8_t safariRecent(const uint32_t at[SAFARI_CAP], uint32_t t) {
  uint8_t n = 0;
  for (int i = 0; i < SAFARI_CAP; ++i)
    if (at[i] && at[i] + TEAM_WINDOW_S > t && at[i] <= t + TEAM_WINDOW_S) ++n;
  return n;
}
static inline void safariStamp(uint32_t at[SAFARI_CAP], uint32_t t) {
  int slot = -1;
  for (int i = 0; i < SAFARI_CAP && slot < 0; ++i)
    if (!at[i] || at[i] + TEAM_WINDOW_S <= t || at[i] > t + TEAM_WINDOW_S) slot = i;
  if (slot < 0) {
    slot = 0;
    for (int i = 1; i < SAFARI_CAP; ++i)
      if (at[i] < at[slot]) slot = i;
  }
  at[slot] = t ? t : 1;
}

static inline bool safariOk(uint8_t region, int16_t d, int16_t petDex, const uint8_t* farmReg) {
  return idleTrainerOk(region, d) && DEX_TBL[d].rarity == R_COMUN && teamBaseForm(d) == d && d != petDex &&
         !teamFarmHas(farmReg, d);
}

// El encuentro del dia: region abierta y bioma por hash(seed, day); especie comun, forma basica, que no este en
// la granja ni sea el pet (uno por especie). Misma (seed, day, farmReg, petDex) -> la misma. 0 si no hay ninguna.
static inline int16_t safariSpecies(uint32_t seed, uint32_t day, uint8_t unlocked, const uint8_t farmReg[],
                                    int16_t petDex, uint8_t& region) {
  region = 0;
  if (unlocked < 1 || !day) return 0;
  if (unlocked > REGION_COUNT) unlocked = REGION_COUNT;
  uint32_t r = idleHash(seed ^ idleHash(day * 2654435761u));
  const uint8_t start = (uint8_t)(r % unlocked);
  for (int k = 0; k < unlocked; ++k) {  // si esa region no tiene ninguna libre, la siguiente
    const uint8_t reg = (uint8_t)((start + k) % unlocked);
    const int16_t lo = REGIONS[reg].first, hi = REGIONS[reg].last;
    int cnt[6] = {0, 0, 0, 0, 0, 0};
    for (int16_t d = lo; d <= hi; ++d)
      if (d >= 1 && d <= BATTLE_COUNT && safariOk(reg, d, petDex, farmReg) && DEX_TBL[d].biome < 6) ++cnt[DEX_TBL[d].biome];
    int valid = 0;
    for (int b = 0; b < 6; ++b) valid += cnt[b] > 0;
    if (!valid) continue;
    r = idleHash(r);
    int pick = (int)(r % (uint32_t)valid), biome = -1;
    for (int b = 0; b < 6 && biome < 0; ++b)
      if (cnt[b] > 0 && pick-- == 0) biome = b;
    r = idleHash(r);
    int idx = (int)(r % (uint32_t)cnt[biome]);
    for (int16_t d = lo; d <= hi; ++d)
      if (d >= 1 && d <= BATTLE_COUNT && DEX_TBL[d].biome == biome && safariOk(reg, d, petDex, farmReg) && idx-- == 0) {
        region = reg;
        return d;
      }
  }
  return 0;
}

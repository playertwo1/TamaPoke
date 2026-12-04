// Fase 7.15: criacion en la granja (breed.h + Pet::breedStart / hatchBredEgg + claves "brd" y "ebr" de la NVS).
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "../i18n.h"
#include "../breed.h"
#include <set>
#include <string.h>
#include <string>

namespace {

const uint32_t DAY = 86400;
const uint32_t T0 = 1000u * DAY + 3600;  // las 01:00 de un dia: las 12 h acaban el mismo dia

void advance(Pet &p, uint32_t minutes) {
  for (uint32_t i = 0; i < minutes; i++) {
    mockAdvanceMillis(PET_TICK_MS);
    p.update(millis());
  }
}

void makeBreedPet(Pet &p) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(4);
  p.eggTap();
  p.eggTap();
  p.eggTap();
  p.setClock(T0);
}

// sin companero: el hueco desde el que se abren huevos
void makeVacant(Pet &p) {
  makeBreedPet(p);
  p.startCollect();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
}

// una ficha de la granja con genes y natureza dados
PetRec rec(int16_t dex, uint8_t nat, uint8_t gAtk, uint8_t gDef, uint8_t gSpe, uint8_t gHp = 0, uint8_t gSpA = 0, uint8_t gSpD = 0) {
  PetRec r;
  memset(&r, 0, sizeof(r));
  r.ver = PET_REC_VER;
  r.speciesId = dex;
  r.natReal = nat;
  r.geneAtk = gAtk; r.geneDef = gDef; r.geneSpe = gSpe;
  r.geneHp = gHp; r.geneSpA = gSpA; r.geneSpD = gSpD;
  return r;
}

// padres con genes distintos en cada posicion, para saber de cual vino cada gen: A 91..96, B 101..106
BreedParent parentA() {
  BreedParent p;
  memset(&p, 0, sizeof(p));
  p.dex = 25; p.nat = 3;
  for (int i = 0; i < BREED_GENES; i++) p.gene[i] = (uint8_t)(91 + i);
  return p;
}
BreedParent parentB() {
  BreedParent p;
  memset(&p, 0, sizeof(p));
  p.dex = 74; p.nat = 18;
  for (int i = 0; i < BREED_GENES; i++) p.gene[i] = (uint8_t)(101 + i);
  return p;
}

// hay una cadena de evolucion de `from` hasta `to` (evolvesTo y ramas)
bool reaches(uint16_t from, uint16_t to, int depth = 0) {
  if (from == to) return true;
  if (depth > 6 || from < 1 || from > DEX_COUNT) return false;
  if (DEX_TBL[from].evolvesTo && reaches(DEX_TBL[from].evolvesTo, to, depth + 1)) return true;
  for (int i = 0; i < NUM_DEX_BRANCHES; i++)
    if (DEX_BRANCHES[i].from == from && reaches(DEX_BRANCHES[i].to, to, depth + 1)) return true;
  return false;
}

// los ids de las cadenas de la criacion, en EN y PT
const StrId BREED_STRS[] = { S_BREED_BTN, S_BREED_TITLE, S_BREED_PICK, S_BREED_PICKED_FMT, S_BREED_START, S_BREED_LEFT_FMT,
                             S_BREED_STARTED, S_BREED_EGG_SAY, S_BREED_LIMIT, S_BREED_FULL, S_BREED_NO_CLOCK, S_BREED_NEED_TWO,
                             S_BREED_HINT, S_ITEM_EGG_BRED, S_BREED_NEED_FARM, S_BREED_STOCK_FMT };

}  // namespace

// ---------------------------------------------------------------- forma base

TEST(breed, la_forma_base_de_lineas_de_1_2_y_3_etapas) {
  CHECK_EQ((int)breedBaseOf(128), 128);  // Tauros: sin evolucion (1 etapa)
  CHECK_EQ((int)breedBaseOf(131), 131);  // Lapras
  CHECK_EQ((int)breedBaseOf(4), 4);      // Charmander: ya es la base
  CHECK_EQ((int)breedBaseOf(5), 4);      // 2 etapas desde la 2.a
  CHECK_EQ((int)breedBaseOf(6), 4);      // 3 etapas: Charizard -> Charmander
  CHECK_EQ((int)breedBaseOf(3), 1);      // Venusaur -> Bulbasaur
  CHECK_EQ((int)breedBaseOf(2), 1);
  CHECK_EQ((int)breedBaseOf(26), 172);   // Raichu -> Pichu (con bebe)
  CHECK_EQ((int)breedBaseOf(25), 172);
  CHECK_EQ((int)breedBaseOf(45), 43);    // rama: Vileplume -> Oddish
  CHECK_EQ((int)breedBaseOf(182), 43);   // la otra rama: Bellossom -> Oddish
  CHECK_EQ((int)breedBaseOf(0), 0);
  CHECK_EQ((int)breedBaseOf(DEX_COUNT + 1), 0);
}

TEST(breed, la_base_de_cada_especie_es_de_su_linea_y_no_tiene_anterior) {
  int con1 = 0, con2 = 0, con3 = 0;
  for (uint16_t d = 1; d <= DEX_COUNT; d++) {
    const uint16_t b = breedBaseOf(d);
    CHECK_MSG(b >= 1 && b <= DEX_COUNT, "dex " + std::to_string(d));
    CHECK_MSG(reaches(b, d), "la base " + std::to_string(b) + " no lleva a " + std::to_string(d));
    const uint16_t prev = breedPrevOf(b);
    CHECK_MSG(prev == 0 || DEX_TBL[prev].rarity == R_NONE, "la base " + std::to_string(b) + " aun tiene anterior");
    CHECK_MSG(b == d || DEX_TBL[b].rarity != R_NONE, "base sin sprite para " + std::to_string(d));
    const int steps = b == d ? 0 : (DEX_TBL[b].evolvesTo == d ? 1 : 2);
    (steps == 0 ? con1 : steps == 1 ? con2 : con3)++;
  }
  CHECK(con1 > 0 && con2 > 0 && con3 > 0);  // hay lineas de las tres alturas
}

// ---------------------------------------------------------------- el huevo

TEST(breed, la_natureza_es_siempre_la_de_uno_de_los_padres) {
  const BreedParent a = parentA(), b = parentB();
  int deA = 0, deB = 0;
  for (uint32_t s = 0; s < 400; s++) {
    const BredEgg e = breedMakeEgg(a, b, T0 + s * 3600);
    CHECK(e.nat == a.nat || e.nat == b.nat);
    (e.nat == a.nat ? deA : deB)++;
  }
  CHECK(deA > 100 && deB > 100);  // y las dos salen
}

TEST(breed, la_especie_es_la_base_de_uno_de_los_padres) {
  const BreedParent a = parentA(), b = parentB();  // Pikachu (base Pichu) y Geodude (base Geodude)
  int pichu = 0, geodude = 0;
  for (uint32_t s = 0; s < 400; s++) {
    const BredEgg e = breedMakeEgg(a, b, T0 + s * 977);
    CHECK(e.dex == 172 || e.dex == 74);
    (e.dex == 172 ? pichu : geodude)++;
  }
  CHECK(pichu > 100 && geodude > 100);
}

TEST(breed, hereda_exactamente_3_genes_de_los_padres_y_3_quedan_por_sortear) {
  const BreedParent a = parentA(), b = parentB();
  std::set<int> posiciones;
  int deA = 0, deB = 0;
  for (uint32_t s = 0; s < 400; s++) {
    const BredEgg e = breedMakeEgg(a, b, T0 + s * 1801);
    int n = 0;
    for (int i = 0; i < BREED_GENES; i++) {
      if ((e.mask >> i) & 1) {
        n++;
        posiciones.insert(i);
        CHECK(e.gene[i] == a.gene[i] || e.gene[i] == b.gene[i]);  // copiado del padre A o del B, en su posicion
        (e.gene[i] == a.gene[i] ? deA : deB)++;
      } else {
        CHECK_EQ((int)e.gene[i], 0);  // lo no heredado queda para el sorteo de la eclosion
      }
    }
    CHECK_EQ(n, 3);
    CHECK(breedEggOk(e));
  }
  CHECK_EQ((int)posiciones.size(), 6);  // cualquiera de las 6 posiciones puede heredarse
  CHECK(deA > 300 && deB > 300);
}

TEST(breed, la_misma_semilla_da_el_mismo_huevo_y_el_orden_de_los_padres_no_cuenta) {
  const BreedParent a = parentA(), b = parentB();
  const BredEgg e1 = breedMakeEgg(a, b, T0), e2 = breedMakeEgg(a, b, T0);
  CHECK(memcmp(&e1, &e2, sizeof(e1)) == 0);
  CHECK_EQ((int)breedSeed(25, 74, T0), (int)breedSeed(25, 74, T0));
  // por la maquina de estados: dar los padres al reves empieza la misma criacion
  BreedState s1, s2;
  breedStateInit(s1);
  breedStateInit(s2);
  CHECK_EQ((int)breedBegin(s1, a, b, T0), (int)BREED_OK);
  CHECK_EQ((int)breedBegin(s2, b, a, T0), (int)BREED_OK);
  CHECK_EQ((int)s1.a.dex, 25);
  CHECK_EQ((int)s2.a.dex, 25);
  CHECK(breedFinish(s1, T0 + BREED_WAIT_SEC));
  CHECK(breedFinish(s2, T0 + BREED_WAIT_SEC));
  CHECK(memcmp(&s1.stock[0], &s2.stock[0], sizeof(BredEgg)) == 0);
  // otra hora de inicio puede dar otro huevo
  std::set<std::string> distintos;
  for (uint32_t s = 0; s < 50; s++) {
    const BredEgg e = breedMakeEgg(a, b, T0 + s * 3600);
    distintos.insert(std::string((const char *)&e, sizeof(e)));
  }
  CHECK(distintos.size() > 10);
}

TEST(breed, los_genes_de_una_ficha_vieja_se_resuelven_como_el_motor) {
  // v8: geneHp/SpA/SpD = 0 es "el del par de antes" (Def, Atq, Def); la natureza 0 sale de sus genes
  const BreedParent p = breedParentOf(rec(25, 0, 95, 105, 98));
  CHECK_EQ((int)p.gene[GEN_ATK], 95);
  CHECK_EQ((int)p.gene[GEN_DEF], 105);
  CHECK_EQ((int)p.gene[GEN_SPE], 98);
  CHECK_EQ((int)p.gene[GEN_HP], 105);
  CHECK_EQ((int)p.gene[GEN_SPA], 95);
  CHECK_EQ((int)p.gene[GEN_SPD], 105);
  CHECK(p.nat >= 1 && p.nat <= NATURE_COUNT);
  CHECK(breedParentOk(p));
  const BreedParent q = breedParentOf(rec(74, 7, 91, 92, 93, 94, 95, 96));
  CHECK_EQ((int)q.nat, 7);
  CHECK_EQ((int)q.gene[GEN_HP], 94);
  CHECK_EQ((int)q.gene[GEN_SPD], 96);
  CHECK_EQ((int)breedParentOf(rec(25, 3, 0, 0, 0)).gene[GEN_ATK], 100);  // gen 0 (sin dato): 100
}

// ---------------------------------------------------------------- espera de 12 h y reglas

TEST(breed, antes_de_las_12_h_no_hay_nada_y_despues_llega_1_huevo) {
  Pet p;
  makeBreedPet(p);
  CHECK_EQ((int)p.breedStart(rec(25, 3, 95, 96, 97), rec(74, 18, 101, 102, 103)), (int)BREED_OK);
  CHECK(p.breedActive());
  CHECK_EQ((int)p.breedRemainingSec(), 12 * 3600);
  CHECK_EQ((int)p.breedEggCount(), 0);
  p.setClock(T0 + 12 * 3600 - 60);
  advance(p, 1);
  CHECK(p.breedActive());
  CHECK_EQ((int)p.breedEggCount(), 0);
  CHECK(!p.takeBreedEvent());
  CHECK_EQ((int)p.breedRemainingSec(), 60);
  p.setClock(T0 + 12 * 3600);
  advance(p, 1);
  CHECK(!p.breedActive());
  CHECK_EQ((int)p.breedEggCount(), 1);
  CHECK(p.takeBreedEvent());   // el aviso, una vez
  CHECK(!p.takeBreedEvent());
  advance(p, 5);
  CHECK_EQ((int)p.breedEggCount(), 1);  // y no se duplica
}

TEST(breed, un_juego_apagado_recibe_el_huevo_al_encender) {
  Pet p;
  makeBreedPet(p);
  CHECK_EQ((int)p.breedStart(rec(25, 3, 95, 96, 97), rec(74, 18, 101, 102, 103)), (int)BREED_OK);
  p.rename("OFF");
  Pet q;
  q.begin();
  CHECK(q.breedActive());
  q.syncClock(T0 + 30 * 3600);  // 30 h apagado
  CHECK(!q.breedActive());
  CHECK_EQ((int)q.breedEggCount(), 1);
  CHECK(q.takeBreedEvent());
}

TEST(breed, solo_una_criacion_activa_a_la_vez) {
  Pet p;
  makeBreedPet(p);
  CHECK_EQ((int)p.breedStart(rec(25, 3, 95, 96, 97), rec(74, 18, 101, 102, 103)), (int)BREED_OK);
  CHECK_EQ((int)p.breedStart(rec(133, 5, 95, 96, 97), rec(95, 6, 101, 102, 103)), (int)BREED_BUSY);
  CHECK_EQ((int)p.breedState().a.dex, 25);  // la activa no se toco
  CHECK_EQ((int)p.breedState().b.dex, 74);
  CHECK_EQ((int)p.breedStart(rec(25, 3, 95, 96, 97), rec(25, 3, 95, 96, 97)), (int)BREED_BAD);  // la misma especie dos veces: mal, ocupada o no
}

TEST(breed, limite_de_1_huevo_por_dia_y_por_pareja) {
  Pet p;
  makeBreedPet(p);
  const PetRec pika = rec(25, 3, 95, 96, 97), geo = rec(74, 18, 101, 102, 103), eevee = rec(133, 5, 99, 99, 99);
  CHECK_EQ((int)p.breedStart(pika, geo), (int)BREED_OK);
  p.setClock(T0 + 12 * 3600);  // 13:00 del mismo dia: terminada
  advance(p, 1);
  CHECK_EQ((int)p.breedEggCount(), 1);
  CHECK_EQ((int)p.breedStart(pika, geo), (int)BREED_LIMIT);  // la misma pareja, el mismo dia
  CHECK_EQ((int)p.breedStart(geo, pika), (int)BREED_LIMIT);  // en el otro orden tambien
  CHECK(p.breedPairUsed(25, 74));
  CHECK(!p.breedActive());
  CHECK_EQ((int)p.breedStart(pika, eevee), (int)BREED_OK);  // otra pareja si (aunque comparta uno)
  p.setClock(T0 + 24 * 3600 + 3600);  // el dia siguiente: la pareja vuelve a poder
  advance(p, 1);
  CHECK_EQ((int)p.breedEggCount(), 2);
  CHECK(!p.breedPairUsed(25, 74));
  CHECK_EQ((int)p.breedStart(pika, geo), (int)BREED_OK);
  CHECK_EQ((int)p.breedStart(pika, geo), (int)BREED_BUSY);
}

TEST(breed, otras_negativas_sin_reloj_misma_especie_y_huevos_sin_abrir) {
  Pet p;
  makeBreedPet(p);
  const PetRec pika = rec(25, 3, 95, 96, 97), geo = rec(74, 18, 101, 102, 103);
  CHECK_EQ((int)p.breedStart(pika, pika), (int)BREED_BAD);        // 2 distintos
  CHECK_EQ((int)p.breedStart(pika, rec(0, 3, 95, 96, 97)), (int)BREED_BAD);
  CHECK(!p.breedActive());
  mockNvsReset();
  Pet sinReloj;
  sinReloj.begin();  // lastSeenEpoch = 0
  CHECK_EQ((int)sinReloj.breedStart(pika, geo), (int)BREED_NO_CLOCK);
  CHECK(!sinReloj.breedActive());
  // 3 huevos sin abrir: no se empieza otra
  Pet r;
  makeBreedPet(r);
  const int16_t pares[3][2] = { { 25, 74 }, { 133, 95 }, { 1, 4 } };
  for (int i = 0; i < 3; i++) {
    CHECK_EQ((int)r.breedStart(rec(pares[i][0], 3, 95, 96, 97), rec(pares[i][1], 4, 101, 102, 103)), (int)BREED_OK);
    r.setClock(r.lastSeenEpoch + 13 * 3600);
    advance(r, 1);
  }
  CHECK_EQ((int)r.breedEggCount(), BREED_STOCK_MAX);
  CHECK_EQ((int)r.breedStart(rec(7, 3, 95, 96, 97), rec(10, 4, 101, 102, 103)), (int)BREED_FULL);
}

TEST(breed, los_padres_quedan_marcados_mientras_dura) {
  Pet p;
  makeBreedPet(p);
  CHECK(!p.breedIsParentOf(25));
  CHECK_EQ((int)p.breedStart(rec(25, 3, 95, 96, 97), rec(74, 18, 101, 102, 103)), (int)BREED_OK);
  CHECK(p.breedIsParentOf(25));
  CHECK(p.breedIsParentOf(74));
  CHECK(!p.breedIsParentOf(133));
  CHECK(!p.breedIsParentOf(0));
  p.setClock(T0 + 12 * 3600);
  advance(p, 1);
  CHECK(!p.breedIsParentOf(25));  // acabada: libres
  CHECK(!p.breedIsParentOf(74));
}

// ---------------------------------------------------------------- guardado

TEST(breed, la_criacion_el_stock_y_el_limite_se_guardan_y_se_recuperan) {
  Pet p;
  makeBreedPet(p);
  CHECK_EQ((int)p.breedStart(rec(25, 3, 95, 96, 97), rec(74, 18, 101, 102, 103)), (int)BREED_OK);
  Pet b;
  b.begin();  // mismo "NVS": un reinicio a mitad de la criacion
  CHECK(b.breedActive());
  CHECK_EQ((int)b.breedState().a.dex, 25);
  CHECK_EQ((int)b.breedState().b.dex, 74);
  CHECK_EQ((int)b.breedState().start, (int)T0);
  CHECK_EQ((int)b.breedState().a.nat, 3);
  CHECK_EQ((int)b.breedState().b.gene[GEN_ATK], 101);
  b.setClock(T0 + 4 * 3600);
  CHECK_EQ((int)b.breedRemainingSec(), 8 * 3600);
  CHECK(b.breedIsParentOf(74));
  b.setClock(T0 + 12 * 3600);
  advance(b, 1);
  CHECK_EQ((int)b.breedEggCount(), 1);
  const BredEgg e = b.breedState().stock[0];
  b.rename("S2");
  Pet c;
  c.begin();  // con el huevo ya en el stock
  CHECK(!c.breedActive());
  CHECK_EQ((int)c.breedEggCount(), 1);
  CHECK(memcmp(&c.breedState().stock[0], &e, sizeof(e)) == 0);
  c.setClock(T0 + 13 * 3600);
  CHECK(c.breedPairUsed(25, 74));  // y el limite del dia sigue ahi
  CHECK_EQ((int)c.breedStart(rec(25, 3, 95, 96, 97), rec(74, 18, 101, 102, 103)), (int)BREED_LIMIT);
}

TEST(breed, las_claves_viven_en_el_espacio_que_copia_el_backup) {
  Pet p;
  makeBreedPet(p);
  CHECK_EQ((int)p.breedStart(rec(25, 3, 95, 96, 97), rec(74, 18, 101, 102, 103)), (int)BREED_OK);
  // backup.cpp copia entero el espacio "tamapoke" (NS[0]): "brd" (108 B) y "ebr" (10 B) van ahi, sin lista de claves aparte
  Preferences pr;
  pr.begin("tamapoke", true);
  CHECK(pr.isKey("brd"));
  CHECK_EQ((int)pr.getBytesLength("brd"), 108);
  CHECK(pr.isKey("ebr"));
  CHECK_EQ((int)pr.getBytesLength("ebr"), 10);
  CHECK_EQ((int)pr.getBytesLength("brd"), (int)sizeof(BreedState));
  pr.end();
  // restaurar = leer esas claves de una copia: un Pet nuevo sobre la misma NVS ve la criacion
  Pet q;
  q.begin();
  CHECK(q.breedActive());
}

TEST(breed, un_save_sin_la_clave_no_tiene_criacion_y_no_pierde_nada) {
  Pet a;
  makeBreedPet(a);
  a.points = 1234;
  a.bag[ITEM_EGG_RARE] = 2;
  a.rename("OLD");
  Preferences pr;
  pr.begin("tamapoke", false);
  CHECK(pr.remove("brd"));  // como un save de antes de la 7.15
  CHECK(pr.remove("ebr"));
  pr.end();
  Pet b;
  b.begin();
  CHECK(!b.breedActive());
  CHECK_EQ((int)b.breedEggCount(), 0);
  CHECK(!b.eggIsBred());
  CHECK_EQ((int)b.points, 1234);  // lo demas, intacto
  CHECK_EQ((int)b.bag[ITEM_EGG_RARE], 2);
  CHECK(!b.isEgg());
  b.setClock(T0);  // el sketch pone la hora del RTC al arrancar
  CHECK_EQ((int)b.breedStart(rec(25, 3, 95, 96, 97), rec(74, 18, 101, 102, 103)), (int)BREED_OK);  // y se puede empezar
  b.rename("NEW");
  Preferences pr2;
  pr2.begin("tamapoke", true);
  CHECK_EQ((int)pr2.getBytesLength("brd"), 108);  // y la clave ya existe
  pr2.end();
}

TEST(breed, una_clave_rota_se_descarta_y_no_deja_basura) {
  Pet a;
  makeBreedPet(a);
  a.rename("BAD");
  Preferences pr;
  pr.begin("tamapoke", false);
  uint8_t basura[7] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
  pr.putBytes("brd", basura, sizeof(basura));  // largo malo
  pr.end();
  Pet b;
  b.begin();
  CHECK(!b.breedActive());
  CHECK_EQ((int)b.breedEggCount(), 0);
  // largo bueno pero contenido imposible (padres fuera de rango, version rara)
  BreedState s;
  memset(&s, 0xFF, sizeof(s));
  pr.begin("tamapoke", false);
  pr.putBytes("brd", &s, sizeof(s));
  pr.end();
  Pet c;
  c.begin();
  CHECK(!c.breedActive());
  CHECK_EQ((int)c.breedEggCount(), 0);
  CHECK(!breedStateOk(s));
  BreedState ok;
  breedStateInit(ok);
  CHECK(breedStateOk(ok));
}

// ---------------------------------------------------------------- eclosion

TEST(breed, el_huevo_criado_va_a_los_huevos_y_al_eclosionar_aplica_natureza_y_genes) {
  Pet p;
  makeVacant(p);
  CHECK(p.vacant);
  CHECK(!p.hatchBredEgg());  // sin huevo criado no se abre nada
  const PetRec pika = rec(25, 3, 95, 96, 97, 98, 99, 100), geo = rec(74, 18, 101, 102, 103, 104, 105, 106);
  CHECK_EQ((int)p.breedStart(pika, geo), (int)BREED_OK);
  p.setClock(T0 + 12 * 3600);
  advance(p, 1);
  CHECK_EQ((int)p.breedEggCount(), 1);
  const BredEgg e = p.breedState().stock[0];
  CHECK(p.vacant);  // seguia sin companero: el huevo espera
  CHECK(p.hatchBredEgg());
  CHECK(!p.vacant);
  CHECK(p.isEgg());
  CHECK(p.eggIsBred());
  CHECK_EQ((int)p.breedEggCount(), 0);  // salio del stock
  p.eggTap();
  p.eggTap();
  p.eggTap();
  CHECK(!p.isEgg());
  CHECK_EQ((int)p.speciesId, (int)e.dex);
  CHECK_EQ((int)p.natReal, (int)e.nat);
  const uint8_t *g[BREED_GENES] = { &p.geneAtk, &p.geneDef, &p.geneSpe, &p.geneHp, &p.geneSpA, &p.geneSpD };
  int heredados = 0;
  for (int i = 0; i < BREED_GENES; i++) {
    if ((e.mask >> i) & 1) {
      CHECK_EQ((int)*g[i], (int)e.gene[i]);
      heredados++;
    }
    CHECK(*g[i] >= 90 && *g[i] <= 110);  // los sorteados, como en un huevo comun
  }
  CHECK_EQ(heredados, 3);
  CHECK(!p.eggIsBred());  // consumido
  // y se guarda asi
  Pet q;
  q.begin();
  CHECK_EQ((int)q.speciesId, (int)e.dex);
  CHECK_EQ((int)q.natReal, (int)e.nat);
  CHECK_EQ((int)q.geneHp, (int)*g[GEN_HP]);
}

TEST(breed, lo_heredado_sobrevive_a_un_reinicio_con_el_huevo_sin_abrir) {
  Pet p;
  makeVacant(p);
  CHECK_EQ((int)p.breedStart(rec(25, 3, 95, 96, 97, 98, 99, 100), rec(74, 18, 101, 102, 103, 104, 105, 106)), (int)BREED_OK);
  p.setClock(T0 + 12 * 3600);
  advance(p, 1);
  const BredEgg e = p.breedState().stock[0];
  CHECK(p.hatchBredEgg());
  Pet q;
  q.begin();  // se apaga con el huevo en marcha
  CHECK(q.isEgg());
  CHECK(q.eggIsBred());
  q.eggTap();
  q.eggTap();
  q.eggTap();
  CHECK_EQ((int)q.speciesId, (int)e.dex);
  CHECK_EQ((int)q.natReal, (int)e.nat);
  for (int i = 0; i < BREED_GENES; i++) {
    const uint8_t *g[BREED_GENES] = { &q.geneAtk, &q.geneDef, &q.geneSpe, &q.geneHp, &q.geneSpA, &q.geneSpD };
    if ((e.mask >> i) & 1) CHECK_EQ((int)*g[i], (int)e.gene[i]);
  }
}

TEST(breed, un_huevo_comun_no_cambia_ni_hereda) {
  Pet p;
  makeVacant(p);
  p.bag[ITEM_EGG_COMMON] = 1;
  CHECK(p.hatchEgg(EGG_COMMON));
  CHECK(p.isEgg());
  CHECK(!p.eggIsBred());
  p.eggTap();
  p.eggTap();
  p.eggTap();
  CHECK(!p.isEgg());
  CHECK(!p.eggIsBred());
  CHECK(p.natReal >= 1 && p.natReal <= NATURE_COUNT);
  CHECK(p.geneAtk >= 90 && p.geneAtk <= 110 && p.geneSpD >= 90 && p.geneSpD <= 110);
  // y un huevo comun abierto con un criado esperando tampoco hereda nada
  Pet q;
  makeVacant(q);
  CHECK_EQ((int)q.breedStart(rec(25, 3, 95, 96, 97), rec(74, 18, 101, 102, 103)), (int)BREED_OK);
  q.setClock(T0 + 12 * 3600);
  advance(q, 1);
  q.bag[ITEM_EGG_COMMON] = 1;
  CHECK(q.hatchEgg(EGG_COMMON));
  CHECK(!q.eggIsBred());
  CHECK_EQ((int)q.breedEggCount(), 1);  // el criado sigue esperando
}

TEST(breed, el_huevo_criado_no_cambia_de_especie_aunque_este_en_la_granja) {
  Pet p;
  makeVacant(p);
  CHECK_EQ((int)p.breedStart(rec(25, 3, 95, 96, 97), rec(74, 18, 101, 102, 103)), (int)BREED_OK);
  p.setClock(T0 + 12 * 3600);
  advance(p, 1);
  const BredEgg e = p.breedState().stock[0];
  CHECK(p.hatchBredEgg());
  p.farmReg[(e.dex - 1) >> 3] |= (uint8_t)(1 << ((e.dex - 1) & 7));  // la base ya esta en la granja
  for (int d = 1; d <= 20; d++) p.registerSpecies((int16_t)d, false);  // para que farmLoaded no lo trate como partida nueva
  uint8_t shiny[PET_DEX_BYTES] = {};
  p.farmLoaded(shiny);
  p.eggTap();
  p.eggTap();
  p.eggTap();
  CHECK_EQ((int)p.speciesId, (int)e.dex);
}

// ---------------------------------------------------------------- textos

TEST(breed, las_cadenas_existen_en_ingles_y_portugues_sin_acentos) {
  for (StrId id : BREED_STRS) {
    gLang = LANG_EN;
    const std::string en = T(id);
    gLang = LANG_PT;
    const std::string pt = T(id);
    CHECK_MSG(!en.empty() && !pt.empty(), "cadena " + std::to_string((int)id));
    for (unsigned char c : pt) CHECK_MSG(c < 0x80, "acento en PT: " + pt);
    for (unsigned char c : en) CHECK_MSG(c < 0x80, "no ASCII en EN: " + en);
  }
  gLang = LANG_EN;
  CHECK_STREQ(T(S_BREED_BTN), "BREED");
  gLang = LANG_PT;
  CHECK_STREQ(T(S_BREED_BTN), "CRIAR");
  CHECK_STREQ(T(S_ITEM_EGG_BRED), "OVO CRIADO");
  gLang = LANG_DEFAULT;
}

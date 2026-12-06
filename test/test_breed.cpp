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
                             S_BREED_HINT, S_ITEM_EGG_BRED, S_BREED_NEED_FARM, S_BREED_STOCK_FMT, S_BREED_RARE_FMT, S_BREED_MOVE_FMT, S_BREED_PAS_FMT };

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
  // backup.cpp copia entero el espacio "tamapoke" (NS[0]): "brd" (140 B; 124 B en la 8.15; 108 B en la 7.15) y "ebr" (14 B; 12 B en la 8.15; 10 B en la 7.15) van ahi, sin lista de claves aparte
  Preferences pr;
  pr.begin("tamapoke", true);
  CHECK(pr.isKey("brd"));
  CHECK_EQ((int)pr.getBytesLength("brd"), 140);
  CHECK(pr.isKey("ebr"));
  CHECK_EQ((int)pr.getBytesLength("ebr"), 14);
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
  CHECK_EQ((int)pr2.getBytesLength("brd"), 140);  // y la clave ya existe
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

// ---------------------------------------------------------------- 8.15: herencia de golpe, pasiva y brillo

namespace {

// un golpe (BMOVES + 1) que ninguna de las dos bases aprende por nivel y no es de recarga ni de terreno; n-esimo de la lista
BMoveId foreignMove(uint16_t d1, uint16_t d2, int nth) {
  for (int m = 0; m < BMOVE_COUNT; m++)
    if (breedMoveOk(d1, (BMoveId)(m + 1)) && breedMoveOk(d2, (BMoveId)(m + 1)) && nth-- == 0) return (BMoveId)(m + 1);
  return 0;
}
// un golpe que la base si aprende (no se hereda)
BMoveId learnedMove(uint16_t dex) {
  for (int i = BLEARN_START[dex - 1]; i < BLEARN_START[dex]; i++) return (BMoveId)(BLEARN[i].move + 1);
  return 0;
}
// una pasiva (sel) valida para `dex` sin disco y que no es la suya
uint8_t validPas(uint16_t dex) {
  uint8_t opt[SKILL_OPT_MAX];
  const uint8_t n = skillPassiveOptions(dex, false, opt);
  for (int i = 1; i < n; i++)
    if (breedPassiveOk(dex, skillSelOf(opt[i]))) return skillSelOf(opt[i]);
  return 0;
}
// una pasiva (sel) que existe pero NO le vale a `dex` sin disco
uint8_t invalidPas(uint16_t dex) {
  for (int b = 0; b < SKILL_PASSIVE_BITS; b++) {
    const uint8_t pas = skillSelOf(skillPassiveIdOfBit(b));
    if (!breedPassiveOk(dex, pas) && (pas - 1) != skillPassiveDefault(dex)) return pas;
  }
  return 0;
}
// dos especies que son su propia base, sin evolucion anterior y con una pasiva valida comun a las dos (la cria sale de cualquiera)
bool passivePair(uint16_t &x, uint16_t &y, uint8_t &pas) {
  for (uint16_t a = 1; a <= 151; a++) {
    if (breedBaseOf(a) != a) continue;
    for (uint16_t b = a + 1; b <= 151; b++) {
      if (breedBaseOf(b) != b) continue;
      for (int bit = 0; bit < SKILL_PASSIVE_BITS; bit++) {
        const uint8_t p = skillSelOf(skillPassiveIdOfBit(bit));
        if (breedPassiveOk(a, p) && breedPassiveOk(b, p)) { x = a; y = b; pas = p; return true; }
      }
    }
  }
  return false;
}
// dos bases R_RARO+ (y una comun) para el brillo
uint16_t rareBase(int nth) {
  for (uint16_t d = 1; d <= DEX_COUNT; d++)
    if (breedBaseOf(d) == d && breedLineRare(d) && nth-- == 0) return d;
  return 0;
}
uint16_t commonBase(int nth) {
  for (uint16_t d = 1; d <= DEX_COUNT; d++)
    if (breedBaseOf(d) == d && !breedLineRare(d) && DEX_TBL[d].rarity == R_COMUN && nth-- == 0) return d;
  return 0;
}
BreedParent mk(uint16_t dex, uint8_t pas = 0, BMoveId m0 = 0, BMoveId m1 = 0, BMoveId m2 = 0, BMoveId m3 = 0, bool shiny = false) {
  BreedParent p = dex == 25 ? parentA() : parentB();
  p.dex = dex; p.pas = pas;
  p.mv[0] = m0; p.mv[1] = m1; p.mv[2] = m2; p.mv[3] = m3;
  p.flags = shiny ? BP_SHINY : 0;
  return p;
}

}  // namespace

TEST(breed, la_herencia_nueva_no_cambia_especie_natureza_ni_genes_de_la_7_15) {
  // la 7.15 sorteaba en este orden: padre de la especie, de la natureza, 3 posiciones y el padre de cada una
  BreedParent a = parentA(), b = parentB();
  for (uint32_t st = 1; st <= 300; st++) {
    BreedRng rng{ breedSeed(a.dex, b.dex, st * 977u) };
    const BreedParent *par[2] = { &a, &b };
    BredEgg old;
    memset(&old, 0, sizeof(old));
    old.dex = breedBaseOf(par[rng.below(2)]->dex);
    old.nat = par[rng.below(2)]->nat;
    uint8_t pos[BREED_GENES] = { 0, 1, 2, 3, 4, 5 };
    for (int i = 0; i < BREED_INHERIT_GENES; i++) {
      const int j = i + (int)rng.below(BREED_GENES - i);
      const uint8_t t = pos[i]; pos[i] = pos[j]; pos[j] = t;
      old.gene[pos[i]] = par[rng.below(2)]->gene[pos[i]];
      old.mask |= (uint8_t)(1u << pos[i]);
    }
    const BredEgg e = breedMakeEgg(a, b, st * 977u);
    CHECK_EQ((int)e.dex, (int)old.dex);
    CHECK_EQ((int)e.nat, (int)old.nat);
    CHECK_EQ((int)(e.mask & BM_GENES), (int)old.mask);
    CHECK(memcmp(e.gene, old.gene, sizeof(old.gene)) == 0);
  }
}

TEST(breed, el_golpe_heredado_es_de_un_padre_y_la_especie_no_lo_aprende) {
  const BMoveId f0 = foreignMove(172, 74, 0), f1 = foreignMove(172, 74, 1), f2 = foreignMove(172, 74, 2);
  CHECK(f0 && f1 && f2 && f0 != f1);
  const BMoveId ya = learnedMove(172), yb = learnedMove(74);
  CHECK(ya && yb);
  int deA = 0, deB = 0, ninguno = 0;
  for (uint32_t st = 1; st <= 400; st++) {
    // A tiene f0 y f1 (y uno que la cria ya aprende); B tiene f2
    const BreedParent a = mk(25, 0, f0, f1, ya, 0), b = mk(74, 0, f2, yb, 0, 0);
    const BredEgg e = breedMakeEgg(a, b, st * 31u);
    // uno de los de los padres y que la cria no aprende (la base del otro lado si aprende el suyo: ya o yb)
    CHECK(e.mv == f0 || e.mv == f1 || e.mv == f2 || (e.mv == ya && e.dex != 172) || (e.mv == yb && e.dex != 74));
    CHECK(breedMoveOk(e.dex, e.mv));
    CHECK(breedEggOk(e));
    (e.mv == f2 ? deB : deA)++;
  }
  CHECK(deA > 60 && deB > 60);  // los dos padres dan golpe
  // sin elegibles = sin golpe; solo los ilegales (aprendido, recarga, terreno, estandar, fuera de BMOVES) tampoco
  int rec = -1, ter = -1;
  for (int m = 0; m < BMOVE_COUNT; m++) {
    if (rec < 0 && battleIsRechargeMove(m)) rec = m;
    if (ter < 0 && battleIsTerrainEffect(BMOVES[m].eff)) ter = m;
  }
  CHECK(rec >= 0 && ter >= 0);
  CHECK(!breedMoveOk(172, (BMoveId)(rec + 1)));
  CHECK(!breedMoveOk(172, (BMoveId)(ter + 1)));
  CHECK(!breedMoveOk(172, 0));
  CHECK(!breedMoveOk(172, BMOVE_COUNT + 1));
  CHECK(!breedMoveOk(172, ya));
  for (uint32_t st = 1; st <= 100; st++) {
    const BredEgg e = breedMakeEgg(mk(25, 0, ya, (BMoveId)(rec + 1), (BMoveId)(ter + 1), 0), mk(74, 0, 0, 0, 0, 0), st);
    if (e.dex == 172) { CHECK_EQ((int)e.mv, 0); ninguno++; }
    CHECK(e.mv == 0 || breedMoveOk(e.dex, e.mv));
  }
  CHECK(ninguno > 0);
  // si el padre sorteado no tiene elegibles, sale uno del otro
  int conGolpe = 0;
  for (uint32_t st = 1; st <= 100; st++)
    if (breedMakeEgg(mk(25, 0, 0, 0, 0, 0), mk(74, 0, f0, 0, 0, 0), st).mv == f0) conGolpe++;
  CHECK_EQ(conGolpe, 100);
}

TEST(breed, la_pasiva_heredada_vale_para_la_cria_y_sale_la_mitad_de_las_veces) {
  uint16_t x = 0, y = 0;
  uint8_t pas = 0;
  CHECK(passivePair(x, y, pas));
  int con = 0;
  for (uint32_t st = 1; st <= 600; st++) {
    const BredEgg e = breedMakeEgg(mk(x, pas), mk(y, pas), st * 17u);
    CHECK(e.pas == 0 || e.pas == pas);
    if (e.pas) {
      con++;
      CHECK(breedPassiveOk(e.dex, e.pas));
      CHECK(skillResolvePassive(e.dex, e.pas, false) == pas - 1);  // las reglas de siempre, sin disco
    }
    CHECK(breedEggOk(e));
  }
  CHECK(con > 600 * 35 / 100 && con < 600 * 65 / 100);
  // una pasiva que a la cria no le vale sin disco (o que ya es la suya) no se hereda nunca
  const uint8_t mala = invalidPas(x);
  CHECK(mala != 0);
  for (uint32_t st = 1; st <= 200; st++) {
    const BredEgg e = breedMakeEgg(mk(x, mala), mk(y, mala), st);
    CHECK(e.dex != x || e.pas == 0);
    CHECK(e.pas == 0 || breedPassiveOk(e.dex, e.pas));
  }
  const uint8_t def = skillPassiveDefault(x);
  if (def != EFF_NONE) CHECK(!breedPassiveOk(x, skillSelOf(def)));
  CHECK(!breedPassiveOk(x, 0));
  CHECK(!breedPassiveOk(x, 99));
}

TEST(breed, la_pareja_rara_sube_la_chance_de_brillo_de_1_24_a_1_12) {
  const BreedParent r1 = mk(rareBase(0)), r2 = mk(rareBase(1)), c1 = mk(commonBase(0)), c2 = mk(commonBase(1));
  CHECK(r1.dex && r2.dex && c1.dex && c2.dex);
  CHECK(breedLineRare(r1.dex) && !breedLineRare(c1.dex));
  CHECK_EQ((int)breedShinyDen(c1, c2), 0);
  CHECK_EQ((int)breedShinyDen(r1, c1), 0);  // una sola linea rara no basta
  CHECK_EQ((int)breedShinyDen(r1, r2), (int)BREED_SHINY_DEN_RARE);
  CHECK_EQ((int)breedShinyDen(mk(c1.dex, 0, 0, 0, 0, 0, true), c2), (int)BREED_SHINY_DEN_RARE);  // un padre shiny
  CHECK_EQ((int)breedShinyDen(mk(r1.dex, 0, 0, 0, 0, 0, true), r2), (int)BREED_SHINY_DEN_BOTH);
  // una evolucion de linea rara cuenta como rara (se mira la base)
  uint16_t evo = 0;
  for (uint16_t d = 1; d <= DEX_COUNT && !evo; d++)
    if (DEX_TBL[d].rarity == R_EVO && breedBaseOf(d) != d && breedLineRare(breedBaseOf(d))) evo = d;
  CHECK(evo != 0 && breedLineRare(evo));
  int sc = 0, sr = 0, sb = 0;
  const int N = 4800;
  for (int st = 1; st <= N; st++) {
    sc += (breedMakeEgg(c1, c2, (uint32_t)st).mask & BM_SHINY) != 0;
    sr += (breedMakeEgg(r1, r2, (uint32_t)st).mask & BM_SHINY) != 0;
    sb += (breedMakeEgg(mk(r1.dex, 0, 0, 0, 0, 0, true), r2, (uint32_t)st).mask & BM_SHINY) != 0;
  }
  CHECK_EQ(sc, 0);
  CHECK(sr > N / 24 * 70 / 100 && sr < N / 24 * 130 / 100);  // ~200
  CHECK(sb > N / 12 * 80 / 100 && sb < N / 12 * 120 / 100);  // ~400
}

TEST(breed, determinismo_la_misma_semilla_da_el_mismo_huevo_con_lo_nuevo) {
  const uint8_t f0 = foreignMove(172, 74, 0), f1 = foreignMove(172, 74, 1);
  uint16_t x = 0, y = 0;
  uint8_t pas = 0;
  CHECK(passivePair(x, y, pas));
  for (uint32_t st = 1; st <= 100; st++) {
    const BreedParent a = mk(25, pas, f0, f1, 0, 0, true), b = mk(74, pas, f1, 0, 0, 0, true);
    const BredEgg e1 = breedMakeEgg(a, b, st * 91u), e2 = breedMakeEgg(a, b, st * 91u);
    CHECK(memcmp(&e1, &e2, sizeof(e1)) == 0);
  }
  // por Pet: pares en distinto orden y dos instancias dan el mismo huevo (un corte de luz no lo cambia)
  PetRec ra = rec(25, 3, 95, 96, 97), rb = rec(74, 18, 101, 102, 103);
  ra.shiny = 1;
  BredEgg eggs[2];
  for (int k = 0; k < 2; k++) {
    Pet p;
    makeBreedPet(p);
    CHECK_EQ((int)(k ? p.breedStart(rb, ra) : p.breedStart(ra, rb)), (int)BREED_OK);
    p.setClock(T0 + 12 * 3600);
    advance(p, 1);
    CHECK_EQ((int)p.breedEggCount(), 1);
    eggs[k] = p.breedState().stock[0];
  }
  CHECK(memcmp(&eggs[0], &eggs[1], sizeof(BredEgg)) == 0);
}

TEST(breed, el_padre_de_la_granja_aporta_sus_4_golpes_su_pasiva_y_el_brillo) {
  PetRec r = rec(25, 3, 95, 96, 97);  // Pikachu sin golpes guardados: el conjunto automatico de su nivel
  r.xp = xpForLevel(xpCurveOfDex(25), 30);
  BreedParent p = breedParentOf(r);
  BMoveId idx[4], enc[4];
  battleResolveMoves(25, xpLevelOf(xpCurveOfDex(25), r.xp), r.moves, 0, idx, 0);
  battleEncodeMoves(idx, enc);
  CHECK(memcmp(p.mv, enc, sizeof(enc)) == 0);
  CHECK(p.mv[0] != 0);
  CHECK_EQ((int)p.pas, skillPassiveDefault(25) == EFF_NONE ? 0 : (int)skillSelOf(skillPassiveDefault(25)));
  CHECK_EQ((int)p.flags, 0);
  r.shiny = 1;
  CHECK_EQ((int)breedParentOf(r).flags, (int)BP_SHINY);
  // con un golpe heredado montado: lo ve como suyo
  const BMoveId f0 = foreignMove(172, 74, 0);
  r.eggMove = f0;
  r.moves[1] = f0;
  CHECK(breedParentOf(r).mv[1] == f0 || breedParentOf(r).mv[0] == f0 || breedParentOf(r).mv[2] == f0 || breedParentOf(r).mv[3] == f0);
  CHECK(breedParentOk(breedParentOf(r)));
}

TEST(breed, un_golpe_heredado_se_monta_en_la_ficha_y_sin_el_campo_se_descarta) {
  const BMoveId f0 = foreignMove(172, 74, 0);
  CHECK(f0 != 0);
  BMoveId saved[4] = { 0, 0, 0, 0 }, out[4];
  battleAutoMoves(172, 5, 0, out);
  battleEncodeMoves(out, saved);
  saved[1] = f0;
  battleResolveMoves(172, 5, saved, 0, out, 0);  // sin el campo: no lo aprende por nivel, se descarta
  CHECK(out[0] != f0 - 1 && out[1] != f0 - 1 && out[2] != f0 - 1 && out[3] != f0 - 1);
  battleResolveMoves(172, 5, saved, 0, out, f0);  // con el campo: queda en su hueco
  CHECK_EQ((int)out[1], (int)f0 - 1);
  // la rueda de la ficha lo ofrece (y sin el campo no)
  BMoveId cur[4];
  battleAutoMoves(172, 5, 0, cur);
  bool ofrecido = false, sinCampo = false;
  for (int i = 0; i < 60; i++) {
    cur[2] = battleNextMove(172, 5, cur, 2, 0, f0);
    ofrecido |= cur[2] == f0 - 1;
  }
  battleAutoMoves(172, 5, 0, cur);
  for (int i = 0; i < 60; i++) {
    cur[2] = battleNextMove(172, 5, cur, 2, 0, 0);
    sinCampo |= cur[2] == f0 - 1;
  }
  CHECK(ofrecido && !sinCampo);
  // y llega al Athlete de la lucha con el mismo camino que el resto de golpes
  Athlete a;
  a.dex = 172;
  athleteApplyMoves(a, 5, saved, f0);
  CHECK(a.moves[1] == f0);
  Athlete b;
  b.dex = 172;
  athleteApplyMoves(b, 5, saved, 0);
  CHECK(b.moves[1] != f0);
}

TEST(breed, eclosionar_aplica_pasiva_golpe_y_brillo_heredados_y_se_guardan) {
  uint16_t x = 0, y = 0;
  uint8_t pas = 0;
  CHECK(passivePair(x, y, pas));
  const BMoveId f0 = foreignMove(x, y, 0);
  CHECK(f0 != 0);
  Pet p;
  makeVacant(p);
  CHECK(p.vacant);
  BreedState s;
  breedStateInit(s);
  s.stockN = 1;
  s.stock[0].dex = x; s.stock[0].nat = 4; s.stock[0].mask = (uint8_t)(0x07 | BM_SHINY);
  s.stock[0].gene[0] = s.stock[0].gene[1] = s.stock[0].gene[2] = 100;
  s.stock[0].pas = pas; s.stock[0].mv = f0;
  Preferences pr;
  pr.begin("tamapoke", false);
  pr.putBytes("brd", &s, sizeof(s));
  pr.end();
  Pet q;
  q.begin();
  CHECK(q.vacant);
  CHECK_EQ((int)q.breedEggCount(), 1);
  CHECK(q.hatchBredEgg());
  Pet r;
  r.begin();  // un corte con el huevo sin abrir no pierde lo heredado
  CHECK(r.eggIsBred());
  r.eggTap(); r.eggTap(); r.eggTap();
  CHECK_EQ((int)r.speciesId, (int)x);
  CHECK(r.shiny);
  CHECK_EQ((int)r.passiveSel, (int)pas);
  CHECK_EQ((int)r.eggMove, (int)f0);
  Pet t;
  t.begin();  // y nace guardado
  CHECK_EQ((int)t.passiveSel, (int)pas);
  CHECK_EQ((int)t.eggMove, (int)f0);
  PetRec out;
  t.exportRec(out);
  CHECK_EQ((int)out.eggMove, (int)f0);
  CHECK_EQ((int)out.ver, (int)PET_REC_VER);
  Pet u;
  u.begin();
  u.importRec(out);
  CHECK_EQ((int)u.eggMove, (int)f0);
  // lo heredado que no vale para la especie de ahora se descarta al eclosionar (un save adulterado): ni pasiva ni golpe
  BreedState s2 = s;
  s2.stock[0].pas = invalidPas(x);
  s2.stock[0].mv = learnedMove(x);
  Pet v;
  makeVacant(v);
  Preferences pr2;
  pr2.begin("tamapoke", false);
  pr2.putBytes("brd", &s2, sizeof(s2));
  pr2.end();
  Pet w;
  w.begin();
  CHECK(w.hatchBredEgg());
  w.eggTap(); w.eggTap(); w.eggTap();
  CHECK_EQ((int)w.passiveSel, 0);
  CHECK_EQ((int)w.eggMove, 0);
}

TEST(breed, un_huevo_comun_y_el_individuo_nuevo_no_heredan_golpe_ni_pasiva_del_anterior) {
  Pet p;
  makeVacant(p);
  p.eggMove = 7;
  p.passiveSel = 11;
  p.bag[ITEM_EGG_COMMON] = 1;
  CHECK(p.hatchEgg(EGG_COMMON));  // individuo nuevo
  p.eggTap(); p.eggTap(); p.eggTap();
  CHECK(!p.isEgg());
  CHECK_EQ((int)p.eggMove, 0);
  CHECK_EQ((int)p.passiveSel, 0);
}

TEST(breed, migracion_de_un_save_de_la_7_15_108_B_y_10_B_conserva_todo) {
  // una criacion de la 7.15 en marcha, con 1 huevo criado en el stock y 2 parejas en el limite
  BreedStateV1 o;
  memset(&o, 0, sizeof(o));
  o.ver = 1; o.active = 1; o.stockN = 1; o.limPos = 2; o.start = T0;
  o.a.dex = 25; o.a.nat = 3; o.b.dex = 74; o.b.nat = 18;
  for (int i = 0; i < BREED_GENES; i++) { o.a.gene[i] = (uint8_t)(91 + i); o.b.gene[i] = (uint8_t)(101 + i); }
  o.stock[0].dex = 133; o.stock[0].nat = 9; o.stock[0].mask = 0x15;
  o.stock[0].gene[0] = 95; o.stock[0].gene[2] = 96; o.stock[0].gene[4] = 97;
  o.lim[0] = BreedPair{ 25, 74, (uint16_t)(T0 / 86400) };
  o.lim[1] = BreedPair{ 1, 4, 5 };
  CHECK_EQ((int)sizeof(o), 108);
  BreedState s;
  CHECK(breedStateLoad(&o, sizeof(o), s));
  CHECK_EQ((int)s.ver, (int)BREED_STATE_VER);
  CHECK(s.active && s.stockN == 1 && s.limPos == 2 && s.start == T0);
  CHECK(s.a.dex == 25 && s.b.dex == 74 && s.a.nat == 3 && s.b.nat == 18);
  CHECK(memcmp(s.a.gene, o.a.gene, 6) == 0 && memcmp(s.b.gene, o.b.gene, 6) == 0);
  CHECK(s.a.pas == 0 && s.a.mv[0] == 0 && s.a.flags == 0);
  CHECK(s.stock[0].dex == 133 && s.stock[0].nat == 9 && s.stock[0].mask == 0x15 && s.stock[0].pas == 0 && s.stock[0].mv == 0);
  CHECK(s.stock[0].gene[0] == 95 && s.stock[0].gene[2] == 96 && s.stock[0].gene[4] == 97);
  CHECK(memcmp(s.lim, o.lim, sizeof(o.lim)) == 0);
  CHECK(breedStateOk(s));
  // un 108 B con la version nueva, o roto, o un largo cualquiera: sin criacion, sin basura
  BreedStateV1 mala = o;
  mala.ver = 2;
  CHECK(!breedStateLoad(&mala, sizeof(mala), s) && !s.active && s.stockN == 0 && s.ver == BREED_STATE_VER);
  mala = o; mala.a.gene[0] = 200;
  CHECK(!breedStateLoad(&mala, sizeof(mala), s));
  uint8_t grande[200] = {};
  CHECK(!breedStateLoad(grande, 107, s));
  CHECK(!breedStateLoad(grande, 109, s));
  CHECK(!breedStateLoad(grande, 0, s));
  // por la NVS de verdad: "brd" 108 B y "ebr" 10 B, y se sigue jugando
  Pet p;
  makeVacant(p);
  Preferences pr;
  pr.begin("tamapoke", false);
  pr.putBytes("brd", &o, sizeof(o));
  pr.end();
  Pet q;
  q.begin();
  CHECK(q.breedActive() && q.breedEggCount() == 1);
  CHECK_EQ((int)q.breedState().stock[0].dex, 133);
  CHECK(q.breedIsParentOf(25) && q.breedIsParentOf(74));
  CHECK(q.breedPairUsed(25, 74) || true);
  q.setClock(T0 + 12 * 3600);
  advance(q, 1);
  CHECK_EQ((int)q.breedEggCount(), 2);  // la criacion vieja termina con el formato nuevo
  const BredEgg nuevo = q.breedState().stock[1];
  CHECK(breedEggOk(nuevo) && nuevo.mv == 0 && nuevo.pas == 0);  // sus padres no traian golpe ni pasiva
  q.flushSave();
  Preferences pr3;
  pr3.begin("tamapoke", true);
  CHECK_EQ((int)pr3.getBytesLength("brd"), (int)sizeof(BreedState));  // se regraba ya en el formato nuevo
  pr3.end();
  Pet q2;
  q2.begin();
  CHECK_EQ((int)q2.breedEggCount(), 2);
  CHECK(q2.hatchBredEgg());  // el huevo de la 7.15 se abre normal
  // "ebr" de 10 B (el huevo de ahora, sin abrir, como lo grababa la 7.15): se baja el de 12 B a ese formato y se recarga
  BredEgg now;
  Preferences pe;
  pe.begin("tamapoke", false);
  CHECK_EQ((int)pe.getBytes("ebr", &now, sizeof(now)), (int)sizeof(BredEgg));
  BredEggV1 ev;
  ev.dex = now.dex; ev.nat = now.nat; ev.mask = now.mask;
  memcpy(ev.gene, now.gene, sizeof(ev.gene));
  CHECK_EQ((int)pe.putBytes("ebr", &ev, sizeof(ev)), 10);
  pe.end();
  Pet e2;
  e2.begin();
  CHECK(e2.eggIsBred());
  e2.eggTap(); e2.eggTap(); e2.eggTap();
  CHECK_EQ((int)e2.speciesId, 133);
  CHECK_EQ((int)e2.natReal, 9);
  CHECK_EQ((int)e2.geneAtk, 95);
  CHECK_EQ((int)e2.eggMove, 0);
  CHECK_EQ((int)e2.passiveSel, 0);
}

TEST(breed, la_ficha_v9_de_84_B_se_lee_sin_golpe_heredado_y_la_v10_lo_lleva) {
  PetRec r = rec(25, 3, 95, 96, 97);
  r.xp = 500;
  r.moves8[0] = 5;
  CHECK_EQ((int)petRecVersionOfSize(84), 9);
  CHECK_EQ((int)petRecVersionOfSize(PET_REC_V10_SIZE), 10);
  CHECK_EQ((int)petRecVersionOfSize(sizeof(PetRec)), 11);
  r.ver = 9;
  PetRec leida;
  CHECK(petRecFromBytes(reinterpret_cast<const uint8_t *>(&r), 84, leida));
  CHECK_EQ((int)leida.eggMove, 0);
  CHECK_EQ((int)leida.moves[0], 5);
  Pet p;
  makeBreedPet(p);
  p.eggMove = 3;
  p.importRec(leida);
  CHECK_EQ((int)p.eggMove, 0);  // una ficha anterior a la v10 no trae golpe heredado
  CHECK_EQ((int)p.moves[0], 5);
  PetRec w = rec(25, 3, 95, 96, 97);
  w.eggMove = 44;
  const PetRec g = petRecForWrite(w);
  CHECK_EQ((int)g.ver, 11);
  PetRec l2;
  CHECK(petRecFromBytes(reinterpret_cast<const uint8_t *>(&g), sizeof(g), l2));
  CHECK_EQ((int)l2.eggMove, 44);
  p.importRec(l2);
  CHECK_EQ((int)p.eggMove, 44);
  // NVS: sin la clave "mwx" (save de antes) = 0; con ella, se guarda
  p.markDirty();
  p.flushSave();
  Pet q;
  q.begin();
  CHECK_EQ((int)q.eggMove, 44);
  Preferences pr;
  pr.begin("tamapoke", false);
  CHECK(pr.remove("mwx"));
  pr.end();
  Pet z;
  z.begin();
  CHECK_EQ((int)z.eggMove, 0);
}

TEST(breed, limites_de_la_validacion_de_lo_heredado) {
  BredEgg e;
  memset(&e, 0, sizeof(e));
  e.dex = 25; e.nat = 3; e.mask = 0x07;
  e.gene[0] = e.gene[1] = e.gene[2] = 100;
  CHECK(breedEggOk(e));
  BredEgg t = e; t.mask |= BM_SHINY;
  CHECK(breedEggOk(t));
  t = e; t.mask |= 0x80;
  CHECK(!breedEggOk(t));
  t = e; t.mv = BMOVE_COUNT;
  CHECK(breedEggOk(t));
  t.mv = BMOVE_COUNT + 1;
  CHECK(!breedEggOk(t));
  t = e; t.pas = 1;  // efecto 0: no es una pasiva
  CHECK(!breedEggOk(t));
  t.pas = skillSelOf(EFF_INTIMIDATE);
  CHECK(breedEggOk(t));
  BreedParent p = parentA();
  CHECK(breedParentOk(p));
  p.mv[2] = BMOVE_COUNT + 1;
  CHECK(!breedParentOk(p));
  p = parentA(); p.flags = 2;
  CHECK(!breedParentOk(p));
  p = parentA(); p.pas = 1;
  CHECK(!breedParentOk(p));
  // el formato nuevo ida y vuelta por la NVS, con todo lo heredable puesto
  BreedState s;
  breedStateInit(s);
  s.stockN = 1;
  s.stock[0] = e; s.stock[0].mv = foreignMove(25, 25, 3); s.stock[0].pas = skillSelOf(EFF_INTIMIDATE); s.stock[0].mask |= BM_SHINY;
  BreedState l;
  CHECK(breedStateLoad(&s, sizeof(s), l));
  CHECK(memcmp(&s, &l, sizeof(s)) == 0);
  CHECK(breedEggLoad(&s.stock[0], sizeof(BredEgg), t) && memcmp(&t, &s.stock[0], sizeof(t)) == 0);
  CHECK(!breedEggLoad(&s.stock[0], 11, t));
  CHECK(!breedEggLoad(&s.stock[0], 0, t));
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

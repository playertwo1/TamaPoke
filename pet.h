#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <stddef.h>  // offsetof
#include <string.h>
#include "luck.h"
#include "xp.h"
#include "nature.h"
#include "evo_cond.h"
#include "sport.h"  // HELD_* (objetos que se llevan)
#include "breed.h"  // 7.15: criacion en la granja

// 1 tick = 1 minuto de juego. Baja este valor para probar mas rapido
// (p. ej. 5000UL = las estadisticas caen 12x mas rapido).
#define PET_TICK_MS 60000UL
// Nivel (issue #8): va con la evolucion. En cada etapa sube hasta el nivel de evolucion de la
// especie (el de los juegos: Bulbasaur 16, Ivysaur 32) justo a la edad en que le toca
// evolucionar; si no evoluciona entonces, y en las formas finales, +1 cada LEVEL_SLOW_MIN.
// Ver levelOf.
#define LEVEL_SLOW_MIN 240
#define LEVEL_MAX 100
#define EAT_ANIM_MS 2500UL
#define HEART_MS 1500UL
#define EVOLVE_ANIM_MS 5200UL              // animacion de evolucion (mas larga = mas epica)
#define CEREMONY_MS 10000UL                // duracion de la despedida en pantalla
#define FAREWELL_AGE_MIN (7UL * 24 * 60)   // LEGADO: solo para convertir niveles de saves viejos (levelOf)
#define FAREWELL_LEVEL 50                  // se despide al llegar al nivel 50 (por XP), en forma final
// evolucion por edad, igual para todos: la 1a a los 3 dias, la 2a a los 5 (una
// 3a, que no existe en ninguna linea, a los 7). Cada descuido la retrasa
// EVO_MISTAKE_MIN. Ademas hay que estar bien cuidado (todo >= 40).
#define EVO1_AGE_MIN (3UL * 24 * 60)
#define EVO2_AGE_MIN (5UL * 24 * 60)
#define EVO3_AGE_MIN (7UL * 24 * 60)
#define EVO_MISTAKE_MIN 120
#define RUNAWAY_TICKS 60                   // se escapa tras 1 h con TODO a cero
#define SICK_MISTAKE_MIN 120               // enfermo sin medicina: un descuido cada 2 h
#define SELF_MED_MIN 10                    // enfermo y despierto 10 min: se toma una de la mochila solo
// con corriente y sin que nadie lo atienda, se cuida solo, pero solo hasta la
// mitad: cuando algo baja de AUTO_CARE_FROM lo sube a AUTO_CARE_LEVEL. Una cosa
// por minuto (comer, lavarse, descansar, jugar)
#define AUTO_CARE_LEVEL 50
#define AUTO_CARE_FROM 40
// Tamano de la Pokedex. pet.h no incluye dex.h (son tablas estaticas grandes
// y se duplicarian en cada .cpp), asi que va aqui y pet.cpp comprueba que
// coincide con DEX_COUNT.
#define PET_DEX_MAX 1025
#define FARM_MAX 30        // 9.A: maximo de Pokemon en la granja (3 paginas de 10, farm_scene.h); con 30, para entrar otro hay que soltar uno
#define PET_DEX_BYTES ((PET_DEX_MAX + 7) / 8)

// milisegundos que faltan hasta `deadline` (0 si ya paso, o si deadline==0:
// "temporizador inactivo"). Todos los temporizadores del juego (dialogos,
// animaciones) se guardan como un instante absoluto "deadline = millis() +
// duracion" y se comparaban con millis() < deadline / millis() > deadline;
// eso se rompe cuando millis() da la vuelta a los ~49,7 dias de uptime. La
// resta sin signo, reinterpretada como con signo, es segura frente a esa
// vuelta mientras el intervalo real sea muy inferior a ~24,8 dias (aqui el
// temporizador mas largo son ~12 s), sin cambiar como se guarda el deadline.
static inline uint32_t timeLeft(uint32_t deadline) {
  if (!deadline) return 0;
  int32_t left = (int32_t)(deadline - millis());
  return left > 0 ? (uint32_t)left : 0;
}

// ceremonias de fin de ciclo (COLLECT: se va a la granja, final neutro)
enum : uint8_t { CER_NONE = 0, CER_FAREWELL, CER_RUNAWAY, CER_RELEASE, CER_COLLECT };
// por que no puede evolucionar ahora (Pet::evoBlock): huevo o en una ceremonia, forma final,
// aun no tiene la edad, alguna necesidad bajo 40, sus formas estan en la granja, dormido
enum : uint8_t { EVO_OK = 0, EVO_BUSY, EVO_FINAL, EVO_WAIT, EVO_NEEDS, EVO_FARM, EVO_ASLEEP,
                 EVO_STONE,  // solo evoluciona con una piedra
                 EVO_COND }; // le falta la hora del dia o el vinculo (evoWhy dice cual)

// Tienda y mochila (del jugador: duran entre compañeros). Los puntos se ganan
// luchando y andando; la comida basica, el baño y dormir son gratis.
enum : uint8_t {
  ITEM_CANDY = 0, ITEM_MEDICINE, ITEM_POTION_STR, ITEM_POTION_SPD, ITEM_SHINY_CHARM,
  ITEM_EGG_COMMON, ITEM_EGG_RARE, ITEM_EGG_LEGEND,
  ITEM_POTION_EVO,  // al final: la mochila guardada antes sigue cuadrando
  ITEM_MEGA_STONE,  // piedra megaevolucion (tambien la da una prueba deportiva ganada al dia)
  // del ocio (fun.h): no se venden. Frutas: +FRUIT_GAIN a una capacidad (la dorada, a las tres)
  ITEM_FRUIT_STA, ITEM_FRUIT_RES, ITEM_FRUIT_VIT, ITEM_FRUIT_GOLD,
  ITEM_FISH,        // comida que llena mucho
  ITEM_PEARL,       // le alegra del todo
  ITEM_MEGA_SHARD,  // SHARDS_PER_STONE hacen una piedra megaevolucion (solas)
  ITEM_EGG_WATER, ITEM_EGG_FOSSIL,
  ITEM_POTION_END,  // pocion de resistencia: no se vende (ocio y hierba); al final por la mochila guardada
  ITEM_MINT,        // menta (issue #19): otro caracter al azar. Se vende; al final por la mochila guardada
  ITEM_SHINY_CANDY, // caramelo shiny: el compañero sale shiny ya. Se vende; al final por la mochila guardada
  ITEM_ABILITY_DISC,  // premio de la Copa (MENU.md): hasta la etapa 2 solo se guarda. No se vende
  ITEM_EGG_SHINY,     // premio de la Copa: huevo que siempre sale shiny. No se vende
  // docs/questionario/2026-12-02-moedas-e-dados-pokemon.md D4, D10: piedras de evolucion, vitaminas de entrenamiento y
  // objetos de batalla. Al final: la mochila guardada antes sigue cuadrando. Se venden en la segunda tienda.
  ITEM_STONE_FIRE, ITEM_STONE_WATER, ITEM_STONE_THUNDER, ITEM_STONE_LEAF, ITEM_STONE_MOON,  // en el orden de STONE_*
  ITEM_VIT_HP, ITEM_VIT_SPA, ITEM_VIT_SPD,  // +VIT_GAIN al entrenamiento de HP, AtqEsp o DefEsp
  ITEM_BERRY_HEAL,  // baya: cura el 50 % una vez cuando baja de la mitad (solo "Luchar ya" y gimnasio)
  ITEM_BERRY_CURE,  // baya: quita el primer estado alterado que reciba (idem)
  ITEM_X_ATTACK,    // +1 etapa de ataque al empezar (idem)
  // objetos que lleva (Fase 7.10), en el orden de HELD_*: no se gastan; se quitan poniendo otro (vuelven a la mochila)
  ITEM_HELD_POWER,  // faja de poder: +10 % de AtqEsp y Atq
  ITEM_HELD_SASH, ITEM_HELD_LEFTOVERS,                                                              // faja focal, sobras
  ITEM_HELD_PLATE_FIRE, ITEM_HELD_PLATE_WATER, ITEM_HELD_PLATE_GRASS, ITEM_HELD_PLATE_ELECTRIC,  // placas: +20 % a su tipo
  ITEM_HELD_GUARD_PHYS, ITEM_HELD_GUARD_SPEC,                                                      // chalecos: -20 % fisico / especial
  ITEM_BERRY_RESIST_FIRE, ITEM_BERRY_RESIST_WATER, ITEM_BERRY_RESIST_GRASS,  // 7.11: bayas de resistencia (un golpe superefectivo a la mitad)
  // 9.C: objetos de campo que se llevan (en el orden de HELD_UMBRELLA..HELD_CAPE_STORM); premios de la Copa, no se venden
  ITEM_HELD_UMBRELLA, ITEM_HELD_CRYSTAL, ITEM_HELD_CAPE_RAIN, ITEM_HELD_CAPE_SUN, ITEM_HELD_CAPE_SNOW, ITEM_HELD_CAPE_STORM,
  ITEM_COUNT
};
// el objeto de mochila de un HELD_* (0 = ninguno -> 0xFF) y al reves (0 = no es de los que se llevan)
static inline uint8_t heldBagItem(uint8_t held) {
  if (held >= 1 && held <= HELD_GUARD_SPEC) return (uint8_t)(ITEM_HELD_POWER + held - 1);
  if (held >= HELD_UMBRELLA && held < HELD_COUNT) return (uint8_t)(ITEM_HELD_UMBRELLA + held - HELD_UMBRELLA);  // 9.C
  return (uint8_t)0xFF;
}
static inline uint8_t heldOfItem(uint8_t item) {
  if (item >= ITEM_HELD_POWER && item <= ITEM_HELD_GUARD_SPEC) return (uint8_t)(item - ITEM_HELD_POWER + 1);
  if (item >= ITEM_HELD_UMBRELLA && item <= ITEM_HELD_CAPE_STORM) return (uint8_t)(HELD_UMBRELLA + item - ITEM_HELD_UMBRELLA);  // 9.C
  return (uint8_t)HELD_NONE;
}
uint8_t kitBitOfItem(uint8_t item);  // KIT_* de una baya / del X de ataque (0 = no va al kit de luta)
static_assert(ITEM_HELD_GUARD_SPEC - ITEM_HELD_POWER + 1 == HELD_UMBRELLA - 1, "un objeto de mochila por cada HELD_*");
static_assert(ITEM_HELD_CAPE_STORM - ITEM_HELD_UMBRELLA + 1 == HELD_COUNT - HELD_UMBRELLA, "un objeto de mochila por cada HELD_* de campo");
// lo que se vende, en el orden de la tienda y de la pagina de la mochila (6 filas de 2)
static const uint8_t SHOP_LIST[] = { ITEM_CANDY, ITEM_MEDICINE, ITEM_POTION_STR, ITEM_POTION_SPD, ITEM_SHINY_CHARM,
                                     ITEM_EGG_COMMON, ITEM_EGG_RARE, ITEM_EGG_LEGEND, ITEM_POTION_EVO,
                                     ITEM_MEGA_STONE, ITEM_MINT, ITEM_SHINY_CANDY };
#define SHOP_COUNT ((int)(sizeof(SHOP_LIST) / sizeof(SHOP_LIST[0])))
// la segunda tienda (paginas 5 y 6 del libro de la mochila): piedras, vitaminas y objetos de batalla (D4, D10)
static const uint8_t SHOP2_LIST[] = { ITEM_STONE_FIRE, ITEM_STONE_WATER, ITEM_STONE_THUNDER, ITEM_STONE_LEAF, ITEM_STONE_MOON,
                                      ITEM_VIT_HP, ITEM_VIT_SPA, ITEM_VIT_SPD, ITEM_BERRY_HEAL, ITEM_BERRY_CURE,
                                      ITEM_X_ATTACK };
#define SHOP2_COUNT ((int)(sizeof(SHOP2_LIST) / sizeof(SHOP2_LIST[0])))
// la tercera tienda (paginas 7 y 8): los objetos que se llevan (7.10), en el orden de HELD_*
static const uint8_t SHOP3_LIST[] = { ITEM_HELD_POWER, ITEM_HELD_SASH, ITEM_HELD_LEFTOVERS, ITEM_HELD_PLATE_FIRE,
                                      ITEM_HELD_PLATE_WATER, ITEM_HELD_PLATE_GRASS, ITEM_HELD_PLATE_ELECTRIC,
                                      ITEM_HELD_GUARD_PHYS, ITEM_HELD_GUARD_SPEC,
                                      ITEM_BERRY_RESIST_FIRE, ITEM_BERRY_RESIST_WATER, ITEM_BERRY_RESIST_GRASS };
#define SHOP3_COUNT ((int)(sizeof(SHOP3_LIST) / sizeof(SHOP3_LIST[0])))
// la pagina "cosecha" de la mochila: lo del ocio (frutas ... pocion de resistencia) y los premios de la Copa
#define FUN_ITEMS (ITEM_POTION_END + 1 - ITEM_FRUIT_STA + 2)  // la menta y el caramelo shiny no: van con la tienda
static inline uint8_t funItem(int k) {
  return k < ITEM_POTION_END + 1 - ITEM_FRUIT_STA ? (uint8_t)(ITEM_FRUIT_STA + k)
         : k == ITEM_POTION_END + 1 - ITEM_FRUIT_STA ? (uint8_t)ITEM_ABILITY_DISC : (uint8_t)ITEM_EGG_SHINY;
}
// un precio por objeto (0: no se vende); los que no son 0, los de SHOP_LIST
// D2/D3: lo grande cuesta cerca de 1 semana de juego (44 a 99 pts/dia medidos): amuleto shiny, ovo lendario, pocion de
// evolucion, piedra mega y doce shiny
static const uint16_t ITEM_PRICE[] = { 2, 3, 5, 5, 400, 10, 30, 350, 300, 450,  // los de la tienda
                                       0, 0, 0, 0, 0, 0, 0, 0, 0, 0,            // del ocio y la hierba
                                       50, 700,                                // la menta y el caramelo shiny
                                       0, 0,                                   // disco de habilidad y huevo shiny (Copa)
                                       120, 120, 120, 120, 120,                // piedras de evolucion
                                       60, 60, 60,                             // vitaminas
                                       15, 15, 25, 250,                        // bayas, X de ataque, faja de poder
                                       250, 300,                               // faja focal, sobras
                                       200, 200, 200, 200,                     // placas
                                       200, 200,                               // chalecos
                                       20, 20, 20,                             // bayas de resistencia
                                       0, 0, 0, 0, 0, 0 };                     // 9.C: objetos de campo (premio de la Copa)
static_assert(sizeof(ITEM_PRICE) / sizeof(ITEM_PRICE[0]) == ITEM_COUNT, "falta el precio de algun objeto");
// premios escondidos en la hierba de la principal: uno al dia (poco), uno a la semana (de lunes
// a domingo, algo mejor) y uno al mes (bueno). Sale el de mas valor que quede; no dan puntos
enum : uint8_t { GRASS_NONE = 0, GRASS_DAY, GRASS_WEEK, GRASS_MONTH };
struct GrassPrize {
  uint8_t item, qty;
  uint8_t item2;  // un segundo objeto (0xFF = no hay)
};
// megaevolucion (mega.h): una piedra la da durante un dia y luego vuelve a su forma
#define VITAMIN_GAIN 10  // puntos de entrenamiento por vitamina (como una pocion)
#define LEAGUE_NEW_BIT (1u << 14)    // en leagueWon: ya hubo una Copa con el firmware nuevo (lo anterior es de saves antiguos)
#define PET_REWARD_COUNT 117  // 7.14: 72 gimnasios + 36 alto mando + 9 campeones (reward.h)
#define PET_REWARD_BYTES ((PET_REWARD_COUNT + 7) / 8)
#define LEAGUE_CHARM_BIT (1u << 15)  // en leagueWon: el amuleto shiny de la Copa ya se dio (una sola vez)
#define MEGA_SECONDS (24UL * 3600)
enum : uint8_t { MEGA_OK = 0, MEGA_NO_FORM, MEGA_ALREADY, MEGA_NO_STONE, MEGA_BUSY };
// tipos de huevo (ITEM_EGG_COMMON + tipo) y su probabilidad base (%) de salir
// raro y legendario; el resto es comun. El cuidado y la despedida la mejoran.
// Los del ocio: de agua (pesca: sale uno de tipo agua) y fosil (mina: un fosil).
enum : uint8_t { EGG_COMMON = 0, EGG_RARE, EGG_LEGEND, EGG_WATER, EGG_FOSSIL, EGG_SHINY, EGG_KINDS };
#define EGG_BASIC 3  // los de la tienda (salen siempre en la pantalla de elegir huevo)
// EGG_SHINY (premio de la Copa): como el raro, pero siempre sale shiny
static const uint8_t EGG_RARE_PCT[EGG_KINDS] = { 10, 20, 30, 15, 0, 20 };
static const uint8_t EGG_LEG_PCT[EGG_KINDS] = { 3, 6, 10, 2, 0, 6 };
static inline uint8_t eggItem(uint8_t kind) {
  return kind == EGG_WATER ? ITEM_EGG_WATER : kind == EGG_FOSSIL ? ITEM_EGG_FOSSIL
         : kind == EGG_SHINY ? ITEM_EGG_SHINY : ITEM_EGG_COMMON + kind;
}
// ocio (fun.h): el huerto, la expedicion, frutas al dia y la suerte del ajedrez
#define GARDEN_PLOTS 3
#define FRUITS_PER_DAY 3   // frutas que suben capacidades al dia (por pokemon); las demas solo llenan
#define FRUIT_GAIN 3
#define SHARDS_PER_STONE 10
enum : uint8_t { FRUIT_UP = 0, FRUIT_FULL, FRUIT_MAXED, FRUIT_NO };  // lo que hizo comerse una fruta
// libro de puntos: de donde vienen (ajedrez, pasos, hockey, lo demas: region, granja) y en
// que se gastan (tienda y complementos, ocio), por semanas de lunes a domingo
enum : uint8_t { PT_CHESS = 0 /* sin uso desde la etapa 3: el indice no se mueve */, PT_STEPS, PT_HOCKEY, PT_REWARD, PT_OTHER, PT_SHOP, PT_FUN, PT_KINDS };
// practica de hockey (SuperDeker): un Atajo del movil manda los minutos (phonesteps.h).
// Un punto cada HOCKEY_MIN_PER_PT minutos del dia, como mucho HOCKEY_PTS_MAX al dia
#define HOCKEY_MIN_PER_PT 5
#define HOCKEY_PTS_MAX 6
// premio de casa: un Atajo del movil de un padre manda puntos (de 0 a REWARD_PTS_REQ cada vez, 0 no
// da nada; phonesteps.h); sin tope al dia ni por vez pequeño (issue #13: lo decide el padre)
#define REWARD_PTS_REQ 100
struct PtsWeek {
  uint16_t week;                   // (dia + 3) / 7: semanas que empiezan en lunes
  uint16_t dayIn[7], dayOut[7];    // por dia (0 = lunes): ganados y gastados
  uint16_t cat[PT_KINDS];          // por origen / destino
  uint16_t wins;                   // sin uso (eran partidas de ajedrez ganadas); el blob no cambia
};
static inline uint16_t ptWeekOf(uint32_t day) { return (uint16_t)((day + 3) / 7); }
static inline uint8_t ptWeekday(uint32_t day) { return (uint8_t)((day + 3) % 7); }  // 0 = lunes
#define POTION_GAIN 5      // cada pocion de fuerza/velocidad
// Capacidades (no hay combates): cada una de 0 a 100, cuida algo y en las pruebas (sport.h)
// ayuda con los stats de la especie que le tocan.
//   fuerza (trAtk, pocion de fuerza): la energia baja hasta un 50% mas despacio; ataque
//   velocidad (trSpe, pocion de velocidad): el animo baja hasta un 50% mas despacio; velocidad
//   resistencia (trDef, cuidandolo bien y su pocion, que no se vende): hasta un 60% menos de
//   enfermar; PS y defensa
// Las rebajas son de verdad en minutos: con 50, uno de cada cuatro no baja.
#define RES_GROW_MIN 180   // resistencia: +1 por cada 3 h seguidas bien cuidado (despierto, o de
                           // dia con la pantalla apagada)
#define START_POINTS 10    // puntos al empezar
// completar la pokedex de una region (todas sus especies criadas alguna vez):
// puntos, corona en la pokedex y un huevo legendario shiny de esa region
#define REGION_REWARD_PTS 200
#define EASY_REGION_REG 10  // regiones faciles: con 10 registradas de una se abre la siguiente
// pasos (steps.h, con el acelerometro; tambien con la pantalla apagada, pero no con
// la placa apagada del todo): un punto por cada
// STEP_PTS_EVERY, como mucho STEP_PTS_MAX al dia; al llegar a STEP_JOY_AT, el
// compañero se alegra (paseo)
#define STEP_PTS_EVERY 1000
#define STEP_PTS_MAX 5
#define STEP_JOY_AT 3000
#define STEP_BONUS_AT 10000  // y al llegar a 10000 en el dia, STEP_BONUS_PTS mas (una vez)
#define STEP_BONUS_PTS 10
// el tiempo de fuera que siente el compañero (lo pone el sketch con el real)
enum : uint8_t { PW_NONE = 0, PW_RAIN, PW_SNOW, PW_SUN };
// caracter del individuo (se sortea al nacer; una menta lo cambia): una necesidad le baja un poco
// mas rapido y su cuidado favorito rinde mas. NAT_EASY no tiene manias.
enum : uint8_t { NAT_EASY = 0, NAT_GLUTTON, NAT_PLAYFUL, NAT_TIDY, NAT_LAZY, NAT_COUNT };
// complementos (del jugador: se compran una vez y se los pone el compañero que haya)
enum : uint8_t { ACC_BOW = 0, ACC_FLOWER, ACC_CAP, ACC_WITCH, ACC_TOPHAT, ACC_CROWN, ACC_COUNT };
static const uint16_t ACC_PRICE[ACC_COUNT] = { 15, 15, 25, 30, 40, 80 };
// cosecha de la granja: cada mañana (desde HARVEST_FROM_MIN) un punto por cada
// HARVEST_PER compañeros guardados, como mucho HARVEST_MAX; y a veces una chuche
// o una medicina. Poco a proposito: los puntos se ganan sobre todo con el ajedrez.
#define HARVEST_PER 5
#define HARVEST_MAX 3
#define HARVEST_FROM_MIN (7 * 60)
// de noche se duerme solo si nadie le apaga la luz (y se despierta por la mañana)
#define NIGHT_SLEEP_MIN (23 * 60)
#define NIGHT_WAKE_MIN (7 * 60)

// Un individuo congelado en la granja: todo lo que es SUYO (especie, genes,
// estado, edad...). Lo del jugador (racha, pokedex, records) no va aqui.
// Se escribe tal cual en la SD (/farm/fNNNN.bin); PET_REC_VER cambia si cambia
// la estructura.
// v2: nacimiento; v3: entrada en granja; v4: evoluciones; v5: mega; v6: habilidades;
// v7: XP; v8: naturaleza real, genes/entrenamiento de HP-AtqE-DefE y objeto; v9: golpes; v10: golpe heredado de la cria (8.15);
// v11: golpes en 16 bits (10.D1).
#define PET_REC_VER 11
struct PetRec {
  uint8_t ver;
  uint8_t shiny, fullness, joy, energy, hygiene, poops, weight;
  int16_t speciesId;
  uint8_t geneAtk, geneDef, geneSpe, trAtk, trDef, trSpe;
  uint8_t nature, careMistakes, bond, sick;  // nature: v2 (en v1 era la baya favorita)
  uint16_t sickMinutes, medals, evoDeclinedLv;
  uint32_t ageMinutes, farDeclinedAge;
  char nick[12];
  uint32_t bornEpoch;  // v2
  uint32_t farmEpoch;  // v3: hora local a la que entro en la granja (0 = no se sabe)
  uint8_t evoCount, evoBoost;  // v4: veces que ha evolucionado; pocion tomada
  uint8_t fruitCnt, fruitDay8;  // frutas de hoy en la granja (dia % 256); antes relleno a 0
  uint32_t megaUntil;  // v5: hora local en que termina la forma mega
  uint8_t supportSel, passiveSel;  // v6: habilidad elegida (STATUS.md C1: 0 = la de la especie, n = efecto n-1)
  uint8_t skillDisc;               // v6: 1 = ya uso el disco de habilidad en el (vale cualquier habilidad)
  uint8_t skillRsv;                // v6: reservado (0); sin relleno sin nombre al final
  uint32_t xp;                     // v7: XP del individuo (docs/battle/XP.md); antes el nivel salia de la edad
  uint8_t natReal;                 // v8: naturaleza real 1..25 (nature.h); 0 = sin tirar (la ficha vieja la recibe al leerse)
  uint8_t geneHp, geneSpA, geneSpD;  // v8: genes 90..110 de HP, AtqEsp y DefEsp; 0 = el del par de antes (Def, Atq, Def)
  uint8_t trHp, trSpA, trSpD;      // v8: entrenamiento 0..100 de HP (todo el HP) y extra de AtqEsp/DefEsp sobre trAtk/trDef
  uint8_t heldItem;                // v8: objeto que lleva (HELD_*, 0 = ninguno)
  uint8_t moves8[4];               // v9: legado 8 bits (leido si ver 9..10)
  uint8_t eggMove8;                // v10: legado 8 bits (leido si ver 10)
  uint8_t eggRsv[3];               // v10: reservado (0)
  uint16_t moves[4];               // v11: indice de BMOVES + 1; 0 = hueco automatico
  uint16_t eggMove;                // v11: golpe heredado en la cria (indice de BMOVES + 1; 0 = ninguno)
  uint16_t moveRsv;                // v11: reservado (0); sin relleno sin nombre al final
};
// la naturaleza real de quien no la tiene (ficha o guardado de antes de la v8): estable, sale de sus genes
static inline uint8_t natRealLegacy(int16_t dex, uint8_t gAtk, uint8_t gDef, uint8_t gSpe, uint32_t born) {
  return natureOfSeed((uint32_t)dex * 131u + gAtk * 17u + gDef * 5u + gSpe + born);
}
#define PET_REC_V1_SIZE offsetof(PetRec, bornEpoch)
#define PET_REC_V2_SIZE offsetof(PetRec, farmEpoch)
#define PET_REC_V3_SIZE offsetof(PetRec, evoCount)
#define PET_REC_V4_SIZE offsetof(PetRec, megaUntil)
#define PET_REC_V5_SIZE offsetof(PetRec, supportSel)
#define PET_REC_V6_SIZE offsetof(PetRec, xp)
#define PET_REC_V7_SIZE offsetof(PetRec, natReal)
#define PET_REC_V8_SIZE offsetof(PetRec, moves8)
#define PET_REC_V9_SIZE offsetof(PetRec, eggMove8)
#define PET_REC_V10_SIZE offsetof(PetRec, moves)
static_assert(PET_REC_V6_SIZE == PET_REC_V5_SIZE + 4, "PetRec v6: 4 bytes mas que la v5");
static_assert(PET_REC_V7_SIZE == PET_REC_V6_SIZE + 4, "PetRec v7: 4 bytes mas que la v6");
static_assert(PET_REC_V8_SIZE == PET_REC_V7_SIZE + 8, "PetRec v8: 8 bytes mas que la v7");
static_assert(PET_REC_V9_SIZE == PET_REC_V8_SIZE + 4, "PetRec v9: 4 bytes mas que la v8");
static_assert(PET_REC_V10_SIZE == PET_REC_V9_SIZE + 4, "PetRec v10: 4 bytes mas que la v9");
static_assert(sizeof(PetRec) == PET_REC_V10_SIZE + 12, "PetRec v11: 12 bytes mas que la v10");

// 8.17: la Bolsa. Un huevo a abrir: un tipo de la mochila (0..EGG_KINDS-1), el de region o el criado
enum : uint8_t { EGGSEL_REGION = 100, EGGSEL_BRED = 101 };
enum : uint8_t { EGGOPEN_OK = 0, EGGOPEN_NONE,  // no queda de ese huevo
                 EGGOPEN_BUSY,                    // despedida en curso o de expedicion
                 EGGOPEN_EGG,                     // el compañero aun es un huevo: no se puede guardar
                 EGGOPEN_NO_SD, EGGOPEN_HAS_ONE,  // sin granja / ya hay uno de su especie alli
                 EGGOPEN_FULL };                  // la granja no admite mas
class Pet;
// lo que hace falta de la granja (la real vive en farm.cpp; los tests ponen una de mentira)
struct FarmPort {
  bool ready;
  int count;
  bool (*put)(Pet &, const PetRec &);
};
// usar un objeto sobre la ficha de uno de la granja (la ficha se cambia; quien llama la graba y luego toca la mochila)
enum : uint8_t { RU_OK = 0, RU_NO_QTY, RU_CANT, RU_MAXED, RU_FRUIT_FULL };
struct RecUse {
  uint8_t res = RU_CANT;
  uint8_t spend = 0;        // 1: gasta uno del objeto usado
  uint8_t give = 0xFF;      // objeto que vuelve a la mochila (el que llevaba), 0xFF = ninguno
};

// Version de una ficha por el largo de su fichero (0 = largo que no es de ninguna).
static inline uint8_t petRecVersionOfSize(size_t n) {
  switch (n) {
    case sizeof(PetRec): return PET_REC_VER;
    case PET_REC_V10_SIZE: return 10;
    case PET_REC_V9_SIZE: return 9;
    case PET_REC_V8_SIZE: return 8;
    case PET_REC_V7_SIZE: return 7;
    case PET_REC_V6_SIZE: return 6;
    case PET_REC_V5_SIZE: return 5;
    case PET_REC_V4_SIZE: return 4;
    case PET_REC_V3_SIZE: return 3;
    case PET_REC_V2_SIZE: return 2;
    case PET_REC_V1_SIZE: return 1;
    default: return 0;
  }
}
// La ficha tal como se graba: siempre con la version actual (una leida como v5 y reescrita saldria
// con el largo actual y ver 5, y la lectura la rechazaria: STATUS.md, revision A1).
static inline PetRec petRecForWrite(const PetRec &r) {
  PetRec cur = r;
  cur.ver = PET_REC_VER;
  return cur;
}
// De los n bytes de un fichero a una PetRec (lo que falta queda en 0): false si el largo no es de
// ninguna version, el byte de version no cuadra con el largo o la especie no existe.
static inline bool petRecFromBytes(const uint8_t *buf, size_t n, PetRec &r) {
  memset(&r, 0, sizeof(r));
  const uint8_t ver = petRecVersionOfSize(n);
  if (!ver) return false;
  memcpy(&r, buf, n);
  if (ver == 9 || ver == 10) {
    for (int i = 0; i < 4; ++i) r.moves[i] = r.moves8[i];
    if (ver == 10) r.eggMove = r.eggMove8;
  }
  return r.ver == ver && r.speciesId >= 1 && r.speciesId <= PET_DEX_MAX;
}

bool recIsMega(const PetRec &r, uint32_t now);
BreedParent breedParentOf(const PetRec &r);  // 7.15: lo que cuenta de uno de la granja para criar (genes resueltos)

// En la granja tambien crece, sano, pero FARM_GROWTH_DIV veces mas despacio que
// criado por el jugador (y sin evolucionar: eso lo ve el jugador al sacarlo).
#define FARM_GROWTH_DIV 10
// edad (minutos) de uno de la granja a la hora local `now`
static inline uint32_t farmAge(uint32_t ageMinutes, uint32_t farmEpoch, uint32_t now) {
  return ageMinutes + ((farmEpoch && now > farmEpoch) ? (now - farmEpoch) / 60 / FARM_GROWTH_DIV : 0);
}
// nivel de un individuo (especie, veces que ha evolucionado y edad en minutos de juego): el
// del compañero y el de la granja. La etapa es la del individuo, no la de la especie: un
// Pikachu o un Snorlax que salen del huevo empiezan en el 1 aunque tengan forma anterior
uint16_t levelOf(int16_t dex, uint8_t evoCount, uint32_t ageMinutes);
// forma anterior de una especie (0 si es la primera): por evolvesTo o por una rama
int16_t prevForm(int16_t dex);
// curva de XP (XPC_*) de la linea de una especie: por la rareza de su forma basica
uint8_t xpCurveOfDex(int16_t dex);
// primera edad con ese nivel (UINT32_MAX si no llega en 60 dias). Solo lo usa la migracion de la edad al XP
uint32_t ageForLevel(int16_t dex, uint8_t evoCount, uint16_t level);

// una pagina del album de recuerdos: como acabo cada compañero (SD /memoir.bin)
#define MEM_REC_VER 1
struct MemRec {
  uint8_t ver, endType, shiny, bond;  // endType: CER_FAREWELL / RUNAWAY / RELEASE / COLLECT
  int16_t speciesId;
  uint16_t level, medals;
  uint32_t bornEpoch, endEpoch;        // hora local; 0 = no se sabe
  char nick[12];
};

enum PetMood : uint8_t { MOOD_HAPPY, MOOD_SAD, MOOD_EATING, MOOD_SLEEPING };
enum : uint8_t { FOOD_BERRY = 0, FOOD_CANDY, FOOD_PILL };

// medallas del individuo (bitmask). El bit 3 era la de la baya favorita, que
// ya no existe: no se reutiliza, para que una ficha guardada antes (NVS o
// granja) no aparezca con una medalla nueva que no gano; se borra al cargar.
enum : uint16_t {
  MED_LV10 = 1 << 0, MED_LV20 = 1 << 1, MED_LV30 = 1 << 2,  // 20 y 30: antes 25 y 50 (nivel a 1/h)
  MED_RETIRED = 1 << 3, MED_STREAK7 = 1 << 4, MED_BOND = 1 << 5,
  MED_FINAL = 1 << 6, MED_FIT = 1 << 7,
  MED_CURED = 1 << 8,      // curado con medicina
  MED_SHINY = 1 << 9,      // compañero shiny
  MED_LEGEND = 1 << 10,    // compañero legendario
  MED_STRONG = 1 << 11,    // entrenamiento de fuerza (pociones) >= MED_TRAIN_MIN
  MED_SWIFT = 1 << 12,     // entrenamiento de velocidad (pociones) >= MED_TRAIN_MIN
  MED_STREAK30 = 1 << 13,  // racha de 30 dias
  MED_CHESS = 1 << 14,     // victoria de ajedrez sincronizada con el de compañero
  MED_RECORD = 1 << 15,    // record de ajedrez (rating, tacticas o rush) con el de compañero
};
#define MED_COUNT 15       // en la ficha (sin la retirada)
#define MED_TRAIN_MIN 50
// medalla i de la ficha (0..MED_COUNT-1) -> su bit (se salta el retirado)
static inline uint16_t medalBit(int i) { return (uint16_t)(1u << (i < 3 ? i : i + 1)); }

class Pet {
public:
  // Estadisticas 0..100
  uint8_t fullness = 80;  // comida
  uint8_t joy = 80;       // felicidad
  uint8_t energy = 80;    // energia
  uint8_t hygiene = 100;  // limpieza
  uint8_t poops = 0;      // cacas en pantalla (max 3)
  uint8_t weight = 0;     // 0-100: las chuches engordan, con el tiempo se quema
  // genes (90-110%, se tiran al eclosionar) y entrenamiento (0-100)
  uint8_t geneAtk = 100, geneDef = 100, geneSpe = 100;
  // v8 (D5, D6): naturaleza real (nature.h, 1..25), genes y entrenamiento de HP/AtqEsp/DefEsp (0 = el par de antes) y objeto
  uint8_t natReal = 0, geneHp = 0, geneSpA = 0, geneSpD = 0, trHp = 0, trSpA = 0, trSpD = 0, heldItem = 0;
  uint8_t trAtk = 0, trDef = 0, trSpe = 0;
  bool shiny = false;       // variante de color rara (se sortea en el huevo)
  uint32_t ageMinutes = 0;
  int16_t speciesId = -1;      // numero de Pokedex (1-PET_DEX_MAX), -1 = huevo
  int16_t prevSpeciesId = -1;  // para la animacion de evolucion
  uint8_t careMistakes = 0;   // descuidos: cada uno retrasa la evolucion 1 nivel
  bool sleeping = false;
  // enfermedad: sale con mal cuidado (cacas, sobrepeso, alguna necesidad
  // muy baja) y se cura con una medicina. Sin curar, cada SICK_MISTAKE_MIN
  // despierto cuenta como un descuido.
  bool sick = false;
  uint16_t sickMinutes = 0;
  // granja: especies guardadas en ella (las rellena el sketch al leer la SD).
  // Ni salen de un huevo ni son destino de evolucion mientras esten ahi.
  uint8_t farmReg[PET_DEX_BYTES] = { 0 };
  // favoritos (issue #17, el corazon de la ficha de la granja): por especie y del jugador, asi
  // siguen aunque entre y salga de la granja. Salen primero al elegir (gimnasios, ocio)
  uint8_t favReg[PET_DEX_BYTES] = { 0 };
  bool fromFarm = false;  // el compañero actual es uno de la granja (sacado)
  // sin compañero: tras un final no sale huevo solo; hay que abrir uno de la
  // mochila (o sacar uno de la granja). speciesId sigue en -1, asi que isEgg()
  // es true y todas las acciones quedan bloqueadas como con el huevo.
  bool vacant = false;
  int32_t points = START_POINTS;
  uint16_t bag[ITEM_COUNT] = { 0 };
  uint16_t regionDone = 0;    // regiones con la pokedex completa (bit r, orden de regions.h)
  bool easyRegions = false;   // regiones faciles (casilla del portal Wi-Fi): setEasyRegions
  uint16_t regionEggs = 0;    // huevos legendarios shiny de region sin abrir (bit r)
  uint8_t regionJustDone = 0; // region recien completada + 1 (para celebrarlo)
  uint32_t bornEpoch = 0;     // hora local a la que salio del huevo (0 = no se sabe)
  // pasos de hoy (del jugador) y lo que ya se dio por ellos
  uint32_t stepsToday = 0, stepsDay = 0;
  uint8_t stepPts = 0;
  bool stepJoy = false;
  uint8_t nature = NAT_EASY;  // del individuo
  uint8_t evoCount = 0;       // veces que ha evolucionado este individuo
  bool evoBoost = false;      // tomo la pocion de evolucion: puede evolucionar ya
  uint8_t accOwned = 0;       // complementos comprados (bit ACC_*)
  uint8_t accWorn = 0;        // el que lleva puesto + 1 (0 = ninguno)
  bool autoSlept = false;     // se durmio solo de noche (se despierta solo por la mañana)
  uint32_t harvestDay = 0;    // ultimo dia de cosecha de la granja
  // de por vida (del jugador), para la pagina de estadisticas
  uint16_t raisedCount = 0;   // compañeros nacidos
  uint32_t stepsTotal = 0;    // pasos de siempre
  // ocio (fun.ino): huerto (hora a la que se planto cada parcela, 0 = vacia; regada: bit p),
  // expedicion (hora de vuelta y quien fue), frutas de hoy del compañero y el ajedrez de hoy
  uint32_t plotAt[GARDEN_PLOTS] = {};
  uint8_t plotWet = 0;
  uint32_t questEnd = 0;
  int16_t questDex = 0;
  uint16_t fruitDay = 0;
  uint8_t fruitCnt = 0;
  // Lazer nuevo (lazer.h): semilla de la suerte del dia (NVS "lseed", sorteada una vez), dia (today() % 65536) en que
  // se hizo cada una de Dojo/Quiz/Cocina/Safari, hora local de las ultimas capturas del Safari y la comida lista
  uint32_t luckSeed = 0;
  uint16_t lzDay[4] = {};
  uint32_t lzSaf[2] = {};
  uint8_t mealKind = 0, mealPct = 0;       // comida de la cocina para la proxima lucha (kind 0 = ninguna)
  uint32_t funFinds = 0;                   // cosas sacadas del ocio, de siempre (estadisticas)
  PtsWeek ptNow = {}, ptLast = {};         // libro de puntos: esta semana y la anterior
  uint16_t hockeyDay = 0, hockeyMin = 0;   // hockey: dia y minutos de hoy
  uint8_t hockeyPts = 0;                   // y los puntos ya dados hoy por ellos
  uint16_t rewardDay = 0;                  // premio de casa: dia
  uint8_t rewardPts = 0;                   // y los puntos ya dados ese dia (se queda en 255)
  bool ptReport = false;                   // hay resumen de la semana pasada por enseñar
  // para la animacion: que comio la ultima vez (FOOD_*) y cuantas veces ha jugado
  uint8_t lastFood = 0;
  uint16_t playSeq = 0;
  uint32_t lastSeenEpoch = 0;   // ultima hora RTC vista (para progresion offline)
  uint8_t ceremony = CER_NONE;  // despedida/escapada/liberacion en curso
  uint8_t lastEnd = CER_NONE;   // como acabo la anterior (afecta al huevo)
  // Pokedex en bits. Crece sin migracion: getBytes() de un blob guardado mas
  // corto (los 19 bytes de cuando habia 151) lo copia y deja el resto a 0.
  uint8_t dexReg[PET_DEX_BYTES] = { 0 };       // pokedex de criados
  uint8_t dexShinyReg[PET_DEX_BYTES] = { 0 };  // criados en version shiny
  // racha de cuidado diario (del jugador: persiste entre crianzas)
  uint16_t streak = 0, bestStreak = 0;
  uint32_t lastCareDay = 0;
  // vinculo (del bicho: sube lento con cuidado, se resetea al nacer otro)
  uint8_t bond = 0;
  char nick[12] = "";    // apodo (vacio = nombre de especie)
  // medallas: del individuo + contador acumulado entre todas las crianzas
  uint16_t medals = 0, totalMedals = 0;
  uint16_t newMedal = 0;   // recien conseguida(s), para celebrar
  uint16_t lastMilestone = 0;  // hito de racha ya celebrado

  void begin();                 // carga estado de NVS (o crea el primer huevo)
  void update(uint32_t nowMs);  // llamar en cada loop()

  // Acciones (botones tactiles)
  void feed();              // baya (la unica comida gratis)
  void feedCandy();
  void giveMedicine();  // cura la enfermedad con una de la mochila (sana: no gasta)
  bool buy(uint8_t item);      // paga y lo mete en la mochila
  uint8_t battleKit = 0;         // KIT_*: lo que lleva a la proxima lucha manual (Luchar ya / gimnasio); se gasta al empezarla
  bool useVitamin(uint8_t item);   // ITEM_VIT_*: +VITAMIN_GAIN al entrenamiento de HP/AtqEsp/DefEsp
  bool toggleHeld(uint8_t item);   // ITEM_HELD_*: se pone (la gasta de la mochila; el que llevaba vuelve a ella) o se quita (vuelve)
  bool toggleKit(uint8_t item);    // ITEM_BERRY_* / ITEM_X_ATTACK: va (o no) a la proxima lucha manual
  void returnBattleKit(uint8_t kit);  // la lucha no llego a hacerse: vuelve a la mochila y a la marca
  uint8_t takeBattleKit();         // los KIT_* que llevaba y hay en la mochila: los gasta y apaga la marca
  bool usePotion(uint8_t item);  // ITEM_POTION_STR / _SPD / _END: +POTION_GAIN
  bool useMint();                // otro caracter al azar, nunca el mismo (dormido tambien vale)
  bool useShinyCandy();          // sale shiny ya (y en la pokedex shiny); no si ya lo es
  bool hatchEgg(uint8_t kind);   // sin compañero: abre un huevo de la mochila
  bool hatchRegionEgg();         // sin compañero: abre un huevo de region (el de la region mas baja)
  // 8.17: abrir un huevo a cualquier hora. Con compañero, este va a la granja y el huevo pasa a ser el nuevo.
  // eggOpenCheck no toca nada (la Bolsa lo usa antes de pedir confirmacion); openEggAnywhere hace el cambio.
  uint8_t eggOpenCheck(uint8_t sel, const FarmPort &fp) const;
  uint8_t openEggAnywhere(uint8_t sel, const FarmPort &fp);
  uint16_t eggQty(uint8_t sel) const;  // cuantos hay de ese huevo (EGGSEL_*)
  // pocion de evolucion: si aun le falta tiempo para evolucionar, ya puede. No
  // se gasta si no sirve (no evoluciona, ya puede, o ya la tomo)
  bool useEvoPotion();
  uint16_t evoLevelNeeded() const;  // nivel (por XP) para la siguiente evolucion; 0 si es forma final
  bool showRegionDone() const { return timeLeft(regionUntil) > 0; }
  void dbgRegionBanner(int r) { regionJustDone = r + 1; regionUntil = millis() + 6000; }  // consola REGTEST
  void checkRegionOf(int16_t dex);  // ¿completa su region? (al registrar; la consola REGTEST)
  // Las regiones se abren en orden: la siguiente cuando estan registradas todas
  // las que pueden salir de un huevo (comunes y raras) de la anterior, o, con las
  // regiones faciles, EASY_REGION_REG especies cualesquiera de ella (issue #13). Los
  // huevos solo traen especies de las regiones abiertas.
  bool regionHatchDone(int r) const;
  uint8_t unlockedRegions() const;  // 1..REGION_COUNT (la 0 siempre esta abierta)
  void setEasyRegions(bool on);     // al quitarlas, lo que ya estaba abierto sigue abierto
  void setWeather(uint8_t pw) { weather = pw; }
  int8_t weatherFeel() const;  // +1 le gusta el tiempo, -1 no (o tiene frio), 0 le da igual
  bool feelsCold() const { return weather == PW_SNOW && weatherFeel() < 0; }
  void addSteps(uint32_t n);   // pasos nuevos (0: solo cambia de dia si toca)
  // pasos de hoy segun el movil: cuentan solo los que pasen de los de la placa
  void phoneSteps(uint32_t n);
  bool takeStepBonus();        // acaba de llegar a los diez mil: true una vez, para enseñarlo
  // megaevolucion: gasta una piedra (MEGA_OK) o dice por que no (MEGA_*, sin gastarla)
  uint8_t useMegaStone();
  bool canMega() const;  // el compañero tiene megaevolucion (si no, la piedra sale apagada)
  bool isMega() const { return megaUntil && lastSeenEpoch < megaUntil; }
  bool takeMegaChange(bool &on);  // empezo (on) o acabo la megaevolucion: una vez, para enseñarlo
  bool grantSportsStone();        // premio de una prueba ganada: una piedra, como mucho una al dia
  uint8_t grassReady() const;      // el premio de la hierba que hay ahora (GRASS_*), el de mas valor
  // gimnasios (gym.h): 8 por region, en orden, solo en regiones abiertas, un intento al dia
  // cada uno; la liga de la region con las 8 medallas
  bool hasBadge(uint8_t region, uint8_t gym) const { return region < 9 && gym < 8 && (badges[region] >> gym) & 1; }
  uint8_t badgeCount(uint8_t region) const { return region < 9 ? __builtin_popcount(badges[region]) : 0; }
  uint16_t totalBadges() const;
  uint8_t leagueTitles() const;  // ligas ganadas (estadisticas)
  bool gymOpen(uint8_t region, uint8_t gym) const;
  bool startGym(uint8_t region, uint8_t gym);          // gasta el intento de hoy (false: no se puede)
  bool winGym(uint8_t region, uint8_t gym, uint8_t &item);  // medalla nueva (y regalo en item, o 0xFF)
  bool gymTriedToday(uint8_t r, uint8_t k) const { return r < 9 && k < 8 && gymTry[r * 8 + k] == (uint16_t)today(); }
  bool leagueTriedToday(uint8_t r) const { return r < 9 && leagueTry[r] == (uint16_t)today(); }
  bool leagueOpen(uint8_t region) const { return region < unlockedRegions() && badgeCount(region) == 8; }
  bool leagueChampion(uint8_t region) const { return region < 9 && (leagueWon >> region) & 1; }
  bool startLeague(uint8_t region);
  void setLeagueWon(uint16_t v) { leagueWon = v; }  // para las pruebas (un save antiguo)
  bool leagueCharmGiven() const { return leagueWon & LEAGUE_CHARM_BIT; }  // la Copa ya dio el amuleto
  bool eggIsShiny() const { return eggShiny; }  // el huevo de ahora saldra shiny
  // 7.14 premio de lider (reward.h): un bit por lider (72 gimnasios, 36 alto mando, 9 campeones), NVS "rwd"
  bool rewardGiven(uint8_t idx) const { return idx < PET_REWARD_COUNT && (rewardDone[idx >> 3] >> (idx & 7)) & 1; }
  uint8_t rewardCountGiven() const;  // cuantos ya entregados
  // entrega 1 `item` a la mochila la primera vez que se llama con ese idx; devuelve el objeto, o 0xFF si ya se
  // entrego antes / idx o item fuera de rango (nunca da dos veces)
  uint8_t claimReward(uint8_t idx, uint8_t item);
  // 7.15 criacion en la granja (breed.h; NVS "brd" y "ebr"): 2 de la granja, 12 h, 1 huevo que hereda natureza y 3 genes
  uint8_t breedStart(const PetRec &a, const PetRec &b);  // BREED_*; guarda ya
  bool breedActive() const { return breed.active; }
  uint32_t breedRemainingSec() const { return breedRemaining(breed, lastSeenEpoch); }
  bool breedIsParentOf(int16_t dex) const { return dex > 0 && breedIsParent(breed, (uint16_t)dex); }  // marcado: uno de los 2 padres
  bool breedPairUsed(int16_t d1, int16_t d2) const { return d1 > 0 && d2 > 0 && lastSeenEpoch && breedPairUsedToday(breed, (uint16_t)d1, (uint16_t)d2, lastSeenEpoch / 86400); }
  uint8_t breedEggCount() const { return breed.stockN; }  // huevos criados esperando (se abren sin compañero)
  const BreedState &breedState() const { return breed; }
  bool hatchBredEgg();           // sin compañero: abre el huevo criado mas antiguo (con lo heredado)
  bool takeBreedEvent();         // acaba de llegar un huevo criado: true una vez, para enseñarlo
  bool eggIsBred() const { return eggInh.dex != 0; }  // el huevo de ahora trae natureza y genes heredados
  void breedUpdate();            // pasadas las 12 h, el huevo llega al stock (lo llaman tick y syncClock)
  // Copa ganada (repetible): un premio sorteado (battle_menu.h) en item (0xFF = la mochila estaba llena)
  bool winLeague(uint8_t region, uint32_t rnd, uint8_t &item);
  uint8_t collectGrass(GrassPrize &g);  // lo coge: a la mochila; devuelve cual era (GRASS_NONE: nada)
  uint32_t megaUntil = 0;         // epoch en que vuelve a su forma (0 = no es mega)
  uint8_t supportSel = 0, passiveSel = 0;  // habilidad elegida (STATUS.md C1: 0 = la de la especie)
  uint16_t moves[4] = {0, 0, 0, 0};  // indice de BMOVES + 1; los cuatro a 0 dejan el conjunto automatico
  uint16_t eggMove = 0;            // 8.15: golpe heredado de la cria (indice de BMOVES + 1; 0 = ninguno; NVS mwx): vale como elegible aunque no lo aprenda por nivel
  bool skillDisc = false;         // uso el disco de habilidad: vale cualquier habilidad (NVS sksup, skpas, skdsc)
  bool takeMemoir(MemRec &r);  // el ultimo final, una vez, para guardarlo en el album
  bool buyAccessory(uint8_t a);   // paga y lo guarda (ya comprado: false)
  void wearAccessory(uint8_t a);  // ponerselo; si ya lo llevaba, quitarselo
  // cada pocos segundos: minuto del dia local y si lleva rato sin que lo toquen
  void nightCheck(int minuteOfDay, bool idle);
  // cosecha de hoy (una vez al dia, desde las 7): pts y item (0xFF = ninguno);
  // true si trajeron algo
  bool farmHarvest(int farmCount, uint8_t &pts, uint8_t &item);
  static bool isNightMinute(int m) { return m >= NIGHT_SLEEP_MIN || m < NIGHT_WAKE_MIN; }
  void addPoints(int32_t n);              // puntos de otra cosa (consola...): al libro como PT_OTHER
  void earn(int32_t n, uint8_t src);      // gana puntos y lo apunta en el libro (PT_STEPS, PT_REWARD...)
  void ptRoll();                          // cambia de semana en el libro si toca
  uint8_t hockey(uint16_t min);           // minutos de practica de hockey: los puntos que da ahora
  uint8_t reward(uint8_t pts);            // premio de casa (Atajo de un padre): los puntos que da de verdad
  // ocio (fun.ino / fun.h)
  uint8_t luck() const;                 // LUCK_*: la suerte de hoy (luck.h)
  bool spend(uint16_t pts);             // paga (false: no llega)
  void give(uint8_t item, uint16_t n);  // a la mochila (los fragmentos se juntan en piedras)
  uint8_t eatFruit(uint8_t item);       // FRUIT_*: subio / solo lleno (tope del dia) / ya al maximo
  bool eatFish();
  bool usePearl();
  void funDone();                       // el compañero hizo algo del ocio: cansa un poco y alegra
  bool questAway() const {              // el compañero esta de expedicion
    return questEnd && questDex == speciesId && !vacant && lastSeenEpoch < questEnd;
  }
  uint16_t dayNow() const { return (uint16_t)today(); }
  uint32_t dayFull() const { return today(); }  // dia local completo (0 = sin reloj), para el Lazer

  // stats de combate: base real de gen 1 x genes + nivel + entrenamiento
  uint16_t atkStat() const;
  uint16_t defStat() const;
  uint16_t speStat() const;
  // efecto de cada capacidad, en %
  uint8_t staminaPct() const { return trAtk / 2; }
  uint8_t vitalityPct() const { return trSpe / 2; }
  uint8_t resistPct() const { return (uint8_t)(trDef * 6 / 10); }
  void play();
  void sportsDone(bool won);  // acabo una prueba deportiva: cansa un poco y alegra (mas si gana)
  void toggleLight();  // dormir / despertar
  // pantalla apagada con el boton PWR: se duerme; al encenderla despierta, pero
  // solo si se durmio por eso (si ya dormia, sigue dormido)
  void screenNap(bool screenOff);
  void clean();
  void caress();  // tocar al bicho
  void stroke();  // acariciarlo (pasar el dedo de un lado a otro): le gusta mas
  void pester();  // demasiadas cosquillas: se agobia un poco
  // lo que hace solo (vida propia): una siesta corta le da algo de energia y
  // jugar solo algo de animo
  void selfRest();
  void selfPlay();
  // se tomo una medicina de la mochila el solo: true una vez, para enseñarlo
  bool takeSelfMed();
  // el sketch: con USB y sin atenderlo un rato, se cuida solo (hasta la mitad)
  void setGuardian(bool on) { guardian = on; }
  void eggTap();  // tocar el huevo: 3 toques y eclosiona
  void newEgg(uint8_t kind = EGG_COMMON);  // huevo nuevo (el primero: eleccion de inicial)
  void release();  // soltar (pulsacion larga + confirmar)
  void syncClock(uint32_t nowEpoch);  // aplica el tiempo transcurrido apagado
  void setClock(uint32_t nowEpoch);   // fija la hora sin aplicar progresion
  void startFarewell();  // tambien usable desde la consola serie (BYE)
  void startRunaway();   // tambien usable desde la consola serie (RUN)
  void startCollect();   // se va a la granja (el sketch ya guardo su PetRec)
  void exportRec(PetRec &r) const;   // el individuo actual, para guardarlo
  void importRec(const PetRec &r);   // sacar uno de la granja como compañero
  // registra una especie en la pokedex: uno que no es el compañero (intercambio), con su shiny
  void registerSpecies(int16_t dex, bool sh);
  // la granja recien leida de la SD (farmReg; farmShiny: las shiny, bit por especie): una copia
  // restaurada puede ser mas vieja que ella. Sus especies entran en la Pokedex y un huevo que
  // traia una de ellas cambia de especie. Una partida recien empezada no se toca
  void farmLoaded(const uint8_t *farmShiny);
  bool inFarm(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (farmReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  bool isFav(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (favReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  void setFav(int16_t dex, bool on);  // pone o quita el corazon (se guarda cuando toque)

  bool isEgg() const { return speciesId < 0; }
  // ¿se puede sacar a uno de la granja? Con un huevo no; sin compañero (hueco, tras una
  // despedida) si: es una de las dos salidas del hueco
  bool canTakeFromFarm() const { return vacant || !isEgg(); }
  uint8_t eggCracks() const { return eggTaps; }
  bool eating() const { return timeLeft(eatUntil) > 0; }
  bool showHeart() const { return timeLeft(heartUntil) > 0; }
  bool evolving() const { return timeLeft(evolveUntil) > 0; }
  void endEvolveFx() { evolveUntil = 0; }  // 8.21: la escena propia (evo_scene.ino) ya hizo la animacion
  void previewEvolveFx(uint32_t nowMs) { evolveUntil = nowMs + EVOLVE_ANIM_MS; }  // solo para ver la animacion (consola FXTEST 3)
  float evolveT() const {     // progreso de la animacion de evolucion 0..1
    return 1.0f - (float)timeLeft(evolveUntil) / (float)EVOLVE_ANIM_MS;
  }
  bool canEvolveNow() const;  // condiciones de evolucion cumplidas (lista)
  uint8_t evoWhy() const;     // con EVO_COND: EW_CLOCK / EW_DAY / EW_NIGHT / EW_BOND (evo_cond.h)
  int evoHour() const { return lastSeenEpoch ? (int)((lastSeenEpoch / 3600) % 24) : -1; }  // hora local; -1 = sin RTC
  // piedra (STONE_*) sobre el companero: evoluciona al momento. 0 = hecho; 1 no hace nada / 2 su forma esta en la granja / 3 ahora no
  uint8_t useStone(uint8_t stone);
  uint8_t evoBlock() const;   // EVO_OK o por que no puede evolucionar ahora (la ficha lo dice)
  void evolveTo(int16_t to);  // la transformacion, sea por nivel o por piedra
  void evolve();              // dispara la transformacion (la llama un toque del usuario)
  bool canFarewellNow() const;  // forma final + nivel 50: lista para despedirse (boton)
  bool canRunawayNow() const;   // abandono total 1h: lista para escaparse (boton triste)
  // el usuario decide en un dialogo; "mantener/quedaros" pospone y re-ofrece luego
  bool wantEvolveButton() const { return canEvolveNow() && level() > evoDeclinedLv; }
  bool wantFarewellButton() const { return canFarewellNow() && ageMinutes >= farDeclinedAge; }
  void declineEvolve() { evoDeclinedLv = level(); }              // re-ofrece al subir de nivel
  void declineFarewell() { farDeclinedAge = ageMinutes + 1440; } // re-ofrece dentro de 1 dia
  // primera partida: el jugador elige inicial (Bulbasaur/Charmander/Squirtle)
  bool awaitingStarter() const { return starterPick; }
  void chooseStarter(int16_t dex) { eggTarget = dex; starterPick = false; save(); }
  void factoryReset() { prefs.clear(); }  // borra la NVS (test: comando serie WIPE)
  void dbgRunawayReady() { fullness = joy = energy = hygiene = 0; neglectTicks = RUNAWAY_TICKS; }  // test
  void dbgHeal() {  // consola HEAL: todo al maximo
    fullness = joy = energy = hygiene = 100;
    poops = 0;
    sick = false;
    sickMinutes = 0;
    neglectTicks = 0;
    save();
  }
  void dbgSetMistakes(uint8_t n) { careMistakes = n; save(); }  // consola MISTAKES n
  void dbgSetBond(uint8_t n) { bond = n > 100 ? 100 : n; save(); }  // consola BOND n
  void dbgNeeds(int f, int j, int e, int h) {  // consola NEEDS
    fullness = clamp100(f); joy = clamp100(j); energy = clamp100(e); hygiene = clamp100(h);
    save();
  }
  // el nivel sale del XP (docs/battle/XP.md), en la curva de su linea; un huevo es nivel 1
  uint16_t level() const { return isEgg() ? 1 : xpLevelOf(xpCurveOfDex(speciesId), xp); }
  // el nivel que tendria por la regla de antes (edad): solo para pasar un guardado viejo al XP
  uint16_t legacyLevel() const {
    uint16_t lv = levelOf(speciesId, evoCount, ageMinutes);
    return lv < lvFloor ? lvFloor : lv;
  }
  uint32_t xp = 0;  // XP total del individuo (se guarda)
  void addXp(uint32_t gain) { if (!isEgg()) xp = xpAdd(xpCurveOfDex(speciesId), xp, gain); }
  void levelSpan(uint32_t &into, uint32_t &span) const;  // XP ya ganado dentro del nivel y lo que cuesta el nivel (0, 0 en el maximo)
  bool isRegistered(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (dexReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  bool isShinyRegistered(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (dexShinyReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  uint16_t registeredCount() const;
  bool lineHasUnregistered(int16_t base) const;
  uint8_t eggRarity() const;       // rareza del huevo actual (sin revelar especie)
  int16_t pickEggSpecies(uint8_t kind = EGG_COMMON);  // publica para simular tiradas (EGGS)
  uint8_t lowestStat() const { return min(min(fullness, joy), min(energy, hygiene)); }
  PetMood mood() const;
  // progreso de la ceremonia de despedida/escapada, 0..1 (para animarla)
  float ceremonyT() const {
    if (ceremony == CER_NONE) return 0.0f;
    return 1.0f - (float)timeLeft(ceremonyUntil) / (float)CEREMONY_MS;
  }

  // racha / vinculo / medallas / nombre
  void rename(const char *name);
  bool hasMedal(uint16_t m) const { return medals & m; }
  bool showMedal() const { return timeLeft(medalUntil) > 0; }
  bool showMilestone() const { return timeLeft(milestoneUntil) > 0; }
  int careBonus() const;  // mejora del huevo por racha + vinculo

  // guardado periodico diferido: tick() marca pendiente y el loop lo vuelca
  // cuando la pantalla esta atenuada/apagada (la escritura a flash congela
  // ~1s ambos cores: asi no se ve ni corta el tactil)
  bool savePending() const { return pendingSave; }
  void markDirty() { pendingSave = true; }  // cambiado desde fuera (ocio): guardar cuando toque
  // ultima hora real persistida; sirve para resembrar un RTC que perdio la hora
  uint32_t savedEpoch() { return prefs.getUInt("seen", 0); }
  void flushSave();

private:
  Preferences prefs;
  uint32_t lastTick = 0;
  uint32_t eatUntil = 0;
  uint32_t heartUntil = 0;
  uint32_t evolveUntil = 0;
  int16_t eggTarget = 1;       // dex oculto que saldra del huevo
  bool eggShiny = false;       // sorpresa sorteada al crear el huevo
  uint8_t eggTaps = 0;
  uint8_t mistakeCooldown = 0;
  uint8_t ticksSinceSave = 0;
  bool pendingSave = false;     // guardado periodico pendiente de volcar
  bool napping = false;         // dormido por apagar la pantalla (screenNap)
  uint16_t evoDeclinedLv = 0;   // "mantener forma": no ofrecer evolucion hasta subir de nivel
  uint32_t farDeclinedAge = 0;  // "quedaros juntos": no ofrecer despedida hasta esta edad
  bool starterPick = false;     // primera partida: esperando que el jugador elija inicial
  uint8_t neglectTicks = 0;
  uint16_t goodTicks = 0;  // racha bien cuidado: forja la DEF (se guarda)
  uint16_t lvFloor = 0;    // nivel al evolucionar por ultima vez: el nivel no baja de ahi (se guarda)
  uint8_t regionsOpen = 1; // regiones abiertas al quitar las faciles: no se vuelven a cerrar (se guarda)
  void forgeEndurance();   // un minuto mas de racha (o se rompe si algo baja de 40)
  uint32_t ceremonyUntil = 0;
  uint8_t bondToday = 0;       // tope diario de subida de vinculo
  uint32_t medalUntil = 0;     // celebracion de medalla en pantalla
  uint32_t milestoneUntil = 0; // celebracion de hito de racha
  uint32_t regionUntil = 0;    // celebracion de region completada
  bool selfMed = false;        // se curo solo con una de la mochila
  bool stepBonus = false;      // premio de los diez mil pasos, sin enseñar aun
  uint8_t megaEvent = 0;       // 1 empezo la megaevolucion, 2 acabo (sin enseñar aun)
  uint32_t stoneDay = 0;       // dia (today()) de la ultima piedra ganada en las pruebas
  uint32_t grassDay = 0, grassWeek = 0, grassMonth = 0;  // ultimo premio de la hierba cogido de cada clase
  uint8_t badges[9] = {};       // medallas de gimnasio: un bit por gimnasio de cada region
  uint8_t rewardDone[PET_REWARD_BYTES] = {};  // 7.14: premios de lider ya entregados (bit idx de reward.h)
  BreedState breed = {};        // 7.15: criacion activa, huevos criados esperando y limite por pareja (NVS "brd")
  BredEgg eggInh = {};          // 7.15: lo heredado por el huevo de ahora (dex 0 = huevo comun; NVS "ebr")
  bool breedEv = false;         // llego un huevo criado, sin enseñar aun
  uint16_t leagueWon = 0;       // ligas ganadas: un bit por region (0..8); LEAGUE_CHARM_BIT: la Copa ya dio el amuleto
  uint16_t gymTry[72] = {};     // dia (today()) del ultimo intento en cada gimnasio
  uint16_t leagueTry[9] = {};
  bool guardian = false;       // se cuida solo (ver setGuardian); asi no enferma
  void autoCare();
  uint8_t weather = PW_NONE;
  bool memoPending = false;
  MemRec memo;
  void noteEnding(uint8_t how);  // apunta el final para el album

  uint32_t today() const { return lastSeenEpoch ? lastSeenEpoch / 86400 : 0; }
  void registerCare();   // primer cuidado del dia: racha + vinculo
  void becomeVacant();   // tras un final: sin compañero hasta abrir un huevo
  void addBond(uint8_t amt);
  void checkMedals(uint16_t earned = 0);  // earned: medallas de un suceso (curar, ajedrez)
  void tick();
  void hatch();
  void registerSpecies(int16_t dex);
  void save();
  void load();
  void migrateRewards();
  static uint8_t clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
};

// 8.17: un objeto de la Bolsa sobre la ficha de uno de la granja. Vale: frutas (la dorada incluida), vitaminas, objetos
// que se llevan y menta. No toca la mochila ni la SD: devuelve cuanto gastar y que objeto vuelve (ver RecUse)
RecUse recUseItem(const Pet &p, PetRec &r, uint8_t item, uint16_t today);
// ¿lo acepta uno de la granja? (la Bolsa solo le ofrece estos)
bool bagFarmAccepts(uint8_t item);

// a que evoluciona uno de la granja (XP.md): un destino libre, prefiriendo el que falte en la pokedex; 0 = ninguno
int16_t evoPickTarget(const Pet &p, int16_t dex, uint8_t bond);
// 8.21: ¿la especie evoluciona por nivel (no solo con piedra)? Sirve al icono de evolucion de la granja
bool evoByLevel(int16_t dex);

// listas de elegir (gimnasios, ocio): el candidato i es de la especie dex[i]. Deja en
// order[0..n-1] los indices de los candidatos, los favoritos primero y cada grupo en su
// orden; devuelve n
int favFirst(const Pet &p, const int16_t *dex, int n, int *order);

// DEMO: deja una partida de ejemplo para las capturas (la consola real no tiene nada equivalente):
// elige a Charmander, lo cria hasta nivel 25 y llena la granja con cuatro mas, que son los que
// hacen falta para el equipo de los gimnasios. Solo usa la API publica del juego (pet.h, farm.h).
#include <Arduino.h>
#include "farm.h"
#include "pet.h"
#include "sim.h"
#include "walltime.h"

extern Pet pet;
uint32_t rtcEpoch();

static void farmAddMon(int16_t dex, uint16_t level, uint8_t evo) {
  PetRec r;
  memset(&r, 0, sizeof r);
  r.ver = PET_REC_VER;
  r.speciesId = dex;
  r.fullness = r.joy = r.energy = r.hygiene = 80;
  r.geneAtk = 96; r.geneDef = 100; r.geneSpe = 104;
  r.nature = 0;
  r.bond = 40;
  r.evoCount = evo;
  r.ageMinutes = ageForLevel(dex, evo, level);
  r.bornEpoch = rtcEpoch();
  r.farmEpoch = rtcEpoch();
  farmPut(pet, r);
}

void simDemo() {
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  for (int i = 0; i < 3 && pet.isEgg(); i++) pet.eggTap();
  if (!pet.isEgg()) {
    uint32_t a = ageForLevel(pet.speciesId, pet.evoCount, 25);
    if (a != UINT32_MAX) pet.ageMinutes = a;
    pet.bond = 60;
  }
  if (farmCount() < 4) {
    farmAddMon(25, 22, 1);   // Pikachu
    farmAddMon(74, 20, 0);   // Geodude
    farmAddMon(133, 18, 0);  // Eevee
    farmAddMon(95, 24, 0);   // Onix
  }
  Serial.printf("demo: companero=%d granja=%d\n", pet.speciesId, farmCount());
}

#pragma once
#include <Arduino.h>
#include "pet.h"

// Granja: los compañeros guardados en la SD (alli siguen creciendo, sanos y a
// 1/FARM_GROWTH_DIV de velocidad, sin evolucionar). Un fichero por
// individuo, /farm/fNNNN.bin con su PetRec, nombrado por especie: como no puede
// haber dos de la misma especie, el nombre ya garantiza que no se repiten.
// Sin SD no hay granja (farmReady() false).

struct FarmEntry {
  int16_t speciesId;
  bool shiny;
  uint32_t ageMinutes, farmEpoch;  // edad al entrar y cuando entro (crece alli, ver farmAge)
  char nick[12];
  uint8_t evoCount;  // veces que ha evolucionado
  uint32_t xp;       // XP total (el nivel sale de aqui, en la curva de su linea; docs/battle/XP.md)
};
// nivel de uno de la granja: el de su XP (en la granja ya no sube solo: gana XP luchando en el equipo)
static inline uint16_t farmLevel(const FarmEntry &e, uint32_t /*now*/ = 0) {
  return xpLevelOf(xpCurveOfDex(e.speciesId), e.xp);
}

bool farmLoad(Pet &p);                 // lee el indice de la SD y rellena p.farmReg
bool farmReady();                      // hay SD (y por tanto granja)
bool farmLoadOk();                     // y farmLoad la leyo entera (si fallo, farmReg no es de fiar)
int farmCount();
const FarmEntry &farmAt(int i);        // ordenada por especie
bool farmFull();                       // 9.A: ya hay FARM_MAX (o mas, un save antiguo): no entra una especie nueva
void farmSetAllowOver(bool on);        // el cambio de companero con la granja llena: guarda al actual antes de sacar al otro
bool farmPut(Pet &p, const PetRec &r); // guarda (o reemplaza) y lo marca en p.farmReg
bool farmTake(Pet &p, int16_t dex, PetRec &out);  // lo lee, lo borra y lo desmarca
bool farmPeek(int16_t dex, PetRec &out);          // solo lo lee (los gimnasios: genes y entrenamiento)

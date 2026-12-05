// Fase 8.21: a cena de evolucao manual (tempo das fases, silueta acelerando, fogonazo).
#include "framework.h"
#include "../evo_scene.h"

TEST(evo_scene, fases) {
  CHECK_EQ(esPhase(0), ES_INTRO);
  CHECK_EQ(esPhase(ES_INTRO_MS - 1), ES_INTRO);
  CHECK_EQ(esPhase(ES_INTRO_MS), ES_FLASH);
  CHECK_EQ(esPhase(ES_INTRO_MS + ES_FLASH_MS), ES_BURST);
  CHECK_EQ(esPhase(ES_INTRO_MS + ES_FLASH_MS + ES_BURST_MS), ES_DONE);
  CHECK(esCancelable(0));
  CHECK(esCancelable(ES_INTRO_MS + ES_FLASH_MS - 1));
  CHECK(!esCancelable(ES_INTRO_MS + ES_FLASH_MS));
}

TEST(evo_scene, silueta_acelera) {
  CHECK_EQ(esToggles(0), 0u);
  CHECK(!esShowNew(0));
  uint32_t prev = 0, first = 0, last = 0;
  for (uint32_t t = 0; t <= ES_FLASH_MS; t += 20) {
    const uint32_t n = esToggles(t);
    CHECK(n >= prev && n <= prev + 1);  // monotona, un cambio por paso como mucho
    prev = n;
  }
  for (uint32_t t = 0; t < 1000; t += 20) first = esToggles(t + 20) - esToggles(t) + first;
  for (uint32_t t = ES_FLASH_MS - 1000; t < ES_FLASH_MS; t += 20) last = esToggles(t + 20) - esToggles(t) + last;
  CHECK(last > first * 3);  // al final cambia mucho mas rapido que al principio
}

TEST(evo_scene, fogonazo) {
  CHECK_EQ(esBurstRadius(0, 300), 0);
  CHECK_EQ(esBurstRadius(ES_BURST_MS / 2, 300), 300);
  CHECK_EQ(esBurstRadius(ES_BURST_MS, 300), 0);
}

#pragma once
// 8.21: a cena de evolucao manual (estilo FireRed): so a logica pura de tempo (sem pantalla, sin Arduino).
// El dibujo y los toques estan en evo_scene.ino; las pruebas, en test/test_evo_scene.cpp.
// Fases: INTRO (texto "What?", se puede cancelar) -> FLASH (siluetas vieja/nueva acelerando, se puede cancelar)
// -> BURST (fogonazo; aqui se aplica la evolucion) -> DONE (forma nueva y felicitacion, un toque sale).
#include <stdint.h>

#define ES_INTRO_MS 2400u
#define ES_FLASH_MS 5600u
#define ES_BURST_MS 1400u
#define ES_P0 560u   // semiperiodo de la silueta al empezar el parpadeo (ms)
#define ES_P1 70u    // ...y al acabarlo

enum : uint8_t { ES_INTRO = 0, ES_FLASH, ES_BURST, ES_DONE };

static inline uint8_t esPhase(uint32_t ms) {
  if (ms < ES_INTRO_MS) return ES_INTRO;
  if (ms < ES_INTRO_MS + ES_FLASH_MS) return ES_FLASH;
  if (ms < ES_INTRO_MS + ES_FLASH_MS + ES_BURST_MS) return ES_BURST;
  return ES_DONE;
}

// se puede cancelar mientras no se haya pasado al fogonazo
static inline bool esCancelable(uint32_t ms) { return ms < ES_INTRO_MS + ES_FLASH_MS; }

// en FLASH: cuantas veces ha cambiado la silueta (el periodo baja linealmente de ES_P0 a ES_P1 ms):
// n(t) = integral de dt / p(t); aproximacion entera sin flotantes: p(t) = P0 - (P0-P1)*t/T
static inline uint32_t esToggles(uint32_t flashMs) {
  if (flashMs > ES_FLASH_MS) flashMs = ES_FLASH_MS;
  // paso fijo de 20 ms (la cuenta es monotona y determinista)
  uint32_t n = 0, acc = 0;
  for (uint32_t t = 0; t < flashMs; t += 20) {
    const uint32_t p = ES_P0 - (ES_P0 - ES_P1) * t / ES_FLASH_MS;
    acc += 20;
    if (acc >= p) { acc -= p; ++n; }
  }
  return n;
}

// true = ensena la forma NUEVA en ese instante de FLASH (empieza por la vieja)
static inline bool esShowNew(uint32_t flashMs) { return (esToggles(flashMs) & 1u) != 0; }

// el fogonazo del BURST: radio del circulo blanco (0..max) que crece en la primera mitad y baja en la segunda
static inline int esBurstRadius(uint32_t burstMs, int maxR) {
  if (burstMs >= ES_BURST_MS) return 0;
  const uint32_t h = ES_BURST_MS / 2;
  return burstMs < h ? (int)((uint32_t)maxR * burstMs / h) : (int)((uint32_t)maxR * (ES_BURST_MS - burstMs) / h);
}

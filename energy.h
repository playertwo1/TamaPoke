#pragma once
// Fase 10-C (docs/battle/fase10/F10-C-ENERGIA.md, spec #12): energia independente para Rotas e Lazer.
// Logica pura: sem Arduino, Pet nem tela (testada em test/test_energy.cpp).
//
// ================================================================================================
// CONTRATO DE energy.h (usado por Rotas [C.2], Lazer [C.3] e Telas [C.4])
// ================================================================================================
//
// 1. CONSTANTES (todas as unidades em pontos inteiros ou segundos):
//    - ENERGY_VER               (uint8_t)  = 1       : versao do blob EnergyState persistido na NVS
//    - ENERGY_TICK_S            (uint32_t) = 3600    : 1 bloco de recarga = 3600 s (1 hora inteira)
//    - ENERGY_JUMP_MAX_S        (uint32_t) = 2592000 : salto > 30 dias em um tick e suspeito (nao recarrega sem revalidar)
//    - ENERGY_WAIT_INF          (uint32_t) = 0xFFFFFFFF : retornado por energyWaitSecs se cost > cap ou regen == 0
//    - ENERGY_NVS_NS            (const char[]) = "tpidle" : namespace NVS (ja coberto por backup.cpp)
//    - ENERGY_NVS_KEY           (const char[]) = "en"     : chave NVS do blob EnergyState (20 bytes)
//
//    Reserva de Rotas (D4):
//    - ENERGY_ROUTES_CAP        (uint8_t) = 20 : teto rigido (recarga acima e descartada)
//    - ENERGY_ROUTES_INIT       (uint8_t) = 10 : saldo inicial (inclusive na migracao unica de save antigo)
//    - ENERGY_ROUTES_REGEN      (uint8_t) = 2  : pontos recuperados por hora inteira
//    - ENERGY_ROUTE_FIGHT_COST  (uint8_t) = 2  : custo por luta de rota iniciada (manual ou auto, vitoria ou derrota, chefe incluso)
//
//    Reserva de Lazer (D12):
//    - ENERGY_LAZER_CAP         (uint8_t) = 8  : teto rigido
//    - ENERGY_LAZER_INIT        (uint8_t) = 8  : saldo inicial (cheia)
//    - ENERGY_LAZER_REGEN       (uint8_t) = 2  : pontos recuperados por hora inteira
//    - ENERGY_LAZER_QUIZ_COST   (uint8_t) = 1  : custo do Quiz
//    - ENERGY_LAZER_COOK_COST   (uint8_t) = 2  : custo da Culinaria
//    - ENERGY_LAZER_DOJO_COST   (uint8_t) = 2  : custo do Treino/Dojo
//    - ENERGY_LAZER_SAFARI_COST (uint8_t) = 3  : custo do Safari
//
// 2. TIPOS:
//    struct EnergyPool (8 bytes, sem padding implicito):
//      - uint8_t  cur   : saldo atual (0..cap)
//      - uint8_t  cap   : teto rigido da reserva
//      - uint8_t  regen : pontos recuperados por bloco de ENERGY_TICK_S (1 h)
//      - uint8_t  pad   : sempre 0
//      - uint32_t stamp : epoch (segundos) do inicio do bloco de 1 h em curso; 0 se cheia (cur == cap) ou sem ancora
//
//    struct EnergyState (20 bytes, serializavel em blob NVS "tpidle"/"en"):
//      - uint8_t    ver    : ENERGY_VER (1)
//      - uint8_t    flags  : reservado (0)
//      - uint16_t   pad    : reservado (0)
//      - EnergyPool routes : reserva das Rotas (10/20, +2/h)
//      - EnergyPool lazer  : reserva do Lazer (8/8, +2/h)
//
// 3. FUNCOES (unidades: epochs e retornos de espera em segundos; saldos/custos em pontos):
//    - energyDefaults(EnergyState& st)
//        Inicializa com saldos iniciais (Rotas 10/20, Lazer 8/8, stamp=0).
//    - energyValid(const EnergyState& st) -> bool
//        Valida versao, tetos, regen, cur <= cap e paddings zerados.
//    - energyLoadBlob(EnergyState& out, const void* buf, size_t len, bool* migrated = nullptr) -> bool
//        Carrega blob de sizeof(EnergyState) bytes. Se ausente/invalido, aplica energyDefaults(out),
//        marca *migrated = true e devolve false (o chamador grava uma vez na NVS).
//    - energySaveBlob(const EnergyState& in, void* buf, size_t cap) -> size_t
//        Serializa em buf (devolve sizeof(EnergyState) ou 0 se cap insuficiente).
//    - energyTick(EnergyPool& pool, uint32_t nowEpoch) -> uint8_t
//        Aplica blocos inteiros de ENERGY_TICK_S ate nowEpoch; devolve pontos ganhos (0..cap).
//        Carrega fracao restante enquanto cur < cap; ao atingir cap descarta excesso e zera stamp.
//        nowEpoch == 0 (invalido), nowEpoch < stamp (retrocesso) ou salto > ENERGY_JUMP_MAX_S:
//        devolve 0 sem conceder pontos nem alterar saldo.
//    - energyTickAll(EnergyState& st, uint32_t nowEpoch) -> uint8_t
//        Aplica energyTick em st.routes e st.lazer; devolve soma dos pontos ganhos.
//    - energyTickMono(EnergyPool& pool, uint32_t dtSecs, uint32_t& monoAccum) -> uint8_t
//        Recarga por tempo monotonico (segundos com a placa ligada quando nao ha hora de parede valida).
//        monoAccum (RAM) acumula segundos parciais (< ENERGY_TICK_S); zera ao atingir o teto.
//    - energyCanSpend(const EnergyPool& pool, uint8_t cost) -> bool
//        true se cost == 0 ou pool.cur >= cost.
//    - energySpend(EnergyPool& pool, uint8_t cost, uint32_t nowEpoch = 0) -> bool
//        Valida e debita cost em pool. Se insuficiente, devolve false sem alterar nada.
//        Ao sair de cheia (ou sem ancora), inicia a nova hora em pool.stamp = nowEpoch.
//    - energyMissing(const EnergyPool& pool, uint8_t cost) -> uint8_t
//        Quantos pontos faltam para caber cost (0 se ja cabe).
//    - energyNextTickSecs(const EnergyPool& pool, uint32_t nowEpoch) -> uint32_t
//        Segundos ate a proxima recarga (+regen); 0 se cheia ou bloco ja vencido.
//    - energyNextTickSecsMono(const EnergyPool& pool, uint32_t monoAccum) -> uint32_t
//        Versao monotonica de energyNextTickSecs (quando nao ha hora de parede valida).
//    - energyWaitSecs(const EnergyPool& pool, uint8_t cost, uint32_t nowEpoch) -> uint32_t
//        Segundos ate caber cost (0 se ja cabe; ENERGY_WAIT_INF se cost > cap ou regen == 0).
//    - energyWaitSecsMono(const EnergyPool& pool, uint8_t cost, uint32_t monoAccum) -> uint32_t
//        Versao monotonica de energyWaitSecs.
//    - energyJumpSuspicious(const EnergyPool& pool, uint32_t nowEpoch) -> bool
//        true se ha salto para frente > ENERGY_JUMP_MAX_S pendente de revalidacao.
//    - energyRebase(EnergyPool& pool, uint32_t oldEpoch, uint32_t newEpoch)
//    - energyRebaseAll(EnergyState& st, uint32_t oldEpoch, uint32_t newEpoch)
//        Ajusta stamp em mudanca de fuso/NTP/relogio sem alterar saldo nem perder a fracao da hora.
//    - energyRevalidate(EnergyPool& pool, uint32_t nowEpoch, uint32_t monoCarrySecs = 0)
//    - energyRevalidateAll(EnergyState& st, uint32_t nowEpoch, uint32_t monoRoutes = 0, uint32_t monoLazer = 0)
//        Reancora stamp apos salto suspeito ou transicao de modo monotonico -> RTC validado,
//        sem conceder recarga retroativa.
//
// Helpers no sketch (idle.ino, compartilhados entre abas .ino):
//    - extern EnergyState gEnergy;        // declarado em TamaPoke.ino
//    - extern bool gEnergyClockOk;        // declarado em TamaPoke.ino
//    - void energySync();                 // atualiza gEnergy (RTC ou monotonico)
//    - bool energySave();                 // persiste gEnergy em NVS "tpidle"/"en" (false se falhar)
//    - uint32_t energyPoolWaitSecs(bool isLazer, uint8_t cost);   // espera (s) considerando modo RTC/monotonico
//    - uint32_t energyPoolNextSecs(bool isLazer);                 // proxima recarga (s)
// ================================================================================================

#include <stddef.h>
#include <stdint.h>
#include <string.h>

constexpr uint8_t  ENERGY_VER               = 1;
constexpr uint32_t ENERGY_TICK_S            = 3600u;           // 1 hora por bloco de recarga
constexpr uint32_t ENERGY_JUMP_MAX_S        = 30u * 86400u;    // salto > 30 dias = suspeito (nao recarrega sem revalidar)
constexpr uint32_t ENERGY_WAIT_INF          = 0xFFFFFFFFu;

// Reserva de Rotas (D4)
constexpr uint8_t  ENERGY_ROUTES_CAP        = 20;
constexpr uint8_t  ENERGY_ROUTES_INIT       = 10;
constexpr uint8_t  ENERGY_ROUTES_REGEN      = 2;
constexpr uint8_t  ENERGY_ROUTE_FIGHT_COST  = 2;

// Reserva de Lazer (D12)
constexpr uint8_t  ENERGY_LAZER_CAP         = 8;
constexpr uint8_t  ENERGY_LAZER_INIT        = 8;
constexpr uint8_t  ENERGY_LAZER_REGEN       = 2;
constexpr uint8_t  ENERGY_LAZER_QUIZ_COST   = 1;
constexpr uint8_t  ENERGY_LAZER_COOK_COST   = 2;
constexpr uint8_t  ENERGY_LAZER_DOJO_COST   = 2;
constexpr uint8_t  ENERGY_LAZER_SAFARI_COST = 3;

// Persistencia em NVS (namespace "tpidle" ja esta em backup.cpp)
constexpr char     ENERGY_NVS_NS[]          = "tpidle";
constexpr char     ENERGY_NVS_KEY[]         = "en";

struct EnergyPool {
  uint8_t  cur;    // saldo atual (0..cap)
  uint8_t  cap;    // teto rigido
  uint8_t  regen;  // pontos por bloco de ENERGY_TICK_S
  uint8_t  pad;    // zero
  uint32_t stamp;  // epoch (s) do inicio do bloco atual; 0 = cheia ou sem ancora
};
static_assert(sizeof(EnergyPool) == 8, "EnergyPool layout mudou: revise EnergyState e ENERGY_VER");

struct EnergyState {
  uint8_t    ver;     // ENERGY_VER
  uint8_t    flags;   // reservado (0)
  uint16_t   pad;     // reservado (0)
  EnergyPool routes;  // Rotas: 10/20, +2/h
  EnergyPool lazer;   // Lazer: 8/8, +2/h
};
static_assert(sizeof(EnergyState) == 20, "EnergyState muda o blob do NVS: suba ENERGY_VER");

static inline EnergyPool energyPoolInit(uint8_t cur, uint8_t cap, uint8_t regen, uint32_t stamp = 0) {
  EnergyPool p = {};
  p.cur = cur > cap ? cap : cur;
  p.cap = cap;
  p.regen = regen;
  p.stamp = p.cur >= p.cap ? 0u : stamp;
  return p;
}

static inline EnergyPool energyRoutesDefault() {
  return energyPoolInit(ENERGY_ROUTES_INIT, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
}

static inline EnergyPool energyLazerDefault() {
  return energyPoolInit(ENERGY_LAZER_INIT, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, 0);
}

static inline void energyDefaults(EnergyState& st) {
  st = {};
  st.ver = ENERGY_VER;
  st.routes = energyRoutesDefault();
  st.lazer = energyLazerDefault();
}

static inline bool energyPoolValid(const EnergyPool& p, uint8_t cap, uint8_t regen) {
  return p.cap == cap && p.regen == regen && p.cur <= p.cap && p.pad == 0;
}

static inline bool energyValid(const EnergyState& st) {
  return st.ver == ENERGY_VER && st.flags == 0 && st.pad == 0 &&
         energyPoolValid(st.routes, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN) &&
         energyPoolValid(st.lazer, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN);
}

// Desserializa blob NVS. Se ausente, tamanho distinto ou invalido (save antigo/corrompido),
// preenche `out` com os saldos iniciais (migracao unica), define *migrated = true e devolve false.
static inline bool energyLoadBlob(EnergyState& out, const void* buf, size_t len, bool* migrated = nullptr) {
  if (buf && len == sizeof(EnergyState)) {
    EnergyState tmp = {};
    memcpy(&tmp, buf, sizeof(EnergyState));
    if (energyValid(tmp)) {
      if (tmp.routes.cur >= tmp.routes.cap) tmp.routes.stamp = 0;
      if (tmp.lazer.cur >= tmp.lazer.cap) tmp.lazer.stamp = 0;
      out = tmp;
      if (migrated) *migrated = false;
      return true;
    }
  }
  energyDefaults(out);
  if (migrated) *migrated = true;
  return false;
}

static inline size_t energySaveBlob(const EnergyState& in, void* buf, size_t cap) {
  if (!buf || cap < sizeof(EnergyState)) return 0;
  memcpy(buf, &in, sizeof(EnergyState));
  return sizeof(EnergyState);
}

static inline bool energyJumpSuspicious(const EnergyPool& p, uint32_t nowEpoch) {
  return p.cur < p.cap && p.stamp > 0 && nowEpoch > p.stamp && (nowEpoch - p.stamp) > ENERGY_JUMP_MAX_S;
}

// Avanca a recarga da reserva ate `nowEpoch` em blocos inteiros de ENERGY_TICK_S (1 h).
// Teto rigido: acima de `cap` tudo e descartado (stamp = 0). Relogio invalido (0), retrocesso
// ou salto suspeito (> ENERGY_JUMP_MAX_S) nao concedem pontos.
static inline uint8_t energyTick(EnergyPool& p, uint32_t nowEpoch) {
  if (p.cur >= p.cap) {
    p.cur = p.cap;
    p.stamp = 0;
    return 0;
  }
  if (!nowEpoch || !p.regen) return 0;
  if (!p.stamp) {
    p.stamp = nowEpoch;  // ancora inicial: a hora comeca agora, sem credito retroativo
    return 0;
  }
  if (nowEpoch < p.stamp) return 0;  // retrocesso: nao da pontos nem puxa a ancora para tras
  const uint32_t elapsed = nowEpoch - p.stamp;
  if (elapsed > ENERGY_JUMP_MAX_S) return 0;  // salto suspeito: sem recarga retroativa ate revalidar
  const uint32_t blocks = elapsed / ENERGY_TICK_S;
  if (!blocks) return 0;  // fracao de hora mantida via p.stamp
  const uint8_t room = (uint8_t)(p.cap - p.cur);
  const uint64_t gain64 = (uint64_t)blocks * (uint64_t)p.regen;
  if (gain64 >= room) {
    p.cur = p.cap;
    p.stamp = 0;  // teto rigido: excesso e fracao restante sao descartados
    return room;
  }
  p.cur = (uint8_t)(p.cur + (uint8_t)gain64);
  p.stamp += blocks * ENERGY_TICK_S;  // carrega a fracao restante enquanto houver espaco
  return (uint8_t)gain64;
}

// Boot com a hora de parede validada (RTC): a placa passou desligada de verdade. Um salto > ENERGY_JUMP_MAX_S
// enche a reserva (so ate o teto; nenhuma luta e simulada) em vez de congela-la para sempre; uma ancora no
// futuro (relogio que voltou) e puxada para agora, sem dar pontos nem tirar saldo.
static inline void energyBoot(EnergyPool& p, uint32_t nowEpoch) {
  if (!nowEpoch || p.cur >= p.cap) return;
  if (energyJumpSuspicious(p, nowEpoch)) {
    p.cur = p.cap;
    p.stamp = 0;
    return;
  }
  if (p.stamp > nowEpoch) p.stamp = nowEpoch;
}

static inline uint8_t energyTickAll(EnergyState& st, uint32_t nowEpoch) {
  return (uint8_t)(energyTick(st.routes, nowEpoch) + energyTick(st.lazer, nowEpoch));
}

// Recarga por tempo monotonico (enquanto a placa esta ligada sem hora de parede valida).
static inline uint8_t energyTickMono(EnergyPool& p, uint32_t dtSecs, uint32_t& monoAccum) {
  if (p.cur >= p.cap) {
    p.cur = p.cap;
    p.stamp = 0;
    monoAccum = 0;
    return 0;
  }
  if (!dtSecs || !p.regen || dtSecs > ENERGY_JUMP_MAX_S) return 0;
  const uint64_t total = (uint64_t)monoAccum + (uint64_t)dtSecs;
  const uint32_t blocks = (uint32_t)(total / ENERGY_TICK_S);
  monoAccum = (uint32_t)(total % ENERGY_TICK_S);
  if (!blocks) return 0;
  const uint8_t room = (uint8_t)(p.cap - p.cur);
  const uint64_t gain64 = (uint64_t)blocks * (uint64_t)p.regen;
  if (gain64 >= room) {
    p.cur = p.cap;
    p.stamp = 0;
    monoAccum = 0;  // teto rigido
    return room;
  }
  p.cur = (uint8_t)(p.cur + (uint8_t)gain64);
  return (uint8_t)gain64;
}

static inline bool energyCanSpend(const EnergyPool& p, uint8_t cost) {
  return cost == 0 || p.cur >= cost;
}

// Debita `cost` da reserva. Se faltar saldo, devolve false sem alterar nada.
// Ao sair de cheia (ou sem ancora), inicia a contagem da nova hora em `nowEpoch`.
static inline bool energySpend(EnergyPool& p, uint8_t cost, uint32_t nowEpoch = 0) {
  if (!energyCanSpend(p, cost)) return false;
  if (cost == 0) return true;
  const bool wasFull = p.cur >= p.cap;
  p.cur = (uint8_t)(p.cur - cost);
  if ((wasFull || p.stamp == 0) && p.cur < p.cap) {
    p.stamp = nowEpoch;
  }
  return true;
}

static inline uint8_t energyMissing(const EnergyPool& p, uint8_t cost) {
  return p.cur >= cost ? 0 : (uint8_t)(cost - p.cur);
}

// Segundos restantes ate o proximo bloco de recarga (+regen). 0 se cheia ou bloco ja vencido.
static inline uint32_t energyNextTickSecs(const EnergyPool& p, uint32_t nowEpoch) {
  if (p.cur >= p.cap || !p.regen) return 0;
  if (!nowEpoch || !p.stamp) return ENERGY_TICK_S;
  if (nowEpoch < p.stamp) return (p.stamp - nowEpoch) + ENERGY_TICK_S;
  const uint32_t elapsed = nowEpoch - p.stamp;
  if (elapsed > ENERGY_JUMP_MAX_S) return ENERGY_TICK_S;
  if (elapsed >= ENERGY_TICK_S) return 0;
  return ENERGY_TICK_S - elapsed;
}

static inline uint32_t energyNextTickSecsMono(const EnergyPool& p, uint32_t monoAccum) {
  if (p.cur >= p.cap || !p.regen) return 0;
  const uint32_t frac = monoAccum % ENERGY_TICK_S;
  return ENERGY_TICK_S - frac;
}

// Segundos restantes ate a reserva ter saldo >= cost (quanto falta para caber).
// Devolve 0 se ja cabe, ENERGY_WAIT_INF se cost > cap ou regen == 0.
static inline uint32_t energyWaitSecs(const EnergyPool& p, uint8_t cost, uint32_t nowEpoch) {
  if (cost <= p.cur) return 0;
  if (cost > p.cap || !p.regen) return ENERGY_WAIT_INF;
  const uint8_t need = (uint8_t)(cost - p.cur);
  const uint32_t blocksNeed = ((uint32_t)need + (uint32_t)p.regen - 1u) / (uint32_t)p.regen;
  const uint32_t totalNeeded = blocksNeed * ENERGY_TICK_S;
  if (!nowEpoch || !p.stamp) return totalNeeded;
  if (nowEpoch < p.stamp) return (p.stamp - nowEpoch) + totalNeeded;
  const uint32_t elapsed = nowEpoch - p.stamp;
  if (elapsed > ENERGY_JUMP_MAX_S) return totalNeeded;
  if (elapsed >= totalNeeded) return 0;
  return totalNeeded - elapsed;
}

static inline uint32_t energyWaitSecsMono(const EnergyPool& p, uint8_t cost, uint32_t monoAccum) {
  if (cost <= p.cur) return 0;
  if (cost > p.cap || !p.regen) return ENERGY_WAIT_INF;
  const uint8_t need = (uint8_t)(cost - p.cur);
  const uint32_t blocksNeed = ((uint32_t)need + (uint32_t)p.regen - 1u) / (uint32_t)p.regen;
  const uint32_t frac = monoAccum % ENERGY_TICK_S;
  return blocksNeed * ENERGY_TICK_S - frac;
}

// Mudanca de fuso / horario de verao / acerto de relogio: mantem saldo e fracao decorrida da hora
// sem conceder nem retirar pontos.
static inline void energyRebase(EnergyPool& p, uint32_t oldEpoch, uint32_t newEpoch) {
  if (p.cur >= p.cap) {
    p.cur = p.cap;
    p.stamp = 0;
    return;
  }
  if (!newEpoch) return;
  uint32_t frac = 0;
  if (p.stamp && oldEpoch > p.stamp) {
    const uint32_t d = oldEpoch - p.stamp;
    if (d < ENERGY_TICK_S) frac = d;
  }
  p.stamp = newEpoch > frac ? newEpoch - frac : newEpoch;
}

static inline void energyRebaseAll(EnergyState& st, uint32_t oldEpoch, uint32_t newEpoch) {
  energyRebase(st.routes, oldEpoch, newEpoch);
  energyRebase(st.lazer, oldEpoch, newEpoch);
}

// Revalidacao explicita apos salto suspeito ou transicao de tempo monotonico para RTC/NTP validado.
// Nao concede recarga retroativa; opcionalmente preserva a fracao monotonica (< 1 h).
static inline void energyRevalidate(EnergyPool& p, uint32_t nowEpoch, uint32_t monoCarrySecs = 0) {
  if (p.cur >= p.cap) {
    p.cur = p.cap;
    p.stamp = 0;
    return;
  }
  if (!nowEpoch) return;
  const uint32_t carry = monoCarrySecs < ENERGY_TICK_S ? monoCarrySecs : 0;
  p.stamp = nowEpoch > carry ? nowEpoch - carry : nowEpoch;
}

static inline void energyRevalidateAll(EnergyState& st, uint32_t nowEpoch, uint32_t monoRoutes = 0,
                                       uint32_t monoLazer = 0) {
  energyRevalidate(st.routes, nowEpoch, monoRoutes);
  energyRevalidate(st.lazer, nowEpoch, monoLazer);
}

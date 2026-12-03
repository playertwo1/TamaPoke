# Fase 5 — Lutas idle em rotas

Plano da Fase 5 do [ROADMAP.md](ROADMAP.md). As regras da luta estão em [SPEC.md](SPEC.md), e o motor (`battle.h`) e o modo Batalha (`battle_gym.h`) não mudam. Revisado sem histórico em 2026-12-02; os achados estão incorporados abaixo.

## Objetivo

Enquanto o jogador não mexe, o time do pet luta sozinho numa rota a cada 2 h. As vitórias dão pontos e treino. Ao ligar a placa ou acender a tela, um relatório mostra o que aconteceu.

**Pronto quando:** 24 h parado dão 12 lutas (uma a cada 2 h), no máximo +6 de treino por dia local e pontos coerentes com a dificuldade. Isso vale tanto com a placa ligada quanto desligada (pelo RTC).

## Decisões

| # | Decisão |
|---|---|
| I1 | A rota é escolhida dentro de **Ginásios**, na lista de cada região. O hub não muda. (usuário) |
| I2 | Cada luta custa **10 de energia**. Cada vitória dá **+1 de treino**, no máximo **+6 por dia local**. (usuário) |
| I3 | O relatório aparece **ao ligar e ao acordar a tela**, se houver lutas que ainda não foram vistas. (usuário) |
| I4 | O time é o **pet + 2 favoritos** da fazenda (`pet.isFav`, na ordem da fazenda). Sem favoritos suficientes, completa com os de maior `farmLevel`. Vaga sem ninguém fica vazia (`dex = 0`, o motor ignora). Sem SD (`!farmReady()`), luta só o pet. (usuário) |
| I5 | O teto de treino é por **dia local**, não por janela de 24 h: uma janela que cruza a meia-noite pode somar mais de 6. |
| I6 | Recompensa própria, sem reaproveitar `battleReward`: `3 + diff / 8` pontos por vitória (de 3 a 14), lançados em `PT_REWARD`, sem ovo raro. Com 12 vitórias por dia, isso dá no máximo cerca de 170 pontos. |
| I7 | O treino da rota também mexe no cuidado (`trAtk` poupa energia, `trSpe` poupa ânimo). É intencional: lutar faz bem ao pet. |
| I8 | Se a placa cair entre gravar o estado idle e gravar o pet, a recompensa daquela luta se perde. Nunca é paga duas vezes. |

## Regras

- **Agenda:** uma luta a cada `IDLE_INTERVAL_S = 7200` s, nos horários `nextAt`, `nextAt + 7200`, e assim por diante. Ligar a rota define `nextAt = agora + 7200`. Desligar põe `region = IDLE_OFF` e `nextAt = 0`. Com `region == IDLE_OFF`, `nextAt == 0` ou `now == 0` (RTC sem hora), nada roda.
- **Tempo:** epoch **local** em segundos, a mesma base de `pet.lastSeenEpoch`, `Pet::today()` e `syncClock`. No `loop`, `now = pet.lastSeenEpoch`, que é atualizado a cada 30 s.
- **Limite diário:** `IDLE_MAX_PER_DAY = 12` por dia local (`t / 86400`). Com 2 h de intervalo o dia tem exatamente 12 horários, então o contador é uma **guarda**: só pesa se `nextAt` for reiniciado no meio do dia (ligar a rota de novo). O dia de uma luta é o do horário agendado `t`. Os contadores do dia só zeram quando o dia avança (`t / 86400 > day`); relógio para trás não zera.
- **Elegível:** avaliado **uma vez**, com o estado de agora (não por horário): `!isEgg()`, `!vacant`, `ceremony == CER_NONE`, `!questAway()`, `!sick` e região aberta (`region < unlockedRegions()`). Dormindo pode lutar. Um horário perdido por inelegibilidade é pulado: não fica pendente.
- **Energia:**
  - **Ligada** (`idleLoop` e recuperação curta): só luta se `pet.energy >= 10` e desconta 10. Sem energia, o horário é pulado. Acordado e sem toque o pet perde energia; é o "só com energia" do roadmap.
  - **Desligada:** a recuperação no boot é "offline" só se a placa ficou desligada **≥ 120 min** (`now - seenAntes`, com `seenAntes` lido do NVS antes do `syncClock`). Desligada conta como dormindo (`syncClock`: +6/min), e em 2 h a energia enche. Por isso essas lutas não exigem nem descontam energia. Com menos de 120 min, vale a regra da placa ligada. Perder custa só energia (D4).
- **Treinador da rota (`idleTrainer`):**
  - Sorteia um bioma de 0 a 5 com a semente, entre os que têm pelo menos 3 espécies elegíveis na região. Se nenhum tiver, usa a região toda.
  - Elegíveis: dex em `REGIONS[region].first..last` e `<= BATTLE_COUNT`, com raridade diferente de `R_LEGENDARIO` e `R_NONE`.
  - Sorteia 3 espécies diferentes.
  - Dificuldade da luta: `diff = min(88, region * 8 + routeLv)` só decide os pontos (`3 + diff/8`). Os rivais são **treinadores comuns** (revisado em TEAM.md): `athleteOf(dex)` com genes 100 e treino igual à média do treino do time do jogador, e nível `idleFoeLevel` (média do time + degraus de `routeLv`). Não são os atletas de líder de ginásio.
- **Nível da rota (`routeLv`, de 0 a `IDLE_ROUTE_MAX = 23`, começa em `IDLE_ROUTE_START = 3`):** `streak` conta vitórias seguidas (> 0) ou derrotas seguidas (< 0); trocar de sinal recomeça em ±1. Com `streak == IDLE_WINS_UP (3)`, `routeLv` sobe 1 e `streak` volta a 0. Com `streak == -IDLE_LOSSES_DOWN (1)`, ou seja, uma derrota, desce 1. A rota é "fácil": o nível do rival é `média do time + (routeLv − 3) × degrau`, com degrau `1 + média/10` e teto de média + 2 degraus. Trocar de região mantém `routeLv` e zera `streak`.
- **Vitória:** pontos de I6 e treino: +1 em `trAtk`, `trDef` e `trSpe`, em rodízio (`trainRot`), se `trainToday < 6`. Um stat já em 100 passa para o próximo. Com os três em 100, não há treino e `trainToday` não sobe.
- **Derrota:** ligada, só os 10 de energia; desligada, nada.
- **Semente:** `seed = idleHash(t ^ (uint32_t(speciesId) << 16) ^ region)`, com `idleHash` = finalizador do splitmix32. O treinador usa `seed`, e a luta usa `idleHash(seed + 1)`. Mesma rota e horário dão a mesma luta; os `t` múltiplos de 7200 não geram sementes parecidas.

## Recuperação pelo RTC (`idleAdvance`)

```
se region == IDLE_OFF ou nextAt == 0 ou now == 0: retorna 0
se nextAt > now + 7200: nextAt = now + 7200                 // relógio voltou
piso = now - 7*86400
se nextAt < piso: nextAt += ceil((piso - nextAt) / 7200) * 7200   // só os 7 dias mais recentes
horarios = 0
enquanto nextAt <= now e horarios < maxSlots:
    t = nextAt; nextAt += 7200; horarios++
    se t/86400 > day: day = t/86400; foughtToday = trainToday = 0
    se !p.eligible ou foughtToday >= 12: continua
    f = idleFight(s, p, t, offline)
    se f.fought: foughtToday++
se nextAt <= now e horarios >= 84: nextAt = próximo horário > now   // bateu no limite: pula o que sobrou
```

- No boot, `maxSlots = IDLE_CATCHUP_MAX = 84` (7 dias × 12). Depois do piso, cabe tudo.
- No `loop` (`idleLoop`, a cada 60 s), `maxSlots = 1`. Antes disso, se `now - nextAt > 7200`, o relógio saltou para frente (por exemplo, o NTP corrigindo um RTC semeado com a hora antiga). Nesse caso o atraso é **descartado** sem lutas: `nextAt` pula para o próximo horário futuro. Uma mudança de ±1 h de horário de verão só adianta ou atrasa uma luta.
- Os contadores do relatório **saturam** (não dão a volta): `repFights`, `repWins` e `repTrain` ficam em 255, `repPoints` em 65535.

## Contrato 1 — `idle_battle.h` (lógica pura, testável no PC)

Inclui `battle_gym.h`, `dex.h` e `regions.h`. Não depende de `Pet`, Arduino nem tela: o pet entra por uma struct. `BattleState` e `BattleLog` (cerca de 2 KB) ficam `static` dentro de `idleFight`, fora da pilha do loop (8 KB).

```cpp
constexpr uint8_t IDLE_OFF = 0xFF, IDLE_VER = 1, IDLE_MAX_PER_DAY = 12, IDLE_ENERGY = 10,
                  IDLE_TRAIN_MAX_DAY = 6, IDLE_ROUTE_MAX = 23;
constexpr uint32_t IDLE_INTERVAL_S = 7200, IDLE_OFFLINE_MIN_S = 7200, IDLE_WINDOW_S = 7 * 86400;
constexpr uint16_t IDLE_CATCHUP_MAX = 84;

struct IdleState {            // persistido inteiro (blob); zerar com {} antes de usar (padding)
  uint8_t ver;                // IDLE_VER
  uint8_t region;             // rota ativa, IDLE_OFF = desligada
  uint8_t routeLv;            // 0..IDLE_ROUTE_MAX
  int8_t streak;              // >0 vitórias seguidas, <0 derrotas seguidas
  uint32_t nextAt;            // epoch local (s) da próxima luta; 0 = sem agenda
  uint32_t day;               // dia local (epoch/86400) dos contadores
  uint8_t foughtToday, trainToday, trainRot;  // trainRot 0 Atq, 1 Def, 2 Vel
  uint8_t repFights, repWins; // relatório ainda não visto (saturam)
  uint8_t repTrain[3];        // +treino por stat (satura)
  uint16_t repPoints;         // satura
};
static_assert(sizeof(IdleState) == 24, "IdleState muda o blob do NVS: suba IDLE_VER");

struct IdlePet {              // o que a lógica precisa do pet
  bool eligible;              // avaliado uma vez com o estado de agora (ver Regras)
  uint8_t energy;             // 0..100; a lógica desconta aqui
  Athlete team[3];            // pet + 2 (dex 0 = vaga vazia); o treino atualiza team[0].tr*
  uint16_t levels[3];
  uint8_t bonds[3];
};

struct IdleFight { bool fought, won; uint8_t points; int8_t trainStat; };  // -1 = sem treino

uint32_t idleHash(uint32_t x);
void idleDefaults(IdleState& s);                                 // s = {}, ver, region = IDLE_OFF
bool idleValid(const IdleState& s);                              // ver ok, region < REGION_COUNT ou OFF,
                                                                 // routeLv <= max, trainRot < 3
void idleEnable(IdleState& s, uint8_t region, uint32_t now);     // region < REGION_COUNT; nextAt = now+7200; streak = 0
void idleDisable(IdleState& s);
void idleTrainer(uint8_t region, uint32_t seed, int16_t out[3]); // 3 dex diferentes
uint8_t idleDifficulty(const IdleState& s);                      // min(88, region*8 + routeLv)
// Uma luta no horário t. Desconta energia se !offline (e não luta sem ela). Atualiza routeLv,
// streak, rep*, trainRot, trainToday e team[0].tr*. Não mexe em foughtToday, nextAt nem day.
IdleFight idleFight(IdleState& s, IdlePet& p, uint32_t t, bool offline);
// Pseudocódigo acima. Devolve as lutas que rodaram; soma os pontos em *points.
uint16_t idleAdvance(IdleState& s, IdlePet& p, uint32_t now, bool offline,
                     uint16_t maxSlots, uint32_t* points);
// Para o loop: se o atraso passa de 7200 s, descarta (sem lutas) e devolve true.
bool idleSkipJump(IdleState& s, uint32_t now);
bool idleReportPending(const IdleState& s);                      // repFights > 0
void idleReportClear(IdleState& s);
```

## Contrato 2 — save (fica com o coordenador)

- Namespace próprio no NVS: `Preferences "tpidle"`, chave `"st"`, blob `IdleState`. O save do pet (`"tamapoke"`) **não muda** e não precisa de migração.
- Leitura: sem a chave, com tamanho diferente de 24 ou com `!idleValid`, usa `idleDefaults` (rota desligada).
- **Ordem de gravação** (I8): primeiro o blob `tpidle`, depois o pet (`pet.save()` no boot; `pendingSave` no loop).
- No loop, o blob só é gravado onde o pet já grava sem travar a tela: `screenOff || dimStage >= 1 || pet.sleeping` (a escrita no NVS congela os dois núcleos por cerca de 1 s). Uma ação do jogador (ligar a rota, fechar o relatório) grava na hora, como os outros toques.
- Backup na SD: `"tpidle"` entra em `NS[]` de `backup.cpp`. É acrescentado no fim, e as cópias antigas continuam valendo.
- Depois da mudança, conferir a linha `nvs=` do boot (o NVS já avisa "CASI LLENA").

## Contrato 3 — integração (`idle.ino`, aba nova)

- **Montagem do `IdlePet`:**
  - `team[0] = petAthlete()` (sports.ino), `levels[0] = pet.level()` e `bonds[0] = pet.bond`.
  - Os dois da fazenda (I4) saem de `farmAthlete(idx, &bond)` (gyms.ino; `idle.ino` vem depois na concatenação) e `farmLevel(farmAt(idx), pet.lastSeenEpoch)`.
  - `energy = pet.energy`. Depois de `idleAdvance`, aplica no pet `energy`, `trAtk/trDef/trSpe` (de `team[0]`), `pet.earn(points, PT_REWARD)` e `pet.markDirty()`.
- **Boot:** em `setup`, lê `seenAntes` do NVS `"tamapoke"` (`getUInt("seen")`) **antes** de `pet.syncClock(e)`. Depois de `syncClock`, com `e != 0`, roda `idleLoad()` e `idleAdvance(maxSlots = 84, offline = (e - seenAntes >= 7200))`. Grava o blob e depois o pet. Com relatório pendente, `idleShowReport = true`.
- **Loop:** `idleLoop()` a cada 60 s. Se `idleSkipJump` não descartar, roda `idleAdvance(maxSlots = 1, offline = false)`.
- **Acordar (I3):** `idleLoop` guarda se a tela estava "dormindo" (`screenOff || dimStage > 0`) e, quando passa a acordada (`!screenOff && dimStage == 0`) com relatório pendente, liga `idleShowReport`. Não fica em `wakeScreen`, que roda a cada toque. O toque que acorda uma tela atenuada já é engolido (`swallowGesture`), então não fecha o painel.
- **Tela do relatório (480x480):** só sobre a **tela principal**. Com outra tela aberta (hub, ginásios, ficha, minijogo, evolução, cerimônia, teclado), espera a volta. O painel mostra lutas, vitórias, pontos, treino (+Atq/+Def/+Vel) e a rota atual (região e nível). Um toque fecha, chama `idleReportClear` e grava. Em `render.ino`/`touch.ino`, só o desvio para o painel.
- **Ginásios (I1):** na lista da região (`renderGymList`), um botão "Rota" de largura útil em y = 380..428, logo abaixo da liga (324..372). A dica `S_GYMS_HINT` desce para y = 444.
  - O botão mostra "Rota: ligada · nv N", "Ligar rota" ou "Rota em <região>" (quando a rota ativa é de outra região).
  - O toque alterna `idleEnable(gyRegion)` / `idleDisable`. Ligar numa região desliga a anterior.
  - Fica cinza e sem toque com a região fechada, e oculto com amigo ou ajudante (`gyFriend >= 0 || gyHelper`).
- **Console:**
  - `IDLESIM h`: simula h horas offline sobre **cópias** do estado e do pet (`offline = true`, ou seja, energia cheia) e imprime lutas, vitórias, pontos e treino. Não grava.
  - `IDLEREPORT`: mostra o painel com números falsos e não grava.
  - `IDLE`: imprime o estado.
- Textos novos só em EN e PT (os outros idiomas caem no inglês). Formatos novos entram em `EXPECTED` de `test/test_i18n.cpp`.

## Testes (`test/test_idle.cpp`, registrado em `SOURCES` do `test/Makefile`)

- 24 h offline a partir de **várias fases** (00h, 15h, 23h): 12 lutas sem descontar energia; treino ≤ 6 por dia local.
- Ligado: 12 horários com energia 100 sem recuperar dão 10 lutas (energia acaba); com `energy < 10`, pula sem luta nem desconto.
- Inelegível: pula e não acumula.
- Virada do dia: os contadores zeram só quando o dia avança.
- 14 dias offline: no máximo 84 lutas, todas nos **7 dias mais recentes**, e `nextAt > now` no fim.
- Rota desligada, `nextAt == 0` ou `now == 0`: nenhuma luta.
- Relógio para trás: nenhuma luta, e `nextAt <= now + 7200`.
- Salto para frente no loop: `idleSkipJump` descarta sem luta.
- `idleValid`: `ver` errado, região inválida e `routeLv` fora de faixa reprovam.
- Saturação: 30 dias sem fechar o relatório deixam `repFights == 255`.
- Time com 0, 1 e 2 favoritos e com a fazenda vazia: a luta roda e respeita as vagas vazias.
- Determinismo: mesmo estado e mesmo `now` dão o mesmo resultado.
- `idleTrainer`: 3 dex diferentes, todos na região e sem lendários nem `R_NONE`, para todas as regiões e 500 sementes.
- `routeLv`: sobe com 3 vitórias, desce com 1 derrota, troca de sinal recomeça e fica entre 0 e 23.
- Simulação de 7 dias com um time de nível 30 em Kanto: taxa de vitória entre 20% e 95% e pontos por dia ≤ 170.

## Divisão do trabalho

| Parte | Quem | Modelo e motivo |
|---|---|---|
| `idle_battle.h` (estado, `idleAdvance`, `idleFight`, regras de tempo), save, `idle.ino` (hooks de boot e loop), `backup.cpp` | coordenador | Risco: dado persistente e tempo |
| `idleTrainer` + testes dele | subagente | `haiku`: mecânico, contrato fechado, conferido pelos testes |
| `test/test_idle.cpp` (lista acima) | subagente | `haiku`: mecânico, contrato fechado |
| Textos EN/PT em `i18n.h`/`i18n.cpp` | subagente | `haiku`: mecânico; o `test_i18n` confere |
| Painel do relatório + botão em Ginásios | subagente | `sonnet`: tela, pede julgamento de layout |
| Roadmap e README | subagente | `haiku`: documentação |

## Checkpoints

1. Plano revisado sem histórico e achados resolvidos. ✔
2. `idle_battle.h` + testes no PC passando (494+).
3. Firmware compila sem aviso novo; `IDLESIM 24` na placa dá 12 lutas.
4. Painel e botão vistos com `SHOT`; o relatório aparece ao acordar a tela.
5. Roadmap atualizado e commit.

## Fase 6, passo 3: trilha de nós

A rota automática e o "Lutar agora" andam pela **trilha de 10 nós** da região (treinador, item, selvagem, líder): ver [FASE6-MAPA.md](FASE6-MAPA.md). O `IdleState` passou a 36 B (`IDLE_VER` 2; o blob v1 de 24 B migra para o nó 1 de todas as regiões). Cada **luta** é um nó; o item não gasta energia nem horário (a mesma ação recolhe o item e luta o nó seguinte). Perder volta ao nó 1; vencer o líder volta ao nó 1 com a volta seguinte, `routeLv` +1 e um prêmio. O treino, o limite de 12 por dia e a recuperação pelo RTC valem como acima. **Duas constantes mudaram** (medidas em FASE6-MAPA.md, seção 10): o `routeLv` sobe com **6** vitórias seguidas (`IDLE_WINS_UP`, era 3) e a vitória paga `2 + diff/8` pontos (`IDLE_WIN_BASE`, era 3: I6 e a regra do nível acima ficam com esses valores novos).

# FASE6-MAPA — trilha de nós nas Rotas (treinador, item, selvagem, líder)

Passo 3 da Fase 6 ([ROADMAP.md](ROADMAP.md)). Decisões: [questionário da Fase 6](../questionario/2026-12-02-fase6-profundidade.md), **D6 a D9** e "Decisões minhas sobre o mapa". Os passos 1 ([FASE6-EFEITOS.md](FASE6-EFEITOS.md)) e 2 ([FASE6-STATUS.md](FASE6-STATUS.md)) já estão integrados. A rota automática vem de [IDLE.md](IDLE.md), o recruta de [TEAM.md](TEAM.md), a tela Rotas de [MENU.md](MENU.md).

**Estado: implementado e testado no PC; firmware compila; capturas em `img/fase6-mapa/`. Ver seção 10 (Medidas e Registro). Não gravado na placa.**

## 1. Objetivo e limites

1. Cada região das Rotas tem uma **trilha de 10 nós**. Tanto a rota automática (a cada 2 h) quanto o "Lutar agora" andam **um nó por vez**, na trilha da região em questão.
2. Tipos de nó: **treinador** (luta), **item** (prêmio, sem luta), **selvagem** (luta 3v3 contra 3 selvagens do bioma; vencer recruta) e **líder** (luta, sempre o nó 10).
3. Vencer o líder: prêmio (pontos e item); a trilha volta ao nó 1 com rivais +1 nível (D7). Perder num nó de luta: volta ao nó 1; a regra do nível −1 por derrota continua (D8).
4. O recruta de 8% por vitória **sai**; só o nó selvagem recruta (D9). O teto de 3 recrutas por 7 dias continua; acima dele, a vitória dá pontos.
5. A rota offline (RTC no boot) anda pela trilha igual à ligada.
6. **Fora de escopo:** bifurcações, confusão e outros status temporários, terrenos, mapa nos Ginásios e na Copa, qualquer mudança no motor `battle.h` (o motor só vê 3v3 e não muda), item novo (tipo de `ITEM_*` novo), tela de mapa separada.
7. Código novo em `idle_trail.h` (lógica pura, testada no PC). Edições nos arquivos existentes: o mínimo (seção 6). Textos novos só em EN e PT-BR.

## 2. Decisões minhas (o questionário não cobre; todas são constantes ou tabelas pequenas)

| # | Decisão | Valor inicial (a medir na seção 8) |
|---|---|---|
| M1 | Trilha **por região** (cada linha de Rotas tem a sua): o "Lutar agora" de uma região e a rota automática de outra não se atrapalham. | — |
| M2 | Layout sorteado **sem guardar**: `trailLayout(region, lap)` é função pura; o estado guarda só o nó e a volta (`lap`) de cada região. Mesma região e mesma volta dão a mesma trilha. | semente `idleHash(0x7A11C0DE ^ region*16 ^ lap)` |
| M3 | Composição: 9 nós sorteados (6 treinadores, 1 item, 2 selvagens, Fisher-Yates com `idleHash` encadeado) e o nó 10 = líder. | 6/1/2/1 |
| M4 | O **item não gasta energia nem horário**: ao chegar num horário (auto) ou num toque (Lutar agora), se o nó atual é item, ele é recolhido e a **mesma** ação luta o nó seguinte. Como o líder é o último, depois de um item sempre há uma luta. A checagem de energia (ligada, 10) é feita **antes** de recolher o item: sem energia, nada muda. | — |
| M5 | Prêmio do item: `IDLE_ITEM_EGG_PCT` (5 %) `ITEM_EGG_RARE` (o `rareEgg` de `battleReward`), senão um item básico de cuidado já existente (`ITEM_CANDY`, `ITEM_MEDICINE`, `ITEM_POTION_STR`, `ITEM_POTION_SPD`) escolhido por sorteio. Sem item novo e sem pontos. O item **só é pago uma vez por volta** (bit `itemDone` da região): quem perde e recomeça passa pelo nó de item sem ganhar de novo (evita farm de ovo por derrota). Não reuso `questLoot` (`fun.h`): ele sorteia amuleto shiny e usa `float`; o único sorteio de prêmio de batalha que existe é o `rareEgg` de `battleReward` (`battle_gym.h:17`), então `IDLE_ITEM_EGG_PCT` o substitui no nó (rnd próprio) e os itens básicos completam. | 5 % |
| M6 | Prêmio do líder: pontos de `battleReward(diff, 0).points` (10 + diff/2; só os pontos, o `rareEgg` de `battleReward` não é usado) **mais** o mesmo sorteio de item com `IDLE_LEADER_EGG_PCT`. O líder luta no mesmo nível dos treinadores (o bônus de nível do plano inicial, +2, foi medido e **removido**: piora o D8) e `routeLv` sobe **+1 uma única vez** (teto `IDLE_ROUTE_MAX`; o líder **zera `streak`** em vez de aplicar a regra das `IDLE_WINS_UP` vitórias, para não subir 2 degraus numa luta) como "rivais +1 nível" (D7). **Aviso ao usuário:** `idleFoeLevel` limita o nível a média + 2 degraus (`IDLE_FOE_OVER_MAX`), então com `routeLv >= 5` o +1 de `routeLv` já não muda o nível; **na prática D7 vale só por: layout novo (`lap+1`), `routeLv` +1 (que o teto anula depois de 5) e o prêmio**. O ajuste de constantes da seção 10 (`IDLE_WINS_UP` 6) não muda isso. | ovo 20 % |
| M7 | Selvagem: mesma função de sorteio dos 3 rivais (`idleTrainer` já escolhe 3 espécies de **um bioma**), com a semente `^ trilha tipo selvagem`. Quem entra: o de **maior soma das 6 bases** (`battleBase(dex, 0..5)`), empate no menor índice; se a forma básica dele não serve (já na fazenda, é o pet, `teamBaseForm == 0`), o próximo mais forte. Teto semanal cheio, sem SD ou sem candidato: a vitória dá os pontos normais e não recruta. Recrutou: **sem pontos** na luta ("pontos em vez do recruta", D9). Fila de recrutas cheia (`nRec >= TEAM_PEND_MAX`): não recruta e paga os pontos. O recrutamento é decidido **antes** de somar os pontos. | — |
| M8 | Os pontos das demais vitórias (treinador, selvagem sem recruta) passam a `IDLE_WIN_BASE + diff/8` com base 2 (era 3; ajuste pós-medição, ver seção 10); o treino (+1 em rodízio, teto 6/dia) vale em toda vitória, inclusive selvagem e líder. `routeLv`/`streak` seguem as regras de IDLE.md com **6** vitórias seguidas para subir (era 3, ajuste pós-medição) e 1 derrota para descer, em toda luta. | — |
| M9 | `lap` tem 4 bits (volta 0..15 e recomeça em 0). Só muda o **layout**; o nível dos rivais vem de `routeLv`. | — |
| M10 | O limite de 12 lutas por dia e o intervalo de 2 h valem por **luta**: item não conta. | — |
| M11 | `routeLv` e `streak` continuam **globais** (como hoje: trocar de região mantém `routeLv`); só o nó/volta é por região. Vitória de líder ou derrota numa região mexe no nível de todas. O relatório só conta o que a rota automática fez; o "Lutar agora" não soma em `rep*` (como hoje). | — |

## 3. Contratos

### 3.1 `idle_trail.h` (novo, puro: só `idle_trainer.h` e `battle_data.h`)

```cpp
constexpr uint8_t TRAIL_LEN = 10;
enum : uint8_t { NODE_TRAINER = 0, NODE_ITEM, NODE_WILD, NODE_LEADER, NODE_KINDS };
// layout de (region, lap): out[0..8] = 6 NODE_TRAINER, 1 NODE_ITEM, 2 NODE_WILD embaralhados; out[9] = NODE_LEADER
void trailLayout(uint8_t region, uint8_t lap, uint8_t out[TRAIL_LEN]);
// prêmio de item: kind 0..4 (ver IDLE_ITEM_KIND abaixo); pct em % de ovo raro
uint8_t trailItemRoll(uint32_t rnd, uint8_t eggPct);
// espécie mais forte (soma das 6 bases) dos 3; devolve a ordem 0..2 do mais forte ao menos forte
void trailStrongestOrder(const int16_t foes[3], uint8_t order[3]);
```
`lap` é usado `& 15`. `region >= REGION_COUNT` dá `out` todo `NODE_TRAINER` com o líder no fim (nunca chamado em produção).

### 3.2 `IdleState` v2 (`idle_battle.h`; blob `tpidle`/`"st"`)

| Campo novo | Tipo | Unidade |
|---|---|---|
| `uint8_t trail[REGION_COUNT]` (9) | por região: **nibble baixo = nó atual 0..9** (0 = nó 1), **nibble alto = volta 0..15** | índice / contador |
| `uint8_t repItems` | itens ganhos no relatório (satura em 255) | unidades |
| `uint8_t repLeaders` | líderes vencidos no relatório (satura em 255) | unidades |
| `uint8_t itemDone[2]` | bitmask por região (bit `r` de 0..8, little-endian em 2 bytes): o item do nó de item da volta atual já foi pago. Zerado na vitória do líder daquela região | bit |
| `uint8_t pad` | zero | — |

Os campos de 0 a `repPoints` não mudam de posição nem de tipo (offsets 0..21). `sizeof(IdleState) == 36` (v1 era 24; 22 B úteis + 2 de padding). `IDLE_VER = 2`. `idleDefaults` zera tudo (nó 1, volta 0 em todas). `idleValid`: `ver == 2`, regra antiga, e **todo** `(trail[r] & 15) < TRAIL_LEN` (cuidado com a precedência) e `itemDone[1] < 2` (só 9 bits). Ajudantes: `trailNode(s, r)`, `trailLap(s, r)`, `trailSet(s, r, node, lap)`.

**Migração (formato antigo começa no nó 1):** o blob v1 tem **24 bytes e `ver == 1`**. `idleMigrateV1(IdleState& out, const uint8_t* blob24)`: `out = {}`, copia **só os 22 primeiros bytes** (os 2 últimos são padding do v1 e cairiam em `trail[0..1]`), `ver = 2`. `idleLoad` (idle.ino) lê o tamanho do blob: 36 → lê direto; 24 → lê e migra; outro tamanho → `idleDefaults`. Depois `idleValid`. O blob v1 nunca é gravado de volta; o próximo `idleSave` grava 36.

### 3.3 `IdlePet` e `IdleFight`

```cpp
struct IdlePet { ...campos atuais...;  uint8_t itemGain[IDLE_ITEM_KINDS]; };   // itens ganhos desde o último idleApply
struct IdleFight { bool fought, won; uint8_t points; int8_t trainStat;
                   uint8_t node;        // NODE_* do nó lutado (valido se fought)
                   uint8_t items;       // itens recolhidos nesta chamada (item do nó + prêmio do líder), 0..2
                   int8_t itemKind; };  // último item (índice 0..4), -1 = nenhum
constexpr uint8_t IDLE_ITEM_KINDS = 5;
static const uint8_t IDLE_ITEM_ID[IDLE_ITEM_KINDS] = { ITEM_CANDY, ITEM_MEDICINE, ITEM_POTION_STR, ITEM_POTION_SPD, ITEM_EGG_RARE };
```
`idleApply` (idle.ino) passa a receber `IdlePet&` (não const), soma `itemGain` em `pet.bag[IDLE_ITEM_ID[k]]` (teto 999, como `bag` em todo o projeto) e zera `itemGain`; os 3 chamadores (`idleBoot`, `idleLoop`, `routeFight`) usam `p` local. `IdleFight f = {false, false, 0, -1, NODE_TRAINER, 0, -1, -1}` (todos os campos, para `itemKind` não nascer 0). `IdleFight` ganha também `int8_t itemKind2` (o item anterior quando o nó de item e o líder dão um cada; a tela lista os dois). `IDLE_ITEM_KINDS` mora em `idle_trail.h`; `idleReportClear` também zera `repItems` e `repLeaders`.

### 3.4 `idleFightRun` (a luta de um nó; mesma assinatura)

```
se region >= REGION_COUNT ou team[0].dex < 1: não luta
se !offline: se energy < 10: não luta (sem mudar nada); senão energy -= 10      // M4: antes do item
node = trailNode(s, region); layout = trailLayout(region, trailLap(s, region))
se layout[node] == NODE_ITEM: node++; se bit itemDone[region] == 0: marca o bit, item (rnd = idleHash(seed + 3)), ++repItems, itemGain[k]++
kind = layout[node]                                   // TRAINER, WILD ou LEADER (item nunca é o último)
seed = idleHash(t ^ dex<<16 ^ region ^ salt ^ (node+1)<<24)
foes = idleTrainer(region, kind == WILD ? seed ^ 0x57174D : seed)
foeLv = idleFoeLevel(p, s)                              // o líder usa o mesmo nível dos treinadores
luta como hoje (battleGymInit(..., rivalStatus = true))
vitória:  treinador -> node++, pontos IDLE_WIN_BASE (2) + diff/8
          selvagem  -> node++; tenta recrutar (3.5); recrutou -> pontos 0, senão IDLE_WIN_BASE + diff/8
          líder     -> node = 0, lap++, zera itemDone[region], routeLv++ (teto), streak = 0, pontos 10 + diff/2, item do líder (eggPct do líder), ++repLeaders
          em toda vitória (o líder só pula a regra do streak): streak/routeLv, treino, repWins, repPoints como hoje
derrota:  node = 0 (lap igual); streak/routeLv como hoje (−1 nível)
trailSet(s, region, node, lap)
```
`foughtToday`, `nextAt` e `day` continuam fora (como hoje). Se `idleFightRun` não lutar (sem energia), o estado **não muda** (nem item). Um `trail` com nó ≥ 10 (estado inválido) é tratado como nó 0 dentro da função (defesa; `idleValid` já barra no load). O estado do replay (`BattleState`/`BattleLog`) continua do chamador.

### 3.5 Recruta (`team.h`)

`teamRecruitRoll` (com `TEAM_CHANCE_PERMILLE = 80`) é **removida** e substituída por `teamRecruitWild(TeamState&, uint32_t t, const int16_t foes[3], bool farmOk, int16_t petDex, uint8_t* farmReg)`: sem sorteio de chance; mesmas guardas (`!farmOk || !t`, `teamRecentCount >= TEAM_CAP`), candidatos pela ordem de `trailStrongestOrder`, primeira forma básica que serve; marca `farmReg` e `teamStampRecruit`. Devolve a dex ou 0. `TeamState` e o blob `tpteam` **não mudam** (`TEAM_VER` fica).

### 3.6 Tipos e unidades de tela (480x480)

Cada linha das Rotas (`routes.ino`) ganha uma **faixa de 10 marcas** (uma por nó): círculo cheio = treinador, losango = item, triângulo = selvagem, estrela/círculo grande = líder; nós já vencidos em cor de acerto, o atual com anel, os futuros em cinza. O texto da linha continua "Região · nv N". Após a luta, o título do replay (`gyFoeTitle`) vira "Região - Tipo". O painel do relatório ganha uma linha "Trilha n/10 · itens · líderes". Console: `IDLE` imprime o nó/volta da região ativa.

## 4. Arquivos

| Arquivo | Mudança |
|---|---|
| `idle_trail.h` (novo) | 3.1 |
| `idle_battle.h` | `IdleState` v2, `idleValid`, `idleMigrateV1`, `idleFightRun` (3.4), `IdlePet.itemGain`, `IdleFight` |
| `team.h` | `teamRecruitWild` no lugar de `teamRecruitRoll`; sai `TEAM_CHANCE_PERMILLE` |
| `idle.ino` | `idleLoad` (migração), `idleApply` (itens), linha do console `IDLE`, relatório falso |
| `routes.ino` | faixa de nós por linha; `routeFight` copia `trail[region]` de volta e mostra tipo/itens |
| `gyms_battle.ino` | `renderGymBattleRewards` hoje sai cedo com `gyRewardPts == 0` e põe treino e ovo na mesma linha (y=348): nas Rotas passa a mostrar também sem pontos (recruta, item), com o item numa linha própria; `gyRouteItem` (int8, -1 = nenhum) é variável nova ao lado de `gyRouteTrain` |
| `idle_ui.ino` | uma linha de trilha no painel (itens e líderes do relatório) |
| `i18n.h`, `i18n.cpp` | textos novos só EN e PT-BR, demais `nullptr` com o mesmo número de entradas |
| `test/test_idle_trail.cpp` (novo), `test_idle.cpp`, `test_team.cpp`, `test_battle_wx.cpp` (sizeof), `test_i18n.cpp`, `test/Makefile` | testes e formatos. `test_menu.cpp`, `test_lazer.cpp`, `sim_battle.cpp` e `test/test_tools.py` (`ARGS_S`) **não precisaram mudar** (compilam e passam; o formato novo só tem `%u`) |
| `test/sim_battle.cpp` | chama `idleFightRun`: conferir que compila |
| `docs/battle/TEAM.md` | a queda de energia (I8) antes aceitava "no máx. 1 recruta extra" por ser sorteio; agora é determinístico: reescrever a nota |
| `test/sim_trail.cpp` + `test/sim_trail.sh` (novos) | simulação da seção 8 |
| `docs/battle/IDLE.md`, `TEAM.md`, `ROADMAP.md`, este doc | tabelas e Medidas |

`battle.h`, `battle_gym.h`, `battle_data.h`, `gyms.ino` ficam como estão.

## 5. Determinismo e compatibilidade

- Mesmo `IdleState`, `IdlePet` e `t` dão a mesma luta (a semente ganha o nó, então lutas seguidas diferem entre si).
- Estado v1 (24 B) sobrevive: nó 1 em todas as regiões, `routeLv`/`streak`/agenda preservados.
- Ordem de gravação (I8) não muda: tpidle → tpteam → pet. `backup.cpp` copia blob por namespace sem olhar o tamanho (conferir).

## 6. Checkpoints (resultado observável + validação)

| # | Resultado | Validação |
|---|---|---|
| C0 | Plano revisado sem histórico e achados resolvidos | seção 9 |
| C1 | `idle_trail.h` + testes | `test_idle_trail`: layout 6/1/2/1, líder em 10, estável por `(region, lap)`, 16 voltas e 9 regiões; `trailItemRoll` e `trailStrongestOrder` (empate, ordem) |
| C2 | Estado v2 e migração | testes: `sizeof == 36`, offsets 0..21 iguais ao v1 (`offsetof`), `idleValid` rejeita nó 10..15 em qualquer região e `itemDone[1] >= 2`, blob v1 de 24 B com lixo nos 2 bytes finais migra para nó 1 em todas as regiões, `ver` errado reprova |
| C3 | `idleFightRun` com nós | testes: treinador/selvagem/líder avançam o nó certo; derrota volta ao nó 1 e mantém `lap`; líder: `lap+1`, `routeLv+1`, pontos e item; item não gasta energia nem horário (a mesma chamada luta o nó seguinte), item pago uma vez por volta (perder e recomeçar não paga de novo), líder não sobe `routeLv` 2 degraus com 2 vitórias já acumuladas, sem energia não muda nada, nó ≥ 10 vira 0; 24 h offline seguem dando 12 lutas; `idleAdvance` com 14 dias; determinismo; trilha por região independente |
| C4 | Recruta só no selvagem | `test_team` reescrito: sem sorteio, o mais forte entra, ordem de reserva, teto 3 em 7 dias, sem SD/sem candidato dá pontos; treinador nunca recruta |
| C5 | Textos EN/PT-BR | `python tools/test_i18n_formats.py`, `test_tools.py` (`ARGS_S`), `test_i18n` |
| C6 | Simulação registrada em "Medidas" | seção 8 |
| C7 | Firmware compila | `arduino-cli compile --warnings=all` no WSL (`bash -lc`), FQBN do projeto; **sem aviso novo** nos arquivos tocados (diff contra o HEAD); flash/RAM antes e depois |
| C8 | Capturas da tela | simulador SDL de `sim/`: Rotas com a faixa de nós, resultado de uma luta de nó, painel do relatório |
| C9 | Revisão sem histórico do código e commit no branch (sem push, sem merge) | revisor novo recebe só caminhos e contratos |

## 7. Riscos

| Risco | Tratamento |
|---|---|
| D8 (perder = nó 1) deixa o líder inalcançável | simulação mede luta média até o líder por região e nível; se passar de ~60 lutas, o plano propõe ajuste (ex. bônus do líder menor) **sem trocar D8** |
| Economia sobe de 103 pts/dia (Sinnoh já está em 103,1) | o item não paga pontos, selvagem com recruta não paga, líder paga uma vez por volta; medir com `econ_week` (ver 8) |
| Recruta explode com a trilha (mais selvagens vistos por resets) | o teto 3/7 dias limita; medir recrutas/semana |
| Migração com lixo nos bytes de padding do v1 | `idleMigrateV1` copia 22 B e zera o resto; teste com lixo |
| Item dentro do mesmo horário confunde "12 lutas por dia" | M4/M10 e teste de 24 h |
| `routeLv` com teto de 2 degraus (`IDLE_FOE_OVER_MAX`) anula o "+1 nível" depois de `routeLv >= 5` | registrado e levado ao usuário (seção 10); o bônus fixo do líder foi medido e removido; não reabro o teto |
| Blob de 36 B no NVS | uma chave só; checar a linha `nvs=` do boot (não gravo na placa) |

## 8. Simulação (`test/sim_trail.cpp`, semente fixa)

1. Lutas, em média, até o líder (a partir do nó 1), em regiões 0/3/6, times de nível 25/40/60, 5 mil trilhas por cenário; distribuição (média, mediana, p90) e % de trilhas que chegam ao líder em 12 lutas.
2. Vitória por tipo de nó (treinador, selvagem, líder) e vitória geral da rota (a calibração de TEAM.md era 75–80 %).
3. Recrutas por semana com a trilha (meta: não passar do teto 3) e nº de itens e ovos raros por semana, **também com um time fraco que perde e recomeça** (o ovo raro só sai nos Ginásios hoje e vale 30 pontos na loja; meta: no máximo ~1 ovo raro por semana na média, ajustando `IDLE_*_EGG_PCT`).
4. Economia: `make -C test econ` com a trilha: pontos/dia entre ~30 e ~103; comparar com a linha de base do HEAD (Kanto 53,9, Johto 72,9, Sinnoh 103,1).
5. Ginásios: vitória de 10 mil lutas entre 30 % e 60 % (os Ginásios não mudam; é só para registrar que o motor segue igual).
6. Se algum limite estourar, ajusto `IDLE_ITEM_EGG_PCT`, `IDLE_LEADER_EGG_PCT` e a proporção dos nós, e registro.

## 9. Revisão independente

Revisor `general-purpose` novo, só leitura, sem a conversa; recebeu só caminhos e critérios (ele não rodou teste nem compilação: `NOT_RUN` para ele). A paráfrase bateu. Premissas que ele conferiu no código e estavam certas: layout 22 B úteis + 2 de padding do v1, 36 B do v2, um único chamador de produção de `teamRecruitRoll`, leitores de `sizeof(IdleState)`, `backup.cpp` sem olhar tamanho, `ITEM_*`, `battleBase`, `REGION_COUNT`. Achados e destino:

- **1** `battleReward(diff, rnd)` tem 2 argumentos e `rareEgg` fixo em 10 % → M5/M6 corrigidos.
- **2** líder subia `routeLv` 2 degraus com streak 3 → o líder zera `streak` (M6, 3.4).
- **3** o teto de 2 degraus anula o +1 de `routeLv` → dito na M6 como aviso ao usuário; o bônus fixo do líder é decisão minha.
- **4** `renderGymBattleRewards` sai cedo sem pontos e treino/ovo dividem a linha → seção 4.
- **5** por que não `questLoot` → explicado em M5.
- **6** farm de item e ovo por derrota → item pago uma vez por volta (`itemDone`); simulação com time fraco (8.3).
- **7** ordem do recruta, fila cheia → M7.
- **8** TEAM.md (queda de energia) → seção 4.
- **9** precedência de `&` → 3.2. **10** `idleApply` não const → 3.3. **11** inicializador de `IdleFight` → 3.3.
- **12/13** relatório não soma o "Lutar agora" e `routeLv` global → M11.
- **14** testes que chamam `idleFightRun` (`test_menu`, `test_lazer`, `sim_battle`) → seção 4.
- **15** relatório e console são extras: mantenho uma linha no painel (itens e líderes, senão o item de uma rota offline é invisível) e a linha do `IDLE`; capturas ficam (o usuário pediu).
- **Faltava definir (resolvido):** como a tela mostra item sem pontos (seção 4); meta de ovos (8.3).

## 10. Medidas e Registro

### Medidas (PC, semente fixa; `test/sim_trail.sh`, `make -C test econ`)

**Ajuste pós-medição (decisão do usuário: "ajustar D8/D7").** A 1ª medição (com D8 e a regra antiga, `IDLE_WINS_UP` = 3) deu ~140 a >1000 lutas até o líder: 9 vitórias seguidas a ~75 % dão ~7 % por tentativa, e o elástico do `routeLv` (3 vitórias seguidas subiam o nível dos rivais) deixava o líder mais difícil que a média. D8 **não** mudou (perder volta ao nó 1; nível −1 por derrota). Mudei duas constantes da rota, medidas em conjunto: **`IDLE_WINS_UP` 3 → 6** (o `routeLv` sobe com 6 vitórias seguidas) e **`IDLE_WIN_BASE` 3 → 2** (pontos por vitória `2 + diff/8`, para a vitória mais frequente não estourar a economia). Alternativas medidas: sem subida por sequência (líder em ~20 lutas, mas economia 118,3 em Sinnoh, fora da faixa); `IDLE_WINS_UP` 4 (líder em 70–250 lutas, economia 104,9); `IDLE_WINS_UP` 6 com base 3 (economia 114,6); 5 com base 2 (100,4, líder não medido por inteiro). Antes disso, o bônus de nível do líder +2 também foi medido e removido.

**Lutas até vencer o líder** (a partir do nó 1, 1000 trilhas por cenário, time Charmander/Pikachu/Geodude; `routeLv` e `streak` evoluem como na rota de verdade; corte em 3000 lutas):

| Região | Nv | média | mediana | p90 | em ≤12 lutas | vit. treinador | vit. selvagem | vit. líder |
|---|---|---|---|---|---|---|---|---|
| 0 | 25 | 39,8 | 32 | 78 | 11,0 % | 80,8 % | 82,8 % | 69,6 % |
| 0 | 40 | 37,9 | 29 | 73 | 12,6 % | 80,9 % | 83,4 % | 71,4 % |
| 0 | 60 | 42,7 | 32 | 83 | 10,4 % | 80,0 % | 82,8 % | 68,9 % |
| 3 | 25 | 40,2 | 30 | 81 | 10,8 % | 82,4 % | 80,8 % | 66,7 % |
| 3 | 40 | 33,9 | 27 | 63 | 15,4 % | 82,9 % | 82,6 % | 70,8 % |
| 3 | 60 | 37,9 | 30 | 72 | 12,1 % | 82,2 % | 81,3 % | 70,6 % |
| 6 | 25 | 49,2 | 36 | 101 | 10,0 % | 81,6 % | 87,3 % | 61,7 % |
| 6 | 40 | 48,0 | 37 | 100 | 12,5 % | 81,8 % | 88,4 % | 60,7 % |
| 6 | 60 | 63,2 | 47 | 137 | 10,2 % | 80,2 % | 87,0 % | 57,9 % |

- Em média o líder cai em **34 a 63 lutas** (3 a 5 dias a 12 lutas por dia; antes: 140 a 1147). Cerca de 10 a 15 % das trilhas chegam a ele no 1º dia. D8 segue valendo: a maioria das trilhas termina em derrota antes do líder.
- Vitória geral da rota: 80,5 % a 82,9 % (antes 74,4–75,7 %; a calibração de TEAM.md era 75–80 %). O teste da tabela de vitórias passou a aceitar 70–90 %.
- **Uma semana** (84 lutas, região 3): time nv 5: 3,05 líderes/semana, 6,8 itens, **0,89 ovo raro**; time nv 40: 2,06 líderes, 4,8 itens, 0,59 ovo raro (meta ≤ ~1 ovo/semana, com `IDLE_ITEM_EGG_PCT` 5 % e `IDLE_LEADER_EGG_PCT` 20 %; com 10 % e 50 % davam 1,3 a 2,0).
- **Recrutas:** 3,00 por semana em todos os saves simulados (o teto de 3 em 7 dias é sempre atingido; antes: média 2,5); em 8 semanas, 24.
- **Economia** (`make -C test econ`; rota automática 12/dia): Kanto 48,9, Johto 67,3, Sinnoh **102,6** pontos/dia (HEAD: 53,9 / 72,9 / 103,1). Com 6/dia: 37,1 / 51,9 / 74,4 (HEAD 40,6 / 53,4 / 75,7); com a rota apagada: 26,4 / 32,4 / 47,7 (HEAD 27,3 / 34,6 / 49,1; o mínimo já estava um pouco abaixo de ~30 no HEAD). Faixa ~30–103 mantida na rota ligada.
- **Ginásios** (motor e `battle_gym.h` sem diff; `test/sim_status.sh`, 10 mil lutas): nível 30: 37,5 % sem status do rival e 36,7 % com; nível 60: 46,3 % e 47,0 %. Faixa de 30–60 % mantida (os Ginásios não usam a trilha).
- Testes: 589 passam (571 antes), 0 falham; também sob AddressSanitizer e UBSan (`make -C test asan`, medido antes do ajuste de constantes). `python tools/test_i18n_formats.py` OK (610 ids). Firmware (`arduino-cli compile --warnings=all`, medido antes do ajuste de constantes, que só troca números): 2.198.219 B de flash (69 %; HEAD 2.193.047) e 79.908 B de RAM (HEAD 79.884); nenhum aviso nos arquivos tocados (os avisos do build vêm de `console.ino`, `sdmon.cpp`, `farm_ui.ino`, `pet.cpp`, `TamaPoke.ino`, `pokedex.ino`, `gyms.ino` e de bibliotecas).

### Registro

- Implementado: `idle_trail.h` (novo), `IdleState` v2 (36 B), `idleFightRun` com nós, `idleMigrateV1`, `teamRecruitWild` no lugar de `teamRecruitRoll`, faixa de 10 marcas em cada linha das Rotas, resultado com nota/itens, linha de trilha no relatório, console `IDLE` com nó/volta e `IDLETRAIL r n [volta]` (de prova).
- Decisões minhas fechadas na implementação: sem bônus de nível para o líder; `IDLE_WINS_UP` 6 e `IDLE_WIN_BASE` 2 (alteram a regra I6 de IDLE.md); item pago uma vez por volta; `routeLv` global; líder zera `streak`.
- Não feito / não provado: teste na placa (não gravada); a ordem de gravação (I8) deixa um risco de dado: o `itemDone` vai para a `tpidle` antes de o item entrar na mochila do pet, então uma queda de energia entre as duas gravações perde o item (e o ovo raro) daquela luta, nunca o paga duas vezes (o mesmo vale para os pontos); nenhuma leitura de um blob v1 real do NVS (só o teste com lixo no padding e a leitura por tamanho em `idleLoad`, que não roda no PC); leitura do blob de 36 B no NVS e a linha `nvs=` do boot; recrutar de verdade na SD (o simulador não tem a granja de verdade em todos os caminhos); capturas do nó selvagem com a celebração do recruta.
- Conferido: `idle_trail.h`, `idle_battle.h`, `team.h`, `idle.ino`, `routes.ino`, `gyms_battle.ino`, `idle_ui.ino`, `i18n.h/.cpp`. Contrato: `IdleState.trail[9]` uint8 (nibble baixo = nó 0..9, alto = volta 0..15) por região; `itemDone[2]` uint8 (bitmask de 9 regiões); `repItems`/`repLeaders` uint8 saturados; `IdleFight.node` uint8 `NODE_*`, `items` uint8, `itemKind` int8 (-1 = nenhum, 0..4 = `IDLE_ITEM_ID`); `IdlePet.itemGain[5]` uint8 (unidades).

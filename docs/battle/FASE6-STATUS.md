# FASE6-STATUS — veneno, queimadura, paralisia, sono e congelamento nas lutas 3v3

Passo 2 da Fase 6 ([ROADMAP.md](ROADMAP.md)). Decisões: [questionário da Fase 6](../questionario/2026-12-02-fase6-profundidade.md) (vale **D5**: os 5 clássicos; o status acaba com a luta; a IA do rival usa golpes de status pelas mesmas regras; cada status vira evento no log de 4 bytes). O passo 1 (efeitos e clima) está em [FASE6-EFEITOS.md](FASE6-EFEITOS.md) e já está em `mods`. A trilha com nós (D6–D9) é o passo 3 e **não** entra aqui.

**Estado: plano revisado sem histórico (seção "Revisão independente"); achados incorporados abaixo. Etapa B concluída; revisão de código sem histórico feita (ver Registro).**

## 1. Objetivo e limites

1. Cinco status no motor `battle.h`: veneno, queimadura, paralisia, sono, congelamento. Um status por Pokémon por vez, e **só vale dentro da luta** (`battleInit` zera tudo; rota, Ginásio e Copa já curam entre lutas, e a Copa passa só o HP, `startHp`).
2. Fontes (seção 3): **5 suportes novos** (ids 24..28, um por status) e **1 passiva nova** (id 29) que dá status a quem acerta o dono.
3. A IA (a mesma dos dois lados) usa os suportes de status; o rival os usa pelas mesmas regras (seção 4).
4. Cada mudança de status vira evento no log de 4 bytes e o replay mostra (texto + marcador no Pokémon).
5. **Fora de escopo:** confusão, atração e status temporários (D5); cura de status (Heal Bell/Aromatherapy ficam no banco de ideias: o status acaba com a luta); terrenos; Transform/Trace; trilha (passo 3); qualquer mudança nos suportes/passivas padrão das espécies.
6. Mudanças nos arquivos existentes são mínimas; a lógica pura de status mora em `battle_status.h` (novo). Texto novo só em EN e PT-BR.

## 2. Contrato do motor

### 2.1 Estado

```cpp
// battle_status.h (novo, sem dependência de BattleMon)
enum : uint8_t { BS_NONE = 0, BS_POISON, BS_BURN, BS_PARALYSIS, BS_SLEEP, BS_FREEZE, BS_COUNT };
// battle.h: BattleMon ganha  uint8_t status, statusT;   // BS_*; statusT = "ações que ainda perde" (sono, congelamento)
```
`BattleState` não ganha campo, mas `sizeof` cresce 12 B (2 por Pokémon × 6). `s = {}` zera os status. Nenhum campo existente se move: `BattleMon` hoje tem 36 B sem padding e `status`, `statusT` (depois de `tauntT`) mantêm 38 B sem padding (conferido pelo revisor).

### 2.2 Regras (valores iniciais, a calibrar na simulação)

| Status | Aplicação | Efeito | Fim |
|---|---|---|---|
| Veneno | imune: tipo Venenoso e Aço | no fim de cada turno, perde `max(1, maxHp/8)` | só com a luta |
| Queimadura | imune: tipo Fogo | no fim de cada turno, perde `max(1, maxHp/16)`; os ataques de quem usa Atq (`st[0] >= st[2]`, a mesma regra de `battleDamage`) causam ×1/2 | só com a luta |
| Paralisia | imune: tipo Elétrico | Vel ×1/2 na ordenação; a cada ação, 25% de perdê-la | só com a luta |
| Sono | sem imunidade | `statusT = 1 + rng % 3`: perde essa quantidade de ações; na tentativa seguinte acorda e age | acorda sozinho (`BE_STATUS_END`) |
| Congelamento | imune: tipo Gelo | a cada tentativa de agir: 25% de descongelar e agir; senão perde a ação. `statusT = 3` é o máximo de ações perdidas (depois descongela com certeza). Ataque de tipo Fogo (`type1`) que acerta o congelado e não o derruba também o descongela | descongela (`BE_STATUS_END`) |

- Só entra em Pokémon vivo, sem status, e não imune; senão o golpe/suporte vira ataque (como os demais suportes sem alvo elegível).
- A imunidade vale para os dois tipos do defensor (`type1`/`type2`).
- Proteger **não** bloqueia suporte de alvo (regra do passo 1: só ataque é bloqueado).
- O status entra no mesmo turno: quem foi dormido por um suporte mais rápido perde a ação daquele turno.
- Susto (`flinched`) tem precedência: se perdeu a ação por Susto, o contador de sono/congelamento não gasta.
- O dano de veneno/queimadura pode derrubar. Não atravessa Resistente (que só trata ataque). Regenerar cura antes do dano do status no mesmo fim de turno.
- **Determinismo:** só consome `rng` quando há status (sono: 1 rolagem ao aplicar; congelamento e paralisia: 1 por ação do afetado; passiva: 1 por golpe recebido quando o atacante pode receber o status). Luta sem status e sem as fontes novas é **bit a bit igual** à de antes (teste golden, seção 6).

### 2.3 Passiva 29 (Contágio) — status por tipo do dono

Quando um **ataque** acerta o dono e ele sobrevive, se o atacante pode receber o status e uma rolagem de 30% passa, o atacante o recebe. O status depende dos tipos do dono (`type1` ou `type2`, achado M1 do revisor: Volcarona Inseto/Fogo tem de queimar), na ordem Fogo → queimadura, Elétrico → paralisia, Gelo → congelamento, Planta → sono; sem nenhum desses → veneno. Não dispara se o ataque foi bloqueado por Proteger (não há acerto) e vale para o dono que de fato foi atingido (com Isca, o Pokémon alvo do golpe). (Escolha minha: um id só em vez de um por habilidade de origem, para caber na máscara e valer igual para quem a escolher no disco.) Origens (PokeAPI): `static`, `flame-body`, `poison-point`, `effect-spore`, `poison-touch`. Não bloqueia nem muda o dano.

### 2.4 Eventos novos (log de 4 bytes: `turn, actor, type, value`; tipos 0..42 já usados)

| Tipo | Significado | `actor` | `value` |
|---|---|---|---|
| `BE_STATUS` (43) | `actor` (nibble baixo) deu o status ao `target` (alto) | origem\|alvo<<4 (suporte: usuário→alvo; Contágio: dono→atacante) | `BS_*` (1..5) |
| `BE_STATUS_SKIP` (44) | `actor` perdeu a ação | slot\|0xF0 | `BS_*` (sono, congelamento ou paralisia) |
| `BE_STATUS_END` (45) | o status de `actor` acabou (acordou, descongelou) | slot\|0xF0 | `BS_*` (sono ou congelamento) |
| `BE_STATUS_DMG` (46) | `actor` perdeu HP por veneno/queimadura | slot\|0xF0 | HP restante em escala 0–255; **0 = caiu** (mesma escala de `battleHpValue`) |

- `BE_SUPPORT` (37) continua indicando o uso do suporte (id 24..28), logo antes do `BE_STATUS`.
- O replay (`battle_replay.h`) agrupa `BE_STATUS` na ação do suporte/ataque que o causou (como já faz com `BE_HEAL`/`BE_STAGE`/`BE_WEATHER`); `SKIP`, `END` e `DMG` são ações próprias. `ReplayView` ganha `uint8_t status[6]`. O `BE_STATUS_DMG` com `value` 0 zera o HP da vista.
- **Orçamento do log (511):** o pior caso de antes era 217. O status soma no máximo 6 `DMG` + 6 `SKIP` por turno; a simulação mede o novo máximo e o `overflow` segue como hoje (o motor continua a luta).

### 2.5 Ids, máscara e `sel`

- Suportes: 24 Envenenar `EFF_POISON`, 25 Queimar `EFF_BURN`, 26 Paralisar `EFF_PARALYZE`, 27 Dormir `EFF_SLEEP`, 28 Congelar `EFF_FREEZE`. Passiva: 29 Contágio `EFF_CONTACT`. `sel = id + 1` (máx. 30) cabe em `uint8_t`; **valores salvos (`sksup`, `skpas`, `PetRec v6`) não mudam de significado**: sem migração e sem bump de versão.
- Suportes válidos: 0..9, 12..19, 24..28. Passivas válidas: 9..11, 20..23, 29.
- `BATTLE_SKILL_MASK` (uint32) usa os bits livres 25..31: **bits 25..29 = suportes 24..28 (bit = id + 1); bit 30 = passiva 29**. Sem mudar o tipo nem o tamanho da tabela (flash igual). `battleSupportMask` passa a devolver 23 bits "um por opção" (`(m & 0x3FFFF) | (m >> 25 & 0x1F) << 18`) e `battlePassiveMask` 8 bits (`... | (m >> 30 & 1) << 7`). `skills.h`: `SKILL_SUPPORT_BITS` 23, `SKILL_PASSIVE_BITS` 8, `SKILL_OPT_MAX` 23; `skillSupportBit/IdOfBit` e `skillPassiveBit/IdOfBit` ganham o trecho novo (suporte: id 24..28 ↔ bit 18..22; passiva: id 29 ↔ bit 7). Com o disco: todas as 23 e 8 opções.
- Padrões: **não mudam** (`BATTLE_TBL` e `TYPE_DEFAULT_SUPPORT` iguais; o suporte padrão da espécie continua no código de 4 bits que não comporta os ids 24+). Os suportes novos entram como opções (máscara) e como padrão do **rival** pela regra da seção 4.

## 3. Quais golpes e habilidades dão cada status (origem na PokeAPI)

Mesma fonte e mesmo critério de `tools/gen_battle.py` (`effect_sets`: qualquer geração/método). Contagem de espécies 1..1025 (medida nos CSVs):

| Id | Nome (PT) | Golpes de origem | Espécies |
|---|---|---|---|
| 24 | Envenenar | toxic, poison-powder, poison-gas, toxic-thread | 812 |
| 25 | Queimar | will-o-wisp | 133 |
| 26 | Paralisar | thunder-wave, stun-spore, glare, nuzzle, zap-cannon | 354 |
| 27 | Dormir | spore, sleep-powder, hypnosis, sing, lovely-kiss, grass-whistle, yawn, dark-void | 258 |
| 28 | Congelar | ice-beam, blizzard, freeze-dry, powder-snow | (a medir no gerador) |
| 29 | Contágio (passiva) | static, flame-body, poison-point, effect-spore, poison-touch | ~80 |

A contagem final entra no resumo que `tools/gen_battle.py` já imprime e em "Medidas". Os golpes de status "reais" que o jogo tem e o motor não: o motor só tem um ataque genérico (poder 60, tipo principal), então os efeitos secundários de golpes de dano (10% de queimar do Flamethrower etc.) **não** existem; o status só vem dos suportes e da passiva.

## 4. IA

**Mesma função (`battleChoose`) para os dois lados.** Em cada `case` novo (`EFF_POISON`…`EFF_FREEZE`): alvo = inimigo vivo que pode receber o status (seção 2.2) **e** com pelo menos 50% do HP (status em quem está quase caindo é desperdício). Escolha entre os elegíveis, empate no menor slot:

| Suporte | Prefere |
|---|---|
| Envenenar | maior HP máximo |
| Queimar | maior Atq entre os que usam Atq (`st[0] >= st[2]`); se nenhum, ataca |
| Paralisar | maior Vel |
| Dormir, Congelar | maior ataque (`max(st[0], st[2])`) |

Suporte em recarga (4 turnos, como `BATTLE_COOLDOWN`) ou sem alvo elegível vira ataque, como hoje; Provocar o bloqueia como qualquer suporte.

**Rival (decisão minha, D5 "mesmas regras"):** o suporte padrão da espécie não muda (seção 2.5), mas `battleGymInit` (a porta de entrada de **toda** luta contra a CPU: Ginásio, Copa, "Lutar agora", rota) passa a `battleInit` um parâmetro novo `rivalStatus = true`. Para um Pokémon do **lado 1**, sem `supportSel`, **cujo suporte padrão é o do tipo** (`battleSupport(dex) == EFF_NONE`) e que aprende algum golpe de status (máscara), o suporte vira o status, pela ordem de `BATTLE_RIVAL_STATUS_ORDER` (inicial: Paralisar, Queimar, Envenenar, Dormir, Congelar; a simulação decide se Dormir e Congelar ficam fora do rival). Espécies com suporte específico de golpe mantêm o seu. `battleInit` e `battleGymInit` têm o padrão `false`; **só os dois chamadores de produção** (`gyms_battle.ino`, `idle_battle.h`) passam `true`. Assim os testes antigos (`test_battle_gym`, `test_lazer`, `test_menu`, `test_team`…) e o golden não mudam (achado A2). **Desvio declarado de D5 (achado M2):** D5 diz "mesmas regras do jogador"; aqui o código de IA é o mesmo, mas o jogador só usa status se o escolher (padrões de espécie não mudam, regra do passo 1) e o rival o recebe automaticamente. A simulação mede o efeito antes do commit; o usuário pode tirar a regra do rival (constante `BATTLE_RIVAL_STATUS_ORDER` vazia).

## 5. Arquivos

| Arquivo | Mudança |
|---|---|
| `battle_status.h` (novo) | `BS_*`, constantes, imunidades, status por tipo do dono, `battleStatusOfEffect`, `battleRivalStatusSupport` |
| `battle.h` | `battleIsSupportId`/`battleIsPassiveId` aceitam 24..28 e 29 (achado A1: sem isso o `sel` é ignorado); `BattleMon.status/statusT`; `battleInit(..., rivalStatus)`; ~70 linhas: `battleCanInflict`, `battleInflict`, `battleActionBlocked`, tick de fim de turno; ganchos em `battleChoose` (Vel, 5 `case`), `battleFx` (queimadura), `battleAttack` (Contágio, degelo por Fogo), `battleSupportAction` (5 `case` e a checagem de alvo), `battleStep` (laço de ações e fim de turno); 4 tipos de evento |
| `battle_data.h`, `tools/gen_battle.py` | enum `EFF_*` (24..29), máscara (bits 25..30), dois accessors; resumo antes/depois |
| `skills.h` | faixas de ids e bits (2.5); `skillPassiveIdOfBit(7)` = 29 é caso especial (hoje `17 + bit` daria 24) |
| `battle_gym.h`, `idle_battle.h`, `gyms_battle.ino` | `battleGymInit(..., rivalStatus = false)`; os dois chamadores de produção passam `true` |
| `battle_replay.h` | `ReplayView.status`, os 4 eventos |
| `gyms_battle.ino` | linhas de texto do replay e marcador (`PSN`…) no Pokémon |
| `status_ui.ino` | buffer de opções com `SKILL_OPT_MAX` (hoje 18) |
| `i18n.h`, `i18n.cpp` | 30 ids novos, só EN e PT-BR, demais `nullptr`: 6 nomes logo após `S_REPLAY_ARMOR` (`S_REPLAY_HELPING_HAND + id` continua valendo), 6 linhas de efeito logo após `S_SK_FX23` (`S_SK_FX0 + id`), 18 de status (5 marcadores, 5 adjetivos, "ficou {1}", 3 de "perdeu a ação", 2 de "acabou", 2 de dano) após `S_REPLAY_WEATHER` |
| `test/test_battle_status.cpp` (novo), `test_battle.cpp`, `test_battle_replay.cpp`, `test_skills.cpp` (tem 18 e 7 fixos: `SK_SUP_IDS[18]`, `bit<18`, `sn==18`), `test_battle_data.cpp`, `test_i18n.cpp`, `test/Makefile` | testes |
| `test/sim_status.cpp` + `test/sim_status.sh` (novos), `test/golden_status.cpp` (novo) | simulação de equilíbrio e comparação golden com o HEAD |
| `docs/battle/SPEC.md`, `EFFECTS.md`, `ROADMAP.md`, este doc | tabelas e regras; Medidas e Registro |

## 6. Checkpoints (cada um com resultado observável e validação)

| # | Resultado | Validação |
|---|---|---|
| C0 | Plano revisado sem histórico e corrigido | seção 7 |
| C1 | **Golden de antes** gravado e linha de base da economia | `test/golden_status.cpp` compilado contra o HEAD gera `golden_head.txt` (3000 lutas por `battleInit`, `sel`=0, sem e com clima: vencedor, nº de eventos e hash do log; um segundo bloco com `sel` antigos 1..20, achado B4); `make -C test econ` (arquivo `baseline.txt`) |
| C2 | Gerador e dados: enum, máscara bits 25..30, accessors, `skills.h`/`sport.h` | `python tools/gen_battle.py`; resumo com os números da seção 3; `git diff battle_data.h` só nas partes previstas (enum, accessors, valores de máscara); `test_battle_data`, `test_skills` (máscaras, opções circulares com 23/8, `sel` antigo 1..20 segue válido, disco libera 23/8) |
| C3 | `battle_status.h` + motor: 5 status, passiva, IA, rival, 4 eventos | `test_battle_status`: imunidades (os 4 tipos × 5 status, tipo duplo); cada status isolado (veneno/queimadura: HP exato no fim do turno e KO; queimadura só reduz quem usa Atq; paralisia: ordem e perda de ação; sono: nº de ações perdidas entre 1 e 3, depois age; congelamento: máximo 3, degelo por Fogo); um status por vez (segundo suporte vira ataque); Contágio por tipo; Susto + sono; Proteger não bloqueia status; IA (alvo, limite de 50%, recarga); rival (só `battleGymInit(..., true)`, só espécie sem suporte específico); Contágio com tipo duplo; Contágio não dispara se Proteger bloqueia; `sel` 25..30 aceitos e 31 rejeitado; eventos (4 bytes, ordem); mesma semente = mesmo log; **golden: `golden_head.txt` idêntico (`cmp`)** |
| C4 | Replay entende os eventos | `test_battle_replay`: `BE_STATUS` agrupado na ação; `SKIP`/`END`/`DMG` ações próprias; `view.status`; `DMG` com valor 0 zera o HP |
| C5 | Textos EN/PT-BR | `python tools/test_i18n_formats.py`; `test/test_tools.py` (`ARGS_S`: sem formatos novos de `printf`; os `{1}`/`{2}` do replay não entram); `test_i18n` |
| C6 | Simulação de 10 mil lutas registrada em "Medidas" | seção 6.1 |
| C7 | Firmware compila | `arduino-cli` no WSL (`bash -lc`) com `--warnings=all`: sem aviso novo (diff dos 34 avisos de antes); flash/RAM antes/depois |
| C8 | Capturas | simulador SDL de `sim/`: replay com status (marcador e linha) e tela de habilidades com as opções novas |
| C9 | Revisão sem histórico do código; commit no branch `claude/sweet-diffie-9c1816` (sem push, sem merge) | revisor novo recebe só caminhos e contratos |

### 6.1 Simulação (C6) — `test/sim_status.cpp`, semente fixa, 10 000 lutas por cenário

1. **Linha de base:** time A vs B ao acaso sem fontes novas: ~49,8% (o número do passo 1) como sanidade do golden.
2. **Cada fonte (5 suportes + passiva):** time A com a espécie que aprende o golpe, com e sem o efeito, contra um time-controle; mede Δ de vitória contra "só ataca" **e** contra o padrão. Critério "dominante" do passo 1: > 58% de vitória contra o controle ou +8 pontos. Falhou → recalibrar (seção 2.2) e repetir. 2b. Mesmo cenário com o **disco** (qualquer espécie com qualquer das 6 fontes). Também: média de turnos e de lutas que chegam ao turno 30 (congelamento/sono não podem travar a luta).
3. **Ginásio de time bem montado** (cenário do MENU.md, Kanto, níveis 30 e 60, como no passo 1), **agora com rival usando status** (`battleGymInit`): vitória entre 30% e 60%. Comparar com 37,5% / 46,3% do passo 1.
4. **Rota** (`idleFightRun`, regiões 0/3/6, Nv30): vitória antes/depois do status do rival.
5. **Economia:** `make -C test econ` com o motor novo: pontos/dia dentro de ~30..103, comparado com o `baseline.txt`.
6. Nº máximo de eventos por luta, luta com `overflow`, e quantas espécies recebem status como padrão de rival.

## 7. Riscos e decisões minhas (balanceamento e escolha de golpes: o questionário não cobre)

| Risco / decisão | Tratamento |
|---|---|
| Dormir/Congelar viram o "só isso importa" (perdem várias ações) | limite de 3 ações perdidas, recarga de 4 turnos, simulação por efeito e `ordem do rival` ajustável |
| Rival com status muda todas as lutas e a economia | só espécies sem suporte específico e com golpe de status; medido em 3/4/5; fora da faixa → tira Dormir/Congelar do rival, depois reduz a lista |
| Escolhi 5 suportes + 1 passiva (id único por tipo do dono) | cabe nos 7 bits livres da máscara sem trocar o tipo (flash igual); alternativa (uma passiva por habilidade) exigiria `uint64_t` (+4 KB) |
| Sem efeito secundário de golpe de dano | o motor só tem um ataque genérico; registrado como fora de escopo |
| Log pode passar de 511 | medido; `overflow` não para a luta |
| `battleSupportMask` muda de 18 para 23 bits | `test_skills`/`test_battle_data`; `skills.h` é o único consumidor (`status_ui.ino` usa só `skills.h`) |
| Máscara compacta vs bits físicos (25..30) | helpers únicos em `battle_data.h`/`skills.h`, teste de ida e volta de todos os 29 ids |
| Duas sessões no repositório | só os arquivos listados; nada de revert alheio; `git status` antes de commitar |

Pontos sem decisão do usuário e que eu fechei: (1) valores 1/8, 1/16, ×1/2, 25%, 30%, 1–3 ações; (2) a lista de golpes de origem; (3) Contágio por tipo; (4) a regra do rival; (5) Proteger não bloqueia status; (6) Heal Bell fora. Todos são constantes ou tabelas pequenas, fáceis de mudar.

## Revisão independente (antes de codar)

Revisor `general-purpose` novo, só leitura, sem a conversa (modelo padrão do host; ele não rodou nada: testes `NOT_RUN` para ele). A paráfrase bateu. Achados e destino:

- **A1 (alto)** `sel` é validado em `battle.h` (`battleIsSupportId/PassiveId`), não em `sport.h` → corrigido na tabela da seção 5 e teste de `sel` 25..30.
- **A2 (alto)** `battleGymInit` com `rivalStatus` por padrão mudaria `test_battle_gym/lazer/menu/team` → padrão `false`; só os 2 chamadores de produção passam `true` (seção 4).
- **M1** Contágio só por `type1` erra tipos duplos → `type1` ou `type2` (2.3).
- **M2** rival assimétrico em relação a D5 → desvio declarado e medido (seção 4).
- **M3** disco dá qualquer opção a qualquer espécie → a simulação ganha cenário com disco (6.1 item 2b).
- **M4** `replayActionEnd` agrupa `HEAL/STAGE` de fim de turno ao `DMG` anterior (defeito que já existe com o último ataque): aceito; o HP da vista fica certo (usa `target`), só a linha de texto pode juntar; teste cobre o HP.
- **M5** `gyms_battle.ino` formata por faixa de tipo → os 4 tipos novos ganham ramo próprio; `DMG` com valor 0 usa o texto de dano e a vista zera o HP.
- **M6** `skillPassiveIdOfBit(7)` e números fixos em `test_skills` → seção 5.
- **B1** texto de `sizeof` corrigido (2.1). **B3** o cooldown só é gasto depois da checagem de alvo elegível (já é a ordem de `battleSupportAction`). **B6** reuso de `battleHpValue`; `battleAtkStat` fica depois de `battleFx`, então a queimadura compara `st[0] >= st[2]` direto.
- **Faltava definir (resolvido):** ordem dentro da ação = Susto → status (sono/congelamento/paralisia) → ação; paralisia só rola `rng` se a ação não foi perdida antes; fim de turno = regeneração, depois dano do status, na ordem de slot dentro do laço de cada lado.

## Medidas (etapa B)

Simulação `test/sim_status.sh` (10 mil lutas por efeito, base sem status: A vence 50,6%):

| Efeito | Espécies | A com o efeito | Delta vs. padrão |
|---|---|---|---|
| 24 Envenenar | 812 | 58,6% | +9,6 |
| 25 Queimar | 133 | 74,3% | +23,5 (poucas espécies; só quem tem o golpe) |
| 26 Paralisar | 354 | 62,4% | +9,5 |
| 27 Dormir | 258 | 59,5% | +21,1 (time de base mais fraco: 38,4%) |
| 28 Congelar | 284 | 70,3% | +18,6 |
| 29 Contágio | 77 | 56,6% | +5,8 |

- Com disco (qualquer espécie), os deltas ficam entre +5,6 e +19,2; nenhum passa de +20, nenhum dominante (limite do plano: delta > 8 sobre "nada" sinaliza revisão; Queimar/Congelar/Dormir ficam em +6 a +7 sobre "nada" com disco).
- Ginásios de Kanto (10 mil lutas): nível 30, 37,5% sem status do rival e 36,7% com (-0,8); nível 60, 46,3% e 47,0% (+0,7). Faixa 30-60% mantida.
- Economia (`make econ`): Kanto 53,9, Johto 72,9, Sinnoh 103,1 pontos/dia (linha de base: Johto 71,7, Sinnoh 103,1). Faixa ~30-103 mantida.
- Log máximo 200 eventos (limite 511), sem overflow; 1,40% chegam ao turno 30; média 4,89 turnos.
- Golden de 5000 lutas (3000 sem status com clima, 2000 com `sel` antigo 1..20): hash idêntico ao HEAD (`90a90e8936e855f6bcff2090c43eb583`).
- Testes: 571 passam (549 antes), 0 falhas; `test_i18n_formats` OK; firmware: 2.193.047 B (69%), RAM 79.884 B (24%), avisos do compilador idênticos aos do HEAD (60 = 60).

## Registro / Conferido

- Cada status acaba com a luta; só o rival do `battleInit(..., rivalStatus=true)` usa os golpes de status (as duas chamadas de produção: `idle_battle.h` e `gyms_battle.ino`).
- Decisão minha: Curar status (Heal Bell) fica fora; o disco de habilidade dá qualquer opção, inclusive as novas.
- Não feito: teste na placa (não gravada), captura da tela de habilidades com as opções novas (o simulador abriu o diálogo "Evoluir?"; as capturas do replay estão em `img/fase6-status/`).
- Conferido: `battle_status.h`, `battle.h`, `battle_replay.h`, `skills.h`, `battle_data.h`, `tools/gen_battle.py`, `i18n.h/.cpp`, `gyms_battle.ino`. Contrato: `BattleMon.status` uint8 `BS_*` 0..5; `statusT` uint8 (ações a perder); eventos 43-46; máscaras de 23 bits (suporte) e 8 bits (passiva).
- Revisão de código sem histórico (2ª passagem): sem bug de motor. Achados tratados: (1) o ramo `BE_STATUS` de `gymReplayActionText` era código morto, porque `replayActionEnd` agrupa o `BE_STATUS` ao cabeçalho da ação; ramo e 6 textos (`S_BS_*`, `S_REPLAY_STATUS`) removidos, o status aparece pelo marcador e pela linha "usa X"; (2) empate por veneno no mesmo fim de turno: pela regra existente "B vence o empate", vence o rival (aceito, sem mudança); (3) log: máximo medido 200 eventos de 511, sem overflow em 410 mil lutas simuladas; (4) `rivalStatus=true` nas duas chamadas de produção muda o resultado por semente em relação a antes (as lutas guardadas não são recalculadas; só as ociosas pendentes, que já dependem do time).

# Etapa 3: Lazer novo, sorte do dia e fim do xadrez

Fonte das decisoes: `docs/questionario/2026-12-02-menu-atividades.md` (D12, D13, D14, D15, D20 e os Riscos).
Branch: `claude/etapa3-lazer-6eb49e`, sobre a etapa 2 (`square`). Sem push, sem gravar na placa.

## Objetivo e limites

1. **Sorte do dia (D12):** `Pet::chessLuck()` vira `Pet::luck()`: sorteada por (semente do save, dia local).
2. **Apagar o xadrez (D13):** codigo, sync, console, portal, textos, teste. Saves antigos continuam lendo.
3. **Quatro opcoes novas (D14, D15):** Dojo, Quem e esse Pokemon?, Cozinha, Zona Safari. Todas gastam
   pontos, qualquer tipo faz, uma vez por dia cada.
4. **Economia:** simular uma semana no PC; se < ~30 pts/dia, propor ajustes sem aplicar.

Fora de escopo: tela de status (etapa 2, pronta), Copa/Rotas (etapa 1), efeitos novos de luta (Fase 6).
Regras do usuario: textos novos so EN e PT-BR (CP437, escapes octais), nullptr nos outros 7 idiomas,
mesmo numero de entradas; abas `.ino` por ordem alfabetica (TamaPoke.ino primeiro); nao reverter
alheios; apagar codigo sem uso em vez de deixar dormindo.

## Modulos novos (logica pura, testada no PC)

### `luck.h` (sem dependencias alem de `<stdint.h>`)
```
enum : uint8_t { LUCK_NONE = 0, LUCK_PLAYED, LUCK_WON };   // movido de pet.h; nomes e valores iguais
uint8_t luckOfDay(uint32_t seed, uint32_t day);            // day = Pet::today() (dia local); 0 = sem relogio
```
- `day == 0` -> `LUCK_NONE`. Senao `h = mix(seed ^ day*K)`; `h % 100 < 40` -> NONE, `< 80` -> PLAYED, resto -> WON
  (40% / 40% / 20%). O nome dos niveis na tela passa a ser "normal / boa / otima"; os identificadores
  `LUCK_PLAYED/LUCK_WON` ficam para nao mexer em `fun.h`, `fun.ino` e testes que ja os usam.
- Determinista: mesma (seed, day) -> mesmo valor; muda so quando o dia local muda.
- `Pet` ganha `uint32_t luckSeed` (NVS "lseed"). Gerado uma vez: `Pet::ensureLuckSeed(uint32_t r)`, chamado no
  `setup()` com `esp_random()`; so grava se `luckSeed == 0`; `r == 0` vira 1. Nao depende do bicho (trocar de
  Pokemon, chocar ou ir para a fazenda nao muda a sorte). Backup/restore leva a chave junto (mesmo NVS).
  Save antigo sem a chave: sorteia na primeira carga.

### `lazer.h` (inclui `pet.h`, `team.h`, `idle_trainer.h`; sem Arduino)
Indices (estendem `FUN_*` de `fun.h`): `FUN_GARDEN=0, FUN_FISH, FUN_MINE, FUN_QUEST, FUN_DOJO=4, FUN_QUIZ,
FUN_COOK, FUN_SAFARI, FUN_COUNT=8`. `FUN_COST = {8, 5, 10, 8, 15, 3, 5, 15}`. `funOf()` nao muda (so descreve
as 4 de tipo); `funIsNew(a) = a >= FUN_DOJO` (qualquer tipo).

**Uma vez por dia** (contrato): `bool lazerAvail(uint16_t lastDay, uint32_t today)` = `today != 0 && lastDay != (uint16_t)today`.
Estado em `Pet`: `uint16_t lzDay[4]` (NVS "lzd", blob de 8 bytes; ausente = zeros). Marca-se quando o jogador PAGA
(Dojo: ao treinar; Quiz: ao comecar; Cozinha: ao cozinhar; Safari: ao tentar). Se algo impede a acao antes de
pagar (teto de treino, sem ingredientes, sem SD, sem especie), nao paga e nao gasta o dia.

**Dojo:** `bool dojoTrain(uint8_t& trainToday, uint8_t& tr)`: falso se `trainToday >= IDLE_TRAIN_MAX_DAY (6)` ou
`tr >= 100`; senao `++tr; ++trainToday`. O `trainToday` e o de `gIdle` (mesmo teto das rotas; antes
`idleRollDay(gIdle, now)`). Pet: `pet.trAtk/trDef/trSpe`. Fazenda: `farmPeek` -> `tr*` -> `farmPut(petRecForWrite)`.
Custo 15. Nao mexe em `rep*` (relatorio da rota automatica).

**Quiz:** `struct QuizQ { int16_t dex; int16_t opt[4]; uint8_t right; }`.
`QUIZ_ROUNDS = 5`, `QUIZ_ENTRY = 3` (= `FUN_COST[FUN_QUIZ]`), `quizPoints(hits) = hits*2 + (hits == 5 ? 3 : 0)` (0..13).
`void quizBuild(uint32_t seed, uint8_t unlocked, QuizQ out[5])`: 5 dex distintas de regioes `< unlocked`, 1..`BATTLE_COUNT`
(as que tem miniatura/nome), 3 alternativas erradas distintas da mesma regiao, posicao certa sorteada.
Pontos entram por `pet.earn(n, PT_OTHER)`. Silhueta: `drawThumbIn(..., sil=true)` (ja existe).

**Cozinha:** receitas, uma por fruta; ingrediente = fruta + peixe da mochila:
| id | nome | ingredientes | efeito (so a proxima luta) |
|---|---|---|---|
| 1 | Forca | 2x `ITEM_FRUIT_STA` + 1 `ITEM_FISH` | Atq e AtqEsp +10% |
| 2 | Guarda | 2x `ITEM_FRUIT_RES` + 1 peixe | Def e DefEsp +10% |
| 3 | Pressa | 2x `ITEM_FRUIT_VIT` + 1 peixe | Vel +10% |
| 4 | Banquete | 1x `ITEM_FRUIT_GOLD` + 1 peixe | os cinco atributos +6% |
```
struct Meal { uint8_t kind; uint8_t pct; };            // kind 0 = nada
bool kitchenCan(const uint8_t bag[], uint8_t recipe);  // 1..4
Meal kitchenCook(uint8_t bag[], uint8_t recipe);       // gasta e devolve; kind 0 se faltar (nao gasta)
```
`Pet`: `uint8_t mealKind, mealPct` (NVS "meal", 2 bytes). Nao acumula: cozinhar com refeicao ativa e proibido
(botao cinza + aviso), assim nao se perde ingrediente. Cozinhar marca o dia.
**Efeito no motor (`battle.h`, puro):** `static inline void battleApplyMeal(BattleState& s, uint8_t kind, uint8_t pct)`
mexe so no lado 0, nos tres, `st[i] = min(65535, st[i] * (100 + pct) / 100)` para os atributos do kind. Chama-se
DEPOIS de `battleInit/battleGymInit` e ANTES de `battleRun` (e antes de calcular `hp0` do replay). Nao
mexe em log nem rng. Quem consome:
- **Rota na hora** (`routeFight` -> `idleFightRun`): `IdlePet` ganha `uint8_t mealKind, mealPct`, aplicados dentro de
  `idleFightRun`; consumida se a luta aconteceu (`f.fought`). A rota AUTOMATICA nunca usa nem gasta a refeicao
  (rodaria sem o jogador ver; `idleBuildPet` deixa 0).
- **Ginasio:** consumida em `gymStartAttempt()` bem-sucedido (a tentativa do dia ja foi gasta).
- **Copa:** consumida na 1a luta (`lgMember == 0`) e vale as 5 lutas da mesma tentativa (guardada em `gyMeal`
  ate a Copa acabar; a proxima tentativa a recalcula). Decisao propria: uma so luta de 5 deixaria a opcao inutil.

**Safari:**
```
constexpr uint8_t SAFARI_CAP = 2;   // capturas em qualquer janela de 7 dias; separado de TEAM_CAP (3, recrutas)
uint8_t  safariChancePct(uint8_t luck);                 // 40 / 55 / 70
bool     safariRoll(uint32_t r, uint8_t luck);          // r % 100 < chance
uint8_t  safariRecent(const uint32_t at[SAFARI_CAP], uint32_t t);   // mesma janela de TEAM_WINDOW_S
void     safariStamp(uint32_t at[SAFARI_CAP], uint32_t t);
int16_t  safariSpecies(uint32_t seed, uint32_t day, uint8_t unlocked, const uint8_t farmReg[], int16_t petDex, uint8_t& region);
```
`safariSpecies`: regiao = uma das `< unlocked` por hash(seed, day); bioma = um dos biomas daquela regiao que tem
alguma especie comum; especie = `R_COMUN`, `idleTrainerOk(region, d)`, **forma basica** (`teamBaseForm(d) == d`),
`d != petDex`, `!teamFarmHas(farmReg, d)` (um por especie). Se nao houver nenhuma, 0 (nao gasta o dia). A mesma
(seed, day, farmReg) da a mesma especie: reiniciar nao muda o encontro do dia. Estado: `uint32_t lzSaf[2]` (NVS
"lzsaf", 8 bytes) com a hora local das capturas.
Gravacao: nova `bool teamSafariAdmit(int16_t dex, uint8_t level, uint32_t now)` em `team.ino` = `teamAdmit(..., TEAM_KIND_RECRUIT)`
+ `teamSave()` (a fila de celebracao e a `teamAdmit` existentes; **sem** `teamStampRecruit`, entao o teto de
recrutas da semana nao e gasto). Nivel = nivel do pet. Precisa de `farmLoadOk()`. Ordem: SD (farmPut) -> tpteam
(celebracao) -> pet (`lzDay`, `lzSaf`, pontos) com `flushSave`.

## Apagar o xadrez: o que sai e o que fica

**Sai:** `chess.h`, `chess.cpp`, `test/test_chess.cpp`; `chessSync*`/`chessSyncLocked`/`runChessSync`, `ChessReport lastReport`,
`reportPending`, `syncRequested`, `drawReport` e o aviso (render.ino); bloco "sincronizacao diaria" de `TamaPoke.ino`; botao
"sincronizar" da tela de ajustes (`screens.ino`); comandos `SYNC` e `LUCK`; campo do portal `chess` e a pergunta
`MSG_CHESS`, `CHESS_USER` (`config.h`, `config_private.example.h`); `Pet::chessDay/chessWinDay/chessSeen/chessPtsTotal`,
`Pet::chessMedals`, `Pet::chessLuck`; a ferramenta de voz `chess` de `stackchan.*` (`MCP_CHESS`, `INFO_ID` de 3 para 2); a linha
"pontos de xadrez" da tela de estatisticas, o livro semanal de xadrez e os baloes do bicho sobre xadrez; `PT_CHESS` deixa de ser
usado (ver abaixo); textos so-xadrez de `i18n`.
**Fica:** Wi-Fi para hora/NTP/clima/MCP (`netBegin`, `weatherNow`, portal sem o campo do xadrez); `PT_CHESS = 0` no enum do
livro de pontos (o indice nao se move: `PtsWeek`/NVS "ptwk" e a migracao V1 dependem dele; so nao e mais gravado);
`MED_CHESS` e `MED_RECORD` (bits 14 e 15: medalhas ja ganhas continuam visiveis na ficha; deixam de poder ser ganhas;
tirar as duas mexeria em `MED_COUNT` e nas tabelas de medalha sem ganho nenhum); namespace NVS `"chess"` no `backup.cpp`
(`NS[]`: os indices nao se movem).
**Saves antigos:** `chday/chwin/chseen/chst` na NVS simplesmente deixam de ser lidos (ficam orfaos; custo de bytes
desprezivel, e o proximo `save()` nao os reescreve). Teste: um `Preferences` com essas chaves carrega sem erro e `luck()` ignora-as.
`PtsWeek::wins` (vitorias de xadrez) fica no blob (tamanho fixo) e deixa de ser usado.

**Textos (`i18n`)**: remover do enum e das 9 tabelas, mantendo as 9 com o mesmo numero de entradas:
`S_SYNCING, S_SYNC_FAIL, S_SYNC_NONE, S_REPORT_FMT, S_REPORT_PTS_FMT, S_REPORT_BEST, S_SAY_CHESS_WIN_FMT, S_SAY_CHESS_PLAYED,
S_ST_CHESS, S_WIFI_HINT3, S_NEED_CHESS, S_BOOK_CHESS_FMT, S_BOOK_CHESS_TOP, S_BOOK_MORE_CHESS, S_PH_CHESS` (a lista final sai de um
`grep` em cada uso; so entra se nenhum arquivo mais usa). Textos que mudam de sentido mantem o id e o EN/PT-BR novos,
**os 7 outros idiomas viram nullptr** (cai no EN, em vez de mostrar xadrez): `S_LUCK_WON/PLAYED/NONE`
("Otima sorte hoje: dobro do raro" / "Boa sorte hoje: +1 premio" / "Sorte normal hoje"), `S_WEEK_SUM_FMT`
("Ganhou +%u, gastou %u"). `S_FUN_TITLE_FMT`, `S_WIFI_HINT*` e o resto ficam.
Formato `%u,%u` de `S_WEEK_SUM_FMT` continua em `test_i18n.cpp` e `tools/test_i18n_formats.py`.

## UI e novos textos

Lista do Lazer: 8 cartoes em 2 colunas x 4 linhas (`FL_H` 124 -> ~78; so icone, nome e custo; a linha de "quem pode"
e os pontinhos de tipo ficam so nos 4 antigos). As quatro novas telas seguem o padrao `FN_*` de `fun.ino`:
`FN_PLAY` com `fnAct` = FUN_DOJO..FUN_SAFARI e sub-etapa propria. `funHeader` mostra a sorte do dia (texto novo).
Textos novos (EN + PT-BR, resto nullptr): nomes (4), dicas, "Quem e esse Pokemon?" + placar, receitas (4), mensagens de
"ja fez hoje", "limite de treino", "sem ingredientes", "refeicao ativa", "capturou"/"fugiu", "sem SD", etc. Fica no fim do enum e das tabelas.

## Economia (risco do questionario)

`test/econ_week.cpp` (alvo `make -C test econ`, ou `test/econ_run.sh` no WSL para as tres variantes; fora do `make` padrao):
7 dias com o motor real (`idleFightRun`, `battleGymInit` + `battleRun`, `battleReward`). Supostos do jogador (constantes no
topo do arquivo): rota automatica de N lutas/dia (0, 6 ou 12), 3 lutas na hora por dia (energia livre), um ginasio de 3
lutas em 3 dos 7 dias (dias 1, 3 e 5), 5 pts de passos/dia (5000 passos), time de 3 com nivel fixo (o crescimento do
time nao entra). Sem xadrez, o ingresso e so isso.

### Resultado da economia

Media de pontos por dia (semana de 7 dias, semente fixa; seed do azar muda um pouco os numeros):

| Cenario (time) | rota auto desligada | rota auto 6 lutas/dia | rota auto 12 lutas/dia |
|---|---|---|---|
| Kanto, nv 25 | **27.3** | 40.6 | 53.0 |
| Johto, nv 40 | 34.6 | 53.4 | 71.7 |
| Sinnoh, nv 60 | 49.1 | 74.9 | 103.1 |

Por dia, Kanto nv 25, rota auto 12/dia: 71, 35, 77, 38, 77, 38, 35 (os picos sao os dias de ginasio); a semana soma 371.
O gasto de usar as 8 opcoes do Lazer num dia e 69 pts (8+5+10+8+15+3+5+15); um Quiz com 3/5 paga 6 e custa 3.

Leitura: **so o jogador de Kanto com a rota automatica desligada fica abaixo de 30/dia (27.3)**. Com a rota ligada, mesmo
so 6 lutas/dia, todos passam de 40. Como o ingresso cresce com a regiao e o nivel e o custo do Lazer e fixo, o aperto e
no inicio do jogo: nao da para fazer as 8 opcoes todo dia (69 pts) ate Johto com a rota ligada.

Propostas (**nada aplicado**, para o usuario decidir):
1. Se quiser que o inicio nao aperte: baixar o Dojo de 15 para 10 e o Safari de 15 para 10 (`FUN_COST` em `fun.h`, uma
   linha), o que leva o total das 8 a 59.
2. Subir o ganho do Quiz: `hits*3` (+5 no 5/5), paga ate 20 por 3; com 3/5, +9 liquido +6 (hoje +3).
3. Dar `STEP_PTS_MAX` 5 -> 8 (so afeta quem anda), ou pontos por luta de rota ganha `3 + diff/8` -> `4 + diff/8` (so
   afeta a rota de Kanto em +1 por luta, ~ +12 pts/dia com a rota automatica).
4. Deixar como esta: o jogador escolhe 2 ou 3 opcoes por dia, que e o desenho de "gastar pontos".

## Ordem, contratos entre partes e checkpoints

| # | Entrega | Observavel | Validacao |
|---|---|---|---|
| 1 | `luck.h`, `Pet::luck/luckSeed`, testes | 3 niveis, mesmo dia = mesmo valor, reinicio igual, save antigo carrega | `make -C test FILTER=luck` |
| 2 | `lazer.h`, `battleApplyMeal`, `idleFightRun` com refeicao, testes | contratos acima | `make -C test FILTER=lazer` e `battle` |
| 3 | apagar xadrez (core: pet, wifisync, config, console, TamaPoke.ino, stackchan, scene/render/screens/shop) | compila sem `chess` | `grep -ri chess` so em historico/medalha |
| 4 | i18n: remover ids + novos textos | 9 tabelas com o mesmo tamanho | `make -C test`, `python tools/test_i18n_formats.py` |
| 5 | UI do Lazer (8 cartoes + 4 telas) + consumo da refeicao (rota, ginasio, Copa) + safari na fazenda | capturas no simulador | `cmake --build sim/build`; `SHOT` |
| 6 | economia | tabela | `make -C test econ` |
| 7 | firmware | sem aviso novo nos arquivos tocados | `arduino-cli compile --warnings=all` |

Contratos que cruzam partes (campo, tipo, unidade): `Meal{kind u8 0..4, pct u8 %}` (Pet <-> IdlePet <-> `battleApplyMeal`);
`lzDay[4]` `uint16` = `today() % 65536` (`today()` = dia local = `lastSeenEpoch/86400`); `lzSaf[2]` `uint32` hora local em s;
`luckSeed` `uint32` != 0; `FUN_COST[8]` pontos; `QuizQ.opt[4]` dex (1..`BATTLE_COUNT`).

## Riscos desta etapa

- Apagar o xadrez mexe no save e no Wi-Fi: o `save()` deixa de escrever 4 chaves e o portal perde um campo (o resto da
  pagina e o handler `handleSave` mudam; uma pagina antiga em cache do celular que mande `chess=` e ignorada).
- A refeicao da Copa dura as 5 lutas (decisao propria acima); se o usuario preferir so a primeira, e uma constante.
- Safari com teto 2/semana e 1/dia: o usuario pode querer outro numero; esta em `SAFARI_CAP`.
- O `trainToday` do Dojo e o de `gIdle`: se o jogador gastar o teto no Dojo, as rotas deixam de treinar o dia todo
  (e o desenho do D15).

## Revisao independente (agente novo, sem historico) e o que mudou

Achados A a L do revisor, tratados assim:
- **A (fun.h ja define FUN_COUNT/FUN_COST):** `fun.h` e editado: `FUN_COUNT = 8`, `FUN_COST[8]`, `FUN_DOJO..FUN_SAFARI`; `lazer.h` define so o resto. `countWho/listCands/petFits` e o toque da lista so olham as 4 antigas (`FUN_OLD = 4`); as novas nao usam `funOf` nem escolha de quem vai (Dojo escolhe o Pokemon na propria tela).
- **B (ordem das abas):** `gIdle`/`gTeam` nascem em `idle.ino` (depois de `fun.ino`). `fun.ino` declara `extern IdleState gIdle; extern TeamState gTeam;` e usa funcoes nao-static de `idle.ino`/`team.ino` (`idleSave`, `idleRollDay` e inline; `teamSafariAdmit`).
- **C (escopo do apagar):** lista completa em "Apagar o xadrez": alem do que ja estava, `scene.ino` (`reportPending`, balao), `touch.ino` (fecha o resumo), `console.ino` (SYNC, LUCK, `sday` do WIFI), `stackchan.cpp`, `wifisync.h/.cpp` (HTML do portal EN/ZH, `MSG_CHESS`, `chessSyncDay`, `CHESS_USER_MAX`), `test/Makefile`, `test_pet.cpp`, `test_stackchan.cpp`, `test_i18n.cpp`, `sim/CMakeLists.txt`, `sim/stubs.cpp`, `.github/workflows/ci.yml` (so o comentario), README/web/tools (texto). O checkpoint 3 vira: `grep -ril chess` so deve achar o historico (CHANGELOG, docs), `PT_CHESS`, `MED_CHESS/MED_RECORD`, o `"chess"` do `backup.cpp` e o que o revisor lista como texto de site.
- **D (i18n):** `S_WIFI_HINT3` sai (a 3a linha do painel do portal some); `S_WIFI_HINT1/2` ficam. Os textos novos vao no FIM do enum; a remocao e feita primeiro, por um agente barato, e conferida por `tools/test_i18n_formats.py` (conta entradas por idioma) e `test_i18n.cpp`.
- **E (Quiz sem miniatura):** `quizBuild` recebe `bool (*has)(int16_t)` (nullptr = todas); o `.ino` passa "tem miniatura na SD". Sem SD/miniaturas o Quiz nao abre (toast "sem SD") e nao gasta o dia.
- **F:** `lazer.h` inclui `idle_battle.h` (`IDLE_TRAIN_MAX_DAY`). `farmPut` ja grava com `petRecForWrite`. Dojo: grava `idleSave()` (tpidle) -> SD -> pet (`flushSave`).
- **G (refeicao):** aplicada em `startGymBattle` (gyms_battle.ino) depois de `battleGymInit`, nao em `gymStartAttempt`: ginasio, ou Copa com `lgMember == 0`, pega a refeicao do pet para `gyMeal` (RAM); membros seguintes da Copa usam `gyMeal`; `gyPractice` nunca consome. Reiniciar no meio de uma Copa perde o resto do bonus (aceito). **Corrigido depois:** a sobra de outro intento nao vale (ver "Nits fechados").
- **H (semente):** um so mecanismo: `Pet::load()` sorteia `luckSeed` (via `random()`) se a chave nao existe; restaurar um backup antigo sem `lseed` trocava a sorte uma vez (corrigido depois: ver "Nits fechados").
- **J:** `static_assert` nos blobs `lzDay` (8 B) e `lzSaf` (8 B).
- **K:** `safariRecent/safariStamp` ficam proprios (o `TeamState` e blob versionado e nao se mexe).
- Dojo (falta 2): na tela, 1o escolhe o Pokemon (pet + toda a fazenda, em paginas de 6), depois o atributo (Atq/Def/Vel), depois o SIM/NAO de custo padrao (`drawAskBox`). Cartoes novos: icones desenhados com primitivas (como os 4 antigos).
- Livro semanal / resumo: `S_WEEK_SUM_FMT` = "Ganhou +%u, gastou %u" com `sum(cat[0..PT_SHOP-1])` e `cat[PT_SHOP]+cat[PT_FUN]`; no livro (`shop.ino`) saem a linha do xadrez e a frase final, e as demais linhas sobem.

## Processo e modelos usados

- Plano e codigo: Sonnet 5.5 (esta sessao), com a skill `enxame`.
- Revisao independente do plano antes de codar: agente `general-purpose` novo, sem historico (herda o modelo da sessao).
  Entregou os achados A a L, tratados acima.
- Trabalho mecanico: Haiku, so para tirar os 16 ids de i18n (dois turnos) de `i18n.h`/`i18n.cpp`; eu conferi o diff e
  `tools/test_i18n_formats.py` (654 ids, 9 idiomas, mesmas contagens). Nenhum outro modelo foi usado.
- Conferido pelo coordenador: `make -C test` (518 testes), `tools/test_i18n_formats.py`, compilacao do firmware com
  `--warnings=all` (contra a base `square`) e do simulador, e as capturas em `docs/battle/img/`.

## Nits fechados (revisao do Lazer)

Cada um com teste no PC (`test/test_lazer.cpp`, `test/test_pet.cpp`); falhavam antes da correcao.
- **Refeicao velha em Copa retomada:** `mealTake(MealCarry&, run, petKind, petPct, continuing)` (`lazer.h`). `gyRun` sobe a cada
  `beginGymBattle` bem-sucedido; o que a Copa carrega tem a marca do intento que o tomou, e uma marca diferente nao vale.
  A refeicao cozinhada entre duas lutas da mesma Copa vale na proxima luta; uma nova (gimnasio, 1a da Copa) sempre comeca sem sobra.
  Teste: `la_comida_vieja_de_una_copa_no_vale_en_otro_intento`.
- **Sorte estavel ao restaurar backup antigo:** sem `lseed`, `Pet::load()` deriva a semente da data de nascimento (`born`),
  que o backup traz; so sem data (save muito antigo) cai no sorteio. Teste: `restaurar_un_backup_viejo_sin_lseed_da_siempre_la_misma_suerte`.
- **Indices do Dojo velhos:** `dojoCand[]` guarda a especie (dex) em vez do indice da granja; ao confirmar, `dojoFarmHas`
  revalida contra a granja atual e, se ja nao esta, volta a lista com aviso sem gastar. Teste: `el_dojo_resuelve_por_especie_y_no_por_indice_viejo`
  (a parte de tela nao tem teste no PC; so a funcao pura).

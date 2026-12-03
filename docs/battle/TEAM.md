# Time inicial de 3 e recrutas da rota

Plano da etapa entre as Fases 5 e 6 do [ROADMAP.md](ROADMAP.md). Origem das decisões D1–D12: [../questionario/2026-12-02-time-inicial.md](../questionario/2026-12-02-time-inicial.md) (citadas abaixo como Q-D1…Q-D12; as decisões novas desta etapa entram em [DECISIONS.md](DECISIONS.md) como D10 em diante). A rota idle é a da [IDLE.md](IDLE.md) (`idle_battle.h`), o motor e o modo Batalha não mudam.

## Objetivo

Quem só tem o pet passa a poder lutar nos ginásios e na rota desde o primeiro dia: a fazenda ganha 2 Pokémon sorteados (uma vez por save), a rota passa a escolher o nível do rival pelo nível do time, e as vitórias na rota podem recrutar o derrotado para a fazenda (até 3 por janela de 7 dias), cada um celebrado com uma animação nova.

**Pronto quando:** testes do PC passam; simulação de 4 semanas dá média de 1,5 a 3 recrutas por semana e nunca mais de 3 em 7 dias; a rota vence 70–85% das lutas em qualquer nível e região; a celebração aparece na tela antes do painel do relatório (captura `SHOT`).

## Arquivos

| Arquivo | Papel |
|---|---|
| `team.h` (novo) | Lógica pura: `TeamState`, sorteio do trio, chance e teto de recruta, forma básica, nível do rival, `PetRec` do recruta. Sem Arduino. |
| `idle_battle.h` | Muda pouco: nível do rival pelo time, gancho de recruta após vitória, `IDLE_ROUTE_START`. |
| `battle_gym.h` | Um parâmetro opcional novo em `battleGymInit` (nível do rival); sem ele, tudo igual. |
| `team.ino` (novo) | NVS `tpteam`, trio no boot e ao chocar, grava recrutas na fazenda, fila de celebrações. |
| `team_ui.ino` (novo) | Animação da celebração, toque, consola `TEAM`. |
| `idle.ino`, `idle_ui.ino`, `render.ino`, `touch.ino`, `TamaPoke.ino`, `backup.cpp`, `i18n.*` | Desvios mínimos (ver "Integração"). |
| `test/test_team.cpp` (novo) | Testes e simulações no PC. |

## Contratos

### Estado novo: NVS `tpteam`, chave `st` (blob)

Namespace próprio: o blob do `IdleState` (24 bytes, `IDLE_VER` 1) **não muda**. Entra em `backup.cpp` (`NS[]`, ao fim).

```
constexpr uint8_t TEAM_VER = 1, TEAM_PEND_MAX = 6;
struct TeamPend { int16_t dex; uint8_t level; uint8_t kind; };   // kind: 0 trio, 1 recruta
struct TeamState {            // blob inteiro; zerar com {} antes de usar
  uint8_t ver;                // TEAM_VER; 0 / blob ausente = save sem a etapa (migração)
  uint8_t starterDone;        // 1 = o trio já foi dado ou dispensado: nunca mais
  uint8_t pendN;              // celebrações pendentes, 0..TEAM_PEND_MAX
  uint8_t pad;
  uint32_t seed;              // semente do sorteio do trio; 0 = ainda não sorteada
  uint32_t recAt[3];          // epoch local (s) dos 3 últimos recrutas; 0 = vazio
  TeamPend pend[TEAM_PEND_MAX];  // fila FIFO; a frente é pend[0]
};
static_assert(sizeof(TeamState) == 44);
```

- `teamValid`: `ver == TEAM_VER`, `pendN <= TEAM_PEND_MAX`, `starterDone <= 1`. Blob de tamanho errado ou inválido = estado ausente.
- **Divergência consciente de Q-D8:** guarda-se a hora exata (segundos), não o dia; a janela é de 7×24 h exatos e o teto de 3 vale em qualquer janela. Com dias haveria brecha (3 no dia 10 às 23 h e 1 no dia 17 à 1 h).
- **Migração (estado ausente, 1º boot do firmware novo):** `TeamState` zerado com `ver = TEAM_VER`; e `IdleState.routeLv = max(routeLv, IDLE_ROUTE_START)` (o `routeLv` antigo era 0 = "rival nível 12"; agora 3 = "rival = média do time"). Os dois são gravados (time antes do idle). Saves novos: `idleDefaults` já põe `routeLv = IDLE_ROUTE_START`.

### Rota segue o nível do time (Q-D5/Q-D6)

```
constexpr uint8_t IDLE_ROUTE_START = 3;
idleTeamLevel(p)   = média arredondada ((soma + n/2) / n) de p.levels[i] com p.team[i].dex >= 1; 1 se n == 0
idleFoeLevel(p, s) = clamp(media + min((routeLv - 3) * degrau, 2 * degrau), 1, 100), degrau = 1 + media / IDLE_STEP_DIV (10)
```

- `diff = min(88, region*8 + routeLv)` e os pontos `3 + diff/8` **ficam** como estão (`idleDifficulty`); a região escolhe bioma e espécies. **Revisado (rota fácil):** os rivais deixam de ser atletas de líder (`leaderAthlete`): são `athleteOf(dex)` com genes 100 e treino = média do treino do time (`idleFoeTraining`), passados a `battleGymInit` por um parâmetro opcional `foeTeam`.
- `battleGymInit(..., uint32_t seed, uint8_t foeLevel = 0)`: `0` = `battleFoeLevel(difficulty)` como hoje (ginásios intactos); `>0` = esse nível nos 3 rivais.
- `routeLv` sobe com 3 vitórias seguidas (`IDLE_WINS_UP`) e **desce com 1 derrota** (`IDLE_LOSSES_DOWN`, antes 2), 0..`IDLE_ROUTE_MAX` (23): a escada equilibra perto de 75–80% de vitória (antes ~57%). Ligar a rota não mexe em `routeLv` (a migração e `idleDefaults` o põem em 3).
- Os números (degrau, teto +2 degraus, 3 vitórias/1 derrota) saíram da simulação de 7 dias (tabela abaixo). Com degrau fixo de 1 nível a rota ficava em 17–44% para times nível 30/60.

### Trio inicial (Q-D1/D2/D3/D4/D12)

`teamStarters(seed, petDex, farmReg, out[2])` → quantos sorteou (0..2):
- candidatos: `dex` em `REGIONS[0]` (Kanto), `idleTrainerOk(0, dex)`, `DEX_TBL[dex].rarity == R_COMUN`, diferente de `petDex`, **fora da fazenda** (`farmReg`, bitmap `(DEX_COUNT+7)/8` bytes: o mesmo de `Pet::farmReg`).
- bioma como em `idleTrainer`: entre os biomas 0..5 com ≥ 2 candidatos, `idleHash(seed) % n`; sem nenhum, a região toda. Cada sorteio: `r = idleHash(r)`, índice `r % nCandidatos` na ordem da dex, sem repetir. `idleHash`/`idleTrainerOk` são reusados de `idle_trainer.h`.
- determinista: mesma `(seed, petDex, farmReg)` → mesmo trio.
- `seed`: derivada do pet (`idleHash(bornEpoch ^ espécie)`), sem NVS: reiniciar não muda o trio; gravada em `TeamState.seed` ao concluir.
- **Quando** (`teamStarterDue`): `!starterDone`, pet vivo (`!isEgg()`, `!vacant`), `farmReady()`. Aí: `falta = 2 − farmCount`; se `falta <= 0` só marca `starterDone` (quem já luta não ganha nada); senão dá `falta` Pokémon e marca. Avaliado no boot (após `farmLoad` e `idleBoot`) e no loop a cada 60 s (cobre "o 1º ovo chocou" sem tocar no `Pet::hatch`).
- **Nível:** o do pet agora (`pet.level()`); `ageMinutes = ageForLevel(dex, 0, lv)` (se `UINT32_MAX`, o teto de 60 dias), `evoCount = 0`, `farmEpoch = agora`: depois cresce como a fazenda (÷`FARM_GROWTH_DIV`).
- Falha em `farmPut` (SD cheio/ausente): `starterDone` **não** é marcado, nada é perdido; tenta de novo no próximo ciclo.

### Recruta (Q-D7..D11)

> **Fase 6, passo 3 ([FASE6-MAPA.md](FASE6-MAPA.md), D9):** o sorteio abaixo (8 % por vitória) **saiu**. Só a vitória num **nó selvagem** da trilha recruta, por `teamRecruitWild` (sem sorteio de chance): entra o mais forte dos 3 selvagens (soma das 6 bases), ou o seguinte se a forma básica dele não serve; o teto de 3 em 7 dias, a forma básica e a ficha continuam como abaixo. Sem recruta (teto, sem SD, sem candidato) a vitória dá pontos; com recruta, não dá. `TEAM_CHANCE_PERMILLE` e `teamRecruitRoll` foram removidos. Com isso a nota da queda de energia abaixo muda: a luta repetida com a mesma semente recruta de novo, mas a espécie já marcada na fazenda não é candidata (continua sem duplicar nem sobrescrever).

Após cada **vitória** da rota (texto histórico, antes da trilha), `teamRecruitRoll`:
1. Sem SD (`p.farmOk == false`) ou time sem pet: nada, a vez não conta.
2. Teto: conta `recAt[i]` com `recAt[i] != 0 && recAt[i] + 7*86400 > t && recAt[i] <= t + 7*86400` (entradas de um futuro absurdo — RTC maluco — não contam). Com 3: nada.
3. Candidatos: para cada um dos 3 rivais, a **forma básica** (`teamBaseForm`: sobe por `evolvesTo`/`DEX_BRANCHES` até uma sem anterior; precisa de `rarity` ≠ `R_LEGENDARIO`/`R_NONE`), fora da fazenda (`p.farmReg` mutável), ≠ espécie do pet, sem repetir. Nenhum: nada, a vez não conta.
4. Rolagem: `r = idleHash(seed_da_luta + 2)`; recruta se `r % 1000 < TEAM_CHANCE_PERMILLE` (calibrada); a escolhida é o candidato `idleHash(r) % nCandidatos`.
5. Sucesso: `recAt` ganha `t` no lugar do mais antigo; o bit da espécie é marcado em `p.farmReg` (não repete na mesma recuperação) e a saída `p.rec[]` (máx. 6) recebe `{dex, level = nível do rival, kind 1}`.
- **Nível do recruta = nível do rival da luta** (Q-D11), na forma básica: `ageMinutes = ageForLevel(base, 0, lv)` (teto: 60 dias), `evoCount = 0`, `farmEpoch = agora`.
- Genes: 90–110 de `idleHash`, natureza `idleHash % NAT_COUNT`, `bond 0`, sem shiny, `bornEpoch = agora`, stats de cuidado como a ficha de um chocado.

`IdlePet` ganha: `bool farmOk; int16_t petDex; uint8_t farmReg[TEAM_REG_BYTES]; TeamState *tstate; TeamRec rec[TEAM_PEND_MAX]; uint8_t nRec;` (`tstate == nullptr` → sem recruta; os testes antigos não mudam).

### Gravação e ordem (risco: NVS + SD)

Ordem em `idleBoot`/`idleLoop` quando `nRec > 0`:
1. `farmPut` de cada recruta (SD). Se falhar, esse recruta se perde e a vaga do teto já foi usada (raro; documentado). O bit em `pet.farmReg` é posto por `farmPut`; a Pokédex registra a espécie (`pet.registerSpecies(dex, false)`).
2. Os que entraram vão para `team.pend` (descarta o mais antigo se a fila encher — só a animação se perde, o Pokémon já está na fazenda).
3. `idleSave()` (NVS `tpidle`), **depois** `teamSave()` (NVS `tpteam`), **depois** o pet (`pet.flushSave()`).
- Queda entre 1 e `idleSave`: o recruta está na fazenda, nada foi gravado, e a luta se repete com a mesma semente; a espécie recrutada já não é candidata, mas outro rival da mesma luta pode recrutar (no máximo 1 recruta extra, nunca duplicado nem sobrescrito; janela de milissegundos). Queda entre `idleSave` e `teamSave`: o recruta fica na fazenda sem celebração nem vaga gasta no teto. Depois de `teamSave` está tudo gravado.
- O trio: `farmPut` dos 2 → `pend` com kind 0 → `starterDone = 1` → `teamSave()`.

### Celebração (Q-D7/D9/D10/D12)

- Fila `team.pend`, uma celebração por recruta/inicial. Aparece quando `pendN > 0 && mainScreenFree() && !pet.ceremony && !pet.evolving() && tela acesa`, **antes** do painel do relatório (`idleReportVisible` passa a exigir `pendN == 0`). Cada toque (depois de 1,2 s) passa à próxima; a última libera o painel.
- A animação é só desenho a partir de `millis() − início` (sem estado no NVS): fundo escuro com clarão, raios girando, confete caindo, o sprite (`thumbs.get(dex)`, ampliado, com salto), faixa com o texto e nível. Sem som novo além de `sfxPlay` já existentes.
- `pop` da frente grava `teamSave()` (se a placa cair antes, a celebração se repete: aceitável).
- Textos novos: **EN e PT** (CP437, octais); os outros 7 idiomas com `nullptr`. Chaves: `S_TEAM_NEW_FRIEND`, `S_TEAM_JOINED_FMT` (`"%s joined the farm!"`), `S_TEAM_LV_FMT`, `S_TEAM_FIRST`… (fechadas na implementação; a mesma contagem em todos os idiomas, `tools/test_i18n_formats.py` confere).

## Integração (desvios nos arquivos existentes)

- `idle.ino`: `idleBuildPet` preenche `farmOk/petDex/farmReg/team`; depois de `idleAdvance`, chama `teamAfterAdvance` (team.ino) antes de `idleSave`; `idleLoad` não muda.
- `idle_ui.ino`: `idleReportVisible()` exige `!teamCelebVisible()`; novo `idleOverlayVisible()` = celebração ou relatório.
- `render.ino`: `renderTeamCelebration()` antes do relatório. `touch.ino`: `idleReportVisible()` → `idleOverlayVisible()` nos guardas e um ramo de toque da celebração.
- `TamaPoke.ino` não muda: `idleBoot` carrega o estado (`teamLoad`), dá o trio e grava os recrutas; `idleLoop` chama `teamLoop`. Lutas e trio esperam enquanto houver tela aberta (`mainScreenFree()`), porque inserir na fazenda desloca índices.
- `backup.cpp`: `tpteam` no fim de `NS[]`.

## Calibração e simulações (no PC, `test/test_team.cpp`)

- **Recrutas:** 4 semanas × 12 lutas/dia, time nível 5 e nível 30, fazenda começando vazia e depois enchendo (só entra quem não está lá); média semanal entre 1,5 e 3 e máximo 3 em qualquer janela de 7 dias. `TEAM_CHANCE_PERMILLE` sai daqui (começa em 60).
- **Rota de 7 dias** (84 lutas, média de 12 semillas, time de 3): % de vitória por nível × região (0 / 1 / 2). Antes (rivais de líder, escada 3↑/2↓, degrau 1): iniciais nv 2: 60,0 / 61,0 / 59,2; nv 30: 37,4 / 43,9 / 21,5; nv 60: 22,4 / 26,1 / 10,7. Depois, iniciais (Squirtle, Bulbasaur, Charmander): nv 2: 75,1 / 77,7 / 75,1; nv 30: 77,0 / 77,3 / 76,9; nv 60: 76,5 / 77,2 / 76,5. Depois, formas finais (Blastoise, Venusaur, Charizard): nv 2: 78,7 / 78,1 / 78,7; nv 30: 80,0 / 80,5 / 79,5; nv 60: 80,1 / 80,5 / 79,3. O teste exige 70–85% em todas as combinações.
- Recrutas recalibrados depois da rota fácil (vitória ~78%): chance 80‰, média de 2,54 por semana (mín. 2,00 e máx. 3,00 por save, 20 saves × 4 semanas), maior janela de 7 dias = 3.

## Testes (resumo)

`teamStarters` determinista, 2 distintos, ≠ pet, `R_COMUN`, Kanto, fora da fazenda; `teamBaseForm` (Pidgeot→Pidgey, ramos, Pichu); teto em janela móvel (incluindo relógio maluco); recruta repetido não conta; sem SD não recruta; `idleFoeLevel` e `routeLv` 3 = média; `idleDefaults.routeLv == 3`; `sizeof(TeamState) == 44`; migração; `PetRec` do recruta (nível correto via `levelOf`); `battleGymInit` com `foeLevel = 0` igual ao anterior; testes antigos de `test_idle.cpp` continuam.

## Revisão independente (subagente novo, sem histórico) e o que mudou

Achados confirmados e corrigidos antes de codar: (A1) a ordem de gravação duplicava recruta numa repetição — agora ficha na SD → `tpidle` → `tpteam` → pet, e no loop um recruta grava tudo na hora; (A2) `farmLoad` falho deixava `farmReg` zerado e `farmPut` pisaria numa ficha — novo `farmLoadOk()` trava trio e recrutas; (A3) `IDLESIM` não recruta (`tstate = nullptr`); (A4) `teamLoad` e a migração rodam antes de `idleBoot` lutar, gravando `tpidle` antes de `tpteam` (idempotente); (A5) testes antigos de rota reescritos para o `routeLv` 3; (A6) a entrada de `recAt` que não conta é a primeira a ser trocada; (B1/B2) `tstate` (nome) e `gTeam` definido em `idle.ino` por causa da ordem das abas; (B4) `pet.markDirty()` após registrar na Pokédex; (C1) `prevForm` de `pet.cpp` deixou de ser `static`; (D1) a semente do trio sai do pet (`bornEpoch`, espécie), sem NVS. Aceitos e documentados: restaurar backup sem `tpteam` reabre trio e teto (B6); recrutas fora de Kanto entram na Pokédex como o `farmLoaded` já faria (B5); a inflação de nível (D3) foi medida na simulação de 8 semanas: não ocorre (recruta = nível do time).

## Riscos

| Risco | Mitigação |
|---|---|
| Gravar 2 Pokémon na fazenda do save real | Só no boot com firmware novo; avisar o usuário antes de gravar na placa; ver `farmPut` atômico (`farm.cpp`) |
| Ginásios seguem no nível 12+ | Fora do escopo (Q-D5); a rota vira o treino |
| Chance mal calibrada | Simulação de 4 semanas antes de fixar |
| `routeLv` antigo de saves da Fase 5 | Migração `max(routeLv, 3)` |
| RTC com hora absurda trava recrutas | Entradas de `recAt` no futuro distante não contam |

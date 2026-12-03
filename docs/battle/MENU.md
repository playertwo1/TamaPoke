# Etapa 1 do menu novo: Rotas, Ginásios, Torneio e a limpeza

Plano da etapa 1 (D20) de [../questionario/2026-12-02-menu-atividades.md](../questionario/2026-12-02-menu-atividades.md). As decisões D1–D20 estão lá (citadas aqui como Q-D1…Q-D20). A rota idle é a de [IDLE.md](IDLE.md) e o time inicial a de [TEAM.md](TEAM.md). O motor ([SPEC.md](SPEC.md)) só muda para aceitar HP inicial.

## Objetivo

O menu de atividades passa a ter 5 linhas (Fazenda, Rotas, Ginásios, Lazer, Torneio). Todas as lutas são 3v3 contra a CPU. Sai o código de Amigos e dos esportes.

**Pronto quando:** `make -C test` passa; `tools/test_i18n_formats.py` OK; o firmware compila com `--warnings=all` sem aviso novo nos arquivos tocados; há capturas `SHOT` do menu, das Rotas, da Copa e de um replay; a simulação de ginásio (time bem montado) fica entre 30% e 60% de vitória e a economia de uma semana está registrada em "Simulações".

## Mapa de arquivos

| Arquivo | Papel |
|---|---|
| `battle.h` | `battleInit(..., const uint16_t* startHp = nullptr)`: HP inicial do lado 0 (carregado entre lutas da Copa). Puro. |
| `battle_replay.h` | `replayInit(..., const uint8_t* startHp = nullptr)`: HP inicial mostrado no replay. |
| `battle_gym.h` | `battleGymInit(..., foeTeam, const uint16_t* startHp = nullptr)`; defaults mantêm tudo como hoje. |
| `battle_menu.h` (novo) | Lógica pura: nível do rival (ginásio e Copa), nível médio do time, sorteio do prêmio da Copa, regra do prêmio. Testada em `test/test_menu.cpp`. |
| `idle_battle.h` | `idleFight` vira `idleFightRun(s, p, region, t, offline, salt, state, log)` (chamado também pela luta manual); `idleFight` fica como invólucro com os `static`. `idleRollDay` extraído de `idleAdvance`. |
| `pet.h/.cpp` | Itens novos no FIM do enum; `EGG_SHINY`; `winLeague(region, rnd, item&)`; bit do amuleto em `leagueWon`. |
| `gyms.ino` | Só batalha. Modos `gyMode` (Ginásios, Rotas, Torneio). Sem Provas, sem amigo, sem escalação por prova. |
| `gyms_battle.ino` | Execução de qualquer luta (ginásio, Copa, rota): `GY_REPLAY`, resultado, HP carregado, prêmios. |
| `routes.ino` (novo) | Tela de Rotas (lista de regiões, luta na hora, liga/desliga da automática). |
| `farm_ui.ino` | Hub com 5 linhas (`renderHub`/`hubTap`); `sportsBlocked()` fica (renomear não vale o conflito). |
| `TamaPoke.ino`, `console.ino`, `render.ino`, `touch.ino`, `scene.ino`, `text.ino`, `screens.ino`, `backup.cpp`, `wifisync.cpp`, `sdmon.cpp`, `stackchan.cpp`, `shop.ino`, `pokedex.ino`, `i18n.*`, `idle.ino` | Desvios mínimos (itens, flags, chamadas apagadas). |
| Apagados | `sports.ino`, `friend_play.ino`, `link_ui.ino`, `mail_ui.ino`, `link.cpp/.h`, `linkproto.cpp/.h`, `friendmsg.cpp/.h`, `mail.cpp/.h`, `mailbox.cpp/.h`, `photos.cpp/.h`, `voice.h` (se nada mais usar), e seus testes. |

`sport.h` fica (`Athlete`, `typeOf`, `evoStage`, `athleteOf`, `athleteRating` usado pela Pokédex, `typeBonus`). `gym.h`: sai `gymEvents`, `bestAssign`, `wonRound`; ficam `gymDifficulty`, `leagueDifficulty`, `leaderAthlete`. `petAthlete()` (hoje em `sports.ino`) vai para `gyms_battle.ino`.

Ordem das abas (alfabética, `TamaPoke.ino` primeiro): constantes e `static` de uma aba só existem para as abas seguintes; para usar o que vem depois, declarar o protótipo antes (como `gyms.ino` já faz com `gymBattleAvailable`). `routes.ino` vem depois de `render.ino` e antes de `scene.ino`; é chamada de `gyms.ino` por protótipo.

## Contratos (lógica pura)

### Motor: HP inicial

```
battleInit(s, team, lv, seed, const uint16_t* startHp = nullptr)
```
`startHp[i]` (i = 0..2) vale para o lado 0: `hp = min(startHp[i], maxHp)`. Só vale para espécies válidas. `hp == 0` = já caiu: não age, não conta como vivo, não aplica Intimidate (no `battleInit` e no `BE_INTIMIDATE` de `battleStep`: exige `hp > 0`; sem `startHp` nada muda). O lado 1 sempre começa cheio. `nullptr` = idêntico ao de hoje (teste: mesma semente, mesmo log).

`replayInit(r, log, present, const uint8_t* startHp = nullptr)`: `startHp` tem 6 entradas (0..255, uma por puesto); `view.hp[slot] = !present ? 0 : startHp ? startHp[slot] : 255`, com `startHp[slot] = battleHpValue(mon)` lido ANTES de `battleRun`. Quem caiu antes: `present = true` e `hp = 0` (miniatura cinza). O Intimidate dos aliados vivos vale de novo no começo de cada luta (o estágio de ataque não é carregado, só o HP).

### `battle_menu.h`

```
constexpr uint8_t MENU_GYM_BONUS_FIRST = 3, MENU_GYM_BONUS_LAST = 10;   // Q-D11
constexpr uint8_t MENU_CUP_BONUS_FIRST = 12, MENU_CUP_BONUS_LAST = 15;
uint8_t menuTeamLevel(const uint16_t levels[3], const int16_t dex[3]);   // média arredondada dos presentes (dex >= 1); 1 se ninguém; 1..100
uint8_t menuGymFoeLevel(uint8_t teamAvg, uint8_t gym /*0..7*/, uint8_t difficulty);
        // = clamp(max(teamAvg + 3 + gym, battleFoeLevel(difficulty)), 1, 100)   (+3 no 1º até +10 no 8º)
uint8_t menuCupFoeLevel(uint8_t teamAvg, uint8_t member /*0..4*/, uint8_t difficulty);
        // = clamp(max(teamAvg + 12 + (3*member + 2)/4, battleFoeLevel(difficulty)), 1, 100)   (12,13,14,14,15)
enum CupPrize : uint8_t { CUP_EGG_LEGEND, CUP_MEGA_STONE, CUP_ABILITY_DISC, CUP_SHINY_CHARM, CUP_EGG_SHINY, CUP_PRIZES };
CupPrize menuCupPrize(uint32_t rnd, bool charmWon);
        // r = rnd % 4: 0 ovo lendário, 1 pedra mega, 2 disco, 3 amuleto; se charmWon e r == 3, vira CUP_EGG_SHINY
```
Pesos iguais (25% cada). `charmWon` = `LEAGUE_CHARM_BIT` ligado OU alguma liga já ganha (`leagueWon & 0x1FF`: quem foi campeão no firmware antigo já recebeu o amuleto). NÃO olha a mochila (o amuleto é consumível e vendido: Q-D5 "só pode ganhar uma vez" é do prêmio da Copa).

### Pet: itens, Copa, amuleto

- `ITEM_ABILITY_DISC`, `ITEM_EGG_SHINY` entram DEPOIS de `ITEM_SHINY_CANDY` (a mochila guardada segue valendo: `bag[]` é lido por índice; `ITEM_COUNT` 22 → 24; blob da mochila cresce 44 → 48 bytes: ver "Save").
- `eggItem(kind)` ganha ramo explícito (`EGG_SHINY → ITEM_EGG_SHINY`; a fórmula `ITEM_EGG_COMMON + kind` daria `ITEM_FRUIT_STA`). `useItem` ganha `case` para os dois itens ANTES do `default` (que trata tudo como ovo); `drawItemIcon` também.
- `ITEM_PRICE`: dois zeros (não vendem). `ITEM_NAME` (TamaPoke.ino), `ITEM_ZH` (stackchan.cpp) e `static_assert`s ganham os dois.
- Mochila: a página "cosecha" mostra `FUN_ITEMS` (10) + os dois novos (12 casas, cabe), com mapa explícito nos 3 pontos de `shop.ino` (render, toque, contagem). Testes de `test_pet.cpp` sobre `FUN_ITEMS`, `ITEM_MINT == COUNT-2` e `SHINY_CANDY == COUNT-1` são reescritos (os dois novos ficam por último); `test_stackchan.cpp`/`stackchan.cpp` (buffer da mochila) conferidos com 24 itens. Usar o disco = aviso "uso na etapa 2" (não gasta). Usar o ovo shiny = `hatchEgg(EGG_SHINY)`.
- `EGG_SHINY` (= 5, `EGG_KINDS` 6): sorteia espécie como `EGG_RARE`; `newEgg(EGG_SHINY)` força `eggShiny = true` e preserva o amuleto da mochila (salva e restaura `bag[ITEM_SHINY_CHARM]` como `hatchRegionEgg` já faz, porque `newEgg` o gasta antes). `EGG_RARE_PCT`/`EGG_LEG_PCT` ganham a entrada (20 / 6). Espécies sem arte shiny (`pmdHasShiny`, 10 especies) continuam possíveis, como já é no `hatchRegionEgg`.
- `bool Pet::winLeague(uint8_t region, uint32_t rnd, uint8_t& item)`: valida `region < 9`; marca o bit de campeão (`leagueWon |= 1<<region`, como hoje); sorteia `menuCupPrize(rnd, charmWon)`; dá 1 do item (teto 999; no teto nada é dado e `item = 0xFF`); se foi amuleto, marca `LEAGUE_CHARM_BIT = 1<<15` em `leagueWon` (bits 9–14 e 15 estavam livres; `leagueChampion`/`leagueTitles` só olham r < 9). Devolve `true` sempre que a região é válida (a Copa é repetível). `leagueTitles` passa a mascarar os bits 0–8. O teste antigo de `winLeague` (`!winLeague(0)` na 2ª vez) é reescrito. A 1ª vitória NÃO dá mais ovo lendário + amuleto juntos (Q-D5).
- `startLeague`/`leagueTry` não mudam (uma tentativa por dia por região; a tentativa gasta ao começar a luta 1).

### Ginásio (D10, D11)

`gymFoeLevel` = `menuGymFoeLevel(menuTeamLevel(levels, dex), gym, gymDifficulty(region, gym))`, passado como `foeLevel` a `battleGymInit`. Líderes continuam com `leaderAthlete(dex, difficulty)`. Recompensa e medalha como hoje (`battleReward`, 10% de ovo raro, `winGym`). O custo de lutar (energia −6, humor, vínculo) continua em `Pet::sportsDone` (fica; só o nome é antigo), chamado uma vez ao fim do ginásio ou da Copa, como `finishGym` já faz. Ginásio e Copa usam a escolha manual do time (pet + 2 da fazenda, `farmPick`); a Rota usa o time automático (`idleBuildPet`, favoritos).

### Copa (Q-D3–D6)

- Abre com `pet.leagueOpen(region)` (8 insígnias); uma tentativa por dia (`startLeague`); perder gasta o dia.
- Time = pet + 2 da fazenda (mesma escolha de hoje). 5 lutas: `member` 0..3 (Elite Four) e 4 (campeão), `LEAGUE[region][member]`, dificuldade `leagueDifficulty`, nível `menuCupFoeLevel`.
- O HP do lado do jogador passa de uma luta para a outra: depois de cada vitória, `gyCarryHp[i] = state.side[0].mon[i].hp`; a luta seguinte usa `startHp = gyCarryHp`. Quem caiu fica caído. Sem cura.
- Vencer a 5ª: `winLeague(region, esp_random(), item)`; mostra o prêmio. Perder: fim, só energia gasta (regra do fork: nunca doença). Cada luta ganha dá os pontos de `battleReward` (sem ovo raro; o prêmio da Copa é o item).
- Queda de energia no meio: a Copa não é persistida (a tentativa do dia já foi gasta). Documentado.

### Rotas (Q-D7, D8, D9)

- `routeFightNow(region)`: exige `region < pet.unlockedRegions()` e `sportsBlocked() == nullptr` (que já pede energia ≥ 15; a luta gasta 10), time (`idleBuildPet`) com o pet vivo.
- Roda `idleFightRun(sCopy, p, region, now, false, esp_random(), gyBattleState, gyBattleLog)` onde `sCopy = gIdle` com `region` trocada: mesmo nível de rival (`idleFoeLevel` com o `routeLv` da rota), mesmos treinadores por bioma, mesmos pontos (`3 + diff/8`), treino +1 em rodízio (teto 6/dia local, compartilhado com a automática: `idleRollDay` antes), recruta (só no nó selvagem da trilha, `teamRecruitWild`, desde a Fase 6 passo 3; teto de 3 por 7 dias compartilhado) e `routeLv`/`streak`.
- Depois: `gIdle.routeLv/streak/trainRot/trainToday/day` voltam do `sCopy`; `gIdle.region`, `nextAt`, `foughtToday` e todos os `rep*` NÃO mudam (a luta é vista na hora; o relatório é só da automática; sem teto de 12/dia, só energia, Q-D8).
- Ordem de gravação (TEAM.md): `farmPut` dos recrutas (SD) → `idleSave()` (`tpidle`) → `teamSave()` (`tpteam`) → `idleApply` + `pet.flushSave()`. O replay roda sobre o resultado já gravado.
- Liga/desliga da automática: `idleToggleRoute(region)` (já existe), por um botão na linha da região. Sai da lista de Ginásios (`gymRouteShown`, `GL_ROUTE_Y`).

## Interface

- Hub (`renderHub`, `hubTap`): `HUB_FARM, HUB_ROUTES, HUB_GYMS, HUB_FUN, HUB_CUP`. Ícones (sem arte nova): Fazenda `SPR_ICON_FARM`, Rotas `SPR_ICON_LINK` (liberado com Amigos), Ginásios `SPR_ICON_GYM`, Lazer `SPR_ICON_FUN`, Torneio `SPR_ICON_TROPHY` (liberado com os esportes). Rotas e Torneio ficam cinza se `sportsBlocked()` ou sem insígnias (Torneio: `S_LEAGUE_LOCKED` no toque).
- `gymsOpen` continua sendo a única flag das três telas; `gyMode` (`GM_GYMS`, `GM_ROUTES`, `GM_CUP`) escolhe a lista. `gyStage`: `GY_LIST, GY_DETAIL, GY_TEAM, GY_REPLAY, GY_BATTLE, GY_END` (+ `GY_ROUTES`, `GY_CUP`; saem `GY_ORDER`, `GY_WAIT`).
- Resultado (`GY_BATTLE`) generalizado: guarda `gyFoeTeam[3]`, `gyFoeTitle` na hora de começar (ginásio, Copa ou rota), em vez de ler `foe()`.
- Textos novos só EN e PT-BR (CP437, octais); os outros 7 com `nullptr`, mesma contagem (`tools/test_i18n_formats.py` confere). Chaves: `S_HUB_ROUTES`, `S_HUB_ROUTES_HINT`, `S_HUB_CUP`, `S_HUB_CUP_HINT`, `S_ROUTES_TITLE`, `S_ROUTE_FIGHT_FMT`, `S_ROUTE_AUTO_ON`, `S_ROUTE_AUTO_OFF`, `S_ROUTE_NEED_ENERGY`, `S_CUP_TITLE_FMT`, `S_CUP_FIGHT_FMT` ("%u/5"), `S_CUP_PRIZE`, `S_CUP_LOST`, `S_ITEM_ABILITY_DISC`, `S_ITEM_EGG_SHINY`, `S_DISC_SOON`, `S_BATTLE_TRAIN_FMT`. Strings de recursos apagados (Amigos, esportes) saem com as funções.

## Apagar (D2, D10)

- Amigos: ver "Mapa". Chamadas a limpar: `TamaPoke.ino` (`#include`s, `linkSetGameHandler`, bloco do `linkActive()`/`friendLoop`/`mailTick`/`mailTakeRefund`/`mailVisitTick`, `linkOpen`, `friendsOpen`, `mailBegin`, `mailPmd`), `render.ino` (`renderLink`, `renderFriends`, `drawMailVisitor`, `drawMailPanel`), `touch.ino` (ramos de toque e deslizar e `mailVisitorTap`), `scene.ino` (`mailVisitorOn`), `text.ino`, `console.ino` (`FRIENDTEST`, `MAIL`, `LINK`, `VISIT` se for do correio, `SPORT`), `screens.ino` (`linkActive`/`linkStop`), `wifisync.cpp` (`mailNetSync`, `linkOn`, `netRadioTake/Give` se só o link usava), `backup.cpp` (`mailLock`; os nomes `"link"` e `"mail"` ficam em `NS[]` para os índices das cópias antigas não mudarem), `sdmon.cpp` (`sdLoadVoice`, caminho `/voice/`), `pet.*` (`friendPlay`, `addFriendDex`, `isFriendSeen`, `dexFriend`, chave NVS `dexfr` deixa de ser lida/gravada), `pokedex.ino` (`drawFriendMark`).
- Esportes: `sports.ino`; `sportsBlocked` e `Pet::sportsDone` ficam; `EV_HOW/EV_BONUS/EV_COL` saem (só `EV_NAME` fica, a Pokédex usa); `chOpen`, `rivalPmd` (usado pelo Lazer: fica), `EV_NAME/EV_HOW/EV_BONUS/EV_COL` (Pokédex usa `EV_NAME`: ficam os nomes).
- Também (revisão): `audio.cpp/h` `voicePlay` e `gVoiceHold/Until`, `sdmon.*` (`sdLoadVoice`, ramo `/voice/`, `#include "voice.h"`), `config.h` `MAILBOX_URL/KEY` (comentários), `wifisync.cpp` (`mailNetSync`, include de `mailbox.h`; `netRadioTake/Give` ficam se `screens.ino` usar para o portal), `test/Makefile` (SOURCES e `linkproto/friendmsg/mail`), `leagueTitles`. Remover `linkOpen`/`friendsOpen`/`chOpen` exige editar todas as listas (`mainScreenFree`, `console.ino:86`, `text.ino`, `touch.ino`, `scene.ino`). `gyms.ino` é reescrita (não desvio mínimo): ficam `openGyms`, lista, ficha, escolha de time, `drawBadge`, `finishGym`; saem Provas, alinhamento, amigo/ajudante.
- Fora desta etapa: xadrez (etapa 3), `tools/mailbox-worker` (servidor externo: não é firmware; fica e é citado no relatório).

## Save e migração (risco)

| O quê | Mudança | Compatibilidade |
|---|---|---|
| NVS `tamapoke` / `bag` | `ITEM_COUNT` 22 → 24 | Carregar: ler o blob guardado com `getBytesLength`; os índices antigos mantêm o significado; os 2 novos começam em 0. Conferir o `load()` atual antes de mexer. |
| NVS `tamapoke` / `gyml` | bit 15 = amuleto já dado pela Copa | `leagueWon` antigo tem bits 0–8: bit 15 = 0 = "ainda não". |
| NVS `tpidle`, `tpteam` | formato inalterado | — |
| SD (fazenda, `PetRec`) | inalterado | — |
| NVS `link`, `mail`, `dexfr` | deixam de ser usados | Ficam órfãos (inofensivos); `NS[]` do backup mantém os nomes. |

Quem tem a mochila do firmware antigo e atualiza só o app (`write_flash 0x10000`) mantém o NVS: o teste de migração do pet cobre "mochila de 22 itens".

## Simulações (no PC, `test/test_menu.cpp`)

1. **Ginásio:** time "bem montado" = 3 espécies de tipos variados, forma final/intermediária, genes 100, treino 60, nível L = 30 e 60, contra os 8 ginásios de Kanto e Johto... com `menuGymFoeLevel`. Meta (Riscos do questionário): 30–60% de vitória no ginásio com um time assim; abaixo de 30% com time de tipos variados = alerta.
2. **Copa:** 5 lutas seguidas, com cura total entre elas (D21); taxa de campeão e média de lutas ganhas.
3. **Economia de uma semana:** pontos/dia (rota automática 12 lutas, 10 energia cada; lutas manuais gastando energia; ginásios; sem xadrez); alerta se < ~30 pontos/dia. O número vai para a seção de resultados deste arquivo.

### Resultados (rodados em 2026-12-02, `make -C test`; 10 times finais de tipos variados, genes 100)

**Regras finais (D21 e ajuste de ginásios):**
- **Copa (D21):** o time volta inteiro (cura total) antes de cada uma das 5 lutas, sem `startHp` no jogo (o motor e o replay mantêm o parâmetro, testado, sem uso hoje). Rivais a média do time + 6, 7, 7, 8 (Elite Four) e + 9 (campeão), sem piso por região (`menuCupFoeLevel`, `MENU_CUP_BONUS`). Os Pokémon da Copa vêm **sem treino e com genes 90** (`menuCupRival`): o nível os põe acima do time, não o treino.
- **Ginásios:** bônus de nível iguais (+3 … +10), **sem o piso** `battleFoeLevel(gymDifficulty)`. O líder treina pelo menos como o time: `max(treino de leaderAthlete, treino médio do time + nível × 45 %)` (`menuGymLeader`); genes de `leaderAthlete` iguais.

**Por que mudou (medido antes de alterar):**
- A causa do 0–3 % das regiões 3 e 6 com time de nível 20 era o **piso** (`12 + região×8 + gimnasio`: nível 36–43 e 60+ contra um time de nível 20). Sem o piso, o mesmo time sobe de 0,2–3,1 % para 19–34 %.
- Em Kanto, só com os bônus não dava: a partir de nível 60 o rival bate no teto de nível 100 e `leaderAthlete` treina pouco (8 + dificuldade×1,3 ≈ 9–18), então um time treinado ganhava 77–91 %. Por isso o líder passou a acompanhar o treino do time.
- Na Copa, as vitórias dependem muito das espécies do alto mando e do campeão (por membro, Kanto Nv50/90, rival sem treino e genes 90: 94–100 % nos 3 primeiros, 30–53 % no 4º, 62–78 % no campeão); sem tirar treino e genes dos rivais, o Elite Four +6..+9 ficava em 0–5 % de campeão.

**Ginásio, antes e depois** (média dos 8 ginásios da região; "antes" = +3..+10 com piso, 4 times × 100 sementes; "depois" = regras finais, 10 times × 30 sementes; treino do time 30 / 70):

| Região, nível | Antes | Depois |
|---|---|---|
| 0, Nv20 | 35,8 / 64,7 % | 29,0 / 29,3 % |
| 0, Nv40 | 70,5 / 82,8 % | 41,5 / 41,8 % |
| 0, Nv60 | 77,0 / 88,5 % | 46,5 / 47,7 % |
| 0, Nv90 | 81,1 / 91,5 % | 47,0 / 56,0 % |
| 3, Nv20 | 3,1 / 3,1 % | 25,0 / 26,2 % |
| 3, Nv40 | 33,9 / 44,5 % | 34,6 / 36,2 % |
| 3, Nv60 | 40,5 / 60,6 % | 38,1 / 38,2 % |
| 6, Nv20 | 0,2 / 3,1 % | 17,8 / 24,9 % |
| 6, Nv40 | 12,5 / 15,6 % | 23,1 / 31,9 % |
| 6, Nv60 | 29,8 / 48,4 % | 27,5 / 35,2 % |
| 6, Nv90 | 39,0 / 57,2 % | 34,0 / 39,6 % |

Kanto, Nv30–90: 37,5–56,0 %, dentro de 30–60 % (o teste confirma Nv30/40/60). Nv20 fica em 29 % (marginal). Região 6 com time de nível baixo continua abaixo de 30 % (17,8–27,5 % até Nv60 com treino 30): sobra o treino (≈70) e os genes dos líderes da região, que o nível não alcança; não mexi neles para não sair da faixa de Kanto.

**Copa** (campeão %, 10 times × 40 sementes, cura total, rivais sem treino; treino do time 20 / 40 / 60 / 80):

| Região, nível | tr 20 | tr 40 | tr 60 | tr 80 |
|---|---|---|---|---|
| 0, Nv30 | 0,0 | 4,2 | 9,8 | 16,0 |
| 0, Nv50 | 10,0 | 12,8 | 33,8 | 40,0 |
| 0, Nv70 | 10,2 | 31,8 | 39,5 | 47,0 |
| 0, Nv90 | 22,8 | 37,0 | 41,2 | 59,2 |
| 3, Nv50 | 20,0 | 27,2 | 40,0 | 45,5 |
| 3, Nv70 | 23,8 | 40,0 | 42,2 | 76,0 |
| 6, Nv50 | 0,0 | 0,0 | 5,8 | 19,8 |
| 6, Nv70 | 0,0 | 3,5 | 25,2 | 22,5 |
| 6, Nv90 | 0,0 | 13,8 | 29,8 | 24,5 |

Antes (D3/D4: +12..+15, sem curar, rivais de `leaderAthlete`): 0,0 % de campeão em todas as combinações. Agora, perto de 25 % para um time normal (Kanto Nv50–70, treino 40: 13–32 %; região 3 Nv50, treino 40: 27 %); o teste exige 12–40 % em Kanto Nv70 com treino 40 e 60. Região 6 com time fraco continua inalcançável (0 %), de nível 90 e treino ≥ 60 sobe a 25–30 %.

**Economia** (rota com 5/10/12 lutas por dia; vitória medida em 200 lutas; a energia só limita quantas lutas cabem):

| Região | Vitória | 5 lutas/dia | 10 lutas/dia | 12 lutas/dia |
|---|---|---|---|---|
| 0 | 77 % | 11,6 pts | 23,1 pts | 27,7 pts |
| 3 | 77 % | 23,2 pts | 46,5 pts | 55,8 pts |
| 6 | 74–76 % | 33–34 pts | 66–68 pts | 79–81 pts |

Leitura: só com Rotas de Kanto fica **abaixo de ~30 pontos/dia** mesmo no limite de 12 lutas (alerta do questionário); a partir da região 3 passa. Não inclui o Lazer, os prêmios de ginásio nem a Copa. A energia (10 por luta, +6/+4 por cuidar) é o limite real: 10 lutas por dia pedem 100 de energia.

## Testes (resumo)

`battleInit` com `startHp`: caído não age nem aplica Intimidate; `startHp` nulo = igual ao antigo; HP acima do máximo é cortado; `replayInit` com `startHp`. `battle_menu.h`: níveis de ginásio 1..8 (+3..+10) e piso; Copa 12..15 e piso; teto 100; `menuTeamLevel` com vagas vazias; `menuCupPrize` (distribuição e `charmWon`). `idleFightRun` = `idleFight` (mesma semente, mesmo resultado, estado igual); luta manual não toca `rep*`/`nextAt`/`region`. Pet: `winLeague` repetível, amuleto uma vez, ovo shiny sempre shiny, mochila de 22 itens migra. i18n: mesma contagem. Testes de Amigos e esportes saem com o código.

## Divisão do trabalho

| Parte | Quem | Motivo |
|---|---|---|
| Plano, `battle.h`, `battle_menu.h`, `pet`, save, `idle_battle.h`, ordem de gravação, integração | coordenador (esta sessão) | Risco: save, itens, ordem NVS/SD |
| Revisão independente deste plano | subagente novo sem histórico | Regra do projeto; a decisão é de mão única |
| Apagar Amigos/esportes e corrigir a compilação | coordenador | Acoplado; o compilador guia |
| Textos EN/PT em `i18n.h/.cpp` | subagente `haiku` | Mecânico, contrato fechado (chaves acima), conferido por `test_i18n` e pelo script |
| Telas (Rotas, Copa, lista) | coordenador, depois conferidas por `SHOT` | Julgamento de layout e integração com o replay |

## Checkpoints

1. Plano revisado sem histórico e achados resolvidos.
2. Lógica pura + testes no PC passando; simulações registradas.
3. Telas e hub; Amigos e esportes apagados; firmware compila.
4. Capturas `SHOT` e docs (DECISIONS, ROADMAP).
5. Revisão do diff, commit (sem push).
6. Gravação na placa: SÓ depois do aviso ao usuário.

## Revisão independente (subagente novo, sem histórico) e o que mudou

Achados confirmados e incorporados acima: (A) `eggItem` somaria `ITEM_FRUIT_STA` para `EGG_SHINY`; (B) `useItem`/`drawItemIcon` tratam item sem `case` como ovo; (C) o teste "já tem o amuleto" olhava a mochila, que é consumível e vendida: agora é o bit 15 ou liga já ganha, e `newEgg(EGG_SHINY)` preserva o amuleto; (D) página "cosecha" e testes de `FUN_ITEMS`/`MINT`/`SHINY_CANDY`/stackchan; (K) o bloqueio real de energia é 15 (`sportsBlocked`); (L) lista de apagar completada (audio, sdmon, wifisync, Makefile, listas de flags); (O) `winLeague` e `leagueTitles` com máscara; `Pet::sportsDone` fica como custo de lutar. Rejeitado: G (o plano já dizia 6 entradas; texto esclarecido). Aceitos como risco documentado: downgrade para firmware antigo perde a mochila (blob de 48 B > 44: `getBytes` devolve 0); a celebração de recruta ganho nas Rotas só aparece ao sair do menu (a fila já espera `mainScreenFree`).

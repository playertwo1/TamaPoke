# XP de verdade (plano)

Decisões: [questionário da apresentação da batalha](../questionario/2026-12-02-apresentacao-da-batalha.md), **D1 a D4, D9 a D12**. Hoje o nível vem da **idade** (`levelOf` em `pet.cpp`); depois deste plano vem do **XP**, dividido igualmente pelos 3 Pokémon que lutam.

## 1. Regras decididas
1. XP é a única fonte de nível (D1, D2). A idade deixa de dar nível; cada save mantém o nível de hoje, convertido para o XP mínimo desse nível.
2. 3 curvas (D3), pela raridade da **forma básica** da linha (cadeia `prevForm`, `xpCurveOfDex` em `pet.cpp`): comum = rápida (`4n³/5`), rara = média (`n³`), lendária = lenta (`5n³/4`); nível 1 = 0 XP, teto 100.
3. XP da luta (D4, D10, D11): o total é por luta e cada um dos 3 do time recebe **um terço** (mesmo quem caiu). Depende do nível do rival; líder, ginásio e copa pagam bônus; derrota paga pouco.
4. Evolução (D12): só o nível por XP, mais as condições de hora, vínculo e item do outro questionário. Saem a regra de 3/5/7 dias (`EVO1/2/3_AGE_MIN`), o desconto por descuido e o `lvFloor`.
5. Quem está na granja e não luta **não sobe** (sem XP). A régua `FARM_GROWTH_DIV` deixa de dar nível.

## 2. Números (a calibrar em simulação)
- Ritmo alvo: o de hoje, cerca de **6 níveis por dia** no parceiro (um nível a cada `LEVEL_SLOW_MIN` = 240 min na forma final; nas formas iniciais sobe mais).
- Um nível custa ~`3·n²` XP na curva média. Com 12 lutas por dia, cada Pokémon precisa de ~`6·3·n²/12 = 1,5·n²` XP por vitória: **XP por cabeça = `3·nívelRival²/2`** (média); derrota = 20 %; líder, ginásio e copa ×2.
- Estes valores são o ponto de partida; a calibração mede níveis por dia, e o teto de 100 só é alcançado em semanas.

## 3. O que muda no código
| Peça | Mudança |
|---|---|
| `xp.h` (novo, lógica pura) | curvas, `xpForLevel`, `levelFromXp`, XP por luta, divisão por 3, conversão nível→XP dos saves antigos |
| `pet.h/.cpp` | campo `xp` (NVS), `level()` por XP, remove `lvFloor`/`ageForLevel`/`evoAgeNeeded` por idade, migração do save |
| `farm.h/.cpp`, `PetRec`, `backup.cpp` | `xp` em cada ficha da granja e no backup (formato novo, versão acima) |
| `idle_battle.h`, `routes.ino`, `gyms_battle.ino`, Copa | dar o XP ao fim da luta, ao parceiro e aos 2 do time; `IdleFight` leva o XP ganho |
| tela de resultado | XP ganho e barra de cada um dos 3, comemoração ao subir, atributos antes/depois, evolução na hora (D9) |
| testes | `test_xp.cpp` (novo), `test_pet.cpp` (nível), migração, `econ_week`/`sim_battle` com XP |

## 4. Fases (cada uma compila e passa nos testes)
1. **Lógica pura** (`xp.h` + testes): curvas, XP por luta, divisão, conversão. Não toca no save.
2. **Dados**: `xp` no `Pet`, na ficha da granja e no backup, com migração a partir da idade. Nível ainda sai da fórmula antiga até a fase 3.
3. **Nível por XP**: `level()` lê o XP; evolução pelo nível; remove a idade como régua.
4. **XP nas lutas**: auto, "Lutar agora", ginásio e Copa dão o XP; relatório da rota soma.
5. **Telas**: resultado com XP, barra, comemoração, atributos, evolução.
6. **Calibração e docs**: níveis por dia, economia (30 a 103 pts/dia), ginásios (30 a 60 %).

## 5. Riscos
- É decisão de mão única: o save passa a ter `xp` e perde a idade como régua. A migração é a peça mais sensível (testar com blobs reais).
- A tela de evolução e o tamagotchi do início (3 dias para a 1ª forma) mudam de feeling; revisar se o jogo parecer rápido demais.
- Nível alto demais quebra a calibração dos ginásios (30 a 60 %): o teto de nível dos rivais (`menuGymFoeLevel`) precisa acompanhar.
- A Copa e o auto-jogo precisam entregar o XP aos 3 mesmo quando o relatório é gravado offline.

## 6. Estado (2026-12-03)
- Feito e testado: fases 1 a 5 (lógica de XP, save v7→v8 com migração, nível e evolução por XP, XP nas lutas, resultado com XP/nível/barra/atributos), mais: despedida por nível 50 (`FAREWELL_LEVEL`, saiu a idade de 7 dias), evolução dos Pokémon da granja na ficha da SD ao chegar no nível (`idleFarmEvolve`; só ao fim das lutas, porque a granja é ordenada por espécie), pergunta de evoluir do parceiro ao sair do resultado (`gymOfferEvolve`), crítico (8 %, ×1,5) e erro (4 %) no motor sem gastar rng.
- Calibração (`make econ`, `sim_battle.sh`): ginásios 39–50 % (alvo 30–60), economia 44/67/99 pts/dia (alvo 30–103), rota 56–82 %.
- Camadas de dados: ver `docs/battle/DADOS.md`.
- Não feito: confete/sprite saltando (arte: fica com o Codex; o prompt foi entregue no chat); XP sem rota automática/RTC; XP por Pokémon da granja que não estava no time; golpes por espécie (última camada de D5).

## Aviso de golpe novo (8.8)

Subir de nível avisa os golpes que a espécie aprende na subida: "Charmander aprendeu Slash!" / "Charmander learned Slash!".

- **Cálculo:** `battleNewMoves(dex, nívelAntigo, nívelNovo, out)` (`battle_moveset.h`, puro, testado em `test/test_moveset.cpp`) = `battleLearned(novo)` menos `battleLearned(antigo)`, em ordem de aprendizado. Vale para saltos (29 para 31), respeita o teto de 40 da lista da ficha e não repete golpe já sabido. Sem subida, dex inválido ou espécie sem tabela: 0. Nada novo no save.
- **Regra do texto:** os 2 primeiros golpes e "+N" com o resto ("Slash", "Slash, Flamethrower", "Slash, Flamethrower +2"; `battleNewMovesText`). Tamanho 2; se a linha não cabe nos 440 px, só o primeiro ("... Slash +2!") e, se ainda assim não couber, tamanho 1. String `S_MOVE_LEARNED_FMT` ("%s learned %s!" / "%s aprendeu %s!").
- **Onde aparece:** (1) resultado de uma Rota: linha verde sob a fila de atributos de cada um que subiu e aprendeu algo (o bloco sobe se precisar de mais linhas); (2) comemoração de nível do companheiro na tela principal: linha dourada sob "Lv.N!", que cobre também as subidas por ginásio / Copa, que não têm tela de nível própria. Os da fazenda que sobem fora da tela não avisam.
- **Ficha (página 1):** as casas de golpe aprendidos numa subida desta sessão levam a marca "NEW" / "NOVO". A lista vive na RAM (`BNewMoveLog`, 16 pares, o mais velho sai primeiro); some ao reiniciar e não muda o save.
- **Capturas:** `docs/battle/img/golpe-novo-8-8/` (`golpe-novo-8-8.txt` e `-pt.txt`).

> Os números de XP deste plano foram trocados em 2026-12-11: ver [PROGRESSAO.md](PROGRESSAO.md).

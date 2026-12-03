# Dados dos Pokémon em camadas (D5–D11 de `docs/questionario/2026-12-02-moedas-e-dados-pokemon.md`)

| Camada | O que é | Onde |
|---|---|---|
| Naturezas reais | 25, +10 %/−10 % nos 5 atributos (5 neutras); a "mania" de cuidado continua separada; a menta troca as duas | `nature.h`, `battleStatsOf`, `Pet::natReal`, ficha de estado |
| Genes | 6 (HP, Atq, Def, AtqE, DefE, Vel), 90–110 %; os 3 novos valem 0 = o par de antes (saves antigos não mudam) | `PetRec` v8, `Athlete.geneHp/geneSpA/geneSpD` |
| Treino | 6 eixos 0–100: Atq/Def/Vel pelas rotas e poções; HP/AtqE/DefE pelas vitaminas (`ITEM_VIT_*`, +10) | `Athlete.trHp/trSpA/trSpD` (AtqE/DefE somam ao de Atq/Def) |
| Evolução | piedra (usa-se no parceiro e evolui na hora), dia/noite e vínculo ≥ 70; sem gatilho vai à forma de sempre. Tabela curada de ~50 arestas; as demais seguem por nível | `evo_cond.h`, `Pet::evoBlock/useStone` |
| Loja 2 (páginas 5 e 6 do livro) | 5 piedras, 3 vitaminas, baga de cura, baga antiestado, ataque X, faixa de poder | `SHOP2_LIST`, `shop.ino` |
| Itens de batalha | bayas e ataque X: só em "Lutar agora" e ginásio (marcam-se na mochila 2; gastam ao começar); a faixa de poder fica no Pokémon | `Pet::battleKit`, `takeBattleKit`, `Athlete.kit/held` |

Preços grandes subidos a ~1 semana de ganho (44–99 pts/dia): amuleto shiny 400, ovo lendário 350, poção de evolução 300, pedra mega 450, doce shiny 700.

Não feito: golpes por espécie (última camada de D5); piedras além das 5 (sol, brilho, noite, alvorada) e itens segurados além da faixa de poder; ficha v8 guarda `heldItem` mas só a faixa existe; as rotas automáticas não treinam HP/AtqE/DefE (só as vitaminas).

# Pesquisa: dados de Pokémon (PokeAPI) e moedas

Levantamento pedido em 2026-12-02, **sem decisão tomada e sem código**: serve de base para um questionário (skill `questionario`) antes de qualquer fase nova.

## 1. O que altera um Pokémon: PokeAPI x TamaPoke

Fonte: tabelas CSV do PokeAPI (`github.com/PokeAPI/pokeapi`, `data/v2/csv/`), espécies 1..1025, baixadas em 2026-12-02. Os números abaixo saem de um script de contagem sobre esses CSVs (`pokemon_evolution`, `natures`, `pokemon_moves`, `moves`, `experience`, `growth_rates`, `pokemon_species`, `pokemon_stats`, `pokemon_abilities`). O que o TamaPoke faz hoje vem do código (`tools/gen_dex_modern.py`, `tools/gen_battle.py`, `docs/battle/SPEC.md`, `pet.h`, `pet.cpp`).

| Atributo | O que o PokeAPI tem (medido) | O que o jogo faz hoje | Lacuna |
|---|---|---|---|
| **Nível de evolução** | 484 das 1025 espécies evoluem de outra. 326 por nível simples (7 a 64, média 29,5); 21 por nível + condição; 46 por level-up sem nível (amizade, hora do dia, golpe, local); 53 por item; 25 por troca; ~15 de gatilhos únicos (spin, torre, 3 críticos, moedas do Gimmighoul...). 76 espécies com mais de um destino (ramificação). Condições extras mais comuns: item de gatilho (95 linhas), hora do dia (89), item segurado (84), local (31), amizade (20), golpe conhecido (16). | `dex.h` tem `evolvesTo` e `evolveLevel`. O nível sai do PokeAPI quando é nível simples; os demais viram constantes (**item = 30, troca = 40, outros = 25**, e sempre ≥ nível do pai + 5) em `gen_dex_modern.py`. O nível do Pokémon é **por idade** (`levelOf` usa minutos de vida e o nível de evolução da forma anterior), não por XP. | Condições reais (amizade, hora, item, golpe) não existem; ramificações escolhem uma só. |
| **Curva de XP** | 6 curvas: medium 399 espécies, medium-slow 261, slow 255, fast 67, slow-then-very-fast 29, fast-then-very-slow 14. XP até o nv 100: 600 000 a 1 640 000. | Não usada: o nível cresce com o tempo de vida. | Ninguém "sobe mais rápido" por espécie. |
| **Natureza** | 25 naturezas: 5 neutras e 20 que sobem um atributo ×1,1 e descem outro ×0,9 (Atq, Def, AtqEsp, DefEsp, Vel). | 5 "manias" de cuidado (`NAT_EASY/GLUTTON/PLAYFUL/TIDY/LAZY`), que mexem em cuidado, **não** em atributos de batalha. | A natureza dos jogos não afeta a luta. |
| **IVs** | 31 por atributo (0 a 31) nos jogos; o PokeAPI não guarda IV por indivíduo. | `geneAtk/Def/Spe`: 90 a 110 % (≈ ±10 %), só Atq, Def e Vel (HP usa o gene de Def; AtqEsp e DefEsp usam os de Atq e Def). Recruta sorteia 90 a 110. | Genes são 3, não 6. |
| **EVs** | 1025 espécies dão EV ao ser derrotadas, média 1,90 pontos de EV por vitória (rendimento por atributo na coluna `effort` de `pokemon_stats`). Nos jogos: 252 por atributo, 510 no total. | `trAtk/trDef/trSpe`: treino 0 a 100 por atributo, +1 por vitória de rota (teto 6/dia) e no Dojo; multiplica o atributo por (200+treino)/200. | O rendimento de EV por espécie derrotada não é usado. |
| **Habilidades** | 1025 espécies; média de 2,35 slots; 856 com habilidade oculta. | Só as que viram **passivas** (12 efeitos + Contágio, ids 9..11, 20..23, 29). `Disco de habilidade` dá qualquer opção a qualquer espécie. | A maioria das habilidades não existe. |
| **Golpes** | 938 golpes: 395 físicos, 266 especiais, 277 de status; poder 0 a 250 (média 77). Por nível: 153 mil linhas (1025 espécies, média de 19,3 golpes distintos, máx. 41); por TM 351 mil; por ovo 32 mil; por tutor 48 mil. | **Um ataque genérico** (poder 60, tipo principal, STAB 3/2). Golpes só entram como **suporte** por espécie (24 suportes: Reforço, Treinar, Barreira, Envenenar...), vindos dos golpes que a espécie aprende em qualquer geração/método. | Não há golpe por nível nem escolha de golpes. |
| **Outros campos de espécie** | amizade base 0 a 140 (média 60), taxa de captura 3 a 255 (média 95), `gender_rate`, `hatch_counter` 5 a 120 (média 29), 19 bebês, 71 lendários, 23 míticos. | Vínculo (`bond`) e ovos têm regras próprias; raridade (R_COMUN..R_LENDARIO) em `dex.h`. | Amizade base, captura e tempo de ovo por espécie não entram. |

Leitura: **o que já vem do PokeAPI** é o nível de evolução (parcialmente), tipos, bases, habilidades que viram passivas e o conjunto de golpes que vira suporte. **O que o PokeAPI oferece e o jogo ignora**: curvas de XP, as 25 naturezas com efeito de atributo, 6 IVs, EV por espécie, condições de evolução, golpes por nível.

## 2. Moedas (pontos)

No jogo, a moeda é o **ponto** (`pet.earn`, ícone laranja no canto da tela). Hoje:

**Entradas** (código; economia medida em `make -C test econ`):

| Fonte | Valor |
|---|---|
| Passos | 1 ponto por 1000 passos, **máx. 5 por dia** (`STEP_PTS_EVERY`, `STEP_PTS_MAX`) |
| Rota automática e "Lutar agora" | `2 + diff/8` por vitória (desde a trilha; era 3), +10 + diff/2 no líder |
| Ginásio | `10 + diff/2` por vitória + 10 % de ovo raro |
| Liga/Copa | prêmio de item (ovo lendário, pedra mega, disco, amuleto shiny) |
| Abrir região | 200 pontos (`REGION_REWARD_PTS`) |
| Lazer | Quiz paga `hits*2` (3/5 dá 6, custa 3); outras opções custam pontos |
| Expedição e prêmios do celular | `pet.cpp` (`reward`, expedição) |

**Saídas** (`ITEM_PRICE` em `pet.h`, Lazer em `fun.h`):

| Item | Preço |
|---|---|
| doce 2, remédio 3, poções de força/velocidade 5 | consumíveis |
| ovo comum 10, ovo raro 30, ovo lendário 100 | ovos |
| amuleto shiny 50, poção de evolução 100, pedra mega 150, menta 50, doce shiny 500 | raros |
| Lazer: 8 opções, 3 a 15 pontos cada (todas somam 69) | por dia |

**Economia medida hoje** (pontos/dia, rota ligada a 12 lutas/dia): Kanto 48,9, Johto 67,3, Sinnoh 102,6; com a rota apagada 26,4 / 32,4 / 47,7. O LAZER.md já dizia que o aperto é no início (Kanto sem rota: 27/dia; as 8 opções do Lazer custam 69).

**Ideias para ganhar mais moeda** (nada aplicado; para decidir):
1. Subir `STEP_PTS_MAX` (5 → 8) ou o ganho do Quiz (`hits*3`).
2. Vender itens (os nós de item da trilha e o líder já dão doces e ovos; um preço de venda converte em moeda).
3. Bônus de sequência diária (dias seguidos cuidando do pet).
4. Missões diárias ou semanais (ex.: vencer o nó selvagem, completar uma volta da trilha).
5. Pontos do líder maiores (hoje `10 + diff/2`) e/ou bônus a cada volta completa.
6. Dar moeda por recrutar e por evoluir.

## 3. Outras fontes (sites de fãs)

O PokeAPI foi o canal medido acima, porque o projeto já o usa e ele é baixável em CSV. Os mesmos dados e regras estão em sites de fãs amplamente conhecidos (Bulbapedia, Serebii, Smogon, Pokémon Showdown). **Não baixei essas páginas nesta pesquisa**; o que segue é a regra padrão dos jogos, a conferir na Bulbapedia antes de virar código:

- IV: 0 a 31 por atributo (6 atributos); EV: 0 a 252 por atributo e 510 no total, 4 EV = +1 ponto no nível 100.
- Atributo: `floor((floor((2·Base + IV + floor(EV/4)) · Nv / 100) + 5) · natureza)` (natureza 1,1 / 1,0 / 0,9); HP: `floor((2·Base + IV + floor(EV/4)) · Nv / 100) + Nv + 10`.
- 25 naturezas = 5 neutras + 20 (uma sobe e outra desce 10 %); o PokeAPI as tem em `natures.csv`.
- Golpes por nível, por geração, estão no PokeAPI (`pokemon_moves`, coluna `version_group_id`) e também na Serebii/Bulbapedia por jogo; hoje o projeto usa "qualquer geração/método".
- Tabelas de Smogon (usos, conjuntos) servem para dar **sets prontos** a líderes e rivais sem inventar golpes.

Comparando com o jogo: a fórmula de atributo do TamaPoke (`SPEC.md`) já é parecida (base · gene · nível, treino como EV), mas com gene de ±10 % em 3 atributos em vez de IV 0 a 31 em 6, e sem natureza.

## 4. Próximo passo sugerido

Rodar um **questionário** (skill `questionario`) com duas frentes separadas: (a) qual parte do que o PokeAPI oferece vira regra no jogo (por exemplo, "natureza afeta atributo", "golpes por nível"), em ordem de custo e de impacto na economia de batalha; (b) como o jogador ganha moeda sem estourar o teto de ~103 pontos/dia nem apertar o início. Os números deste documento servem de base.

# Criação com herança (fatia 8.15, D11)

Base: `CRIACAO-7-15.md`. A criação na fazenda passa a herdar **1 golpe**, a **passiva** de um pai e dá **mais chance de shiny** a pares raros. Código em `breed.h` (puro), `pet.cpp` (`hatch`, `hatchBredEgg`, `breedParentOf`), telas em `farm_ui_breed.ino`, `shop.ino` e a ficha (`status_ui.ino`).

## Regras

A ordem dos sorteios de `breedMakeEgg` é fixa e a da 7.15 vem primeiro (espécie, natureza, 3 posições de gene, pai de cada gene), então **a mesma semente dá a mesma espécie/natureza/genes de antes**. Depois: brilho, golpe, passiva. Tudo sai da semente (dois dex + hora de início): determinístico, um corte de luz não muda o ovo.

### Golpe (1 por ovo, `breedMoveOk`)
- Candidatos: os 4 golpes **montados** do pai (os que a ficha dele mostra; `breedParentOf` resolve com `battleResolveMoves`), sorteando antes qual pai. Se o pai sorteado não tem candidato legal, vale o outro. Um candidato ao acaso, sem repetidos.
- Legal para a cria quando: está em `BMOVES`; é de dano (não status), potência 1..**80** (`BREED_MOVE_POW_MAX`); é do **tipo da cria ou Normal**; a espécie da cria **não o aprende por nível** (a tabela inteira `BLEARN`, sem o corte de nível 40); não é golpe de recarga (8.12) nem de terreno (8.13).
- Guardado em `Pet::eggMove` (NVS `mvx`; `PetRec.eggMove` v10). Vale como golpe elegível na ficha mesmo sem ser aprendido: `battleResolveMoves/battleNextMove/athleteApplyMoves` ganharam o parâmetro `extra` (padrão 0 = nada, comportamento idêntico ao de antes). Se o jogador não o monta, o conjunto automático segue igual. Na eclosão revalida-se (`breedMoveOk`), então um ovo antigo ou adulterado nunca dá um golpe ilegal.
- Ele não substitui nada sozinho: só é *oferecido* ao rodar os golpes da ficha, ou nunca se o conjunto estiver no automático (4 zeros).

### Passiva (`breedPassiveOk`)
- Com **50 %** (`BREED_PAS_PCT`) a cria herda a passiva **em uso** do pai sorteado (`skillResolvePassive`, ou seja, a escolhida; se não vale, a do outro pai).
- Vale se for passiva de verdade (`skillPassiveBit >= 0`), se **as regras normais da cria** a aceitam sem disco (`skillResolvePassive(dex, sel, false) == sel`: máscara da espécie) e se **não é a passiva natural da cria** (senão não herdaria nada). Sem disco de habilidade: o disco continua sendo o único caminho para passivas fora da máscara.
- Aplicada em `passiveSel` na eclosão (`Pet::hatch`), revalidada pela espécie de ali.

### Shiny (`breedShinyDen`)
- O sorteio comum de shiny (1/48 base, 1/24 com despedida, amuleto /4 etc., `Pet::newEgg`) **não muda** e o amuleto continua sendo gasto igual.
- **Par raro** = (a) as duas linhas são raras (forma base da linha com raridade `R_RARO` ou `R_LEGENDARIO`; 394 de 1025 espécies) **ou** (b) um dos pais é shiny. Esse par soma um segundo sorteio de **1/24**. Se valem as duas coisas, **1/12**.
- O resultado entra no ovo (`BM_SHINY`, bit 6 de `mask`) e `hatchBredEgg` faz `eggShiny |= BM_SHINY` (soma ao comum, nunca tira).
- Efeito na economia de raros: com a base 1/48 (~2,1 %) o ovo criado de par raro passa a ~6,3 % (x3) e o das duas condições a ~10,4 % (x5). Pares de linhas raras são ~14,7 % de todos os pares possíveis (77.196 de 524.167); a criação já está limitada a 1 ovo por par por dia, 12 h de espera e 3 ovos de estoque (~2 ovos/dia no máximo). Ou seja, no máximo ~0,1 shiny por dia extra e só quem investe em pares raros. Não mexe em raros de luta, loja nem Copa. Sinal de revisão de D11 (shiny desvaloriza a coleção): não acionado; se acionar, ajustar `BREED_SHINY_DEN_RARE/BOTH` (constantes únicas).

## Equilíbrio (medido, `test/sim_heranca.sh`)
3v3 de espécies ao acaso, 8000 lutas por linha, treino 30, os golpes montados como no jogo. **Pior caso**: *todos* os bichos do time com o melhor golpe herdável no lugar do ataque mais fraco.

| Nível | base | com golpe herdado (regra do jogo) | delta |
|---|---|---|---|
| 10 | 49,4 % | 68,6 % | +19,2 |
| 30 | 50,4 % | 58,3 % | +8,0 |
| 60 | 50,2 % | 52,8 % | +2,6 |

Sem o limite de potência/tipo (qualquer golpe de dano) seria +27,0 / +15,0 / +6,8: foi por isso que se limitou a potência 80 e ao tipo da cria ou Normal. O efeito real é bem menor que o pior caso porque (a) só 1 bicho por time herda um golpe, e só a partir de pares de criação, e (b) o jogador tem de montar o golpe na ficha. Nas lutas de ginásio/Copa/Rotas a mudança vale para um time criado e montado pelo jogador: aceitável, não toca nos adversários.

Passiva herdada = qualquer passiva da máscara da espécie (nível 30), delta de vitórias contra a passiva própria: id 11 **−9,4** (pior que a própria), id 20 +5,6, id 21 +2,4, id 22 +1,2, id 23 +4,4, id 29 +2,1; os ids 9 e 10 não aparecem fora de sua própria espécie (sem amostra, nenhuma outra espécie os tem na máscara). Máximo **+5,6 pontos**, na mesma ordem que escolher a passiva na ficha com o disco, e a herança é 50 % e só dentro da máscara: **não desequilibra** (menor confiança de D11: resolvida). Sem mudanças em passivas.

Lutas/motor/equilíbrio **não foram tocados**: só o parâmetro opcional `extra` (0 por padrão) em `battle_moveset.h`. Ginásios 39-50 %, Copa 12-40 %, Rotas 56-82 % e economia 44-99/dia ficam iguais por construção (com `extra = 0` o código é o mesmo caminho; os testes de `battle_moveset` passam sem mudança).

## Save e migração (por tamanho)

| Dado | Antes (7.15) | Agora (8.15) | Leitura de saves antigos |
|---|---|---|---|
| NVS `"brd"` `BreedState` | 108 B (`BREED_STATE_VER 1`) | **124 B** (ver 2): `BreedParent` 10→16 (+`pas`, `mv[4]`, `flags`), `BredEgg` 10→12 (+`pas`, `mv`; `mask` bit 6 = brilho) | 108 B convertido por `breedStateLoad`/`breedStateFromV1`: pais sem golpe/passiva/brilho, mesma espécie/natureza/genes, estoque e limite iguais. Criação em andamento continua válida. |
| NVS `"ebr"` `BredEgg` | 10 B | **12 B** | 10 B lido por `breedEggLoad`: ovo antigo sem golpe nem passiva, igual ao de antes |
| NVS `"mvx"` (novo) | — | 1 B `eggMove` | sem a chave = 0 (nenhum) |
| Ficha da granja `PetRec` | v9, 84 B | **v10, 88 B** (`eggMove` + 3 B reservados) | `petRecVersionOfSize` reconhece os 84 B (v9) e todas as anteriores; carregam com `eggMove = 0` |

- `static_assert`s atualizados: `BreedParent` 16, `BredEgg` 12, `BreedState` 124, as estruturas v1 (10/10/108) e `PetRec` 88 = v9 + 4.
- `backup.cpp` copia o espaço NVS inteiro (buffer de 1024 B, o maior blob continua sendo a pokédex); só ganhou `mvx` na lista de `u8` da ficha (`backupPetRec`). O blob `brd` (124 B) cabe com folga.
- Conteúdo impossível (golpe fora de `BMOVES`, passiva inexistente, bits de máscara soltos) = descartado como antes (`breedStateOk`/`breedEggOk`), sem perder o resto do save.

## Telas (EN/PT, ASCII sem acento, cabem em 240 px)
- **Escolher** (`renderBreed`): linha "Rare pair: shiny +1/24" / "Par raro: brilho +1/24" quando a dupla é rara.
- **Em andamento**: o ovo que vai chegar (mesmo `breedMakeEgg`): "Move: X", "Passive: Y" e a linha de par raro em laranja.
- **Ovo criado** (fila na escolha de ovo, `drawVacant` em `shop.ino`): o golpe e a passiva do próximo ovo em letra pequena.
- **Ficha**: o golpe herdado aparece montado entre os golpes (e a passiva na linha da passiva); o brilho é o normal da ficha.
- Strings: `S_BREED_RARE_FMT`, `S_BREED_MOVE_FMT`, `S_BREED_PAS_FMT` (formatos conferidos em `test_i18n`). Capturas: `img/heranca-8-15/` (`sim/scripts/heranca-8-15.txt` e `-pt.txt`; usa `FARMSET` para dar passiva/golpe/brilho aos pais da demo, e a semente está escolhida para sair um Pichu com golpe e passiva).

## Testes
`test/test_breed.cpp` (herança de golpe, de passiva, brilho 1/24 e 1/12, determinismo por semente, migração de 108 B/10 B, round-trip NVS, ficha v9/v10, limites de validação, i18n), `test_pet.cpp`, `test_skills.cpp`, `test_i18n.cpp`. Simulação: `test/sim_heranca.sh`.

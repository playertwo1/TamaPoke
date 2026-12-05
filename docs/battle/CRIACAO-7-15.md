# Criação na fazenda (fatia 7.15)

> **8.15:** a criação ganhou herança de golpe, de passiva e de shiny; as estruturas abaixo mudaram de tamanho (`BreedParent` 16, `BredEgg` 12, `BreedState` 124 B, `PetRec` v10). Ver `HERANCA-8-15.md`. Este documento descreve o formato da 7.15.

O jogador escolhe **2 Pokémon da fazenda**, espera **12 h de relógio do jogo** e recebe **1 ovo criado**: a espécie é a forma base da linha de um dos pais, a **natureza real** é de um dos pais e **3 dos 6 genes** são copiados dos pais; os outros 3 genes saem sorteados como num ovo comum. Testado só no PC e no simulador; **sem teste na placa (7.0)**.

## Regras

- **Tela** (`farm_ui_breed.ino`): na fazenda, botão rosa **CRIAR / BREED** à direita do álbum (verde enquanto há criação ativa). A tela mostra a grade da fazenda; tocar marca/desmarca (círculos 1 e 2), com 2 escolhidos o botão **INICIAR / START** fica verde. Sem SD ou com menos de 2 na fazenda, avisa. Com criação ativa a tela mostra os 2 pais, "Ovo em 11h 59m" (atualiza a cada 10 s) e uma barra; deslizar para a direita ou tocar o cabeçalho volta à fazenda.
- **Pais**: quaisquer duas espécies diferentes da fazenda (sem sexo nem grupo de ovo: o jogo não tem isso). Na grade da fazenda os 2 pais ficam com um ponto rosa enquanto dura a criação. Eles **continuam na fazenda** e podem ser trocados/sacados: a criação usa uma cópia dos genes e da natureza tirada ao iniciar.
- **Uma criação ativa por vez** (`BREED_BUSY`). A tela de escolher só aparece sem criação ativa.
- **Espera**: 12 h (`BREED_WAIT_SEC`) contadas por `pet.lastSeenEpoch`, o relógio que o jogo já usa (RTC + `syncClock`; `ADVANCE 12h` do simulador adianta). Pronta, `Pet::breedUpdate()` (chamada em `tick()` e em `syncClock()`) leva o ovo para o estoque; apagada a placa, o ovo chega ao ligar. Sem relógio (epoch 0) não se inicia (`BREED_NO_CLOCK`). Aviso "A bred egg arrived!" / "Chegou um ovo criado!" (`toast` + som) em qualquer tela.
- **Limite**: 1 criação por dia do jogo por **par** (`lastSeenEpoch / 86400`; a ordem dos pais não conta). Memória de 8 pares recentes; tentar de novo no mesmo dia dá "That pair bred today" (`BREED_LIMIT`). Outro par, ou o mesmo no dia seguinte, pode.
- **Estoque**: até 3 ovos criados esperando; com 3 não se inicia outra (`BREED_FULL`, "Open the bred eggs first").
- **O ovo** (`breedMakeEgg`, puro e determinístico, semente = dois dex em ordem + hora de início): sorteia, nesta ordem fixa, o pai da espécie, o pai da natureza, 3 posições de gene entre as 6 (Fisher-Yates) e o pai de cada uma. Espécie = **forma base** da cadeia desse pai (`breedBaseOf`: sobe por `evolvesTo` e `DEX_BRANCHES`; serve para linhas de 1, 2 e 3 etapas, com ramos e com bebê, e uma forma anterior sem sprite (`R_NONE`) não vale como base). Genes na ordem Atq, Def, Vel, PS, AtqEsp, DefEsp; um gene 0 de ficha antiga (v<8) vira "o do par de antes" (Def, Atq, Def), como o motor.
- **Abrir o ovo**: no hueco sem companheiro, a tela de escolher ovo ganha a fila **OVO CRIADO / BRED EGG xN** (como o ovo de região). `Pet::hatchBredEgg()` faz um ovo comum (shiny e amuleto como sempre) e põe a espécie criada e o herdado. Ao eclodir (3 toques ou sozinho), `Pet::hatch()` sorteia tudo como antes (**mesma sequência de `random()`**: ovos comuns idênticos) e **depois** aplica natureza e os 3 genes por cima. O ovo criado não troca de espécie em `farmLoaded` mesmo que a base esteja na fazenda.

## Estrutura de dados e chaves de save

`breed.h` (puro, sem Arduino), membros do `Pet`:

| Estrutura | Bytes | Conteúdo |
|---|---|---|
| `BreedParent` | 10 | dex, natureza real, 6 genes (já resolvidos 90..110) |
| `BredEgg` | 10 | dex da base, natureza, máscara de 6 bits (3 ligados = herdados), 6 genes (0 onde não herdou) |
| `BreedPair` | 6 | par (dex menor e maior) e dia (`& 0xFFFF`) |
| `BreedState` | **108** | versão, ativa, nº de ovos, posição do anel, hora de início, pais a/b, 3 ovos do estoque, 8 pares do limite |

- NVS (espaço `tamapoke`, o que `backup.cpp` copia inteiro: **sem mudança em `backup.cpp`**, o buffer de 1024 B comporta): `"brd"` = `BreedState` (108 B) e `"ebr"` = `BredEgg` (10 B) com o herdado do ovo de agora (dex 0 = ovo comum).
- **Sem chave, de tamanho errado ou com conteúdo impossível** (versão, dex, natureza, genes fora de faixa, máscara sem 3 bits) = nenhuma criação ativa e estoque vazio, nada mais se perde (`breedStateOk`, `breedEggOk`). `"ebr"` só vale com ovo ainda fechado e `dex == eggTarget`.
- **Não se mexeu em `PetRec` nem `FarmRec`** (ver 84 B, versão 9): sem migração de arquivo da granja.
- Strings novas (16, EN e PT ASCII sem acento) no fim de `i18n.h`/`.cpp`: `S_BREED_*` e `S_ITEM_EGG_BRED`.

## Decisões

1. Pais copiados ao iniciar (não dependem da fazenda depois); espécie/natureza/genes sorteados na chegada com a hora de início como semente, assim um corte de luz não muda o ovo.
2. Os 3 genes sorteados não ficam gravados no ovo: saem no `hatch()` como num ovo comum (o enunciado pedia isso).
3. Limite por par e não por Pokémon: um mesmo bicho pode criar com outro par no mesmo dia.
4. Estoque de 3 em vez de entregar o ovo direto na mochila: `bag[]` é indexado por item e o ovo criado leva dados próprios; a fila do hueco imita o ovo de região.
5. A semente usa `lastSeenEpoch`; se o relógio voltar, a contagem mostra no máximo 12 h.

## Provas

- `test/test_breed.cpp` (22 testes): forma base de linhas de 1, 2 e 3 etapas e para as 1025 espécies; natureza sempre de um dos pais (as duas saem); espécie = base de um dos pais; exatamente 3 genes herdados (cada um do pai A ou B, as 6 posições aparecem) e 3 por sortear; mesma semente = mesmo ovo e ordem dos pais irrelevante; genes de ficha antiga; antes de 12 h nada, depois 1 ovo e um só aviso; ligar a placa depois recebe o ovo; criação única; limite 1/dia por par (ordem trocada, outro par, dia seguinte); sem relógio, mesma espécie, estoque cheio; pais marcados; persistência (ativa, estoque, limite); chaves no espaço do backup (108 e 10 B); save sem a chave e chave rota; eclosão aplica natureza e genes (e sobrevive a reinício com o ovo fechado); ovo comum não herda; ovo criado não muda de espécie em `farmLoaded`; strings EN/PT. `test_i18n.cpp` ganhou as 3 assinaturas de formato novas.
- `bash test/win_tests.sh`: **762 testes, 762 passaram** (740 + 22).
- Simulador (`sim/scripts/criacao-7-15.txt` e `-pt.txt`, imagens em `docs/battle/img/criacao-7-15/`): escolher os 2, em andamento, faltam 7 h, aviso do ovo, limite do dia, fila no hueco, ficha do bicho eclodido com a natureza herdada (`BREEDINFO` imprime pais, ovo e genes). Comandos de teste novos: `BREED` (abre a tela), `BREEDINFO`; no simulador `ADVANCETO HH:MM` (a criação e seu limite dependem do dia).
- Firmware `arduino-cli`: NOT_RUN (não instalado). O sketch inteiro (`.ino` unidos, `farm_ui_breed.ino` incluído) compila e roda no simulador.

# Roteiro de teste na placa 1 (frente A, fatia 8.2)

Escrito em 2026-12-04. Cobre tudo o que a Fase 7 (7.1 a 7.15) acrescentou e **nunca rodou na placa**. Firmware medido na 8.1: 2.061.343 B de flash (65%), 89.516 B de RAM (27%).

Como usar: grave, jogue cada bloco na ordem, e me conte por bloco **"bateu"** ou **"não bateu: o que vi"**. Não precisa de cabo depois de gravado; os atalhos pela serial (`console`) são só para pular espera e ficam marcados com **[serial]**. Se um bloco travar, anote qual e siga para o próximo.

## 0. Gravar (cabo USB-C no PC)

1. Faça uma cópia do save antes: no jogo, ou pela serial `BACKUP` (copia para o cartão SD). **Não marque "apagar" ao gravar**, para manter o bicho, pontos e Wi-Fi.
2. No PC (PowerShell), na pasta do projeto:

```powershell
$fqbn = "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
& "C:\Program Files\Arduino CLI\arduino-cli.exe" compile --fqbn $fqbn --output-dir build .
& "C:\Program Files\Arduino CLI\arduino-cli.exe" upload --fqbn $fqbn -p COMx --input-dir build .
```

`COMx`: a porta que aparece em `arduino-cli board list`. Sem porta? Outro cabo, ou segure BOOT ao plugar.

3. Esperado: a placa reinicia, mostra o bicho de antes, **sem tela preta, sem reinício em loop, sem perder pontos**. (Se falhar: anote a mensagem da serial a 115200, `HEALTH` mostra heap e bateria.)

## 1. Boot, save e relógio

| Ação | Esperado |
|---|---|
| Ligar e esperar 1 min parado | O bicho anda/dorme, hora certa, nenhum reinício |
| Ver pontos e nível | Iguais aos de antes de gravar |
| Deslizar para baixo (ajustes) → trocar idioma EN ↔ PT | Textos mudam sem cortar nem sobrepor |

## 2. XP e arte de nível (7.0)

| Ação | Esperado |
|---|---|
| Subir um nível (alimentar/treinar até subir, ou **[serial]** `LVLNEAR n`) | Banner com estrela, barra de XP animada, confete e brilho; setas de atributo ao lado |
| Nível múltiplo de 10 | Banner "redondo" diferente |
| Evolução (pedra ou nível) | Anel e clarão de evolução, banner de evolução |

## 3. Naturezas, pedras e lojas 2 e 3

| Ação | Esperado |
|---|---|
| Ficha do bicho (tocar nele) | Mostra a natureza e os 4 golpes |
| Loja → páginas 2 e 3 (**[serial]** `SHOPPG 7`, `SHOPPG 8`) | Itens listados com ícone, nome e preço legíveis, EN e PT; comprar pede confirmação e gasta os pontos |
| Mochila → colocar um item no bicho | A ficha passa a mostrar o item; tirar devolve à mochila |

## 4. Golpes e ficha (7.1 a 7.6)

| Ação | Esperado |
|---|---|
| Ficha → golpes | 4 golpes escolhidos; trocar um golpe por outro já aprendido funciona e fica após reiniciar |
| Bicho de nível alto recém-evoluído | Golpes novos aparecem na lista |
| Luta (replay) | Mostra "super efetivo / pouco efetivo / imune" e "crítico"; **a luta agora está 0,7× mais lenta que antes** (cerca de 17 s no total): diga se ficou bom, lenta ou ainda rápida |
| Botão de acelerar do replay | Triplica e volta |

## 5. Ginásio, posição e itens (7.7 a 7.12)

| Ação | Esperado |
|---|---|
| Ginásios → escolher um (ex.: Kanto 1) → tela do time | 3 Pokémon; o 3º marcado **Atrás** (EN "Back"); dica de vantagem de tipo contra o líder |
| Lutar | O de trás recebe menos golpes físicos; ao fim, resultado e recompensas |
| Item "Faixa Focal" em um bicho | Na luta, sobrevive uma vez com 1 de HP (o aviso só virá na 8.9) |
| Baga de resistência no kit de luta | Um golpe super efetivo causa metade (sem aviso na tela ainda) |
| Líder com time "mais forte" (um dos do meio/fim da região) | Dá para perder; anote em que região e nível |

## 6. Elite e Copa (7.13)

| Ação | Esperado |
|---|---|
| Região com 8 medalhas → Copa | 5 lutas seguidas (4 da Elite + campeão); o time volta inteiro entre elas |
| Elite/campeão | Times com identidade (golpe de assinatura do tipo); anote se algum parecer absurdo (a lista completa vai para você vetar na 8.5) |

## 7. Prêmio de líder (7.14)

| Ação | Esperado |
|---|---|
| Vencer um ginásio **pela primeira vez** | Aviso com o **item de prêmio** (Placa, Colete, Sobras, Faixa Focal ou Faixa de Poder) e entra na mochila |
| Vencer o mesmo ginásio de novo | **Sem** segundo prêmio |
| Medalhas → ver prêmio | Nome do item na ficha de medalhas |
| Reiniciar a placa | Prêmios continuam marcados (não repetem) |

## 8. Criação na fazenda (7.15)

| Ação | Esperado |
|---|---|
| Fazenda (com 2 espécies diferentes) → botão rosa **CRIAR / BREED** | Grade da fazenda; tocar em 2 marca com os círculos 1 e 2 |
| Confirmar | Contagem de **12 h**; botão fica verde; os pais ganham um ponto rosa |
| Esperar (ou **[serial]** `BREEDINFO`; `BREED` ajuda a testar) | Ao fim, ovo "OVO CRIADO" no estoque (máx. 3) |
| Escolher o mesmo par de novo no mesmo dia | Aviso "That pair bred today" |
| Abrir o ovo criado | Nasce a forma base de um dos pais, com a natureza herdada |
| Reiniciar com criação ativa | A contagem continua, sem perder |

## 9. Estabilidade (o mais importante para o jogo idle)

- Deixe **2 a 4 horas ligado** sem tocar (ou à noite): ao voltar, o bicho está vivo, a hora está certa, os pontos só subiram.
- Anote qualquer **reinício**, **tela travada** ou **toque que não responde**; se tiver o cabo, rode `HEALTH` (heap mínimo e bateria) e cole.
- Bateria: anote % ao ligar e depois de 4 h.

## O que me contar (modelo)

```
Bloco 0: bateu / não bateu: ...
Bloco 1: ...
...
Velocidade da luta: ok / lenta / rápida
Reinícios ou travadas: nenhum / <quando>
```

Cada "não bateu" vira correção na fatia 8.3, com teste no PC e nova gravação até o roteiro passar.

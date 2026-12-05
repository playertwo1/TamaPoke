# 8.18 Numeros legiveis

Queixa: "status e numeros muito pequenos". Causa principal achada na leitura: na ficha de status (pagina 1 do cartao), os 6 atributos
(`statusCell`) nao fixavam o tamanho do texto e herdavam o `setSize(1)` da linha da natureza, saindo a 6x7 px. Fora isso, quase tudo
ja era tamanho 2 (so ~18 `setSize(1)` no projeto); os que restavam em numeros foram subidos.

## Regra de tamanho minimo
- Numeros e valores que o jogador le (atributos, HP, nivel, poder dos golpes, mudancas de atributo, datas, quantidades): **tamanho 2** (12x14 px por letra), sempre que couber; quando um texto longo nao cabe a 2 cai para 1 (como ja era o padrao: nomes de golpe, natureza).
- Tamanho 1 so em rotulos secundarios (palavras, nao numeros).

## O que mudou
| Tela | Arquivo | Antes | Depois |
|---|---|---|---|
| Ficha pag. 1 (e status da granja): atributos HP/Atk/Def/SpA/SpD/Spe | status_ui.ino `statusCell` | 1 (herdado) | 2 |
| Natureza ("Naughty +Atk -SpD") | status_ui.ino | 1 | 2 (1 se nao couber) |
| Casilla de golpe: tipo e poder ("Fire 40"), tag NEW/NOVO | status_ui.ino `statusMoveCell` | 1 | 2 (tag so se couber) |
| Replay da luta: HP real "54/54" na barra | gyms_battle.ino | 1 (barra 10 px) | 2 (barra 16 px; marcadores de status deslocados 6 px) |
| Resultado da luta: nivel "24>25" sob cada miniatura | gyms_battle.ino | 1 | 2 (barra de XP 6 px abaixo) |
| Resultado: mudancas de atributos da subida "+2 +1 ..." | gyms_battle.ino | 1 | 2 (nome continua a 1; linhas de 16 px) |
| Album da granja: datas | farm_ui.ino | 1 | 2 se couber |
| Cozinha (lazer): "2x Fruta (5)  1x Peixe (4)" | lazer_ui.ino | 1 | 2 se couber |

Sem mudanca de logica, save, motor ou equilibrio. Nenhuma string i18n foi alterada (nada precisou de abreviacao).

## O que continuou pequeno e por que
- Linha do objeto segurado na ficha ("Leva X: +20% ...", status_ui.ino): nome + efeito nao cabem a 2 e nao ha altura livre entre atributos e genes. Rotulo secundario.
- Rotulos do replay: "T1/T3" (turno), "Back"/"Atras", pastilhas "Super effective", "Miss", nome da passiva: palavras, nao numeros; a 2 nao cabem na casilla de 120 px.
- "Tap: faster / Hold: skip", nomes dos premios nas listas de ginasio/liga, papel "Elite/Champ" (palavras).
- Capturas de 480x480 revisadas: nada cortado nem sobreposto (natureza e tipo ficam juntos mas sem tocar).

## Pendencias
- As paginas de medalhas/progresso da ficha, a barra superior e a estatistica sao desenhadas em `screens.ino`, que nao foi tocado (tem mudancas alheias): ja usam tamanho 2+ nas capturas, nada a corrigir ali.
- Nao foram capturadas as telas do album e da cozinha (mudanca mecanica, condicionada a caber); conferir na placa.
- Dex/loja: sem `setSize(1)` em numeros (preco/quantidade ja a 2).

## Provas
Capturas em `docs/battle/img/numeros-8-18/` (`antes-*` e `depois-*`, EN e PT). Script: `sim/scripts/numeros-8-18.txt` e `-pt.txt`
(`sim\build\tamapoke_sim.exe --headless --script ARQ --shots DIR`). Antes do levelup: `xp_levelup.txt` (PT).

# Fatia 8.17: a Bolsa

Pedido do dono depois de jogar na placa: "tenho itens mas não consigo usar: não tem tela para escolher o item, como uma bag; e quando clico em um Pokémon não tem opção; estou com 2 ovos raros e não consigo usar".
Antes a Bolsa era uma página escondida da loja (deslizar à esquerda) e ovo só abria sem companheiro. Agora é uma tela própria.

## Fluxos

**Botão BOLSA (principal).** Quinto botão da fila de baixo (os 4 de antes passaram de 120 para 96 px de passo; ícone de mochila). Abre a Bolsa mesmo com o Pokémon dormindo.

**Bolsa livre.** Abas (3 x 2): Evolução, Treino, Bagas, Segurados, Ovos, Outros. Só aparece item com quantidade > 0; aba vazia fica cinza. 4 itens por página (setas ou deslizar para cima/baixo), deslizar para os lados troca de aba, tocar o título sai. Nome em fonte 2, quantidade em fonte 3.
Tocar num item:
- **Item de um só alvo (companheiro):** tela de escolher o alvo mostra só o companheiro e a frase "Só o parceiro pode usar" (EN: "Only your partner can use this"). Poções, doces, remédio, peixe, pérola, poção de evolução, pedras, Pedra Mega, Doce Brilhante, bagas de luta e Ataque X.
- **Item que a fazenda aceita:** lista com o companheiro (marcado) e depois a fazenda, favoritos primeiro, 5 por página. Frutas (a dourada também), vitaminas, itens segurados, menta.
- **Amuleto, trozos de mega, disco:** só mostram o aviso de sempre (amuleto e trozos se usam sozinhos; o disco se usa na tela de Status).
- **Ovo:** ver abaixo.
Depois de usar, a tela de alvo continua (dá para repetir); quando a quantidade zera volta à lista. Pedra que evolui e Pedra Mega que funciona levam à principal para ver o resultado.

**A partir do Pokémon.** Botão **ITEM** na ficha do companheiro (página 1, Status) e na ficha de um Pokémon da fazenda (ao lado de CUIDAR). A Bolsa abre com o título "Item para NOME", só com os itens que esse alvo aceita (companheiro: tudo menos ovos e avisos; fazenda: a lista acima), e tocar o item aplica direto. Fechar a Bolsa volta à ficha.

**Ovos a qualquer hora.** Aba Ovos (comum, raro, lendário, água, fóssil, shiny, de região e criado; só os que você tem).
- Sem companheiro: abre direto.
- Com companheiro: "NOME pra fazenda e abrir o ovo?" SIM/NÃO. SIM guarda o companheiro (com o objeto que levava) na fazenda, como RECOLHER, e o ovo vira o novo companheiro. NÃO ou deslizar não gasta nada.
- Recusas (aviso, nada se gasta): ovo ainda não chocado como companheiro ("Choque o ovo primeiro"), despedida em curso, companheiro em expedição, sem SD, já existe um da mesma espécie na fazenda, fazenda cheia (`PET_DEX_MAX` espécies, uma por espécie). Se gravar na SD falhar, tudo fica como estava.

**Loja.** As páginas de mochila (1, 6 e 8) saíram: deslizar na loja pula direto (loja, colheita, complementos, livro, loja 2, loja 3) e `SHOPPG 1/6/8` abre a Bolsa. A página "colheita" continua mostrando o que veio do ócio; tocar num item dela chama a mesma Bolsa (escolher alvo).

## Onde está a lógica

- `bag.h`: aba de cada item, a quem se pode dar (`BAGT_*`), lista filtrada (`bagList`). Funções puras.
- `pet.cpp` / `pet.h`: `recUseItem` (item sobre a ficha da fazenda: devolve quanto gastar e o que volta à mochila; não toca mochila nem SD), `bagFarmAccepts`, `Pet::eggOpenCheck` / `Pet::openEggAnywhere` (recebem uma `FarmPort`, a fazenda real em `bag.ino` e uma de mentira nos testes), `Pet::eggQty`.
- `bag.ino`: tela, toques, `useItem` (o switch que estava em `shop.ino`, sem duplicar), aplicar na fazenda.
- `status_ui.ino`: botões ITEM. `farm_ui.ino`: `farmReloadRec` (a ficha aberta relê a SD depois de usar item).

## Decisões

- Save **não muda**: nenhum campo novo; `PetRec` e a NVS iguais. A fazenda recebe a ficha do jeito que `RECOLHER` já gravava.
- O que a fazenda aceita é só o que a ficha dela já sabe guardar (`trAtk/trHp/..`, `heldItem`, `nature/natReal`). Não existe golpe nem poção nem pedra em ficha da fazenda (a fazenda não evolui), então não se inventou.
- O objeto segurado vai junto com o companheiro para a fazenda (como no RECOLHER); não volta à mochila.
- Sem mudança de luta, motor ou equilíbrio.

## Fora desta fatia

- Ovos a partir da tela sem companheiro (a lista antiga com os botões de ovo continua como estava).
- Aviso de item que muda na ficha aberta do companheiro depois de usar: a ficha relê o `pet` ao fechar a Bolsa (a da fazenda relê pela SD).
- Números maiores nas telas de status: é a 8.18.
- A Bolsa não abre com o companheiro ainda como ovo (sem botões na principal); pelo ponto de pontos abre a loja.

## Testes e capturas

`test/test_bag.cpp` (15 testes): abas, alvo por item, lista só com quantidade > 0, filtro por alvo, fruta/vitamina/segurado/menta na ficha da fazenda, ovo com companheiro (vai para a fazenda com o objeto, o ovo vira o novo), sem companheiro abre direto, confirmar não gasta, fazenda cheia / sem SD / SD falha / já existe, despedida e ovo-companheiro, ovos de região.
Capturas EN e PT em `docs/battle/img/bolsa-8-17/` (scripts `sim/scripts/bolsa-8-17.txt` e `-pt.txt`): 01 principal com o botão, 02-04 abas, 05 alvo só parceiro, 06 alvo parceiro e fazenda, 07 ficha com ITEM, 08-09 Bolsa do parceiro e uso, 10-12 fazenda com ITEM, 13-15 ovo com confirmação.

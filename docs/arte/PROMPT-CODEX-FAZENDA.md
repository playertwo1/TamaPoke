# Prompt para o Codex: arte da fazenda e da Bolsa

Copie o bloco abaixo e cole no Codex. Complementa o [prompt da Fase 8](PROMPT-CODEX-FASE8.md) (que ainda vale para itens, terrenos, recarga, campeões e criação); os fundos de batalha e a arte do XP já existem e não devem ser refeitos.

````
Você vai desenhar pixel art para o TamaPoke, um tamagotchi de Pokémon num ESP32-S3 com tela redonda 480×480 (o jogo desenha em 240×240 e amplia 2×). Faça tudo num branch novo `arte-fazenda` a partir de `mods`, em `docs/arte/fazenda/`, sem mexer em código (.ino/.h/.cpp).

## Regras de formato (iguais a docs/arte/fundos e docs/arte/xp)
- PNG indexado (paleta), SEM suavização/anti-aliasing. Fundos: opacos, 240×240, no máximo 16 cores na PLTE. Sprites e ícones: fundo transparente, até 15 cores visíveis mais o índice transparente.
- Contorno escuro de 1 px (azul-marinho #29465C) nos sprites, realces chapados, legíveis em fundo claro e escuro. Estilo e paleta alinhados com docs/arte/fundos/folha.png e docs/arte/xp/folha.png: olhe os dois antes de começar.
- Cada pasta com um LEIAME.md no formato de docs/arte/xp/LEIAME.md (arquivo, tamanho, uso, paleta RGB565/RGB888) e uma `folha.png` com miniaturas ampliadas 3× por nearest-neighbor.
- Nomes em minúsculas, sem acento, com `_`. Gere por script reprodutível (Python + Pillow) em `tools/arte_fazenda.py` e valide por script: modo "P", paleta ≤ 16, dimensões, sem pixels semitransparentes.

## 1. Cenário da fazenda, pasta docs/arte/fazenda/fundos/
A fazenda é a tela onde os Pokémon guardados ficam andando. Vista de cima em ângulo leve (como um jogo de GBA), um campo aberto e acolhedor, com uma grande área de grama central livre para os Pokémon andarem (a tela desenha os bichos de 40×40 por cima: não coloque detalhes de alto contraste no meio; concentre cerca, árvores, flores e pedras nas bordas e perto do horizonte, que fica em y≈60 de 240).
- `fazenda_dia.png`, `fazenda_tarde.png` (luz alaranjada), `fazenda_noite.png` (azul escuro, com lua ou estrelas, bordas visíveis mesmo assim), 240×240 opacos. Mesma composição nos três, só muda a paleta e a luz.
- Elementos: cerca de madeira, um celeiro pequeno ao fundo, uma árvore grande à esquerda e arbustos, um poço ou lago pequeno, flores e tufos de grama espalhados, um caminho de terra que entra por baixo. Sem texto, sem sprites de Pokémon.

## 2. Adereços opcionais, pasta docs/arte/fazenda/props/
Sprites transparentes que o jogo pode animar sobre o cenário: `prop_arvore` 48×48 (2 quadros: `_f0`, `_f1` balançando), `prop_flor` 16×16 (3 cores de flor: `prop_flor_a/b/c`), `prop_bola` 16×16 (um brinquedo no chão), `prop_comedouro` 32×24, `prop_sombra` 32×12 (sombra elíptica semitransparente-simulada por xadrez de pixels, SEM alpha parcial).

## 3. Bolsa, pasta docs/arte/bolsa/
- `botao_bolsa` 24×24 (mochila pequena, para o botão da tela principal) e `botao_bolsa_pressionado` 24×24.
- Ícones de aba 16×16, um por tipo: `aba_evolucao` (pedra/poção de evolução), `aba_treino` (vitamina/halter), `aba_bagas` (baga), `aba_segurados` (faixa/placa), `aba_ovos` (ovo), `aba_outros` (estrela). Cada um com versão `_ativa` (mais clara, moldura de destaque) e `_apagada` (cinza): 12 arquivos.
- `bolsa_vazia` 48×48 (mochila aberta e vazia, para o estado "sem itens").
- `alvo_selecao` 48×48 (moldura de seleção de Pokémon alvo, 4 cantos em âmbar #E8A23C com contorno escuro) e `alvo_setas` 16×16 (par de setas esquerda/direita, `_esq`, `_dir`).

## Entrega
1. Commits por pasta no branch `arte-fazenda` (nada em `mods`).
2. Um relatório curto: arquivos entregues, paletas, e o que ficou abaixo da qualidade desejada.
````

## Uso previsto no jogo
Fatias 8.19 (fazenda: cenário e Pokémon andando) e 8.17 (Bolsa na tela principal), do plano `docs/battle/PLANO-FASE8-AJUSTES.md`.

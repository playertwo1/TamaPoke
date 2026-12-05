# Prompt para o Codex: artes que ainda faltam (Fase 8)

Já entregues e ligadas ao jogo (não refazer): `docs/arte/fundos` (8 fundos de batalha), `docs/arte/xp`, `docs/arte/fazenda` (cenários dia/tarde/noite e adereços) e `docs/arte/bolsa` (botão, abas, mochila, setas, moldura). **Nada de `docs/arte/fase8` chegou ainda.** Copie o bloco abaixo e cole no Codex.

## Ordem de prioridade (peça nesta ordem se quiser entregar por partes)
1. **Evolução** (grupos 7 e 6): é o que o dono mais vai ver, e a cena nova já está no jogo com peças provisórias.
2. **Itens segurados e bagas** (grupo 1): hoje usam ícones desenhados por código.
3. **Combate** (grupos 3 e 4): recarga, item ativado, golpe novo, fase 2 dos campeões.
4. **Terrenos** (grupo 2) e **criação com herança** (grupo 5).

````
Você vai desenhar pixel art para o TamaPoke, um tamagotchi de Pokémon num ESP32-S3 com tela redonda 480×480. O jogo desenha em 240×240 lógicos e amplia 2× (cada pixel do PNG vira 2×2 na tela), exceto os cenários inteiros, que já são 480×480 reais. Trabalhe num branch novo `arte-fase8` a partir de `mods`, em `docs/arte/fase8/`, sem mexer em código (.ino/.h/.cpp). Rode `git status` antes de mexer e preserve qualquer trabalho em andamento.

## Regras de formato (iguais às artes que já existem em docs/arte/xp, docs/arte/fazenda e docs/arte/bolsa; olhe docs/arte/xp/folha.png e docs/arte/bolsa/folha.png antes)
- PNG indexado (paleta), fundo transparente, alfa binário (nenhum pixel semitransparente), SEM suavização/anti-aliasing, sem sombras difusas.
- Até 15 cores visíveis por arquivo, além do índice transparente. Reuse a paleta já usada: contorno azul-marinho #29465C, laranja #D76D32, âmbar #E8A23C, amarelo #FFF078, branco #FFFFFF, verde #58B868 / #347D4C, azul #4C98B8, ciano #9CE8F0, rosa #ED8AA8, roxo #8F63C4, vermelho #E8503A, creme #F2EFE1 / #D8D2BD.
- Contorno escuro de 1 px e realces chapados, para ler em fundo claro e escuro.
- Cada pasta tem um `LEIAME.md` no formato de docs/arte/bolsa/LEIAME.md (tabela: arquivo, tamanho, uso, paleta RGB565/RGB888) e uma `folha.png` (miniaturas ampliadas 3× por nearest-neighbor).
- Nomes em minúsculas, sem acento, com `_`. Quadros de animação: `_f0`, `_f1`...
- Gere tudo com um script reprodutível (Python + Pillow) em `tools/arte_fase8.py`, com modo `--validar` (modo "P", ≤16 entradas na paleta, dimensões da lista, nenhum pixel semitransparente).

## 7. Evolução manual (a cena estilo FireRed), pasta docs/arte/fase8/evolucao/
O jogo agora mostra um ícone ao lado do Pokémon quando ele pode evoluir; o dono toca nele e abre uma cena a tela cheia (fundo escuro, silhuetas alternando cada vez mais rápido, clarão, parabéns). Hoje o ícone é uma seta verde do XP dentro de um círculo vermelho, e o resto é desenhado por código. Desenhe:
- `evo_icone` 24×24 × 4 quadros (`_f0`..`_f3`, 150 ms): insignia "pode evoluir": uma pedra/orbe com seta para cima e brilho que pulsa, legível a 24 px sobre grama, céu e fundo escuro. Também `evo_icone_pequeno` 16×16 × 4 quadros (mesma ideia, para os Pokémon da fazenda).
- `evo_raios` 96×96 × 6 quadros (`_f0`..`_f5`, 100 ms): raios de luz girando, centro vazio (para ficar atrás da silhueta na fase de parpadeio), branco/amarelo/ciano.
- `evo_clarao_grande` 120×120 × 6 quadros (100 ms): clarão que cresce do centro e estoura (substitui o clarão atual de docs/arte/xp se ficar melhor; não apague o antigo).
- `evo_parabens_faixa` 200×32: faixa festiva com centro vazio para o texto "Congratulations!" (sem texto), estilo docs/arte/xp/banner_evolucao.png.
- `evo_confete` 8×8 × 6 quadros (80 ms): confete/estrelinhas coloridas caindo (variantes de cor).
- `evo_final_cintilar` 64×64 × 4 quadros (120 ms): brilho final para a última forma da linha.
- `coroa_evolucao` 32×32 × 6 quadros (140 ms): coroa de luz que desce sobre o Pokémon no instante da evolução.

## 1. Itens segurados e bagas (ícones 16×16), pasta docs/arte/fase8/itens/
item_power_band, item_focus_sash, item_leftovers, item_placa_chama, item_placa_gota, item_placa_prisma, item_placa_terra (as 4 Placas: +20% de um tipo; use o tipo no motivo: fogo, água, planta/elétrico, terra), item_colete_fisico, item_colete_especial. Bagas: baga_fogo, baga_agua, baga_planta (cortam 1 golpe super eficaz do tipo). Cada ícone distinguível dos outros só pela silhueta + cor principal.

## 2. Terrenos (4 efeitos de campo), pasta docs/arte/fase8/terrenos/
Para `terreno_eletrico`, `terreno_relvado`, `terreno_nevoa`, `terreno_psiquico`: ícone 16×16 (selo no canto da luta) e faixa de chão 240×48 transparente com 4 quadros sutis (`_f0`..`_f3`, 160 ms) que se desenha sobre o fundo da luta na parte baixa (faíscas amarelas / tufos de grama / bruma branco-azulada / ondas roxas; centro calmo para não esconder os Pokémon).

## 3. Combate, pasta docs/arte/fase8/combate/
- `recarga_icone` 16×16 (ampulheta ou raio cansado) e `recarga_aura` 48×48 × 4 quadros (120 ms): fumaça/suor cinza-azulada sobre o Pokémon parado no turno de recarga.
- `golpe_novo` 24×24: selo "!" para o aviso de golpe novo aprendido (estrela de fundo + exclamação).
- `item_ativado` 16×16 × 3 quadros (100 ms): brilho curto quando um item segurado ou baga age.
- `cura_sobras` 16×16 × 3 quadros: corações/cruzes verdes subindo (Sobras curando).

## 4. Chefes: fase 2 dos 9 campeões, pasta docs/arte/fase8/campeoes/
- `fase2_aura` 96×96 × 6 quadros (120 ms): chamas vermelho-âmbar-branco ao redor do campeão quando o HP cai abaixo de 50% (centro vazio, anel de energia subindo).
- `fase2_banner` 240×32: faixa de aviso agressiva (vermelho #E8503A + âmbar), centro vazio para texto, sem texto.
- `coroa_campeao` 24×24: coroa dourada para o selo de campeão.

## 5. Criação na fazenda (herança), pasta docs/arte/fase8/criacao/
`ovo_herdado` 24×24 (ovo com brilho: herdou golpe/passiva), `ovo_shiny` 24×24 (ovo com estrelinhas douradas), `heranca_golpe` 12×12 (espiral ou raio) e `heranca_passiva` 12×12 (escudo com brilho).

## 6. (já está no grupo 7: coroa_evolucao e evo_final_cintilar)

## 7. Fase 9: itens de campo e coleção, pasta docs/arte/fase9/
- Seis ícones 48×48 (mesma gramática dos itens da Bolsa, contorno escuro, fundo transparente): `sombrinha` (guarda-chuva vermelho aberto), `cristal_terreno` (cristal azul-claro facetado), `capa_chuva` (capa azul), `capa_sol` (capa laranja), `capa_neve` (capa azul-gelo com flocos), `capa_tempestade` (capa amarela com raio). Hoje existem ícones provisórios desenhados por código (`shop.ino`).
- `colecao_fundo` 480×480: fundo da página "Tipos" da fazenda (campo calmo, topo livre para o título e 18 faixas de linhas por cima; baixo contraste para o texto continuar legível).
- `colecao_degrau` 16×16 × 4: selo dos degraus (1, 2, 3,5 e 5%) para pôr ao lado da barra de cada tipo.

## Entrega
1. Um commit por pasta no branch `arte-fase8`; não commite em `mods`.
2. Rode `python tools/arte_fase8.py --validar` e cole o resultado.
3. Diga quais arquivos ficaram abaixo da qualidade desejada e quais quadros precisam de revisão.
````

## Como ligar quando chegar
- Grupo 7 e 6: troca de `drawEvoIcon` (render.ino) e da cena `evo_scene.ino`; o gerador `tools/gen_farm_art.py` empacota os PNG novos em um `.h`.
- Grupos 1 a 5: fatia 8.10 (arte ligada) do `docs/battle/ROADMAP-FASE8.md`.

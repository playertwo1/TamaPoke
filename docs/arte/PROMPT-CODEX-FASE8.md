# Prompt para o Codex: artes da Fase 8 do TamaPoke

Copie o bloco abaixo e cole no Codex. Já existem `docs/arte/fundos` (8 fundos de batalha 240×240) e `docs/arte/xp` (barra, banners, estrelas, confete, anel e clarão de evolução, medalhas, setas, ícones de atributo); **não refazer**. O pedido abaixo cobre o que a Fase 8 acrescenta.

````
Você vai desenhar pixel art para o TamaPoke, um tamagotchi de Pokémon num ESP32-S3 com tela redonda 480×480 (o jogo desenha em 240×240 e amplia 2×). Faça tudo num branch novo `arte-fase8` a partir de `mods`, em `docs/arte/fase8/`, sem mexer em código (.ino/.h/.cpp).

## Regras de formato (iguais às artes que já existem em docs/arte/xp)
- PNG indexado (paleta), fundo transparente (exceto o item "Fundos"), SEM suavização/anti-aliasing, sem sombras difusas.
- Até 15 cores visíveis por arquivo, além do índice transparente. Reuse a paleta já usada: contorno azul-marinho #29465C, laranja #D76D32, âmbar #E8A23C, amarelo #FFF078, branco #FFFFFF, verde #58B868 / #347D4C, azul #4C98B8, ciano #9CE8F0, rosa #ED8AA8, roxo #8F63C4, vermelho #E8503A, creme #F2EFE1 / #D8D2BD.
- Contorno escuro de 1 px e realces chapados, para ler em fundo claro e escuro. Estilo igual ao de docs/arte/xp (olhe docs/arte/xp/folha.png antes de começar).
- Cada pasta deve ter um LEIAME.md no mesmo formato de docs/arte/xp/LEIAME.md: tabela com arquivo, tamanho, uso e paleta RGB565/RGB888 de cada PNG, e uma `folha.png` (miniaturas ampliadas 3× por nearest-neighbor).
- Nomes em minúsculas, sem acento, com `_`.

## 1. Itens segurados (ícones 16×16), pasta docs/arte/fase8/itens/
item_power_band, item_focus_sash, item_leftovers, item_placa_chama, item_placa_gota, item_placa_prisma, item_placa_terra (as 4 Placas: +20% de um tipo; use o tipo no motivo: fogo, água, planta/elétrico conforme preferir, terra), item_colete_fisico, item_colete_especial.
Bagas (16×16): baga_fogo, baga_agua, baga_planta (cortam 1 golpe super eficaz do tipo).
Cada ícone deve ser distinguível dos outros a 16×16 só pela silhueta + cor principal.

## 2. Terrenos (4 efeitos de campo), pasta docs/arte/fase8/terrenos/
Para cada um: `terreno_eletrico`, `terreno_relvado`, `terreno_nevoa`, `terreno_psiquico`:
- ícone 16×16 (selo que aparece no canto da luta enquanto o terreno dura);
- faixa de chão 240×48, transparente, com 4 quadros de animação sutil (`_f0`..`_f3`, 160 ms cada) que se desenha sobre o fundo da luta, na parte baixa. Só detalhes de chão (faíscas amarelas / tufos de grama / bruma branco-azulada / ondas roxas), centro calmo para não esconder os Pokémon.

## 3. Recarga do golpe forte, pasta docs/arte/fase8/combate/
- `recarga_icone` 16×16 (ampulheta ou raio cansado) e `recarga_aura` 48×48 × 4 quadros (`recarga_aura_f0`..`_f3`, 120 ms): fumaça/suor cinza-azulada que flutua sobre o Pokémon parado no turno de recarga.
- `golpe_novo` 24×24: selo "!" para o aviso de golpe novo aprendido ao subir de nível (estrela de fundo + ponto de exclamação).
- `item_ativado` 16×16 × 3 quadros (`_f0`..`_f2`, 100 ms): brilho curto que aparece quando um item segurado ou baga age na luta.
- `cura_sobras` 16×16 × 3 quadros: corações/cruzes verdes subindo (Sobras curando).

## 4. Chefes: fase 2 dos 9 campeões, pasta docs/arte/fase8/campeoes/
- `fase2_aura` 96×96 × 6 quadros (`_f0`..`_f5`, 120 ms): chamas de aura vermelho-âmbar-branco ao redor do campeão quando o HP cai abaixo de 50% (centro vazio, anel de energia que sobe).
- `fase2_banner` 240×32: faixa de aviso estilo docs/arte/xp/banner_redondo.png, centro vazio para texto, tom mais agressivo (vermelho #E8503A + âmbar), sem texto.
- `coroa_campeao` 24×24: coroa dourada para o selo de campeão na lista de prêmios e na ficha.

## 5. Criação na fazenda (herança), pasta docs/arte/fase8/criacao/
- `ovo_herdado` 24×24: ovo com brilho (herdou golpe/passiva); `ovo_shiny` 24×24: ovo com estrelinhas douradas (chance de shiny alta).
- `heranca_golpe` 12×12 (símbolo de golpe: espiral ou raio) e `heranca_passiva` 12×12 (símbolo de passiva: escudo com brilho).

## 6. Evolução: coroas e comemoração extra, pasta docs/arte/fase8/evolucao/
- `coroa_evolucao` 32×32 × 6 quadros (`_f0`..`_f5`, 140 ms): coroa de luz que desce sobre o Pokémon no instante da evolução, harmonizada com docs/arte/xp/evo_anel_*.png e evo_clarao_*.png.
- `evo_final_cintilar` 64×64 × 4 quadros (120 ms): brilho final depois do clarão, para a última etapa da cadeia.

## Entrega
1. Gere os PNG com um script reprodutível (Python + Pillow) salvo em `tools/arte_fase8.py`, para podermos ajustar depois.
2. Valide por script: modo "P", ≤16 entradas na paleta (15 + transparente), dimensões da lista acima, nenhum pixel semitransparente.
3. Atualize/crie os LEIAME.md e as folhas por pasta.
4. Não commite em `mods`; deixe tudo no branch `arte-fase8`, com um commit por pasta, e me diga quais arquivos ficaram abaixo da qualidade desejada.
````

## Uso previsto no jogo
Fatia 8.10 (arte ligada). Os itens 1, 3 e 4 também servem às fatias 8.9 (item/baga na luta), 8.12 (recarga), 8.14 (chefes) e 8.8 (golpe novo); 2 serve à 8.13; 5 à 8.15; 6 à 8.10.

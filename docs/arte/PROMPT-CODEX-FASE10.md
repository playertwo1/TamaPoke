# Prompt para o Codex: arte da Fase 10 (spec #8: Rotas, Ginásios e Lazer)

Só o Codex desenha (decisão do dono). A lógica já está pronta e usa **ícones provisórios desenhados por código**; a arte nova entra com fallback. Depois de pronta: F10-H.3 (ligar) e F10-H.4 (o dono aprova capturas). As pendências da Fase 8/9 continuam em `PROMPT-CODEX-PENDENTES.md`. Copie o bloco abaixo e cole no Codex.

````
Você vai desenhar pixel art para o TamaPoke (tamagotchi de Pokémon, ESP32-S3, tela redonda 480×480). O jogo desenha em 240×240 lógicos e amplia 2× (cada pixel do PNG vira 2×2), exceto cenários inteiros, que são 480×480 reais. Trabalhe no branch `arte-fase10` a partir de `mods`, em `docs/arte/fase10/`, sem mexer em código (.ino/.h/.cpp). Rode `git status` antes e preserve trabalho em andamento. Só você desenha: nada de reaproveitar sprites de ROM; criação própria.

## Formato (igual a docs/arte/xp, fazenda, bolsa; veja docs/arte/bolsa/folha.png e LEIAME.md antes)
- PNG indexado, fundo transparente, alfa binário, SEM anti-aliasing, sem sombras difusas, até 15 cores + transparente. Contorno escuro 1 px (#29465C) e realces chapados.
- Paleta já usada: #29465C, laranja #D76D32, âmbar #E8A23C, amarelo #FFF078, branco, verde #58B868/#347D4C, azul #4C98B8, ciano #9CE8F0, rosa #ED8AA8, roxo #8F63C4, vermelho #E8503A, creme #F2EFE1/#D8D2BD.
- Cada pasta: `LEIAME.md` (arquivo, tamanho, uso, RGB565/RGB888, ponto de ancoragem, fonte/licença = criação própria) e `folha.png` (miniaturas 3× nearest). Nomes minúsculos, sem acento, `_`; quadros `_f0`, `_f1`...
- Script reprodutível `tools/arte_fase10.py` (Pillow) com `--validar` (modo P, ≤16 cores, dimensões da lista, sem alfa parcial). Escala só inteira, nearest-neighbor.
- Cada peça deve ler bem a 1× e sem depender só de cor (formas distintas).

## A. Rotas (pasta rotas/). Veja docs/battle/img/rotas-varias-10b/pt-03-lista-de-rotas.png
Hoje a lista é texto sobre cartões creme. Peças (cada rota precisa de silhueta própria: copa/grama, rocha, areia/água, lava, campo aberto, trilha comum):
- Ícone de terreno 16×16 para: `rota_trilha` (misto), `rota_bosque`, `rota_praia`, `rota_montanha`, `rota_vulcao`, `rota_campo`.
- Faixa de cenário 240×32 (baixo contraste, centro livre para texto): `cenario_trilha`, `_bosque`, `_praia`, `_montanha`, `_vulcao`, `_campo`.
- Marcadores de encontro 8×8, cada um em 3 estados (`_pendente`, `_atual`, `_feito`): `marc_selvagem` (círculo), `marc_treinador` (triângulo), `marc_chefe` (losango/coroa pequena). Formas diferentes, não só cor.
- `cadeado` 12×12 (rota bloqueada) e `energia_raio_cheio`/`energia_raio_vazio` 12×12 (reserva de energia; hoje é um ⚡ de texto).
- `time_auto` e `time_meu` 12×12 (botão "Time: auto / Time: seu").

## B. Ginásios (pasta ginasios/). Piloto de UM líder, o de tipo Pedra (Kanto)
- `lider_pedra_busto` 48×48 (busto legível do líder, olhando de frente), `emblema_pedra` 16×16 e `tipo_pedra` 12×12.
- `arena_pedra` 480×480: cenário da arena (entrada e replay), sem detalhe atrás dos números e da barra de HP (área central e topo calmos).
- Se couber: 3 quadros Idle/Attack/Hurt do líder 48×48 com os pés na mesma linha de base (`_idle`, `_ataque`, `_dano`).
Só depois de aprovado o piloto, expandir a outros líderes.

## C. Lazer (pasta lazer/). Veja docs/battle/img/energia-10c/pt-06-lazer-cheia.png
Hoje os ícones são desenhados por código. Entregue 24×24 no mesmo grid e peso visual: `lazer_quiz` (cartão com interrogação), `lazer_dojo` (alvo de treino), `lazer_cozinha` (panela), `lazer_safari` (binóculos/pegadas). Mais `lazer_indisponivel` 24×24 (selo de falta de energia, forma própria) e UMA pose de resultado: `lazer_resultado` 48×48 × 4 quadros (140 ms), brilho/confete sobre o espaço onde o Pokémon aparece (sem desenhar a espécie).

## Entrega
1. Um commit por pasta no branch `arte-fase10`; não commite em `mods`.
2. Rode `python tools/arte_fase10.py --validar` e cole o resultado.
3. Entregue também: manifesto (tamanho, quadros, duração, âncora, licença), a folha de estudo (3 cartões de Rota, ícones de Lazer, tira de quadros) em 1× e ampliada, e a lista do que ficou abaixo da qualidade desejada.
````

## Como ligar quando chegar
F10-H.3: carregar sob demanda com fallback ao desenho por código (`routes.ino`, `lazer_ui.ino`, `gyms_sprites.ino`); medir flash/PSRAM. Aprovação final do dono.

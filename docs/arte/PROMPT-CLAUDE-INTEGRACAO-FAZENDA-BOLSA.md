# Prompt para Claude — integrar a arte aprovada da fazenda e da Bolsa

Trabalhe no TamaPoke, para o ESP32-S3 com AMOLED 480×480. Integre ao firmware a arte já aprovada pelo usuário para a fazenda e a Bolsa, nas fatias 8.19 e 8.17 do plano `docs/battle/PLANO-FASE8-AJUSTES.md`.

## Fonte dos recursos

Os arquivos estão no branch local `arte-fazenda`, no checkout `C:/Users/notefael/projetos/TamaPoke-arte-fazenda`. Use a versão aprovada em `e02e3c7`. Esse commit inclui os cenários de `1dbf305` e os adereços de `d92b58b`. Rode `git status` antes de mexer em qualquer checkout. Preserve o trabalho em andamento, inclusive alterações locais em `mods`. Faça a integração em branch ou worktree própria a partir da base de firmware apropriada e traga os recursos aprovados. As revisões antigas e o briefing original de desenho ficam fora da integração.

- `docs/arte/fazenda/fundos/` tem três PNGs opacos de 480×480 (`fazenda_dia.png`, `fazenda_tarde.png` e `fazenda_noite.png`), com a mesma composição.
- `docs/arte/fazenda/props/` tem oito sprites com alfa binário. A árvore usa dois quadros de 48×48; flores e bola usam 16×16; o comedouro usa 32×24; a sombra em xadrez usa 32×12.
- `docs/arte/bolsa/` tem dezoito sprites com alfa binário. Os dois botões usam 24×24; as doze abas e as duas setas usam 16×16; a mochila vazia e a moldura de alvo usam 48×48.
- Cada pasta tem um `LEIAME.md` com os nomes, dimensões, uso e paletas RGB565/RGB888. Os arquivos `folha.png` servem para revisão visual. Use `python tools/arte_fazenda.py --validar` no checkout de arte para verificar os originais. Use os PNGs aprovados como fonte canônica.

## Fazenda

Inspecione o renderizador atual da fazenda e reaproveite o caminho que o firmware já usa para fundos e sprites. Renderize o fundo de 480×480 sem aplicar a ampliação 2× de recursos de 240×240. Se a composição da tela usar coordenadas lógicas, defina a conversão em um ponto da renderização e confira os limites físicos. Use a lógica existente de períodos para escolher dia, tarde e noite. Preserve a atualização, a ordem de desenho e a movimentação dos Pokémon no gramado central.

Se exibir adereços por cima da cena, escolha posições que evitem duplicar a árvore, flores e objetos já desenhados no fundo ou dificultar a leitura dos Pokémon. Verifique o pivô comum dos dois quadros da árvore e a ancoragem da sombra ao chão. A transparência da sombra vem do xadrez de pixels do PNG.

## Bolsa

Conecte o botão normal e o pressionado ao atalho existente. Faça as abas acompanharem a categoria selecionada (evolução, treino, bagas, segurados, ovos e outros). Use a mochila aberta no estado vazio. No fluxo que exige Pokémon alvo, desenhe a moldura e ligue as setas à navegação existente. Preserve os textos localizados, as áreas de toque e as regras de inventário e seleção.

## Verificação e entrega

- Confira a paleta física do PNG, a conversão RGB565 e o índice transparente no caminho do firmware. Mantenha intactos os arquivos de arte aprovados e preserve os fundos de batalha e a arte de XP.
- Verifique uso de flash, RAM e tempo de desenho. Um frame 480×480 completo em RGB565 ocupa 460.800 bytes. Reuse o mecanismo existente de armazenamento e desenho em blocos ou linhas se necessário. Se o recurso faltar ou falhar ao carregar, preserve um caminho de renderização funcional.
- Compile para o alvo existente. Verifique, quando houver placa disponível, os três horários com Pokémon andando, o botão pressionado, a troca de abas, a Bolsa vazia e a seleção de alvo nos dois sentidos. Registre o teste físico como pendente se ele ficar sem execução. Preserve os dados da placa e do cartão SD.
- Informe branch, arquivos alterados, comandos e resultados, consumo medido quando disponível e verificações pendentes. Deixe a integração pronta para revisão local.

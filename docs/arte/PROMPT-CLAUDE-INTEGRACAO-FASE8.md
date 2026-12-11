# Prompt para Claude — integrar a arte aprovada da Fase 8

Integre ao firmware do TamaPoke os **93 PNGs aprovados da Fase 8**, no commit `39d4695` do branch local `arte-fase8`. A arte está em `C:/Users/notefael/projetos/TamaPoke-arte-fase8/docs/arte/fase8/`. Use essa revisão como fonte canônica. Preserve os PNGs aprovados, os recursos já integrados de batalha, XP, fazenda e Bolsa, e os dados do dispositivo.

## Preparação

- Rode `git status` e `git worktree list` antes de editar. Preserve o trabalho em andamento em `mods`. Use um branch ou worktree de integração próprio que parta da base de firmware adequada.
- Consulte `docs/arte/PROMPT-CODEX-PENDENTES.md`, a fatia 8.10 de `docs/battle/ROADMAP-FASE8.md` e o `LEIAME.md` de cada pasta. Confirme os pontos de integração na base atual.
- No checkout de arte, rode `python tools/arte_fase8.py --validar`. O resultado esperado é 93 recursos e seis folhas validados. As folhas de contato são para revisão visual. Empacote somente os PNGs de jogo.

## Integração

1. **Evolução e criação especial**. Em `render.ino` (`drawEvoIcon`) e `evo_scene.ino`, use as insígnias de 24×24 e 16×16 nos pontos correspondentes, os raios atrás da silhueta, o clarão, a faixa com texto localizado, o confete, a cintilação final e a coroa descendente. Preserve a lógica, toques, transições e conclusão da evolução. Use as durações dos `LEIAME.md` nas sequências, respeitando o agendamento do renderizador.
2. **Itens e bagas**. Substitua as representações provisórias pelos 12 ícones de `itens/`. Vincule cada ícone ao ID existente, incluindo os quatro tipos de placa, os dois coletes e as três bagas.
3. **Combate e campeões**. Ligue ampulheta, aura de recarga, golpe aprendido, ativação de item e cura de Sobras aos eventos existentes. Acione a aura e a faixa de fase 2 no evento do campeão e use a coroa no selo. Preserve as regras de batalha e evite repetir avisos ou efeitos fora do evento.
4. **Terrenos**. Mapeie os quatro selos e as respectivas faixas de 240×48 em quatro quadros a 160 ms. Posicione a faixa no rodapé do campo, na camada abaixo dos Pokémon. Preserve legibilidade e ordem de desenho.
5. **Criação**. Use os ovos e os ícones de golpe e passiva herdados nas telas correspondentes. Preserve a semântica dos estados que podem coexistir, como ovo shiny e herança.

## Formato e desempenho

Reaproveite o empacotador e o renderizador do projeto. Inspecione `tools/gen_farm_art.py` como ponto de partida e estenda o mecanismo existente se preciso. Preserve os PNGs indexados e seu índice transparente 0 na conversão para RGB565. Respeite as dimensões lógicas do briefing e confira a transformação para o AMOLED 480×480 no ponto real de desenho. Evite alocar um buffer de tela inteiro para efeitos pequenos ou redesenhar a cena inteira a cada quadro. Confira flash, RAM e, se houver medição, tempo de desenho.

## Verificação e entrega

- Confirme que todos os 93 recursos foram empacotados ou liste individualmente os que ficarem sem uso e por quê. Confira nomes, ordem dos quadros, transparência, escala, recortes e posicionamento.
- Compile para o alvo existente. Teste evolução manual, itens e bagas, recarga e cura, fase 2, os quatro terrenos e criação com herança. Quando houver placa disponível e livre, valide por USB preservando o cartão SD e os dados salvos. Se algum teste físico ficar pendente, marque-o como pendente.
- Entregue o branch de integração para revisão local e informe arquivos alterados, resultados reais dos testes e verificações pendentes. Preserve os checkouts e edições paralelas.

# F11-F — Chefes mais vivos: IA, falas e Escolher 3 de 6 (Onda 11B)

**Estado:** Não iniciada. **Checkpoint:** CP7. **Índice:** [ROADMAP-FASE11](../ROADMAP-FASE11.md).

**Resultado:** os 117 líderes, elite e campeões lutam com personalidade de IA por bits (`AI_FLAG_*`), soltam falas curtas em momentos-chave do replay e o jogador pode levar até 6 Pokémon da fazenda e escolher 3 no Team Preview antes de Ginásio/Copa (D2, D11).

**Pré-requisito:** nenhum para código no PC em branch; gravação na placa só em `F11-ZB` após `CP4`.

## Subfases
- [ ] **F11-F.1** Adicionar mapa de bits `AI_FLAG_*` por líder/elite/campeão em `battle.h` / `gyms_plans.h` (ex.: evitar imunidade, buscar KO, conservar HP, guardar Ace) + testes determinísticos no PC (D11).
- [ ] **F11-F.2** Registrar gatilhos de falas de líder no log de batalha e exibir no replay (1º crítico, 1º super efetivo, último Pokémon < 50% HP; no máximo 1 vez cada por luta, só PT-BR CP437) sem inflar o teto de 511 eventos.
- [ ] **F11-F.3** Implementar tela "Escolher 3 de 6" (Team Preview com sugestão automática por vantagem de tipo) antes de Ginásio e Copa em `gyms.ino` / `team_ui.ino`, com capturas SDL.
- [ ] **F11-F.4** Rodar simulação de 10 mil lutas por região para confirmar ginásios e Copa dentro das faixas calibradas e registrar `PLACA-FASE11-F.md`.

## Aceite (CP7)
- Testes PC provam diferença comportamental das flags de IA, limite de 1 fala por gatilho e preservação do determinismo por semente.
- Simulação de 10 mil lutas mantém ginásios e Copa nas faixas-alvo; build ESP32-S3 < 80% flash, 0 avisos nos arquivos tocados.

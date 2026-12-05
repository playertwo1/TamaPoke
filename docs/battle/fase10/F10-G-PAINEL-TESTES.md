# F10-G — Painel de estado da luta e testes pelo que o jogador vê

**Estado:** Condicional a CP5 (a parte de testes pode começar antes). **Checkpoint:** CP7. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** a luta mostra estágios, status com turnos e clima/terreno com turnos restantes, e a suite ganha `ASSUME`/`KNOWN_FAILING` (D11).

**Pré-requisito:** CP5 aprovado para o painel; a parte de testes não depende de nada.

## Subfases
- [ ] **F10-G.1** Helpers de teste: `ASSUME` (pula se uma premissa de dados mudar), `KNOWN_FAILING` com número de issue, filtro por prefixo; migrar testes frágeis por golpes/dados.
- [ ] **F10-G.2** Painel por Pokémon: setas de estágio, status com turnos restantes; faixa de clima e terreno com `restantes/total` (`wxT`, `terrainT`, Cristal de 8).
- [ ] **F10-G.3** Habilidade e item do rival só depois de revelados; EN e PT; capturas no replay.
- [ ] **F10-G.4** Medir flash/RAM e tempo de desenho por quadro; `PLACA-FASE10-G.md`.

## Aceite (CP7)
- Testes antigos intactos com os helpers novos; painel não passa de 1 quadro a mais por turno.
- Flash abaixo de 80%.

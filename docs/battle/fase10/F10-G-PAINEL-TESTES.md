# F10-G — Painel de estado da luta e testes pelo que o jogador vê

**Estado:** Implementada no PC (G.1–G.4, CP7). **Checkpoint:** CP7. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** a luta mostra estágios, status com turnos e clima/terreno com turnos restantes, e a suite ganha `ASSUME`/`KNOWN_FAILING` (D11).

**Pré-requisito:** CP5 aprovado para o painel; a parte de testes não depende de nada.

## Subfases
- [x] **F10-G.1** Helpers de teste `ASSUME`, `KNOWN_FAILING` e `TEST_FILTER` (`f84747c`).
- [x] **F10-G.2** Setas de estágio e duração de clima e terreno (5 ou 8 turnos conforme o ativador). Sono e congelamento mostram o limite restante de ações, pois podem acabar antes.
- [x] **F10-G.3** Habilidade e item do rival aparecem após os eventos de revelação. Capturas EN e PT em [PLACA-FASE10-G](../PLACA-FASE10-G.md).
- [x] **F10-G.4** Medir flash/RAM e tempo de desenho por quadro; `PLACA-FASE10-G.md` (72% flash, 28% RAM, +0 quadros/turno no simulador PC).

## Aceite (CP7)
- Testes antigos intactos com os helpers novos; painel não passa de 1 quadro a mais por turno.
- Flash abaixo de 80%.

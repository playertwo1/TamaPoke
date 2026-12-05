# F10-A — Escolher e salvar o time das Rotas (#9)

**Estado:** Implementada no PC (aguarda F10-Z). **Checkpoint:** CP1. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** a tela de Rotas tem Escolher time (companheiro + até 2 da fazenda) e Automático, com o time guardado por identificador de ficha.

**Pré-requisito:** nenhum para escrever código (D9); a gravação só depois de CP0.

## Subfases
- [x] **F10-A.1** Separar em `idle.ino::idleBuildPet` a resolução do time manual da automática; lógica pura testável.
- [x] **F10-A.2** Gravar identificadores da ficha (não índice na SD) e o snapshot da formação no início da luta, não no replay; campo novo do save com migração por tamanho.
- [x] **F10-A.3** Tela Escolher time: 3 vagas com nível e tipo, trocar, cancelar, confirmar; opção Automático (favoritos, depois maior nível); EN e PT; capturas.
- [x] **F10-A.4** Casos de borda: sem SD, ficha removida ou evoluída, sem espécie duplicada, sem exigir 2 recrutas; XP volta às fichas que lutaram; não altera Ginásios/Copa.
- [x] **F10-A.5** Testes (escolha, troca, cancelamento, reinício, replay com a composição escolhida) e flash/RAM; `PLACA-FASE10-A.md`.

## Aceite (CP1)
- Testes de PC de todos os casos de F10-A.4; luta manual com time escolhido provada por replay.
- Save antigo carrega sem perder nada; Ginásios e Copa idênticos.

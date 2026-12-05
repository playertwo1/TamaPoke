# F9-A — Fazenda de 30

**Estado:** Implementada no PC (aguarda teste na placa). **Checkpoint:** CP1. **Índice:** [ROADMAP-FASE9](../ROADMAP-FASE9.md).

**Resultado:** a fazenda tem no máximo 30 Pokémon (3 páginas de 10); com 30, quem chega precisa de uma vaga que o dono escolhe soltando alguém; saves com mais de 30 pedem para soltar até 30.

**Pré-requisito:** CP0 aprovado.

## Subfases
- [x] **F9-A.1** Constante `FARM_MAX = 30` e a regra "fazenda cheia" em um só lugar de lógica pura (D18); testes de limite.
- [x] **F9-A.2** Todas as entradas na fazenda passam pela regra: ovo chocado, despedida/recolher, cria, troca, Bolsa (D20).
- [x] **F9-A.3** Tela "qual soltar" quando chega o 31º: escolher quem sai, ou o novo não entra (o ovo continua no estoque) (D20); EN e PT; capturas.
- [x] **F9-A.4** Soltar apaga a ficha na SD e mantém a Pokédex; confirmação de duas etapas (irreversível, D21).
- [x] **F9-A.5** Migração: na primeira abertura com mais de 30, o jogo pede para soltar até 30; antes, faz `BACKUP` automático para a SD e avisa (D21); teste com save de 40 e com save sem SD.
- [x] **F9-A.6** Roteiro de teste na placa (`PLACA-FASE9-1.md`) e medição de flash e RAM (alerta 80%).

## Aceite (CP1)
- Testes de PC: limite 30, 31º pergunta qual soltar, ovo continua no estoque se o dono não escolhe, migração de 40 para 30 sem perder a Pokédex.
- O dono testa na placa com o save dele (com `BACKUP` feito antes) e diz "bateu".
- Nenhuma perda de Pokémon sem o dono escolher (exceto os soltos de propósito).

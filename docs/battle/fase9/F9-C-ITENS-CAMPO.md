# F9-C — Itens de campo segurados

**Estado:** Implementada no PC (aguarda teste na placa). **Checkpoint:** CP3. **Índice:** [ROADMAP-FASE9](../ROADMAP-FASE9.md).

**Resultado:** Sombrinha, Cristal de terreno e as 4 Capas do tempo existem, funcionam na luta e saem no sorteio da Copa entre 11 prêmios.

**Pré-requisito:** CP2 aprovado. A arte própria dos 6 ícones vem do Codex ([PROMPT-CODEX-PENDENTES](../../arte/PROMPT-CODEX-PENDENTES.md), acrescentar); sem ela, ícones provisórios desenhados por código.

## Subfases
- [x] **F9-C.1** Seis objetos novos no fim dos enums `HELD_*` e `ITEM_*` (para a mochila antiga continuar cabendo), com nomes EN/PT e aba "segurados" da Bolsa (D13).
- [x] **F9-C.2** Motor: Sombrinha ignora o clima só para o portador (nem bônus nem penalidade) e não toca no terreno; testes.
- [x] **F9-C.3** Motor: Cristal de terreno faz o terreno criado pelo portador durar 8 turnos em vez de 5; testes e replay.
- [x] **F9-C.4** Motor: Capa do tempo, +10% no dano final dos golpes do tipo que o clima favorece (chuva→Água, sol→Fogo, neve→Gelo, tempestade→Elétrico), por cima do clima; testes.
- [x] **F9-C.5** Prêmio da Copa: `menuCupPrize` sorteia entre 11 com peso igual; item de campo já completo é sorteado de novo uma vez (D15); testes de distribuição.
- [x] **F9-C.6** Equilíbrio: Rotas e Copa nas faixas com a Capa em campo; tabela por região.
- [x] **F9-C.7** Capturas EN e PT (Bolsa, ficha, prêmio da Copa); medir flash e RAM; roteiro `PLACA-FASE9-3.md`.

## Aceite (CP3)
- Testes de PC de cada efeito e do sorteio; nenhuma região fora das faixas.
- O dono testa na placa e diz "bateu".

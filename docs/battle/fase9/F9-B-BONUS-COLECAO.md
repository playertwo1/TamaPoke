# F9-B — Bônus de coleção por tipo

**Estado:** Implementada no PC (aguarda teste na placa). **Checkpoint:** CP2. **Índice:** [ROADMAP-FASE9](../ROADMAP-FASE9.md).

**Resultado:** quem tem 3, 6, 9 ou 12 Pokémon do mesmo tipo (nível 10 ou mais) na fazenda recebe +1%, +2%, +3,5% ou +5% em todos os atributos nas lutas, o dono vê isso na fazenda e na ficha, e o equilíbrio está medido.

**Pré-requisito:** CP1 aprovado.

## Subfases
- [x] **F9-B.1** Lógica pura `collection.h`: contar por tipo principal os da fazenda com nível ≥ 10, degraus 3/6/9/12, bônus do Pokémon = maior entre os dois tipos (D16, D19, D8); testes com fazendas de mentira.
- [x] **F9-B.2** Aplicar o bônus aos 6 atributos finais (arredondado para baixo, mínimo +1) do parceiro e dos 2 da fazenda no time, em ginásios, Copa e Rotas (D4, D9); sem campo novo no save; testes de que sem coleção nada muda.
- [x] **F9-B.3** Simulação de equilíbrio por região sem coleção (tem de ficar nas faixas) e com 12 do tipo (≤ ~65% nos ginásios) (D11); decidir os valores finais dos degraus (em aberto).
- [x] **F9-B.4** Página nova na fazenda: os 18 tipos com barra e bônus atual (D10); EN e PT; capturas.
- [x] **F9-B.5** Linha na ficha de status: tipo e bônus que valem para aquele Pokémon (D10); capturas.
- [x] **F9-B.6** Medir flash e RAM; roteiro `PLACA-FASE9-2.md`.

## Aceite (CP2)
- Sem coleção: nenhuma região fora das faixas de D4 da Fase 8; testes da Fase 8 intactos.
- Com 12 do tipo: ginásios ≤ ~65% e Copa/campeões sem virar passeio (alvo registrado na tabela da medição); se estourar, F9-B.3 reabre os valores.
- O dono testa na placa e diz "bateu".

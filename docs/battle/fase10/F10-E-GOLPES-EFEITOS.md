# F10-E — Golpes: efeitos novos em fatias rumo a 500 (#6)

**Estado:** Implementada no PC (aguarda F10-Z para gravar): 5 fatias, catálogo 312. **Checkpoint:** CP5. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** o catálogo passa de 162 para até 500 golpes por grupos de efeito novo, parando quando um efeito não compensar (D6, D7).

**Pré-requisito:** CP4 aprovado.

## Subfases
- [x] **F10-E.1** Decidir a lista de efeitos novos por frequência (a partir do catálogo PokeAPI) e o custo de cada um. — tabela em `PLACA-FASE10-E.md`.
- [x] **F10-E.2** Fatia 1: golpes sem efeito novo (dano e status que o motor já faz) até onde der; testes. — 109 golpes (catálogo 271), `test_slice1.cpp`, suíte 927/927.
- [x] **F10-E.3** Fatias seguintes: um efeito novo por fatia (ex.: dano por HP, multigolpe, troca de atributos), com golpes, testes, replay e simulação de equilíbrio. — recuo (10), multigolpe (21), autoajuste (6), dreno (4); dois turnos/poder variável/condicionais ficam de fora (D7).
- [x] **F10-E.4** Ensinar por nível/método a cada espécie sem estourar o buffer de aprendidos; conferir exemplos fonte. — máximo 18 por espécie (buffer 40); `test_slice1.cpp`.
- [x] **F10-E.5** Re-medir equilíbrio (ginásios 39–50%, Copa 12–40%, Rotas 56–82%) e flash/RAM a cada fatia; `PLACA-FASE10-E.md`. — flash 71%, RAM 28%, suíte 942/942.

## Aceite (CP5)
- Taxas de vitória nas faixas da Fase 8; flash abaixo de 80%.
- Nenhum efeito sem teste e sem linha no replay.

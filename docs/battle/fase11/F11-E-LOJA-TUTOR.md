# F11-E — Loja por marcos + Tutor de Golpes (Onda 11B)

**Estado:** Não iniciada. **Checkpoint:** CP6. **Índice:** [ROADMAP-FASE11](../ROADMAP-FASE11.md).

**Resultado:** marcos de insígnias e coleção da fazenda destravam ofertas novas na Loja e o Tutor de Golpes, onde o jogador paga pontos na hora para ensinar um golpe compatível ao Pokémon sem criar itens TM na Bolsa (D9).

**Pré-requisito:** nenhum para código no PC em branch; gravação na placa só em `F11-ZB` após `CP4`.

## Subfases
- [ ] **F11-E.1** Decidir a tabela de marcos (insígnias/coleção), catálogo curado de golpes do Tutor e preços em pontos; implementar lógica pura em `shop_unlock.h` (desbloqueio por marcos, compatibilidade e cobrança) + testes PC (D9).
- [ ] **F11-E.2** Integrar a aba/tela de ofertas por marco e o Tutor de Golpes em `shop.ino` (escolher parceiro ou Pokémon da fazenda, confirmar substituição do slot de golpe e debitar pontos, só PT-BR CP437), sem alterar `bag[ITEM_COUNT]`.
- [ ] **F11-E.3** Simular economia (`econ_week`) e taxa de vitória em ginásios/Copa com golpes do Tutor; gerar capturas SDL e registrar `PLACA-FASE11-E.md`.

## Aceite (CP6)
- `ITEM_COUNT` e o layout de `Pet::bag[]` permanecem intactos (zero migração de mochila, D9).
- Testes PC provam desbloqueio correto por marcos, bloqueio por falta de pontos e gravação do golpe aprendido tanto no parceiro quanto em ficha da fazenda.
- Economia e taxas de vitória dentro das faixas calibradas; build ESP32-S3 < 80% flash, 0 avisos nos arquivos tocados.

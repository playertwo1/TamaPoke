# Botões superiores laterais com a função dos gestos

Proposta de implementação para `mods` (base `5383cac6`). Esta PR é uma especificação, não alteração de firmware.

## Comportamento
Pressão curta do botão superior lateral **esquerdo = deslizar da esquerda para a direita**; botão superior lateral **direito = deslizar da direita para a esquerda**. Na tela inicial isso é esquerda → Pokédex e direita → Atividades. Em outras telas devem fazer exatamente o que o gesto correspondente já faz, inclusive bloquear ou voltar quando assim definido.
## Implementação
Usar o mesmo dispatcher de `touch.ino::onSwipe`: esquerdo `+1`, direito `-1`. Confirmar fisicamente o SKU, orientação e identificação dos dois botões por documentação/esquemático da placa; não adivinhar GPIO. Verificar se um é BOOT/PWR/RESET e se é possível interceptar só o clique curto em runtime; não remover reset, bootloader, long press ou desligamento de segurança. Se houver botão ligado diretamente a RESET, documentar o bloqueio físico em vez de simular suporte ou exigir modificação de hardware. Debounce e evento único por pressão; sem repetição por manter pressionado; wake-only no repouso, igual ao toque. Se algum botão já tem função curta, documentar a substituição e manter caminho alternativo antes de finalizar.
## Aceite
Equivalência botão/gesto na Home, Pokédex, hub, rotas, ginásios, lazer e ficha; overlays e diálogos mantêm as mesmas travas. Testar cliques rápidos, longos, botão mantido durante boot, em USB e bateria; gesto original inalterado.

Referência de estudo: [pokeemerald-expansion — índice de documentação](https://github.com/rh-hideout/pokeemerald-expansion/blob/master/docs/SUMMARY.md). Adaptar os padrões ao ESP32; não portar a ROM.

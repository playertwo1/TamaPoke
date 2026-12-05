# Várias rotas por faixa de nível

Proposta de implementação para `mods` (base `5383cac6`). Esta PR é uma especificação, não alteração de firmware.

## Comportamento
A lista atual em `routes.ino` é paginada por região e o toque leva direto à luta. Proposta: Região → faixas de nível recomendadas → **várias rotas selecionáveis na mesma faixa**. Fazer piloto com pelo menos duas faixas e três opções por faixa na primeira região. Cartão mostra nome, faixa, terreno, tipos de encontro e recompensa; diferenciar trilhas de verdade, não só trocar nome/cor. Mostrar claramente por que uma opção ainda está bloqueada. Integrar o seletor de time antes de começar; pode ser desenvolvido independentemente.
## Dados e progresso
Usar IDs estáveis de rota, catálogo independente do renderer e tabelas de encontros; proibir progresso implícito por índice de lista. Estudar [Time-Based Encounters](https://github.com/rh-hideout/pokeemerald-expansion/blob/master/docs/tutorials/how_to_time_of_day_encounters.md) para separar mapa de tabela/pesos; variação por horário fica fora do piloto. Preservar a trilha automática e os saves por região; mapear progresso antigo para a rota legada, outras iniciam sem progresso. Não criar fila de batalhas automáticas por opção, não duplicar bônus/recrutas.
## Aceite
Exibir as três opções simultaneamente acessíveis por faixa (rolagem se necessário); resultados/seed têm identidade de rota; cada rota distingue encontros/terreno e preserva sua progressão após reiniciar; salvar/recuperar uma partida antiga sem zerar avanço. Verificar memória e navegação na AMOLED.

Referência de estudo: [pokeemerald-expansion — índice de documentação](https://github.com/rh-hideout/pokeemerald-expansion/blob/master/docs/SUMMARY.md). Adaptar os padrões ao ESP32; não portar a ROM.

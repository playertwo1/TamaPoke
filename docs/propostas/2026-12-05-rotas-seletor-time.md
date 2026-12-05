# Escolher e salvar o time para as Rotas

Proposta de implementação para `mods` (base `5383cac6`). Esta PR é uma especificação, não alteração de firmware.

## Comportamento
Adicionar **Escolher time** na tela de Rotas e mostrar as três vagas, nível e tipo. Manter o Pokémon companheiro e permitir escolher até dois da Fazenda, confirmar e alterar antes da luta; opção **Automático** mantém o comportamento antigo (favoritos primeiro, depois maior nível). Não exigir ter dois recrutas.
## Implementação
`idle.ino::idleBuildPet` hoje preenche automaticamente; separar resolução explícita do time manual do automático. Aproveitar o UX do seletor de `gyms.ino`, sem compartilhar seleção persistida com Ginásios/Copa. Gravar identificadores da ficha (não índice/posição na SD) e snapshot da formação no início da batalha, não no replay. Exibir ficha indisponível/ausência de SD e permitir resolver conscientemente; não alterar dados de catálogo. Para rota automática offline, manter a política anterior nesta entrega; rotular essa distinção na UI.
## Aceite
Escolha, troca, cancelamento e reinício; SD ausente ou ficha removida/evoluída; sem espécie duplicada; XP retorna às fichas que lutaram; seleção não altera Ginásios/Copa. Luta manual com composição escolhida provada por replay e teste de lógica.

Referência de estudo: [pokeemerald-expansion — índice de documentação](https://github.com/rh-hideout/pokeemerald-expansion/blob/master/docs/SUMMARY.md). Adaptar os padrões ao ESP32; não portar a ROM.

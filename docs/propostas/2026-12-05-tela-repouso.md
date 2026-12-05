# Tela em repouso com Pokémon e tempo configurável

Proposta de implementação para `mods` (base `5383cac6`). Esta PR é uma especificação, não alteração de firmware.

## Comportamento
Em Configurações → Tela, oferecer exatamente **3 segundos, 1 minuto, 10 minutos e 1 hora**. Ao acabar o tempo sem interação, apagar a interface e mostrar apenas o Pokémon atual sobre fundo preto, em brilho baixo. Isso é repouso visual (AMOLED ligado), não painel eletricamente desligado. Preservar apagamento total/segurança por bateria e controles de energia existentes; em desligamento real não prometer sprite. Não associar entrar/sair desse modo a pôr o pet para dormir ou alterar o relógio de jogo.
## Implementação
Separar AWAKE, PET_ONLY e PANEL_OFF em `power.h` / `TamaPoke.ino`; não reutilizar `screenOff` ou chamar `pet.screenNap(true)` no repouso visual. Reutilizar sprite atual e fallback local; preferir sprite estático ou animação curta com redraw baixo e deslocamento ocasional contido contra retenção no AMOLED. Persistir escolha com Preferences/NVS; para saves antigos manter comportamento anterior até configurar; fallback seguro para valor inválido. Evitar escrita a cada toque. Definir prioridade explícita sobre relógio/USB; PWR e proteção de bateria continuam disponíveis.
## Aceite
Testar fake clock nos quatro limites, reinício, rollover de millis, acordar no primeiro toque sem acionar o comando de fundo; USB e bateria; operação de flash, avisos críticos e desligamento de segurança. Na placa, conferir brilho, consumo comparativo e nenhuma mudança no estado do Pokémon só por entrar no repouso.

Referência de estudo: [pokeemerald-expansion — índice de documentação](https://github.com/rh-hideout/pokeemerald-expansion/blob/master/docs/SUMMARY.md). Adaptar os padrões ao ESP32; não portar a ROM.

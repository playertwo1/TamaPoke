# Melhorar sprites e identidade de Rotas, Ginásios e Lazer

Proposta de implementação para `mods` (base `5383cac6`). Esta PR é uma especificação, não alteração de firmware.

## Direção visual
Dar identidade às três telas existentes: **Rotas** com mini-ilustrações de bioma e marcos da trilha; **Ginásios** com retrato/silhueta legível do líder e um cenário de entrada/replay por tema; **Lazer** com ícones e poses distintas para cada atividade. Provar primeiro uma tela por categoria, em PT-BR, sem mudar as regras de combate/lazer. Garantir que título, nível e ação apareçam antes do detalhe artístico e que ícones sejam distinguíveis sem cor.
## Assets e desempenho
Reusar o fluxo atual PMD/TPK2 e `gyms_sprites.ino` (Idle/Attack/Hurt com fallback) onde couber; estudar o [guia de retratos](https://github.com/rh-hideout/pokeemerald-expansion/blob/master/docs/tutorials/how_to_trainer_front_pic.md) pela separação entre registro e arte. Não importar sprites, ROM ou arte upstream sem direito de uso confirmado; preferir arte própria e catalogar origem/licença por asset. Definir âncora, enquadramento e transparência consistentes. Carregar sob demanda, liberar ao trocar de tela, não redesenhar o fundo todo por frame.
## Aceite
Capturas antes/depois das três telas no simulador e teste na placa (latência de entrada, FPS e pico de RAM/PSRAM comparados com a base); sem SD/asset inválido tem fallback legível sem travar; sem flicker, recorte ou texto sobreposto.

Referência de estudo: [pokeemerald-expansion — índice de documentação](https://github.com/rh-hideout/pokeemerald-expansion/blob/master/docs/SUMMARY.md). Adaptar os padrões ao ESP32; não portar a ROM.

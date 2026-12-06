# F10-F — Tela em repouso e botões laterais (#7, #10)

**Estado:** Condicional a CP5. **Checkpoint:** CP6. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** Configurações → Tela com 3 s, 1 min, 10 min (padrão), 1 h e repouso visual só com o Pokémon; botões laterais fazem o que o gesto faz (se os pinos forem confirmados).

**Pré-requisito:** CP5 aprovado.

## Subfases
- [x] **F10-F.1** Estados AWAKE, PET_ONLY e PANEL_OFF em `power.h`/`TamaPoke.ino` sem reutilizar `screenOff`; escolha em NVS; save antigo mantém o comportamento de hoje; padrão de 10 min (D8).
- [x] **F10-F.2** Repouso visual: Pokémon sobre preto, brilho baixo, deslocamento ocasional contra retenção; acorda no primeiro toque sem acionar o fundo.
- [x] **F10-F.3** Testes com relógio falso nos 4 limites, rollover de `millis`, USB e bateria, avisos críticos e desligamento de segurança.
- [ ] **F10-F.4** Confirmar na placa os pinos dos dois botões superiores laterais (sem adivinhar GPIO); se não der, o #10 sai sem travar o resto.
- [ ] **F10-F.5** Botões = `onSwipe(+1)`/`onSwipe(-1)` nas mesmas telas e travas do gesto; cliques longos e reset/boot intactos; `PLACA-FASE10-F.md`.

## Aceite (CP6)
- Brilho e consumo comparados na placa; entrar no repouso não muda o estado do Pokémon.
- Botões iguais ao gesto na Home, Pokédex, hub, rotas, ginásios, lazer e ficha.

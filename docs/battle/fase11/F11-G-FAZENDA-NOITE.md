# F11-G — Vida na fazenda e visual noturno (Onda 11B)

**Estado:** Não iniciada. **Checkpoint:** CP8. **Índice:** [ROADMAP-FASE11](../ROADMAP-FASE11.md).

**Resultado:** espécies exibem temperamento na fazenda (aproxima/foge/brinca), 1 seguidor opcional aparece ativo sem alterar a regra do time de 3, e tela principal/fazenda ganham paleta noturna entre 21h e 5h; margem de flash verificada com alívio pronto se encostar em 79% (D2, D11).

**Pré-requisito:** nenhum para código no PC em branch; gravação na placa só em `F11-ZB` após `CP4`.

## Subfases
- [ ] **F11-G.1** Implementar lógica pura de temperamento por espécie (`approach`/`flee`/`play`) e seleção de 1 seguidor opcional na fazenda (`farm_scene.h`) com persistência segura/migração e testes PC (D11).
- [ ] **F11-G.2** Aplicar tint noturno (21h–5h, fallback diurno sem RTC) na renderização da tela principal e da fazenda (`scene.ino` / `farm_ui.ino`), preservando legibilidade dos textos e indicadores.
- [ ] **F11-G.3** Gerar capturas SDL diurnas e noturnas e auditar a flash acumulada de 11B: se >= 79%, executar o alívio de ~74 KB removendo os sprites duplicados de Kanto de `fase10_art.h` (mantendo os 18 líderes em `/mons/gym00..17.bin` no SD e fallback procedural sem SD, D11); registrar `PLACA-FASE11-G.md`.

## Aceite (CP8)
- Testes PC cobrem os 3 temperamentos, seguidor com fazenda vazia/removida e transição dia/noite com e sem RTC.
- Capturas SDL noturnas legíveis; flash abaixo de 80% (com margem segura para `F11-ZB`), 0 avisos nos arquivos tocados.

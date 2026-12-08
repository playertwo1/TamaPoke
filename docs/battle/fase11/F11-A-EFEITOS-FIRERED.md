# F11-A — Sprites de ataque estilo Pokémon FireRed (Onda 11A)

**Estado:** Não iniciada. **Checkpoint:** CP1. **Índice:** [ROADMAP-FASE11](../ROADMAP-FASE11.md).

**Resultado:** ~55 efeitos visuais de ataque estilo FireRed (18 tipos × Físico/Especial/Estado + cura/status/clima + golpes famosos) gerados pelo Codex, empacotados no SD (0 B de arte na flash) e animados no replay das batalhas, aprovados pelo dono no simulador SDL (D5, D6, D11).

**Pré-requisito:** nenhum para código e arte no PC (D10); gravação na placa só em `F11-ZA` após `CP0`.

## Subfases
- [ ] **F11-A.1** Decidir a lista fechada dos golpes famosos com efeito dedicado e especificar o mapeamento determinístico dos 920 golpes (`battle_moves.h`) → ~55 IDs de efeito (`battle_vfx.h`) + briefing visual em `docs/arte/PROMPT-CODEX-FASE11-VFX.md` (D5).
- [ ] **F11-A.2** Gerar os sprites de ataque estilo FireRed via Codex (projétil, impacto e aura) e validar dimensões, paleta e transparência com script automático (D11).
- [ ] **F11-A.3** Criar exportador binário (`tools/export_vfx_sd.py`) para `/mons/vfx*.bin` (ou pacote único indexado no SD), loader sob demanda em PSRAM e testes unitários de mapeamento e formato no PC.
- [ ] **F11-A.4** Integrar a animação no replay (`gyms_battle.ino`): projétil saindo do atacante ao alvo (especial), impacto no alvo (físico) e aura (estado/cura/clima), mantendo toque 1x/3x e segurar para pular, com piso mínimo de ~500 ms por ataque em 1x e fallback limpo sem SD (D6).
- [ ] **F11-A.5** Gerar capturas/frames de sequência no simulador SDL (`sim/`), obter aprovação visual do dono (`Decidir vendo`) e medir build ESP32-S3 (`PLACA-FASE11-A.md`).

## Aceite (CP1)
- 100% dos 920 golpes mapeados sem ID inválido (provado por teste PC); 0 B de pixels de VFX na flash (build < 80%, 0 avisos nos arquivos tocados).
- Capturas no simulador aprovadas pelo dono; fallback funciona sem corromper tela quando os arquivos de VFX não estão no SD.
- Não inclui efeitos cinematográficos pesados de câmera/fundo (fora de escopo, D5) nem altera regras de dano do motor.

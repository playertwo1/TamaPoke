# F10-Z — Gravação única e aceite de 3 dias

**Estado:** Z.1 e Z.2 concluídas no PC (`fase10-z-integracao`, 74% flash / 28% RAM); Z.3 e Z.4 condicionais a CP0. **Checkpoint:** CP9. **Índice:** [ROADMAP-FASE10](../ROADMAP-FASE10.md).

**Resultado:** o firmware da Fase 10 está gravado e aceito (3 dias sem travar nem perder save) (D10).

**Pré-requisito:** CP0 aprovado e as fases de código no PC prontas.

## Subfases
- [x] **F10-Z.1** Lista de verificação de migração: `BACKUP` antes; auditoria das 5 migrações de save (time, rotas, energia, golpes, tela) e suíte completa no PC (957 testes, 0 falhas) em [PLACA-FASE10-Z](../PLACA-FASE10-Z.md).
- [x] **F10-Z.2** Compilar o firmware completo integrado (A–H); medir flash (**2.339.243 B / 74%**, abaixo do alerta de 80%) e RAM estática (**91.988 B / 28%**), zero avisos nos arquivos tocados.
- [x] **F10-Z.3** Gravar na placa (`ota_2`, `0x610000`, nunca `arduino-cli upload`) e conferir com `HEALTH` (`heap=209836`, `psram=6382976`, `sd=1`, `mon=1`, `nvs=357/630`).
- [ ] **F10-Z.4** Aceite de 3 dias; se falhar sem causa isolável, voltar a um grupo por vez (Revisar se da D10).

## Aceite (CP9)
- 3 dias sem travar nem perder save, confirmado pelo dono.
- Cada migração de save provada no PC e na placa.

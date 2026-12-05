# Etapa: Fase 9 — fazenda de 30, bônus de coleção e itens de campo

**Estado:** F9-0 (aceite da Fase 8) em andamento; nenhuma fase de código iniciada. Atualizado em 05/12/2026.

**Objetivo:** a fazenda passa a ter no máximo 30 Pokémon, quem os coleciona ganha um bônus de até +5% em todos os atributos nas lutas, e 6 itens de campo (Sombrinha, Cristal de terreno e 4 Capas do tempo) entram no sorteio da Copa, sem tirar nenhuma luta das faixas de equilíbrio da Fase 8 (sem coleção) e sem os chefes virarem passeio com coleção cheia (≤ ~65% nos ginásios).

**Decisões:** [questionário do Later da Fase 8](../questionario/2026-12-05-later-fase8.md) (D1 a D21). **Princípio:** nada começa antes do aceite de 3 dias da Fase 8 (D2); a coleção só pode mexer no equilíbrio depois de medida (D11).

Este arquivo é só um índice. Para trabalhar numa fase, leia apenas o documento dela.

| Fase | Resultado | Checkpoint | Estado | Documento |
|---|---|---|---|---|
| F9-0 | Fase 8 aceita (3 dias sem travar nem perder save) | CP0 | Em andamento | [F9-0 — Aceite da Fase 8](fase9/F9-0-ACEITE.md) |
| F9-A | Fazenda de 30, soltar e migração do save | CP1 | Implementada no PC | [F9-A — Fazenda de 30](fase9/F9-A-FAZENDA-30.md) |
| F9-B | Bônus de coleção por tipo, telas e medição | CP2 | Implementada no PC | [F9-B — Bônus de coleção](fase9/F9-B-BONUS-COLECAO.md) |
| F9-C | Itens de campo no sorteio da Copa | CP3 | Implementada no PC | [F9-C — Itens de campo](fase9/F9-C-ITENS-CAMPO.md) |

## Regras da etapa
- Cada fase = uma branch por fatia, `fechar-etapa` no fim, e teste do dono na placa no checkpoint (D12 da Fase 8); soltar Pokémon é irreversível, então `BACKUP` antes de gravar F9-A.
- Mudança de save (F9-A) só com migração por tamanho e teste com save antigo.
- Sem coleção, os ginásios, a Copa e as Rotas continuam nas faixas de D4 da Fase 8 (ginásios 39–50%, Copa 12–40%, Rotas 56–82%); com coleção cheia vale o alerta de ~65% nos ginásios (D11).
- Alerta de flash: 80% (hoje 69%).

## Pendências depois da Fase 9 (2026-12-05)
- Gravar na placa o firmware da Fase 9 (build em 69% flash / 27% RAM; a placa não estava no USB, COM7 inexistente): `arduino-cli upload ... -p COMx --input-dir <tp_build> .` e conferir com `HEALTH`.
- A pedido do dono: estudar o repositório pokeemerald-expansion (https://github.com/rh-hideout/pokeemerald-expansion/blob/master/docs/SUMMARY.md) inteiro e listar ideias para o TamaPoke.
- Itens abertos: arte do Codex (grupo 7 do PROMPT-CODEX-PENDENTES), simular as Capas com clima ligado, `sim_trail` com bônus de coleção, CP0 (se a Fase 9 tem aceite próprio de 3 dias).

# F11-C — Surto raro, clima regional e encontros por horário: evidências no PC

Branch `fase11-c-surto-horarios`. Nada gravado na placa. Capturas em `docs/battle/img/surto-11c/` (480x480). Plano: [2026-12-10](../planos/2026-12-10-f11-c-surto-horarios.md).

## Regras implementadas
- **Horário:** Manhã 6–11h, Dia 12–17h, Tarde 18–20h, Noite 21–5h; sem relógio = Dia. No Dia o sorteio é o de antes; nas outras faixas cada selvagem tem 60% de chance de virar uma espécie com tipo da faixa. Treinadores e líder não mudam.
- **Clima regional:** só vale nas Rotas quando o clima real não afetaria a luta (60% nenhum, 20% sol, 15% chuva, 5% neve).
- **Surto:** 1 por bloco de 7 dias, dura 1–2 dias, aviso 1–2 dias antes. 60% de aparecer no nó selvagem da região.
- **Vaga bônus:** 1 por surto, fora do teto de 3/semana, gasta só depois da ficha gravada; exige espaço na fazenda. Indivíduo com genes 100–110 e 1/16 de ser shiny.
- **Contrato:** `ObState` = 20 B (`static_assert`), NVS `tpidle`/`ob`, `OB_VER=1`; namespace já coberto por `backup.cpp`.

## Testes
- `test/win_tests.sh`: 1018 testes, 1014 passaram, 1 falha pré-existente (`battle_replay.every_hit_names_a_move_the_actor_knows`), 1 pulado, 1 falha conhecida, 1 marca de falha já corrigida.
- Com os campos novos no padrão, `sim_routes 60` sai idêntico (byte a byte) ao do commit `446b7c1`.

## Equilíbrio (`sim_routes 60 -1 <faixa> <clima>`, média das 54 rotas em Nv 25 e 40)
| Faixa | Clima regional | Vitórias | Pior rota | Melhor rota |
|---|---|---:|---:|---:|
| Dia (como antes) | não | 75,8% | 56,6% | 85,0% |
| Manhã | sim | 74,9% | 50,7% | 84,7% |
| Dia | sim | 74,8% | 50,7% | 84,5% |
| Tarde | sim | 74,2% | 49,8% | 83,9% |
| Noite | sim | 74,5% | 50,7% | 84,1% |

O surto não paga pontos a mais: o recruta substitui os pontos da luta, como já era.

## Simulador SDL (`sim/scripts/surto-11c.txt`)
Luta vencida no nó selvagem durante o surto: `recluta 131` na fazenda, `pts=0`, `recientes=0` (teto semanal intacto) e vaga bônus marcada no bloco.

## Firmware ESP32-S3
`arduino-cli compile --warnings=all`: 2.483.447 B (78% de flash), 97.012 B de RAM (29%). Nenhum aviso nos arquivos alterados nesta fase.

## Não provado
Rodar na placa; virada de dia com relógio real; falha real de gravação NVS; rota automática recrutando durante o surto (a lógica é a mesma da luta manual, coberta por teste).

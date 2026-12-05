# Placa — Fase 9.A (fazenda de 30)

Capturas do simulador: `docs/battle/img/fazenda30-9a/` (script `sim/scripts/fazenda30-9a.txt`).

## O que mudou
- Limite da fazenda: 30 Pokémon (`FARM_MAX`), 3 páginas de 10.
- Com 30, quem chega (despedida, recolher, troca, ovo da Bolsa) pergunta **qual soltar** (confirmação em duas etapas, irreversível). Ovo da Bolsa fica no estoque se você cancelar.
- Recrutas da Rota e do Safari são ignorados com a fazenda cheia.
- Save com mais de 30: ao abrir a fazenda o jogo faz `backupSave` (só NVS) e pede para soltar até 30.

## Roteiro na placa
1. Fazenda com menos de 30: tudo igual ao de antes.
2. Encher até 30 e mandar mais um: aparece "Farm full: tap who to release"; tocar num bicho, confirmar, ele sai e o novo entra.
3. Cancelar (NO): ninguém sai e o recém-chegado não entra.
4. Save com mais de 30 (se houver): pede soltar até 30.

## Medição
Ver relatório final (flash/RAM do build da Fase 9).

## Não provado na placa
Fluxo de soltar, migração e toques nas posições novas.

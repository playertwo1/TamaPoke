# Placa — Fase 10.D (golpes: base e Escolher golpe)

Capturas do simulador: `docs/battle/img/escolher-golpe-10d/` (script `sim/scripts/escolher-golpe-10d.txt`).
**Não grava na placa ainda** (D10): vai junto na gravação única F10-Z.

## O que mudou
- **Índice de golpe de 16 bits** (`BMoveId`, sentinela `BATTLE_MOVE_STD = 0xFFFF`): motor, `BLearn`, `Athlete.moves`, save do pet, fazenda e log de batalha. Os 162 golpes e os planos dos líderes (`gyms_plans.h`, 8 bits, convertido na leitura) ficam idênticos.
  - NVS do pet: novas chaves `mw0..mw3` e `mwx` (16 bits); lê as antigas `mv0..mv3`/`mvx` se as novas não existirem; grava sempre nas novas.
  - Ficha da fazenda `PET_REC_VER = 11` (100 B; lê v1–v10 pelo tamanho e regrava em v11); `BREED_STATE_VER = 3`; backup em SD lê os dois formatos.
  - `BattleEvent` empacotado em 4 B: turno 6 bits, ator 8, tipo 8, valor 10 (cabem até 1023 golpes por evento).
  - `tools/gen_moves.py` regenera `battle_moves.h` com o tipo largo (mesmos 162 golpes e 6522 entradas de aprendizado).
- **Escolher golpe** (`battle_pick.h` lógica pura, `move_pick_ui.ino` tela): tocar um dos 4 slots da ficha (parceiro ou da fazenda) abre uma lista rolável com os golpes aprendidos que podem entrar (sem repetir os outros slots; o conjunto mantém ao menos um golpe de dano) e o preview dos bloqueados em cinza com `Lv N`. Cada cartão mostra tipo, categoria, poder, precisão, prioridade (se ≠ 0) e o efeito só quando o motor realmente o executa (recarga, paralisia, terrenos, etc.). Deslizar para a direita volta sem mudar.
- **PP não aparece**: o motor não usa PP (um golpe pode ser repetido sem limite), então a tela não o mostra como se funcionasse (regra da spec).

## Medido (PC)
- Testes: 924 passando (7 novos de `moveid`: round-trip com índices ≥ 256, migração do save 8→16 bits, sentinela; 8 novos de `movepick`: lista, validação e 3 cenários em que, com a mesma seed e um único slot trocado, o replay muda: preciso vs forte, cobertura de tipo e golpe de status).
- Firmware compila: flash 2.235.983 B (71%), RAM 91.932 B (28%). Alerta de flash em 80%.

## Roteiro na placa (depois de F10-Z)
1. Ficha do parceiro → tocar um slot de golpe: lista; escolher um; reabrir a ficha e conferir; reiniciar e conferir.
2. Mesmo na ficha de um da fazenda; tocar um bloqueado mostra "Aprende no Nv N".
3. Save antigo (gravar por cima mantém o NVS): os 4 golpes do parceiro e da fazenda continuam os mesmos.

## Não provado
Na placa (toque, rolagem, NVS real). Precisão `acc = 0` no motor ainda tem 4% de erro como o golpe padrão (comportamento antigo preservado de propósito; a tela mostra "sempre"). O catálogo continua em 162 golpes: os novos entram na F10-E (efeitos) a partir deste pipeline.

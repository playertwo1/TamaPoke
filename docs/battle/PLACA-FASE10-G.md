# Placa — Fase 10.G

O painel usa o estado reconstruído pelo replay. Clima e terreno exibem turnos restantes e totais. Sono e congelamento exibem um limite de ações restantes. Os nomes de habilidades e itens rivais só aparecem após o evento correspondente. Itens sem evento de uso permanecem ocultos.

## PC

- Suíte focada de replay no Windows: 13 testes, 23.317 asserções, zero falhas.
- Build ESP32-S3 com `arduino-cli compile --warnings=all`: 2.267.087 B de flash (72%) e 91.988 B de RAM estática (28%). O aviso de truncamento estático em `farm_ui_breed.ino:246` (`char pg[16]` → `char pg[24]`) foi corrigido. Esta medição é do checkout com Rotas, repouso e painel, antes de reunir a branch de arte (ver `PLACA-FASE10-Z.md` para o build conjunto).
- Comparativo A/B de desenho no simulador PC (Windows, `tamapoke_sim.exe --headless`, `GYMBATTLE 0 3` / `BATFORCE 0 0 1`, 20 ações, 4 turnos, média de 5 execuções):
  - **Com painel:** 220 quadros (55,0 quadros/turno, `ms=24046`, `fps=9.1`), tempo médio de execução 189,8 ms (~0,86 ms/quadro incluindo carregamento).
  - **Sem painel:** 220 quadros (55,0 quadros/turno, `ms=24046`, `fps=9.1`), tempo médio de execução 227,0 ms (~1,03 ms/quadro incluindo carregamento).
  - **Delta:** +0 quadros/turno (limite CP7: <= +1 quadro/turno); custo de desenho do painel dentro do ruído de execução no PC.
- Capturas do simulador: [item EN](img/painel-10g/en-after-item.png), [item PT](img/painel-10g/pt-after-item.png), [habilidade EN](img/painel-10g/en-passive.png), [habilidade PT](img/painel-10g/pt-passive.png).

## Bancada

- [ ] Conferir a leitura do HP e dos indicadores com três Pokémon por lado.
- [ ] Conferir a revelação antes e depois do evento, em EN e PT.
- [ ] Medir o tempo de desenho com e sem o painel, para o mesmo replay e velocidade. Comparar os quadros por turno e registrar plataforma e unidade da medição.

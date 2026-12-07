# Placa — Fase 10.H (arte de Rotas, Ginásio de Pedra e Lazer)

**Estado:** H.3 integrada e conferida no simulador. **Nada foi gravado na placa.** H.4 (aprovação do dono) pendente.

## O que mudou
- Ícones, faixas, marcadores, poses e confete: na flash (`fase10_art.h`, gerado por `tools/gen_fase10_art.py`), a 2×.
- Três fundos (Kanto, Lazer, arena de Pedra): na SD, `tools/sdcard/mons/fight8.bin`, `fight9.bin`, `fight10.bin`
  (TPFB 240×240, ampliação 2× sem perda). Sem o arquivo, fica o fundo de antes.
- Envio para a placa: `python tools/send_sd.py tools/sdcard/mons/fight8.bin tools/sdcard/mons/fight9.bin tools/sdcard/mons/fight10.bin`

## Medições
- Flash: 2.263.547 B (71%) antes → 2.335.587 B (74%) depois, +72.040 B. RAM estática: 91.932 → 91.924 B (28%).
- Testes de PC: 947, 944 passaram, 0 falhas, 1 pulado, 1 falha conhecida de demonstração.
- PSRAM (estimativa, não medida): nenhuma alocação nova; os fundos reutilizam o buffer de 57,6 KB das lutas.
- Tempo de desenho e PSRAM livre no aparelho: **não medidos**.

## Conferir na placa (H.4)
Capturas do simulador em `img/arte-10h/`.
- [ ] Rotas: lista de regiões (marcadores, energia, botão de time) e lista de Kanto (fundo, faixas, ícones).
- [ ] Rota bloqueada (cadeado, time abaixo do nível 20) — sem captura.
- [ ] Lazer: lista; selo de falta de energia — sem captura.
- [ ] Resultado do Safari e do Quiz (confete, 4 × 140 ms) — Quiz sem captura.
- [ ] Ginásio de Pedra (Kanto): entrada, replay com as três poses, emblema na lista e na vitória (sem captura destes dois).
- [ ] Sem os três `.bin` na SD, as telas continuam legíveis.

## Limites
- Ícones ficam na flash: não há como faltarem, por isso o desenho por código antigo deles foi removido.
- O nó de item da trilha não tem arte e continua como losango; rota de neve não tem arte de terreno.
- O fundo de Kanto vale só para a lista de rotas de Kanto.

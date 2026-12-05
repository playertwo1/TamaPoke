# Placa — Fase 9.B (bônus de coleção)

Capturas do simulador: `docs/battle/img/colecao-9b/` (script `sim/scripts/colecao-9b.txt`). Números: [EQUILIBRIO-9-B](EQUILIBRIO-9-B.md).

## O que mudou
- `collection.h`: conta, por tipo principal, os da fazenda com nível ≥ 10; 3/6/9/12 → +1/+2/+3,5/+5 % em HP, Atq, Def, AtqEsp, DefEsp, Vel; bicho de dois tipos usa o maior bônus.
- Vale para o parceiro e os 2 da fazenda em ginásios, Copa e Rotas (campo `Athlete.col`, sem campo no save).
- Fazenda: botão **TIPOS** (embaixo à esquerda) abre a página com os 18 tipos, barra (marcas em 3/6/9/12) e bônus atual. Tocar no topo ou deslizar volta.
- Ficha de status: linha "Collection +x.x%" (os atributos mostrados já levam o bônus).

## Roteiro na placa
1. Fazenda → TIPOS: barras e bônus batem com os Pokémon que você tem (nível ≥ 10).
2. Ficha de um Pokémon de um tipo com ≥ 3 na fazenda: linha de bônus e atributos um pouco maiores.
3. Soltar um do tipo abaixo do degrau: o bônus some.

## Não provado na placa
Toque do botão TIPOS, desenho da página (tempo), posição da linha na ficha com objeto segurado (vai no canto superior esquerdo).

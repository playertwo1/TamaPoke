# Progressão das 9 regiões (2026-12-11)

Pedido do dono: XP rápido demais (Nv40 com poucas lutas) e líderes impossíveis (preso no 2º ginásio).

## Causa
- Vitória pagava `3n²/2` e o nível custa `~3n²`: meio nível por vitória em qualquer nível. Ginásio pagava o dobro, sem limite por nível.
- Líder = média do time + nº do ginásio: treinar nunca ajudava. A calibração usava só times totalmente evoluídos.

## Regra nova
- **XP** (`xp.h`): `9 × nível do rival` por Pokémon na vitória, ~`n/3` vitórias por nível; derrota 20 %; líder de rota, ginásio e liga ×2.
- **Ginásio/liga repetidos** pagam como rota; time mais de 5 níveis acima do líder perde 10 % por nível, mínimo 10 %.
- **Líderes** (`progress.h`, `PROG_LEVEL`): nível e treino fixos. No ginásio os dois primeiros ficam 2 e 1 abaixo do último.
- A **revanche por passos** continua acompanhando o time, nunca abaixo do nível fixo. As rotas continuam acompanhando o time.
- O save não muda: ninguém perde nível.

## Medição
`test/sim_progress.cpp` (`sim_progress v`): times comuns sorteados, na forma que teriam no nível. Em Kanto, o time ~4 níveis acima do líder ganha 52–93 % e 5 níveis abaixo disso 4–37 %. Os mais duros são Raihan (Galar G8, 18 %) e Kofu e Ryme (Paldea G4 e G6, 28–29 %) para time sorteado.
Semana de rota automática (12 lutas/dia): Nv10 → Nv21 (antes Nv32).
Capturas: `img/progressao/`.

## Status base e IVs (pedido de 2026-12-11)
- **Status base:** os 1025 Pokémon de `battle_data.h` foram comparados com `pokemon_stats.csv` da PokeAPI: nenhuma diferença.
- **IVs:** o jogo usa genes de 90 a 110 (% do status base) no lugar de IVs de 0 a 31. Num status base 100 no Nv100 a faixa é de 40 pontos; com IVs, 31. Mantido, para não mexer nas fichas salvas. A página da Bulbapedia recusou leitura automática (403).

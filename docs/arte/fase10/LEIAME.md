# Arte da Fase 10

| Conjunto | Conteúdo |
|---|---|
| [Rotas](rotas/LEIAME.md) | Seis terrenos e faixas, nove marcadores de encontro, cadeado, energia, seletor de time e fundo de Kanto. |
| [Ginásios](ginasios/LEIAME.md) | Piloto Pedra com busto, três poses, emblema, tipo e arena. |
| [Lazer](lazer/LEIAME.md) | Quatro atividades, selo de indisponibilidade, resultado animado e fundo do parque. |

- [Manifesto](manifesto.json) com dimensão, ponto de ancoragem, duração, licença de uso e paleta RGB565/RGB888. O resultado tem quatro quadros de 140 ms, total de 560 ms. As três poses do líder compartilham a linha dos pés e são acionadas por estado.
- [Estudo 1×](estudo_1x.png) e [estudo 3×](estudo_3x.png) com três cartões, ícones de Lazer e tiras de poses e confetes.
- Execute `python tools/arte_fase10.py` para gerar as imagens a partir dos desenhos do script e dos mestres indexados versionados em `fontes/`. Execute `python tools/arte_fase10.py --validar` para conferir formato, dimensões, paleta, alfa e pixels.

## Direção de arte

- **Kanto.** Serra arborizada, escarpas e uma baía com ilha vulcânica nas bordas de uma superfície creme para a lista. Referências de geografia e atmosfera: [PokeDB](https://pokedb.org/locations/kanto/) e [Pokémon Mythology](https://pokemythology.net/conteudo/informacoes/mapas/kanto.htm).
- **Lazer.** Parque florido com piquenique à esquerda, lago com vitórias-régias à direita e uma área de baixa informação para a grade.
- **Pedra.** Treinador original em três quartos, com jaqueta verde-musgo, gola creme e emblema mineral. O busto e as poses usam a mesma referência de corpo inteiro. Arena de pedreira com lajes nas laterais e piso de combate claro.

Os fundos e o mestre do líder foram criados com o gerador de imagens integrado e normalizados em paletas selecionadas para o projeto, sem dithering. Ícones, faixas, arena, poses e efeito foram desenhados com primitivas de pixel art e exportados pelo script.

## Pontos para revisar na captura do dispositivo

- A arte dos fundos se concentra nas bordas. A área efetivamente visível depende do recorte circular e de onde os cartões ficam no firmware.
- Em 8×8, o marcador de treinador no estado feito tem um tique curto. A silhueta triangular é a pista principal.
- Nas poses do líder, a ação é comunicada pelos braços. A expressão facial e o apoio dos pés permanecem estáveis.

A integração F10-H.3 e a aprovação em dispositivo F10-H.4 ficam pendentes.

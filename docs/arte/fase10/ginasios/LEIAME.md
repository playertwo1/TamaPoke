# Ginásios · Fase 10

PNG indexado. Âncoras em pixels a partir do canto superior esquerdo.
Fonte e licença de uso dos arquivos: Criação própria para o TamaPoke.
A folha histórica do ginásio de Pedra mostra as peças em 3×, com vizinho mais próximo.

| Arquivo | Dimensão | Uso | Âncora | RGB565 / RGB888 |
|---|---|---|---|---|
| `lider_pedra_busto.png` | 48×48 | Arte do treinador de Pedra | (24, 47) | `0x2927` / `#282638`, `0x41EA` / `#423D56`, `0x4AA7` / `#4D543B`, `0x6B8A` / `#6A7050`, `0x69E6` / `#6C3D36`, `0x8A47` / `#884A3D`, `0x8C8C` / `#899266`, `0xA348` / `#A16B46`, `0xC409` / `#C0804C`, `0xCD92` / `#CAB192`, `0xCBCB` / `#CC7858`, `0xED07` / `#E8A23C`, `0xFEF6` / `#F8DCB3`, `0xFD90` / `#FAB180` |
| `emblema_pedra.png` | 16×16 | Recompensa do ginásio | (8, 8) | `0x2A2B` / `#29465C`, `0x4CD7` / `#4C98B8`, `0xDE97` / `#D8D2BD`, `0xED07` / `#E8A23C`, `0xF77C` / `#F2EFE1`, `0xFF8F` / `#FFF078` |
| `tipo_pedra.png` | 12×12 | Indicador do tipo Pedra | (6, 6) | `0x2A2B` / `#29465C`, `0x4CD7` / `#4C98B8`, `0xDE97` / `#D8D2BD`, `0xF77C` / `#F2EFE1` |
| `arena_pedra.png` | 480×480 | Cenário de entrada e replay | (0, 0) | `0x942F` / `#94867E`, `0xA4D2` / `#A69A91`, `0xB531` / `#B5A48E`, `0xB553` / `#B5A89B`, `0xC592` / `#C5B397`, `0xC5D4` / `#C5B9A6`, `0xD615` / `#D2C3A9`, `0xDE77` / `#D9CFBD`, `0xDEB9` / `#DFD7CA`, `0xE696` / `#E0D2B6`, `0xEF18` / `#ECE0C5` |
| `lider_pedra_idle.png` | 48×48 | Arte do treinador de Pedra | (24, 46) | `0x2927` / `#282638`, `0x41EA` / `#423D56`, `0x4AA7` / `#4D543B`, `0x6B8A` / `#6A7050`, `0x69E6` / `#6C3D36`, `0x8A47` / `#884A3D`, `0x8C8C` / `#899266`, `0xA348` / `#A16B46`, `0xC409` / `#C0804C`, `0xCD92` / `#CAB192`, `0xCBCB` / `#CC7858`, `0xED07` / `#E8A23C`, `0xFEF6` / `#F8DCB3`, `0xFD90` / `#FAB180` |
| `lider_pedra_ataque.png` | 48×48 | Arte do treinador de Pedra | (24, 46) | `0x2927` / `#282638`, `0x41EA` / `#423D56`, `0x4AA7` / `#4D543B`, `0x6B8A` / `#6A7050`, `0x69E6` / `#6C3D36`, `0x8A47` / `#884A3D`, `0x8C8C` / `#899266`, `0xA348` / `#A16B46`, `0xC409` / `#C0804C`, `0xCD92` / `#CAB192`, `0xCBCB` / `#CC7858`, `0xED07` / `#E8A23C`, `0xFEF6` / `#F8DCB3`, `0xFD90` / `#FAB180` |
| `lider_pedra_dano.png` | 48×48 | Arte do treinador de Pedra | (24, 46) | `0x2927` / `#282638`, `0x41EA` / `#423D56`, `0x4AA7` / `#4D543B`, `0x6B8A` / `#6A7050`, `0x69E6` / `#6C3D36`, `0x8A47` / `#884A3D`, `0x8C8C` / `#899266`, `0xA348` / `#A16B46`, `0xC409` / `#C0804C`, `0xCD92` / `#CAB192`, `0xCBCB` / `#CC7858`, `0xED07` / `#E8A23C`, `0xFEF6` / `#F8DCB3`, `0xFD90` / `#FAB180` |

## Líderes originais

Os 17 líderes usam arte original gerada por ImageGen e normalizada para a grade do jogo.
Os bustos e as poses de espera, ataque e dano usam 48×48 pixels. As poses de corpo
inteiro compartilham a paleta do personagem e a âncora (24, 46). Os emblemas
usam 16×16 pixels. Os PNGs de jogo têm alfa binário e até 16 entradas na paleta,
incluindo a transparência.

- [Folha de Kanto](folha_kanto.png)
- [Folha dos demais tipos](folha_tipos_restantes.png)
- [Manifesto de dimensões, âncoras e paletas](../manifesto.json)

Os atlas `fontes/atlas_<tipo>.png` guardam os quatro quadros em tamanho nativo na
linha superior, na ordem busto, espera, ataque e dano. O emblema fica no canto
inferior esquerdo. Na raiz do projeto, execute `python tools/arte_fase10.py --gerar-ginasios`
para exportar os líderes, emblemas e folhas.

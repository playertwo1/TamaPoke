# Fundos de batalha — TamaPoke

PNG indexados opacos, 240×240 px, sem suavização; o jogo amplia 2× para 480×480. Cada fundo tem no máximo 16 cores na tabela PLTE. A folha mostra os cenários ampliados exatamente 3× por nearest-neighbor.

| Arquivo | Cores RGB565 / RGB888 |
|---|---|
| `fundo_bosque.png` | `0x2A2B` / `#29465C`, `0x5429` / `#57854A`, `0x5C69` / `#5C8F4C`, `0x6D0B` / `#6FA05B`, `0x9DEF` / `#9ABF78`, `0xAE74` / `#ABCFA0`, `0xB694` / `#B4D3A0`, `0xC6D5` / `#C1DAAD`, `0xCF17` / `#CFE1B9`, `0xD737` / `#D4E4BE`, `0xDF58` / `#DCE8C6`, `0xEF99` / `#EAF0C9` |
| `fundo_copa.png` | `0x2A2B` / `#29465C`, `0xACD8` / `#A89BC4`, `0xCDFB` / `#C9BCDF`, `0xDE7D` / `#D9CCE9`, `0xDE7D` / `#DCCFEA`, `0xE5C7` / `#E3B93C`, `0xEEFE` / `#E8DFF0`, `0xEF3E` / `#EDE4F4`, `0xF75E` / `#F1E9F7`, `0xF77F` / `#F5EFF8`, `0xFFFF` / `#FFFFFF` |
| `fundo_ginasio.png` | `0x9C2C` / `#9C8460`, `0xB4CE` / `#B59B72`, `0xCD91` / `#C8B28C`, `0xD634` / `#D7C5A2`, `0xDE76` / `#D9CDB5`, `0xE6B7` / `#E5D6B8`, `0xEF19` / `#EBE1CC`, `0xEF3A` / `#EFE6D2`, `0xF75B` / `#F4EBD8` |
| `fundo_montana.png` | `0x2A2B` / `#29465C`, `0xA515` / `#A3A3A8`, `0xB61B` / `#B7C3D8`, `0xBE3A` / `#BDC7D6`, `0xCE7A` / `#C8CDD3`, `0xD6DC` / `#D3D9E2`, `0xD6DC` / `#D5DBE7`, `0xDF1D` / `#DBE0EA`, `0xE73D` / `#E4E7EE`, `0xEF9E` / `#EEF1F4` |
| `fundo_nieve.png` | `0x2A2B` / `#29465C`, `0xA637` / `#A6C6BC`, `0xCEDD` / `#C9D9EA`, `0xDF3E` / `#D8E6F4`, `0xEFBF` / `#EDF4FB`, `0xF7BF` / `#F2F7FC`, `0xF7BF` / `#F2F7FD`, `0xFFDF` / `#F8FBFF`, `0xFFFF` / `#FFFFFF` |
| `fundo_playa.png` | `0x2A2B` / `#29465C`, `0x7D4D` / `#79A96C`, `0x8E3A` / `#8FC5D4`, `0x9EBE` / `#98D4F0`, `0xB6FC` / `#B3DDE0`, `0xCDAF` / `#CDB77A`, `0xE75A` / `#E2EAD6`, `0xEEB3` / `#EAD79B`, `0xF758` / `#F4E8C2`, `0xF779` / `#F4EFCF`, `0xFFFF` / `#FFFFFF` |
| `fundo_pradera.png` | `0x2A2B` / `#29465C`, `0x7D6A` / `#7EAF52`, `0x85CB` / `#86B95A`, `0x9E4D` / `#9BCB6B`, `0xAEDE` / `#A8D8F0`, `0xC6D0` / `#C5D987`, `0xDF7C` / `#DAEEE0`, `0xE79B` / `#E6F3DC`, `0xF734` / `#F3E6A6`, `0xFFFF` / `#FFFFFF` |
| `fundo_volcan.png` | `0x2A2B` / `#29465C`, `0xB34A` / `#B06B50`, `0xDCCF` / `#D89A7A`, `0xE3C7` / `#E0793C`, `0xE5D3` / `#E7B99A`, `0xEE14` / `#E9C3A3`, `0xEDB1` / `#EDB48C`, `0xF651` / `#F4C98D`, `0xF6B6` / `#F4D5B2`, `0xF6F7` / `#F6DDBB` |

## Composição

Horizonte em y=125 (y=250 na tela final). Sem plataformas, sprites ou texto. As três colunas centrais de combate ficam calmas; detalhes concentrados nas bordas, nos intervalos entre colunas e perto do horizonte. Contornos azul-marinho aparecem apenas em objetos.

Paletas-base segundo o briefing e `battle_bg.h`; estilo dos detalhes de chão conferido em `gyms_bg.ino`.

# Prompt para o Codex: arte F11-A — 60 efeitos de ataque estilo Pokémon FireRed

Só o Codex desenha (D11). Criação própria em pixel art GBA/FireRed (sem reaproveitar sprites de ROM). Trabalhe na branch atual (`fase11-a-efeitos-firered`) tocando **somente** em `docs/arte/fase11/vfx/` e `tools/arte_fase11_vfx.py` (nunca mexa em `.h`, `.ino`, `.cpp` ou `test/`).

## Contrato técnico obrigatório (para o empacotador `VFX1` em `tools/export_vfx_sd.py`)
- **Quantidade exata:** 60 efeitos (`00` a `59`) × 4 quadros (`_f0`, `_f1`, `_f2`, `_f3`) = **240 PNGs**.
- **Nomes exatos:** `docs/arte/fase11/vfx/vfx_<id:02d>_f<0..3>.png` (ex.: `vfx_00_f0.png` até `vfx_59_f3.png`).
- **Dimensão:** `32×32` px exatos (desenhados a 2× = `64×64` sobre o Pokémon no replay 480×480).
- **Formato:** PNG indexado (modo `P`), alfa binário (índice `0` = transparente via `transparency=0`), **sem anti-aliasing**, **≤ 15 cores opacas por efeito**, e **os 4 quadros `_f0.._f3` de cada efeito devem usar exatamente a mesma paleta de até 16 entradas** (índice 0 transparente + até 15 cores opacas).
- **Estilo visual GBA/FireRed:** contorno escuro forte (`#182030` ou tom mais escuro do tipo), núcleos luminosos/brancos nos picos de energia, formas e silhuetas muito distintas entre tipos e entre Físico/Especial/Estado (legíveis mesmo a 1× sobre fundo claro ou escuro da arena).
- **Progressão dos 4 quadros:**
  - **Impacto (`00..17`, `49`, `54`, `55`, `58`, `59`):** `_f0` início/surgir → `_f1` pico intenso → `_f2` expansão/estilhaços → `_f3` dissipação.
  - **Projétil (`18..35`, `48`, `50..53`, `56`, `57`):** `_f0`, `_f1`, `_f2` = projétil/feixe animado em voo (orientado de baixo para cima / diagonal) → `_f3` = estouro de impacto no alvo.
  - **Aura (`36..47`):** `_f0.._f3` = pulso/partículas envolvendo o Pokémon com centro relativamente aberto para não cobrir o rosto do Pokémon.

## Catálogo fechado dos 60 efeitos
### Físico — Impacto sobre o alvo (`00..17`)
- `00` Normal: estrela de impacto branco/amarelo com faíscas
- `01` Fogo: garra/soco de chamas explodindo (laranja/amarelo/vermelho)
- `02` Água: respingo/onda de impacto azul-ciano com gotas brancas
- `03` Planta: chicote/corte de cipó com folhas verdes voando
- `04` Elétrico: choque em X com raios amarelos e centro branco
- `05` Gelo: cristal azul-gelo se partindo em estilhaços ciano
- `06` Lutador: impacto de punho/onda de choque vermelho-laranja concêntrica
- `07` Veneno: ferrão/borrifo tóxico roxo-magenta com gotículas
- `08` Terra: fissura de solo com torrões e poeira marrom-ocre
- `09` Voador: corte duplo de vento/asa branco-ciano em arco
- `10` Psíquico: corte/pulso magenta-lilás com brilhos
- `11` Inseto: corte em X verde-lima afiado estilo X-Scissor
- `12` Pedra: rocha cinza-marrom rachando em pedregulhos
- `13` Fantasma: garra espectral roxo-índigo com rastro sombrio
- `14` Dragão: garra dracônica turquesa-carmesim em diagonal
- `15` Sombrio: mordida de presas escuras com clarão vermelho-roxo
- `16` Aço: lâmina/faísca metálica prateada-azul brilhante
- `17` Fada: estouro de estrelas e faíscas rosa-dourado

### Especial — Projétil do atacante ao alvo (`18..35`)
- `18` Normal: esfera/feixe de energia branco-amarelo
- `19` Fogo: bola de fogo com cauda flamejante
- `20` Água: jato pressurizado com anéis de espuma e bolhas
- `21` Planta: esfera de energia verde com pétalas/folhas
- `22` Elétrico: esfera elétrica com arcos ziguezague amarelos
- `23` Gelo: cristal/lança gélida com rastro de flocos
- `24` Lutador: esfera de aura azul-ciano vibrante (Aura Sphere)
- `25` Veneno: bomba/gota de lodo tóxico roxo borbulhante
- `26` Terra: projétil de lama/areia em redemoinho marrom-dourado
- `27` Voador: lâmina/foice de ar crescente branco-azul
- `28` Psíquico: feixe/anéis psicodélicos magenta-ciano (Psybeam)
- `29` Inseto: ondas sonoras/zumbido verde-amarelo em arco
- `30` Pedra: gemas/cristais luminosos dourado-rocha (Power Gem)
- `31` Fantasma: chama espectral azul-roxa com cauda ondulante
- `32` Dragão: sopro/pulso dracônico azul-púrpura flamejante
- `33` Sombrio: onda de anéis negros com borda roxa/carmesim
- `34` Aço: feixe metálico prateado com faíscas brancas (Flash Cannon)
- `35` Fada: esfera lunar rosa-dourada com brilhos estelares (Moonblast)

### Estado / Suporte / Clima / Terreno — Aura (`36..47`)
- `36` Cura (`VFX_HEAL`): partículas verdes/brancas e cruzes suaves subindo
- `37` Buff (`VFX_BUFF`): setas/espiral vermelho-dourada subindo
- `38` Debuff (`VFX_DEBUFF`): setas/ondas azul-roxo descendo
- `39` Escudo (`VFX_SHIELD`): cúpula/hexágonos ciano translúcidos (Protect/Reflect)
- `40` Campo de Velocidade (`VFX_SPEED_FIELD`): rajadas/grade ciano-roxo (Tailwind/Trick Room)
- `41` Veneno (`VFX_ST_POISON`): bolhas tóxicas roxas subindo
- `42` Queimadura (`VFX_ST_BURN`): brasas e línguas de fogo curtas ao redor
- `43` Paralisia (`VFX_ST_PARALYZE`): faíscas elétricas amarelas estalando
- `44` Sono (`VFX_ST_SLEEP`): bolhas e "Z" lilás-ciano flutuando
- `45` Congelamento (`VFX_ST_FREEZE`): bloco/cristais translúcidos de gelo
- `46` Clima (`VFX_WEATHER`): vórtice de gotas/raios de sol/flocos
- `47` Terreno (`VFX_TERRAIN`): anel/onda luminosa no chão sob o Pokémon

### Golpes famosos dedicados estilo FireRed (`48..59`)
- `48` Lança-Chamas / Rajada de Fogo (`projétil`): língua de fogo intensa núcleo branco→amarelo→vermelho
- `49` Raio / Trovão (`impacto`): coluna de relâmpago vertical + clarão e faíscas
- `50` Hidrobomba / Surf (`projétil`): torrente/onda azul-ciano larga com espuma branca
- `51` Raio de Gelo / Nevasca (`projétil`): feixe glacial ciano-branco com cristais pontiagudos
- `52` Raio Solar (`projétil`): feixe solar dourado-esmeralda denso com núcleo branco
- `53` Folha Navalha (`projétil`): leque giratório de 3–4 folhas cortantes brilhantes
- `54` Terremoto (`impacto`): fissura profunda com 3 placas de rocha irrompendo para cima
- `55` Psíquico (`impacto`): anéis psíquicos concêntricos magenta/ciano vibrantes
- `56` Hiper Raio (`projétil`): feixe energético massivo laranja-dourado com núcleo branco
- `57` Bola Sombria / Pulso Sombrio (`projétil`): orbe negro-roxo com espirais sombrias
- `58` Deslizamento de Pedras (`impacto`): 3–4 pedregulhos caindo e estilhaçando
- `59` Meteoro do Dragão / Garra do Dragão (`impacto`): meteoro carmesim-dourado explodindo em ondas dracônicas

## Entregáveis
1. `tools/arte_fase11_vfx.py` (Python 3 + Pillow): gera os 240 PNGs, `docs/arte/fase11/vfx/folha.png` (grade com rótulos `00..59`, 4 quadros por linha em 2× nearest-neighbor), `docs/arte/fase11/vfx/LEIAME.md` e possui `--validar` conferindo: 240 arquivos presentes, modo `P`, `32×32`, `transparency == 0`, ≤ 16 cores na paleta e paleta idêntica nos 4 quadros de cada efeito.
2. Rodar `python tools/arte_fase11_vfx.py` e `python tools/arte_fase11_vfx.py --validar` com **0 erros**.

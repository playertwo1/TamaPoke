# Golpes escolhidos para a batalha (curadoria automatica)

Gerado por `tools/curate_moves.py` a partir do CSV do PokeAPI. Lista para revisao humana: o criterio e automatico, o dono decide o que muda.

Regra: golpes de dano com poder numerico, alvo unico, sem acerto multiplo, sem OHKO e sem dois turnos/recarga/recuo/desmaio/prisao (os golpes fortes com recarga e os terrenos de campo entram a parte, ver o fim da lista); pontuacao = especies (<=1025) que aprendem o golpe por nivel. Cobertura por tipo (melhor de cada categoria x faixa de poder fraco/medio/forte), apoio fixo por grupo, complemento ate o total.

Total: **162 golpes**

## Por tipo (dano)

### Normal (normal)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 1 | Pound | normal | physical | 40 | 100 | 87 | complemento |
| 10 | Scratch | normal | physical | 40 | 100 | 100 | complemento |
| 21 | Slam | normal | physical | 80 | 75 | 73 | complemento |
| 23 | Stomp | normal | physical | 65 | 100 | 51 | complemento |
| 29 | Headbutt | normal | physical | 70 | 100 | 118 | complemento |
| 33 | Tackle | normal | physical | 40 | 100 | 468 | tipo-faixa |
| 34 | Body Slam | normal | physical | 85 | 100 | 67 | tipo-faixa |
| 98 | Quick Attack | normal | physical | 40 | 100 | 147 | apoio:prioridade |
| 161 | Tri Attack | normal | special | 80 | 100 | 22 | tipo-faixa |
| 163 | Slash | normal | physical | 70 | 100 | 125 | tipo-faixa |
| 252 | Fake Out | normal | physical | 40 | 100 | 37 | apoio:fixo |
| 497 | Echoed Voice | normal | special | 40 | 100 | 31 | tipo-faixa |
| 586 | Boomburst | normal | special | 140 | 100 | 10 | tipo-faixa |

### Lutador (fighting)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 249 | Rock Smash | fighting | physical | 40 | 100 | 50 | tipo-faixa |
| 276 | Superpower | fighting | physical | 120 | 100 | 47 | complemento |
| 280 | Brick Break | fighting | physical | 75 | 100 | 33 | tipo-faixa |
| 370 | Close Combat | fighting | physical | 120 | 100 | 62 | tipo-faixa |
| 396 | Aura Sphere | fighting | special | 80 | - | 22 | tipo-faixa |
| 410 | Vacuum Wave | fighting | special | 40 | 100 | 5 | tipo-faixa |
| 411 | Focus Blast | fighting | special | 120 | 70 | 8 | tipo-faixa |

### Voador (flying)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 16 | Gust | flying | special | 40 | 100 | 56 | tipo-faixa |
| 17 | Wing Attack | flying | physical | 60 | 100 | 53 | complemento |
| 64 | Peck | flying | physical | 35 | 100 | 75 | tipo-faixa |
| 332 | Aerial Ace | flying | physical | 60 | - | 64 | tipo-faixa |
| 403 | Air Slash | flying | special | 75 | 95 | 97 | tipo-faixa |
| 542 | Hurricane | flying | special | 110 | 70 | 27 | tipo-faixa |
| 620 | Dragon Ascent | flying | physical | 120 | 100 | 1 | tipo-faixa |

### Veneno (poison)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 40 | Poison Sting | poison | physical | 15 | 100 | 44 | tipo-faixa |
| 398 | Poison Jab | poison | physical | 80 | 100 | 56 | tipo-faixa |
| 441 | Gunk Shot | poison | physical | 120 | 80 | 18 | tipo-faixa |
| 474 | Venoshock | poison | special | 65 | 100 | 35 | tipo-faixa |
| 482 | Sludge Wave | poison | special | 95 | 100 | 29 | tipo-faixa |
| 491 | Acid Spray | poison | special | 40 | 100 | 32 | tipo-faixa |

### Terra (ground)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 89 | Earthquake | ground | physical | 100 | 100 | 63 | tipo-faixa |
| 189 | Mud-Slap | ground | special | 20 | 100 | 74 | tipo-faixa |
| 341 | Mud Shot | ground | special | 55 | 95 | 52 | tipo-faixa |
| 414 | Earth Power | ground | special | 90 | 100 | 54 | tipo-faixa |
| 523 | Bulldoze | ground | physical | 60 | 100 | 76 | tipo-faixa |

### Pedra (rock)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 88 | Rock Throw | rock | physical | 50 | 90 | 62 | complemento |
| 205 | Rollout | rock | physical | 30 | 90 | 87 | tipo-faixa |
| 246 | Ancient Power | rock | special | 60 | 100 | 88 | tipo-faixa |
| 317 | Rock Tomb | rock | physical | 60 | 95 | 25 | tipo-faixa |
| 444 | Stone Edge | rock | physical | 100 | 80 | 45 | tipo-faixa |

### Inseto (bug)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 210 | Fury Cutter | bug | physical | 40 | 95 | 46 | tipo-faixa |
| 224 | Megahorn | bug | physical | 120 | 85 | 30 | tipo-faixa |
| 318 | Silver Wind | bug | special | 60 | 100 | 21 | tipo-faixa |
| 405 | Bug Buzz | bug | special | 90 | 100 | 46 | tipo-faixa |
| 450 | Bug Bite | bug | physical | 60 | 100 | 57 | tipo-faixa |

### Fantasma (ghost)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 247 | Shadow Ball | ghost | special | 80 | 100 | 48 | tipo-faixa |
| 310 | Astonish | ghost | physical | 30 | 100 | 117 | tipo-faixa |
| 421 | Shadow Claw | ghost | physical | 70 | 100 | 18 | tipo-faixa |
| 712 | Spectral Thief | ghost | physical | 90 | 100 | 1 | tipo-faixa |
| 714 | Moongeist Beam | ghost | special | 100 | 100 | 1 | tipo-faixa |

### Aço (steel)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 231 | Iron Tail | steel | physical | 100 | 75 | 22 | tipo-faixa |
| 232 | Metal Claw | steel | physical | 50 | 95 | 55 | tipo-faixa |
| 430 | Flash Cannon | steel | special | 80 | 100 | 29 | tipo-faixa |
| 442 | Iron Head | steel | physical | 80 | 100 | 48 | tipo-faixa |
| 911 | Tachyon Cutter | steel | special | 50 | 0 | 1 | tipo-faixa |

### Fogo (fire)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 52 | Ember | fire | special | 40 | 100 | 77 | tipo-faixa |
| 53 | Flamethrower | fire | special | 90 | 100 | 61 | tipo-faixa |
| 299 | Blaze Kick | fire | physical | 85 | 90 | 3 | tipo-faixa |
| 424 | Fire Fang | fire | physical | 65 | 95 | 38 | tipo-faixa |
| 481 | Flame Burst | fire | special | 70 | 100 | 23 | tipo-faixa |
| 488 | Flame Charge | fire | physical | 50 | 100 | 36 | tipo-faixa |

### Água (water)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 55 | Water Gun | water | special | 40 | 100 | 142 | tipo-faixa |
| 56 | Hydro Pump | water | special | 110 | 80 | 100 | tipo-faixa |
| 61 | Bubble Beam | water | special | 65 | 100 | 79 | complemento |
| 352 | Water Pulse | water | special | 60 | 100 | 86 | tipo-faixa |
| 362 | Brine | water | special | 65 | 100 | 47 | complemento |
| 401 | Aqua Tail | water | physical | 90 | 90 | 47 | tipo-faixa |
| 453 | Aqua Jet | water | physical | 40 | 100 | 52 | tipo-faixa |
| 534 | Razor Shell | water | physical | 75 | 95 | 13 | tipo-faixa |

### Planta (grass)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 71 | Absorb | grass | special | 20 | 100 | 92 | tipo-faixa |
| 72 | Mega Drain | grass | special | 40 | 100 | 70 | complemento |
| 202 | Giga Drain | grass | special | 75 | 100 | 66 | tipo-faixa |
| 345 | Magical Leaf | grass | special | 60 | - | 53 | complemento |
| 348 | Leaf Blade | grass | physical | 90 | 100 | 29 | tipo-faixa |
| 402 | Seed Bomb | grass | physical | 80 | 100 | 29 | tipo-faixa |
| 412 | Energy Ball | grass | special | 90 | 100 | 47 | tipo-faixa |
| 670 | Leafage | grass | physical | 40 | 100 | 29 | tipo-faixa |

### Elétrico (electric)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 84 | Thunder Shock | electric | special | 40 | 100 | 56 | tipo-faixa |
| 85 | Thunderbolt | electric | special | 90 | 100 | 32 | tipo-faixa |
| 209 | Spark | electric | physical | 65 | 100 | 55 | tipo-faixa |
| 435 | Discharge | electric | special | 80 | 100 | 68 | tipo-faixa |
| 609 | Nuzzle | electric | physical | 20 | 100 | 16 | tipo-faixa |
| 754 | Bolt Beak | electric | physical | 85 | 100 | 2 | tipo-faixa |

### Psíquico (psychic)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 60 | Psybeam | psychic | special | 65 | 100 | 93 | tipo-faixa |
| 93 | Confusion | psychic | special | 50 | 100 | 108 | tipo-faixa |
| 94 | Psychic | psychic | special | 90 | 100 | 89 | tipo-faixa |
| 428 | Zen Headbutt | psychic | physical | 80 | 90 | 68 | tipo-faixa |
| 706 | Psychic Fangs | psychic | physical | 85 | 100 | 2 | tipo-faixa |

### Gelo (ice)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 58 | Ice Beam | ice | special | 90 | 100 | 28 | tipo-faixa |
| 62 | Aurora Beam | ice | special | 65 | 100 | 18 | tipo-faixa |
| 420 | Ice Shard | ice | physical | 40 | 100 | 25 | tipo-faixa |
| 423 | Ice Fang | ice | physical | 65 | 95 | 35 | tipo-faixa |
| 556 | Icicle Crash | ice | physical | 85 | 90 | 21 | tipo-faixa |

### Dragão (dragon)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 225 | Dragon Breath | dragon | special | 60 | 100 | 53 | tipo-faixa |
| 337 | Dragon Claw | dragon | physical | 80 | 100 | 34 | tipo-faixa |
| 406 | Dragon Pulse | dragon | special | 85 | 100 | 51 | tipo-faixa |
| 407 | Dragon Rush | dragon | physical | 100 | 75 | 40 | tipo-faixa |

### Sombrio (dark)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 44 | Bite | dark | physical | 60 | 100 | 211 | tipo-faixa |
| 185 | Feint Attack | dark | physical | 60 | - | 69 | complemento |
| 228 | Pursuit | dark | physical | 40 | 100 | 64 | tipo-faixa |
| 242 | Crunch | dark | physical | 80 | 100 | 166 | complemento |
| 282 | Knock Off | dark | physical | 65 | 100 | 66 | complemento |
| 371 | Payback | dark | physical | 50 | 100 | 59 | complemento |
| 372 | Assurance | dark | physical | 60 | 100 | 65 | complemento |
| 389 | Sucker Punch | dark | physical | 70 | 100 | 83 | apoio:prioridade |
| 399 | Dark Pulse | dark | special | 80 | 100 | 39 | tipo-faixa |
| 400 | Night Slash | dark | physical | 70 | 100 | 62 | complemento |
| 492 | Foul Play | dark | physical | 95 | 100 | 26 | tipo-faixa |
| 539 | Night Daze | dark | special | 85 | 95 | 3 | tipo-faixa |
| 693 | Brutal Swing | dark | physical | 60 | 100 | 48 | complemento |
| 877 | Ruination | dark | special | 1 | 90 | 4 | tipo-faixa |

### Fada (fairy)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 577 | Draining Kiss | fairy | special | 50 | 100 | 53 | tipo-faixa |
| 583 | Play Rough | fairy | physical | 90 | 90 | 63 | tipo-faixa |
| 585 | Moonblast | fairy | special | 95 | 100 | 50 | tipo-faixa |
| 789 | Spirit Break | fairy | physical | 75 | 100 | 2 | tipo-faixa |
| 914 | Alluring Voice | fairy | special | 80 | 100 | 0 | tipo-faixa |

## Golpes fortes com recarga (8.12, D8)

Entram **depois** dos 150 golpes acima (indices 150 a 157 de `BMOVES`: os indices antigos, o save e `gyms_plans.h` nao mudam). Dano alto (poder do PokeAPI: 150, Prismatic Laser 160) e o Pokemon perde a acao do turno seguinte. Aprendem por nivel (PokeAPI) ou, os tres dos iniciais, por `tools/gen_moves.py`. Detalhe e regra da IA: `docs/battle/RECARGA-8-12.md`.

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 63 | Hyper Beam | normal | special | 150 | 90 | 48 | recarga |
| 416 | Giga Impact | normal | physical | 150 | 90 | 39 | recarga |
| 307 | Blast Burn | fire | special | 150 | 90 | 0 | recarga |
| 308 | Hydro Cannon | water | special | 150 | 90 | 0 | recarga |
| 338 | Frenzy Plant | grass | special | 150 | 90 | 0 | recarga |
| 459 | Roar of Time | dragon | special | 150 | 90 | 1 | recarga |
| 439 | Rock Wrecker | rock | physical | 150 | 90 | 3 | recarga |
| 711 | Prismatic Laser | psychic | special | 160 | 100 | 1 | recarga |

## Terrenos de campo (8.13, D9)

Entram **no fim** de `BMOVES` (indices 158 a 161, depois de recarga: nenhum indice anterior muda). Golpes de apoio fixo de campo por 5 turnos, coexistindo com o clima. Detalhe e regra da IA: `docs/battle/TERRENOS-8-13.md`.

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 604 | Electric Terrain | electric | status | - | - | 21 | apoio:terreno |
| 580 | Grassy Terrain | grass | status | - | - | 20 | apoio:terreno |
| 581 | Misty Terrain | fairy | status | - | - | 18 | apoio:terreno |
| 678 | Psychic Terrain | psychic | status | - | - | 6 | apoio:terreno |

## Apoio (status e utilitarios fixos)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 14 | Swords Dance | normal | status | - | - | 82 | apoio:fixo |
| 74 | Growth | normal | status | - | - | 74 | apoio:subir-proprio |
| 77 | Poison Powder | poison | status | - | 75 | 40 | apoio:status-veneno |
| 78 | Stun Spore | grass | status | - | 75 | 48 | apoio:status-paralisia |
| 79 | Sleep Powder | grass | status | - | 75 | 35 | apoio:status-sono |
| 86 | Thunder Wave | electric | status | - | 90 | 52 | apoio:status-paralisia |
| 92 | Toxic | poison | status | - | 90 | 62 | apoio:status-veneno |
| 95 | Hypnosis | psychic | status | - | 60 | 77 | apoio:status-sono |
| 97 | Agility | psychic | status | - | - | 140 | apoio:subir-proprio |
| 98 | Quick Attack | normal | physical | 40 | 100 | 147 | apoio:prioridade |
| 103 | Screech | normal | status | - | 85 | 135 | apoio:baixar-rival |
| 105 | Recover | normal | status | - | - | 60 | apoio:cura-propria |
| 115 | Reflect | psychic | status | - | - | 31 | apoio:fixo |
| 133 | Amnesia | psychic | status | - | - | 84 | apoio:subir-proprio |
| 182 | Protect | normal | status | - | - | 92 | apoio:proteger |
| 184 | Scary Face | normal | status | - | 100 | 118 | apoio:baixar-rival |
| 197 | Detect | fighting | status | - | - | 51 | apoio:proteger |
| 204 | Charm | fairy | status | - | 100 | 124 | apoio:baixar-rival |
| 240 | Rain Dance | water | status | - | - | 58 | apoio:clima |
| 241 | Sunny Day | fire | status | - | - | 33 | apoio:clima |
| 252 | Fake Out | normal | physical | 40 | 100 | 37 | apoio:fixo |
| 258 | Hail | ice | status | - | - | 21 | apoio:clima |
| 261 | Will-O-Wisp | fire | status | - | 85 | 28 | apoio:status-queimadura |
| 266 | Follow Me | normal | status | - | - | 9 | apoio:fixo |
| 269 | Taunt | dark | status | - | 100 | 81 | apoio:provocar-ajuda |
| 270 | Helping Hand | normal | status | - | - | 80 | apoio:provocar-ajuda |
| 312 | Aromatherapy | grass | status | - | - | 41 | apoio:cura-aliado |
| 355 | Roost | flying | status | - | - | 58 | apoio:cura-propria |
| 366 | Tailwind | flying | status | - | - | 38 | apoio:fixo |
| 389 | Sucker Punch | dark | physical | 70 | 100 | 83 | apoio:prioridade |
| 433 | Trick Room | psychic | status | - | - | 4 | apoio:fixo |
| 505 | Heal Pulse | psychic | status | - | - | 23 | apoio:fixo |
| 791 | Life Dew | water | status | - | - | 27 | apoio:cura-aliado |
| 811 | Coaching | fighting | status | - | - | 0 | apoio:fixo |
| 604 | Electric Terrain | electric | status | - | - | 21 | apoio:terreno |
| 580 | Grassy Terrain | grass | status | - | - | 20 | apoio:terreno |
| 581 | Misty Terrain | fairy | status | - | - | 18 | apoio:terreno |
| 678 | Psychic Terrain | psychic | status | - | - | 6 | apoio:terreno |

## Ficaram de fora com score alto (15 maiores nao escolhidos)

| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |
|---|---|---|---|---|---|---|---|
| 39 | Tail Whip | normal | status | - | 100 | 107 | nao-escolhido |
| 28 | Sand Attack | ground | status | - | 100 | 92 | nao-escolhido |
| 417 | Nasty Plot | dark | status | - | - | 73 | nao-escolhido |
| 347 | Calm Mind | psychic | status | - | - | 63 | nao-escolhido |
| 230 | Sweet Scent | normal | status | - | 100 | 57 | nao-escolhido |
| 235 | Synthesis | grass | status | - | - | 50 | nao-escolhido |
| 227 | Encore | normal | status | - | 100 | 48 | nao-escolhido |
| 468 | Hone Claws | dark | status | - | - | 47 | nao-escolhido |
| 319 | Metal Sound | steel | status | - | 85 | 46 | nao-escolhido |
| 437 | Leaf Storm | grass | special | 130 | 90 | 46 | nao-escolhido |
| 122 | Lick | ghost | physical | 30 | 100 | 45 | nao-escolhido |
| 364 | Feint | normal | physical | 30 | 100 | 45 | nao-escolhido |
| 506 | Hex | ghost | special | 65 | 100 | 45 | nao-escolhido |
| 526 | Work Up | normal | status | - | - | 45 | nao-escolhido |
| 108 | Smokescreen | normal | status | - | 100 | 44 | nao-escolhido |

## Pendencias e decisoes

- Todos os tipos de dano tem pelo menos 4 golpes.
- Nomes em portugues: `move_names.csv` nao traz pt-br para golpes; `name_pt` usa o nome em ingles.
- Alvo: conta `target_id` 9 (all-other-pokemon, ex.: Earthquake, Surf) como alvo unico em 1x1.
- Paralisia, sono, queimadura e veneno tem apoio; congelamento nao tem golpe de status na lista.
- Excluidos no filtro: acerto multiplo=27, alvo multiplo ou aleatorio=78, dois turnos/recarga/recuo/desmaio/prisao=58, sem poder numerico (fixo/OHKO/variavel)=78.


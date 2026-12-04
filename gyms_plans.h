#pragma once
// GENERADO por tools/gen_gyms.py (reglas en tools/gym_plans.py) - no editar.
// Equipos rivales explicitos (Fase 7.12a): de cada Pokemon de los 117 lideres, sus 4 golpes
// (indice de BMOVES + 1, como Athlete.moves y el save; 0 = hueco), la pasiva (passiveSel: efecto + 1,
// 0 = la de la especie), el objeto que lleva (HELD_*) y la baya (bits KIT_BERRY_*). battle_rival.h
// lo aplica al Athlete rival; sin datos (todo en 0) el juego usa el conjunto automatico (7.7).
#include <stdint.h>

struct RivalMon {
  uint8_t moves[4];
  uint8_t passive, held, kit;
};
// [region][0..7 gimnasios, 8..11 alto mando, 12 campeon][puesto del equipo]
constexpr int RIVAL_PLAN_LEAGUE = 8;
constexpr int RIVAL_PLAN_SLOTS = 13;

static const RivalMon RIVAL_PLANS[9][RIVAL_PLAN_SLOTS][3] = {
  {  // kanto
    {  // Brock: parede de Pedra com Colete Especial e Baga de Água
      { { 31, 9, 0, 0 }, 0, 2, 16 },  // 74 atacante
      { { 117, 92, 78, 31 }, 0, 1, 16 },  // 185 atacante
      { { 31, 56, 9, 39 }, 0, 9, 16 },  // 95 parede
    },
    {  // Misty: atacante de Água com Placa de Água e Baga de Planta
      { { 2, 0, 0, 0 }, 0, 2, 32 },  // 54 atacante
      { { 62, 9, 12, 0 }, 12, 1, 0 },  // 130 atacante
      { { 19, 18, 15, 119 }, 22, 5, 32 },  // 121 atacante
    },
    {  // Lt. Surge: atacante de Elétrico com Placa Elétrica
      { { 114, 9, 137, 39 }, 30, 2, 2 },  // 100 apoyo
      { { 53, 38, 29, 30 }, 30, 2, 2 },  // 25 apoyo
      { { 53, 38, 29, 28 }, 30, 7, 0 },  // 26 atacante
    },
    {  // Erika: atacante de Planta com Placa de Planta e Baga de Fogo
      { { 22, 25, 0, 0 }, 0, 6, 8 },  // 114 atacante
      { { 83, 94, 74, 24 }, 0, 2, 8 },  // 70 atacante
      { { 22, 94, 27, 0 }, 0, 6, 8 },  // 44 atacante
    },
    {  // Koga: suporte de Veneno com Sobras e Baga Antiestado
      { { 5, 22, 12, 36 }, 0, 3, 2 },  // 42 apoyo
      { { 9, 25, 0, 0 }, 0, 1, 8 },  // 49 atacante
      { { 94, 9, 11, 0 }, 0, 3, 2 },  // 110 apoyo
    },
    {  // Sabrina: atacante de Psíquico com Faixa Focal
      { { 108, 34, 36, 0 }, 0, 2, 0 },  // 93 atacante
      { { 18, 9, 34, 36 }, 22, 1, 0 },  // 122 atacante
      { { 35, 18, 34, 41 }, 0, 2, 0 },  // 64 atacante
    },
    {  // Blaine: atacante de Fogo com Placa de Fogo e Baga de Água
      { { 13, 38, 0, 0 }, 21, 3, 16 },  // 38 apoyo
      { { 48, 63, 7, 0 }, 22, 1, 16 },  // 112 atacante
      { { 13, 0, 0, 0 }, 30, 4, 16 },  // 126 atacante
    },
    {  // Giovanni: atacante de Terra com Faixa de Poder e Baga de Água
      { { 44, 12, 59, 36 }, 0, 3, 2 },  // 53 apoyo
      { { 32, 31, 9, 0 }, 0, 1, 16 },  // 76 atacante
      { { 48, 63, 7, 0 }, 22, 1, 16 },  // 112 atacante
    },
    {  // Lorelei: atacante de Gelo com Faixa de Poder e Baga de Fogo
      { { 20, 8, 0, 0 }, 24, 3, 32 },  // 87 parede
      { { 109, 15, 20, 0 }, 0, 3, 32 },  // 91 apoyo
      { { 1, 0, 0, 0 }, 0, 1, 8 },  // 124 atacante
    },
    {  // Bruno: atacante de Lutador com Faixa de Poder
      { { 31, 56, 9, 39 }, 0, 9, 16 },  // 95 parede
      { { 93, 65, 37, 0 }, 22, 1, 0 },  // 107 atacante
      { { 73, 74, 65, 128 }, 22, 1, 0 },  // 68 atacante
    },
    {  // Agatha: atacante de Fantasma com Faixa de Poder
      { { 5, 22, 12, 36 }, 0, 3, 2 },  // 42 apoyo
      { { 64, 95, 108, 34 }, 0, 2, 0 },  // 93 atacante
      { { 64, 95, 108, 34 }, 0, 1, 0 },  // 94 atacante
    },
    {  // Lance: atacante de Dragão com Faixa de Poder
      { { 62, 116, 12, 9 }, 12, 1, 0 },  // 130 atacante
      { { 102, 140, 9, 30 }, 0, 1, 0 },  // 148 atacante
      { { 102, 131, 99, 140 }, 0, 1, 0 },  // 149 atacante
    },
    {  // Blue: parede de Água com Colete Sólido e Baga de Planta
      { { 74, 9, 12, 95 }, 0, 3, 1 },  // 197 parede
      { { 121, 13, 0, 0 }, 0, 4, 16 },  // 59 atacante
      { { 16, 112, 19, 15 }, 23, 8, 32 },  // 9 parede
    },
  },
  {  // johto
    {  // Falkner: suporte de Voador com Sobras e Baga Antiestado
      { { 99, 126, 135, 86 }, 0, 8, 1 },  // 163 parede
      { { 21, 0, 0, 0 }, 0, 1, 0 },  // 85 atacante
      { { 5, 9, 99, 37 }, 0, 3, 2 },  // 18 apoyo
    },
    {  // Bugsy: atacante de Inseto com Faixa de Poder e Baga de Fogo
      { { 100, 94, 35, 11 }, 0, 2, 8 },  // 167 atacante
      { { 118, 54, 0, 0 }, 23, 9, 8 },  // 11 parede
      { { 100, 5, 99, 44 }, 22, 1, 8 },  // 123 atacante
    },
    {  // Whitney: parede de Normal com Sobras e Baga de Cura
      { { 133, 19, 83, 51 }, 0, 3, 2 },  // 35 apoyo
      { { 11, 12, 2, 9 }, 30, 3, 2 },  // 30 apoyo
      { { 10, 111, 8, 7 }, 24, 3, 1 },  // 241 parede
    },
    {  // Morty: atacante de Fantasma com Faixa de Poder
      { { 64, 95, 34, 36 }, 0, 2, 0 },  // 92 atacante
      { { 64, 95, 108, 34 }, 0, 2, 0 },  // 93 atacante
      { { 64, 95, 108, 34 }, 0, 1, 0 },  // 94 atacante
    },
    {  // Chuck: suporte de Lutador com Sobras e Baga de Planta
      { { 73, 74, 65, 128 }, 0, 1, 0 },  // 57 atacante
      { { 73, 74, 65, 128 }, 22, 1, 0 },  // 67 atacante
      { { 15, 10, 36, 0 }, 0, 3, 32 },  // 62 apoyo
    },
    {  // Jasmine: parede de Aço com Colete Especial e Baga de Fogo
      { { 29, 9, 28, 30 }, 30, 7, 0 },  // 181 atacante
      { { 28, 9, 30, 0 }, 22, 2, 8 },  // 81 atacante
      { { 58, 31, 62, 39 }, 0, 9, 8 },  // 208 parede
    },
    {  // Pryce: suporte de Gelo com Sobras e Baga de Fogo
      { { 8, 20, 0, 0 }, 24, 8, 32 },  // 86 parede
      { { 20, 8, 0, 0 }, 24, 3, 32 },  // 87 parede
      { { 109, 48, 107, 63 }, 0, 3, 8 },  // 221 apoyo
    },
    {  // Clair: suporte de Dragão com Sobras e Baga Antiestado
      { { 131, 116, 62, 102 }, 12, 1, 0 },  // 130 atacante
      { { 102, 140, 9, 30 }, 0, 1, 0 },  // 148 atacante
      { { 101, 19, 56, 37 }, 0, 3, 2 },  // 230 apoyo
    },
    {  // Will: atacante de Psíquico com Faixa de Poder
      { { 10, 1, 0, 0 }, 0, 1, 8 },  // 124 atacante
      { { 35, 85, 18, 111 }, 23, 3, 32 },  // 80 apoyo
      { { 35, 99, 21, 0 }, 0, 1, 0 },  // 178 atacante
    },
    {  // Koga: suporte de Veneno com Sobras e Baga Antiestado
      { { 18, 9, 25, 0 }, 0, 1, 8 },  // 49 atacante
      { { 94, 1, 11, 0 }, 30, 3, 2 },  // 89 apoyo
      { { 5, 22, 99, 36 }, 0, 3, 2 },  // 169 apoyo
    },
    {  // Bruno: atacante de Lutador com Faixa de Poder
      { { 89, 92, 9, 37 }, 22, 1, 0 },  // 237 atacante
      { { 93, 65, 37, 0 }, 22, 1, 0 },  // 107 atacante
      { { 73, 74, 65, 128 }, 22, 1, 0 },  // 68 atacante
    },
    {  // Karen: atacante de Sombrio com Faixa de Poder e Baga de Água
      { { 74, 9, 12, 39 }, 0, 3, 1 },  // 197 parede
      { { 125, 5, 91, 21 }, 0, 2, 0 },  // 198 atacante
      { { 95, 14, 62, 110 }, 0, 1, 16 },  // 229 atacante
    },
    {  // Lance: atacante de Dragão com Faixa de Poder
      { { 81, 116, 62, 44 }, 22, 1, 0 },  // 621 atacante
      { { 16, 131, 62, 116 }, 12, 5, 0 },  // 130 atacante
      { { 102, 131, 99, 140 }, 0, 1, 0 },  // 149 atacante
    },
  },
  {  // hoenn
    {  // Roxanne: parede de Pedra com Colete Especial e Baga de Água
      { { 31, 32, 9, 0 }, 0, 2, 16 },  // 74 atacante
      { { 44, 22, 2, 0 }, 0, 1, 32 },  // 141 atacante
      { { 117, 106, 31, 30 }, 0, 9, 16 },  // 299 parede
    },
    {  // Brawly: atacante de Lutador com Faixa de Poder
      { { 65, 111, 18, 34 }, 0, 2, 2 },  // 307 apoyo
      { { 73, 74, 65, 128 }, 22, 1, 0 },  // 67 atacante
      { { 89, 74, 87, 9 }, 22, 1, 0 },  // 297 atacante
    },
    {  // Wattson: atacante de Elétrico com Placa Elétrica
      { { 114, 9, 137, 39 }, 30, 2, 2 },  // 100 apoyo
      { { 28, 9, 30, 0 }, 22, 7, 8 },  // 82 atacante
      { { 29, 110, 53, 28 }, 30, 7, 0 },  // 310 atacante
    },
    {  // Flannery: suporte de Fogo com Sobras e Baga de Água
      { { 14, 63, 13, 10 }, 30, 2, 16 },  // 218 atacante
      { { 13, 63, 106, 10 }, 30, 3, 16 },  // 219 apoyo
      { { 14, 10, 13, 0 }, 21, 3, 16 },  // 324 apoyo
    },
    {  // Norman: atacante de Normal com Faixa de Poder
      { { 8, 134, 2, 0 }, 0, 2, 2 },  // 287 apoyo
      { { 44, 2, 0, 0 }, 0, 3, 2 },  // 288 apoyo
      { { 2, 92, 0, 0 }, 0, 1, 0 },  // 289 atacante
    },
    {  // Winona: parede de Voador com Colete Sólido e Baga de Cura
      { { 5, 38, 80, 37 }, 22, 2, 0 },  // 277 atacante
      { { 5, 59, 44, 96 }, 0, 9, 8 },  // 227 parede
      { { 21, 101, 135, 56 }, 23, 8, 1 },  // 334 parede
    },
    {  // Tate & Liza: suporte de Psíquico com Sobras e Baga de Água
      { { 35, 99, 21, 0 }, 0, 1, 0 },  // 178 atacante
      { { 35, 117, 135, 36 }, 0, 3, 16 },  // 337 apoyo
      { { 111, 117, 35, 36 }, 0, 3, 16 },  // 338 apoyo
    },
    {  // Wallace: suporte de Água com Sobras e Baga de Planta
      { { 97, 32, 111, 85 }, 23, 3, 32 },  // 340 parede
      { { 85, 17, 52, 0 }, 24, 3, 32 },  // 364 parede
      { { 16, 133, 85, 36 }, 0, 3, 32 },  // 350 apoyo
    },
    {  // Sidney: atacante de Sombrio com Faixa de Poder
      { { 62, 109, 92, 12 }, 12, 1, 0 },  // 262 atacante
      { { 90, 84, 131, 0 }, 0, 1, 8 },  // 275 atacante
      { { 96, 99, 74, 3 }, 0, 1, 0 },  // 359 atacante
    },
    {  // Phoebe: parede de Fantasma com Colete Sólido e Baga de Cura
      { { 108, 96, 74, 64 }, 0, 2, 2 },  // 302 apoyo
      { { 108, 115, 64, 3 }, 0, 1, 0 },  // 354 atacante
      { { 64, 90, 76, 68 }, 0, 8, 1 },  // 356 parede
    },
    {  // Glacia: parede de Gelo com Sobras e Baga de Planta
      { { 132, 62, 109, 8 }, 23, 3, 8 },  // 362 apoyo
      { { 17, 85, 52, 0 }, 24, 3, 32 },  // 364 parede
      { { 17, 85, 52, 0 }, 24, 3, 32 },  // 365 parede
    },
    {  // Drake: atacante de Dragão com Faixa de Poder
      { { 81, 14, 62, 111 }, 0, 1, 0 },  // 372 atacante
      { { 102, 21, 101, 135 }, 23, 8, 1 },  // 334 parede
      { { 81, 14, 62, 111 }, 12, 1, 0 },  // 373 atacante
    },
    {  // Steven: atacante de Aço com Faixa de Poder e Baga de Fogo
      { { 63, 105, 50, 87 }, 0, 8, 1 },  // 346 parede
      { { 116, 78, 58, 39 }, 0, 3, 16 },  // 306 apoyo
      { { 116, 111, 35, 112 }, 0, 1, 8 },  // 376 atacante
    },
  },
  {  // sinnoh
    {  // Roark: atacante de Pedra com Faixa de Poder e Baga de Água
      { { 31, 32, 9, 0 }, 0, 2, 16 },  // 74 atacante
      { { 117, 58, 31, 39 }, 0, 9, 16 },  // 95 parede
      { { 63, 111, 8, 6 }, 22, 1, 16 },  // 409 atacante
    },
    {  // Gardenia: atacante de Planta com Placa de Planta e Baga de Fogo
      { { 105, 133, 22, 27 }, 0, 2, 8 },  // 420 apoyo
      { { 50, 62, 12, 23 }, 0, 2, 8 },  // 387 apoyo
      { { 50, 94, 83, 24 }, 22, 6, 8 },  // 407 atacante
    },
    {  // Maylene: atacante de Lutador com Faixa de Poder e Baga de Fogo
      { { 65, 111, 18, 34 }, 0, 2, 2 },  // 307 apoyo
      { { 73, 74, 65, 128 }, 22, 1, 0 },  // 67 atacante
      { { 89, 59, 93, 3 }, 0, 1, 8 },  // 448 atacante
    },
    {  // Crasher Wake: atacante de Água com Placa de Água e Baga de Planta
      { { 16, 131, 62, 116 }, 12, 5, 0 },  // 130 atacante
      { { 97, 32, 6, 60 }, 0, 3, 32 },  // 195 apoyo
      { { 97, 109, 16, 37 }, 0, 5, 32 },  // 419 atacante
    },
    {  // Fantina: atacante de Fantasma com Faixa de Poder
      { { 64, 122, 95, 108 }, 0, 1, 0 },  // 94 atacante
      { { 64, 4, 90, 76 }, 0, 3, 1 },  // 426 parede
      { { 76, 83, 0, 0 }, 0, 1, 0 },  // 429 atacante
    },
    {  // Byron: parede de Aço com Colete Especial e Baga de Água
      { { 34, 90, 9, 36 }, 24, 8, 8 },  // 436 parede
      { { 58, 117, 62, 39 }, 0, 9, 8 },  // 208 parede
      { { 116, 63, 9, 70 }, 0, 9, 16 },  // 411 parede
    },
    {  // Candice: suporte de Gelo com Sobras e Baga de Fogo
      { { 44, 59, 38, 2 }, 0, 2, 8 },  // 215 atacante
      { { 107, 139, 24, 0 }, 21, 2, 8 },  // 459 apoyo
      { { 107, 139, 24, 0 }, 21, 3, 8 },  // 460 apoyo
    },
    {  // Volkner: atacante de Elétrico com Placa Elétrica
      { { 29, 8, 28, 12 }, 0, 7, 0 },  // 135 atacante
      { { 29, 38, 114, 28 }, 0, 7, 0 },  // 466 atacante
      { { 53, 62, 12, 28 }, 22, 7, 0 },  // 405 atacante
    },
    {  // Aaron: suporte de Inseto com Sobras e Baga Antiestado
      { { 100, 99, 79, 120 }, 0, 2, 8 },  // 267 atacante
      { { 118, 99, 44, 86 }, 0, 8, 8 },  // 416 parede
      { { 120, 62, 12, 3 }, 0, 3, 2 },  // 452 apoyo
    },
    {  // Bertha: suporte de Terra com Sobras e Baga de Água
      { { 94, 96, 74, 3 }, 23, 3, 16 },  // 472 apoyo
      { { 32, 31, 9, 0 }, 0, 1, 16 },  // 76 atacante
      { { 32, 62, 12, 9 }, 0, 3, 16 },  // 450 apoyo
    },
    {  // Flint: atacante de Fogo com Placa de Fogo e Baga de Água
      { { 110, 12, 13, 9 }, 22, 4, 16 },  // 136 atacante
      { { 14, 13, 61, 0 }, 30, 4, 16 },  // 467 atacante
      { { 13, 89, 2, 0 }, 22, 4, 16 },  // 392 atacante
    },
    {  // Lucian: suporte de Psíquico com Sobras e Baga de Fogo
      { { 35, 18, 41, 0 }, 0, 1, 0 },  // 65 atacante
      { { 35, 7, 18, 37 }, 0, 1, 0 },  // 203 atacante
      { { 34, 90, 9, 36 }, 0, 3, 8 },  // 437 apoyo
    },
    {  // Cynthia: atacante de Dragão com Faixa de Poder
      { { 64, 92, 95, 36 }, 0, 3, 2 },  // 442 apoyo
      { { 16, 133, 85, 36 }, 0, 3, 32 },  // 350 apoyo
      { { 81, 128, 102, 62 }, 0, 1, 0 },  // 445 atacante
    },
  },
  {  // unova
    {  // Cilan: suporte de Planta com Faixa Focal e Baga de Fogo
      { { 32, 114, 122, 82 }, 0, 3, 16 },  // 618 parede
      { { 118, 44, 54, 0 }, 0, 1, 16 },  // 558 atacante
      { { 83, 104, 62, 8 }, 0, 2, 8 },  // 511 apoyo
    },
    {  // Lenora: atacante de Normal com Faixa de Poder
      { { 9, 62, 134, 12 }, 0, 3, 2 },  // 507 apoyo
      { { 8, 62, 9, 12 }, 0, 3, 2 },  // 115 apoyo
      { { 9, 62, 58, 12 }, 22, 1, 0 },  // 505 atacante
    },
    {  // Burgh: atacante de Inseto com Placa de Planta e Baga de Fogo
      { { 118, 44, 54, 0 }, 0, 2, 16 },  // 557 apoyo
      { { 94, 52, 11, 33 }, 0, 9, 8 },  // 544 parede
      { { 84, 44, 9, 3 }, 0, 6, 8 },  // 542 atacante
    },
    {  // Elesa: atacante de Elétrico com Placa Elétrica
      { { 53, 9, 30, 0 }, 0, 2, 0 },  // 602 atacante
      { { 53, 5, 38, 114 }, 30, 2, 0 },  // 587 atacante
      { { 53, 123, 114, 37 }, 0, 7, 0 },  // 523 atacante
    },
    {  // Clay: atacante de Terra com Faixa de Poder e Baga de Fogo
      { { 32, 62, 12, 58 }, 12, 2, 16 },  // 552 atacante
      { { 82, 16, 19, 126 }, 23, 3, 32 },  // 536 apoyo
      { { 32, 59, 55, 3 }, 0, 1, 8 },  // 530 atacante
    },
    {  // Skyla: atacante de Voador com Faixa de Poder
      { { 99, 35, 34, 4 }, 0, 2, 0 },  // 528 atacante
      { { 99, 38, 4, 88 }, 0, 1, 0 },  // 521 atacante
      { { 5, 19, 80, 131 }, 0, 1, 0 },  // 581 atacante
    },
    {  // Brycen: atacante de Gelo com Faixa de Poder e Baga de Fogo
      { { 17, 9, 132, 70 }, 0, 2, 8 },  // 583 atacante
      { { 17, 44, 96, 41 }, 0, 3, 8 },  // 615 apoyo
      { { 132, 72, 44, 87 }, 0, 1, 8 },  // 614 atacante
    },
    {  // Iris: atacante de Dragão com Faixa de Poder
      { { 81, 128, 102, 44 }, 0, 2, 0 },  // 443 atacante
      { { 102, 131, 99, 140 }, 0, 1, 0 },  // 149 atacante
      { { 81, 62, 101, 3 }, 0, 1, 0 },  // 612 atacante
    },
    {  // Shauntal: atacante de Fantasma com Faixa de Poder e Baga de Água
      { { 64, 95, 108, 68 }, 0, 3, 2 },  // 563 apoyo
      { { 64, 16, 87, 40 }, 0, 3, 32 },  // 593 parede
      { { 64, 14, 13, 68 }, 30, 1, 16 },  // 609 atacante
    },
    {  // Grimsley: atacante de Sombrio com Faixa de Poder e Baga de Fogo
      { { 96, 134, 38, 12 }, 0, 2, 0 },  // 510 atacante
      { { 62, 32, 12, 58 }, 12, 1, 16 },  // 553 atacante
      { { 96, 116, 91, 3 }, 0, 1, 8 },  // 625 atacante
    },
    {  // Caitlin: suporte de Psíquico com Sobras e Baga Antiestado
      { { 35, 135, 18, 36 }, 0, 3, 2 },  // 518 apoyo
      { { 35, 18, 34, 41 }, 0, 1, 0 },  // 579 atacante
      { { 35, 1, 18, 36 }, 0, 3, 2 },  // 576 apoyo
    },
    {  // Marshal: atacante de Lutador com Faixa de Poder
      { { 73, 140, 52, 0 }, 0, 3, 2 },  // 538 apoyo
      { { 89, 74, 73, 65 }, 0, 1, 0 },  // 539 atacante
      { { 72, 117, 6, 31 }, 22, 1, 0 },  // 534 atacante
    },
    {  // Alder: atacante de Inseto com Faixa de Poder e Baga de Água
      { { 9, 55, 3, 0 }, 0, 3, 2 },  // 626 apoyo
      { { 100, 116, 8, 3 }, 0, 1, 8 },  // 589 atacante
      { { 100, 13, 131, 118 }, 30, 1, 16 },  // 637 atacante
    },
  },
  {  // kalos
    {  // Viola: atacante de Inseto com Faixa de Poder e Baga de Fogo
      { { 19, 38, 15, 37 }, 23, 2, 2 },  // 283 apoyo
      { { 100, 99, 50, 4 }, 0, 1, 8 },  // 284 atacante
      { { 100, 131, 99, 18 }, 0, 1, 8 },  // 666 atacante
    },
    {  // Grant: atacante de Pedra com Faixa Focal
      { { 117, 58, 31, 39 }, 0, 9, 16 },  // 95 parede
      { { 31, 17, 9, 30 }, 21, 3, 16 },  // 698 apoyo
      { { 31, 81, 32, 62 }, 22, 2, 0 },  // 696 atacante
    },
    {  // Korrina: atacante de Lutador com Faixa de Poder e Baga de Fogo
      { { 73, 74, 65, 128 }, 22, 1, 0 },  // 67 atacante
      { { 93, 1, 66, 0 }, 22, 1, 0 },  // 620 atacante
      { { 89, 59, 93, 3 }, 0, 1, 8 },  // 448 atacante
    },
    {  // Ramos: suporte de Planta com Sobras e Baga de Fogo
      { { 50, 9, 23, 27 }, 0, 8, 8 },  // 189 parede
      { { 83, 94, 122, 24 }, 0, 2, 8 },  // 70 atacante
      { { 84, 32, 55, 24 }, 0, 3, 8 },  // 673 apoyo
    },
    {  // Clemont: atacante de Elétrico com Placa Elétrica
      { { 28, 9, 30, 0 }, 22, 7, 8 },  // 82 atacante
      { { 29, 38, 28, 128 }, 0, 7, 0 },  // 695 atacante
      { { 53, 62, 114, 12 }, 22, 7, 0 },  // 405 atacante
    },
    {  // Valerie: suporte de Fada com Sobras e Baga Antiestado
      { { 134, 116, 62, 74 }, 22, 2, 8 },  // 303 atacante
      { { 35, 9, 18, 34 }, 22, 1, 0 },  // 122 atacante
      { { 135, 12, 133, 9 }, 0, 3, 2 },  // 700 apoyo
    },
    {  // Olympia: suporte de Psíquico com Sobras e Baga Antiestado
      { { 35, 99, 18, 34 }, 0, 1, 0 },  // 561 atacante
      { { 35, 85, 18, 111 }, 23, 3, 32 },  // 199 apoyo
      { { 35, 9, 18, 41 }, 0, 3, 2 },  // 678 apoyo
    },
    {  // Wulfric: suporte de Gelo com Sobras e Baga de Fogo
      { { 107, 118, 0, 0 }, 0, 2, 8 },  // 872 apoyo
      { { 132, 62, 109, 12 }, 23, 3, 8 },  // 713 apoyo
      { { 107, 139, 24, 0 }, 21, 3, 8 },  // 460 apoyo
    },
    {  // Malva: atacante de Fogo com Placa de Fogo e Baga de Água
      { { 14, 8, 106, 110 }, 0, 4, 16 },  // 668 atacante
      { { 13, 5, 99, 37 }, 30, 3, 16 },  // 663 apoyo
      { { 14, 95, 62, 110 }, 0, 4, 16 },  // 229 atacante
    },
    {  // Siebold: parede de Água com Colete Sólido e Baga de Planta
      { { 16, 101, 19, 3 }, 0, 5, 32 },  // 693 atacante
      { { 19, 117, 89, 73 }, 22, 5, 32 },  // 689 atacante
      { { 16, 112, 19, 15 }, 23, 8, 32 },  // 9 parede
    },
    {  // Wikstrom: parede de Aço com Colete Sólido e Baga de Fogo
      { { 116, 100, 44, 3 }, 22, 1, 8 },  // 212 atacante
      { { 116, 100, 8, 3 }, 0, 1, 8 },  // 589 atacante
      { { 116, 108, 44, 3 }, 0, 8, 8 },  // 681 parede
    },
    {  // Drasna: parede de Dragão com Colete Sólido e Baga de Cura
      { { 101, 122, 16, 33 }, 30, 3, 2 },  // 691 apoyo
      { { 101, 131, 136, 39 }, 0, 3, 2 },  // 715 apoyo
      { { 102, 21, 101, 135 }, 23, 8, 1 },  // 334 parede
    },
    {  // Diantha: atacante de Psíquico com Faixa de Poder
      { { 31, 17, 9, 30 }, 21, 3, 16 },  // 699 apoyo
      { { 101, 82, 56, 51 }, 23, 3, 2 },  // 706 apoyo
      { { 35, 135, 18, 34 }, 0, 1, 0 },  // 282 atacante
    },
  },
  {  // alola
    {  // Ilima: suporte de Normal com Faixa Focal e Baga Antiestado
      { { 7, 1, 0, 0 }, 0, 8, 1 },  // 235 parede
      { { 8, 62, 9, 12 }, 0, 3, 2 },  // 115 apoyo
      { { 9, 12, 38, 51 }, 0, 2, 2 },  // 133 apoyo
    },
    {  // Hala: atacante de Lutador com Faixa de Poder
      { { 89, 74, 73, 65 }, 0, 1, 0 },  // 57 atacante
      { { 89, 19, 73, 65 }, 22, 1, 8 },  // 740 atacante
      { { 89, 74, 87, 9 }, 22, 1, 0 },  // 297 atacante
    },
    {  // Lana: atacante de Água com Placa de Água e Baga de Planta
      { { 16, 87, 97, 15 }, 0, 8, 32 },  // 746 parede
      { { 19, 118, 62, 8 }, 0, 8, 1 },  // 752 parede
      { { 16, 135, 19, 15 }, 0, 5, 32 },  // 730 atacante
    },
    {  // Kiawe: suporte de Fogo com Sobras e Baga Antiestado
      { { 128, 8, 140, 3 }, 0, 3, 16 },  // 105 apoyo
      { { 14, 99, 110, 13 }, 0, 4, 16 },  // 6 atacante
      { { 14, 101, 13, 10 }, 0, 3, 2 },  // 776 apoyo
    },
    {  // Mallow: atacante de Planta com Placa de Planta e Baga de Fogo
      { { 35, 125, 111, 70 }, 0, 3, 2 },  // 765 apoyo
      { { 84, 54, 44, 24 }, 0, 6, 8 },  // 754 atacante
      { { 83, 7, 0, 0 }, 0, 6, 8 },  // 763 atacante
    },
    {  // Sophocles: atacante de Elétrico com Placa Elétrica e Baga de Fogo
      { { 53, 118, 114, 62 }, 0, 3, 8 },  // 737 apoyo
      { { 29, 100, 114, 37 }, 0, 7, 8 },  // 738 atacante
      { { 53, 9, 114, 28 }, 0, 7, 8 },  // 777 atacante
    },
    {  // Nanu: suporte de Sombrio com Sobras e Baga Antiestado
      { { 96, 108, 74, 64 }, 0, 2, 2 },  // 302 apoyo
      { { 62, 32, 12, 58 }, 12, 1, 16 },  // 553 atacante
      { { 44, 12, 134, 70 }, 0, 3, 2 },  // 53 apoyo
    },
    {  // Hapu: atacante de Terra com Faixa de Poder e Baga de Água
      { { 32, 81, 102, 136 }, 0, 1, 0 },  // 330 atacante
      { { 32, 64, 128, 9 }, 22, 1, 16 },  // 623 atacante
      { { 32, 72, 128, 7 }, 0, 1, 16 },  // 750 atacante
    },
    {  // Molayne: atacante de Aço com Faixa Focal e Baga de Água
      { { 112, 134, 59, 133 }, 0, 3, 8 },  // 707 apoyo
      { { 112, 114, 43, 53 }, 22, 1, 8 },  // 462 atacante
      { { 32, 44, 2, 0 }, 0, 2, 16 },  // 51 atacante
    },
    {  // Olivia: atacante de Pedra com Faixa de Poder e Baga de Água
      { { 31, 32, 9, 0 }, 0, 1, 16 },  // 76 atacante
      { { 117, 106, 43, 30 }, 0, 8, 16 },  // 476 parede
      { { 117, 62, 78, 92 }, 0, 1, 16 },  // 745 atacante
    },
    {  // Acerola: suporte de Fantasma com Sobras e Baga de Água
      { { 108, 134, 44, 9 }, 0, 1, 0 },  // 778 atacante
      { { 64, 105, 50, 24 }, 0, 1, 8 },  // 781 atacante
      { { 64, 106, 95, 36 }, 0, 3, 16 },  // 770 apoyo
    },
    {  // Kahili: atacante de Voador com Faixa de Poder
      { { 5, 59, 44, 96 }, 0, 9, 8 },  // 227 parede
      { { 131, 1, 99, 37 }, 0, 1, 16 },  // 741 atacante
      { { 21, 126, 65, 39 }, 22, 1, 0 },  // 733 atacante
    },
    {  // Professor Kukui: atacante de Fogo com Placa de Fogo e Baga de Água
      { { 44, 5, 72, 80 }, 22, 1, 0 },  // 628 atacante
      { { 16, 59, 19, 3 }, 0, 5, 0 },  // 395 atacante
      { { 14, 12, 110, 13 }, 0, 4, 16 },  // 727 atacante
    },
  },
  {  // galar
    {  // Milo: suporte de Planta com Sobras e Baga de Fogo
      { { 8, 9, 0, 0 }, 24, 9, 1 },  // 831 parede
      { { 50, 139, 22, 0 }, 23, 8, 8 },  // 829 parede
      { { 50, 139, 22, 0 }, 23, 3, 8 },  // 830 apoyo
    },
    {  // Nessa: atacante de Água com Placa de Água e Baga de Planta
      { { 87, 21, 15, 37 }, 0, 2, 32 },  // 118 atacante
      { { 119, 21, 62, 37 }, 0, 2, 32 },  // 846 atacante
      { { 129, 78, 10, 62 }, 22, 5, 32 },  // 834 atacante
    },
    {  // Kabu: atacante de Fogo com Placa de Fogo e Baga de Água
      { { 13, 38, 0, 0 }, 21, 3, 16 },  // 38 apoyo
      { { 121, 13, 0, 0 }, 0, 4, 16 },  // 59 atacante
      { { 13, 118, 62, 6 }, 30, 4, 16 },  // 851 atacante
    },
    {  // Bea: atacante de Lutador com Faixa de Poder
      { { 73, 74, 65, 128 }, 22, 1, 0 },  // 67 atacante
      { { 73, 74, 84, 3 }, 0, 1, 0 },  // 865 atacante
      { { 73, 74, 65, 128 }, 22, 1, 0 },  // 68 atacante
    },
    {  // Opal: atacante de Fada com Faixa de Poder
      { { 134, 116, 62, 74 }, 22, 2, 8 },  // 303 atacante
      { { 135, 99, 133, 9 }, 22, 1, 0 },  // 468 atacante
      { { 133, 9, 51, 0 }, 0, 1, 0 },  // 869 atacante
    },
    {  // Gordie: parede de Pedra com Sobras e Baga de Água
      { { 117, 118, 31, 52 }, 0, 8, 16 },  // 213 parede
      { { 117, 123, 63, 9 }, 0, 9, 16 },  // 838 parede
      { { 117, 123, 63, 9 }, 0, 3, 16 },  // 839 parede
    },
    {  // Piers: suporte de Sombrio com Sobras e Baga Antiestado
      { { 136, 74, 6, 2 }, 0, 1, 8 },  // 812 atacante
      { { 114, 122, 136, 94 }, 22, 7, 0 },  // 849 atacante
      { { 96, 8, 9, 70 }, 0, 3, 2 },  // 862 apoyo
    },
    {  // Raihan: atacante de Dragão com Faixa de Poder
      { { 81, 32, 102, 136 }, 0, 1, 0 },  // 330 atacante
      { { 101, 82, 56, 51 }, 23, 3, 2 },  // 706 apoyo
      { { 81, 112, 59, 65 }, 0, 1, 0 },  // 884 atacante
    },
    {  // Marnie: atacante de Sombrio com Faixa de Poder
      { { 96, 134, 38, 12 }, 0, 2, 0 },  // 510 atacante
      { { 62, 53, 38, 12 }, 0, 2, 0 },  // 877 atacante
      { { 125, 134, 145, 92 }, 0, 1, 0 },  // 861 atacante
    },
    {  // Hop: suporte de Normal com Sobras e Baga Antiestado
      { { 21, 16, 15, 0 }, 0, 3, 2 },  // 845 apoyo
      { { 10, 8, 0, 0 }, 24, 3, 1 },  // 143 parede
      { { 8, 9, 0, 0 }, 0, 3, 2 },  // 832 apoyo
    },
    {  // Bede: atacante de Fada com Faixa de Poder
      { { 134, 95, 125, 92 }, 0, 2, 2 },  // 859 apoyo
      { { 13, 7, 37, 0 }, 30, 4, 16 },  // 78 atacante
      { { 135, 35, 18, 34 }, 0, 1, 0 },  // 282 atacante
    },
    {  // Allister: atacante de Fantasma com Faixa de Poder
      { { 108, 134, 44, 9 }, 0, 1, 0 },  // 778 atacante
      { { 76, 63, 9, 0 }, 0, 1, 0 },  // 864 atacante
      { { 64, 122, 95, 108 }, 0, 1, 0 },  // 94 atacante
    },
    {  // Leon: atacante de Fogo com Placa de Fogo e Baga de Água
      { { 102, 76, 56, 37 }, 0, 1, 0 },  // 887 atacante
      { { 123, 8, 13, 37 }, 0, 4, 16 },  // 815 atacante
      { { 14, 99, 110, 13 }, 0, 4, 16 },  // 6 atacante
    },
  },
  {  // paldea
    {  // Katy: atacante de Inseto com Faixa de Poder
      { { 118, 91, 8, 9 }, 0, 2, 8 },  // 917 apoyo
      { { 118, 92, 91, 37 }, 0, 1, 8 },  // 920 atacante
      { { 44, 90, 134, 2 }, 22, 1, 0 },  // 217 atacante
    },
    {  // Brassius: atacante de Planta com Faixa de Poder e Baga de Água
      { { 105, 50, 83, 24 }, 0, 2, 8 },  // 548 atacante
      { { 105, 9, 98, 24 }, 0, 2, 8 },  // 928 apoyo
      { { 117, 92, 78, 31 }, 0, 1, 16 },  // 185 atacante
    },
    {  // Iono: suporte de Elétrico com Sobras e Baga Antiestado
      { { 114, 21, 38, 53 }, 0, 2, 0 },  // 940 atacante
      { { 53, 62, 114, 12 }, 22, 2, 0 },  // 404 atacante
      { { 114, 82, 53, 28 }, 30, 3, 2 },  // 939 apoyo
    },
    {  // Kofu: atacante de Água com Faixa de Poder e Baga de Fogo
      { { 85, 8, 92, 6 }, 0, 2, 32 },  // 961 atacante
      { { 85, 62, 44, 96 }, 0, 5, 32 },  // 976 atacante
      { { 89, 19, 73, 65 }, 22, 1, 8 },  // 740 atacante
    },
    {  // Larry: atacante de Normal com Faixa de Poder
      { { 10, 12, 9, 0 }, 0, 3, 1 },  // 820 parede
      { { 136, 48, 102, 39 }, 0, 3, 2 },  // 982 apoyo
      { { 9, 5, 89, 37 }, 22, 1, 0 },  // 398 atacante
    },
    {  // Ryme: atacante de Fantasma com Placa Elétrica
      { { 108, 134, 44, 9 }, 0, 1, 0 },  // 778 atacante
      { { 134, 62, 8, 12 }, 0, 1, 0 },  // 972 atacante
      { { 114, 122, 136, 94 }, 22, 7, 0 },  // 849 atacante
    },
    {  // Tulip: atacante de Psíquico com Faixa de Poder
      { { 35, 135, 18, 34 }, 0, 1, 0 },  // 282 atacante
      { { 35, 38, 18, 37 }, 0, 1, 0 },  // 956 atacante
      { { 135, 105, 133, 83 }, 0, 1, 0 },  // 671 atacante
    },
    {  // Grusha: parede de Gelo com Colete Sólido e Baga de Cura
      { { 107, 10, 9, 126 }, 24, 3, 8 },  // 974 parede
      { { 107, 10, 9, 126 }, 0, 3, 8 },  // 975 apoyo
      { { 102, 21, 101, 135 }, 23, 8, 1 },  // 334 parede
    },
    {  // Rika: parede de Terra com Sobras e Baga de Água
      { { 32, 97, 111, 85 }, 23, 3, 32 },  // 340 parede
      { { 32, 44, 2, 0 }, 0, 2, 16 },  // 51 atacante
      { { 32, 94, 55, 33 }, 24, 3, 16 },  // 980 parede
    },
    {  // Poppy: parede de Aço com Colete Sólido e Baga de Fogo
      { { 112, 114, 43, 53 }, 22, 1, 8 },  // 462 atacante
      { { 116, 128, 72, 134 }, 22, 1, 8 },  // 879 atacante
      { { 112, 134, 59, 39 }, 0, 8, 8 },  // 959 parede
    },
    {  // Larry: atacante de Voador com Faixa de Poder
      { { 131, 1, 99, 37 }, 0, 1, 16 },  // 741 atacante
      { { 5, 9, 89, 37 }, 22, 1, 0 },  // 398 atacante
      { { 5, 73, 99, 140 }, 0, 1, 0 },  // 973 atacante
    },
    {  // Hassel: atacante de Dragão com Faixa de Poder
      { { 81, 128, 102, 44 }, 0, 2, 0 },  // 443 atacante
      { { 101, 22, 76, 0 }, 24, 9, 1 },  // 840 parede
      { { 81, 132, 102, 17 }, 0, 1, 0 },  // 998 atacante
    },
    {  // Geeta: atacante de Pedra com Faixa de Poder e Baga de Água
      { { 63, 122, 124, 31 }, 0, 2, 16 },  // 969 atacante
      { { 96, 116, 91, 3 }, 0, 1, 8 },  // 983 atacante
      { { 63, 122, 124, 31 }, 0, 1, 16 },  // 970 atacante
    },
  },
};

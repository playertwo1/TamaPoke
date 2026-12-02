#pragma once
// Medidas de la pantalla cuadrada 480x480 (AMOLED-2.16) y de los dialogos que comparten
// varias pestañas: el dibujo y el toque usan estas mismas constantes (docs/square/PLAN.md).
#include "pin_config.h"

#define SCR_W LCD_WIDTH
#define SCR_H LCD_HEIGHT
#define CX (SCR_W / 2)  // centro de la pantalla
#define CY (SCR_H / 2)
#define UI_M 16                     // margen de los bordes para texto y botones
#define UI_TEXT_W (SCR_W - 2 * UI_M)  // ancho maximo de una linea de texto de lado a lado

// fondo de una pantalla de menu, hasta las esquinas (gfx se declara despues: macro)
#define uiBg(c) gfx->fillScreen(c)

// caja SI / NO (drawAskBox, soltar, recoger) y sus dos botones
#define ASK_BOX_W 338
#define ASK_BOX_H 160
#define ASK_BOX_X (CX - ASK_BOX_W / 2)
#define ASK_BOX_Y 160
#define ASK_BTN_W 100
#define ASK_BTN_H 52
#define ASK_BTN_Y 252
#define ASK_YES_X (CX - 115)
#define ASK_NO_X (CX + 15)
#define ASK_IN(x, y, bx) ((x) >= (bx) && (x) <= (bx) + ASK_BTN_W && (y) >= ASK_BTN_Y && (y) <= ASK_BTN_Y + ASK_BTN_H)

// dialogo de decision (evolucionar / mantener, despedirse / quedaros): dos botones anchos
#define CHOICE_BOX_W 320
#define CHOICE_BOX_X (CX - CHOICE_BOX_W / 2)
#define CHOICE_W 280
#define CHOICE_X (CX - CHOICE_W / 2)
#define CHOICE_H 52
#define CHOICE_Y1 206
#define CHOICE_Y2 268
#define CHOICE_IN(x, y, by) ((x) >= CHOICE_X && (x) <= CHOICE_X + CHOICE_W && (y) >= (by) && (y) <= (by) + CHOICE_H)

#define FEED_CELL 66  // casilla del selector de comida

// hasta donde camina el bicho (y el mensajero del correo) en la pantalla principal
#define PET_X_MIN 80
#define PET_X_MAX (SCR_W - 80)

// Lo que el nucleo del simulador (main.cpp, platform.cpp) y los stubs se dicen entre si.
#pragma once
#include <stdint.h>

void simClockSkip(int64_t secs);  // adelanta el RTC (consola SIMSKIP / SIMADVANCE)
void simClockSkipTo(int secOfDay);  // lo adelanta hasta la proxima hora del dia (ADVANCETO HH:MM): pruebas que dependen del dia
bool simTakePwrPress();           // boton PWR simulado (tecla P): true una vez por pulsacion

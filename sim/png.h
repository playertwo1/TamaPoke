#pragma once
#include <stdint.h>
// escribe un PNG RGB de 8 bits a partir de un framebuffer RGB565; false si no se pudo abrir el archivo
bool pngWriteRgb565(const char *path, const uint16_t *fb, int w, int h);

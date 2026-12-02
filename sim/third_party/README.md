# Librerias de terceros del simulador

Copias de solo-lectura (salvo lo indicado) de las librerias que el sketch compila tal cual:

| Carpeta | Version | Licencia | Cambios |
|---|---|---|---|
| `GFX_Library_for_Arduino/src` | 1.6.9 (moononournation) | BSD (`license.txt`) | solo el nucleo (`Arduino_GFX`, `Arduino_Canvas`, `Arduino_G`, `Arduino_DataBus`, `glcdfont.h`). En `Arduino_GFX.h` se quitaron los 7 `#include "font/u8g2_font_*"` (17 MB de fuentes CJK que el juego no usa; el juego trae la suya en `zhfont.h`). |
| `ArduinoJson/src` | 7.4.3 (Benoit Blanchon) | MIT | ninguno |

Son las mismas versiones que fija `.github/workflows/ci.yml`.

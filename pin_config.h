#pragma once

// Pines oficiales de la Waveshare ESP32-S3-Touch-AMOLED-2.16 (pantalla cuadrada)
// Fuente: github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16 (examples/arduino/libraries/Mylibrary/pin_config.h)
// Los mismos pines que la AMOLED-1.75 redonda; cambian la resolucion y el tactil (CST9220).

#define XPOWERS_CHIP_AXP2101

// Pantalla AMOLED 480x480 cuadrada, driver CO5300 por QSPI
#define LCD_SDIO0 4
#define LCD_SDIO1 5
#define LCD_SDIO2 6
#define LCD_SDIO3 7
#define LCD_SCLK 38
#define LCD_CS 12
#define LCD_RESET 39
#define LCD_WIDTH 480
#define LCD_HEIGHT 480

// Táctil capacitivo CST9220 por I2C (misma familia CST92xx)
#define IIC_SDA 15
#define IIC_SCL 14
#define TP_INT 11
#define TP_RESET 40

// Audio ES8311. NOTA: el MCLK real es GPIO42 (verificado en placa con el
// proyecto PlaneRadar2.0); el 16 que figuraba era erroneo. Aun asi el codec se
// configura con reloj derivado del BCLK, asi que el MCLK apenas importa.
#define I2S_MCK_IO 42
#define I2S_BCK_IO 9
#define I2S_DI_IO 10
#define I2S_WS_IO 45
#define I2S_DO_IO 8
#define PA 46

// Ranura TF (no usada todavía)
#define SDMMC_CLK 2
#define SDMMC_CMD 1
#define SDMMC_DATA 3
#define SDMMC_CS 41

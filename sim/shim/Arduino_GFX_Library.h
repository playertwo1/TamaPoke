// Arduino_GFX del simulador: el nucleo generico de la libreria (Arduino_GFX + Arduino_Canvas,
// tal cual, sim/third_party) y un panel y un bus falsos en lugar del CO5300 por QSPI.
// El panel falso entrega cada flush() a simPresent() (sim/main.cpp).
#pragma once
#include <Arduino.h>
#include <vector>
#include "Arduino_DataBus.h"
#include "Arduino_G.h"
#include "Arduino_GFX.h"
#include "canvas/Arduino_Canvas.h"

// el unico punto de contacto con la ventana: recibe el framebuffer RGB565 completo
void simPresent(const uint16_t *fb, int w, int h);

class Arduino_ESP32QSPI : public Arduino_DataBus {
 public:
  Arduino_ESP32QSPI(int8_t = -1, int8_t = -1, int8_t = -1, int8_t = -1, int8_t = -1, int8_t = -1) {}
  bool begin(int32_t = GFX_NOT_DEFINED, int8_t = GFX_NOT_DEFINED) override { return true; }
  void beginWrite() override {}
  void endWrite() override {}
  void writeCommand(uint8_t) override {}
  void writeCommand16(uint16_t) override {}
  void writeCommandBytes(uint8_t *, uint32_t) override {}
  void write(uint8_t) override {}
  void write16(uint16_t) override {}
  void writeRepeat(uint16_t, uint32_t) override {}
  void writePixels(uint16_t *, uint32_t) override {}
  void writeC8D8(uint8_t, uint8_t) override {}
  void writeC8D16(uint8_t, uint16_t) override {}
  void writeC8D16D16(uint8_t, uint16_t, uint16_t) override {}
  void writeBytes(uint8_t *, uint32_t) override {}
  void writePattern(uint8_t *, uint8_t, uint32_t) override {}
};

// panel falso (hace de Arduino_CO5300): solo guarda el brillo y pasa los bloques al framebuffer de la ventana
class Arduino_CO5300 : public Arduino_G {
 public:
  Arduino_CO5300(Arduino_DataBus *, int8_t, uint8_t, int16_t w, int16_t h, uint8_t = 0, uint8_t = 0, uint8_t = 0, uint8_t = 0)
      : Arduino_G(w, h), fb_((size_t)w * h) {}
  bool begin(int32_t = GFX_NOT_DEFINED) override { return true; }
  void setBrightness(uint8_t b) { brightness_ = b; }
  uint8_t brightness() const { return brightness_; }
  void displayOn() {}
  void displayOff() {}
  void drawBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t, uint16_t, uint16_t) override {}
  void drawIndexedBitmap(int16_t, int16_t, uint8_t *, uint16_t *, int16_t, int16_t, int16_t = 0) override {}
  void draw3bitRGBBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t) override {}
  void draw24bitRGBBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t) override {}
  void draw16bitRGBBitmap(int16_t x, int16_t y, uint16_t *bmp, int16_t w, int16_t h) override {
    for (int j = 0; j < h; j++) {
      int yy = y + j;
      if (yy < 0 || yy >= HEIGHT) continue;
      for (int i = 0; i < w; i++) {
        int xx = x + i;
        if (xx >= 0 && xx < WIDTH) fb_[(size_t)yy * WIDTH + xx] = bmp[(size_t)j * w + i];
      }
    }
    if (x <= 0 && y <= 0 && w >= WIDTH && h >= HEIGHT) simPresent(fb_.data(), WIDTH, HEIGHT);
  }
 private:
  std::vector<uint16_t> fb_;
  uint8_t brightness_ = 255;
};

// Acelerometro QMI8658 falso: begin() falla, asi que el juego lo da por no detectado.
#pragma once
#include <stdint.h>
#include "Wire.h"

#define QMI8658_L_SLAVE_ADDRESS 0x6B
#define QMI8658_H_SLAVE_ADDRESS 0x6A
enum class AccelFullScaleRange { FS_2G, FS_4G, FS_8G, FS_16G };
struct IMUdata { struct { float x, y, z; } mps2; };
typedef IMUdata AccelerometerData;
class SensorQMI8658 {
 public:
  enum class LpfMode { MODE_0, MODE_1, MODE_2, MODE_3 };
  enum class FifoMode { BYPASS, FIFO, STREAM };
  enum class FifoSamples { SAMPLES_16, SAMPLES_32, SAMPLES_64, SAMPLES_128 };
  bool begin(TwoWire &, uint8_t, int, int) { return false; }
  bool configAccel(AccelFullScaleRange, float, LpfMode) { return false; }
  bool enableAccel() { return false; }
  bool configFifo(FifoMode, FifoSamples) { return false; }
  bool readAccel(IMUdata &) { return false; }
};

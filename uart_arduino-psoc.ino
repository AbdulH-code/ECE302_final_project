#include <Wire.h>
#include "DFRobot_HuskylensV2.h"

// Choose how the HuskyLens is connected:
#define HUSKY_USES_UART 0        // 0 = I2C (A4/A5), 1 = UART via SoftwareSerial (pins 10/11)
#define HUSKY_BAUD      9600     // only used if HUSKY_USES_UART = 1; must match the camera

#if HUSKY_USES_UART
  #include <SoftwareSerial.h>
  SoftwareSerial camSerial(10, 11);   // RX (camera TX), TX (camera RX)
#endif

HuskylensV2 huskylens;

void sendPacket(bool valid, uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  uint8_t p[11];
  p[0] = 0xAA; p[1] = 0x55;
  p[2] = x >> 8; p[3] = x & 0xFF;
  p[4] = y >> 8; p[5] = y & 0xFF;
  p[6] = w >> 8; p[7] = w & 0xFF;
  p[8] = h >> 8; p[9] = h & 0xFF;
  p[10] = valid ? 1 : 0;
  uint8_t sum = 0;
  for (int i = 2; i <= 10; i++) sum += p[i];
  Serial.write(p, 11);     // hardware UART, pin 1 -> PSoC
  Serial.write(sum);
}

void setup() {
  Serial.begin(9600);      // link to the PSoC. Do NOT Serial.print text anywhere

#if HUSKY_USES_UART
  camSerial.begin(HUSKY_BAUD);
  while (!huskylens.begin(camSerial)) delay(500);
#else
  Wire.begin();
  while (!huskylens.begin(Wire)) delay(500);
#endif

  huskylens.switchAlgorithm(ALGORITHM_OBJECT_TRACKING);
}

void loop() {
  huskylens.getResult(ALGORITHM_OBJECT_TRACKING);
  if (huskylens.available(ALGORITHM_OBJECT_TRACKING)) {
    Result *r = static_cast<Result *>(huskylens.popCachedResult(ALGORITHM_OBJECT_TRACKING));
    if (r) {
      sendPacket(true, r->xCenter, r->yCenter, r->width, r->height);
      return;
    }
  }
  sendPacket(false, 0, 0, 0, 0);
}
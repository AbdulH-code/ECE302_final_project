#include <Wire.h>
#include "DFRobot_HuskylensV2.h"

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
  Serial.write(p, 11);
  Serial.write(sum);
}

void setup() {
  Serial.begin(115200);          // to PSoC (don't use Serial.print for debug!)
  Wire.begin();
  while (!huskylens.begin(Wire)) delay(100);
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
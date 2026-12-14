#include <Wire.h>
#include <vl53l4cx_class.h>

#define XSHUT_PIN   A0
#define MAX_MM      4000
#define SEND_MS     20

VL53L4CX sensor(&Wire, XSHUT_PIN);   // use &Wire1 if on the STEMMA QT port

uint16_t distMm = 0;
bool     valid  = false;
uint32_t lastGood = 0;

void sendPacket(bool ok, uint16_t mm) {
  uint8_t p[6];
  p[0] = 0xBB; p[1] = 0x66;
  p[2] = mm >> 8; p[3] = mm & 0xFF;
  p[4] = ok ? 1 : 0;
  p[5] = (uint8_t)(p[2] + p[3] + p[4]);
  Serial1.write(p, 6);
}

void setup() {
  Serial.begin(115200);                        // USB debug to the Mac
  Serial1.begin(115200, SERIAL_8N1, RX, TX);   // UART to the PSoC (pin labeled TX)

  Wire.begin();                                // Wire1.begin(); if using STEMMA QT
  Wire.setClock(400000);

  sensor.begin();
  sensor.VL53L4CX_Off();
  sensor.InitSensor(0x12);
  sensor.VL53L4CX_StartMeasurement();
}

void loop() {
  static uint32_t lastSend = 0;

  uint8_t ready = 0;
  sensor.VL53L4CX_GetMeasurementDataReady(&ready);

  if (ready) {
    VL53L4CX_MultiRangingData_t data;
    if (sensor.VL53L4CX_GetMultiRangingData(&data) == 0) {
      int best = -1;
      uint16_t bestMm = 0xFFFF;

      for (int i = 0; i < data.NumberOfObjectsFound; i++) {
        uint16_t mm = data.RangeData[i].RangeMilliMeter;
        if (data.RangeData[i].RangeStatus == 0 && mm < bestMm && mm < MAX_MM) {
          bestMm = mm; best = i;
        }
      }

      if (best >= 0) {
        distMm = valid ? (uint16_t)(0.7f * distMm + 0.3f * bestMm) : bestMm;
        valid = true;
        lastGood = millis();
      }
    }
    sensor.VL53L4CX_ClearInterruptAndStartMeasurement();
  }

  if (valid && millis() - lastGood > 300) valid = false;

  if (millis() - lastSend >= SEND_MS) {
    lastSend = millis();
    sendPacket(valid, valid ? distMm : 0);
    Serial.println(valid ? distMm : 0);        // optional: still visible on the Mac
  }
}
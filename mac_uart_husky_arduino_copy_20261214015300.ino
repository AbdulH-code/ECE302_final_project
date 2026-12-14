// Fake-camera test: sends packets to the PSoC over hardware UART (pin 1)
// PSoC UART must be 9600 8N1. Do NOT use Serial.print in this sketch.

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
  Serial.begin(9600);
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  static uint32_t lastSend = 0;
  if (millis() - lastSend < 20) return;      // 50 Hz
  lastSend = millis();

  // 4 phases, 1.5 s each, then repeat
  uint8_t phase = (millis() / 1500) % 4;
  uint16_t x = 320, y = 240;                 // image center = no movement

  switch (phase) {
    case 0: x = 380; break;   // target right of center -> pan one way
    case 1: x = 260; break;   // target left of center  -> pan the other way
    case 2: y = 300; break;   // target below center    -> tilt one way
    case 3: y = 180; break;   // target above center    -> tilt the other way
  }

  sendPacket(true, x, y, 100, 240);
  digitalWrite(LED_BUILTIN, (millis() / 250) % 2);   // blinks while running
}
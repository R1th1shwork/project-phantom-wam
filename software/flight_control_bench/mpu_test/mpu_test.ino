/*
 * mpu_test: does my MPU6050 work? Nothing else involved, no libraries.
 *
 * WIRING (exactly as you have it):
 *   GY-521 SCL -> A4
 *   GY-521 SDA -> A5
 *   GY-521 VCC -> 5V
 *   GY-521 GND -> GND (must share ground with whatever feeds 5V)
 *
 * Why this sketch exists: the Nano's HARDWARE I2C is A4=SDA, A5=SCL, which
 * is the opposite of your wiring, so the main sketch (phantom_fc) cannot see
 * the board. This one bit-bangs the I2C on the pins you named, so it tests
 * your wiring as-is.
 *
 * How to read the result:
 *   "MPU6050 found at 0x68, WHO_AM_I = 0x68" and numbers moving when you
 *   tilt the board = your MPU and wiring are good.
 *   "nothing found" = wiring problem: check VCC, GND, and that SCL is
 *   really on A4 and SDA really on A5.
 *
 * Serial Monitor at 115200. LED: solid = working, fast blink = not found.
 */

#include <math.h>

static const uint8_t PIN_SCL = A4;   // your wiring: SCL on A4
static const uint8_t PIN_SDA = A5;   // your wiring: SDA on A5
static const uint8_t PIN_LED = LED_BUILTIN;

static uint8_t mpuAddr = 0;          // 0x68 or 0x69, found by the scan

// ===================== software I2C (open drain, never drives high) =====================
static void i2cDly() { delayMicroseconds(4); }
static void sclLow() { digitalWrite(PIN_SCL, LOW); pinMode(PIN_SCL, OUTPUT); }
static void sclHigh() { pinMode(PIN_SCL, INPUT_PULLUP); }
static void sdaLow() { digitalWrite(PIN_SDA, LOW); pinMode(PIN_SDA, OUTPUT); }
static void sdaHigh() { pinMode(PIN_SDA, INPUT_PULLUP); }

static bool i2cWriteByte(uint8_t b) {
  for (uint8_t i = 0; i < 8; i++) {
    if (b & 0x80) sdaHigh(); else sdaLow();
    i2cDly();
    sclHigh();
    i2cDly();
    sclLow();
    i2cDly();
    b = (uint8_t)(b << 1);
  }
  sdaHigh();                 // release SDA so the slave can ACK
  i2cDly();
  sclHigh();
  i2cDly();
  bool ack = (digitalRead(PIN_SDA) == LOW);
  sclLow();
  i2cDly();
  return ack;
}

static bool i2cStart(uint8_t addr) {
  sdaHigh();
  sclHigh();
  i2cDly();
  sdaLow();                  // START: SDA falls while SCL is high
  i2cDly();
  sclLow();
  i2cDly();
  return i2cWriteByte(addr);
}

static void i2cStop() {
  sdaLow();
  i2cDly();
  sclHigh();
  i2cDly();
  sdaHigh();                 // STOP: SDA rises while SCL is high
  i2cDly();
}

static uint8_t i2cReadByte(bool last) {
  uint8_t v = 0;
  sdaHigh();                 // release the bus, the slave drives the bits
  for (uint8_t i = 0; i < 8; i++) {
    sclHigh();
    i2cDly();
    v = (uint8_t)((v << 1) | (digitalRead(PIN_SDA) ? 1 : 0));
    sclLow();
    i2cDly();
  }
  if (last) sdaHigh();       // NACK after the last byte
  else sdaLow();             // ACK, more bytes coming
  i2cDly();
  sclHigh();
  i2cDly();
  sclLow();
  i2cDly();
  sdaHigh();
  return v;
}

// ===================== MPU6050 helpers =====================
static bool mpuWriteReg(uint8_t reg, uint8_t val) {
  if (!i2cStart((uint8_t)(mpuAddr << 1))) { i2cStop(); return false; }
  i2cWriteByte(reg);
  i2cWriteByte(val);
  i2cStop();
  return true;
}

static bool mpuReadRegs(uint8_t reg, uint8_t *buf, uint8_t n) {
  if (!i2cStart((uint8_t)(mpuAddr << 1))) { i2cStop(); return false; }
  i2cWriteByte(reg);
  if (!i2cStart((uint8_t)((mpuAddr << 1) | 1))) { i2cStop(); return false; }
  for (uint8_t i = 0; i < n; i++) buf[i] = i2cReadByte(i == n - 1);
  i2cStop();
  return true;
}

static bool mpuConfig() {
  if (!mpuWriteReg(0x6B, 0x00)) return false;   // wake from sleep
  if (!mpuWriteReg(0x19, 0x01)) return false;   // 500 Hz sample rate
  if (!mpuWriteReg(0x1A, 0x03)) return false;   // DLPF 44 Hz
  if (!mpuWriteReg(0x1B, 0x18)) return false;   // gyro +-2000 dps
  if (!mpuWriteReg(0x1C, 0x10)) return false;   // accel +-8g
  return true;
}

// ===================== setup =====================
void setup() {
  pinMode(PIN_SCL, INPUT_PULLUP);
  pinMode(PIN_SDA, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(115200);
  delay(300);
  Serial.println(F("mpu_test: scanning (SCL=A4, SDA=A5)..."));

  uint8_t hits = 0;
  for (uint8_t a = 1; a < 127; a++) {
    if (i2cStart((uint8_t)(a << 1))) {
      Serial.print(F("  device at 0x"));
      Serial.println(a, HEX);
      hits++;
      if (a == 0x68 || a == 0x69) mpuAddr = a;
    }
    i2cStop();
  }

  if (hits == 0) {
    Serial.println(F("NOTHING FOUND. Check: VCC->5V, GND->GND, SCL->A4, SDA->A5,"));
    Serial.println(F("and that the Nano GND is common with the 5V supply."));
    return;
  }
  if (mpuAddr == 0) {
    Serial.println(F("A device answered but not an MPU6050. GY-521 AD0 pin: leave it."));
    return;
  }

  Serial.print(F("MPU6050 found at 0x"));
  Serial.print(mpuAddr, HEX);

  uint8_t who = 0;
  if (!mpuReadRegs(0x75, &who, 1) || (who != 0x68 && who != 0x69)) {
    Serial.println(F(", but WHO_AM_I failed: wiring is flaky, check the jumper seats"));
    mpuAddr = 0;
    return;
  }
  Serial.print(F(", WHO_AM_I = 0x"));
  Serial.println(who, HEX);

  if (!mpuConfig()) {
    Serial.println(F("config writes not acknowledged: check wires again"));
    mpuAddr = 0;
    return;
  }
  Serial.println(F("MPU6050 OK. Tilt the board and watch the numbers."));
}

// ===================== loop =====================
void loop() {
  if (mpuAddr == 0) {
    digitalWrite(PIN_LED, ((millis() / 100) & 1) ? HIGH : LOW);   // fast blink = broken
    return;
  }
  digitalWrite(PIN_LED, HIGH);                                    // solid = working

  static uint32_t last = 0;
  uint32_t now = millis();
  if (now - last < 100) return;      // 10 reads per second, easy to read
  last = now;

  uint8_t b[14];
  if (!mpuReadRegs(0x3B, b, 14)) {
    Serial.println(F("read failed: loose wire"));
    return;
  }
  int16_t ax = (int16_t)((b[0] << 8) | b[1]);
  int16_t ay = (int16_t)((b[2] << 8) | b[3]);
  int16_t az = (int16_t)((b[4] << 8) | b[5]);
  int16_t t  = (int16_t)((b[6] << 8) | b[7]);
  int16_t gx = (int16_t)((b[8] << 8) | b[9]);
  int16_t gy = (int16_t)((b[10] << 8) | b[11]);
  int16_t gz = (int16_t)((b[12] << 8) | b[13]);

  float gxs = gx / 16.4f, gys = gy / 16.4f, gzs = gz / 16.4f;        // deg/s
  float axs = ax / 4096.0f, ays = ay / 4096.0f, azs = az / 4096.0f;  // g
  float roll = atan2f(ays, azs) * RAD_TO_DEG;
  float pitch = atan2f(-axs, sqrtf(ays * ays + azs * azs)) * RAD_TO_DEG;
  float tempC = t / 340.0f + 36.53f;

  Serial.print(F("gx:")); Serial.print(gxs, 1);
  Serial.print(F(" gy:")); Serial.print(gys, 1);
  Serial.print(F(" gz:")); Serial.print(gzs, 1);
  Serial.print(F(" ax:")); Serial.print(axs, 2);
  Serial.print(F(" ay:")); Serial.print(ays, 2);
  Serial.print(F(" az:")); Serial.print(azs, 2);
  Serial.print(F(" roll:")); Serial.print(roll, 1);
  Serial.print(F(" pitch:")); Serial.print(pitch, 1);
  Serial.print(F(" temp:")); Serial.println(tempC, 1);
}

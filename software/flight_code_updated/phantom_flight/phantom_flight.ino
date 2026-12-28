/*
 * Phantom levelling code, UPDATED VERSION, 28 December 2026.
 *
 * This follows the OLD design of flights 3 and 4: an Arduino Nano, four servos,
 * an M10 GPS and an MPU-6050. That design is a much older version and is no
 * longer used. This file was rewritten in December 2026. It is NOT the exact
 * file that flew. It has been tested on a laptop, and it has not been flown.
 *
 * The current version runs on a Teensy 4.1 and is still in development. It will
 * be added to this repository when it is ready. An early draft is in
 * software/phantom_v1_fc.
 *
 * Board:    Arduino Nano
 * Sensor:   MPU-6050 (GY-521), wired as in phantom_fc: SCL to A4, SDA to A5.
 *             That is the opposite of the Nano's own I2C pins, so this file
 *             talks to the sensor in software.
 * Receiver: any receiver with normal servo outputs
 *             roll D2, pitch D3, rudder D4, mode switch D5
 * GPS:      M10. GPS TX to Nano D0 (RX), 5V, GND. Unplug it while uploading.
 *             The GPS gives each reading a place. It does not steer.
 * Servos:   four. Left and right aileron share D9, elevator D10, rudder D11
 *
 * THROTTLE NEVER GOES THROUGH THIS BOARD. It goes from the receiver to the
 * speed controller, so a mistake here cannot start the motor.
 *
 * SAFETY PILOT. A second receiver and a separate changeover switch sit after
 * this board. They can take all the servos away from it at any moment.
 *
 * BENCH FIRST, PROPELLER OFF. Tilt the left wing down: the ailerons must try
 * to lift it. If they push it further down, change SIGN_ROLL.
 */
#include <Servo.h>
#include "level_core.h"
#include "gps_nmea.h"

const uint32_t GPS_BAUD = 38400;           // usual for an M10. Some modules use 9600 or 115200

const uint8_t MPU = 0x68;
const uint8_t PIN_SCL = A4, PIN_SDA = A5;
const float SIGN_ROLL = 1.0f, SIGN_PITCH = 1.0f, SIGN_YAW = 1.0f;
const float YAW_DAMP = 0.002f;             // the sensor only steadies the rudder
const uint32_t RC_LOST_MS = 500, IMU_LOST_MS = 100;

Gains gains;
GpsReader gps;
LevelAxis rollAxis, pitchAxis;
Servo aileron, elevator, rudder;

volatile uint16_t pulse[4] = {1500, 1500, 1500, 1000};
volatile uint32_t riseUs[4] = {0, 0, 0, 0}, seenMs[4] = {0, 0, 0, 0};
volatile uint8_t lastPins = 0;
float gyroZero[3] = {0, 0, 0};
uint32_t lastUs = 0, lastImuMs = 0, lastPrint = 0;

// Times the receiver pulses on D2 to D5.
ISR(PCINT2_vect) {
  uint32_t now = micros();
  uint8_t pins = PIND, changed = pins ^ lastPins;
  lastPins = pins;
  for (uint8_t i = 0; i < 4; i++) {
    uint8_t bit = 1 << (i + 2);
    if (!(changed & bit)) continue;
    if (pins & bit) { riseUs[i] = now; continue; }
    uint32_t w = now - riseUs[i];
    if (w > 800 && w < 2200) { pulse[i] = (uint16_t)w; seenMs[i] = millis(); }
  }
}

// ---- I2C in software, for SCL on A4 and SDA on A5 ----
void low(uint8_t p) { digitalWrite(p, LOW); pinMode(p, OUTPUT); }
void high(uint8_t p) { pinMode(p, INPUT_PULLUP); }
void wait() { delayMicroseconds(2); }
void i2cStart() { high(PIN_SDA); high(PIN_SCL); wait(); low(PIN_SDA); wait(); low(PIN_SCL); wait(); }
void i2cStop() { low(PIN_SDA); wait(); high(PIN_SCL); wait(); high(PIN_SDA); wait(); }
bool i2cPut(uint8_t b) {
  for (uint8_t i = 0; i < 8; i++, b <<= 1) {
    if (b & 0x80) high(PIN_SDA); else low(PIN_SDA);
    wait(); high(PIN_SCL); wait(); low(PIN_SCL);
  }
  high(PIN_SDA); wait(); high(PIN_SCL); wait();
  bool ok = digitalRead(PIN_SDA) == LOW;
  low(PIN_SCL); wait();
  return ok;
}
uint8_t i2cGet(bool more) {
  uint8_t b = 0;
  high(PIN_SDA);
  for (uint8_t i = 0; i < 8; i++) {
    wait(); high(PIN_SCL); wait();
    b = (uint8_t)((b << 1) | (digitalRead(PIN_SDA) == HIGH ? 1 : 0));
    low(PIN_SCL);
  }
  if (more) low(PIN_SDA); else high(PIN_SDA);
  wait(); high(PIN_SCL); wait(); low(PIN_SCL); high(PIN_SDA);
  return b;
}

void mpuWrite(uint8_t reg, uint8_t v) {
  i2cStart(); i2cPut(MPU << 1); i2cPut(reg); i2cPut(v); i2cStop();
}

// a in g, w in degrees a second
bool mpuRead(float a[3], float w[3]) {
  i2cStart();
  bool ok = i2cPut(MPU << 1) && i2cPut(0x3B);
  if (ok) { i2cStart(); ok = i2cPut((MPU << 1) | 1); }
  if (!ok) { i2cStop(); return false; }
  int16_t r[7];
  for (uint8_t i = 0; i < 7; i++) {
    uint8_t hi = i2cGet(true);
    r[i] = (int16_t)((hi << 8) | i2cGet(i < 6));
  }
  i2cStop();
  for (uint8_t i = 0; i < 3; i++) { a[i] = r[i] / 8192.0f; w[i] = r[i + 4] / 65.5f; }   // +-4 g, +-500 deg/s
  return true;
}

void setup() {
  Serial.begin(GPS_BAUD);                  // the GPS and the readings share this port
  high(PIN_SCL); high(PIN_SDA);
  mpuWrite(0x6B, 0x01);   // wake up
  mpuWrite(0x1A, 0x03);   // 44 Hz filter against vibration
  mpuWrite(0x1B, 0x08);   // +-500 deg/s
  mpuWrite(0x1C, 0x08);   // +-4 g
  delay(300);
  // Keep the aircraft still. This finds the gyro's zero.
  float a[3], w[3]; int n = 0;
  for (int i = 0; i < 400; i++) {
    if (mpuRead(a, w)) { for (uint8_t k = 0; k < 3; k++) gyroZero[k] += w[k]; n++; }
    delay(3);
  }
  if (n) for (uint8_t k = 0; k < 3; k++) gyroZero[k] /= n;
  for (uint8_t p = 2; p <= 5; p++) pinMode(p, INPUT_PULLUP);
  lastPins = PIND;
  PCICR |= 1 << PCIE2;
  PCMSK2 |= (1 << PCINT18) | (1 << PCINT19) | (1 << PCINT20) | (1 << PCINT21);
  aileron.attach(9, 1000, 2000); elevator.attach(10, 1000, 2000); rudder.attach(11, 1000, 2000);
  lastUs = micros();
}

void loop() {
  while (Serial.available()) gps.feed((char)Serial.read());
  uint32_t us = micros();
  if (us - lastUs < 10000) return;           // 100 times a second, twice as fast as the servos
  float dt = (us - lastUs) * 1e-6f; lastUs = us;
  uint32_t ms = millis();

  uint16_t p[4]; uint32_t s[4];
  noInterrupts();
  for (uint8_t i = 0; i < 4; i++) { p[i] = pulse[i]; s[i] = seenMs[i]; }
  interrupts();
  bool rcOk = s[0] && s[1] && ms - s[0] < RC_LOST_MS && ms - s[1] < RC_LOST_MS;
  bool assist = !rcOk || p[3] > 1500;        // switch down = stick only
  float stickR = clampf((p[0] - 1500) / 500.0f, -1, 1);
  float stickP = clampf((p[1] - 1500) / 500.0f, -1, 1);

  float stickY = rcOk ? clampf((p[2] - 1500) / 500.0f, -1, 1) : 0;

  static float a[3], w[3];
  if (mpuRead(a, w)) {
    lastImuMs = ms;
    w[0] = SIGN_ROLL * (w[0] - gyroZero[0]); w[1] = SIGN_PITCH * (w[1] - gyroZero[1]);
    w[2] = SIGN_YAW * (w[2] - gyroZero[2]);
    float r = SIGN_ROLL * atan2f(a[1], a[2]) * 57.2958f;
    float q = SIGN_PITCH * atan2f(-a[0], sqrtf(a[1] * a[1] + a[2] * a[2])) * 57.2958f;
    bool g = gravityOk(a[0], a[1], a[2]);
    rollAxis.sense(r, w[0], dt, g, gains);
    pitchAxis.sense(q, w[1], dt, g, gains);
  }
  bool imuOk = assist && lastImuMs && ms - lastImuMs < IMU_LOST_MS;

  float outR = rollAxis.command(stickR, w[0], imuOk, rcOk, gains);
  float outP = pitchAxis.command(stickP, w[1], imuOk, rcOk, gains);
  float outY = clampf(stickY - (imuOk ? YAW_DAMP * w[2] : 0), -gains.limit, gains.limit);
  aileron.writeMicroseconds(1500 + (int)(outR * 500));
  elevator.writeMicroseconds(1500 + (int)(outP * 500));
  rudder.writeMicroseconds(1500 + (int)(outY * 500));

  // Short lines in turn, so that printing never holds up the servos.
  // A,roll,pitch,radio ok,sensor ok     G,latitude,longitude,height in cm,satellites,fix
  if (ms - lastPrint > 100) {
    lastPrint = ms;
    static bool place = false;
    place = !place;
    if (place) {
      Serial.print(F("G,")); Serial.print(gps.lat); Serial.print(','); Serial.print(gps.lon); Serial.print(',');
      Serial.print(gps.altCm); Serial.print(','); Serial.print(gps.sats); Serial.print(','); Serial.println(gps.fix);
    } else {
      Serial.print(F("A,")); Serial.print(rollAxis.angle, 1); Serial.print(','); Serial.print(pitchAxis.angle, 1);
      Serial.print(','); Serial.print(rcOk); Serial.print(','); Serial.println(imuOk);
    }
  }
}

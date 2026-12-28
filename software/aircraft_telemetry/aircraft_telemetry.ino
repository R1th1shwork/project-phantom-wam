/*
 * Aircraft side of the radio link, UPDATED VERSION, 28 December 2026.
 *
 * Sends the packet that ground_receiver.ino expects, and writes every raw
 * reading to the memory card before anything is averaged or drawn.
 * Written to match the receiver. It is NOT the file that flew, and it has not
 * been flown.
 *
 * Board: Arduino Uno R4 or any board with two serial ports and 8 KB of memory
 * PMS5003 to Serial1. SCD4x and MPU-6050 on I2C. MQ-135 to A0.
 * Battery through a 5:1 divider to A1. NRF24: CE 7, CSN 8. SD card: CS 4.
 */
#include <SPI.h>
#include <SD.h>
#include <Wire.h>
#include <RF24.h>
#include <SensirionI2cScd4x.h>
#include <math.h>

RF24 radio(7, 8);
const byte address[6] = "00001";
const uint8_t MPU = 0x68, SD_CS = 4;
SensirionI2cScd4x scd;

// Must match ground_receiver.ino
struct TelemetryPacket {
  int16_t roll, pitch;             // degrees x 10
  uint16_t co2;                    // ppm
  int16_t scdTemp;                 // deg C x 10
  uint16_t scdHumidity;            // percent x 10
  uint16_t pm1_0, pm2_5, pm10;     // micrograms per cubic metre
  uint16_t mq135;                  // raw, not ppm
  uint16_t battery;                // volts x 100
  uint8_t mode, signal;
} __attribute__((packed));

TelemetryPacket t = {};
bool card = false;
char logName[13] = "RAW00.CSV";
uint32_t lastSend = 0, lastSlow = 0;

// A PMS5003 frame is 32 bytes with a checksum. Damaged frames are dropped.
bool readPms() {
  static uint8_t b[32]; static uint8_t n = 0;
  while (Serial1.available()) {
    uint8_t c = Serial1.read();
    if ((n == 0 && c != 0x42) || (n == 1 && c != 0x4D)) { n = 0; continue; }
    b[n++] = c;
    if (n < 32) continue;
    n = 0;
    uint16_t sum = 0;
    for (uint8_t i = 0; i < 30; i++) sum += b[i];
    if (sum != (uint16_t)((b[30] << 8) | b[31])) return false;
    t.pm1_0 = (b[10] << 8) | b[11];
    t.pm2_5 = (b[12] << 8) | b[13];
    t.pm10 = (b[14] << 8) | b[15];
    return true;
  }
  return false;
}

void readTilt() {
  Wire.beginTransmission(MPU); Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom((int)MPU, 6) != 6) return;
  int16_t r[3];
  for (uint8_t i = 0; i < 3; i++) { uint8_t hi = Wire.read(); r[i] = (int16_t)((hi << 8) | Wire.read()); }
  float x = r[0], y = r[1], z = r[2];
  t.roll = (int16_t)(atan2f(y, z) * 572.958f);
  t.pitch = (int16_t)(atan2f(-x, sqrtf(y * y + z * z)) * 572.958f);
}

void setup() {
  Serial.begin(115200); Serial1.begin(9600); Wire.begin();
  Wire.beginTransmission(MPU); Wire.write(0x6B); Wire.write(0x01); Wire.endTransmission();
  scd.begin(Wire, 0x62); scd.startPeriodicMeasurement();
  card = SD.begin(SD_CS);
  if (card) {
    for (uint8_t i = 0; i < 100; i++) {        // a new file for every flight
      logName[3] = '0' + i / 10; logName[4] = '0' + i % 10;
      if (!SD.exists(logName)) break;
    }
    File f = SD.open(logName, FILE_WRITE);
    if (f) { f.println(F("ms,roll,pitch,co2,temp,hum,pm1,pm25,pm10,mq135,battery")); f.close(); }
  } else Serial.println(F("NO CARD, DO NOT FLY"));
  if (!radio.begin()) Serial.println(F("NO RADIO"));
  radio.openWritingPipe(address);
  radio.setPALevel(RF24_PA_LOW); radio.setDataRate(RF24_1MBPS);
  radio.setChannel(76); radio.setAutoAck(false); radio.stopListening();
}

void loop() {
  readPms();
  uint32_t ms = millis();
  if (ms - lastSlow > 5000) {                  // the CO2 sensor is slow
    lastSlow = ms;
    bool ready = false; uint16_t c = 0; float T = 0, H = 0;
    if (scd.getDataReadyStatus(ready) == 0 && ready && scd.readMeasurement(c, T, H) == 0 && c) {
      t.co2 = c; t.scdTemp = (int16_t)(T * 10); t.scdHumidity = (uint16_t)(H * 10);
    }
  }
  if (ms - lastSend < 200) return;
  lastSend = ms;
  readTilt();
  t.mq135 = analogRead(A0);
  t.battery = (uint16_t)(analogRead(A1) * (5.0f * 5.0f * 100.0f / 1023.0f));
  if (card) {                                  // raw first, radio second
    File f = SD.open(logName, FILE_WRITE);
    if (f) {
      f.print(ms); f.print(','); f.print(t.roll / 10.0f); f.print(','); f.print(t.pitch / 10.0f); f.print(',');
      f.print(t.co2); f.print(','); f.print(t.scdTemp / 10.0f); f.print(','); f.print(t.scdHumidity / 10.0f); f.print(',');
      f.print(t.pm1_0); f.print(','); f.print(t.pm2_5); f.print(','); f.print(t.pm10); f.print(',');
      f.print(t.mq135); f.print(','); f.println(t.battery / 100.0f); f.close();
    }
  }
  radio.write(&t, sizeof(t));
}

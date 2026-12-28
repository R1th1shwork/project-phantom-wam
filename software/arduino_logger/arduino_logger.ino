// Sky Base, cut down to one page. Arduino Uno R3.
#include <SoftwareSerial.h>
#include <SD.h>

SoftwareSerial pms(2, 3);          // PMS5003 particle sensor
const int GAS_PIN = A0;            // MQ-135, a raw index and not ppm
const int CARD_PIN = 10;
unsigned long last = 0;

// A PMS5003 frame is 32 bytes. Bytes 12 and 13 hold PM2.5.
bool readPm25(uint16_t &pm25) {
  uint8_t b[32];
  while (pms.available() && pms.peek() != 0x42) pms.read();
  if (pms.available() < 32) return false;
  pms.readBytes(b, 32);
  uint16_t sum = 0;
  for (int i = 0; i < 30; i++) sum += b[i];
  if (sum != (uint16_t)(b[30] << 8 | b[31])) return false;  // damaged frame
  pm25 = b[12] << 8 | b[13];
  return true;
}

void setup() {
  Serial.begin(9600);
  pms.begin(9600);
  if (!SD.begin(CARD_PIN)) Serial.println("NO CARD, DO NOT FLY");
}

void loop() {
  uint16_t pm25;
  if (millis() - last < 1000 || !readPm25(pm25)) return;
  last = millis();
  int gas = analogRead(GAS_PIN);
  File f = SD.open("flight.csv", FILE_WRITE);
  if (f) {                         // the card keeps it if the radio dies
    f.print(last); f.print(','); f.print(pm25); f.print(','); f.println(gas);
    f.close();
  }
  Serial.print(pm25); Serial.print(','); Serial.println(gas);
}

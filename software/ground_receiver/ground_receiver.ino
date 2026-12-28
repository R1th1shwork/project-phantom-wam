/*
 * TFCS-1: Ground Station Receiver
 * Arduino Nano + NRF24L01 + 0.96" OLED
 * U8g2 library (low RAM usage)
 */

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <Wire.h>
#include <U8g2lib.h>

// ============================================
// OLED (page mode = low RAM)
// ============================================
U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// ============================================
// NRF
// ============================================
#define NRF_CE 7
#define NRF_CSN 8
RF24 radio(NRF_CE, NRF_CSN);
const byte address[6] = "00001";

// ============================================
// PACKET (MUST MATCH PLANE)
// ============================================
struct TelemetryPacket {
  int16_t roll;
  int16_t pitch;
  uint16_t co2;
  int16_t scdTemp;
  uint16_t scdHumidity;
  uint16_t pm1_0;
  uint16_t pm2_5;
  uint16_t pm10;
  uint16_t mq135;
  uint16_t battery;
  uint8_t mode;
  uint8_t signal;
} __attribute__((packed));

TelemetryPacket packet;

// ============================================
// STATE
// ============================================
bool rfConnected = false;
unsigned long lastPacket = 0;
int page = 0;
unsigned long pageTimer = 0;
int packetsReceived = 0;
int packetsLost = 0;
unsigned long lastPacketCount = 0;
int lastCount = 0;

// ============================================
// SETUP
// ============================================
void setup() {
  Serial.begin(115200);
  delay(500);

  // ---- NRF FIRST (before OLED) ----
  if (!radio.begin()) {
    Serial.println(F("NRF FAILED"));
    while (1);
  }
  radio.openReadingPipe(0, address);
  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_1MBPS);
  radio.setChannel(76);
  radio.setAutoAck(false);
  radio.startListening();
  Serial.println(F("NRF OK"));

  // ---- OLED SECOND ----
  u8g2.begin();
  Serial.println(F("OLED OK"));

  // ---- BOOT SCREEN ----
  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_ncenB14_tr);
    u8g2.drawStr(20, 25, "MERCURY");
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(30, 45, "TELEMETRY RX");
  } while (u8g2.nextPage());
  delay(1500);

  Serial.println(F("=== GROUND STATION READY ==="));
}

// ============================================
// LOOP
// ============================================
void loop() {
  // ---- RECEIVE ----
  if (radio.available()) {
    radio.read(&packet, sizeof(packet));
    lastPacket = millis();
    rfConnected = true;
    packetsReceived++;
  }

  // ---- SIGNAL TIMEOUT ----
  if (millis() - lastPacket > 2000) {
    rfConnected = false;
  }

  // ---- PACKET LOSS COUNTER (every 5 sec) ----
  if (millis() - lastPacketCount > 5000) {
    lastPacketCount = millis();
    packetsLost = (packetsReceived - lastCount) < 100 ? (100 - (packetsReceived - lastCount)) : 0;
    lastCount = packetsReceived;
  }

  // ---- PAGE ROTATION (every 2 sec) ----
  if (millis() - pageTimer > 2000) {
    pageTimer = millis();
    page = (page + 1) % 6;
  }

  // ---- DRAW ----
  u8g2.firstPage();
  do {
    drawHeader();
    switch (page) {
      case 0: drawCO2(); break;
      case 1: drawTempHum(); break;
      case 2: drawPM(); break;
      case 3: drawAttitude(); break;
      case 4: drawGas(); break;
      case 5: drawStatus(); break;
    }
  } while (u8g2.nextPage());

  delay(20);
}

// ============================================
// HEADER
// ============================================
void drawHeader() {
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 8, "MERCURY");

  // Signal dot
  if (rfConnected) {
    u8g2.drawDisc(100, 4, 2);
  } else {
    u8g2.drawCircle(100, 4, 2);
  }

  // Page indicator
  char buf[8];
  sprintf(buf, "%d/6", page + 1);
  u8g2.drawStr(112, 8, buf);

  u8g2.drawLine(0, 11, 128, 11);
}

// ============================================
// PAGE 1: CO2
// ============================================
void drawCO2() {
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 22, "CO2 LEVEL");

  u8g2.setFont(u8g2_font_logisoso24_tn);
  char buf[10];
  if (rfConnected) sprintf(buf, "%d", packet.co2);
  else strcpy(buf, "----");
  u8g2.drawStr(5, 52, buf);

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(95, 48, "ppm");

  // Status bar
  if (rfConnected) {
    int w = map(packet.co2, 400, 2000, 0, 128);
    w = constrain(w, 0, 128);
    u8g2.drawFrame(0, 56, 128, 7);
    u8g2.drawBox(1, 57, w - 2, 5);
  }
}

// ============================================
// PAGE 2: TEMP + HUMIDITY
// ============================================
void drawTempHum() {
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 22, "SCD40 TEMP/HUM");

  char buf[12];
  u8g2.setFont(u8g2_font_logisoso20_tn);
  if (rfConnected) sprintf(buf, "%.1f", packet.scdTemp / 10.0);
  else strcpy(buf, "--.-");
  u8g2.drawStr(5, 48, buf);

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(95, 44, "C");

  if (rfConnected) sprintf(buf, "%.1f%%", packet.scdHumidity / 10.0);
  else strcpy(buf, "--.-%");
  u8g2.drawStr(0, 62, buf);
  u8g2.drawStr(85, 62, "HUM");
}

// ============================================
// PAGE 3: PM
// ============================================
void drawPM() {
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 22, "PM SENSOR");

  char buf[20];
  if (rfConnected) {
    sprintf(buf, "PM1.0: %d", packet.pm1_0); u8g2.drawStr(0, 34, buf);
    sprintf(buf, "PM2.5: %d", packet.pm2_5); u8g2.drawStr(0, 46, buf);
    sprintf(buf, "PM10 : %d", packet.pm10);  u8g2.drawStr(0, 58, buf);
  } else {
    u8g2.drawStr(0, 34, "PM1.0: ---");
    u8g2.drawStr(0, 46, "PM2.5: ---");
    u8g2.drawStr(0, 58, "PM10 : ---");
  }
}

// ============================================
// PAGE 4: ATTITUDE
// ============================================
void drawAttitude() {
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 22, "ATTITUDE");

  u8g2.drawStr(0, 36, "ROLL:");
  u8g2.drawStr(70, 36, "PITCH:");

  char buf[12];
  u8g2.setFont(u8g2_font_logisoso20_tn);

  if (rfConnected) sprintf(buf, "%.1f", packet.roll / 10.0);
  else strcpy(buf, "--.-");
  u8g2.drawStr(0, 58, buf);

  if (rfConnected) sprintf(buf, "%.1f", packet.pitch / 10.0);
  else strcpy(buf, "--.-");
  u8g2.drawStr(70, 58, buf);
}

// ============================================
// PAGE 5: GAS / MQ135
// ============================================
void drawGas() {
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 22, "MQ-135 GAS");

  u8g2.setFont(u8g2_font_logisoso24_tn);
  char buf[12];
  if (rfConnected) sprintf(buf, "%d", packet.mq135);
  else strcpy(buf, "----");
  u8g2.drawStr(15, 52, buf);

  // Warning if high
  if (rfConnected && packet.mq135 > 500) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(85, 48, "HIGH");
  }
}

// ============================================
// PAGE 6: STATUS
// ============================================
void drawStatus() {
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 22, "SYSTEM");

  char buf[20];
  if (rfConnected) {
    sprintf(buf, "BAT: %.2fV", packet.battery / 100.0); u8g2.drawStr(0, 36, buf);
    sprintf(buf, "MODE: %d", packet.mode);              u8g2.drawStr(0, 48, buf);
    sprintf(buf, "RX: %d", packetsReceived);            u8g2.drawStr(0, 60, buf);
  } else {
    u8g2.drawStr(0, 36, "BAT: --.--V");
    u8g2.drawStr(0, 48, "MODE: -");
    u8g2.drawStr(0, 60, "NO SIGNAL");
  }
}
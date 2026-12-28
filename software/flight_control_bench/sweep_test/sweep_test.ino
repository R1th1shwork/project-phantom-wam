// ============================================================
//  sweep_test.ino  --  set control surfaces by angle, by hand
//
//  Type an angle in the Serial Monitor and the surface moves
//  to it, so YOU decide how far the plane can go and check
//  what each angle looks like on the real surface.
//
//  No MPU, no radio. Servos + Serial Monitor only.
//
//  WIRING (same as the rest of the project):
//    both aileron servos -> pin 9
//    elevator            -> pin 10
//    rudder              -> pin 11
//    5V + GND from your rail, common ground with the Nano
//
//  SERIAL MONITOR: 115200 baud, end-of-line = Both NL & CR
//  Type a letter + angle in DEGREES, then Enter:
//
//    a30    aileron to +30 deg        a-30   aileron to -30
//    e20    elevator to +20 deg       e-20   elevator to -20
//    r40    rudder to +40 deg         r-40   rudder to -40
//    x25    ALL THREE to +25 deg      x-25   all three to -25
//    0      center everything (any letter alone does this too:
//           a, e, r, x with no number)
//    h      help / list of commands
//    p      print where each surface is right now
//
//  Positive = one direction, negative = the other. Zero =
//  center. Start small (a10) and work up. The angle you type
//  is converted to servo microseconds at 0.18 deg/us
//  (1000us = 90 deg est.) and hard-capped at 1000..2000us so
//  it can never over-travel and snap a linkage. If your
//  requested angle is capped, it tells you.
//
//  Motion is speed-limited (350 us/s) so it always moves soft.
// ============================================================

#include <Servo.h>

// ---------- pins ----------
const uint8_t PIN_AIL = 9;    // BOTH aileron servos share this pin
const uint8_t PIN_ELE = 10;
const uint8_t PIN_RUD = 11;

// ---------- geometry ----------
const uint16_t CEN      = 1500;   // center pulse, us
const uint16_t HARD_MIN = 1000;   // absolute never-exceed limits
const uint16_t HARD_MAX = 2000;
const float    DEG_PER_US = 0.18f;// ~1000us = 90 deg estimate
const uint16_t RATE     = 350;    // us per second -- soft motion

// ---------- state ----------
Servo sAil, sEle, sRud;
uint16_t us[3]     = {CEN, CEN, CEN};   // where each surface is NOW
uint16_t target[3] = {CEN, CEN, CEN};   // where it is heading

// ---------- helpers ----------
const char* axisName(uint8_t i) {
  return i == 0 ? "ail" : (i == 1 ? "ele" : "rud");
}

void writeServo(uint8_t i, uint16_t v) {
  if (i == 0)      sAil.writeMicroseconds(v);
  else if (i == 1) sEle.writeMicroseconds(v);
  else             sRud.writeMicroseconds(v);
}

float degOf(uint16_t v) {
  return ((float)((int)v - (int)CEN)) * DEG_PER_US;
}

// requested degrees -> clamped microseconds, for axis i
uint16_t usForAngle(float deg) {
  long us = (long)((float)CEN + deg / DEG_PER_US);
  if (us < HARD_MIN) us = HARD_MIN;
  if (us > HARD_MAX) us = HARD_MAX;
  return (uint16_t)us;
}

void printStatus() {
  for (uint8_t i = 0; i < 3; i++) {
    Serial.print(axisName(i));
    Serial.print(F(": "));
    Serial.print(us[i]);
    Serial.print(F("us  ("));
    Serial.print(degOf(us[i]), 1);
    Serial.print(F(" deg)   -> "));
    Serial.print(target[i]);
    Serial.println(F("us"));
  }
}

void setAngle(uint8_t idx, float deg) {   // 0/1/2 single, 3 = all
  bool all = (idx >= 3);
  uint16_t want = usForAngle(deg);

  // tell them if the hard cap silently reduced their request
  long raw = (long)((float)CEN + deg / DEG_PER_US);
  if (raw < HARD_MIN || raw > HARD_MAX) {
    Serial.print(F("[cap] "));
    Serial.print(deg, 1);
    Serial.print(F("deg would be "));
    Serial.print(raw);
    Serial.print(F("us -> capped to "));
    Serial.print(want);
    Serial.print(F("us ("));
    Serial.print(degOf(want), 1);
    Serial.println(F(" deg max)"));
  }

  for (uint8_t i = 0; i < 3; i++) {
    if (!(all || i == idx)) continue;
    target[i] = want;
    if (!all) {
      Serial.print(axisName(i));
      Serial.print(F(" -> "));
      Serial.print(want);
      Serial.print(F("us ("));
      Serial.print(degOf(want), 1);
      Serial.println(F(" deg)"));
    }
  }
  if (all) {
    Serial.print(F("ALL -> "));
    Serial.print(want);
    Serial.print(F("us ("));
    Serial.print(degOf(want), 1);
    Serial.println(F(" deg)"));
  }
}

void centerAll() {
  for (uint8_t i = 0; i < 3; i++) target[i] = CEN;
  Serial.println(F("centered (1500us)"));
}

// parse "-12.5" -> -12.5 ; returns false if no digits
bool parseFloat(const char* s, float* out) {
  bool any = false;
  bool neg = false;
  float v = 0;
  float frac = 0, place = 0.1f;
  bool afterDot = false;
  if (*s == '-') { neg = true; s++; }
  else if (*s == '+') { s++; }
  while (*s) {
    if (*s >= '0' && *s <= '9') {
      if (afterDot) { frac += (*s - '0') * place; place *= 0.1f; }
      else          { v = v * 10 + (*s - '0'); }
      any = true;
    }
    else if (*s == '.') { if (afterDot) return false; afterDot = true; }
    else return false;
    s++;
  }
  v += frac;
  if (!any) return false;
  *out = neg ? -v : v;
  return true;
}

void setup() {
  Serial.begin(115200);
  sAil.attach(PIN_AIL);
  sEle.attach(PIN_ELE);
  sRud.attach(PIN_RUD);
  for (uint8_t i = 0; i < 3; i++) { us[i] = target[i] = CEN; writeServo(i, CEN); }
  delay(500);                            // let servos grab center

  Serial.println();
  Serial.println(F("=== angle_test: type an angle, servo goes there ==="));
  Serial.println(F("115200 baud, line ending: Both NL & CR"));
  Serial.println();
  Serial.println(F("a30 e-20 r40 x25   set angle in degrees"));
  Serial.println(F("a / e / r / x / 0  center"));
  Serial.println(F("h = help,  p = status"));
  Serial.println();
  printStatus();
}

void loop() {
  // ---- read one command line ----
  static char buf[16];
  static uint8_t len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (len == 0) continue;
      buf[len] = 0;
      len = 0;

      char axis = buf[0];
      if (axis >= 'A' && axis <= 'Z') axis += 32;   // accept capitals
      uint8_t idx = 99;
      if (axis == 'a') idx = 0;
      else if (axis == 'e') idx = 1;
      else if (axis == 'r') idx = 2;
      else if (axis == 'x') idx = 3;

      if (axis == 'p') { printStatus(); continue; }
      if (axis == 'h') {
        Serial.println(F("a<deg> e<deg> r<deg> x<deg> = set angle"));
        Serial.println(F("a e r x alone or 0 = center   p = status"));
        Serial.println(F("range: any angle, capped at 1000..2000us"));
        continue;
      }
      if (axis == '0') { centerAll(); continue; }

      if (idx == 99) {
        Serial.print(F("? unknown cmd '"));
        Serial.print(buf);
        Serial.println(F("'  (h for help)"));
        continue;
      }

      const char* num = buf + 1;
      while (*num == ' ') num++;
      if (*num == 0) {              // bare letter = center that axis
        if (idx == 3) centerAll();
        else { target[idx] = CEN; Serial.print(axisName(idx)); Serial.println(F(" centered")); }
        continue;
      }
      float deg = 0;
      if (!parseFloat(num, &deg)) {
        Serial.print(F("? bad number '"));
        Serial.print(num);
        Serial.println(F("'  example: a30  e-15"));
        continue;
      }
      setAngle(idx, deg);
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = c;
    }
  }

  // ---- soft slew toward targets ----
  static uint32_t lastUs = 0;
  uint32_t nowUs = micros();
  uint32_t dtUs = nowUs - lastUs;
  lastUs = nowUs;

  static uint32_t acc = 0;
  acc += (uint32_t)RATE * dtUs;                 // (us/s) * us
  uint16_t step = (uint16_t)(acc / 1000000UL);
  acc -= (uint32_t)step * 1000000UL;
  if (step == 0) return;

  for (uint8_t i = 0; i < 3; i++) {
    if (us[i] == target[i]) continue;
    if (us[i] < target[i]) {
      us[i] = (uint16_t)(us[i] + step > target[i] ? target[i] : us[i] + step);
    } else {
      us[i] = (uint16_t)(us[i] - step < target[i] ? target[i] : us[i] - step);
    }
    writeServo(i, us[i]);
  }
}

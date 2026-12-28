/*
 * servo_demo: just moves the servos. No MPU, no radio.
 *
 * WIRING:
 *   Both aileron servos signal -> pin 9 (two plugs, one pin)
 *   Elevator servo signal      -> pin 10
 *   Rudder servo signal        -> pin 11
 *   Servo power + GND from your 5V rail, GND common with the Nano.
 *
 * Safe: never moves more than 200us from center, always soft (600us per
 * second). Sequence loops forever: aileron, elevator, rudder, bow.
 */

#include <Servo.h>

static const uint8_t PIN_AIL = 9;    // both aileron servos share this pin
static const uint8_t PIN_ELE = 10;
static const uint8_t PIN_RUD = 11;

static const int CEN = 1500;
static const int SAFE = 200;             // hard cap from center (1300..1700)
static const unsigned int SPEED = 600;   // us per second, soft movement
static const unsigned int PAUSE = 350;   // ms rest at each pose
static const unsigned int TICK = 10;     // ms between updates

struct Step { int ail, ele, rud; };
static const Step SEQ[] = {
  {CEN - SAFE, CEN,       CEN},        // aileron left
  {CEN + SAFE, CEN,       CEN},        // aileron right
  {CEN,        CEN,       CEN},        // center
  {CEN,        CEN - SAFE, CEN},       // elevator down
  {CEN,        CEN + SAFE, CEN},       // elevator up
  {CEN,        CEN,       CEN},        // center
  {CEN,        CEN,       CEN - SAFE}, // rudder left
  {CEN,        CEN,       CEN + SAFE}, // rudder right
  {CEN,        CEN,       CEN},        // center
  {CEN,        CEN - 100, CEN},        // bow
  {CEN,        CEN,       CEN},        // center
};
static const uint8_t N = sizeof(SEQ) / sizeof(SEQ[0]);

static Servo sAil, sEle, sRud;
static int pos[3] = {CEN, CEN, CEN};
static uint8_t idx = 0;
static unsigned long lastTick = 0, pauseUntil = 0;

static bool moveOne(Servo &s, int &cur, int tgt, int maxStep) {
  if (cur == tgt) return true;
  int d = tgt - cur;
  if (d > maxStep) d = maxStep;
  else if (d < -maxStep) d = -maxStep;
  cur += d;
  s.writeMicroseconds(cur);
  return cur == tgt;
}

void setup() {
  sAil.attach(PIN_AIL);
  sEle.attach(PIN_ELE);
  sRud.attach(PIN_RUD);
  sAil.writeMicroseconds(CEN);
  sEle.writeMicroseconds(CEN);
  sRud.writeMicroseconds(CEN);
}

void loop() {
  unsigned long now = millis();
  if (now - lastTick < TICK) return;
  int maxStep = (int)(SPEED * (now - lastTick) / 1000UL);
  if (maxStep < 1) maxStep = 1;
  lastTick = now;

  const Step &t = SEQ[idx];
  bool a = moveOne(sAil, pos[0], t.ail, maxStep);
  bool e = moveOne(sEle, pos[1], t.ele, maxStep);
  bool r = moveOne(sRud, pos[2], t.rud, maxStep);

  if (a && e && r) {
    if (pauseUntil == 0) pauseUntil = now + PAUSE;
    else if (now >= pauseUntil) {
      idx++;
      if (idx >= N) idx = 0;
      pauseUntil = 0;
    }
  }
}

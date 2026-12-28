/*
 * PhantomFC for Arduino Uno / Nano
 * MPU + 4 servos, no radio, no ESC, no libraries besides math.
 * Talks to the MPU6050 over SOFTWARE I2C on the pins YOU wired:
 *   SCL -> A4, SDA -> A5 (the Nano's hardware I2C is the opposite,
 *   which is why this uses bit-banged I2C, same as the working mpu_test).
 *
 * WIRING (prop off, always):
 *   R12F 5V -> Nano 5V        R12F GND -> Nano GND   (power only, no signal wires)
 *   GY-521: SCL->A4, SDA->A5, VCC->5V, GND->GND
 *   Both aileron servos signal -> pin 9 (the two aileron servos share this one pin)
 *   Elevator servo signal      -> pin 10
 *   Rudder servo signal        -> pin 11
 *   Servo power from the 5V rail, signal wires to the Nano only.
 *
 * WHAT IT DOES (MPU + servos only, no radio anywhere):
 *   The servos FOLLOW the MPU6050 rotation: tilt the board and the surface
 *   moves to the matching angle and holds it. Corrections are capped at
 *   SAFE_DEG (safe throw, cannot snap a servo or break linkage) and every
 *   move is speed limited (SLEW_US_PER_SEC) so turnings are soft.
 *
 * IF THE MPU IS NOT WORKING (not found at boot, bad wiring, or lost while
 * running): the show sequence loops forever so the servos keep moving, and
 * the LED blinks FAST so you know the gyro is off. The board prints an I2C
 * scan at boot and retries every 3 seconds, so once the wiring is right it
 * recovers by itself, no reset needed.
 *
 * LED: solid = running, fast blink = MPU not working (show loop),
 *      medium blink = demo running, slow blink = idle display mode.
 *
 * SHOW DEMO: auto-runs at power-on, replay any time by holding the plane
 * steep (45 degrees, either way) for 2 seconds.
 *
 * IDLE DISPLAY MODE: after the plane sits STILL for IDLE_ENTER_MS (60 s)
 * it starts a slow random surface show (display mode). Pick it up -- any
 * real movement -- and it wakes instantly and goes back to active MPU
 * correction. Set it down again and after IDLE_RETURN_MS (10 s) of no
 * movement the display comes back by itself. Only runs when the gyro is
 * healthy; MPU failure still falls back to the looping show.
 *
 * Serial 115200: 'd' toggles debug, 'z' re-zeros the gyro (plane still).
 * If a surface moves for the wrong rotation or backwards: flip its SGN_*
 * sign, or change AX_ROLL / AX_PITCH / AX_YAW (0=X, 1=Y, 2=Z of the GY-521).
 */

#include <Servo.h>
#include <math.h>

// ===================== CONFIG =====================
// Both aileron servos plug into PIN_AIL_SRV (one pin, two servo plugs)
static const uint8_t PIN_AIL_SRV = 9, PIN_ELE_SRV = 10, PIN_RUD_SRV = 11;
static const uint8_t PIN_LED = LED_BUILTIN;
static const uint16_t SRV_MIN_US = 1000, SRV_MAX_US = 2000;

static const uint16_t LOOP_HZ = 250;

// ---- SAFE MOVEMENT LIMITS (the anti-break settings) ----
// Servo: 1000..2000 us = 180 deg, so 400 us from center = 72 deg of servo
// horn at most. Nothing the code does can exceed this, and the hard
// servo range 1000..2000 is never touched (1100..1900 is the real cap).
static const float MAX_DEFLECT = 400.0f;    // us, hard cap on every output
static const float SAFE_ANGLE = 40.0f;      // deg of tilt that counts fully
static const uint16_t SLEW_US_PER_SEC = 3000;  // max output speed: fast but not instant

// ---- control gains (aggressive by design: tilt = surface angle) ----
static const float KP_ANGLE = 10.0f;  // us of deflection per deg of tilt:
                                      // 40 deg tilt = full throw, fast
static const float KD_RATE = 0.8f;    // us per deg/s, damps the movement
static const float KY_RATE = 2.5f;    // yaw: us per deg/s (rate only, no angle ref)
static const float ANGLE_TAU = 0.1f;  // seconds, filter: snappy tracking

// ---- anti-twitch (resting noise must not wiggle the surfaces) ----
static const float DEADBAND_DEG = 2.0f;  // tilt error inside this = no correction
static const float DEADBAND_DPS = 5.0f;  // gyro rate inside this = 0
static const int16_t DITHER_US = 10;     // ignore target wobbles this small

// Demo gesture: hold the plane this steep for this long
static const float GESTURE_ANGLE = 45.0f;
static const uint32_t GESTURE_MS = 2000;

// ---- idle display mode (sits still -> random show, pick up -> work) ----
static const uint32_t IDLE_ENTER_MS = 60000;  // still this long -> display starts
static const uint32_t IDLE_RETURN_MS = 10000; // still this long -> display again
static const float MOTION_DPS = 8.0f;    // gyro sum (deg/s) that counts as moved
static const uint32_t WAKE_CONFIRM_MS = 250;  // motion must last this long to count
                                              // (table bumps don't restart the wait)
static const float WAKE_TILT = 6.0f;     // deg tilt away from rest = picked up
static const float DISPLAY_THROW = 250.0f;  // us wander amplitude (inside the cap)
static const uint16_t DISPLAY_SLEW = 600;   // us/s: slow and showy
static const uint32_t DISPLAY_STEP_MIN = 1200, DISPLAY_STEP_MAX = 2600;

// MPU6050 axis mapping: 0 = X, 1 = Y, 2 = Z of the GY-521 as mounted.
static const uint8_t AX_ROLL = 0, AX_PITCH = 1, AX_YAW = 2;
static const float SGN_ROLL = +1.0f, SGN_PITCH = +1.0f, SGN_YAW = +1.0f;

// Servo direction (-1 reverses) and mechanical trim (us)
static const float SGN_AIL = +1.0f, SGN_ELE = +1.0f, SGN_RUD = +1.0f;
static const int16_t CEN_AIL = 1500, CEN_ELE = 1500, CEN_RUD = 1500;
static const int16_t TRIM_AIL = 0, TRIM_ELE = 0, TRIM_RUD = 0;

// Show demo: surfaces only, in order, inside the safe range
struct DemoStep { int16_t ail, ele, rud; uint16_t ms; };
static const DemoStep DEMO[] = {
  {1150, 1500, 1500, 700},   // aileron left, hard
  {1850, 1500, 1500, 700},   // aileron right, hard
  {1500, 1500, 1500, 250},   // center
  {1500, 1150, 1500, 700},   // elevator down
  {1500, 1850, 1500, 700},   // elevator up
  {1500, 1500, 1500, 250},   // center
  {1500, 1500, 1150, 700},   // rudder left
  {1500, 1500, 1850, 700},   // rudder right
  {1500, 1500, 1500, 250},   // center
  {1500, 1250, 1500, 600},   // bow
  {1500, 1500, 1500, 400},   // settle, hold neutral
};
static const uint8_t DEMO_N = sizeof(DEMO) / sizeof(DEMO[0]);

static bool debugOn = true;
static const uint16_t PRINT_MS = 50;

// ===================== software I2C (your wiring: SCL on A4, SDA on A5) =====================
static const uint8_t PIN_SCL = A4;
static const uint8_t PIN_SDA = A5;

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

// ===================== MPU6050 over software I2C =====================
static const uint8_t MPU_ADDR = 0x68;
static const float GYRO_DPS = 1.0f / 16.4f;   // +-2000 dps
static const float ACCEL_G = 1.0f / 4096.0f;   // +-8g

static uint8_t mpuAddr = 0;      // 0x68 or 0x69 once found, 0 = missing
static bool mpuOk = false;
static int16_t biasG[3] = {0, 0, 0};
static uint8_t mpuFails = 0;

static bool mpuWriteReg(uint8_t reg, uint8_t val) {
  if (mpuAddr == 0) return false;
  if (!i2cStart((uint8_t)(mpuAddr << 1))) { i2cStop(); return false; }
  i2cWriteByte(reg);
  i2cWriteByte(val);
  i2cStop();
  return true;
}

static bool mpuReadRegs(uint8_t reg, uint8_t *buf, uint8_t n) {
  if (mpuAddr == 0) return false;
  if (!i2cStart((uint8_t)(mpuAddr << 1))) { i2cStop(); return false; }
  i2cWriteByte(reg);
  if (!i2cStart((uint8_t)((mpuAddr << 1) | 1))) { i2cStop(); return false; }
  for (uint8_t i = 0; i < n; i++) buf[i] = i2cReadByte(i == n - 1);
  i2cStop();
  return true;
}

static bool mpuInit() {
  mpuAddr = 0;
  // probe the two possible MPU6050 addresses
  const uint8_t cands[2] = {MPU_ADDR, 0x69};
  for (uint8_t i = 0; i < 2 && mpuAddr == 0; i++) {
    if (i2cStart((uint8_t)(cands[i] << 1))) mpuAddr = cands[i];
    i2cStop();
  }
  if (mpuAddr == 0) return false;
  uint8_t who = 0;
  if (!mpuReadRegs(0x75, &who, 1) || (who != 0x68 && who != 0x69)) {
    mpuAddr = 0;
    return false;
  }
  if (!mpuWriteReg(0x6B, 0x00)) return false;   // wake
  if (!mpuWriteReg(0x19, 0x01)) return false;   // 500 Hz
  if (!mpuWriteReg(0x1A, 0x03)) return false;   // DLPF 44 Hz
  if (!mpuWriteReg(0x1B, 0x18)) return false;   // gyro +-2000 dps
  if (!mpuWriteReg(0x1C, 0x10)) return false;   // accel +-8g
  delay(50);                                    // sensor settle
  return true;
}

static bool mpuReadRaw(int16_t out[7]) {
  if (mpuAddr == 0) return false;
  uint8_t b[14];
  if (!mpuReadRegs(0x3B, b, 14)) return false;
  out[0] = (int16_t)((b[0] << 8) | b[1]);
  out[1] = (int16_t)((b[2] << 8) | b[3]);
  out[2] = (int16_t)((b[4] << 8) | b[5]);
  out[3] = (int16_t)((b[6] << 8) | b[7]);
  out[4] = (int16_t)((b[8] << 8) | b[9]);
  out[5] = (int16_t)((b[10] << 8) | b[11]);
  out[6] = (int16_t)((b[12] << 8) | b[13]);
  return true;
}

// shows what is actually on the I2C bus when the gyro is missing
static void scanI2C() {
  Serial.println(F("I2C scan (SCL=A4, SDA=A5):"));
  uint8_t found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    if (i2cStart((uint8_t)(a << 1))) {
      Serial.print(F("  device at 0x"));
      Serial.println(a, HEX);
      found++;
    }
    i2cStop();
  }
  if (found == 0) Serial.println(F("  nothing found: check 5V, GND, SCL->A4, SDA->A5"));
}

static bool gyroCalibrate() {
  int32_t sum[3] = {0, 0, 0};
  const uint16_t N = 200;
  for (uint16_t i = 0; i < N; i++) {
    int16_t r[7];
    if (!mpuReadRaw(r)) return false;
    sum[0] += r[4];
    sum[1] += r[5];
    sum[2] += r[6];
    digitalWrite(PIN_LED, (i / 25) & 1);
    delay(2);
  }
  biasG[0] = (int16_t)(sum[0] / N);
  biasG[1] = (int16_t)(sum[1] / N);
  biasG[2] = (int16_t)(sum[2] / N);
  digitalWrite(PIN_LED, LOW);
  return true;
}

// ===================== helpers =====================
static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// smooth deadband: 0 inside +/-db, linear outside (no jump at the edge)
static float deadband(float v, float db) {
  if (v > db) return v - db;
  if (v < -db) return v + db;
  return 0.0f;
}
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }

// soft move: never step more than SLEW_US_PER_SEC allows
static int16_t slew(int16_t cur, int16_t tgt, float dt) {
  float maxStep = SLEW_US_PER_SEC * dt;
  float d = tgt - cur;
  if (d > maxStep) d = maxStep;
  else if (d < -maxStep) d = -maxStep;
  return (int16_t)lroundf(cur + d);
}

static int16_t clampDeflect(int16_t us, int16_t center) {
  int16_t lo = center - (int16_t)MAX_DEFLECT;
  int16_t hi = center + (int16_t)MAX_DEFLECT;
  return (int16_t)constrain(us, lo, hi);
}

// ===================== state =====================
static Servo srvAil, srvEle, srvRud;
static bool ready = false;                 // gyro calibrated
static float gRoll = 0, gPitch = 0, gYaw = 0;
static float accRoll = 0, accPitch = 0;
static float angRoll = 0, angPitch = 0;     // filtered tilt angles
static bool filterInit = false;
static int16_t outAil = CEN_AIL, outEle = CEN_ELE, outRud = CEN_RUD;
static bool demoActive = false;
static uint8_t demoIdx = 0;
static uint32_t demoT0 = 0;
static DemoStep demoPrev = {1500, 1500, 1500, 0};
static uint32_t gestureT0 = 0;
static uint32_t lastLoopUs = 0, lastPrintMs = 0;
static uint32_t lastRetryMs = 0;
static bool calReq = false;

// idle display mode state
static bool displayMode = false;
static bool displayUsed = false;         // has it ever run (first entry = 60 s)
static uint32_t stillSince = 0;          // when motion last stopped, 0 = moving
static uint32_t motionRunMs = 0;         // consecutive ms of real motion
static float restRoll = 0, restPitch = 0; // tilt where it is resting
static uint32_t dispT0 = 0;
static uint32_t dispStepMs = 1500;
static int16_t dispAil, dispEle, dispRud;

// ===================== demo =====================
static void demoStart(uint32_t now) {
  demoActive = true;
  demoIdx = 0;
  demoT0 = now;
  gestureT0 = 0;
  demoPrev.ail = outAil;
  demoPrev.ele = outEle;
  demoPrev.rud = outRud;
  Serial.println(F("[demo] show sequence started"));
}

// fills the three targets for this tick; returns false when finished
static bool demoRun(uint32_t now, int16_t &tAil, int16_t &tEle, int16_t &tRud) {
  if (demoIdx >= DEMO_N) {
    demoActive = false;
    Serial.println(F("[demo] done"));
    return false;
  }
  const DemoStep &s = DEMO[demoIdx];
  float k = (now - demoT0) / (float)s.ms;
  bool last = false;
  if (k >= 1.0f) { k = 1.0f; last = true; }
  float e = 0.5f - 0.5f * cosf(k * PI);     // ease in and out
  tAil = (int16_t)lroundf(lerpf(demoPrev.ail, s.ail, e));
  tEle = (int16_t)lroundf(lerpf(demoPrev.ele, s.ele, e));
  tRud = (int16_t)lroundf(lerpf(demoPrev.rud, s.rud, e));
  if (last) {
    demoPrev = s;
    demoIdx++;
    demoT0 = now;
  }
  return true;
}

// ===================== idle display (random slow show) =====================
// picks the next random pose; targets are clamped to the same hard cap
static void displayNext(uint32_t now) {
  dispT0 = now;
  dispStepMs = DISPLAY_STEP_MIN +
              (uint32_t)random((long)(DISPLAY_STEP_MAX - DISPLAY_STEP_MIN));
  int16_t cA = CEN_AIL + TRIM_AIL, cE = CEN_ELE + TRIM_ELE, cR = CEN_RUD + TRIM_RUD;
  int16_t amp = (int16_t)DISPLAY_THROW;
  int16_t s = random(2) ? +1 : -1;   // random direction
  int16_t a1 = (int16_t)random(60, amp + 1);   // 60..250 us
  int16_t a2 = (int16_t)random(60, amp + 1);
  dispAil = cA; dispEle = cE; dispRud = cR;    // default: center
  switch (random(7)) {
    case 0: dispAil = clampDeflect(cA + s * a1, cA); break;                 // aileron one way
    case 1: dispAil = clampDeflect(cA - s * a1, cA); break;                 // aileron other
    case 2: dispEle = clampDeflect(cE + s * a1, cE); break;                 // elevator
    case 3: dispRud = clampDeflect(cR + s * a1, cR); break;                 // rudder
    case 4: dispAil = clampDeflect(cA + s * a1, cA);                        // bank + turn
            dispRud = clampDeflect(cR - s * a2, cR); break;
    case 5: dispEle = clampDeflect(cE + s * a1, cE);                        // climb/dive + rudder
            dispRud = clampDeflect(cR + s * a2 / 2, cR); break;
    default: break;                                                          // brief center
  }
}

// ===================== control tick =====================
static void controlTick(float dt, uint32_t now) {
  // 0. MPU not working: look for it again every 3 s (no reset needed)
  if (!mpuOk && (uint32_t)(now - lastRetryMs) >= 3000UL) {
    lastRetryMs = now;
    Serial.println(F("[retry] looking for MPU6050, keep it still"));
    if (mpuInit() && gyroCalibrate()) {
      mpuOk = true;
      ready = true;
      filterInit = false;
      demoActive = false;
      Serial.println(F("[retry] gyro found, normal mode"));
    }
  }

  // 1. gyro + tilt angles
  if (mpuOk) {
    int16_t r[7];
    if (mpuReadRaw(r)) {
      mpuFails = 0;
      float gv[3] = {(r[4] - biasG[0]) * GYRO_DPS,
                     (r[5] - biasG[1]) * GYRO_DPS,
                     (r[6] - biasG[2]) * GYRO_DPS};
      gRoll = gv[AX_ROLL] * SGN_ROLL;
      gPitch = gv[AX_PITCH] * SGN_PITCH;
      gYaw = gv[AX_YAW] * SGN_YAW;
      float av[3] = {r[0] * ACCEL_G, r[1] * ACCEL_G, r[2] * ACCEL_G};
      float axB = av[AX_ROLL] * SGN_ROLL;
      float ayB = av[AX_PITCH] * SGN_PITCH;
      float azB = av[AX_YAW] * SGN_YAW;
      accRoll = atan2f(ayB, azB) * RAD_TO_DEG;
      accPitch = atan2f(-axB, sqrtf(ayB * ayB + azB * azB)) * RAD_TO_DEG;
      if (!filterInit) {
        angRoll = accRoll;
        angPitch = accPitch;
        filterInit = true;
      } else {
        float a = ANGLE_TAU / (ANGLE_TAU + dt);
        angRoll = a * (angRoll + gRoll * dt) + (1.0f - a) * accRoll;
        angPitch = a * (angPitch + gPitch * dt) + (1.0f - a) * accPitch;
      }
    } else if (++mpuFails > 100) {
      mpuOk = false;
      ready = false;
      demoActive = false;
      filterInit = false;
      Serial.println(F("[error] MPU6050 lost"));
    }
  }

  // 2. demo gesture: hold the plane steep for 2 seconds
  if (!demoActive && ready &&
      (fabsf(angPitch) >= GESTURE_ANGLE || fabsf(angRoll) >= GESTURE_ANGLE)) {
    if (gestureT0 == 0) gestureT0 = now;
    else if (now - gestureT0 >= GESTURE_MS) demoStart(now);
  } else {
    gestureT0 = 0;
  }

  // 2b. idle detection: still -> display mode, motion -> wake & correct
  // (motion must persist WAKE_CONFIRM_MS so a table bump doesn't restart
  //  the whole idle wait; tilt away from the rest pose wakes instantly)
  if (ready && mpuOk) {
    float motion = fabsf(gRoll) + fabsf(gPitch) + fabsf(gYaw);
    bool tiltMoved = (fabsf(angRoll - restRoll) > WAKE_TILT) ||
                     (fabsf(angPitch - restPitch) > WAKE_TILT);
    if (motion > MOTION_DPS) motionRunMs += (uint32_t)(dt * 1000.0f);
    else                     motionRunMs = 0;
    bool moving = tiltMoved || (motionRunMs >= WAKE_CONFIRM_MS);
    if (moving) {
      stillSince = 0;
      restRoll = angRoll;            // remember the pose it was left in
      restPitch = angPitch;
      if (displayMode) {
        displayMode = false;
        Serial.println(F("[display] picked up: active MPU correction"));
      }
    } else {
      if (stillSince == 0) stillSince = now;
      uint32_t need = displayUsed ? IDLE_RETURN_MS : IDLE_ENTER_MS;
      if (!displayMode && !demoActive &&
          (uint32_t)(now - stillSince) >= need) {
        displayMode = true;
        displayUsed = true;
        displayNext(now);
        Serial.println(F("[display] idle: random surface show"));
      }
    }
  }

  // 3. targets: demo, angle follow, or MPU-failure show loop
  int16_t tAil, tEle, tRud;
  if (demoActive) {
    if (!demoRun(now, tAil, tEle, tRud)) {
      tAil = CEN_AIL; tEle = CEN_ELE; tRud = CEN_RUD;
      if (!ready) demoStart(now);   // MPU not working: loop the show forever
    }
  } else if (!ready) {
    demoStart(now);                 // MPU not working: start the show loop
    tAil = outAil; tEle = outEle; tRud = outRud;
  } else if (displayMode) {
    // slow random show until the plane is picked up
    if ((uint32_t)(now - dispT0) >= dispStepMs) displayNext(now);
    tAil = dispAil; tEle = dispEle; tRud = dispRud;
  } else {
    // servos follow the tilt: hold the board at an angle, surface holds there
    // deadband kills sensor noise at rest; dither guard stops tiny target
    // wobbles from dragging the servo around (the twitch fix)
    float errR = deadband(clampf(-angRoll, -SAFE_ANGLE, SAFE_ANGLE), DEADBAND_DEG);
    float errP = deadband(clampf(-angPitch, -SAFE_ANGLE, SAFE_ANGLE), DEADBAND_DEG);
    float oR = KP_ANGLE * errR - KD_RATE * deadband(gRoll, DEADBAND_DPS);
    float oP = KP_ANGLE * errP - KD_RATE * deadband(gPitch, DEADBAND_DPS);
    float oY = clampf(-KY_RATE * deadband(gYaw, DEADBAND_DPS), -MAX_DEFLECT, MAX_DEFLECT);
    int16_t nAil = clampDeflect(CEN_AIL + TRIM_AIL + (int16_t)lroundf(SGN_AIL * oR), CEN_AIL);
    int16_t nEle = clampDeflect(CEN_ELE + TRIM_ELE + (int16_t)lroundf(SGN_ELE * oP), CEN_ELE);
    int16_t nRud = clampDeflect(CEN_RUD + TRIM_RUD + (int16_t)lroundf(SGN_RUD * oY), CEN_RUD);
    tAil = (abs(nAil - outAil) <= DITHER_US) ? outAil : nAil;
    tEle = (abs(nEle - outEle) <= DITHER_US) ? outEle : nEle;
    tRud = (abs(nRud - outRud) <= DITHER_US) ? outRud : nRud;
  }

  // 4. soft move toward the targets, then write
  // (display mode walks at DISPLAY_SLEW: slow and showy)
  float rateDt = displayMode ? dt * ((float)DISPLAY_SLEW / (float)SLEW_US_PER_SEC) : dt;
  outAil = slew(outAil, tAil, rateDt);
  outEle = slew(outEle, tEle, rateDt);
  outRud = slew(outRud, tRud, rateDt);
  srvAil.writeMicroseconds(outAil);   // both aileron servos share pin 9
  srvEle.writeMicroseconds(outEle);
  srvRud.writeMicroseconds(outRud);

  // 5. LED: solid = running, fast blink = no gyro, medium = demo,
  //    slow blink = idle display
  bool on;
  if (!ready)          on = ((now / 100) & 1);
  else if (demoActive) on = ((now / 150) & 1);
  else if (displayMode) on = ((now / 500) & 1);
  else                 on = true;
  digitalWrite(PIN_LED, on ? HIGH : LOW);

  // 6. debug line (Serial Plotter)
  if (debugOn && (now - lastPrintMs) >= PRINT_MS) {
    lastPrintMs = now;
    Serial.print(F("demo:"));
    Serial.print(demoActive ? 1 : 0);
    Serial.print(F(" dsp:"));
    Serial.print(displayMode ? 1 : 0);
    Serial.print(F(" ar:"));
    Serial.print(angRoll, 1);
    Serial.print(F(" outR:"));
    Serial.print(outAil - CEN_AIL);
    Serial.print(F(" ap:"));
    Serial.print(angPitch, 1);
    Serial.print(F(" outP:"));
    Serial.print(outEle - CEN_ELE);
    Serial.print(F(" gy:"));
    Serial.print(gYaw, 1);
    Serial.print(F(" outY:"));
    Serial.println(outRud - CEN_RUD);
  }
}

// ===================== Arduino entry =====================
void setup() {
  Serial.begin(115200);
  delay(300);
  randomSeed((unsigned long)(analogRead(A0) + micros()));   // random display poses
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_SCL, INPUT_PULLUP);
  pinMode(PIN_SDA, INPUT_PULLUP);

  srvAil.attach(PIN_AIL_SRV, SRV_MIN_US, SRV_MAX_US);   // both aileron servos
  srvEle.attach(PIN_ELE_SRV, SRV_MIN_US, SRV_MAX_US);
  srvRud.attach(PIN_RUD_SRV, SRV_MIN_US, SRV_MAX_US);
  srvAil.writeMicroseconds(CEN_AIL + TRIM_AIL);
  srvEle.writeMicroseconds(CEN_ELE + TRIM_ELE);
  srvRud.writeMicroseconds(CEN_RUD + TRIM_RUD);

  Serial.println(F("PhantomFC boot: keep the plane still"));
  mpuOk = mpuInit();
  if (mpuOk && gyroCalibrate()) {
    ready = true;
    Serial.println(F("gyro ready (software I2C, SCL=A4 SDA=A5)"));
    delay(100);
    demoStart(millis());        // power-on show: surfaces sweep once
  } else {
    mpuOk = false;
    Serial.println(F("MPU6050 not found: show loop runs, LED blinks fast"));
    scanI2C();
  }
  lastLoopUs = micros();
}

void loop() {
  uint32_t nowUs = micros();
  uint32_t period = 1000000UL / LOOP_HZ;
  if ((uint32_t)(nowUs - lastLoopUs) < period) {
    while (Serial.available()) {
      char c = Serial.read();
      if (c == 'd') { debugOn = !debugOn; }
      else if (c == 'z') { calReq = true; }
    }
    return;
  }
  float dt = (nowUs - lastLoopUs) * 1.0e-6f;
  lastLoopUs = nowUs;
  if (dt > 0.05f) dt = 0.05f;
  if (dt <= 0.0f) dt = 1.0f / LOOP_HZ;

  if (calReq) {
    calReq = false;
    if (mpuOk && gyroCalibrate()) { ready = true; Serial.println(F("gyro re-zeroed")); }
  }
  controlTick(dt, millis());   // NOTE: all tick constants are milliseconds
}

/*
 * PHANTOM TVC-1 bench test
 * ------------------------
 * Centres both axes, then sweeps slowly through the safe travel so you can
 * watch the mechanism before any propeller goes near it.
 *
 * Wiring (servo signal wires only - power the servos from a separate 5-6 V
 * supply of at least 3 A, with the ground shared with the Arduino):
 *
 *   Arduino D9  -> servo A signal   (pitch, X axis)
 *   Arduino D10 -> servo B signal   (yaw,   Y axis)
 *   Arduino GND -> servo GND  AND  power supply GND
 *
 * Serial commands at 115200 baud:
 *   c            centre both axes
 *   a <deg>      pitch to <deg>   (+ = nose up, clamped to +/- 10)
 *   b <deg>      yaw   to <deg>   (clamped to +/- 10)
 *   s            slow sweep for inspection
 *   t            tiny wiggle (look for slop, no prop)
 *
 * Do not raise MAX_DEFLECTION until you have checked the linkage by hand.
 */

#include <Servo.h>

const int PIN_PITCH = 9;
const int PIN_YAW   = 10;

// Servo trim: set both servos to 90 deg, fit the horns, then adjust these if
// the gimbal is not sitting square. Typical correction is +/- 3 deg.
const int PITCH_TRIM = 0;
const int YAW_TRIM   = 0;

// Gimbal deflection limit (degrees of motor tilt). The mount is clear to 10
// and the linkage needs ~11.5 deg of servo for that, so the servo limits below
// stay well inside the servo's own 120 deg range.
const float MAX_DEFLECTION = 8.0;      // start here, work up to 10 later
const float SERVO_PER_GIMBAL = 1.15;   // 11.5 deg servo per 10 deg gimbal

Servo pitchServo;
Servo yawServo;

float pitchDeg = 0.0;
float yawDeg   = 0.0;

int servoAngle(float gimbalDeg, int trim) {
  int a = 90 + trim + (int)lround(gimbalDeg * SERVO_PER_GIMBAL);
  return constrain(a, 90 - 24, 90 + 24);   // hard stop, never near the limits
}

void apply() {
  pitchServo.write(servoAngle(pitchDeg, PITCH_TRIM));
  yawServo.write(servoAngle(yawDeg, YAW_TRIM));
}

void setup() {
  Serial.begin(115200);
  pitchServo.attach(PIN_PITCH);
  yawServo.attach(PIN_YAW);
  delay(400);
  pitchDeg = 0;
  yawDeg = 0;
  apply();
  Serial.println(F("TVC-1 ready. c=centre  a<n>=pitch  b<n>=yaw  s=sweep  t=wiggle"));
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    handleCommand(line);
  }
}

void handleCommand(String cmd) {
  if (cmd.length() == 0) return;
  char c = tolower(cmd[0]);

  if (c == 'c') {
    pitchDeg = 0; yawDeg = 0; apply();
    Serial.println(F("centred"));
  } else if (c == 'a' || c == 'b') {
    float v = cmd.substring(1).toFloat();
    v = constrain(v, -MAX_DEFLECTION, MAX_DEFLECTION);
    if (c == 'a') pitchDeg = v; else yawDeg = v;
    apply();
    Serial.print(c == 'a' ? F("pitch ") : F("yaw "));
    Serial.println(v, 1);
  } else if (c == 's') {
    sweep();
  } else if (c == 't') {
    wiggle();
  } else {
    Serial.println(F("? c a<n> b<n> s t"));
  }
}

// Move one axis at a time so you can see each bearing working on its own.
void sweep() {
  Serial.println(F("sweeping - watch the bearings"));
  for (int axis = 0; axis < 2; axis++) {
    for (int i = 0; i <= 40; i++) {
      float v = MAX_DEFLECTION * (i / 40.0);
      if (axis == 0) pitchDeg = v; else yawDeg = v;
      apply();
      delay(40);
    }
    for (int i = 40; i >= -40; i--) {
      float v = MAX_DEFLECTION * (i / 40.0);
      if (axis == 0) pitchDeg = v; else yawDeg = v;
      apply();
      delay(40);
    }
    for (int i = -40; i <= 0; i++) {
      float v = MAX_DEFLECTION * (i / 40.0);
      if (axis == 0) pitchDeg = v; else yawDeg = v;
      apply();
      delay(40);
    }
    if (axis == 0) pitchDeg = 0; else yawDeg = 0;
    apply();
    delay(500);
  }
  Serial.println(F("sweep done"));
}

// Small fast moves: any lost motion or clicking shows up here.
void wiggle() {
  for (int k = 0; k < 12; k++) {
    float v = (k % 2) ? 2.0 : -2.0;
    pitchDeg = v; yawDeg = -v;
    apply();
    delay(180);
  }
  pitchDeg = 0; yawDeg = 0;
  apply();
  Serial.println(F("wiggle done"));
}

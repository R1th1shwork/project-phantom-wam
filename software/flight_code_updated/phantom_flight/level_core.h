// Phantom levelling code, updated version, 28 December 2026.
// The maths only. No Arduino parts, so it can be tested on a laptop.
//
// The stick and the motion sensor share the control. The stick says where the
// aircraft should point. The sensor says where it points now. Both go into the
// same servo command.
#pragma once
#include <math.h>
#include <stdint.h>

struct Gains {
  float maxAngle = 35.0f;    // degrees of bank or pitch at full stick
  float share = 0.5f;        // 0 = stick only, 1 = software only, 0.5 = half and half
  float kp = 0.022f;         // surface per degree of error
  float kd = 0.0035f;        // surface per degree a second, stops wobbling
  float tau = 0.6f;          // seconds, how slowly gravity corrects the gyro
  float limit = 0.8f;        // largest surface command, out of 1
};

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

class LevelAxis {
 public:
  float angle = 0;           // degrees
  bool started = false;

  // accAngle: degrees from gravity. rate: degrees a second from the gyro.
  // accOk is false in a hard turn, when the sensor feels more than gravity.
  void sense(float accAngle, float rate, float dt, bool accOk, const Gains& g) {
    if (!started) { angle = accAngle; started = true; return; }
    angle += rate * dt;
    if (accOk) angle += (accAngle - angle) * dt / (g.tau + dt);
  }

  // stick is -1 to 1. Returns the surface command, -1 to 1.
  float command(float stick, float rate, bool imuOk, bool rcOk, const Gains& g) const {
    if (!rcOk) stick = 0;                           // radio lost: ask for level wings
    if (!imuOk) return clampf(stick, -g.limit, g.limit);   // sensor lost: stick only
    float want = stick * g.maxAngle;
    float level = g.kp * (want - angle) - g.kd * rate;
    float s = rcOk ? g.share : 1.0f;                // radio lost: software does all of it
    return clampf(stick * (1.0f - s) + level * s, -g.limit, g.limit);
  }
};

// Gravity should measure about 1 g. Far from that, do not trust it.
static inline bool gravityOk(float ax, float ay, float az) {
  float m = sqrtf(ax * ax + ay * ay + az * az);
  return m > 0.85f && m < 1.15f;
}

// g++ -std=c++11 level_core_test.cpp -o t && ./t
#include <cstdio>
#include <cstdlib>
#include "../phantom_flight/level_core.h"
#include "../phantom_flight/gps_nmea.h"
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)

// A very simple aircraft: the surface turns it, and the air slows the turning.
static float fly(float start, float stick, bool rcOk, float seconds, float gust) {
  Gains g; LevelAxis ax; float angle = start, rate = 0;
  for (int i = 0; i < (int)(seconds * 250); i++) {
    const float dt = 0.004f;
    ax.sense(angle, rate, dt, true, g);
    float out = ax.command(stick, rate, true, rcOk, g);
    rate += (600.0f * out - 4.0f * rate + (i > 250 && i < 300 ? gust : 0)) * dt;
    angle += rate * dt;
  }
  return angle;
}

static bool say(GpsReader& g, const char* body, bool damage = false) {
  uint8_t sum = 0; char s[120];
  for (const char* p = body; *p; p++) sum ^= (uint8_t)*p;
  snprintf(s, sizeof s, "$%s*%02X\r\n", body, damage ? sum ^ 1 : sum);
  bool got = false;
  for (char* p = s; *p; p++) got |= g.feed(*p);
  return got;
}

int main() {
  Gains g; LevelAxis a;
  a.sense(0, 0, .004f, true, g);
  CHECK(fabsf(a.command(0, 0, true, true, g)) < 1e-6f);          // level and still: nothing moves
  a.angle = 20; CHECK(a.command(0, 0, true, true, g) < 0);       // tipped right: push left
  a.angle = -20; CHECK(a.command(0, 0, true, true, g) > 0);      // tipped left: push right
  a.angle = 20; CHECK(fabsf(a.command(.4f, 50, false, true, g) - .4f) < 1e-6f);  // sensor lost: stick only
  CHECK(a.command(1, 0, true, false, g) < 0);                    // radio lost: ignore stick, level
  a.angle = -90; CHECK(a.command(1, -500, true, true, g) <= g.limit + 1e-6f);    // never past the limit
  CHECK(gravityOk(0, 0, 1) && !gravityOk(0, 0, 2) && !gravityOk(0, 0, .2f));
  CHECK(fabsf(fly(40, 0, true, 4, 0)) < 2);                      // from 40 degrees back to level
  CHECK(fabsf(fly(0, 0, true, 5, 900)) < 2);                     // a gust, then level again
  CHECK(fabsf(fly(30, 1, false, 4, 0)) < 2);                     // radio lost in a bank: levels itself
  CHECK(fly(0, .5f, true, 4, 0) > 10);                           // the stick still flies it
  GpsReader p;                                                   // made-up place: 25.5 N, 55.25 E
  CHECK(say(p, "GNGGA,090000.00,2530.0000,N,05515.0000,E,1,12,0.8,31.40,M,-32.0,M,,"));
  CHECK(p.fix && p.sats == 12 && p.lat == 255000000 && p.lon == 552500000 && p.altCm == 3140);
  CHECK(!say(p, "GNGGA,090001.00,2600.0000,N,05600.0000,E,1,12,0.8,99.00,M,-32.0,M,,", true));  // damaged: dropped
  CHECK(p.lat == 255000000);
  CHECK(say(p, "GNGGA,090002.00,,,,,0,00,99.9,,M,,M,,") && !p.fix);                        // no satellites
  printf("OK 16\n"); return 0;
}

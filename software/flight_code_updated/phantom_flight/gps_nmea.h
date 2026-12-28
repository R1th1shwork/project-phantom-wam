// Reads position from an M10 GPS (NMEA text). Updated version, 28 December 2026.
// No Arduino parts, so it can be tested on a laptop.
#pragma once
#include <stdint.h>
#include <string.h>

struct GpsReader {
  int32_t lat = 0, lon = 0;   // degrees x 10,000,000
  int32_t altCm = 0;          // centimetres above sea level
  uint8_t sats = 0;
  bool fix = false;

  // Give it one character at a time. True when a new, undamaged position line is in.
  bool feed(char c) {
    if (c == '$') { n = 0; on = true; return false; }
    if (!on) return false;
    if (c == '\r' || c == '\n') { on = false; line[n] = 0; return parse(); }
    if (n >= sizeof(line) - 1) { on = false; return false; }   // too long: drop it
    line[n++] = c;
    return false;
  }

 private:
  char line[90]; uint8_t n = 0; bool on = false;

  static int hex(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

  // "2512.3456" with 5 decimals kept gives 251234560
  static int32_t fixed(const char* s, uint8_t places) {
    int32_t v = 0; bool dot = false, neg = false; uint8_t d = 0;
    for (; *s && *s != ',' && *s != '*'; s++) {
      if (*s == '-') neg = true;
      else if (*s == '.') dot = true;
      else if (*s >= '0' && *s <= '9' && (!dot || d < places)) { v = v * 10 + (*s - '0'); if (dot) d++; }
    }
    while (d++ < places) v *= 10;
    return neg ? -v : v;
  }

  // GPS sends degrees and minutes together. This turns them into degrees.
  static int32_t degrees(const char* s) {
    int32_t v = fixed(s, 4);                 // ddmm.mmmm x 10,000
    int32_t d = v / 1000000L, m = v % 1000000L;
    return d * 10000000L + (m * 50L + 1) / 3;
  }

  bool parse() {
    char* star = strchr(line, '*');
    if (!star || hex(star[1]) < 0 || hex(star[2]) < 0) return false;
    uint8_t sum = 0;
    for (char* p = line; p < star; p++) sum ^= (uint8_t)*p;
    if (sum != hex(star[1]) * 16 + hex(star[2])) return false;
    if (strncmp(line + 2, "GGA,", 4) != 0) return false;
    const char* f[10]; uint8_t k = 0;
    for (char* p = line; p < star && k < 10; p++) if (*p == ',') f[k++] = p + 1;
    if (k < 10) return false;
    fix = *f[5] >= '1' && *f[5] <= '8';
    sats = (uint8_t)fixed(f[6], 0);
    if (!fix) return true;                   // keep the last place, but say there is no fix
    lat = degrees(f[1]); if (*f[2] == 'S') lat = -lat;
    lon = degrees(f[3]); if (*f[4] == 'W') lon = -lon;
    altCm = fixed(f[8], 2);
    return true;
  }
};

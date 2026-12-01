/* fixmath.c - table sine/cosine and a cheap distance estimate. */
#include "fixmath.h"

extern const int16_t SIN_Q14[1025]; /* sintab.c: 0..90 degrees */

int32_t fx_sin(int32_t a) {
  a &= ANG_MASK;
  if (a < 1024) return SIN_Q14[a];
  if (a < 2048) return SIN_Q14[2048 - a];
  if (a < 3072) return -SIN_Q14[a - 2048];
  return -SIN_Q14[4096 - a];
}

int32_t fx_cos(int32_t a) { return fx_sin(a + 1024); }

/* "alpha max plus beta min": 0.96*max + 0.40*min, worst case error about 4%.
 * Inputs must stay under 2^21 (32 tiles), which every map here does. */
int32_t fx_dist(int32_t dx, int32_t dy) {
  uint32_t ax = (uint32_t)(dx < 0 ? -dx : dx);
  uint32_t ay = (uint32_t)(dy < 0 ? -dy : dy);
  uint32_t mx = ax > ay ? ax : ay;
  uint32_t mn = ax > ay ? ay : ax;
  return (int32_t)((mx * 246u + mn * 102u) >> 8);
}

/* fixmath.h - integer-only math for Demon Tower (no floating point anywhere).
 *
 * Conventions
 *   positions / distances : Q16 tile units   (65536 = one map tile)
 *   directions            : Q14              (16384 = 1.0)
 *   angles                : 0..4095          (4096 units = 360 degrees, 0 = east, clockwise
 *                                             because map y grows downward like the screen)
 */
#ifndef FIXMATH_H
#define FIXMATH_H
#include <stdint.h>

#define FX_ONE    65536L
#define Q14_ONE   16384
#define ANG_FULL  4096
#define ANG_MASK  4095

int32_t fx_sin(int32_t a);              /* Q14 */
int32_t fx_cos(int32_t a);              /* Q14 */
int32_t fx_dist(int32_t dx, int32_t dy); /* approximate length (within ~4%), Q16 in and out */

#endif

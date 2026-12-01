/* racer.h - Turbo Rally: track data shared by racer.c and the generated tracks.c. */
#ifndef RACER_H
#define RACER_H
#include <stdint.h>

#define TILE     16
#define TRACK_W  30            /* tiles across (480 px)                    */
#define TRACK_H  16            /* tiles down (256 px), under a 16 px HUD   */
#define TRACK_Y  16            /* screen row where the track starts        */

typedef struct { int16_t x, y; } Pt;   /* screen pixels */

typedef struct {
  const char *name;
  const char *const *rows;   /* TRACK_H strings of TRACK_W tiles:
                                = road  F finish  . grass  ~ sand  T tree  o tyres  # wall */
  const Pt *wp;              /* centre line, wp[0] on the finish line; the CPU follows it
                                and a lap only counts after passing every point in order */
  uint8_t nwp;
  Pt start[2];               /* grid positions for car 1 and car 2 */
  int16_t start_ang;         /* 0..4095, 0 = east, 1024 = south */
} Track;

extern const Track TRACKS[];
extern const uint8_t NUM_TRACKS;

#endif

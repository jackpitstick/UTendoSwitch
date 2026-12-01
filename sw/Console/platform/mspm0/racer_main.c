/* racer_main.c - Turbo Rally on its own: no boot screen, no home screen, no other games.
 *
 * Use this instead of console_main.c when the board should only run Turbo Rally. After
 * screenDriverInit(), call racer_run(seed) and it never returns.
 *
 * g_ticks30, read_controllers() and the sound come from MainboardCode/src_MSPM0/ConsoleBoard.c
 * (call ConsoleBoard_Init() first, as main.c does).
 *
 * Files this needs, keeping the folder layout (the #includes use ../../core/...):
 *   core/app.h core/pad.h core/hal.h core/sfx.h core/gfx.h core/gfx.c
 *   core/fixmath.h core/fixmath.c core/sintab.c
 *   games/racer/racer.c games/racer/racer.h games/racer/tracks.c
 *   platform/mspm0/hal_ra8875.c platform/mspm0/racer_main.c
 * plus MainboardCode/src_MSPM0/ConsoleBoard.c.
 */
#include <stdint.h>
#include "../../core/app.h"
#include "../../core/gfx.h"

void hal_ra8875_init(void);
void hal_frame_begin(void);
void hal_frame_end(void);

extern volatile uint32_t g_ticks30;
void read_controllers(Pad *p1, Pad *p2);

void racer_run(uint32_t seed) {
  hal_ra8875_init();
  app_racer.init(seed);
  uint32_t done = g_ticks30;
  for (;;) {
    uint32_t now = g_ticks30;
    if (now == done) continue;                 /* wait for the next 1/30 s */
    if (now - done > 3) done = now - 3;        /* way behind? don't try to catch up forever */
    while (done != now) {                      /* game speed stays right even if drawing is slow */
      Pad a, b;
      read_controllers(&a, &b);
      a.buttons &= (uint8_t)~BTN_SYSTEM;       /* no HOME or volume without the console */
      b.buttons &= (uint8_t)~BTN_SYSTEM;
      app_racer.tick(&a, &b);
      done++;
    }
    hal_frame_begin();                         /* draw into the hidden layer... */
    app_racer.render();
    gfx_flush();
    hal_frame_end();                           /* ...then show it */
  }
}

/* console_main.c - example main loop for the UTendo Switch board.
 *
 * NOT YET TESTED ON HARDWARE. Three things come from your firmware:
 *   g_ticks30             a counter your timer interrupt adds 1 to, 30 times per second
 *   read_controllers()    fills one Pad per Joy-Con (stick ADC + buttons, or UART from the ESP)
 *   read_system_buttons() returns BTN_HOME / BTN_VOL_UP / BTN_VOL_DN for the main board's
 *                         MODE (PA24), VOL+ (PA15) and VOL- (PA27) buttons
 *
 * Pad values (core/pad.h): x = stick left/right -127..127, y = stick up +127..-127,
 * buttons = BTN_FIRE | BTN_USE | BTN_STRAFE_L | BTN_STRAFE_R | BTN_RUN.
 * Suggested Joy-Con mapping: Up = FIRE, Down = USE, Left/Right = L/R, stick click = RUN.
 */
#include <stdint.h>
#include "../../shell/console.h"

void hal_ra8875_init(void);
void hal_frame_begin(void);
void hal_frame_end(void);

extern volatile uint32_t g_ticks30;
void read_controllers(Pad *p1, Pad *p2);
uint8_t read_system_buttons(void);

void utendo_run(uint32_t seed) {
  hal_ra8875_init();
  console_init(seed);
  uint32_t done = g_ticks30;
  for (;;) {
    uint32_t now = g_ticks30;
    if (now == done) continue;                 /* wait for the next 1/30 s */
    if (now - done > 3) done = now - 3;        /* way behind? don't try to catch up forever */
    while (done != now) {                      /* game speed stays right even if drawing is slow */
      Pad a, b;
      read_controllers(&a, &b);
      a.buttons |= read_system_buttons();
      console_tick(&a, &b);
      done++;
    }
    hal_frame_begin();
    console_render();
    hal_frame_end();
  }
}

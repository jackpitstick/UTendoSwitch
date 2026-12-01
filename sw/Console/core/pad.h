/* pad.h - one controller's state, shared by the console and every app. */
#ifndef PAD_H
#define PAD_H
#include <stdint.h>

#define TICK_HZ 30   /* everything runs at 30 ticks per second */

typedef struct {
  int8_t x;        /* stick left/right: -127 (left) .. +127 (right)        */
  int8_t y;        /* stick up/down:    +127 (up)   .. -127 (down)         */
  uint8_t buttons; /* BTN_* bits, 1 = pressed                               */
} Pad;

/* Joy-Con buttons. Suggested mapping: Up = FIRE, Down = USE, Left/Right = L/R,
 * stick click = RUN. */
#define BTN_FIRE     0x01   /* "A": confirm, shoot */
#define BTN_USE      0x02   /* "B": open doors, secondary action */
#define BTN_STRAFE_L 0x04
#define BTN_STRAFE_R 0x08
#define BTN_RUN      0x10

/* System buttons on the main board (MODE, VOL+, VOL-). The platform ORs them into
 * player 1's pad; the console handles them and apps never see them. */
#define BTN_HOME     0x20
#define BTN_VOL_UP   0x40
#define BTN_VOL_DN   0x80
#define BTN_SYSTEM   (BTN_HOME | BTN_VOL_UP | BTN_VOL_DN)

#endif

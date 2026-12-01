/* app.h - what every game or app on the console provides.
 *
 * To add a game: write the five functions, define a `const App app_yourgame`, and add it
 * to the APPS list in shell/console.c. It will get a tile on the home screen.
 * Apps keep their state in static variables, so a suspended app (HOME pressed) is simply
 * not ticked until it is resumed.
 *
 * Drawing: the RA8875 shows one layer while you draw into the other, and layers keep
 * their contents. So an app may skip parts of the screen that did not change, as long
 * as it draws each change twice (once per layer). Redrawing everything every frame is
 * also fine; it just costs more RA8875 time.
 */
#ifndef APP_H
#define APP_H
#include <stdint.h>
#include "pad.h"

typedef struct {
  const char *name;        /* shown above the tile, e.g. "Demon Tower" */
  const char *info;        /* shown under the tiles, e.g. "1-2 players" */
  void (*init)(uint32_t seed);                   /* fresh start */
  void (*tick)(const Pad *p1, const Pad *p2);    /* one 1/30 s step */
  void (*render)(void);                          /* draw the whole screen */
  void (*resume)(void);                          /* back from the home screen (may be 0) */
  void (*repaint)(void);   /* the console drew over the screen (volume panel): redraw
                              anything you only draw when it changes. 0 if you redraw
                              everything every frame. */
  void (*icon)(int16_t x, int16_t y, int16_t size);   /* draw the home-screen tile art */
} App;

extern const App app_demontower;
extern const App app_racer;
extern const App app_pong;
extern const App app_ctest;

#endif

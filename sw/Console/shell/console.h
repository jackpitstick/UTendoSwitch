/* console.h - the UTendo Switch system shell: boot screen, home screen, HOME and volume.
 *
 * The platform main loop calls these instead of any one game:
 *   console_init(seed);                       once
 *   console_tick(&p1, &p2);                   30 times a second (HOME/VOL bits in p1)
 *   console_render();                         after each tick, into the hidden layer
 */
#ifndef CONSOLE_H
#define CONSOLE_H
#include <stdint.h>
#include "../core/pad.h"

void console_init(uint32_t seed);
void console_tick(const Pad *p1, const Pad *p2);
void console_render(void);
uint8_t console_volume(void);     /* 0..10, for apps that want to show it */

#endif

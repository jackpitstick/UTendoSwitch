/* hal.h - the only things the console needs from the hardware.
 *
 * Every platform (the MSPM0 + RA8875 board, or the browser preview) supplies these.
 * Nothing touches pixels directly: everything is drawn as solid rectangles, which the
 * RA8875 fills with its built-in drawing engine from a dozen register writes.
 *
 * Frame flow (the platform's main loop, see platform/ folders), 30 times a second:
 *   read both Joy-Cons + system buttons -> console_tick() -> select hidden layer
 *   -> console_render() -> show it
 */
#ifndef HAL_H
#define HAL_H
#include <stdint.h>

#define SCREEN_W 480
#define SCREEN_H 272

/* Fill a solid rectangle in RGB565. Coordinates are already clipped to the screen. */
void hal_fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);

/* Start a sound effect (SFX_* in sfx.h). May be a no-op. */
void hal_sound(uint8_t sfx);

/* Master volume, 0 (mute) .. 10 (loudest). May be a no-op. */
void hal_set_volume(uint8_t level);

#endif

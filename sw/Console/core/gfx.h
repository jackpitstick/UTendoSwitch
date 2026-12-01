/* gfx.h - drawing helpers shared by the console and every app.
 *
 * Everything ends up as hal_fill_rect(). Rectangles that line up side by side with the
 * same colour and height are merged before they are sent (fewer RA8875 commands); call
 * gfx_flush() once at the end of a frame (the console does this for you).
 */
#ifndef GFX_H
#define GFX_H
#include <stdint.h>
#include "hal.h"

/* RGB565 helpers */
#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
uint16_t gfx_shade(uint16_t c, int32_t f);          /* f: 0..256 brightness (256 = unchanged) */

void gfx_emit(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c);   /* already clipped */
void gfx_flush(void);
void gfx_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c);   /* clipped to screen */
void gfx_frame(int32_t x, int32_t y, int32_t w, int32_t h, int32_t t, uint16_t c); /* outline */
void gfx_circle(int32_t cx, int32_t cy, int32_t r, uint16_t c);          /* filled */
void gfx_round_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c);

/* 5x7 font, upper and lower case, scaled by sc (1 = 6 px per character) */
const uint8_t *font_glyph(char c);
int  gfx_text_w(const char *s, int sc);
void gfx_text(int32_t x, int32_t y, const char *s, int sc, uint16_t c);
void gfx_text_center(int32_t cx, int32_t y, const char *s, int sc, uint16_t c);
void gfx_text_shadow(int32_t x, int32_t y, const char *s, int sc, uint16_t c);

/* tiny string builders (no stdio on the MCU); each returns the end of the string */
char *gfx_put_int(char *p, int v);
char *gfx_put_str(char *p, const char *s);

#endif

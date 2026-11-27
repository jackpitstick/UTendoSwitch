/* hal_ra8875.c - core/hal.h on the UTendo Switch main board (MSPM0 + RA8875).
 *
 * NOT YET TESTED ON HARDWARE. Register use follows the RA8875 datasheet and the Adafruit
 * RA8875 library; check it against your screen when you bring this up.
 *
 * Uses two functions that already exist in your ScreenDriver.c:
 *   Write_Dir(reg, value)   write one RA8875 register
 *   LCD_readReg(reg)        read one RA8875 register
 * and assumes screenDriverInit() has already run (480x272, 16-bit colour).
 *
 * How it draws:
 *   - every rectangle uses the RA8875's own fill engine: 4 corner registers, colour,
 *     then "go" - about a dozen register writes instead of thousands of pixels
 *   - registers that already hold the right value are skipped (often half of them)
 *   - the CPU computes the next rectangle while the RA8875 is still filling this one
 *   - the RA8875 has two display layers at 480x272: we draw into the hidden one and flip,
 *     so you never see a half-drawn frame
 *
 * Speed: each register write is two 16-bit SPI transfers in your driver. At the current
 * 100 kHz SPI clock a frame would take seconds; raise SPI0 to several MHz after
 * LCD_Initial() (the RA8875 datasheet gives the limit for your PLL setting).
 */
#include <stdint.h>
#include "../../core/hal.h"

extern void Write_Dir(uint16_t cmd, uint16_t data);
extern uint8_t LCD_readReg(uint8_t reg);

#define REG_DPCR   0x20   /* display configuration: bit 7 = two layers */
#define REG_MWCR1  0x41   /* bit 0 = layer that drawing goes to */
#define REG_LTPR0  0x52   /* bits 2..0 = layer shown: 0 = layer 1, 1 = layer 2 */
#define REG_FGCR0  0x63   /* foreground colour R (5 bits) */
#define REG_FGCR1  0x64   /* G (6 bits) */
#define REG_FGCR2  0x65   /* B (5 bits) */
#define REG_DCR    0x90   /* draw control: 0xB0 = filled rectangle, start; bit 7 = busy */
#define REG_DLHSR0 0x91   /* 0x91..0x98: x0, y0, x1, y1 (low byte, high byte each) */

static uint8_t cache[11];      /* last value written to 0x91..0x98 and 0x63..0x65 */
static uint8_t cache_ok;
static uint8_t busy;           /* a fill may still be running */
static uint8_t shown;          /* layer currently on screen (0 or 1) */

static void wait_draw(void) {
  if (!busy) return;
  uint32_t guard = 0;
  while ((LCD_readReg(REG_DCR) & 0x80) && ++guard < 200000u) { }
  busy = 0;
}

static void reg(uint8_t r, uint8_t v, uint8_t slot) {
  if (cache_ok && cache[slot] == v) return;
  Write_Dir(r, v);
  cache[slot] = v;
}

void hal_fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
  uint16_t x1 = (uint16_t)(x + w - 1), y1 = (uint16_t)(y + h - 1);
  wait_draw();                                    /* don't touch registers mid-fill */
  reg(0x91, (uint8_t)(x & 0xFF), 0);  reg(0x92, (uint8_t)((uint16_t)x >> 8), 1);
  reg(0x93, (uint8_t)(y & 0xFF), 2);  reg(0x94, (uint8_t)((uint16_t)y >> 8), 3);
  reg(0x95, (uint8_t)(x1 & 0xFF), 4); reg(0x96, (uint8_t)(x1 >> 8), 5);
  reg(0x97, (uint8_t)(y1 & 0xFF), 6); reg(0x98, (uint8_t)(y1 >> 8), 7);
  reg(REG_FGCR0, (uint8_t)((c >> 11) & 0x1F), 8);
  reg(REG_FGCR1, (uint8_t)((c >> 5) & 0x3F), 9);
  reg(REG_FGCR2, (uint8_t)(c & 0x1F), 10);
  cache_ok = 1;
  Write_Dir(REG_DCR, 0xB0);                       /* fill, go */
  busy = 1;
}

/* Call once after screenDriverInit(). */
void hal_ra8875_init(void) {
  Write_Dir(REG_DPCR, 0x80);                      /* two layers (allowed at 480x272, 16 bpp) */
  cache_ok = 0; busy = 0;
  for (uint8_t layer = 0; layer < 2; layer++) {   /* clear both */
    wait_draw();
    Write_Dir(REG_MWCR1, layer);
    hal_fill_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);
  }
  wait_draw();
  shown = 0;
  Write_Dir(REG_LTPR0, shown);
}

/* Before game_render(): send drawing to the hidden layer. */
void hal_frame_begin(void) {
  wait_draw();
  Write_Dir(REG_MWCR1, (uint8_t)(shown ^ 1));
}

/* After game_render(): show what was just drawn. */
void hal_frame_end(void) {
  wait_draw();
  shown ^= 1;
  Write_Dir(REG_LTPR0, shown);
}

/* Sound: map SFX_* ids (core/sfx.h) to short samples or tones on your TLV5616 DAC here,
 * scaled by hal_volume (0..10). Left silent so everything runs before audio is ready. */
static uint8_t hal_volume = 6;
void hal_sound(uint8_t sfx) { (void)sfx; (void)hal_volume; }
void hal_set_volume(uint8_t level) { hal_volume = level > 10 ? 10 : level; }

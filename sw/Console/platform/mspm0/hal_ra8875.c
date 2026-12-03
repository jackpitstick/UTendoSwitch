/* hal_ra8875.c - core/hal.h on the UTendo Switch main board (MSPM0 + RA8875 over 4-wire SPI).
 *
 * Register use follows the RA8875 datasheet (480x272 at 16-bit colour supports two layers).
 *
 * Uses these from MainboardCode/src_MSPM0/ScreenDriver.c and inc/Clock.c:
 *   Write_Dir(reg, value)   write one RA8875 register
 *   LCD_readReg(reg)        read one RA8875 register
 *   LCD_CmdWrite / LCD_DataWrite   for single-pixel memory writes
 *   Clock_Delay(cycles), BusFreq   timed waits when reads don't work
 * and assumes screenDriverInit() has already run (480x272, 16-bit colour, SPI at 8 MHz).
 * Sound and the controllers are in MainboardCode/src_MSPM0/ConsoleBoard.c.
 *
 * How it draws:
 *   - every rectangle of 2 or more pixels uses the RA8875's own fill engine: 4 corner
 *     registers, colour, then "go". Registers that already hold the right value are skipped.
 *   - a 1x1 rectangle is written straight into display memory instead. The datasheet says a
 *     square's start and end point cannot be equal (section 7-5-4), and small text makes
 *     dozens of these per frame (Pong's "P2: press FIRE to join" line makes 31).
 *   - the CPU computes the next rectangle while the RA8875 is still filling this one.
 *   - the RA8875 has two display layers at 480x272: we draw into the hidden one and flip,
 *     so you never see a half-drawn frame. Set HAL_TWO_LAYERS to 0 to draw straight to the
 *     screen (for testing only: games that redraw everything each frame will flicker).
 *
 * The screen is on the 8-pin serial header (JP1), which has no WAIT pin, so the only way to
 * know a fill has finished is to read REG[90h] over SPI. hal_ra8875_init() first checks that
 * reads work (writes a register and reads it back). If they don't, or the busy flag never
 * clears, it waits a fixed time per pixel instead: slower, but nothing gets dropped.
 */
#include <stdint.h>
#include "../../core/hal.h"

#ifndef HAL_TWO_LAYERS
#define HAL_TWO_LAYERS 1
#endif

extern void Write_Dir(uint16_t cmd, uint16_t data);
extern uint8_t LCD_readReg(uint8_t reg);
extern void LCD_CmdWrite(uint16_t cmd);
extern void LCD_DataWrite(uint16_t data);
extern void Clock_Delay(uint32_t cycles);
extern volatile uint32_t BusFreq;

#define REG_DPCR   0x20   /* display configuration: bit 7 = two layers */
#define REG_MWCR0  0x40   /* bit 7 = 0: graphics mode, cursor moves left to right */
#define REG_MWCR1  0x41   /* bit 0 = layer that drawing goes to */
#define REG_CURH0  0x46   /* 0x46..0x49: memory write cursor x, y (low byte, high byte each) */
#define REG_MRWC   0x02   /* memory read/write data */
#define REG_LTPR0  0x52   /* bits 2..0 = layer shown: 0 = layer 1, 1 = layer 2 */
#define REG_FGCR0  0x63   /* foreground colour R (5 bits) */
#define REG_FGCR1  0x64   /* G (6 bits) */
#define REG_FGCR2  0x65   /* B (5 bits) */
#define REG_DCR    0x90   /* draw control: 0xB0 = filled rectangle, start; bit 7 = busy */
#define REG_DLHSR0 0x91   /* 0x91..0x98: x0, y0, x1, y1 (low byte, high byte each) */

/* Timed wait when the busy flag can't be read: 100 ns per pixel plus 2 us (a full screen
 * waits 13 ms). The datasheet gives no fill speed, so this is a cautious guess. Raise
 * NS_PER_PIXEL if big fills come out with pieces missing. */
#define NS_PER_PIXEL 100u
#define POLL_LIMIT   10000u   /* busy reads before giving up (~50 ms, a full fill is a few ms) */

static uint8_t cache[11];      /* last value written to 0x91..0x98 and 0x63..0x65 */
static uint8_t cache_ok;
static uint8_t busy;           /* a fill may still be running */
static uint8_t shown;          /* layer currently on screen (0 or 1) */
static uint8_t poll_bad;       /* reads don't work: use timed waits */
static uint32_t last_area;     /* pixels in the fill that may still be running */

static void wait_draw(void) {
  if (!busy) return;
  busy = 0;
  if (!poll_bad) {
    uint32_t n = 0;
    while (LCD_readReg(REG_DCR) & 0x80) {
      if (++n > POLL_LIMIT) {                     /* stuck: stop the engine, stop polling */
        Write_Dir(REG_DCR, 0x00);
        poll_bad = 1;
        break;
      }
    }
    return;
  }
  uint32_t cycles = last_area * (BusFreq / 1000000u) * NS_PER_PIXEL / 1000u
                  + 2u * (BusFreq / 1000000u);
  Clock_Delay(cycles);
}

static void reg(uint8_t r, uint8_t v, uint8_t slot) {
  if (cache_ok && cache[slot] == v) return;
  Write_Dir(r, v);
  cache[slot] = v;
}

/* One pixel, written into display memory on the layer chosen by MWCR1 bit 0. */
static void put_pixel(uint16_t x, uint16_t y, uint16_t c) {
  wait_draw();                                    /* memory writes during a fill get lost */
  Write_Dir(REG_CURH0,     (uint8_t)(x & 0xFF));
  Write_Dir(REG_CURH0 + 1, (uint8_t)(x >> 8));
  Write_Dir(REG_CURH0 + 2, (uint8_t)(y & 0xFF));
  Write_Dir(REG_CURH0 + 3, (uint8_t)(y >> 8));
  LCD_CmdWrite(REG_MRWC);
  LCD_DataWrite((uint8_t)(c >> 8));
  LCD_DataWrite((uint8_t)(c & 0xFF));
}

void hal_fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
  if (w <= 0 || h <= 0) return;
  if (w == 1 && h == 1) { put_pixel((uint16_t)x, (uint16_t)y, c); return; }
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
  last_area = (uint32_t)w * (uint32_t)h;
}

/* Wait until the last rectangle is finished and forget the cached register values. Call it
 * before writing RA8875 registers directly (display_test.c does). */
void hal_ra8875_sync(void) { wait_draw(); cache_ok = 0; }

/* 1 if register reads come back right. Writes a few patterns to REG[91h] and reads them. */
uint8_t hal_ra8875_reads_ok(void) {
  static const uint8_t pat[8] = {0x5A, 0xA5, 0x00, 0xFF, 0x01, 0x80, 0x3C, 0xC3};
  uint8_t ok = 1;
  for (uint8_t i = 0; i < 8; i++) {
    Write_Dir(REG_DLHSR0, pat[i]);
    if (LCD_readReg(REG_DLHSR0) != pat[i]) ok = 0;
  }
  cache_ok = 0;                                   /* REG[91h] no longer matches the cache */
  return ok;
}

/* Call once after screenDriverInit(). */
void hal_ra8875_init(void) {
  busy = 0;
  poll_bad = (uint8_t)!hal_ra8875_reads_ok();
  Write_Dir(REG_MWCR0, 0x00);                     /* graphics mode, for single pixels */
  Write_Dir(0x30, 0);  Write_Dir(0x31, 0);        /* active window = whole screen: x0 */
  Write_Dir(0x32, 0);  Write_Dir(0x33, 0);        /* y0 */
  Write_Dir(0x34, (SCREEN_W - 1) & 0xFF);  Write_Dir(0x35, (SCREEN_W - 1) >> 8);   /* x1 */
  Write_Dir(0x36, (SCREEN_H - 1) & 0xFF);  Write_Dir(0x37, (SCREEN_H - 1) >> 8);   /* y1 */
#if HAL_TWO_LAYERS
  Write_Dir(REG_DPCR, 0x80);                      /* two layers (allowed at 480x272, 16 bpp) */
  for (uint8_t layer = 0; layer < 2; layer++) {   /* clear both */
    wait_draw();
    Write_Dir(REG_MWCR1, layer);
    hal_fill_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);
  }
  wait_draw();
  shown = 0;
  Write_Dir(REG_LTPR0, shown);
#else
  Write_Dir(REG_DPCR, 0x00);                      /* one layer */
  Write_Dir(REG_MWCR1, 0x00);
  hal_fill_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);
  wait_draw();
#endif
}

/* Before game_render(): send drawing to the hidden layer. */
void hal_frame_begin(void) {
  wait_draw();
#if HAL_TWO_LAYERS
  Write_Dir(REG_MWCR1, (uint8_t)(shown ^ 1));
#endif
}

/* After game_render(): show what was just drawn. */
void hal_frame_end(void) {
  wait_draw();
#if HAL_TWO_LAYERS
  shown ^= 1;
  Write_Dir(REG_LTPR0, shown);
#endif
}

/* hal_sound() and hal_set_volume() are in MainboardCode/src_MSPM0/ConsoleBoard.c. */

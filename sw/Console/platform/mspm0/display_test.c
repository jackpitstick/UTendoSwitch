/* display_test.c - checks, one at a time, each RA8875 feature the console relies on.
 *
 * To run it: in main.c, after screenDriverInit() (and the other init calls), call
 * display_test() in place of pong_run() / utendo_run(). Declare it first with
 * void display_test(void); It never returns. Each step stays up for 3 seconds:
 *
 *  1. SPI reads. Whole screen GREEN = register reads work. RED = they don't: the console
 *     still runs, with timed waits, but check the SDO wire (screen JP1 pin 6 to PA4).
 *     This step uses the same memory-clear command as the white screen at power-up.
 *  2. Fill engine. Black screen with a red, green, blue and white block and "2 FILL".
 *  3. Single pixels. A dotted white line across the middle, one pixel at a time, and "3 PIXELS".
 *  4. Two layers. The screen swaps between BLUE with "LAYER 1" and YELLOW with "LAYER 2"
 *     once a second, 6 times. You should never see black or a half-drawn screen in between.
 *  5. The old bug. A green screen, then one red 1x1 rectangle through the fill engine (what
 *     the old driver did for every lone pixel of small text), then a white box in the middle.
 *       - white box, and at most one red dot: 1x1 fills are harmless on this screen.
 *       - no white box: a 1x1 fill jams the fill engine, so nothing drawn after it shows up.
 *       - red lines or blocks: a 1x1 fill draws garbage.
 *     Then the test starts again from step 1.
 */
#include <stdint.h>
#include "../../core/hal.h"
#include "../../core/gfx.h"

void hal_ra8875_init(void);
void hal_ra8875_sync(void);
uint8_t hal_ra8875_reads_ok(void);

extern void Write_Dir(uint16_t cmd, uint16_t data);
extern void Text_Background_Color1(uint16_t b_color);
extern void Clock_Delay1ms(uint32_t ms);

static void one_layer(void) {
  hal_ra8875_sync();
  Write_Dir(0x20, 0x00);          /* DPCR: one layer */
  Write_Dir(0x41, 0x00);          /* MWCR1: draw to layer 1 */
  Write_Dir(0x52, 0x00);          /* LTPR0: show layer 1 */
}

static void label(const char *s) {
  gfx_text(20, 20, s, 4, 0xFFFF);
  gfx_flush();
  hal_ra8875_sync();
}

void display_test(void) {
  hal_ra8875_init();
  for (;;) {
    /* 1: reads, shown with the memory-clear command (no fill engine involved) */
    one_layer();
    uint8_t ok = hal_ra8875_reads_ok();
    Text_Background_Color1(ok ? 0x07E0 : 0xF800);
    Write_Dir(0x8E, 0x80);        /* clear the whole screen to that colour */
    Clock_Delay1ms(3000);

    /* 2: fill engine */
    hal_fill_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);
    hal_fill_rect(40, 100, 80, 80, 0xF800);
    hal_fill_rect(150, 100, 80, 80, 0x07E0);
    hal_fill_rect(260, 100, 80, 80, 0x001F);
    hal_fill_rect(370, 100, 80, 80, 0xFFFF);
    label("2 FILL");
    Clock_Delay1ms(3000);

    /* 3: single pixels */
    hal_fill_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);
    for (int16_t x = 0; x < SCREEN_W; x += 3) hal_fill_rect(x, SCREEN_H / 2, 1, 1, 0xFFFF);
    label("3 PIXELS");
    Clock_Delay1ms(3000);

    /* 4: two layers, flipped once a second */
    hal_ra8875_sync();
    Write_Dir(0x20, 0x80);        /* DPCR: two layers */
    Write_Dir(0x41, 0x00);        /* draw to layer 1 */
    hal_fill_rect(0, 0, SCREEN_W, SCREEN_H, 0x001F);
    label("LAYER 1");
    Write_Dir(0x41, 0x01);        /* draw to layer 2 */
    hal_fill_rect(0, 0, SCREEN_W, SCREEN_H, 0xFFE0);
    gfx_text(20, 200, "LAYER 2", 4, 0x0000);
    gfx_flush();
    hal_ra8875_sync();
    for (uint8_t i = 0; i < 6; i++) {
      Write_Dir(0x52, (uint8_t)(i & 1));   /* show layer 1, then 2, ... */
      Clock_Delay1ms(1000);
    }

    /* 5: a red 1x1 rectangle straight through the fill engine, then a white box */
    one_layer();
    hal_fill_rect(0, 0, SCREEN_W, SCREEN_H, 0x07E0);
    hal_ra8875_sync();
    Write_Dir(0x63, 0x1F); Write_Dir(0x64, 0); Write_Dir(0x65, 0);   /* red */
    Write_Dir(0x91, 240); Write_Dir(0x92, 0);   /* start = end = (240, 50) */
    Write_Dir(0x93, 50);  Write_Dir(0x94, 0);
    Write_Dir(0x95, 240); Write_Dir(0x96, 0);
    Write_Dir(0x97, 50);  Write_Dir(0x98, 0);
    Write_Dir(0x90, 0xB0);                      /* fill, go */
    Clock_Delay1ms(20);                         /* a 1x1 fill would take well under 1 us */
    hal_ra8875_sync();                          /* the driver's cached registers are stale */
    hal_fill_rect(140, 86, 200, 100, 0xFFFF);
    Clock_Delay1ms(3000);
    Write_Dir(0x90, 0x00);                      /* stop the engine in case it is stuck */
    hal_ra8875_init();                          /* back to the console's normal setup */
  }
}

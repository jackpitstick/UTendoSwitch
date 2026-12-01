/* console.c - UTendo Switch shell: boot screen, home screen with game tiles,
 * HOME to suspend/resume, VOL+/VOL- with an on-screen level. */
#include "console.h"
#include "../core/app.h"
#include "../core/gfx.h"
#include "../core/sfx.h"

/* ---- the games and apps on the home screen, in tile order ---- */
static const App *const APPS[] = { &app_demontower, &app_racer, &app_pong, &app_ctest };
#define NAPPS ((int)(sizeof(APPS) / sizeof(APPS[0])))

enum { CS_BOOT = 0, CS_HOME, CS_APP };

#define TILE   128
#define GAP    20
#define ROW_X  24
#define ROW_Y  78
#define BOOT_TICKS 80

#define C_BG      0x18E3   /* near black */
#define C_TEXT    0xFFFF
#define C_DIM     0x9CF3
#define C_LINE    0x3186
#define C_PILL    0x4A69
#define C_ORANGE  0xBAA0   /* burnt orange: player 1, selection */
#define C_BLUE    0x339C   /* player 2 */
#define C_BODY    0x2965

static struct {
  uint8_t state, prev, volume, vol_show, home_dirty, text_dirty;
  int8_t sel, running, suspended, lastx;
  uint16_t timer;
  int16_t scroll;
  uint32_t ticks, seed;
} C;

uint8_t console_volume(void) { return C.volume; }

/* ================================================================== logic */

static void launch(int i) {
  const App *a = APPS[i];
  if (C.suspended == i && a->resume) a->resume();
  else a->init(C.seed ^ (C.ticks * 2654435761u));
  C.suspended = -1;
  C.running = (int8_t)i;
  C.state = CS_APP;
  hal_sound(SFX_LAUNCH);
}

static void go_home(void) {
  C.suspended = C.running;
  C.sel = C.running;
  C.running = -1;
  C.state = CS_HOME;
  C.home_dirty = 2;
  hal_sound(SFX_HOME);
}

void console_init(uint32_t seed) {
  C.state = CS_BOOT; C.timer = 0; C.prev = 0xFF;
  C.sel = 0; C.running = -1; C.suspended = -1; C.lastx = 0; C.scroll = 0;
  C.volume = 6; C.vol_show = 0; C.ticks = 0;
  C.seed = seed ? seed : 0x5EED1234u;
  hal_set_volume(C.volume);
}

void console_tick(const Pad *p1, const Pad *p2) {
  uint8_t any = (uint8_t)(p1->buttons | p2->buttons);
  uint8_t pressed = (uint8_t)(any & ~C.prev);
  C.prev = any;
  C.ticks++;
  if (C.vol_show && --C.vol_show == 0) {                 /* repaint what the volume panel covered */
    C.home_dirty = 2;
    if (C.state == CS_APP && APPS[C.running]->repaint) APPS[C.running]->repaint();
  }

  /* volume works everywhere */
  if (pressed & (BTN_VOL_UP | BTN_VOL_DN)) {
    if ((pressed & BTN_VOL_UP) && C.volume < 10) C.volume++;
    if ((pressed & BTN_VOL_DN) && C.volume > 0) C.volume--;
    hal_set_volume(C.volume);
    hal_sound(SFX_MENU);
    C.vol_show = 45;
    C.home_dirty = 2;
  }

  /* apps never see the system buttons */
  Pad a = *p1, b = *p2;
  a.buttons &= (uint8_t)~BTN_SYSTEM;
  b.buttons &= (uint8_t)~BTN_SYSTEM;

  switch (C.state) {
    case CS_BOOT:
      C.timer++;
      if (C.timer == 2) hal_sound(SFX_BOOT);
      if (C.timer > BOOT_TICKS || (C.timer > 15 && (pressed & (BTN_FIRE | BTN_USE | BTN_HOME)))) {
        C.state = CS_HOME; C.timer = 0; C.home_dirty = 2;
      }
      break;

    case CS_HOME: {
      int x = a.x ? a.x : b.x;
      int step = 0;
      if (x > 60 && C.lastx <= 60) step = 1;
      if (x < -60 && C.lastx >= -60) step = -1;
      C.lastx = (int8_t)x;
      if (pressed & BTN_STRAFE_R) step = 1;
      if (pressed & BTN_STRAFE_L) step = -1;
      if (step) {
        int s = C.sel + step;
        if (s >= 0 && s < NAPPS) { C.sel = (int8_t)s; C.text_dirty = 2; hal_sound(SFX_MENU); }
      }
      if (pressed & (BTN_FIRE | BTN_USE)) launch(C.sel);
      else if ((pressed & BTN_HOME) && C.suspended >= 0) launch(C.suspended);  /* HOME again: back to the game */
      /* keep the selected tile on screen, sliding smoothly */
      int32_t sx = ROW_X + C.sel * (TILE + GAP);
      int32_t target = C.scroll;
      if (sx - target + TILE > SCREEN_W - ROW_X) target = (int16_t)(sx + TILE - (SCREEN_W - ROW_X));
      if (sx - target < ROW_X) target = (int16_t)(sx - ROW_X);
      int32_t diff = target - C.scroll;
      C.scroll = (int16_t)((diff > -3 && diff < 3) ? target : C.scroll + diff / 3);
      if (diff) C.home_dirty = 2;
      C.timer++;
    } break;

    case CS_APP:
      if (pressed & BTN_HOME) go_home();
      else APPS[C.running]->tick(&a, &b);
      break;

    default:
      C.state = CS_HOME;
      break;
  }
}

/* ================================================================ drawing */

/* the console itself, as a small picture: orange and blue Joy-Cons around a screen */
static void draw_console_icon(int32_t x, int32_t y, int32_t h, int32_t lit) {
  int32_t jw = h * 36 / 100, bw = h * 120 / 100, r = h / 5;
  gfx_round_rect(x, y, jw + r, h, r, C_ORANGE);
  gfx_round_rect(x + jw + bw - r, y, jw + r, h, r, C_BLUE);
  gfx_rect(x + jw, y, bw, h, C_BODY);
  int32_t m = h / 12 + 1;
  gfx_rect(x + jw + m, y + m, bw - 2 * m, h - 2 * m, 0x0000);
  if (lit > 0) {                                     /* boot: the screen fills with light */
    int32_t sw = bw - 4 * m, sh = h - 4 * m;
    gfx_rect(x + jw + 2 * m, y + 2 * m + sh - sh * lit / 256, sw, sh * lit / 256, 0x6A00);
  }
  int32_t sr = h * 11 / 100 + 1, br = h * 4 / 100 + 1, d = h * 9 / 100 + 1;
  int32_t lx = x + jw / 2, rx = x + jw + bw + jw / 2;
  gfx_circle(lx, y + h * 28 / 100, sr, 0x18C3);          /* sticks */
  gfx_circle(rx, y + h * 72 / 100, sr, 0x18C3);
  for (int i = 0; i < 2; i++) {                          /* button diamonds */
    int32_t cx = i ? rx : lx, cy = y + (i ? h * 30 / 100 : h * 70 / 100);
    gfx_circle(cx, cy - d, br, 0x18C3); gfx_circle(cx, cy + d, br, 0x18C3);
    gfx_circle(cx - d, cy, br, 0x18C3); gfx_circle(cx + d, cy, br, 0x18C3);
  }
}

static void draw_boot(void) {
  int32_t h = 96, w = h * 36 / 100 * 2 + h * 120 / 100, x = (SCREEN_W - w) / 2;
  int32_t lit = C.timer * 256 / 45;
  if (lit > 256) lit = 256;
  if (C.timer <= 2) {                      /* first frames: everything, once per layer */
    gfx_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);
    draw_console_icon(x, 46, h, lit);
    int32_t tw = gfx_text_w("UTendo Switch", 4), tx = (SCREEN_W - tw) / 2;
    gfx_text(tx, 176, "UTendo", 4, C_ORANGE);
    gfx_text(tx + 7 * 24, 176, "Switch", 4, C_TEXT);
  } else {                                 /* then only the screen filling with light */
    int32_t jw = h * 36 / 100, bw = h * 120 / 100, m = h / 12 + 1;
    int32_t sw = bw - 4 * m, sh = h - 4 * m;
    gfx_rect(x + jw + 2 * m, 46 + 2 * m + sh - sh * lit / 256, sw, sh * lit / 256, 0x6A00);
  }
}

static void pill(int32_t x, int32_t y, const char *label, uint16_t c) {
  int32_t w = gfx_text_w(label, 1) + 14;
  gfx_round_rect(x, y, w, 16, 8, c);
  gfx_text(x + 7, y + 4, label, 1, C_TEXT);
}

static int32_t hint(int32_t x, int32_t y, const char *button, const char *what) {
  pill(x, y, button, C_PILL);
  int32_t bw = gfx_text_w(button, 1) + 14;
  gfx_text(x + bw + 6, y + 4, what, 1, C_DIM);
  return x + bw + 6 + gfx_text_w(what, 1) + 18;
}

static void draw_volume_bars(int32_t x, int32_t y, uint16_t on, uint16_t off) {
  /* speaker */
  gfx_rect(x, y + 5, 4, 6, on);
  gfx_rect(x + 4, y + 3, 2, 10, on);
  gfx_rect(x + 6, y + 1, 2, 14, on);
  for (int i = 0; i < 5; i++)
    gfx_rect(x + 14 + i * 7, y + 12 - 2 * i, 5, 4 + 2 * i, C.volume > i * 2 ? on : off);
}

/* every tile gets a frame each frame: the selected one pulses, the others are painted
 * in the background colour, which also wipes out an old selection on either layer */
static void draw_frames(void) {
  int32_t ph = (int32_t)(C.ticks % 30);
  uint16_t on = gfx_shade(C_ORANGE, 230 + (ph < 15 ? ph : 30 - ph) * 6);
  for (int i = 0; i < NAPPS; i++) {
    int32_t x = ROW_X + i * (TILE + GAP) - C.scroll;
    if (x + TILE + 7 <= 0 || x - 7 >= SCREEN_W) continue;
    gfx_frame(x - 7, ROW_Y - 7, TILE + 14, TILE + 14, 4, i == C.sel ? on : C_BG);
  }
}

/* everything that doesn't depend on which tile is selected */
static void draw_home_static(void) {
  gfx_rect(0, 0, SCREEN_W, SCREEN_H, C_BG);
  draw_console_icon(16, 10, 24, 0);                   /* top bar */
  gfx_text(80, 18, "UTendo", 1, C_ORANGE);
  gfx_text(80 + 7 * 6, 18, "Switch", 1, C_TEXT);
  gfx_round_rect(398, 9, 66, 24, 12, C_TEXT);          /* status pill with the volume */
  draw_volume_bars(408, 13, 0x0000, 0xBDF7);
  for (int i = 0; i < NAPPS; i++) {                    /* tiles */
    int32_t x = ROW_X + i * (TILE + GAP) - C.scroll;
    if (x + TILE <= 0 || x >= SCREEN_W) continue;
    APPS[i]->icon((int16_t)x, ROW_Y, TILE);
    if (i == C.suspended) {                            /* paused badge */
      gfx_round_rect(x + 6, ROW_Y + TILE - 24, 30, 18, 6, 0x0000);
      gfx_rect(x + 15, ROW_Y + TILE - 20, 4, 10, C_TEXT);
      gfx_rect(x + 23, ROW_Y + TILE - 20, 4, 10, C_TEXT);
    }
  }
  gfx_rect(0, 240, SCREEN_W, 1, C_LINE);
}

/* the words that change with the selection: title, description, button hints */
static void draw_home_text(int clear) {
  const App *sel = APPS[C.sel];
  if (clear) {
    gfx_rect(0, 40, SCREEN_W, 30, C_BG);
    gfx_rect(0, 216, SCREEN_W, 20, C_BG);
    gfx_rect(0, 244, SCREEN_W, SCREEN_H - 244, C_BG);
  }
  gfx_text(ROW_X, 46, sel->name, 3, C_TEXT);
  gfx_text(ROW_X, 222, C.suspended == C.sel ? "Paused" : sel->info, 1, C_DIM);
  int32_t x = 16;
  x = hint(x, 248, "FIRE", C.suspended == C.sel ? "Resume" : "Start");
  x = hint(x, 248, "< >", "Choose");
  if (C.suspended >= 0) hint(x, 248, "HOME", "Back to game");
}

static void draw_volume_overlay(void) {
  gfx_round_rect(344, 8, 128, 30, 15, 0x10A2);
  gfx_text(358, 19, "Vol", 1, C_TEXT);
  for (int i = 0; i < 10; i++)
    gfx_rect(384 + i * 8, 15, 6, 16, i < C.volume ? C_ORANGE : C_PILL);
}

void console_render(void) {
  switch (C.state) {
    case CS_BOOT: draw_boot(); break;
    case CS_HOME:
      /* The home screen is still most of the time. Repaint it fully only when something
       * changed (twice: once per display layer), just the words when the selection moves,
       * and otherwise only the tile frames (one of them pulses). */
      if (C.home_dirty) {
        C.home_dirty--;
        draw_home_static();
        draw_home_text(0);
      } else if (C.text_dirty) {
        draw_home_text(1);
      }
      if (C.text_dirty) C.text_dirty--;
      draw_frames();
      break;
    case CS_APP:  APPS[C.running]->render(); break;
    default: break;
  }
  if (C.vol_show) draw_volume_overlay();
  gfx_flush();
}

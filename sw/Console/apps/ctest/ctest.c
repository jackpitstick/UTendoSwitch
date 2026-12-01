/* ctest.c - Controller Test: shows both Joy-Cons live (stick position, every button,
 * raw values). Handy for checking ADC scaling and button wiring during bring-up. */
#include "../../core/app.h"
#include "../../core/gfx.h"
#include "../../shell/console.h"

#define C_BG    0x18E3
#define C_PANEL 0x2124
#define C_OFF   0x3186
#define C_TEXT  0xFFFF
#define C_DIM   0x9CF3

static Pad pads[2], shown[2];
static uint8_t touched[2], shown_touch[2];   /* bit per button that has worked at least once */
static uint8_t full_dirty, pdirty[2];        /* frames still to draw (2 = both display layers) */

static void ct_init(uint32_t seed) {
  (void)seed;
  for (int i = 0; i < 2; i++) {
    pads[i].x = pads[i].y = 0; pads[i].buttons = 0; touched[i] = 0;
    shown[i] = pads[i]; shown_touch[i] = 0; pdirty[i] = 2;
  }
  full_dirty = 2;
}

static void ct_repaint(void) { full_dirty = 2; }

static void ct_tick(const Pad *a, const Pad *b) {
  pads[0] = *a; pads[1] = *b;
  touched[0] |= a->buttons;
  touched[1] |= b->buttons;
  for (int i = 0; i < 2; i++) {
    if (pads[i].x != shown[i].x || pads[i].y != shown[i].y || pads[i].buttons != shown[i].buttons ||
        touched[i] != shown_touch[i]) {
      shown[i] = pads[i]; shown_touch[i] = touched[i]; pdirty[i] = 2;
    }
  }
}

static const char *const names[5] = { "FIRE", "USE", "L", "R", "RUN" };
static const uint8_t bits[5] = { BTN_FIRE, BTN_USE, BTN_STRAFE_L, BTN_STRAFE_R, BTN_RUN };

#define PX(i) (16 + (i) * 232)
#define PY 48
#define SQ    45                   /* stick box half-size: repainted whole whenever it changes */
#define TRAVEL 35                  /* dot travel at full deflection; TRAVEL + dot radius < SQ */
#define DOT   8

static void panel_static(int i) {
  uint16_t col = i ? 0x339C : 0xBAA0;
  int32_t x = PX(i), y = PY;
  gfx_round_rect(x, y, 216, 186, 10, C_PANEL);
  gfx_round_rect(x, y, 216, 26, 10, col);
  gfx_rect(x, y + 16, 216, 10, col);
  gfx_text(x + 10, y + 6, i ? "Player 2" : "Player 1", 2, C_TEXT);
  gfx_frame(x + 62 - SQ - 2, y + 88 - SQ - 2, 2 * SQ + 5, 2 * SQ + 5, 2, 0x4208);   /* stick box */
}

/* the parts that change: drawn over their own background every time. The stick box is
 * square because the raw values are (a diagonal can read full scale on both axes), so the
 * dot can never land outside the area that gets repainted. The disc shows the round gate. */
static void panel_live(int i) {
  const Pad *p = &shown[i];
  uint16_t col = i ? 0x339C : 0xBAA0;
  int32_t x = PX(i), y = PY, cx = x + 62, cy = y + 88;
  char buf[24];
  gfx_rect(cx - SQ, cy - SQ, 2 * SQ + 1, 2 * SQ + 1, 0x0841);
  gfx_circle(cx, cy, SQ - 2, 0x18E3);                           /* the round gate */
  gfx_rect(cx - SQ, cy, 2 * SQ + 1, 1, 0x3186);
  gfx_rect(cx, cy - SQ, 1, 2 * SQ + 1, 0x3186);
  int32_t dx = p->x * TRAVEL / 127, dy = -p->y * TRAVEL / 127;
  if (dx > TRAVEL) dx = TRAVEL;                                  /* x or y of -128 */
  if (dx < -TRAVEL) dx = -TRAVEL;
  if (dy > TRAVEL) dy = TRAVEL;
  if (dy < -TRAVEL) dy = -TRAVEL;
  gfx_circle(cx + dx, cy + dy, DOT, col);

  gfx_rect(x + 14, y + 140, 100, 38, C_PANEL);
  gfx_put_int(gfx_put_str(buf, "x "), p->x);
  gfx_text(x + 14, y + 142, buf, 2, C_TEXT);
  gfx_put_int(gfx_put_str(buf, "y "), p->y);
  gfx_text(x + 14, y + 162, buf, 2, C_TEXT);

  for (int k = 0; k < 5; k++) {           /* lit while held; green dot once it has worked */
    int32_t by = y + 36 + k * 28;
    int on = (p->buttons & bits[k]) != 0;
    gfx_round_rect(x + 124, by, 72, 22, 11, on ? col : C_OFF);
    gfx_text_center(x + 160, by + 5, names[k], 2, on ? C_TEXT : C_DIM);
    gfx_circle(x + 204, by + 11, 3, (shown_touch[i] & bits[k]) ? 0x2688 : C_OFF);
  }
  char *q = gfx_put_str(buf, "bits ");
  for (int k = 4; k >= 0; k--) *q++ = (char)((p->buttons >> k) & 1 ? '1' : '0');
  *q = 0;
  gfx_rect(x + 124, y + 175, 70, 9, C_PANEL);
  gfx_text(x + 124, y + 176, buf, 1, C_DIM);
}

static void ct_render(void) {
  int full = full_dirty > 0;
  if (full) {
    char buf[24];
    full_dirty--;
    gfx_rect(0, 0, SCREEN_W, SCREEN_H, C_BG);
    gfx_text(16, 10, "Controller test", 2, C_TEXT);
    gfx_text(16, 30, "Green dot: that button has worked at least once.", 1, C_DIM);
    panel_static(0);
    panel_static(1);
    gfx_put_str(gfx_put_int(gfx_put_str(buf, "Volume "), console_volume()), "/10");
    gfx_text(16, 248, buf, 1, C_DIM);
    gfx_text(SCREEN_W - 16 - gfx_text_w("HOME to exit", 1), 248, "HOME to exit", 1, C_DIM);
  }
  for (int i = 0; i < 2; i++) {
    if (full || pdirty[i]) {
      panel_live(i);
      if (pdirty[i]) pdirty[i]--;
    }
  }
}

static void ct_icon(int16_t x, int16_t y, int16_t s) {
  gfx_rect(x, y, s, s, 0x2965);
  int32_t w = s * 30 / 100, h = s * 70 / 100, top = y + s * 15 / 100;
  for (int i = 0; i < 2; i++) {
    int32_t jx = i ? x + s / 2 + s / 20 : x + s / 2 - s / 20 - w;
    gfx_round_rect(jx, top, w, h, w / 3, i ? 0x339C : 0xBAA0);
    int32_t cx = jx + w / 2;
    gfx_circle(cx, top + (i ? h * 70 / 100 : h * 28 / 100), w / 4, 0x18C3);
    int32_t by = top + (i ? h * 30 / 100 : h * 70 / 100), d = w / 5, r = w / 12 + 1;
    gfx_circle(cx, by - d, r, 0x18C3); gfx_circle(cx, by + d, r, 0x18C3);
    gfx_circle(cx - d, by, r, 0x18C3); gfx_circle(cx + d, by, r, 0x18C3);
  }
}

const App app_ctest = {
  "Controller Test", "Check both Joy-Cons: sticks, buttons and raw values",
  ct_init, ct_tick, ct_render, 0, ct_repaint, ct_icon,
};

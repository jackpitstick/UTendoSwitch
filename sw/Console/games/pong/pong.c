/* pong.c - Pong for the UTendo Switch. Player 1 (orange) on the left; the right paddle is
 * the computer until player 2 presses FIRE to take over. First to 7 wins.
 * Positions are Q8 pixels (256 = one pixel). */
#include "../../core/app.h"
#include "../../core/gfx.h"
#include "../../core/sfx.h"

#define TOP   40            /* court top (just below the scores) */
#define BOT   262           /* court bottom */
#define PW    8             /* paddle width / height, ball size */
#define PH    48
#define BS    8
#define LX    20            /* left paddle x */
#define RX    (SCREEN_W - 20 - PW)
#define WIN   7
#define Q     256           /* Q8 */

#define C_P1   0xBAA0       /* burnt orange */
#define C_P2   0x339C       /* blue */
#define C_LINE 0x4208

enum { PS_SERVE = 0, PS_PLAY, PS_OVER };

typedef struct { int32_t y; uint8_t human, score; } Paddle;

static struct {
  uint8_t state, winner, prev_a, prev_b;
  int8_t serve_dir;
  uint16_t timer;
  int32_t bx, by, vx, vy, cpu_err;
  Paddle p[2];
  uint32_t rng, ticks;
} S;

static uint32_t prng(void) {
  uint32_t x = S.rng;
  x ^= x << 13; x ^= x >> 17; x ^= x << 5;
  return S.rng = x;
}

static int32_t clamp32(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

static void serve(int dir) {
  S.bx = (SCREEN_W / 2 - BS / 2) * Q;
  S.by = ((TOP + BOT) / 2 - BS / 2) * Q;
  S.vx = S.vy = 0;
  S.serve_dir = (int8_t)dir;
  S.state = PS_SERVE;
  S.timer = 40;
  S.cpu_err = ((int32_t)(prng() % 33) - 16) * Q;
}

static void new_match(void) {
  for (int i = 0; i < 2; i++) { S.p[i].y = ((TOP + BOT) / 2 - PH / 2) * Q; S.p[i].score = 0; }
  serve((prng() & 1) ? 1 : -1);
}

static void pong_repaint(void);

static void pong_init(uint32_t seed) {
  S.rng = seed | 1u;
  S.p[0].human = 1;
  S.p[1].human = 0;
  S.prev_a = S.prev_b = 0xFF;
  S.ticks = 0;
  pong_repaint();                                   /* draw everything on both layers */
  new_match();
}

static void move_human(Paddle *p, const Pad *pad) {
  int32_t y = pad->y;
  if (y > -14 && y < 14) y = 0;
  p->y -= y * 7 * Q / 127;                        /* stick up = paddle up */
  p->y = clamp32(p->y, TOP * Q, (BOT - PH) * Q);
}

static void move_cpu(Paddle *p, int side) {
  int32_t target = ((TOP + BOT) / 2 - PH / 2) * Q;     /* drift back to the middle */
  int coming = side ? S.vx > 0 : S.vx < 0;
  if (S.state == PS_PLAY && coming) target = S.by + BS * Q / 2 - PH * Q / 2 + S.cpu_err;
  int32_t d = clamp32(target - p->y, -(4 * Q + 64), 4 * Q + 64);  /* 4.25 px per tick */
  p->y = clamp32(p->y + d, TOP * Q, (BOT - PH) * Q);
}

static void bounce(int side) {
  const Paddle *p = &S.p[side];
  int32_t off = (S.by + BS * Q / 2) - (p->y + PH * Q / 2);   /* where on the paddle it hit */
  int32_t speed = (S.vx < 0 ? -S.vx : S.vx) + Q / 4;          /* a little faster each hit */
  if (speed > 10 * Q) speed = 10 * Q;
  S.vx = side ? -speed : speed;
  S.vy = clamp32(off / 4, -7 * Q, 7 * Q);                     /* edges send it steeper */
  S.bx = side ? (RX - BS) * Q : (LX + PW) * Q;
  S.cpu_err = ((int32_t)(prng() % 33) - 16) * Q;
  hal_sound(SFX_BLIP);
}

static int hits(const Paddle *p) {
  return S.by + BS * Q > p->y && S.by < p->y + PH * Q;
}

static void point(int side) {
  S.p[side].score++;
  hal_sound(SFX_SCORE);
  if (S.p[side].score >= WIN) { S.state = PS_OVER; S.winner = (uint8_t)side; S.timer = 0; }
  else serve(side ? -1 : 1);                       /* serve towards whoever lost the point */
}

static void pong_tick(const Pad *a, const Pad *b) {
  uint8_t pa = (uint8_t)(a->buttons & ~S.prev_a), pb = (uint8_t)(b->buttons & ~S.prev_b);
  S.prev_a = a->buttons; S.prev_b = b->buttons;
  S.ticks++;

  if (!S.p[1].human && (pb & BTN_FIRE)) { S.p[1].human = 1; hal_sound(SFX_LAUNCH); }

  if (S.state == PS_OVER) {
    if (++S.timer > 30 && ((pa | pb) & BTN_FIRE)) new_match();
    return;
  }

  move_human(&S.p[0], a);
  if (S.p[1].human) move_human(&S.p[1], b); else move_cpu(&S.p[1], 1);

  if (S.state == PS_SERVE) {
    if (--S.timer == 0) {
      S.vx = S.serve_dir * 4 * Q;
      S.vy = ((int32_t)(prng() % 5) - 2) * Q;
      S.state = PS_PLAY;
    }
    return;
  }

  S.bx += S.vx; S.by += S.vy;
  if (S.by < TOP * Q)               { S.by = 2 * TOP * Q - S.by; S.vy = -S.vy; hal_sound(SFX_BOOP); }
  if (S.by > (BOT - BS) * Q)        { S.by = 2 * (BOT - BS) * Q - S.by; S.vy = -S.vy; hal_sound(SFX_BOOP); }
  if (S.vx < 0 && S.bx <= (LX + PW) * Q && S.bx + BS * Q >= LX * Q && hits(&S.p[0])) bounce(0);
  if (S.vx > 0 && S.bx + BS * Q >= RX * Q && S.bx <= (RX + PW) * Q && hits(&S.p[1])) bounce(1);
  if (S.bx + BS * Q < 0) point(1);
  else if (S.bx > SCREEN_W * Q) point(0);
}

/* ---------------------------------------------------------------- drawing
 *
 * Pong used to clear the whole screen to black and rebuild it every frame. No other game
 * does that: Turbo Rally and the home screen only repaint what changed, and Demon Tower
 * paints each pixel of its view straight in its final colour. Blanking the screen means
 * that any moment the frame being drawn is visible (a layer flip that lands mid-refresh, a
 * frame that runs long) shows up as the whole court flashing, which is what Pong did on
 * the board.
 *
 * Now Pong draws like the others. The RA8875 shows one layer while we draw into the other,
 * and both keep their contents, so for each layer we remember what is on it (D[layer]) and
 * only fix what differs: the strip a paddle moved off and onto, the part of the ball's old
 * square the new one doesn't cover, a score that changed. Nothing is ever painted in a
 * colour it won't keep, so there is nothing to flash even without the second layer.
 * The court is drawn in full only on the first frames of each layer, after the console has
 * drawn over the screen (repaint) and when Pong comes back from the home screen (resume).
 * tests/pong_draw_test.c checks every frame against a full redraw, pixel for pixel.
 */
#define C_WALL     0x8410
#define C_HINT     0x6B4D
#define HINT_TEXT  "P2: press FIRE to join"
#define HINT_CX    (SCREEN_W / 2 + 120)
#define HINT_Y     (BOT - 14)
#define SCORE_CX(i) (SCREEN_W / 2 + ((i) ? 60 : -60))
#define PANEL_X    (SCREEN_W / 2 - 150)
#define PANEL_Y    100
#define PANEL_W    300
#define PANEL_H    78

typedef struct { int16_t x, y, w, h; } Box;

static struct {
  uint8_t valid;               /* 0: draw this layer in full next time */
  uint8_t ball_on, human, panel;
  uint8_t score[2];
  int16_t py[2], bx, by;       /* paddle and ball positions, whole pixels */
} D[2];
static uint8_t layer;          /* the layer the next render() draws into */

static Box box(int32_t x, int32_t y, int32_t w, int32_t h) {
  Box b = { (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h };
  return b;
}
static void fill(Box b, uint16_t c) { gfx_rect(b.x, b.y, b.w, b.h, c); }
static int overlap(Box a, Box b) {
  return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}
static void fill_clipped(Box a, Box clip, uint16_t c) {          /* a, inside clip only */
  int32_t x0 = a.x > clip.x ? a.x : clip.x, y0 = a.y > clip.y ? a.y : clip.y;
  int32_t x1 = a.x + a.w < clip.x + clip.w ? a.x + a.w : clip.x + clip.w;
  int32_t y1 = a.y + a.h < clip.y + clip.h ? a.y + a.h : clip.y + clip.h;
  if (x1 > x0 && y1 > y0) gfx_rect(x0, y0, x1 - x0, y1 - y0, c);
}
/* the parts of a that b doesn't cover: up to 4 boxes */
static int subtract(Box a, Box b, Box out[4]) {
  if (!overlap(a, b)) { out[0] = a; return 1; }
  int n = 0;
  int32_t ax1 = a.x + a.w, ay1 = a.y + a.h, bx1 = b.x + b.w, by1 = b.y + b.h;
  int32_t y0 = a.y > b.y ? a.y : b.y, y1 = ay1 < by1 ? ay1 : by1;
  if (b.y > a.y) out[n++] = box(a.x, a.y, a.w, b.y - a.y);
  if (by1 < ay1) out[n++] = box(a.x, by1, a.w, ay1 - by1);
  if (b.x > a.x) out[n++] = box(a.x, y0, b.x - a.x, y1 - y0);
  if (bx1 < ax1) out[n++] = box(bx1, y0, ax1 - bx1, y1 - y0);
  return n;
}

/* Is pixel (px, py) lit in text s drawn at (x, y), scale sc? (same layout as gfx_text) */
static int text_lit(const char *s, int32_t x, int32_t y, int sc, int32_t px, int32_t py) {
  int32_t dx = px - x, dy = py - y;
  if (dx < 0 || dy < 0 || dy >= 7 * sc) return 0;
  int32_t ch = dx / (6 * sc), col = (dx % (6 * sc)) / sc;
  for (int32_t k = 0; k < ch; k++) if (!s[k]) return 0;
  if (!s[ch] || col >= 5) return 0;
  const uint8_t *g = font_glyph(s[ch]);
  return g && (g[dy / sc] & (0x10 >> col));
}

/* Change text `was` at x_was into `now` at x_now (same y and scale) by painting only the
 * pixels that differ: no blanking first, so letters both share never flash. */
static void retext(const char *was, int32_t x_was, const char *now, int32_t x_now,
                   int32_t y, int sc, uint16_t c) {
  int32_t x0 = x_was < x_now ? x_was : x_now;
  int32_t e0 = x_was + gfx_text_w(was, sc), e1 = x_now + gfx_text_w(now, sc);
  int32_t x1 = e0 > e1 ? e0 : e1;
  for (int32_t row = y; row < y + 7 * sc; row += sc) {      /* glyph rows are sc pixels tall */
    int32_t run = x0;
    int prev = 0;
    for (int32_t px = x0; px <= x1; px++) {
      int a = px < x1 && text_lit(was, x_was, y, sc, px, row);
      int b = px < x1 && text_lit(now, x_now, y, sc, px, row);
      int st = b && !a ? 1 : a && !b ? 2 : 0;                /* 1 light it, 2 clear it */
      if (st != prev) {
        if (prev) gfx_rect(run, row, px - run, sc, prev == 1 ? c : 0x0000);
        run = px; prev = st;
      }
    }
  }
}

/* Text s at (x, y), but only the part inside r. */
static void text_clipped(const char *s, int32_t x, int32_t y, int sc, uint16_t c, Box r) {
  int32_t x0 = r.x > x ? r.x : x, x1 = r.x + r.w;
  int32_t y0 = r.y > y ? r.y : y, y1 = r.y + r.h < y + 7 * sc ? r.y + r.h : y + 7 * sc;
  int32_t xe = x + gfx_text_w(s, sc);
  if (x1 > xe) x1 = xe;
  for (int32_t row = y0; row < y1; row++) {
    int32_t run = -1;
    for (int32_t px = x0; px <= x1; px++) {
      int lit = px < x1 && text_lit(s, x, y, sc, px, row);
      if (lit && run < 0) run = px;
      if (!lit && run >= 0) { gfx_rect(run, row, px - run, 1, c); run = -1; }
    }
  }
}

static Box paddle_box(int side, int32_t y) { return box(side ? RX : LX, y, PW, PH); }
static Box ball_box(int32_t x, int32_t y) { return box(x, y, BS, BS); }
static Box text_box(int32_t cx, int32_t y, const char *s, int sc) {
  int w = gfx_text_w(s, sc);
  return box(cx - w / 2, y, w, 7 * sc);
}
static Box hint_box(void) { return text_box(HINT_CX, HINT_Y, HINT_TEXT, 1); }
static const char *right_label(uint8_t human) { return human ? "P2" : "CPU"; }

/* Paint r, and nothing outside it, as the court looks under the ball: background, walls,
 * centre line, the "join" hint and the paddles at py[]. */
static void repair(Box r, uint8_t human, const int16_t py[2]) {
  fill(r, 0x0000);
  fill_clipped(box(0, TOP - 4, SCREEN_W, 4), r, C_WALL);
  fill_clipped(box(0, BOT, SCREEN_W, 4), r, C_WALL);
  for (int y = TOP + 4; y < BOT; y += 16) fill_clipped(box(SCREEN_W / 2 - 2, y, 4, 8), r, C_LINE);
  Box h = hint_box();
  if (!human && overlap(r, h)) text_clipped(HINT_TEXT, h.x, h.y, 1, C_HINT, r);
  fill_clipped(paddle_box(0, py[0]), r, C_P1);
  fill_clipped(paddle_box(1, py[1]), r, C_P2);
}

static void draw_score(int i) {
  char buf[8];
  gfx_put_int(buf, S.p[i].score);
  gfx_text_center(SCORE_CX(i), 4, buf, 4, i ? C_P2 : C_P1);
}

static void draw_panel(uint8_t from, uint8_t to) {       /* game over box, version from -> to */
  if (from == 0) {
    const char *who = S.winner == 0 ? "Player 1 wins" : S.p[1].human ? "Player 2 wins" : "The CPU wins";
    fill(box(PANEL_X, PANEL_Y, PANEL_W, PANEL_H), 0x0000);
    gfx_text_center(SCREEN_W / 2, 110, who, 3, S.winner ? C_P2 : C_P1);
  }
  if (to == 2) gfx_text_center(SCREEN_W / 2, 150, "FIRE to play again", 2, 0xFFFF);
}

/* everything, from scratch: a fresh layer, or after the console drew over the screen */
static void draw_all(const int16_t py[2], uint8_t ball_on, int16_t bx, int16_t by, uint8_t panel) {
  gfx_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);
  gfx_rect(0, TOP - 4, SCREEN_W, 4, C_WALL);
  gfx_rect(0, BOT, SCREEN_W, 4, C_WALL);
  for (int y = TOP + 4; y < BOT; y += 16) gfx_rect(SCREEN_W / 2 - 2, y, 4, 8, C_LINE);
  draw_score(0);
  draw_score(1);
  gfx_text(LX, 12, "P1", 2, C_P1);
  const char *right = right_label(S.p[1].human);
  gfx_text(SCREEN_W - LX - gfx_text_w(right, 2), 12, right, 2, C_P2);
  if (!S.p[1].human) gfx_text_center(HINT_CX, HINT_Y, HINT_TEXT, 1, C_HINT);
  fill(paddle_box(0, py[0]), C_P1);
  fill(paddle_box(1, py[1]), C_P2);
  if (ball_on) fill(ball_box(bx, by), 0xFFFF);
  if (panel) draw_panel(0, panel);
}

static void pong_render(void) {
  int L = layer;
  layer ^= 1;

  /* what this layer should show now */
  int16_t py[2] = { (int16_t)(S.p[0].y / Q), (int16_t)(S.p[1].y / Q) };
  uint8_t ball_on = S.state == PS_PLAY || (S.state == PS_SERVE && (S.timer & 4));
  int16_t bx = (int16_t)(S.bx / Q), by = (int16_t)(S.by / Q);
  uint8_t human = S.p[1].human;
  uint8_t panel = S.state != PS_OVER ? 0 : S.timer > 30 ? 2 : 1;

  if (!D[L].valid) {
    draw_all(py, ball_on, bx, by, panel);
  } else {
    Box pieces[4];
    Box old_ball = ball_box(D[L].bx, D[L].by);
    int ball_dirty = ball_on != D[L].ball_on || (ball_on && (bx != D[L].bx || by != D[L].by));

    /* the game-over box went away: put the court back where it was */
    if (D[L].panel && !panel) repair(box(PANEL_X, PANEL_Y, PANEL_W, PANEL_H), human, py);

    for (int i = 0; i < 2; i++) {
      if (S.p[i].score == D[L].score[i]) continue;
      char was[8], now[8];
      gfx_put_int(was, D[L].score[i]);
      gfx_put_int(now, S.p[i].score);
      retext(was, SCORE_CX(i) - gfx_text_w(was, 4) / 2, now, SCORE_CX(i) - gfx_text_w(now, 4) / 2,
             4, 4, i ? C_P2 : C_P1);
    }

    if (human != D[L].human) {                                 /* player 2 joined */
      const char *was = right_label(D[L].human), *now = right_label(human);
      retext(was, SCREEN_W - LX - gfx_text_w(was, 2), now, SCREEN_W - LX - gfx_text_w(now, 2), 12, 2, C_P2);
      if (!D[L].human) repair(hint_box(), human, py);          /* hint gone */
      else gfx_text_center(HINT_CX, HINT_Y, HINT_TEXT, 1, C_HINT);
      if (D[L].ball_on && overlap(old_ball, hint_box())) ball_dirty = 1;
    }

    for (int i = 0; i < 2; i++) {                              /* paddles: just the strips */
      if (py[i] == D[L].py[i]) continue;
      Box was = paddle_box(i, D[L].py[i]), now = paddle_box(i, py[i]);
      int n = subtract(was, now, pieces);
      for (int k = 0; k < n; k++) repair(pieces[k], human, py);
      n = subtract(now, was, pieces);
      for (int k = 0; k < n; k++) fill(pieces[k], i ? C_P2 : C_P1);
      if (D[L].ball_on && (overlap(old_ball, was) || overlap(old_ball, now))) ball_dirty = 1;
    }

    if (ball_dirty) {                                          /* ball: old square minus new */
      if (D[L].ball_on) {
        int n = 1;
        if (ball_on) n = subtract(old_ball, ball_box(bx, by), pieces);
        else pieces[0] = old_ball;
        for (int k = 0; k < n; k++) repair(pieces[k], human, py);
      }
      if (ball_on) fill(ball_box(bx, by), 0xFFFF);
    }

    if (panel != D[L].panel && panel) draw_panel(D[L].panel, panel);
  }

  D[L].valid = 1;
  D[L].ball_on = ball_on; D[L].bx = bx; D[L].by = by;
  D[L].py[0] = py[0]; D[L].py[1] = py[1];
  D[L].score[0] = S.p[0].score; D[L].score[1] = S.p[1].score;
  D[L].human = human; D[L].panel = panel;
}

/* the console drew over the screen (volume panel): draw both layers in full again */
static void pong_repaint(void) { D[0].valid = D[1].valid = 0; }

/* back from the home screen (HOME paused the match): carry on where it was, after
 * redrawing the court, and don't count a button still held from the home screen */
static void pong_resume(void) {
  pong_repaint();
  S.prev_a = S.prev_b = 0xFF;
}

static void pong_icon(int16_t x, int16_t y, int16_t s) {
  gfx_rect(x, y, s, s, 0x0000);
  for (int i = 0; i < 6; i++) gfx_rect(x + s / 2 - 2, y + s * 38 / 100 + i * s / 10, 4, s / 20 + 1, C_LINE);
  gfx_rect(x + s / 10, y + s * 45 / 100, s / 16 + 1, s / 4, C_P1);
  gfx_rect(x + s - s / 10 - s / 16 - 1, y + s * 60 / 100, s / 16 + 1, s / 4, C_P2);
  gfx_rect(x + s * 62 / 100, y + s * 55 / 100, s / 14 + 1, s / 14 + 1, 0xFFFF);
  gfx_text_center(x + s / 2, y + s / 10, "PONG", s >= 100 ? 4 : 2, 0xFFFF);
}

const App app_pong = {
  "Pong", "1-2 players: the computer plays until player 2 presses FIRE",
  pong_init, pong_tick, pong_render, pong_resume, pong_repaint, pong_icon,
};

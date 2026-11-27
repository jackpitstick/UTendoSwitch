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

static void pong_init(uint32_t seed) {
  S.rng = seed | 1u;
  S.p[0].human = 1;
  S.p[1].human = 0;
  S.prev_a = S.prev_b = 0xFF;
  S.ticks = 0;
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

static void pong_render(void) {
  char buf[8];
  gfx_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);
  gfx_rect(0, TOP - 4, SCREEN_W, 4, 0x8410);
  gfx_rect(0, BOT, SCREEN_W, 4, 0x8410);
  for (int y = TOP + 4; y < BOT; y += 16) gfx_rect(SCREEN_W / 2 - 2, y, 4, 8, C_LINE);

  gfx_put_int(buf, S.p[0].score); gfx_text_center(SCREEN_W / 2 - 60, 4, buf, 4, C_P1);
  gfx_put_int(buf, S.p[1].score); gfx_text_center(SCREEN_W / 2 + 60, 4, buf, 4, C_P2);
  gfx_text(LX, 12, "P1", 2, C_P1);
  const char *right = S.p[1].human ? "P2" : "CPU";
  gfx_text(SCREEN_W - LX - gfx_text_w(right, 2), 12, right, 2, C_P2);
  if (!S.p[1].human) gfx_text_center(SCREEN_W / 2 + 120, BOT - 14, "P2: press FIRE to join", 1, 0x6B4D);

  gfx_rect(LX, S.p[0].y / Q, PW, PH, C_P1);
  gfx_rect(RX, S.p[1].y / Q, PW, PH, C_P2);
  if (S.state == PS_PLAY || (S.state == PS_SERVE && (S.timer & 4)))
    gfx_rect(S.bx / Q, S.by / Q, BS, BS, 0xFFFF);

  if (S.state == PS_OVER) {
    const char *who = S.winner == 0 ? "Player 1 wins" : S.p[1].human ? "Player 2 wins" : "The CPU wins";
    gfx_rect(SCREEN_W / 2 - 150, 100, 300, 78, 0x0000);
    gfx_text_center(SCREEN_W / 2, 110, who, 3, S.winner ? C_P2 : C_P1);
    if (S.timer > 30) gfx_text_center(SCREEN_W / 2, 150, "FIRE to play again", 2, 0xFFFF);
  }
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
  pong_init, pong_tick, pong_render, 0, 0, pong_icon,
};

/* pong_draw_test.c - checks Pong's drawing on a PC, against a model of the RA8875's two layers.
 *   sh tests/run_pong_draw_test.sh
 *
 * 1. Every frame, the layer just shown must match, pixel for pixel, the old way of drawing
 *    Pong (clear everything, draw everything), including after the console has drawn over
 *    the screen, player 2 joining and game over.
 * 2. With only one layer (drawing straight onto the screen), counts "flash" pixels: ones
 *    that end the frame the colour they started it but were painted something else on the
 *    way. Those are what you see flicker. The old drawing has thousands per frame; the new
 *    one must have none.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../games/pong/pong.c"   /* to call the renderer directly and read S */

static uint16_t layers[2][SCREEN_H][SCREEN_W], ref[SCREEN_H][SCREEN_W], before[SCREEN_H][SCREEN_W];
static uint8_t touched[SCREEN_H][SCREEN_W];
static uint16_t (*target)[SCREEN_W];
static int track;

void hal_fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
  if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > SCREEN_W || y + h > SCREEN_H) {
    printf("FAIL: rectangle off screen %d,%d %dx%d\n", x, y, w, h); exit(1);
  }
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++) {
      if (track && c != before[j][i]) touched[j][i] = 1;
      target[j][i] = c;
    }
}
void hal_sound(uint8_t s) { (void)s; }
void hal_set_volume(uint8_t v) { (void)v; }

/* the old pong_render(): clear the screen, draw everything */
static void old_render(void) {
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

static long flash_pixels(void (*render)(void)) {     /* one frame drawn straight onto layers[0] */
  memcpy(before, layers[0], sizeof before);
  memset(touched, 0, sizeof touched);
  target = layers[0]; track = 1;
  render(); gfx_flush();
  track = 0;
  long n = 0;
  for (int j = 0; j < SCREEN_H; j++)
    for (int i = 0; i < SCREEN_W; i++)
      if (touched[j][i] && layers[0][j][i] == before[j][i]) n++;
  return n;
}

/* a wandering player 1 who sometimes misses, and player 2 who joins later */
static void inputs(long t, Pad *a, Pad *b) {
  a->x = 0; a->buttons = 0; b->x = b->y = 0; b->buttons = 0;
  a->y = (int8_t)((t / 25) % 3 == 0 ? 127 : (t / 25) % 3 == 1 ? -127 : 0);
  if (rand() % 20 == 0) a->buttons = BTN_FIRE;
  if (t == 9000) b->buttons = BTN_FIRE;              /* player 2 takes the right paddle */
  if (t > 9000) b->y = (int8_t)((t / 31) % 2 ? 100 : -100);
}

int main(void) {
  long frames = 0, matches = 0, worst_old = 0, worst_new = 0, total_old = 0, total_new = 0;
  int shown = 0, overs = 0, last_state = -1, joined = 0;
  srand(7);

  /* 1. two layers, compared with the old drawing every frame */
  app_pong.init(12345);
  for (long t = 0; t < 30000; t++) {
    Pad a, b;
    inputs(t, &a, &b);
    app_pong.tick(&a, &b);
    if (S.state == PS_OVER && last_state != PS_OVER) overs++;
    last_state = S.state;
    if (S.p[1].human) joined = 1;

    if (t % 997 == 500) {                            /* the console's volume panel */
      for (int L = 0; L < 2; L++)
        for (int j = 60; j < 200; j++)
          for (int i = 100; i < 380; i++) layers[L][j][i] = 0x1234;
      app_pong.repaint();
    }
    if (t % 1733 == 900) {                           /* the console covered the whole screen */
      for (int L = 0; L < 2; L++) memset(layers[L], 0x55, sizeof layers[L]);
      app_pong.repaint();
    }

    target = layers[shown ^ 1];
    app_pong.render(); gfx_flush();
    shown ^= 1;                                      /* hal_frame_end(): flip */

    target = ref;
    old_render(); gfx_flush();
    if (memcmp(layers[shown], ref, sizeof ref) != 0) {
      long bad = 0;
      for (int j = 0; j < SCREEN_H; j++)
        for (int i = 0; i < SCREEN_W; i++) if (layers[shown][j][i] != ref[j][i]) bad++;
      printf("FAIL: frame %ld (state %d) differs from a full redraw in %ld pixels\n", t, S.state, bad);
      return 1;
    }
    frames++;
  }
  matches = overs;
  printf("ok:   %ld frames, every one identical to a full redraw (%ld games over, player 2 joined: %s)\n",
         frames, matches, joined ? "yes" : "no");
  if (overs < 3 || !joined) { printf("FAIL: test didn't reach game over / player 2\n"); return 1; }

  /* 2. one layer: what you'd see if the frame being drawn were on screen */
  for (int pass = 0; pass < 2; pass++) {
    srand(7);
    app_pong.init(12345);
    memset(layers[0], 0, sizeof layers[0]);
    target = layers[0]; app_pong.render(); gfx_flush();   /* get the court onto the screen */
    D[layer] = D[layer ^ 1];
    long worst = 0, total = 0;
    for (long t = 0; t < 12000; t++) {
      Pad a, b;
      inputs(t, &a, &b);
      app_pong.tick(&a, &b);
      long n = flash_pixels(pass ? app_pong.render : old_render);
      if (pass) D[layer] = D[layer ^ 1];             /* one layer: both "layers" are this one */
      total += n; if (n > worst) worst = n;
    }
    if (pass) { worst_new = worst; total_new = total; } else { worst_old = worst; total_old = total; }
  }
  printf("      flashing pixels per frame with one layer: old drawing avg %ld max %ld, new avg %ld max %ld\n",
         total_old / 12000, worst_old, total_new / 12000, worst_new);
  if (worst_new != 0) { printf("FAIL: the new drawing still paints pixels it doesn't keep\n"); return 1; }
  printf("ok:   nothing is ever painted a colour it doesn't keep\n\nall passed\n");
  return 0;
}

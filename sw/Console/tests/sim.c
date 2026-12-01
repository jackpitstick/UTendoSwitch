/* sim.c - headless soak test for the whole console (runs on a PC).
 *
 *   sh tests/run_sim.sh      (compiles everything with sanitizers and runs this)
 *
 * 1. walks through the console: boot, home screen, launching, HOME/resume, volume
 * 2. plays Demon Tower for thousands of ticks in single player and deathmatch
 * 3. races Turbo Rally, plays Pong (CPU and two players) and runs the controller test
 * Every rectangle is checked to stay on screen, and draw calls per frame are reported
 * (the number that matters for the RA8875 on the real board).
 */
#include <stdio.h>
#include <stdlib.h>
#include "../games/demontower/game_internal.h"
#include "../shell/console.h"

static long sfx_count[SFX_COUNT];
static long rects, max_rects, frames, total_rects, sounds;
static long rects_by_state[8], frames_by_state[8], max_by_state[8];

void hal_fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
  (void)c;
  if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > SCREEN_W || y + h > SCREEN_H) {
    fprintf(stderr, "BAD RECT %d,%d %dx%d in state %d\n", x, y, w, h, G.state);
    abort();
  }
  rects++;
}
void hal_sound(uint8_t sfx) {
  if (sfx >= SFX_COUNT) { fprintf(stderr, "bad sfx %d\n", sfx); abort(); }
  sounds++;
  sfx_count[sfx]++;
}
static int volume_now = -1;
void hal_set_volume(uint8_t level) {
  if (level > 10) { fprintf(stderr, "bad volume %d\n", level); abort(); }
  volume_now = level;
}

static Pad bot(uint32_t t, int which) {
  Pad p = {0, 0, 0};
  uint32_t phase = (t / 45 + (uint32_t)which * 7) % 8;
  p.y = phase < 5 ? 127 : (phase == 5 ? -90 : 0);
  p.x = (int8_t)((phase == 6 || phase == 2) ? 110 : (phase == 7 ? -110 : (int)(rand() % 41) - 20));
  if (rand() % 3 == 0) p.buttons |= BTN_FIRE;
  if (rand() % 6 == 0) p.buttons |= BTN_USE;
  if (rand() % 9 == 0) p.buttons |= (rand() & 1) ? BTN_STRAFE_L : BTN_STRAFE_R;
  if (rand() % 4 == 0) p.buttons |= BTN_RUN;
  return p;
}

static void frame(const Pad *a, const Pad *b) {
  app_demontower.tick(a, b);
  rects = 0;
  app_demontower.render();
  gfx_flush();
  int s = (G.state == ST_PLAY && G.mode == MODE_DM) ? 7 : G.state;
  frames++; total_rects += rects;
  if (rects > max_rects) max_rects = rects;
  rects_by_state[s] += rects; frames_by_state[s]++;
  if (rects > max_by_state[s]) max_by_state[s] = rects;
}

static void press_fire(void) {
  Pad none = {0, 0, 0}, fire = {0, 0, BTN_FIRE};
  frame(&none, &none);
  frame(&fire, &none);
}


/* ---------------------------------------------------------------- console */
static long con_frames, con_rects, con_max;
static void cframe(uint8_t b1, int8_t x1, int8_t y1, uint8_t b2) {
  Pad a = { x1, y1, b1 }, b = { 0, 0, b2 };
  console_tick(&a, &b);
  rects = 0;
  console_render();
  con_frames++; con_rects += rects;
  if (rects > con_max) con_max = rects;
}
static void cpress(uint8_t btn) { cframe(0, 0, 0, 0); cframe(btn, 0, 0, 0); cframe(0, 0, 0, 0); }

static void console_walkthrough(void) {
  console_init(1234);
  if (volume_now != 6) { printf("FAIL: console did not set the volume\n"); exit(1); }
  for (int i = 0; i < 100; i++) cframe(0, 0, 0, 0);                 /* boot -> home */
  long home_rects = rects;
  cpress(BTN_VOL_UP); cpress(BTN_VOL_UP); cpress(BTN_VOL_DN);
  if (volume_now != 7 || console_volume() != 7) { printf("FAIL: volume %d\n", volume_now); exit(1); }
  for (int i = 0; i < 12; i++) cpress(BTN_VOL_UP);
  if (console_volume() != 10) { printf("FAIL: volume not capped\n"); exit(1); }
  for (int i = 0; i < 12; i++) cpress(BTN_VOL_DN);
  if (console_volume() != 0) { printf("FAIL: volume not floored\n"); exit(1); }
  cpress(BTN_VOL_UP); cpress(BTN_VOL_UP); cpress(BTN_VOL_UP);
  /* walk right past the end and back with the stick and with L/R */
  for (int i = 0; i < 5; i++) { cframe(0, 127, 0, 0); cframe(0, 0, 0, 0); }
  for (int i = 0; i < 5; i++) cpress(BTN_STRAFE_L);
  /* launch Demon Tower (tile 0), start single player, play a bit */
  cpress(BTN_FIRE);
  cpress(BTN_FIRE); for (int i = 0; i < 15; i++) cframe(0, 0, 0, 0); cpress(BTN_FIRE);
  for (int i = 0; i < 300; i++) cframe((i % 3) ? BTN_FIRE : 0, (int8_t)((i / 40) % 2 ? 60 : -60), 100, 0);
  if (G.state != ST_PLAY && G.state != ST_DEAD) { printf("FAIL: Demon Tower not playing (state %d)\n", G.state); exit(1); }
  cpress(BTN_HOME);                                                  /* suspend */
  uint32_t t_before = G.ticks;
  for (int i = 0; i < 60; i++) cframe(0, 0, 0, 0);
  if (G.ticks != t_before) { printf("FAIL: suspended game kept running\n"); exit(1); }
  cpress(BTN_HOME);                                                  /* HOME again resumes */
  for (int i = 0; i < 30; i++) cframe(0, 0, 0, 0);
  if (G.ticks == t_before) { printf("FAIL: game did not resume\n"); exit(1); }
  if (G.hud_dirty == 2) { printf("FAIL: HUD not redrawn after resume\n"); exit(1); }
  cpress(BTN_HOME);
  cpress(BTN_STRAFE_R); cpress(BTN_FIRE);                            /* Turbo Rally */
  cpress(BTN_FIRE);                                                  /* start a race */
  for (int i = 0; i < 400; i++) cframe(BTN_FIRE, (int8_t)((i / 25) % 2 ? 90 : -90), 0, 0);
  cpress(BTN_VOL_UP);                                                /* overlay, then repaint */
  for (int i = 0; i < 90; i++) cframe(BTN_FIRE, 0, 0, 0);
  cpress(BTN_HOME);
  cpress(BTN_STRAFE_R); cpress(BTN_FIRE);                            /* Pong */
  for (int i = 0; i < 600; i++) cframe(0, 0, (int8_t)((i / 30) % 2 ? 127 : -127), i == 100 ? BTN_FIRE : 0);
  cpress(BTN_HOME);
  cpress(BTN_STRAFE_R); cpress(BTN_FIRE);                            /* Controller test */
  for (int i = 0; i < 120; i++) cframe((uint8_t)(i & 0x1F), (int8_t)(i * 3), (int8_t)(-i * 2), (uint8_t)((i >> 2) & 0x1F));
  cpress(BTN_HOME);
  for (int i = 0; i < 3; i++) cpress(BTN_STRAFE_L);
  cpress(BTN_FIRE);                                                  /* Demon Tower again: fresh start */
  for (int i = 0; i < 60; i++) cframe(0, 0, 0, 0);
  printf("console walkthrough OK: %ld frames, avg %ld draw calls, max %ld (home screen %ld)\n",
         con_frames, con_rects / con_frames, con_max, home_rects);
}

/* ------------------------------------------------------------ Pong, ctest */
static void pong_and_ctest(void) {
  long fr = 0, tot = 0, mx = 0, ctmax = 0;
  long score0 = sfx_count[SFX_SCORE], blip0 = sfx_count[SFX_BLIP];
  app_pong.init(99);
  for (long t = 0; t < 40000; t++) {
    Pad a = { 0, (int8_t)((rand() % 255) - 127), (uint8_t)(rand() % 2) }, b = { 0, 0, 0 };
    if (t == 20000) b.buttons = BTN_FIRE;                            /* player 2 joins half way */
    if (t > 20000) b.y = (int8_t)((rand() % 255) - 127);
    app_pong.tick(&a, &b);
    rects = 0; app_pong.render(); gfx_flush();
    fr++; tot += rects; if (rects > mx) mx = rects;
  }
  app_ctest.init(7);
  for (long t = 0; t < 2000; t++) {                                  /* controller test with junk */
    Pad a = { (int8_t)(rand() % 256 - 128), (int8_t)(rand() % 256 - 128), (uint8_t)rand() };
    Pad b = { (int8_t)(rand() % 256 - 128), (int8_t)(rand() % 256 - 128), (uint8_t)rand() };
    app_ctest.tick(&a, &b);
    rects = 0; app_ctest.render(); gfx_flush();
    if (rects > ctmax) ctmax = rects;
  }
  long points = sfx_count[SFX_SCORE] - score0, hits = sfx_count[SFX_BLIP] - blip0;
  printf("pong: %ld frames, %ld points (about %ld matches), %ld paddle hits, avg %ld draw calls, max %ld\n",
         fr, points, points / 10, hits, tot / fr, mx);
  printf("controller test: max %ld draw calls\n", ctmax);
  if (points < 20 || hits < 20) { printf("FAIL: pong is not being played\n"); exit(1); }
}

/* ------------------------------------------------------------ Turbo Rally */
/* Random driving for player 1 (and player 2 half the time). The computer car still has to
 * finish its races, FIRE presses carry the game through results, menu and new races, and
 * every 100 seconds player 1 pauses and quits to the menu. */
static void racer_soak(void) {
  long fr = 0, tot = 0, mx = 0;
  long fin0 = sfx_count[SFX_SCORE], lap0 = sfx_count[SFX_PICKUP];
  app_racer.init(5);
  for (long t = 0; t < 60000; t++) {
    int phase = (int)((t / 90) % 6);
    Pad a = { (int8_t)(phase < 3 ? 100 : (rand() % 255) - 127), (int8_t)((rand() % 255) - 127), 0 };
    Pad b = { (int8_t)((rand() % 255) - 127), (int8_t)((rand() % 255) - 127), 0 };
    if (rand() % 3) a.buttons |= BTN_FIRE;
    if (rand() % 7 == 0) a.buttons |= (uint8_t)(BTN_USE | ((rand() & 1) ? BTN_STRAFE_L : BTN_STRAFE_R));
    if (t % 20000 > 10000 && rand() % 2) b.buttons |= BTN_FIRE;     /* player 2 joins and drives */
    int k = (int)(t % 3000);                                        /* pause, then quit to the menu */
    if (k >= 2988) a.buttons = (uint8_t)(k == 2990 ? BTN_RUN : k == 2995 ? BTN_USE : 0);
    if (rand() % 900 == 0) app_racer.resume();                      /* back from HOME */
    if (rand() % 900 == 0) app_racer.repaint();                     /* volume overlay gone */
    app_racer.tick(&a, &b);
    rects = 0; app_racer.render(); gfx_flush();
    fr++; tot += rects; if (rects > mx) mx = rects;
  }
  long fins = sfx_count[SFX_SCORE] - fin0, laps = sfx_count[SFX_PICKUP] - lap0;
  printf("turbo rally: %ld frames, %ld cars finished, %ld laps, avg %ld draw calls, max %ld\n",
         fr, fins, laps, tot / fr, mx);
  if (fins < 6 || laps < 24) { printf("FAIL: turbo rally races are not finishing\n"); exit(1); }
}

int main(void) {
  srand(1);
  console_walkthrough();
  racer_soak();
  pong_and_ctest();
  app_demontower.init(42);
  Pad none = {0, 0, 0};
  int seen[8] = {0}, levels_seen[8] = {0};
  long deaths = 0, dm_games = 0, level_clears = 0;

  /* ---- single player: wander and shoot; cheat a little so we visit every level ---- */
  for (int round = 0; round < 6; round++) {
    G.state = ST_MENU; G.mode = MODE_1P; G.menu_sel = 0;   /* back to the menu */
    press_fire();                                   /* menu -> intro */
    for (long t = 0; t < 6000; t++) {
      Pad p = bot((uint32_t)t, 0);
      frame(&p, &none);
      seen[G.state] = 1;
      if (G.state == ST_PLAY) levels_seen[G.level] = 1;
      if (G.state == ST_DEAD || G.state == ST_LEVELDONE || G.state == ST_INTRO) {
        if (G.state == ST_DEAD) deaths++;
        if (G.state == ST_LEVELDONE) level_clears++;
        for (int k = 0; k < 40; k++) frame(&none, &none);
        press_fire();
      }
      if (G.state == ST_VICTORY) break;
      /* every 1500 ticks jump to the exit so later levels get exercised too */
      if (G.state == ST_PLAY && t % 1500 == 1499) { G.exit_on = 1; G.timer = 0; }
    }
    if (G.state == ST_VICTORY) { seen[ST_VICTORY] = 1; for (int k = 0; k < 40; k++) frame(&none, &none); press_fire(); }
  }

  /* ---- deathmatch: two bots ---- */
  for (int round = 0; round < 4; round++) {
    G.state = ST_MENU; G.mode = MODE_1P; G.menu_sel = 1;
    press_fire();
    for (long t = 0; t < 8000; t++) {
      Pad a = bot((uint32_t)t, 0), b = bot((uint32_t)t + 999, 1);
      frame(&a, &b);
      seen[G.state] = 1;
      if (G.state == ST_INTRO) press_fire();
      if (G.state == ST_DMOVER) { dm_games++; break; }
    }
  }

  /* ---- deathmatch finish: stand player 2 in front of player 1 and keep shooting ---- */
  G.state = ST_MENU; G.mode = MODE_1P; G.menu_sel = 1;
  press_fire(); press_fire();                       /* menu -> intro -> play */
  for (long t = 0; t < 4000 && G.state != ST_DMOVER; t++) {
    Player *a = &G.pl[0], *b = &G.pl[1];
    a->x = (10L << 16) + 0x8000; a->y = (3L << 16) + 0x8000; a->ang = 0;   /* open floor, facing east */
    if (b->alive) { b->x = a->x + 0x18000; b->y = a->y; }
    a->ammo = 20;
    Pad fire = {0, 0, BTN_FIRE}, respawn = {0, 0, (uint8_t)((t & 1) ? BTN_FIRE : 0)};
    frame(&fire, &respawn);
  }
  if (G.state == ST_DMOVER) dm_games++;
  printf("forced deathmatch: winner P%d, frags %d-%d\n", G.winner + 1, G.pl[0].frags, G.pl[1].frags);
  seen[G.state] = 1;
  for (int k = 0; k < 40; k++) frame(&none, &none);
  press_fire();
  printf("after deathmatch screen: %s\n", G.state == ST_MENU ? "back at menu" : "NOT at menu");

  static const char *names[8] = { "menu", "intro", "play", "dead", "leveldone", "victory", "dm over", "dm play" };
  printf("frames %ld, sounds %ld, deaths %ld, level clears %ld, deathmatch games finished %ld\n",
         frames, sounds, deaths, level_clears, dm_games);
  printf("levels played:");
  for (int i = 0; i < NUM_LEVELS; i++) printf(" %d%s", i + 1, levels_seen[i] ? "" : "(no!)");
  printf("\nstates reached:");
  for (int i = 0; i < 7; i++) if (seen[i]) printf(" %s", names[i]);
  printf("\ndraw calls per frame: overall avg %ld, max %ld\n", total_rects / (frames ? frames : 1), max_rects);
  for (int i = 0; i < 8; i++)
    if (frames_by_state[i]) printf("  %-10s avg %4ld  max %4ld\n", names[i], rects_by_state[i] / frames_by_state[i], max_by_state[i]);
  return 0;
}

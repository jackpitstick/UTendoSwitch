/* racer.c - Turbo Rally: top-down racing for one or two players on one screen.
 *
 * Player 1 (orange) races the computer; player 2 (blue) takes the second car by pressing
 * FIRE on the menu. Three tracks, five laps, the whole track visible at once.
 *
 * Driving: point the stick where you want to go and the car turns to face that way; FIRE
 * is gas, USE brakes and then reverses. RUN (stick click) pauses, with a way out to the menu.
 * Grass and sand are slow and slippery; walls, trees and tyre stacks bounce you off; the
 * two cars can bump each other.
 *
 * Drawing for the RA8875: the track is drawn once per display layer. After that a frame
 * only repaints the tiles under where a car or a message was on that layer, then draws
 * the cars that moved, so a typical race frame is a couple of hundred rectangles.
 */
#include "racer.h"
#include "../../core/app.h"
#include "../../core/gfx.h"
#include "../../core/sfx.h"
#include "../../core/fixmath.h"

#define Q        256          /* positions and speeds are in 1/256 pixel */
#define LAPS     5
#define CAR_R    6            /* wall collision radius, px */
#define CAR_BOX  18           /* sprite footprint, px */
#define WP_SIDE  56           /* how far beside a waypoint still counts as passing it, px */
#define WP_NEAR  30           /* this close to a waypoint counts as reaching it, px */
#define MAX_TURN 72           /* fastest turn, angle units per tick (at speed) */
#define STICK_DEAD 40         /* stick nearer the centre than this doesn't steer */
#define MAX_TRACKS 8          /* room for best laps; tracks past this just aren't remembered */

enum { G_GRASS = 0, G_ROAD, G_FINISH, G_SAND, G_TREE, G_TYRES, G_WALL };
enum { RS_MENU = 0, RS_COUNT, RS_RACE, RS_DONE };

#define PAUSE_X 140
#define PAUSE_Y 96
#define PAUSE_W 200
#define PAUSE_H 92

#define C_GRASS  RGB565(56, 120, 48)
#define C_GRASS2 RGB565(76, 142, 58)
#define C_ROAD   0x4229
#define C_CURB_R 0xD104
#define C_CURB_W 0xDEFB
#define C_SAND   0xC54D
#define C_SAND2  0xAC6A
#define C_TREE   RGB565(18, 64, 26)
#define C_TREE2  RGB565(42, 100, 40)
#define C_TYRE   0x10A2
#define C_TYRE2  0x4208
#define C_WALL   0x9CD3
#define C_WALL2  0x6B4D
#define C_HUD    0x18E3
#define C_P1     0xBAA0
#define C_P1D    0x8200
#define C_P2     0x339C
#define C_P2D    0x19D0
#define C_TEXT   0xFFFF
#define C_DIM    0x9CF3

/* the car, facing east (right); rotated when drawn. o/O body, c glass, W stripe,
 * k tyres, y headlights, r tail lights */
static const char CAR[16][17] = {
  "................",
  "................",
  "................",
  "...kkk.....kkk..",
  "..OOOOOOOOOOOO..",
  ".rOoocooooccooy.",
  ".OoocoooocccoooO",
  ".OWWcWWWWcccWWWW",
  ".OWWcWWWWcccWWWW",
  ".OoocoooocccoooO",
  ".rOoocooooccooy.",
  "..OOOOOOOOOOOO..",
  "...kkk.....kkk..",
  "................",
  "................",
  "................",
};

typedef struct {
  int32_t x, y, vx, vy;        /* Q8 px, Q8 px per tick */
  int32_t ang;                 /* 0..4095, 0 = east, clockwise */
  uint8_t human, lap, next_wp, finished, bump_cd, stuck, reverse;
  uint32_t lap_start, best, done_at;
  int16_t dx[2], dy[2];        /* where it is drawn on each display layer */
  uint8_t ddir[2], dvalid[2];
} Car;

typedef struct { int16_t x, y, w, h; } Box;

static struct {
  uint8_t state, track, full_dirty, menu_dirty, layer, final_shown, prev[2], paused;
  uint8_t pause_on[2];         /* pause panel drawn on this layer */
  int8_t winner, lastx;
  uint16_t timer, msg_timer;
  uint32_t race_ticks, rng;
  const char *msg;
  Car car[2];
  Box dmg[2][4];
  uint8_t ndmg[2];
  uint8_t panel_on[2];         /* which version of the results panel each layer shows */
  char hud[2][3][16];          /* HUD text currently on each layer */
  uint32_t best_track[MAX_TRACKS];
} R;

static void add_damage(int L, int32_t x, int32_t y, int32_t w, int32_t h);
static int32_t iabs32(int32_t v) { return v < 0 ? -v : v; }
static int32_t clamp32(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

/* ================================================================ track */

static const Track *trk(void) { return &TRACKS[R.track]; }

static uint8_t tile_of(const Track *t, int tx, int ty) {
  if (tx < 0 || ty < 0 || tx >= TRACK_W || ty >= TRACK_H) return G_WALL;
  switch (t->rows[ty][tx]) {
    case '=': return G_ROAD;
    case 'F': return G_FINISH;
    case '~': return G_SAND;
    case 'T': return G_TREE;
    case 'o': return G_TYRES;
    case '#': return G_WALL;
    default:  return G_GRASS;
  }
}

static uint8_t tile_at(int tx, int ty) { return tile_of(trk(), tx, ty); }

static uint8_t surface_px(int32_t px, int32_t py) {          /* px, py in whole pixels */
  if (px < 0 || py < TRACK_Y) return G_WALL;
  return tile_at((int)(px >> 4), (int)((py - TRACK_Y) >> 4));
}

static int drivable(uint8_t t) { return t <= G_SAND; }
static int is_road(uint8_t t) { return t == G_ROAD || t == G_FINISH; }

static void draw_tile(int tx, int ty) {
  int32_t x = tx * TILE, y = TRACK_Y + ty * TILE;
  uint8_t t = tile_at(tx, ty);
  uint32_t h = (uint32_t)(tx * 73 + ty * 151 + tx * ty * 7);
  switch (t) {
    case G_ROAD:
      gfx_rect(x, y, TILE, TILE, C_ROAD);
      /* red and white curbs wherever the road meets something else */
      if (!is_road(tile_at(tx, ty - 1))) { gfx_rect(x, y, 8, 3, C_CURB_R); gfx_rect(x + 8, y, 8, 3, C_CURB_W); }
      if (!is_road(tile_at(tx, ty + 1))) { gfx_rect(x, y + 13, 8, 3, C_CURB_R); gfx_rect(x + 8, y + 13, 8, 3, C_CURB_W); }
      if (!is_road(tile_at(tx - 1, ty))) { gfx_rect(x, y, 3, 8, C_CURB_R); gfx_rect(x, y + 8, 3, 8, C_CURB_W); }
      if (!is_road(tile_at(tx + 1, ty))) { gfx_rect(x + 13, y, 3, 8, C_CURB_R); gfx_rect(x + 13, y + 8, 3, 8, C_CURB_W); }
      break;
    case G_FINISH:                                         /* chequered */
      gfx_rect(x, y, TILE, TILE, C_TEXT);
      for (int r = 0; r < 4; r++)
        for (int c = (r & 1); c < 4; c += 2) gfx_rect(x + c * 4, y + r * 4, 4, 4, 0x0000);
      break;
    case G_SAND:
      gfx_rect(x, y, TILE, TILE, C_SAND);
      gfx_rect(x + (int32_t)(h % 10) + 2, y + (int32_t)(h / 3 % 10) + 2, 2, 2, C_SAND2);
      gfx_rect(x + (int32_t)(h / 5 % 10) + 3, y + (int32_t)(h / 11 % 10) + 3, 2, 2, C_SAND2);
      break;
    case G_WALL:
      gfx_rect(x, y, TILE, TILE, C_WALL);
      gfx_rect(x, y + 14, TILE, 2, C_WALL2);
      gfx_rect(x + 14, y, 2, 14, C_WALL2);
      break;
    default:                                               /* grass, trees, tyres */
      gfx_rect(x, y, TILE, TILE, C_GRASS);
      if (h % 5 == 0) gfx_rect(x + (int32_t)(h % 11), y + (int32_t)(h / 7 % 12), 3, 2, C_GRASS2);
      if (t == G_TREE) {
        gfx_circle(x + 8, y + 9, 7, C_TREE);
        gfx_circle(x + 6, y + 6, 3, C_TREE2);
      } else if (t == G_TYRES) {
        gfx_circle(x + 5, y + 8, 4, C_TYRE);
        gfx_circle(x + 11, y + 8, 4, C_TYRE);
        gfx_rect(x + 4, y + 7, 2, 2, C_TYRE2);
        gfx_rect(x + 10, y + 7, 2, 2, C_TYRE2);
      }
      break;
  }
}

/* repaint the track under a screen rectangle; returns the whole-tile area it covered */
static Box restore_box(const Box *b) {
  Box done = { 0, 0, 0, 0 };
  int32_t y0 = b->y < TRACK_Y ? TRACK_Y : b->y;
  int32_t y1 = b->y + b->h - 1, x1 = b->x + b->w - 1;
  if (y1 < y0 || x1 < 0 || b->x >= SCREEN_W || y0 >= SCREEN_H) return done;
  int tx0 = b->x < 0 ? 0 : b->x / TILE, tx1 = (int)(x1 / TILE);
  int ty0 = (int)((y0 - TRACK_Y) / TILE), ty1 = (int)((y1 - TRACK_Y) / TILE);
  if (tx1 >= TRACK_W) tx1 = TRACK_W - 1;
  if (ty1 >= TRACK_H) ty1 = TRACK_H - 1;
  for (int ty = ty0; ty <= ty1; ty++)
    for (int tx = tx0; tx <= tx1; tx++) draw_tile(tx, ty);
  done.x = (int16_t)(tx0 * TILE); done.y = (int16_t)(TRACK_Y + ty0 * TILE);
  done.w = (int16_t)((tx1 - tx0 + 1) * TILE); done.h = (int16_t)((ty1 - ty0 + 1) * TILE);
  return done;
}

static int overlap(const Box *a, const Box *b) {
  return a->x < b->x + b->w && b->x < a->x + a->w && a->y < b->y + b->h && b->y < a->y + a->h;
}

static void minimap(int32_t x, int32_t y, int32_t s, const Track *t) {
  static const uint16_t col[7] = { C_GRASS, C_ROAD, C_TEXT, C_SAND, C_TREE, C_TYRE, C_WALL };
  for (int ty = 0; ty < TRACK_H; ty++)
    for (int tx = 0; tx < TRACK_W; tx++) gfx_rect(x + tx * s, y + ty * s, s, s, col[tile_of(t, tx, ty)]);
}

/* ================================================================= cars */

static uint8_t car_dir(const Car *c) { return (uint8_t)(((c->ang + 64) >> 7) & 31); }   /* 32 headings */

static Box car_box(int16_t x, int16_t y) {
  Box b = { (int16_t)(x - 9), (int16_t)(y - 9), CAR_BOX, CAR_BOX };
  return b;
}

static uint16_t car_color(char ch, int idx) {
  switch (ch) {
    case 'o': return idx ? C_P2 : C_P1;
    case 'O': return idx ? C_P2D : C_P1D;
    case 'c': return 0x9E5C;
    case 'W': return 0xFFFF;
    case 'k': return 0x18E3;
    case 'y': return 0xFF08;
    case 'r': return 0xE104;
    default:  return 0xF81F;
  }
}

/* Rotate the sprite on the fly (nearest pixel) and draw it as horizontal runs;
 * identical neighbouring rows become one taller rectangle. */
static void draw_car(int idx, int16_t cx, int16_t cy, uint8_t dir) {
  char rows[CAR_BOX][CAR_BOX];
  int32_t a = (int32_t)dir * 128, cs = fx_cos(a), sn = fx_sin(a);
  for (int j = 0; j < CAR_BOX; j++)
    for (int i = 0; i < CAR_BOX; i++) {
      int32_t dx2 = 2 * i - (CAR_BOX - 1), dy2 = 2 * j - (CAR_BOX - 1);   /* twice the offset from centre */
      int32_t sx = (cs * dx2 + sn * dy2 + 8 * 32768) >> 15;
      int32_t sy = (-sn * dx2 + cs * dy2 + 8 * 32768) >> 15;
      rows[j][i] = (sx >= 0 && sx < 16 && sy >= 0 && sy < 16) ? CAR[sy][sx] : '.';
    }
  int32_t x0 = cx - 9, y0 = cy - 9;
  int j = 0;
  while (j < CAR_BOX) {
    int j2 = j + 1;
    while (j2 < CAR_BOX) {
      int same = 1;
      for (int i = 0; i < CAR_BOX && same; i++) same = rows[j2][i] == rows[j][i];
      if (!same) break;
      j2++;
    }
    int32_t ya = y0 + j, yb = y0 + j2;
    if (ya < TRACK_Y) ya = TRACK_Y;                        /* never over the HUD */
    if (yb > ya) {
      int i = 0;
      while (i < CAR_BOX) {
        char ch = rows[j][i];
        if (ch == '.') { i++; continue; }
        int i2 = i + 1;
        while (i2 < CAR_BOX && rows[j][i2] == ch) i2++;
        gfx_rect(x0 + i, ya, i2 - i, yb - ya, car_color(ch, idx));
        i = i2;
      }
    }
    j = j2;
  }
}

static int hits_wall(int32_t x, int32_t y) {               /* Q8 position */
  int32_t px = x >> 8, py = y >> 8;
  return !drivable(surface_px(px - CAR_R, py)) || !drivable(surface_px(px + CAR_R, py)) ||
         !drivable(surface_px(px, py - CAR_R)) || !drivable(surface_px(px, py + CAR_R));
}

/* one tick of driving: steer and throttle are -127..127 */
static void physics(Car *c, int32_t steer, int32_t throttle, int cpu) {
  int32_t cs = fx_cos(c->ang), sn = fx_sin(c->ang);
  int32_t fwd = (c->vx * cs + c->vy * sn) >> 14;
  int32_t sp = iabs32(fwd);

  /* steering bites harder the faster you go, and flips when reversing */
  int32_t turn = steer * MAX_TURN / 127;
  turn = turn * (sp >= 640 ? 256 : sp * 256 / 640) / 256;
  if (fwd < 0) turn = -turn;
  c->ang = (c->ang + turn) & ANG_MASK;
  cs = fx_cos(c->ang); sn = fx_sin(c->ang);

  fwd = (c->vx * cs + c->vy * sn) >> 14;
  int32_t lat = (-c->vx * sn + c->vy * cs) >> 14;

  uint8_t g = surface_px(c->x >> 8, c->y >> 8);
  int32_t vmax, drag, grip;
  if (g == G_SAND)       { vmax = 420;  drag = 232; grip = 232; }
  else if (g == G_GRASS) { vmax = 560;  drag = 240; grip = 216; }
  else                   { vmax = 1350; drag = 254; grip = 150; }
  if (cpu) vmax = vmax * 236 / 256;                         /* the computer is a little slower */

  if (throttle > 0) fwd += 44 * throttle / 127;
  else if (throttle < 0) {
    if (fwd > 64) fwd -= 90 * -throttle / 127;              /* brake */
    else fwd += 24 * throttle / 127;                        /* then reverse */
  }
  fwd = (fwd * drag) >> 8;
  lat = (lat * grip) >> 8;                                  /* sideways slide dies away: drift */
  fwd = clamp32(fwd, -360, vmax);
  c->vx = (cs * fwd - sn * lat) >> 14;
  c->vy = (sn * fwd + cs * lat) >> 14;

  /* move, bouncing off walls one axis at a time */
  int bumped = 0;
  if (hits_wall(c->x + c->vx, c->y)) { c->vx = -c->vx * 2 / 5; bumped = 1; } else c->x += c->vx;
  if (hits_wall(c->x, c->y + c->vy)) { c->vy = -c->vy * 2 / 5; bumped = 1; } else c->y += c->vy;
  if (c->bump_cd) c->bump_cd--;
  if (bumped && sp > 400 && !c->bump_cd) { hal_sound(SFX_BOOP); c->bump_cd = 10; }
}

static void car_vs_car(Car *a, Car *b) {
  int32_t dx = (b->x - a->x) >> 8, dy = (b->y - a->y) >> 8;
  if (dx * dx + dy * dy >= 12 * 12) return;
  int32_t d = fx_dist(dx, dy);
  if (d < 1) { d = 1; dx = 1; dy = 0; }
  int32_t nx = dx * 256 / d, ny = dy * 256 / d;             /* unit normal, Q8 */
  int32_t push = (12 - d) * 128;                            /* half the overlap each, Q8 px */
  int32_t ax = a->x - (nx * push >> 8), ay = a->y - (ny * push >> 8);
  int32_t bx = b->x + (nx * push >> 8), by = b->y + (ny * push >> 8);
  if (!hits_wall(ax, ay)) { a->x = ax; a->y = ay; }
  if (!hits_wall(bx, by)) { b->x = bx; b->y = by; }
  int32_t rv = ((b->vx - a->vx) * nx + (b->vy - a->vy) * ny) >> 8;   /* closing speed */
  if (rv < 0) {
    int32_t j = -rv * 230 / 256;                            /* swap most of it: a bump */
    a->vx -= nx * j >> 8; a->vy -= ny * j >> 8;
    b->vx += nx * j >> 8; b->vy += ny * j >> 8;
    if (!a->bump_cd && rv < -150) { hal_sound(SFX_BLIP); a->bump_cd = b->bump_cd = 10; }
  }
}

/* has the car passed waypoint i (crossed the line through it, near the track)? */
static int passed(const Car *c, int i) {
  const Track *t = trk();
  const Pt *w = &t->wp[i], *nx = &t->wp[(i + 1) % t->nwp], *pv = &t->wp[(i + t->nwp - 1) % t->nwp];
  int32_t tx = nx->x - pv->x, ty = nx->y - pv->y;
  int32_t rx = (c->x >> 8) - w->x, ry = (c->y >> 8) - w->y;
  if (rx * tx + ry * ty <= 0) return 0;
  return iabs32(rx * ty - ry * tx) < WP_SIDE * fx_dist(tx, ty);
}

static int near_wp(const Car *c, int i) {
  const Pt *w = &trk()->wp[i];
  return fx_dist((c->x >> 8) - w->x, (c->y >> 8) - w->y) < WP_NEAR;
}

static void advance(int idx);

static void laps(int idx) {
  Car *c = &R.car[idx];
  if (c->finished) return;
  int nx = (c->next_wp + 1) % trk()->nwp;
  if (near_wp(c, nx)) { advance(idx); if (!c->finished) advance(idx); }   /* cut past one */
  else if (passed(c, c->next_wp) || near_wp(c, c->next_wp)) advance(idx);
}

static void advance(int idx) {
  Car *c = &R.car[idx];
  if (c->next_wp == 0) {                                    /* over the line after a full lap */
    uint32_t lt = R.race_ticks - c->lap_start;
    if (!c->best || lt < c->best) c->best = lt;
    if (R.track < MAX_TRACKS && (!R.best_track[R.track] || lt < R.best_track[R.track])) R.best_track[R.track] = lt;
    c->lap_start = R.race_ticks;
    if (c->lap >= LAPS) {
      c->finished = 1; c->done_at = R.race_ticks;
      if (R.winner < 0) { R.winner = (int8_t)idx; R.timer = 0; }
      hal_sound(SFX_SCORE);
    } else {
      c->lap++;
      hal_sound(SFX_PICKUP);
      if (c->lap == LAPS && !R.final_shown) { R.final_shown = 1; R.msg = "Final lap"; R.msg_timer = 45; hal_sound(SFX_SWITCH); }
    }
  }
  c->next_wp = (uint8_t)((c->next_wp + 1) % trk()->nwp);
}

/* the computer driver: aim at the next waypoint (or the one after, when close) */
static void cpu_input(Car *c, int32_t *steer, int32_t *throttle) {
  const Track *t = trk();
  const Pt *w = &t->wp[c->next_wp];
  int32_t tx = w->x - (c->x >> 8), ty = w->y - (c->y >> 8);
  if (fx_dist(tx, ty) < 44) {
    w = &t->wp[(c->next_wp + 1) % t->nwp];
    tx = w->x - (c->x >> 8); ty = w->y - (c->y >> 8);
  }
  int32_t d = fx_dist(tx, ty);
  if (d < 1) d = 1;
  int32_t cs = fx_cos(c->ang), sn = fx_sin(c->ang);
  int32_t side = (tx * -sn + ty * cs) / d;                  /* sin of the angle to the target, Q14 */
  int32_t ahead = (tx * cs + ty * sn) / d;                  /* cos, Q14 */
  int32_t sp = iabs32((c->vx * cs + c->vy * sn) >> 14);
  *steer = ahead < 0 ? (side < 0 ? -127 : 127) : clamp32(side * 127 * 3 / 16384, -127, 127);
  *throttle = (ahead < 9000 && sp > 700) ? -40 : 127;       /* lift off for sharp turns */

  /* stuck against something? back up for a moment */
  if (c->reverse) { c->reverse--; *throttle = -127; *steer = -*steer; return; }
  if (sp < 100) { if (++c->stuck > 40) { c->stuck = 0; c->reverse = 25; } }
  else c->stuck = 0;
}

/* direction of a vector in screen coordinates (y down) as 0..4095, 0 = east, clockwise.
 * atan on one octant is about (pi/4)t + 0.273 t(1 - t), within half a degree. */
static int32_t angle_of(int32_t dx, int32_t dy) {
  int32_t ax = iabs32(dx), ay = iabs32(dy);
  if (ax == 0 && ay == 0) return 0;
  int32_t mx = ax > ay ? ax : ay, mn = ax > ay ? ay : ax;
  int32_t t = mn * 16384 / mx;                              /* Q14, 0..1 */
  int32_t a = ((t * 512) >> 14) + ((178 * ((t * (16384 - t)) >> 14)) >> 14);
  if (ay > ax) a = 1024 - a;
  if (dx < 0) a = 2048 - a;
  if (dy < 0) a = 4096 - a;
  return a & ANG_MASK;
}

/* Point-to-steer: the car turns to face wherever the stick points (as fast as it can at
 * that speed, without overshooting), FIRE is gas, USE brakes and then reverses. A centred
 * stick keeps the car going straight. */
static void pad_input(const Car *c, const Pad *p, int32_t *steer, int32_t *throttle) {
  int32_t sx = p->x, sy = -p->y;                            /* stick up = screen up */
  *steer = 0;
  if (fx_dist(sx, sy) >= STICK_DEAD) {
    int32_t err = ((angle_of(sx, sy) - c->ang + 2048) & ANG_MASK) - 2048;   /* -2048..2047 */
    *steer = clamp32(err * 127 / MAX_TURN, -127, 127);
    int32_t fwd = (c->vx * fx_cos(c->ang) + c->vy * fx_sin(c->ang)) >> 14;
    if (fwd < 0) *steer = -*steer;                          /* physics() flips steering in reverse */
  }
  *throttle = (p->buttons & BTN_USE) ? -127 : (p->buttons & BTN_FIRE) ? 127 : 0;
}

/* ================================================================ states */

static void place_cars(void) {
  const Track *t = trk();
  for (int i = 0; i < 2; i++) {
    Car *c = &R.car[i];
    c->x = (int32_t)t->start[i].x * Q; c->y = (int32_t)t->start[i].y * Q;
    c->vx = c->vy = 0; c->ang = t->start_ang;
    c->lap = 1; c->next_wp = 1; c->finished = 0; c->bump_cd = 0; c->stuck = 0; c->reverse = 0;
    c->lap_start = 0; c->best = 0; c->done_at = 0;
    c->dvalid[0] = c->dvalid[1] = 0;
  }
}

static void start_race(void) {
  place_cars();
  R.state = RS_COUNT; R.timer = 0; R.race_ticks = 0; R.paused = 0;
  R.winner = -1; R.final_shown = 0; R.msg = 0; R.msg_timer = 0;
  R.full_dirty = 2; R.ndmg[0] = R.ndmg[1] = 0;
}

static void racer_init(uint32_t seed) {
  R.rng = seed | 1u;
  R.state = RS_MENU; R.menu_dirty = 2; R.layer = 0; R.paused = 0;
  R.car[0].human = 1; R.car[1].human = 0;
  R.prev[0] = R.prev[1] = 0xFF; R.lastx = 0;
  if (R.track >= NUM_TRACKS) R.track = 0;
  place_cars();
}

static void racer_repaint(void) { R.full_dirty = 2; R.menu_dirty = 2; R.ndmg[0] = R.ndmg[1] = 0; }

static void racer_resume(void) {
  racer_repaint();
  R.prev[0] = R.prev[1] = 0xFF;                             /* a held FIRE isn't a new press */
}

static void racer_tick(const Pad *a, const Pad *b) {
  uint8_t pa = (uint8_t)(a->buttons & ~R.prev[0]), pb = (uint8_t)(b->buttons & ~R.prev[1]);
  R.prev[0] = a->buttons; R.prev[1] = b->buttons;

  if (R.state == RS_COUNT || R.state == RS_RACE) {         /* RUN pauses; FIRE resumes, USE quits */
    if (!R.paused && ((pa | pb) & BTN_RUN)) { R.paused = 1; R.pause_on[0] = R.pause_on[1] = 0; hal_sound(SFX_MENU); return; }
    if (R.paused) {
      if ((pa | pb) & (BTN_FIRE | BTN_RUN)) {
        R.paused = 0;
        for (int L = 0; L < 2; L++) add_damage(L, PAUSE_X, PAUSE_Y, PAUSE_W, PAUSE_H);
        hal_sound(SFX_MENU);
      } else if ((pa | pb) & BTN_USE) {
        R.paused = 0; R.state = RS_MENU; R.menu_dirty = 2; hal_sound(SFX_HOME);
      }
      return;
    }
  }

  switch (R.state) {
    case RS_MENU: {
      int step = 0;
      if (a->x > 60 && R.lastx <= 60) step = 1;
      if (a->x < -60 && R.lastx >= -60) step = -1;
      R.lastx = a->x;
      if (pa & BTN_STRAFE_R) step = 1;
      if (pa & BTN_STRAFE_L) step = -1;
      if (step) {
        R.track = (uint8_t)((R.track + NUM_TRACKS + step) % NUM_TRACKS);
        place_cars(); R.menu_dirty = 2; hal_sound(SFX_MENU);
      }
      if (pb & BTN_FIRE) { R.car[1].human ^= 1; R.menu_dirty = 2; hal_sound(SFX_LAUNCH); }
      if (pa & BTN_FIRE) start_race();
    } break;

    case RS_COUNT:
      R.timer++;
      if (R.timer == 1 || R.timer == 31 || R.timer == 61) hal_sound(SFX_MENU);
      if (R.timer >= 91) { R.state = RS_RACE; R.msg = "GO!"; R.msg_timer = 30; hal_sound(SFX_LAUNCH); }
      break;

    case RS_RACE: {
      R.race_ticks++;
      if (R.msg_timer && --R.msg_timer == 0) R.msg = 0;
      for (int i = 0; i < 2; i++) {
        Car *c = &R.car[i];
        int32_t steer = 0, throttle = 0;
        if (c->finished) {                                  /* follow the road and brake gently */
          cpu_input(c, &steer, &throttle);
          int32_t sp = iabs32((c->vx * fx_cos(c->ang) + c->vy * fx_sin(c->ang)) >> 14);
          throttle = sp > 80 ? -40 : 0;
          c->stuck = 0; c->reverse = 0;
        }
        else if (c->human) pad_input(c, i ? b : a, &steer, &throttle);
        else cpu_input(c, &steer, &throttle);
        physics(c, steer, throttle, !c->human);
      }
      car_vs_car(&R.car[0], &R.car[1]);
      laps(0); laps(1);
      if (R.winner >= 0) {
        R.timer++;
        if ((R.car[0].finished && R.car[1].finished && R.timer > 30) || R.timer > 300) {
          R.state = RS_DONE; R.timer = 0; R.msg = 0; R.panel_on[0] = R.panel_on[1] = 0;
        }
      }
    } break;

    case RS_DONE:
      if (++R.timer > 30 && ((pa | pb) & BTN_FIRE)) { R.state = RS_MENU; R.menu_dirty = 2; hal_sound(SFX_HOME); }
      break;

    default:
      R.state = RS_MENU; R.menu_dirty = 2;
      break;
  }
}

/* ================================================================ drawing */

static char *put_time(char *p, uint32_t ticks) {           /* m:ss.t */
  uint32_t tenths = ticks * 10 / 30;
  p = gfx_put_int(p, (int)(tenths / 600));
  *p++ = ':';
  *p++ = (char)('0' + tenths / 100 % 6);
  *p++ = (char)('0' + tenths / 10 % 10);
  *p++ = '.';
  *p++ = (char)('0' + tenths % 10);
  *p = 0;
  return p;
}

static const char *car_name(int i) { return i == 0 ? "P1" : R.car[1].human ? "P2" : "CPU"; }

static void hud_field(int L, int k, const char *text, int32_t x, int32_t w, int sc, int align, uint16_t col) {
  const char *a = text, *b = R.hud[L][k];
  while (*a && *a == *b) { a++; b++; }
  if (*a == *b) return;                                     /* already on this layer */
  gfx_rect(x, 0, w, TRACK_Y, C_HUD);
  int32_t tw = gfx_text_w(text, sc);
  int32_t tx = align < 0 ? x + 6 : align > 0 ? x + w - 6 - tw : x + (w - tw) / 2;
  gfx_text(tx, sc == 1 ? 5 : 1, text, sc, col);
  gfx_put_str(R.hud[L][k], text);
}

static void draw_hud(int L) {
  char buf[16];
  for (int i = 0; i < 2; i++) {
    const Car *c = &R.car[i];
    char *q = gfx_put_str(gfx_put_str(buf, car_name(i)), "  ");
    if (c->finished) gfx_put_str(q, "Finished");
    else gfx_put_int(gfx_put_str(gfx_put_int(gfx_put_str(q, "Lap "), c->lap), "/"), LAPS);
    hud_field(L, i ? 2 : 0, buf, i ? 300 : 0, 180, 1, i ? 1 : -1, i ? C_P2 : C_P1);
  }
  put_time(buf, R.race_ticks);
  hud_field(L, 1, buf, 180, 120, 2, 0, C_TEXT);
}

static void add_damage(int L, int32_t x, int32_t y, int32_t w, int32_t h) {
  if (R.ndmg[L] >= 4) return;
  Box *b = &R.dmg[L][R.ndmg[L]++];
  b->x = (int16_t)x; b->y = (int16_t)y; b->w = (int16_t)w; b->h = (int16_t)h;
}

static void big_message(int L, const char *s, int sc, uint16_t col) {
  int32_t w = gfx_text_w(s, sc), x = (SCREEN_W - w) / 2, y = TRACK_Y + 128 - 7 * sc / 2;
  gfx_text_shadow(x, y, s, sc, col);
  add_damage(L, x, y, w + sc, 7 * sc + sc);
}

/* drawn once per layer (and again when the "FIRE" hint appears), never erased: leaving
 * the results always redraws the whole screen */
static void draw_results(void) {
  char buf[24];
  int32_t x = 90, y = 70, w = 300, h = 132;
  uint16_t wc = R.winner == 1 ? C_P2 : C_P1;
  gfx_round_rect(x, y, w, h, 12, 0x10A2);
  gfx_frame(x + 4, y + 4, w - 8, h - 8, 2, wc);
  const char *who = R.winner == 0 ? "Player 1 wins!" : R.car[1].human ? "Player 2 wins!" : "The CPU wins";
  gfx_text_center(x + w / 2, y + 16, who, 3, wc);
  for (int i = 0; i < 2; i++) {
    const Car *c = &R.car[i];
    uint16_t col = i ? C_P2 : C_P1;
    int32_t ry = y + 52 + i * 24;
    gfx_text(x + 20, ry, car_name(i), 2, col);
    if (c->finished) put_time(buf, c->done_at); else gfx_put_str(buf, "DNF");
    gfx_text(x + 78, ry, buf, 2, C_TEXT);
    char *q = gfx_put_str(buf, "best lap ");
    if (c->best) put_time(q, c->best); else gfx_put_str(q, "-");
    gfx_text(x + 170, ry + 4, buf, 1, C_DIM);
  }
  if (R.timer > 30) gfx_text_center(x + w / 2, y + h - 22, "FIRE for the menu", 1, C_DIM);
}

static void draw_menu(void) {
  char buf[32];
  const Track *t = trk();
  gfx_rect(0, 0, SCREEN_W, SCREEN_H, C_HUD);
  gfx_text_shadow(20, 14, "Turbo Rally", 4, C_P1);
  gfx_put_str(gfx_put_int(gfx_put_str(buf, "First to finish "), LAPS), " laps wins");
  gfx_text(22, 50, buf, 1, C_DIM);

  minimap(258, 66, 7, t);                                   /* 210 x 112 */
  gfx_frame(254, 62, 218, 120, 2, 0x4A69);

  gfx_text(20, 74, "Track", 1, C_DIM);
  gfx_text(20, 86, "<", 2, C_DIM);
  gfx_text(40, 86, t->name, 2, C_TEXT);
  gfx_text(40 + gfx_text_w(t->name, 2) + 10, 86, ">", 2, C_DIM);
  gfx_put_str(buf, "Best lap ");
  if (R.track < MAX_TRACKS && R.best_track[R.track]) put_time(buf + 9, R.best_track[R.track]);
  else gfx_put_str(buf + 9, "-");
  gfx_text(40, 106, buf, 1, C_DIM);

  gfx_text(20, 128, "Cars", 1, C_DIM);
  gfx_rect(20, 142, 12, 12, C_P1);
  gfx_text(40, 142, "Player 1", 2, C_P1);
  gfx_rect(20, 162, 12, 12, C_P2);
  gfx_text(40, 162, R.car[1].human ? "Player 2" : "CPU", 2, C_P2);
  gfx_text(40, 182, R.car[1].human ? "Player 2: FIRE again to leave" : "Player 2: press FIRE to join", 1, C_DIM);

  gfx_text(258, 192, "Point the stick where to go", 1, C_DIM);
  gfx_text(258, 206, "FIRE gas   USE brake   RUN pause", 1, C_DIM);
  gfx_rect(0, 240, SCREEN_W, 1, 0x3186);
  gfx_text(20, 252, "FIRE  start the race", 1, C_TEXT);
  gfx_text(190, 252, "< >  change track", 1, C_TEXT);
  gfx_text(340, 252, "HOME  console", 1, C_DIM);
}

static void racer_render(void) {
  int L = R.layer;
  R.layer ^= 1;
  if (R.state == RS_MENU) {
    if (R.menu_dirty) { R.menu_dirty--; draw_menu(); R.full_dirty = 2; }
    return;
  }

  Box restored[6];
  int nr = 0, full = 0;
  if (R.full_dirty) {                                       /* whole track, once per layer */
    R.full_dirty--; full = 1;
    gfx_rect(0, 0, SCREEN_W, TRACK_Y, C_HUD);
    for (int ty = 0; ty < TRACK_H; ty++)
      for (int tx = 0; tx < TRACK_W; tx++) draw_tile(tx, ty);
    R.ndmg[L] = 0;
    R.hud[L][0][0] = R.hud[L][1][0] = R.hud[L][2][0] = 0x7F;   /* force the HUD */
    R.car[0].dvalid[L] = R.car[1].dvalid[L] = 0;
    R.pause_on[L] = 0;
  } else if (!R.paused) {                                   /* (while paused, damage waits) */
    for (int k = 0; k < R.ndmg[L]; k++) restored[nr++] = restore_box(&R.dmg[L][k]);
    R.ndmg[L] = 0;
  }

  /* cars: repaint under the ones that moved, redraw them and anything they uncovered */
  uint8_t redraw[2];
  Box now[2];
  for (int i = 0; i < 2; i++) {
    Car *c = &R.car[i];
    int16_t cx = (int16_t)(c->x >> 8), cy = (int16_t)(c->y >> 8);
    uint8_t d = car_dir(c);
    now[i] = car_box(cx, cy);
    redraw[i] = full || !c->dvalid[L] || c->dx[L] != cx || c->dy[L] != cy || c->ddir[L] != d;
    if (redraw[i] && c->dvalid[L] && !full) {
      Box old = car_box(c->dx[L], c->dy[L]);
      restored[nr++] = restore_box(&old);
    }
  }
  for (int i = 0; i < 2; i++)
    for (int k = 0; k < nr && !redraw[i]; k++)
      if (overlap(&now[i], &restored[k])) redraw[i] = 1;
  for (int i = 0; i < 2; i++) {
    Car *c = &R.car[i];
    if (!redraw[i]) continue;
    int16_t cx = (int16_t)(c->x >> 8), cy = (int16_t)(c->y >> 8);
    uint8_t d = car_dir(c);
    draw_car(i, cx, cy, d);
    c->dx[L] = cx; c->dy[L] = cy; c->ddir[L] = d; c->dvalid[L] = 1;
  }

  /* messages on top, repaired on the next frame of this layer */
  if (R.paused) {
    if (!R.pause_on[L]) {
      gfx_round_rect(PAUSE_X, PAUSE_Y, PAUSE_W, PAUSE_H, 10, 0x10A2);
      gfx_frame(PAUSE_X + 4, PAUSE_Y + 4, PAUSE_W - 8, PAUSE_H - 8, 2, 0x4A69);
      gfx_text_center(PAUSE_X + PAUSE_W / 2, PAUSE_Y + 16, "Paused", 3, C_TEXT);
      gfx_text_center(PAUSE_X + PAUSE_W / 2, PAUSE_Y + 50, "FIRE  keep racing", 1, C_TEXT);
      gfx_text_center(PAUSE_X + PAUSE_W / 2, PAUSE_Y + 66, "USE  quit to the menu", 1, C_DIM);
      R.pause_on[L] = 1;
    }
  } else if (R.state == RS_COUNT) {
    static const char *const num[3] = { "3", "2", "1" };
    big_message(L, num[R.timer / 30 > 2 ? 2 : R.timer / 30], 9, C_TEXT);
  } else if (R.state == RS_RACE && R.msg) {
    big_message(L, R.msg, R.msg[0] == 'G' ? 8 : 4, R.msg[0] == 'G' ? 0x2688 : 0xFF08);
  } else if (R.state == RS_DONE) {
    uint8_t ver = R.timer > 30 ? 2 : 1;
    if (full) R.panel_on[L] = 0;
    if (R.panel_on[L] != ver) { draw_results(); R.panel_on[L] = ver; }
  }
  draw_hud(L);
}

static void racer_icon(int16_t x, int16_t y, int16_t s) {
  const Track *t = &TRACKS[0];
  gfx_rect(x, y, s, s, C_HUD);
  int32_t ts = s / 32 > 0 ? s / 32 : 1;
  int32_t mw = TRACK_W * ts, mh = TRACK_H * ts;
  int32_t mx = x + (s - mw) / 2, my = y + s - mh - s / 12;
  minimap(mx, my, ts, t);
  int tsc = s >= 100 ? 2 : 1;
  gfx_text_center(x + s / 2, y + s / 12, "TURBO", tsc, C_P1);
  gfx_text_center(x + s / 2, y + s / 12 + 9 * tsc, "RALLY", tsc, C_TEXT);
  for (int i = 0; i < 2; i++)                               /* the two cars on the grid */
    gfx_rect(mx + t->start[i].x * ts / TILE - ts, my + (t->start[i].y - TRACK_Y) * ts / TILE - ts / 2,
             3 * ts, ts + 1, i ? C_P2 : C_P1);
}

const App app_racer = {
  "Turbo Rally", "Point the stick to steer, FIRE gas, USE brake. P2: FIRE on the menu",
  racer_init, racer_tick, racer_render, racer_resume, racer_repaint, racer_icon,
};

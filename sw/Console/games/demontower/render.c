/* render.c - raycasting renderer for Demon Tower.
 *
 * The whole picture is built from solid rectangles (hal_fill_rect), because the RA8875
 * can fill a rectangle on its own from ~12 register writes, while pushing pixels over
 * SPI would be far too slow. Per frame that is roughly:
 *   8 floor/ceiling bands + 1-3 rects per wall column + run-length sprite strips + gun.
 */
#include "game_internal.h"

#define PLANE_K 12288        /* camera plane half-width 0.75 (Q14): ~74 degree field of view */
#define DMAX    (1L << 22)   /* clamp for ray step lengths (64 tiles) */

typedef struct {
  int16_t x, y, w, h;   /* screen rectangle of this view */
  int16_t cols;         /* number of ray columns (w / COLW) */
  int16_t proj;         /* pixels per tile at distance 1 */
  int16_t horizon;      /* screen row of the horizon */
  int16_t eye;          /* eye height, Q8 of a tile (128 = standing, lower when dead) */
} View;

static int32_t zbuf[MAX_COLS];   /* wall distance per column, for hiding sprites behind walls */

/* ============================================================== helpers */

static int32_t iabs32(int32_t v) { return v < 0 ? -v : v; }

static int32_t fade(int32_t perp) {               /* darker with distance */
  int32_t f = 256 - (((perp >> 8) * 13) >> 8);
  return f < 56 ? 56 : f;
}

/* rectangle clipped to a view */
static void vrect(const View *v, int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) {
  int32_t x1 = x + w, y1 = y + h;
  if (x < v->x) x = v->x;
  if (y < v->y) y = v->y;
  if (x1 > v->x + v->w) x1 = v->x + v->w;
  if (y1 > v->y + v->h) y1 = v->y + v->h;
  if (x1 > x && y1 > y) gfx_emit(x, y, x1 - x, y1 - y, c);
}

/* ============================================================ raycasting */

void project_point(const Player *p, int32_t x, int32_t y, int32_t *depth, int32_t *lat) {
  int32_t dirx = fx_cos(p->ang), diry = fx_sin(p->ang);
  int32_t rx = (x - p->x) >> 6, ry = (y - p->y) >> 6;       /* Q10 */
  *depth = (rx * dirx + ry * diry) >> 8;                      /* Q16, along the view */
  *lat = (ry * dirx - rx * diry) >> 8;                        /* Q16, positive = right */
}

static uint16_t wall_x(int32_t px, int32_t py, int32_t rdx, int32_t rdy, int32_t perp, int side) {
  int32_t p = perp >> 6;                                       /* Q10 */
  int32_t w = side == 0 ? py + ((p * rdy) >> 8) : px + ((p * rdx) >> 8);
  return (uint16_t)(w & 0xFFFF);
}

/* DDA ray march through the tile grid (Lode Vandevenne's method in fixed point).
 * rdx/rdy is the (unnormalised) ray direction in Q14. perp is the distance measured
 * along the view direction, which avoids the fish-eye effect. */
void cast_ray(int32_t px, int32_t py, int32_t rdx, int32_t rdy, Hit *hit) {
  int mx = (int)(px >> 16), my = (int)(py >> 16);
  int32_t adx = iabs32(rdx), ady = iabs32(rdy);
  int32_t ddx = adx < 256 ? DMAX : (int32_t)((1L << 30) / adx);   /* Q16 distance per x step */
  int32_t ddy = ady < 256 ? DMAX : (int32_t)((1L << 30) / ady);
  if (ddx > DMAX) ddx = DMAX;
  if (ddy > DMAX) ddy = DMAX;
  int32_t fx = (px & 0xFFFF) >> 8, fy = (py & 0xFFFF) >> 8;        /* Q8 position inside tile */
  int stepx, stepy;
  int32_t sdx, sdy;
  if (rdx < 0) { stepx = -1; sdx = (fx * ddx) >> 8; } else { stepx = 1; sdx = ((256 - fx) * ddx) >> 8; }
  if (rdy < 0) { stepy = -1; sdy = (fy * ddy) >> 8; } else { stepy = 1; sdy = ((256 - fy) * ddy) >> 8; }

  hit->has_door = 0;
  for (int i = 0; i < 64; i++) {
    int side;
    if (sdx < sdy) { sdx += ddx; mx += stepx; side = 0; }
    else           { sdy += ddy; my += stepy; side = 1; }
    uint8_t t = map_tile(mx, my);
    if (t == T_EMPTY) continue;
    int32_t perp = side == 0 ? sdx - ddx : sdy - ddy;
    if (perp < 0x0800) perp = 0x0800;
    if (t == T_DOOR) {
      Door *d = door_at(mx, my);
      int16_t open = d ? d->open : 0;
      if (open >= 256) continue;                 /* fully open: look through it */
      if (open > 0 && !hit->has_door) {          /* half open: remember it, keep going */
        hit->has_door = 1; hit->dperp = perp; hit->dside = (uint8_t)side; hit->dopen = open;
        hit->dwallx = wall_x(px, py, rdx, rdy, perp, side);
        continue;
      }
    }
    hit->perp = perp; hit->side = (uint8_t)side; hit->tile = t;
    hit->wallx = wall_x(px, py, rdx, rdy, perp, side);
    return;
  }
  hit->perp = 64L << 16; hit->side = 0; hit->tile = T_STONE; hit->wallx = 0;
}

/* ================================================================= walls */

/* One wall slab seen through one column. vis = how much of it shows from the top (Q8),
 * used for doors rising into the ceiling. */
typedef struct {
  int16_t top, lh, hv, f;   /* pixels / brightness; walls are never more than ~10000 px tall */
  uint16_t wx;
  uint8_t tile, near;
} Slab;

static void slab_setup(const View *v, Slab *sl, int32_t perp, uint8_t tile, uint8_t side, uint16_t wx, int32_t vis) {
  int32_t lh = ((int32_t)v->proj << 16) / perp;               /* wall height in pixels */
  int32_t f = fade(perp);
  if (side) f = (f * 190) >> 8;                                /* N/S faces darker than E/W */
  sl->tile = tile; sl->wx = wx;
  sl->lh = (int16_t)lh;
  sl->top = (int16_t)(v->horizon - ((lh * (256 - v->eye)) >> 8));
  sl->hv = (int16_t)((lh * vis) >> 8);
  sl->f = (int16_t)f;
  sl->near = lh > 40;
}

static void slab_base(const View *v, int32_t sx, const Slab *sl) {
  if (sl->hv <= 0) return;
  /* vertical seams ("texture") only when close, at least one column wide so they don't flicker */
  int32_t seam = sl->near ? ((int32_t)COLW << 16) / sl->lh : 0;
  if (seam < 0x0800) seam = 0x0800;
  uint16_t wx = sl->wx, base;
  switch (sl->tile) {
    case T_STONE:  base = (sl->near && (wx & 0x7FFF) < seam) ? 0x4A49 : 0x7BCF; break;
    case T_BRICK:  base = (sl->near && (wx & 0x3FFF) < seam) ? 0x7140 : 0xBAA0; break;  /* burnt orange */
    case T_MARBLE: base = ((((wx >> 12) * 7 + 3) & 15) < 4) ? 0x3C8A : 0x2B47; break;
    case T_TECH:   base = (sl->near && (wx & 0x7FFF) < seam) ? 0x2129 : 0x3A4D; break;
    case T_DOOR:   base = (sl->near && (uint16_t)(wx - 0x8000 + seam / 2) < (uint32_t)seam) ? 0x3164 : 0x6AC9; break;
    case T_EXIT:   base = 0x8C71; break;
    default:       base = 0x7BCF; break;
  }
  vrect(v, sx, sl->top, COLW, sl->hv, gfx_shade(base, sl->f));
}

static void slab_details(const View *v, int32_t sx, const Slab *sl) {
  int32_t lh = sl->lh, top = sl->top, f = sl->f;
  if (sl->hv <= 0) return;
  if (sl->tile == T_BRICK && lh > 48) {                       /* mortar lines */
    int32_t t = lh / 64 + 1;
    uint16_t m = gfx_shade(0x5100, f);
    vrect(v, sx, top + lh / 3, COLW, t, m);
    vrect(v, sx, top + (2 * lh) / 3, COLW, t, m);
  } else if (sl->tile == T_TECH) {                            /* glowing light strip */
    vrect(v, sx, top + ((lh * 98) >> 8), COLW, (lh >> 4) + 1, gfx_shade(0x471F, (f + 512) / 3));
  } else if (sl->tile == T_EXIT && sl->wx > 0x5000 && sl->wx < 0xB000) {   /* the switch panel */
    uint16_t pc = G.exit_on ? 0x2688 : 0xD104;
    vrect(v, sx, top + ((lh * 90) >> 8), COLW, (lh * 56) >> 8, gfx_shade(pc, (f + 256) >> 1));
  } else if (sl->tile == T_DOOR) {                            /* hazard stripe on the bottom edge */
    int32_t bh = (lh >> 4) + 1;
    vrect(v, sx, top + sl->hv - bh * 2, COLW, bh, gfx_shade(0xE604, f));
  }
}

static void draw_floor_ceiling(const View *v) {
  static const uint16_t frac[5] = { 0, 70, 130, 185, 256 };
  static const uint8_t ceil_shade[4] = { 150, 112, 80, 56 };    /* top -> horizon */
  static const uint8_t floor_shade[4] = { 56, 84, 120, 165 };   /* horizon -> bottom */
  int32_t hz = v->horizon;
  if (hz < v->y) hz = v->y;
  if (hz > v->y + v->h) hz = v->y + v->h;
  int32_t ch = hz - v->y, fh = v->y + v->h - hz;
  for (int i = 0; i < 4; i++) {
    int32_t y0 = v->y + ((ch * frac[i]) >> 8), y1 = v->y + ((ch * frac[i + 1]) >> 8);
    vrect(v, v->x, y0, v->w, y1 - y0, gfx_shade(0x5248, ceil_shade[i]));
  }
  for (int i = 0; i < 4; i++) {
    int32_t y0 = hz + ((fh * frac[i]) >> 8), y1 = hz + ((fh * frac[i + 1]) >> 8);
    vrect(v, v->x, y0, v->w, y1 - y0, gfx_shade(0x6A88, floor_shade[i]));
  }
}

/* =============================================================== sprites */

typedef struct {
  int32_t depth, lat;
  int16_t size, z;      /* Q8 tiles: sprite height, height above the floor */
  uint8_t spr, recolor, bright;
} Vis;

static Vis vis[MAX_ENTS + 2];

static void add_vis(int *n, const Player *p, int32_t x, int32_t y,
                    uint8_t spr, int16_t size, int16_t z, uint8_t recolor, uint8_t bright) {
  int32_t depth, lat;
  project_point(p, x, y, &depth, &lat);
  if (depth < 0x2000 || *n >= MAX_ENTS + 2) return;
  Vis *s = &vis[(*n)++];
  s->depth = depth; s->lat = lat; s->size = size; s->z = z;
  s->spr = spr; s->recolor = recolor; s->bright = bright;
}

/* one vertical strip of a sprite: merge equal pixels into tall rectangles.
 * step > 1 samples every step-th texel (used when the sprite is small on screen). */
static void sprite_strip(const View *v, const SpriteRows *s, int tc, int step, int32_t x, int32_t w,
                         int32_t top, int32_t sh, uint8_t recolor, int32_t f) {
  int half = step >> 1;
  int r = 0;
  while (r < 16) {
    char c = (*s)[r + half][tc + half];
    if (c == '.') { r += step; continue; }
    int r2 = r + step;
    while (r2 < 16 && (*s)[r2 + half][tc + half] == c) r2 += step;
    int32_t y0 = top + ((r * sh) >> 4), y1 = top + ((r2 * sh) >> 4);
    vrect(v, x, y0, w, y1 - y0, gfx_shade(pal_color(c, recolor), f));
    r = r2;
  }
}

static int same_column(const SpriteRows *s, int a, int b) {
  for (int r = 0; r < 16; r++)
    if ((*s)[r][a] != (*s)[r][b]) return 0;
  return 1;
}

static void draw_sprite(const View *v, const Vis *s) {
  int32_t scale = ((int32_t)v->proj << 16) / s->depth;        /* pixels per tile here */
  int32_t sw = (scale * s->size) >> 8;
  if (sw < 2) return;
  int32_t cx = v->x + v->w / 2 + (s->lat * v->proj) / s->depth;
  int32_t bottom = v->horizon + ((scale * v->eye) >> 8) - ((scale * s->z) >> 8);
  int32_t top = bottom - sw;
  int32_t left = cx - sw / 2;
  if (left >= v->x + v->w || left + sw <= v->x || top >= v->y + v->h || bottom <= v->y) return;
  int32_t f = s->bright ? 256 : fade(s->depth);
  const SpriteRows *rows = SPRITES[s->spr];
  int step = sw >= 48 ? 1 : sw >= 20 ? 2 : 4;   /* level of detail: no sub-pixel rectangles */

  for (int tc = 0; tc < 16; ) {
    int tc2 = tc + step;                          /* identical neighbouring columns: one strip */
    while (step == 1 && tc2 < 16 && same_column(rows, tc, tc2)) tc2++;
    int32_t xa = left + ((tc * sw) >> 4), xb = left + ((tc2 * sw) >> 4);
    if (xa < v->x) xa = v->x;
    if (xb > v->x + v->w) xb = v->x + v->w;
    int32_t x = xa;
    while (x < xb) {                     /* split the strip where walls are in front */
      int col = (int)((x - v->x) / COLW);
      int32_t ce = v->x + (int32_t)(col + 1) * COLW;
      if (ce > xb) ce = xb;
      if (zbuf[col] > s->depth) {
        int32_t start = x;
        while (ce < xb) {
          int c2 = (int)((ce - v->x) / COLW);
          if (zbuf[c2] <= s->depth) break;
          int32_t ce2 = v->x + (int32_t)(c2 + 1) * COLW;
          ce = ce2 > xb ? xb : ce2;
        }
        sprite_strip(v, rows, tc, step, start, ce - start, top, sw, s->recolor, f);
      }
      x = ce;
    }
    tc = tc2;
  }
}

static void draw_sprites(const View *v, int pi) {
  const Player *p = &G.pl[pi];
  int n = 0;
  for (int k = 0; k < MAX_ENTS; k++) {
    const Ent *e = &G.ents[k];
    switch (e->type) {
      case E_IMP: {
        uint8_t spr = e->state == S_DEAD ? SPR_IMP_DEAD : e->state == S_ATTACK ? SPR_IMP_ATK :
                      (e->state == S_CHASE && ((e->anim >> 3) & 1)) ? SPR_IMP_B : SPR_IMP_A;
        add_vis(&n, p, e->x, e->y, spr, 0xE0, 0, e->state == S_PAIN ? 2 : 0, 0);
      } break;
      case E_DEMON: {
        uint8_t spr = e->state == S_DEAD ? SPR_DEMON_DEAD : e->state == S_ATTACK ? SPR_DEMON_ATK :
                      (e->state == S_CHASE && ((e->anim >> 2) & 1)) ? SPR_DEMON_B : SPR_DEMON_A;
        add_vis(&n, p, e->x, e->y, spr, 0xD8, 0, e->state == S_PAIN ? 2 : 0, 0);
      } break;
      case E_FIREBALL: add_vis(&n, p, e->x, e->y, SPR_FIREBALL, 0x50, 0x50, 0, 1); break;
      case E_PUFF:     add_vis(&n, p, e->x, e->y, SPR_EXPLODE, (int16_t)(0x40 + (8 - e->timer) * 8), 0x40, 0, 1); break;
      case E_BARREL:
        if (e->state == S_EXPLODE) add_vis(&n, p, e->x, e->y, SPR_EXPLODE, (int16_t)(0xA0 + (14 - e->timer) * 12), 0, 0, 1);
        else add_vis(&n, p, e->x, e->y, SPR_BARREL, 0xA0, 0, 0, 0);
        break;
      case E_HEALTH: if (e->state != S_GONE) add_vis(&n, p, e->x, e->y, SPR_HEALTH, 0x70, 0, 0, 0); break;
      case E_AMMO:   if (e->state != S_GONE) add_vis(&n, p, e->x, e->y, SPR_AMMO, 0x70, 0, 0, 0); break;
      default: break;
    }
  }
  if (G.mode == MODE_DM) {                 /* the other player */
    int j = pi ^ 1;
    const Player *o = &G.pl[j];
    uint8_t spr = !o->alive ? SPR_MARINE_DEAD : (o->moving && ((o->bob >> 10) & 1)) ? SPR_MARINE_B : SPR_MARINE_A;
    add_vis(&n, p, o->x, o->y, spr, 0xE0, 0, (uint8_t)(j == 1 ? 1 : 0), 0);
  }
  /* painter's algorithm: far to near (insertion sort, n is small) */
  for (int i = 1; i < n; i++) {
    Vis t = vis[i];
    int j = i - 1;
    while (j >= 0 && vis[j].depth < t.depth) { vis[j + 1] = vis[j]; j--; }
    vis[j + 1] = t;
  }
  for (int i = 0; i < n; i++) draw_sprite(v, &vis[i]);
}

/* ============================================================= the gun */

static void draw_bitmap(const View *v, int32_t x0, int32_t y0, int sc, uint8_t spr, int32_t f) {
  const SpriteRows *s = SPRITES[spr];
  for (int r = 0; r < 16; r++) {
    int c0 = 0;
    while (c0 < 16) {
      char ch = (*s)[r][c0];
      if (ch == '.') { c0++; continue; }
      int c1 = c0 + 1;
      while (c1 < 16 && (*s)[r][c1] == ch) c1++;
      vrect(v, x0 + c0 * sc, y0 + r * sc, (c1 - c0) * sc, sc, gfx_shade(pal_color(ch, 0), f));
      c0 = c1;
    }
  }
}

static void draw_weapon(const View *v, const Player *p) {
  int sc = v->w >= 400 ? 6 : 4;
  int32_t bx = p->moving ? (fx_cos(p->bob) * 7) >> 14 : 0;
  int32_t by = p->moving ? (iabs32(fx_sin(p->bob)) * 6) >> 14 : 0;
  int32_t x0 = v->x + v->w / 2 - 8 * sc + bx;
  int32_t y0 = v->y + v->h - 15 * sc + by + p->recoil * 2;
  if (p->flash) draw_bitmap(v, x0, y0 - 12 * sc, sc, SPR_FLASH, 256);
  draw_bitmap(v, x0, y0, sc, SPR_GUN, p->flash ? 256 : 210);
}

/* ============================================================= one view */

static Slab walls[MAX_COLS], door_slab[MAX_COLS];

static void render_view(View *v, int pi) {
  const Player *p = &G.pl[pi];
  int32_t dirx = fx_cos(p->ang), diry = fx_sin(p->ang);
  int32_t plx = (-diry * PLANE_K) >> 14, ply = (dirx * PLANE_K) >> 14;

  v->eye = p->alive ? 128 : 36;
  v->horizon = (int16_t)(v->y + v->h / 2 + ((p->moving && p->alive) ? (fx_sin(p->bob * 2) * 3) >> 14 : 0));

  draw_floor_ceiling(v);
  int any_door = 0;
  for (int c = 0; c < v->cols; c++) {
    int32_t camx = ((2 * c + 1) * Q14_ONE) / v->cols - Q14_ONE;   /* -1..+1 across the view */
    int32_t rdx = dirx + ((plx * camx) >> 14), rdy = diry + ((ply * camx) >> 14);
    Hit h;
    cast_ray(p->x, p->y, rdx, rdy, &h);
    slab_setup(v, &walls[c], h.perp, h.tile, h.side, h.wallx, 256);
    zbuf[c] = h.perp;
    door_slab[c].hv = 0;
    if (h.has_door) {
      slab_setup(v, &door_slab[c], h.dperp, T_DOOR, h.dside, h.dwallx, 256 - h.dopen);
      if (h.dopen < 128) zbuf[c] = h.dperp;
      any_door = 1;
    }
  }
  /* Each column only overlaps itself, so drawing all bases first and then all details
   * keeps the picture identical while letting neighbouring columns merge. */
  for (int c = 0; c < v->cols; c++) slab_base(v, v->x + c * COLW, &walls[c]);
  for (int c = 0; c < v->cols; c++) slab_details(v, v->x + c * COLW, &walls[c]);
  if (any_door) {
    for (int c = 0; c < v->cols; c++) slab_base(v, v->x + c * COLW, &door_slab[c]);
    for (int c = 0; c < v->cols; c++) slab_details(v, v->x + c * COLW, &door_slab[c]);
  }
  draw_sprites(v, pi);

  int32_t cx = v->x + v->w / 2, cy = v->y + v->h / 2;
  if (p->alive) {
    draw_weapon(v, p);
    vrect(v, cx - 5, cy, 3, 1, 0xA514); vrect(v, cx + 3, cy, 3, 1, 0xA514);   /* crosshair */
    vrect(v, cx, cy - 5, 1, 3, 0xA514); vrect(v, cx, cy + 3, 1, 3, 0xA514);
  }
  if (p->dmg_flash) {                      /* red border when hurt */
    int32_t t = p->dmg_flash * 2;
    vrect(v, v->x, v->y, v->w, t, 0xB000); vrect(v, v->x, v->y + v->h - t, v->w, t, 0xB000);
    vrect(v, v->x, v->y, t, v->h, 0xB000); vrect(v, v->x + v->w - t, v->y, t, v->h, 0xB000);
  } else if (p->pick_flash) {              /* gold border on pickup */
    int32_t t = p->pick_flash;
    vrect(v, v->x, v->y, v->w, t, 0xC580); vrect(v, v->x, v->y + v->h - t, v->w, t, 0xC580);
    vrect(v, v->x, v->y, t, v->h, 0xC580); vrect(v, v->x + v->w - t, v->y, t, v->h, 0xC580);
  }
  if (!p->alive) {
    gfx_text_center(cx, cy - 30, "YOU DIED", v->w >= 400 ? 5 : 3, 0xE104);
    if (G.mode == MODE_1P ? G.timer > 30 : p->respawn == 0)
      gfx_text_center(cx, cy + 20, "PRESS FIRE", 2, 0xFFFF);
  }
}

/* ================================================================== HUD */
/* The HUD sits below the 3D view, which never draws over it, so it is only redrawn when
 * something changes: everything for two frames after a screen change (once per display
 * layer), otherwise just the number that changed. */

#define HUD_FIELDS 6
typedef struct { int16_t x; uint8_t chars; const char *label; uint16_t color; char text[8]; } HudField;
static char hud_last[HUD_FIELDS][8];
static uint8_t hud_left[HUD_FIELDS];   /* frames this field still has to be drawn */

static int same_text(const char *a, const char *b) {
  while (*a && *a == *b) { a++; b++; }
  return *a == *b;
}

static int hud_fields(HudField *f) {
  if (G.mode == MODE_1P) {
    const Player *p = &G.pl[0];
    f[0] = (HudField){ 16, 3, "AMMO", 0xE104, {0} };   gfx_put_int(f[0].text, p->ammo);
    f[1] = (HudField){ 110, 4, "HEALTH", p->health > 25 ? 0xE104 : 0xFF08, {0} };
    gfx_put_str(gfx_put_int(f[1].text, p->health), "%");
    f[2] = (HudField){ 240, 5, "KILLS", 0xE104, {0} };
    gfx_put_int(gfx_put_str(gfx_put_int(f[2].text, G.kills), "/"), G.total_kills);
    f[3] = (HudField){ 390, 2, "LEVEL", 0xBAA0, {0} };  gfx_put_int(f[3].text, G.level + 1);
    return 4;
  }
  for (int i = 0; i < 2; i++) {
    const Player *p = &G.pl[i];
    int x = i * 240;
    f[i * 3 + 0] = (HudField){ (int16_t)(x + 10), 2, "AMMO", 0xE104, {0} };
    gfx_put_int(f[i * 3].text, p->ammo);
    f[i * 3 + 1] = (HudField){ (int16_t)(x + 66), 4, "HEALTH", 0xE104, {0} };
    gfx_put_str(gfx_put_int(f[i * 3 + 1].text, p->health), "%");
    f[i * 3 + 2] = (HudField){ (int16_t)(x + 172), 1, "FRAGS", (uint16_t)(i ? 0x339C : 0xBAA0), {0} };
    gfx_put_int(f[i * 3 + 2].text, p->frags);
  }
  return 6;
}

static void draw_hud(void) {
  HudField f[HUD_FIELDS];
  int n = hud_fields(f);
  int full = G.hud_dirty > 0;
  if (full) {
    G.hud_dirty--;
    gfx_rect(0, HUD_Y, SCREEN_W, SCREEN_H - HUD_Y, 0x2945);
    gfx_rect(0, HUD_Y, SCREEN_W, 2, 0x6B4D);
    if (G.mode == MODE_DM) gfx_rect(238, HUD_Y, 4, SCREEN_H - HUD_Y, 0x0000);
  }
  for (int i = 0; i < n; i++) {
    if (!same_text(f[i].text, hud_last[i])) {
      gfx_put_str(hud_last[i], f[i].text);
      hud_left[i] = 2;
    }
    if (full) gfx_text(f[i].x, HUD_Y + 3, f[i].label, 1, 0x9CD3);
    if (full || hud_left[i]) {
      if (!full) gfx_rect(f[i].x, HUD_Y + 12, f[i].chars * 18, 21, 0x2945);   /* erase the old number */
      gfx_text(f[i].x, HUD_Y + 12, f[i].text, 3, f[i].color);
      if (hud_left[i]) hud_left[i]--;
    }
  }
}

/* ============================================================== screens */

static void draw_tower(void) {
  /* the UT Tower, lit orange */
  gfx_rect(300, 196, 180, 76, 0x5A20);                        /* Main Building */
  for (int i = 0; i < 7; i++) gfx_rect(310 + i * 24, 210, 12, 18, 0x2900);
  gfx_rect(360, 78, 60, 122, 0xBAA0);                         /* shaft */
  for (int i = 0; i < 8; i++) gfx_rect(367, 86 + i * 14, 46, 4, 0x7A00);
  gfx_rect(354, 50, 72, 30, 0xCB20);                          /* clock section */
  gfx_rect(381, 56, 18, 18, 0xFFDC);
  gfx_rect(389, 58, 2, 8, 0x2000); gfx_rect(389, 64, 7, 2, 0x2000);
  gfx_rect(358, 32, 64, 18, 0xBAA0);                          /* colonnade */
  for (int i = 0; i < 5; i++) gfx_rect(363 + i * 12, 36, 5, 12, 0x4000);
  gfx_rect(364, 24, 52, 8, 0x8200);                           /* roof */
  gfx_rect(380, 12, 20, 12, 0xBAA0);                          /* cupola */
  gfx_rect(388, 2, 4, 10, 0xBAA0);
}

static void render_menu(void) {
  static const uint16_t sky[6] = { 0x0000, 0x0800, 0x1000, 0x2000, 0x3000, 0x4800 };
  for (int i = 0; i < 6; i++) gfx_rect(0, i * 34, SCREEN_W, 34, sky[i]);
  gfx_rect(0, 204, SCREEN_W, 68, 0x1082);
  draw_tower();
  gfx_text_shadow(24, 26, "DEMON", 7, 0xE104);
  gfx_text_shadow(24, 88, "TOWER", 7, 0xE104);
  static const char *const opts[2] = { "1 PLAYER", "2P DEATHMATCH" };
  for (int i = 0; i < 2; i++) {
    uint16_t c = G.menu_sel == i ? 0xFF08 : 0x8410;
    if (G.menu_sel == i && ((G.ticks >> 3) & 1)) gfx_text(24, 170 + i * 32, ">", 3, c);
    gfx_text(48, 170 + i * 32, opts[i], 3, c);
  }
  gfx_text(24, 248, "STICK: CHOOSE   FIRE: START", 2, 0x8410);
}

static void render_intro(void) {
  char buf[24];
  gfx_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);
  if (G.mode == MODE_DM) {
    gfx_text_center(240, 80, "DEATHMATCH", 5, 0xE104);
    gfx_put_str(gfx_put_int(gfx_put_str(buf, "FIRST TO "), FRAG_LIMIT), " FRAGS");
    gfx_text_center(240, 140, buf, 3, 0xFFFF);
  } else {
    gfx_put_int(gfx_put_str(buf, "LEVEL "), G.level + 1);
    gfx_text_center(240, 80, buf, 5, 0xE104);
    gfx_text_center(240, 140, G.lvl->name, 3, 0xFFFF);
  }
  gfx_text_center(240, 220, "FIRE TO START", 2, 0x8410);
}

static void render_leveldone(void) {
  char buf[24];
  gfx_rect(0, 0, SCREEN_W, SCREEN_H, 0x2000);
  gfx_text_center(240, 50, "LEVEL COMPLETE", 4, 0xFF08);
  gfx_put_int(gfx_put_str(gfx_put_int(gfx_put_str(buf, "KILLS "), G.kills), " / "), G.total_kills);
  gfx_text_center(240, 120, buf, 3, 0xFFFF);
  uint32_t secs = G.level_ticks / TICK_HZ;
  char *q = gfx_put_int(gfx_put_str(buf, "TIME "), (int)(secs / 60));
  *q++ = ':';
  *q++ = (char)('0' + (secs % 60) / 10);
  *q++ = (char)('0' + secs % 10);
  *q = 0;
  gfx_text_center(240, 160, buf, 3, 0xFFFF);
  if (G.timer > 20) gfx_text_center(240, 230, "FIRE TO CONTINUE", 2, 0x8410);
}

static void render_victory(void) {
  gfx_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);
  draw_tower();
  gfx_text_shadow(16, 60, "THE TOWER", 4, 0xBAA0);
  gfx_text_shadow(16, 100, "IS SAFE", 4, 0xBAA0);
  gfx_text(16, 160, "HOOK 'EM!", 3, 0xFFFF);
  if (G.timer > 30) gfx_text(16, 240, "FIRE FOR MENU", 2, 0x8410);
}

static void render_dmover(void) {
  char buf[24];
  gfx_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);
  gfx_put_str(gfx_put_int(gfx_put_str(buf, "PLAYER "), G.winner + 1), " WINS");
  gfx_text_center(240, 70, buf, 4, G.winner ? 0x339C : 0xBAA0);
  gfx_put_int(gfx_put_str(gfx_put_int(buf, G.pl[0].frags), " - "), G.pl[1].frags);
  gfx_text_center(240, 130, buf, 5, 0xFFFF);
  if (G.timer > 30) gfx_text_center(240, 230, "FIRE FOR MENU", 2, 0x8410);
}

static void render_play(void) {
  if (G.mode == MODE_1P) {
    View v = { 0, 0, SCREEN_W, VIEW_H, SCREEN_W / COLW, 0, 0, 128 };
    v.proj = (int16_t)(((v.w / 2) * Q14_ONE) / PLANE_K);
    render_view(&v, 0);
  } else {
    for (int i = 0; i < 2; i++) {
      View v = { (int16_t)(i * 240), 0, 240, VIEW_H, 240 / COLW, 0, 0, 128 };
      v.proj = (int16_t)(((v.w / 2) * Q14_ONE) / PLANE_K);
      render_view(&v, i);
    }
    gfx_rect(238, 0, 4, VIEW_H, 0x0000);
  }
  draw_hud();
}

void dt_render(void) {
  switch (G.state) {
    case ST_MENU:      render_menu(); break;
    case ST_INTRO:     render_intro(); break;
    case ST_PLAY:
    case ST_DEAD:      render_play(); break;
    case ST_LEVELDONE: render_leveldone(); break;
    case ST_VICTORY:   render_victory(); break;
    case ST_DMOVER:    render_dmover(); break;
    default: break;
  }
}

/* ============================================================ home tile */

/* a sprite drawn flat on the screen (no walls to hide behind), sc pixels per texel */
static void flat_sprite(uint8_t spr, int32_t x, int32_t y, int sc, uint8_t recolor) {
  const SpriteRows *s = SPRITES[spr];
  for (int r = 0; r < 16; r++) {
    int c0 = 0;
    while (c0 < 16) {
      char ch = (*s)[r][c0];
      if (ch == '.') { c0++; continue; }
      int c1 = c0 + 1;
      while (c1 < 16 && (*s)[r][c1] == ch) c1++;
      gfx_rect(x + c0 * sc, y + r * sc, (c1 - c0) * sc, sc, pal_color(ch, recolor));
      c0 = c1;
    }
  }
}

void dt_icon(int16_t x, int16_t y, int16_t size) {
  static const uint16_t bands[5] = { 0x1000, 0x2000, 0x3000, 0x4800, 0x2104 };
  for (int i = 0; i < 5; i++) {
    int32_t y0 = y + (i * size) / 5, y1 = y + ((i + 1) * size) / 5;
    gfx_rect(x, y0, size, y1 - y0, bands[i]);
  }
  int sc = size / 22;
  if (sc < 1) sc = 1;
  int tsc = size >= 100 ? 2 : 1;
  flat_sprite(SPR_IMP_ATK, x + size / 2 - 8 * sc, y + size - 16 * sc - size / 20, sc, 0);
  gfx_text_center(x + size / 2, y + size / 16, "DEMON", tsc, 0xE104);
  gfx_text_center(x + size / 2, y + size / 16 + 9 * tsc, "TOWER", tsc, 0xE104);
}

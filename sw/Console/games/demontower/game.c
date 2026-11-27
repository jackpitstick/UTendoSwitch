/* game.c - Demon Tower game logic: players, monsters, doors, pickups, menus.
 * Everything runs in fixed point at 30 ticks per second. */
#include "game_internal.h"

Game G;
static uint32_t rng_state = 0x1234567u;

uint32_t rnd(void) {
  uint32_t x = rng_state;
  x ^= x << 13; x ^= x >> 17; x ^= x << 5;
  rng_state = x;
  return x;
}

static int32_t iabs32(int32_t v) { return v < 0 ? -v : v; }

/* ====================================================================== map */

uint8_t map_tile(int tx, int ty) {
  const Level *L = G.lvl;
  if (!L || tx < 0 || ty < 0 || tx >= L->w || ty >= L->h) return T_STONE;
  switch (L->rows[ty][tx]) {
    case '#': return T_STONE;
    case 'B': return T_BRICK;
    case 'G': return T_MARBLE;
    case 'T': return T_TECH;
    case 'D': return T_DOOR;
    case 'X': return T_EXIT;
    default:  return T_EMPTY;
  }
}

Door *door_at(int tx, int ty) {
  for (int i = 0; i < G.ndoors; i++)
    if (G.doors[i].x == tx && G.doors[i].y == ty) return &G.doors[i];
  return 0;
}

static int blocks_move(int tx, int ty) {
  uint8_t t = map_tile(tx, ty);
  if (t == T_EMPTY) return 0;
  if (t == T_DOOR) { Door *d = door_at(tx, ty); return !d || d->open < 224; }
  return 1;
}

static int blocks_sight(int tx, int ty) {
  uint8_t t = map_tile(tx, ty);
  if (t == T_EMPTY) return 0;
  if (t == T_DOOR) { Door *d = door_at(tx, ty); return !d || d->open < 128; }
  return 1;
}

/* Is a square of half-size r centred on (x,y) touching anything solid? */
static int blocked(int32_t x, int32_t y, int32_t r) {
  int x0 = (int)((x - r) >> 16), x1 = (int)((x + r) >> 16);
  int y0 = (int)((y - r) >> 16), y1 = (int)((y + r) >> 16);
  for (int ty = y0; ty <= y1; ty++)
    for (int tx = x0; tx <= x1; tx++)
      if (blocks_move(tx, ty)) return 1;
  return 0;
}

/* Move with wall sliding: x and y are tried separately. */
static void try_move(int32_t *x, int32_t *y, int32_t dx, int32_t dy, int32_t r) {
  if (!blocked(*x + dx, *y, r)) *x += dx;
  if (!blocked(*x, *y + dy, r)) *y += dy;
}

/* Monsters and barrels are solid for players (0.44 tile boxes). */
static int thing_blocks(int32_t x, int32_t y) {
  for (int k = 0; k < MAX_ENTS; k++) {
    const Ent *e = &G.ents[k];
    int solid = ((e->type == E_IMP || e->type == E_DEMON) && e->state != S_DEAD) ||
                (e->type == E_BARREL && e->state != S_EXPLODE);
    if (solid && iabs32(e->x - x) < 0x7000 && iabs32(e->y - y) < 0x7000) return 1;
  }
  return 0;
}

/* Player movement: walls plus solid things. Already overlapping a thing? Let them walk out. */
static void player_move(int32_t *x, int32_t *y, int32_t dx, int32_t dy) {
  const int32_t r = 0x4000;
  int stuck = thing_blocks(*x, *y);
  if (!blocked(*x + dx, *y, r) && (stuck || !thing_blocks(*x + dx, *y))) *x += dx;
  if (!blocked(*x, *y + dy, r) && (stuck || !thing_blocks(*x, *y + dy))) *y += dy;
}

/* Line of sight, sampled every quarter tile. */
static int los(int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
  int32_t dx = x1 - x0, dy = y1 - y0;
  int32_t ad = iabs32(dx) > iabs32(dy) ? iabs32(dx) : iabs32(dy);
  int32_t n = (ad >> 14) + 1;
  int32_t sx = dx / n, sy = dy / n;
  for (int32_t i = 1; i < n; i++) {
    x0 += sx; y0 += sy;
    if (blocks_sight((int)(x0 >> 16), (int)(y0 >> 16))) return 0;
  }
  return 1;
}

/* ================================================================== things */

static Ent *spawn(uint8_t type, int32_t x, int32_t y) {
  for (int i = 0; i < MAX_ENTS; i++) {
    Ent *e = &G.ents[i];
    if (e->type != E_NONE) continue;
    e->x = x; e->y = y; e->vx = e->vy = 0;
    e->type = type; e->state = S_IDLE;
    e->timer = e->anim = e->cooldown = e->target = e->wander = 0;
    e->respawn = 0; e->owner = -1;
    e->hp = type == E_IMP ? 5 : type == E_DEMON ? 10 : 1;
    return e;
  }
  return 0;
}

static void add_spawn(int tx, int ty) {
  if (G.nspawn < MAX_SPAWNS) {
    G.spawn_x[G.nspawn] = (uint8_t)tx;
    G.spawn_y[G.nspawn] = (uint8_t)ty;
    G.nspawn++;
  }
}

static void load_level(const Level *L) {
  G.lvl = L;
  G.ndoors = 0; G.nspawn = 0; G.kills = 0; G.total_kills = 0;
  G.exit_on = 0; G.level_ticks = 0; G.timer = 0; G.sight_cooldown = 0;
  for (int i = 0; i < MAX_ENTS; i++) G.ents[i].type = E_NONE;
  for (int ty = 0; ty < L->h; ty++) {
    for (int tx = 0; tx < L->w; tx++) {
      int32_t cx = ((int32_t)tx << 16) + 0x8000, cy = ((int32_t)ty << 16) + 0x8000;
      switch (L->rows[ty][tx]) {
        case 'D':
          if (G.ndoors < MAX_DOORS) {
            Door *d = &G.doors[G.ndoors++];
            d->x = (uint8_t)tx; d->y = (uint8_t)ty; d->open = 0; d->dir = 0; d->timer = 0;
          }
          break;
        case 'P': G.pl[0].x = cx; G.pl[0].y = cy; add_spawn(tx, ty); break;
        case 'Q': G.pl[1].x = cx; G.pl[1].y = cy; add_spawn(tx, ty); break;
        case 'S': add_spawn(tx, ty); break;
        case 'i': if (spawn(E_IMP, cx, cy)) G.total_kills++; break;
        case 'd': if (spawn(E_DEMON, cx, cy)) G.total_kills++; break;
        case 'b': spawn(E_BARREL, cx, cy); break;
        case 'h': spawn(E_HEALTH, cx, cy); break;
        case 'a': spawn(E_AMMO, cx, cy); break;
        default: break;
      }
    }
  }
  G.pl[0].ang = L->ang1;
  G.pl[1].ang = L->ang2;
  G.hud_dirty = 2;
}

static void reset_player(Player *p, int16_t health, int16_t ammo) {
  p->health = health; p->ammo = ammo;
  p->alive = 1; p->moving = 0; p->cooldown = 10;
  p->recoil = p->flash = p->dmg_flash = p->pick_flash = 0;
  p->respawn = 0; p->bob = 0;
  p->prev_btn = 0xFF; /* buttons held from the menu don't count as new presses */
}

/* ================================================================ damage */

static void hurt_player(int i, int dmg, int attacker) {
  Player *p = &G.pl[i];
  if (!p->alive || dmg <= 0) return;
  p->health = (int16_t)(p->health - dmg);
  p->dmg_flash = 8;
  if (p->health > 0) { hal_sound(SFX_PLAYER_PAIN); return; }
  p->health = 0; p->alive = 0;
  hal_sound(SFX_PLAYER_DIE);
  if (G.mode == MODE_DM) {
    p->respawn = 60;
    if (attacker >= 0 && attacker != i) {
      Player *k = &G.pl[attacker];
      if (++k->frags >= FRAG_LIMIT) { G.winner = (uint8_t)attacker; G.state = ST_DMOVER; G.timer = 0; }
    } else if (p->frags > 0) {
      p->frags--;   /* blew yourself up */
    }
  } else {
    G.state = ST_DEAD; G.timer = 0;
  }
}

static void hurt_ent(Ent *e, int dmg, int attacker) {
  if (e->type == E_BARREL) {
    if (e->state == S_EXPLODE) return;
    e->hp = (int16_t)(e->hp - dmg);
    if (e->hp <= 0) {
      e->state = S_EXPLODE; e->timer = 14; e->owner = (int8_t)attacker;
      hal_sound(SFX_EXPLODE);
    }
    return;
  }
  if ((e->type != E_IMP && e->type != E_DEMON) || e->state == S_DEAD) return;
  e->hp = (int16_t)(e->hp - dmg);
  if (e->hp <= 0) {
    e->state = S_DEAD; e->timer = 0;
    G.kills++;
    hal_sound(SFX_MONSTER_DIE);
    return;
  }
  e->state = S_PAIN; e->timer = 5;
  if (attacker >= 0) e->target = (uint8_t)attacker;
  hal_sound(SFX_MONSTER_PAIN);
}

#define BLAST_R 0x1C000 /* 1.75 tiles */

static void explode(Ent *src) {
  int np = G.mode == MODE_DM ? 2 : 1;
  for (int i = 0; i < np; i++) {
    Player *p = &G.pl[i];
    if (!p->alive) continue;
    int32_t d = fx_dist(p->x - src->x, p->y - src->y);
    if (d < BLAST_R && los(src->x, src->y, p->x, p->y))
      hurt_player(i, (int)(70 * (BLAST_R - d) / BLAST_R), src->owner);
  }
  for (int k = 0; k < MAX_ENTS; k++) {
    Ent *e = &G.ents[k];
    if (e == src) continue;
    if (e->type != E_IMP && e->type != E_DEMON && e->type != E_BARREL) continue;
    int32_t d = fx_dist(e->x - src->x, e->y - src->y);
    if (d >= BLAST_R) continue;
    if (e->type == E_BARREL) hurt_ent(e, 1, src->owner);     /* chain reaction next tick */
    else hurt_ent(e, (int)(12 * (BLAST_R - d) / BLAST_R) + 2, src->owner);
  }
}

/* ================================================================= doors */

static void open_door(Door *d) {
  if (!d) return;
  if (d->open >= 256) { d->timer = 120; return; }
  if (d->dir != 1) { d->dir = 1; hal_sound(SFX_DOOR); }
}

static int door_occupied(const Door *d) {
  int32_t x0 = ((int32_t)d->x << 16) - 0x4000, x1 = ((int32_t)(d->x + 1) << 16) + 0x4000;
  int32_t y0 = ((int32_t)d->y << 16) - 0x4000, y1 = ((int32_t)(d->y + 1) << 16) + 0x4000;
  for (int i = 0; i < 2; i++) {
    const Player *p = &G.pl[i];
    if ((i == 0 || G.mode == MODE_DM) && p->alive && p->x > x0 && p->x < x1 && p->y > y0 && p->y < y1) return 1;
  }
  for (int k = 0; k < MAX_ENTS; k++) {
    const Ent *e = &G.ents[k];
    if ((e->type == E_IMP || e->type == E_DEMON || e->type == E_BARREL) && e->x > x0 && e->x < x1 && e->y > y0 && e->y < y1)
      return 1;
  }
  return 0;
}

static void doors_tick(void) {
  for (int i = 0; i < G.ndoors; i++) {
    Door *d = &G.doors[i];
    if (d->dir == 1) {
      d->open = (int16_t)(d->open + 16);
      if (d->open >= 256) { d->open = 256; d->dir = 0; d->timer = 120; }
    } else if (d->dir == 2) {
      if (door_occupied(d)) { d->dir = 1; continue; }
      d->open = (int16_t)(d->open - 16);
      if (d->open <= 0) { d->open = 0; d->dir = 0; }
    } else if (d->open >= 256) {
      if (d->timer) d->timer--;
      else if (door_occupied(d)) d->timer = 30;
      else { d->dir = 2; hal_sound(SFX_DOOR); }
    }
  }
}

/* =============================================================== monsters */

static int nearest_player(int32_t x, int32_t y) {
  int best = -1;
  int32_t bd = 0x7FFFFFFF;
  int np = G.mode == MODE_DM ? 2 : 1;
  for (int i = 0; i < np; i++) {
    if (!G.pl[i].alive) continue;
    int32_t d = fx_dist(G.pl[i].x - x, G.pl[i].y - y);
    if (d < bd) { bd = d; best = i; }
  }
  return best;
}

/* Unit vector (Q16) from a delta, times a speed (Q16 per tick). */
static void toward(int32_t dx, int32_t dy, int32_t speed, int32_t *mx, int32_t *my) {
  int32_t d8 = fx_dist(dx, dy) >> 8;   /* Q8 tiles */
  if (d8 < 1) d8 = 1;
  *mx = (((dx * 256) / d8) * speed) >> 16;
  *my = (((dy * 256) / d8) * speed) >> 16;
}

static void make_puff(Ent *f) {
  f->x -= f->vx; f->y -= f->vy;        /* step back out of the wall */
  f->type = E_PUFF; f->timer = 8; f->vx = f->vy = 0;
}

static void shoot_fireball(Ent *e, const Player *t) {
  Ent *f = spawn(E_FIREBALL, e->x, e->y);
  if (!f) return;
  int32_t dx = t->x - e->x + (int32_t)(rnd() & 0x7FFF) - 0x4000;   /* aim error +-0.25 tile */
  int32_t dy = t->y - e->y + (int32_t)(rnd() & 0x7FFF) - 0x4000;
  toward(dx, dy, 0x3000, &f->vx, &f->vy);                        /* 0.19 tile per tick */
  f->timer = 150;
  hal_sound(SFX_FIREBALL);
}

static void fireball_tick(Ent *f) {
  f->x += f->vx; f->y += f->vy; f->anim = (uint8_t)(f->anim + 1);
  if (--f->timer == 0 || blocks_move((int)(f->x >> 16), (int)(f->y >> 16))) { make_puff(f); return; }
  int np = G.mode == MODE_DM ? 2 : 1;
  for (int i = 0; i < np; i++) {
    Player *p = &G.pl[i];
    if (p->alive && iabs32(p->x - f->x) < 0x6000 && iabs32(p->y - f->y) < 0x6000) {
      hurt_player(i, 8 + (int)(rnd() % 12), -1);
      make_puff(f);
      return;
    }
  }
  for (int k = 0; k < MAX_ENTS; k++) {
    Ent *b = &G.ents[k];
    if (b->type == E_BARREL && b->state != S_EXPLODE && iabs32(b->x - f->x) < 0x5000 && iabs32(b->y - f->y) < 0x5000) {
      hurt_ent(b, 1, -1);
      make_puff(f);
      return;
    }
  }
}

static void monster_tick(Ent *e, int idx) {
  if (e->state == S_DEAD) return;
  if (e->cooldown) e->cooldown--;

  Player *t = &G.pl[e->target];
  if (!t->alive || (e->target == 1 && G.mode != MODE_DM)) {
    int n = nearest_player(e->x, e->y);
    if (n < 0) { e->state = S_IDLE; return; }
    e->target = (uint8_t)n;
    t = &G.pl[n];
  }
  int32_t dx = t->x - e->x, dy = t->y - e->y;
  int32_t dist = fx_dist(dx, dy);
  int imp = e->type == E_IMP;

  switch (e->state) {
    case S_IDLE:
      if (((G.ticks + (uint32_t)idx) & 7) == 0 && dist < 14 * FX_ONE && los(e->x, e->y, t->x, t->y)) {
        e->state = S_CHASE;
        e->cooldown = (uint8_t)(20 + (rnd() & 15));
        if (!G.sight_cooldown) { hal_sound(SFX_SIGHT); G.sight_cooldown = 45; }
      }
      break;

    case S_PAIN:
      if (--e->timer == 0) e->state = S_CHASE;
      break;

    case S_ATTACK:
      if (imp && e->timer == 7) shoot_fireball(e, t);
      if (!imp && e->timer == 5 && dist < 0x14000) {
        hurt_player(e->target, 6 + (int)(rnd() % 10), -1);
        hal_sound(SFX_BITE);
      }
      if (--e->timer == 0) {
        e->state = S_CHASE;
        e->cooldown = (uint8_t)(imp ? 35 + rnd() % 40 : 10);
      }
      break;

    case S_CHASE: {
      e->anim = (uint8_t)(e->anim + 1);   /* wraps on purpose */
      if (e->cooldown == 0) {
        if (imp && dist < 12 * FX_ONE && ((G.ticks + (uint32_t)idx) & 3) == 0 && los(e->x, e->y, t->x, t->y)) {
          e->state = S_ATTACK; e->timer = 14; break;
        }
        if (!imp && dist < 0x10000) { e->state = S_ATTACK; e->timer = 10; break; }
      }
      int32_t speed = imp ? 0x0C00 : 0x1500;
      int32_t mx, my;
      if (e->wander) {
        e->wander--; mx = e->vx; my = e->vy;
      } else {
        if (dist < 0xB000) break;          /* close enough, just face the player */
        toward(dx, dy, speed, &mx, &my);
      }
      int32_t ox = e->x, oy = e->y;
      try_move(&e->x, &e->y, mx, my, 0x4800);
      if (iabs32(e->x - ox) + iabs32(e->y - oy) < speed / 2) {
        /* stuck: open a door if there is one ahead, otherwise wander for a moment */
        int fx = (int)((e->x + mx * 6) >> 16), fy = (int)((e->y + my * 6) >> 16);
        if (map_tile(fx, fy) == T_DOOR) {
          open_door(door_at(fx, fy));
        } else if (!e->wander) {
          int32_t a = (int32_t)(rnd() & ANG_MASK);
          e->vx = (fx_cos(a) * speed) >> 14;
          e->vy = (fx_sin(a) * speed) >> 14;
          e->wander = (uint8_t)(8 + (rnd() & 15));
        }
      }
    } break;

    default: break;
  }
}

/* ================================================================ players */

static void respawn_player(int i) {
  Player *p = &G.pl[i];
  const Player *o = &G.pl[i ^ 1];
  int best = 0;
  int32_t bd = -1;
  for (int s = 0; s < G.nspawn; s++) {
    int32_t cx = ((int32_t)G.spawn_x[s] << 16) + 0x8000, cy = ((int32_t)G.spawn_y[s] << 16) + 0x8000;
    int32_t d = fx_dist(cx - o->x, cy - o->y);
    if (d > bd) { bd = d; best = s; }
  }
  p->x = ((int32_t)G.spawn_x[best] << 16) + 0x8000;
  p->y = ((int32_t)G.spawn_y[best] << 16) + 0x8000;
  /* face the other player's general direction */
  int32_t dx = o->x - p->x, dy = o->y - p->y;
  p->ang = iabs32(dx) > iabs32(dy) ? (dx > 0 ? 0 : 2048) : (dy > 0 ? 1024 : 3072);
  reset_player(p, 100, 15);
}

static void fire(int i) {
  Player *p = &G.pl[i];
  int gun = p->ammo > 0;
  if (gun) { p->ammo--; p->cooldown = 22; p->flash = 3; p->recoil = 7; hal_sound(SFX_SHOTGUN); }
  else     { p->cooldown = 14; p->recoil = 5; hal_sound(SFX_PUNCH); }

  Hit h;
  cast_ray(p->x, p->y, fx_cos(p->ang), fx_sin(p->ang), &h);
  int32_t best_d = (h.has_door && h.dopen < 128) ? h.dperp : h.perp;
  Ent *best = 0;
  int best_pl = -1;

  for (int k = 0; k < MAX_ENTS; k++) {
    Ent *e = &G.ents[k];
    int target = ((e->type == E_IMP || e->type == E_DEMON) && e->state != S_DEAD) ||
                 (e->type == E_BARREL && e->state != S_EXPLODE);
    if (!target) continue;
    int32_t depth, lat;
    project_point(p, e->x, e->y, &depth, &lat);
    if (depth < 0x2000 || depth >= best_d) continue;
    if (!gun && depth > 0x14000) continue;
    int32_t tol = gun ? 0x5000 + (depth >> 4) : 0x8000;   /* shotgun spread widens with range */
    if (iabs32(lat) < tol) { best = e; best_d = depth; }
  }
  if (G.mode == MODE_DM) {
    int j = i ^ 1;
    Player *o = &G.pl[j];
    if (o->alive) {
      int32_t depth, lat;
      project_point(p, o->x, o->y, &depth, &lat);
      int32_t tol = gun ? 0x5000 + (depth >> 4) : 0x8000;
      if (depth >= 0x2000 && depth < best_d && (gun || depth <= 0x14000) && iabs32(lat) < tol) {
        best = 0; best_pl = j; best_d = depth;
      }
    }
  }

  int dmg_m, dmg_p;
  if (gun) {
    if (best_d < 0x20000)      { dmg_m = 6 + (int)(rnd() & 1); dmg_p = 50 + (int)(rnd() % 11); }
    else if (best_d < 0x50000) { dmg_m = 4; dmg_p = 30; }
    else                       { dmg_m = 2; dmg_p = 15; }
  } else { dmg_m = 2; dmg_p = 10; }
  if (best) hurt_ent(best, dmg_m, i);
  else if (best_pl >= 0) hurt_player(best_pl, dmg_p, i);

  if (gun) {   /* gunfire wakes monsters nearby */
    for (int k = 0; k < MAX_ENTS; k++) {
      Ent *e = &G.ents[k];
      if ((e->type == E_IMP || e->type == E_DEMON) && e->state == S_IDLE &&
          fx_dist(e->x - p->x, e->y - p->y) < 9 * FX_ONE) {
        e->state = S_CHASE; e->target = (uint8_t)i; e->cooldown = (uint8_t)(15 + (rnd() & 15));
      }
    }
  }
}

static void use(int i) {
  Player *p = &G.pl[i];
  int32_t dx = fx_cos(p->ang), dy = fx_sin(p->ang);
  for (int32_t step = 1; step <= 3; step++) {           /* probe 0.4, 0.8, 1.2 tiles ahead */
    int32_t dist = step * 0x6666;
    int tx = (int)((p->x + ((dx * (dist >> 2)) >> 12)) >> 16);
    int ty = (int)((p->y + ((dy * (dist >> 2)) >> 12)) >> 16);
    uint8_t t = map_tile(tx, ty);
    if (t == T_DOOR) { open_door(door_at(tx, ty)); return; }
    if (t == T_EXIT) {
      if (G.mode == MODE_1P && !G.exit_on) { G.exit_on = 1; G.timer = 0; hal_sound(SFX_SWITCH); }
      return;
    }
    if (t != T_EMPTY) return;
  }
}

static void pickups(int i) {
  Player *p = &G.pl[i];
  for (int k = 0; k < MAX_ENTS; k++) {
    Ent *e = &G.ents[k];
    if ((e->type != E_HEALTH && e->type != E_AMMO) || e->state == S_GONE) continue;
    if (iabs32(e->x - p->x) >= 0x8000 || iabs32(e->y - p->y) >= 0x8000) continue;
    int took = 0;
    if (e->type == E_HEALTH && p->health < 100) {
      p->health = (int16_t)(p->health + 25); if (p->health > 100) p->health = 100; took = 1;
    }
    if (e->type == E_AMMO && p->ammo < 50) {
      p->ammo = (int16_t)(p->ammo + 8); if (p->ammo > 50) p->ammo = 50; took = 1;
    }
    if (!took) continue;
    p->pick_flash = 6;
    hal_sound(SFX_PICKUP);
    if (G.mode == MODE_DM) { e->state = S_GONE; e->respawn = 600; }
    else e->type = E_NONE;
  }
}

#define DEADZONE 14

static void player_tick(int i, const Pad *pad) {
  Player *p = &G.pl[i];
  uint8_t b = pad->buttons;
  uint8_t pressed = (uint8_t)(b & ~p->prev_btn);
  p->prev_btn = b;
  if (p->cooldown) p->cooldown--;
  if (p->recoil) p->recoil--;
  if (p->flash) p->flash--;
  if (p->dmg_flash) p->dmg_flash--;
  if (p->pick_flash) p->pick_flash--;

  if (!p->alive) {
    p->moving = 0;
    if (G.mode == MODE_DM) {
      if (p->respawn) p->respawn--;
      else if (pressed & (BTN_FIRE | BTN_USE)) respawn_player(i);
    }
    return;
  }

  int32_t sx = pad->x, sy = pad->y;
  if (sx > -DEADZONE && sx < DEADZONE) sx = 0;
  if (sy > -DEADZONE && sy < DEADZONE) sy = 0;

  /* turning: squared response gives fine aim near the centre of the stick */
  int32_t turn = (sx * (sx < 0 ? -sx : sx)) * 56 / 16129;   /* up to 56 units/tick (~150 deg/s) */
  p->ang = (p->ang + turn) & ANG_MASK;

  int32_t strafe = ((b & BTN_STRAFE_R) ? 127 : 0) - ((b & BTN_STRAFE_L) ? 127 : 0);
  int32_t dirx = fx_cos(p->ang), diry = fx_sin(p->ang);
  int32_t speed = (b & BTN_RUN) ? 0x2800 : 0x1A00;          /* 0.16 / 0.10 tiles per tick */
  int32_t mx = (dirx * sy - diry * strafe) / 127;            /* Q14 */
  int32_t my = (diry * sy + dirx * strafe) / 127;
  mx = (mx * speed) >> 14;
  my = (my * speed) >> 14;
  p->moving = (mx != 0 || my != 0);
  if (p->moving) {
    player_move(&p->x, &p->y, mx, my);
    p->bob = (uint16_t)((p->bob + ((b & BTN_RUN) ? 150 : 110)) & ANG_MASK);
  }

  if ((b & BTN_FIRE) && !p->cooldown) fire(i);
  if (pressed & BTN_USE) use(i);
  pickups(i);
}

/* ============================================================ game states */

static void start_level(int n) {
  G.mode = MODE_1P;
  G.level = (uint8_t)n;
  load_level(&LEVELS[n]);
  reset_player(&G.pl[0], G.start_health, G.start_ammo);
  G.pl[1].alive = 0;
  G.state = ST_INTRO; G.timer = 0;
}

static void start_deathmatch(void) {
  G.mode = MODE_DM;
  load_level(&DM_ARENA);
  for (int i = 0; i < 2; i++) { reset_player(&G.pl[i], 100, 15); G.pl[i].frags = 0; }
  G.state = ST_INTRO; G.timer = 0;
}

static void play_tick(const Pad *a, const Pad *b) {
  G.level_ticks++;
  if (G.sight_cooldown) G.sight_cooldown--;
  player_tick(0, a);
  if (G.mode == MODE_DM) player_tick(1, b);
  doors_tick();
  for (int k = 0; k < MAX_ENTS; k++) {
    Ent *e = &G.ents[k];
    switch (e->type) {
      case E_IMP: case E_DEMON: monster_tick(e, k); break;
      case E_FIREBALL: fireball_tick(e); break;
      case E_PUFF: if (--e->timer == 0) e->type = E_NONE; break;
      case E_BARREL:
        if (e->state == S_EXPLODE) {
          if (e->timer == 13) explode(e);
          if (--e->timer == 0) e->type = E_NONE;
        }
        break;
      case E_HEALTH: case E_AMMO:
        if (e->state == S_GONE && e->respawn && --e->respawn == 0) e->state = S_IDLE;
        break;
      default: break;
    }
  }
  if (G.exit_on && G.state == ST_PLAY && ++G.timer > 25) { G.state = ST_LEVELDONE; G.timer = 0; }
}

static void menu_tick(const Pad *a, uint8_t pressed) {
  int y = a->y;
  if (y > 60 && G.menu_lasty <= 60 && G.menu_sel != 0) { G.menu_sel = 0; hal_sound(SFX_MENU); }
  if (y < -60 && G.menu_lasty >= -60 && G.menu_sel != 1) { G.menu_sel = 1; hal_sound(SFX_MENU); }
  G.menu_lasty = (int8_t)y;
  if (pressed & (BTN_USE | BTN_STRAFE_L | BTN_STRAFE_R)) { G.menu_sel ^= 1; hal_sound(SFX_MENU); }
  if (pressed & BTN_FIRE) {
    hal_sound(SFX_SWITCH);
    if (G.menu_sel == 0) { G.start_health = 100; G.start_ammo = 20; start_level(0); }
    else start_deathmatch();
  }
}

static void dt_init(uint32_t seed) {
  rng_state = seed ? seed : 0x1234567u;
  G.state = ST_MENU; G.menu_sel = 0; G.timer = 0; G.prev_btn = 0xFF;
  G.lvl = 0; G.hud_dirty = 2;
}

static void dt_tick(const Pad *p1, const Pad *p2) {
  Pad a = *p1, b = *p2;
  /* in single player (and menus) either controller drives player 1 */
  if (G.mode == MODE_1P || G.state == ST_MENU) {
    if (!a.x) a.x = b.x;
    if (!a.y) a.y = b.y;
    a.buttons |= b.buttons;
  }
  uint8_t any = (uint8_t)(a.buttons | b.buttons);
  uint8_t pressed = (uint8_t)(any & ~G.prev_btn);
  G.prev_btn = any;
  G.ticks++;

  switch (G.state) {
    case ST_MENU:
      menu_tick(&a, pressed);
      break;
    case ST_INTRO:
      if (++G.timer > 90 || (G.timer > 10 && (pressed & BTN_FIRE))) {
        G.state = ST_PLAY; G.timer = 0; G.hud_dirty = 2;
        G.pl[0].prev_btn = G.pl[1].prev_btn = 0xFF;
      }
      break;
    case ST_PLAY:
      play_tick(&a, &b);
      break;
    case ST_DEAD:
      play_tick(&a, &b);   /* the world keeps going while you lie there */
      if (++G.timer > 30 && (pressed & BTN_FIRE)) { G.start_health = 100; start_level(G.level); }
      break;
    case ST_LEVELDONE:
      if (++G.timer > 20 && (pressed & BTN_FIRE)) {
        G.start_health = G.pl[0].health;
        G.start_ammo = G.pl[0].ammo < 10 ? 10 : G.pl[0].ammo;
        if (G.level + 1 < NUM_LEVELS) start_level(G.level + 1);
        else { G.state = ST_VICTORY; G.timer = 0; }
      }
      break;
    case ST_VICTORY:
    case ST_DMOVER:
      if (++G.timer > 30 && (pressed & BTN_FIRE)) { G.state = ST_MENU; G.timer = 0; G.mode = MODE_1P; }
      break;
    default:
      G.state = ST_MENU;
      break;
  }
}

/* back from the console's home screen: the HUD has to be drawn again on both layers,
 * and a FIRE still held from the menu shouldn't shoot straight away */
static void dt_resume(void) {
  G.hud_dirty = 2;
  G.prev_btn = 0xFF;
  for (int i = 0; i < 2; i++) {
    G.pl[i].prev_btn = 0xFF;
    if (G.pl[i].cooldown < 8) G.pl[i].cooldown = 8;
  }
}

static void dt_repaint(void) { G.hud_dirty = 2; }

const App app_demontower = {
  "Demon Tower", "1 player or 2-player deathmatch",
  dt_init, dt_tick, dt_render, dt_resume, dt_repaint, dt_icon,
};

/* game_internal.h - Demon Tower: data shared between game.c, render.c, art.c and levels.c. */
#ifndef GAME_INTERNAL_H
#define GAME_INTERNAL_H
#include <stdint.h>
#include "../../core/hal.h"
#include "../../core/pad.h"
#include "../../core/sfx.h"
#include "../../core/gfx.h"
#include "../../core/app.h"
#include "../../core/fixmath.h"

#define VIEW_H     240              /* 3D view height; the HUD uses the 32 rows below */
#define HUD_Y      VIEW_H
#define COLW       4                /* each ray draws a 4-pixel-wide column */
#define MAX_COLS   (SCREEN_W / COLW)
#define MAX_ENTS   56
#define MAX_DOORS  24
#define MAX_SPAWNS 8
#define FRAG_LIMIT 5

/* ---------------- map ---------------- */
enum { T_EMPTY = 0, T_STONE, T_BRICK, T_MARBLE, T_TECH, T_DOOR, T_EXIT };

/* Map characters (see levels.c):
 *   walls: # stone  B brick  G marble  T tech      D door   X exit switch (wall)
 *   floor: .        P player 1 start   Q player 2 start   S extra deathmatch spawn
 *   things: i imp   d demon   b barrel   h health   a ammo                              */
typedef struct {
  const char *name;
  uint8_t w, h;
  uint16_t ang1, ang2;          /* start angles of player 1 / player 2 (0 = east, 1024 = south) */
  const char *const *rows;
} Level;

extern const Level LEVELS[];
extern const uint8_t NUM_LEVELS;
extern const Level DM_ARENA;

/* ---------------- things ---------------- */
enum { E_NONE = 0, E_IMP, E_DEMON, E_FIREBALL, E_BARREL, E_HEALTH, E_AMMO, E_PUFF };
enum { S_IDLE = 0, S_CHASE, S_ATTACK, S_PAIN, S_DEAD, S_EXPLODE, S_GONE };

typedef struct {
  int32_t x, y;        /* Q16 */
  int32_t vx, vy;      /* Q16 per tick: fireball velocity, or monster wander direction */
  int16_t hp;
  uint16_t respawn;    /* deathmatch pickups */
  uint8_t type, state, timer, anim, cooldown, target, wander;
  int8_t owner;        /* player who lit a barrel (for frag credit), -1 = nobody */
} Ent;

typedef struct {
  uint8_t x, y;
  uint8_t dir;         /* 0 still, 1 opening, 2 closing */
  uint8_t timer;       /* ticks to stay open */
  int16_t open;        /* 0 = closed .. 256 = fully open (the door rises into the ceiling) */
} Door;

typedef struct {
  int32_t x, y;        /* Q16 */
  int32_t ang;         /* 0..4095 */
  int16_t health, ammo;
  uint16_t bob;        /* walking phase for view/weapon bob */
  uint8_t alive, moving, cooldown, recoil, flash, dmg_flash, pick_flash, respawn, frags;
  uint8_t prev_btn;
} Player;

enum { ST_MENU = 0, ST_INTRO, ST_PLAY, ST_DEAD, ST_LEVELDONE, ST_VICTORY, ST_DMOVER };
enum { MODE_1P = 0, MODE_DM };

typedef struct {
  uint8_t state, mode, level, menu_sel, hud_dirty, exit_on, nspawn, ndoors, prev_btn, winner;
  int8_t menu_lasty;
  uint16_t timer, kills, total_kills, sight_cooldown;
  uint32_t ticks, level_ticks;
  int16_t start_health, start_ammo;
  const Level *lvl;
  Player pl[2];
  Ent ents[MAX_ENTS];
  Door doors[MAX_DOORS];
  uint8_t spawn_x[MAX_SPAWNS], spawn_y[MAX_SPAWNS];
} Game;

extern Game G;

/* game.c */
uint8_t map_tile(int tx, int ty);
Door *door_at(int tx, int ty);
uint32_t rnd(void);

/* render.c */
typedef struct {
  int32_t perp, dperp;      /* distance to wall / to a half-open door in front of it (Q16) */
  uint16_t wallx, dwallx;   /* where along the wall face the ray hit (Q16 fraction) */
  int16_t dopen;
  uint8_t side, tile, dside, has_door;
} Hit;
void cast_ray(int32_t px, int32_t py, int32_t rdx, int32_t rdy, Hit *h);
void project_point(const Player *p, int32_t x, int32_t y, int32_t *depth, int32_t *lat);
void dt_render(void);
void dt_icon(int16_t x, int16_t y, int16_t size);

/* art.c */
enum {
  SPR_IMP_A, SPR_IMP_B, SPR_IMP_ATK, SPR_IMP_DEAD,
  SPR_DEMON_A, SPR_DEMON_B, SPR_DEMON_ATK, SPR_DEMON_DEAD,
  SPR_FIREBALL, SPR_EXPLODE, SPR_BARREL, SPR_HEALTH, SPR_AMMO,
  SPR_MARINE_A, SPR_MARINE_B, SPR_MARINE_DEAD, SPR_GUN, SPR_FLASH,
  SPR_COUNT
};
typedef const char SpriteRows[16][17];         /* 16x16 pixel art, '.' = transparent */
extern const SpriteRows *const SPRITES[SPR_COUNT];
uint16_t pal_color(char c, uint8_t recolor);   /* recolor: 0 none, 1 player-2 blue, 2 pain flash */

#endif

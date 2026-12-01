/* sfx.h - sound effect ids, shared by every app. hal_sound(id) plays one.
 * Add new ids at the end so existing numbers don't move. */
#ifndef SFX_H
#define SFX_H

enum {
  SFX_NONE = 0,
  /* Demon Tower */
  SFX_SHOTGUN, SFX_PUNCH, SFX_DOOR, SFX_SIGHT, SFX_FIREBALL, SFX_EXPLODE,
  SFX_PLAYER_PAIN, SFX_MONSTER_PAIN, SFX_MONSTER_DIE, SFX_PICKUP, SFX_SWITCH,
  SFX_BITE, SFX_PLAYER_DIE,
  /* shared / console */
  SFX_MENU,      /* cursor move */
  SFX_BLIP,      /* Pong paddle hit */
  SFX_BOOP,      /* Pong wall bounce */
  SFX_SCORE,     /* Pong point */
  SFX_BOOT,      /* console start-up chime */
  SFX_HOME,      /* back to the home screen */
  SFX_LAUNCH,    /* start an app */
  SFX_COUNT
};

#endif

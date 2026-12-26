/* Type $70: the bosses, and what they throw. docs/enemies2.md. Their master is type $6C (c/enemies2_bonus.c); its fields hold what a boss changes from
 * round to round, the start values stand in the master's script. */
#ifndef ENEMIES2_BOSS_H
#define ENEMIES2_BOSS_H
#include "enemies2_bonus.h"

#define BOSS_MASTER(o)  OBJ_OWNER(o)
enum { PALE = 0x838C, ITS_COLOURS = 0x836E };   /* palettes of a flying boss that was hit */

/* c/enemies2_boss.c */
void camera_to_kong(void);                      /* $B6FBBA: it leads away from CurObject when the Kong is far */
bool blink_ends(u16 o);                         /* $B6DA5B: OBJ_OWN7 frames; true in the last one */
u16 after_animation(void);                      /* X as $BE80E1 leaves it: the object, as a rule */
bool stay_in_arena(void);                       /* $B6E194: a step, then back to the nearer border if it is outside; true: it was */
/* the states */
void bee_boss(u16 o);                           /* c/enemies2_fly.c */
void bird_boss(u16 o);
void bird_nut(u16 o);
void king_boss(u16 o);                          /* c/enemies2_king.c */
void king_crown(u16 o);
void king_blinks(u16 o);
void king_ball(u16 o);
#endif

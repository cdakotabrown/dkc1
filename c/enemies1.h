/* Object types whose routine lies in the lower half of bank $B6: enemies, and things of the levels. docs/enemies1.md
 * Below: what the upper half (area enemies2) and other areas call. */
#ifndef ENEMIES1_H
#define ENEMIES1_H
#include "game.h"
#include "objects.h"
#include "loader.h"

/* c/enemies1_fly.c */
void fly_path(u16 o);                           /* $B6AAC9: OBJ_OWN1 = place in a list of points in bank $B6, OBJ_OWN2 = speed */

/* c/enemies1_make.c */
void be_solid(void);                            /* $B696D8: the Kong stands on it and does not get through it */

/* c/enemies1_shown.c: things that stand on the picture, not in the level */
u16  part_of_way(u16 way);                      /* $B68599: an eighth of the way, 8 at least */
void put_on_picture(u16 o);                     /* $B6C128: from its place in the level to the same place on the picture, 1/16 pixel */
u16  show_lives(void);                          /* $B6A816: the object LifeCounter, made if it is not there */
void win_life(void);                            /* $B6A85D */
void take_life(void);                           /* $B6A868: once, until the counter has shown it */
void show_life_lost(u16 back);                  /* $B6A87A: CurObject is this one afterwards */
#define LifeCounter     W16(0x1E25)             /* object of type $69, 0 none, $FFFF asked for: use the index with a sign (enemies1_shown.c) */
#define Lives           W16(0x0575)
#define LivesShown      W16(0x0577)

/* c/enemies1_thing.c */
bool in_open_pipe(void);                        /* $B6BB67: CurObject is at a place where the ground does not count */
bool on_slanted_rope(void);                     /* $B68000: the Kong is at the bent rope CurObject; its x there in OBJ_OWN5 */
void lamp_picture(void);                        /* $B6C06F: by GameFlags bit 8 and the level */

/* c/enemies1_colour.c: the palettes of the sprites while the light of a level changes */
void queue_palettes(void);                      /* $B6B0AC */
void let_palettes_go(void);                     /* $B6B0EA */
void hold_palettes(void);                       /* $B6B102 */
void hold_and_split_palettes(void);             /* $B6B127 */
void hold_and_compare_palettes(void);           /* $B6B33E */
#endif

/* Object types whose routine lies in the upper half of bank $B6: ways in and out, bonus rooms, bosses, the animals' rooms. docs/enemies2.md
 * Below: what other areas call. */
#ifndef ENEMIES2_H
#define ENEMIES2_H
#include "game.h"
#include "objects.h"

/* c/enemies2_help.c */
bool step_flame_list(void);                     /* $B6C3C5: the drum with a fire: its next pair of times; true: a new one has begun */
void stop_camera(void);                         /* $B6FCBA: and all objects wait */
bool in_gap_of_rope(u16 rope, u16 kong, bool otherwise);        /* $B6FCCA: OBJ_OWN6 of the rope; without a gap the answer is what the carry was */
void put_barrel_ahead(u16 barrel, u16 k);       /* $B6FCFA: thrown by Kong 0 or 2 (only the first one's): over the Kong's place, out of the ceiling */
void shorten_way(void);                         /* $B6FD8A: if CurObject's OBJ_OWN3 says so, the second Kong comes from nearer */
void shoot_kong(void);                          /* $B6F42C, far $B6F428: the one who is played, with the speed of CurObject */
#endif

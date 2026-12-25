/* What the Kongs call from other areas and has no C function of its own there */
#ifndef PLAYER_EXT_H
#define PLAYER_EXT_H
#include "game.h"
#include "enemies1.h"
#include "ground.h"
#include "objects.h"
#include "player.h"
#include "things.h"

/* the names these had while the C was in player_move.c; c/things_move.c uses them */
static inline u16 ground_at_object(u16 o)       { return ground_below_object(o); }
static inline u16 ground_at(u16 x, u16 o)       { return ground_below(x, o); }

static inline void leave_level(void)            { original(0xB884B6, RTL); }

/* the object of the Kong who is played, $809BAA (levelrun) */
static inline u16 played_kong(void) { ASSUME(ActiveKong < 3); original(0x809BAA, RTL); return cpu.y; }        /* 0, 1 or 2: set at the start of a game, then changed with ^ 3 */
/* lose_life() and leave_level() never come back: a new screen begins with a new stack, and nothing behind the call is run. All memory is written before */
static inline void lose_life(void)              { original(0x80812F, RTL); }
static inline void show_lost_life(void)         { show_life_lost(CurObject); }
#endif

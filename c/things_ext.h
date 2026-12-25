/* Routines of other areas that the things call, still the original's. Each goes when its area has published a C function in a header. */
#ifndef THINGS_EXT_H
#define THINGS_EXT_H
#include "game.h"
#include "things.h"
#include "player.h"
#include "objects.h"
#include "ground.h"
#include "enemies1.h"
#include "enemies2.h"

/* $809BAA (levelrun): which_kong(), where its carry (as it was when ActiveKong is 0) and what it leaves in A count */
static inline u16 kong_registers(void)
{
    ASSUME(ActiveKong <= 2);            /* as which_kong(): all that write it set 1 or 2, turn one into the other, or put back what was saved ($B89406) */
    original(0x809BAA, RTL);
    return cpu.y;
}
/* LifeCounter is 0 (none: the words of slot 0 are written then), a slot, or $FFFF: asked for at a hundred bananas ($80A380) until $B8B62F makes it, later in the
 * same frame. With $FFFF the original's index runs over into the next bank, to the word one byte before slot 0; that is the same memory unless the bank is the last one with it. */
static inline u16 counter_of_lives(void) { ASSUME(IS_OBJECT(LifeCounter) || (LifeCounter == 0xFFFF && ((cpu.db + 1) & 0x7F) < 0x40)); return LifeCounter; }
/* $B6A85D (enemies1) */
static inline void one_more_life(void) { counter_of_lives(); win_life(); }
/* $BCBCC1 (loader): back into the list when it is far from the camera */
static inline void park_if_far_from_camera(void) { original(0xBCBCC1, RTL); }
/* $BCBCB2 (loader) */
static inline void park_if_far(void) { original(0xBCBCB2, RTL); }
/* $BBA66A (loader): the next object that touches the box asked about with touches_object_box() */
static inline bool find_next_touching(u16 box) { cpu.y = box; original(0xBBA66A, RTL); return cpu.c; }
/* $BFA27F (player): OtherObject lets go of what he carries */
static inline void let_go_of_carried(void) { original(0xBFA27F, RTL); }
#endif

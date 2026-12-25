/* What the files c/enemies1_*.c share; also of use to the upper half of the bank (area enemies2). */
#ifndef ENEMIES1_OWN_H
#define ENEMIES1_OWN_H
#include "enemies1.h"
#include "player.h"
#include "things.h"
#ifndef IS_OBJECT
#define IS_OBJECT(o) ((o) < 0x34 && (o) % 2 == 0)       /* the offset of one of the 26 objects */
#endif

/* ---- the original's routines that other areas have not published yet ---- */
static inline u16  kong_now(void)               { ASSUME(ActiveKong < 3); original(0x809BAA, RTL); return cpu.y; }      /* levelrun: the one who is played, 2 or 4. ActiveKong: 1 or 2, changed with ^ 3; 0 before a game */
/* things: $BFC5A5-$BFFDC7 */
static inline bool was_hit(void)                { original(0xBFC722, RTL); return cpu.c; }              /* message 1 or $20; with sound_of_defeat */
static inline void hurt_kong(void)              { original(0xBFC75C, RTL); }                            /* a Kong that touches it, unless it rolls */
static inline void hurt_kong_always(void)       { original(0xBFC747, RTL); }
static inline void fall_and_walk(void)          { original(0xBFFBAE, RTL); }               /* gravity, then with the ground; also OBJ_OWN4 */
static inline void walk(void)                   { original(0xBFFBE0, RTL); }               /* with the ground */

/* ---- small words for what stands all over these routines ---- */
#define COUNT_DOWN(field) (--(field) & 0x8000)  /* true when it has run out */
static inline bool flipped(u16 o)               { return OBJ_ATTR(o) & FLIP_X; }
static inline u16  ahead(u16 o, u16 speed)      { return flipped(o) ? -speed : speed; }                 /* to where it looks */
static inline void look_to(u16 o, u16 way)      { OBJ_ATTR(o) = (OBJ_ATTR(o) & ~FLIP_X) | (way & 0x8000 ? FLIP_X : 0); }
static inline void own_bank(void)               { cpu.db = 0xB6; }                                      /* phk, plb */
static inline u16  word(u16 at)                 { return rom16(0xB60000 | at); }                        /* lists and tables of this bank */
static inline u8   byte(u16 at)                 { return rom8(0xB60000 | at); }

/* a type's routine: whose turn it is, and a state that its table has */
#define TYPE_ROUTINE(o, states) ASSUME(IS_OBJECT(o) && (o) != 0 && OBJ_STATE(o) < (states))
#endif

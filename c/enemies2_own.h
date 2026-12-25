/* What the files c/enemies2_*.c share. */
#ifndef ENEMIES2_OWN_H
#define ENEMIES2_OWN_H
#include "enemies2.h"
#include "enemies1_own.h"
#include "levelrun.h"

#define IS_KONG(o) ((o) == 2 || (o) == 4)
#define ReturnLevel     W16(0x0565)             /* from a bonus room back to here */
#define KONG_GOES_TO(k) W16(0x1705 + (k))       /* the room or level behind the exit that this Kong takes */
#define LEVEL_FLAGS(l)  mem16(0x81D102 + (u16)(2 * (l)))        /* LF_... of any level. Read as the CPU does: a number from $177F on reaches bank $82, which is no ROM there */
#define ScreenDark      W16(0x051A)             /* Brightness and FadeStep */
enum { DARKER = 0x820F };                       /* ... from full light down, one step in two frames */

/* the one who is played, in a routine that also keeps its number in $76. ActiveKong is 1 or 2 while a level runs (mark_level counts on it, too) */
static inline u16 played_kong(void) { ASSUME(ActiveKong == 1 || ActiveKong == 2); return which_kong(); }
static inline u16 distance(u16 a, u16 b) { return magnitude(a - b); }
static inline void two_effects(void) { effect_voice_5(0x0A); effect_voice_6(0x0B); }    /* $BFFB50 */
#endif

/* The animals that a Kong can ride: types $09-$0C. While one is ridden the Kong's own states move both (bank $BF, c/player_*.c). docs/things.md, "Animals" */
#include "things.h"
#include "player.h"
#include "levelrun.h"
#include "things_ext.h"

#define AnimalKind      W16(0x0516)
enum { SWIMMER = 0x0C };                /* OBJ_TYPE of the one in water */
enum { STANDS, RIDDEN, RUNS, SWIMS_ON_SPOT, SWUM, NOTHING, SWIMS_AWAY, IN_BOX };        /* OBJ_STATE; $0C uses 3, 4 and 6 */
enum { LET_GO = 8, LOST = 0x10 };       /* OBJ_MESSAGE */
enum { OTHER_PALETTE = 0x4000 };        /* OBJ_FLAGS: OBJ_KEPT_ATTR has its own */
enum { PALETTE = 0x0E00 };              /* bits of OBJ_ATTR */

static u16 here(void) { ASSUME(IS_OBJECT(CurObject)); return CurObject; }

/* $BFC97F: nobody rides it */
static bool take_message_free(void)
{
    u16 o = CurObject, message = OBJ_MESSAGE(o);
    if (message == 0) return false;
    OBJ_MESSAGE(o) = 0;
    if (message != LET_GO) return false;
    OBJ_STATE(o) = RIDDEN;
    OBJ_SPEED_Y(o) = 0;
    OBJ_ANIM_SPEED(o) = 0;
    return true;
}
/* $BFC9A0 */
static bool take_message_ridden(void)
{
    u16 o = CurObject, message = OBJ_MESSAGE(o);
    bool swimmer = OBJ_TYPE(o) == SWIMMER;
    if (message == 0) return false;
    OBJ_MESSAGE(o) = 0;
    if (message == LOST) {
        OBJ_STATE(o) = swimmer ? SWIMS_AWAY : RUNS;
        OBJ_CONTACT(o) = 8;
        start_animation_of_animal(0xF7);
        return true;
    }
    if (message != LET_GO) return false;
    OBJ_STATE(o) = swimmer ? SWIMS_ON_SPOT : STANDS;
    OBJ_CONTACT(o) = 8;
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = 0;
    OBJ_SPEED_Y(o) = 0;
    start_animation_of_animal(0xF3);
    return true;
}

/* $BFCB19: its own palette again as soon as its picture is there */
static void take_back_palette(void)
{
    u16 o = CurObject;
    if (!(OBJ_FLAGS(o) & OTHER_PALETTE) || OBJ_PICTURE(o) != OBJ_LOADED(o)) return;
    OBJ_FLAGS(o) &= ~OTHER_PALETTE;
    OBJ_ATTR(o) = OBJ_KEPT_ATTR(o);
}

/* $BFCB53: $200 pixels from the Kong it is gone for good */
static bool left_behind(void)
{
    u16 away = OBJ_X(which_kong()) - OBJ_X(CurObject);
    if (negative(away)) away = -away;
    if (below(away, 0x0200)) return false;
    remove_object();
    return true;
}
/* $BFCC72: out of the picture for $12C frames together */
static bool out_for_long(void)
{
    u16 o = CurObject;
    if (out_of_picture()) return negative(--OBJ_OWN5(o));
    OBJ_OWN5(o) = 0x012C;
    return false;
}

static void turn_at_wall(u16 speed)
{
    u16 o = CurObject;
    if (!(OBJ_TOUCHES(o) & 2)) return;
    OBJ_ATTR(o) ^= FLIP_X;
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = OBJ_ATTR(o) & FLIP_X ? -speed : speed;
}
static void walk(void) { fall(CurObject); approach_x_smooth(); take_touches(); move_with_ground(); step_animation(); }
static void swim(void) { take_touches(); swim_with_ground(); step_animation(); }

/* $BFCC9D: a Kong touches the swimmer and sits on it. The two change palettes */
static bool mount_swimmer(void)
{
    u16 o = CurObject;
    place_picture_box();
    if (!touches_played_kong(1)) return false;
    u16 kong = OtherObject;
    ASSUME(kong == 2 || kong == 4);
    if (negative(OBJ_MESSAGE(kong))) return false;
    u16 k = CurKong = kong - 2;
    if (KONG_ANIMAL(k) || KONG_ANIM(k) == 0x65) return false;
    KONG_ANIMAL(k) = o;
    AnimalKind = OBJ_TYPE(o);
    OBJ_STATE(o) = SWUM;
    OBJ_OWN1(o) = kong;
    OBJ_MESSAGE(kong) = 0x8008;
    OBJ_STATE(kong) = ST_SWORDFISH;
    OBJ_CONTACT(kong) = 0xC3;
    OBJ_OWN2(o) = OBJ_OWN3(o) = 0;
    OBJ_LAYER(kong) = 0xDC;
    OBJ_LAYER(o) = 0xE4;
    OBJ_X(kong) = OBJ_X(o);
    OBJ_Y(kong) = OBJ_Y(o);
    u16 attr = W16(0x0076) = OBJ_ATTR(o);
    OBJ_KEPT_ATTR(o) = (attr & ~PALETTE) | (OBJ_ATTR(kong) & PALETTE);
    OBJ_FLAGS(o) |= OTHER_PALETTE;
    OBJ_ATTR(kong) = (OBJ_ATTR(kong) & ~PALETTE) | (attr & PALETTE);
    CurObject = kong;
    start_rider_animation(0x32);
    CurObject = o;
    return true;
}

static void run_animal(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 8);                           /* table $BFCB43 */
    switch (OBJ_STATE(o)) {
    case STANDS:
    case RUNS: {
        bool runs = OBJ_STATE(o) == RUNS;
        if (take_message_free()) { step_animation(); return; }
        if (left_behind()) return;
        if (runs) turn_at_wall(0x0400);
        walk();
        return;
    }
    case RIDDEN:
    case SWUM:
        take_back_palette();
        if (!take_message_ridden()) stay_with_owner();
        step_animation();
        return;
    case SWIMS_ON_SPOT: {
        enum { BOBBING = 0xBFCC8D };                    /* 16 bytes: speeds in 256ths */
        if (mount_swimmer()) return;
        cpu.db = 0xBF;
        OBJ_SPEED_Y(o) = rom8(BOBBING + (FrameCount & 1 ? 1 : FrameCount >> 1 & 0x0F)) << 8;          /* quirk: entry 1 in every odd frame */
        swim();
        return;
    }
    case NOTHING: return;
    case SWIMS_AWAY:
        if (mount_swimmer()) return;
        if (out_for_long()) { remove_object(); return; }
        turn_at_wall(0x0200);
        swim();
        return;
    case IN_BOX:                                        /* waits at place 0, 0 for its message */
        take_back_palette();
        if (!take_message_ridden()) OBJ_X(o) = OBJ_Y(o) = 0;
        step_animation();
        return;
    }
}
NATIVE(0xBFCB38, run_animal, RTL, 0) { run_animal(); }

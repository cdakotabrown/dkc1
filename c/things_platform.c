/* Things to stand on: types $39, $3D and $47. docs/things.md, "Platforms" */
#include "things.h"
#include "player.h"
#include "levelrun.h"
#include "ground.h"
#include "things_ext.h"

#define PlatformBelow   W8(0x1AFB)      /* the object on which the Kong stands */
enum { ON_PLATFORM = 8 };               /* GameFlags */
enum { STOOD_ON = 0x8000, STOOD_BEFORE = 0x4000, STOOD_LONG = 0x2000 };         /* OBJ_FLAGS of the platform: in this frame, the last one, the one before */

static u16 here(void) { ASSUME(IS_OBJECT(CurObject)); return CurObject; }
static bool is_kong(u16 o) { return o < 5; }
static void count_wait(void) { if (OBJ_SMOOTHING(CurObject)) OBJ_SMOOTHING(CurObject)--; }      /* $BFEBC4: frames in which no Kong is lifted */

/* $BFEBCF: OtherObject is lifted onto the platform if it comes from above and is less than 16 pixels deep in it */
static bool lift_rider(void)
{
    u16 o = CurObject, rider = OtherObject;
    ASSUME(IS_OBJECT(rider));
    if (!negative(OBJ_SPEED_Y(rider)) || (is_kong(rider) && OBJ_SMOOTHING(o))) return false;
    u16 deep = W16(0x00A8) - W16(0x00B4);
    if (deep >= 0x10) return false;
    OBJ_Y(rider) += deep;
    u16 speed = OBJ_SPEED_Y(o);
    if (is_kong(rider) && negative(speed - 1)) {        /* it stands or goes down, and he with it */
        OBJ_SPEED_Y(rider) = speed - 0x0300;
        if (OBJ_SPEED_Y(rider) & OBJ_SPEED_X(o))        /* quirk: "does it move sideways" is asked with the bits of the other speed */
            CamAhead = negative(OBJ_SPEED_X(o)) ? -0x60 : 0x60;
    } else OBJ_SPEED_Y(rider) = 0xFF00;
    OBJ_GROUND_GAP(rider) = 0;
    OBJ_TOUCHES(rider) |= 0x10;
    if (is_kong(rider) && !negative(OBJ_FLAGS(rider))) {
        GameFlags |= ON_PLATFORM;
        OBJ_FLAGS(o) |= STOOD_ON;
        PlatformBelow = o;
    }
    return true;
}

/* $BFEC59: all that stand on it move sideways with it, $7A pixels */
static void carry_riders(void)
{
    count_wait();
    place_picture_box();
    if (!touches_object_box(0x40, FEET_BOX)) return;
    do {
        if (!lift_rider()) continue;
        u16 rider = OtherObject;
        OBJ_X(rider) += W16(0x007A);
        if (OBJ_STAGE(rider) == 1 && !is_kong(rider)) OBJ_OWN1(rider) += W16(0x007A);  /* also the middle of its walk */
    } while (find_next_touching(FEET_BOX));
}

/* $BFEB23 */
void move_with_riders(void)
{
    u16 o = CurObject, from = OBJ_X(o);
    move_by_number(OBJ_STAGE(o));
    W16(0x004C) = from;
    W16(0x007A) = OBJ_X(o) - from;
    OBJ_X(o) = from;                                    /* the riders are looked for where it was */
    carry_riders();
    OBJ_X(o) += W16(0x007A);
}
NATIVE(0xBFEB23, move_with_riders, RTS, X) { here(); move_with_riders(); cpu.x = CurObject; }
NATIVE(0xBFEB1F, move_with_riders_far, RTL, X) { here(); move_with_riders(); cpu.x = CurObject; }

/* $BFEBA1: it does not move */
static bool lift_riders(void)
{
    count_wait();
    place_picture_box();
    if (!touches_object_box(0x40, FEET_BOX)) return false;
    do lift_rider(); while (find_next_touching(FEET_BOX));
    return true;
}

/* $BFEAF0, $BFEB0A: a Kong who has just left it is not lifted for 6 frames */
static void remember_riders(void)
{
    u16 o = CurObject, flags = W16(0x004C) = OBJ_FLAGS(o);
    OBJ_FLAGS(o) = (flags & 0x1FFF) | (flags >> 1 & (STOOD_BEFORE | STOOD_LONG));
}
static void look_who_left(void)
{
    u16 o = CurObject;
    if ((OBJ_FLAGS(o) & 0xE000) == STOOD_LONG) OBJ_SMOOTHING(o) = 6;
}

static void run_platform(void)
{
    enum { ONLY_THERE, STANDS, MOVES, WAITS_FOR_KONG, GOES };
    u16 o = here();
    step_animation();
    ASSUME(OBJ_STATE(o) < 5);                           /* table $BFEAA2 */
    switch (OBJ_STATE(o)) {
    case ONLY_THERE: put_back_if_out(); return;
    case STANDS: if (!lift_riders()) put_back_if_out(); return;
    case MOVES: move_with_riders(); put_back_if_far_out(); return;
    case WAITS_FOR_KONG:                                /* the first time that he stands on it changes OBJ_STEP of its movement */
        remember_riders();
        move_with_riders();
        look_who_left();
        if (!(OBJ_FLAGS(o) & STOOD_ON)) { put_back_if_far_out(); return; }
        OBJ_STEP(o) = 5;
        OBJ_STATE(o)++;
        return;
    case GOES:
        remember_riders();
        move_with_riders();
        look_who_left();
        put_back_if_far_out();
        return;
    }
}
NATIVE(0xBFEA94, run_platform, RTL, 0) { run_platform(); }

/* ---- types $3D, $47: made one after the other, cross the picture up or down. The Kong is not pushed into the ground ---- */
static void lift_kong_above_ground(void)                /* $BFEB50 */
{
    u16 o = CurObject;
    count_wait();
    place_picture_box();
    if (!touches_played_kong_box(0x40, FEET_BOX)) return;
    u16 kong = OtherObject;
    ASSUME(kong == 2 || kong == 4);
    OBJ_LAST_X(0) = OBJ_X(kong);
    OBJ_LAST_Y(0) = OBJ_Y(kong);
    lift_rider();
    CurObject = kong;
    u16 ground = W16(0x004C) = ground_below_object(kong);
    CurObject = o;
    if (negative(ground) || ground < OBJ_Y(kong)) return;
    OBJ_X(kong) = OBJ_LAST_X(0);
    OBJ_Y(kong) = OBJ_LAST_Y(0);
}
static void run_passing_platform(void)
{
    u16 o = here();
    step_both();
    if (below(OBJ_Y(o), 0x01C0)) lift_kong_above_ground();
    remove_sharing_if_flown_out();
}
NATIVE(0xBFEA80, run_passing_platform, RTL, 0) { run_passing_platform(); }

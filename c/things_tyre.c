/* Tyres: types $1B, $1C, $1F (fixed) and $1D, $1E (can be pushed). docs/things.md, "Tyres" */
#include "things.h"
#include "player.h"
#include "things_ext.h"

enum { THROWS = 0x1C, PUSHED = 0x1D, PUSHED_1E = 0x1E, QUIET = 0x1F };  /* OBJ_TYPE; $1B: the usual one */
enum { ANIM_THROWS = 0x0116, ANIM_PRESSED = 0x0118, ANIM_ROLLS = 0x011A };
enum { THROWN_BY_TYRE = 0x80 };         /* OBJ_MESSAGE of the Kong */

static u16 here(void) { ASSUME(IS_OBJECT(CurObject)); return CurObject; }
static u16 depth(void) { return W16(0x00A8) - W16(0x00B4); }            /* top of the own box, bottom of the Kong's: how deep he is in it */
static bool comes_down(u16 o) { return negative(OBJ_SPEED_Y(o)); }

/* $BFDCCD: places in the rooms of level 7 (look 1) where the Kong is not lifted, because something is above them, probably */
static bool too_low_there(void)
{
    enum { PLACES = 0xBFDD12 };         /* y, x from, x to; a negative y ends it */
    cpu.db = 0xBF;
    if (LevelLook != 1 || (u8)level_of_room(LevelNumber) != 7) return false;
    u16 kong = OtherObject;
    for (u32 p = PLACES;; p += 6) {
        if (!below(OBJ_X(kong), rom16(p + 2)) && below(OBJ_X(kong), rom16(p + 4))) return !below(OBJ_Y(kong), rom16(p));
        if (negative(rom16(p + 6))) return false;
    }
}

/* $BFDC89: the Kong stands on top of it */
static void lift_kong(void)
{
    if (too_low_there()) return;
    u16 kong = OtherObject;
    ASSUME(kong == 2 || kong == 4);
    OBJ_Y(kong) += depth();
    OBJ_SPEED_Y(kong) = 0xF800;
    OBJ_GROUND_GAP(kong) = 0;
    OBJ_TOUCHES(kong) |= 0x10;
    KONG_TYRE(kong - 2) |= 1;
}

/* ---- types $1B, $1C, $1F ---- */
static void throw_down(u16 kong)                        /* it hangs upside down */
{
    if (comes_down(kong)) return;
    OBJ_SPEED_Y(kong) = -OBJ_SPEED_Y(kong);
    start_animation(ANIM_THROWS);
    effect_voice_6(1);
}
static void throw_up(u16 kong)                          /* by itself; higher when B was pressed in the last $28 frames */
{
    if (!comes_down(kong)) return;
    lift_kong();
    W16(0x0076) = 0;
    u16 since = FrameCount - KONG_B_PRESSED(kong - 2);
    if (!negative(since) && since < 0x28) W16(0x0076) = 0x0300;
    OBJ_SPEED_Y(kong) = 0x0600 + W16(0x0076);
    OBJ_MESSAGE(kong) = THROWN_BY_TYRE;
    start_animation(ANIM_THROWS);
    effect_voice_6(1);
}
static void touch_fixed_tyre(void)
{
    u16 o = CurObject, kong = OtherObject;
    ASSUME(kong == 2 || kong == 4);
    if (OBJ_ATTR(o) & FLIP_Y) { throw_down(kong); return; }
    if (OBJ_TYPE(o) == THROWS) { throw_up(kong); return; }
    if (!comes_down(kong)) return;
    if ((OBJ_TOUCHES(kong) & 0x0101) != 0x0101 && !below(depth(), 0x10)) return;
    if (!below(OBJ_GROUND_GAP(kong), 0xFFD0)) GameFlags &= ~8;
    lift_kong();
    OBJ_STATE(o) = 1;
    start_animation(OBJ_TYPE(o) == QUIET ? ANIM_PRESSED : ANIM_THROWS);
}
static void run_fixed_tyre(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 3);                           /* table $BFDD37 */
    switch (OBJ_STATE(o)) {
    case 0:
        if (stands_on()) { touch_fixed_tyre(); return; }
        step_animation();
        put_back_if_out();
        return;
    case 1:                                             /* pressed down; its animation goes on to another state */
        step_animation();
        if (stands_on() && comes_down(OtherObject)) lift_kong();
        return;
    case 2:                                             /* OBJ_OWN1 frames until it can be used again */
        step_animation();
        if (--OBJ_OWN1(o) == 0) OBJ_STATE(o) = 0;
        return;
    }
}
NATIVE(0xBFDD2C, run_fixed_tyre, RTL, 0) { run_fixed_tyre(); }

/* ---- types $1D, $1E ---- */
/* $BFDF01: a Kong who walks against it faster than it rolls gives it one and a half times his speed */
static void push_tyre(u16 kong)
{
    u16 o = CurObject, speed = OBJ_SPEED_X(kong);
    if (below(OBJ_X(o), OBJ_X(kong))) {
        if (!negative(speed) || !below(speed, OBJ_SPEED_X(o))) return;
    } else if (negative(speed) || below(speed, OBJ_SPEED_X(o))) return;
    OBJ_SPEED_X(o) = speed + (u16)((s16)speed >> 1);
    OBJ_WANTED_X(o) = 0;
    OBJ_STATE(o) = 3;
    if (OBJ_ANIM_NUMBER(o) != ANIM_ROLLS) start_simple_animation(ANIM_ROLLS);
}
static void touch_tyre(void)
{
    u16 o = CurObject, kong = OtherObject;
    ASSUME(kong == 2 || kong == 4);
    if (!comes_down(kong)) return;
    u16 which = OBJ_TYPE(o) == PUSHED_1E ? 0x0101 : 0x1101;             /* $1D: not while it stands on something that moves */
    if ((OBJ_TOUCHES(kong) & which) == 0x0101) { push_tyre(kong); return; }
    if (!below(depth(), 0x12)) return;
    lift_kong();
    OBJ_STATE(o) = 1;
    OBJ_SPEED_X(o) = 0;
    start_animation(ANIM_PRESSED);
}
static void roll(void)
{
    u16 o = CurObject;
    fall(o);
    approach_x((OBJ_TOUCHES(o) & 0x1101) == 0x1101 ? 0 : 2, o);
    take_touches();
    move_with_ground();
    slope_pushes();
    if (OBJ_ANIM_NUMBER(o) != ANIM_ROLLS) step_animation();
    else {                                              /* turns as fast as it rolls, but at least half as fast as usual */
        u16 speed = OBJ_ANIM_SPEED(o) = OBJ_SPEED_X(o);
        if (speed == 0) { park_if_far_from_camera(); return; }
        if (!negative(speed) && speed < 0x80) OBJ_ANIM_SPEED(o) = 0x80;
        else if (speed >= 0xFF80) OBJ_ANIM_SPEED(o) = 0xFF80;
        step_simple_animation();
    }
    park_if_far_from_camera();
}
/* ---- tyres that move by a number (OBJ_STAGE): state 4 of $1D, and type $21. No list and no code makes one (docs/things.md, "Not reached") ---- */
#define MiddleY         W16(0x1B09)     /* of what the two boxes share (find_middle_y) */
/* turns as fast as it rises or falls, but at least 5/8 as fast as usual */
static void turn_by_speed_y(u16 o)
{
    u16 speed = OBJ_SPEED_Y(o);
    if (negative(speed)) speed = -speed;
    OBJ_ANIM_SPEED(o) = below(speed, 0xA0) ? 0xA0 : speed;
}
static u16 middle_of_tyre(void) { return ((u16)(W16(0x00A8) - W16(0x00AC)) >> 1) + W16(0x00AC); }
/* The Kong was moved; true: he is in the ground now. $78: how deep */
static bool now_in_ground(u16 kong)
{
    u16 o = CurObject;
    CurObject = kong;
    W16(0x0078) = ground_below_object(kong) - OBJ_Y(kong) - 1;
    CurObject = o;
    return !negative(W16(0x0078));
}
/* $BFE04B: a Kong who comes down on its upper half is thrown up, with $FA00 */
static void throw_from_moving_tyre(void)
{
    u16 o = CurObject, kong = OtherObject;
    find_middle_y();
    ASSUME(kong == 2 || kong == 4);                     /* found by stands_on() */
    u16 was = W16(0x0076) = OBJ_Y(kong);
    if (!below(middle_of_tyre(), MiddleY) || !comes_down(kong) || !below(depth(), 0x10)) return;
    OBJ_Y(kong) += depth();
    bool in_ground = now_in_ground(kong);
    OBJ_SPEED_Y(kong) = 0xFA00;
    OBJ_TOUCHES(kong) |= 0x10;
    if (in_ground) OBJ_Y(kong) = was;
    if (OBJ_ANIM_NUMBER(o) != ANIM_PRESSED) start_animation(ANIM_PRESSED);
    GameFlags |= GF_CAMERA_UP;
}
static void move_and_throw(u16 o)                       /* state 4 of $1D, $BFE016 */
{
    move_by_number(OBJ_STAGE(o));
    if (OBJ_ANIM_NUMBER(o) == 0x0119) turn_by_speed_y(o);
    step_animation();
    if (stands_on()) throw_from_moving_tyre();
    else park_if_far_from_camera();
}
static void run_tyre(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 5);                           /* table $BFDEC6 */
    switch (OBJ_STATE(o)) {
    case 1:
        if (stands_on() && comes_down(OtherObject)) lift_kong();
        break;
    case 2:
        if (--OBJ_OWN1(o) == 0) OBJ_STATE(o) = 3;
        break;
    case 4: move_and_throw(o); return;                  /* only in script $AA7F, which no list and no code names */
    default:
        if (stands_on()) touch_tyre();
        break;
    }
    roll();
}
NATIVE(0xBFDEBB, run_tyre, RTL, 0) { run_tyre(); }

/* ---- type $21: it only pushes the Kong out: upwards from its upper half, downwards from the lower one when he is in the air. No script has this type ---- */
/* $BFDE60 */
static void push_kong_out(void)
{
    u16 kong = OtherObject;
    find_middle_y();
    ASSUME(kong == 2 || kong == 4);                     /* found by stands_on() */
    u16 was = W16(0x0076) = OBJ_Y(kong);
    if (below(middle_of_tyre(), MiddleY)) OBJ_Y(kong) += depth();
    else {
        u16 gap = OBJ_GROUND_GAP(kong);
        if (!negative(gap) || !below(gap, 0xFFFA)) return;      /* he stands, or nearly */
        OBJ_Y(kong) += W16(0x00AC) - W16(0x00B0);               /* its lower edge, his upper one */
    }
    if (now_in_ground(kong)) OBJ_Y(kong) = was;
}
NATIVE(0xBFDE60, push_kong_out, RTS, 0) { if (stands_on()) push_kong_out(); }
static void run_moving_tyre(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) == 0);                          /* table $BFDE36 has one entry; the routine of the state follows it */
    move_by_number(OBJ_STAGE(o));
    turn_by_speed_y(o);
    step_animation();
    if (stands_on()) push_kong_out();
    put_back_if_far_out();
}
NATIVE(0xBFDE2B, run_moving_tyre, RTL, 0) { run_moving_tyre(); }

/* Types that move about in the levels: $65, $43, $2A and $2E, $68, $28 with its box $25, $71, $0D. docs/enemies2.md */
#include "enemies2_own.h"

static u16 signed_byte(u8 b) { return (u16)(s8)b; }
static bool park_if_far_32(void) { original(0xBCBCC8, RTL); return cpu.c; }     /* loader: 32 pixels outside of the range in which objects are made: back into the list */
static bool drop_if_far_32(void) { original(0xBCBCA8, RTL); return cpu.c; }     /* the same, but removed for good */

/* ---- type $65: where a barrel or a box has burst: small stars, OBJ_OWN1 of them, one in OBJ_OWN3 frames ------------------------------ */
static void type_65(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o));
    clear_slot_if_out();
    if (OBJ_TYPE(o) == 0 || --OBJ_OWN2(o) != 0) return;
    OBJ_OWN2(o) = OBJ_OWN3(o);
    if (!make_quiet(0x8FDF)) return;
    W16(0x4C) = (random_16() & 0x0F0F) - 0x0808;        /* two numbers from -8 to 7 (the borrow of the low one makes the high one -9 to 7) */
    OBJ_X(NewObject) = OBJ_X(o) + signed_byte(W8(0x4C));
    OBJ_Y(NewObject) = OBJ_Y(o) + signed_byte(W8(0x4D));
    if (--OBJ_OWN1(o) == 0) clear_slot();
}
NATIVE(0xB6C0D6, type_65, RTL, 0) { type_65(); }

/* ---- type $43: glides to the place OBJ_OWN1, OBJ_OWN2, stays a while, and flies away ----------------------------------------------- */
enum { GLIDES = 0x148, SITS_THEN_LEAVES = 0x149 };
static u16 shifted(u16 v, int by) { return (u16)((s16)v >> by); }
static bool within_4(u16 a, u16 b) { return (u16)(a - b + 4) < 8; }

static void type_43(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o));
    if (OBJ_ANIM_NUMBER(o) != SITS_THEN_LEAVES) {
        W16(0x4C) = shifted((OBJ_OWN2(o) - OBJ_Y(o)) * 4 - OBJ_SPEED_Y(o), 6);
        OBJ_SPEED_Y(o) += W16(0x4C);
        OBJ_SPEED_X(o) += shifted((OBJ_OWN1(o) - OBJ_X(o)) * 16 - OBJ_SPEED_X(o), 5);
        look_to(o, OBJ_SPEED_X(o));
        OBJ_Y(o) = OBJ_OWN3(o);                         /* the height without the flutter */
        step_both();
        OBJ_OWN3(o) = OBJ_Y(o);
        u16 flutter = FrameCount * 2 & 0xF;             /* 0 to 7 pixels up and down in 8 frames */
        OBJ_Y(o) += flutter & 8 ? flutter ^ 0xF : flutter;
        if (within_4(OBJ_X(o), OBJ_OWN1(o)) && within_4(OBJ_Y(o), OBJ_OWN2(o))) {
            start_animation(SITS_THEN_LEAVES);
            OBJ_OWN1(o) -= 0x40;                        /* the next goal: to the left */
            OBJ_OWN2(o) = 0x0210;                       /* a bug, probably: `clc` stands before it, but then the number is loaded and not added */
            OBJ_SPEED_X(o) = 0x0200;
            OBJ_SPEED_Y(o) = -0x0100;
        }
    }
    step_animation();
    put_back_if_out();
}
NATIVE(0xB6C15D, type_43, RTL, 0) { type_43(); }

/* ---- types $2A and $2E: pieces that fall ------------------------------------------------------------------------------------------ */
static void type_2a(void)
{
    enum { GRAVITY = 0x40, FASTEST = 0xF800 };
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o));
    u16 speed = OBJ_SPEED_Y(o) - GRAVITY;
    OBJ_SPEED_Y(o) = negative(speed) && speed < FASTEST ? FASTEST : speed;
    step_both();
    step_animation();
    remove_if_out();
}
NATIVE(0xB6C242, type_2a, RTL, 0) { type_2a(); }

/* ---- type $68: walks until the light of the mine changes (GameFlags bit 9), then stands still for good ------------------------------- */
static void type_68(void)
{
    enum { LIGHT = 0x0200, STOPS = 0x186 };
    u16 o = CurObject;
    TYPE_ROUTINE(o, 2);
    if (OBJ_STATE(o) == 0) {
        move_by_number(OBJ_STAGE(o));
        if (GameFlags & LIGHT) {
            OBJ_STATE(o) = 1;
            OBJ_PROOF(o) = 0;
            OBJ_CONTACT(o) &= 0x0040;
            start_animation(STOPS);
        } else {
            step_animation();
            hurt_unless_beaten();
        }
    } else {
        OBJ_SPEED_X(o) = 0;
        OBJ_SPEED_Y(o) = -0x0200;
        move_by_number(0x70);
        step_animation();
    }
    put_back_if_far_out();
}
NATIVE(0xB6C263, type_68, RTL, 0) { type_68(); }

/* ---- types $28 and $25: a drum with a fire. $28 is the fire, it makes $25, the drum below it; each has the other's number in OBJ_OWN1 -- */
#define PARTNER(o) OBJ_OWN1(o)

static void type_25(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 2);
    if (OBJ_STATE(o) == 0) {
        be_solid();
        u16 fire = PARTNER(o);
        ASSUME(IS_OBJECT(fire));                        /* written by $28 when it made this one */
        if (PARTNER(fire) != o || OBJ_TYPE(fire) != 0x28) remove_if_out();
    } else {                                            /* overturned */
        move_by_number(0x64);
        step_animation();
        remove_if_out();
    }
}
NATIVE(0xB6C2C9, type_25, RTL, 0) { type_25(); }

/* $B6C391: something thrown has hit the drum: it falls out of the picture, and the fire is out; true: the frame is over */
static bool drum_is_hit(void)
{
    enum { HIT_BY_THROWN = 0x20 };
    u16 drum = PARTNER(CurObject);
    ASSUME(IS_OBJECT(drum));                            /* written in state 0 */
    if (OBJ_MESSAGE(drum) != HIT_BY_THROWN) return false;
    OBJ_MESSAGE(drum) = 0;
    OBJ_CONTACT(drum) = 0;
    OBJ_STATE(drum) = 1;
    OBJ_SPEED_Y(drum) = 0x0600;
    OBJ_LAYER(drum) = 0x00F4;
    remove_object();
    return true;
}
NATIVE(0xB6C391, drum_is_hit, RTS, C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = drum_is_hit(); }

static void type_28(void)
{
    enum { BURNS = 0x18B, LANDED = 0x1101 };
    u16 o = CurObject;
    TYPE_ROUTINE(o, 2);
    if (OBJ_STATE(o) == 0) {
        if (!make_touchable(0x8933)) { put_back_if_out(); return; }
        OBJ_STATE(o)++;
        OBJ_OWN3(o) = 1;                                /* so that the list begins at once */
        step_flame_list();
        PARTNER(o) = NewObject;
        PARTNER(NewObject) = o;
        start_animation(BURNS);
        return;
    }
    if (drum_is_hit()) return;
    if (OBJ_PICTURE(o)) {                               /* burning */
        place_picture_box();
        if (touches_played_kong(0x01) && (OBJ_TOUCHES(OtherObject) & LANDED) == LANDED && negative(OBJ_SPEED_Y(OtherObject))) {
            strike_kong();                              /* he has just come down on it. Quirk: the fire's animation waits in this frame */
            return;
        }
    }
    step_animation();
    put_back_if_out();
    if (OBJ_TYPE(o) == 0) {                             /* the drum goes with it */
        CurObject = PARTNER(o);
        remove_object();
        CurObject = o;
    }
}
NATIVE(0xB6C304, type_28, RTL, 0) { type_28(); }

/* ---- type $71: waits until the Kong has come to a place, then goes its way ----------------------------------------------------------- */
#define FIRST_LIMIT(o)  OBJ_OWN2(o)     /* a place of the Kong; how to compare: bit 15 y instead of x, bit 0 he has to be before it instead of behind it */
#define FIRST_HOW(o)    OBJ_OWN3(o)
#define SECOND_LIMIT(o) OBJ_OWN4(o)     /* 0: none */
#define SECOND_HOW(o)   OBJ_OWN5(o)

static bool is_past(u16 kong, u16 limit, u16 how)
{
    u16 place = negative(how) ? OBJ_Y(kong) : OBJ_X(kong);
    return (place >= limit) != (how & 1);
}
/* $B6F584 */
static bool kong_has_come(u16 o)
{
    u16 kong = which_kong();
    return is_past(kong, FIRST_LIMIT(o), FIRST_HOW(o)) && (SECOND_LIMIT(o) == 0 || is_past(kong, SECOND_LIMIT(o), SECOND_HOW(o)));
}
NATIVE(0xB6F584, kong_has_come, RTS, C | X) { ASSUME(IS_OBJECT(cpu.x)); cpu.c = kong_has_come(cpu.x); }

/* $B6F4F4 */
static void hurt_and_sway(void)
{
    u16 o = CurObject;
    hurt_unless_beaten_in_box(0x11);
    SwayX = OBJ_X(o);
    SwayY = OBJ_Y(o);
}
NATIVE(0xB6F4F4, hurt_and_sway, RTS, X) { ASSUME(IS_OBJECT(CurObject)); hurt_and_sway(); cpu.x = CurObject; }

static void type_71(void)
{
    enum { WALKS, WAITS, COMES, GOES_ON, ONLY_ONE, NO_SWAY = 0xFE00 };
    u16 o = CurObject;
    TYPE_ROUTINE(o, 5);
    bool ended = OBJ_STATE(o) == GOES_ON;               /* asked here: the jump by the state decides how it ends ($B6F4D2 or $B6F4E5), whatever the animation does to the state after it */
    switch (OBJ_STATE(o)) {
    case WALKS:
        move_by_number(OBJ_STAGE(o));
        step_animation();
        break;
    case ONLY_ONE:                                      /* the others of its type go */
        for (u16 other = 6; other < 0x34; other += 2) {
            if (OBJ_TYPE(other) != 0x71 || other == o) continue;
            CurObject = other;
            remove_object();
            CurObject = o;
        }
        OBJ_STATE(o) = WAITS;
        /* fall through */
    case WAITS:
        step_animation();
        if (kong_has_come(o)) {
            OBJ_STATE(o)++;
            OBJ_OWN2(o) = 0;                            /* from now on the speed, OBJ_OWN1 the way of fly_path() */
        }
        break;
    case COMES: {
        step_both();
        step_animation();
        fly_path(o);
        u16 speed = (OBJ_OWN2(o) & 0x7FFF) >> 1;
        OBJ_ANIM_SPEED(o) = speed < 0x0100 ? 0x0100 : speed;
        if (OBJ_OWN1(o) == 0) OBJ_STATE(o)++;           /* the way is at its end */
        hurt_and_sway();
        return;
    }
    case GOES_ON: step_animation(); break;
    }
    hurt_and_sway();
    if (ended) drop_if_far_32(); else park_if_far_32();
    if (OBJ_TYPE(o) == 0) SwayX = NO_SWAY;
}
NATIVE(0xB6F4BE, type_71, RTL, 0) { type_71(); }

/* ---- type $0D: carries a light: stays 48 pixels above the Kong and 12 before it ------------------------------------------------------ */
static u16 towards(u16 way)                             /* a speed: 16 times the way, at most 8 pixels a frame */
{
    enum { FASTEST = 0x0800 };
    u16 speed = way * 16;
    if (negative(way)) return below(speed, -FASTEST) ? -FASTEST : speed;
    return below(speed, FASTEST) ? speed : FASTEST;
}
/* $B6F678, $B6F6AA: the goal is in $76, $78 */
static void aim_x(void) { OBJ_WANTED_X(CurObject) = towards(W16(0x76) - OBJ_X(CurObject)); }
static void aim_y(void) { OBJ_WANTED_Y(CurObject) = towards(W16(0x78) - OBJ_Y(CurObject)); }
NATIVE(0xB6F678, aim_x, RTS, X) { ASSUME(IS_OBJECT(CurObject)); aim_x(); cpu.x = CurObject; }
NATIVE(0xB6F6AA, aim_y, RTS, X) { ASSUME(IS_OBJECT(CurObject)); aim_y(); cpu.x = CurObject; }

/* $B6F635 */
static void aim_at_kong(void)
{
    u16 kong = which_kong();
    W16(0x76) = OBJ_X(kong) + (flipped(kong) ? 12 : -12);
    W16(0x78) = OBJ_Y(kong) + 0x30;
    u16 room = 0xE0 - (ScreenBottom - W16(0x78) - CameraY);     /* to the upper edge of the picture, probably */
    if (negative(room)) W16(0x78) -= room;
    aim_x();
    aim_y();
}
NATIVE(0xB6F635, aim_at_kong, RTS, X) { ASSUME(IS_OBJECT(CurObject)); aim_at_kong(); cpu.x = CurObject; }

/* $B6F608: 3/4 of the greater speed, 0x0160 at least */
static void flap(u16 o)
{
    u16 x = magnitude(OBJ_SPEED_X(o)), y = magnitude(OBJ_SPEED_Y(o));
    W16(0x4C) = x;
    W16(0x76) = (below(y, x) ? x : y) >> 1;
    u16 speed = W16(0x76) + (W16(0x76) >> 1);
    OBJ_ANIM_SPEED(o) = below(speed, 0x0160) ? 0x0160 : speed;
}
NATIVE(0xB6F608, flap, RTS, X) { ASSUME(IS_OBJECT(cpu.x)); flap(cpu.x); }

static void type_0d(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 3);
    switch (OBJ_STATE(o)) {
    case 0:
        SwayX = o;                                      /* here not a place: which object has the light */
        aim_at_kong();
        approach_x_plain(0);
        approach_y(0);
        step_both();
        if (!below(CameraX + 0x14, OBJ_X(o))) OBJ_X(o) = CameraX + 0x14;
        flap(o);
        step_animation();
        break;
    case 1: break;
    case 2:                                             /* begins in the middle of the picture */
        OBJ_X(o) = CameraX + 0x80;
        OBJ_STATE(o) = 0;
        break;
    }
}
NATIVE(0xB6F5B6, type_0d, RTL, 0) { type_0d(); }

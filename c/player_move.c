/* Speeds, gravity, and moving with and without the ground: used by the Kongs and by most other objects. $BFA8E3-$BFA8FC, $BFAC49-$BFAD92, $BFADA5-$BFAE36, $BFAF81-$BFB2C4. docs/player.md */
#include "player.h"
#include "player_ext.h"

static void check_object(u16 o) { ASSUME(o < 0x34 && o % 2 == 0); }     /* an offset in the arrays of objects */
static void check_kong(void) { check_object(CurObject); ASSUME(CurKong == 0 || CurKong == 2); }

/* $BFA8E3: a new frame: what was touched goes to the high byte, bits 4-7, which other objects set, become this frame's */
void take_touches(void)
{
    u16 o = CurObject;
    check_object(o);
    u16 old = OBJ_TOUCHES(o);
    W16(0x0076) = old << 8;
    OBJ_TOUCHES(o) = (old >> 4 & 0x000F) | old << 8;
}
NATIVE(0xBFA8E3, take_touches, RTS, X) { take_touches(); cpu.x = CurObject; }

/* ---- gravity ------------------------------------------------------------------------------------------------- */

/* adds to the speed; falls no faster than the limit. A speed that has turned round from the lowest number counts as rising. */
u16 fallen(u16 speed, u16 gravity, u16 limit)
{
    speed += gravity;
    return negative(speed) && speed < limit ? limit : speed;
}
void fall(u16 o) { check_object(o); OBJ_SPEED_Y(o) = fallen(OBJ_SPEED_Y(o), -0x70, -0x800); }
NATIVE(0xBFB174, fall, RTS, X) { fall(CurObject); cpu.x = CurObject; }

void fall_slowly(u16 o) { check_object(o); OBJ_SPEED_Y(o) = fallen(OBJ_SPEED_Y(o), -0x30, -0x800); }
NATIVE(0xBFB18B, fall_slowly, RTS, X) { fall_slowly(CurObject); cpu.x = CurObject; }

/* $BFAF97 has a value for each Kong; both are the same */
void fall_70(u16 o) { fall(o); }
NATIVE(0xBFAF97, fall_70, RTS, X | Y) { fall_70(cpu.x); }

/* $BFAF81 */
void fall_kong(void)
{
    check_kong();
    u16 gravity = KONG_FLAGS(CurKong) & KF_OWN_GRAVITY ? KONG_GRAVITY(CurKong) : -0x70;
    OBJ_SPEED_Y(CurObject) = fallen(OBJ_SPEED_Y(CurObject), gravity, -0x800);
}
NATIVE(0xBFAF81, fall_kong, RTS, X | Y) { fall_kong(); cpu.x = CurObject; cpu.y = CurKong; }

/* $BFAFB2: in water; with Down faster. ShowOnly (left from the makers) switches it off. */
void sink_kong(void)
{
    if (ShowOnly) return;
    check_kong();
    u16 limit = W16(0x004C) = KONG_HELD(CurKong) & DOWN ? -0x200 : -0x140;
    OBJ_SPEED_Y(CurObject) = fallen(OBJ_SPEED_Y(CurObject), -0x0C, limit);
}
NATIVE(0xBFAFB2, sink_kong, RTS, 0) { sink_kong(); }

/* ---- the speed goes to the wanted one ---------------------------------------------------------------------------- */

/* $BFB2B0-$BFB2C4: table of 9 routines at $BFB29E: how much of the difference is taken in one frame */
static u16 part_of(u16 difference, u16 number)
{
    static const u8 shift[8] = { 3, 4, 5, 6, 7, 8, 2, 1 };
    ASSUME(number <= 8);                                    /* the table ends there */
    if (number < 8) return difference >> shift[number];
    W16(0x004C) = difference >> 5;
    return (difference >> 6) + (difference >> 5);           /* 3/64 */
}
/* a difference too small for a step is taken at once */
static u16 nearer(u16 speed, u16 wanted, u16 aim, u16 number)
{
    u16 difference = wanted - speed;
    u16 part = part_of(negative(difference) ? -difference : difference, number);
    if (part == 0) return aim;
    return negative(difference) ? speed - part : speed + part;
}

/* $BFB1DA */
void approach_x(u16 number, u16 o)
{
    check_object(o);
    u16 wanted = OBJ_WANTED_X(o) + OBJ_PUSH_X(o);
    OBJ_SPEED_X(o) = nearer(OBJ_SPEED_X(o), wanted, wanted, number);
}
NATIVE(0xBFB1DA, approach_x, RTL, X | Y) { approach_x(cpu.a, cpu.y); cpu.x = 2 * cpu.a; }

void approach_x_smooth(void) { check_object(CurObject); approach_x(OBJ_SMOOTHING(CurObject), CurObject); }
NATIVE(0xBFB1D5, approach_x_smooth, RTL, X | Y) { approach_x_smooth(); cpu.y = CurObject; cpu.x = 2 * OBJ_SMOOTHING(CurObject); }

/* $BFB1A2: on ice a Kong is slow to change its speed, a bit less so when it runs */
void approach_x_kong(void)
{
    check_kong();
    u16 number = 0;
    if ((LevelLook == LOOK_ICE || LevelLook == LOOK_ICE_CAVE) && OBJ_TOUCHES(CurObject) & 1) number = KONG_FLAGS(CurKong) & KF_RUN ? 8 : 3;
    approach_x(number, CurObject);
}
NATIVE(0xBFB1A2, approach_x_kong, RTL, Y) { approach_x_kong(); cpu.y = CurObject; }

/* $BFB22E (jsr), $BFB216 (jsl). Gives the carry as the original leaves it, which a rope's states 2 and 3 go on with (docs/things.md, "The carry of a movement"):
 * that of the sum of speed and part ($BFB249, $BFB25D); with a part of 0 nothing follows the part's routine, so it is the last bit that its `lsr` shifted out,
 * and for number 8 the carry of its own sum ($BFB2B9), which is 0: the two halves are below $0800 and $0400. */
bool approach_y(u16 number)
{
    static const u8 shift[8] = { 3, 4, 5, 6, 7, 8, 2, 1 };      /* as in part_of() */
    u16 o = CurObject;
    check_object(o);
    u16 speed = OBJ_SPEED_Y(o), difference = OBJ_WANTED_Y(o) - speed;
    u16 size = negative(difference) ? -difference : difference, part = part_of(size, number);
    bool carry;
    if (part == 0) carry = number < 8 && size >> (shift[number] - 1) & 1;
    else carry = (u32)speed + (u16)(negative(difference) ? -part : part) > 0xFFFF;
    OBJ_SPEED_Y(o) = nearer(speed, OBJ_WANTED_Y(o), OBJ_WANTED_Y(o), number);
    return carry;
}
NATIVE(0xBFB22E, approach_y, RTS, Y | C) { cpu.c = approach_y(cpu.a); cpu.y = CurObject; }
NATIVE(0xBFB216, approach_y_far, RTL, Y | C) { cpu.c = approach_y(cpu.a); cpu.y = CurObject; }

/* $BFB268 (jsr), $BFB264 (jsl) */
void approach_x_plain(u16 number)
{
    u16 o = CurObject;
    check_object(o);
    OBJ_SPEED_X(o) = nearer(OBJ_SPEED_X(o), OBJ_WANTED_X(o), OBJ_WANTED_X(o), number);
}
NATIVE(0xBFB268, approach_x_plain, RTS, Y) { approach_x_plain(cpu.a); cpu.y = CurObject; }
NATIVE(0xBFB264, approach_x_plain_far, RTL, Y) { approach_x_plain(cpu.a); cpu.y = CurObject; }

/* ---- the place by the speed ------------------------------------------------------------------------------------
 * The same sum stands in the original in two spellings: with the whole pixels in $6C, or shifted by a byte at $20-$23 (left, down) or $24-$27 (right, up). */
static bool add_speed(u16 pixels, u16 fraction, u16 speed)      /* addresses of the place; the carry of the sum */
{
    u32 sum = W16(fraction) + (u32)(u16)(speed << 8);
    W16(fraction) = (u16)sum;
    sum = W16(pixels) + (u32)(u16)((s16)speed >> 8) + (sum >> 16);
    W16(pixels) = (u16)sum;
    return sum >> 16;
}
static bool add_speed_6c(u16 pixels, u16 fraction, u16 speed)
{
    W16(0x002C) = W16(pixels);                                  /* the old place; swim_with_ground() goes back to it */
    W16(0x006C) = (u16)((s16)speed >> 8);
    return add_speed(pixels, fraction, speed);
}
static bool step_by_c(u16 pixels, u16 fraction, u16 speed)     /* the carry of the sum of the whole pixels */
{
    ASSUME(W8(0x0020) == 0 && W8(0x0023) == 0xFF && W8(0x0024) == 0 && W8(0x0027) == 0);        /* written once, at power on ($808023) */
    W16(negative(speed) ? 0x0021 : 0x0025) = speed;
    return add_speed(pixels, fraction, speed);
}
void step_by(u16 pixels, u16 fraction, u16 speed) { step_by_c(pixels, fraction, speed); }
enum { X_ = 0x0B19, X_FRACTION = 0x0DB9, Y_ = 0x0BC1, Y_FRACTION = 0x0E21 };

/* $BFAFE4 (jsr), $BFAFE0 (jsl) */
bool step_x(void) { check_object(CurObject); return add_speed_6c(X_ + CurObject, X_FRACTION + CurObject, OBJ_SPEED_X(CurObject)); }
NATIVE(0xBFAFE4, step_x, RTS, X | C) { cpu.c = step_x(); cpu.x = CurObject; }
NATIVE(0xBFAFE0, step_x_far, RTL, X | C) { cpu.c = step_x(); cpu.x = CurObject; }

/* $BFB012 */
bool step_y(void) { check_object(CurObject); return add_speed_6c(Y_ + CurObject, Y_FRACTION + CurObject, OBJ_SPEED_Y(CurObject)); }
NATIVE(0xBFB012, step_y, RTS, X | C) { cpu.c = step_y(); cpu.x = CurObject; }

/* $BFB11A, $BFB147, $BFB0BE */
void step_x_of(u16 o) { check_object(o); step_by(X_ + o, X_FRACTION + o, OBJ_SPEED_X(o)); }
NATIVE(0xBFB11A, step_x_of, RTS, X) { step_x_of(cpu.x); }
void step_y_of(u16 o) { check_object(o); step_by(Y_ + o, Y_FRACTION + o, OBJ_SPEED_Y(o)); }
NATIVE(0xBFB147, step_y_of, RTS, X) { step_y_of(cpu.x); }
/* the carry: of the sum of the whole pixels in Y ($BFB100, $BFB114), the last thing the original does */
bool step_both(void) { u16 o = CurObject; step_x_of(o); check_object(o); return step_by_c(Y_ + o, Y_FRACTION + o, OBJ_SPEED_Y(o)); }
NATIVE(0xBFB0BE, step_both, RTS, X | C) { cpu.c = step_both(); cpu.x = CurObject; }

/* ---- with the ground ------------------------------------------------------------------------------------------- */
#define GroundShapeAbove W16(0x009E)            /* the shape of the place itself, before the ground was looked for below it */
static bool hangs_down(void) { return GroundShapeAbove & 0x20; }                /* ground seen from below: a ceiling */

/* $BFACFC: how deep the object is in the ground (0 = touches it, negative = free); from below without the 1 */
static u16 depth_in_ground(void)
{
    u16 o = CurObject;
    check_object(o);
    OBJ_GROUND_Y(o) = ground_below_object(o);
    if (hangs_down()) return OBJ_GROUND_GAP(o) = OBJ_Y(o) - OBJ_GROUND_Y(o);
    OBJ_GROUND_GAP(o) = OBJ_GROUND_Y(o) - OBJ_Y(o);
    return OBJ_GROUND_GAP(o) - 1;
}
NATIVE(0xBFACFC, depth_in_ground, RTS, A | X | N) { cpu.a = depth_in_ground(); cpu.x = CurObject; set_nz(cpu.a); }

/* one frame sideways in water: over small steps, stopped by higher ones */
static void swim_sideways(void)
{
    u16 o = CurObject;
    u16 depth = depth_in_ground();
    if (!negative(depth)) {                                         /* is in the ground already: out of it, or only through what can be passed */
        if (depth < 3) OBJ_Y(o) += depth + 1;
        else if (GroundShape & 0x40) step_x();
        return;
    }
    step_x();
    depth = depth_in_ground();
    if (negative(depth)) return;
    if (depth < 3) OBJ_Y(o) += hangs_down() ? -depth - 2 : depth + 1;
    else if (!(GroundShape & 0x20)) {
        OBJ_WANTED_X(o) = OBJ_SPEED_X(o) = 0;
        OBJ_X(o) = W16(0x002C);                                     /* where it was before step_x() */
        OBJ_TOUCHES(o) |= 2;
    }
}
static void swim_upwards_or_down(void)
{
    u16 o = CurObject;
    bool inside = !negative(depth_in_ground());
    if (inside || !negative(OBJ_SPEED_Y(o))) {
        step_y();
        if (inside) return;
        if (negative(depth_in_ground()) || GroundShape & 0x40) return;
        OBJ_Y(o) = W16(0x002C);                                     /* a ceiling */
        OBJ_SPEED_Y(o) = 0;
        return;
    }
    step_y();
    u16 ground = ground_below_object(o), gap = ground - OBJ_Y(o);
    if (hangs_down() ? negative(gap) : !negative(gap)) {            /* lands */
        OBJ_Y(o) = ground;
        OBJ_SPEED_Y(o) = 0;
        OBJ_GROUND_GAP(o) = 0;
        OBJ_TOUCHES(o) |= 1;
        return;
    }
    OBJ_GROUND_GAP(o) = gap;
    if ((OBJ_TOUCHES(o) & 0x0101) == 0x0100) OBJ_SPEED_Y(o) = -1;   /* stood in the last frame: begins to sink */
}
/* $BFAD23 */
void swim_with_ground(void)
{
    swim_sideways();
    swim_upwards_or_down();
    OBJ_GROUND_SHAPE(CurObject) = GroundShape;
}
NATIVE(0xBFAD23, swim_with_ground, RTS, X) { swim_with_ground(); cpu.x = CurObject; }

/* Is there a hole of 48 pixels or more so far in front of the object? Only for one that has stood on level ground in this frame and the last. */
static bool hole_ahead(u16 distance)
{
    u16 o = CurObject;
    if ((OBJ_TOUCHES(o) & 0x1111) != 0x0101) return false;
    u16 ground = W16(0x0076) = ground_below(OBJ_X(o) + (OBJ_ATTR(o) & FLIP_X ? -distance : distance), o);
    return (s16)(u16)(OBJ_Y(o) - ground) >= 0x30;
}
static bool rises(u16 o) { return !negative(OBJ_SPEED_Y(o) - 1); }

/* $BFAC49: stands at the edge, for the animation that sways (level $68, the last boss, has none) */
bool ground_drops_ahead(void)
{
    check_object(CurObject);
    return !rises(CurObject) && OBJ_WANTED_X(CurObject) == 0 && hole_ahead(12) && LevelNumber != 0x68;
}
NATIVE(0xBFAC49, ground_drops_ahead, RTL, X | C) { cpu.c = ground_drops_ahead(); cpu.x = CurObject; }

/* $BFAC8E: a slow roll stops there */
bool at_an_edge(void)
{
    check_object(CurObject);
    return !rises(CurObject) && below(magnitude(OBJ_SPEED_X(CurObject)), 0x0110) && hole_ahead(15);
}
NATIVE(0xBFAC8E, at_an_edge, RTL, X | C) { cpu.c = at_an_edge(); cpu.x = CurObject; }

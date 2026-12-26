/* What flies along a list of points: type $57, and the platforms $58 that run on fuel ($5C). Types $59 and $62. docs/enemies1.md */
#include "enemies1_own.h"

/* ---- along a list of points ---------------------------------------------------------------------------------------------------------
 * OBJ_OWN1 = place in the list, 0: stands; OBJ_OWN2 = speed, 1/256 pixel, with bit 15 the points are distances. Of OBJ_OWN3 (x) and OBJ_OWN4 (y) one is
 * where it goes, the other is 0: only the longer way is looked at.
 * Records of 2 words: x, y; or $FFFD, place to go on at; $FFFE, new speed; $FFFF: the end. */

/* $B6ABC3: speed * part / whole, with the multiplier and divider of the console, 8 bits each */
static u16 share_of_speed(u16 o, u16 part, u16 whole)
{
    s16 shift = 4;
    while (part >= 0x0100) { part >>= 1; shift++; }
    reg8(0x4202, part);
    reg8(0x4203, (OBJ_OWN2(o) & 0x7FFF) >> 4);
    reg16(0x4204, regr16(0x4216));
    if (whole == 0) return 0;
    while (whole >= 0x0100) { whole >>= 1; shift--; }
    reg8(0x4206, whole);
    u16 speed = regr16(0x4214);
    if (shift < 0) return speed >> 1;                   /* quirk: its loop reads the result anew each time, so it halves only once */
    if (shift > 0) speed <<= shift + 1;                 /* quirk: once too often, so the shorter way is made at twice its speed; at 0 it is right */
    return speed;
}
NATIVE(0xB6ABC3, share_of_speed, RTS, A | X) { ASSUME(IS_OBJECT(cpu.x)); cpu.a = share_of_speed(cpu.x, cpu.a, cpu.y); }

static u16 with_sign_of(u16 way, u16 speed) { return way & 0x8000 ? -speed : speed; }
static bool is_there(u16 goal, u16 place, u16 speed) { return goal == place || (goal >= place) == negative(speed); }

/* $B6AAC9 */
void fly_path(u16 o)
{
    ASSUME(IS_OBJECT(o));
    if (OBJ_OWN1(o) == 0) return;
    if (OBJ_OWN2(o)) {
        if (OBJ_OWN3(o)) { if (!is_there(OBJ_OWN3(o), OBJ_X(o), OBJ_SPEED_X(o))) return; }
        else if (OBJ_OWN4(o) == 0 || !is_there(OBJ_OWN4(o), OBJ_Y(o), OBJ_SPEED_Y(o))) return;
    }
    own_bank();
    u16 at, x, y;
    for (;;) {
        at = OBJ_OWN1(o);
        ASSUME(at >= 0x8000 && at < 0xFFFC);            /* a list in ROM */
        OBJ_OWN1(o) = at + 4;
        x = word(at);
        y = word(at + 2);
        if (x < 0xFFFD) break;
        if (x == 0xFFFD) OBJ_OWN1(o) = y;
        else if (x == 0xFFFE) OBJ_OWN2(o) = y;
        else { OBJ_OWN1(o) = 0; OBJ_SPEED_X(o) = 0; OBJ_SPEED_Y(o) = 0; return; }
    }
    if (OBJ_OWN2(o) & 0x8000) {
        W16(0x4C) = x;
        OBJ_OWN3(o) = x + OBJ_X(o);
        W16(0x4E) = y;
        OBJ_OWN4(o) = y + OBJ_Y(o);
    } else {
        OBJ_OWN3(o) = x;
        W16(0x4C) = x - OBJ_X(o);
        OBJ_OWN4(o) = y;
        W16(0x4E) = y - OBJ_Y(o);
    }
    u16 way_x = W16(0x4C), way_y = W16(0x4E), far_y = W16(0x52) = magnitude(way_y), far_x = W16(0x50) = magnitude(way_x);
    u16 speed = OBJ_OWN2(o) & 0x7FFF;
    if (far_x >= far_y) {
        OBJ_OWN4(o) = 0;
        OBJ_SPEED_X(o) = with_sign_of(way_x, speed);
        OBJ_SPEED_Y(o) = with_sign_of(way_y, share_of_speed(o, far_y, far_x));
    } else {
        OBJ_OWN3(o) = 0;
        OBJ_SPEED_Y(o) = with_sign_of(way_y, speed);
        OBJ_SPEED_X(o) = with_sign_of(way_x, share_of_speed(o, far_x, far_y));
    }
}
NATIVE(0xB6AAC9, fly_path, RTL, X) { fly_path(cpu.x); }

/* ---- type $57: waits until the Kong has passed a line, then flies its way and stays where that ends ------------------------------------ */

/* $B6AA97: a line: OBJ_OWN2 its place, in OBJ_OWN3 bit 15 = across (y instead of x), bit 0 = the other side of it. A second one in OBJ_OWN4 and OBJ_OWN5; 0: none. */
static bool has_passed(u16 line, u16 how)
{
    u16 kong = kong_now();
    return ((how & 0x8000 ? OBJ_Y(kong) : OBJ_X(kong)) >= line) != (how & 1);
}
static bool kong_has_passed(void)
{
    u16 o = CurObject;
    if (!has_passed(OBJ_OWN2(o), OBJ_OWN3(o))) return false;
    return OBJ_OWN4(o) == 0 || has_passed(OBJ_OWN4(o), OBJ_OWN5(o));
}
NATIVE(0xB6AA97, kong_has_passed, RTS, C | X) { ASSUME(cpu.x == CurObject && IS_OBJECT(CurObject)); cpu.c = kong_has_passed(); cpu.x = CurObject; }

/* $B6AA30 */
static void type_57(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 3);
    hurt_kong_always();
    switch (OBJ_STATE(o)) {
    case 0:
        step_animation();
        if (kong_has_passed()) {
            OBJ_STATE(o)++;
            OBJ_OWN2(o) = 0;
            start_animation(0x177);
        }
        put_back_if_far_out();
        break;
    case 1: {
        step_both();
        step_animation();
        fly_path(o);
        u16 speed = (OBJ_OWN2(o) & 0x7FFF) >> 1;
        OBJ_ANIM_SPEED(o) = speed < 0x0100 ? 0x0100 : speed;
        if (OBJ_OWN1(o) == 0) { OBJ_STATE(o)++; start_animation(0x179); }
        break;
    }
    case 2:
        step_animation();
        put_back_if_far_out();
        break;
    }
}
NATIVE(0xB6AA30, type_57, RTL, 0) { type_57(); }

/* ---- type $58: a platform on its way --------------------------------------------------------------------------------------------------
 * With OBJ_OWN6 it needs that much of Fuel in each frame; its picture has five lights that show how much there is. */
enum { WAITS_FOR_KONG, WAITS_FOR_STEP, GOES, SHAKES, SINKS };
#define Fuel            W16(0x1E1B)
#define LIGHTS(o)       OBJ_ANIM_PLACE(o)       /* 0-5; a platform with lights has no animation, so these words are free */
#define LIGHT_WAIT(o)   OBJ_ANIM_TIME(o)        /* until the next one may come on */
#define LIGHT_BLINKS(o) OBJ_ANIM_SPEED(o)       /* after one went out */
#define CamAhead        W16(0x1A69)
#define LookAtOnce      W16(0x1E29)
#define STOOD_ON        0x8000                  /* OBJ_FLAGS: now; $4000 in the last frame, $2000 in the one before */
static void go_and_carry(void) { original(0xBFEB1F, RTL); }     /* things: the movement OBJ_STAGE, and who stands on it goes along */

/* $B6B04F */
static void colour_of_lights(u16 o)
{
    ASSUME(LIGHTS(o) <= 5);                     /* begins with 3 and goes to what lights_wanted gives */
    own_bank();
    reload_palette(o, word(0xB062 + 2 * LIGHTS(o)));
}
NATIVE(0xB6B04F, colour_of_lights, RTS, A | X | Y) { ASSUME(IS_OBJECT(cpu.x)); u16 a = cpu.a; colour_of_lights(cpu.x); cpu.a = a; cpu.y = 2 * LIGHTS(cpu.x); }

/* $B6AFB6: burns fuel. Result: the lights it had left; 1 for one without fuel. cpu.c: the last one still blinks */
static u16 burn_fuel(u16 o)
{
    if (OBJ_OWN6(o) == 0) {
        if (OBJ_SPEED_X(o) | OBJ_SPEED_Y(o)) step_animation();
        return 1;
    }
    if (Fuel) Fuel = Fuel >= OBJ_OWN6(o) ? Fuel - OBJ_OWN6(o) : 0;
    u16 wanted = (u16)(Fuel + 0x1FD8) >> 13;
    if (wanted > 5) wanted = 5;
    if (wanted < LIGHTS(o)) {
        LIGHTS(o)--;
        effect_voice_7(0x2C);
        LIGHT_BLINKS(o) = 0x27;
        LIGHT_WAIT(o) = 0;
    } else if (wanted > LIGHTS(o) && LIGHT_WAIT(o) == 0) {
        LIGHTS(o)++;
        LIGHT_WAIT(o) = 0x10;
        LIGHT_BLINKS(o) = 0;
        colour_of_lights(o);
    }
    if (LIGHT_WAIT(o)) LIGHT_WAIT(o)--;
    u16 blinks = 0;
    if (LIGHT_BLINKS(o)) {
        blinks = LIGHT_BLINKS(o)-- >> 2;
        if (blinks == 0) colour_of_lights(o);
    }
    u16 more = blinks & 1;                      /* the light that went out is on again for 4 of 8 frames */
    if (LIGHTS(o) == 0 && more) effect_voice_7(0x2C);
    u16 shown = LIGHTS(o) + more;
    OBJ_PICTURE(o) = 0x2184 + 4 * shown + (shown >> 14 & 1);    /* `asl, asl, adc`: the carry of the second shift is added. Nothing with 0-5 lights; kept for any number */
    cpu.c = LIGHT_BLINKS(o) >= 1;
    return LIGHTS(o);
}
NATIVE(0xB6AFB6, burn_fuel, RTS, X | Z | C)
{
    ASSUME(cpu.x == CurObject && IS_OBJECT(cpu.x));
    ASSUME(OBJ_OWN6(cpu.x) == 0 || LIGHTS(cpu.x) <= 5);
    cpu.z = burn_fuel(cpu.x) == 0;
    cpu.x = CurObject;
}

/* $B6AF2C: 512 pixels behind the Kong it goes for good */
static bool left_behind(void)
{
    u16 o = CurObject, kong = kong_now();
    if (OBJ_X(kong) < OBJ_X(o) || OBJ_X(kong) - OBJ_X(o) < 0x0200) return false;
    remove_object();
    return true;
}
NATIVE(0xB6AF2C, left_behind, RTS, C | X) { ASSUME(IS_OBJECT(CurObject)); cpu.c = left_behind(); cpu.x = CurObject; }

/* $B6AF8B */
static void stand_and_carry(u16 o)
{
    u16 x = OBJ_SPEED_X(o), y = OBJ_SPEED_Y(o);
    OBJ_SPEED_X(o) = 0;
    OBJ_SPEED_Y(o) = 0;
    go_and_carry();
    OBJ_SPEED_Y(o) = y;
    OBJ_SPEED_X(o) = x;
}
NATIVE(0xB6AF8B, stand_and_carry, RTS, X) { ASSUME(cpu.x == CurObject && IS_OBJECT(cpu.x)); stand_and_carry(cpu.x); cpu.x = CurObject; }

/* $B6AF46: when one of two Kongs has been lost, it waits for the other one, 120 frames at most. False: it waits. */
static bool may_go_on(void)
{
    u16 o = CurObject;
    bool two = GameFlags & GF_TWO_KONGS;
    if (!two && OBJ_OWNER(o) & GF_TWO_KONGS) {          /* OBJ_OWNER: GameFlags as they were */
        OBJ_FLAGS(o) &= ~STOOD_ON;
        OBJ_SMOOTHING(o) = 0;
        stand_and_carry(o);
        if (OBJ_FLAGS(o) & STOOD_ON) OBJ_FLAGS(o) &= ~STOOD_ON;
        else if (!COUNT_DOWN(OBJ_OWN8(o))) return false;
        two = true;                                     /* below: take the flags anew */
    }
    if (two) OBJ_OWNER(o) = GameFlags;
    OBJ_OWN8(o) = 120;
    return true;
}
NATIVE(0xB6AF46, may_go_on, RTS, C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = may_go_on(); }

/* $B6AE6A: the history of STOOD_ON moves on by a frame */
static void remember_stood_on(void)
{
    u16 o = CurObject, flags = W16(0x4C) = OBJ_FLAGS(o);
    OBJ_FLAGS(o) = (flags & 0x1FFF) | (flags >> 1 & 0x6000);
}
NATIVE(0xB6AE6A, remember_stood_on, RTS, X) { ASSUME(IS_OBJECT(CurObject)); remember_stood_on(); cpu.x = CurObject; }

/* $B6AE84: a Kong who has just left it, by a jump, takes its speed along */
static void give_speed(u16 o)
{
    if ((OBJ_FLAGS(o) & 0xC000) != 0x4000) return;
    u16 kong = kong_now();
    if ((OBJ_TOUCHES(kong) & 0x1010) == 0x1010) return;         /* stands on something else */
    OBJ_SMOOTHING(o) = 8;
    if (!negative(OBJ_SPEED_Y(kong)) || negative(OBJ_SPEED_X(kong))) return;
    u16 speed = 4 * OBJ_SPEED_X(kong);
    OBJ_SPEED_X(kong) = (speed < 0x0300 ? speed : 0x0300) + OBJ_SPEED_X(o);
}
NATIVE(0xB6AE84, give_speed, RTS, X) { ASSUME(cpu.x == CurObject && IS_OBJECT(cpu.x)); give_speed(cpu.x); cpu.x = CurObject; }

/* $B6AEF1, $B6AEC0, $B6AED0: when somebody has landed on it, it goes down a little and comes up again: table $B6AF0E, at OBJ_OWN5 */
static void begin_to_give(u16 o)
{
    if (OBJ_OWN5(o) == 0 && negative(OBJ_SPEED_Y(o) - 1) && (OBJ_FLAGS(o) & 0xF000) == STOOD_ON) OBJ_OWN5(o) = 2;
}
NATIVE(0xB6AEF1, begin_to_give, RTS, 0) { ASSUME(IS_OBJECT(cpu.x)); begin_to_give(cpu.x); }
enum { GIVES = 0xAF0E, GIVES_END = 0x1C };              /* the table ends with $8000 */
static void take_give_away(u16 o) { ASSUME(OBJ_OWN5(o) < GIVES_END); own_bank(); OBJ_Y(o) -= word(GIVES + OBJ_OWN5(o)); }
NATIVE(0xB6AEC0, take_give_away, RTS, X) { ASSUME(IS_OBJECT(cpu.x)); take_give_away(cpu.x); }
static void platform_gives(u16 o)
{
    ASSUME(OBJ_OWN5(o) < GIVES_END);
    own_bank();
    if (OBJ_OWN5(o) == 0) return;
    u16 down = word(GIVES + 2 + OBJ_OWN5(o));
    if (down == 0x8000) { OBJ_OWN5(o) = 0; return; }
    OBJ_Y(o) += down;
    OBJ_OWN5(o) += 2;
}
NATIVE(0xB6AED0, platform_gives, RTS, X) { ASSUME(IS_OBJECT(cpu.x)); platform_gives(cpu.x); }

/* $B6AD30: near the Kong it has the camera; that looks ahead while it moves */
static void lead_camera(void)
{
    u16 o = CurObject, kong = kong_now();
    if (!below(magnitude(OBJ_X(o) - OBJ_X(kong)), 0x40)) return;
    LookAtOnce = o;
    CamAhead = magnitude(OBJ_SPEED_X(o)) & 0xFFF0 ? 0x50 : 0;
}
NATIVE(0xB6AD30, lead_camera, RTS, X) { ASSUME(IS_OBJECT(CurObject)); lead_camera(); cpu.x = CurObject; }

static void go_on(u16 o)
{
    remember_stood_on();
    take_give_away(o);
    fly_path(o);
    platform_gives(o);
    go_and_carry();
    lead_camera();
    give_speed(o);
    begin_to_give(o);
}

static void begin_platform(u16 o)
{
    u16 kong = kong_now();
    if (OBJ_X(o) >= OBJ_X(kong) && OBJ_X(o) - OBJ_X(kong) >= 0x0100) return;
    for (u16 other = 6; other < 0x35; other += 2) {     /* there is only one at a time */
        if (other == o || OBJ_TYPE(other) != OBJ_TYPE(o)) continue;
        CurObject = other;
        remove_object();
        CurObject = o;
        break;
    }
    OBJ_STATE(o)++;
    if (OBJ_OWN6(o)) {
        LIGHTS(o) = 3;
        LIGHT_WAIT(o) = 0;
        LIGHT_BLINKS(o) = 1;
        Fuel = 0x4000;
        colour_of_lights(o);
    }
    OBJ_SPEED_X(o) = 0;
    OBJ_SPEED_Y(o) = 0;
    OBJ_OWN5(o) = 0;
    OBJ_OWNER(o) = GameFlags;
}

/* It sinks for good. In three rooms ($30, $3A, $8B) that ends the level where there is no ground below the Kong. */
static void sink(u16 o)
{
    if (left_behind()) return;
    remember_stood_on();
    take_give_away(o);
    platform_gives(o);
    OBJ_STAGE(o) = 0x69;
    OBJ_STEP(o) = 8;
    go_and_carry();
    give_speed(o);
    begin_to_give(o);
    put_back_if_far_out();
    if (OBJ_TYPE(o) || (LevelNumber != 0x30 && LevelNumber != 0x3A && LevelNumber != 0x8B)) return;
    u16 x = OBJ_X(kong_now());
    if (below(x, 0xA9B0) || (!below(x, 0xAD80) && below(x, 0xC400)) || (!below(x, 0xC520) && below(x, 0xC5C0))) LevelEnd = 2;
}

/* $B6AD9D: no fuel: it shakes, OBJ_LAST_X = how far to both sides, 1/256 pixel, growing. Without a price for the way (OBJ_OWN6 = 0) it sinks at once */
static void shake(u16 o)
{
    if (OBJ_OWN6(o) == 0) { sink(o); return; }
    if (!may_go_on()) return;
    go_on(o);
    u16 far = OBJ_LAST_X(o) >> 8;
    OBJ_X(o) += FrameCount & 2 ? -far : far;
    u16 next = OBJ_LAST_X(o) + 0x10;
    if (!below(next, 0x0480)) { OBJ_STATE(o)++; return; }
    OBJ_LAST_X(o) = next;
    if (burn_fuel(o)) OBJ_STATE(o)--;                   /* fuel again */
}
/* $B6AC21 */
static void type_58(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 5);
    switch (OBJ_STATE(o)) {
    case WAITS_FOR_KONG: begin_platform(o); return;
    case WAITS_FOR_STEP:
        if (left_behind()) return;
        OBJ_OWNER(o) = GameFlags;
        OBJ_FLAGS(o) &= ~STOOD_ON;
        go_and_carry();
        if (!(OBJ_FLAGS(o) & STOOD_ON)) return;
        Fuel = 0x4000;
        burn_fuel(o);
        OBJ_STATE(o)++;
        begin_to_give(o);
        return;
    case GOES:
        if (left_behind() || !may_go_on()) return;
        if (OBJ_OWN1(o) == 0) { Fuel = 0; OBJ_STATE(o) = SINKS; return; }       /* the end of its way */
        if (burn_fuel(o) == 0 && !cpu.c) { OBJ_LAST_X(o) = 0x0100; OBJ_STATE(o)++; return; }
        go_on(o);
        return;
    case SHAKES: shake(o); return;
    case SINKS: sink(o); return;
    }
}
NATIVE(0xB6AC21, type_58, RTL, 0) { type_58(); }
/* $B6AD9D, $B6ADFD: the last two entries of the table $B6AC2B, also compared by themselves, entered as the table does it */
NATIVE(0xB6AD9D, platform_shakes, RTL, 0) { u16 o = CurObject; ASSUME(IS_OBJECT(o) && o != 0); shake(o); }
NATIVE(0xB6ADFD, platform_sinks, RTL, 0) { u16 o = CurObject; ASSUME(IS_OBJECT(o) && o != 0); sink(o); }

/* $B6B06E: type $5C, fuel: OBJ_OWN1 = how much */
static void type_5c(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o) && o != 0);
    place_picture_box();
    if (!touches_played_kong(0x41)) { put_back_if_far_out(); return; }
    u32 fuel = OBJ_OWN1(o) + Fuel;
    Fuel = fuel < 0xA000 ? fuel : 0xA000;
    effect_voice_6(0x31);
    remove_object();
}
NATIVE(0xB6B06E, type_5c, RTL, 0) { type_5c(); }

/* $B6B0A1: types $59 and $62: flies straight on */
static void type_59(void)
{
    ASSUME(IS_OBJECT(CurObject) && CurObject != 0);
    hurt_kong_always();
    step_both();
    remove_if_out();
}
NATIVE(0xB6B0A1, type_59, RTL, 0) { type_59(); }

/* What the animations of things and enemies call: the routines that stand between the scripts in bank $BE. docs/objects.md, "Steps" */
#include "objects.h"
#include "loader.h"
#include "things.h"

/* The interpreter calls with X = CurObject. Without another word a routine means that object. */
#define HERE ASSUME(cpu.x == CurObject && A_SLOT(CurObject))

static u16 played_kong_slot(void) { ASSUME(ActiveKong < 3); original(0x809BAA, RTL); return cpu.y; }         /* area levelrun; ActiveKong: 1 or 2, changed with ^ 3, 0 before a game */

static bool flipped(u16 object) { return OBJ_ATTR(object) & FLIP_X; }
static u16 as_it_looks(u16 object, u16 speed) { return flipped(object) ? -speed : speed; }
static u16 size_of(u16 speed) { return speed & 0x8000 ? -speed : speed; }
static void turn_round(void) { OBJ_ATTR(CurObject) ^= FLIP_X; }
/* flipped, when the number is negative */
static void look_along(u16 object, u16 way) { OBJ_ATTR(object) = (OBJ_ATTR(object) & ~FLIP_X) | (way & 0x8000 ? FLIP_X : 0); }
static void look_at_kong(void) { u16 kong = played_kong_slot(); look_along(CurObject, OBJ_X(kong) - OBJ_X(CurObject)); }

/* ---- for each frame: another animation as soon as it wants to go where it does not look ---------------------------- */
static bool wants_to_turn(void)
{
    u16 o = CurObject, wanted = OBJ_WANTED_X(o);
    if (wanted == 0) return false;
    cpu.c = wanted & 1;                         /* the carry and X are results of routines for each frame, see c/objects_anim.c */
    return (wanted & 0x8000 ? FLIP_X : 0) != (OBJ_ATTR(o) & FLIP_X);
}
static void turn_with(u16 animation) { if (wants_to_turn()) start_animation(animation); }
NATIVE(0xBECDA9, turn_with_0eb, RTL, X | C) { HERE; turn_with(0x0EB); cpu.x = CurObject; }
NATIVE(0xBECFF1, turn_with_10b, RTL, X | C) { HERE; turn_with(0x10B); cpu.x = CurObject; }
NATIVE(0xBED383, turn_with_120, RTL, X | C) { HERE; turn_with(0x120); cpu.x = CurObject; }
NATIVE(0xBEDB25, turn_with_14f, RTL, X | C) { HERE; turn_with(0x14F); cpu.x = CurObject; }
NATIVE(0xBEDC72, turn_with_15b, RTL, X | C) { HERE; turn_with(0x15B); cpu.x = CurObject; }
NATIVE(0xBEDF4F, turn_with_16b, RTL, X | C) { HERE; turn_with(0x16B); cpu.x = CurObject; }
NATIVE(0xBEE069, turn_with_170, RTL, X | C) { HERE; turn_with(0x170); cpu.x = CurObject; }
NATIVE(0xBEE0E8, turn_with_173, RTL, X | C) { HERE; turn_with(0x173); cpu.x = CurObject; }
NATIVE(0xBEE3EA, turn_with_187, RTL, X | C) { HERE; turn_with(0x187); cpu.x = CurObject; }
NATIVE(0xBEE581, turn_with_15d, RTL, X | C) { HERE; turn_with(0x15D); cpu.x = CurObject; }
/* the same without a "not at all": 0 looks to the right */
static void turn_even_from_0_with_ef(void)
{
    u16 o = CurObject;
    cpu.c = OBJ_WANTED_X(o) & 1;
    if ((OBJ_WANTED_X(o) & 0x8000 ? FLIP_X : 0) != (OBJ_ATTR(o) & FLIP_X)) start_animation(0x0EF);
}
NATIVE(0xBECE58, turn_even_from_0_with_ef, RTL, X | C) { HERE; turn_even_from_0_with_ef(); cpu.x = CurObject; }
/* at once, without an animation */
static void turn_at_once(void) { if (wants_to_turn()) turn_round(); }
NATIVE(0xBEDCF9, turn_at_once, RTL, X | C) { HERE; turn_at_once(); cpu.x = CurObject; }
NATIVE(0xBEE1F9, turn_at_once_2, RTL, X | C) { HERE; turn_at_once(); cpu.x = CurObject; }
static void look_where_it_goes(void) { if (OBJ_WANTED_X(CurObject)) look_along(CurObject, OBJ_WANTED_X(CurObject)); }
NATIVE(0xBECD79, look_where_it_goes, RTL, 0) { HERE; look_where_it_goes(); }

/* ---- what a turn ends with, and other changes to the next animation ------------------------------------------------ */
static void turned_to(u16 animation) { turn_round(); start_animation(animation); }
NATIVE(0xBED3B7, turned_to_11f, RTL, 0) { HERE; turned_to(0x11F); }
NATIVE(0xBEDF86, turned_to_16a, RTL, 0) { HERE; turned_to(0x16A); }
NATIVE(0xBEE091, turned_to_16f, RTL, 0) { HERE; turned_to(0x16F); }
NATIVE(0xBEE11F, turned_to_172, RTL, 0) { HERE; turned_to(0x172); }
NATIVE(0xBECDA2, goes_to_0e9, RTL, C) { HERE; start_animation(0x0E9); }
NATIVE(0xBECFEA, goes_to_109, RTL, C) { HERE; start_animation(0x109); }
NATIVE(0xBED16C, goes_to_115, RTL, C) { HERE; start_animation(0x115); }
NATIVE(0xBEDAD7, goes_to_148, RTL, C) { HERE; start_animation(0x148); }
NATIVE(0xBEDAF4, goes_to_14e, RTL, C) { HERE; start_animation(0x14E); }
NATIVE(0xBEDC4D, goes_to_15a, RTL, C) { HERE; start_animation(0x15A); }
NATIVE(0xBEDE15, goes_to_166, RTL, C) { HERE; start_animation(0x166); }
NATIVE(0xBEE18D, goes_to_178, RTL, C) { HERE; start_animation(0x178); }
NATIVE(0xBEE1D6, goes_to_176, RTL, C) { HERE; start_animation(0x176); }
NATIVE(0xBEE41C, goes_to_185, RTL, C) { HERE; start_animation(0x185); }
NATIVE(0xBEE558, goes_to_15e, RTL, C) { HERE; start_animation(0x15E); }
NATIVE(0xBEE600, goes_to_192, RTL, C) { HERE; start_animation(0x192); }
NATIVE(0xBEEE66, goes_to_1a6, RTL, C) { HERE; start_animation(0x1A6); }

static void state_with(u16 state, u16 animation) { OBJ_STATE(CurObject) = state; start_animation(animation); }
NATIVE(0xBECEAE, state_0_with_0fb, RTL, 0) { ASSUME(A_SLOT(CurObject)); state_with(0, 0x0FB); }
NATIVE(0xBEDBDB, state_4_with_0fe, RTL, 0) { HERE; state_with(4, 0x0FE); }
static void set_state(u16 state) { OBJ_STATE(CurObject) = state; }
NATIVE(0xBEDFD9, set_state_1, RTL, 0) { HERE; set_state(1); }
NATIVE(0xBEE2A8, set_state_2, RTL, 0) { HERE; set_state(2); }
NATIVE(0xBED050, set_state_2_too, RTL, 0) { HERE; set_state(2); }
NATIVE(0xBEDCA8, set_state_0, RTL, 0) { HERE; set_state(0); }

/* on with the speed it had */
static void walk_on(u16 animation) { OBJ_WANTED_X(CurObject) = OBJ_OWN4(CurObject); state_with(0, animation); }
NATIVE(0xBECE33, walk_on_with_0ed, RTL, 0) { HERE; walk_on(0x0ED); }
NATIVE(0xBEDB6E, walk_on_with_14e, RTL, 0) { HERE; walk_on(0x14E); }
NATIVE(0xBECE50, goes_to_0ed, RTL, C) { HERE; start_animation(0x0ED); }
static void stand_still(void) { OBJ_WANTED_X(CurObject) = 0; }
NATIVE(0xBED731, stop_walking, RTL, 0) { HERE; stand_still(); }
static void stand_at_once(void) { OBJ_SPEED_X(CurObject) = 0; }
NATIVE(0xBED735, stop_at_once, RTL, 0) { HERE; stand_at_once(); }

/* ---- with a sound, if it can be seen --------------------------------------------------------------------------- */
static void sound_b_if_seen(u16 number) { if (!out_of_picture()) effect_voice_5(number); }
NATIVE(0xBECFCC, sound_06_if_seen, RTL, 0) { HERE; sound_b_if_seen(0x06); }
NATIVE(0xBEDCEB, sound_59_if_seen, RTL, 0) { HERE; sound_b_if_seen(0x59); }
static void shake_if_seen(void) { if (!out_of_picture()) W16(0xFC) = 0x8033; }         /* probably: the ground shakes ($FC) */
NATIVE(0xBEE344, shake_if_seen, RTL, 0) { HERE; shake_if_seen(); }

static void leap_as_set(void)
{
    u16 o = CurObject, speed = as_it_looks(o, OBJ_OWN1(o));
    OBJ_STATE(o) = 0;
    OBJ_SPEED_X(o) = speed;
    if (OBJ_ATTR(o) & FLIP_Y) speed = -speed;
    OBJ_SPEED_Y(o) = as_it_looks(o, speed);
    sound_b_if_seen(0x57);
}
NATIVE(0xBEDFE0, leap_as_set, RTL, 0) { HERE; leap_as_set(); }

/* OBJ_OWN2: four numbers of 4 bits; the highest one goes to the back, and its two upper bits turn the picture round */
static void next_flips(void)
{
    u16 o = CurObject, flips = OBJ_OWN2(o);
    W16(0x4C) = flips;
    OBJ_ATTR(o) ^= flips & (FLIP_X | FLIP_Y);
    W16(0x4E) = flips << 4 | flips >> 13;
    OBJ_OWN2(o) = flips << 4 | flips >> 12;
}
NATIVE(0xBEE015, next_flips, RTL, 0) { HERE; ASSUME(cpu.c == 0);         /* from the interpreter, see call_step */ next_flips(); }
/* turned by the two highest bits of OBJ_OWN6; and what was "left and right" becomes "up and down", and the other way round */
static void flips_from_own6(void)
{
    u16 o = CurObject, now = OBJ_OWN6(o) ^ OBJ_ATTR(o);
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~(FLIP_X | FLIP_Y)) | (now & FLIP_X ? FLIP_Y : 0) | (now & FLIP_Y ? FLIP_X : 0);
}
NATIVE(0xBEE97A, flips_from_own6, RTL, 0) { HERE; flips_from_own6(); }

/* ---- making others ---------------------------------------------------------------------------------------------------- */
static void with_sound_03(u16 script) { effect_voice_5(3); make_touchable(script); }
NATIVE(0xBEB487, make_8611, RTL, 0) { HERE; with_sound_03(0x8611); }
NATIVE(0xBEEB36, make_fde1, RTL, 0) { HERE; with_sound_03(0xFDE1); }
NATIVE(0xBEEE51, make_fd07, RTL, 0) { HERE; with_sound_03(0xFD07); }
NATIVE(0xBEE768, make_f8c5_in_state_4, RTL, 0) { HERE; set_state(4); with_sound_03(0xF8C5); }
NATIVE(0xBED057, make_8971, RTL, 0) { HERE; make_quiet(0x8971); }
NATIVE(0xBEA9E1, make_85d1, RTL, 0) { HERE; make_quiet(0x85D1); }

/* $BEE63D */
static void make_two_f8e1(void) { make_quiet_without_tiles(0xF8E1); make_quiet_without_tiles(0xF8F5); effect_voice_5(0x5F); }
NATIVE(0xBEE63D, make_two_f8e1, RTL, 0) { ASSUME(A_SLOT(CurObject)); make_two_f8e1(); }

/* what is in it, by OBJ_OWN1 */
static void let_out(void)
{
    static const u16 script[4] = { 0x87E1, 0x8805, 0x87F3, 0x87C7 };
    u16 what = OBJ_OWN1(CurObject);
    make_room_for_tiles();
    make_touchable(what < 4 ? script[what] : 0x8817);
    if (what >= 4) effect_voice_4(0x66);
}
NATIVE(0xBED05F, let_out, RTL, 0) { HERE; let_out(); }

/* the two know each other: OBJ_OWN1 of the new one, OBJ_OWN4 of this one. Types $2B: it is still there. */
static void make_partner(void)
{
    u16 o = CurObject;
    if (OBJ_TYPE(OBJ_OWN4(o)) == 0x2B || !make_quiet(0x8ABB)) return;
    u16 partner = NewObject;
    OBJ_OWN1(partner) = o;
    OBJ_OWN4(o) = partner;
    if ((s16)(o - partner) >= 0) OBJ_ANIM_TIME(partner) -= 0x0100;      /* it had its turn in this frame already */
}
NATIVE(0xBED493, make_partner, RTL, 0) { HERE; ASSUME(A_SLOT(OBJ_OWN4(CurObject))); make_partner(); }

/* $BEDE30: only one at a time */
static void make_8a09_once(void) { if (OBJ_OWN1(CurObject) == 0) make_touchable(0x8A09); }
NATIVE(0xBEDE30, make_8a09_once, RTL, 0) { HERE; make_8a09_once(); }

/* $BEDE3D, $BEDE6D: takes something into its hand, and throws it */
static void take_missile(void)
{
    u16 o = CurObject;
    if (OBJ_OWN1(o)) return;
    if (!make_touchable(0x8DC5)) { OBJ_OWN1(cpu.x) = 0; return; }       /* quirk: X is where the search for a slot has ended, not this object */
    OBJ_OWN1(o) = NewObject;
    OBJ_OWN1(NewObject) = o;
    OBJ_OWN2(NewObject) = 0;
    OBJ_OWN3(NewObject) = 0;
    effect_voice_5(0x26);
}
NATIVE(0xBEDE3D, take_missile, RTL, 0) { HERE; take_missile(); }

static void throw_missile(void)
{
    u16 o = CurObject, missile = OBJ_OWN1(o);
    if (missile == 0) return;
    OBJ_OWN1(o) = 0;
    OBJ_OWN2(missile) = 0x30;
    OBJ_OWN3(missile) = 0x20;
    OBJ_MESSAGE(missile) = 8;
    OBJ_SPEED_X(missile) = as_it_looks(o, 0x0600);
    OBJ_WANTED_X(missile) = as_it_looks(o, OBJ_OWN4(o));
    OBJ_SPEED_Y(missile) = 0xFF00;
    OBJ_TOUCHES(missile) = 0;
    effect_voice_5(0x5C);
}
NATIVE(0xBEDE6D, throw_missile, RTL, 0) { HERE; ASSUME(A_SLOT(OBJ_OWN1(CurObject))); throw_missile(); }

/* ---- movements that begin at a certain picture ------------------------------------------------------------------------- */
static void when_B6C3C5(u16 animation) { cpu.x = CurObject; original(0xB6C3C5, RTL); if (cpu.c) start_animation(animation); }
NATIVE(0xBECC4A, next_18d, RTL, X | C) { HERE; when_B6C3C5(0x18D); cpu.x = CurObject; }
NATIVE(0xBECC91, next_18c, RTL, X | C) { HERE; when_B6C3C5(0x18C); cpu.x = CurObject; }

static void next_by_state_4(void) { start_animation(OBJ_STATE(CurObject) == 4 ? 0x119 : 0x117); }
NATIVE(0xBED1C3, next_by_state_4, RTL, 0) { HERE; next_by_state_4(); }
static void landed_11f(void) { cpu.c = OBJ_TOUCHES(CurObject) & 1; if (cpu.c) start_animation(0x11F); }
NATIVE(0xBEDA53, landed_11f, RTL, X | C) { HERE; landed_11f(); cpu.x = CurObject; }

/* $BED1D9: a spring. Who stands on it (tested one pixel deeper) is thrown up. */
static void throw_up(void)
{
    u16 o = CurObject;
    if (OBJ_TYPE(o) == 0x1C) return;
    u16 y = OBJ_Y(o);
    OBJ_Y(o) = y + 2;
    bool stands = stands_on();
    OBJ_Y(o) = y;
    u16 who = OtherObject;
    if (!stands || OBJ_STATE(who) == 0x27) {
        if (OBJ_STATE(o) != 4) OBJ_STATE(o) = 0;
        return;
    }
    OBJ_MESSAGE(who) = 0x80;
    /* The original works out how high from the time since B was pressed ($16A5, table $BED295) and from the throws before ($1701) - and then does not use it. */
    u16 kong = who - 2;
    W16(0x76) = 0x0600;
    if ((s16)(kong - 6) < 0) {
        W16((u16)(0x1699 + kong)) &= ~0x0100;
        s16 since = W16(0x0028) - W16((u16)(0x16A5 + kong));
        W16((u16)(0x1701 + kong)) = 0;
        if (since >= 0 && since < 0x28) W16(0x76) += rom16(0xBED295 + 2 * since);
    }
    OBJ_SPEED_Y(who) = 0x0600;
    OBJ_OWN1(o) = 8;
    if (OBJ_STATE(o) != 4) OBJ_STATE(o) = 2;
}
NATIVE(0xBED1D9, throw_up, RTL, 0) { HERE; throw_up(); }

static void sound_of_kong(void)
{
    if (W16(0x0579) & 1) return;
    effect_voice_6(played_kong_slot() == 2 ? 0x5D : 0x5E);
}
NATIVE(0xBED45C, sound_of_kong, RTL, 0) { HERE; sound_of_kong(); }

/* $BED590: waits, then jumps at the Kong, if it is in the picture itself */
static void wait_and_leap(void)
{
    u16 o = CurObject;
    if (!(--OBJ_OWN5(o) & 0x8000)) return;
    look_at_kong();
    u16 in_picture = OBJ_X(o) - CameraX;
    cpu.c = OBJ_X(o) >= CameraX;
    if (in_picture & 0x8000) return;
    cpu.c = in_picture >= 0xF0;
    if (cpu.c) return;
    cpu.c = in_picture >= 0x10;
    if (!cpu.c) return;
    OBJ_WANTED_X(o) = flipped(o) ? -OBJ_OWN3(o) : OBJ_OWN3(o);
    OBJ_SPEED_X(o) = flipped(o) ? 0x0080 : -0x0080;                     /* it goes back a little first */
    OBJ_SPEED_Y(o) = 0x0300;
    OBJ_OWN5(o) = 0xC0;
    start_animation(0x138);
}
NATIVE(0xBED590, wait_and_leap, RTL, X | C) { HERE; wait_and_leap(); cpu.x = CurObject; }

/* $BED61B, $BED659, $BED6F0: with spikes out it follows the Kong for a while, then it rests */
static void begin_to_follow(void)
{
    u16 o = CurObject;
    OBJ_PROOF(o) |= 3;
    OBJ_WANTED_X(o) = as_it_looks(o, OBJ_OWN3(o));
    state_with(0, 0x139);
}
NATIVE(0xBED61B, begin_to_follow, RTL, 0) { HERE; begin_to_follow(); }

static void follow_for_a_while(void)
{
    u16 o = CurObject;
    if (OBJ_WANTED_X(o)) { cpu.c = OBJ_WANTED_X(o) & 1; look_along(o, OBJ_WANTED_X(o)); }
    if (!(--OBJ_OWN5(o) & 0x8000)) return;
    OBJ_OWN5(o) = 0x60;
    OBJ_SPEED_X(o) = 0;
    OBJ_WANTED_X(o) = 0;
    OBJ_PROOF(o) &= ~3;
    state_with(3, 0x13B);
}
NATIVE(0xBED6A0, follow_for_a_while, RTL, C) { HERE; follow_for_a_while(); }

static void follow_kong(void)
{
    u16 kong = played_kong_slot(), o = CurObject, speed = size_of(OBJ_WANTED_X(o)), way = OBJ_X(kong) - OBJ_X(o);
    W16(0x76) = speed;
    cpu.c = size_of(way) >= 0x38;
    if ((s16)(size_of(way) - 0x38) >= 0) OBJ_WANTED_X(o) = way & 0x8000 ? -speed : speed;       /* nearer than that it keeps its direction */
    follow_for_a_while();
}
NATIVE(0xBED659, follow_kong, RTL, X | C) { HERE; follow_kong(); cpu.x = CurObject; }

static void rest(void) { u16 o = CurObject; OBJ_SPEED_X(o) = 0; OBJ_OWN5(o) = OBJ_OWN6(o); state_with(3, 0x137); }
NATIVE(0xBED6F0, rest, RTL, 0) { HERE; rest(); }

NATIVE(0xBEDDFC, look_at_kong_too, RTL, 0) { HERE; look_at_kong(); }
static void call_B69BE7(void) { OBJ_STATE(CurObject) = 0; cpu.x = CurObject; original(0xB69BE7, RTL); }
NATIVE(0xBEDE1C, state_0_and_B69BE7, RTL, 0) { HERE; call_B69BE7(); }
static void call_B69BE7_and_wait(void) { call_B69BE7(); OBJ_OWN5(CurObject) = 0; }
NATIVE(0xBEDE23, state_0_and_B69BE7_and_wait, RTL, 0) { HERE; call_B69BE7_and_wait(); }

/* $BEE3C1, $BEE3D1: by bit 9 of $0579 */
static void next_188_when_set(void) { if (W16(0x0579) & 0x0200) start_animation(0x188); }
NATIVE(0xBEE3C1, next_188_when_set, RTL, 0) { HERE; next_188_when_set(); }
static void harmless_again(void) { u16 o = CurObject; OBJ_PROOF(o) = 0; OBJ_CONTACT(o) &= 0x0040; state_with(0, 0x185); }
NATIVE(0xBEE3D1, harmless_again, RTL, 0) { HERE; harmless_again(); }
static void one_less(void) { W16(0x0577)--; OBJ_LAYER(CurObject) = 0x0760; state_with(0, 0x189); }
NATIVE(0xBEE47B, one_less, RTL, 0) { HERE; one_less(); }
/* for each frame: looks the same way as the Kong */
static void turn_like_kong(void) { u16 kong = played_kong_slot(); if ((OBJ_ATTR(kong) ^ OBJ_ATTR(CurObject)) & FLIP_X) start_animation(0x193); }
NATIVE(0xBEE5C7, turn_like_kong, RTL, X | C) { HERE; turn_like_kong(); cpu.x = CurObject; }

/* ---- a jumper: OBJ_OWN3 = speed, OBJ_OWN5 = how high at least, OBJ_OWN4 = the next jump goes to the Kong ------------------ */
static void run_as_it_looks(void)
{
    u16 o = CurObject;
    if (OBJ_OWN3(o)) OBJ_WANTED_X(o) = OBJ_SPEED_X(o) = as_it_looks(o, size_of(OBJ_OWN3(o)));
}
static void jump(void)
{
    u16 o = CurObject;
    if (OBJ_OWN4(o) == 0) {
        OBJ_STATE(o) = 6;
        run_as_it_looks();
        OBJ_SPEED_Y(o) = (size_of(OBJ_SPEED_X(o)) >> 1) + OBJ_OWN5(o);
        return;
    }
    make_two_f8e1();
    u16 way = OBJ_X(played_kong_slot()) - OBJ_X(o);
    W16(0x4C) = way;
    /* 5 1/4 times the way; two carries that nobody cleared come in */
    OBJ_WANTED_X(o) = OBJ_SPEED_X(o) = 5 * way + (way >> 14 & 1) + ((s16)way >> 2) + (way >> 1 & 1);
    OBJ_STATE(o) = 6;
    OBJ_OWN4(o)--;
    OBJ_SPEED_Y(o) = 0x0A80;
}
NATIVE(0xBEE66E, jump_far_or_at_kong, RTL, 0) { HERE; jump(); }
static void jump_again(void)
{
    u16 o = CurObject;
    if (--OBJ_OWN6(o)) { start_animation(0x196); return; }
    OBJ_CONTACT(o) = 0;
    OBJ_OWN7(o) = 0;
    cpu.x = o;
    original(0xB6FCBA, RTL);
}
NATIVE(0xBEE77D, jump_again, RTL, 0) { HERE; jump_again(); }
NATIVE(0xBEE7FE, run_with_194, RTL, 0) { HERE; run_as_it_looks(); start_animation(0x194); }
static void faster_to_kong(void)
{
    u16 o = CurObject;
    OBJ_OWN3(o) = size_of(OBJ_OWN3(o)) + OBJ_OWNER(o);
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~FLIP_X) | (OBJ_X(o) >= OBJ_X(played_kong_slot()) ? FLIP_X : 0);
    /* quirk: the new speed is still to be loaded here; the attributes are taken for it */
    OBJ_WANTED_X(o) = OBJ_SPEED_X(o) = as_it_looks(o, OBJ_ATTR(o));
    OBJ_OWN7(o) = 0;
    OBJ_OWN4(o) = OBJ_LAST_X(o);
    OBJ_LAST_X(o) += OBJ_LAST_Y(o);                     /* own use of these two */
    start_animation(0x194);
}
NATIVE(0xBEE808, faster_to_kong, RTL, 0) { HERE; faster_to_kong(); }

/* ---- parts that belong to another object (OBJ_OWNER), and those that have one of their own (OBJ_OWN6) --------------------- */
static void set_stage(u16 stage) { OBJ_STAGE(CurObject) = stage; }
NATIVE(0xBEEEE5, set_stage_2, RTL, 0) { HERE; set_stage(2); }
NATIVE(0xBEE942, set_stage_4_with_199, RTL, 0) { HERE; set_stage(4); start_animation(0x199); }
static void mark_own1(void) { OBJ_OWN1(CurObject) |= 0x8000; }
NATIVE(0xBEEAA6, mark_own1, RTL, 0) { HERE; mark_own1(); }
static void stage_with_1a0(void)
{
    u16 o = CurObject;
    start_animation(0x1A0);
    if (OBJ_OWN1(o) == 0) { OBJ_STAGE(o) = 4; return; }
    OBJ_STAGE(o) = 3;
    OBJ_ANIM_SPEED(o) = OBJ_ANIM_SPEED(OBJ_OWNER(o));
}
NATIVE(0xBEEABB, stage_with_1a0, RTL, 0) { HERE; ASSUME(A_SLOT(OBJ_OWNER(CurObject))); stage_with_1a0(); }
static void once_less(void) { effect_voice_5(0x66); if (--OBJ_OWN2(CurObject)) start_animation(0x1A3); }
NATIVE(0xBEEAE0, once_less, RTL, 0) { HERE; once_less(); }
static void fall_slowly_first(void) { OBJ_SPEED_Y(CurObject) = -0x28; }
NATIVE(0xBEEAF4, fall_slowly_first, RTL, 0) { HERE; fall_slowly_first(); }
static void turn_and_clear_x(void) { OBJ_FRAC_X(CurObject) = 0; turn_round(); }
NATIVE(0xBEEE5F, turn_and_clear_x, RTL, 0) { HERE; turn_and_clear_x(); }

static void make_part(void)
{
    u16 o = CurObject;
    make_room_for_tiles();
    make_touchable(0xFC8F);                             /* quirk: goes on when there was no room; slot 0 is written then */
    OBJ_OWN6(o) = NewObject;
    OBJ_OWNER(NewObject) = OBJ_OWNER(o);
    OBJ_CONTACT(o) = 3;
    OBJ_PROOF(o) = 2;
    effect_voice_4(0x17);
}
NATIVE(0xBEEE6D, make_part, RTL, 0) { HERE; make_part(); }

/* how long the next picture stays: by the countdown of the part */
static void time_by_part(void)
{
    u16 o = CurObject, part = OBJ_OWN6(o);
    if (OBJ_OWN6(part) == 0) { OBJ_ANIM_TIME(o) = 0x4000; return; }
    u16 left = OBJ_OWN5(part);
    if (left >= 0x30) left -= 0x30;
    left += 8;
    OBJ_ANIM_TIME(o) = (u16)(left << 8) | left >> 8;
}
NATIVE(0xBEEEA1, time_by_part, RTL, 0) { HERE; ASSUME(A_SLOT(OBJ_OWN6(CurObject))); time_by_part(); }

static void remove_part(void)
{
    u16 o = CurObject, part = OBJ_OWN6(o);
    if (OBJ_OWN5(part)) return;
    OBJ_CONTACT(o) = 0;
    OBJ_PROOF(o) = 0;
    CurObject = part;
    remove_object();
    CurObject = o;
    effect_voice_4(0);
    start_animation(0x1A7);
}
NATIVE(0xBEEEBF, remove_part, RTL, 0) { HERE; ASSUME(A_SLOT(OBJ_OWN6(CurObject))); remove_part(); }

static void make_fcbb(void) { OBJ_OWN7(CurObject) = 0x20; OBJ_OWN8(CurObject) = 0; make_quiet(0xFCBB); }
NATIVE(0xBEEEEC, make_fcbb, RTL, 0) { HERE; make_fcbb(); }
static void go_with_owner(void)
{
    u16 o = CurObject, owner = OBJ_OWNER(o);
    OBJ_SPEED_X(o) = OBJ_SPEED_X(owner);
    OBJ_SPEED_Y(o) = OBJ_SPEED_Y(owner);
    if (OBJ_SPEED_Y(o)) effect_voice_6(1);
}
NATIVE(0xBEEEFD, go_with_owner, RTL, 0) { HERE; ASSUME(A_SLOT(OBJ_OWNER(CurObject))); go_with_owner(); }

/* $BE9702: how strongly the ground shakes, probably */
void set_shaking(u16 strength) { W16(0x1B0B) = size_of(strength); W16(0x1B0D) = 0; }
/* The original takes the sign from the flag N, which all six callers have from loading A. */
NATIVE(0xBE9702, set_shaking, RTS, X | Y) { ASSUME(cpu.n == cpu.a >> 15); set_shaking(cpu.a); }
NATIVE(0xBE96FE, set_shaking_far, RTL, X | Y) { ASSUME(cpu.n == cpu.a >> 15); set_shaking(cpu.a); }
NATIVE(0xBEEF15, shake_0200, RTL, 0) { HERE; set_shaking(0x0200); }
static void land_with_owner(void)
{
    u16 o = CurObject, fall = OBJ_FRAC_Y(OBJ_OWNER(o));
    OBJ_SPEED_X(o) = 0;
    set_shaking(fall);
    effect_voice_5(OBJ_FRAC_Y(OBJ_OWNER(o)) >= 0x4000 ? 0x15 : 0x08);
}
NATIVE(0xBEEF1C, land_with_owner, RTL, 0) { HERE; ASSUME(A_SLOT(OBJ_OWNER(CurObject))); land_with_owner(); }

/* ---- single ones -------------------------------------------------------------------------------------------------------- */
static void turn_upside_down(void) { OBJ_ATTR(CurObject) ^= FLIP_Y; }
NATIVE(0xBEA8DD, turn_upside_down, RTL, 0) { HERE; turn_upside_down(); }
NATIVE(0xBEA8D3, turn_round_far, RTL, 0) { HERE; turn_round(); }
static void sound_10_if_seen(void) { if (!out_of_picture()) effect_voice_6(0x10); }
NATIVE(0xBEB918, sound_10_if_seen, RTL, 0) { HERE; sound_10_if_seen(); }
NATIVE(0xBEB97F, goes_to_0f6, RTL, 0) { HERE; start_animation(0x0F6); }
NATIVE(0xBEBBE2, goes_to_03e, RTL, 0) { HERE; start_animation(0x03E); }
static void set_1E1D(void) { W16(0x1E1D) = 3; }
NATIVE(0xBEA8C4, set_1E1D, RTL, 0) { HERE; set_1E1D(); }

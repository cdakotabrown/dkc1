/* Enemies that do one simple thing: types $46 and $78, $4F, $4D, $0E, $4B, $50, $53-$56, $3F. docs/enemies1.md
 * Most have the same three parts: a movement by number (OBJ_STAGE), the animation, and what happens when a Kong touches them or they are beaten. */
#include "enemies1_own.h"

/* beaten: thrown up, in front of everything; nobody touches it any more, and it goes when it is outside */
static void thrown_up(u16 o, u16 state)
{
    OBJ_STATE(o) = state;
    OBJ_CONTACT(o) = 0;
    OBJ_SPEED_Y(o) = 0x0600;
    OBJ_LAYER(o) = 0x00F4;
}
/* the state after that; how is a movement */
static void fall_out_of_picture(u16 how) { move_by_number(how); step_animation(); remove_if_out(); }
#define FALLS 0x64

static void walk_on_and_hurt(void) { hurt_kong(); put_back_if_far_out(); }

/* ---- types $46 and $78: a jump of the second Kong and a roll do nothing to it but make it stop and laugh ---------------------------- */

/* $B68613: what was done to it; true: its frame is over */
static bool strong_one_takes_message(void)
{
    u16 o = CurObject, message = OBJ_MESSAGE(o);
    if (message == 0) return false;
    bool beaten = message == 0x20;                      /* something thrown */
    if (!beaten) {
        OBJ_MESSAGE(o) = 0;
        if (message != 4) {
            u16 who = OBJ_SENDER(o);
            W16(0x4C) = who;
            OBJ_SENDER(o) = 0;
            if (below(who, 6)) {
                /* quirk: without a sender (0) this is not the animal but the word in front of it, the buttons that are new */
                u16 animal = W16((u16)(0x0512 + who - 2));
                if (animal) { ASSUME(A_SLOT(animal)); beaten = OBJ_TYPE(animal) == RAMBI || OBJ_TYPE(animal) == WINKY; }
                if (!beaten) beaten = who == 2 && OBJ_ANIM_NUMBER(2) != 0x67;
            }
        }
    }
    if (beaten) {
        OBJ_MESSAGE(o) = 0;
        thrown_up(o, 1);
        start_animation(0x150);
        effect_voice_5(0x53);
        return true;
    }
    if (OBJ_STATE(o) != 2) {
        OBJ_OWN4(o) = OBJ_WANTED_X(o);                  /* the animation gives it back */
        OBJ_STATE(o) = 2;
        OBJ_SPEED_X(o) = 0;
        OBJ_WANTED_X(o) = 0;
        u16 sender = OBJ_SENDER(o);                     /* quirk: 0 by now, unless the message was 4 */
        ASSUME(IS_OBJECT(sender));
        if (!((OBJ_ATTR(sender) ^ OBJ_ATTR(o)) & FLIP_X)) OBJ_ATTR(o) ^= FLIP_X;        /* turns to who it was */
    }
    start_animation(0x151);
    effect_voice_5(0x63);
    return true;
}
NATIVE(0xB68613, strong_one_takes_message, RTS, C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = strong_one_takes_message(); }

/* $B685C0 */
static void type_46(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 3);
    switch (OBJ_STATE(o)) {
    case 0:
        move_by_number(OBJ_STAGE(o));
        step_animation();
        if (!strong_one_takes_message()) walk_on_and_hurt();
        break;
    case 1: fall_out_of_picture(FALLS); break;
    case 2:                                             /* stands and laughs */
        if (strong_one_takes_message()) break;
        move_by_number(0x65);
        step_animation();
        walk_on_and_hurt();
        break;
    }
}
NATIVE(0xB685C0, type_46, RTL, 0) { type_46(); }

/* ---- types $4F and $4D: any message is the end of them ---------------------------------------------------------------------------- */
static bool beaten_by_anything(u16 animation)
{
    u16 o = CurObject;
    if (OBJ_MESSAGE(o) == 0) return false;
    OBJ_MESSAGE(o) = 0;
    thrown_up(o, 1);
    start_animation(animation);
    return true;
}
/* $B68705, $B6876F */
static bool beaten_4f(void) { if (!beaten_by_anything(0x0FD)) return false; effect_voice_5(0x67); return true; }
NATIVE(0xB68705, beaten_4f, RTS, C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = beaten_4f(); }
static bool beaten_4d(void) { if (!beaten_by_anything(0x15C)) return false; sound_of_defeat(); return true; }
NATIVE(0xB6876F, beaten_4d, RTS, C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = beaten_4d(); }

static void simple_walker(bool (*beaten)(void))
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 2);
    if (OBJ_STATE(o) == 1) { fall_out_of_picture(FALLS); return; }
    move_by_number(OBJ_STAGE(o));
    step_animation();
    if (!beaten()) walk_on_and_hurt();
}
/* $B686CD, $B68738 */
NATIVE(0xB686CD, type_4f, RTL, 0) { simple_walker(beaten_4f); }
NATIVE(0xB68738, type_4d, RTL, 0) { simple_walker(beaten_4d); }

/* ---- type $0E: throws things, by a list ------------------------------------------------------------------------------------------- */
static void type_0e(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 3);
    if (OBJ_STATE(o) == 2) { fall_out_of_picture(FALLS); return; }
    if (was_hit()) {
        OBJ_STATE(o) = 2;
        OBJ_SPEED_Y(o) = 0x0500;
        OBJ_SPEED_X(o) = 0;
        OBJ_WANTED_X(o) = 0;
        OBJ_CONTACT(o) = 0;
        effect_voice_5(0x67);
        start_animation(0x0FD);
        return;
    }
    if (OBJ_STATE(o) == 1) step_animation();            /* and once more below: twice as fast while it throws */
    else if (COUNT_DOWN(OBJ_OWN1(o))) { OBJ_STATE(o) = 1; start_animation(0x0FC); return; }
    hurt_kong();
    step_animation();
    put_back_if_far_out();
}
NATIVE(0xB6BAB1, type_0e, RTL, 0) { type_0e(); }

/* A list goes on elsewhere when its next word is negative: the word behind it says where */
static u16 next_record(u16 record)
{
    return word(record) & 0x8000 ? word(record + 2) : record;
}

/* $B6BB2A: called by the animation. Records of 3 words: how long until the next one, speed of this one sideways and upwards. */
static void throw_from_list(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o));
    own_bank();
    ASSUME(OBJ_OWN2(o) >= 0x8EE2 && OBJ_OWN2(o) < 0x8F94);      /* all lists that scripts of this type name, followed to their ends, lie there without a gap */
    u16 record = next_record(OBJ_OWN2(o));
    OBJ_OWN1(o) = word(record);
    if (make_touchable(0x86FF)) {
        OBJ_SPEED_X(NewObject) = word(record + 2);
        OBJ_SPEED_Y(NewObject) = word(record + 4);
        OBJ_OWN2(o) = record + 6;
    }
    own_bank();
}
NATIVE(0xB6BB2A, throw_from_list, RTL, 0) { throw_from_list(); }

/* ---- type $4B: flies to and fro, up and down, by a list of commands, and throws -------------------------------------------------------
 * OBJ_OWN3 = x it swings about, OBJ_OWN4 = y of the start, OBJ_OWN5 = y it goes to, OBJ_OWN6 = how fast, OBJ_OWN2 = place in the list */
enum { FLY_BEGINS, FLY_GOES, FLY_WAITS, FLY_THROWS, FLY_HAS_THROWN, FLY_FALLS };

/* $B694F8 */
static void look_at_kong(void) { u16 kong = kong_now(); look_to(CurObject, OBJ_X(kong) - OBJ_X(CurObject)); }
NATIVE(0xB694F8, fly_look_at_kong, RTS, X) { ASSUME(IS_OBJECT(CurObject)); look_at_kong(); cpu.x = CurObject; }

/* $B69513: back to OBJ_OWN3, so that it swings about it */
static void swing(void)
{
    u16 o = CurObject, off = OBJ_X(o) - OBJ_OWN3(o);
    if (off) OBJ_WANTED_X(o) = off & 0x8000 ? 0x0200 : -0x0200;
}
NATIVE(0xB69513, swing, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); swing(); }

/* $B6953A: the next command of the list, bytes */
static void fly_command(void)
{
    u16 o = CurObject, at = OBJ_OWN2(o), goal;
    own_bank();
    for (;;) {
        ASSUME(at >= 0x88EB && at < 0x89AE);           /* all lists that scripts of this type name, followed to their ends, lie there without a gap; then those of type $50 begin */
        u8 command = byte(at++);
        ASSUME(command < 5);                            /* the table $B6954E */
        switch (command) {
        case 4: OBJ_OWN6(o) = word(at); at += 2; continue;
        case 3: at = word(at); continue;
        case 0:
            OBJ_STAGE(o) = byte(at++);
            OBJ_STATE(o) = FLY_WAITS;
            break;
        case 1:
            goal = OBJ_OWN5(o) = OBJ_OWN4(o) + byte(at++);
            OBJ_WANTED_Y(o) = OBJ_SPEED_Y(o) = below(goal, OBJ_Y(o)) ? -OBJ_OWN6(o) : OBJ_OWN6(o);
            OBJ_ANIM_SPEED(o) = 0x0200;
            OBJ_STATE(o) = FLY_GOES;
            break;
        case 2:
            OBJ_STATE(o) = FLY_THROWS;
            start_animation(0x0FF);                     /* calls throw_forward, then sets the state */
            own_bank();
            break;
        }
        OBJ_OWN2(o) = at;
        return;
    }
}
NATIVE(0xB6953A, fly_command, RTS, X) { ASSUME(IS_OBJECT(CurObject)); fly_command(); cpu.x = CurObject; }

/* $B693EE */
static void type_4b(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 6);
    u16 state = OBJ_STATE(o);
    if (state == FLY_FALLS) { fall_out_of_picture(FALLS); return; }
    if (was_hit()) {
        OBJ_STATE(o) = FLY_FALLS;
        OBJ_SPEED_Y(o) = 0x0500;
        OBJ_CONTACT(o) = 0;
        start_animation(0x100);
        effect_voice_5(0x66);
        return;
    }
    switch (state) {
    case FLY_BEGINS:
        OBJ_OWN5(o) = OBJ_OWN4(o) = OBJ_Y(o);
        OBJ_OWN3(o) = OBJ_X(o);
        OBJ_WANTED_X(o) = 0;
        OBJ_SPEED_X(o) = 0x0040;
        fly_command();
        return;
    case FLY_GOES: {
        bool passed = below(OBJ_OWN5(o), OBJ_Y(o));
        if (negative(OBJ_WANTED_Y(o)) ? passed : !passed) break;
        OBJ_ANIM_SPEED(o) = 0x0100;
        OBJ_WANTED_Y(o) = 0;
        OBJ_SPEED_Y(o) = 0;
        look_at_kong();
        fly_command();
        break;
    }
    case FLY_WAITS:
        OBJ_Y(o) = OBJ_OWN3(o) - OBJ_X(o) + OBJ_OWN5(o);        /* as it swings to the left it rises */
        if (COUNT_DOWN(OBJ_STAGE(o))) fly_command();
        look_at_kong();
        break;
    case FLY_THROWS: OBJ_Y(o) = OBJ_OWN3(o) - OBJ_X(o) + OBJ_OWN5(o); break;
    case FLY_HAS_THROWN: fly_command(); break;
    }
    hurt_kong();
    approach_y(0);
    swing();
    approach_x_plain(1);
    step_both();
    step_animation();
    put_back_if_far_out();
}
NATIVE(0xB693EE, type_4b, RTL, 0) { type_4b(); }

/* $B695D1: called by the animation $0FF */
static void throw_forward(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o));
    if (make_touchable(0x8CED)) OBJ_SPEED_X(NewObject) = ahead(o, 0x0300);
}
NATIVE(0xB695D1, throw_forward, RTL, 0) { throw_forward(); }

/* ---- type $50: holds a missile (OBJ_OWN1) and throws it, by a list ---------------------------------------------------------------- */

/* $B69BBF: beaten, it lets go of it */
static void drop_missile(void)
{
    u16 missile = OBJ_OWN1(CurObject);
    if (missile == 0) return;
    ASSUME(IS_OBJECT(missile));
    OBJ_MESSAGE(missile) = 0x80;
    OBJ_SPEED_X(missile) = OBJ_WANTED_X(missile) = ahead(missile, 0x0200);
    OBJ_SPEED_Y(missile) = -0x0100;
}
NATIVE(0xB69BBF, drop_missile, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); drop_missile(); }

/* $B69B44. It never looks whether it is outside of the picture; it only goes when it has been beaten. */
static void type_50(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 3);
    if (OBJ_STATE(o) == 1) { fall_out_of_picture(0x6B); return; }
    if (was_hit()) {
        drop_missile();
        thrown_up(o, 1);
        OBJ_LIST_PLACE(o) = NOT_FROM_LIST;
        start_animation(0x168);
        return;
    }
    if (OBJ_STATE(o) == 0 && COUNT_DOWN(OBJ_OWN5(o))) { OBJ_STATE(o) = 2; start_animation(0x167); return; }
    step_animation();
    hurt_kong();
}
NATIVE(0xB69B44, type_50, RTL, 0) { type_50(); }

/* $B69BE7: called by the animation. Records of 2 words: speed of the next throw, how long until then. */
static void next_throw(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o));
    own_bank();
    ASSUME(OBJ_OWN2(o) >= 0x89AE && OBJ_OWN2(o) < 0x8A4E && !((OBJ_OWN2(o) - 0x89AE) & 3));     /* 40 records, and each of the ten "go to" leads to the beginning of one (read in the ROM) */
    u16 record = next_record(OBJ_OWN2(o));
    OBJ_OWN4(o) = word(record);
    OBJ_OWN5(o) = word(record + 2);
    OBJ_OWN2(o) = record + 4;
}
NATIVE(0xB69BE7, next_throw, RTL, 0) { next_throw(); }

/* ---- under water: types $53-$55 swim by a movement, $56 to and fro or slowly down ------------------------------------------------------ */

/* $B6A9A4 */
static u16 beaten_animation(void)
{
    u16 type = OBJ_TYPE(CurObject);
    return type == 0x55 ? 0x171 : type == 0x53 ? 0x16C : 0x174;
}
NATIVE(0xB6A9A4, beaten_animation, RTS, A) { ASSUME(cpu.x == CurObject && IS_OBJECT(CurObject)); cpu.a = beaten_animation(); }

/* $B6A94D */
static void type_53(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 2);
    if (OBJ_STATE(o) == 1) { fall_out_of_picture(FALLS); return; }
    if (was_hit()) { thrown_up(o, 1); start_animation(beaten_animation()); return; }
    move_by_number(OBJ_STAGE(o));
    step_animation();
    hurt_kong_always();
    put_back_if_far_out();
}
NATIVE(0xB6A94D, type_53, RTL, 0) { type_53(); }

/* $B6A9BD */
static void type_56(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o) && o != 0);
    if (was_hit()) { thrown_up(o, 2); start_animation(0x16E); return; }
    approach_x_plain(2);
    if (OBJ_STATE(o) == 0) approach_y(2);
    else if (OBJ_STATE(o) == 1) {
        u16 speed = OBJ_SPEED_Y(o) - 0x16;
        OBJ_SPEED_Y(o) = negative(speed) && speed < (u16)-0x180 ? -0x180 : speed;
    }
    else { fall_out_of_picture(FALLS); return; }
    hurt_kong_always();
    step_both();
    step_animation();
    put_back_if_far_out();
}
NATIVE(0xB6A9BD, type_56, RTL, 0) { type_56(); }

/* ---- type $3F: a piece that flies away ----------------------------------------------------------------------------------------------- */
static void type_3f(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o) && o != 0);
    move_by_number(OBJ_STAGE(o));
    step_animation();
    remove_sharing_if_out();
}
NATIVE(0xB6A93B, type_3f, RTL, 0) { type_3f(); }

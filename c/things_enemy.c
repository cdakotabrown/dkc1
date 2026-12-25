/* Enemies: types $05, $06, $10, $18, $19, $1A, $20, $29, $2F. docs/things.md, "Enemies" */
#include "things.h"
#include "player.h"
#include "levelrun.h"
#include "things_ext.h"

enum { GOES, FALLS };                   /* OBJ_STATE of all of them; the others are each type's own */
enum { BUMPED = 4 };                    /* OBJ_MESSAGE: by a Kong who jumped on one that this does not defeat, probably */
enum { MOVE_FALL = 0x64, MOVE_BUMPED = 0x65 };          /* numbers for move_by_number() */

static u16 here(void) { ASSUME(IS_OBJECT(CurObject)); return CurObject; }
static void move(void) { move_by_number(OBJ_STAGE(CurObject)); }

/* no contact any more, up a little and out of the picture, before everything */
static void begin_to_fall(u16 animation)
{
    u16 o = CurObject;
    OBJ_STATE(o) = FALLS;
    OBJ_CONTACT(o) = 0;
    OBJ_SPEED_Y(o) = 0x0600;
    OBJ_LAYER(o) = 0xF4;
    start_animation(animation);
}
static void drop_defeated(void) { move_by_number(MOVE_FALL); step_animation(); remove_if_out(); }

/* away from the one who bumped it; its own speed is kept in OBJ_OWN4 */
static void begin_to_slide(u16 animation)
{
    u16 o = CurObject, by = OBJ_SENDER(o);
    ASSUME(IS_OBJECT(by));
    OBJ_OWN4(o) = OBJ_WANTED_X(o);
    OBJ_SPEED_X(o) = OBJ_ATTR(by) & FLIP_X ? -0x0400 : 0x0400;
    OBJ_WANTED_X(o) = 0;
    start_animation(animation);
}

/* ---- type $05, the most common one ---- */
static void run_walker(void)
{
    enum { WAITS = 2, SITS_INSIDE = 3 };
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 4);                           /* table $BFF165 */
    switch (OBJ_STATE(o)) {
    case GOES:
        move();
        step_animation();
        if (take_defeat()) { begin_to_fall(0xEA); return; }
        hurt_unless_beaten();
        put_back_if_far_out();
        return;
    case FALLS: drop_defeated(); return;
    case WAITS: {                                       /* until it is OBJ_OWN5 pixels or less inside the picture's left side */
        u16 across = OBJ_X(o) - CameraX;
        if (!negative(across) && negative(across - OBJ_OWN5(o))) OBJ_STATE(o) = GOES;
        return;
    }
    case SITS_INSIDE: {                                 /* OBJ_OWN1: something of bank $B6 that throws it out, and waits for OBJ_OWN1 of its own to become $FFFF */
        bool defeated = take_defeat();
        u16 home = OBJ_OWN1(o);
        ASSUME(IS_OBJECT(home));
        if (defeated) {
            OBJ_OWN1(home) = 0xFFFF;
            OBJ_SMOOTHING(o) = 0;
            begin_to_fall(0xEA);
            return;
        }
        if (!negative(OBJ_OWN6(o))) return;
        OBJ_OWN1(home) = 0xFFFF;
        put_back_if_far();
        return;
    }
    }
}
NATIVE(0xBFF15A, run_walker, RTL, 0) { run_walker(); }

/* ---- type $06: a jump only bumps it ---- */
static void take_message_06(u16 message)
{
    OBJ_MESSAGE(CurObject) = 0;
    if (message == BUMPED) {
        OBJ_STATE(CurObject) = 2;
        begin_to_slide(0xF0);
        effect_voice_5(0x28);
    } else {
        begin_to_fall(0xEE);
        effect_voice_5(0x48);
    }
}
static void run_type_06(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 3);                           /* table $BFC874 */
    switch (OBJ_STATE(o)) {
    case GOES:
        move();
        slope_pushes();
        step_animation();
        if (OBJ_MESSAGE(o)) { take_message_06(OBJ_MESSAGE(o)); return; }
        hurt_unless_beaten();
        put_back_if_far_out();
        return;
    case FALLS: drop_defeated(); return;
    case 2: {                                           /* slides: its messages are not looked at. On ground of shape 6 or in the air it is defeated */
        move_by_number(MOVE_BUMPED);
        slope_pushes();
        bool stands = OBJ_TOUCHES(o) & 1;
        u16 shape = OBJ_GROUND_SHAPE(o) & 0x0F;
        if (stands && shape != 6) { step_animation(); return; }
        take_message_06(stands ? shape : OBJ_TOUCHES(o) >> 1);          /* quirk: what was in A counts as the message */
        OBJ_SPEED_Y(o) = 0;
        return;
    }
    }
}
NATIVE(0xBFC869, run_type_06, RTL, 0) { run_type_06(); }

/* ---- type $29 ---- */
static void run_type_29(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 3);                           /* table $BFC7F6 */
    switch (OBJ_STATE(o)) {
    case GOES:
        move();
        step_animation();
        if (OBJ_MESSAGE(o)) {                           /* any message */
            OBJ_MESSAGE(o) = 0;
            begin_to_fall(0x0121);
            sound_of_defeat();
            return;
        }
        if (negative(OBJ_Y(o))) { remove_object(); return; }            /* fallen into a hole */
        hurt_unless_beaten();
        put_back_if_far_out();
        return;
    case FALLS: drop_defeated(); return;
    case 2: move_by_number(MOVE_BUMPED); step_animation(); return;      /* set by nothing that was found */
    }
}
NATIVE(0xBFC7EB, run_type_29, RTL, 0) { run_type_29(); }

/* ---- type $1A: rolling into it does not help ---- */
static void run_type_1A(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 2);                           /* table $BFE0CF */
    if (OBJ_STATE(o) == FALLS) { drop_defeated(); return; }
    move();
    step_animation();
    if (take_defeat()) { begin_to_fall(0x010A); return; }
    if (!hurt_unless_from_barrel()) { put_back_if_far_out(); return; }
    bool left = negative(OBJ_X(OtherObject) - OBJ_X(o));                /* it turns to the one it has hurt */
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~FLIP_X) | (left ? FLIP_X : 0);
    start_animation(0x0109);
}
NATIVE(0xBFE0C4, run_type_1A, RTL, 0) { run_type_1A(); }

/* ---- type $19: flies on a course ---- */
static void run_flyer(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 2);                           /* table $BFE141 */
    if (OBJ_STATE(o) == FALLS) { drop_defeated(); return; }
    if (take_defeat()) { begin_to_fall(0x0114); return; }
    move();
    step_animation();
    hurt_on_touch();
    put_back_if_far_out();
}
NATIVE(0xBFE136, run_flyer, RTL, 0) { run_flyer(); }

/* ---- type $20: the same, and nothing defeats it ---- */
static void run_type_20(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 2);                           /* table $BFDA56 */
    if (OBJ_STATE(o) == FALLS) { drop_defeated(); return; }  /* set by nothing that was found */
    move();
    step_animation();
    hurt_on_touch();
    put_back_if_far_out();
}
NATIVE(0xBFDA4B, run_type_20, RTL, 0) { run_type_20(); }

/* ---- type $10: bounces along ---- */
static void run_bouncer(void)
{
    enum { RISES = 1, FLIES = 2 };
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 3);                           /* table $BFDAA4 */
    if (OBJ_MESSAGE(o)) {
        OBJ_MESSAGE(o) = 0;
        remove_object();
        return;
    }
    switch (OBJ_STATE(o)) {
    case GOES:
        fall(o);
        take_touches();
        move_with_ground();
        if (has_landed()) {
            OBJ_SPEED_Y(o) = 0x0500;
            effect_voice_5(8);
            OBJ_STATE(o) = RISES;
            OBJ_LAST_Y(o) = OBJ_Y(o);
            return;
        }
        break;
    case RISES: {                                       /* the ground does not count until it is $30 pixels below where it bounced */
        fall(o);
        step_x();
        bool carry = step_y();                          /* quirk: the subtraction goes on with this carry */
        u16 below_it = OBJ_LAST_Y(o) - OBJ_Y(o) - !carry;
        if (!negative(below_it) && !negative(below_it - 0x30)) {
            OBJ_TOUCHES(o) = 0;
            OBJ_STATE(o) = GOES;
            return;
        }
        break;
    }
    case FLIES: step_both(); break;
    }
    place_numbered_box(6);
    if (touches_played_kong(1)) strike_kong();
    step_animation();
    remove_if_out();
}
NATIVE(0xBFDA99, run_bouncer, RTL, 0) { run_bouncer(); }

/* ---- type $18: something to stand on that breaks when it is hit ---- */
static void break_it(void)
{
    u16 o = CurObject;
    OBJ_CONTACT(o) = 0;
    OBJ_MESSAGE(o) = 0;
    OBJ_STATE(o) = 1;
    start_animation(0x0112);
    effect_voice_5(0x11);
}
/* $BFD46C: $14 to each side, $22 above, and at most 8 lower */
static void hold_kong(void)
{
    u16 o = CurObject, kong = which_kong();
    ASSUME(kong == 2 || kong == 4);
    u16 left = OBJ_X(o) - 0x14;
    if (!negative(left - OBJ_X(kong)) || negative(left + 0x28 - OBJ_X(kong)) || !negative(OBJ_SPEED_Y(kong))) return;
    u16 deep = OBJ_Y(o) + 0x22 - OBJ_Y(kong);
    if (negative(deep) || deep >= 8) return;
    OBJ_Y(kong) += deep;
    OBJ_SPEED_Y(kong) = 0xFF00;
    OBJ_GROUND_GAP(kong) = 0;
    OBJ_TOUCHES(kong) |= 0x10;
}
static void run_type_18(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 4);                           /* table $BFD3EC */
    switch (OBJ_STATE(o)) {
    case 0:
        if (OBJ_MESSAGE(o)) break_it();
        take_touches();
        move_with_ground();
        hold_kong();
        put_back_if_out();
        return;
    case 1: step_animation(); return;                   /* its script goes on to state 2, probably */
    case 2: step_animation(); collect_if_out(); return;
    case 3:                                             /* in water, by the way it moves; set by nothing that was found */
        place_picture_box();
        if (touches_played_kong(1)) { break_it(); return; }
        take_touches();
        swim_with_ground();
        put_back_if_out();
        return;
    }
}
NATIVE(0xBFD3E1, run_type_18, RTL, 0) { run_type_18(); }

/* ---- type $2F: rolls along the ground and turns at walls ---- */
static bool take_message_2F(void)
{
    u16 o = CurObject, message = OBJ_MESSAGE(o);
    if (message == 0) return false;
    OBJ_MESSAGE(o) = 0;
    if (message != BUMPED) {
        begin_to_fall(0x013A);
        effect_voice_5(0x47);
    } else {
        OBJ_SPEED_Y(o) = 0x0400;
        OBJ_STATE(o) = 4;
        OBJ_PROOF(o) &= ~3;                             /* from now on a jump or a roll defeats it */
        begin_to_slide(0x013C);
    }
    sound_of_defeat();
    return true;
}
static void run_type_2F(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 5);                           /* table $BFF040 */
    switch (OBJ_STATE(o)) {
    case GOES:
        if (OBJ_TOUCHES(o) & 2) OBJ_WANTED_X(o) = OBJ_OWN3(o) = -OBJ_OWN3(o);
        fall(o);
        approach_x_plain(1);
        take_touches();
        move_with_ground();
        step_animation();
        if (take_message_2F()) return;
        hurt_unless_beaten();
        put_back_if_out();
        return;
    case FALLS: drop_defeated(); return;
    case 2:                                             /* begins: waits for its speed until the animation sets state 0, probably */
        OBJ_OWN3(o) = OBJ_WANTED_X(o);
        OBJ_STATE(o)++;
        OBJ_WANTED_X(o) = 0;
        return;
    case 3:
        if (take_message_2F()) return;
        fall_slowly(o);
        take_touches();
        move_with_ground();
        step_animation();
        hurt_unless_beaten();
        put_back_if_far_out();
        return;
    case 4:                                             /* bumped */
        if (take_message_2F()) return;
        fall(o);
        approach_x_plain(1);
        take_touches();
        move_with_ground();
        step_animation();
        put_back_if_far_out();
        return;
    }
}
NATIVE(0xBFF035, run_type_2F, RTL, 0) { run_type_2F(); }

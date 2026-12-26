/* Type $38: a barrel that a Kong gets into and that shoots him away. docs/things.md, "Shooting barrels" */
#include "things.h"
#include "player.h"
#include "levelrun.h"
#include "things_ext.h"

#define BonusExit       W16(0x0565)
#define KONG_GOES_TO(k) W16(0x1705 + (k))
/* OBJ_OWN1 middle of its course, OBJ_OWN2 how far: before it in the high byte, behind in the low one
 * OBJ_OWN4 angle now, OBJ_OWN5 the angle for shooting in the high byte, the one at rest in the low one ($00 up, $40 right); OBJ_ANIM_SPEED how fast it turns
 * OBJ_OWN6 frames left; OBJ_STEP frames until it shoots, or for a way out: exit and level
 * OBJ_LAST_X what the Kong gets as OBJ_OWN1 and OBJ_OWN2, OBJ_LAST_Y speed of the shot, OBJ_STAGE the Kong inside */
enum {                                  /* OBJ_OWN3 */
    MOVES_AT_ONCE = 0x0001, MOVES_WHEN_ENTERED = 0x0002, OTHER_PICTURES = 0x0004, UPRIGHT = 0x0008, ASLANT = 0x0010, TURNS_ON = 0x0020, MOVES = 0x0040, WAY_OUT = 0x0080,
    SETS_FLAG_10 = 0x0100, OTHERS_WAIT = 0x0200, TURNS_BOTH_WAYS = 0x0400, ONLY_ONCE = 0x0800, NOT_KONG_1 = 0x1000, NOT_KONG_2 = 0x2000, PRESSED = 0x4000
};
enum { BEGINS, EMPTY, ENTERED, TURNS, SHOOTS, EMPTY_AGAIN, TURNS_BACK, NOTHING, SPINS, WAITS, TURNS_TO, WAITS_THERE };   /* OBJ_STATE */

static u16 here(void) { ASSUME(IS_OBJECT(CurObject)); return CurObject; }
static u16 kong_inside(u16 o) { ASSUME(OBJ_STAGE(o) == 2 || OBJ_STAGE(o) == 4); return OBJ_STAGE(o); }  /* set when he gets in, before the states that ask */
static u16 sixteenth(u16 angle) { return (u16)(angle + 0x0AAA) >> 12; }                                 /* the nearest of 16 directions */

/* ---- its course: $BFE95E ---- */
static u16 turned_round(u16 v) { return -v; }
static void move_level(u16 o)
{
    u16 end;
    bool past;
    if (negative(OBJ_WANTED_X(o))) { end = W16(0x0076) = OBJ_OWN1(o) - (OBJ_OWN2(o) >> 8); past = below(OBJ_X(o), end); }
    else { end = (OBJ_OWN2(o) & 0xFF) + OBJ_OWN1(o); past = below(end, OBJ_X(o)); }
    if (past) { OBJ_X(o) = end; OBJ_WANTED_X(o) = turned_round(OBJ_WANTED_X(o)); }
    if (OBJ_OWN3(o) & ASLANT) OBJ_SPEED_Y(o) = -OBJ_SPEED_X(o);
    step_both();
    approach_x_plain(2);
}
static void move_upright(u16 o)
{
    u16 end;
    bool past;
    if (negative(OBJ_WANTED_Y(o))) { end = W16(0x0076) = OBJ_OWN1(o) - (OBJ_OWN2(o) >> 8); past = below(OBJ_Y(o), end); }
    else { end = (OBJ_OWN2(o) & 0xFF) + OBJ_OWN1(o); past = below(end, OBJ_Y(o)); }
    if (past) { OBJ_Y(o) = end; OBJ_WANTED_Y(o) = turned_round(OBJ_WANTED_Y(o)); }
    if (OBJ_OWN3(o) & ASLANT) OBJ_SPEED_X(o) = OBJ_SPEED_Y(o);
    step_both();
    approach_y(2);
}
static void move(void)
{
    u16 o = CurObject;
    if (!(OBJ_OWN3(o) & MOVES)) return;
    if (OBJ_OWN3(o) & UPRIGHT) move_upright(o);
    else move_level(o);
}

/* ---- pictures and angles ---- */
/* $BFE7DD: the picture for its angle. One that is only for the other Kong is not shown */
static void show(void)
{
    enum { PICTURES_A = 0xBED9B5, PICTURES_B = 0xBED9D5 };              /* 16 words each */
    u16 o = CurObject, only = OBJ_OWN3(o) & (NOT_KONG_1 | NOT_KONG_2);
    if (only && ActiveKong == (only & NOT_KONG_1 ? 1 : 2)) { OBJ_PICTURE(o) = 0; return; }
    OBJ_PICTURE(o) = rom16((OBJ_OWN3(o) & OTHER_PICTURES ? PICTURES_A : PICTURES_B) + 2 * sixteenth(OBJ_OWN4(o)));
}
/* $BFE7C8 */
static void hold(void)
{
    u16 o = CurObject;
    if (OBJ_STAGE(o) == 0) return;
    u16 kong = kong_inside(o);
    OBJ_X(kong) = OBJ_X(o);
    OBJ_Y(kong) = OBJ_Y(o);
}
static void show_and_hold(void) { show(); hold(); }
/* $BFE848: true: it is there */
static bool turn_to(u16 angle)
{
    u16 o = CurObject, speed = OBJ_ANIM_SPEED(o);
    W16(0x0076) = angle;
    if (!negative(OBJ_OWN4(o) - angle - 1)) {
        OBJ_OWN4(o) -= speed;
        if (!below(OBJ_OWN4(o), angle)) return false;
    } else {
        OBJ_OWN4(o) += speed;
        if (below(OBJ_OWN4(o), angle)) return false;
    }
    OBJ_OWN4(o) = angle;
    return true;
}
static bool turn_to_shoot(void) { return turn_to(OBJ_OWN5(CurObject) & 0xFF00); }
static bool turn_to_rest(void)  { return turn_to(OBJ_OWN5(CurObject) << 8); }
static void change_angles(u16 o) { OBJ_OWN5(o) = OBJ_OWN5(o) << 8 | OBJ_OWN5(o) >> 8; }

/* $BFE4B9: the camera looks to where it will shoot */
static void look_ahead(void)
{
    enum { AHEAD = 0xBFE4DB };          /* 16 words, by the upper four bits of the angle */
    u16 o = CurObject;
    CamAhead = OBJ_OWN3(o) & TURNS_BOTH_WAYS ? 0x0050 : rom16(AHEAD + 2 * (OBJ_OWN5(o) >> 12));
}

/* ---- in and out ---- */
/* $BFEA29 */
static bool kong_gets_in(void)
{
    place_picture_box();
    if (!touches_played_kong(0x41)) return false;
    u16 kong = OtherObject;
    ASSUME(kong == 2 || kong == 4);
    switch (OBJ_STATE(kong)) {
    case ST_MOUNTING: case ST_WAIT_START: case ST_SWIM_WAIT_START: case ST_TAKEOVER: case ST_TAKEOVER_WAIT: case ST_PLAYS: return false;
    }
    u16 flags = OBJ_OWN3(CurObject);
    if (flags & NOT_KONG_1) return kong != 2;
    return !(flags & NOT_KONG_2) || kong != 4;
}
static void take_in(void)
{
    u16 o = CurObject;
    shorten_way();
    effect_voice_6(0x26);
    make_quiet(0x884B);
    let_go_of_carried();
    OBJ_OWN3(o) &= ~PRESSED;
    if (OBJ_OWN3(o) & SETS_FLAG_10) GameFlags |= 0x10; else GameFlags &= ~0x10;
    u16 kong = OBJ_STAGE(o) = OtherObject;
    OBJ_STATE(kong) = ST_IN_BARREL;
    OBJ_CONTACT(kong) = 0;
    OBJ_MESSAGE(kong) = 0;
    OBJ_SPEED_X(kong) = OBJ_WANTED_X(kong) = 0;
    OBJ_SPEED_Y(kong) = 0;
    OBJ_TOUCHES(kong) = 0;
    OBJ_STATE(o)++;
    OBJ_OWN6(o) = 1;
    look_ahead();
}
static void move_from_now_on(u16 o) { OBJ_OWN3(o) |= (OBJ_OWN3(o) & MOVES_WHEN_ENTERED) << 5; }
/* $BFE7A7 */
static void begin_to_move(void)
{
    u16 o = CurObject;
    move_from_now_on(o);
    if (OBJ_OWN3(o) & OTHERS_WAIT) ObjectsWait = 1;
}
static bool pressed(void)               /* $BFE885: now, or while it was turning */
{
    u16 o = CurObject;
    return OBJ_OWN3(o) & PRESSED || KONG_PRESSED(kong_inside(o) - 2) & 0xC000;
}
static void shoot_now(void)
{
    show_and_hold();
    OBJ_STATE(CurObject) = SHOOTS;
    OBJ_OWN6(CurObject) = 1;
}

/* $BFE89C: CurObject is the Kong */
static void begin_flight(void)
{
    u16 kong = CurObject, k = CurKong;
    if (KONG_ANIMAL(k) == 0) {
        start_animation_of_kong(0x17);
        OBJ_ANIM_SPEED(kong) = 0x0200;
        OBJ_ANIM_TIME(kong) = 0;
        return;
    }
    u16 state = OBJ_STATE(kong), own1 = OBJ_OWN1(kong), own2 = OBJ_OWN2(kong);
    shoot_kong();                                      /* also changes the Kong's state and OBJ_OWN1, OBJ_OWN2 */
    CurObject = kong;
    CurKong = k;
    if (KONG_ANIMAL(k)) start_rider_animation(0x22);
    OBJ_OWN2(kong) = own2;
    OBJ_OWN1(kong) = own1;
    OBJ_STATE(kong) = state;
}
/* $BFE938: a sine times the speed in the high byte of $76, a quarter of it */
static u16 times_speed(u16 wave)
{
    reg16(0x4202, magnitude(wave) | W16(0x0076));
    u16 speed = regr16(0x4216) >> 2;
    return negative(wave) ? -speed : speed;
}
static void give_speed(u16 kong)                        /* $BFE8F4 */
{
    u16 o = CurObject;
    cpu.db = 0xBF;
    W16(0x0076) = OBJ_LAST_Y(o) << 8;
    u16 angle = W16(0x0078) = sixteenth(OBJ_OWN4(o)) << 4;
    OBJ_SPEED_X(kong) = times_speed(sine(angle));
    OBJ_ATTR(kong) = (OBJ_ATTR(kong) & ~FLIP_X) | (negative(OBJ_SPEED_X(kong)) ? FLIP_X : 0);
    OBJ_SPEED_Y(kong) = times_speed(cosine(angle));
}
static u16 eighth(u16 v) { return (u16)((s16)v >> 3); }
static void make_smoke(u16 kong)                        /* $BFE6A1 */
{
    if (!make_quiet(0x89D1)) return;
    ASSUME(kong == 2 || kong == 4);                     /* its only caller, $BFE68F, comes from $BFE8F4, which leaves the Kong inside in Y (OBJ_STAGE, `tay` at $BFE904): kong_inside() */
    OBJ_SPEED_X(NewObject) = eighth(OBJ_SPEED_X(kong));
    OBJ_SPEED_Y(NewObject) = eighth(OBJ_SPEED_Y(kong));
}
NATIVE(0xBFE6A1, make_smoke, RTS, 0) { make_smoke(cpu.y); }
static void leave_level_by(u16 o, u16 kong)
{
    enum { LEVEL_FLAGS = 0x81D102 };                    /* a word for each level */
    u16 level = OBJ_STEP(o) & 0xFF;
    BonusExit = OBJ_STEP(o) >> 8;
    KONG_GOES_TO(kong - 2) = level;
    if (!(rom16(LEVEL_FLAGS + 2 * level) & 0x0800) && OBJ_BONUS_NUMBER(o)) mark_level(OBJ_BONUS_NUMBER(o), false);
    OBJ_STATE(kong) = ST_SHOT_AWAY;
    OBJ_CONTACT(kong) = 1;
    mark_collected();
}
static void shoot(void)
{
    u16 o = CurObject;
    KONG_FLAGS(which_kong() - 2) &= ~(KF_B_HELD | KF_OWN_GRAVITY);
    OBJ_STATE(o)++;
    OBJ_OWN6(o) = 0x20;
    if (OBJ_OWN3(o) & OTHERS_WAIT) ObjectsWait &= ~1;
    u16 kong = kong_inside(o);
    OBJ_CONTACT(kong) = CONTACT_NORMAL;
    if (OBJ_OWN3(o) & WAY_OUT) leave_level_by(o, kong);
    else OBJ_STATE(kong) = ST_SHOT;
    OBJ_OWN1(kong) = OBJ_LAST_X(o) >> 8;                /* frames of flight without gravity, probably */
    OBJ_OWN2(kong) = OBJ_LAST_X(o) & 0xFF;
    effect_voice_5(4);
    CurObject = kong;
    CurKong = kong - 2;
    begin_flight();
    CurObject = o;
    if ((OBJ_OWN3(o) & (OTHER_PICTURES | TURNS_ON)) == (OTHER_PICTURES | TURNS_ON)) OBJ_OWN4(o) = (OBJ_OWN4(o) + 0x0AAA) & 0xE000;       /* one that spins: eight directions */
    show();
    give_speed(kong);
    make_smoke(kong);
    if (OBJ_OWN3(o) & ONLY_ONCE) remove_object();
}

/* ---- the states ---- */
static void begin(void)
{
    u16 o = CurObject, speed = OBJ_WANTED_X(o), beside = OBJ_OWN3(o) & ASLANT ? speed : 0;
    if (OBJ_OWN3(o) & UPRIGHT) {
        OBJ_OWN1(o) = OBJ_Y(o);
        OBJ_WANTED_Y(o) = OBJ_SPEED_Y(o) = speed;
        OBJ_SPEED_X(o) = beside;
    } else {
        OBJ_OWN1(o) = OBJ_X(o);
        OBJ_SPEED_X(o) = speed;
        OBJ_SPEED_Y(o) = beside;
    }
    OBJ_OWN3(o) = (OBJ_OWN3(o) & ~MOVES) | (OBJ_OWN3(o) & MOVES_AT_ONCE ? MOVES : 0);
    OBJ_STATE(o)++;
    OBJ_OWN4(o) = OBJ_OWN5(o) << 8;
    show();
}
static void entered(void)
{
    u16 o = CurObject;
    move();
    show_and_hold();
    if (!negative(--OBJ_OWN6(o))) return;
    u16 flags = OBJ_OWN3(o);
    if ((flags & (TURNS_BOTH_WAYS | TURNS_ON | OTHER_PICTURES)) == (TURNS_ON | OTHER_PICTURES)) { OBJ_STATE(o) = SPINS; move_from_now_on(o); }
    else if (flags & TURNS_BOTH_WAYS) OBJ_STATE(o) = TURNS_TO;
    else OBJ_STATE(o)++;
}
static void turn(void)
{
    u16 o = CurObject;
    if (pressed()) OBJ_OWN3(o) |= PRESSED;
    move();
    bool there = turn_to_shoot();
    show_and_hold();
    if (!there) return;
    begin_to_move();
    u16 flags = OBJ_OWN3(o);
    if ((flags & (TURNS_BOTH_WAYS | TURNS_ON | OTHER_PICTURES)) == OTHER_PICTURES) { OBJ_STATE(o) = WAITS; OBJ_OWN6(o) = OBJ_STEP(o); return; }
    if (flags & TURNS_BOTH_WAYS) { change_angles(o); OBJ_STATE(o) = ENTERED; OBJ_OWN6(o) = 0x10; return; }      /* not reached: these go to TURNS_TO */
    OBJ_OWN6(o) = flags & WAY_OUT ? 1 : OBJ_STEP(o);
    OBJ_STATE(o)++;
}
static void turn_both_ways(void)
{
    u16 o = CurObject;
    if (pressed()) { shoot_now(); return; }
    move();
    bool there = turn_to_shoot();
    show_and_hold();
    if (!there) return;
    begin_to_move();
    change_angles(o);
    OBJ_STATE(o) = WAITS_THERE;
    OBJ_OWN6(o) = 4;
    look_ahead();
}
static void run_cannon(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 12);                          /* table $BFE3B6 */
    switch (OBJ_STATE(o)) {
    case BEGINS: begin(); return;
    case EMPTY:
        move();
        show();
        if (kong_gets_in()) take_in(); else put_back_if_far_out();
        return;
    case ENTERED: entered(); return;
    case TURNS: turn(); return;
    case SHOOTS:
        move();
        hold();
        if (negative(--OBJ_OWN6(o))) shoot();
        return;
    case EMPTY_AGAIN:
        move();
        if (!negative(--OBJ_OWN6(o))) return;
        OBJ_STATE(o)++;
        OBJ_OWN6(o) = 3;
        return;
    case TURNS_BACK: {
        move();
        bool there = turn_to_rest();
        show();
        if (there) OBJ_STATE(o) = EMPTY;
        return;
    }
    case NOTHING: return;                               /* set by nothing that was found */
    case SPINS:                                         /* until a button is pressed */
        if (pressed()) { shoot_now(); return; }
        move();
        OBJ_OWN4(o) += OBJ_ANIM_SPEED(o);
        show_and_hold();
        return;
    case WAITS:                                         /* the same, or OBJ_OWN6 frames; 0: for ever */
        if (pressed() || (OBJ_OWN6(o) && --OBJ_OWN6(o) == 0)) { shoot_now(); return; }
        move();
        show_and_hold();
        return;
    case TURNS_TO: turn_both_ways(); return;
    case WAITS_THERE:
        if (KONG_PRESSED(kong_inside(o) - 2) & 0xC000) { shoot_now(); return; }
        move();
        show_and_hold();
        if (negative(--OBJ_OWN6(o))) OBJ_STATE(o) = TURNS_TO;
        return;
    }
}
NATIVE(0xBFE3AB, run_cannon, RTL, 0) { run_cannon(); }

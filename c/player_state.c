/* The 87 states of a Kong, their common steps, and the entry of object types 1 and 2. $BF845F-$BF84C9, $BF8578-$BFA066. docs/player.md "States" says when each is entered and left.
 * The states of the Kong behind, and those of changing places, are in player_way.c. */
#include "player.h"
#include "player_ext.h"

#define BrightnessAndFade W16(0x051A)
enum { GET_DARK = 0x820F };                     /* from full brightness, one step in two frames */
enum { SCRIPT_SMOKE = 0x86E3, SCRIPT_STARS = 0x884B };          /* small things, bank $B5 */

static void check_kong(void) { ASSUME((CurObject == 2 || CurObject == 4) && CurKong == CurObject - 2); }

/* ==== common steps ================================================================================================= */

/* $BF86E9: does not walk out of the camera's borders */
static void stop_at_borders(void)
{
    u16 o = CurObject, speed = OBJ_SPEED_X(o);
    check_kong();
    if (speed == 0) return;
    if (negative(speed) ? !below(OBJ_X(o) - 0x12, BorderLeft) : below(OBJ_X(o) - 0xEE, BorderRight)) return;
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = 0;
}
NATIVE(0xBF86E9, stop_at_borders, RTS, 0) { stop_at_borders(); }

/* $BF871C, $BF8718: the box of the Kong at $C5-$CC, for the things that look whether they touch it */
static void keep_box(void)
{
    u16 left = W16(0x00A6), right = W16(0x00AA), bottom = W16(0x00A8), top = W16(0x00AC);
    W16(0x00C5) = left - BorderLeft;
    W16(0x00C9) = right - left;
    W16(0x00C7) = W16(0x0076) = ScreenBottom - bottom;
    W16(0x0078) = ScreenBottom - top;
    W16(0x00CB) = W16(0x0078) - W16(0x0076);
    cpu.c = W16(0x0078) >= W16(0x0076);                         /* in the mine cart fall_out() subtracts with it */
}
NATIVE(0xBF871C, keep_box, RTS, C) { keep_box(); }
static void keep_picture_box(void) { check_kong(); place_picture_box(); keep_box(); }
NATIVE(0xBF8718, keep_picture_box, RTS, 0) { keep_picture_box(); }

/* $BF8590: one frame with the ground: what all states on foot have in common */
static void move_and_animate(void)
{
    u16 o = CurObject;
    check_kong();
    stop_at_borders();
    take_touches();
    if (LevelLook == 5 && in_open_pipe()) { step_both(); OBJ_GROUND_GAP(o) = -4; }
    else move_with_ground();
    keep_picture_box();
    if (OBJ_TOUCHES(o) & 1) {
        TouchedRope = HeldRope = TouchedRope2 = 0;
        OBJ_GROUND_GAP(o) = 0;
        if (negative(OBJ_SPEED_Y(o)) && (OBJ_TOUCHES(o) & 0x1111) == 0x0101) {
            GameFlags &= ~GF_CAMERA_UP;
            HighestY = OBJ_Y(o);
        }
    }
    if (!below(OBJ_Y(o), HighestY)) HighestY = OBJ_Y(o);
    set_animation_speed();
    step_animation();
    count_protection();
    fall_out();
    u16 ahead = magnitude(OBJ_SPEED_X(o)) >> 6;                 /* the camera looks ahead by the speed, 56 pixels more to the right */
    W16(0x0050) = ahead;
    ahead = W16(0x004E) = ahead + (ahead >> 1);
    CameraAhead = W16(0x004C) = OBJ_ATTR(o) & FLIP_X ? -ahead : ahead + 0x38;
}
NATIVE(0xBF8590, move_and_animate, RTL, X) { move_and_animate(); cpu.x = CurObject; }
/* $BF858C, $BF8589 */
static void steer_and_move(void) { approach_x_kong(); move_and_animate(); }
static void fall_and_move(void)  { fall_kong(); steer_and_move(); }
NATIVE(0xBF858C, steer_and_move, RTL, 0) { steer_and_move(); }
NATIVE(0xBF8589, fall_and_move, RTL, 0) { fall_and_move(); }

/* $BF857B, $BF8578: without the ground */
static void move_freely(void) { check_kong(); approach_x_kong(); take_touches(); step_x(); step_y(); }
static void fall_freely(void) { fall_kong(); move_freely(); }
NATIVE(0xBF857B, move_freely, RTL, X) { move_freely(); cpu.x = CurObject; }
NATIVE(0xBF8578, fall_freely, RTL, X) { fall_freely(); cpu.x = CurObject; }

/* $BF8689 */
static void set_swimming_animation_speed(void)
{
    u16 o = CurObject;
    check_kong();
    switch (KONG_ANIM(CurKong)) {
    case 0x60: {                                                /* after a stroke it gets slower again */
        u16 speed = OBJ_ANIM_SPEED(o) - 0x10;
        OBJ_ANIM_SPEED(o) = below(speed, 0x100) ? 0x100 : speed;
        break;
    }
    case 0x21: case 0x29: {                                     /* Enguarde */
        u16 y = W16(0x004E) = magnitude(OBJ_SPEED_Y(o)), speed = magnitude(OBJ_SPEED_X(o));
        if (below(speed, y)) speed = y;
        OBJ_ANIM_SPEED(o) = below(speed, 0xC0) ? 0xC0 : speed;
        break;
    }
    case 0x65: OBJ_ANIM_SPEED(o) = 0x200; break;
    }
}
NATIVE(0xBF8689, set_swimming_animation_speed, RTS, 0) { set_swimming_animation_speed(); }

/* $BF8672, $BF867B, $BF8666, $BF8663: the same in water */
static void animate_swimming(void) { keep_picture_box(); set_swimming_animation_speed(); step_animation(); count_protection(); }
static void swim_and_animate(void) { stop_at_borders(); take_touches(); swim_with_ground(); animate_swimming(); }
static void steer_smoothly(void) { check_kong(); OBJ_SMOOTHING(CurObject) = 2; approach_x_smooth(); }
static void steer_and_swim(void) { steer_smoothly(); swim_and_animate(); }
static void sink_and_swim(void) { sink_kong(); steer_and_swim(); }
NATIVE(0xBF8672, swim_and_animate, RTL, 0) { swim_and_animate(); }
NATIVE(0xBF8663, sink_and_swim, RTL, 0) { sink_and_swim(); }

/* $BF8778: something in the level says that it is over */
static void check_level_end(void)
{
    u16 o = CurObject;
    if (LevelEnd == 0) return;
    check_kong();
    switch (LevelEnd) {
    case 1: case 3:
        if (!(OBJ_TOUCHES(o) & 1)) return;
        OBJ_STATE(o) = LevelEnd == 1 ? ST_PLAYS : ST_WON;
        LevelEnd = 0;
        OBJ_CONTACT(o) = 0;
        cheer_with(0x63);
        if (!(LevelFlags & LF_BONUS_ROOM)) drop_carried();
        break;
    case 2:
        if ((OBJ_TOUCHES(o) & 0x1001) != 1) return;
        LevelEnd = 0;
        OBJ_STATE(o) = ST_PLAYS;
        OBJ_CONTACT(o) = 0;
        cheer_with(0x64);
        break;
    case 4:
        OBJ_STATE(o) = ST_TO_SIGN_ROOM;
        BrightnessAndFade = GET_DARK;
        break;
    }
}
NATIVE(0xBF8778, check_level_end, RTS, 0) { check_level_end(); }

/* $BF8827: takes hold of a rope it touches, not of the one it has just let go */
static void hold(u16 rope, u16 state)
{
    u16 o = CurObject;
    HeldRope = rope;
    OBJ_STATE(o) = state;
    OBJ_SPEED_Y(o) = OBJ_WANTED_Y(o) = OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = 0;
}
static void take_rope(void)
{
    u16 rope = TouchedRope;
    check_kong(); ASSUME(IS_OBJECT(HeldRope));
    if (rope) {
        TouchedRope = 0;
        if (rope != HeldRope) { hold(rope, ST_ROPE); start_animation_of_kong(0x5E); }
        return;
    }
    if (OBJ_TYPE(HeldRope) == TYPE_ROPE) HeldRope = 0;
    rope = TouchedRope2;
    if (!rope) return;
    TouchedRope2 = 0;
    if (rope != HeldRope) hold(rope, ST_LEVEL_ROPE);
}
NATIVE(0xBF8827, take_rope, RTS, 0) { take_rope(); }

/* $BF8899: falls on an animal */
static bool mount(void)
{
    u16 o = CurObject, k = CurKong;
    check_kong();
    if (!negative(OBJ_SPEED_Y(o)) || OBJ_TOUCHES(o) & 1) return false;
    place_numbered_box(1);
    if (!touches_object(8) || below(OtherObject, 6)) return false;
    u16 animal = OtherObject;
    if ((AnimalType = OBJ_TYPE(animal)) == TYPE_HOLDER) { KONG_ANIMAL(k) = AnimalType = AnimalType2 = 0; return false; }
    KONG_ANIMAL(k) = animal;
    OBJ_MESSAGE(animal) = 8;
    OBJ_OWN1(animal) = o; OBJ_OWN2(animal) = 0; OBJ_OWN3(animal) = 0;
    OBJ_STATE(o) = ST_RIDE;
    OBJ_SPEED_Y(o) = 0;
    OBJ_CONTACT(o) = 0xC3;
    OBJ_LAYER(o) = 0xDC; OBJ_LAYER(animal) = 0xE4;
    OBJ_X(o) = OBJ_X(animal); OBJ_Y(o) = OBJ_Y(animal);
    u16 attr = W16(0x0076) = OBJ_ATTR(animal);
    OBJ_KEPT_ATTR(animal) = with_palette(attr, OBJ_ATTR(o));
    OBJ_FLAGS(animal) |= 0x4000;                                /* bank $B6 gives it these attributes later */
    OBJ_ATTR(o) = with_palette(OBJ_ATTR(o), attr);
    animate_rider(0x32);
    return true;
}
NATIVE(0xBF8899, mount, RTS, C) { cpu.c = mount(); }

/* $BF8953: KF_10; nobody was found who sets it */
static void check_flag_10(void)
{
    u16 o = CurObject, k = CurKong, anim = KONG_ANIM(k);
    check_kong();
    if (!(KONG_FLAGS(k) & KF_10) || anim == 8 || anim == 0x17 || anim == 0x16 || OBJ_TOUCHES(o) & 1 || !below(OBJ_SPEED_Y(o), 0x300)) return;
    OBJ_CONTACT(o) = CONTACT_NORMAL;
    start_animation_of_kong(0x16);
}
NATIVE(0xBF8953, check_flag_10, RTS, 0) { check_flag_10(); }

/* $BF90CB: riding: Rambi's horn, Winky's feet */
static void hit_by_animal(u16 enemy)                            /* $BF913A */
{
    u16 o = CurObject;
    OBJ_MESSAGE(enemy) = 1;
    OBJ_SENDER(enemy) = o;
    OBJ_SPEED_X(enemy) = OBJ_WANTED_X(enemy) = OBJ_SPEED_X(o) << 1;
    effect_voice_6(0x58);
    make_quiet(SCRIPT_STARS);
    OBJ_SPEED_Y(o) = 0xA00;
}
static bool is_enemy(u16 other) { return !below(other, 6) && other != KONG_ANIMAL(CurKong); }
static void animal_hits(void)
{
    check_kong(); ASSUME(IS_OBJECT(KONG_ANIMAL(CurKong)));
    switch (OBJ_TYPE(KONG_ANIMAL(CurKong))) {
    case RAMBI:
        place_numbered_box(5);
        if (!touches_object(0x23) || !is_enemy(OtherObject)) return;
        if (OBJ_TYPE(OtherObject) == 0x2C) { hit_by_animal(OtherObject); return; }
        if (KONG_ANIM(CurKong) != 0x3A) animate_rider(0x3A);
        break;
    case WINKY:
        place_picture_box();
        W16(0x00AC) -= 0x10;
        if (touches_object(0x22) && is_enemy(OtherObject)) hit_by_animal(OtherObject);
        break;
    }
}
NATIVE(0xBF90CB, animal_hits, RTS, 0) { animal_hits(); }

/* $BF98B9, $BF9E95: Enguarde's sword: by itself it only begins a thrust */
static void sword_touches(void)
{
    check_kong();
    place_numbered_box(0x0F);
    if (touches_object(0x22) && is_enemy(OtherObject)) thrust();
}
NATIVE(0xBF98B9, sword_touches, RTS, 0) { sword_touches(); }
static void sword_hits(void)
{
    u16 o = CurObject;
    check_kong();
    place_numbered_box(0x10);
    if (!touches_object(0x22) || !is_enemy(OtherObject)) return;
    u16 enemy = OtherObject;
    OBJ_SPEED_Y(o) = 0;
    OBJ_MESSAGE(enemy) = 1;
    OBJ_SPEED_X(enemy) = OBJ_WANTED_X(enemy) = OBJ_SPEED_X(o) << 1;
    make_quiet(SCRIPT_STARS);
    effect_voice_5(0x5F);
}
NATIVE(0xBF9E95, sword_hits, RTS, 0) { sword_hits(); }

/* ==== leaving and entering a level ================================================================================== */

/* $BF929C */
static void leave_when_dark(void) { if (!(Brightness & 0x0F)) leave_level(); }
NATIVE(0xBF929C, leave_when_dark, RTS, 0) { leave_when_dark(); }

/* $BF931D, $BF92F9: behind the front of the scenery. What it carries is asked for, too, but the call is missing: a barrel stays in front. */
static void put_behind(u16 o) { ASSUME(IS_OBJECT(o)); OBJ_ATTR(o) = (OBJ_ATTR(o) & ~0x3000) | 0x2000; }
NATIVE(0xBF931D, put_behind, RTS, Y) { put_behind(cpu.x); }
static void all_go_behind(void)
{
    put_behind(2);
    put_behind(4);
    u16 k = played_kong() - 2;
    if (KONG_ANIMAL(k)) put_behind(KONG_ANIMAL(k));
}
NATIVE(0xBF92F9, all_go_behind, RTS, X) { all_go_behind(); cpu.x = CurObject; }

/* $BF92D9, $BF9BE9 */
static void walk_animation(void)
{
    check_kong();
    KONG_FLAGS(CurKong) &= ~KF_RUN;
    if (KONG_ANIMAL(CurKong)) animate_rider(0x26); else start_animation_of_kong(3);
}
static void swim_animation(void) { check_kong(); if (KONG_ANIMAL(CurKong)) animate_rider(0x26); else change_animation(0x60); }
NATIVE(0xBF92D9, walk_animation, RTS, 0) { walk_animation(); }
NATIVE(0xBF9BE9, swim_animation, RTS, 0) { swim_animation(); }

static void set_speed_x(u16 speed) { check_kong(); OBJ_SPEED_X(CurObject) = OBJ_WANTED_X(CurObject) = speed; }

/* $BF9926, $BF9D5F: a Kong that has walked in is there: down to the ground, in front of the scenery. The other one follows. */
static void arrive_in_level(u16 priority, u16 state, void (*make_the_way)(void))
{
    u16 o = CurObject, other = o ^ 6, animal = KONG_ANIMAL(CurKong);
    check_kong(); ASSUME(IS_OBJECT(animal));
    OBJ_ATTR(0) = priority;                                     /* the field of slot 0 is the variable */
    if (animal) OBJ_ATTR(animal) |= priority;
    ObjectsWait = 0;
    OBJ_STATE(o) = state;
    OBJ_ATTR(o) |= priority;
    OBJ_GROUND_GAP(o) = 0;
    OBJ_SPEED_Y(o) = -0x1F4;                                    /* 500 in decimal: the makers' own way of writing it */
    move_with_ground();
    OBJ_ATTR(other) |= priority;
    if (OBJ_STATE(other) != ST_WALK_IN_BEHIND) return;
    follow_state(other);
    OBJ_GROUND_GAP(other) = 0;
    OBJ_SPEED_Y(other) = -0x1F4;
    make_the_way();
}
static void end_walk_in(void) { arrive_in_level(LevelLook == 7 ? 0x2000 : 0x3000, ST_WALK, make_way); }
static void end_come_out(void)
{
    ASSUME(CurKong == 0 || CurKong == 2);
    arrive_in_level(LevelLook == 7 || LevelLook == 12 ? 0x2000 : 0x3000, KONG_ANIMAL(CurKong) ? ST_RIDE : ST_WALK, make_way_state_2);
}
NATIVE(0xBF9926, end_walk_in, RTS, 0) { ASSUME(cpu.x == CurObject); end_walk_in(); }
NATIVE(0xBF9D5F, end_come_out, RTS, 0) { ASSUME(cpu.x == CurObject); end_come_out(); }

/* ==== the states ==================================================================================================== */

/* ---- on foot --------------------------------------------------------------------------------------------------------- */
static void walk(void)                                          /* 00 */
{
    if (take_message() || run_buttons(0)) return;
    check_flag_10();
    fall_and_move();
    jump_on_enemies();
    slide();
    crawl_or_push_out();
    check_level_end();
}
NATIVE(0xBF8756, state_walk, RTL, 0) { walk(); }

static void jump(void)                                          /* 01 */
{
    if (take_message()) return;
    run_buttons(1);
    check_flag_10();
    OBJ_PUSH_X(CurObject) = 0;
    fall_and_move();
    if (mount()) return;
    jump_on_enemies();
    slide();
    take_rope();
    check_level_end();
}
NATIVE(0xBF87FD, state_jump, RTL, 0) { jump(); }

static void move_with_buttons(u16 set) { run_buttons(set); fall_and_move(); }
static void tossed(void)      { if (!take_message()) move_with_buttons(2); }     /* 07 */
static void state_8(void)     { if (!take_message()) move_with_buttons(3); }     /* 08: nobody found who sets it */
static void thrown_back(void) { move_with_buttons(4); }                          /* 0F */
static void cart_jump(void)   { move_with_buttons(5); }                          /* 10 */
NATIVE(0xBF8D52, state_tossed, RTL, 0) { tossed(); }
NATIVE(0xBF8D61, state_8, RTL, 0) { state_8(); }
NATIVE(0xBF9009, state_thrown_back, RTL, 0) { thrown_back(); }
NATIVE(0xBF9012, state_cart_jump, RTL, 0) { cart_jump(); }

static void only_animation(void) { check_kong(); step_animation(); }    /* 11, 16, 42, 55 */
NATIVE(0xBF901B, state_plays, RTL, 0) { only_animation(); }
NATIVE(0xBF9184, state_mounting, RTL, 0) { only_animation(); }
NATIVE(0xBF9CD1, state_speaks, RTL, 0) { only_animation(); }
NATIVE(0xBFA01E, state_won, RTL, 0) { only_animation(); }

static void check_room_rolling(void) { roll_again_on_landing(); slope_pushes(); push_out_if_low(); }
static void roll_start(void)                                    /* 12 */
{
    if (take_message()) return;
    run_buttons(6);
    OBJ_SPEED_Y(CurObject) = -1;
    stop_at_edge();
    steer_and_move();
    check_room_rolling();
}
static void roll(void)                                          /* 13 */
{
    if (take_message()) return;
    run_buttons(6);
    stop_at_edge();
    fall_and_move();
    check_room_rolling();
    check_level_end();
}
NATIVE(0xBF901F, state_roll_start, RTL, 0) { roll_start(); }
NATIVE(0xBF9054, state_roll, RTL, 0) { roll(); }

static void ride(void)                                          /* 14 */
{
    if (take_message()) return;
    run_buttons(0);
    fall_kong();
    ASSUME(IS_OBJECT(KONG_ANIMAL(CurKong)));
    u16 type = OBJ_TYPE(KONG_ANIMAL(CurKong));
    approach_x(type == EXPRESSO ? 6 : type == WINKY ? 0 : 2, CurObject);
    move_and_animate();
    animal_hits();
    roll_again_on_landing();
    slope_pushes();
    check_level_end();
}
static void ride_jump(void)                                     /* 15 */
{
    if (take_message()) return;
    run_buttons(12);
    OBJ_PUSH_X(CurObject) = 0;
    fall_and_move();
    animal_hits();
    check_level_end();
}
NATIVE(0xBF9073, state_ride, RTL, 0) { ride(); }
NATIVE(0xBF9169, state_ride_jump, RTL, 0) { ride_jump(); }

static void carry(void)                                         /* 17 */
{
    if (take_message()) return;
    move_with_buttons(0);
    jump_on_enemies();
    check_room_rolling();
    check_level_end();
}
static void take_or_throw(void) { if (take_message()) return; move_with_buttons(2); check_level_end(); }        /* 18 */
static void tyre_jump(void)     { if (take_message()) return; move_with_buttons(7); check_level_end(); }        /* 19 */
static void carry_jump(void)                                    /* 1A */
{
    if (take_message()) return;
    run_buttons(12);
    check_flag_10();
    fall_and_move();
    jump_on_enemies();
}
NATIVE(0xBF9188, state_carry, RTL, 0) { carry(); }
NATIVE(0xBF91A8, state_take_or_throw, RTL, 0) { take_or_throw(); }
NATIVE(0xBF91BB, state_tyre_jump, RTL, 0) { tyre_jump(); }
NATIVE(0xBF91CE, state_carry_jump, RTL, 0) { carry_jump(); }

static void float_down(void)                                    /* 21 */
{
    if (take_message()) return;
    OBJ_WANTED_X(CurObject) = 0;
    OBJ_SPEED_Y(CurObject) = fallen(OBJ_SPEED_Y(CurObject), -0x30, -0x500);
    steer_and_move();
}
static void duck(void)                                          /* 22 */
{
    if (take_message()) return;
    run_buttons(8);
    check_flag_10();
    fall_and_move();
    jump_on_enemies();
    slide();
    check_level_end();
}
static void crawl(void)                                         /* 27 */
{
    if (take_message()) return;
    move_with_buttons(11);
    if (low_ceiling() || KONG_ANIM(CurKong) == 0x59 || OBJ_STATE(CurObject) != ST_CRAWL) return;
    start_animation_of_kong(0x59);                                 /* gets up */
}
static void slap(void) { if (take_message()) return; move_with_buttons(7); slope_pushes(); push_out_if_low(); }         /* 52 */
NATIVE(0xBF933D, state_float, RTL, 0) { float_down(); }
NATIVE(0xBF9365, state_duck, RTL, 0) { duck(); }
NATIVE(0xBF961A, state_crawl, RTL, 0) { crawl(); }
NATIVE(0xBF9F90, state_slap, RTL, 0) { slap(); }

/* ---- hit --------------------------------------------------------------------------------------------------------------- */

/* $BF8DE8 */
static void go_absent(void) { u16 o = CurObject; check_kong(); OBJ_STATE(o) = ST_ABSENT; OBJ_PICTURE(o) = OBJ_LOADED(o) = OBJ_CONTACT(o) = 0; }
NATIVE(0xBF8DE8, go_absent, RTS, 0) { go_absent(); }

/* $BF8DCF: counts frames in which it has hardly moved */
static void count_stopped(u16 last_x)
{
    u16 o = CurObject;
    check_kong();
    if (below(magnitude(last_x - OBJ_X(o)), 4)) OBJ_OWN1(o)++; else OBJ_OWN1(o) = 0;
}
NATIVE(0xBF8DCF, count_stopped, RTS, X) { count_stopped(cpu.a); cpu.x = CurObject; }

static void hurt_run(void)                                      /* 09 */
{
    u16 o = CurObject;
    check_kong();
    GameFlags |= GF_NO_WAY;
    if (out_of_picture()) { go_absent(); return; }
    OBJ_CONTACT(o) = 0;
    if (OBJ_TOUCHES(o) & 2) { OBJ_SPEED_Y(o) = 0x800; set_speed_x(0x400); }     /* a wall: over it */
    fall_70(o);
    u16 x = OBJ_X(o);
    steer_and_move();
    count_stopped(x);
    if (below(OBJ_OWN1(o), 8)) return;
    OBJ_SPEED_Y(o) = 0;
    set_speed_x(0);
    OBJ_STATE(o) = ST_HURT_JUMP;
    start_animation_of_kong(0x68);
}
NATIVE(0xBF8D70, state_hurt_run, RTL, 0) { hurt_run(); }

/* two players as a team: the game waits for the other one's button */
static void wait_for_player(u16 state)
{
    u16 o = CurObject;
    if (TwoPlayerMode != 1) return;
    OBJ_STATE(o) = state;
    OBJ_OWN1(o) = OBJ_PICTURE(o);
    OBJ_OWN5(o) = 0;
    ObjectsWait = 3;
}
static void become_played(u16 state, u16 speed_y)
{
    u16 o = CurObject, k = CurKong;
    GameFlags &= ~GF_TWO_KONGS;
    OBJ_STATE(o) = state;
    swap_layers(o);
    if (ActiveKong) ActiveKong ^= 3;
    ObjectsWait = 0;
    KONG_FLAGS(k) &= ~KF_BESIDE;
    OBJ_SPEED_X(o) = KONG_KEPT_X(k);                            /* KONG_KEPT_Y is loaded as well, but not used */
    OBJ_SPEED_Y(o) = speed_y;
}
static void take_over_swimming(void)                            /* $BF8F04 */
{
    u16 o = CurObject;
    if (KONG_ANIM((o ^ 6) - 2) != 0x0F || OBJ_SPEED_X(o) | OBJ_SPEED_Y(o)) { step_animation(); count_protection(); return; }
    start_animation_of_kong(0x60);
    become_played(ST_SWIM, 0x80);
    reload_kong_colours();
    wait_for_player(ST_SWIM_WAIT_START);
}
static void take_over(void)                                     /* 0A */
{
    u16 o = CurObject, k = CurKong;
    fly_to_goal();
    step_x();
    step_y();
    if (LevelLook == LOOK_WATER) { take_over_swimming(); return; }
    /* The original also looks at the hit one's animation and state, but both ways go on here. */
    W16(0x004C) = magnitude(OBJ_SPEED_Y(o));
    if ((W16(0x004C) | magnitude(OBJ_SPEED_X(o))) & 0xFFE0) { step_animation(); count_protection(); OBJ_CONTACT(o) = 0; return; }
    ROLL_PHASE(0) = ROLL_PHASE(2) = 0;
    OBJ_CONTACT(o) = CONTACT_PROTECTED;
    OBJ_X(o) = KONG_GOAL_X(k); OBJ_FRAC_X(o) = 0x8000;
    OBJ_Y(o) = KONG_GOAL_Y(k); OBJ_FRAC_Y(o) = 0x8000;
    start_animation_of_kong(5);
    become_played(ST_JUMP, 0xA00);
    HeldRope = 0;
    reload_kong_colours();
    wait_for_player(ST_WAIT_START);
}
NATIVE(0xBF8DFA, state_take_over, RTL, 0) { take_over(); }

static void dying(void)                                         /* 0B */
{
    check_kong();
    GameFlags |= GF_NO_WAY;
    OBJ_SPEED_Y(CurObject) = fallen(OBJ_SPEED_Y(CurObject), -0x70, -0x600);
    if (LevelLook == LOOK_WATER) steer_and_swim(); else steer_and_move();
}
static void swim_dying(void)                                    /* 4B */
{
    check_kong();
    GameFlags |= GF_NO_WAY;
    OBJ_SPEED_Y(CurObject) = fallen(OBJ_SPEED_Y(CurObject), -0x70, -0x600);
    steer_and_swim();
}
static void absent(void) { }                                    /* 0C */
static void hurt(void) { GameFlags |= GF_NO_WAY; fall_and_move(); }                      /* 0D */
static void take_over_wait(void)                                /* 0E */
{
    u16 o = CurObject;
    check_kong();
    if (!negative(--OBJ_OWN1(o))) return;
    begin_protection();
    OBJ_STATE(o) = ST_TAKEOVER;
    start_animation_of_kong(LevelLook == LOOK_WATER ? 0x0F : 0x14);
}
NATIVE(0xBF8FA7, state_dying, RTL, 0) { dying(); }
NATIVE(0xBF9E38, state_swim_dying, RTL, 0) { swim_dying(); }
NATIVE(0xBF8FD3, state_absent, RTL, 0) { absent(); }
NATIVE(0xBF8FD4, state_hurt, RTL, 0) { hurt(); }
NATIVE(0xBF8FE0, state_take_over_wait, RTL, 0) { take_over_wait(); }

static void hurt_jump(void)                                     /* 54 */
{
    check_kong();
    if (out_of_picture()) { go_absent(); return; }
    KONG_FLAGS(CurKong) |= KF_OWN_GRAVITY;
    KONG_GRAVITY(CurKong) = 8;                                  /* upwards: it does not fall, it rises */
    fall_freely();
    set_animation_speed();
    step_animation();
}
NATIVE(0xBF9FF3, state_hurt_jump, RTL, 0) { hurt_jump(); }

/* 53, 56: blinks slowly, with a sound each time; the clock of the game stands still */
static void wait_start(u16 state)
{
    u16 o = CurObject;
    run_buttons(18);
    if (OBJ_STATE(o) != state) return;
    W16(0x1E37) |= 1;
    FrameCount--;
    u16 time = W16(0x004C) = OBJ_OWN5(o);
    OBJ_OWN5(o) = (time + 1) & 0x0FFF;
    if (!((OBJ_OWN5(o) ^ time) & 0x10)) return;
    if (time & 0x10) { OBJ_PICTURE(o) = OBJ_OWN1(o); effect_voice_6(0x2D); }
    else OBJ_PICTURE(o) = OBJ_LOADED(o) = 0;
}
static void wait_start_on_foot(void) { wait_start(ST_WAIT_START); }
static void wait_start_swimming(void) { wait_start(ST_SWIM_WAIT_START); }
NATIVE(0xBF9FA7, state_wait_start, RTL, 0) { wait_start_on_foot(); }
NATIVE(0xBFA023, state_swim_wait_start, RTL, 0) { wait_start_swimming(); }

static void fallen_out(void)                                    /* 3B */
{
    u16 o = CurObject;
    check_kong();
    if (negative(--OBJ_OWN1(o))) { lose_life(); return; }
    if (OBJ_OWN1(o) == 0x40) show_lost_life();
    OBJ_X(o) ^= 4;
    OBJ_Y(o) = -0x200;
}
static void won_nothing(void)                                   /* 45 */
{
    u16 o = CurObject;
    check_kong();
    if (negative(--OBJ_OWN1(o))) { lose_life(); return; }
    if (OBJ_OWN1(o) == 0x40) show_lost_life();
    step_animation();
}
static void bonus_fallen(void)                                  /* 3F */
{
    u16 o = CurObject;
    check_kong();
    OBJ_SPEED_Y(o) = 0;
    OBJ_X(o) ^= 4;
    OBJ_Y(o) = -0x200;
    leave_when_dark();
}
NATIVE(0xBF9BA1, state_fallen, RTL, 0) { fallen_out(); }
NATIVE(0xBF9CEC, state_won_nothing, RTL, 0) { won_nothing(); }
NATIVE(0xBF9C3F, state_bonus_fallen, RTL, 0) { bonus_fallen(); }

/* ---- doors and exits ----------------------------------------------------------------------------------------------------- */

static void exit_to_the_right(void) { all_go_behind(); set_speed_x(0x200); walk_animation(); OBJ_STATE(CurObject) = ST_EXIT_WALK; }
static void exit_level(void) { check_kong(); ObjectsWait = 1; exit_to_the_right(); drop_carried(); }     /* 1B */
static void exit_fall(void) { check_kong(); if (OBJ_TOUCHES(CurObject) & 1) exit_to_the_right(); else fall_and_move(); }  /* 1C */
NATIVE(0xBF91E5, state_exit, RTL, 0) { exit_level(); }
NATIVE(0xBF922B, state_exit_fall, RTL, 0) { exit_fall(); }

static void walk_out(void (*move)(void), u16 distance, u16 state)
{
    u16 o = CurObject;
    set_speed_x(0x200);
    OBJ_SPEED_Y(o) = 0x20;
    move();
    step_animation_keep_state();
    if (below(OBJ_X(o) - CameraX, distance)) return;
    OBJ_STATE(o) = state;
    BrightnessAndFade = GET_DARK;
}
static void exit_walk(void) { walk_out(move_freely, 0xF0, ST_EXIT_DARK); }                /* 1D */
static void step_both_only(void) { step_both(); }
static void exit_slow_walk(void) { walk_out(step_both_only, 0x100, ST_EXIT_SLOW_DARK); }       /* 3D */
NATIVE(0xBF9250, state_exit_walk, RTL, 0) { exit_walk(); }
NATIVE(0xBF9BFE, state_exit_slow_walk, RTL, 0) { exit_slow_walk(); }

static void walk_until_dark(void)                               /* 1E, 49 */
{
    check_kong();
    OBJ_SPEED_Y(CurObject) = 0;
    move_freely();
    step_animation_keep_state();
    leave_when_dark();
}
static void exit_slow_dark(void) { check_kong(); OBJ_SPEED_Y(CurObject) = 0; step_both(); leave_when_dark(); }   /* 3E */
NATIVE(0xBF928B, state_exit_dark, RTL, 0) { walk_until_dark(); }
NATIVE(0xBF9E15, state_shot_away_dark, RTL, 0) { walk_until_dark(); }
NATIVE(0xBF9C33, state_exit_slow_dark, RTL, 0) { exit_slow_dark(); }

static void exit_slow(void)                                     /* 3C */
{
    check_kong();
    ObjectsWait = 1;
    all_go_behind();
    set_speed_x(0x100);
    swim_animation();
    OBJ_STATE(CurObject) = ST_EXIT_SLOW_WALK;
}
NATIVE(0xBF9BC9, state_exit_slow, RTL, 0) { exit_slow(); }

static void door(void)                                          /* 1F: OBJ_OWN3 bit 0: to the left */
{
    set_speed_x(OBJ_OWN3(CurObject) & 1 ? -0x200 : 0x200);
    walk_animation();
    OBJ_STATE(CurObject) = ST_DOOR_WALK;
    all_go_behind();
    drop_carried();
    OBJ_CONTACT(CurObject) = 0;
}
static void door_walk(void)                                     /* 20 */
{
    check_kong();
    OBJ_SPEED_Y(CurObject) = 0;
    move_freely();
    step_animation_keep_state();
    OBJ_CONTACT(CurObject) = 0;
}
NATIVE(0xBF92AA, state_door, RTL, 0) { door(); }
NATIVE(0xBF932A, state_door_walk, RTL, 0) { door_walk(); }

static void hide_animal(void)
{
    u16 animal = KONG_ANIMAL(CurKong);
    ASSUME(IS_OBJECT(animal));
    if (animal) OBJ_PICTURE(animal) = OBJ_LOADED(animal) = OBJ_ANIM_SPEED(animal) = 0;
}
static void gone(void) { move_freely(); OBJ_PICTURE(CurObject) = OBJ_LOADED(CurObject) = 0; hide_animal(); }     /* 24 */
NATIVE(0xBF94A6, state_gone, RTL, 0) { gone(); }

static void leave_dark(void) { check_kong(); OBJ_SPEED_Y(CurObject) = 0; leave_when_dark(); }                    /* 50 */
static void won_dark(void) { check_kong(); step_animation_keep_state(); leave_when_dark(); }                      /* 44 */
NATIVE(0xBF9F80, state_leave_dark, RTL, 0) { leave_dark(); }
NATIVE(0xBF9CE4, state_won_dark, RTL, 0) { won_dark(); }

/* $BF9F27: where to go back to: negative = from a bonus room */
#define ReturnLevel W16(0x0565)
static void keep_return_level(void)
{
    if (LevelFlags & LF_BONUS_ROOM) ReturnLevel = -ReturnLevel;
    else if (LevelNumber == 0x34) ReturnLevel = 0x34;
    else ReturnLevel = W8(0xF9FC + level_of_room(LevelNumber));
}
NATIVE(0xBF9F27, keep_return_level, RTS, 0) { keep_return_level(); }

static void to_sign_room(void)                                  /* 4E */
{
    ObjectsWait = 0x11;
    if (Brightness & 0x0F) return;
    keep_return_level();
    u16 k = played_kong() - 2;
    W16(0x0561) = AnimalType;
    W16(0x055F) = KONG_ANIMAL(k);
    W16(0x0559) = Bananas;
    W16(0x055B) = GameFlags;
    GameFlags &= ~GF_TWO_KONGS;
    W16(0x0529) = Bananas = W16(0x052B) = W16(0x052D) = 0;
    ObjectsWait = 0;
    leave_level();
}
static void from_sign_room(void)                                /* 4F */
{
    ObjectsWait = 3;
    if (Brightness & 0x0F) return;
    W16(0x0529) = Bananas = W16(0x0559);
    count_banana_digits();
    GameFlags = (GameFlags & ~GF_TWO_KONGS) | (W16(0x055B) & GF_TWO_KONGS);
    leave_level();
}
NATIVE(0xBF9EDB, state_to_sign_room, RTL, 0) { to_sign_room(); }
NATIVE(0xBF9F51, state_from_sign_room, RTL, 0) { from_sign_room(); }

/* ---- a level begins --------------------------------------------------------------------------------------------------------- */

static void walk_in(void)                                       /* 31 */
{
    walk_and_animate();
    u16 x = OBJ_X(CurObject) - CameraX;
    if (!negative(x) && !below(x, OBJ_OWN1(CurObject))) end_walk_in();
}
NATIVE(0xBF990A, state_walk_in, RTL, 0) { walk_in(); }

/* $BF9CB5: leaves CurObject at this Kong */
static void speak(u16 state, u16 o)
{
    ASSUME(o == 2 || o == 4);
    u16 kong = CurKong;
    OBJ_STATE(o) = state;
    CurObject = o; CurKong = o - 2;
    start_animation_of_kong(0x61);
    CurKong = kong;
}
NATIVE(0xBF9CB5, speak, RTS, X) { u16 o = cpu.x; speak(cpu.a, o); cpu.x = o; }
static void walk_in_far(void)                                   /* 41 */
{
    walk_and_animate();
    u16 o = CurObject, x = OBJ_X(o) - CameraX;
    if (negative(x) || below(x, 0x80)) return;
    end_walk_in();
    speak(ST_SPEAKS, o);
    if (GameFlags & GF_TWO_KONGS) speak(ST_SPEAKS_BEHIND, o ^ 6);
}
static void speaks_behind(void) { check_kong(); OBJ_FLAGS(CurObject) |= BEHIND; step_animation(); }     /* 43 */
NATIVE(0xBF9C7E, state_walk_in_far, RTL, 0) { walk_in_far(); }
NATIVE(0xBF9CD6, state_speaks_behind, RTL, 0) { ASSUME(cpu.y == CurObject); speaks_behind(); }

static void come_out(void)                                      /* 46 */
{
    u16 o = CurObject;
    check_kong();
    u16 look = OBJ_SPEED_X(o) >> 1 & FLIP_X;
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~FLIP_X) | look;
    OBJ_ATTR(o ^ 6) = (OBJ_ATTR(o ^ 6) & ~FLIP_X) | look;
    step_both();
    set_animation_speed();
    step_animation();
    if (OBJ_X(o) >= 0xFC00) return;                             /* still left of the level */
    if (negative(OBJ_SPEED_X(o)) == below(OBJ_X(o), OBJ_OWN1(o))) end_come_out();
}
NATIVE(0xBF9D09, state_come_out, RTL, 0) { come_out(); }

/* ---- barrels, cart, ropes ---------------------------------------------------------------------------------------------------- */

static void keep_way_here(void) { WayRead = (WayWrite - 2) & 0x3F; }     /* the one behind stays close */

static void in_start_barrel(void) { CameraAhead = 0x30; }       /* 47 */
static void start_shot(void)                                    /* 48 */
{
    u16 o = CurObject;
    if (take_message()) return;
    keep_way_here();
    step_both();
    OBJ_TOUCHES(o) = 0;
    step_animation();
    CameraAhead = 0;
    if (negative(--OBJ_OWN3(o))) OBJ_STATE(o) = ST_SHOT;
}
NATIVE(0xBF9DE0, state_in_start_barrel, RTL, 0) { in_start_barrel(); }
NATIVE(0xBF9DE7, state_start_shot, RTL, 0) { start_shot(); }

static void shot(void)                                          /* 28 */
{
    u16 o = CurObject;
    bool water = LevelLook == LOOK_WATER;
    if (water ? take_message_swimming() : take_message()) return;
    keep_way_here();
    GameFlags |= GF_CAMERA | GF_CAMERA_UP;
    if (negative(OBJ_OWN2(o))) run_buttons(14); else OBJ_OWN2(o)--;
    if (!negative(OBJ_OWN1(o))) {                               /* a straight line, with smoke */
        OBJ_OWN1(o)--;
        if (FrameCount & 1) make_quiet_without_tiles(SCRIPT_SMOKE);
    } else if (water) { sink_kong(); steer_smoothly(); }
    else { fall_kong(); approach_x_plain(2); }
    if (water) swim_and_animate(); else move_and_animate();
    CameraAhead = 0;
    if (!KONG_ANIMAL(CurKong)) { jump_on_enemies(); check_level_end(); return; }
    animal_hits();
    check_level_end();
    if (!water && (OBJ_TOUCHES(o) & 0x0101) == 0x0101) OBJ_STATE(o) = ST_RIDE;
}
NATIVE(0xBF964C, state_shot, RTL, 0) { shot(); }

static void in_barrel(void)                                     /* 29 */
{
    u16 o = CurObject, k = CurKong;
    check_kong();
    OBJ_PICTURE(o) = OBJ_LOADED(o) = OBJ_CONTACT(o) = 0;
    ROLL_PHASE(k) = 0;
    hide_animal();
    OBJ_TOUCHES(o) = 0;
    OBJ_GROUND_GAP(o) = 1;
    KONG_FLAGS(k) = (KONG_FLAGS(k) | KF_RUN_ON) & ~KF_ROLLS;
    GameFlags |= GF_CAMERA_UP;
    run_buttons(13);
    place_numbered_box(12);
    keep_box();
}
NATIVE(0xBF9702, state_in_barrel, RTL, 0) { in_barrel(); }

static void shot_away(void)                                     /* 2A */
{
    u16 o = CurObject;
    if (take_message()) return;
    GameFlags |= GF_CAMERA_UP;
    if (FrameCount & 1) make_quiet_without_tiles(SCRIPT_SMOKE);
    move_and_animate();
    CameraAhead = 0;
    if (!negative(ScreenBottom - OBJ_Y(o) - CameraY)) return;
    OBJ_STATE(o) = ST_SHOT_AWAY_DARK;
    BrightnessAndFade = GET_DARK;
}
NATIVE(0xBF9758, state_shot_away, RTL, 0) { shot_away(); }

static void in_cart(void)                                       /* 2E: the cart itself moves it */
{
    u16 o = CurObject;
    if (take_message()) return;
    GameFlags |= GF_CAMERA;
    KONG_FLAGS(CurKong) |= KF_RUN_ON;
    OBJ_SPEED_Y(o) = -0x1000;
    OBJ_SPEED_X(o) = 0;
    run_buttons(16);
    place_numbered_box(12);
    keep_box();
    count_protection();
    fall_out();
    check_level_end();
}
NATIVE(0xBF9821, state_in_cart, RTL, 0) { in_cart(); }

static void on_rope(void)                                       /* 25 */
{
    u16 o = CurObject;
    if (take_message()) return;
    GameFlags |= GF_CAMERA | GF_CAMERA_UP;
    ASSUME(IS_OBJECT(HeldRope));
    if (OBJ_TYPE(HeldRope) != TYPE_ROPE) { drop_from_rope(); return; }
    OBJ_X(o) = OBJ_X(HeldRope);
    check_rope_end();
    run_buttons(9);
    approach_y(0);
    limit_climbing();
    OBJ_OWN2(o) = OBJ_WANTED_X(o);
    OBJ_WANTED_X(o) = 0;
    u16 speed = OBJ_SPEED_Y(o);
    OBJ_SPEED_Y(o) = HeldRope ? speed + OBJ_OWN5(HeldRope) : speed;     /* with the rope */
    steer_and_move();
    OBJ_SPEED_Y(o) = speed;
    CameraAhead = 0;
    if (HeldRope && OBJ_STAGE(HeldRope) == 2 && !negative(OBJ_SPEED_X(HeldRope))) CameraAhead = 0x50;
}
static void on_level_rope(void)                                 /* 26 */
{
    u16 o = CurObject;
    if (take_message()) return;
    GameFlags |= GF_CAMERA;
    ASSUME(IS_OBJECT(HeldRope));
    if (OBJ_TYPE(HeldRope) != TYPE_LEVEL_ROPE) { OBJ_STATE(o) = ST_WALK; return; }
    OBJ_ANIM_SPEED(o) = 0;
    OBJ_ATTR(o) &= ~FLIP_X;
    run_buttons(10);
    u16 x = OBJ_X(o);
    steer_and_move();
    CameraAhead = (x - OBJ_X(o)) << 1;
    check_level_end();
    CameraAhead = 0;                                            /* so what stood there has no effect */
}
NATIVE(0xBF94C7, state_rope, RTL, 0) { on_rope(); }
NATIVE(0xBF954C, state_level_rope, RTL, 0) { on_level_rope(); }

static void held_51(void)                                       /* 2F */
{
    u16 o = CurObject;
    if (take_message()) return;
    run_buttons(1);
    OBJ_ATTR(o) &= ~FLIP_X;
    check_flag_10();
    OBJ_PUSH_X(o) = 0;
    fall_and_move();
    jump_on_enemies();
    stay_at_holder();
    take_rope();
}
static void left_51(void)                                       /* 40 */
{
    u16 o = CurObject;
    if (take_message()) return;
    run_buttons(1);
    OBJ_ATTR(o) &= ~FLIP_X;
    OBJ_PUSH_X(o) = 0;
    fall_and_move();
    jump_on_enemies();
    take_rope();
}
NATIVE(0xBF9864, state_held_51, RTL, 0) { held_51(); }
NATIVE(0xBF9C57, state_left_51, RTL, 0) { left_51(); }

/* ---- Expresso glides ------------------------------------------------------------------------------------------------------------ */

/* $BF97C8: after B it does not fall for 4 frames (OBJ_OWN3 from 12 to 8), then slower than usual. Bit 15 of OBJ_OWN3 says that B was pressed again; alone it begins anew. */
static void glide_gravity(void)
{
    u16 o = CurObject, time = OBJ_OWN3(o);
    check_kong();
    if (time && ((time & 0x7FFF) == 0 || !below(time & 0x7FFF, 8))) {
        OBJ_OWN3(o) = (time & 0x7FFF) == 0 ? 12 : time - 1;
        if (negative(OBJ_SPEED_Y(o))) OBJ_SPEED_Y(o) = 0;
        return;
    }
    if (time) OBJ_OWN3(o)--;
    OBJ_SPEED_Y(o) = fallen(OBJ_SPEED_Y(o), -0x70, -0x300);
}
NATIVE(0xBF97C8, glide_gravity, RTS, 0) { glide_gravity(); }

static void glide(void)                                         /* 2C */
{
    if (take_message()) return;
    run_buttons(12);
    KONG_FLAGS(CurKong) |= KF_RUN_ON;
    OBJ_PUSH_X(CurObject) = 0;
    glide_gravity();
    steer_and_move();
}
static void state_2d(void)                                      /* 2D: nobody found who sets it */
{
    if (take_message()) return;
    run_buttons(0);
    glide_gravity();
    approach_x(6, CurObject);
    move_and_animate();
}
NATIVE(0xBF97A5, state_glide, RTL, 0) { glide(); }
NATIVE(0xBF9805, state_2d, RTL, 0) { state_2d(); }

/* ---- under water ------------------------------------------------------------------------------------------------------------------ */

static void swim(void) { if (take_message_swimming()) return; run_buttons(15); sink_and_swim(); check_level_end(); }     /* 2B */
static void steer_both_ways(void) { steer_smoothly(); approach_y(2); swim_and_animate(); }
static void swordfish(void)                                     /* 30 */
{
    if (take_message_swimming()) return;
    run_buttons(17);
    steer_both_ways();
    sword_touches();
    check_level_end();
}
static void thrust_ready(void) { if (!take_message_swimming()) steer_both_ways(); }                      /* 4C */
static void thrusting(void) { if (take_message_swimming()) return; steer_both_ways(); sword_hits(); }    /* 4D */
static void swim_thrown(void) { if (!take_message_swimming()) sink_and_swim(); }                         /* 4A */
static void swim_hurt(void) { GameFlags |= GF_NO_WAY; sink_and_swim(); }                                 /* 3A */
static void swim_hurt_away(void)                                /* 39 */
{
    u16 o = CurObject;
    check_kong();
    GameFlags |= GF_NO_WAY;
    if (out_of_picture()) { OBJ_STATE(o) = ST_ABSENT; OBJ_PICTURE(o) = OBJ_CONTACT(o) = 0; return; }
    set_speed_x(0x400);
    step_both();
    animate_swimming();
}
NATIVE(0xBF9792, state_swim, RTL, 0) { swim(); }
NATIVE(0xBF9891, state_swordfish, RTL, 0) { swordfish(); }
NATIVE(0xBF9E5A, state_thrust_ready, RTL, 0) { thrust_ready(); }
NATIVE(0xBF9E76, state_thrust, RTL, 0) { thrusting(); }
NATIVE(0xBF9E2F, state_swim_thrown, RTL, 0) { swim_thrown(); }
NATIVE(0xBF9B95, state_swim_hurt, RTL, 0) { swim_hurt(); }
NATIVE(0xBF9B68, state_swim_hurt_away, RTL, 0) { swim_hurt_away(); }

static void still(void) { count_protection(); check_level_end(); }                                       /* 51 */
NATIVE(0xBF9F89, state_still, RTL, 0) { still(); }

/* ==== types 1 and 2 ================================================================================================= */

static void (*const states[])(void) = {                         /* the order of the table $BF84CA */
    walk, jump, follow, swap_come, swap_go, follow_beside, follow_back, tossed,
    state_8, hurt_run, take_over, dying, absent, hurt, take_over_wait, thrown_back,
    cart_jump, only_animation, roll_start, roll, ride, ride_jump, only_animation, carry,
    take_or_throw, tyre_jump, carry_jump, exit_level, exit_fall, exit_walk, walk_until_dark, door,
    door_walk, float_down, duck, swap_arc, gone, on_rope, on_level_rope, crawl,
    shot, in_barrel, shot_away, swim, glide, state_2d, in_cart, held_51,
    swordfish, walk_in, walk_and_animate, follow_level_rope, follow_rope, follow_barrel, follow_swim, swim_swap,
    walk_and_animate, swim_hurt_away, swim_hurt, fallen_out, exit_slow, exit_slow_walk, exit_slow_dark, bonus_fallen,
    left_51, walk_in_far, only_animation, speaks_behind, won_dark, won_nothing, come_out, in_start_barrel,
    start_shot, walk_until_dark, swim_thrown, swim_dying, thrust_ready, thrusting, to_sign_room, from_sign_room,
    leave_dark, still, slap, wait_start_on_foot, hurt_jump, only_animation, wait_start_swimming
};
void run_kong(u16 k)
{
    CurKong = k;
    ASSUME(k == CurObject - 2 && OBJ_STATE(CurObject) < 87);
    OnTyre = KONG_TYRE(k);
    KONG_TYRE(k) = 0;
    OBJ_FLAGS(CurObject) &= ~BEHIND;
    states[OBJ_STATE(CurObject)]();
}
NATIVE(0xBF84AB, run_kong_1, RTL, 0) { run_kong(0); }
NATIVE(0xBF84A4, run_kong_2, RTL, 0) { run_kong(2); }

/* $BF845F: takes the types away from all objects that do not belong to the scenery ($BF817E, 4 bytes for each type, bit 6), but not from what the Kong carries */
static void hide_objects(void)
{
    if (GameFlags & 0x0200) return;
    cpu.db = 0xBF;
    u16 thing = W16(0x004C) = KONG_CARRIES(played_kong() - 2);
    ASSUME(IS_OBJECT(thing));
    u16 type = W16(0x004E) = OBJ_TYPE(thing);
    for (u16 o = 6; o < 0x34; o += 2) {
        OBJ_KEPT_TYPE(o) = OBJ_TYPE(o);
        ASSUME(OBJ_TYPE(o) < 0x100);
        if (!(rom16(0xBF817E + 4 * OBJ_TYPE(o)) & 0x40)) OBJ_TYPE(o) = 0;
    }
    if (thing) OBJ_TYPE(thing) = type;
}
NATIVE(0xBF845F, hide_objects, RTL, 0) { hide_objects(); }

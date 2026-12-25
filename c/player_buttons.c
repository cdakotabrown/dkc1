/* What the buttons do: ten tables of 19 actions, one column for each kind of state. $BFB2C5-$BFC391. docs/player.md "Button tables" */
#include "player.h"
#include "player_ext.h"

#define CodesEntered    W16(0x056B)
#define MapPointer      W16(0x0040)
#define PAD_HELD(p)     W16(0x0500 + 2 * (p))
#define PAD_PRESSED(p)  W16(0x0504 + 2 * (p))

/* the state routines run with the two Kongs only */
static void check_kong(void) { ASSUME((CurObject == 2 || CurObject == 4) && CurKong == CurObject - 2); }
static void check_animal(void) { ASSUME(IS_OBJECT(KONG_ANIMAL(CurKong))); }
static void check_rope(void) { ASSUME(IS_OBJECT(HeldRope)); }

/* ---- Left and Right --------------------------------------------------------------------------------------------- */

static void face_left(void)  { check_kong(); OBJ_ATTR(CurObject) |= FLIP_X; }
static void face_right(void) { check_kong(); OBJ_ATTR(CurObject) &= ~FLIP_X; }
NATIVE(0xBFB67D, face_left, RTS, X)  { face_left(); cpu.x = CurObject; }
NATIVE(0xBFB78C, face_right, RTS, X) { face_right(); cpu.x = CurObject; }

/* $BFB581 */
static u16 running_speed(void)
{
    check_kong(); check_animal();
    u16 animal = KONG_ANIMAL(CurKong);
    if (animal) return OBJ_TYPE(animal) == EXPRESSO ? 0x400 : OBJ_TYPE(animal) == WINKY ? 0x300 : 0x380;
    return OBJ_STATE(CurObject) == ST_CRAWL ? 0x180 : 0x300;
}
NATIVE(0xBFB581, running_speed, RTS, A | X) { ASSUME(cpu.y == CurKong); cpu.a = running_speed(); cpu.x = CurObject; }

/* $BFB5BC */
static u16 walking_speed(void)
{
    check_kong(); check_animal();
    u16 animal = KONG_ANIMAL(CurKong);
    if (animal) return OBJ_TYPE(animal) == EXPRESSO ? 0x300 : 0x200;
    return OBJ_STATE(CurObject) == ST_CRAWL ? 0x180 : 0x200;
}
NATIVE(0xBFB5BC, walking_speed, RTS, A | X) { ASSUME(cpu.y == CurKong); cpu.a = walking_speed(); cpu.x = CurObject; }

/* $BFB52C: the speed on foot or on the animal; notes when Y was held. Kong 2 is an eighth faster, not in the animals' rooms. */
static u16 speed_with_y(void)
{
    u16 k = CurKong, speed;
    check_kong();
    if (ButtonsHeld & Y_BUTTON || KONG_FLAGS(k) & KF_RUN_ON) {
        KONG_FLAGS(k) |= KF_RUN;
        KONG_Y_HELD_BEFORE(k) = KONG_Y_HELD(k);
        KONG_Y_HELD(k) = FrameCount;
        speed = running_speed();
    } else {
        KONG_FLAGS(k) &= ~KF_RUN;
        speed = walking_speed();
    }
    W16(0x004C) = speed;
    return !(LevelFlags & LF_OWN_RETURN) && CurObject == 4 ? speed + (speed >> 3) : speed;
}
NATIVE(0xBFB52C, speed_with_y, RTS, A | X) { cpu.a = speed_with_y(); cpu.x = CurObject; }

/* $BFB84A: stands on ground that is not steep and dx pixels away it is 8 or more pixels higher */
bool step_in_front(u16 dx)
{
    u16 o = CurObject;
    W16(0x0076) = dx;
    ASSUME(IS_OBJECT(o));
    if (!(OBJ_TOUCHES(o) & 1) || too_steep(o)) return false;
    return (s16)(u16)(ground_below(OBJ_X(o) + dx, o) - OBJ_Y(o)) >= 8;
}
NATIVE(0xBFB84A, step_in_front, RTL, X | C) { cpu.c = step_in_front(cpu.a); cpu.x = CurObject; }

/* $BFB694, $BFB7A3 */
static void walk(bool left)
{
    u16 o = CurObject, k = CurKong;
    check_kong();
    bool rises_left = OBJ_GROUND_SHAPE(o) & 0x80;
    if (!negative(OBJ_GROUND_GAP(o)) && (OBJ_TOUCHES(o) & 0x1001) == 1 && rises_left == left && too_steep(o)) { OBJ_WANTED_X(o) = 0; return; }
    u16 anim = KONG_ANIM(k);
    if (anim == 0x4D || anim == 0x52 || anim == 5) { if (left) face_left(); else face_right(); }     /* the jumps; on the ground an animation turns it */
    if (ActionSet != 1 && !KONG_ANIMAL(k) && !KONG_CARRIES(k) && step_in_front(left ? -5 : 5)) {
        if (left) face_left(); else face_right();       /* and keeps its wanted speed */
        return;
    }
    u16 speed = speed_with_y();
    OBJ_WANTED_X(o) = left ? -speed : speed;
}
static void walk_left(void)  { walk(true); }
static void walk_right(void) { walk(false); }
NATIVE(0xBFB694, walk_left, RTS, 0)  { walk_left(); }
NATIVE(0xBFB7A3, walk_right, RTS, 0) { walk_right(); }

/* $BFB689, $BFB798: with an animal or a barrel in the air it turns at once */
static void turn_and_walk_left(void)  { face_left(); walk_left(); }
static void turn_and_walk_right(void) { face_right(); walk_right(); }
NATIVE(0xBFB689, turn_and_walk_left, RTS, 0)  { turn_and_walk_left(); }
NATIVE(0xBFB798, turn_and_walk_right, RTS, 0) { turn_and_walk_right(); }

/* $BFB623, $BFB73A: thrown back: only to the side it looks to does the pad change nothing */
static void push_left(void)  { check_kong(); if (!(OBJ_ATTR(CurObject) & FLIP_X)) walk_left(); }
static void push_right(void) { check_kong(); if (OBJ_ATTR(CurObject) & FLIP_X) walk_right(); }
NATIVE(0xBFB623, push_left, RTS, 0)  { push_left(); }
NATIVE(0xBFB73A, push_right, RTS, 0) { push_right(); }

/* $BFB62D, $BFB744: turns a roll round, with $0300 at least */
static void roll_to(bool left)
{
    u16 o = CurObject;
    check_kong();
    if (OBJ_TOUCHES(o) & 1 && too_steep(o)) return;
    if (left) face_left(); else face_right();
    u16 wanted = OBJ_WANTED_X(o);
    if (wanted == 0) {
        if (KONG_ANIM(CurKong) != 0x19) ROLL_SPEED(CurKong) = OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = left ? -0x200 : 0x200;
    } else if (negative(wanted) == left) {
        u16 speed = left ? -wanted : wanted;
        if (below(speed, 0x300)) speed = 0x300;
        OBJ_WANTED_X(o) = left ? -speed : speed;
    } else OBJ_WANTED_X(o) = -wanted;
}
static void roll_left(void)  { roll_to(true); }
static void roll_right(void) { roll_to(false); }
NATIVE(0xBFB62D, roll_left, RTS, 0)  { roll_left(); }
NATIVE(0xBFB744, roll_right, RTS, 0) { roll_right(); }

/* the others: swimming, with Enguarde; $BFC1E3 stands still */
static void want_x(u16 speed) { check_kong(); OBJ_WANTED_X(CurObject) = speed; }
static void want_y(u16 speed) { check_kong(); OBJ_WANTED_Y(CurObject) = speed; }
static u16 enguarde_speed(void) { return LevelFlags & LF_OWN_RETURN ? 0x300 : 0x200; }
static void stand_still(void) { want_x(0); OBJ_FLAGS(CurObject) &= ~1; }
NATIVE(0xBFC1E3, stand_still, RTS, 0) { stand_still(); }

/* ---- Up and Down ------------------------------------------------------------------------------------------------ */

/* $BFB40D, $BFB480: on an upright rope; one that moves by itself can only be climbed against its way */
static void climb_up(void)
{
    check_rope();
    if ((s16)OBJ_OWN5(HeldRope) > 0) return;
    want_y(ButtonsHeld & Y_BUTTON ? 0x280 : 0x180);
}
static void climb_down(void)
{
    check_rope();
    if (negative(OBJ_OWN5(HeldRope))) return;
    want_y(ButtonsHeld & Y_BUTTON ? -0x380 : -0x280);
}
NATIVE(0xBFB40D, climb_up, RTS, 0)   { climb_up(); }
NATIVE(0xBFB480, climb_down, RTS, 0) { climb_down(); }

/* $BFB49F */
static void duck(void)
{
    u16 o = CurObject, k = CurKong, anim = KONG_ANIM(k);
    check_kong();
    if (anim == 0x67 || anim == 0x17 || anim == 0x16) return;
    if ((OBJ_TOUCHES(o) & 0x0101) != 0x0101) return;            /* the original then looks at Down and at the barrel, without any effect */
    if (OnTyre & 1 || !negative(OBJ_SPEED_Y(o)) || KONG_CARRIES(k) || KONG_ANIMAL(k) || ROLL_PHASE(k) == 4) return;
    if (anim == 0x58 || anim == 0x57 || anim == 0x56 || anim == 0x54) return;                   /* ducks or crawls already */
    OBJ_STATE(o) = ST_DUCK;
    ROLL_PHASE(k) = 0;
    change_animation(0x54);
}
NATIVE(0xBFB49F, duck, RTS, 0) { duck(); }

/* ---- A: gets off, or changes the Kongs --------------------------------------------------------------------------- */

/* $BFC0C6: the Kong that has been played claps the other one's hand */
static void clap(void) { start_animation_of_kong((ActiveKong == 1) == (CurObject == 2) ? 0x4F : 0x50); }
NATIVE(0xBFC0C6, clap, RTS, X) { check_kong(); clap(); cpu.x = CurObject; }

/* $BFC0A0 */
static void stop_and_clap(u16 o)
{
    ASSUME(o == 2 || o == 4);
    OBJ_OWN1(o) = -1;
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = OBJ_SPEED_Y(o) = 0;
    u16 object = CurObject, kong = CurKong;
    CurObject = o; CurKong = o - 2;
    clap();
    CurObject = object; CurKong = kong;
}
NATIVE(0xBFC0A0, stop_and_clap, RTS, 0) { stop_and_clap(cpu.x); }

/* $BFC08B */
static void both_clap(void)
{
    check_kong();
    OBJ_OWN1(CurObject ^ 6) = 0x20;                             /* overwritten at once */
    stop_and_clap(2);
    stop_and_clap(4);
}
NATIVE(0xBFC08B, both_clap, RTS, 0) { both_clap(); }

/* $BFC121 */
void remember_places(void)
{
    KONG_GOAL_X(2) = OBJ_X(2); KONG_GOAL_Y(2) = OBJ_Y(2);
    KONG_GOAL_X(0) = OBJ_X(4); KONG_GOAL_Y(0) = OBJ_Y(4);
}
NATIVE(0xBFC121, remember_places, RTS, X | Y) { remember_places(); cpu.x = 2; cpu.y = 4; }

/* $BFC190: the two swim to each other in $20 frames */
static void swim_past_each_other(u16 a, u16 b)
{
    ASSUME(a < 0x34 && b < 0x34 && a != b && !((a | b) & 1));
    OBJ_OWN1(b) = 0x20;
    OBJ_SPEED_X(b) = (OBJ_X(a) - OBJ_X(b)) << 3; OBJ_SPEED_X(a) = -OBJ_SPEED_X(b);
    OBJ_SPEED_Y(b) = (OBJ_Y(a) - OBJ_Y(b)) << 3; OBJ_SPEED_Y(a) = -OBJ_SPEED_Y(b);
}
NATIVE(0xBFC190, swim_past_each_other, RTS, 0) { swim_past_each_other(cpu.x, cpu.y); }

/* $BFC1BF */
static void play_other_kong(void) { if (ActiveKong == 1) ActiveKong = 2; else if (ActiveKong == 2) ActiveKong = 1; }
NATIVE(0xBFC1BF, play_other_kong, RTS, 0) { play_other_kong(); }

/* $BFBFD7: Select, also A without an animal */
static void change_places(void)
{
    u16 o = CurObject, k = CurKong;
    check_kong();
    if (OBJ_STATE(o) == ST_WAIT_START || !(GameFlags & GF_TWO_KONGS) || OBJ_STATE(o) == ST_TYRE_JUMP) return;
    if (KONG_ANIMAL(k) || KONG_CARRIES(k) || FadeStep || WayMarks & 0x40) return;
    WayMarks |= 0x40;                                           /* until Select is let go */
    if (LevelLook == LOOK_WATER) {
        ButtonsHeld = ButtonsPressed = 0;
        effect_voice_6(0x3E);
        ObjectsWait = 3;
        StateChanged = 1;
        OBJ_STATE(o) = ST_SWIM_SWAP_OTHER; OBJ_STATE(o ^ 6) = ST_SWIM_SWAP;
        OBJ_CONTACT(o) = OBJ_CONTACT(o ^ 6) = 0;
        swim_past_each_other(o, o ^ 6);
        play_other_kong();
        remember_places();
        cpu.x = 2; cpu.y = 4;
        reload_kong_colours();
        return;
    }
    if ((OBJ_TOUCHES(o) & 0x1101) != 0x0101 || !below(magnitude(OBJ_Y(o) - OBJ_Y(o ^ 6)), 8)) return;
    ButtonsHeld = ButtonsPressed = 0;
    ObjectsWait = 3;
    StateChanged = 1;
    if (ActiveKong != 1 && ActiveKong != 2) return;
    play_other_kong();
    OBJ_STATE(2) = OBJ_STATE(4) = ST_PLAYS;                     /* the clap's script goes on with states 3 and 4 */
    both_clap();
}
NATIVE(0xBFBFD7, change_places, RTS, 0) { change_places(); }

/* $BFB881 */
static void get_off(void)
{
    u16 o = CurObject, k = CurKong, animal = KONG_ANIMAL(k);
    check_kong(); check_animal();
    if (LevelFlags & LF_OWN_RETURN || !(ButtonsPressed & A_BUTTON)) return;
    if (!animal) { change_places(); return; }
    ASSUME(animal != o);
    KONG_ANIMAL(k) = AnimalType = AnimalType2 = 0;
    OBJ_MESSAGE(animal) = 8;
    u16 attr = W16(0x0076) = OBJ_ATTR(o);
    OBJ_ATTR(o) = with_palette(attr, OBJ_ATTR(animal));
    OBJ_ATTR(animal) = with_palette(OBJ_ATTR(animal), attr);
    OBJ_X(animal) = OBJ_X(o); OBJ_Y(animal) = OBJ_Y(o);
    OBJ_LAYER(o) = 0xE4; OBJ_LAYER(animal) = 0xD0;
    if (LevelLook == LOOK_WATER) {
        OBJ_SPEED_Y(o) = 0x400; OBJ_WANTED_Y(o) = 0;
        OBJ_CONTACT(o) = CONTACT_NORMAL;
        OBJ_STATE(o) = ST_SWIM;
        start_animation_of_kong(0x65);
    } else {
        OBJ_SPEED_Y(o) = 0x600;
        OBJ_STATE(o) = ST_WALK;
        start_animation_of_kong(8);
    }
}
NATIVE(0xBFB881, get_off, RTS, 0) { get_off(); }

/* ---- B ---------------------------------------------------------------------------------------------------------- */

/* $BFBF0E */
void clear_flag_10(void) { KONG_FLAGS(CurKong) &= ~KF_10; }
NATIVE(0xBFBF0E, clear_flag_10, RTS, Y) { ASSUME(CurKong == 0 || CurKong == 2); clear_flag_10(); cpu.y = CurKong; }

/* what every jump begins with */
static void prepare_jump(u16 flags, u16 gravity)
{
    u16 k = CurKong;
    KONG_FLAGS(k) |= flags;
    KONG_MARKS(k) |= MARK_JUMPED;
    KONG_GRAVITY(k) = gravity;
    ROLL_PHASE(k) = 0;
    OBJ_CONTACT(CurObject) = CONTACT_NORMAL;
    clear_flag_10();
    KONG_FLAGS(k) &= ~KF_ROLLS;
}

/* $BFB92E: in the mine cart; the cart looks at the time */
static void note_b(void) { check_kong(); if (ButtonsPressed & B) KONG_B_PRESSED(CurKong) = FrameCount; }
NATIVE(0xBFB92E, note_b, RTS, 0) { note_b(); }

/* $BFBA83: Expresso; the bit in OBJ_OWN3 says that B was pressed again */
static void glide(void)
{
    u16 o = CurObject;
    OBJ_OWN3(o) |= 0x8000;
    if (OBJ_STATE(o) == ST_GLIDE) return;
    OBJ_STATE(o) = ST_GLIDE;
    OBJ_OWN3(o) = 0x800C;
    OBJ_SPEED_Y(o) = 0x400;
    OBJ_Y(o) += 0x18;
    animate_rider(0x43);
}
/* $BFB9FB: B in the air on an animal */
static void press_b_riding(void)
{
    u16 o = CurObject;
    check_animal();
    if (!(ButtonsPressed & B) || OBJ_TOUCHES(o) & 1 || OBJ_TYPE(KONG_ANIMAL(CurKong)) != EXPRESSO) return;
    if (negative(OBJ_SPEED_Y(o)) || below(OBJ_SPEED_Y(o), 0x200)) glide();
}

/* $BFB940: B jumps; if it was pressed up to 12 frames before the landing and is still held, too */
static void jump(void)
{
    u16 o = CurObject, k = CurKong;
    check_kong();
    if (ButtonsPressed & B) KONG_B_PRESSED(k) = FrameCount;
    else {
        KONG_FLAGS(k) |= KF_B_HELD;
        u16 since = FrameCount - KONG_B_PRESSED(k);
        if (negative(since) || since >= 12) return;
    }
    if (ActionSet == 1) return;
    if (ActionSet == 12) { press_b_riding(); return; }
    u16 state = OBJ_STATE(o);
    if (state != ST_ROLL_START && state != ST_ROLL && state != ST_TYRE_JUMP && (OBJ_GROUND_GAP(o) || too_steep(o))) return;
    prepare_jump(KF_B_HELD | KF_OWN_GRAVITY, k == 0 ? -0x48 : -0x5A);
    HitsInARow = 0;
    if (OnTyre & 1) {
        OBJ_SPEED_Y(o) = 0xA00;
        KONG_GRAVITY(k) = -0x50;
        GameFlags |= GF_JUMPS | GF_CAMERA_UP;
        cpu.x = o;
        lose_ground();
        effect_voice_6(1);
    } else if (KONG_ANIMAL(k)) {
        OBJ_STATE(o) = ST_RIDE_JUMP;
        KONG_GRAVITY(k) = -0x48;
        animate_rider(0x2E);
    } else if (KONG_CARRIES(k)) {
        OBJ_STATE(o) = ST_CARRY_JUMP;
        KONG_GRAVITY(k) = -0x48;
        start_animation_of_kong(0x4D);
    } else {
        OBJ_STATE(o) = ST_JUMP;
        start_animation_of_kong(5);                                /* the script sets the speed */
    }
}
NATIVE(0xBFB940, jump, RTS, 0) { jump(); }

/* $BFBAB8: on a rope: B alone climbs, with Left or Right it jumps off */
static void jump_off_rope(void)
{
    u16 o = CurObject;
    check_kong();
    if (!(ButtonsHeld & (LEFT | RIGHT))) { if (!(ButtonsHeld & (UP | DOWN))) climb_up(); return; }
    if (!(ButtonsPressed & B)) return;
    OBJ_SPEED_Y(o) = 0x700;
    prepare_jump(KF_RUN_ON | KF_OWN_GRAVITY | KF_B_HELD, -0x48);
    OBJ_STATE(o) = ST_JUMP;
    start_animation_of_kong(0x52);
    if (ButtonsHeld & RIGHT) face_right(); else face_left();
}
NATIVE(0xBFBAB8, jump_off_rope, RTS, 0) { jump_off_rope(); }

/* $BFBB41: tells the thing that holds the Kong to let go (or the like: message 1 to the object in OBJ_OWN1) */
static void tell_holder(void) { ASSUME(IS_OBJECT(CurObject) && IS_OBJECT(OBJ_OWN1(CurObject))); OBJ_MESSAGE(OBJ_OWN1(CurObject)) = 1; }
NATIVE(0xBFBB41, tell_holder, RTL, 0) { tell_holder(); }

/* $BFBB58: CurObject is a thing of type $51 and has the Kong's number in OBJ_OWN1: takes the Kong up. CurObject and CurKong are the other Kong's afterwards, if there is one.
 * Rider 0 is possible, too: the mine cart may lose its rider ($B6A00C) and still look at B in the same frame ($B69CDA). Nobody has seen it in play. Then object 0 is
 * treated as a Kong, CurKong is $FFFE, and with two Kongs "the other one" is object 6, whatever that is, with CurKong = 4. The index $FFFE runs into the bank behind DB:
 * the words before the arrays, or bytes of the ROM, which stay as they are, when DB is $BF. */
static void word_before(u16 array, u16 keep, u16 set)
{
    u32 a = ((u32)cpu.db << 16) + array + 0xFFFE;
    wr16(a, (rd16(a) & keep) | set);
}
static void nobody_jumps(void)                                  /* prepare_jump(KF_OWN_GRAVITY | KF_B_HELD, -0x48) for rider 0 */
{
    enum { FLAGS = 0x1699, MARKS = 0x16CD, GRAVITY = 0x16F9, ROLL = 0x16E5 };
    word_before(FLAGS, 0xFFFF, KF_OWN_GRAVITY | KF_B_HELD);
    word_before(MARKS, 0xFFFF, MARK_JUMPED);
    word_before(GRAVITY, 0, (u16)-0x48);
    word_before(ROLL, 0, 0);
    OBJ_CONTACT(0) = CONTACT_NORMAL;
    word_before(FLAGS, (u16)~KF_10, 0);
    word_before(FLAGS, (u16)~KF_ROLLS, 0);
}
static void be_held(void)
{
    u16 o = OBJ_OWN1(CurObject);
    ASSUME(IS_OBJECT(CurObject) && CurObject > 4 && (o == 0 || o == 2 || o == 4));
    OBJ_OWN2(o) = CurObject;
    CurObject = o; CurKong = o - 2;
    if (o) prepare_jump(KF_OWN_GRAVITY | KF_B_HELD, -0x48); else nobody_jumps();
    OBJ_STATE(o) = ST_HELD_51;
    OBJ_SPEED_Y(o) = 0x800;
    if (o) start_animation_of_kong(0x52);
    else { word_before(0x16AD, 0, 0x52); start_animation(0x52 + 0x68); }        /* $BE80A4: every CurKong but 0 is the second Kong */
    o = CurObject;
    OBJ_ANIM_SPEED(o) = 0x200;
    OBJ_GROUND_GAP(o) = 1;
    if (!(GameFlags & GF_TWO_KONGS)) return;
    CurObject = o ^= 6; CurKong = o - 2;
    OBJ_GROUND_GAP(o) = 1;
    OBJ_STATE(o) = ST_FOLLOW;
    if (o < 6) start_animation_of_kong(7);
    else { W16(0x16AD + 4) = 7; start_animation(7 + 0x68); }
    make_way();
    WayRead = WayWrite;
}
NATIVE(0xBFBB58, be_held, RTS, 0) { ASSUME(cpu.x == CurObject); be_held(); }       /* the only caller, $BFBB51, has just loaded it */
/* $BFBB4E */
static void hold_kong(void) { u16 thing = CurObject; be_held(); CurObject = thing; }
NATIVE(0xBFBB4E, hold_kong, RTL, X) { hold_kong(); cpu.x = CurObject; }

/* $BFBC25, $BFBBF8 */
static u16 stroke_speed(void) { return !(ButtonsHeld & (UP | DOWN)) ? 0x200 : ButtonsHeld & UP ? 0x280 : 0x100; }
NATIVE(0xBFBC25, stroke_speed, RTS, A | X) { cpu.a = stroke_speed(); }
static void swim_stroke(void)
{
    u16 o = CurObject;
    check_kong();
    if (!(ButtonsPressed & B)) return;
    effect_voice_6(o == 2 ? 0x75 : 0x76);
    OBJ_SPEED_Y(o) = stroke_speed();
    if (!KONG_ANIMAL(CurKong)) OBJ_ANIM_SPEED(o) = 0x300;
}
NATIVE(0xBFBBF8, swim_stroke, RTS, 0) { swim_stroke(); }

/* $BFBFA4: two players: the new one takes over. The test of the buttons has no effect: it is enough to hold B or Y. */
static void take_over(void)
{
    u16 o = CurObject;
    check_kong();
    if (below(OBJ_OWN5(o), 0x20)) return;
    OBJ_STATE(o) = LevelLook == LOOK_WATER ? ST_SWIM : ST_JUMP;
    ObjectsWait = 0;
}
NATIVE(0xBFBFA4, take_over, RTS, 0) { take_over(); }

/* ---- Y ---------------------------------------------------------------------------------------------------------- */

/* $BFBC4F: Y is not held: throws what it carries, or puts it down */
static void let_go(void)
{
    u16 o = CurObject, k = CurKong, anim = KONG_ANIM(k);
    ASSUME(k == 0 || k == 2);
    if (!KONG_CARRIES(k) || anim == 0x4A || anim == 0x4B) return;
    check_kong();
    if (!OBJ_GROUND_GAP(o) && ButtonsHeld & DOWN) {
        if (anim == 0x47) return;                               /* is still picking it up */
        OBJ_WANTED_X(o) = 0;
        start_animation_of_kong(0x4B);
    } else {
        OBJ_WANTED_X(o) = 0;
        start_animation_of_kong(0x4A);
    }
}
NATIVE(0xBFBC4F, let_go, RTS, 0) { let_go(); }

/* $BFBE82: is there a barrel where its hands are? */
static bool pick_up(void)
{
    u16 o = CurObject, k = CurKong;
    check_kong();
    if (!(OBJ_TOUCHES(o) & 1) || KONG_ANIM(k) == 0x4A) return false;
    place_numbered_box(2);
    if (!touches_object(0x10) || below(OtherObject, 6)) return false;
    u16 thing = KONG_CARRIES(k) = OtherObject;
    OBJ_MESSAGE(thing) = 0x10;
    OBJ_OWN1(thing) = o; OBJ_OWN2(thing) = 0; OBJ_OWN3(thing) = 0;
    OBJ_ATTR(thing) = (OBJ_ATTR(thing) & ~(FLIP_X | FLIP_Y)) | (OBJ_ATTR(o) & (FLIP_X | FLIP_Y));
    OBJ_LAYER(thing) = 0xE0; OBJ_LAYER(o) = 0xE4;
    OBJ_WANTED_X(o) = 0;
    OBJ_STATE(o) = ST_CARRY;
    KONG_FLAGS(k) &= ~(KF_FAST_ROLL | KF_ROLLS);
    start_animation_of_kong(0x47);
    return true;
}
NATIVE(0xBFBE82, pick_up, RTS, C) { cpu.c = pick_up(); }

/* $BFBD98: X stays */
void begin_roll(u16 k)
{
    ASSUME(k == 0 || k == 2);
    ROLL_PHASE(k) = 1;
    HitsInARow = 0;
    ROLL_SPEED(k) = ButtonsHeld & (LEFT | RIGHT) ? 0x300 : 0x100;
    KONG_Y_PRESSED(k) = KONG_ROLL_START(k) = FrameCount;
    if (below(FrameCount - KONG_Y_HELD_BEFORE(k), 0x10)) {      /* has run just now */
        ROLL_SPEED(k) = 0x400;
        KONG_FLAGS(k) |= KF_FAST_ROLL;
    } else KONG_FLAGS(k) &= ~KF_FAST_ROLL;
    if (CurObject != 2) { W16(0x0076) = ROLL_SPEED(k); ROLL_SPEED(k) += ROLL_SPEED(k) >> 3; }
}
NATIVE(0xBFBD98, begin_roll, RTL, X | Y) { begin_roll(cpu.y); }

/* $BFBDF2 */
void roll_on(u16 o, u16 k)
{
    check_kong();
    ASSUME(o == CurObject && k == CurKong);
    OBJ_STATE(o) = ST_ROLL_START;
    OBJ_WANTED_X(o) = OBJ_ATTR(o) & FLIP_X ? -ROLL_SPEED(k) : ROLL_SPEED(k);
    KONG_FLAGS(k) |= KF_ROLLS;
    start_animation_of_kong(0x18);
    stop_at_edge();
}
NATIVE(0xBFBDF2, roll_on, RTL, 0) { roll_on(cpu.x, cpu.y); }

/* $BFBCE3: Kong 1, Down and Y */
static bool slap_ground(void)
{
    u16 o = CurObject, k = CurKong;
    ASSUME(o == CurObject && IS_OBJECT(o));
    if (!(ButtonsHeld & DOWN) || !(ButtonsPressed & Y_BUTTON) || negative(OBJ_GROUND_GAP(o)) || k != 0 || KONG_ANIM(k) == 0x67) return false;
    OBJ_SPEED_X(o) = 0;
    start_animation_of_kong(0x67);
    OBJ_STATE(o) = ST_SLAP;
    ROLL_PHASE(k) = 0;
    return true;
}
NATIVE(0xBFBCE3, slap_ground, RTS, X | Y | C) { ASSUME(cpu.x == CurObject && cpu.y == CurKong); cpu.c = slap_ground(); cpu.x = CurObject; cpu.y = CurKong; }

/* $BFBD20: no roll yet. Y begins one, also up to 8 frames before the landing. */
static void press_y_standing(void)
{
    u16 o = CurObject, k = CurKong;
    if (slap_ground()) return;
    if (ButtonsPressed & Y_BUTTON) KONG_Y_PRESSED(k) = FrameCount;
    if (KONG_ANIM(k) == 0x17 || KONG_ANIM(k) == 0x16 || negative(OBJ_GROUND_GAP(o))) return;
    if (OBJ_GROUND_GAP(o) != 0 || !negative(OBJ_SPEED_Y(o))) {
        if (ButtonsPressed & Y_BUTTON && !KONG_CARRIES(k)) ROLL_PHASE(k) = 0;
        return;
    }
    if (!(ButtonsPressed & Y_BUTTON)) {
        u16 since = FrameCount - KONG_Y_PRESSED(k);
        if (negative(since) || since >= 8) return;
    }
    if (OnTyre & 1 || too_steep(o)) return;
    begin_roll(k);
    roll_on(o, k);
}
/* $BFBE1E */
static void note_y_pressed(void) { if (ButtonsPressed & Y_BUTTON) KONG_Y_PRESSED(CurKong) = FrameCount; }
/* $BFBE30: it has rolled over an enemy: faster */
static void roll_faster(void)
{
    u16 k = CurKong;
    ROLL_PHASE(k) = 3;
    KONG_Y_PRESSED(k) = FrameCount;
    u16 speed = ROLL_SPEED(k) + 0x100;
    ROLL_SPEED(k) = below(speed, 0x800) ? speed : 0x800;
    roll_on(CurObject, k);
}
/* $BFBE56: riding: Rambi charges */
static void charge(void)
{
    u16 k = CurKong;
    check_animal();
    if (!(ButtonsPressed & Y_BUTTON) || OBJ_TYPE(KONG_ANIMAL(k)) != RAMBI || KONG_ANIM(k) == 0x3A || KONG_ANIM(k) == 0x3F) return;
    animate_rider(0x3A);
}

/* $BFBCB4 */
static void press_y(void)
{
    u16 k = CurKong;
    check_kong();
    if (KONG_ANIMAL(k)) { charge(); return; }
    if (KONG_CARRIES(k) || pick_up()) return;
    ASSUME(ROLL_PHASE(k) <= 4);
    switch (ROLL_PHASE(k)) {                                    /* table $BFBCD6 */
    case 0: press_y_standing(); break;
    case 1: case 3: note_y_pressed(); break;
    case 2: roll_faster(); break;
    case 4: if (ButtonsPressed & Y_BUTTON) ROLL_PHASE(k) = 0; break;
    }
}
NATIVE(0xBFBCB4, press_y, RTS, 0) { press_y(); }

/* $BFBF1A: picks up or throws; is thrown back */
static void note_y(void) { check_kong(); KONG_Y_TIME(CurKong) = FrameCount; note_y_pressed(); }
NATIVE(0xBFBF1A, note_y, RTS, 0) { note_y(); }

/* $BFBC9C: B or Y on Enguarde. The buttons are taken away, so that the second of the two does not do it again. */
static void press_thrust(void)
{
    check_kong();
    if (!(ButtonsPressed & (B | Y_BUTTON))) return;
    ButtonsPressed &= ~(B | Y_BUTTON);
    if (KONG_ANIMAL(CurKong)) thrust();
}
NATIVE(0xBFBC9C, press_thrust, RTS, 0) { press_thrust(); }

/* ---- the others, and the tables ----------------------------------------------------------------------------------- */

/* $BFBC3D: X rises, a test of the makers, probably */
static void press_x(void) { if (TyresFly) { ASSUME(IS_OBJECT(CurObject)); OBJ_SPEED_Y(CurObject) = 0x200; } }
NATIVE(0xBFBC3D, press_x, RTS, 0) { press_x(); }

/* $BFBF35: Start: not while the picture gets brighter or darker */
static void press_start(void)
{
    check_kong();
    if (OBJ_STATE(CurObject) == ST_WAIT_START || !(ButtonsPressed & START) || Brightness != 15 || FadeStep || GameFlags & GF_PAUSE) return;
    GameFlags |= GF_PAUSE;
    PauseTime = 0x20;
    effect_voice_6(0x52);
}
NATIVE(0xBFBF35, press_start, RTS, 0) { press_start(); }

/* $BFBF77: up and down through the numbers 0-$E5 of all levels: the choice of a level for the makers, probably. True: another number */
static bool choose_level_number(void)
{
    if (!(ButtonsHeld & (UP | DOWN))) return false;
    if (ButtonsHeld & UP) { MapPointer++; if (negative(0xE5 - MapPointer)) MapPointer = 0; }
    else if (negative(--MapPointer)) MapPointer = 0xE5;
    return true;
}
NATIVE(0xBFBF77, choose_level_number, RTL, C) { cpu.c = choose_level_number(); }

enum { LEFT_TABLE = 0xBFC216, RIGHT_TABLE = 0xBFC23C, UP_TABLE = 0xBFC262, DOWN_TABLE = 0xBFC288, A_TABLE = 0xBFC2AE, B_TABLE = 0xBFC2D4, Y_TABLE = 0xBFC2FA, SELECT_TABLE = 0xBFC320,
       NO_LEFT_RIGHT_TABLE = 0xBFC346, NO_UP_DOWN_TABLE = 0xBFC36C };

static void act(u32 table)
{
    ASSUME(ActionSet < 19);
    switch (rom16(table + 2 * ActionSet)) {
    case 0xBA82: case 0xB42E: break;                            /* nothing */
    case 0xB5FF: want_x(-enguarde_speed()); break;
    case 0xB61A: want_x(-0x200); break;
    case 0xB623: push_left(); break;
    case 0xB62D: roll_left(); break;
    case 0xB67D: face_left(); break;
    case 0xB689: turn_and_walk_left(); break;
    case 0xB694: walk_left(); break;
    case 0xB716: want_x(enguarde_speed()); break;
    case 0xB731: want_x(0x200); break;
    case 0xB73A: push_right(); break;
    case 0xB744: roll_right(); break;
    case 0xB78C: face_right(); break;
    case 0xB798: turn_and_walk_right(); break;
    case 0xB7A3: walk_right(); break;
    case 0xC1E3: stand_still(); break;
    case 0xB3E9: want_y(LevelFlags & LF_OWN_RETURN ? 0x400 : 0x300); break;
    case 0xB404: want_y(0x200); break;
    case 0xB40D: climb_up(); break;
    case 0xB45C: want_y(LevelFlags & LF_OWN_RETURN ? -0x400 : -0x300); break;
    case 0xB477: want_y(-0x200); break;
    case 0xB480: climb_down(); break;
    case 0xB49F: duck(); break;
    case 0xC204: want_y(0); break;
    case 0xB881: get_off(); break;
    case 0xBFD7: change_places(); break;
    case 0xB92E: note_b(); break;
    case 0xB940: jump(); break;
    case 0xBAB8: jump_off_rope(); break;
    case 0xBBF8: swim_stroke(); break;
    case 0xBC9C: press_thrust(); break;
    case 0xBF9D: case 0xBFA4: take_over(); break;
    case 0xBCB4: press_y(); break;
    case 0xBF1A: note_y(); break;
    default: native_assume("an action of the tables", __FILE__, __LINE__);
    }
}
static void act_with_test(u16 test_speed, u32 table)            /* ShowOnly: a test of the makers: the pad moves the Kong up and down */
{
    if (ShowOnly) { check_kong(); OBJ_SPEED_Y(CurObject) = test_speed; }
    act(table);
}
static void press_up(void)            { act_with_test(0x200, UP_TABLE); }
static void press_down(void)          { act_with_test(-0x200, DOWN_TABLE); }
static void press_no_up_or_down(void) { act_with_test(0, NO_UP_DOWN_TABLE); }
static void press_left(void)          { act(LEFT_TABLE); }
static void press_right(void)         { act(RIGHT_TABLE); }
static void press_no_left_or_right(void) { act(NO_LEFT_RIGHT_TABLE); }
static void press_a(void)             { act(A_TABLE); }
static void press_b(void)             { act(B_TABLE); }
static void press_b_not(void)         { KONG_FLAGS(CurKong) &= ~(KF_B_HELD | KF_OWN_GRAVITY); }       /* a short jump */
static void press_y_by_state(void)    { act(Y_TABLE); }
static void press_select(void)        { act(SELECT_TABLE); }
NATIVE(0xBFB3D3, press_up, RTS, 0) { press_up(); }
NATIVE(0xBFB447, press_down, RTS, 0) { press_down(); }
NATIVE(0xBFC1F2, press_no_up_or_down, RTS, 0) { press_no_up_or_down(); }
NATIVE(0xBFB5F7, press_left, RTS, 0) { press_left(); }
NATIVE(0xBFB70E, press_right, RTS, 0) { press_right(); }
NATIVE(0xBFC1DB, press_no_left_or_right, RTS, 0) { press_no_left_or_right(); }
NATIVE(0xBFB879, press_a, RTS, 0) { press_a(); }
NATIVE(0xBFB926, press_b, RTS, 0) { press_b(); }
NATIVE(0xBFC20A, press_b_not, RTS, 0) { ASSUME(CurKong == 0 || CurKong == 2); press_b_not(); }
NATIVE(0xBFBC94, press_y_by_state, RTS, 0) { press_y_by_state(); }
NATIVE(0xBFBFCF, press_select, RTS, 0) { press_select(); }

/* two players as a team: whose turn it is follows from who is played. With a code the other one's Select counts, too, and the other one's A unless there is an animal to get off. */
static void choose_pad(void)
{
    TwoPlayerTurn = (ActiveKong & 2) >> 1;
    if (!CodesEntered) return;
    u16 mask = W16(0x0076) = KONG_ANIMAL(CurKong) ? SELECT : SELECT | A_BUTTON;
    u16 mine = TwoPlayerTurn, other = TwoPlayerTurn ^ 1;
    PAD_PRESSED(mine) |= PAD_PRESSED(other) & mask;
    PAD_HELD(mine) |= PAD_HELD(other) & mask;
}

/* $BFB2C5 */
bool run_buttons(u16 set)
{
    u16 k = CurKong;
    check_kong();
    ActionSet = set;
    StateChanged = 0;
    if (TwoPlayerMode == 1) choose_pad();
    ASSUME(TwoPlayerTurn < 2);
    ButtonsPressed = KONG_PRESSED(k) = PAD_PRESSED(TwoPlayerTurn);
    ButtonsHeld = KONG_HELD(k) = PAD_HELD(TwoPlayerTurn);
    KONG_FLAGS(k) &= ~KF_RUN;
    if (ButtonsHeld & UP) press_up(); else if (ButtonsHeld & DOWN) press_down(); else press_no_up_or_down();
    if (ButtonsHeld & LEFT) press_left(); else if (ButtonsHeld & RIGHT) press_right(); else press_no_left_or_right();
    if (ButtonsHeld & A_BUTTON) press_a();
    if (ButtonsHeld & B) press_b(); else press_b_not();
    if (ButtonsHeld & X_BUTTON) press_x();
    if (ButtonsHeld & Y_BUTTON) press_y_by_state(); else let_go();
    if (ButtonsHeld & SELECT) press_select(); else WayMarks &= ~0x40;
    if (ButtonsHeld & START) press_start();
    return StateChanged & 1;
}
NATIVE(0xBFB2C5, run_buttons, RTS, C) { cpu.c = run_buttons(cpu.a); }

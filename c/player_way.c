/* The way of the Kong who is played, the states of the one behind, and how the two change places. $BFC392-$BFC5A4, $BFA8FE, $BFAA08-$BFAA5F, and the states' code from $BF898F on.
 * docs/player.md "The way of the Kong behind" */
#include "player.h"
#include "player_ext.h"

static void check_kong(void) { ASSUME((CurObject == 2 || CurObject == 4) && CurKong == CurObject - 2); }
/* a state is entered with the object in Y ($BF84AD) */
static void check_state(void) { check_kong(); ASSUME(cpu.y == CurObject); }
static void stay_behind(void) { check_kong(); OBJ_FLAGS(CurObject) |= BEHIND; }

/* ---- writing and reading the way ----------------------------------------------------------------------------------- */

#define NEXT_PLACE(p) (((p) + 2) & 0x3F)

/* $BFC3C8. C is the one of the last comparison: code after the objects' frame goes on with it. */
static void write_place(void)
{
    u16 o = CurObject, k = CurKong;
    check_kong();
    if (GameFlags & GF_NO_WAY) { GameFlags ^= GF_NO_WAY; return; }
    LeadAnim = KONG_ANIM(k);
    LeadSpeedX = OBJ_SPEED_X(o);
    LeadWantedX = OBJ_WANTED_X(o);
    LeadGroundGap = OBJ_GROUND_GAP(o);
    if (OBJ_LAST_X(o) == OBJ_X(o) && OBJ_LAST_Y(o) == OBJ_Y(o) && !(OBJ_TOUCHES(o) & 0x1010)) { cpu.c = 1; return; }
    u16 place = WayWrite;
    ASSUME(place < 0x40 && !(place & 1));
    OBJ_LAST_X(o) = WAY_X(place) = OBJ_X(o);
    OBJ_LAST_Y(o) = WAY_Y(place) = OBJ_Y(o);
    WAY_ANIM(place) = KONG_ANIM(k);
    W16(0x004C) = OBJ_TOUCHES(o) << 8;
    WAY_FLAGS(place) = ((KONG_MARKS(k) | (KONG_FLAGS(k) & KF_RUN)) & 0xFF) | OBJ_TOUCHES(o) << 8;
    KONG_MARKS(k) = WAY_FLAGS(place) & ~MARK_JUMPED;
    WayWrite = NEXT_PLACE(place);
    if (WayWrite == WayRead) {                                  /* full: the one behind has to go on */
        WayRead = NEXT_PLACE(WayRead);
        WayMarks |= 1;
        WayAnimWait = 3;
    }
    cpu.c = WayWrite >= WayStop;
    if (WayWrite == WayStop) WayStop = -1;
}
NATIVE(0xBFC3C8, write_place, RTS, C) { write_place(); }

/* $BFC392 */
void write_way(void)
{
    CurObject = played_kong();
    CurKong = CurObject - 2;
    u16 o = CurObject;
    cpu.c = OBJ_STATE(o) >= ST_TYRE_JUMP;
    if (OBJ_STATE(o) != ST_TYRE_JUMP) { write_place(); return; }
    KONG_FLAGS(o) |= KF_RUN;                                    /* a bug: o, not CurKong: Kong 1 sets it for Kong 2, Kong 2 sets a bit of KONG_Y_TIME of Kong 1 */
    OBJ_Y(o) -= 0x10;                                           /* the way is 16 pixels lower than this one's place */
    write_place();
    cpu.c = OBJ_Y(o) >= 0xFFF0;
    OBJ_Y(o) += 0x10;
}
NATIVE(0xBFC392, write_way, RTS, C) { write_way(); }

/* $BF8C9F: does it look away from the other one? */
static void want_to_turn(void)
{
    u16 o = CurObject;
    check_kong();
    if (((u16)(OBJ_X(o ^ 6) - OBJ_X(o)) >> 1 ^ OBJ_ATTR(o)) & FLIP_X) WayMarks |= 0x10;
}
NATIVE(0xBF8C9F, want_to_turn, RTS, X) { want_to_turn(); cpu.x = CurObject; }

/* $BF8CC1 */
static void turn_round(void)
{
    if (!(WayMarks & 0x10)) return;
    check_kong();
    WayMarks ^= 0x10;
    u16 anim = KONG_ANIM(CurKong);
    if (LevelLook == LOOK_WATER || anim == 7 || anim == 0x56 || anim == 0x5A) OBJ_ATTR(CurObject) ^= FLIP_X;
    else change_animation(6);
}
NATIVE(0xBF8CC1, turn_round, RTS, 0) { turn_round(); }

/* to the place WayRead; what the first one did there comes with it */
static u16 go_to_place(void)
{
    u16 o = CurObject, place = WayRead & 0x3F, last = (WayWrite - 2) & 0x3F;
    check_kong(); ASSUME(!((place | last) & 1));
    OBJ_LAST_X(o) = OBJ_X(o); OBJ_LAST_Y(o) = OBJ_Y(o);
    OBJ_X(o) = WAY_X(place); OBJ_Y(o) = WAY_Y(place);
    WayAnim = WAY_ANIM(place);
    KONG_MARKS(CurKong) = WAY_FLAGS(place);
    u16 behind = W16(0x0076) = WAY_X(last) - OBJ_X(o);
    if (behind) want_to_turn();
    return behind;
}
/* $BFC486 */
static void follow_way(void)
{
    u16 o = CurObject, distance = magnitude(go_to_place()), next = NEXT_PLACE(WayRead);
    OBJ_GROUND_GAP(o) = ground_below_object(o) - OBJ_Y(o);
    if (OBJ_GROUND_GAP(o)) {                                    /* in the air it goes on without a stop */
        if (next == WayWrite) return;
        WayRead = next;
        WayMarks |= 2;
        return;
    }
    if (WayMarks & 0x20) WayMarks ^= 0x20;
    else if (WayMarks & 8) { if (below(distance, 0x1C)) { WayMarks &= ~8; return; } }
    else { if (!below(distance, 0x1C)) WayMarks |= 8; return; }
    if (next == WayWrite) return;
    WayRead = next;
    WayMarks |= 4;
    WayAnimWait = 3;
}
NATIVE(0xBFC486, follow_way, RTS, 0) { follow_way(); }

/* $BFC55A: swimming: 32 places behind, it moves only when the ring is full */
static void follow_way_swimming(void) { go_to_place(); }
NATIVE(0xBFC55A, follow_way_swimming, RTS, 0) { follow_way_swimming(); }

/* ---- to a place of its own -------------------------------------------------------------------------------------------- */

/* $BFAA27: a sixteenth of the way, three pixels at least; the last three at once */
static u16 speed_for(u16 way)
{
    if (way == 0) return 0;
    u16 pixels = magnitude(way), speed = below(pixels, 4) ? (u16)(pixels << 8) : (u16)(pixels << 4);
    if (!below(pixels, 4) && below(speed, 0x300)) speed = 0x300;
    return negative(way) ? -speed : speed;
}
NATIVE(0xBFAA27, speed_for, RTS, A | X | Y) { ASSUME(cpu.n == cpu.a >> 15 && cpu.z == (cpu.a == 0)); cpu.a = speed_for(cpu.a); }

/* $BFAA08 */
void fly_to_goal(void)
{
    u16 o = CurObject, k = CurKong;
    check_kong();
    OBJ_SPEED_X(o) = speed_for(KONG_GOAL_X(k) - OBJ_X(o));
    OBJ_SPEED_Y(o) = speed_for(KONG_GOAL_Y(k) - OBJ_Y(o));
}
NATIVE(0xBFAA08, fly_to_goal, RTS, X) { fly_to_goal(); cpu.x = CurObject; }

/* is the ground there nearly as high as the Kong? */
static bool level_ground_at(u16 x, u16 o)
{
    W16(0x0078) = x;
    return below(magnitude(ground_below(x, o) - OBJ_Y(o)), 0x1C);
}
/* $BFA8FE: the first one stands: go to 28 pixels behind its back, or before it */
static void go_beside(void)
{
    u16 o = CurObject, k = CurKong, first = o ^ 6;
    check_kong();
    if (OBJ_GROUND_GAP(o)) return;
    W16(0x0076) = OBJ_X(first) - OBJ_X(o);
    u16 distance = W16(0x0078) = magnitude(W16(0x0076));
    if (below(magnitude(distance - 0x1C), 2)) return;           /* is there */
    if (OBJ_WANTED_X(first) || magnitude(OBJ_SPEED_X(first)) >> 5 || OBJ_GROUND_GAP(first)) return;
    u16 behind = W16(0x0076) = OBJ_ATTR(first) & FLIP_X ? 0x1C : -0x1C;
    if (!level_ground_at(OBJ_X(first) + behind, o) && !level_ground_at(OBJ_X(first) - behind, o)) return;
    KONG_GOAL_X(k) = W16(0x0078);
    OBJ_WANTED_X(o) = OBJ_SPEED_X(o) = OBJ_SPEED_Y(o) = 0;
    OBJ_STATE(o) = ST_FOLLOW_BESIDE;
    OBJ_FLAGS(o) |= BEHIND;
    WayEnd = WayWrite;
    WayAnimWait = 3;
    KONG_FLAGS(k) |= KF_BESIDE;
    change_animation(WayAnim == 0x5A || WayAnim == 0x56 || WayAnim == 0x57 ? 0x5A : 3);     /* under a low ceiling it crawls */
}
NATIVE(0xBFA8FE, go_beside, RTS, 0) { go_beside(); }

/* ---- the states of the one behind ------------------------------------------------------------------------------------- */

/* $BF8A8C: jumps on enemies, falls and crawls like the first one at this place */
static void take_animation_of_way(void)
{
    u16 anim = W16(0x004C) = WayAnim;
    if (anim == 0x17 || anim == 8) change_animation(0x17);
    else if (anim == 0x57 || anim == 0x56 || anim == 0x5A) change_animation(anim);
}
NATIVE(0xBF8A8C, take_animation_of_way, RTS, 0) { take_animation_of_way(); }

/* $BF8A70, $BF8A7E */
static u16 distance_x(u16 a, u16 b) { return magnitude(OBJ_X(b) - OBJ_X(a)); }
static u16 distance_y(u16 a, u16 b) { return magnitude(OBJ_Y(b) - OBJ_Y(a)); }
NATIVE(0xBF8A70, distance_x, RTS, A | X | Y) { ASSUME(IS_OBJECT(cpu.x) && IS_OBJECT(cpu.y)); cpu.a = distance_x(cpu.x, cpu.y); }
NATIVE(0xBF8A7E, distance_y, RTS, A | X | Y) { ASSUME(IS_OBJECT(cpu.x) && IS_OBJECT(cpu.y)); cpu.a = distance_y(cpu.x, cpu.y); }

/* $BF8ABB: the boss is beaten: this one cheers, too */
static void cheer_behind(void)
{
    u16 o = CurObject;
    if (OBJ_GROUND_GAP(o) || !(GameFlags & GF_CHEER)) return;
    start_animation_of_kong(1);
    OBJ_STATE(o) = ST_ABSENT;
}
/* $BF89C2 */
static void walk_the_way(void)
{
    u16 o = CurObject, k = CurKong;
    follow_way();
    turn_round();
    take_animation_of_way();
    if (KONG_MARKS(k) & MARK_JUMPED) { KONG_MARKS(k) ^= MARK_JUMPED; start_animation_of_kong(7); }
    OBJ_ANIM_SPEED(o) = 0x100;
    step_animation();
    go_beside();
    WayMarks &= ~3;
    cheer_behind();
}
/* $BF898F */
void follow(void)
{
    u16 o = CurObject, first = o ^ 6;
    stay_behind();
    switch (OBJ_STATE(first)) {
    case ST_LEVEL_ROPE:
        if (below(distance_x(o, first), 0x18)) { OBJ_STATE(o) = ST_FOLLOW_LEVEL_ROPE; return; }
        follow_way();                                           /* two places in this frame */
        break;
    case ST_ROPE:
        if (below(distance_x(o, first), 0x0C)) { OBJ_STATE(o) = ST_FOLLOW_ROPE; return; }
        follow_way();
        break;
    case ST_IN_BARREL:
        if (below(distance_x(o, first), 0x20) && below(distance_y(o, first), 0x10)) {
            OBJ_X(o) = OBJ_X(first); OBJ_Y(o) = OBJ_Y(first);
            make_way();
            OBJ_STATE(o) = ST_FOLLOW_BARREL;
            return;
        }
        WayMarks |= 0x20;
        break;
    case ST_HELD_51: case ST_LEFT_51:
        WayMarks |= 0x20;
        break;
    default:
        if (OBJ_TOUCHES(o) & 0x1010) WayMarks |= 0x20;
    }
    walk_the_way();
}
NATIVE(0xBF898F, follow, RTL, 0) { check_state(); follow(); }

/* $BF8C78 */
static void walk_to_goal(void)
{
    u16 o = CurObject;
    check_kong();
    u16 way = W16(0x004C) = KONG_GOAL_X(CurKong) - OBJ_X(o);
    if (way) W16(0x004E) = magnitude(way);                      /* stays as it was when the goal is reached */
    OBJ_SPEED_X(o) = way << 4;
}
NATIVE(0xBF8C78, walk_to_goal, RTS, 0) { ASSUME(cpu.x == CurObject && cpu.y == CurKong); walk_to_goal(); }

/* $BF8C0E */
void follow_beside(void)
{
    u16 o = CurObject;
    stay_behind();
    fall_kong();
    walk_to_goal();
    if (W16(0x004E) >> 3 == 0) want_to_turn();
    turn_round();
    move_with_ground();
    step_animation();
    if (WayEnd == WayWrite) { cheer_behind(); return; }
    OBJ_STATE(o) = ST_FOLLOW_BACK;                              /* the first one has moved */
    make_way_to_last_place();
}
NATIVE(0xBF8C0E, follow_beside, RTL, 0) { check_state(); follow_beside(); }

/* $BF8D00 */
void follow_back(void)
{
    u16 o = CurObject, k = CurKong;
    stay_behind();
    ASSUME(WayRead < 0x40 && !(WayRead & 1));
    KONG_GOAL_X(k) = WAY_X(WayRead);
    KONG_GOAL_Y(k) = WAY_Y(WayRead);
    fly_to_goal();
    step_x();
    step_y();
    W16(0x0076) = KONG_GOAL_X(k) - OBJ_X(o);
    if (W16(0x0076) | (KONG_GOAL_Y(k) - OBJ_Y(o))) { step_animation(); return; }
    KONG_FLAGS(k) &= ~KF_BESIDE;
    OBJ_STATE(o) = ST_FOLLOW;
}
NATIVE(0xBF8D00, follow_back, RTL, 0) { check_state(); follow_back(); }

static void go_on_following(u16 anim)
{
    OBJ_STATE(CurObject) = ST_FOLLOW;
    start_animation_of_kong(anim);
    make_way();
}
static void look_like(u16 o, u16 first) { OBJ_ATTR(o) = (OBJ_ATTR(o) & ~FLIP_X) | (OBJ_ATTR(first) & FLIP_X); }

/* $BF99A2 */
void follow_level_rope(void)
{
    u16 o = CurObject;
    stay_behind();
    if (OBJ_STATE(o ^ 6) == ST_LEVEL_ROPE) look_like(o, o ^ 6);
    else go_on_following(7);
}
NATIVE(0xBF99A2, follow_level_rope, RTL, 0) { check_state(); follow_level_rope(); }

/* $BF99DB: at the same place with the picture of the same position: six pictures ($18 / 4) of each Kong */
enum { ROPE_PICTURES_1 = 0x0714, ROPE_PICTURES_2 = 0x0DC0 };
void follow_rope(void)
{
    u16 o = CurObject, first = o ^ 6;
    stay_behind();
    if (OBJ_STATE(first) != ST_ROPE) { go_on_following(7); return; }
    look_like(o, first);
    OBJ_X(o) = OBJ_X(first); OBJ_Y(o) = OBJ_Y(first);
    u16 mine = o == 2 ? ROPE_PICTURES_1 : ROPE_PICTURES_2, its = o == 2 ? ROPE_PICTURES_2 : ROPE_PICTURES_1;
    u16 position = OBJ_PICTURE(first) - its;
    if (!negative(position) && below(position, 0x18)) { OBJ_PICTURE(o) = mine + position; return; }
    u16 anim = KONG_ANIM(first - 2);
    if (anim == 0x5C || anim == 0x5D) { change_animation(anim); step_animation(); }
}
NATIVE(0xBF99DB, follow_rope, RTL, 0) { check_state(); follow_rope(); }

/* $BF9A6B */
void follow_barrel(void)
{
    u16 o = CurObject, first = o ^ 6;
    stay_behind();
    if (OBJ_STATE(first) != ST_IN_BARREL) {
        OBJ_X(o) = OBJ_X(first); OBJ_Y(o) = OBJ_Y(first);
        go_on_following(0x17);
        OBJ_LOADED(o) = 0;
    }
    OBJ_PICTURE(o) = 0;
}
NATIVE(0xBF9A6B, follow_barrel, RTL, 0) { check_state(); follow_barrel(); }

/* $BF9AAC */
void follow_swim(void)
{
    stay_behind();
    follow_way_swimming();
    turn_round();
    step_animation();
    WayMarks &= ~3;
}
NATIVE(0xBF9AAC, follow_swim, RTL, 0) { check_state(); follow_swim(); }

/* $BF9B60, $BF999A: only the speed and the animation */
void walk_and_animate(void) { check_kong(); step_both(); step_animation(); }
NATIVE(0xBF9B60, swim_swap_other, RTL, 0) { walk_and_animate(); }
NATIVE(0xBF999A, walk_in_behind, RTL, 0) { walk_and_animate(); }

/* ---- changing places ---------------------------------------------------------------------------------------------------- */

/* the one in front changes */
void swap_layers(u16 o)
{
    u16 layer = W16(0x0076) = OBJ_LAYER(o);
    W16(0x0078) = o;
    OBJ_LAYER(o) = OBJ_LAYER(o ^ 6);
    OBJ_LAYER(o ^ 6) = layer;
}

/* $BF8BF5: lands on the height of its goal */
static void stop_at_goal(void)
{
    u16 o = CurObject, k = CurKong;
    check_kong();
    if (negative(OBJ_SPEED_Y(o)) && !below(KONG_GOAL_Y(k), OBJ_Y(o))) OBJ_Y(o) = KONG_GOAL_Y(k);
}
NATIVE(0xBF8BF5, stop_at_goal, RTS, 0) { stop_at_goal(); }

/* $BF8B00: the way in $20 frames: 8 times the distance, by the console's multiplication, so only its low byte */
static void hop_to_each_other(void)
{
    bool right = !negative(OBJ_X(4) - OBJ_X(2));
    reg16(0x4202, magnitude(OBJ_X(4) - OBJ_X(2)) | 0x0800);
    regr16(0x4216);
    u16 speed = regr16(0x4216);
    OBJ_SPEED_X(right ? 2 : 4) = speed;
    OBJ_SPEED_X(right ? 4 : 2) = -speed;
    OBJ_SPEED_Y(2) = OBJ_SPEED_Y(4) = 0x00FF;
    OBJ_OWN1(2) = OBJ_OWN1(4) = 0x20;
}
NATIVE(0xBF8B00, hop_to_each_other, RTS, 0) { hop_to_each_other(); }

/* $BF8BC9, $BF9B49 */
static void put_at_goal(u16 o) { ASSUME(o == 2 || o == 4); OBJ_X(o) = KONG_GOAL_X(o - 2); OBJ_Y(o) = KONG_GOAL_Y(o - 2); OBJ_SPEED_X(o) = 0; }
static void put_at_goal_swimming(u16 o) { put_at_goal(o); OBJ_SPEED_Y(o) = 0; }
NATIVE(0xBF8BC9, put_at_goal, RTS, X) { put_at_goal(cpu.x); }
NATIVE(0xBF9B49, put_at_goal_swimming, RTS, X) { put_at_goal_swimming(cpu.x); }

static void start_animation_of(u16 o, u16 anim)
{
    ASSUME(o == 2 || o == 4);
    u16 object = CurObject, kong = CurKong;
    CurObject = o; CurKong = o - 2;
    start_animation_of_kong(anim);
    CurObject = object; CurKong = kong;
}
/* $BF8BA8, $BF8B9F; $BF9B2B, $BF9B22 */
static void stand(u16 o) { OBJ_SPEED_X(o) = OBJ_SPEED_Y(o) = 0; start_animation_of(o, 1); }
static void float_still(u16 o) { OBJ_SPEED_X(o) = 0; start_animation_of(o, 0x60); }
static void both_stand(void) { stand(2); stand(4); }
static void both_float(void) { float_still(2); float_still(4); }
NATIVE(0xBF8BA8, stand, RTS, 0) { stand(cpu.x); }
NATIVE(0xBF9B2B, float_still, RTS, 0) { float_still(cpu.x); }
NATIVE(0xBF8B9F, both_stand, RTS, 0) { both_stand(); }
NATIVE(0xBF9B22, both_float, RTS, 0) { both_float(); }

/* $BF8ADB */
void swap_come(void)
{
    u16 o = CurObject;
    check_kong();
    if (negative(OBJ_OWN1(o))) { remember_places(); hop_to_each_other(); return; }
    fall_kong();
    step_x();
    step_y();
    stop_at_goal();
    if (--OBJ_OWN1(o)) { step_animation(); return; }
    ROLL_PHASE(0) = ROLL_PHASE(2) = 0;
    put_at_goal(o);
    put_at_goal(o ^ 6);
    OBJ_STATE(o) = ST_WALK;
    follow_state(o ^ 6);
    swap_layers(o);
    ObjectsWait = 0;
    KONG_FLAGS(CurKong) &= ~KF_BESIDE;
    both_stand();
    make_way();
}
NATIVE(0xBF8ADB, swap_come, RTL, 0) { swap_come(); }

/* $BF8BDD */
void swap_go(void)
{
    check_kong();
    if (negative(OBJ_OWN1(CurObject))) return;
    fall_kong();
    step_x();
    step_y();
    stop_at_goal();
    step_animation();
}
NATIVE(0xBF8BDD, swap_go, RTL, 0) { swap_go(); }

/* $BF9AC9 */
void swim_swap(void)
{
    u16 o = CurObject;
    check_kong();
    if (!negative(--OBJ_OWN1(o))) { walk_and_animate(); return; }
    OBJ_CONTACT(o) = CONTACT_NORMAL;
    put_at_goal_swimming(o);
    put_at_goal_swimming(o ^ 6);
    OBJ_STATE(o) = ST_SWIM;
    follow_state(o ^ 6);
    swap_layers(o);
    ObjectsWait = 0;
    KONG_FLAGS(CurKong) &= ~KF_BESIDE;
    both_float();
    make_way();
}
NATIVE(0xBF9AC9, swim_swap, RTL, 0) { swim_swap(); }

/* $BF9382: has arrived */
static void arrive(void)
{
    u16 o = CurObject, k = CurKong;
    KONG_FLAGS(k) &= ~KF_OWN_GRAVITY;
    OBJ_X(o) = OBJ_OWN4(o); OBJ_Y(o) = OBJ_OWN5(o);
    follow_state(o);
    make_way();
    ObjectsWait = 0;
    if (GameFlags & GF_CHANGING) {                              /* the first one was hit meanwhile: this one is played at once */
        GameFlags ^= GF_CHANGING;
        if (ActiveKong) ActiveKong ^= 3;
        begin_protection();
        OBJ_SPEED_Y(o) = OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = 0;
        GameFlags &= ~GF_TWO_KONGS;
        OBJ_STATE(o) = ST_JUMP;
        start_animation_of_kong(5);
        return;
    }
    OBJ_SPEED_Y(o) = 0;
    start_animation_of_kong(LevelLook == LOOK_WATER ? 0x60 : 1);
}
/* $BF93FD: a straight line (from the goal on, in 1/32 pixel: OBJ_SPEED grows by OBJ_WANTED) and on top of it a throw (OBJ_OWN2 its speed, OBJ_OWN3 the speed's change) */
void swap_arc(void)
{
    u16 o = CurObject, k = CurKong;
    stay_behind();
    if (negative(--OBJ_OWN1(o))) { arrive(); return; }
    OBJ_SPEED_X(o) += OBJ_WANTED_X(o);
    OBJ_X(o) = ((s16)OBJ_SPEED_X(o) >> 5) + KONG_GOAL_X(k);
    OBJ_SPEED_Y(o) += OBJ_WANTED_Y(o);
    OBJ_Y(o) = ((s16)OBJ_SPEED_Y(o) >> 5) + KONG_GOAL_Y(k);
    OBJ_OWN3(o) = fallen(OBJ_OWN3(o), -0x60, -0x600);
    OBJ_OWN2(o) += OBJ_OWN3(o);
    step_by(0x0BC1 + o, 0x0E21 + o, OBJ_OWN2(o));
    step_animation();
}
NATIVE(0xBF93FD, swap_arc, RTL, 0) { swap_arc(); }

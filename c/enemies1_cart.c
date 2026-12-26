/* Type $51: the mine cart, with the Kongs in it, empty, or with somebody else; type $52: its sparks. $B69C0E-$B6A6FF. docs/enemies1.md */
#include "enemies1_own.h"
#include "ground.h"

/* A cart has no animation: its picture is made of a tilt and the turn of the wheels, and the words of the animation are used for that. */
#define RIDER(o)        OBJ_OWN1(o)             /* the Kong that is played, or somebody else; 0 none */
#define SECOND(o)       OBJ_OWN2(o)             /* the other Kong */
#define TILT(o)         OBJ_ANIM_NUMBER(o)      /* 0-16, 8 level; NEW before the first frame */
#define TILT_GOAL(o)    OBJ_SMOOTHING(o)        /* as the ground is */
#define TILT_WAIT(o)    OBJ_ANIM_SPEED(o)       /* frames until the next step */
#define WHEELS(o)       OBJ_ANIM_PLACE(o)       /* 0, 4, 8 */
#define WHEELS_WAIT(o)  OBJ_ANIM_TIME(o)
#define LIFTED(o)       OBJ_EACH_FRAME(o)       /* taken off the tilt while it jumps: 2 */
#define LIFTED_TIME(o)  OBJ_OWN3(o)             /* ... and for some frames after it has landed */
#define CLIMB(o)        OBJ_OWN7(o)             /* how far it went up in a frame, 1/256 pixel, evened out over 8 frames */
#define SOUNDS(o)       OBJ_OWNER(o)
#define NEW             0x8000
/* RIDER is $FFFF after somebody else in the cart was hit ($BFF1CF) or his OBJ_OWN6 went below 0 ($BFF1E1), and a cart that runs (STRANGER_RUNS) does not look at that: it goes on with "slot -1",
 * which is the words one byte below those of slot 0. So a rider is an int here, and no index is cut to 16 bits. */
#define GONE            (-1)
#define SEAT(o)         ((s16)RIDER(o))
#define IS_RIDER(r)     ((r) == GONE || ((r) >= 0 && IS_OBJECT(r)))
#define CartInUse       W16(0x1E0F)             /* the cart the Kong sits in; the levels under water have their camera zone here */
#define StrangerComes   W8(0x1E10)              /* $FF while a cart with somebody else is there */
#define RollingSound    W16(0x13769)            /* $7F3769: the one that is on, $17 or 0 */
#define CamAhead        W16(0x1A69)
#define LEVEL           8

enum { WAITS, STANDS, RUNS_EMPTY, RIDDEN, BECOMES_STILL, JUMPS, STRANGER_BEGINS, STRANGER_STANDS, WRECK_BEGINS, WRECK, STRANGER_RUNS_BEGINS, STRANGER_RUNS,
       LEAVES_LEVEL, LEAVES_PICTURE, LEVEL_GETS_DARK, HAS_CRASHED, CAUGHT_AGAIN, RUNS_ON, CART_STATES };

static u16 sign_extended(u8 b) { return (u16)(s8)b; }
/* $B6A0CA */
NATIVE(0xB6A0CA, sign_extended, RTS, A | X | Y) { cpu.a = sign_extended(cpu.a); }

static u16 tilt_shown(u16 o)
{
    u16 tilt = TILT(o) - LIFTED(o);
    return negative(tilt) ? 0 : tilt;
}
static void check_tilt(u16 o) { ASSUME(tilt_shown(o) <= 16); }         /* follows $B6A2FA: 0-16 */

/* ---- sparks --------------------------------------------------------------------------------------------------------------------------------------- */

/* $B6A5AA: at the wheel OBJ_OWN2 of the spark: 0 or $11 */
static void place_spark(u16 cart, u16 spark)
{
    check_tilt(cart);
    ASSUME(OBJ_OWN2(spark) == 0 || OBJ_OWN2(spark) == 0x11);
    look_to(spark, OBJ_SPEED_X(cart));
    OBJ_ATTR(spark) &= ~FLIP_Y;
    u16 wheel = OBJ_OWN2(spark) ^ (flipped(spark) ? 0x11 : 0), at = tilt_shown(cart) + wheel;
    W16(0x4C) = sign_extended(byte(0xA60F + at));
    W16(0x4E) = sign_extended(byte(0xA631 + at));
    OBJ_LAST_X(spark) = OBJ_X(cart);
    OBJ_X(spark) = OBJ_X(cart) + W16(0x4C) - 4;
    OBJ_LAST_Y(spark) = OBJ_Y(cart);
    OBJ_Y(spark) = OBJ_Y(cart) + W16(0x4E) + 6;
}
NATIVE(0xB6A5AA, place_spark, RTS, 0) { ASSUME(IS_OBJECT(cpu.x) && IS_OBJECT(cpu.y)); place_spark(cpu.x, cpu.y); }

/* $B6A599. Quirk: goes on when there was no slot; NewObject is 0 then */
static void make_spark(u16 script, u16 wheel)
{
    u16 cart = CurObject;
    make_quiet(script);
    OBJ_OWN1(NewObject) = cart;
    OBJ_OWN2(NewObject) = wheel;
    place_spark(cart, NewObject);
}
NATIVE(0xB6A599, make_spark, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); ASSUME(cpu.y == 0xC60B || cpu.y == 0xC615); make_spark(cpu.y, cpu.a); }

/* $B6A653 */
static void type_52(void)
{
    u16 o = CurObject, cart = OBJ_OWN1(o);
    ASSUME(IS_OBJECT(o) && o != 0 && IS_OBJECT(cart));
    if (OBJ_GROUND_GAP(cart)) { put_back_if_far(); return; }
    place_spark(cart, o);
    step_animation();
    put_back_if_far_out();
}
NATIVE(0xB6A653, type_52, RTL, 0) { type_52(); }

/* $B6A576: the front wheels come down, after LIFTED_TIME */
static void come_down(void)
{
    u16 o = CurObject;
    if (OBJ_OWN5(o) != OBJ_OWN6(o)) return;             /* always the same but in STRANGER_RUNS */
    if (LIFTED_TIME(o) == 0 || --LIFTED_TIME(o)) return;
    LIFTED(o) = 0;
    make_spark(0xC615, 0x11);
}
NATIVE(0xB6A576, come_down, RTS, X) { ASSUME(IS_OBJECT(CurObject)); come_down(); cpu.x = CurObject; }

/* $B6A52F: on the ground? gap = OBJ_GROUND_GAP before this frame, or anything but 0. True: it has landed, or gave sparks while it rolls (one frame of 32) */
static bool lands(u16 gap)
{
    u16 o = CurObject;
    if (OBJ_GROUND_GAP(o)) return false;
    if (gap == 0) {
        if (random_16() < 0xF800) return false;
        effect_voice_5(0x59);
    } else if (!negative(CartInUse)) effect_voice_6(0x02);
    make_spark(0xC60B, 0);
    LIFTED_TIME(o) = LIFTED(o) ? 15 : 5;
    return true;
}
NATIVE(0xB6A52F, lands, RTS, C | X) { ASSUME(IS_OBJECT(CurObject)); cpu.c = !lands(cpu.a); cpu.x = CurObject; }

/* ---- the picture ----------------------------------------------------------------------------------------------------------------------------------------- */

/* $B6A2C4: one step nearer to TILT_GOAL */
static void wait_with_tilt(u16 o)
{
    u16 gap = OBJ_GROUND_GAP(o);
    TILT_WAIT(o) = gap == 0 || gap >= (u16)-0x30 ? 1 : 8;       /* high above the ground it turns slowly */
}
static void tilt_step(u16 o)
{
    if (TILT(o) == TILT_GOAL(o)) return;
    if (TILT(o) < TILT_GOAL(o)) TILT(o)++; else TILT(o)--;
    wait_with_tilt(o);
}
NATIVE(0xB6A2C4, tilt_step, RTS, X) { ASSUME(IS_OBJECT(cpu.x)); tilt_step(cpu.x); }

/* $B6A255 */
static void follow_ground(void)
{
    u16 o = CurObject;
    own_bank();
    u16 shape = OBJ_GROUND_SHAPE(o);
    ASSUME((shape & 7) < 7);                                    /* 14 bytes: 7 slopes, each for both directions */
    u16 goal = W16(0x4C) = byte(0xA2FA + 2 * (shape & 7) + (shape >> 7 & 1)), gap = OBJ_GROUND_GAP(o);
    if (TILT(o) & NEW) {
        TILT_GOAL(o) = TILT(o) = goal;
        WHEELS_WAIT(o) = 0;
        WHEELS(o) = 0;
        wait_with_tilt(o);
        return;
    }
    if (gap) {
        TILT_WAIT(o) = 0;
        if (negative(OBJ_SPEED_Y(o))) {
            if (gap < (u16)-0x30) return;
            TILT_GOAL(o) = goal;                                /* the ground is near */
            if ((u16)(goal - TILT(o)) < 4) return;
        }
        tilt_step(o);
        tilt_step(o);
        return;
    }
    TILT_GOAL(o) = goal;
    if (magnitude(goal - TILT(o)) < 3 && !COUNT_DOWN(TILT_WAIT(o))) return;
    if (TILT(o) == LEVEL && (OBJ_OWN4(o) & 7) == 0) return;     /* OBJ_OWN4: the ground ahead ($BFFBAE) */
    tilt_step(o);
}
NATIVE(0xB6A255, follow_ground, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); follow_ground(); }

/* $B6A308 */
static void cart_picture(void)
{
    u16 o = CurObject, speed = OBJ_SPEED_X(o);
    come_down();
    own_bank();
    if (speed && COUNT_DOWN(WHEELS_WAIT(o))) {
        u16 wait = ((negative(speed) ? speed : ~speed) >> 8) + 8;       /* the faster, the shorter */
        wait = (wait & 0x0F) >> 1;
        WHEELS_WAIT(o) = wait < 4 ? wait : 4;
        if (negative(speed)) WHEELS(o) = negative(WHEELS(o) - 4) ? 8 : WHEELS(o) - 4;
        else WHEELS(o) = (u16)(WHEELS(o) + 4) < 12 ? WHEELS(o) + 4 : 0;
    }
    check_tilt(o);
    u8 picture = byte(0xA38A + tilt_shown(o));                  /* bit 7: mirrored */
    OBJ_PICTURE(o) = 0x1C84 + (picture & 0x7F) + WHEELS(o);
    W16(0x4C) = (picture & 0x80) >> 1;
    look_to(o, (picture & 0x80) << 8);
}
NATIVE(0xB6A308, cart_picture, RTS, X) { ASSUME(IS_OBJECT(CurObject)); cart_picture(); cpu.x = CurObject; }

/* ---- who sits in it ---------------------------------------------------------------------------------------------------------------------------------------- */

/* $B6A132: a Kong in a level cart is animated (eight pictures, then he keeps still); otherwise he has a picture for each tilt. 0 = nobody to be seen */
enum { FIRST_KONG = 0x06C4, SECOND_KONG_SITS = 0x0EB4, STRANGER = 0x1CF0 };
static u16 rider_picture(int rider, u16 first)
{
    if (first == STRANGER && OBJ_ANIM_PLACE(rider) >= 14) OBJ_ANIM_PLACE(rider) = 0;    /* he begins again */
    if (OBJ_PICTURE(rider) == 0) { W16(0x4E) = 0; return 0; }
    if (W16(0x4C) != LEVEL) {
        OBJ_ANIM_TIME(rider) = 0;
        OBJ_ANIM_PLACE(rider) = 0;
        return first;
    }
    W16(0x4E) = first;
    if (COUNT_DOWN(OBJ_ANIM_TIME(rider))) {
        OBJ_ANIM_TIME(rider) = 2;
        if (OBJ_ANIM_PLACE(rider) != 14) OBJ_ANIM_PLACE(rider)++;
    }
    u16 at = OBJ_ANIM_PLACE(rider) + (first == SECOND_KONG_SITS ? 0 : 2);
    ASSUME(at <= 16);
    return word(0xA197 + 2 * at);
}
NATIVE(0xB6A132, rider_picture, RTS, A | X | Y) { ASSUME(IS_RIDER((s16)cpu.y) && cpu.db == 0xB6); cpu.a = rider_picture((s16)cpu.y, cpu.a); }

/* $B6A0F0 */
static void show_rider(int rider)
{
    if (rider == 0) return;
    ASSUME(IS_RIDER(rider));
    u16 tilt = W16(0x4C);
    W16(0x4E) = 4 * (OBJ_ATTR(rider) & FLIP_X ? 16 - tilt : tilt);
    u16 type = OBJ_TYPE(rider), picture = rider_picture(rider, type == 1 ? FIRST_KONG : type == 2 ? SECOND_KONG_SITS : STRANGER);
    OBJ_PICTURE(rider) = picture + W16(0x4E);
}
NATIVE(0xB6A0F0, show_rider, RTS, X) { ASSUME(cpu.db == 0xB6 && cpu.z == (cpu.y == 0)); u16 x = cpu.x; show_rider((s16)cpu.y); cpu.x = x; }

/* $B6A0D7 */
static void show_riders(void)
{
    u16 o = CurObject;
    own_bank();
    W16(0x4C) = tilt_shown(o);
    show_rider(SEAT(o));
    show_rider(SECOND(o));
}
NATIVE(0xB6A0D7, show_riders, RTS, X) { ASSUME(cpu.x == CurObject && IS_OBJECT(cpu.x)); show_riders(); cpu.x = CurObject; }

/* $B6A047: the one behind: 17 places for the second Kong, 17 for the first one */
static void place_second(u16 o, u16 kong)
{
    check_tilt(o);
    u16 at = tilt_shown(o) + (OBJ_TYPE(kong) == 2 ? 0 : 17);
    W16(0x4C) = sign_extended(byte(0xA0A8 + at));
    OBJ_X(kong) = OBJ_X(o) + sign_extended(byte(0xA086 + at));
    OBJ_Y(kong) = OBJ_Y(o) + W16(0x4C);
}
NATIVE(0xB6A047, place_second, RTS, X) { ASSUME(cpu.db == 0xB6 && IS_OBJECT(cpu.x) && IS_OBJECT(cpu.y)); place_second(cpu.x, cpu.y); }

/* $B6A02B */
static void place_riders(void)
{
    u16 o = CurObject;
    int rider = SEAT(o);
    ASSUME(IS_RIDER(rider) && IS_OBJECT(SECOND(o)));
    if (SECOND(o)) place_second(o, SECOND(o));
    if (rider == 0) return;
    OBJ_X(rider) = OBJ_X(o);
    OBJ_Y(rider) = OBJ_Y(o);
}
NATIVE(0xB6A02B, place_riders, RTS, X) { ASSUME(IS_OBJECT(CurObject) && cpu.db == 0xB6); place_riders(); cpu.x = CurObject; }

/* $B69F7B: the one who is played sits in front */
static void sit_down(u16 o, u16 kong)
{
    ASSUME(IS_OBJECT(kong));
    if (OBJ_TYPE(kong) & ActiveKong) RIDER(o) = kong; else SECOND(o) = kong;
    OBJ_ATTR(kong) &= ~FLIP_X;
    OBJ_ANIM_PLACE(kong) = 0;
    OBJ_ANIM_TIME(kong) = 0;
    OBJ_MESSAGE(kong) = 0;
    OBJ_SPEED_X(kong) = 0;
    OBJ_WANTED_X(kong) = 0;
    OBJ_SPEED_Y(kong) = 0;
    OBJ_TOUCHES(kong) = 0;
    OBJ_CONTACT(kong) = 1;
}
NATIVE(0xB69F7B, sit_down, RTS, X) { ASSUME(IS_OBJECT(cpu.x)); sit_down(cpu.x, cpu.y); }

/* $B69F42: a second Kong gets in at once, wherever he is */
static void second_gets_in(void)
{
    u16 o = CurObject;
    if (ObjectsWait || SECOND(o) || !(GameFlags & GF_TWO_KONGS)) return;
    u16 kong = kong_now() ^ 6;
    OBJ_STATE(kong) = ST_ABSENT;
    sit_down(o, kong);
    ASSUME(IS_OBJECT(RIDER(o)));
    OBJ_LAYER(RIDER(o)) = 0x00D8;
    OBJ_LAYER(SECOND(o)) = 0x00E4;
}
NATIVE(0xB69F42, second_gets_in, RTS, X) { ASSUME(IS_OBJECT(CurObject)); u16 x = ObjectsWait ? cpu.x : CurObject; second_gets_in(); cpu.x = x; }

/* $B69F14 */
static void rolling_sound(void)
{
    u16 o = CurObject, sound = 0;
    if (o != CartInUse) return;
    if (OBJ_GROUND_GAP(o) == 0 && OBJ_TYPE(o)) {
        if (RIDER(o) == 0) return;
        sound = 0x17;
    }
    if (sound == RollingSound) return;
    RollingSound = sound;
    SOUNDS(o) = sound;
    effect_voice_4(sound);
}
NATIVE(0xB69F14, rolling_sound, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); rolling_sound(); }

/* $B69FB5: a cart that stands there, in this state */
static void begin_cart(u16 state)
{
    u16 o = CurObject;
    OBJ_STATE(o) = state;
    RIDER(o) = 0;
    SECOND(o) = 0;
    OBJ_OWN5(o) = OBJ_OWN6(o) = 60;
    TILT(o) = NEW;
    TILT_WAIT(o) = 0;
    OBJ_SPEED_X(o) = 0;
    OBJ_SPEED_Y(o) = 0;
    OBJ_PUSH_X(o) = 0;
    LIFTED_TIME(o) = 0;
    LIFTED(o) = 0;
    OBJ_CONTACT(o) = 0;
}
NATIVE(0xB69FB5, begin_cart, RTS, X) { ASSUME(IS_OBJECT(CurObject)); begin_cart(cpu.a); cpu.x = CurObject; }

/* $B6A000: the Kong is no longer in it (he was hit): it stops, when the other one sat behind him */
static bool sits(u16 kong) { ASSUME(IS_OBJECT(kong)); return OBJ_STATE(kong) == ST_IN_CART; }
NATIVE(0xB6A024, sits, RTS, Z | X | Y) { cpu.z = sits(cpu.y); }
static void look_for_rider(void)
{
    u16 o = CurObject;
    if (RIDER(o) == 0 || sits(RIDER(o))) return;
    RIDER(o) = 0;
    if (SECOND(o) == 0) return;
    OBJ_GROUND_GAP(o) = SECOND(o);                      /* anything but 0 switches the sound off */
    rolling_sound();
    CartInUse = 0;
    begin_cart(STANDS);
}
NATIVE(0xB6A000, look_for_rider, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); look_for_rider(); }

/* $B6A6E5 */
static bool may_get_in(void)
{
    if (GameFlags & GF_TWO_KONGS) return true;
    u16 state = OBJ_STATE(kong_now());
    return state != ST_PLAYS && state != ST_DYING;
}
NATIVE(0xB6A6E5, may_get_in, RTS, C) { cpu.c = may_get_in(); }

/* $B6A1B9: he falls into it */
static bool kong_falls_in(void)
{
    if (!may_get_in() || !negative(OBJ_SPEED_Y(kong_now()))) return false;
    place_picture_box();
    return touches_played_kong(0x41);
}
NATIVE(0xB6A1B9, kong_falls_in, RTS, C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = kong_falls_in(); }

/* $B69C87 */
static void get_in(void)
{
    u16 o = CurObject;
    make_quiet(0x884B);
    CartInUse = o;
    OBJ_STATE(OtherObject) = ST_IN_CART;
    sit_down(o, OtherObject);
    second_gets_in();
    OBJ_STATE(o) = RIDDEN;
    OBJ_WANTED_X(o) = 1;
    CamAhead = 0x50;
    rolling_sound();
    original(0xBFA27F, RTL);                            /* player: drops what he carries */
}
NATIVE(0xB69C87, get_in, RTL, 0) { ASSUME(IS_OBJECT(CurObject) && (OtherObject == 2 || OtherObject == 4)); get_in(); }

/* ---- movement ------------------------------------------------------------------------------------------------------------------------------------------------- */
#define FASTEST 0x0200
/* a speed that stays on its side of 0 and below FASTEST */
static u16 to_the_right(u16 speed) { return negative(speed) ? 0 : speed < FASTEST ? speed : FASTEST; }
static u16 to_the_left(u16 speed) { return !negative(speed) ? 0 : speed >= (u16)-FASTEST ? speed : -FASTEST; }

/* $B6A39B. OBJ_WANTED_X is what the slopes have made of it; the greatest part of the speed is OBJ_PUSH_X, by the tilt: $B6A50D. $B6A4EB: how much a tilt changes it. */
static void cart_moves(void)
{
    u16 o = CurObject;
    own_bank();
    OBJ_LAST_Y(o) = OBJ_Y(o);
    if (negative(OBJ_SPEED_Y(o)) && OBJ_GROUND_GAP(o) == 0) {
        if (!(TILT(o) & 0x80)) {
            u16 speed = OBJ_SPEED_X(o) = OBJ_WANTED_X(o) + OBJ_PUSH_X(o);
            ASSUME(TILT_GOAL(o) <= 16);
            u16 tilt = negative(speed) ? 16 - TILT_GOAL(o) : TILT_GOAL(o), change = word(0xA4EB + 2 * tilt), push = word(0xA50D + 2 * tilt);
            OBJ_PUSH_X(o) = negative(speed) ? -push : push;
            OBJ_WANTED_X(o) = negative(speed) ? to_the_left(OBJ_WANTED_X(o) - change) : to_the_right(OBJ_WANTED_X(o) + change);
        }
        fall_and_walk();
        u16 down = -magnitude(OBJ_SPEED_X(o)) - 0x0200;         /* pressed to the ground, so that it stays on it downhill */
        OBJ_SPEED_Y(o) = down >= 0xF800 ? down : 0xF800;
        if (OBJ_GROUND_GAP(o)) {                                /* the rails have ended: it flies on as it climbed */
            OBJ_Y(o) = OBJ_LAST_Y(o);
            u16 half = (s16)CLIMB(o) >> 1;
            OBJ_SPEED_Y(o) = 5 * half + (half >> 14 & 1);       /* the carry of the doubling comes in */
            return;
        }
    } else {
        if (OBJ_STATE(o) >= BECOMES_STILL) {                    /* in the air */
            u16 climb = W16(0x4C) = (s16)(u16)(CLIMB(o) << 1) >> 8;
            u16 speed = OBJ_SPEED_X(o) = OBJ_WANTED_X(o) + OBJ_PUSH_X(o);
            OBJ_WANTED_X(o) = negative(speed) ? to_the_left(OBJ_WANTED_X(o) + climb) : to_the_right(OBJ_WANTED_X(o) - climb);
            ASSUME(OBJ_STATE(o) != JUMPS || RIDER(o) == 0 || RIDER(o) == 2 || RIDER(o) == 4);       /* the state comes from cart_jumps only; no list has it */
            if (OBJ_STATE(o) == JUMPS && !(W16((u16)(0x16EB + RIDER(o))) & B)) {        /* KONG_HELD: without B it falls sooner */
                u16 down = OBJ_SPEED_Y(o) - 0x80;
                OBJ_SPEED_Y(o) = negative(down) && down < 0xF800 ? 0xF800 : down;
            }
        }
        fall_and_walk();
    }
    CLIMB(o) += (s16)(u16)((u16)((OBJ_Y(o) - OBJ_LAST_Y(o)) << 8) - CLIMB(o)) >> 3;
}
NATIVE(0xB6A39B, cart_moves, RTS, X) { ASSUME(IS_OBJECT(CurObject)); 
    /* TerrainRoutine: the 14 entries of $818C4A, the only thing written there. Asked, because the original goes on with the X that $BFFBAE leaves */
    ASSUME(W16(0x1B0F) == 0x800D || W16(0x1B0F) == 0x8168 || W16(0x1B0F) == 0x831B);
    cart_moves(); cpu.x = CurObject; }

/* $B6A24D */
static void jump_sound(void) { effect_voice_6(0x5F); }
NATIVE(0xB6A24D, jump_sound, RTS, X) { u16 x = cpu.x; jump_sound(); cpu.x = x; }

/* $B6A215 */
static void cart_jumps(void)
{
    u16 o = CurObject;
    if (OBJ_GROUND_GAP(o) || !negative(OBJ_SPEED_Y(o))) return;
    OBJ_SPEED_Y(o) = 0x0900;
    OBJ_STATE(o) = JUMPS;
    TILT_WAIT(o) = 0;
    if (TILT_GOAL(o) > 6) TILT_GOAL(o) = 6;
    LIFTED(o) = 2;
    LIFTED_TIME(o) = 0;
    jump_sound();
}
NATIVE(0xB6A215, cart_jumps, RTS, X) { ASSUME(IS_OBJECT(CurObject)); cart_jumps(); cpu.x = CurObject; }

/* $B6A1D5: B now, or in the last 12 frames. OBJ_STAGE of the cart: 0 = the Kong jumps out of it, 1 = the cart jumps */
static void look_at_b(void)
{
    u16 o = CurObject, k = RIDER(o) - 2;
    ASSUME(RIDER(o) == 0 || RIDER(o) == 2 || RIDER(o) == 4);    /* only in RIDDEN: get_in ($B69C87) has put a Kong there, look_for_rider may have made it 0 */
    if (!(W16((u16)(0x16E9 + k)) & B)) {                /* KONG_PRESSED */
        u16 since = FrameCount - W16((u16)(0x16A5 + k));        /* KONG_B_PRESSED */
        if (negative(since) || !below(since, 12)) return;
    }
    ASSUME(OBJ_STAGE(o) < 2);
    if (OBJ_STAGE(o)) { cart_jumps(); return; }
    original(0xBFBB4E, RTL);                            /* things: throws out who sits in it */
    OBJ_STATE(o) = RUNS_EMPTY;
    RIDER(o) = 0;
    SECOND(o) = 0;
    jump_sound();
}
NATIVE(0xB6A1D5, look_at_b, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); look_at_b(); }

/* $B69FE5: an empty one stops when the Kong is gone */
static void stop_without_kong(void)
{
    if (GameFlags & GF_TWO_KONGS && OBJ_CONTACT(kong_now()) == 0) { RIDER(CurObject) = 0; begin_cart(STANDS); }
}
NATIVE(0xB69FE5, stop_without_kong, RTS, 0) { ASSUME(cpu.x == CurObject && IS_OBJECT(CurObject)); stop_without_kong(); }

/* ---- other carts ------------------------------------------------------------------------------------------------------------------------------------------------- */

/* $B6A66C: somebody (type 5) who sits in it */
static bool make_stranger(void)
{
    u16 o = CurObject;
    if (!make_touchable(0xC61F)) return false;
    u16 stranger = NewObject;
    RIDER(o) = stranger;
    OBJ_OWN1(stranger) = o;
    bool left = negative(OBJ_WANTED_X(o));
    OBJ_WANTED_X(o) <<= 1;                              /* the shift that gets the sign writes the word back */
    W16(0x4C) = (left ? FLIP_X : 0) | o >> 2;           /* quirk: what is left of the slot's number gets into the tiles */
    OBJ_ATTR(stranger) = (OBJ_ATTR(stranger) & ~FLIP_X) | W16(0x4C);
    OBJ_ANIM_TIME(stranger) = 0;
    show_riders();
    place_riders();
    return true;
}
NATIVE(0xB6A66C, make_stranger, RTS, C | X) { ASSUME(IS_OBJECT(CurObject)); cpu.c = !make_stranger(); if (!cpu.c) cpu.x = CurObject; }

/* $B6A6A1: runs into another cart ($8 in OBJ_CONTACT): that one breaks */
static bool breaks_cart(void)
{
    place_picture_box();
    if (!touches_object(8)) return false;
    OBJ_MESSAGE(OtherObject) = 8;
    OBJ_CONTACT(OtherObject) = 0;
    make_quiet(0x884B);
    effect_voice_4(0x11);
    return true;
}
NATIVE(0xB6A6A1, breaks_cart, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); breaks_cart(); }

/* $B69E63, $B69E4E, $B69E8A: at the end of the level: behind the front layer */
static void set_priority_2(u16 o) { OBJ_ATTR(o) = (OBJ_ATTR(o) & ~0x3000) | 0x2000; }
NATIVE(0xB69E63, set_priority_2, RTS, X | Y) { ASSUME(IS_OBJECT(cpu.x)); set_priority_2(cpu.x); }
static void all_priority_2(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(RIDER(o)) && IS_OBJECT(SECOND(o)));
    set_priority_2(o);
    set_priority_2(RIDER(o));
    set_priority_2(SECOND(o));
}
NATIVE(0xB69E4E, all_priority_2, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); all_priority_2(); }
static void look_right(void) { follow_ground(); cart_picture(); }
static void rolls_away(void)
{
    OBJ_SPEED_Y(CurObject) = 0;
    step_both();
    all_priority_2();
    look_right();
    look_for_rider();
    place_riders();
    show_riders();
}
NATIVE(0xB69E8A, rolls_away, RTS, X) { ASSUME(cpu.x == CurObject && IS_OBJECT(CurObject)); rolls_away(); cpu.x = CurObject; }

/* ---- $B69C0E ---------------------------------------------------------------------------------------------------------------------------------------------------------- */
#define TOUCHED_BY_CARTS 8      /* OBJ_CONTACT */
static void free_cart(u16 o, u16 stage) { begin_cart(STANDS); OBJ_STAGE(o) = stage; OBJ_CONTACT(o) = TOUCHED_BY_CARTS; SOUNDS(o) = 0; }

static void cart_breaks(u16 o)
{
    OBJ_MESSAGE(o) = 0;
    original(0xBFBB41, RTL);                            /* things: the one in it gets the message 1 */
    OBJ_STATE(o) = HAS_CRASHED;
    RIDER(o) = 0;
    SECOND(o) = 0;
}

/* $B69D7E: a cart with somebody else in it comes along: its first frame. Without a slot for the stranger it tries again in the next frame */
static void stranger_runs_begins(u16 o)
{
    begin_cart(STRANGER_RUNS);
    effect_voice_4(0x23);
    effect_voice_5(0x23);
    StrangerComes = 0xFF;
    fall_and_walk();
    look_right();
    put_back_if_long_out();
    if (!make_stranger()) { OBJ_STATE(o)--; return; }
    OBJ_CONTACT(RIDER(o)) = 0;
    OBJ_OWN5(o) = OBJ_OWN6(o) = 8;
}
/* $B69D08, $B69ECD: in the air with the Kong: it has jumped, or he has fallen into it once more after a crash */
static void in_the_air(u16 o, bool caught_again)
{
    second_gets_in();
    cart_moves();
    if (!caught_again) rolling_sound();
    look_right();
    show_riders();
    place_riders();
    put_back_if_long_out();
    if (negative(OBJ_SPEED_Y(o)) && lands(0xFFFF)) {
        if (caught_again) OBJ_CONTACT(o) = TOUCHED_BY_CARTS;
        OBJ_STATE(o) = RIDDEN;
    }
}
/* $B69E73: the end of the level: it rolls on while the picture gets dark, then on to the map */
static void level_gets_dark(void)
{
    rolls_away();
    if ((Brightness & 0x0F) == 0) original(0xB884B6, RTL);      /* ground: on to the map; does not come back */
}

static void type_51(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, CART_STATES);
    if (OBJ_MESSAGE(o) == 8) { cart_breaks(o); return; }
    u16 gap = OBJ_GROUND_GAP(o);
    switch (OBJ_STATE(o)) {
    case WAITS:
        free_cart(o, 0);
        /* fall through */
    case STANDS:
        fall_and_walk();
        look_right();
        put_back_if_long_out();
        if (kong_falls_in()) get_in();
        return;
    case RUNS_EMPTY:
        cart_moves();
        stop_without_kong();
        rolling_sound();
        look_right();
        put_back_if_long_out();
        if (kong_falls_in()) get_in();
        return;
    case RIDDEN:
        second_gets_in();
        cart_moves();
        rolling_sound();
        look_right();
        look_for_rider();
        place_riders();
        show_riders();
        look_at_b();
        lands(gap);
        return;
    case BECOMES_STILL:                                 /* in some lists: a cart that jumps when B is pressed; gone when he sits in one already */
        if (OBJ_STATE(kong_now()) == ST_IN_CART) { remove_object(); return; }
        free_cart(o, 1);
        return;
    case JUMPS: in_the_air(o, false); return;
    case CAUGHT_AGAIN: in_the_air(o, true); return;
    case STRANGER_BEGINS:
        begin_cart(STRANGER_STANDS);
        fall_and_walk();
        look_right();
        make_stranger();
        return;
    case STRANGER_STANDS:
        breaks_cart();
        put_back_if_long_out();
        if (negative(RIDER(o))) { OBJ_STATE(o) = WAITS; return; }
        ASSUME(IS_OBJECT(RIDER(o)));
        OBJ_OWN6(RIDER(o)) = OBJ_OWN6(o);
        show_riders();
        return;
    case WRECK_BEGINS:
        begin_cart(WRECK);
        fall_and_walk();
        OBJ_PICTURE(o) = 0x1D40;
        return;
    case WRECK:
        breaks_cart();
        put_back_if_long_out();
        return;
    case STRANGER_RUNS_BEGINS: stranger_runs_begins(o); return;
    case STRANGER_RUNS:
        cart_moves();
        look_right();
        show_riders();
        place_riders();
        put_back_if_long_out();
        if (OBJ_TYPE(o) == 0) StrangerComes = 0;
        OBJ_OWN6(SEAT(o)) = 2 * OBJ_OWN6(o) - OBJ_OWN5(o);
        lands(gap);
        breaks_cart();
        return;
    case LEAVES_LEVEL:
        cart_moves();
        look_right();
        look_for_rider();
        place_riders();
        show_riders();
        if (OBJ_GROUND_GAP(o) == 0) OBJ_STATE(o)++;
        return;
    case LEAVES_PICTURE:
        rolls_away();
        if (below(OBJ_X(o) - CameraX, 0xF0)) return;
        W16(0x051A) = 0x820F;                           /* Brightness and FadeStep: darker every second frame */
        OBJ_STATE(o) = LEVEL_GETS_DARK;
        return;
    case LEVEL_GETS_DARK: level_gets_dark(); return;
    case HAS_CRASHED:                                   /* he may fall in again */
        if (!may_get_in()) { OBJ_STATE(o) = RUNS_ON; return; }
        if (!kong_falls_in()) return;
        get_in();
        OBJ_GROUND_GAP(o) = 0;
        OBJ_SPEED_Y(o) = OBJ_SPEED_Y(o) >> 1 | 0x8000;
        cart_jumps();
        OBJ_STATE(o) = CAUGHT_AGAIN;
        return;
    case RUNS_ON:
        cart_moves();
        rolling_sound();
        look_right();
        lands(gap);
        return;
    }
}
NATIVE(0xB69C0E, type_51, RTL, 0) { assume_level_map(); type_51(); }       /* the ground is looked at through $D3: the map is one of the table $818B94 (c/ground.c) */
/* $B69D7E, $B69E73, $B69ECD: three entries of the table $B69C24 (states $A, $E, $10), also compared by themselves, entered as the table does it */
static u16 cart_here(void) { u16 o = CurObject; ASSUME(IS_OBJECT(o) && o != 0); assume_level_map(); return o; }
NATIVE(0xB69D7E, cart_stranger_runs_begins, RTL, 0) { stranger_runs_begins(cart_here()); }
NATIVE(0xB69E73, cart_level_gets_dark, RTL, 0) { cart_here(); level_gets_dark(); }
NATIVE(0xB69ECD, cart_caught_again, RTL, 0) { in_the_air(cart_here(), true); }

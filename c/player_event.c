/* What happens to a Kong: hits, losing things, protection, low ceilings, slopes, falling out, jumping on enemies; how fast its animation runs.
 * $BF9044, $BF953F, $BF98DB, $BFA067-$BFA8E2, $BFA9FC, $BFAA60-$BFAC48. docs/player.md */
#include "player.h"
#include "player_ext.h"

static void check_kong(void) { ASSUME((CurObject == 2 || CurObject == 4) && CurKong == CurObject - 2); }
static void check_object(u16 o) { ASSUME(IS_OBJECT(o)); }

enum { MESSAGE_HIT = 1, MESSAGE_GET_OFF = 8, MESSAGE_THROWN_OFF = 0x10, MESSAGE_HIT_20 = 0x20, MESSAGE_THROW_UP = 0x40, MESSAGE_LOSE_GROUND = 0x80 };     /* OBJ_MESSAGE */
enum { SCRIPT_STARS = 0x884B };                 /* the small thing that shows where an enemy was hit; bank $B5 */

/* $BFA9FC */
void change_animation(u16 number) { check_kong(); if (KONG_ANIM(CurKong) != number) start_animation_of_kong(number); }
NATIVE(0xBFA9FC, change_animation, RTS, 0) { change_animation(cpu.a); }

/* $BFA067 */
void follow_state(u16 o) { check_object(o); OBJ_STATE(o) = LevelLook == LOOK_WATER ? ST_FOLLOW_SWIM : ST_FOLLOW; }
NATIVE(0xBFA067, follow_state, RTS, X) { follow_state(cpu.x); }

/* $BF9044 */
void stop_at_edge(void) { if (at_an_edge()) OBJ_SPEED_X(CurObject) = OBJ_WANTED_X(CurObject) = 0; }
NATIVE(0xBF9044, stop_at_edge, RTS, 0) { stop_at_edge(); }

/* $BF98DB */
void thrust(void)
{
    u16 o = CurObject;
    check_kong(); check_object(KONG_ANIMAL(CurKong));
    if (KONG_ANIM(CurKong) == 0x3D) return;
    animate_rider(0x3A);
    OBJ_SPEED_Y(o) = 0;
    OBJ_STATE(o) = ST_THRUST_READY;
    if (OBJ_WANTED_X(o)) OBJ_ATTR(o) = (OBJ_ATTR(o) & ~FLIP_X) | (OBJ_WANTED_X(o) >> 1 & FLIP_X);
}
NATIVE(0xBF98DB, thrust, RTS, 0) { thrust(); }

/* ---- hits ------------------------------------------------------------------------------------------------------- */

/* $BFA47C */
static void to_front(void) { check_object(CurObject); OBJ_LAYER(CurObject) = 0xE4; }
NATIVE(0xBFA47C, to_front, RTS, X) { to_front(); cpu.x = CurObject; }

/* $BFA4D5 */
void begin_protection(void)
{
    check_kong();
    OBJ_CONTACT(CurObject) = CONTACT_PROTECTED;
    KONG_PICTURE(CurKong) = OBJ_PICTURE(CurObject);
    KONG_BLINKS(CurKong) = 0x60;
    KONG_PROTECTED(CurKong) = 0x70;
}
NATIVE(0xBFA4D5, begin_protection, RTL, 0) { begin_protection(); }

/* $BFA485 */
void count_protection(void)
{
    u16 o = CurObject, k = CurKong;
    check_kong();
    if (KONG_PROTECTED(k)) OBJ_CONTACT(o) = --KONG_PROTECTED(k) ? CONTACT_PROTECTED : CONTACT_NORMAL;
    if (!KONG_BLINKS(k)) return;
    if (--KONG_BLINKS(k)) {
        if (OBJ_PICTURE(o)) {
            cpu.c = OBJ_PICTURE(o) >= KONG_PICTURE(k);          /* fall_out() subtracts with it */
            KONG_PICTURE(k) = OBJ_PICTURE(o);
        }
        OBJ_PICTURE(o) = FrameCount & 2 ? KONG_PICTURE(k) : 0;
    } else OBJ_PICTURE(o) = KONG_PICTURE(k);
}
NATIVE(0xBFA485, count_protection, RTS, X | C) { count_protection(); cpu.x = CurObject; }

/* $BFA35C: the animal runs off, where the Kong was and in its own colours */
static void animal_runs_off(u16 animal)
{
    u16 o = CurObject;
    check_object(animal); check_object(o); ASSUME(animal != o);
    u16 attr = W16(0x0076) = OBJ_ATTR(o);
    OBJ_ATTR(o) = with_palette(attr, OBJ_ATTR(animal));
    OBJ_SPEED_X(animal) = OBJ_WANTED_X(animal) = OBJ_ATTR(animal) & FLIP_X ? -0x600 : 0x600;
    OBJ_SPEED_Y(animal) = OBJ_SPEED_Y(o);
    OBJ_X(animal) = OBJ_X(o); OBJ_Y(animal) = OBJ_Y(o);
    OBJ_ATTR(animal) = with_palette(OBJ_ATTR(animal), attr);
    OBJ_LAYER(o) = 0xE4; OBJ_LAYER(animal) = 0xEC;
}
NATIVE(0xBFA35C, animal_runs_off, RTS, 0) { animal_runs_off(cpu.x); }

/* $BFA2DB: a hit costs the animal, not the Kong. False: it has none */
static bool lose_animal(void)
{
    u16 o = CurObject, k = CurKong, animal = KONG_ANIMAL(k);
    check_kong(); check_object(animal);
    if (!animal) return false;
    KONG_ANIMAL(k) = AnimalType = AnimalType2 = 0;
    bool swims = OBJ_TYPE(animal) == ENGUARDE;
    OBJ_MESSAGE(animal) = MESSAGE_THROWN_OFF;
    animal_runs_off(animal);
    ObjectsWait = -15;
    if (swims) {
        OBJ_SPEED_Y(o) = 0x200; OBJ_WANTED_Y(o) = 0;
        OBJ_STATE(o) = ST_SWIM_THROWN;
        start_animation_of_kong(0x66);
        begin_protection();
        effect_voice_6(0x58);
    } else {
        OBJ_SPEED_Y(o) = 0x600;
        OBJ_STATE(o) = ST_WALK;
        start_animation_of_kong(8);
        begin_protection();
    }
    return true;
}
NATIVE(0xBFA2DB, lose_animal, RTS, C) { cpu.c = lose_animal(); }

/* $BFA29B */
void drop_carried(void)
{
    ASSUME(CurKong == 0 || CurKong == 2);
    u16 thing = KONG_CARRIES(CurKong);
    check_object(thing);
    if (!thing) return;
    KONG_CARRIES(CurKong) = 0;
    OBJ_MESSAGE(thing) = MESSAGE_LOSE_GROUND;
    OBJ_SPEED_X(thing) = OBJ_WANTED_X(thing) = OBJ_ATTR(thing) & FLIP_X ? -0x100 : 0x100;
    OBJ_SPEED_Y(thing) = 0x400;
    if (LevelLook != 7) OBJ_ATTR(thing) |= 0x3000;              /* in front of the scenery */
}
NATIVE(0xBFA29B, drop_carried, RTS, 0) { drop_carried(); }

/* $BFA27F: the Kong that CurObject touches */
static void other_drops_carried(void)
{
    u16 object = CurObject, kong = CurKong;
    ASSUME(OtherObject == 2 || OtherObject == 4);     /* both callers ($B69CB7, $BFE466) come right after $BBA574 has found the played Kong */
    CurObject = OtherObject; CurKong = OtherObject - 2;
    drop_carried();
    CurObject = object; CurKong = kong;
}
NATIVE(0xBFA27F, other_drops_carried, RTL, 0) { other_drops_carried(); }

/* $BFA8B3: forwards and down, when it jumps on an enemy */
void throw_carried(void)
{
    ASSUME(CurKong == 0 || CurKong == 2);
    u16 thing = KONG_CARRIES(CurKong);
    check_object(thing);
    if (!thing) return;
    KONG_CARRIES(CurKong) = 0;
    OBJ_MESSAGE(thing) = MESSAGE_GET_OFF;
    OBJ_SPEED_X(thing) = OBJ_WANTED_X(thing) = OBJ_ATTR(thing) & FLIP_X ? -0x500 : 0x500;
    OBJ_SPEED_Y(thing) = -0x100;
}
NATIVE(0xBFA8B3, throw_carried, RTS, 0) { throw_carried(); }

/* the hit one goes, the other one comes after $24 frames */
static void keep_speed(void) { KONG_KEPT_X(CurKong) = OBJ_SPEED_X(CurObject); KONG_KEPT_Y(CurKong) = OBJ_SPEED_Y(CurObject); }
static void other_takes_over(void)
{
    OBJ_STATE(CurObject ^ 6) = ST_TAKEOVER_WAIT;
    OBJ_OWN1(CurObject ^ 6) = 0x24;
    remember_places();
}
/* the last one dies: thrown up, backwards */
static void die_alone(void)
{
    u16 o = CurObject;
    OBJ_STATE(o) = ST_PLAYS;                                    /* animation $10 sets ST_DYING */
    OBJ_SPEED_Y(o) = 0x800;
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = OBJ_ATTR(o) & FLIP_X ? 0xC8 : -0xC8;
    OBJ_CONTACT(o) = 0;
    to_front();
    start_animation_of_kong(0x10);
    ObjectsWait = 3;
}

/* $BFA1B9 */
static void be_hit(void)
{
    u16 o = CurObject;
    if (lose_animal()) return;
    check_kong();
    drop_carried();
    if (!(GameFlags & GF_TWO_KONGS)) {
        if (!(GameFlags & GF_CHANGE)) { KONG_PROTECTED(CurKong) = 0; die_alone(); return; }
        GameFlags |= GF_CHANGING;                               /* the other one is just coming out of a barrel */
    }
    keep_speed();
    OBJ_STATE(o) = ST_HURT;
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = 0;
    OBJ_SPEED_Y(o) = 0x800;
    OBJ_ATTR(o) &= ~FLIP_X;
    ObjectsWait = 3;
    OBJ_CONTACT(o) = 0;
    start_animation_of_kong(0x0C);
    if (GameFlags & GF_CHANGING) return;
    OBJ_CONTACT(o ^ 6) = 0;
    other_takes_over();
}
NATIVE(0xBFA1B9, be_hit, RTS, 0) { be_hit(); }

/* $BFA3E9 */
static void be_hit_swimming(void)
{
    u16 o = CurObject;
    if (lose_animal()) return;
    check_kong();
    if (!(GameFlags & GF_TWO_KONGS)) { die_alone(); return; }
    keep_speed();
    OBJ_STATE(o) = ST_SWIM_HURT;
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = OBJ_SPEED_Y(o) = OBJ_WANTED_Y(o) = 0;
    OBJ_ATTR(o) &= ~FLIP_X;
    ObjectsWait = 3;
    OBJ_CONTACT(o) = 0;
    start_animation_of_kong(0x0D);
    other_takes_over();
}
NATIVE(0xBFA3E9, be_hit_swimming, RTS, 0) { be_hit_swimming(); }

/* $BFA176 */
bool lose_ground(void)
{
    u16 o = CurObject, k = CurKong;
    check_kong(); check_object(KONG_ANIMAL(k));
    ROLL_PHASE(k) = 0;
    if (KONG_ANIMAL(k)) { animate_rider(0x36); OBJ_STATE(o) = ST_RIDE_JUMP; }
    else if (KONG_CARRIES(k)) { start_animation_of_kong(0x53); OBJ_STATE(o) = ST_CARRY_JUMP; }
    else { OBJ_STATE(o) = ST_JUMP; start_animation_of_kong(0x52); }
    return true;
}
NATIVE(0xBFA176, lose_ground, RTS, C) { ASSUME(cpu.x == CurObject); cpu.c = lose_ground(); }

/* $BFA132 */
bool take_message(void)
{
    u16 o = CurObject;
    check_kong();
    switch (OBJ_MESSAGE(o) & 0x7FFF) {
    case MESSAGE_HIT: case MESSAGE_HIT_20:
        OBJ_MESSAGE(o) = 0;
        be_hit();
        return true;
    case MESSAGE_THROW_UP:
        OBJ_MESSAGE(o) = 0;
        OBJ_CONTACT(o) = CONTACT_PROTECTED;
        OBJ_STATE(o) = ST_TYRE_JUMP;
        start_animation_of_kong(0x4E);
        drop_carried();
        return true;
    case MESSAGE_LOSE_GROUND:
        OBJ_MESSAGE(o) = 0;
        return lose_ground();
    }
    return false;                                               /* others stay */
}
NATIVE(0xBFA132, take_message, RTS, C) { cpu.c = take_message(); }

/* $BFA3CA: swimming it knows only hits; others are thrown away */
bool take_message_swimming(void)
{
    check_kong();
    u16 message = OBJ_MESSAGE(CurObject) & 0x7FFF;
    OBJ_MESSAGE(CurObject) = 0;
    if (message != MESSAGE_HIT && message != MESSAGE_HIT_20) return false;
    be_hit_swimming();
    return true;
}
NATIVE(0xBFA3CA, take_message_swimming, RTS, C) { cpu.c = take_message_swimming(); }

/* ---- ropes and holders ------------------------------------------------------------------------------------------ */

/* $BF953F */
void drop_from_rope(void) { check_kong(); OBJ_STATE(CurObject) = ST_WALK; start_animation_of_kong(8); }
NATIVE(0xBF953F, drop_from_rope, RTS, 0) { drop_from_rope(); }

/* $BFA0F9: more than 24 pixels below the rope's place */
void check_rope_end(void)
{
    check_kong(); check_object(HeldRope);
    if (negative(OBJ_Y(CurObject) - OBJ_Y(HeldRope) + 0x18)) drop_from_rope();
}
NATIVE(0xBFA0F9, check_rope_end, RTS, 0) { check_rope_end(); }

/* $BFA0D0: not higher than 40 pixels below the upper border of the picture. The first subtraction takes the carry of the sum: one pixel of difference. */
void limit_climbing(void)
{
    u16 o = CurObject;
    check_kong(); check_object(HeldRope);
    u32 speed = OBJ_OWN5(HeldRope) + (u32)OBJ_WANTED_Y(o);
    if (negative(speed)) return;
    u16 room = ScreenBottom - OBJ_Y(o) - (speed >> 16 ? 0 : 1) - CameraY - 0x28;
    if (!negative(room)) return;
    OBJ_WANTED_Y(o) = 0;
    OBJ_Y(o) += room;
}
NATIVE(0xBFA0D0, limit_climbing, RTS, 0) { limit_climbing(); }

/* $BFA07C: at the thing of type $51 that holds it, until that has gone out of the picture below */
void stay_at_holder(void)
{
    u16 o = CurObject, thing = OBJ_OWN2(o);
    check_kong(); check_object(thing); ASSUME(thing != o);
    if (OBJ_TYPE(thing) == TYPE_HOLDER && (below(ScreenBottom - OBJ_Y(thing) - CameraY, 0xE0) || OBJ_TOUCHES(thing) & 1)) {
        OBJ_X(o) = OBJ_X(thing);
        OBJ_OWN7(o) = OBJ_SPEED_X(thing);
        OBJ_SPEED_X(o) = 0;
        CameraAhead = 0x60;
        GameFlags |= GF_CAMERA;
    } else {
        OBJ_STATE(o) = ST_LEFT_51;
        OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = OBJ_OWN7(o);
    }
}
NATIVE(0xBFA07C, stay_at_holder, RTS, 0) { stay_at_holder(); }

/* ---- room, slopes, falling out ---------------------------------------------------------------------------------- */

/* $BFA110: the picture of the roll begins again when it leaves or reaches the ground */
void roll_again_on_landing(void)
{
    check_kong();
    if (((OBJ_TOUCHES(CurObject) >> 8) ^ OBJ_TOUCHES(CurObject)) & 1 && KONG_ANIM(CurKong) == 0x18) start_animation_of_kong(0x18);
}
NATIVE(0xBFA110, roll_again_on_landing, RTS, 0) { roll_again_on_landing(); }

/* $BFA55F: stands, and 32 pixels higher there is ground that cannot be jumped through */
bool low_ceiling(void)
{
    u16 o = CurObject;
    check_object(o);
    if ((OBJ_TOUCHES(o) & 0x1001) != 1 || !negative(OBJ_SPEED_Y(o) - 1)) return false;
    u16 y = OBJ_Y(o);
    OBJ_Y(o) = y + 0x20;
    bool ground = !below(ground_below_object(o), OBJ_Y(o)) && !(GroundShape & 0x40);
    OBJ_Y(o) = y;
    return ground;
}
NATIVE(0xBFA55F, low_ceiling, RTS, X | C) { cpu.c = low_ceiling(); cpu.x = CurObject; }

/* $BFA527: one pixel to the right, one to the left, two ... The fields of slot 0 are its variables. */
void push_out(void)
{
    u16 o = CurObject;
    check_object(o); ASSUME(o != 0);
    OBJ_OWN1(0) = OBJ_X(o);
    for (OBJ_OWN2(0) = 1; ; OBJ_OWN2(0)++) {
        OBJ_X(o) = OBJ_OWN1(0) + OBJ_OWN2(0);
        if (!low_ceiling()) break;
        OBJ_X(o) = OBJ_OWN1(0) - OBJ_OWN2(0);
        if (!low_ceiling()) break;
    }
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = 0;
}
NATIVE(0xBFA527, push_out, RTS, 0) { push_out(); }

/* $BFA51E */
void push_out_if_low(void) { if (low_ceiling()) push_out(); }
NATIVE(0xBFA51E, push_out_if_low, RTS, 0) { push_out_if_low(); }

/* $BFA4F2 */
void crawl_or_push_out(void)
{
    if (!low_ceiling()) return;
    check_kong();
    if (KONG_ANIMAL(CurKong) || KONG_CARRIES(CurKong)) { push_out(); return; }
    KONG_FLAGS(CurKong) &= ~(KF_FAST_ROLL | KF_ROLLS);
    OBJ_STATE(CurObject) = ST_CRAWL;
    start_animation_of_kong(0x56);
}
NATIVE(0xBFA4F2, crawl_or_push_out, RTS, 0) { crawl_or_push_out(); }

/* $BFA5BE: pushed down by ground as steep as SlopeLimit, unless it goes upwards; on ice by every slope (table $BFA647, by slope). When it goes upwards the push stays as it was. */
bool slope_pushes(void)
{
    u16 o = CurObject, slope = OBJ_GROUND_SHAPE(o) & 7;
    check_object(o);
    bool ice = LevelLook == LOOK_ICE || LevelLook == LOOK_ICE_CAVE;
    bool to_right = OBJ_GROUND_SHAPE(o) & 0x80;
    if ((OBJ_TOUCHES(o) & 0x1001) != 1) { OBJ_PUSH_X(o) = 0; return false; }
    if (ice && slope != SlopeLimit) {
        u16 push = rom16(0xBFA647 + 2 * slope);
        OBJ_PUSH_X(o) = to_right ? push : -push;
        return false;
    }
    if (!ice && !too_steep(o)) { OBJ_PUSH_X(o) = 0; return false; }
    if (to_right) {
        if (negative(OBJ_WANTED_X(o)) || negative(OBJ_SPEED_X(o))) return false;
        OBJ_PUSH_X(o) = ice ? 0x500 : 0x180;
    } else {
        if (!negative(OBJ_WANTED_X(o) - 1) || !negative(OBJ_SPEED_X(o) - 1)) return false;
        OBJ_PUSH_X(o) = ice ? -0x500 : -0x180;
    }
    return true;
}
NATIVE(0xBFA5BE, slope_pushes, RTS, X | C) { cpu.c = slope_pushes(); cpu.x = CurObject; }

/* $BFA599 */
void slide(void)
{
    if (!slope_pushes()) return;
    check_kong();
    if (KONG_ANIM(CurKong) == 0x18 || KONG_CARRIES(CurKong) || !negative(OBJ_SPEED_Y(CurObject))) return;
    OBJ_STATE(CurObject) = ST_WALK;
    start_animation_of_kong(0x15);
}
NATIVE(0xBFA599, slide, RTS, 0) { slide(); }

/* $BFA6E0: 48 pixels below the level, or (LevelFlags bit $0200) 64 below the picture. That height is one less when the caller's last comparison has left C clear. */
void fall_out(void)
{
    u16 o = CurObject;
    check_kong();
    bool out = false;
    if (LevelFlags & LF_OPEN_BELOW) out = !below(ScreenBottom - OBJ_Y(o) - !cpu.c - CameraY, 0x120);
    if (!out) out = negative(OBJ_Y(o)) && below(OBJ_Y(o), -0x30);
    if (!out) return;
    if (LevelFlags & LF_BONUS_ROOM) {
        OBJ_STATE(o) = ST_BONUS_FALLEN;
        ObjectsWait = 1;
        W16(0x051A) = 0x820F;                                   /* Brightness and FadeStep: darker */
        return;
    }
    if (KONG_ANIMAL(CurKong)) KONG_ANIMAL(CurKong) = AnimalType = AnimalType2 = 0;
    OBJ_STATE(o) = ST_FALLEN;
    OBJ_OWN1(o) = 0x60;
    ObjectsWait = 1;
    cpu.x = o;
    original(0xB6A868, RTL);                                    /* takes a life and shows it */
}
NATIVE(0xBFA6E0, fall_out, RTS, 0) { ASSUME(cpu.x == CurObject); fall_out(); }

/* ---- jumping on enemies ------------------------------------------------------------------------------------------- */

#define ObjectTop   W16(0x00AC)                 /* of the Kong's box ... */
#define TouchedTop  W16(0x00B0)                 /* ... and of the touched one's; docs/loader.md */

static bool beats_hard_enemies(u16 o, u16 enemy)
{
    u16 type = OBJ_TYPE(enemy);
    return o == 2 && (type == 6 || type == 0x2F || type == 0x46);
}
static void beat(u16 o, u16 k, u16 enemy)
{
    OBJ_SPEED_Y(o) = o == 2 ? 0x720 : 0x880;
    OBJ_MESSAGE(enemy) = MESSAGE_HIT;
    OBJ_SENDER(enemy) = o;
    if (below(KONG_PROTECTED(k), 4)) KONG_PROTECTED(k) = 4;
    KONG_FLAGS(k) |= KF_B_HELD | KF_OWN_GRAVITY;
    ObjectsWait = -2;
    start_animation_of_kong(0x17);
    count_defeated();
    make_quiet(SCRIPT_STARS);
}
static void bounce_off(u16 o, u16 k, u16 enemy)
{
    OBJ_SPEED_Y(o) = 0x300;
    u16 back = negative(OBJ_SPEED_X(o) ^ OBJ_SPEED_X(enemy)) ? 0x280 : 0x200;
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = OBJ_ATTR(o) & FLIP_X ? back : -back;
    OBJ_CONTACT(o) = 0;
    OBJ_STATE(o) = ST_THROWN_BACK;
    if (OBJ_CONTACT(enemy) & 4) {                               /* it is told all the same */
        OBJ_MESSAGE(enemy) = 4;
        OBJ_SENDER(enemy) = o;
        count_defeated();
        if (below(KONG_PROTECTED(k), 0x10)) KONG_PROTECTED(k) = 0x10;
        make_quiet(SCRIPT_STARS);
    }
    start_animation_of_kong(8);
}

/* $BFA75B: in the air, falling or nearly. While it bounces off another enemy already (animation $17) it need not be above the next one. */
void jump_on_enemies(void)
{
    u16 o = CurObject, k = CurKong;
    check_kong();
    bool must_be_above = KONG_ANIM(k) != 0x17;
    OBJ_FLAGS(0) = must_be_above;                               /* the field of slot 0 is its variable */
    if (must_be_above && !negative(OBJ_SPEED_Y(o)) && !below(OBJ_SPEED_Y(o), 0x140)) return;
    if (OBJ_FLAGS(o) & BEHIND || OBJ_TOUCHES(o) & 1) return;
    place_numbered_box(o == 4 ? 0x12 : 9);
    if (!touches_object(OBJ_STATE(o) == ST_SHOT ? 0x103 : 3) || below(OtherObject, 6)) return;
    if (must_be_above && !below(TouchedTop - ObjectTop, 0x30)) return;
    throw_carried();
    u16 enemy = OtherObject;
    if (!(OBJ_PROOF(enemy) & 1) || beats_hard_enemies(o, enemy)) beat(o, k, enemy);
    else bounce_off(o, k, enemy);
}
NATIVE(0xBFA75B, jump_on_enemies, RTS, 0) { jump_on_enemies(); }

/* ---- how fast the animation runs: by the speed ---------------------------------------------------------------------- */

static u16 at_least(u16 low, u16 speed) { return below(speed, low) ? low : speed; }
/* part of the speed and half of that again */
static u16 and_a_half(u16 scratch, u16 part) { W16(scratch) = part; return part + (part >> 1); }

static void set_speed_by_kong_animation(u16 o, u16 speed)               /* $BFAAFE */
{
    switch (KONG_ANIM(CurKong)) {
    case 0x26: OBJ_ANIM_SPEED(o) = at_least(0xC0, and_a_half(0x76, speed >> 1)); break;
    case 0x27: OBJ_ANIM_SPEED(o) = at_least(0x100, and_a_half(0x76, speed >> 1)); break;
    case 0x56: case 0x5A: W16(0x0076) = speed; OBJ_ANIM_SPEED(o) = at_least(0xA0, speed + (speed >> 2)); break;         /* crawls */
    case 0x5C: case 0x5D: {                                             /* climbs: against the rope; downwards at half the pace */
        check_object(HeldRope);
        u16 climbs = OBJ_SPEED_Y(o) - OBJ_OWN5(HeldRope);
        OBJ_ANIM_SPEED(o) = at_least(0x70, and_a_half(0x4C, negative(climbs) ? (u16)-climbs >> 2 : climbs >> 1));
        break;
    }
    }
}
static void set_speed_on_ice(u16 o, u16 speed)                          /* $BFAA60: the feet run faster than the Kong */
{
    switch (KONG_ANIM(CurKong)) {
    case 2: OBJ_ANIM_SPEED(o) = at_least(0x100, speed >> 2); break;
    case 3: case 0x49: OBJ_ANIM_SPEED(o) = at_least(0x100, and_a_half(0x76, speed >> 1)); break;
    default: set_speed_by_kong_animation(o, speed);
    }
}
/* $BFAACB */
void set_animation_speed(void)
{
    u16 o = CurObject;
    check_kong();
    u16 speed = magnitude(OBJ_SPEED_X(o));
    if (LevelLook == LOOK_ICE || LevelLook == LOOK_ICE_CAVE) { set_speed_on_ice(o, speed); return; }
    switch (OBJ_ANIM_NUMBER(o)) {                                       /* Kong 2 has other numbers: 2, 3 and $49 are Kong 1, $6A and $6B Kong 2 */
    case 2: W16(0x0078) = speed >> 4; OBJ_ANIM_SPEED(o) = at_least(0x60, (W16(0x0076) = speed >> 3) + (speed >> 4) + (speed >> 5)); break;
    case 3: OBJ_ANIM_SPEED(o) = at_least(0x60, and_a_half(0x76, speed >> 2) - 0x20); break;
    case 0x49: OBJ_ANIM_SPEED(o) = at_least(0x60, and_a_half(0x76, speed >> 2)); break;
    case 0x6A: OBJ_ANIM_SPEED(o) = at_least(0x100, and_a_half(0x76, speed >> 2)); break;
    case 0x6B: OBJ_ANIM_SPEED(o) = at_least(0x100, W16(0x0076) = speed >> 1); break;
    default: set_speed_by_kong_animation(o, speed);
    }
}
NATIVE(0xBFAACB, set_animation_speed, RTS, 0) { set_animation_speed(); }

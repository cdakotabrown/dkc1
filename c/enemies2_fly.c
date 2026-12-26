/* Type $70, the bosses that fly: the bee (state 8) and the bird with its nuts (9, 10). docs/enemies2.md */
#include "enemies2_boss.h"

/* where it goes next: a place left or right of the master, above or below it */
#define ON_THE_WAY(o)   OBJ_OWN6(o)             /* bit 0 to OBJ_LAST_X, bit 1 to OBJ_LAST_Y */
#define HUM(o)          OBJ_OWN1(o)             /* frames to the next sound */
#define WAY(m)          OBJ_FRAC_X(m)           /* of the master: how far, low byte to the right, high byte to the left */
#define HEIGHT(m)       OBJ_FRAC_Y(m)           /* low byte up, high byte down */
#define HITS_LEFT(m)    OBJ_ANIM_PLACE(m)

/* the signs of speeds and places in this file: has the way with this speed come to its goal? */
static bool there(u16 wanted, u16 place, u16 goal) { return negative(wanted) ? place < goal : place >= goal; }

/* $B6E1D8: up and down with always the same pull: when the wanted speed is reached, the opposite one */
static void swing_height(u16 o)
{
    u16 wanted = OBJ_WANTED_Y(o) ? OBJ_WANTED_Y(o) : 0x0100;
    OBJ_WANTED_Y(o) = wanted == OBJ_SPEED_Y(o) ? -wanted : wanted;
    approach_y(0);
}
NATIVE(0xB6E1D8, swing_height, RTS, 0) { ASSUME(IS_OBJECT(CurObject) && cpu.x == CurObject); swing_height(cpu.x); }

/* $B6E1F4: which side was it hit from: true: from the right, or by something that flies to the left */
static bool hit_from_right(u16 o)
{
    u16 other = OBJ_SENDER(o);
    ASSUME(IS_OBJECT(other));
    if (OBJ_SPEED_X(other) & 0x7FFF) return negative(OBJ_SPEED_X(other));
    return OBJ_X(other) >= OBJ_X(o);
}
NATIVE(0xB6E1F4, hit_from_right, RTS, X | C) { ASSUME(IS_OBJECT(cpu.x)); cpu.c = hit_from_right(cpu.x); }

/* $B6E20A, $B6E276 */
static void arrive_x(u16 o)
{
    if (OBJ_WANTED_X(o) == 0 || !there(OBJ_WANTED_X(o), OBJ_X(o), OBJ_LAST_X(o))) return;
    OBJ_WANTED_X(o) = 0;
    OBJ_ATTR(o) ^= FLIP_X;
    ON_THE_WAY(o) &= ~1;
}
static void arrive_y(u16 o)
{
    if (OBJ_WANTED_Y(o) == 0 || !there(OBJ_WANTED_Y(o), OBJ_Y(o), OBJ_LAST_Y(o))) return;
    OBJ_WANTED_Y(o) = 0;
    ON_THE_WAY(o) &= ~2;
}
NATIVE(0xB6E20A, arrive_x, RTS, X) { ASSUME(IS_OBJECT(cpu.x)); arrive_x(cpu.x); }
NATIVE(0xB6E276, arrive_y, RTS, X) { ASSUME(IS_OBJECT(cpu.x)); arrive_y(cpu.x); }

/* $B6E237, $B6E29A: the next goal, if there is none. The master stands in the middle */
static u16 bee_master(void) { ASSUME(IS_OBJECT(CurObject) && IS_OBJECT(BOSS_MASTER(CurObject))); return BOSS_MASTER(CurObject); }
static void next_goal_x(void)
{
    u16 o = CurObject, m = bee_master();
    if (ON_THE_WAY(o) & 1) return;
    ON_THE_WAY(o) |= 1;
    u16 goal = OBJ_LAST_X(o) = flipped(o) ? OBJ_X(m) - (WAY(m) >> 8) : OBJ_X(m) + (WAY(m) & 0xFF);
    OBJ_WANTED_X(o) = goal >= OBJ_X(m) ? OBJ_SPEED_X(m) : -OBJ_SPEED_X(m);
}
static void next_goal_y(void)
{
    u16 o = CurObject, m = bee_master();
    if (ON_THE_WAY(o) & 2) return;
    ON_THE_WAY(o) |= 2;
    u16 goal = OBJ_LAST_Y(o) = OBJ_Y(m) >= OBJ_Y(o) ? OBJ_Y(m) + (HEIGHT(m) & 0xFF) : OBJ_Y(m) - (HEIGHT(m) >> 8);
    OBJ_WANTED_Y(o) = goal >= OBJ_Y(m) ? OBJ_SPEED_Y(m) : -OBJ_SPEED_Y(m);
}
NATIVE(0xB6E237, next_goal_x, RTS, X | Y) { next_goal_x(); cpu.x = CurObject; cpu.y = BOSS_MASTER(CurObject); }
NATIVE(0xB6E29A, next_goal_y, RTS, X | Y) { next_goal_y(); cpu.x = CurObject; cpu.y = BOSS_MASTER(CurObject); }

/* $B6E13E: not while the Kong is at its back */
static void turn_to_kong(u16 o)
{
    bool right_of_kong = OBJ_X(o) >= OBJ_X(which_kong());
    W16(0x4C) = W16(0x4C) >> 1 | right_of_kong << 15;
    if (right_of_kong == flipped(o)) return;
    OBJ_ATTR(o) ^= FLIP_X;
    OBJ_WANTED_X(o) = 0;
    ON_THE_WAY(o) &= ~1;
}
NATIVE(0xB6E13E, turn_to_kong, RTS, X) { u16 o = cpu.x; ASSUME(IS_OBJECT(o)); turn_to_kong(o); cpu.x = o; }

/* $B6E168 */
static void hum(u16 least, u16 mask)
{
    u16 o = CurObject;
    if (!COUNT_DOWN(HUM(o))) return;
    W16(0x76) = mask;
    W16(0x78) = least;
    u16 number = random_16() & mask;
    HUM(o) = number + least + cpu.c;                    /* quirk: the carry that $BFFAB6 leaves is added, too */
    effect_voice_4(0x0E);
}
NATIVE(0xB6E168, hum, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); hum(cpu.a, cpu.y); }

/* $B6E186, $B6E189: a frame of its way */
static void fly(u16 height_number)
{
    approach_y(height_number);
    approach_x_plain(0);
    stay_in_arena();
}
NATIVE(0xB6E186, fly_smoothly, RTS, X) { ASSUME(IS_OBJECT(CurObject)); fly(0); cpu.x = CurObject; }
NATIVE(0xB6E189, fly_by_number, RTS, X) { ASSUME(IS_OBJECT(CurObject)); fly(cpu.a); cpu.x = CurObject; }

/* $B6E2DC: the other colours fade: every fourth frame its own */
#define PALE_FRAMES(o)  OBJ_OWN7(o)
static void fade_colours(u16 o)
{
    if (PALE_FRAMES(o) == 0) return;
    other_palette(o, PALE_FRAMES(o)-- & 3 ? PALE : ITS_COLOURS);
}
NATIVE(0xB6E2DC, fade_colours, RTS, 0) { ASSUME(IS_OBJECT(cpu.x)); fade_colours(cpu.x); }

/* $B6DF3A: hit, or hits */
static void bee_touch(void)
{
    u16 o = CurObject;
    if (OBJ_CONTACT(o) == 0) return;
    if (!take_defeat()) { hurt_on_touch(); return; }
    effect_voice_4(0x0F);
    u16 m = bee_master();
    OBJ_STAGE(o) = 3;
    bool left = hit_from_right(o);                      /* flies away from it, and looks to where it came from */
    OBJ_SPEED_X(o) = left ? -0x0200 : 0x0200;
    OBJ_WANTED_X(o) = left ? -0x0080 : 0x0080;
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~FLIP_X) | (left ? 0 : FLIP_X);
    u16 half = W16(0x4C) = (HEIGHT(m) & 0xFF) >> 1;     /* the higher it is, the less it jumps */
    OBJ_SPEED_Y(o) = OBJ_Y(o) < OBJ_Y(m) ? 0x0300 : (u16)(OBJ_Y(o) - OBJ_Y(m)) < half ? 0x0200 : 0x0100;
    if (--HITS_LEFT(m)) {
        OBJ_OWN3(o) = 0x18;
        start_animation(0x19A);
    } else {
        OBJ_CONTACT(o) = 0;
        OBJ_OWN3(o) = 0x28;
        start_animation(0x19B);
        stop_camera();
    }
}
NATIVE(0xB6DF3A, bee_touch, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); bee_touch(); }

/* $B6DEA8: a round begins */
static void bee_begins_round(u16 o, u16 m)
{
    OBJ_SPEED_X(m) = OBJ_SPEED_Y(m) = OBJ_OWN7(m);
    ON_THE_WAY(o) = 0;
    next_goal_x();
    ON_THE_WAY(o) = 3;
    OBJ_LAST_Y(o) = (HEIGHT(m) & 0xFF) + OBJ_Y(m);
    OBJ_WANTED_Y(o) = OBJ_LAST_Y(o) >= OBJ_Y(m) ? OBJ_SPEED_Y(m) : -OBJ_SPEED_Y(m);     /* downwards only when the height wraps past $FFFF */
    OBJ_STAGE(o)++;
    bee_touch();
    step_animation();
}
/* $B6E08C: hunts the Kong; nothing beats it */
static void bee_hunts(u16 o, u16 m)
{
    hum(0x0F + (u16)(HITS_LEFT(m) << 1) + (HITS_LEFT(m) >> 15), 0x0F);
    OBJ_MESSAGE(o) = 0;
    if (--OBJ_OWN5(o) == 0) {                           /* the next round is harder */
        OBJ_OWN7(m) += OBJ_OWN8(m);
        OBJ_WANTED_X(m) += OBJ_EACH_FRAME(m);
        OBJ_WANTED_Y(m) += OBJ_EACH_FRAME_BANK(m);
        OBJ_ANIM_TIME(m) += OBJ_ANIM_SPEED(m);
        OBJ_STAGE(o) = 0;
        other_palette(o, ITS_COLOURS);
        return;
    }
    OBJ_OWN4(o) = OBJ_Y(o);
    fly(1);
    bool below = OBJ_Y(m) >= OBJ_Y(o), was_below = OBJ_Y(m) >= OBJ_OWN4(o);
    W16(0x4C) = W16(0x4C) << 1 | below;
    if (below != was_below) turn_to_kong(o);            /* passes the middle */
    arrive_x(o);
    bool arrived = !(ON_THE_WAY(o) & 1);
    next_goal_x();
    if (arrived) turn_to_kong(o);
    arrive_y(o);
    next_goal_y();
    if (hurt_on_touch() && OBJ_PICTURE(o) == 0) {       /* it is seen again when it has hurt him, and keeps its colours in this frame */
        OBJ_PICTURE(o) = OBJ_OWN8(o);
        step_animation();
        return;
    }
    step_animation();
    u16 x = after_animation();
    if (OBJ_OWN5(x) < 0x5A) fade_colours(x);
}

void bee_boss(u16 o)
{
    camera_to_kong();
    u16 m = bee_master();
    ASSUME(OBJ_STAGE(o) < 7);
    switch (OBJ_STAGE(o)) {
    case 0: bee_begins_round(o, m); break;
    case 1:                                             /* in waves up or down ... */
        hum(0x2D, 0x1F);
        fly(0);
        arrive_x(o);
        arrive_y(o);
        if (!(ON_THE_WAY(o) & 2)) {
            if (!(ON_THE_WAY(o) & 1)) next_goal_x();
            OBJ_STAGE(o)++;
        }
        bee_touch();
        step_animation();
        break;
    case 2:                                             /* ... and to the other side */
        hum(0x2D, 0x1F);
        swing_height(o);
        fly(0);
        arrive_x(o);
        if (!(ON_THE_WAY(o) & 1)) { next_goal_y(); OBJ_STAGE(o)--; }
        bee_touch();
        step_animation();
        break;
    case 3: {                                           /* hit: falls. OBJ_OWN3 is the weight; its animation goes on to 4 */
        u16 speed = OBJ_SPEED_Y(o) - OBJ_OWN3(o);
        OBJ_SPEED_Y(o) = negative(speed) && speed < 0xF800 ? 0xF800 : speed;
        approach_x_plain(2);
        if ((u16)((HEIGHT(m) & 0xFF) + OBJ_Y(o)) >= OBJ_Y(m)) { take_touches(); move_with_ground(); }
        else stay_in_arena();
        if (OBJ_CONTACT(o)) hurt_on_touch();
        step_animation();
        break;
    }
    case 4:                                             /* gets angry: the speeds of this round */
        OBJ_MESSAGE(o) = 0;
        OBJ_STAGE(o)++;
        OBJ_SPEED_X(m) = OBJ_WANTED_X(m);
        OBJ_SPEED_Y(m) = OBJ_WANTED_Y(m);
        OBJ_OWN5(o) = OBJ_ANIM_TIME(m);
        PALE_FRAMES(o) = OBJ_LAST_Y(m);
        step_animation();
        break;
    case 5:
        hum(0x14, 0x0F);
        OBJ_MESSAGE(o) = 0;
        if (PALE_FRAMES(o)) {
            swing_height(o);
            fly(0);
            step_animation();
            fade_colours(after_animation());
            break;
        }
        PALE_FRAMES(o) = 0x5A;
        ON_THE_WAY(o) = 0;
        next_goal_x();
        next_goal_y();
        OBJ_STAGE(o)++;
        other_palette(o, PALE);
        break;
    case 6: bee_hunts(o, m); break;
    }
}
/* $B6DEA8, $B6E08C: the first and the last entry of the table $B6DE9A, also compared by themselves, entered as the table does it: behind camera_to_kong(), with
 * the object in Y ($B6D957 loads it there, $B6FBBA keeps it), which $B6DE97 alone leads to */
NATIVE(0xB6DEA8, bee_begins_round, RTL, 0) { ASSUME(cpu.y == CurObject); bee_begins_round(CurObject, bee_master()); }
NATIVE(0xB6E08C, bee_hunts, RTL, 0) { ASSUME(cpu.y == CurObject); bee_hunts(CurObject, bee_master()); }

/* ---- state 9: the bird, or its head: comes from a side, throws nuts, goes back --------------------------------------------------------- */
#define NUTS(o)         OBJ_OWN1(o)             /* left; bit 15: the animation says "now" */
#define PAUSE(o)        OBJ_OWN2(o)
#define FRONT(o)        OBJ_OWN4(o)             /* where it stops, and where it comes from */
#define OUTSIDE(o)      OBJ_OWN5(o)
/* of the master, from round to round; each has a neighbour that is added after a hit */
#define NUTS_OF(m)      OBJ_FRAC_X(m)
#define STAYS(m)        OBJ_EACH_FRAME(m)
#define AWAY(m)         OBJ_ANIM_TIME(m)
#define ROUNDS(m)       OBJ_OWN6(m)
#define NUT(m)          OBJ_OWN3(m)             /* its script */
enum { OF_THE_SIDES = 0xE3B7, FINISHED = 9 /* OBJ_STAGE */ };

/* $B6E32B, also called by its animation, probably: appears at one of four places: a record of 8 bytes: x to stop at, y, x further out, OBJ_ATTR */
static void bird_appears(u16 o)
{
    own_bank();
    u16 m = BOSS_MASTER(o);
    ASSUME(IS_OBJECT(o) && IS_OBJECT(m));
    OBJ_X(o) = OBJ_X(m);
    OBJ_Y(o) = OBJ_Y(m);
    u16 side = random_16() & 0x18, record = OF_THE_SIDES + side;
    o = CurObject;
    OBJ_OWN6(o) = side;
    OBJ_LAST_X(o) = FRONT(o) = OBJ_X(o) + word(record);
    OBJ_X(o) = OUTSIDE(o) = FRONT(o) + word(record + 4);
    OBJ_LAST_Y(o) = OBJ_Y(o) = OBJ_Y(o) + word(record + 2);
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~FLIP_X) | word(record + 6);
    m = BOSS_MASTER(o);
    ASSUME(IS_OBJECT(m));
    OBJ_SPEED_X(o) = flipped(o) ? OBJ_SPEED_X(m) : -OBJ_SPEED_X(m);
    OBJ_WANTED_X(o) = flipped(o) ? 0x40 : -0x40;
    OBJ_CONTACT(o) = OBJ_PROOF(o) = 7;
    NUTS(o) = NUTS_OF(m);
    PAUSE(o) = STAYS(m);
    OBJ_ANIM_SPEED(o) = OBJ_ANIM_SPEED(m);
    OBJ_STAGE(o)++;
}
NATIVE(0xB6E32B, bird_appears, RTL, X) { ASSUME(cpu.y == CurObject); bird_appears(cpu.y); cpu.x = CurObject; }

/* $B6E5C7: hangs in the air: up and down around OBJ_LAST_Y, to and fro around OBJ_LAST_X, but never further in than FRONT */
static void hover(void)
{
    u16 o = CurObject, m = BOSS_MASTER(o);
    ASSUME(IS_OBJECT(o) && IS_OBJECT(m));
    if (negative(OBJ_Y(o) - OBJ_LAST_Y(o) + OBJ_LAST_Y(m))) {
        effect_voice_4(0x59);
        OBJ_WANTED_Y(o) = OBJ_SPEED_Y(m);
    }
    OBJ_WANTED_Y(o) -= 4;
    approach_y(1);
    step_both();
    if ((FRONT(o) >= OBJ_X(o)) != flipped(o)) OBJ_X(o) = FRONT(o);
    if (OBJ_X(o) == OBJ_LAST_X(o) || (OBJ_X(o) >= OBJ_LAST_X(o)) != negative(OBJ_WANTED_X(o))) {
        bool right = negative(OBJ_WANTED_X(o));
        OBJ_WANTED_X(o) = right ? 0x40 : -0x40;
        OBJ_LAST_X(o) += right ? 0x0C : -0x0C;
    }
    which_kong();
    if ((OBJ_X(o) + FrameCount) & 3) random_16();       /* only so that the row of numbers goes on */
}
NATIVE(0xB6E5C7, hover, RTS, X) { hover(); cpu.x = CurObject; }
static void hover_and_slow_down(void) { approach_x_plain(0); hover(); }
NATIVE(0xB6E5C0, hover_and_slow_down, RTS, X) { ASSUME(IS_OBJECT(CurObject)); hover_and_slow_down(); cpu.x = CurObject; }

/* $B6E7AA: NewObject takes the place of CurObject in the order of drawing, if it is on the wrong side of it */
#define SORT_LAYER(o)   W16(0x0A7D + (o))
static u16 place_in_order(u16 object)
{
    for (int at = 0x30; at >= 0; at -= 2) if (W16(DRAW_ORDER + at) == object) return at;
    ASSUME(!"each of the 26 objects is in the list");
    return 0;
}
static void sort_new_one(void)
{
    u16 o = CurObject, n = NewObject;
    ASSUME(IS_OBJECT(o) && IS_OBJECT(n));
    SORT_LAYER(n) = OBJ_LAYER(n);
    if (SORT_LAYER(n) == SORT_LAYER(o)) return;
    bool behind = OBJ_LAYER(n) >= SORT_LAYER(o);
    W16(0x76) = W16(0x76) >> 1 | behind << 15;
    u16 mine = W16(0x78) = place_in_order(o), its = place_in_order(n);
    if ((its >= mine) == behind) {
        u16 object = W16(DRAW_ORDER + its);
        W16(DRAW_ORDER + its) = W16(DRAW_ORDER + mine);
        W16(DRAW_ORDER + mine) = object;
    }
}
NATIVE(0xB6E7AA, sort_new_one, RTS, 0) { sort_new_one(); }

/* $B6E67D: towards the Kong; not to the back, and at least 48 pixels far */
static void aim_nut(void)
{
    u16 nut = NewObject, o = CurObject;
    ASSUME(IS_OBJECT(o) && IS_OBJECT(nut));
    BOSS_MASTER(nut) = BOSS_MASTER(o);
    u16 way = OBJ_X(which_kong()) - OBJ_X(nut);
    W16(0x4E) = magnitude(way);
    bool short_way = negative(way) == flipped(o) || W16(0x4E) < 0x30;
    W16(0x50) = short_way;
    if (short_way) way = flipped(o) ? 0x30 : -0x30;
    W16(0x4C) = way;
    OBJ_SPEED_X(nut) = way << 3;
    if ((way >> 13 & 1) != short_way) {
        OBJ_OWN6(nut) <<= 1;
        OBJ_ATTR(nut) ^= FLIP_X;
    }
    if (short_way) OBJ_ANIM_SPEED(nut) = 0x0180;
    OBJ_SPEED_Y(nut) = 0x01C0;
}
NATIVE(0xB6E67D, aim_nut, RTS, 0) { aim_nut(); }
/* $B6E652 */
static void throw_nut(void)
{
    u16 o = CurObject;
    if (!negative(NUTS(o)) || !make_touchable(NUT(BOSS_MASTER(o)))) return;
    NUTS(o) = (NUTS(o) & 0x7FFF) - 1;
    sort_new_one();
    effect_voice_5(0x67);
    aim_nut();
}
NATIVE(0xB6E652, throw_nut, RTS, 0) { ASSUME(IS_OBJECT(CurObject) && IS_OBJECT(BOSS_MASTER(CurObject)) && cpu.x == CurObject); throw_nut(); }

/* $B6E4D2: true: something has happened, no movement in this frame */
static bool bird_touch(void)
{
    u16 o = CurObject;
    if (OBJ_CONTACT(o) == 0) return false;
    if (OBJ_MESSAGE(o) == 0) return hurt_unless_beaten();
    OBJ_MESSAGE(o) = 0;
    if (OBJ_PROOF(o) & 4) {                             /* too early: the Kong is sent back */
        u16 kong = OBJ_SENDER(o);
        ASSUME(IS_OBJECT(kong));
        if ((OBJ_ATTR(kong) ^ OBJ_ATTR(o)) & FLIP_X) {
            OBJ_ATTR(kong) ^= FLIP_X;
            OBJ_WANTED_X(kong) = -OBJ_WANTED_X(kong);
            OBJ_SPEED_X(kong) = OBJ_WANTED_X(kong);
        }
        if (!negative(NUTS(o))) {
            OBJ_STAGE(o) = 8;
            start_animation(0x1A1);
            sound_of_defeat();
        }
        return true;
    }
    u16 m = BOSS_MASTER(o);
    ASSUME(IS_OBJECT(m));
    OBJ_CONTACT(o) = 0;
    OBJ_WANTED_Y(o) = 0;
    OBJ_SPEED_X(o) = 0;
    if (ROUNDS(m) != 1) {
        ROUNDS(m)--;
        OBJ_SPEED_Y(o) = -0x0200;
        OBJ_SPEED_X(m) += OBJ_WANTED_X(m);
        STAYS(m) += OBJ_EACH_FRAME_BANK(m);
        AWAY(m) += OBJ_ANIM_NUMBER(m);
        NUTS_OF(m) += OBJ_FRAC_Y(m);
        OBJ_ANIM_SPEED(m) += OBJ_ANIM_PLACE(m);
        OBJ_STAGE(o) = 7;
        start_animation(0x1A2);
    } else {
        OBJ_STAGE(o) = FINISHED;
        OBJ_SPEED_X(o) = negative(FRONT(o) - OBJ_X(o)) ? -0x80 : 0x80;
        OBJ_SPEED_Y(o) = 0;
        PAUSE(o) = 2;
        start_animation(0x1A3);
    }
    effect_voice_5(0x66);
    return true;
}
NATIVE(0xB6E4D2, bird_touch, RTS, C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = bird_touch(); }

static bool near_goal(u16 o) { return magnitude(OBJ_X(o) - OBJ_LAST_X(o)) < 0x18; }

void bird_boss(u16 o)
{
    enum { COMES = 2, THROWS, GOES, LEAVES, WAITS };
    ASSUME(OBJ_STAGE(o) < 10 && IS_OBJECT(BOSS_MASTER(o)));
    switch (OBJ_STAGE(o)) {
    case 0:                                             /* always the same row of places; the first time twice as fast */
        W16(0x34) = 0x05BB;
        W16(0x36) = 0x0D11;
        bird_appears(o);
        OBJ_SPEED_X(o) = OBJ_WANTED_X(o) << 1;
        OBJ_STAGE(o)++;
        break;
    case 1: bird_appears(o); break;
    case COMES:
        if (!bird_touch()) {
            if (near_goal(o)) OBJ_STAGE(o)++;
            hover();
        }
        step_animation();
        break;
    case THROWS:
        if (bird_touch()) { step_animation(); break; }
        if (NUTS(o) == 0) {
            OBJ_PROOF(o) = 0;                           /* now it may be hit */
            if (COUNT_DOWN(PAUSE(o))) goto goes;
        }
        hover_and_slow_down();
        throw_nut();
        step_animation();
        break;
    case GOES: goes: {
        u16 m = BOSS_MASTER(o);
        OBJ_SPEED_X(o) = flipped(o) ? -OBJ_SPEED_X(m) : OBJ_SPEED_X(m);
        OBJ_WANTED_X(o) = flipped(o) ? -0x40 : 0x40;
        OBJ_LAST_X(o) = OUTSIDE(o);
        OBJ_STAGE(o) = LEAVES;
    }   /* fall through */
    case LEAVES:
        if (!bird_touch()) {
            hover();
            if (negative(OBJ_SPEED_X(o) ^ OBJ_WANTED_X(o))) { PAUSE(o) = AWAY(BOSS_MASTER(o)); OBJ_STAGE(o)++; }
        }
        step_animation();
        break;
    case WAITS: if (COUNT_DOWN(PAUSE(o))) OBJ_STAGE(o) = 1; break;
    case 7: hover(); step_animation(); break;           /* hit: its animation goes on */
    case 8: if (near_goal(o)) hover_and_slow_down(); else hover(); step_animation(); break;
    case FINISHED:                                      /* to the middle, and down */
        if (negative((FRONT(o) - OBJ_X(o)) ^ OBJ_SPEED_X(o))) OBJ_SPEED_X(o) = 0;
        if (OBJ_SPEED_Y(o)) OBJ_SPEED_Y(o) -= 0x50;
        step_both();
        if (negative(OBJ_SPEED_Y(o)) && (u16)(OBJ_Y(BOSS_MASTER(o)) + 0x12) >= OBJ_Y(o)) OBJ_SPEED_Y(o) = 0;
        step_animation();
        break;
    }
}

/* ---- state 10: a nut: jumps up once, breaks at the ground, falls out --------------------------------------------------------------------- */
/* $B6E711: it flies until it is down at the master's height, where it breaks */
static void nut_flies(u16 o, u16 m)
{
    OBJ_SPEED_Y(o) -= 0x70;                             /* quirk: the limit -$800 behind it ($B6E721) is only looked at when the speed becomes negative, so it never works */
    step_both();
    if (OBJ_Y(m) >= OBJ_Y(o)) {
        OBJ_Y(o) = OBJ_Y(m);
        OBJ_SPEED_Y(o) = 0x0500;
        if (!((OBJ_SPEED_X(o) ^ OBJ_OWN6(o)) & 0x4000)) OBJ_WANTED_X(o) = OBJ_SPEED_X(o) = -OBJ_SPEED_X(o);
        OBJ_STAGE(o)++;
        u16 attr = OBJ_ATTR(o);
        OBJ_ATTR(o) = attr & ~(FLIP_X | FLIP_Y);        /* the three pieces take it over */
        make_quiet_without_tiles(0xFB09);
        make_quiet_without_tiles(0xFB1D);
        make_quiet_without_tiles(0xFB39);
        OBJ_ATTR(o) = attr;
        effect_voice_5(0x08);
    }
    hurt_on_touch();
    step_animation();
    remove_if_out();
}
void bird_nut(u16 o)
{
    u16 m = BOSS_MASTER(o);
    ASSUME(IS_OBJECT(m) && IS_OBJECT(OBJ_OWN1(m)));
    if (OBJ_STAGE(OBJ_OWN1(m)) == FINISHED) {
        make_touchable(0xF6B9);
        remove_object();
        return;
    }
    ASSUME(OBJ_STAGE(o) < 2);
    if (OBJ_STAGE(o) == 0) { nut_flies(o, m); return; }
    OBJ_SPEED_Y(o) -= 0x40;
    step_both();
    hurt_on_touch();
    step_animation();
    remove_if_out();
}
/* $B6E711: the first entry of the table $B6E70D, also compared by itself, entered as the table does it */
NATIVE(0xB6E711, nut_flies, RTL, 0)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o) && IS_OBJECT(BOSS_MASTER(o)));
    nut_flies(o, BOSS_MASTER(o));
}

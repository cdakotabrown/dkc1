/* How objects move: with the ground ($BFFBE7), and 113 movements by number ($BFF1ED) that enemies, barrels and platforms share.
 * docs/things.md, "Movements" */
#include "things.h"
#include "player.h"
#include "player_ext.h"

static void check_mover(void) { ASSUME(CurObject < 0x34 && CurObject % 2 == 0); }       /* the arrays of speeds have 26 places */
static bool rises(u16 o) { return !negative(OBJ_SPEED_Y(o) - 1); }

/* ---- the carry ------------------------------------------------------------------------------------------------------------
 * $BFEECA and $BFEED6 (a rope in the states 2 and 3) go on with the carry that a movement leaves (it gets as far as $B6FCCA while ActiveKong is 0), so every movement leaves in cpu.c what its last
 * instruction for the carry does (docs/things.md, "The carry of a movement"). The carry of $BFB0BE and $BFB22E comes from the player's
 * step_both() and approach_y(). */

/* ---- $BFFBE7: one frame by the speed, with the ground ------------------------------------------------------------------- */
#define OldPlace       W16(0x002C)
enum { STANDS = 1, WALL = 2, INSIDE = 4 };              /* bits of OBJ_TOUCHES. INSIDE: in ground that can be passed from below or the side */
enum { FROM_BELOW = 0x20, PASSABLE = 0x40 };            /* bits of GroundShape */

static void stopped_by_wall(u16 o)
{
    OBJ_WANTED_X(o) = 0;
    OBJ_SPEED_X(o) = 0;
    OBJ_X(o) = OldPlace;
    OBJ_FRAC_X(o) = 0;
    OBJ_TOUCHES(o) |= WALL;
}
/* Result: goes on up or down inside of such ground */
static bool move_sideways(u16 o)
{
    bool was_inside = OBJ_TOUCHES(o) & INSIDE << 8;
    OldPlace = OBJ_X(o);
    step_x_of(o);
    u16 ground = W16(0x0092) = ground_at_object(o), step = ground - OBJ_Y(o);
    if (negative(step)) return false;
    if (was_inside) {
        if (step >= 3) {
            if (!(GroundShape & PASSABLE)) stopped_by_wall(o);
            return true;
        }
    } else {
        if (step == 0) return false;
        if (step >= 9) {
            if (GroundShape & FROM_BELOW) return true;
            stopped_by_wall(o);
            return false;
        }
        if (!below(GroundShape & 7, SlopeLimit)) { stopped_by_wall(o); return false; }
    }
    OBJ_Y(o) = ground;                                  /* up a small step or a slope */
    return false;
}

static void note_ground(u16 o, u16 ground) { OBJ_GROUND_Y(o) = ground; OBJ_GROUND_GAP(o) = ground - OBJ_Y(o); cpu.c = ground >= OBJ_Y(o); OBJ_GROUND_SHAPE(o) = GroundShape; }
static void move_inside(u16 o)
{
    step_y_of(o);
    note_ground(o, ground_at_object(o));
    if (!negative(OBJ_GROUND_GAP(o))) OBJ_TOUCHES(o) |= INSIDE;
}
static void move_down(u16 o)
{
    step_y_of(o);
    u16 ground = ground_at_object(o), gap = ground - OBJ_Y(o);
    if (!negative(gap) || gap >= (u16)-4) {             /* lands, or stays on the ground on its way down a slope */
        OBJ_Y(o) = ground;
        OBJ_GROUND_SHAPE(o) = GroundShape;
        OBJ_SPEED_Y(o) = -0x0300;                       /* so that it follows a slope */
        OBJ_FRAC_Y(o) = 0;
        OBJ_GROUND_GAP(o) = 0;
        OBJ_TOUCHES(o) |= STANDS;
        cpu.c = 0;                                      /* asl of the shape, $BFFC9C */
        return;
    }
    note_ground(o, ground);
    cpu.c = 0;                                          /* cmp #$FFFC with less, $BFFCBA */
    if (OBJ_TOUCHES(o) & STANDS << 8) OBJ_SPEED_Y(o) = -1;      /* has just left an edge */
}
static void move_up(u16 o)
{
    OldPlace = OBJ_Y(o);
    step_y_of(o);
    u16 ground = ground_at_object(o), gap = ground - OBJ_Y(o);
    if (gap != 0 && !negative(gap)) {
        if (!(GroundShape & PASSABLE)) {                /* a ceiling */
            OBJ_Y(o) = OldPlace;
            OBJ_SPEED_Y(o) = 0;
            ground = ground_at_object(o);
        } else OBJ_TOUCHES(o) |= INSIDE;
    }
    note_ground(o, ground);
}
/* The carry afterwards: of the last gap to the ground (ground >= place), 0 on the way down */
void move_with_ground(void)
{
    u16 o = CurObject;
    check_mover();
    if (move_sideways(o)) move_inside(o);
    else if (negative(OBJ_SPEED_Y(o))) move_down(o);
    else move_up(o);
}
NATIVE(0xBFFBE7, move_with_ground, RTS, X | C) { move_with_ground(); cpu.x = CurObject; }
static void touch_and_move(void) { take_touches(); move_with_ground(); }
NATIVE(0xBFFBE0, touch_and_move, RTL, X | C) { touch_and_move(); cpu.x = CurObject; }

/* $BFFBAE: falls and moves; a wall does not change the speeds. OBJ_OWN4: the shape of the ground 16 pixels ahead */
static void move_and_look_ahead(void)
{
    u16 o = CurObject;
    check_mover();
    fall(o);
    take_touches();
    u16 wanted = OBJ_WANTED_X(o), speed = OBJ_SPEED_X(o);
    move_with_ground();
    OBJ_SPEED_X(o) = speed;
    OBJ_WANTED_X(o) = wanted;
    ground_at(OBJ_X(o) + (negative(speed) ? -16 : 16), o);
    OBJ_OWN4(o) = GroundShape;
}
NATIVE(0xBFFBAE, move_and_look_ahead, RTL, X) { move_and_look_ahead(); cpu.x = CurObject; }

/* ---- parts of the movements --------------------------------------------------------------------------------------------- */
static void walk(void) { fall(CurObject); approach_x_smooth(); touch_and_move(); }
static void walk_lightly(void) { fall_slowly(CurObject); approach_x_smooth(); touch_and_move(); }
static void turn_round(u16 o) { OBJ_WANTED_X(o) = OBJ_OWN3(o) = -OBJ_OWN3(o); }
static void turn_at_once(u16 o) { turn_round(o); OBJ_SPEED_X(o) = OBJ_WANTED_X(o); }
static void turn_at_wall(u16 o) { if (OBJ_TOUCHES(o) & WALL) turn_round(o); }
static void hop(u16 o)
{
    OBJ_SPEED_Y(o) = OBJ_OWN1(o);
    start_animation(0x0EC);
    cpu.db = 0xBF;
}
/* OBJ_STEP = 0: the first frame of a movement. The tables of steps end at `steps`, and OBJ_STEP does not get there: the first step alone raises it, and only from 0.
 * Making an object ($B58052) does not clear it, but every script whose OBJ_STAGE is run as one of these movements sets it to 0, and nothing from outside raises it (docs/things.md, "Steps of a movement"). */
static bool begins(u16 o, u16 steps) { ASSUME(OBJ_STEP(o) < steps); return OBJ_STEP(o) == 0; }

/* OBJ_OWN2: how far to the left (high byte) and to the right (low byte) of OBJ_OWN1. Result: it is further, and the limit. */
static bool beyond(u16 wanted, u16 place, u16 middle, u16 range, u16 *limit)
{
    if (negative(wanted)) { *limit = W16(0x0076) = middle - (range >> 8); return below(place, *limit); }
    *limit = middle + (range & 0xFF);
    return below(*limit, place);
}
static void turn_at_limits(u16 o)
{
    u16 limit;
    if (beyond(OBJ_WANTED_X(o), OBJ_X(o), OBJ_OWN1(o), OBJ_OWN2(o), &limit)) OBJ_WANTED_X(o) = -OBJ_WANTED_X(o);
}

/* $BFF63F: to and fro, without the ground */
static void sway_sideways(void)
{
    u16 o = CurObject, limit;
    if (beyond(OBJ_WANTED_X(o), OBJ_X(o), OBJ_OWN1(o), OBJ_OWN2(o), &limit)) {
        OBJ_X(o) = limit;
        OBJ_FRAC_X(o) = 0x8000;
        OBJ_WANTED_X(o) = -OBJ_WANTED_X(o);
    }
    approach_x(2, o);
    cpu.c = step_x();
}
NATIVE(0xBFF63F, sway_sideways, RTS, C) { check_mover(); sway_sideways(); }

/* $BFF5E7: up and down; OBJ_OWN5 = how far, OBJ_OWN6 = middle */
static void sway_up_down(void)
{
    u16 o = CurObject, limit;
    if (beyond(OBJ_WANTED_Y(o), OBJ_Y(o), OBJ_OWN6(o), OBJ_OWN5(o), &limit)) {
        OBJ_Y(o) = limit;
        OBJ_FRAC_Y(o) = 0x8000;
        OBJ_WANTED_Y(o) = -OBJ_WANTED_Y(o);
    }
    step_y();
    cpu.c = approach_y(2);
}
NATIVE(0xBFF5E7, sway_up_down, RTS, C) { check_mover(); sway_up_down(); }

/* $BFF7CC: a sine (-255 to 255) times the radius in the high byte of $76 */
static u16 times_radius(u16 wave)
{
    reg16(0x4202, magnitude(wave) | W16(0x0076));
    u16 pixels = regr16(0x4216) >> 8;
    return negative(wave) ? -pixels : pixels;
}
NATIVE(0xBFF7CC, times_radius, RTS, A) { ASSUME((u16)(cpu.a + 255) <= 510 && cpu.n == negative(cpu.a)); /* right from sine() */ cpu.a = times_radius(cpu.a); }
/* $BFF783: on a circle around OBJ_OWN1, OBJ_OWN6: angle in OBJ_OWN2, radius in OBJ_OWN4 (high bytes) */
static void stand_on_circle(u16 o)
{
    cpu.db = 0xBF;
    W16(0x0076) = OBJ_OWN4(o) & 0xFF00;
    u8 angle = W16(0x0078) = OBJ_OWN2(o) >> 8;
    OBJ_X(o) = OBJ_OWN1(o) + times_radius(sine(angle));
    u16 up = times_radius(cosine(angle));
    if (OBJ_FLAGS(o) & 0x8000) up = -up;
    cpu.c = (u32)OBJ_OWN6(o) + up > 0xFFFF;
    OBJ_Y(o) = OBJ_OWN6(o) + up;
}

/* ---- the movements: OBJ_OWN3 = the full speed, by which it turns round --------------------------------------------------- */
/* 1, $BFF2D7: walks between two places. It jumps through the table $BFF2DF (2 words) by OBJ_STEP without a check: begins() says why 2 is never reached */
static void walk_between(u16 o)
{
    if (begins(o, 2)) { OBJ_OWN1(o) = OBJ_X(o); OBJ_STEP(o)++; OBJ_OWN3(o) = OBJ_WANTED_X(o); return; }
    turn_at_limits(o);
    walk();
}
/* 2: until there is a wall */
static void walk_to_walls(u16 o)
{
    if (OBJ_STEP(o) == 0) { OBJ_OWN3(o) = OBJ_WANTED_X(o); OBJ_STEP(o)++; }
    turn_at_wall(o);
    walk();
}
/* 3: turns at each landing and hops with the speed OBJ_OWN1 */
static void hop_to_and_fro(u16 o)
{
    if (begins(o, 2)) { OBJ_OWN3(o) = OBJ_WANTED_X(o); OBJ_STEP(o)++; return; }
    if (!rises(o) && OBJ_TOUCHES(o) & STANDS) { turn_at_once(o); hop(o); }
    walk_lightly();
}
/* 4: the same after a rest of OBJ_OWN2 frames (low byte: how many; high byte: what is left); turns when a wall has stopped it */
static void hop_and_rest(u16 o)
{
    if (begins(o, 3)) { OBJ_OWN3(o) = OBJ_WANTED_X(o); OBJ_STEP(o)++; }
    if (OBJ_STEP(o) == 1) {
        u16 rest = OBJ_OWN2(o) - 0x0100;
        if (negative(rest)) { OBJ_STEP(o)++; hop(o); }
        else {
            OBJ_OWN2(o) = rest;
            if (OBJ_WANTED_X(o) == 0) turn_round(o);
        }
    } else if (!rises(o) && OBJ_GROUND_GAP(o) == 0) {
        OBJ_STEP(o)--;
        OBJ_OWN2(o) = (OBJ_OWN2(o) & 0xFF) * 0x0101;
        if (OBJ_WANTED_X(o) == 0) turn_round(o);
    }
    walk_lightly();
}
/* 5-8 and $6F jump together with the Kong, with the speed OBJ_OWN5 */
static void jump_with_kong(u16 o)
{
    if (OBJ_TOUCHES(o) & 0x0457 && GameFlags & GF_JUMPS) OBJ_SPEED_Y(o) = OBJ_OWN5(o);
}
static void walk_and_jump(u16 o)
{
    if (OBJ_STEP(o) == 0) { OBJ_OWN3(o) = OBJ_WANTED_X(o); OBJ_STEP(o)++; }
    turn_at_wall(o);
    jump_with_kong(o);
    walk();
}
/* 9-$D: bounces by a list in bank $BF, OBJ_OWN1: speed upwards, how many landings until the next entry, gravity, animation; 0 begins again */
static void bounce_by_list(u16 o)
{
    if (begins(o, 2)) {
        OBJ_OWN4(o) = OBJ_OWN1(o);
        OBJ_STEP(o)++;
        OBJ_OWN3(o) = OBJ_SPEED_X(o) = OBJ_WANTED_X(o);
        OBJ_OWN5(o) = -0x32;
        return;
    }
    u16 speed = OBJ_SPEED_Y(o) + OBJ_OWN5(o);
    OBJ_SPEED_Y(o) = negative(speed) && speed < 0xF800 ? 0xF800 : speed;
    touch_and_move();
    if (OBJ_TOUCHES(o) & WALL) { turn_at_once(o); return; }
    if (!(OBJ_TOUCHES(o) & STANDS) || !negative(--OBJ_OWN2(o))) return;
    ASSUME(OBJ_OWN4(o) >= 0x8000);                              /* the lists are in ROM */
    cpu.db = 0xBF;
    u32 entry = 0xBF0000 | OBJ_OWN4(o);
    OBJ_SPEED_Y(o) = rom16(entry);
    OBJ_OWN2(o) = rom16(entry + 2);
    OBJ_OWN5(o) = rom16(entry + 4);
    u16 animation = rom16(entry + 6);
    if (animation != OBJ_ANIM_NUMBER(o) || animation != 0x0E9) { start_animation(animation); cpu.db = 0xBF; }     /* the carry: as the animation's first step leaves it */
    else cpu.c = 1;                                             /* cmp #$00E9 with the same */
    entry = 0xBF0000 | (u16)(entry + 8);
    OBJ_OWN4(o) = rom16(entry) ? entry : OBJ_OWN1(o);
}
/* $E-$1B: up and down, begins with full speed */
static void float_y(u16 o)
{
    if (!begins(o, 2)) { sway_up_down(); return; }
    OBJ_OWN6(o) = OBJ_Y(o);
    OBJ_STEP(o)++;
    OBJ_OWN3(o) = OBJ_SPEED_Y(o) = OBJ_WANTED_Y(o);
}
/* $1C, $66: both ways at once */
static void float_xy(u16 o)
{
    if (!begins(o, 2)) { sway_sideways(); sway_up_down(); return; }
    OBJ_OWN6(o) = OBJ_Y(o);
    OBJ_OWN1(o) = OBJ_X(o);
    OBJ_STEP(o)++;
    OBJ_OWN3(o) = OBJ_SPEED_X(o) = OBJ_WANTED_X(o);
    OBJ_SPEED_Y(o) = OBJ_WANTED_Y(o);
}
/* $1D: round and round */
static void begin_circle(u16 o)
{
    OBJ_OWN1(o) = OBJ_X(o);
    OBJ_OWN6(o) = OBJ_Y(o);
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o);
    OBJ_STEP(o)++;
}
static void circle(u16 o)
{
    if (begins(o, 2)) begin_circle(o);
    OBJ_OWN2(o) += OBJ_SPEED_X(o);
    stand_on_circle(o);
}
/* $67: a pendulum, between the angles in OBJ_OWN5. Low byte of OBJ_OWN4: how fast it turns round (number for approach_x_plain) */
static void swing(u16 o)
{
    if (begins(o, 2)) begin_circle(o);
    u16 wanted = OBJ_WANTED_X(o), angle = OBJ_OWN2(o);
    bool turn = negative(wanted) ? (OBJ_OWN5(o) & 0xFF00) >= angle : (u16)(OBJ_OWN5(o) << 8) < angle;
    if (turn) OBJ_WANTED_X(o) = -wanted;
    approach_x_plain(OBJ_OWN4(o) & 0x0F);
    OBJ_OWN2(o) += OBJ_SPEED_X(o);
    stand_on_circle(o);
}
/* $68: hops to and fro in the air: turns when it is down at the height where it began */
static void hop_in_air(u16 o)
{
    if (begins(o, 2)) { OBJ_OWN3(o) = OBJ_WANTED_X(o); OBJ_STEP(o)++; OBJ_OWN6(o) = OBJ_Y(o); return; }
    if (!rises(o) && !below(OBJ_OWN6(o), OBJ_Y(o))) {
        OBJ_Y(o) = OBJ_OWN6(o);
        turn_at_once(o);
        OBJ_SPEED_Y(o) = OBJ_OWN1(o);
    }
    fall_slowly(o);
    cpu.c = step_both();
}

/* $69: a platform that goes off, trembles and falls. OBJ_OWN1 = where it began, OBJ_OWN2 = how far it goes, OBJ_OWN3 = place in the list of $BFF85C:
 * how much it gives way in each frame when somebody has jumped on it (OBJ_FLAGS $4000), OBJ_OWN4 = how strongly it trembles, 1/256 pixel */
enum { GIVE_WAY = 0xBFF85C, GIVE_WAY_END = 0x8000, GIVE_WAY_WORDS = 17 };
static void give_way(void)
{
    u16 o = CurObject;
    cpu.db = 0xBF;
    if (negative(OBJ_SPEED_Y(o))) return;
    ASSUME(OBJ_OWN3(o) < 2 * GIVE_WAY_WORDS);                   /* begins at 0 and stops at the end of the list */
    u16 pixels = rom16(GIVE_WAY + OBJ_OWN3(o));
    if (pixels != GIVE_WAY_END) { cpu.c = (u32)OBJ_Y(o) + pixels > 0xFFFF; OBJ_Y(o) += pixels; OBJ_OWN3(o) += 2; return; }
    cpu.c = (OBJ_FLAGS(o) & 0x6000) >= 0x4000;
    if ((OBJ_FLAGS(o) & 0x6000) == 0x4000) OBJ_OWN3(o) = 0;
}
NATIVE(0xBFF87E, give_way, RTS, C) { check_mover(); give_way(); }
static bool gone_far_enough(void)
{
    u16 o = CurObject, way = (OBJ_SPEED_X(o) ? OBJ_X(o) : OBJ_Y(o)) - OBJ_OWN1(o);
    return !below(negative(way) ? -way : way, OBJ_OWN2(o));
}
NATIVE(0xBFF90D, gone_far_enough, RTS, X | C) { check_mover(); cpu.c = gone_far_enough(); cpu.x = CurObject; }

static void go_off_and_fall(u16 o)
{
    ASSUME(OBJ_STEP(o) < 9);                                    /* table $BFF84A: scripts begin with 1 to 4, $39 sets 5, $58 sets 8; 8 is not left (docs/things.md) */
    switch (OBJ_STEP(o)) {
    case 0: return;                                             /* waits; who starts it sets 5 */
    case 2: OBJ_WANTED_Y(o) = -OBJ_WANTED_Y(o);                 /* fall through */
    case 1: OBJ_WANTED_X(o) = 0; OBJ_OWN1(o) = OBJ_Y(o); OBJ_STEP(o) = 0; OBJ_OWN3(o) = 0; return;
    case 3: OBJ_WANTED_X(o) = -OBJ_WANTED_X(o);                 /* fall through */
    case 4: OBJ_WANTED_Y(o) = 0; OBJ_OWN1(o) = OBJ_X(o); OBJ_STEP(o) = 0; OBJ_OWN3(o) = 0; return;
    case 5: OBJ_SPEED_X(o) = OBJ_WANTED_X(o); OBJ_SPEED_Y(o) = OBJ_WANTED_Y(o); OBJ_STEP(o)++; return;
    case 6:
        if (gone_far_enough()) { OBJ_STEP(o)++; OBJ_OWN4(o) = 0x0100; }
        cpu.c = step_both();
        give_way();
        return;
    case 7: {
        u16 pixels = OBJ_OWN4(o) >> 8;
        OBJ_X(o) += FrameCount & 2 ? -pixels : pixels;
        step_both();
        u16 stronger = OBJ_OWN4(o) + 0x10;
        if (below(stronger, 0x0480)) OBJ_OWN4(o) = stronger;
        else OBJ_STEP(o)++;
        cpu.c = stronger >= 0x0480;
        return;
    }
    case 8: fall_slowly(o); cpu.c = step_both(); return;
    }
}
/* $6A: straight on */
static void fly_on(u16 o)
{
    if (OBJ_STEP(o) == 0) { OBJ_OWN3(o) = OBJ_SPEED_X(o) = OBJ_WANTED_X(o); OBJ_STEP(o)++; }
    cpu.c = step_both();
}
/* $6B */
static void fall_through_ground(u16 o)
{
    u16 speed = OBJ_SPEED_Y(o) - 0x50;
    OBJ_SPEED_Y(o) = negative(speed) && speed < 0xF800 ? 0xF800 : speed;
    approach_x_smooth();
    cpu.c = step_both();
}
/* $6C: straight on, and up and down */
static void fly_in_waves(u16 o)
{
    if (!begins(o, 2)) { sway_up_down(); cpu.c = step_x(); return; }
    OBJ_OWN6(o) = OBJ_Y(o);
    OBJ_STEP(o)++;
    OBJ_OWN3(o) = OBJ_SPEED_X(o) = OBJ_WANTED_X(o);
    OBJ_SPEED_Y(o) = OBJ_WANTED_Y(o);
}
/* $6E: as 2, after OBJ_OWN4 frames */
static void wait_and_walk(u16 o)
{
    if (OBJ_STEP(o) == 0) { OBJ_OWN3(o) = OBJ_WANTED_X(o); OBJ_STEP(o)++; }
    if (OBJ_OWN4(o)) { OBJ_OWN4(o)--; return; }
    turn_at_wall(o);
    walk();
}
/* $6F: as 1, and jumps with the Kong */
static void walk_between_and_jump(u16 o)
{
    if (begins(o, 2)) { OBJ_OWN1(o) = OBJ_X(o); OBJ_STEP(o)++; OBJ_OWN3(o) = OBJ_WANTED_X(o); return; }
    turn_at_limits(o);
    jump_with_kong(o);
    walk();
}

/* $BFF1ED: table of 113 words at $BFF1F4; the first routine follows */
void move_by_number(u16 number)
{
    u16 o = CurObject;
    check_mover();
    ASSUME(number < 113);
    cpu.c = 0;                                                  /* asl of the number, and of OBJ_STEP where a movement has steps */
    switch (number) {
    case 0x01: walk_between(o); return;
    case 0x02: walk_to_walls(o); return;
    case 0x03: hop_to_and_fro(o); return;
    case 0x04: hop_and_rest(o); return;
    case 0x05: case 0x06: case 0x07: case 0x08: walk_and_jump(o); return;
    case 0x09: case 0x0A: case 0x0B: case 0x0C: case 0x0D: bounce_by_list(o); return;
    case 0x1C: case 0x66: float_xy(o); return;
    case 0x1D: circle(o); return;
    case 0x65: walk(); return;
    case 0x67: swing(o); return;
    case 0x68: hop_in_air(o); return;
    case 0x69: go_off_and_fall(o); return;
    case 0x6A: fly_on(o); return;
    case 0x6B: fall_through_ground(o); return;
    case 0x6C: fly_in_waves(o); return;
    case 0x6D: cpu.c = step_both(); return;
    case 0x6E: wait_and_walk(o); return;
    case 0x6F: walk_between_and_jump(o); return;
    case 0x70: fall(o); touch_and_move(); return;
    }
    if (number >= 0x0E && number <= 0x1B) float_y(o);
    else if (number >= 0x55) { fall(o); approach_x_smooth(); cpu.c = step_both(); }      /* $55-$64: thrown away */
    /* 0 and $1E-$54: stands still */
}
/* X afterwards is the object, but not where nothing or little was done; callers that go on with X only use movements that leave it there */
static u16 left_in_x(u16 number, bool first)
{
    if (number == 0 || (number >= 0x1E && number <= 0x54)) return 2 * number;
    if (((number >= 0x0E && number <= 0x1C) || number == 0x66) && !first) return 4;     /* from approach_y(2) */
    if (number == 0x69 && first) return 0;
    return CurObject;
}
/* The carry is a result for $BFEECA and $BFEED6 alone, in the states 2 and 3 of a rope, which no rope gets into (run_rope); it is given for every movement */
static void move_and_leave_x(u16 number) { check_mover(); bool first = OBJ_STEP(CurObject) == 0; move_by_number(number); cpu.x = left_in_x(number, first); }
NATIVE(0xBFF1ED, move_by_number, RTS, X | C) { move_and_leave_x(cpu.a); }
NATIVE(0xBFF1E9, move_by_number_far, RTL, X | C) { move_and_leave_x(cpu.a); }

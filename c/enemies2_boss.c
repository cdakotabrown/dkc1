/* Type $70: its table of states; the thrower of a row game, the beaver and the drum. docs/enemies2.md */
#include "enemies2_boss.h"

#define BLINK(o)        OBJ_OWN7(o)             /* frames left */
#define BLINK_PICTURE(o) OBJ_OWN8(o)            /* kept while it is hidden */

/* $B6FBBA */
void camera_to_kong(void)
{
    u16 way = OBJ_X(which_kong()) - OBJ_X(CurObject);
    W16(0x76) = way;
    CamAhead = negative(magnitude(way) - 0x70) ? 0 : negative(way) ? 0x40 : -0x40;
}
NATIVE(0xB6FBBA, camera_to_kong, RTS, X | Y) { u16 x = cpu.x, y = cpu.y; ASSUME(IS_OBJECT(CurObject)); camera_to_kong(); cpu.x = x; cpu.y = y; }

/* $B6DA5B: hidden for one frame of four, probably: in the next one the picture comes back */
bool blink_ends(u16 o)
{
    u16 left = BLINK(o)--;
    if (left == 0) { BLINK(o) = 0; return false; }
    if (left == 1) return true;
    if ((left & 3) == 0) {
        if (OBJ_PICTURE(o)) { BLINK_PICTURE(o) = OBJ_PICTURE(o); OBJ_PICTURE(o) = 0; }
    } else if (OBJ_PICTURE(o) == 0 && BLINK_PICTURE(o)) OBJ_PICTURE(o) = BLINK_PICTURE(o);
    return false;
}
NATIVE(0xB6DA5B, blink_ends, RTS, X | C) { ASSUME(IS_OBJECT(cpu.x)); cpu.c = !blink_ends(cpu.x); }
/* All its callers come straight from $BE80E1 (step_animation) and go on with X as that leaves it: the object, unless a routine that its animation runs in each frame
 * has left another one there ($B6D99B, $B6DA4F, $B6E901, $B6F065). The thrower's animation $109 has such a routine, $BECFF1, which keeps X or starts animation $10B. */
u16 after_animation(void) { ASSUME(IS_OBJECT(cpu.x)); return cpu.x; }

/* $B6E194 */
bool stay_in_arena(void)
{
    u16 o = CurObject;
    step_both();
    if (OBJ_X(o) >= CamLeftmost && (OBJ_X(o) < 0x100 || (u16)(OBJ_X(o) - 0x100) < CamRightmost)) return false;
    W16(0x4C) = magnitude(CamLeftmost - OBJ_X(o));
    W16(0x4E) = CamRightmost + 0x100;
    OBJ_X(o) = magnitude(W16(0x4E) - OBJ_X(o)) >= W16(0x4C) ? CamLeftmost : W16(0x4E);
    return true;
}
NATIVE(0xB6E194, stay_in_arena, RTS, X) { ASSUME(IS_OBJECT(CurObject)); stay_in_arena(); cpu.x = CurObject; }

/* ---- states 0 to 3: the one in a row game that throws a prize ----------------------------------------------------------------------- */
#define WALK_SPEED(o)   OBJ_OWN3(o)             /* of the thrower */
#define HOME_X(o)       OBJ_OWN1(o)
#define THROWER_MASTER(o) OBJ_OWN6(o)

static void walk_on(u16 o) { OBJ_WANTED_X(o) = ahead(o, WALK_SPEED(o)); }

/* $B6DA88, called by its animation: turns at the border of its part of the way. OBJ_OWN2: how far to the right, in the high byte to the left */
static void turn_at_border(void)
{
    u16 o = CurObject;
    bool turn = flipped(o) ? (u16)(HOME_X(o) - (OBJ_OWN2(o) >> 8) + 0x40) >= OBJ_X(o)
                           : (u16)(HOME_X(o) + (OBJ_OWN2(o) & 0xFF) - 0x40) < OBJ_X(o);
    if (turn) OBJ_ATTR(o) ^= FLIP_X;
}
NATIVE(0xB6DA88, turn_at_border, RTL, X) { ASSUME(IS_OBJECT(CurObject) && cpu.x == CurObject); turn_at_border(); }

/* $B6DAC2, called by its animation: throws prize $0F */
static void throw_prize(void)
{
    enum { KIND = 0x0F };
    u16 o = CurObject;
    make_touchable(0xF47F);
    u16 prize = NewObject;
    OBJ_OWN5(prize) = KIND;
    if (!show_prize(prize, KIND)) prize = 6 * KIND;     /* quirk: without a new palette the rest goes to another slot. But the prize has just been made, with OBJ_OWN3 = $FFFF */
    OBJ_Y(prize) = OBJ_Y(o);
    OBJ_OWN6(prize) = THROWER_MASTER(o);
    OBJ_WANTED_X(o) = 0;
    OBJ_SPEED_X(o) = 0;
    OBJ_SPEED_X(prize) = ahead(o, 0x0300);
    OBJ_SPEED_Y(prize) = 0x0600;
}
NATIVE(0xB6DAC2, throw_prize, RTL, X) { ASSUME(IS_OBJECT(CurObject)); throw_prize(); cpu.x = CurObject; }

/* $B6DAFD, called by its animation: goes on, faster each time */
static void walk_faster(void)
{
    u16 o = CurObject;
    start_animation(0x109);
    OBJ_STATE(o) = 1;
    ASSUME(IS_OBJECT(THROWER_MASTER(o)));
    u16 speed = magnitude(WALK_SPEED(o)) + OBJ_SPEED_X(THROWER_MASTER(o));
    WALK_SPEED(o) = speed < 0x0800 ? speed : 0x0800;
    walk_on(o);
}
NATIVE(0xB6DAFD, walk_faster, RTL, X) { ASSUME(IS_OBJECT(CurObject)); walk_faster(); cpu.x = CurObject; }

static void thrower_walks(u16 o, u16 way_of)
{
    move_by_number(OBJ_STAGE(way_of));
    step_animation();
    u16 x = after_animation();
    if (blink_ends(x)) OBJ_CONTACT(x) = 1;
    if (take_defeat()) {
        BLINK(o) = 0x78;
        BLINK_PICTURE(o) = 0;
        OBJ_CONTACT(o) = 0;
        OBJ_WANTED_X(o) = OBJ_SPEED_X(o) = 0;
        OBJ_STATE(o) = 3;
        start_animation(0x18F);
    } else if (BLINK(o) == 0 && hurt_unless_from_barrel()) {
        look_to(o, OBJ_X(OtherObject) - OBJ_X(o));
        start_animation(0x109);
    } else if (OBJ_WANTED_X(o) == 0) walk_on(o);
}

static void thrower_beaten(u16 o)
{
    u16 before = OBJ_SPEED_Y(o);                        /* it may not be slowed down on its way up */
    move_by_number(OBJ_STAGE(o));
    if (!negative(OBJ_SPEED_Y(o))) OBJ_SPEED_Y(o) = before;
    step_animation();
    u16 x = after_animation();
    if (blink_ends(x)) OBJ_CONTACT(x) = 1;
}

/* ---- states 4 to 6: the beaver ------------------------------------------------------------------------------------------------------- */

/* $B6DB6B: hit, or hits */
static void beaver_touch(void)
{
    u16 o = CurObject;
    if (BLINK(o)) {                                     /* only a pause here */
        if (--BLINK(o)) return;
        OBJ_CONTACT(o) = 7;
        OBJ_MESSAGE(o) = 0;
    }
    if (OBJ_CONTACT(o) == 0) return;
    if (OBJ_MESSAGE(o) == 0) {
        if (!hurt_unless_beaten()) return;
        u16 at = cpu.x;                                 /* quirk: without a free slot for the stars this is not the beaver but where the search ended */
        ASSUME(A_SLOT(at));
        OBJ_CONTACT(at) = 0;
        OBJ_SPEED_X(at) = 0;
        OBJ_WANTED_X(at) = 0;
        start_animation(0x197);
        return;
    }
    u16 message = OBJ_MESSAGE(o) & 7;
    if (message == 1 && OBJ_Y(which_kong()) >= 0x013F) {        /* jumped on, from above */
        OBJ_PROOF(o) = 7;
        OBJ_CONTACT(o) = 0;
        BLINK(o) = 0x0F;
        OBJ_MESSAGE(o) = 0;
        OBJ_SPEED_X(o) = 0;
        OBJ_WANTED_X(o) = 0;
        if (!negative(OBJ_SPEED_Y(o))) OBJ_SPEED_Y(o) = 0;
        effect_voice_5(0x47);
        start_animation(0x195);
        return;
    }
    if (message != 1 && message & 4) {                  /* it sends back what comes: a Kong who rolls */
        u16 kong = OBJ_SENDER(o);
        ASSUME(IS_OBJECT(kong));
        bool right = OBJ_X(kong) >= OBJ_X(o);
        OBJ_ATTR(kong) = (OBJ_ATTR(kong) & ~FLIP_X) | (right ? FLIP_X : 0);
        OBJ_SPEED_X(kong) = OBJ_WANTED_X(kong) = right ? 0x0400 : -0x0400;
    }
    OBJ_MESSAGE(o) = 0;
}
NATIVE(0xB6DB6B, beaver_touch, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); beaver_touch(); }

/* $B6DC1C */
static void turn_by_speed(void) { u16 o = CurObject; if (OBJ_SPEED_X(o)) look_to(o, OBJ_SPEED_X(o)); }
NATIVE(0xB6DC1C, turn_by_speed, RTS, X) { ASSUME(IS_OBJECT(CurObject)); turn_by_speed(); cpu.x = CurObject; }

static void beaver_waits(void)
{
    camera_to_kong();
    turn_by_speed();
    step_animation();
    beaver_touch();
}
static void beaver_jumps(u16 o)                         /* the animation begins it */
{
    camera_to_kong();
    beaver_touch();
    move_by_number(OBJ_STAGE(o));
    turn_by_speed();
    step_animation();
    if (OBJ_TOUCHES(o) & 1) OBJ_STATE(o)--;
}

/* ---- state 7: the drum that lets enemies out ------------------------------------------------------------------------------------------ */
#define DRUM_TIME(o)    OBJ_OWN1(o)
#define JUMPS_LEFT(o)   OBJ_OWN3(o)             /* on the ground; then the place in the list of enemies */
#define FEWER_FRAMES(o) OBJ_OWN4(o)             /* each round the wait above the Kong gets shorter ... */
#define WAIT_ABOVE(o)   OBJ_OWN5(o)
#define ROUND(o)        OBJ_OWN6(o)             /* 0-5: OBJ_OWN1 ... OBJ_OWN6 of the master hold what comes out */
#define MORE_JUMPS(o)   OBJ_OWN7(o)             /* ... and it jumps more often */
#define JUMPS(o)        OBJ_OWN8(o)
#define ENEMY(o)        OBJ_STEP(o)             /* type of those that are out */
enum { DRUM_SHUT = 0x1830, DRUM_OPEN = 0x1838, DUST = 0x8985 };

/* $B6DE47 */
static void let_enemy_out(u16 how)
{
    u16 o = CurObject;
    make_touchable(0x8B83);
    own_bank();
    ASSUME(ROUND(o) < 6 && IS_OBJECT(BOSS_MASTER(o)));
    make_touchable(W16(word(0xCCEA + 2 * ROUND(o)) + BOSS_MASTER(o)));
    u16 enemy = NewObject;
    OBJ_X(enemy) = OBJ_X(o);
    OBJ_Y(enemy) = OBJ_Y(o);
    if (!negative(how)) return;
    OBJ_WANTED_X(enemy) = -OBJ_WANTED_X(enemy);
    OBJ_ATTR(enemy) ^= FLIP_X;
}
NATIVE(0xB6DE47, let_enemy_out, RTS, X | Y) { ASSUME(IS_OBJECT(CurObject)); let_enemy_out(cpu.a); cpu.x = CurObject; cpu.y = NewObject; }

/* Quirk: this stage, alone of all, does not load X with the object: X is still the index into the table of the stages, 2 * 5. It works on the slot $0A whoever CurObject is;
 * the game holds together because the drum is made into that slot. Only the enemy let out and the movement go by CurObject. */
static void drum_opens(void)
{
    enum { HOPS = 0xDE0B, RECORDS = 20 };               /* 3 bytes each, read from the end: speed upwards (word), frames; bit 7: to the other side */
    u16 o = 2 * 5;
    OBJ_PICTURE(o) = DRUM_OPEN;
    if (DRUM_TIME(o) == 0) {
        if (negative(JUMPS_LEFT(o))) {                  /* all let out: as long as one of them is there, nothing */
            for (u16 other = 0x34; other; other -= 2) if (OBJ_TYPE(other) == ENEMY(o)) return;
            OBJ_PICTURE(o) = DRUM_SHUT;
            if (ROUND(o) >= 5) { OBJ_STAGE(o)++; return; }
            ROUND(o)++;
            OBJ_STAGE(o) = 0;
            WAIT_ABOVE(o) -= FEWER_FRAMES(o);
            JUMPS(o) += MORE_JUMPS(o);
            return;
        }
        ASSUME(JUMPS_LEFT(o) < RECORDS);
        u16 record = HOPS + 3 * JUMPS_LEFT(o)--;
        own_bank();
        OBJ_SPEED_Y(o) = word(record);
        DRUM_TIME(o) = byte(record + 2) & 0x7F;
        if (DRUM_TIME(o) == 0) {
            if (OBJ_SPEED_Y(o) == 0) { effect_voice_4(0x19); return; }
            let_enemy_out(word(record + 1));
            ENEMY(CurObject) = OBJ_TYPE(NewObject);
            effect_voice_5(0x26);
            return;
        }
    }
    DRUM_TIME(o)--;
    move_by_number(0x6D);
}

static void drum_boss(u16 o)
{
    ASSUME(OBJ_STAGE(o) < 8);
    switch (OBJ_STAGE(o)) {
    case 0:                                             /* a round begins */
        OBJ_LAST_Y(o) = OBJ_Y(o);
        OBJ_LAST_X(o) = OBJ_X(o);
        JUMPS_LEFT(o) = JUMPS(o);
        OBJ_STAGE(o)++;
        OBJ_TOUCHES(o) = 0;
        /* fall through */
    case 1:
        DRUM_TIME(o) = 0x11;
        if (COUNT_DOWN(JUMPS_LEFT(o))) {
            OBJ_X(o) = OBJ_LAST_X(o);
            JUMPS_LEFT(o) = 0x13;
            DRUM_TIME(o) = 0;
            OBJ_OWN2(o) = 2;
            OBJ_STAGE(o) = 5;
        } else OBJ_STAGE(o) = 2;
        break;
    case 2:                                             /* over the Kong, then a little down */
        if (--DRUM_TIME(o) == 0) { OBJ_STAGE(o)++; DRUM_TIME(o) = WAIT_ABOVE(o); }
        else if (DRUM_TIME(o) >= 0x10) OBJ_X(o) = OBJ_X(which_kong());
        else OBJ_Y(o) -= 2;
        break;
    case 3:
        if (COUNT_DOWN(DRUM_TIME(o))) { OBJ_STAGE(o)++; OBJ_SPEED_Y(o) = 0xFFFF; }
        break;
    case 4:                                             /* falls; DRUM_TIME is -1 now. Up again after the bounce, to where it was */
        if (OBJ_TOUCHES(o) & 1) {
            if (++DRUM_TIME(o) == 0) {
                set_shaking(0x0400);
                make_touchable(DUST);
                effect_voice_4(0x02);
                effect_voice_5(0x34);
            }
            else if (DRUM_TIME(o) >= 4) OBJ_SPEED_Y(o) = 0;
        }
        if (!negative(OBJ_SPEED_Y(o)) && (u16)(OBJ_Y(o) + 0x3C) < OBJ_LAST_Y(o)) OBJ_SPEED_Y(o) = 0x0800;
        move_by_number(0x70);
        if (OBJ_LAST_Y(o) < OBJ_Y(o)) { OBJ_Y(o) = OBJ_LAST_Y(o); OBJ_STAGE(o) = 1; }
        hurt_on_touch();
        break;
    case 5: drum_opens(); break;
    case 6:                                             /* after the sixth round: falls and breaks */
        if (!(OBJ_TOUCHES(o) & 1)) { move_by_number(0x70); break; }
        set_shaking(0x0400);
        make_touchable(DUST);
        make_without_tiles(0xF98F);
        make_without_tiles(0xF967);
        DRUM_TIME(o) = 0x5A;
        OBJ_STAGE(o)++;
        break;
    case 7:
        if (COUNT_DOWN(DRUM_TIME(o))) OBJ_STATE(o) = 4;         /* BEATEN for the master */
        step_animation();
        break;
    }
}

/* $B6DA07: left from the makers, nothing calls or jumps to it (docs/enemies2.md, "Never reached"): the object falls out of the picture as a beaten enemy does, state 1 as in
 * the types of docs/things.md, where 1 is "falls"; here 1 walks. A beginning of the thrower that was replaced, probably. */
static void unused_fall_out(void)
{
    u16 o = CurObject;
    OBJ_STATE(o) = 1;
    OBJ_CONTACT(o) = 0;
    OBJ_SPEED_Y(o) = 0x0600;
    OBJ_LAYER(o) = 0xF4;
    start_animation(0x10A);
}
NATIVE(0xB6DA07, unused_fall_out, RTL, 0) { ASSUME(IS_OBJECT(CurObject)); unused_fall_out(); }

/* ---- the type ------------------------------------------------------------------------------------------------------------------------- */
static void type_70(void)
{
    u16 o = CurObject;
    /* The state is below 15: $B6D95E jumps through the table $B6D961-$B6D97E by it without a check, and behind the table stands code. A state beyond it leads anywhere: an
     * invented $FFCD went to $B6BD9D, a `plb` whose `phk` was never run, which took a byte of a return address as the data bank (build/handoff/faults.md, B1). So the
     * original has no behaviour there that C could repeat: it depends on what lies on the stack. The states a type $70 gets (docs/enemies2.md, "Who writes the state of a
     * type $70"): its 13 scripts give 0, 5, 7-$E; its own code 1, 3, 4 and one step down (6 to 5); its master 4; the steps of its animations 2, 4, 6. Every one of
     * these writes is a constant, `inc` from 0 or `dec` from 6. */
    TYPE_ROUTINE(o, 15);
    switch (OBJ_STATE(o)) {
    case 0: {
        u16 master = THROWER_MASTER(o) = OBJ_OWN1(o);
        ASSUME(IS_OBJECT(master));
        HOME_X(o) = OBJ_X(master);
        OBJ_STATE(o)++;
        thrower_walks(o, master);                       /* quirk: in this frame moved by the number of the master's game, 2 */
        break;
    }
    case 1: thrower_walks(o, o); break;
    case 2: move_by_number(0x64); step_animation(); remove_if_out(); break;
    case 3: thrower_beaten(o); break;
    case 4: camera_to_kong(); step_animation(); break;  /* a beaten boss; also what the master looks for */
    case 5: beaver_waits(); break;
    case 6: beaver_jumps(o); break;
    case 7: drum_boss(o); break;
    case 8: bee_boss(o); break;
    case 9: bird_boss(o); break;
    case 10: bird_nut(o); break;
    case 11: king_boss(o); break;
    case 12: king_crown(o); break;
    case 13: king_blinks(o); break;
    case 14: king_ball(o); break;
    }
}
NATIVE(0xB6D957, type_70, RTL, 0) { type_70(); }

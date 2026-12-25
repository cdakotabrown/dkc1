/* What the animations of the Kongs and their animals call: the routines between the scripts in bank $BE. docs/objects.md, "Steps" */
#include "objects.h"
#include "player.h"
#include "things.h"
#include "ground.h"
#include "enemies1.h"
#include "enemies2.h"
#include "frames.h"

/* The interpreter calls with X = CurObject; CurKong is set while a Kong's state runs. */
#define HERE ASSUME(cpu.x == CurObject && CurObject && WITH_FIELDS(CurObject) && (CurKong == 0 || CurKong == 2))
/* The routines for each frame, command $84, have two results: the carry (c/objects_anim.c) and X, which $BE80D2 writes the state with. */

#define WITH_FIELDS(o)   ((o) < 0x34 && (o) % 2 == 0)     /* the offset of a slot that has all fields */
#define BONUS_ROOM       0x0020                          /* LevelFlags */
#define ScreenDark       W16(0x051A)                    /* brightness, and in the high byte how it changes */

static bool is_behind(void)  { return OBJ_FLAGS(CurObject) & BEHIND; }
static bool runs(void)       { return KONG_FLAGS(CurKong) & KF_RUN; }
static u16  size_of_speed(void) { return magnitude(OBJ_SPEED_X(CurObject)); }
/* with the carry as `cmp` leaves it */
static bool at_least(u16 a, u16 b) { cpu.c = a >= b; return cpu.c; }
/* It is to go where it does not look; the carry is the highest bit of the attributes. */
static bool looks_away_from(u16 way) { u16 attr = OBJ_ATTR(CurObject); cpu.c = attr >> 15; return (attr << 1 ^ way) & 0x8000; }
static bool goes_the_other_way(void) { return OBJ_WANTED_X(CurObject) && looks_away_from(OBJ_WANTED_X(CurObject)); }
static u16  as_it_looks(u16 object, u16 speed) { return OBJ_ATTR(object) & FLIP_X ? -speed : speed; }
static void set_state(u16 state) { OBJ_STATE(CurObject) = state; }
static void state_with(u16 state, u16 animation) { set_state(state); start_animation_of_kong(animation); }

/* ---- back to standing or running: $BE9C9A, $BE9CA4, $BE9CBC ------------------------------------------------------------- */
static void walks_again(void) { if (!is_behind()) { OBJ_CONTACT(CurObject) = CONTACT_NORMAL; set_state(ST_WALK); } }     /* $BE9F31 */
static void begin_to_walk(void) { KONG_FLAGS(CurKong) &= ~KF_RUN_ON; walks_again(); start_animation_of_kong(1); }
static void begin_to_run(void)  { walks_again(); start_animation_of_kong(2); }
static void go_on(void)         { if (runs()) begin_to_run(); else begin_to_walk(); }
NATIVE(0xBE9F31, walks_again, RTS, 0) { HERE; walks_again(); }
NATIVE(0xBE9CA4, begin_to_walk, RTL, C) { ASSUME(WITH_FIELDS(CurObject) && (CurKong == 0 || CurKong == 2)); begin_to_walk(); }
NATIVE(0xBE9C9A, go_on, RTL, C) { ASSUME(WITH_FIELDS(CurObject) && (CurKong == 0 || CurKong == 2)); go_on(); }

/* ---- for each frame: the one that is played by its speed, the one behind by what the way says ------------------------- */
/* $BE9E99: animations of the one in front in which the one behind stands */
static bool lead_stands(void)
{
    switch (LeadAnim) {
    case 0x01: case 0x06: case 0x0A: case 0x0B: case 0x11: case 0x12: case 0x13: case 0x1E: case 0x1F: case 0x20: return true;
    }
    return false;
}
NATIVE(0xBE9E99, lead_stands, RTS, A | C) { cpu.c = lead_stands(); cpu.a = cpu.c ? 1 : LeadAnim; }

/* $BE9E6F: walking slowly */
static void walk_to_run(void)
{
    if (is_behind()) { if (at_least(3, WayAnim) && WayAnim == 3) start_animation_of_kong(3); return; }
    if (runs() || OBJ_WANTED_X(CurObject) == 0) return;
    if (!at_least(size_of_speed(), 0x0280)) start_animation_of_kong(3);
}
NATIVE(0xBE9E6F, walk_to_run, RTL, X | C) { HERE; walk_to_run(); cpu.x = CurObject; }

static void behind_stops(void)
{
    if (WayAnimWait) { WayAnimWait--; return; }
    if (LeadGroundGap == 0 && lead_stands()) start_animation_of_kong(1);
}
static void walk_to_stand(void)
{
    if (is_behind()) { behind_stops(); return; }
    if (goes_the_other_way()) { start_animation_of_kong(6); return; }
    if (runs() || OBJ_WANTED_X(CurObject) || size_of_speed() >= 0x0080) return;
    walks_again();
    start_animation_of_kong(1);
}
NATIVE(0xBE9EEE, walk_to_stand, RTL, 0) { HERE; walk_to_stand(); }

static void to_run(void)
{
    if (!is_behind()) { if (runs()) start_animation_of_kong(2); return; }
    if (!(KONG_FLAGS(CurKong) & KF_BESIDE) && (WayAnim == 2 || WayAnim == 0x4E)) start_animation_of_kong(2);
}
NATIVE(0xBE9FE5, to_run, RTL, 0) { HERE; to_run(); }

static void run_to_stand(void)
{
    if (is_behind()) {
        if (!(KONG_FLAGS(CurKong) & KF_BESIDE)) behind_stops();
        else if (size_of_speed() < 0x20) start_animation_of_kong(1);
        return;
    }
    if (goes_the_other_way()) { start_animation_of_kong(6); return; }
    u16 speed = size_of_speed();
    if (speed >= 0x30) return;
    W16(0x4C) = speed;
    if (LevelLook == LOOK_ICE && OBJ_WANTED_X(CurObject)) return;
    walks_again();
    start_animation_of_kong(1);
}
NATIVE(0xBEA032, run_to_stand, RTL, 0) { HERE; run_to_stand(); }

/* $BEA596: standing */
static void stand_behind(void)
{
    if (LeadGroundGap) { start_animation_of_kong(3); return; }
    if (GameFlags & GF_CHEER || KONG_FLAGS(CurKong) & KF_BESIDE) return;
    cpu.c = lead_stands();
    if (cpu.c) return;
    switch (WayAnim) {
    case 0x03: case 0x49: start_animation_of_kong(3); return;
    case 0x02: case 0x18: case 0x26: case 0x27: case 0x28: start_animation_of_kong(2); return;
    }
    cpu.c = 0x18 >= WayAnim;
}
static void stand(void)
{
    if (is_behind()) { stand_behind(); return; }
    u16 wanted = OBJ_WANTED_X(CurObject);
    if (wanted == 0) return;
    cpu.c = magnitude(wanted) >= 0x60;
    if (below(magnitude(wanted), 0x60)) return;
    if (goes_the_other_way()) start_animation_of_kong(6);
    else start_animation_of_kong(runs() && size_of_speed() >= 0x0200 ? 2 : 3);
}
NATIVE(0xBEA596, stand_or_go, RTL, X | C) { HERE; stand(); cpu.x = CurObject; }

/* $BE9A71: swaying at an edge */
static void sway(void)
{
    if (is_behind()) { stand(); return; }
    cpu.c = ground_drops_ahead();
    if (!cpu.c) start_animation_of_kong(1);
}
NATIVE(0xBE9A71, sway_at_edge, RTL, X | C) { HERE; sway(); cpu.x = CurObject; }
static void begin_to_sway(void) { if (!is_behind() && ground_drops_ahead()) start_animation_of_kong(0x0A); }
NATIVE(0xBEA518, begin_to_sway, RTL, 0) { HERE; begin_to_sway(); }

/* $BE981C */
static void turn_or_13(void)
{
    if (OBJ_WANTED_X(CurObject)) {
        W16(0x76) = OBJ_WANTED_X(CurObject);
        if (goes_the_other_way()) { begin_to_walk(); return; }
    }
    if (!(OBJ_FLAGS(CurObject) & 1)) start_animation_of_kong(0x13);
}
NATIVE(0xBE981C, turn_or_13, RTL, X | C) { HERE; turn_or_13(); cpu.x = CurObject; }
static void to_13(void) { if (!(OBJ_FLAGS(CurObject) & 1)) start_animation_of_kong(0x13); }
NATIVE(0xBE980D, to_13, RTL, 0) { HERE; to_13(); }

/* $BE9630: in the air, until it lands */
static void land_on_animal(void)                        /* $BEBE56: sits on it again */
{
    u16 animal = KONG_ANIMAL(CurKong);
    ASSUME(A_SLOT(animal) && WITH_FIELDS(animal));
    set_state(OBJ_TYPE(animal) == ENGUARDE ? ST_SWORDFISH : ST_RIDE);
    start_rider_animation(0x1E);
}
NATIVE(0xBEBE56, land_on_animal, RTL, C) { HERE; land_on_animal(); }
NATIVE(0xBECAB0, land_on_animal_when_touching, RTL, X | C) { HERE; if (OBJ_TOUCHES(CurObject) & 0x1001) land_on_animal(); cpu.x = CurObject; }

static void swim_on(void)
{
    OBJ_CONTACT(CurObject) = CONTACT_NORMAL;
    if (KONG_ANIMAL(CurKong)) land_on_animal();
    else state_with(ST_SWIM, 0x60);
}
static void wait_to_land(void)
{
    u16 object = CurObject;
    if (!is_behind()) {
        cpu.c = LevelLook >= LOOK_WATER;
        if (LevelLook == LOOK_WATER) { if (OBJ_TOUCHES(object) & 3) swim_on(); }
        else if (OBJ_TOUCHES(object) & 1) go_on();
        return;
    }
    cpu.c = WayAnim >= 0x17;
    if (WayAnim == 0x17) return;
    u16 where = LevelLook - LOOK_WATER + W16(0x1E0F) + (LevelLook >= LOOK_WATER);
    cpu.c = where >= 0x3F;
    if (where == 0x3F) { state_with(ST_FOLLOW_SWIM, 0x60); return; }
    if (!(KONG_MARKS(CurKong) & 0x0100)) return;
    make_way();
    start_animation_of_kong(1);
}
NATIVE(0xBE9630, wait_to_land, RTL, X | C) { HERE; wait_to_land(); cpu.x = CurObject; }

/* ---- rolling ----------------------------------------------------------------------------------------------------------------- */
static void end_roll(void) { go_on(); ROLL_PHASE(CurKong) = 0; KONG_FLAGS(CurKong) &= ~KF_ROLLS; }
NATIVE(0xBE9206, end_roll, RTL, 0) { HERE; end_roll(); }
NATIVE(0xBE9255, end_roll_2, RTL, 0) { HERE; end_roll(); }
NATIVE(0xBE9245, rolls_no_more, RTL, 0) { HERE; KONG_FLAGS(CurObject - 2) &= ~KF_ROLLS; }
static void stand_at_once(void) { OBJ_SPEED_X(CurObject) = 0; }
NATIVE(0xBE9251, stand_at_once, RTL, 0) { HERE; stand_at_once(); }
/* Y pressed again in the last 20 frames */
static void roll_again(void)
{
    if (!below(FrameCount - KONG_Y_PRESSED(CurKong), 0x14)) return;
    begin_roll(CurKong);
    roll_on(CurObject, CurKong);
}
NATIVE(0xBE926B, roll_again, RTL, 0) { HERE; roll_again(); }
NATIVE(0xBE92B1, sets_roll, RTL, 0) { HERE; set_state(ST_ROLL); }

/* $BE9301: rolls down a slope that a list in the ROM names: height, left, right border; the last one has bit 15 set in the word behind it */
static bool on_listed_slope(void)
{
    u16 list = 0;
    if (LevelLook == 0) switch (LevelNumber) {
    case 0x0D: case 0x1D: case 0x71: case 0x72: case 0x73: case 0x74: case 0x75: list = 0x93AF;
    } else if (LevelLook == 7) switch (LevelNumber) {
    case 0x40: case 0x44: case 0x8F: case 0x90: case 0x91: list = 0x940B; break;
    case 0x41: case 0x45: case 0x92: case 0x93: list = 0x9431;
    }
    if (list == 0) return false;
    u16 object = CurObject, speed = OBJ_SPEED_X(object);
    W16(0x4C) = list;
    if (speed == 0 || !(((u16)(OBJ_GROUND_SHAPE(object) << 8) ^ speed) & 0x8000)) return false;
    for (;; list += 6) {
        if (!below(OBJ_X(object), rom16(0xBE0000 | (list + 2))) && below(OBJ_X(object), rom16(0xBE0000 | (list + 4))))
            return !below(OBJ_Y(object), rom16(0xBE0000 | list));
        if (rom16(0xBE0000 | (list + 6)) & 0x8000) return false;
    }
}
NATIVE(0xBE9301, on_listed_slope, RTS, C) { HERE; ASSUME(cpu.db == 0xBE); cpu.c = on_listed_slope(); }

/* $BE92B8: how the roll goes on */
static void next_of_roll(void)
{
    u16 k = CurKong;
    if (!(OBJ_TOUCHES(CurObject) & 1) || on_listed_slope()) return;
    bool on = ROLL_PHASE(k) == 2 || ROLL_PHASE(k) == 3 || (!(KONG_FLAGS(k) & KF_FAST_ROLL) && KONG_Y_PRESSED(k) == KONG_ROLL_START(k) && KONG_HELD(k) & Y_BUTTON);
    if (!on) OBJ_WANTED_X(CurObject) = 0;
    start_animation_of_kong(on ? 0x1A : 0x19);
}
NATIVE(0xBE92B8, next_of_roll, RTL, 0) { HERE; ASSUME(cpu.db == 0xBE); next_of_roll(); }

/* $BE94AB: rolls into others */
static void roll_against(u16 other)
{
    u16 object = CurObject, k = CurKong;
    OBJ_SPEED_Y(object) = 0x0300;
    u16 speed = (OBJ_SPEED_X(object) ^ OBJ_SPEED_X(other)) & 0x8000 ? 0x0280 : 0x0200;
    OBJ_WANTED_X(object) = OBJ_SPEED_X(object) = -as_it_looks(object, speed);
    OBJ_CONTACT(object) = 0;
    set_state(ST_THROWN_BACK);
    make_quiet(0x884B);
    if (OBJ_CONTACT(other) & 4) { OBJ_MESSAGE(other) = 4; OBJ_SENDER(other) = object; }
    ROLL_PHASE(k) = 0;
    if (below(KONG_PROTECTED(k), 0x10)) KONG_PROTECTED(k) = 0x10;
    KONG_FLAGS(k) &= ~KF_ROLLS;
    start_animation_of_kong(8);
    cpu.x = CurObject;
}
static void roll_into_others(void)
{
    place_picture_box();
    cpu.c = touches_object(2);
    if (!cpu.c) return;
    u16 other = OtherObject;
    cpu.c = other >= 6;
    if (below(other, 6)) return;
    if (OBJ_PROOF(other) & 2) { roll_against(other); return; }
    OBJ_MESSAGE(other) = 1;
    ROLL_PHASE(CurKong) = 2;
    make_quiet(0x884B);
    ObjectsWait = 0xFFFE;                               /* everything stands for two frames */
    original(0xBFFAD1, RTL);                            /* count_beaten_enemy(), area things */
}
NATIVE(0xBE94AB, roll_into_others, RTL, C) { HERE; roll_into_others(); }

/* ---- jumping, falling, being hit ----------------------------------------------------------------------------------------- */
static void rise_with(u16 speed) { OBJ_SPEED_Y(CurObject) = speed; }
static void fall_out_of_barrel(void)
{
    set_state(ST_TOSSED);
    OBJ_WANTED_X(CurObject) = 0;
    KONG_FLAGS(CurKong) &= ~KF_10;
    set_shaking(0x0400);
    rise_with(0x0600);
}
NATIVE(0xBE96D6, thrown_up, RTL, 0) { HERE; fall_out_of_barrel(); }
NATIVE(0xBEB6FF, thrown_up_2, RTL, 0) { HERE; fall_out_of_barrel(); }
NATIVE(0xBE96F7, fall_fast, RTL, 0) { HERE; rise_with(0xFA00); }
NATIVE(0xBEB720, fall_fast_2, RTL, 0) { HERE; rise_with(0xFA00); }
static void bounce_on(void) { if (OnTyre & 1) { KONG_FLAGS(CurKong) &= ~KF_10; go_on(); } }
NATIVE(0xBE973A, bounce_on, RTL, 0) { HERE; bounce_on(); }
NATIVE(0xBE9942, rise_0200, RTL, 0) { HERE; rise_with(0x0200); }
NATIVE(0xBE9949, rise_0500, RTL, 0) { HERE; rise_with(0x0500); }
NATIVE(0xBEAEE8, rise_0200_too, RTL, 0) { HERE; rise_with(0x0200); }
NATIVE(0xBEAEEF, rise_0400, RTL, 0) { HERE; rise_with(0x0400); }
static void jump_with(u16 speed) { rise_with(speed); if (!is_behind()) GameFlags |= GF_JUMPS; }
NATIVE(0xBEA7C5, jump_085a, RTL, 0) { HERE; jump_with(0x085A); }
NATIVE(0xBEA7DA, jump_0700, RTL, 0) { HERE; jump_with(0x0700); }
static void jump_away(void) { OBJ_WANTED_X(CurObject) = 0x0400; jump_with(0x0700); }
NATIVE(0xBEA692, jump_away, RTL, 0) { HERE; jump_away(); }
static void rise_with_sound(u16 speed) { rise_with(speed); effect_voice_6(0x5F); }
NATIVE(0xBEA7EF, rise_0700_with_sound, RTL, 0) { HERE; rise_with_sound(0x0700); }
NATIVE(0xBEA7FD, rise_0700_with_sound_2, RTL, 0) { HERE; rise_with_sound(0x0700); }
NATIVE(0xBEA80B, rise_0800_with_sound, RTL, 0) { HERE; rise_with_sound(0x0800); }
static void rise_when_on_ground(void) { if (OBJ_TOUCHES(CurObject) & 1) rise_with(0x0400); }
NATIVE(0xBEBC68, rise_when_on_ground, RTL, 0) { HERE; rise_when_on_ground(); }
/* $BE9936: the last step of the animations $10 and $78 (hit, thrown back, lying): a life is lost. The step is called like every other one, but lose_life ($80812F, c/frames_kernel.c) begins a
 * new screen with a new stack, and nothing comes back: neither to the script nor to the Kong's state that stepped it. So it is of the kind GO, and all it does is the original's `jsl`:
 * the return address, which nobody uses, and the jump. */
NATIVE(0xBE9936, lose_life_step, GO, 0) { cpu.s -= 3; W8(cpu.s + 3) = 0xBE; W16(cpu.s + 1) = 0x9939; jump_far(0x80812F); }
static void stand_still(void) { u16 o = CurObject; OBJ_WANTED_X(o) = OBJ_SPEED_X(o) = OBJ_PUSH_X(o) = 0; }
NATIVE(0xBE9950, stop_dead, RTL, 0) { HERE; stand_still(); }

/* $BEA78C: the two change places */
static void change_places(void)
{
    reload_kong_colours();
    bool first = ActiveKong == 1;
    OBJ_STATE(2) = first ? ST_SWAP_COME : ST_SWAP_GO;
    OBJ_STATE(4) = first ? ST_SWAP_GO : ST_SWAP_COME;
}
NATIVE(0xBEA799, kongs_change_places, RTS, X | Y) { change_places(); cpu.x = 2; cpu.y = 4; }
static void change_places_flying(void) { change_places(); OBJ_SPEED_Y(2) = OBJ_SPEED_Y(4) = 0x0A00; }
NATIVE(0xBEA78C, change_places_flying, RTL, 0) { change_places_flying(); }

static void run_off(u16 state, u16 animation) { u16 o = CurObject; OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = 0x0400; OBJ_SPEED_Y(o) = 0; state_with(state, animation); }
NATIVE(0xBE9DB9, run_off_hurt, RTL, 0) { HERE; run_off(ST_HURT_RUN, 0x0E); }
NATIVE(0xBE9DD2, swim_off_hurt, RTL, 0) { HERE; run_off(ST_SWIM_HURT_AWAY, 0x0F); }
static void wait_with(u16 bits) { ObjectsWait = bits; }
static void others_wait(void) { wait_with(LevelNumber == 0x30 || LevelNumber == 0x3A || LevelNumber == 0x2F || LevelNumber == 0x39 ? 3 : 1); }
NATIVE(0xBE9D0C, others_wait, RTL, 0) { HERE; others_wait(); }
NATIVE(0xBE9DB2, others_wait_too, RTL, 0) { HERE; wait_with(1); }
NATIVE(0xBE995A, nobody_waits, RTL, 0) { HERE; wait_with(0); }
NATIVE(0xBEBEEE, nobody_waits_too, RTL, 0) { HERE; wait_with(0); }
static void begin_mounting(void) { set_state(ST_MOUNTING); wait_with(1); }
NATIVE(0xBEBEF2, begin_mounting, RTL, 0) { HERE; begin_mounting(); }
static void leave_bonus_room(void) { if (LevelFlags & BONUS_ROOM) { set_state(ST_LEAVE_DARK); wait_with(3); ScreenDark = 0x820F; } }
NATIVE(0xBE9CEE, leave_bonus_room, RTL, 0) { HERE; leave_bonus_room(); }
NATIVE(0xBE993B, sets_dying, RTL, 0) { HERE; set_state(ST_DYING); }

/* ---- songs, the end of a level ---------------------------------------------------------------------------------------------- */
static void begin_song(u16 song) { play_song(song); reg8(0x4200, 0x81); }         /* it has stopped the NMI */
static void song_12(void) { if (OBJ_STATE(CurObject) != ST_WON) begin_song(0x12); }
NATIVE(0xBE8917, song_12, RTL, 0) { HERE; song_12(); }
NATIVE(0xBE8B73, song_19, RTL, 0) { HERE; begin_song(0x19); }
static void song_11(void) { if (!(LevelFlags & BONUS_ROOM)) begin_song(0x11); }
NATIVE(0xBE9839, song_11, RTL, 0) { HERE; song_11(); }
static void end_of_cheer(void)
{
    if (OBJ_STATE(CurObject) == ST_WON) return;
    if (LevelLook == 12 || LevelLook == 13 || LevelFlags & BONUS_ROOM) { set_state(ST_WON_DARK); ScreenDark = 0x820F; return; }
    set_state(ST_WON_NOTHING);
    OBJ_OWN1(CurObject) = 0x60;
    ObjectsWait = 1;
    ASSUME(WITH_FIELDS(LifeCounter) || LifeCounter == 0xFFFF);          /* 0, the slot in which show_lives() has made it, or "asked for" ($80A380) */
    take_life();
}
NATIVE(0xBE8B31, end_of_cheer, RTL, 0) { HERE; end_of_cheer(); }
static void both_go_on(void)
{
    if (GameFlags & GF_TWO_KONGS) { OBJ_STATE(CurObject ^ 6) = ST_FOLLOW; GameFlags &= ~GF_CHEER; }
    go_on();
}
NATIVE(0xBE8B0A, both_go_on, RTL, 0) { HERE; both_go_on(); }

/* ---- swimming: $60 straight, $5C up, $5D down, $5E level, $5F turns ------------------------------------------------------------ */
static void swim_now(void) { state_with(ST_SWIM, 0x60); }
NATIVE(0xBE88FA, swim_now, RTL, 0) { HERE; swim_now(); }
static void swim_turn_end(void) { go_on(); if (is_behind()) set_state(ST_FOLLOW); }
NATIVE(0xBE8CAA, go_on_or_follow, RTL, 0) { HERE; swim_turn_end(); }
static void flip_to_way(void) { if (!is_behind() && goes_the_other_way()) OBJ_ATTR(CurObject) ^= FLIP_X; }
NATIVE(0xBE8CFB, flip_to_way, RTL, X | C) { HERE; flip_to_way(); }
static void when_told_62(void) { u16 o = CurObject; OBJ_SPEED_X(o) = 0; if (OBJ_MESSAGE(o)) { OBJ_MESSAGE(o) = 0; start_animation_of_kong(0x62); } }
NATIVE(0xBE8C82, when_told_62, RTL, X | C) { HERE; when_told_62(); cpu.x = CurObject; }
static void swim_by_height(void)
{
    u16 o = CurObject, up = OBJ_WANTED_Y(o);
    if (is_behind()) return;
    if (up == 0) start_animation_of_kong(0x5E);
    else {
        u16 wanted = up & 0x8000 ? 0x5D : 0x5C;
        if (KONG_ANIM(CurKong) != wanted) start_animation_of_kong(wanted);
    }
}
NATIVE(0xBE8D40, swim_by_height, RTL, 0) { HERE; swim_by_height(); }
static bool swims_backwards(void) { u16 way = OBJ_OWN2(CurObject); return way && looks_away_from(~way); }
static void swim_turn(void) { if (!is_behind() && swims_backwards()) start_animation_of_kong(0x5F); }
NATIVE(0xBE8D72, swim_turn, RTL, X | C) { HERE; swim_turn(); cpu.x = CurObject; }
static void swim_level(void)
{
    if (swims_backwards()) { start_animation_of_kong(0x5F); return; }
    u16 up = OBJ_WANTED_Y(CurObject);
    if (up) start_animation_of_kong(up & 0x8000 ? 0x5D : 0x5C);
}
NATIVE(0xBE8DA9, swim_level, RTL, X | C) { HERE; swim_level(); cpu.x = CurObject; }
static void swim_stop(void) { u16 o = CurObject; OBJ_SPEED_Y(o) = 0; OBJ_WANTED_Y(o) = 0; start_animation_of_kong(0x60); }
NATIVE(0xBEBA1B, swim_stop, RTL, 0) { HERE; swim_stop(); }

/* bubbles out of its mouth: x in the low byte, y in the high one */
NATIVE(0xBE8CF4, bubbles_ee12, RTL, 0) { HERE; blow_bubbles(0xEE12); }
NATIVE(0xBE9598, bubbles_de04, RTL, 0) { HERE; if (LevelLook == LOOK_WATER && LevelNumber != 0xA6) blow_bubbles(0xDE04); }

/* ---- barrels: KONG_CARRIES ------------------------------------------------------------------------------------------------------ */
static u16 carried(void) { u16 barrel = KONG_CARRIES(CurKong); ASSUME(WITH_FIELDS(barrel)); return barrel; }
static void hands_free(void) { KONG_CARRIES(CurKong) = 0; ROLL_PHASE(CurKong) = 0; }
NATIVE(0xBE8E8A, sets_take_or_throw, RTL, 0) { HERE; set_state(ST_TAKE_OR_THROW); }
NATIVE(0xBE8E91, sets_carry, RTL, 0) { HERE; set_state(ST_CARRY); }
static void tell_barrel(u16 what) { if (carried()) OBJ_MESSAGE(carried()) = what; }
NATIVE(0xBE8E98, barrel_taken, RTL, 0) { HERE; tell_barrel(4); }
static void put_barrel_down(void) { set_state(ST_WALK); tell_barrel(0x10); hands_free(); }
NATIVE(0xBE8EEC, put_barrel_down, RTL, 0) { HERE; put_barrel_down(); }
static void throw_barrel(void)
{
    u16 barrel = carried();
    set_state(ST_WALK);
    if (barrel) {
        OBJ_MESSAGE(barrel) = 8;
        OBJ_SPEED_X(barrel)  = as_it_looks(barrel, 0x1000);
        OBJ_WANTED_X(barrel) = as_it_looks(barrel, 0x0380);
        OBJ_SPEED_Y(barrel) = 0xFF00;
        OBJ_TOUCHES(barrel) = 0;
        put_barrel_ahead(barrel, CurKong);       /* area enemies2: it asks for the ground at the Kong's place */
    }
    hands_free();
}
/* For the checks: the barrel is put down through the ground's routine, which jumps through the level's pointer $1B0F; with an invented one the original runs anything (assume_level_map: one of the 14 maps of $818C66). */
NATIVE(0xBE8EA7, throw_barrel, RTL, 0) { HERE; assume_level_map(); throw_barrel(); }
NATIVE(0xBE8FA9, walk_with_1, RTL, 0) { HERE; state_with(ST_WALK, 1); }
NATIVE(0xBE90C1, carry_with_48, RTL, 0) { HERE; state_with(ST_CARRY, 0x48); }
static void carry_nothing(void) { ROLL_PHASE(CurKong) = 0; go_on(); }
static void carry_standing(void)
{
    if (is_behind()) return;
    if (KONG_CARRIES(CurKong) == 0) carry_nothing();
    else if (OBJ_WANTED_X(CurObject)) start_animation_of_kong(0x49);
}
NATIVE(0xBE9134, carry_standing, RTL, X | C) { HERE; carry_standing(); cpu.x = CurObject; }
static void carry_walking(void)
{
    if (is_behind()) return;
    if (KONG_CARRIES(CurKong) == 0) go_on();
    else if (goes_the_other_way()) start_animation_of_kong(0x4C);
}
NATIVE(0xBE91B7, carry_walking, RTL, X | C) { HERE; carry_walking(); cpu.x = CurObject; }
static void carry_slowly(void) { if (!is_behind() && size_of_speed() < 0x30) start_animation_of_kong(0x48); }
NATIVE(0xBE91DE, carry_slowly, RTL, 0) { HERE; carry_slowly(); }

/* ---- ducking and crawling: $55 up, $57 lies, $58 turns, $5A crawls --------------------------------------------------------------- */
static void duck_until_released(void) { if (!(KONG_HELD(CurKong) & DOWN)) start_animation_of_kong(0x55); }
NATIVE(0xBEABD2, duck_until_released, RTL, X | C) { HERE; duck_until_released(); cpu.x = CurObject; }
static void crawl_turn(void)
{
    if (!is_behind()) { if (goes_the_other_way()) start_animation_of_kong(0x58); return; }
    switch (WayAnim) {
    case 0x57: case 0x5A: case 0x56: case 0x58: cpu.c = 1; return;
    }
    start_animation_of_kong(1);
}
NATIVE(0xBEAC3D, crawl_turn, RTL, X | C) { HERE; crawl_turn(); cpu.x = CurObject; }
static void crawl_slowly(void)
{
    if (is_behind()) return;
    if (goes_the_other_way()) start_animation_of_kong(0x58);
    else if (size_of_speed() < 0x30) start_animation_of_kong(0x57);
}
NATIVE(0xBEAC7C, crawl_slowly, RTL, 0) { HERE; crawl_slowly(); }
static void lie(void)
{
    u16 wanted = OBJ_WANTED_X(CurObject);
    if (is_behind() || wanted == 0) return;
    cpu.c = magnitude(wanted) >= 0x60;
    if (below(magnitude(wanted), 0x60)) return;
    start_animation_of_kong(goes_the_other_way() ? 0x58 : 0x5A);
}
NATIVE(0xBEACB7, lie, RTL, X | C) { HERE; lie(); cpu.x = CurObject; }

/* ---- certain moments of others ------------------------------------------------------------------------------------------------------- */
static void state_0_with_speed(void) { OBJ_ANIM_SPEED(CurObject) = 0x0100; if (!is_behind()) set_state(ST_WALK); }
NATIVE(0xBEA719, walks_at_normal_speed, RTL, 0) { HERE; state_0_with_speed(); }
NATIVE(0xBEB22B, walks_at_normal_speed_2, RTL, 0) { HERE; state_0_with_speed(); }
NATIVE(0xBEA728, run_when_landed, RTL, 0) { HERE; if (!is_behind() && runs()) begin_to_run(); }
static void sound_of_landing(void) { if ((OBJ_TOUCHES(CurObject) & 0x1011) == 1) effect_voice_5(CurObject == 2 ? 0x64 : 0x33); }
NATIVE(0xBEA73B, sound_of_landing, RTL, 0) { HERE; sound_of_landing(); }
static void faster_on_ground(void) { u16 o = CurObject; if (OBJ_GROUND_GAP(o) == 0) { OBJ_ANIM_SPEED(o) = 0x0400; OBJ_ANIM_TIME(o) = 0; } }
NATIVE(0xBEA759, faster_on_ground, RTL, X | C) { HERE; faster_on_ground(); }
NATIVE(0xBEA769, slide_when_steep, RTL, 0) { HERE; if (!below(OBJ_GROUND_SHAPE(CurObject) & 7, SlopeLimit)) start_animation_of_kong(0x15); }
static void go_on_from_landing(void) { if (is_behind()) start_animation_of_kong(1); else go_on(); }
NATIVE(0xBEA77C, go_on_from_landing, RTL, 0) { HERE; go_on_from_landing(); }
/* Also called at $BE967E behind MakeWay, which leaves another X (seen: $20 with CurObject 4); the routine does not read X. */
NATIVE(0xBEA8CB, kong_goes_to_01, RTL, 0) { ASSUME(CurObject && WITH_FIELDS(CurObject) && (CurKong == 0 || CurKong == 2)); start_animation_of_kong(0x01); }
NATIVE(0xBE97CD, kong_goes_to_12, RTL, 0) { HERE; start_animation_of_kong(0x12); }
NATIVE(0xBE998B, kong_goes_to_0b, RTL, 0) { HERE; start_animation_of_kong(0x0B); }
NATIVE(0xBEB4F3, kong_goes_to_0b_too, RTL, 0) { HERE; start_animation_of_kong(0x0B); }
NATIVE(0xBEACE9, kong_goes_to_57, RTL, 0) { HERE; start_animation_of_kong(0x57); }
NATIVE(0xBE8DEF, kong_goes_to_5e, RTL, 0) { HERE; start_animation_of_kong(0x5E); }
NATIVE(0xBE9E63, run_on_no_more, RTL, 0) { HERE; KONG_FLAGS(CurKong) &= ~KF_RUN_ON; }
NATIVE(0xBEB23A, roll_phase_4, RTL, 0) { HERE; ROLL_PHASE(CurKong) = 4; }
NATIVE(0xBEB243, roll_phase_0, RTL, 0) { HERE; ROLL_PHASE(CurKong) = 0; }

/* $BEA0E8, $BEA0EF, $BEA104: slaps the ground */
NATIVE(0xBEA0E8, shake_0400, RTL, 0) { HERE; set_shaking(0x0400); }
static void slap(u16 hand) { place_numbered_box(0x13); defeat_what_it_touches(hand); }
static void first_slap(void) { W16(0x13775) = 0; slap(2); }
NATIVE(0xBEA0EF, first_slap, RTL, 0) { HERE; first_slap(); }
NATIVE(0xBEA104, next_slap, RTL, 0) { HERE; slap(1); }

NATIVE(0xBEAEA1, make_85ed, RTL, 0) { HERE; make_touchable(0x85ED); }
static void make_two_868b(void) { make_quiet_without_tiles(0x868B); make_quiet_without_tiles(0x869F); }
NATIVE(0xBEAEF6, make_two_868b, RTL, 0) { HERE; make_two_868b(); }
static void float_to_middle(void)
{
    u16 o = CurObject;
    if (is_behind()) return;
    OBJ_SPEED_X(o) = OBJ_SPEED_Y(o) = OBJ_WANTED_X(o) = 0;
    set_state(ST_FLOAT);
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~FLIP_X) | ((OBJ_X(o) - CameraX) & 0x80 ? FLIP_X : 0);
}
NATIVE(0xBEAEA9, float_to_middle, RTL, 0) { HERE; float_to_middle(); }
static void leap_forward(void) { u16 o = CurObject; OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = as_it_looks(o, 0x0300); rise_with(0x0200); }
NATIVE(0xBEAED6, leap_forward, RTL, 0) { HERE; leap_forward(); }

/* ---- riding ------------------------------------------------------------------------------------------------------------------------- */
NATIVE(0xBEBB00, animal_goes_to_1b, RTL, 0) { HERE; start_ridden_animation(0x1B); }
NATIVE(0xBEBB07, animal_goes_to_1c, RTL, 0) { HERE; start_ridden_animation(0x1C); }
NATIVE(0xBEBB0E, animal_goes_to_1d, RTL, 0) { HERE; start_ridden_animation(0x1D); }
NATIVE(0xBEBC9E, animal_goes_to_5b, RTL, 0) { HERE; start_ridden_animation(0x5B); }
NATIVE(0xBEBB66, rider_goes_to_3f, RTL, 0) { HERE; start_rider_animation(0x3F); }
static void ride_standing(void)
{
    if (is_behind()) return;
    if (OBJ_WANTED_X(CurObject) == 0) {
        cpu.c = size_of_speed() >= 0xE0;
        if (below(size_of_speed(), 0xE0)) return;
    }
    start_rider_animation(0x26);
}
NATIVE(0xBEBB15, ride_standing, RTL, X | C) { HERE; ride_standing(); cpu.x = CurObject; }
static void ride_slowly(void) { if (!is_behind() && size_of_speed() < 0x30) start_rider_animation(0x1E); }
NATIVE(0xBEBE25, ride_slowly, RTL, 0) { HERE; ride_slowly(); }

/* $BEBD9A: dust at full speed, every fourth frame; $4C.. stay as they are */
static void dust_of_rambi(void)    { if (W16(0x76) == 0x0380 && (FrameCount & 3) == 0) make_quiet_without_tiles(FrameCount & 4 ? 0x8663 : 0x8677); }
static void dust_of_expresso(void) { if (W16(0x76) == 0x0400 && (FrameCount & 3) == 0) make_quiet_without_tiles(0x8663); }
NATIVE(0xBEBDEA, dust_of_rambi, RTS, 0) { dust_of_rambi(); }
NATIVE(0xBEBE0F, dust_of_expresso, RTS, 0) { dust_of_expresso(); }
static void ride_running(void)
{
    u16 o = CurObject, wanted = OBJ_WANTED_X(o);
    if (wanted == 0) return;
    if (wanted == OBJ_SPEED_X(o)) {
        W16(0x76) = magnitude(wanted);
        ASSUME(WITH_FIELDS(KONG_ANIMAL(CurKong)));
        switch (OBJ_TYPE(KONG_ANIMAL(CurKong))) {
        case RAMBI:    dust_of_rambi(); break;
        case EXPRESSO: dust_of_expresso(); break;
        }
    }
    if (goes_the_other_way()) start_rider_animation(0x2A);
}
NATIVE(0xBEBD9A, ride_running, RTL, X | C) { HERE; ride_running(); cpu.x = CurObject; }

/* Enguarde */
NATIVE(0xBEBBFF, sets_swordfish, RTL, 0) { HERE; set_state(ST_SWORDFISH); }
static void protect_a_little(void) { if (below(KONG_PROTECTED(CurKong), 0x10)) KONG_PROTECTED(CurKong) = 0x10; }
NATIVE(0xBEBC06, protect_a_little, RTL, 0) { HERE; protect_a_little(); }
static void begin_thrust(void)
{
    u16 o = CurObject;
    set_state(ST_THRUST);
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = as_it_looks(o, 0x0400);
    effect_voice_6(0x57);
}
NATIVE(0xBEBC17, begin_thrust, RTL, 0) { HERE; begin_thrust(); }
static void set_way_0400(void) { OBJ_WANTED_X(CurObject) = as_it_looks(CurObject, 0x0400); }
NATIVE(0xBEB966, set_way_0400, RTL, 0) { ASSUME(cpu.x == CurObject && WITH_FIELDS(CurObject)); set_way_0400(); }
NATIVE(0xBEC34D, set_way_0400_2, RTL, 0) { ASSUME(cpu.x == CurObject && WITH_FIELDS(CurObject)); set_way_0400(); }
NATIVE(0xBEC864, set_way_0400_3, RTL, 0) { ASSUME(cpu.x == CurObject && WITH_FIELDS(CurObject)); set_way_0400(); }

/* $BEBCA6: rides against others */
static void ride_into_others(void)
{
    place_numbered_box(5);
    cpu.c = touches_object(0x22);
    if (!cpu.c) return;
    u16 o = CurObject, other = OtherObject;
    cpu.c = other >= 6;
    if (below(other, 6)) return;
    cpu.c = other >= KONG_ANIMAL(CurKong);
    if (other == KONG_ANIMAL(CurKong)) return;
    OBJ_SPEED_Y(o) = OBJ_TYPE(other) == 0x14 ? 0 : 0x0600;
    OBJ_MESSAGE(other) = 1;
    OBJ_SENDER(other) = o;
    OBJ_SPEED_X(other) = OBJ_WANTED_X(other) = 2 * OBJ_SPEED_X(o);
    make_quiet(0x884B);
    effect_voice_6(0x34);
}
NATIVE(0xBEBCA6, ride_into_others, RTL, C) { HERE; ride_into_others(); }
NATIVE(0xBEC18A, shake_and_make_two, RTL, 0) { HERE; set_shaking(0x0200); make_quiet_without_tiles(0x86B3); make_quiet_without_tiles(0x86CB); }
NATIVE(0xBEC1A0, sets_ride, RTL, 0) { HERE; set_state(ST_RIDE); }

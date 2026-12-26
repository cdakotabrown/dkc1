/* Barrels that can be carried, thrown and ridden: types $22-$24, $26, $27, and what flies about when they burst ($35), the glow on a DK
 * barrel ($2B), things hidden in the ground ($2C). docs/things.md, "Barrels" */
#include "things.h"
#include "player.h"
#include "levelrun.h"
#include "player_ext.h"
#include "things_ext.h"

enum { STEEL_KEG = 0x22, BARREL = 0x23, VASE = 0x24, DK_BARREL = 0x26, TNT_BARREL = 0x27 };    /* OBJ_TYPE. $25 lies in bank $B6 */
enum { LIES, HELD, FLIES, RIDDEN, BURNS, ASLEEP, HELD_BEFORE, DROPS, HELD_BY_ENEMY, PUT_BACK }; /* OBJ_STATE */
enum { DEFEATED = 1, BUMPED = 4, LET_GO = 8, TAKEN = 0x10, HIT_BY_THROWN = 0x20, THROWN_UP = 0x40, LOST = 0x80 };        /* OBJ_MESSAGE */
enum { BY_ENEMY = 0x8000 };             /* OBJ_FLAGS: thrown by an enemy, or lost: hits the Kong instead, and does not come back */
enum { CARRIED_ANIM = 0xD7, LIES_ANIM = 0xD1, ROLLS_ANIM = 0xDD };      /* of type $22; the others' follow */

static bool is_kong(u16 o) { return o == 2 || o == 4; }
static void check_barrel(void) { ASSUME(IS_OBJECT(CurObject)); }
static u16 half(u16 v) { return (u16)((s16)v >> 1); }

/* ---- with the one who holds it ------------------------------------------------------------------------------------------- */
void stay_with_owner(void)
{
    u16 o = CurObject, owner = OBJ_OWN1(o);
    ASSUME(IS_OBJECT(o) && IS_OBJECT(owner));           /* OBJ_OWN1: the slot of a Kong or an enemy */
    OBJ_X(o) = OBJ_ATTR(o) & FLIP_X ? OBJ_X(owner) - OBJ_OWN2(o) : OBJ_X(owner) + OBJ_OWN2(o);
    OBJ_Y(o) = OBJ_Y(owner) + OBJ_OWN3(o);
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~(FLIP_X | FLIP_Y)) | (OBJ_ATTR(owner) & (FLIP_X | FLIP_Y));
}
NATIVE(0xBFCD54, stay_with_owner, RTS, X | Y) { stay_with_owner(); cpu.x = CurObject; cpu.y = OBJ_OWN1(CurObject); }
NATIVE(0xBFC944, stay_with_rider, RTS, 0) { stay_with_owner(); }                /* the same once more, for the animals */

static void empty_hands(void)
{
    u16 kong = OBJ_OWN1(CurObject);
    ASSUME(is_kong(kong));                              /* only Kongs set the states HELD and HELD_BEFORE */
    KONG_CARRIES(kong - 2) = 0;
}

/* ---- messages ------------------------------------------------------------------------------------------------------------- */
static void drop(void)
{
    u16 o = CurObject;
    OBJ_OWN5(o) = 0;
    OBJ_STATE(o) = DROPS;
    OBJ_CONTACT(o) = 0;
    start_animation_from_type_22(ROLLS_ANIM);
}
/* $BFCD8F: nobody holds it */
static bool take_message_free(void)
{
    u16 o = CurObject, message = OBJ_MESSAGE(o);
    check_barrel();
    if (message == 0) return false;
    OBJ_MESSAGE(o) = 0;
    if (message != TAKEN) {
        if (OBJ_TYPE(o) == DK_BARREL && OBJ_STATE(o) == FLIES) return false;
        drop();
        return true;
    }
    OBJ_STATE(o) = HELD;
    OBJ_CONTACT(o) &= ~0x0050;
    OBJ_OWN4(o) = 0xFFFF;
    OBJ_SPEED_Y(o) = 0;
    start_animation_from_type_22(CARRIED_ANIM);
    return true;
}
NATIVE(0xBFCD8F, take_message_free, RTS, C) { cpu.c = take_message_free(); }

static void put_down(void)
{
    u16 o = CurObject;
    stay_with_owner();
    OBJ_TOUCHES(o) = OBJ_TOUCHES(OBJ_OWN1(o));
    u16 ground = ground_at_object(o);
    if (negative(ground) || (ground != OBJ_Y(o) && !below(ground, OBJ_Y(o)))) {         /* it would be in a wall: where its owner stands */
        OBJ_OWN2(o) = OBJ_OWN3(o) = 0;
        stay_with_owner();
        OBJ_TOUCHES(o) = OBJ_TOUCHES(OBJ_OWN1(o));
    }
    OBJ_STATE(o) = LIES;
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = 0;
    OBJ_SPEED_Y(o) = 0;
    if (OBJ_TYPE(o) == TNT_BARREL) { OBJ_STATE(o) = BURNS; OBJ_OWN4(o) = 0x50; }
    OBJ_LAYER(o) = OBJ_TYPE(o) == DK_BARREL ? 0xC9 : 0xC8;
    OBJ_CONTACT(o) = 0x10;
    OBJ_ATTR(o) &= ~FLIP_X;
    start_animation_from_type_22(LIES_ANIM);
}
static void thrown(void)
{
    u16 o = CurObject;
    if (below(OBJ_OWN1(o), 5)) {
        OBJ_OWN2(o) = 0;
        stay_with_owner();
        OBJ_OWN5(o) = 0x10;                             /* frames until it can be touched by all */
    } else {
        OBJ_FLAGS(o) |= BY_ENEMY;
        OBJ_OWN5(o) = 0;
    }
    OBJ_STATE(o) = FLIES;
    OBJ_CONTACT(o) = 0x20;
    if (OBJ_TYPE(o) == DK_BARREL) GameFlags |= GF_CHANGE;
    start_animation_from_type_22(ROLLS_ANIM);
}
/* $BFCDEB: somebody holds it */
static bool take_message_held(void)
{
    u16 o = CurObject, message = OBJ_MESSAGE(o);
    check_barrel();
    if (message == 0) return false;
    OBJ_MESSAGE(o) = 0;
    switch (message) {
    case TAKEN: put_down(); break;
    case LET_GO: thrown(); break;
    case BUMPED:                                        /* the Kong holds it before himself */
        OBJ_CONTACT(o) = 0;
        OBJ_STATE(o) = HELD_BEFORE;
        stay_with_owner();
        break;
    default: OBJ_FLAGS(o) |= BY_ENEMY; drop(); break;
    }
    return true;
}
NATIVE(0xBFCDEB, take_message_held, RTS, C) { cpu.c = take_message_held(); }

/* ---- bursting --------------------------------------------------------------------------------------------------------------- */
static void two_splinters(void) { check_barrel(); make_quiet(0x8A7B); make_quiet(0x8A8F); }
NATIVE(0xBFD311, two_splinters, RTS, 0) { two_splinters(); }
void make_splinters(void) { check_barrel(); make_quiet(0x8985); make_quiet(0x8A53); make_quiet(0x8A67); two_splinters(); }
NATIVE(0xBFD2FC, make_splinters, RTS, 0) { make_splinters(); }
NATIVE(0xBFD2F8, make_splinters_far, RTL, 0) { make_splinters(); }

/* $BFCABF: the Kong flies from CurObject to the other one in an arc of $20 frames (state SWAP_ARC) */
static void begin_arc(void)
{
    u16 o = CurObject, k = CurKong, other = NewObject = o ^ 6;
    ASSUME(is_kong(o) && k == o - 2);
    KONG_GOAL_X(k) = OBJ_X(o);
    KONG_GOAL_Y(k) = OBJ_Y(o);
    KONG_MARKS(k) = 0;
    OBJ_SPEED_X(o) = OBJ_SPEED_Y(o) = 0;
    OBJ_OWN1(o) = 0x20;
    OBJ_WANTED_X(o) = OBJ_X(other) - OBJ_X(o);
    OBJ_WANTED_Y(o) = OBJ_Y(other) - OBJ_Y(o);
    OBJ_OWN3(o) = OBJ_OWN2(o) = 0x0600;
    OBJ_OWN4(o) = OBJ_X(other);
    OBJ_OWN5(o) = OBJ_Y(other);
}
NATIVE(0xBFCABF, begin_arc, RTS, 0) { begin_arc(); }

/* $BFCA43: out of a DK barrel comes the second Kong, if there is none */
static void free_second_kong(void)
{
    u16 o = CurObject;
    check_barrel();
    GameFlags &= ~GF_CHANGE;
    if (GameFlags & GF_TWO_KONGS || ActiveKong == 0) return;
    ASSUME(ActiveKong < 3);                             /* 1 or 2 from the start of a game on, changed with ^ 3 */
    u16 kong = NewObject = 2 * ActiveKong ^ 6;
    OBJ_X(kong) = OBJ_X(o);
    OBJ_Y(kong) = OBJ_Y(o);
    OBJ_CONTACT(kong) = CONTACT_NORMAL;
    OBJ_STATE(kong) = ST_SWAP_ARC;
    OBJ_TOUCHES(kong) = 0;
    GameFlags |= GF_TWO_KONGS;
    CurObject = kong;
    CurKong = kong - 2;
    start_animation_of_kong(0x17);
    begin_arc();
    CurObject = o;
    ObjectsWait = 9;                                    /* all others stand until it has landed */
    effect_voice_6(which_kong() == 2 ? 0x3E : 0x3F);  /* the voice of the one who is freed, probably */
}
NATIVE(0xBFCA43, free_second_kong, RTS, 0) { free_second_kong(); }

static void explode(void)
{
    remove_object();
    set_shaking(0x0500);
    two_splinters();
    make_without_tiles(0x8BF3);                         /* two type $35, one to each side */
    make_without_tiles(0x8BCB);
}
static void burst(void)
{
    u16 type = OBJ_TYPE(CurObject);
    if (type == TNT_BARREL) { explode(); return; }
    if (type == DK_BARREL) { mark_collected(); free_second_kong(); }
    remove_object();
    make_splinters();
    effect_voice_5(0x14);
}

/* ---- what it hits ------------------------------------------------------------------------------------------------------------ */
static bool can_be_hit(void) { return !below(OtherObject, 6); }         /* not the Kongs */
bool hit_enemies(u16 box)
{
    u16 o = CurObject;
    check_barrel();
    place_numbered_box(box);
    if (!touches_object(OBJ_TYPE(o) == TNT_BARREL ? 0x0221 : 0x0021) || !can_be_hit()) return false;
    u16 enemy = OtherObject;
    OBJ_MESSAGE(enemy) = HIT_BY_THROWN;
    OBJ_SENDER(enemy) = o;
    OBJ_SPEED_X(enemy) = negative(OBJ_SPEED_X(o)) ? 0x0400 : -0x0400;
    OBJ_WANTED_X(enemy) = half(OBJ_SPEED_X(enemy));
    make_quiet(0x884B);
    return true;
}
NATIVE(0xBFD32C, hit_enemies, RTS, C) { cpu.c = hit_enemies(cpu.a); }
NATIVE(0xBFD320, hit_enemies_far, RTL, C) { cpu.c = hit_enemies(cpu.a); }
enum { ALL_AROUND = 0x0A, JUST_THROWN = 0x0D, ITSELF = 3, TOP = 4 };    /* numbered boxes */
NATIVE(0xBFD324, hit_enemies_13, RTS, C) { cpu.c = hit_enemies(JUST_THROWN); }
NATIVE(0xBFD329, hit_enemies_3, RTS, C) { cpu.c = hit_enemies(ITSELF); }

/* $BFD386 */
static bool hit_kong(void)
{
    place_numbered_box(ITSELF);
    if (!touches_played_kong(0x0021)) return false;
    OBJ_MESSAGE(OtherObject) = HIT_BY_THROWN;
    make_quiet(0x884B);
    return true;
}
NATIVE(0xBFD386, hit_kong, RTS, C) { cpu.c = hit_kong(); }

/* ---- flying and rolling ------------------------------------------------------------------------------------------------------- */
/* $BFD3B8, $BFD3D0: in this frame, and not in the last one */
static bool new_wall(void) { u16 touches = OBJ_TOUCHES(CurObject); return (touches & 2) && !(touches & 0x0200); }
NATIVE(0xBFD3B8, new_wall, RTS, X | C) { check_barrel(); cpu.c = new_wall(); cpu.x = CurObject; }
bool has_landed(void) { return (OBJ_TOUCHES(CurObject) & 0x0101) == 1; }
NATIVE(0xBFD3D0, has_landed, RTS, X | C) { check_barrel(); cpu.c = has_landed(); cpu.x = CurObject; }

static void sound_of_steel(void) { if (OBJ_TYPE(CurObject) == STEEL_KEG) effect_voice_5(2); }

/* $BFD23C */
static bool turn_at_new_wall(void)
{
    u16 o = CurObject;
    check_barrel();
    if (!new_wall()) return false;
    OBJ_ATTR(o) ^= FLIP_X;
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = OBJ_ATTR(o) & FLIP_X ? -0x0380 : 0x0380;
    sound_of_steel();
    return true;
}
NATIVE(0xBFD23C, turn_at_new_wall, RTS, X | C) { cpu.c = turn_at_new_wall(); cpu.x = CurObject; }

/* half as fast up again as it came down */
static bool bounce(u16 speed)
{
    W16(0x0076) = speed;
    if (!has_landed() || below(-speed, 0x0100)) return false;
    OBJ_SPEED_Y(CurObject) = (u16)-speed >> 1;
    sound_of_steel();
    return true;
}
static void move_on_slope(void) { take_touches(); move_with_ground(); slope_pushes(); step_animation(); }
/* $BFCF96 */
static void fall_and_roll(void) { check_barrel(); fall(CurObject); approach_x_smooth(); move_on_slope(); }
NATIVE(0xBFCF96, fall_and_roll, RTL, 0) { fall_and_roll(); }
/* $BFD263 */
static bool roll_and_bounce(void) { check_barrel(); u16 speed = OBJ_SPEED_Y(CurObject); fall_and_roll(); return bounce(speed); }
NATIVE(0xBFD263, roll_and_bounce, RTS, X | C) { cpu.c = roll_and_bounce(); cpu.x = CurObject; }
/* $BFD29A: with a Kong on it: heavier, and it does not jump over edges */
static void roll_ridden(void)
{
    u16 o = CurObject, speed = OBJ_SPEED_Y(o);
    check_barrel();
    if ((OBJ_TOUCHES(o) & 0x0101) == 0x0100) OBJ_SPEED_Y(o) = 0;
    u16 faster = OBJ_SPEED_Y(o) - 0x50;
    OBJ_SPEED_Y(o) = negative(faster) && faster < 0xF800 ? 0xF800 : faster;
    approach_x(2, o);
    move_on_slope();
    bounce(speed);
}

/* ---- a Kong on the steel keg --------------------------------------------------------------------------------------------------- */
/* $BFD20E: it goes where the keg goes */
static void carry_rider(void)
{
    u16 o = CurObject, kong = OtherObject;
    ASSUME(IS_OBJECT(o) && is_kong(kong));
    OBJ_ATTR(kong) = (OBJ_ATTR(kong) & ~FLIP_X) | (OBJ_ATTR(o) & FLIP_X);
    OBJ_Y(kong) = OBJ_Y(o) + 0x10;
    OBJ_TOUCHES(kong) = OBJ_TOUCHES(o);
    OBJ_WANTED_X(kong) = OBJ_WANTED_X(o);
    OBJ_SPEED_X(kong) = OBJ_SPEED_X(o);
}

/* $BFD108: the voice of the Kong who has got onto the keg: slot 2 is the first Kong's */
static void cheer_on_keg(u16 kong) { effect_voice_6(kong == 2 ? 0x3F : 0x3E); }
NATIVE(0xBFD108, cheer_on_keg, RTS, 0) { cheer_on_keg(cpu.y); }

static bool kong_comes_from_above(void)
{
    place_numbered_box(TOP);
    if (!touches_played_kong(0x0040)) return false;
    ASSUME(is_kong(OtherObject));
    return negative(OBJ_SPEED_Y(OtherObject)) && KONG_ANIMAL(OtherObject - 2) == 0;
}
static void let_kong_jump_on(void)
{
    u16 o = CurObject;
    if (OBJ_FLAGS(o) & BY_ENEMY || !kong_comes_from_above() || OBJ_TYPE(o) != STEEL_KEG) return;
    u16 kong = OtherObject;
    if (below(OBJ_Y(kong) - OBJ_Y(o), 4)) return;
    OBJ_MESSAGE(kong) = THROWN_UP;
    OBJ_X(kong) = OBJ_ATTR(o) & FLIP_X ? OBJ_X(o) + 8 : OBJ_X(o) - 8;
    carry_rider();
    OBJ_STATE(o) = RIDDEN;
    cheer_on_keg(kong);
}

/* ---- the states ------------------------------------------------------------------------------------------------------------------ */
static void animate_and_go_back(void)
{
    step_animation();
    if (!(OBJ_FLAGS(CurObject) & BY_ENEMY)) put_back_if_far_out();
}
static void lie(void)
{
    if (!take_message_free()) { fall(CurObject); approach_x_smooth(); take_touches(); move_with_ground(); slope_pushes(); }
    animate_and_go_back();
}
/* A Kong holds it. When that hits an enemy it bursts; the steel keg only falls out of the hands. */
static void held(u16 box)
{
    u16 o = CurObject;
    if (take_message_held()) { step_animation(); return; }
    stay_with_owner();
    if (!hit_enemies(box)) { step_animation(); return; }
    if (OBJ_TYPE(o) != STEEL_KEG) { empty_hands(); burst(); return; }
    OBJ_CONTACT(o) = 0;
    empty_hands();
    OBJ_SPEED_Y(o) = 0x0500;
    OBJ_SPEED_X(o) = OBJ_WANTED_X(o) = 0;               /* quirk: just before, it takes the enemy's speed, turned round, and does not use it */
    OBJ_STATE(o) = DROPS;
}
static bool bursts_easily(void) { u16 type = OBJ_TYPE(CurObject); return type == VASE || type == DK_BARREL || type == TNT_BARREL; }
static void burst_all_around(void) { hit_enemies(ALL_AROUND); burst(); }
static void fly(void)
{
    u16 o = CurObject;
    if (!negative(OBJ_OWN5(o)) && --OBJ_OWN5(o) == 0) OBJ_CONTACT(o) = 0x30;
    if (take_message_free()) { animate_and_go_back(); return; }
    if (roll_and_bounce() && bursts_easily()) { burst_all_around(); return; }
    if (turn_at_new_wall() && OBJ_TYPE(o) != STEEL_KEG) { burst_all_around(); return; }
    bool hit = OBJ_FLAGS(o) & BY_ENEMY ? hit_kong() : hit_enemies(negative(OBJ_OWN5(o)) ? ITSELF : JUST_THROWN);
    if (hit && bursts_easily()) { burst(); return; }                    /* barrels ($23) and kegs roll on */
    let_kong_jump_on();
    if (OBJ_FLAGS(o) & BY_ENEMY) remove_if_left_or_above_or_below();
    else if (OBJ_TYPE(o) != DK_BARREL) remove_if_far_out();
    else if (out_of_picture()) burst_all_around();                      /* the second Kong must not get lost */
}
static void ridden(void)
{
    if (take_message_free()) { animate_and_go_back(); return; }
    if (kong_comes_from_above()) carry_rider();
    else OBJ_STATE(CurObject) = FLIES;
    roll_ridden();
    turn_at_new_wall();
    hit_enemies(ITSELF);
}
/* A TNT barrel that was put down: OBJ_OWN4 frames; at the end it trembles */
static void burn(void)
{
    u16 o = CurObject;
    if (take_message_free()) { animate_and_go_back(); return; }
    u16 left = OBJ_OWN4(o) - 1;
    if (negative(left)) { explode(); return; }
    OBJ_OWN4(o) = left;
    if (left == 0x30) OBJ_SPEED_X(o) = 0x0300;
    else if (below(left, 0x30)) OBJ_SPEED_X(o) = -OBJ_SPEED_X(o);
    take_touches(); move_with_ground(); slope_pushes();
    animate_and_go_back();
}
static void burst_when_touched(void)
{
    place_picture_box();
    if (touches_played_kong(0x0041)) burst_all_around();
    else animate_and_go_back();
}
static void drop_out(void)
{
    fall(CurObject);
    approach_x_smooth();
    step_both();
    step_animation();
    remove_if_out();
}
/* in the hand of an enemy of type $50, whose OBJ_OWN1 is this object */
static void held_by_enemy(void)
{
    u16 o = CurObject;
    if (take_message_held()) { step_animation(); return; }
    u16 owner = OBJ_OWN1(o);
    ASSUME(IS_OBJECT(owner));                           /* the enemy that took it wrote its own slot there */
    if (OBJ_OWN1(owner) != o || OBJ_TYPE(owner) != 0x50) { remove_object(); return; }
    stay_with_owner();
    place_picture_box();
    if (touches_played_kong(1)) strike_kong();
}

/* $BFD198, $BFD1DD: two entries of the table $BFCF17 that are also compared by themselves, entered as the table does it */
NATIVE(0xBFD198, barrel_held_before, RTL, 0) { check_barrel(); held(JUST_THROWN); }
NATIVE(0xBFD1DD, barrel_held_by_enemy, RTL, 0) { check_barrel(); held_by_enemy(); }

/* $BFCF0C */
static void run_barrel(void)
{
    u16 o = CurObject;
    check_barrel();
    ASSUME(OBJ_STATE(o) < 10);                          /* the table at $BFCF17 ends with the routine of the last state */
    switch (OBJ_STATE(o)) {
    case PUT_BACK:                                      /* nobody was found who sets it */
        OBJ_CONTACT(o) = 0x10;
        OBJ_STATE(o) = LIES;
        OBJ_WANTED_X(o) = 0;                            /* fall through */
    case LIES: lie(); return;
    case HELD: held(ITSELF); return;
    case FLIES: fly(); return;
    case RIDDEN: ridden(); return;
    case BURNS: burn(); return;
    case ASLEEP: burst_when_touched(); return;
    case HELD_BEFORE: held(JUST_THROWN); return;
    case DROPS: drop_out(); return;
    case HELD_BY_ENEMY: held_by_enemy(); return;
    }
}
NATIVE(0xBFCF0C, run_barrel, RTL, 0) { run_barrel(); }

/* ---- type $2B: over a DK barrel (OBJ_OWN1) as long as nobody has touched that ---------------------------------------------------------- */
static void run_glow(void)
{
    u16 o = CurObject, barrel = OBJ_OWN1(o);
    ASSUME(IS_OBJECT(o) && IS_OBJECT(barrel));
    if (OBJ_TYPE(barrel) != DK_BARREL || negative(OBJ_OWN4(barrel))) { remove_object(); return; }
    OBJ_X(o) = OBJ_X(barrel);
    OBJ_Y(o) = OBJ_Y(barrel);
    step_animation();
}
NATIVE(0xBFCA1B, run_glow, RTL, 0) { run_glow(); }

/* ---- type $35: the blast of a TNT barrel wanders sideways and leaves OBJ_OWN3 puffs, one every OBJ_OWN5 frames -------------------------- */
static void throw_out_of_picture(u16 enemy)             /* $BFE37A: to the side with more room; always out of the middle */
{
    ASSUME(IS_OBJECT(enemy));
    u16 across = OBJ_X(enemy) - CameraX;
    bool right_half = !negative(across) && !below(across, 0x80);
    u16 speed = random_16() & 0xFF;
    OBJ_SPEED_X(enemy) = speed + (right_half ? 0xFC00 : 0x0300);
}
NATIVE(0xBFE37A, throw_out_of_picture, RTS, 0) { throw_out_of_picture(cpu.x); }
static void blast_enemies(void)                         /* $BFE34E */
{
    place_numbered_box(0x0B);
    if (!touches_object(0x0021) || !can_be_hit()) return;
    OBJ_MESSAGE(OtherObject) = HIT_BY_THROWN;
    throw_out_of_picture(OtherObject);
    make_quiet(0x884B);
}
NATIVE(0xBFE34E, blast_enemies, RTS, 0) { check_barrel(); blast_enemies(); }

static void make_puff(void)
{
    u16 o = CurObject;
    if (!make_quiet(0x8B83)) return;
    cpu.db = 0xBF;
    u16 turn = OBJ_OWN2(o) = (OBJ_OWN2(o) + 1) & 7, puff = NewObject;
    u16 right = rom16(0xBFE32E + 4 * turn), up = rom16(0xBFE330 + 4 * turn);            /* 8 places around */
    OBJ_X(puff) += right;
    OBJ_Y(puff) += up;
    OBJ_ATTR(puff) = (OBJ_ATTR(puff) & ~(FLIP_X | FLIP_Y)) | (negative(right) ? FLIP_X : 0) | (negative(up) ? FLIP_Y : 0);
    if (OBJ_OWN3(o) & 1) OBJ_SPEED_Y(puff) >>= 1;
    OBJ_SPEED_X(puff) = half(OBJ_SPEED_X(o));
    effect_voice_5(0x14);
}
static void run_blast(void)
{
    u16 o = CurObject;
    check_barrel();
    step_both();
    if (negative(--OBJ_OWN4(o)) && OBJ_OWN3(o)) blast_enemies();
    if (!negative(--OBJ_OWN1(o))) return;
    if (negative(--OBJ_OWN3(o))) { clear_slot(); return; }
    OBJ_OWN1(o) = OBJ_OWN5(o);
    make_puff();
}
NATIVE(0xBFE296, run_blast, RTL, 0) { run_blast(); }

/* ---- type $2C: hidden in the ground. OBJ_OWN1: what ---------------------------------------------------------------------------------------- */
/* $BFE1C7: comes out when somebody lands on it from $A0 pixels above (HighestY); bananas also when Kong 1 slaps the ground */
static void feel_knocks(void)
{
    u16 o = CurObject;
    check_barrel();
    bool slapped = OBJ_OWN1(o) == 0 && which_kong() == 2 && OBJ_ANIM_NUMBER(2) == 0x67;
    u16 height = HighestY - OBJ_Y(o);
    OBJ_CONTACT(o) = slapped || (!negative(height) && !below(height, 0x00A0));
}
NATIVE(0xBFE1C7, feel_knocks, RTS, 0) { feel_knocks(); }

/* $BFE233 */
static void let_out_hidden(void)
{
    enum { WHAT = 0xBFE265, WHAT_WORDS = 22 };          /* scripts of bank $B5; the routine of type $2D follows */
    u16 o = CurObject;
    check_barrel();
    OBJ_MESSAGE(o) = 0;
    set_shaking(0x0400);
    ASSUME(OBJ_OWN1(o) < WHAT_WORDS);                   /* the scripts of type $2C give 0-$14 */
    u16 twice = what_is_hidden(2 * OBJ_OWN1(o));
    make_touchable(rom16(WHAT + twice));
    OBJ_OWN1(NewObject) = OBJ_OWN1(o);                  /* quirk: also when there was no room; then slot 0 is written */
    make_quiet(0x8985);
}
NATIVE(0xBFE233, let_out_hidden, RTS, 0) { let_out_hidden(); }
static void two_clods(void) { make_quiet(0x8B59); make_quiet(0x8B6F); }
static void open_hidden(void)                           /* $BFE212 */
{
    mark_collected();
    remove_object();
    bool seen = OBJ_PICTURE(CurObject);
    let_out_hidden();
    if (seen) two_clods();
}
NATIVE(0xBFE212, open_hidden, RTS, 0) { check_barrel(); open_hidden(); }

/* $BFE189 */
static void run_hidden(void)
{
    u16 o = CurObject;
    check_barrel();
    ASSUME(OBJ_STATE(o) < 3);                           /* table $BFE193 */
    if (OBJ_STATE(o) == 2) { remove_if_out(); return; }
    if (OBJ_MESSAGE(o) == 0) { feel_knocks(); put_back_if_far_out(); return; }
    if (OBJ_STATE(o) == 0) { open_hidden(); return; }
    let_out_hidden();                                   /* state 1: no script sets it */
    two_clods();
    mark_collected();
    remove_object();
    OBJ_STATE(CurObject)++;
}
NATIVE(0xBFE189, run_hidden, RTL, 0) { run_hidden(); }

/* ---- type $2D, $BFE291: nothing but going back into the list when it is out of the picture. No script has this type (docs/things.md, "Not reached") ---- */
static void run_waiting(void) { check_barrel(); put_back_if_out(); }
NATIVE(0xBFE291, run_waiting, RTL, 0) { run_waiting(); }

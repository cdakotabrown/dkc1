/* What other areas call in the upper half of bank $B6. docs/enemies2.md */
#include "enemies2_own.h"

/* $B6C3C5: the fire in a drum burns and goes out by a list of times: OBJ_OWN2 is the place in the list, OBJ_OWN3 the frames left (0: for ever).
 * A negative word is followed by the place where the list goes on. */
#define A_LIST(at) ((at) >= 0x8000 && (at) < 0xFFF0)    /* in this bank's ROM: the scripts of type $28 give the first place, the lists the others */
bool step_flame_list(void)
{
    u16 o = CurObject;
    if (OBJ_OWN3(o) == 0 || --OBJ_OWN3(o) != 0) return false;
    u16 at = OBJ_OWN2(o);
    ASSUME(A_LIST(at));
    if (word(at) & 0x8000) at = word(at + 2);
    ASSUME(A_LIST(at));
    OBJ_OWN3(o) = word(at);
    OBJ_OWN2(o) = at + 2;
    return true;
}
NATIVE(0xB6C3C5, step_flame_list, RTL, X | C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = step_flame_list(); cpu.x = CurObject; }

/* $B6FCBA */
void stop_camera(void)
{
    CamLeftmost = CamRightmost = CameraX;
    ObjectsWait = 1;
}
NATIVE(0xB6FCBA, stop_camera, RTL, 0) { stop_camera(); }

enum { GAPS = 0x9367, GAP_RECORDS = 4 };            /* the table ends where the next routine begins; the scripts of the ropes have the numbers 0-4 */
/* $B6FCE4: heights: above the first, up to the second */
static bool in_range(u16 range, u16 y) { return below(word(range), y) && !below(word(range + 2), y); }
NATIVE(0xB6FCE4, in_range, RTS, C | X | Y) { ASSUME(IS_OBJECT(cpu.y) && cpu.x < 8 * GAP_RECORDS); cpu.c = in_range(GAPS + cpu.x, OBJ_Y(cpu.y)); }

/* $B6FCCA: a rope may have two gaps, where a Kong does not get hold of it: record OBJ_OWN6 of the table $B69367, 8 bytes each, from 1 on */
bool in_gap_of_rope(u16 rope, u16 kong, bool otherwise)
{
    if (OBJ_OWN6(rope) == 0) return otherwise;
    ASSUME(OBJ_OWN6(rope) <= GAP_RECORDS);
    u16 gaps = GAPS + (OBJ_OWN6(rope) - 1) * 8;
    return in_range(gaps, OBJ_Y(kong)) || in_range(gaps + 4, OBJ_Y(kong));
}
NATIVE(0xB6FCCA, in_gap_of_rope, RTL, Y | C) { ASSUME(IS_OBJECT(cpu.x) && IS_OBJECT(cpu.y)); cpu.c = in_gap_of_rope(cpu.x, cpu.y, cpu.c); }

/* $B6FD5B: would the object, dy pixels higher, be inside of the ground? $76 stays dy for the caller */
static bool inside_ground(u16 o, u16 dy)
{
    u16 kept = OBJ_Y(o), y = kept + dy;
    W16(0x76) = dy;
    W16(0x78) = OBJ_Y(o) = y;
    u16 ground = W16(0x4C) = ground_below_object(o);
    OBJ_Y(o) = kept;
    return !negative(ground) && !below(ground, y) && !(GroundShape & 0x40);
}
NATIVE(0xB6FD5B, inside_ground, RTS, C | X) { u16 o = cpu.x; ASSUME(IS_OBJECT(o)); assume_level_map(); cpu.c = inside_ground(o, cpu.a); cpu.x = o; }

/* $B6FCFA: a barrel leaves the hands of a Kong: it begins at the Kong's x, and where that is inside of the ceiling, below it. */
void put_barrel_ahead(u16 barrel, u16 k)
{
    enum { NEAR = -32, FAR = -64 };                     /* how far down it looks for a ceiling, and for the end of one */
    if (k != 0) return;                                 /* the smaller Kong holds it in front, not over the head */
    OBJ_X(barrel) = OBJ_X(k + 2);                       /* the original asks which way the Kong looks and does the same for both */
    s16 dy = 0;
    if (!inside_ground(barrel, 0)) {
        do if (--dy == NEAR) return; while (!inside_ground(barrel, dy));
    }
    do {
        if (--dy == FAR) { W16(0x76) = 0; break; }      /* no end: it stays where it is */
    } while (inside_ground(barrel, dy));
    OBJ_OWN3(barrel) += W16(0x76);
    OBJ_Y(barrel) += W16(0x76);
}
NATIVE(0xB6FCFA, put_barrel_ahead, RTL, 0) { ASSUME(IS_OBJECT(cpu.x) && cpu.y < 4 && !(cpu.y & 1)); assume_level_map(); put_barrel_ahead(cpu.x, cpu.y); }

/* $B6FD8A: a barrel begins to move (OBJ_OWN3 bit 1): the second Kong shall not be more than 8 places of the way behind */
void shorten_way(void)
{
    if (!(OBJ_OWN3(CurObject) & 2)) return;
    if (((WayWrite - WayRead) & 0x3F) >= 0x10) WayRead = WayWrite - 0x10;       /* quirk: may become negative; who reads it takes the low 6 bits */
}
NATIVE(0xB6FD8A, shorten_way, RTL, 0) { ASSUME(IS_OBJECT(CurObject)); shorten_way(); }

/* $B6F4A0: for another object than the one whose turn it is */
enum { ROLLED_UP = 0x17 };
static void animate_kong_fast(u16 kong, u16 number)
{
    u16 current = CurObject;
    W16(0x4C) = number;
    CurObject = kong;
    CurKong = kong - 2;
    start_animation_of_kong(number);
    OBJ_ANIM_SPEED(CurObject) = 0x0200;
    CurObject = current;
}
NATIVE(0xB6F4A0, animate_kong_fast, RTS, 0) { ASSUME(IS_KONG(cpu.x)); animate_kong_fast(cpu.x, cpu.a); }

/* $B6F42C: the Kong flies out of a barrel or a wall. OBJ_LAST_X of the one who shoots: frames without gravity (high byte) and until the pad counts again (low), probably */
void shoot_kong(void)
{
    u16 o = CurObject, kong = which_kong();
    CurKong = kong - 2;
    OBJ_STATE(kong) = ST_START_SHOT;
    OBJ_TOUCHES(kong) = 0;
    OBJ_OWN2(kong) = OBJ_LAST_X(o) & 0xFF;
    OBJ_OWN1(kong) = OBJ_LAST_X(o) >> 8;
    OBJ_SPEED_X(kong) = OBJ_WANTED_X(kong) = OBJ_SPEED_X(o);
    OBJ_SPEED_Y(kong) = OBJ_SPEED_Y(o);
    OBJ_OWN3(kong) = 4;
    u16 animal = KONG_ANIMAL(CurKong);
    if (animal) OBJ_ANIM_SPEED(animal) = 0x0100;
    else animate_kong_fast(kong, ROLLED_UP);
    if (GameFlags & GF_TWO_KONGS) {
        kong = which_kong() ^ 6;                        /* the other one: 2 <-> 4 */
        OBJ_STATE(kong) = ST_FOLLOW;
        OBJ_TOUCHES(kong) = 0;
        animate_kong_fast(kong, ROLLED_UP);
    }
}
static void assume_kong_flies(void) { ASSUME(ActiveKong < 3 && IS_OBJECT(CurObject) && IS_OBJECT(KONG_ANIMAL(0)) && IS_OBJECT(KONG_ANIMAL(2))); }
NATIVE(0xB6F42C, shoot_kong, RTS, 0) { assume_kong_flies(); shoot_kong(); }
NATIVE(0xB6F428, shoot_kong_far, RTL, 0) { assume_kong_flies(); shoot_kong(); }

/* Whose turn it is: every object's routine, once per frame, by its type. docs/dispatch.md (a), docs/objects.md "A frame" */
#include "objects.h"
#include "ground.h"


/* $BF817C: for each type its routine in bank $BF and a word about it */
enum { TYPE_TABLE = 0xBF817C, TYPES = 121, KONG_STATES = 87, ABSENT = 0x0C };
#define OF_VALUE   0x003F       /* when tiles run out the object with the lowest goes; $30: never */
#define KEEPS_ON   0x0080       /* runs on with ObjectsWait bit 3 */
static u16 type_word(u16 type) { ASSUME(type < TYPES); return rom16(TYPE_TABLE + 4 * type + 2); }

static u16 slot_of_played_kong(void) { ASSUME(ActiveKong < 3); original(0x809BAA, RTL); return cpu.y; }        /* area levelrun */

/* ObjectsWait, bits: who runs */
#define WAIT_FEW     0x0002     /* only the Kongs and a few types */
#define WAIT_OTHERS  0x0008     /* all of a type that KEEPS_ON, but not the played Kong */
#define WAIT_ALL     0x0010     /* only type $45 and the played Kong */

/* For the checks: ActiveKong is written with 0, 1 and 2 or turned round between 1 and 2; $B89406 brings back a kept copy. All 13 places looked at. */
static void assume_level(void) { ASSUME(ActiveKong < 3); assume_level_map(); }

/* In the mine cart ($BF9821) no animation runs: the cart draws who sits in it, and counts pictures 0-14 in OBJ_ANIM_PLACE ($B69F99, $B6A132-$B6A17E). The number stays
 * there in the states that follow, until an animation is started. That is harmless in the states whose routine does not step the animation as it stands; these 20 of the
 * 87 are such (each routine followed in the listing to $BE80E1 and $BE80D2). In all others OBJ_ANIM_PLACE is a place in a script. For ASSUMEs. */
static bool counts_in_cart(u16 kong)
{
    switch (OBJ_STATE(kong)) {
    case 0x0C: case 0x0E: case 0x1B: case 0x1F: case 0x24: case 0x29: case 0x2E: case 0x33: case 0x35: case 0x3B:
    case 0x3C: case 0x3E: case 0x3F: case 0x47: case 0x4E: case 0x4F: case 0x50: case 0x51: case 0x53: case 0x56:
        return OBJ_ANIM_PLACE(kong) <= 14;
    }
    return false;
}

/* Most routines ask for the ground; for the checks its map has to be one that a level can have (assume_level_map).
 * $BF8176, $BF808C: X = 4 * type in the routine; the object is CurObject */
static void call_routine_of_type_with(u16 type, u16 a)
{
    ASSUME(type < TYPES);
    ASSUME((type != 1 && type != 2) || OBJ_STATE(CurObject) < KONG_STATES);       /* the Kongs jump through $BF84CA by their state; the table ends at $BF8578 */
    ASSUME((type != 1 && type != 2) || OBJ_STATE(CurObject) == ABSENT || counts_in_cart(CurObject) || animation_possible(CurObject));       /* a Kong that comes gets one at $808540-$808639 */
    cpu.x = 4 * type;
    cpu.a = a;
    cpu.c = 0;                                  /* some of the routines add without clearing it */
    original(0xBF0000 | rom16(TYPE_TABLE + 4 * type), RTL);
}
static void call_routine_of_type(u16 type) { ASSUME(type < TYPES); call_routine_of_type_with(type, 4 * type); }
NATIVE(0xBF8176, call_routine_of_type, RTL, 0) { ASSUME(A_SLOT(CurObject)); assume_level(); call_routine_of_type(cpu.a); }
NATIVE(0xBF808C, call_routine_of_type_2, RTL, 0) { ASSUME(A_SLOT(CurObject)); assume_level(); call_routine_of_type(cpu.a); }

/* The loop goes on behind CurObject as the routine leaves it. */
static u16 run_object(u16 object) { CurObject = object; call_routine_of_type(OBJ_TYPE(object)); return CurObject; }

/* $BF815E */
static void run_small_objects(void)
{
    for (u16 object = 0x34; object < 0x74; object += 2) if (OBJ_TYPE(object)) object = run_object(object);
}
NATIVE(0xBF815E, run_small_objects, RTL, C) { run_small_objects(); cpu.c = 1; }

static bool may_run(u16 object, u16 type, u16 wait, u16 played)
{
    if (!(wait & (WAIT_FEW | WAIT_OTHERS | WAIT_ALL))) return true;
    if (!(wait & (WAIT_OTHERS | WAIT_ALL)))
        return object < 6 || type == 0x31 || type == 0x17 || (type == 0x26 && OBJ_STATE(object) != 0 && OBJ_STATE(object) != 5);
    return object == played || type == 0x45;    /* WAIT_ALL; WAIT_OTHERS is the loop of its own below */
}

/* $BF80C6, ObjectsWait bit 3: all but the played Kong whose type KEEPS_ON. This loop names each object in CurObject before it asks, and enters the routine with the
 * table's word from the odd address $BF817D in A (the others: 4 * type). */
static void run_those_that_keep_on(u16 played)
{
    for (u16 object = 2; object < 0x34; object += 2) {
        u16 type = OBJ_TYPE(object);
        if (type == 0 || object == played) continue;
        CurObject = object;
        ASSUME(type < TYPES);
        if (type_word(type) & KEEPS_ON) call_routine_of_type_with(type, rom16(TYPE_TABLE + 4 * type + 1));
        object = CurObject;
    }
}

/* $BF8000: once per frame */
void run_objects(void)
{
    W16(0x1AFB) = W16(0x1AFB) << 8;             /* the low byte is new in each frame, the high one is the last frame's; probably what a Kong touches */
    W16(0x0579) &= ~0x1000;
    set_make_range();
    run_small_objects();
    u16 wait = ObjectsWait;
    if (wait & 0x8000) { ObjectsWait++; cpu.c = 1; return; }       /* everything stands for some frames */
    u16 played = 0;
    if (wait & (WAIT_OTHERS | WAIT_ALL)) W16(0x1923) = played = slot_of_played_kong();
    if (wait & WAIT_OTHERS) run_those_that_keep_on(played);
    else for (u16 object = 2; object < 0x34; object += 2)
        if (OBJ_TYPE(object) && may_run(object, OBJ_TYPE(object), wait, played)) object = run_object(object);
    cpu.c = ShowOnly >= 2;
    if (ShowOnly == 2) ShowOnly = 1;
    original(0xBFC392, RTS);                    /* area player */
}
NATIVE(0xBF8000, run_objects, RTL, C) { assume_level(); run_objects(); }        /* $80C3ED adds the carry to the place the camera goes to */

/* $BF80F5: the object that can be missed most gives back what it holds */
static void make_room(void)
{
    enum { NEVER = 0x30 };
    u16 least = 0x7F, who = 0;
    for (u16 object = 6; object < 0x34; object += 2) {
        if (OBJ_TYPE(object) == 0) continue;
        W16(0x50) = object;
        ASSUME(OBJ_TYPE(object) < TYPES);
        u16 value = type_word(OBJ_TYPE(object)) & OF_VALUE;
        if (value < least) { least = value; who = object; }
    }
    W16(0x4C) = least;
    W16(0x4E) = who;
    if (who == 0 || least == NEVER) return;
    u16 current = CurObject;
    CurObject = who;
    remove_object();
    CurObject = current;
}

/* $BF8151: after this one lot of tiles is free, if that can be */
void make_room_for_tiles(void) { if (!tiles_left()) make_room(); }
NATIVE(0xBF8151, make_room_for_tiles, RTS, 0) { make_room_for_tiles(); }
NATIVE(0xBF814D, make_room_for_tiles_far, RTL, 0) { make_room_for_tiles(); }

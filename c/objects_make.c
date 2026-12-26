/* Making an object: a slot, and a script of bank $B5 that fills its fields. docs/objects.md, "Scripts that make objects" */
#include "objects.h"
#include "loader.h"
#include "ground.h"
#include "things.h"

#define FrameCounter   W16(0x002A)

static u16 script16(u16 place) { ASSUME(place >= 0x8000); return rom16(0xB50000 | place); }

/* replace the bits of `mask` in the attributes of the new object */
static void set_attr(u16 mask, u16 bits) { OBJ_ATTR(NewObject) = (OBJ_ATTR(NewObject) & ~mask) | (bits & mask); }
enum { PALETTE_BITS = 0x0E00, PRIORITY = 0x3000, FLIPS = FLIP_X | FLIP_Y };

/* a distance as the maker looks: mirrored when that is */
static u16 mirrored(u16 distance, u16 flip) { ASSUME(A_SLOT(CurObject)); return OBJ_ATTR(CurObject) & flip ? -distance : distance; }

/* ---- command $95: what the scripts call. It has set nothing that they could rely on but NewObject. ------------------- */
static void take_palette(u16 palette) { set_attr(PALETTE_BITS, use_palette(palette)); }
NATIVE(0xB58461, take_palette, RTS, 0) { ASSUME(A_SLOT(NewObject)); take_palette(cpu.a); }

/* $B58401: the one the object in slot 4 has, the second Kong */
static void take_palette_of_slot_4(void) { take_palette(PALETTE_LOADED(OBJ_ATTR(4) >> 8 & 0xE)); }
NATIVE(0xB58401, take_palette_of_slot_4, RTS, 0) { ASSUME(A_SLOT(NewObject)); take_palette_of_slot_4(); }

NATIVE(0xB5841F, set_light_switch_near, RTS, 0) { set_light_switch(); }

/* $B58436: four palettes: by the level, and by bit 8 of $0579 */
static void take_palette_by_level_1(void)
{
    bool other = W16(0x0579) & 0x0100;
    switch (LevelNumber) {
    case 0x31: case 0x3C: case 0x82: case 0x83: case 0xCD: take_palette(other ? 0x8D0A : 0x8CEC); return;
    }
    take_palette(other ? 0x8CCE : 0x8CB0);
}
NATIVE(0xB58436, take_palette_by_level_1, RTS, 0) { ASSUME(A_SLOT(NewObject)); take_palette_by_level_1(); }

/* $B58474, $B58494 */
static bool level_36_or_like_it(void) { return LevelNumber == 0x36 || LevelNumber == 0x3D || LevelNumber == 0x84 || LevelNumber == 0x85; }
static void take_palette_by_level_2(void) { take_palette(level_36_or_like_it() ? 0x890E : 0x88F0); }
NATIVE(0xB58474, take_palette_by_level_2, RTS, 0) { ASSUME(A_SLOT(NewObject)); take_palette_by_level_2(); }
static void take_palette_by_level_3(void) { take_palette(level_36_or_like_it() ? 0x883C : 0x881E); }
NATIVE(0xB58494, take_palette_by_level_3, RTS, 0) { ASSUME(A_SLOT(NewObject)); take_palette_by_level_3(); }

/* $B584B4: remembers its place and begins somewhere in the picture, flying up and away from the middle */
static void fly_in(void)
{
    u16 object = NewObject;
    OBJ_OWN1(object) = OBJ_X(object);
    OBJ_OWN2(object) = OBJ_Y(object);
    OBJ_OWN3(object) = ScreenBottom - CameraY;
    u16 across = random_16() & 0xFF;
    OBJ_X(object) = CameraX + across;
    OBJ_SPEED_X(object) = 4 * (s8)across;
    OBJ_SPEED_Y(object) = random_16() | 0xFE00;
}
NATIVE(0xB584B4, fly_in, RTS, 0) { ASSUME(A_SLOT(NewObject)); fly_in(); }

/* $B584F5, $B5854C: another picture and other colours in some looks */
static void look_as(u16 animation, u16 palette) { start_animation_of_new(animation); take_palette(palette); }
static void look_as_the_level_1(void)
{
    switch (LevelLook) {
    case 7:  look_as(0x132, 0x8E90); return;
    case 8:  look_as(0x133, 0x8D46); return;
    case 9:  look_as(0x135, 0x8EEA); return;
    case 11: look_as(0x134, 0x8ECC); return;
    }
    look_as(0x12A, 0x8226);
}
NATIVE(0xB584F5, look_as_the_level_1, RTS, 0) { ASSUME(A_SLOT(NewObject)); look_as_the_level_1(); }
static void look_as_the_level_2(void)
{
    if (LevelLook == 8) look_as(0x147, 0x8D46);
    else look_as(0x144, 0x88D2);
}
NATIVE(0xB5854C, look_as_the_level_2, RTS, 0) { ASSUME(A_SLOT(NewObject)); look_as_the_level_2(); }

static void call_named(u16 routine)
{
    switch (routine) {
    case 0x8401: take_palette_of_slot_4(); return;
    case 0x841F: set_light_switch(); return;
    case 0x8436: take_palette_by_level_1(); return;
    case 0x8474: take_palette_by_level_2(); return;
    case 0x8494: take_palette_by_level_3(); return;
    case 0x84B4: fly_in(); return;
    case 0x84F5: look_as_the_level_1(); return;
    case 0x854C: look_as_the_level_2(); return;
    }
    ASSUME(!"no script names another");
}

/* ---- the larger commands ------------------------------------------------------------------------------------- */
/* $8F: at this distance from its maker, one layer above, and looking the same way */
static void put_beside_maker(u16 right, u16 up)
{
    u16 object = NewObject, maker = CurObject;
    OBJ_X(object) = OBJ_X(maker) + mirrored(right, FLIP_X);
    OBJ_Y(object) = OBJ_Y(maker) + mirrored(up, FLIP_Y);
    OBJ_LAYER(object) = OBJ_LAYER(maker) + 1;
    OBJ_OWNER(object) = OBJ_OWNER(maker);
    OBJ_FRAC_X(object) = OBJ_FRAC_X(maker);
    OBJ_FRAC_Y(object) = OBJ_FRAC_Y(maker);
    set_attr(0xFE00, OBJ_ATTR(maker));
}

/* $92: for the small ones, whose place is that in the picture, in 256ths */
static void put_beside_maker_small(u16 right, u16 up)
{
    u16 x = OBJ_X(CurObject) + mirrored(right, FLIP_X) - CameraX;
    u16 y = ScreenBottom - (u16)(OBJ_Y(CurObject) + mirrored(up, FLIP_Y)) - CameraY;
    OBJ_X(NewObject) = (u16)(x << 8) | x >> 8;
    OBJ_Y(NewObject) = (u16)(y << 8) | y >> 8;
    set_attr(0xFE00, OBJ_ATTR(CurObject));
}

/* $94: a type whose objects share their tiles. The first one gets a lot, and its picture is queued. False: no room; the slot stays free, for the type is only set here. */
static bool share_tiles(u16 type, u16 picture, u16 size_and_bank)
{
    for (u16 other = 2; other < 0x34; other += 2)
        if (OBJ_TYPE(other) == type) {
            OBJ_ATTR(NewObject) = OBJ_ATTR(other) & 0xFFE0;
            OBJ_TYPE(NewObject) = type;
            return true;
        }
    ASSUME(UploadUsed < 0x8000 && UploadUsed % 8 == 0);         /* all who write it add 8 or 16, or clear it */
    if (UploadUsed >= 8) return false;                  /* one entry at most in this frame */
    if (!take_tiles(NewObject)) return false;
    u16 entry = UPLOAD_QUEUE + UploadUsed;
    W16(entry + 4) = picture;
    W16(entry + 6) = 0x8000 | (size_and_bank & 0xFF);
    W16(entry)     = (size_and_bank & 0xFF00) >> 3;     /* bytes: 32 for each tile */
    W16(entry + 2) = (OBJ_ATTR(NewObject) & 0x01FF) << 4;
    UploadUsed += 8;
    OBJ_TYPE(NewObject) = type;
    return true;
}

/* $8D ($B581A3): the new object is a Kong: the animation for the first or the second one. No script has it. */
static void kong_animation_of_new(u16 object, u16 animation)
{
    u16 maker = CurObject, kong = CurKong;
    CurObject = object;
    CurKong = object - 2;
    start_animation_of_kong(animation);
    CurKong = kong;
    CurObject = maker;
}

/* ---- the interpreter ----------------------------------------------------------------------------------------- */
/* $B5806E: a word below $8000 is a field, and its value follows; from there on the high byte is a command. False: given up. */
static bool run_object_script(u16 place)
{
    /* The original keeps the object in X while it writes fields, and reads NewObject anew only in a command. A field's address plus the object can be $86, NewObject itself
     * (no script of the game does that; a script entered one byte off does): the fields behind it still go to the old object, up to the next command. */
    u16 object = NewObject;
    for (;; place += 4) {
        cpu.db = 0xB5;
        u16 word = script16(place), operand = script16(place + 2);
        if (word < 0x8000) { ASSUME(word + object < 0x2000); W16(word + object) = operand; continue; }
        object = NewObject;
        /* The commands write the object's fields as `sta a:field,x` with DB = $B5: with an X that is no slot ($891E after a field at $87, in a script entered a byte off)
         * that is ROM or other memory. NewObject is a slot from the ways in, and no script of the game was seen to write it (a real call that did would be reported here). */
        ASSUME(A_SLOT(object));
        switch (word >> 8) {
        case 0x80: case 0x83: cpu.y = place; cpu.x = 2 * (word >> 8 & 0x7F); return true;
        case 0x81: start_animation_of_new(operand); break;
        case 0x82: run_object_script(operand); break;                   /* another script in between */
        case 0x84: set_attr(FLIPS, 0);          place -= 2; break;
        case 0x85: set_attr(FLIPS, FLIP_X);     place -= 2; break;
        case 0x86: set_attr(FLIPS, FLIP_Y);     break;                  /* quirk: this one skips a word more than the others. No script uses it. */
        case 0x87: set_attr(FLIPS, FLIPS);      place -= 2; break;
        case 0x88: take_palette(operand); break;
        case 0x89: set_attr(PRIORITY, 0x0000);  place -= 2; break;
        case 0x8A: set_attr(PRIORITY, 0x1000);  place -= 2; break;
        case 0x8B: set_attr(PRIORITY, 0x2000);  place -= 2; break;
        case 0x8C: set_attr(PRIORITY, 0x3000);  place -= 2; break;
        case 0x8D: kong_animation_of_new(object, operand); break;
        case 0x8E: set_attr(FLIPS | PRIORITY, operand); break;
        case 0x8F: put_beside_maker(operand, script16(place + 4)); place += 2; break;
        case 0x90: W16(operand + object) = mirrored(script16(place + 4), FLIP_X); place += 2; break;
        case 0x91: set_attr(PALETTE_BITS, operand << 9); break;
        case 0x92: put_beside_maker_small(operand, script16(place + 4)); place += 2; break;
        case 0x93:                                                      /* in the middle of where two boxes meet */
            find_middle();
            OBJ_X(object) = W16(0x1B07);
            OBJ_Y(object) = W16(0x1B09);
            OBJ_LAYER(object) = 0xF8;
            place -= 2;
            break;
        case 0x94:
            if (!share_tiles(operand, script16(place + 4), script16(place + 6))) { cpu.y = place; cpu.x = UploadUsed >= 8 ? 0x34 : object; return false; }
            place += 4;
            break;
        case 0x95: call_named(operand); break;
        case 0x96:                                                      /* begins somewhere in its turn, by the clock (turn_by_clock) */
            OBJ_OWN6(object) = ((FrameCounter + operand) & 0x7F) << 8;
            start_animation_of_new(0x13F);
            OBJ_ANIM_SPEED(object) = 0x0100;
            break;
        case 0x97: set_attr(FLIPS | PRIORITY, LevelLook == 7 || LevelLook == 12 ? operand & 0xE000 : operand); break;     /* further back there */
        default: ASSUME(!"no such command");
        }
        object = NewObject;                     /* each command ends with `ldx NewObject`, also when it has made another object in between */
    }
}
NATIVE(0xB5806E, run_object_script, RTL, X | Y | C) { ASSUME(cpu.x == NewObject && A_SLOT(NewObject)); cpu.d = 0; cpu.c = !run_object_script(cpu.y); }
/* The command $8D as the table $B58080 enters it, Y = its place: nothing reaches it (no script of the ROM has the byte: all scripts that the lists, the makers and other scripts name were walked,
 * docs/objects.md), so it has a line of its own to be compared at all. It goes on with the script behind it. */
NATIVE(0xB581A3, unused_command_kong_animation, RTL, X | Y | C)
{
    ASSUME(cpu.db == 0xB5 && A_SLOT(NewObject));        /* the interpreter runs with its own bank ($B58060) */
    u16 place = cpu.y;
    cpu.d = 0;
    kong_animation_of_new(NewObject, script16(place + 2));
    cpu.c = !run_object_script(place + 4);
}

/* ---- the ways in: Y = script. False: there was no room, or the script gave up. --------------------------------------- */
/* $B58052: NewObject exists already */
bool set_up_new(u16 script)
{
    u16 object = NewObject;
    ASSUME(A_SLOT(object));
    OBJ_PUSH_X(object) = 0;
    OBJ_SMOOTHING(object) = 0;
    OBJ_MESSAGE(object) = 0;
    OBJ_CONTACT(object) = 0;
    return run_object_script(script);
}
NATIVE(0xB58052, set_up_new, RTL, X | Y | C) { cpu.c = !set_up_new(cpu.y); }

/* The original's callers go on with X, in which the search has ended. */
static bool no_room(u16 end) { cpu.x = NewObject ? NewObject : end; return false; }

/* $B58000: without tiles */
bool make_without_tiles(u16 script)
{
    if (!new_object()) return no_room(0x1E);
    u16 object = NewObject;
    OBJ_MESSAGE(object) = 0;
    OBJ_CONTACT(object) = 0;
    OBJ_PROOF(object) = 0;
    OBJ_PICTURE(object) = 0;
    OBJ_LOADED(object) = 0;
    return run_object_script(script);
}
NATIVE(0xB58000, make_without_tiles, RTL, X | Y | C) { cpu.c = !make_without_tiles(cpu.y); }

/* $B5801C, $B5802F: one that is only seen */
bool make_quiet_without_tiles(u16 script)
{
    if (!new_quiet_object()) return no_room(0x34);
    u16 object = NewObject;
    OBJ_MESSAGE(object) = 0;
    OBJ_CONTACT(object) = 0;
    OBJ_PUSH_X(object) = 0;
    return run_object_script(script);
}
NATIVE(0xB5801C, make_quiet_without_tiles, RTL, X | Y | C) { cpu.c = !make_quiet_without_tiles(cpu.y); }
bool make_quiet(u16 script) { return new_quiet_object_with_tiles() ? set_up_new(script) : no_room(0x34); }
NATIVE(0xB5802F, make_quiet, RTL, X | Y | C) { cpu.c = !make_quiet(cpu.y); }

/* $B58037 */
bool make_small(u16 script) { return new_small_object() ? run_object_script(script) : no_room(0x74); }
NATIVE(0xB58037, make_small, RTL, X | Y | C) { cpu.c = !make_small(cpu.y); }

/* $B58041, $B5804C */
bool make_large(u16 script) { return new_object_with_many_tiles(3) ? set_up_new(script) : no_room(0x1E); }
NATIVE(0xB58041, make_large, RTL, X | Y | C) { cpu.c = !make_large(cpu.y); }
bool make_touchable(u16 script) { return new_object_with_tiles() ? set_up_new(script) : no_room(0x1E); }
NATIVE(0xB5804C, make_touchable, RTL, X | Y | C) { cpu.c = !make_touchable(cpu.y); }

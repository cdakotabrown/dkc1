/* How high is the ground? $818000-$818704. docs/ground.md, "Ground"
 * The map says which block is at a place, a table which shape each half of a block has, and the shape how high the ground is at each of its 16 columns. */
#include "ground.h"

#define PlaceX          W16(0x004C)     /* x & $FFE0; later the shape as it was found */
#define PlaceTop        W16(0x0096)     /* height of the lower edge of the block that is looked at */
#define XInBlock        W16(0x0098)     /* 0-31 */
#define XInHalf         W16(0x0094)     /* the same, turned round if the block is */
#define ShapeRoutine    W16(0x009A)     /* scratch: the block, then the original's routine for its shape */
#define Asker           W16(0x08AB)

enum { BLOCK_FLIP_X = 0x4000, BLOCK_NUMBER = 0x3FFF, SHAPE_FLIP_X = 0x80, SHAPE_FORM = 0x3F, HANGS = 0x20, FULL = 31, EMPTY = 0xFFFF };
enum { WALL = 0x0020, HALF_FLAT = 0x8000 };

static bool negative16(u16 v) { return v & 0x8000; }

/* The map is one of the 14 that $818C66 chooses. Invented ones would make a map of anything, also of the stack. */
void assume_level_map(void)
{
    bool known = false;
    for (int map = 0; map < 14 && !known; map++) {
        u32 row = 0x818B94 + 3 * map;
        known = (MapAddress == rom16(row) || MapAddress == (u16)(rom16(row) + 0x4B00)) && MapBank == rom8(row + 2)     /* (the second layer) */
             && BlocksAddress == rom16(row + 0x2A) && BlocksBank == (rom8(row + 0x2C) ? rom8(row + 0x2C) : 0x80)
             && ShapesAddress == rom16(row + 0x70) && ShapesBank == (rom8(row + 0x72))
             && BlockCount == rom16(0x818C2E + 2 * map) && TerrainRoutine == rom16(0x818C4A + 2 * map);
    }
    ASSUME(known);
}

/* Height of the ground in a form, x = 0-15. Below 0: the ground does not reach up into this block there. */
#define CURVE(x) rom8(0x8186E5 + (x))   /* a slope of about 7 in 10: 1 2 2 3 4 4 5 ... */
static u16 form_height(u16 form, u16 x)
{
    if (form <= 8)  return 31 - 4 * (form - 1);         /* flat */
    if (form <= 16) return x / 4 + 4 * (form - 9);
    if (form <= 25) return x / 2 + 4 * (form - 18);
    if (form <= 35) return CURVE(x) + 4 * (form - 28);
    if (form <= 46) return x + 4 * (form - 39);
    if (form <= 53) return 2 * x + 8 * (form - 50);
    if (form <= 58) return 4 * x + 16 * (form - 57);
    s16 steep = 4 * x - 16;
    if (form == 59) return steep < 15 ? steep : 15;     /* up to half the block, then flat */
    if (form == 60) return steep < 15 ? 15 : steep;     /* flat, then up to the top */
    return form == 61 ? 31 : 15;                        /* the same as 1 and 5; 63 does not occur (assume_level_map, all 14 tables looked through) */
}
/* The same forms in larger steps for the water, 0-31 */
static u16 water_form_height(u16 form, u16 x)
{
    if (form == 0 || form == 31) return EMPTY;
    if (form <= 4)  return 31 - 8 * (form - 1);
    if (form <= 12) return x / 4 + 4 * (form - 5);
    if (form <= 16) return x / 2 + 8 * (form - 13);
    if (form <= 21) return x + 8 * (form - 18);
    if (form <= 26) return 4 * x + 16 * (form - 25);
    s16 steep = 4 * x - 16;
    if (form == 27) return steep < 15 ? steep : 15;
    if (form == 28) return steep < 15 ? 15 : steep;
    return form == 29 ? 31 : 15;
}
static u16 at_most_full(u16 height) { return (s16)height < FULL ? height : FULL; }

/* The shape at XInBlock in the block at a place of the map, 0 if there is none. Leaves GroundShape alone if the block has no shape. */
static u16 shape_at(u16 place)
{
    XInHalf = XInBlock;
    u16 block = ShapeRoutine = rom16(((u32)MapBank << 16 | MapAddress) + place);
    if (place == 0) return 0;                           /* a slip of the original, which means "block 0": the test sees the flags of tyx, not of the block */
    if (block & BLOCK_FLIP_X) XInHalf = XInBlock ^ 31;
    u16 number = block & BLOCK_NUMBER;
    if (number >= BlockCount) return 0;
    u16 shape = rom8(((u32)ShapesBank << 16 | ShapesAddress) + 2 * number + XInHalf / 16);
    if (shape & SHAPE_FLIP_X) XInHalf ^= 15;
    if (block & BLOCK_FLIP_X) shape ^= SHAPE_FLIP_X;    /* which way it goes up in the end */
    return GroundShape = shape;
}

/* $8180FF: 0-31, or below 0 */
static u16 height_in_block(u16 place)
{
    u16 form = shape_at(place) & SHAPE_FORM;
    if (form == 0) return EMPTY;
    ShapeRoutine = rom16(0x8184C9 + 2 * form);
    return at_most_full(form_height(form, XInHalf & 15));
}
/* $81828A: in water; forms from 32 on are the others upside down */
static u16 height_in_water_block(u16 place)
{
    u16 form = shape_at(place) & SHAPE_FORM;
    if (form == 0) { GroundShape = 0; return EMPTY; }
    ShapeRoutine = rom16(0x81844B + 2 * form);
    u16 height = water_form_height(form & 31, XInHalf & 15);
    if (form & HANGS) return at_most_full(31 - height);
    return at_most_full(height);
}

/* The end of each search: the form in GroundShape becomes a slope: 0 flat, 1 a quarter, 2 a half, 3 0.7, 4 one, 5 two, 6 four up for one along.
 * Bit 7 of a byte of the table belongs to the entry BEFORE it: forms 59 and 60 have it, which are flat in one part. There the slope is 0. */
static u16 found(u16 in_block, u16 height)
{
    PlaceX = GroundShape;
    u16 form = GroundShape & SHAPE_FORM;
    u16 slope = rom16(0x818409 + form) & 0x801F;
    slope = slope & HALF_FLAT && in_block == 15 ? 0 : slope & 0x1F;
    GroundShape = (GroundShape & ~SHAPE_FORM) | slope;
    u16 first = FirstShape & 0x7F;
    if (first == 0x45 || first == 0x41) GroundShape |= WALL;            /* flat, with bit 6 */
    return height;
}
static u16 nothing(void) { GroundShape = 0; return NO_GROUND; }
static u16 found_up_to(u16 in_block, u16 height)
{
    height = found(in_block, height);
    return height == 0x01FF ? ABOVE_THE_MAP : height;
}

/* the map stores columns of 16 blocks, the uppermost first */
static u16 in_columns(u16 x, u16 y)
{
    XInBlock = x & 31;
    GroundShape = 0;
    if (negative16(y)) y = 0;
    if (y > 0x01FF) y = 0x01FF;
    PlaceTop = y & 0x01E0;
    PlaceX = x & 0xFFE0;
    u16 place = PlaceX + ((PlaceTop ^ 0x01E0) >> 4);
    u16 height = height_in_block(place);
    FirstShape = GroundShape;

    if (height == FULL) {                               /* full to its upper edge: does it go on above? */
        if ((place & 0x1E) == 0) return found_up_to(FULL, 0x01FF);
        PlaceX = GroundShape;
        height = height_in_block(place - 2);
        if (!negative16(height)) return found_up_to(height, (height | 0x20) + PlaceTop);
        GroundShape = PlaceX;
        return found_up_to(FULL, FULL | PlaceTop);
    }
    for (int down = 0; negative16(height); down++) {    /* not more than two blocks down */
        place += 2;
        if (down == 2 || (place & 0x1E) == 0) return nothing();
        PlaceTop -= 32;
        height = height_in_block(place);
    }
    return found_up_to(height, height | PlaceTop);
}

/* The wide maps store rows of 64 blocks, y = $7000 is their upper edge */
enum { ROW = 0x80 };
static u16 place_in_rows(u16 x, u16 y)
{
    XInBlock = x & 31;
    GroundShape = 0;
    PlaceTop = y & 0xFFE0;
    PlaceX = (x & 0xFFE0) >> 4;
    return (u16)((0x7000 + ~y) & 0xFFE0) * 4 + PlaceX;
}

/* $818168: water. A block that hangs down counts as empty where it leaves nothing. */
static u16 in_water(u16 x, u16 y)
{
    u16 place = place_in_rows(x, y);
    u16 height = height_in_water_block(place);
    FirstShape = GroundShape;

    if (GroundShape & HANGS) {
        if (height != 0 && !negative16(height)) return found(height, height + PlaceTop);
    } else if (height == FULL) {
        PlaceX = GroundShape;
        height = height_in_water_block(place - ROW);
        if (GroundShape != 0 && (GroundShape ^ FirstShape) & HANGS) height += 32;
        else if (negative16(height)) { GroundShape = PlaceX; return found(FULL, FULL | PlaceTop); }
        return found(height, height + 32 + PlaceTop);
    } else if (!negative16(height)) return found(height, height | PlaceTop);

    PlaceTop -= 32;
    height = height_in_water_block(place + ROW);
    if ((GroundShape ^ FirstShape) & HANGS) {           /* from one kind to the other: only the edge between them can be ground */
        if (GroundShape & 0x1F) return nothing();
        return found(0, PlaceTop + 32);
    }
    if (negative16(height)) {
        PlaceTop -= 32;
        height = height_in_water_block(place + 2 * ROW);
        if (negative16(height)) return nothing();
    }
    return found(height, height | PlaceTop);
}

/* $81831B: ice cave. A slip of the original: the test for the lower end of a column is left from the other maps. Here it means the first of 16 columns,
 * so that at x = $0000-$001F, $0200-$021F ... only the block itself is looked at, not the ones below it. */
static u16 in_ice_cave(u16 x, u16 y)
{
    u16 place = place_in_rows(x, y);
    u16 height = height_in_block(place);
    FirstShape = GroundShape;

    if (height == FULL) {
        PlaceX = GroundShape;
        height = height_in_block(place - ROW);
        if (!negative16(height)) return found_up_to(height, (height | 0x20) + PlaceTop);
        GroundShape = PlaceX;
        return found_up_to(FULL, FULL | PlaceTop);
    }
    for (int down = 0; negative16(height); down++) {
        place += ROW;
        if (down == 2 || (place & 0x1E) == 0) return nothing();
        PlaceTop -= 32;
        height = height_in_block(place);
    }
    return found_up_to(height, height | PlaceTop);
}

/* $818003 */
u16 ground_below(u16 x, u16 object)
{
    ASSUME(object < 0x74 && object % 2 == 0);           /* all callers ask for an object: the offset of a slot */
    assume_level_map();
    PlaceX = x;
    cpu.db = 0x81;
    Asker = object;
    u16 y = OBJ_Y(object);
    switch (TerrainRoutine) {                           /* table $818C4A, by map */
    case 0x8168: return in_water(x, y);                 /* map 5 */
    case 0x831B: return in_ice_cave(x, y);              /* map 8 */
    default:     return in_columns(x, y);               /* $800D: all others */
    }
}
NATIVE(0x818003, ground_below, RTL, A | X) { cpu.a = ground_below(cpu.a, cpu.x); }

/* $818000 */
u16 ground_below_object(u16 object) { return ground_below(OBJ_X(object), object); }
NATIVE(0x818000, ground_below_object, RTL, A | X) { cpu.a = ground_below_object(cpu.x); }

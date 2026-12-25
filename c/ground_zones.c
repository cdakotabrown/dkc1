/* The camera's zones, $B8A909-$B8ACAD, and its speed to the left and right, $B88000-$B8812F, for the levels in which it goes up and down as well: under water ($B8ACAE) and in the
 * other ones ($B8B481). docs/ground.md, "Camera zones"
 * A zone is a rectangle of places the picture's upper left corner may have. Its links name neighbours: when the goal comes near one, two of the rectangle's edges glide over to the
 * neighbour's, so that the picture never jumps. */
#include "ground.h"

typedef struct { u32 v; } __attribute__((packed, may_alias)) u32_any;
#define FP(a)           (((u32_any *)&snes.wram[a])->v)     /* 24 bits pixels, 8 bits fraction */
#define PIXELS(a)       W16((a) + 1)
enum { Y_GOAL = 0x1A4F, X_GOAL = 0x1A5D, X_PLACE = 0x1A61, X_SPEED = 0x1A65 };
#define SpeedLow        W16(X_SPEED)
#define SpeedHigh       W16(X_SPEED + 2)

#define Zone            W16(0x1E0F)     /* offset in the table of addresses: number * 2 */
#define Passages        W16(0x1E11)     /* low byte: bit 0 = the Kong is in the passage ($B6BC13) */
#define ZoneBefore      W8(0x1E12)      /* number of the zone it was entered from */

#define Way             W16(0x4C)       /* how far the goal still is on the neighbour's side of its edge */
#define Gap             W16(0x4E)       /* the whole length of the gliding */
#define Left            W16(0x50)
#define Right           W16(0x52)
#define Top             W16(0x54)
#define Bottom          W16(0x56)
#define NextLink        W16(0x5A)
#define NewZone         W16(0x5E)

/* a zone: x, 2 bytes; how far to the right, 1 byte, * 4; y; how far down; then the links up to the next zone */
enum { WATER_ZONES = 0xB8ACAE, OTHER_ZONES = 0xB8B481, LINKS = 6 };
static u16 zone_table(void) { return LevelLook == 3 ? (u16)WATER_ZONES : (u16)OTHER_ZONES; }
static u32 in_table(u16 table, u16 at) { return (0xB80000 | table) + at; }
static u16 zone_record(u16 table, u16 zone)
{
    ASSUME(zone % 2 == 0 && zone + 2 < rom16(in_table(table, 0)));          /* the first record begins behind the addresses, the last of which is the end */
    return rom16(in_table(table, zone));
}

/* $B8A909: which zone shows the middle of the picture. A place that is in none is looked for behind the table, too. */
void find_zone(void)
{
    cpu.db = 0xB8;
    u16 x = W16(0x4E) = PIXELS(X_GOAL) + 0x80, y = W16(0x50) = PIXELS(Y_GOAL) + 0x78;
    u16 table = W16(0x4C) = zone_table();
    for (Zone = 0; ; Zone += 2) {
        u32 z = in_table(table, zone_record(table, Zone));
        if (rom16(z) >= x) continue;
        W16(0x52) = rom16(z) - x;
        if (W16(0x52) + rom8(z + 2) * 4 + 0x100 <= 0xFFFF) continue;
        if (rom16(z + 3) >= y) continue;
        W16(0x52) = rom16(z + 3) - y;
        if (W16(0x52) + rom8(z + 5) * 4 + 0xE0 > 0xFFFF) return;
    }
}
NATIVE(0xB8A909, find_zone, RTL, 0) { find_zone(); }

/* $B8AC94: distance * Way / Gap with the console's 8-bit multiplier: a distance of 256 or more loses its high byte */
static u16 part_of(u16 distance)
{
    reg16(0x4202, (distance & 0xFF) << 8 | (Way & 0xFF));
    reg16(0x4204, regr16(0x4216));
    reg8(0x4206, Gap);
    return regr16(0x4214);
}
static void glide_edge(u16 edge, u16 to)        /* edge: address of one of the four */
{
    u16 d = to - W16(edge);
    if (d & 0x8000) { u16 part = part_of(-d); W16(edge) -= part; }
    else            { u16 part = part_of(d);  W16(edge) += part; }
}

/* $B8AC1B: beside a neighbour: upper and lower edge */
static void take_heights(u32 z)
{
    u16 top = rom16(z + 3), bottom = top + rom8(z + 5) * 4;
    if (Gap != 0 && Gap >= Way) { glide_edge(0x54, top); glide_edge(0x56, bottom); return; }
    Top = top;
    Bottom = bottom;
    Zone = NewZone;
}
/* $B8ABA4: above or below one: left and right edge */
static void take_widths(u32 z)
{
    u16 left = rom16(z), right = left + rom8(z + 2) * 4;
    if (Gap >= Way) { glide_edge(0x50, left); glide_edge(0x52, right); return; }
    Left = left;
    Right = right;
    Zone = NewZone;
}

/* The four sides. True: the goal is at the neighbour, no other link is looked at */
static bool to_the_left(u32 z)                  /* $B8AACC */
{
    u16 end = Gap = rom16(z) + rom8(z + 2) * 4;
    Way = end - PIXELS(X_GOAL);
    if (end < PIXELS(X_GOAL)) return false;
    Gap = end - Left;
    take_heights(z);
    Left = rom16(z);
    return true;
}
static bool to_the_right(u32 z)                 /* $B8AAF4 */
{
    if (PIXELS(X_GOAL) < rom16(z)) return false;
    Way = PIXELS(X_GOAL) - rom16(z);
    Gap = Right - rom16(z);
    take_heights(z);
    Right = rom16(z) + rom8(z + 2) * 4;
    return true;
}
static bool upwards(u32 z)                      /* $B8AB1F */
{
    u16 end = Gap = rom16(z + 3) + rom8(z + 5) * 4;
    Way = end - PIXELS(Y_GOAL);
    if (end < PIXELS(Y_GOAL)) return false;
    Gap = end - Top;
    take_widths(z);
    Top = rom16(z + 3);
    return true;
}
static bool downwards(u32 z)                    /* $B8AB4B */
{
    if (PIXELS(Y_GOAL) < rom16(z + 3)) return false;
    Way = PIXELS(Y_GOAL) - rom16(z + 3);
    Gap = Bottom - rom16(z + 3);
    take_widths(z);
    Bottom = rom16(z + 3) + rom8(z + 5) * 4;
    return true;
}

/* A link: low 4 bits the neighbour, as a signed step in the list, 0 = its number is in the next byte; high 4 bits the side * 3 + condition. $B8A9F2 has the 12 routines. */
static bool follow_link(u16 table)
{
    u8 link = rom8(in_table(table, NextLink++)), step = link & 15, kind = link >> 4;
    ASSUME(kind < 12);                          /* all links of both tables */
    if (step == 0) NewZone = rom8(in_table(table, NextLink++)) * 2;
    else NewZone = Zone + (step < 8 ? step * 2 : (step - 16) * 2);
    u32 z = in_table(table, zone_record(table, NewZone));

    if (kind % 3 == 1) {                        /* only while the Kong is in the passage: a mask in the next byte */
        if (!(rom8(in_table(table, NextLink++)) & Passages)) return false;
        ZoneBefore = Zone >> 1;
    } else if (kind == 2 || kind == 5) {        /* only if the picture is as high as the neighbour */
        Way = CameraY - rom16(z + 3);
        if (rom8(z + 5) * 4 < Way) return false;
    } else if (kind == 8 || kind == 11) {       /* only if it is above or below it */
        Way = CameraX - rom16(z);
        if (rom8(z + 2) * 4 < Way) return false;
    }
    switch (kind / 3) {
    case 0: return to_the_left(z);
    case 1: return to_the_right(z);
    case 2: return upwards(z);
    default: return downwards(z);
    }
}

/* $B8A975: the camera's goal stays in the zone */
void keep_goal_in_zone(void)
{
    cpu.db = 0xB8;
    u16 table = W16(0x58) = zone_table(), record = zone_record(table, Zone);
    u16 end = W16(0x5C) = rom16(in_table(table, Zone + 2));
    u32 z = in_table(table, record);
    Left = rom16(z);
    Right = Left + rom8(z + 2) * 4;
    Top = rom16(z + 3);
    Bottom = Top + rom8(z + 5) * 4;
    NextLink = record + LINKS;
    while (NextLink < end && !follow_link(table)) ;
    if (Left >= PIXELS(X_GOAL)) PIXELS(X_GOAL) = Left;
    else if (Right < PIXELS(X_GOAL)) PIXELS(X_GOAL) = Right;
    if (Top >= PIXELS(Y_GOAL)) PIXELS(Y_GOAL) = Top;
    else if (Bottom < PIXELS(Y_GOAL)) PIXELS(Y_GOAL) = Bottom;
}
NATIVE(0xB8A975, keep_goal_in_zone, RTL, 0) { keep_goal_in_zone(); }

/* ---- the camera's speed to the left and right -------------------------------------------------------------------------------------------
 * It gains or loses half a pixel a frame. The fastest is one pixel more than the object that is followed; it brakes when the way that is left is not longer than what it goes in 4 frames. */
enum { SPEED_STEP = 0x80, ONE_PIXEL = 0x100 };
#define WayInPixels     W16(0x4D)
#define FastestX        W16(0x52)

static void faster_to_the_left(void)            /* $B88056 */
{
    u16 own = OBJ_SPEED_X(CurObject);
    FastestX = own & 0x8000 ? own - ONE_PIXEL : -ONE_PIXEL;
    if (SpeedLow & 0x8000 && (SpeedLow >> 6 | 0xFC00) < WayInPixels) {
        FP(X_SPEED) += SPEED_STEP;
        if (!(SpeedHigh & 0x8000) || SpeedLow > (u16)-ONE_PIXEL) FP(X_SPEED) = (u32)-ONE_PIXEL;      /* at least one pixel */
        return;
    }
    FP(X_SPEED) -= SPEED_STEP;
    if (SpeedHigh & 0x8000 && SpeedLow <= FastestX) SpeedLow = FastestX;
}
static void faster_to_the_right(void)           /* $B880C7 */
{
    u16 own = OBJ_SPEED_X(CurObject);
    FastestX = own & 0x8000 ? ONE_PIXEL : own + ONE_PIXEL;
    if (!(SpeedLow & 0x8000) && SpeedLow >> 6 >= WayInPixels) {
        FP(X_SPEED) -= SPEED_STEP;
        if (SpeedHigh & 0x8000 || SpeedLow <= ONE_PIXEL) FP(X_SPEED) = ONE_PIXEL;
        return;
    }
    FP(X_SPEED) += SPEED_STEP;
    if (!(SpeedHigh & 0x8000) && SpeedLow > FastestX) SpeedLow = FastestX;
}
/* $B88000 */
void change_camera_speed(void)
{
    if (PIXELS(X_GOAL) == PIXELS(X_PLACE)) { FP(X_SPEED) = 0; return; }
    ASSUME(CurObject < 2 * OBJECT_COUNT && CurObject % 2 == 0);             /* the Kong's slot */
    u32 goal = FP(X_GOAL) & 0x00FFFFFF, way = goal - FP(X_PLACE);
    W16(0x4C) = way;
    W16(0x4E) = way >> 16;
    bool too_far;
    if (goal < FP(X_PLACE)) { faster_to_the_left();  too_far = FP(X_SPEED) < way; }
    else                    { faster_to_the_right(); too_far = FP(X_SPEED) >= way; }
    if (too_far && !((W16(0x4E) ^ SpeedHigh) & 0x8000)) FP(X_SPEED) = way;  /* not beyond the goal */
}
NATIVE(0xB88000, change_camera_speed, RTL, 0) { change_camera_speed(); }

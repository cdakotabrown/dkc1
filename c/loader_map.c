/* Tables by level number in bank $BC, and what is remembered between levels: zones of the camera, the way of the Kong behind, progress on the map,
 * collected things. $BCB051-$BCB111, $BCB39E-$BCB3ED, $BCB791-$BCBF1F, $BCF15C-$BCF359. docs/loader.md
 * (The makers' displays between them: c/loader_makers.c.) */
#include "game.h"
#include "loader.h"

static bool less(u16 a, u16 b) { return (s16)(a - b) < 0; }
static u16 played_kong(void) { return ActiveKong == 0 || (s16)(ActiveKong - 3) >= 0 ? 2 : 2 * ActiveKong; }    /* as $809BAE and $BBA564 */

/* ---- zones of the camera ------------------------------------------------------------------------------------
 * For each level a list by x: first x, lowest and highest y of the camera, bit 0 = how fast it follows. $FFFF ends it. In front of the list: two words. */
enum { ZONES = 0xBC8000, ZONE_SIZE = 8 };
#define CameraZone  W16(0x1AF9)                 /* number of the one the camera is in */
static u16 zone_word(u16 zone, u16 i) { return rom16(0xBC0000 | (u16)(zone + 2 * i)); }
static u16 first_zone(void) { ASSUME(LevelNumber < 230); return rom16(ZONES + 2 * LevelNumber); }

/* $BCB051 */
u16 current_zone(void) { ASSUME(CameraZone < 58); /* the longest list has 57 zones */ return first_zone() + ZONE_SIZE * CameraZone; }
NATIVE(0xBCB051, current_zone, RTS, X) { cpu.x = current_zone(); }

/* $BCB062: the two words in front: probably how far left and right the camera may go */
NATIVE(0xBCB062, level_borders, RTL, A | Y)
{
    u16 before = first_zone() - 4;
    cpu.a = zone_word(before, 0);
    cpu.y = zone_word(before, 1);
}

/* $BCB0C9: to the zone that x of the current object is in, from the last one on */
static u16 follow_zone(u16 zone)
{
    ASSUME(CurObject < 2 * OBJECT_COUNT && CurObject % 2 == 0);
    ASSUME(zone == current_zone());
    u16 x = OBJ_X(CurObject);
    if (less(x, zone_word(zone, 0))) {
        do {
            zone -= ZONE_SIZE;
            if (--CameraZone & 0x8000) {        /* left of the first one: that one */
                CameraZone++;
                return zone + ZONE_SIZE;
            }
        } while (less(x, zone_word(zone, 0)));
        return zone;
    }
    do {
        zone += ZONE_SIZE;
        CameraZone++;
    } while (zone_word(zone, 0) != 0xFFFF && !less(x, zone_word(zone, 0)));
    CameraZone--;
    return zone - ZONE_SIZE;
}
NATIVE(0xBCB0C9, follow_zone, RTS, X) { ASSUME(cpu.db == 0xBC); cpu.x = follow_zone(cpu.x); }

/* $BCB079: y of the camera, kept inside the zone */
u16 limit_camera_y(u16 y)
{
    enum { SPEEDS = 0xBCB0C1 };
#define Limited W16(0x0076)
    Limited = y;
    if (GameFlags & 0x0010) {                   /* not seen running */
        if (less(0x011F, Limited)) Limited = 0x011F;
        return Limited;
    }
    cpu.db = 0xBC;
    u16 zone = follow_zone(current_zone());
    if (!less(zone_word(zone, 1), Limited)) Limited = zone_word(zone, 1);
    if (less(zone_word(zone, 2), Limited)) Limited = zone_word(zone, 2);
    u16 fast = zone_word(zone, 3) & 1;
    W16(0x1B1D) = rom16(SPEEDS + 4 * fast);
    W16(0x1B1F) = rom16(SPEEDS + 4 * fast + 2);
    return Limited;
}
NATIVE(0xBCB079, limit_camera_y, RTL, A) { cpu.a = limit_camera_y(cpu.a); }

/* $BCB39E: a frame of 4 corners, 15 x 15 pixels, that blinks between two palettes. x: place of the lower right one, as in the sprite buffer */
static u16 draw_corners(u16 place, u16 sprite)
{
    u16 attr = (W16(0x0028) & 4) << 7 ^ 0x3062;
    W16(0x0076) = attr;
    W16(sprite) = place;               W16(sprite + 2) = attr;
    W16(sprite + 4) = place - 0x0007;  W16(sprite + 6) = attr | 0x4000;
    W16(sprite + 8) = place - 0x0700;  W16(sprite + 10) = attr | 0x8000;
    W16(sprite + 12) = place - 0x0707; W16(sprite + 14) = attr | 0xC000;
    return sprite + 16;
}
static void check_sprite(u16 sprite) { ASSUME(sprite >= OAM_BUFFER && sprite < 0x1FF0); }     /* the caller gives a place in the buffer; not over the scratch memory or the stack */
NATIVE(0xBCB39E, draw_corners, RTL, Y) { check_sprite(cpu.y); cpu.y = draw_corners(cpu.x, cpu.y); }
NATIVE(0xBCB3A2, draw_corners_near, RTS, Y) { check_sprite(cpu.y); cpu.y = draw_corners(cpu.x, cpu.y); }

/* ---- the Kong behind ----------------------------------------------------------------------------------------
 * It follows the way of the first one: a ring of 32 places. When the two change, the ring is filled with a straight line of 16 steps between them. */
#define WAY_X(i)    W16(0x1815 + (i))
#define WAY_Y(i)    W16(0x1855 + (i))
#define WAY_FLAGS(i) W16(0x1895 + (i))
#define WAY_STATE(i) W16(0x18D5 + (i))
#define WayRead     W16(0x1811)
#define WayWrite    W16(0x1813)
enum { WAY_RING = 0x3F };

static void straight_way(u16 state)
{
    ASSUME(ActiveKong <= 2);                    /* its 12 writers store 1, 2 or exchange these two; 0 only before the first screen */
    u16 first = played_kong(), other = first ^ 6;
    u16 dx = OBJ_LAST_X(first) - OBJ_X(other), dy = OBJ_LAST_Y(first) - OBJ_Y(other);
    W16(0x76) = state;                          /* scratch, all of these */
    W16(0x4C) = dx;
    W16(0x4E) = dy;
    W16(0x50) = OBJ_X(other);
    W16(0x52) = OBJ_Y(other);
    W16(0x54) = -dx;
    W16(0x56) = -dy;
    for (u16 i = 0; i < 0x20; i += 2) {
        W16(0x54) += dx;
        W16(0x56) += dy;
        WAY_X(i) = W16(0x50) + ((s16)W16(0x54) >> 4);
        WAY_Y(i) = W16(0x52) + ((s16)W16(0x56) >> 4);
        WAY_FLAGS(i) = 0;
        WAY_STATE(i) = state;
    }
    WayRead = 0;
    WayWrite = 0x20;
}

/* $BCB874 */
void make_way_state_2(void) { straight_way(2); }
NATIVE(0xBCB874, make_way_state_2, RTL, 0) { make_way_state_2(); }

/* $BCB882 */
void make_way(void)
{
    ASSUME(ActiveKong <= 2);
    u16 state = OBJ_STATE(played_kong());
    straight_way(state == 0x29 ? 0 : state == 0x27 ? 0x5A : 3);
}
NATIVE(0xBCB882, make_way, RTL, 0) { make_way(); }

/* $BCB83A: and then the last place there was */
void make_way_to_last_place(void)
{
    u16 last = (WayWrite - 2) & WAY_RING;
    u16 x = WAY_X(last), y = WAY_Y(last), flags = WAY_FLAGS(last), state = WAY_STATE(last);
    make_way();
    WAY_STATE(WayWrite) = state;
    WAY_FLAGS(WayWrite) = flags;
    WAY_Y(WayWrite) = y;
    WAY_X(WayWrite) = x;
    WayWrite = (WayWrite + 2) & WAY_RING;
}
NATIVE(0xBCB83A, make_way_to_last_place, RTL, 0) { make_way_to_last_place(); }

/* ---- progress ------------------------------------------------------------------------------------------------ */

enum { ENTRY_OF_PLACE = 0xF9FC /* a byte for each place: which room is entered there */, FINISHED_BY = 0xFAFC /* a byte: 0, or 1, 2 = the Kong */,
       NEW_LINKS_FROM = 0xFBFC /* 4 bytes, and 4 at LINKS: ways found by the last level */, LINKS = 0xFC00 /* 4 bytes for each place: where ways lead from there */ };
#define LEVEL_MARKS(l)  W16(0x0583 + (l))       /* a byte for each; read as words */
#define Link1           W16(0x0076)
#define Link2           W16(0x0078)

/* $BCBABD, $BCBAC1: the level that a room belongs to */
u16 level_of_room(u16 room) { ASSUME(room < 0x100); /* numbers of rooms and places are bytes, the table has 256 */ return rom8(0xBCBACA + room); }
NATIVE(0xBCBAC1, level_of_room, RTS, A | Y | C) { cpu.a = level_of_room(cpu.a); }
NATIVE(0xBCBABD, level_of_room_far, RTL, A) { cpu.a = level_of_room(cpu.a); }

/* $BCB922: 0 = the level is finished, bit 0 (and bit 7: by the second Kong); else this bit: probably a bonus room was found. A bug of the original: it turns the
 * bit into its place with a rotate and does not clear the carry before, so what the caller left there comes in below it. */
void mark_level(u16 bit, bool carry)
{
    u16 mark;
    if (bit == 0) {
        ASSUME(ActiveKong == 1 || ActiveKong == 2);
        if (!(LEVEL_MARKS(level_of_room(LevelNumber)) & 1)) W16(0x057D) |= 0x0010;
        mark = ActiveKong == 2 ? 0x81 : 0x01;
    } else {
        ASSUME(bit < 16);                       /* it comes from OBJ_BONUS_NUMBER, which the scripts in bank $B5 set to 1-5 */
        mark = 1 << bit | carry << (bit - 1);
    }
    LEVEL_MARKS(level_of_room(LevelNumber == 0x61 ? 0x40 : LevelNumber)) |= mark;
}
NATIVE(0xBCB922, mark_level, RTL, C) { mark_level(cpu.a, cpu.c); cpu.c = LevelNumber >= 0x61; }

/* $BCB962: the level will be entered at the room in $2E */
void remember_entry(void) { W8(ENTRY_OF_PLACE + level_of_room(LevelNumber)) = W8(0x002E); }
NATIVE(0xBCB962, remember_entry, RTL, 0) { remember_entry(); }

/* $BCB9AD, $BCB9A9: only the first time counts. The carry it leaves is the one that mark_level turns in ($B88650, $B88657): 0 while ActiveKong is 1 or 2. */
void remember_who_finished(void)
{
    u16 level = level_of_room(LevelNumber);
    if (W8(FINISHED_BY + level)) {
        if (ActiveKong) cpu.c = ActiveKong >= 3;
        return;
    }
    W16(0x4C) = W8(FINISHED_BY + level + 1) << 8;       /* scratch */
    ASSUME(ActiveKong <= 2);                    /* 0, 1 or 2: who is played */
    W8(FINISHED_BY + level) = played_kong() / 2;
    cpu.c = 0;
}
NATIVE(0xBCB9AD, remember_who_finished, RTS, C) { remember_who_finished(); }
NATIVE(0xBCB9A9, remember_who_finished_far, RTL, C) { remember_who_finished(); }

/* $BCB9FD: false: it was there already, or all 4 places are taken */
static bool add_link(u16 from, u16 to)
{
    for (int i = 0; i < 4; i++) {
        if (W8(LINKS + 4 * from + i) == 0) { W8(LINKS + 4 * from + i) = to; return true; }
        if (W8(LINKS + 4 * from + i) == to) break;
    }
    return false;
}

/* $BCB9D6, $BCB9D2: a way between two places, both directions; it is also noted as a new one, so that the map shows how it grows */
void link_places(u16 from, u16 to)
{
    Link2 = level_of_room(from);
    Link1 = level_of_room(to);
    if (!add_link(Link1, Link2)) return;
    add_link(Link2, Link1);
    for (int i = 0; i < 4; i++)
        if (W8(NEW_LINKS_FROM + i) == 0) {
            W8(NEW_LINKS_FROM + i) = Link1;
            W8(LINKS + i) |= Link2;             /* these 4 bytes are the ways of place 0, too, which is on no map */
            break;
        }
}
NATIVE(0xBCB9D6, link_places, RTS, 0) { link_places(cpu.x, cpu.y); }
NATIVE(0xBCB9D2, link_places_far, RTL, 0) { link_places(cpu.x, cpu.y); }

/* $BCBA4C: places that a level opens besides the way it was reached by: 23 times level, to, from */
static void add_further_links(void)
{
    enum { FURTHER_LINKS = 0xBCBA77 };
    for (u32 entry = FURTHER_LINKS; rom8(entry); entry += 3)
        if (rom8(entry) == LevelNumber) link_places(rom8(entry + 2), rom8(entry + 1));
}
NATIVE(0xBCBA4C, add_further_links, RTS, 0) { add_further_links(); }

/* $BCB973: a level is finished: from now on it is entered at its beginning, and the map gets its ways */
void finish_level(void)
{
    u16 level = level_of_room(LevelNumber);
    W8(ENTRY_OF_PLACE + level) = level;
    for (int i = 0; i < 4; i++) W8(NEW_LINKS_FROM + i) = W8(LINKS + i) = 0;
    remember_who_finished();
    link_places(W16(0x0040), LevelNumber);
    LevelNumber = level_of_room(LevelNumber);
    add_further_links();
}
NATIVE(0xBCB973, finish_level, RTL, 0) { finish_level(); }

/* ---- collected things --------------------------------------------------------------------------------------------
 * One bit for each entry of a level's list, so that it does not come back when the level is entered again from a bonus room. */
enum { COLLECTED = 0x1A2B, KEPT = 0x0539, GONE = 0x192B, BYTES = 16 };

/* $BCBBCA */
void keep_collected(void)
{
    W16(0x0537) = LevelNumber;
    for (int i = 0; i < BYTES; i += 2) W16(KEPT + i) = W16(COLLECTED + i);
}
NATIVE(0xBCBBCA, keep_collected, RTL, 0) { keep_collected(); }

/* $BCBBDF: and a byte 0 or 1 for each. It takes 32 bytes apart though only 16 were kept; they are 0 afterwards. (The carry of the caller goes through the first.) */
void restore_collected(bool carry)
{
    for (int i = 0; i < BYTES; i += 2) W16(COLLECTED + i) = W16(KEPT + i);
    for (int i = 0; i < 256; i++) W8(GONE + i) = W8(KEPT + i / 8) >> (7 - i % 8) & 1;
    for (int i = 0; i < 32; i++) W8(KEPT + i) = 0;
    W8(KEPT) = carry ? 0x80 : 0;
}
NATIVE(0xBCBBDF, restore_collected, RTL, 0) { restore_collected(cpu.c); }

/* $BCBC47: the current object is taken */
void mark_collected(void)
{
    enum { MASKS = 0xBCBC6B };
    ASSUME(CurObject < 2 * OBJECT_COUNT && CurObject % 2 == 0);
    u16 number = OBJ_LIST_PLACE(CurObject);
    if (number & 0x8000) return;                /* not from the list */
    ASSUME(number < 0x100);                     /* the longest list at $BD8000 has 151 entries at most */
    W16(0x0076) = rom8(MASKS + number % 8);
    W16(COLLECTED + number / 8) |= W16(0x0076);
}
NATIVE(0xBCBC47, mark_collected, RTL, 0) { mark_collected(); }

/* ---- objects that are too far away ------------------------------------------------------------------------------- */
#define AliveFrom   W16(0x00EF)                 /* x of the camera with some distance */
#define AliveTo     W16(0x00F1)
static void check_current(void) { ASSUME(CurObject < 2 * SLOT_COUNT && CurObject % 2 == 0); }

/* give the object up: it comes back from the list later ($BDF517), or not ($BDF48B). They want its offset in X and give the carry. */
static void leave_object(u32 how) { cpu.x = CurObject; cpu.c = 1; original(how, RTL); }

/* $BCBC73, $BCBC87, $BCBCCF: false: outside */
static bool is_near(void) { u16 x = OBJ_X(CurObject); return AliveFrom < x && AliveTo >= x; }
static bool is_near_32(void)
{
    u16 x = OBJ_X(CurObject), from = AliveFrom - 0x20;
    if (from & 0x8000) from = 0;
    return from < x && (u16)(AliveTo + 0x20) >= x;
}
static bool is_near_camera(void)
{
    u16 x = OBJ_X(CurObject), from = CameraX - 0x80;
    if (from >= 0xFC00 ? from < x : from >= x) return false;
    return (u16)(from + 0x200) >= x;
}
NATIVE(0xBCBCA8, drop_if_far_32, RTL, C) { check_current(); if (is_near_32()) cpu.c = 0; else leave_object(0xBDF48B); }
NATIVE(0xBCBCB2, park_if_far, RTL, C) { check_current(); if (is_near()) cpu.c = 0; else leave_object(0xBDF517); }
NATIVE(0xBCBCC1, park_if_far_from_camera, RTL, C) { check_current(); if (is_near_camera()) cpu.c = 0; else leave_object(0xBDF517); }
NATIVE(0xBCBCC8, park_if_far_32, RTL, C) { check_current(); if (is_near_32()) cpu.c = 0; else leave_object(0xBDF517); }

/* $BCBD00, $BCBD04: 256 to a full circle; the table holds -255 * sin, rounded to the nearest */
enum { SINE_TABLE = 0xBCBD20 };
u16 sine(u8 angle) { return rom16(SINE_TABLE + 2 * angle); }
u16 cosine(u8 angle) { return sine(angle + 0x40); }
NATIVE(0xBCBD00, sine, RTL, A | Y | N) { set_nz(cpu.a = sine(cpu.a)); }
NATIVE(0xBCBD04, cosine, RTL, A | Y | N) { set_nz(cpu.a = cosine(cpu.a)); }

/* ---- the ways on the map --------------------------------------------------------------------------------------- */
enum { WAYS_OF_MAP = 0xBCF35A, PLACE_MAP = 0xBCF47B, PLACE_X = 0xBCF57B, PLACE_Y = 0xBCF67B };

/* $BCF236: dots from one place to another. `delay`: a way that is new grows dot by dot, from this eighth of a frame on */
static void draw_way(u16 from, u16 to, u16 delay)
{
    W16(0x5C) = delay;
    W16(0x58) = 0xFF;                           /* no more dots than this */
    W16(0x52) = from;
    for (int i = 0; i < 4; i++)
        if (W8(NEW_LINKS_FROM + i) == W16(0x5A) && W8(LINKS + i) == W16(0x56)) {
            u16 age = W16(0x0028) / 8 - delay;
            if (age == 0 || age & 0x8000) return;
            W16(0x58) = age;
            break;
        }
    u16 x = rom8(PLACE_X + from), y = rom8(PLACE_Y + from), dx = rom8(PLACE_X + to) - x, dy = y - rom8(PLACE_Y + to);
    u8 maps = rom8(PLACE_MAP + from) - rom8(PLACE_MAP + to);    /* the other end is on the next map, or on the one before */
    if (maps) dx += maps & 0x80 ? 0x100 : -0x100;
    W16(0x50) = x - 4;
    W16(0x52) = (y ^ 0xFF) - 12;
    W16(0x54) = dx & 0x8000 ? -dx : dx;
    u16 length = (dy & 0x8000 ? -dy : dy) + W16(0x54);
    int half = length >= 0xA0 ? 4 : length >= 0x58 ? 3 : length >= 0x20 ? 2 : 1;
    W16(0x4C) = dx >> half;                     /* the step; only the low byte is used below */
    W16(0x4E) = dy >> half;
    u16 dots = 1 << half;
    if (dots >= W16(0x58)) dots = W16(0x58);
    for (; dots; dots--) {
        s16 next = W8(0x50) + (s8)W8(0x4C);
        if (next < 0 || next > 0xFF) break;     /* over the edge of the map */
        W8(0x50) = next;
        W8(0x52) += W8(0x4E);
        W8(OamPos) = W8(0x50);
        W8(OamPos + 1) = W8(0x52);
        W16(OamPos + 2) = 0x2C60;
        OamPos += 4;
    }
}

NATIVE(0xBCF236, draw_way, RTS, 0)
{
    ASSUME(cpu.db == 0xBC);                     /* draw_ways sets it: the places' tables are read through it */
    ASSUME(cpu.x < 0x100 && cpu.y < 0x100);     /* places are bytes of the lists, or the constants of the bends */
    ASSUME(OamPos >= OAM_BUFFER && OamPos <= 0x0400);
    draw_way(cpu.x, cpu.y, cpu.a);
}

/* $BCF15C: a list for each map: from, to, ...; 0 ends it. Drawn are those that are open. Three of them have bends, places $70-$73. */
void draw_ways(void)
{
#define ListAt W16(0x006C)
    ASSUME(W16(0x0002) < 13);                   /* MapShown: the table has 13 lists, and $BCF47B, which $80E1EB takes it from, only 0-12 */
    ASSUME(OamPos >= OAM_BUFFER && OamPos <= 0x0400);
    cpu.db = 0x80;
    u16 list = rom16(WAYS_OF_MAP + 2 * W16(0x0002));
    for (ListAt = 0;;) {
        u32 way = 0xBC0000 | (u16)(list + ListAt);
        ListAt += 2;
        W16(0x4C) = list;                       /* scratch */
        W16(0x4E) = 0x00BC;
        if (!rom16(way)) return;
        u16 from = rom8(way), to = rom8(way + 1);
        bool open = false;
        for (int i = 0; i < 4; i++) open |= W8(LINKS + 4 * from + i) == to;
        if (!open) continue;
        W16(0x5A) = from;
        W16(0x56) = to;
        if (from == 0xEE && to == 0xEA) { draw_way(0xEE, 0x70, 10); draw_way(0x70, 0x71, 14); draw_way(0x71, 0xEA, 18); }
        else if (from == 0x16 && to == 0x0C) { draw_way(0x16, 0x72, 2); draw_way(0x72, 0x0C, 6); }
        else if (from == 0xBF && to == 0xF4) { draw_way(0xBF, 0x73, 2); draw_way(0x73, 0xF4, 6); }
        else draw_way(from, to, 2);
    }
}
NATIVE(0xBCF15C, draw_ways, RTL, 0) { draw_ways(); }

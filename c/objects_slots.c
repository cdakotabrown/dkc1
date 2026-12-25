/* Slots of objects, and what an object needs while it is there: a lot of sprite tiles and a palette. docs/objects.md, "What an object holds" */
#include "objects.h"
#include "loader.h"

/* the colours of the sprites are taken from here instead in dark levels, where the loader has put darker ones (docs/loader.md) */
#define DARK_LEVEL   (LevelFlags & 0x0010)
#define DARK_PALETTES 0xA5AD            /* $7F2779 - $BC81CC */

/* $BDF27B: the palette at $8C gets the place $76 (0-$E) and one user, and its 15 colours are queued. What was there is forgotten, its users are not. */
static u16 load_palette(u16 place, u16 palette)
{
    ASSUME(place <= 0xE && PaletteQueueWrite < 16);
    W16(0x76) = place;
    W16(0x8C) = palette;
    u16 entry = PALETTE_QUEUE + 4 * PaletteQueueWrite, first_colour = 8 * place + 0x81;
    W16(entry) = DARK_LEVEL ? palette + DARK_PALETTES : palette;
    W16(entry + 2) = (u16)(first_colour << 8) | (DARK_LEVEL ? 0x7F : 0xBC);
    PaletteQueueWrite = (PaletteQueueWrite + 1) & 15;
    PALETTE_USERS(place)++;
    PALETTE_LOADED(place) = palette;
    return place;
}
NATIVE(0xBDF27B, load_palette, RTS, A | X | Y) { cpu.x = load_palette(W16(0x76), W16(0x8C)); cpu.a = cpu.x << 8; }

/* $BDF214: one more user for a palette of bank $BC; the result is for OBJ_ATTR. No place free: 0, the first palette, and it is not counted. */
u16 use_palette(u16 palette)
{
    ASSUME(palette >= 0x8000);                  /* an address in ROM; 0 would be found in every free place */
    int free = -1;
    W16(0x8C) = palette;
    for (u16 place = 0; place < 0x10; place += 2) {
        if (PALETTE_LOADED(place) == 0) {
            if (free < 0) W16(0x76) = free = place;
        } else if (PALETTE_LOADED(place) == palette && !(PALETTE_USERS(place) & 0x8000)) {
            PALETTE_USERS(place)++;
            return place << 8;
        }
    }
    return free < 0 ? 0 : load_palette(free, palette) << 8;
}
NATIVE(0xBDF214, use_palette, RTS, A | Y) { cpu.a = use_palette(cpu.a); }
NATIVE(0xBDF210, use_palette_far, RTL, A | Y) { cpu.a = use_palette(cpu.a); }

/* $BDF24F, $BDF269: other colours in the object's place, for all who use it */
static u16 palette_place(u16 object) { ASSUME(A_SLOT(object)); return OBJ_ATTR(object) >> 8 & 0xE; }
void change_palette(u16 object, u16 palette)
{
    u16 place = palette_place(object);
    W16(0x8C) = palette;
    W16(0x76) = place;
    if (PALETTE_LOADED(place) != palette) reload_palette(object, palette);
}
NATIVE(0xBDF24F, change_palette, RTL, 0) { change_palette(cpu.x, cpu.a); }

void reload_palette(u16 object, u16 palette)
{
    u16 place = load_palette(palette_place(object), palette);
    PALETTE_USERS(place)--;             /* load_palette has counted one */
}
NATIVE(0xBDF269, reload_palette, RTL, 0) { reload_palette(cpu.x, cpu.a); }

/* $BDF2EF: one user less for the palette in these attributes. The number can go below 0; such a place is free. */
void release_palette(u16 attr)
{
    u16 place = attr >> 8 & 0xE;
    if ((s16)--PALETTE_USERS(place) <= 0) PALETTE_LOADED(place) = 0;
}
NATIVE(0xBDF2EF, release_palette, RTS, Y) { release_palette(cpu.a); }
NATIVE(0xBDF2EB, release_palette_far, RTL, Y) { release_palette(cpu.a); }

/* ---- tiles: lots of 32 (two rows of 16), 4-14 are given out ---------------------------------------------- */
#define FIRST_LOT 0x08
#define LAST_LOT  0x1C

static void set_first_tile(u16 object, u16 lot) { ASSUME(A_SLOT(object)); OBJ_ATTR(object) = (OBJ_ATTR(object) & ~0x01FF) | (16 * lot & 0x01FF); }

/* $BDF35B: true: got one */
bool take_tiles(u16 object)
{
    for (u16 lot = LAST_LOT; lot >= FIRST_LOT; lot -= 2)
        if (TILES_OWNER(lot) == 0) {
            TILES_OWNER(lot) = object;
            set_first_tile(object, lot);
            return true;
        }
    return false;
}
NATIVE(0xBDF35B, take_tiles, RTS, C | X) { cpu.c = !take_tiles(cpu.x); }
NATIVE(0xBDF357, take_tiles_far, RTL, C | X) { cpu.c = !take_tiles(cpu.x); }

/* $BDF300: that many lots ($4C) side by side */
static bool take_many_tiles(u16 object, u16 count)
{
    ASSUME(count >= 1 && count <= 11);
    u16 found = 0;
    W16(0x4E) = count;
    for (u16 lot = LAST_LOT; lot >= FIRST_LOT; lot -= 2) {
        found = TILES_OWNER(lot) ? 0 : found + 1;
        W16(0x4C) = count - found;
        if (found < count) continue;
        set_first_tile(object, lot);
        for (; count; count--, lot += 2) TILES_OWNER(lot) = object;
        W16(0x4E) = 0;
        return true;
    }
    return false;
}
NATIVE(0xBDF300, take_many_tiles, RTS, C) { cpu.c = !take_many_tiles(cpu.x, W16(0x4C)); }

/* $BDF383: is any lot free? */
bool tiles_left(void)
{
    for (u16 lot = LAST_LOT; lot >= FIRST_LOT; lot -= 2) if (TILES_OWNER(lot) == 0) return true;
    return false;
}
NATIVE(0xBDF383, tiles_left, RTL, C) { cpu.c = !tiles_left(); }

/* $BDF3A1: the lot of the object's first tile. Quirk: of several lots the others stay taken; only $81D894 gives back all. */
void free_tiles(u16 object) { ASSUME(A_SLOT(object)); TILES_OWNER(OBJ_ATTR(object) >> 4 & 0x1E) = 0; }
NATIVE(0xBDF3A1, free_tiles, RTS, X) { free_tiles(cpu.x); }
NATIVE(0xBDF39D, free_tiles_far, RTL, X) { free_tiles(cpu.x); }

/* ---- slots ------------------------------------------------------------------------------------------------ */
/* NewObject = the first free slot from `first` on, before `end`; none: 0 */
static bool find_slot(u16 first, u16 end)
{
    for (NewObject = first; NewObject != end; NewObject += 2) if (OBJ_TYPE(NewObject) == 0) return true;
    NewObject = 0;
    return false;
}
static bool find_listed_slot(u16 first, u16 end)
{
    if (!find_slot(first, end)) return false;
    OBJ_LIST_PLACE(NewObject) = NOT_FROM_LIST;      /* who makes it from the level's list changes that */
    return true;
}

/* $BDF3B7: for an object that can be touched */
bool new_object(void) { return find_listed_slot(0x02, 0x1E); }
NATIVE(0xBDF3B7, new_object, RTS, X | C | Y) { cpu.c = !new_object(); cpu.x = NewObject ? NewObject : 0x1E; }
NATIVE(0xBDF3B3, new_object_far, RTL, X | C | Y) { cpu.c = !new_object(); cpu.x = NewObject ? NewObject : 0x1E; }

/* $BDF3D8: for one that is only seen */
bool new_quiet_object(void) { return find_listed_slot(0x1E, 0x34); }
NATIVE(0xBDF3D8, new_quiet_object, RTS, X | C | Y) { cpu.c = !new_quiet_object(); cpu.x = NewObject ? NewObject : 0x34; }
NATIVE(0xBDF3D4, new_quiet_object_far, RTL, X | C | Y) { cpu.c = !new_quiet_object(); cpu.x = NewObject ? NewObject : 0x34; }

/* $BDF4B8 */
bool new_small_object(void) { return find_slot(0x34, 0x74); }
NATIVE(0xBDF4B8, new_small_object, RTS, C | Y) { cpu.c = !new_small_object(); }
NATIVE(0xBDF4B4, new_small_object_far, RTL, C | Y) { cpu.c = !new_small_object(); }

/* $BDF408, $BDF3F5, $BDF419: with tiles. When there are none left the slot stays free, but NewObject names it all the same. */
bool new_object_with_tiles(void)
{
    if (!new_object()) return false;
    OBJ_LOADED(NewObject) = 0;
    return take_tiles(NewObject);
}
NATIVE(0xBDF408, new_object_with_tiles, RTL, C | Y | X) { cpu.c = !new_object_with_tiles(); cpu.x = NewObject ? NewObject : 0x1E; }

bool new_object_with_many_tiles(u16 lots)
{
    W16(0x4C) = lots;
    if (!new_object()) return false;
    OBJ_LOADED(NewObject) = 0;
    return take_many_tiles(NewObject, lots);
}
NATIVE(0xBDF3F5, new_object_with_many_tiles, RTL, C | Y | X) { cpu.c = !new_object_with_many_tiles(cpu.a); cpu.x = NewObject ? NewObject : 0x1E; }

bool new_quiet_object_with_tiles(void)
{
    if (!new_quiet_object()) return false;
    OBJ_LOADED(NewObject) = 0;
    return take_tiles(NewObject);
}
NATIVE(0xBDF419, new_quiet_object_with_tiles, RTL, C | Y | X) { cpu.c = !new_quiet_object_with_tiles(); cpu.x = NewObject ? NewObject : 0x34; }

/* ---- away with it ----------------------------------------------------------------------------------------- */
/* $BDF49D: only the slot; for one without tiles and palette of its own */
void clear_slot(void) { ASSUME(A_SLOT(CurObject)); OBJ_TYPE(CurObject) = 0; OBJ_LIST_PLACE(CurObject) = 0; }
NATIVE(0xBDF49D, clear_slot, RTL, X | Y) { clear_slot(); cpu.x = CurObject; }

/* $BDF498: it had no palette of its own */
void remove_object_keep_palette(void) { free_tiles(CurObject); clear_slot(); }
NATIVE(0xBDF498, remove_object_keep_palette, RTL, X) { remove_object_keep_palette(); cpu.x = CurObject; }

/* $BDF48B */
void remove_object(void)
{
    ASSUME(A_SLOT(CurObject));
    if (OBJ_TYPE(CurObject) == 0) return;
    release_palette(OBJ_ATTR(CurObject));
    remove_object_keep_palette();
}
NATIVE(0xBDF48B, remove_object, RTL, X) { remove_object(); cpu.x = CurObject; }

/* $BDF4A6: tiles and place in the list are kept */
void remove_object_keep_tiles(void) { ASSUME(A_SLOT(CurObject)); release_palette(OBJ_ATTR(CurObject)); OBJ_TYPE(CurObject) = 0; }
NATIVE(0xBDF4A6, remove_object_keep_tiles, RTL, X) { remove_object_keep_tiles(); cpu.x = CurObject; }

/* $BDF460: for types whose objects all use the same tiles (command $94 of the scripts): the last one gives them back */
void remove_sharing_object(void)
{
    ASSUME(A_SLOT(CurObject));
    u16 type = OBJ_TYPE(CurObject);
    for (u16 other = 2; other < 0x34; other += 2)
        if (OBJ_TYPE(other) == type && other != CurObject) {
            release_palette(OBJ_ATTR(CurObject));
            clear_slot();
            return;
        }
    remove_object();
}
NATIVE(0xBDF460, remove_sharing_object, RTL, X) { remove_sharing_object(); cpu.x = CurObject; }

/* ---- out of the picture? ---------------------------------------------------------------------------------- */
/* Between `margin` left of the camera and `width` further right. Quirk: with the camera less than `margin` from the start of the level, x from -margin to -1 counts as outside. */
static bool left_of(u16 margin, u16 x)
{
    u16 left = CameraX - margin;
    return left >= 0xFC00 ? x > left : x <= left;
}
static u16 current_x(void) { ASSUME(A_SLOT(CurObject)); return OBJ_X(CurObject); }
static bool beside(u16 margin, u16 width, u16 x) { return left_of(margin, x) || x > (u16)(CameraX - margin + width); }

/* Up and down: the object's height from the top of the level, and `below` more, against the camera */
static bool above_or_below(u16 below, u16 height)
{
    u16 y = ScreenBottom + below - OBJ_Y(CurObject);
    W16(0x76) = y;
    return (s16)(CameraY - y) >= 0 || (s16)(CameraY + height - y) < 0;
}

/* $BDF7AE: 32 pixels around the picture */
bool out_of_picture(void) { return beside(0x20, 0x140, current_x()) || above_or_below(0x20, 0x120); }
NATIVE(0xBDF7AE, out_of_picture, RTS, C | X) { cpu.c = out_of_picture(); cpu.x = CurObject; }
NATIVE(0xBDF7F2, out_of_picture_far, RTL, C | X) { cpu.c = out_of_picture(); cpu.x = CurObject; }

/* $BDF7F6: 128 to the sides */
bool far_out_of_picture(void) { return beside(0x80, 0x200, current_x()) || above_or_below(0x20, 0x120); }
NATIVE(0xBDF7F6, far_out_of_picture, RTS, C | X) { cpu.c = far_out_of_picture(); cpu.x = CurObject; }

/* $BDF83E: 192 to the sides, any height */
bool far_beside_picture(void) { return beside(0xC0, 0x280, current_x()); }
NATIVE(0xBDF83E, far_beside_picture, RTS, C) { cpu.c = far_beside_picture(); }
NATIVE(0xBDF867, far_beside_picture_far, RTL, C) { cpu.c = far_beside_picture(); }

/* $BDF773: nothing is asked about the right side */
static bool left_or_above_or_below(void) { return left_of(0x20, current_x()) || above_or_below(0x80, 0x180); }
NATIVE(0xBDF773, left_or_above_or_below, RTS, C) { cpu.c = left_or_above_or_below(); }

/* $BDF721: above the picture it may be as high as it likes within the level (y < 512) */
static bool beside_or_below(void)
{
    u16 object = CurObject, y = ScreenBottom + 0x20 - OBJ_Y(object);
    if (beside(0x20, 0x140, current_x())) return true;
    if (!(y & 0x8000)) {
        W16(0x76) = y;
        if ((s16)(CameraY - y) < 0) return (s16)(CameraY + 0x120 - y) < 0;
    }
    return OBJ_Y(object) >= 0x200;
}
NATIVE(0xBDF721, beside_or_below, RTS, C) { cpu.c = beside_or_below(); }

/* $BDF87D: falling: below the picture; rising: above it */
static bool flown_out(void)
{
    ASSUME(A_SLOT(CurObject));
    u16 y = ScreenBottom + 0x40 - OBJ_Y(CurObject);
    W16(0x76) = y;
    return OBJ_SPEED_Y(CurObject) & 0x8000 ? (s16)(CameraY + 0x160 - y) < 0 : (s16)(CameraY - y) >= 0;
}
NATIVE(0xBDF87D, flown_out, RTS, C) { cpu.c = flown_out(); }

/* Away with it when it is outside */
void remove_if_out(void) { if (out_of_picture()) remove_object(); }
NATIVE(0xBDF436, remove_if_out, RTL, 0) { remove_if_out(); }
void remove_if_far_out(void) { if (far_out_of_picture()) remove_object(); }
NATIVE(0xBDF44A, remove_if_far_out, RTL, 0) { remove_if_far_out(); }
void remove_if_left_or_above_or_below(void) { if (left_or_above_or_below()) remove_object(); }
NATIVE(0xBDF42A, remove_if_left_or_above_or_below, RTL, 0) { remove_if_left_or_above_or_below(); }
void remove_if_beside_or_below(void) { if (beside_or_below()) remove_object(); }
NATIVE(0xBDF430, remove_if_beside_or_below, RTL, 0) { remove_if_beside_or_below(); }
void clear_slot_if_out(void) { if (out_of_picture()) clear_slot(); }
NATIVE(0xBDF450, clear_slot_if_out, RTL, 0) { clear_slot_if_out(); }
void remove_sharing_if_out(void) { if (out_of_picture()) remove_sharing_object(); }
NATIVE(0xBDF45A, remove_sharing_if_out, RTL, 0) { remove_sharing_if_out(); }
void remove_sharing_if_flown_out(void) { if (flown_out()) remove_sharing_object(); }
NATIVE(0xBDF86B, remove_sharing_if_flown_out, RTL, 0) { remove_sharing_if_flown_out(); }
void remove_if_flown_out(void) { if (flown_out()) remove_object(); }
NATIVE(0xBDF874, remove_if_flown_out, RTL, 0) { remove_if_flown_out(); }

/* $BDF43C: it counts as collected then. Nobody was seen to run this. */
void collect_if_out(void) { if (out_of_picture()) { mark_collected(); remove_object(); } }
NATIVE(0xBDF43C, collect_if_out, RTL, 0) { collect_if_out(); }

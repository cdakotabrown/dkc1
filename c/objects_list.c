/* The level's list of objects: who appears when the camera comes near, and who goes back into the list. docs/objects.md, "The level's list" */
#include "objects.h"
#include "loader.h"

/* an entry, 8 bytes in bank $BD: kind, x, y, and what the kind wants (mostly a script of $B5). Kind 0 ends the list. */
enum { KIND = 0, AT_X = 2, AT_Y = 4, WHAT = 6, ENTRY_SIZE = 8 };
enum { GROUP = 5, PARTS = 9, GROUP_PLACE = 12 };
enum { LEVELS = 229 };
static u16 entry16(u16 entry, u16 field) { ASSUME(entry >= 0x8000 && entry <= 0xFFF8); return rom16(0xBD0000 | (u16)(entry + field)); }
static u16 level_list(void) { ASSUME(LevelNumber < LEVELS); return rom16(0xBD8000 + 2 * LevelNumber); }

#define GONE(number)  W8(0x192B + entry_number(number))     /* offset of the object that was made from the entry, or not 0: it does not come (again) */

static u16 entry_number(u16 number) { ASSUME(number < 0x100); return number; }      /* 256 bytes; the longest list is shorter */

/* where the search stands: [0] the present part of the list, [2] the part that is being entered */
#define LIST_PLACE(part)  W16(0x00A0 + (part))
#define LIST_FIRST(part)  W16(0x1E07 + (part))
#define LIST_LAST(part)   W16(0x1E0B + (part))
#define ListEntry         W16(0x00A4)
#define MakeLeft          W16(0x00EF)
#define MakeRight         W16(0x00F1)
#define ListParts         W16(0x1E03)
#define ListPartEntered   W16(0x1E05)
#define MakeCountdown     W16(0x1E13)
#define BossNumber        W16(0x1E0F)

/* $BDF8AC */
void set_make_range(void)
{
    u16 left = CameraX - 0x20;
    MakeLeft = left >= 0xFC00 ? 0 : left;
    MakeRight = MakeLeft + 0x140;
}
NATIVE(0xBDF8AC, set_make_range, RTS, Y) { set_make_range(); }
NATIVE(0xBDF8A8, set_make_range_far, RTL, 0) { set_make_range(); }

/* ---- making objects ------------------------------------------------------------------------------------------- */
static void run_script(u16 script) { set_up_new(script); cpu.db = 0xBD; }

/* what all of them get from the entry */
static void set_from_entry(u16 entry)
{
    u16 object = NewObject;
    GONE(ListEntry) = object;
    OBJ_LIST_PLACE(object) = ListEntry;
    OBJ_X(object) = entry16(entry, AT_X);
    OBJ_Y(object) = entry16(entry, AT_Y);
    OBJ_LAYER(object) = 0xEC;
    OBJ_MESSAGE(object) = 0;
    OBJ_CONTACT(object) = 0;
    OBJ_PICTURE(object) = 0;
    OBJ_LOADED(object) = 0;
}

static void make_from_entry(u16 entry)
{
    set_from_entry(entry);
    OBJ_FRAC_X(NewObject) = 0;
    OBJ_FRAC_Y(NewObject) = 0;
    OBJ_TOUCHES(NewObject) = 0;
    run_script(entry16(entry, WHAT));
    if (ShowOnly) {
        OBJ_TYPE(NewObject) = 3;
        OBJ_OWN1(NewObject) = OBJ_PICTURE(NewObject);
        OBJ_CONTACT(NewObject) = 0;
    }
}

/* $BDFA91: with tiles of its own */
static void make_from_list(u16 entry) { if (!GONE(ListEntry) && new_object_with_tiles()) make_from_entry(entry); }
/* $BDFB48: without; not everything is cleared for it */
static void make_from_list_without_tiles(u16 entry)
{
    if (GONE(ListEntry) || !new_object()) return;
    set_from_entry(entry);
    run_script(entry16(entry, WHAT));
}

/* Is the entry within the camera's surroundings? */
static bool in_reach(u16 entry, u16 left, u16 width) { u16 x = entry16(entry, AT_X); return left < x && (u16)(left + width) >= x; }
static bool at_height(u16 y)
{
    W16(0x76) = y;
    return (s16)(CameraY - y) < 0 && (s16)(CameraY + 0x120 - y) >= 0;
}
static u16 entry_height(u16 entry) { return ScreenBottom + 0x20 - entry16(entry, AT_Y); }

#define IS_KIND(n) ASSUME(entry16(cpu.y, KIND) == (n))         /* the table of the kinds is the only way in; kind 1 has two more */

/* The kinds of entries. Result: false when this one is not reached yet; then none behind it is looked at. */
/* $BDFA83 */
static bool kind_1_plain(u16 entry)
{
    if (MakeLeft >= entry16(entry, AT_X) || MakeRight < entry16(entry, AT_X)) return false;
    make_from_list(entry);
    return true;
}
/* also where the original goes on with kinds 6 (falls into it at $BDFA81) and 11 ($BDF9C1) */
NATIVE(0xBDFA83, kind_1_plain, RTS, C) { u16 kind = entry16(cpu.y, KIND); ASSUME(kind == 1 || kind == 6 || kind == 11); cpu.c = kind_1_plain(cpu.y); }

/* $BDFB2F */
static bool kind_2_without_tiles(u16 entry)
{
    u16 left = CameraX - 0x20;
    if (!in_reach(entry, left & 0x8000 ? MakeLeft : left, 0x140)) return false;
    make_from_list_without_tiles(entry);
    return true;
}
NATIVE(0xBDFB2F, kind_2_without_tiles, RTS, C) { IS_KIND(2); cpu.c = kind_2_without_tiles(cpu.y); }

/* $BDFA0A: only just outside of the picture, so that nobody sees it appear */
static bool kind_3_at_the_edge(u16 entry)
{
    if (!in_reach(entry, CameraX - 0x20, 0x140)) return false;
    if (!in_reach(entry, CameraX - 0x14, 0x128)) make_from_list(entry);
    return true;
}
NATIVE(0xBDFA0A, kind_3_at_the_edge, RTS, C) { IS_KIND(3); cpu.c = kind_3_at_the_edge(cpu.y); }

/* $BDFA36 */
static bool kind_4_early(u16 entry)
{
    if (!in_reach(entry, CameraX - 0x54, 0x1A8)) return false;
    make_from_list(entry);
    return true;
}
NATIVE(0xBDFA36, kind_4_early, RTS, C) { IS_KIND(4); cpu.c = kind_4_early(cpu.y); }

/* $BDFA53 */
static bool kind_6_at_height(u16 entry)
{
    if (!in_reach(entry, CameraX - 0x20, 0x140)) return false;
    return at_height(entry_height(entry)) ? kind_1_plain(entry) : true;
}
NATIVE(0xBDFA53, kind_6_at_height, RTS, C) { IS_KIND(6); cpu.c = kind_6_at_height(cpu.y); }

/* $BDF994 */
static bool kind_7_early_without_tiles(u16 entry)
{
    if (!in_reach(entry, CameraX - 0xC0, 0x280)) return false;
    make_from_list_without_tiles(entry);
    return true;
}
NATIVE(0xBDF994, kind_7_early_without_tiles, RTS, C) { IS_KIND(7); cpu.c = kind_7_early_without_tiles(cpu.y); }

/* $BDFD22: calls the routine named in the entry, once */
static bool kind_8_event(u16 entry)
{
    if (!in_reach(entry, CameraX - 0x20, 0x140)) return false;
    if (GONE(ListEntry)) return true;
    GONE(ListEntry) = 1;
    cpu.x = cpu.y = entry;
    original(0xBD0000 | entry16(entry, WHAT), RTS);
    return true;
}
NATIVE(0xBDFD22, kind_8_event, RTS, C) { IS_KIND(8); cpu.c = kind_8_event(cpu.y); }

/* $BDFE51: the head of a list in parts, see enter_part */
static bool kind_9_parts(void) { return true; }
NATIVE(0xBDFE51, kind_9_parts, RTS, C) { IS_KIND(9); cpu.c = kind_9_parts(); }

/* $BDFCEE: starts a countdown, once */
static bool kind_10_countdown(u16 entry)
{
    if (!in_reach(entry, CameraX - 0x20, 0x140)) return false;
    if (!GONE(ListEntry)) {
        GONE(ListEntry) = 1;
        MakeCountdown = entry16(entry, WHAT);
    }
    return true;
}
NATIVE(0xBDFCEE, kind_10_countdown, RTS, C) { IS_KIND(10); cpu.c = kind_10_countdown(cpu.y); }

/* $BDF9AF: only when the countdown has passed the number in front of the script */
static bool kind_11_later(u16 entry)
{
    if ((s16)(rom16(0xB50000 | (u16)(entry16(entry, WHAT) - 2)) - MakeCountdown) >= 0) return true;
    return kind_1_plain(entry);
}
NATIVE(0xBDF9AF, kind_11_later, RTS, C) { IS_KIND(11); cpu.c = kind_11_later(cpu.y); }

/* $BDF924: with two lots of tiles, wherever it is */
static bool kind_13_large(u16 entry)
{
    if (!GONE(ListEntry) && new_object_with_many_tiles(2)) make_from_entry(entry);
    return true;
}
NATIVE(0xBDF924, kind_13_large, RTS, C) { IS_KIND(13); cpu.c = kind_13_large(cpu.y); }

/* $BDF8F7 */
static bool kind_14_quiet(u16 entry)
{
    if (!in_reach(entry, CameraX - 0x20, 0x140)) return false;
    if (!GONE(ListEntry) && new_quiet_object()) make_from_entry(entry);
    return true;
}
NATIVE(0xBDF8F7, kind_14_quiet, RTS, C) { cpu.c = kind_14_quiet(cpu.y); }      /* no list has the kind, so nothing is asked of the entry: the routine does not read its kind */
/* $BDF8F4, $BDF8F6: the table's entries for the kinds 0 and 12. 0 is never called: $BDFE8D leaves at a 0 before it looks into the table. 12 stands only in groups, where nothing looks it up;
 * in a list it would end the search like an entry that is not reached, with the carry that the doubling of the kind left clear. */
NATIVE(0xBDF8F4, unused_kind_0, RTS, C) { cpu.c = 0; }
NATIVE(0xBDF8F6, unused_kind_12, RTS, 0) { }

/* $BDF9C4: as 6, right at the start and the top of the level, too */
static bool kind_15_at_height(u16 entry)
{
    u16 left = CameraX - 0x20, y = entry_height(entry);
    if (!in_reach(entry, left >= 0xF000 ? 0 : left, 0x140)) return false;
    if (at_height(y & 0x8000 ? 0 : y)) make_from_list(entry);
    return true;
}
NATIVE(0xBDF9C4, kind_15_at_height, RTS, C) { IS_KIND(15); cpu.c = kind_15_at_height(cpu.y); }

/* $BDFAFD */
static bool kind_16_at_height_without_tiles(u16 entry)
{
    if (!in_reach(entry, CameraX - 0x20, 0x140)) return false;
    if (at_height(entry_height(entry))) make_from_list_without_tiles(entry);
    return true;
}
NATIVE(0xBDFAFD, kind_16_at_height_without_tiles, RTS, C) { IS_KIND(16); cpu.c = kind_16_at_height_without_tiles(cpu.y); }

/* ---- groups: the entry (kind 5) names the head of a list of its own, whose entries follow in the numbering ---- */
/* $BDFC7B: one of the group, number ListEntry. NewObject: it, or 0 */
static void make_one_of_group(u16 entry)
{
    NewObject = 0;
    if (GONE(ListEntry)) return;
    if (entry16(entry, KIND) != GROUP_PLACE) {
        if (new_object_with_tiles()) make_from_entry(entry);
    } else if (new_quiet_object()) {
        set_from_entry(entry);
        OBJ_TYPE(NewObject) = 0x5B;             /* does nothing */
    }
}
NATIVE(0xBDFC7B, make_one_of_group, RTS, 0) { ASSUME(cpu.y != 0 && entry16(cpu.y, KIND) != 0 && entry16(cpu.y, KIND) <= 16 && W16(0x78) <= cpu.y); make_one_of_group(cpu.y); }

static u16 last_of_group(u16 entry) { while (entry16(entry, ENTRY_SIZE + KIND)) entry += ENTRY_SIZE; return entry; }

/* $BDFB98: they all come together, as soon as the picture reaches one, and an invisible object of type $44 stands for the group */
static bool kind_5_group(u16 entry)
{
    if (GONE(ListEntry)) return true;
    u16 first = entry16(entry, WHAT) + ENTRY_SIZE, left = CameraX - 0x20;
    W16(0x76) = entry;
    if ((u16)(CameraX + 0x120) < entry16(first, AT_X)) return false;
    W16(0x78) = first;
    u16 last_x = entry16(last_of_group(first), AT_X);
    if (left >= 0xFC00 ? left < last_x : left >= last_x) return false;
    if (!new_object()) return false;
    OBJ_TYPE(NewObject) = 0x44;
    OBJ_LIST_PLACE(NewObject) = ListEntry;
    OBJ_CONTACT(NewObject) = 0;
    OBJ_PICTURE(NewObject) = 0;
    OBJ_LOADED(NewObject) = 0;
    GONE(ListEntry) = 0xFF;
    u16 number = ListEntry;
    ListEntry += (u16)(first - entry) >> 3;
    for (u16 one = first; entry16(one, KIND); one += ENTRY_SIZE, ListEntry++) {
        make_one_of_group(one);
        if (NewObject) OBJ_LIST_PLACE(NewObject) = -OBJ_LIST_PLACE(NewObject);     /* negative: goes only with the group */
    }
    ListEntry = number;
    return true;
}
NATIVE(0xBDFB98, kind_5_group, RTS, C) { IS_KIND(5); cpu.c = kind_5_group(cpu.y); }

/* ---- the search ------------------------------------------------------------------------------------------- */
static bool look_at_entry(u16 entry)
{
    ASSUME(entry16(entry, KIND) <= 16);
    switch (entry16(entry, KIND)) {
    case 1:  return kind_1_plain(entry);
    case 2:  return kind_2_without_tiles(entry);
    case 3:  return kind_3_at_the_edge(entry);
    case 4:  return kind_4_early(entry);
    case 5:  return kind_5_group(entry);
    case 6:  return kind_6_at_height(entry);
    case 7:  return kind_7_early_without_tiles(entry);
    case 8:  return kind_8_event(entry);
    case 9:  return kind_9_parts();
    case 10: return kind_10_countdown(entry);
    case 11: return kind_11_later(entry);
    case 13: return kind_13_large(entry);
    case 14: return kind_14_quiet(entry);
    case 15: return kind_15_at_height(entry);
    case 16: return kind_16_at_height_without_tiles(entry);
    }
    return false;                               /* 0 the end; 12 only stands in groups */
}

/* $BDFE8A */
static void look_at_list(u16 entry)
{
    while (look_at_entry(entry)) { entry += ENTRY_SIZE; ListEntry++; }
}
NATIVE(0xBDFE8A, look_at_list, RTS, 0) { ASSUME(cpu.y >= level_list()); look_at_list(cpu.y); }

/* $BDFE99: LIST_PLACE goes to the first entry right of the camera's left side, from where it stood; the result is the entry */
static u16 follow_camera(u16 part)
{
    u16 left = CameraX < 0x20 ? 0 : CameraX - 0x20;
    u16 list = level_list(), entry = list + ENTRY_SIZE * LIST_PLACE(part);
    W16(0x76) = list;
    W16(0x78) = left;
    if (entry16(entry, KIND) == 0 || left < entry16(entry, AT_X)) {
        do {
            if (LIST_PLACE(part) == LIST_FIRST(part)) return entry;
            entry -= ENTRY_SIZE;
            LIST_PLACE(part)--;
        } while (left < entry16(entry, AT_X));
        if (entry16(entry, KIND) == GROUP) return entry;        /* a group begins left of the picture and may reach into it */
    }
    while (entry16(entry, KIND) && LIST_PLACE(part) != LIST_LAST(part)) {
        LIST_PLACE(part)++;
        entry += ENTRY_SIZE;
        if (left < entry16(entry, AT_X)) break;
    }
    return entry;
}
NATIVE(0xBDFE99, follow_camera, RTS, X | Y) { ASSUME(cpu.x == 0 || cpu.x == 2); cpu.y = follow_camera(cpu.x); }

/* Levels on several floors: the list begins with an entry of kind 9, which names a table of the passages between the floors, from below:
 * the floor below the passage (first number, last number), x, y, the floor above. ListParts: the passages below and above the camera, counted from 1. */
enum { FLOOR_BELOW = 0, FLOOR_ABOVE = 6 };

/* $BDFFB5: the passage with this number (0: none), if it is in the picture; else 0 */
static u16 passage_in_picture(u16 head, u8 number)
{
    if (number == 0) return 0;
    u16 passage = entry16(head, WHAT) + ENTRY_SIZE * (number - 1);
    if (entry16(passage, KIND) == 0) return 0;
    u16 left = CameraX < 0x20 ? 0 : CameraX - 0x20, x = entry16(passage, AT_X);
    if (left >= x || x - left > 0x140) return 0;
    u16 y = ScreenBottom - entry16(passage, AT_Y), top = CameraY - 0x20;
    W16(0x76) = y;
    return top < y && y - top <= 0x120 ? passage : 0;
}
NATIVE(0xBDFFB5, passage_in_picture, RTS, X | Y | C) { ASSUME(entry16(cpu.x, KIND) == PARTS); u16 p = passage_in_picture(cpu.x, cpu.a); u16 number = cpu.a & 0xFF; if (number) cpu.y = entry16(cpu.x, WHAT) + ENTRY_SIZE * (number - 1); cpu.c = p != 0; }

static u16 other_floor(u16 passage)
{
    u16 below = entry16(passage, FLOOR_BELOW);
    return (u8)below == (u8)LIST_FIRST(0) ? entry16(passage, FLOOR_ABOVE) : below;
}

static u16 swap_bytes(u16 w) { return (u16)(w << 8) | w >> 8; }

/* $BDFF00: near a passage the lists of both floors are looked at, until the camera has left it to one side or the other */
static void watch_passages(void)
{
    u16 passage = ListPartEntered;
    if (passage == 0) {
        u16 head = level_list();
        passage = passage_in_picture(head, ListParts);
        if (!passage) passage = passage_in_picture(head, ListParts >> 8);
        if (!passage) return;
        ListPartEntered = passage;
        u16 floor = other_floor(passage);
        W8(0x1E09) = W8(0x00A2) = floor;
        W8(0x1E0D) = floor >> 8;
        return;
    }
    u16 left = CameraX < 0x20 ? 1 : CameraX - 0x20, x = entry16(passage, AT_X);
    bool above = left >= x, changed;
    if (!above && x - left <= 0x140) {
        u16 y = ScreenBottom - entry16(passage, AT_Y), top = CameraY - 0x20;
        W16(0x76) = y;
        if (top < y) {
            if (y - top <= 0x120) return;       /* still there */
            above = true;
        }
    }
    if (above) {
        changed = (entry16(passage, FLOOR_BELOW) & 0xFF) == LIST_FIRST(0);
        if (changed) ListParts = swap_bytes(ListParts + 2);
    } else {
        changed = (entry16(passage, FLOOR_ABOVE) & 0xFF) == LIST_FIRST(0);
        if (changed) ListParts = swap_bytes(ListParts) - 2;
    }
    if (changed) {
        LIST_FIRST(0) = LIST_FIRST(2);
        LIST_LAST(0) = LIST_LAST(2);
        LIST_PLACE(0) = LIST_PLACE(2);
    }
    LIST_PLACE(2) = 0;
    ListPartEntered = 0;
}
NATIVE(0xBDFF00, watch_passages, RTS, 0) { watch_passages(); }

/* $BDFE53 */
static void look_for_objects(void)
{
    cpu.db = 0xBD;
    if (ListParts) {
        watch_passages();
        if (LIST_PLACE(2)) {
            u16 entry = follow_camera(2);
            ListEntry = LIST_PLACE(2);
            NewObject = 0;
            look_at_list(entry);
            if (NewObject) return;              /* the other floor's objects come in the next frame */
        }
    }
    u16 entry = follow_camera(0);
    ListEntry = LIST_PLACE(0);
    look_at_list(entry);
}
NATIVE(0xBDFE53, look_for_objects, RTL, 0) { look_for_objects(); }

/* $BDF8C4: once per frame */
void make_objects(void)
{
    if (MakeCountdown) MakeCountdown--;
    set_make_range();
    look_for_objects();
}
NATIVE(0xBDF8C4, make_objects, RTL, 0) { make_objects(); }

/* $BDFDD7: when a level begins */
void start_object_list(void)
{
    cpu.db = 0xBD;
    ListParts = 0;
    LIST_FIRST(0) = 0;
    LIST_LAST(0) = 0xFFFF;
    u16 head = level_list();
    if (entry16(head, KIND) != PARTS) return;
    u16 passages = entry16(head, WHAT), height = ScreenBottom - CameraY, below = 0;
    do {
        if (height < entry16(passages + ENTRY_SIZE * below, AT_Y)) break;
        below++;
    } while (entry16(passages + ENTRY_SIZE * below, KIND));
    W16(0x76) = below;
    ListParts = (u16)(below + 1) << 8 | below;
    u16 passage = passages + ENTRY_SIZE * below;
    u16 floor = entry16(passage, KIND) ? entry16(passage, FLOOR_BELOW) : entry16(passage - ENTRY_SIZE, FLOOR_ABOVE);
    LIST_LAST(0) = LIST_LAST(2) = floor >> 8;
    W8(0x1E07) = W8(0x1E09) = W8(0x00A0) = floor;
}
NATIVE(0xBDFDD7, start_object_list, RTL, 0) { start_object_list(); }

/* ---- events (entries of kind 8) ------------------------------------------------------------------------------ */
#define Weather  W16(0x1DF3)            /* probably: 0-5, and bits; what falls or shines in the level (area levelrun) */
#define Weather2 W16(0x1DF5)
static void event_1DF5_on(void)  { Weather2 = 0x1F; }
NATIVE(0xBDFD53, event_1DF5_on, RTS, 0) { event_1DF5_on(); }
static void event_1DF5_off(void) { Weather2 = 0; }
NATIVE(0xBDFD5A, event_1DF5_off, RTS, 0) { event_1DF5_off(); }
static void event_bit_0_off(void) { Weather &= ~1; }
NATIVE(0xBDFD68, event_bit_0_off, RTS, 0) { event_bit_0_off(); }
/* from now on new palettes are the dark ones */
static void event_dark(void)  { Weather |= 2;  LevelFlags |= 0x0010; }
NATIVE(0xBDFD72, event_dark, RTS, 0) { event_dark(); }
static void event_light(void) { Weather &= ~2; LevelFlags &= ~0x0010; }
NATIVE(0xBDFD85, event_light, RTS, 0) { event_light(); }
static void event_weather(u16 which) { Weather = which; }
NATIVE(0xBDFD98, event_weather_0, RTS, 0) { event_weather(0); }
NATIVE(0xBDFD9D, event_weather_1, RTS, 0) { event_weather(1); }
NATIVE(0xBDFDA2, event_weather_2, RTS, 0) { event_weather(2); }
NATIVE(0xBDFDA7, event_weather_3, RTS, 0) { event_weather(3); }
NATIVE(0xBDFDAC, event_weather_4, RTS, 0) { event_weather(4); }
static void event_weather_5(void) { event_weather(5); make_without_tiles(0x8C1B); cpu.db = 0xBD; }
NATIVE(0xBDFDB3, event_weather_5, RTS, 0) { event_weather_5(); }
static void event_bit_2_off(void) { Weather &= ~4; }
NATIVE(0xBDFDCD, event_bit_2_off, RTS, 0) { event_bit_2_off(); }
/* $BDFD5E and $BDFDC3: the two that turn bit 0 (rain) and bit 2 (lightning) on, ten bytes each between the others. None of the 112 entries of kind 8 in the 229 lists names them, and no
 * other code does: nothing reaches them. (The listing has them as data until cfg/entries.d/objects.txt names them.) Without $BDFDC3 nothing turns bit 2 on alone, so $819079 never
 * makes the lightning (type $4E). */
static void unused_event_bit_0_on(void) { Weather |= 1; }
NATIVE(0xBDFD5E, unused_event_bit_0_on, RTS, 0) { unused_event_bit_0_on(); }
static void unused_event_bit_2_on(void) { Weather |= 4; }
NATIVE(0xBDFDC3, unused_event_bit_2_on, RTS, 0) { unused_event_bit_2_on(); }

/* ---- back into the list ------------------------------------------------------------------------------------- */
/* $BDF6CB: gone, and the entry may make it again. Without a look at whether it came from the list at all. */
static void forget_entry(void)
{
    ASSUME(A_SLOT(CurObject));
    W16(0x76) = level_list();                   /* left from a calculation whose result nobody uses */
    u16 number = OBJ_LIST_PLACE(CurObject);
    if (number != NOT_FROM_LIST) GONE(number) = 0;      /* else the original writes to a place in ROM */
}
void put_back(void) { forget_entry(); remove_object(); }
NATIVE(0xBDF6CB, put_back, RTL, X) { put_back(); cpu.x = CurObject; }
void put_back_slot(void) { forget_entry(); clear_slot(); }
NATIVE(0xBDF6F6, put_back_slot, RTL, 0) { put_back_slot(); }

/* the object that came from this entry of a group and is still there, or 0 */
static u16 member_of_group(u16 number)
{
    u16 object = GONE(number), place = OBJ_LIST_PLACE(object);
    if (!(place & 0x8000)) return 0;
    W16(0x4C) = -place;
    return (u16)-place == number ? object : 0;
}

/* $BDF59A: the current object stands for a group. All of it goes when neither an entry of it nor one of its objects is near. */
static bool put_back_group(u16 entry)
{
    u16 first = entry16(entry, WHAT) + ENTRY_SIZE, left = CameraX - 0x20;
    W16(0x76) = entry;
    W16(0x78) = first;
    if ((u16)(CameraX + 0x120) >= entry16(first, AT_X)) {
        u16 last_x = entry16(last_of_group(first), AT_X);
        if (left >= 0xFC00 ? left >= last_x : left < last_x) return false;
    }
    u16 number = ListEntry = ((u16)(first - entry) >> 3) + OBJ_LIST_PLACE(CurObject);
    for (u16 one = first, n = number; entry16(one, KIND); one += ENTRY_SIZE, n++) {
        W16(0x4E) = one;
        u16 object = member_of_group(n);
        if (object && left < OBJ_X(object) && (u16)(left + 0x140) >= OBJ_X(object)) { cpu.x = n; return false; }       /* X is not the object any more */
    }
    u16 head = CurObject;
    for (u16 one = first, n = number; entry16(one, KIND); one += ENTRY_SIZE, n++) {
        W16(0x50) = entry16(one, KIND);
        CurObject = GONE(n);
        if (!member_of_group(n)) continue;
        GONE(n) = 0;
        if (W16(0x50) == GROUP_PLACE) { clear_slot(); continue; }
        if (OBJ_TYPE(CurObject) == 0x71) W16(0xDD) = 0xFE00;
        remove_object();
    }
    CurObject = head;
    GONE(OBJ_LIST_PLACE(head)) = 0;
    clear_slot();
    return true;
}

/* $BDF517: for an object outside of the picture: it goes back into the list, unless its entry is near, which would make it again at once. True: put back.
 * One that another object has made simply goes, and the answer is false. */
bool put_back_if_far(void)
{
    u16 object = CurObject, number = OBJ_LIST_PLACE(object);
    ASSUME(A_SLOT(object));
    if (LevelLook == 3 && BossNumber == 0x3E) return false;
    u16 list = level_list();
    W16(0x76) = list;
    if (number & 0x8000) {
        if (number == NOT_FROM_LIST) remove_object();
        return false;
    }
    u16 entry = list + ENTRY_SIZE * number, x = entry16(entry, AT_X);
    if (entry16(entry, KIND) == GROUP) return put_back_group(entry);
    if (MakeLeft < x && MakeRight >= x && (LevelLook != 3 || at_height(entry_height(entry)))) return false;
    GONE(number) = 0;
    remove_object();
    return true;
}
NATIVE(0xBDF517, put_back_if_far, RTL, X | C) { ASSUME(cpu.x == CurObject); bool back = put_back_if_far(); if (back) cpu.x = CurObject; cpu.c = back; }
NATIVE(0xBDF515, put_back_if_far_current, RTL, C) { cpu.x = CurObject; cpu.c = put_back_if_far(); }

/* $BDF4F4, $BDF503: what most objects end with */
void put_back_if_out(void)
{
    if (ShowOnly == 2) put_back();
    else if (out_of_picture()) put_back_if_far();
}
NATIVE(0xBDF4F4, put_back_if_out, RTL, 0) { put_back_if_out(); }

void put_back_if_far_out(void)
{
    if (ShowOnly == 2) put_back();
    else if (far_out_of_picture()) put_back_if_far();
}
NATIVE(0xBDF503, put_back_if_far_out, RTL, 0) { put_back_if_far_out(); }

/* $BDF4CF: only after it has been outside for OBJ_OWN5 frames */
void put_back_if_long_out(void)
{
    if (ShowOnly == 2) { put_back(); return; }
    u16 object = CurObject;
    if (!far_out_of_picture()) { OBJ_OWN6(object) = OBJ_OWN5(object); return; }
    if (!(--OBJ_OWN6(object) & 0x8000)) return;
    cpu.x = object;
    if (!put_back_if_far()) OBJ_OWN6(cpu.x) = 0;        /* quirk: for a whole group that is a number, not the object. No group comes here. */
}
NATIVE(0xBDF4CF, put_back_if_long_out, RTL, X) { put_back_if_long_out(); cpu.x = CurObject; }

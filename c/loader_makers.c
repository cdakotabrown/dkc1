/* What the makers left in bank $BC, $BCB050 and $BCB112-$BCB790: displays of numbers as sprites, and a step of a level that moves the first Kong, its picture
 * and the box of that picture by pad. Nothing reaches any of it: no call and no jump in the listing leads here from outside, no table names an address of it,
 * and no play has run it. docs/loader.md, "The makers' displays".
 *
 * All of them build sprites from the start of the buffer on and keep the place of the next one in OamPos. */
#include "game.h"
#include "kernel.h"
#include "ground.h"
#include "loader.h"

enum { ZONES = 0xBC8000, ZONE_SIZE = 8, LETTERS = 0x018F, WHITE = 0x3200, CORNER = 0x0062, HIDDEN = 0xE0FF };
enum { B = 0x8000, Y_BUTTON = 0x4000, SELECT = 0x2000, START = 0x1000, UP = 0x0800, DOWN = 0x0400, LEFT = 0x0200, RIGHT = 0x0100, A_BUTTON = 0x0080, X_BUTTON = 0x0040,
       L = 0x0020, R = 0x0010 };
#define CameraZone  W16(0x1AF9)
#define MoveStep    W16(0x1E45)                 /* pixels for each frame that a direction is held: 1, or 8 with Y */
#define Scratch     W16(0x0076)

/* a sprite's word in the buffer. The displays begin at its start and add four bytes for each sprite; only so many fit */
static void sprite_word(u16 at, u16 value) { ASSUME(at >= OAM_BUFFER && at < 0x1FF0); W16(at) = value; }
static u16 zone_word(u16 zone, u16 i) { return mem16(0xBC0000 + zone + 2 * i); }

/* other areas' routines that have no C function to call */
static u16 direction_from_other(void) { original(0xBFDB5A, RTL); return cpu.a; }       /* things: from OtherObject to CurObject, in the upper four bits */
static bool choose_level_number(void) { original(0xBFBF77, RTL); return cpu.c; }       /* player: Up and Down count the number of the level; true: it changed */

/* $BCB050: Start held, in unused_edit_boxes */
NATIVE(0xBCB050, unused_nothing, RTS, 0) { }

/* $BCB112: no sprite is large or left of the picture, and the first one is free */
static void unused_begin_display(void)
{
    for (int i = 0; i < 0x20; i += 2) W16(OAM_BUFFER + 0x200 + i) = 0;
    cpu.db = 0xBC;
    OamPos = OAM_BUFFER;
}
NATIVE(0xBCB112, unused_begin_display, RTS, 0) { unused_begin_display(); }

/* $BCB268: the tile of a letter; small ones are shown as capitals. The font begins 32 tiles before LETTERS + $20 */
static u16 unused_letter(u16 letter)
{
    letter &= 0x7F;
    if (letter >= 0x61) letter -= 0x20;
    return (letter + LETTERS) | WHITE;
}
NATIVE(0xBCB268, unused_letter, RTS, A | X | Y) { cpu.a = unused_letter(cpu.a); }    /* X and Y stay: the callers count in them */

/* $BCB30C: x and y of the camera and the level's number, in the top line */
static void unused_show_camera(void)
{
    u16 at = OamPos;
    at = show_hex_number(CameraX, 0x0404, at);
    at = show_hex_number(CameraY, 0x1C04, at);          /* the original loads $0C04 first and forgets it */
    at = show_hex_number(LevelNumber, 0x04D8, at);
    OamPos = at;
}
NATIVE(0xBCB30C, unused_show_camera, RTS, 0) { unused_show_camera(); }

/* $BCB331: a zone of the camera as two marks at its left edge, at its lowest and its highest y, where they are in the picture. A mark whose x is in the picture and
 * whose y is not leaves its x in the buffer, in a sprite that is not counted. */
static bool mark_in_picture(u16 at, u16 zone, int which, u16 lower, u16 tile)
{
    u16 x = zone_word(zone, 0) - CameraX;
    if (x >= 0x100) return false;
    sprite_word(at, x);
    u16 y = zone_word(zone, which) - CameraY - lower;
    if ((u16)(y + 7) & 0x8000 || !((u16)(y - 0xE8) & 0x8000)) return false;
    sprite_word(at + 1, y);
    sprite_word(at + 2, tile);
    return true;
}
static void unused_mark_zone(u16 zone)
{
    if (mark_in_picture(OamPos, zone, 1, 0, 0x31FF)) OamPos += 4;
    if (mark_in_picture(OamPos, zone, 2, 7, 0xB1FF)) OamPos += 4;       /* upside down */
}
NATIVE(0xBCB331, unused_mark_zone, RTS, X) { ASSUME(cpu.db == 0xBC); /* its caller's unused_begin_display sets it; the zones are read through it */ unused_mark_zone(cpu.x); }

/* $BCB27C: all zones of the level's camera as marks, the one the camera is in blinking; the camera's place, the level, how far the camera is below the level's
 * upper edge, and the current zone's x, lowest and highest y as numbers. The zone's own number is loaded and never shown. */
void unused_show_zones(void)
{
    unused_begin_display();
    u16 zone = mem16(ZONES + (u16)(2 * LevelNumber));
    u16 number = 0;
    do {
        if (number != CameraZone || FrameCount & 2) unused_mark_zone(zone);
        number++;
        zone += ZONE_SIZE;
    } while (zone_word(zone, 0) != 0xFFFF);
    zone = current_zone();
    W16(0x4C) = zone_word(zone, 0);
    W16(0x4E) = zone_word(zone, 1);
    W16(0x50) = zone_word(zone, 2);
    unused_show_camera();
    u16 at = OamPos;
    at = show_hex_number(ScreenBottom - CameraY, 0x042C, at);
    OamPos = at;
    at = show_hex_number(W16(0x4C), 0x0A50, at);
    at = show_hex_number(W16(0x4E), 0x0474, at);
    at = show_hex_number(W16(0x50), 0x1074, at);
    OamPos = at;
    ASSUME(at <= OAM_BUFFER + 0x200 && at % 4 == 0);    /* else the original goes on through all of the memory, registers included, until it meets $0400 */
    for (; at != OAM_BUFFER + 0x200; at += 4) W16(at) = HIDDEN;     /* the rest of the buffer: below the picture */
}
NATIVE(0xBCB27C, unused_show_zones, RTL, 0) { unused_show_zones(); }

/* $BCB77F: one corner of a frame; its place, x and y, is the word at `from` in page 0. (Read after the tile is written: the order shows when the two overlap.) */
static u16 unused_draw_corner(u16 at, u16 from, u16 flips)
{
    sprite_word(at + 2, flips | CORNER);
    sprite_word(at, W16(from));
    return at + 4;
}
NATIVE(0xBCB77F, unused_draw_corner, RTS, X | Y)
{
    ASSUME(cpu.x < 0x1FF0);                     /* a place in the memory of page 0; its caller has them at $54-$5A */
    cpu.y = unused_draw_corner(cpu.y, cpu.x, cpu.a);
    cpu.x += 2;
}

/* $BCB6F4: the box of an object's picture as a frame of four corners. The corners' places, x and y as bytes, are put together at $54-$5B. */
static void unused_draw_box(u16 object)
{
    enum { CORNERS = 0x54 };
    CurObject = object;
    place_picture_box();
    u16 left = W16(0x4C) = W16(0xA6) - CameraX;
    u16 right = W16(0x50) = W16(0xAA) - CameraX - 7;
    u16 top = W16(0x4E) = 0x100 - W16(0xA8) - CameraY;
    u16 bottom = W16(0x52) = 0x100 - W16(0xAC) - CameraY - 7;
    W8(CORNERS + 0) = left;  W8(CORNERS + 1) = top;
    W8(CORNERS + 2) = right; W8(CORNERS + 3) = top;
    W8(CORNERS + 4) = left;  W8(CORNERS + 5) = bottom;
    W8(CORNERS + 6) = right; W16(CORNERS + 7) = bottom;         /* the original stores words: one byte more */
    u16 at = OamPos;
    for (int i = 0; i < 4; i++) at = unused_draw_corner(at, CORNERS + 2 * i, 0x3000 | i << 14);
    OamPos = at;
}
NATIVE(0xBCB6F4, unused_draw_box, RTS, 0) { unused_draw_box(cpu.x); }

/* $BCB14A: about the first Kong: the number of its picture; four words of the sound's memory (what the samples that stay take of the sound CPU's directory and
 * memory, and what is taken now); the direction from the first Kong to the second; camera and level; the picture's box as a frame and as four numbers; how many
 * tiles the picture loads; the name of the box, which follows it in the ROM (letters, the last one with bit 7), and a number of two digits: the byte behind
 * the name plus the number of pictures before this one that have the same box. */
void unused_show_object(void)
{
    enum { DIGIT_PAIRS = 0xBCB3EE };            /* 100 times two letters */
    unused_begin_display();
    u16 at = OamPos;
    at = show_hex_number(OBJ_PICTURE(2) >> 2, 0x0A50, at);
    OamPos = at;
    at = show_hex_number(W16(0x0016), 0x5808, at);
    at = show_hex_number(W16(0x0004), 0x5838, at);
    at = show_hex_number(W16(0x0018), 0x5868, at);
    at = show_hex_number(W16(0x0006), 0x5898, at);
    OamPos = at;
    OtherObject = 2;
    CurObject = 4;
    at = show_hex_number(direction_from_other(), 0x5040, OamPos);
    OamPos = at;
    unused_show_camera();
    unused_draw_box(2);
    box_to_scratch();
    at = OamPos;
    at = show_hex_number(W16(0x4C), 0xD010, at);
    at = show_hex_number(W16(0x4E), 0xD050, at);
    at = show_hex_number(W16(0x50), 0xD090, at);
    at = show_hex_number(W16(0x52), 0xD0D0, at);
    at = show_hex_number(tiles_of_picture(), 0xD8A8, at);
    OamPos = at;
    u8 bank = cpu.db;
    u16 name = box_address() + 8, letter;       /* the data bank is $BB now */
    Scratch = 0xD828;
    do {
        sprite_word(at, Scratch);
        Scratch += 8;
        letter = mem16(0xBB0000 + name++);
        sprite_word(at + 2, unused_letter(letter));
        at += 4;
    } while (!(letter & 0x80));
    OamPos = at;
    W16(0x4C) = mem8(0xBB0000 + name);
    cpu.db = bank;
    u16 pair = (pictures_with_same_box() + W16(0x4C)) * 2;
    sprite_word(at, 0xD810);
    sprite_word(at + 4, 0xD818);
    sprite_word(at + 2, unused_letter(mem16(DIGIT_PAIRS + pair)));
    at += 4;
    u16 second = mem16(DIGIT_PAIRS + 1 + pair);
    if (second) {
        sprite_word(at + 2, unused_letter(second));
        at += 4;
    }
    OamPos = at;
}
NATIVE(0xBCB14A, unused_show_object, RTL, 0) { unused_show_object(); }

/* ---- by pad -------------------------------------------------------------------------------------------------- */

/* $BCB644, $BCB651, $BCB664, $BCB677: the current object by MoveStep pixels; not below 0 */
static void unused_move_up(void) { OBJ_Y(CurObject) += MoveStep; }
static void unused_move_down(void) { u16 y = OBJ_Y(CurObject) - MoveStep; OBJ_Y(CurObject) = y & 0x8000 ? 0 : y; }
static void unused_move_left(void) { u16 x = OBJ_X(CurObject) - MoveStep; OBJ_X(CurObject) = x & 0x8000 ? 0 : x; }
static void unused_move_right(void) { OBJ_X(CurObject) += MoveStep; }
static void check_current(void) { ASSUME(CurObject < 2 * SLOT_COUNT && CurObject % 2 == 0); }  /* unused_edit_boxes sets it to the first Kong */
NATIVE(0xBCB644, unused_move_up, RTS, 0) { check_current(); unused_move_up(); }
NATIVE(0xBCB651, unused_move_down, RTS, 0) { check_current(); unused_move_down(); }
NATIVE(0xBCB664, unused_move_left, RTS, 0) { check_current(); unused_move_left(); }
NATIVE(0xBCB677, unused_move_right, RTS, 0) { check_current(); unused_move_right(); }

/* $BCB5C8, $BCB5E7, $BCB606, $BCB625: one word of the box of the current object's picture, one up or down: its corner, or with B its size. The box lies in
 * bank $BB. On the cartridge that is ROM and the store does nothing; the makers' machine probably had memory there. */
static void unused_change_box(int word, int by)
{
    u8 bank = cpu.db;
    u32 box = 0xBB0000 + box_address() + 2 * (PadHeld1 & B ? word + 2 : word);
    u16 value = mem16(box) + by;
    bus_write(box, value & 0xFF);
    bus_write(box + 1, value >> 8);
    cpu.db = bank;
}
NATIVE(0xBCB5C8, unused_box_up, RTS, 0) { unused_change_box(1, -1); }
NATIVE(0xBCB5E7, unused_box_down, RTS, 0) { unused_change_box(1, 1); }
NATIVE(0xBCB606, unused_box_left, RTS, 0) { unused_change_box(0, -1); }
NATIVE(0xBCB625, unused_box_right, RTS, 0) { unused_change_box(0, 1); }

/* $BCB684, $BCB6B9: the picture before or behind the current object's: once for each press, in every frame while Y is held, four at a time while A is held */
static u16 pictures_to_step(u16 button)
{
    Scratch = 4;
    if (PadHeld1 & A_BUTTON) return Scratch = 0x10;
    return PadHeld1 & Y_BUTTON || PadPressed1 & button ? 4 : 0;
}
static void unused_picture_before(void)
{
    u16 step = pictures_to_step(L);
    if (!step) return;
    u16 picture = OBJ_PICTURE(CurObject) - step;
    OBJ_PICTURE(CurObject) = picture & 0x8000 ? 0 : picture;
}
static void unused_picture_behind(void)
{
    enum { LAST_PICTURE = 0x2AF0 };
    u16 step = pictures_to_step(R);
    if (!step) return;
    u16 picture = OBJ_PICTURE(CurObject) + step;
    OBJ_PICTURE(CurObject) = (u16)(picture - (LAST_PICTURE + 4)) & 0x8000 ? picture : LAST_PICTURE;
}
NATIVE(0xBCB684, unused_picture_before, RTS, 0) { check_current(); unused_picture_before(); }
NATIVE(0xBCB6B9, unused_picture_behind, RTS, 0) { check_current(); unused_picture_behind(); }

/* $BCB5B3: Select turns the current object round */
static void unused_turn_round(void) { if (PadPressed1 & SELECT) OBJ_ATTR(CurObject) ^= 0x4000; }
NATIVE(0xBCB5B3, unused_turn_round, RTS, 0) { check_current(); unused_turn_round(); }

/* $BCB4B6: probably a step of a level (it ends by going on in the list of steps). Start: the level whose number Up and Down have changed is loaded (the list of
 * steps $81E7), or without a change the next step begins. Otherwise the first Kong is moved by the directions, 8 pixels at a time with Y; with B or X held the
 * directions change the box of its picture instead. L and R change its picture, Select turns it round. A, B, X and Y are asked once more, for nothing. */
void unused_edit_boxes(void)
{
    enum { LOAD_LEVEL_STEPS = 0x81E7 };
    MoveStep = 1;
    W16(0x007E) = PadHeld1;
    W16(0x0080) = PadPressed1;
    if (PadPressed1 & START) {
        W16(0x1A6D) = 0;                        /* no slow motion, probably */
        W16(0x1A6B) = 0;
        if (choose_level_number()) start_step_list(LOAD_LEVEL_STEPS);
        else {
            u16 next = StepList + 2 * StepIndex + 2;
            ASSUME(next >= 0x8000 && next != 0xFFFF);   /* as $8081CF: the lists of steps are in the ROM, none at the bank's last byte */
            next_step();
        }
        return;
    }
    CurObject = 2;
    if (PadHeld1 & Y_BUTTON) MoveStep = 8;
    if (PadHeld1 & (B | X_BUTTON)) {
        if (PadHeld1 & UP) unused_change_box(1, -1);
        else if (PadHeld1 & DOWN) unused_change_box(1, 1);
        if (PadHeld1 & LEFT) unused_change_box(0, -1);
        else if (PadHeld1 & RIGHT) unused_change_box(0, 1);
    } else {
        if (PadHeld1 & UP) unused_move_up();
        else if (PadHeld1 & DOWN) unused_move_down();
        if (PadHeld1 & LEFT) unused_move_left();
        else if (PadHeld1 & RIGHT) unused_move_right();
    }
    if (PadHeld1 & L) unused_picture_before();
    if (PadHeld1 & R) unused_picture_behind();
    if (PadHeld1 & SELECT) unused_turn_round();
}
NATIVE(0xBCB4B6, unused_edit_boxes, RTL, 0) { unused_edit_boxes(); }

/* ==== $BCACA2-$BCB04F: three more of the same kind. Until the listing's next making they stand as data in src/ (nothing reaches them, so nothing gave an entry;
 * cfg/entries.d/loader.txt has them now). Read from the ROM with tools/lin.py. ==================================================================== */

/* store into the ROM, as the makers' machine could: on the cartridge nothing changes */
static void store_in_bank(u8 bank, u16 at, u16 value)
{
    u32 a = (u32)bank << 16 | at;
    bus_write(a, value & 0xFF);
    bus_write((a + 1) & 0xFFFFFF, value >> 8);
}

/* ---- $BCACA2: things of type 3 are moved by the second pad, and their place goes into the level's list ------------------------------------------------ */
#define ChosenThing W16(0x1E4B)                 /* the slot that the second pad moves */
enum { MOVED_TYPE = 3, LAST_SLOT = 0x32 };
static void check_chosen(void) { ASSUME(ChosenThing <= LAST_SLOT && ChosenThing % 2 == 0); }    /* the two routines that choose are its only writers, and they store slots 0-$32;
                                                                                                 * with another number they would look for ever when no slot has the type */
/* the place of the object's entry in the level's list ($BD8000) gets its x ($BDF69F) or y ($BDF6AA). Objects' routines, not decoded either; they store into the ROM */
static void note_place_in_list(u32 routine, u16 object, u16 value) { cpu.x = object; cpu.a = value; original(routine, RTL); }

/* $BCADCF, $BCADEB: the slot before or behind the chosen one that has the type, round all 26; none: the choice stays */
static void unused_choose_before(void)
{
    check_chosen();
    u16 slot = ChosenThing;
    do {
        slot -= 2;
        if (slot & 0x8000) slot = LAST_SLOT;
        if (OBJ_TYPE(slot) == MOVED_TYPE) { ChosenThing = slot; return; }
    } while (slot != ChosenThing);
}
static void unused_choose_next(void)
{
    check_chosen();
    u16 slot = ChosenThing;
    do {
        slot += 2;
        if (!((u16)(slot - (LAST_SLOT + 2)) & 0x8000)) slot = 0;
        if (OBJ_TYPE(slot) == MOVED_TYPE) { ChosenThing = slot; return; }
    } while (slot != ChosenThing);
}
NATIVE(0xBCADCF, unused_choose_before, RTS, 0) { unused_choose_before(); }
NATIVE(0xBCADEB, unused_choose_next, RTS, 0) { unused_choose_next(); }

/* $BCAE0A, $BCAE24, $BCAE3E, $BCAE58: one pixel */
static void unused_move_thing(int dx, int dy)
{
    check_chosen();                             /* (with other numbers the original looks for the type in the ROM or the registers) */
    u16 o = ChosenThing;
    if (OBJ_TYPE(o) != MOVED_TYPE) return;
    if (dx) note_place_in_list(0xBDF69F, o, OBJ_X(o) += dx);
    else note_place_in_list(0xBDF6AA, o, OBJ_Y(o) += dy);
}
NATIVE(0xBCAE0A, unused_thing_left, RTS, 0) { unused_move_thing(-1, 0); }
NATIVE(0xBCAE24, unused_thing_right, RTS, 0) { unused_move_thing(1, 0); }
NATIVE(0xBCAE3E, unused_thing_up, RTS, 0) { unused_move_thing(0, 1); }
NATIVE(0xBCAE58, unused_thing_down, RTS, 0) { unused_move_thing(0, -1); }

/* $BCACA2: L and R choose, the directions move */
void unused_place_things(void)
{
    u16 held = W16(0x007E) = PadHeld2, pressed = W16(0x0080) = PadPressed2;
    if (pressed & L) unused_choose_before();
    if (pressed & R) unused_choose_next();
    if (held & LEFT) unused_move_thing(-1, 0);
    if (held & RIGHT) unused_move_thing(1, 0);
    if (held & UP) unused_move_thing(0, 1);
    if (held & DOWN) unused_move_thing(0, -1);
}
NATIVE(0xBCACA2, unused_place_things, RTL, 0) { unused_place_things(); }

/* ---- $BCACE9: songs and effects by the second pad -------------------------------------------------------------------------------------------------------- */
#define TestEffect  W16(0x1B3D)                 /* 0-$76 */
#define TestSong    W16(0x1B3F)                 /* 0-$1A */
enum { EFFECTS = 0x77, SONGS = 0x1B, TIMES = 0x79FE /* in $7E: words, a count in front of them */ };
static void effect_voice_5(u16 effect) { cpu.a = effect; original(0xBFFB71, RTL); }     /* things */

/* $BCAD3C, $BCAD4E: empty */
NATIVE(0xBCAD3C, unused_tester_nothing, RTS, 0) { }
NATIVE(0xBCAD4E, unused_tester_nothing_too, RTS, 0) { }

/* $BCAD3D, $BCAD4F: a list of times in frames at $7E7A00, in the buffer of unpacked tiles: emptied, and the frames since the last entry added. Nothing calls
 * them, not even the tester (which calls the two empty routines in front of them: probably these two were taken out) */
static void unused_clear_times(void)
{
    FrameCount = 0;
    for (u16 i = 0x2000; i; i -= 2) W16(TIMES + i) = 0;
}
static void unused_note_time(void)
{
    u16 count = ++W16(TIMES - 2);
    W16(TIMES + (u16)(2 * count)) = FrameCount;       /* (with a large count the place lies in bank $7F) */
    FrameCount = 0;
}
NATIVE(0xBCAD3D, unused_clear_times, RTS, 0) { unused_clear_times(); }
NATIVE(0xBCAD4F, unused_note_time, RTS, 0) { unused_note_time(); }

/* $BCAD63: the chosen song, but not song 10. How far the samples reach in the sound CPU's memory afterwards is noted in a table by song at $0110, which is the
 * lower end of the stack's page; then the interrupt and the reading of the pads are switched on again. */
static void unused_test_song(void)
{
    if (TestSong == 10) return;
    play_song(TestSong);
    W16((u16)(0x0110 + 2 * TestSong)) = W16(0x0006);
    reg8(0x4200, 0x81);
}
NATIVE(0xBCAD63, unused_test_song, RTS, 0) { unused_test_song(); }

/* $BCAD86: the chosen effect, asked for twice */
static void unused_test_effect(void) { effect_voice_5(TestEffect); effect_voice_5(TestEffect); }
NATIVE(0xBCAD86, unused_test_effect, RTS, 0) { unused_test_effect(); }

/* $BCAD95, $BCADAF, $BCADA2, $BCADBF: one down, one up, round */
static void unused_effect_before(void) { TestEffect = (TestEffect ? TestEffect : EFFECTS) - 1; }
static void unused_effect_next(void) { TestEffect = TestEffect + 1 == EFFECTS ? 0 : TestEffect + 1; }
static void unused_song_before(void) { TestSong = (TestSong ? TestSong : SONGS) - 1; }
static void unused_song_next(void) { TestSong = TestSong + 1 == SONGS ? 0 : TestSong + 1; }
NATIVE(0xBCAD95, unused_effect_before, RTS, 0) { unused_effect_before(); }
NATIVE(0xBCADAF, unused_effect_next, RTS, 0) { unused_effect_next(); }
NATIVE(0xBCADA2, unused_song_before, RTS, 0) { unused_song_before(); }
NATIVE(0xBCADBF, unused_song_next, RTS, 0) { unused_song_next(); }

/* $BCACE9: A held plays the song, B the effect. The choice is made the wrong way round and comes out right: in every frame the effect's number goes one up
 * unless L was pressed and one down unless R was pressed, so L leaves it one lower and R one higher; the song's the same with Up (higher) and Down. */
void unused_sound_tester(void)
{
    u16 held = W16(0x007E) = PadHeld2, pressed = W16(0x0080) = PadPressed2;
    if (held & A_BUTTON) unused_test_song();
    if (pressed & B) unused_test_effect();
    if (!(pressed & L)) unused_effect_next();
    if (!(pressed & R)) unused_effect_before();
    if (!(pressed & UP)) unused_song_before();
    if (!(pressed & DOWN)) unused_song_next();
}
NATIVE(0xBCACE9, unused_sound_tester, RTL, 0) { unused_sound_tester(); }

/* ---- $BCAE72: the camera and its zones by the first pad ------------------------------------------------------------------------------------------------- */
#define CamStepX    W16(0x0A75)
#define CamStepY    W16(0x1A5B)

/* $BCAF49, $BCAF60, $BCAF71, $BCAF8B: the camera by MoveStep pixels, and which way it went. At the upper and the left edge it stops without saying a way. */
static void unused_camera_up(void)
{
    u16 y = CameraY - MoveStep;
    if (y & 0x8000) { CameraY = 0; return; }
    CameraY = y;
    CamStepY = 0xFFFF;
}
static void unused_camera_down(void) { CameraY += MoveStep; CamStepY = 1; }
static void unused_camera_left(void)
{
    u16 x = CameraX - MoveStep;
    if (x >= 0xFFE0) { CameraX = 0; return; }
    CameraX = x;
    CamStepX = 0xFFFF;
}
static void unused_camera_right(void) { CameraX += MoveStep; CamStepX = 1; }
NATIVE(0xBCAF49, unused_camera_up, RTS, 0) { unused_camera_up(); }
NATIVE(0xBCAF60, unused_camera_down, RTS, 0) { unused_camera_down(); }
NATIVE(0xBCAF71, unused_camera_left, RTS, 0) { unused_camera_left(); }
NATIVE(0xBCAF8B, unused_camera_right, RTS, 0) { unused_camera_right(); }

/* $BCAF9C, $BCAFCB, $BCAFFA: a word of the zone the camera is in, changed in the table itself (bank $BC: the ROM). Down not below 0. */
static void unused_change_zone(int word, u16 less, u16 more, u16 by)
{
    if (!(PadHeld1 & (less | more))) return;
    u16 at = current_zone() + 2 * word, value = zone_word(at, 0);
    if (PadHeld1 & less) { if (value) store_in_bank(0xBC, at, value - by); }
    else store_in_bank(0xBC, at, value + by);
}
static void unused_zone_x(void) { unused_change_zone(0, LEFT, RIGHT, 2); }
static void unused_zone_highest(void) { unused_change_zone(2, UP, DOWN, 1); }
static void unused_zone_lowest(void) { unused_change_zone(1, UP, DOWN, 1); }
NATIVE(0xBCAF9C, unused_zone_x, RTS, 0) { ASSUME(cpu.db == 0xBC); /* unused_edit_zones sets it */ unused_zone_x(); }
NATIVE(0xBCAFCB, unused_zone_highest, RTS, 0) { ASSUME(cpu.db == 0xBC); unused_zone_highest(); }
NATIVE(0xBCAFFA, unused_zone_lowest, RTS, 0) { ASSUME(cpu.db == 0xBC); unused_zone_lowest(); }

/* $BCB029, $BCB03A: the zone before; the next one, if the list has one. ($BCB039, the first one's `rts`, is called for Y held.) */
static void unused_zone_before(void) { if (PadPressed1 & L && CameraZone) CameraZone--; }
static void unused_zone_next(void) { if (PadPressed1 & R && zone_word(current_zone(), 4) != 0xFFFF) CameraZone++; }
NATIVE(0xBCB029, unused_zone_before, RTS, 0) { unused_zone_before(); }
NATIVE(0xBCB039, unused_zone_nothing, RTS, 0) { }
NATIVE(0xBCB03A, unused_zone_next, RTS, 0) { ASSUME(cpu.db == 0xBC); unused_zone_next(); }

/* $BCAE72: probably a step of a level, as unused_edit_boxes. Start: the list of steps $81E7 when Up or Down have changed the level's number, else $81E3.
 * With none of A, B, X held the directions move the camera (8 pixels with Y); with A held Left and Right move the current zone's x by 2; with B, Up and Down
 * its highest y; with X, its lowest y; L and R go to the zone before and the next. */
void unused_edit_zones(void)
{
    MoveStep = 1;
    W16(0x007E) = PadHeld1;
    W16(0x0080) = PadPressed1;
    if (PadPressed1 & START) {
        W16(0x1A6D) = 0;
        W16(0x1A6B) = 0;
        start_step_list(choose_level_number() ? 0x81E7 : 0x81E3);
        return;
    }
    cpu.db = 0xBC;
    if (!(PadHeld1 & (B | A_BUTTON | X_BUTTON))) {
        if (PadHeld1 & Y_BUTTON) MoveStep = 8;
        if (PadHeld1 & UP) unused_camera_up();
        else if (PadHeld1 & DOWN) unused_camera_down();
        if (PadHeld1 & LEFT) unused_camera_left();
        else if (PadHeld1 & RIGHT) unused_camera_right();
    }
    if (PadHeld1 & A_BUTTON) unused_zone_x();
    if (PadHeld1 & B) unused_zone_highest();
    if (PadHeld1 & X_BUTTON) unused_zone_lowest();
    if (PadHeld1 & L) unused_zone_before();
    if (PadHeld1 & R) unused_zone_next();
}
NATIVE(0xBCAE72, unused_edit_zones, RTL, 0) { unused_edit_zones(); }

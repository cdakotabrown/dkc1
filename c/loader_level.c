/* What a level looks and sounds like, $B98000-$B99022, $B9906B-$B990CD, $B99100-$B99469. docs/loader.md
 *
 * The loader ($808301) calls for each level, in this order: play_level_song, load_level_pictures, set_level_effects. Each of them goes through a table by level
 * number to one of 19, 31 and 23 small routines; many of those differ in nothing but some numbers. */
#include "game.h"
#include "kernel.h"
#include "ground.h"
#include "loader.h"

enum { LEVEL_COUNT = 230 };
enum { FLAG_BONUS_ROOM = 0x0400 };              /* in LevelFlags; probably */
static u16 routine_of_level(u32 table) { ASSUME(LevelNumber < LEVEL_COUNT); return rom16(table + 2 * LevelNumber); }

/* ---- other areas' routines ---------------------------------------------------------------------------------- */
/* ---- music -------------------------------------------------------------------------------------------------- */

/* $B98017 */
void play_level_song(void)
{
    static const struct { u16 routine; u8 song; } songs[] = {
        { 0x8582, 0x10 }, { 0x8589, 0x15 }, { 0x86FC, 0x11 }, { 0x8703, 0x00 }, { 0x8908, 0x01 }, { 0x89F0, 0x02 }, { 0x8A84, 0x03 }, { 0x8B75, 0x05 }, { 0x8BC1, 0x04 },
        { 0x8C16, 0x08 }, { 0x8C59, 0x04 }, { 0x8CE8, 0x07 }, { 0x8D5F, 0x06 }, { 0x8DC3, 0x0B }, { 0x8E1B, 0x13 }, { 0x8E61, 0x0D }, { 0x8FB4, 0x18 }, { 0x9015, 0x17 }, { 0x901C, 0x0E },
    };                                          /* unused_song_4, below, is in no level */
    u16 routine = routine_of_level(0xB983B6);
    for (unsigned i = 0; i < sizeof songs / sizeof *songs; i++)
        if (songs[i].routine == routine) play_song(songs[i].song);
}
NATIVE(0xB98017, play_level_song, RTL, 0) { play_level_song(); }

/* $B986FC: the entry of the table for song $11. Only level 0 has it, which is no level that is played. */
NATIVE(0xB986FC, song_of_level_0, RTL, 0) { play_song(0x11); }
/* $B9870A: an entry for song 4 that the table does not name; nothing else names it either */
NATIVE(0xB9870A, unused_song_4, RTL, 0) { play_song(0x04); }

/* ---- the second map of tiles --------------------------------------------------------------------------------
 * The far layer is not scrolled in by the frame. It is drawn once: the camera goes over it column by column, which writes the near layer's map; that is read back
 * from VRAM and put where the far layer's map belongs. */

#define TILE_BUFFER 0x2000                      /* in $7E */

static void draw_columns(u16 from, u16 to, void (*fetch)(void))
{
    CameraX = from;
    for (;;) {
        fetch();
        send_map_column();
        if ((u16)(CameraX + 8) == to) return;
        CameraX += 8;
    }
}

static void vram_to_buffer(u16 vram, u16 buffer, u16 bytes)
{
    reg16(0x2116, vram);
    regr16(0x2139);                             /* the first word is an old one */
    for (u16 i = 0; i < bytes; i += 2) W16(TILE_BUFFER + buffer + i) = regr16(0x2139);
}
static void buffer_to_vram(u16 vram, u16 bytes)
{
    reg16(0x2116, vram);
    for (u16 i = 0; i < bytes; i += 2) reg16(0x2118, W16(TILE_BUFFER + i));
}
static void move_map(u16 from, u16 to, u16 bytes) { vram_to_buffer(from, 0, bytes); buffer_to_vram(to, bytes); }

static void camera_to_origin(void) { W16(0x0A75) = 0; W16(0x1A5B) = 0; CameraY = 0; W16(0x0897) = 0; }

/* $B99412, look 0 */
static void draw_far_layer_0(void)
{
    CameraY = 0;
    W16(0x0A75) = 0;
    draw_columns(0x13F8, 0x1600, fetch_map_column);
    CameraX = 0;
    move_map(0x6C00, 0x7400, 0x1000);
}
NATIVE(0xB99412, draw_far_layer_0, RTS, 0) { draw_far_layer_0(); }

/* $B991BC, look 1 */
static void draw_far_layer_1(void)
{
    W16(0x0889) = 0;
    camera_to_origin();
    draw_columns(-0x108, 0, fetch_map_column);
    CameraX = 0;
    move_map(0x6800, 0x7C00, 0x800);
}

/* $B99100, look 4: tiles from $3F0 on are taken from the other half of their row of 32 */
static void draw_far_layer_4(void)
{
    W16(0x0889) = 0;
    W16(0x0A75) = 0;
    CameraY = 0;
    W16(0x0897) = 0;
    draw_columns(-0x108, 0x100, fetch_map_column);
    CameraX = 0x100;
    vram_to_buffer(0x6800, 0, 0x1000);
    reg16(0x2116, 0x7000);
    for (u16 i = 0; i < 0x1000; i += 2) {
        u16 tile = W16(TILE_BUFFER + i);
        reg16(0x2118, (tile & 0x03FF) >= 0x03F0 ? tile ^ 0x0010 : tile);
    }
}

/* $B9921D, look 7: two screens high */
static void draw_far_layer_7(void)
{
    camera_to_origin();
    draw_columns(-0x108, 0x100, fetch_map_column);
    vram_to_buffer(0x7800, 0, 0x1000);
    CameraY = 0x100;
    draw_columns(-0x108, 0x100, fetch_map_column);
    CameraX = 0;
    vram_to_buffer(0x7800, 0x1000, 0x1000);
    buffer_to_vram(0x6800, 0x2000);
}

/* $B992B2, look 9 */
static void draw_far_layer_9(void)
{
    camera_to_origin();
    draw_columns(-0x108, 0x100, fetch_wide_map_column);
    move_map(0x7800, 0x7000, 0x1000);
}

/* $B9930A: the same for a map that is not wide, to $5800. Nothing calls it: no call or jump of the listing names it, no look's routine reaches it. */
static void unused_draw_far_layer(void)
{
    camera_to_origin();
    draw_columns(-0x108, 0x100, fetch_map_column);
    move_map(0x7800, 0x5800, 0x1000);
}
NATIVE(0xB9930A, unused_draw_far_layer, RTS, 0) { unused_draw_far_layer(); }

/* $B99362, look 11 */
static void draw_far_layer_11(void)
{
    camera_to_origin();
    draw_columns(-0x108, 0x100, fetch_map_column);
    move_map(0x7800, 0x7400, 0x800);
}

/* $B993BA, looks 12 and 13 */
static void draw_far_layer_12(void)
{
    camera_to_origin();
    CameraY = 0x100;
    draw_columns(-0x108, 0, fetch_map_column);
    move_map(0x7800, 0x7400, 0x800);
}

/* ---- pictures ------------------------------------------------------------------------------------------------ */

/* $B9906B: tiles that all levels need: numbers, letters, the sign of the bonus room */
static void load_common_tiles(void)
{
    enum { ROOMS_WITH_A_SIGN = 0xB990C6, STEPS_AFTER_BONUS = 0x81E7 };
    u16 sign = 0x15;
    if (LevelFlags & FLAG_BONUS_ROOM) {
        sign = 0x19;
        for (int i = 2; i >= 0; i--) if (LevelNumber == rom16(ROOMS_WITH_A_SIGN + 2 * i)) sign = 0x16 + i;
    }
    load_tile_set(sign);
    load_tile_set(0x04);
    if (StepList == STEPS_AFTER_BONUS) load_tile_set(0x06);
    load_tile_set(0x14);
}
NATIVE(0xB9906B, load_common_tiles, RTS, 0) { load_common_tiles(); }

/* $B98FF8 */
static void reset_far_scroll(void)
{
    reg16(0x2112, 0);
    reg16(0x2112, 0);
    W16(0x0889) = 0;
    CameraX = 0;
    CameraY = 0;
    W16(0x0897) = 0;
}

static void begin_look(u16 look, u16 bottom, u16 registers, u16 map)
{
    LevelLook = look;
    ScreenBottom = bottom;
    load_registers(registers);
    choose_level_map(map);
}
static void load_tiles(u16 set) { load_tile_set(set); load_common_tiles(); }

/* the beginning that several routines share, as the original has it */
static void look_0(void)                        /* $B9859E */
{
    begin_look(0, 0x0200, 1, 0);
    reg8(0x210E, 0xFF);
    reg8(0x210E, 0xFF);
    reg8(0x210D, 0);
    reg8(0x210D, 0);
    clear_tilemap(0x2400);
    clear_tilemap(0x2800);
    load_tiles(1);
    draw_far_layer_0();
    reg16(0x2112, 0);
    reg16(0x2112, 0);
    load_palettes(0xA1DC, 32, 0);
}
static void look_1(void)                        /* $B98854 */
{
    begin_look(1, 0x0200, 2, 1);
    load_tiles(2);
    draw_far_layer_1();
    reset_far_scroll();
}
static void look_2(u16 registers, u16 tiles, bool clear)
{
    begin_look(2, 0x0200, registers, 3);
    if (clear) { clear_tilemap(0x7800); clear_tilemap(0x7C00); }
    load_tiles(tiles);
    reset_far_scroll();
    load_palettes(0xA3DC, 32, 0);
}
static void look_3(u16 palettes)                /* $B98A37 */
{
    begin_look(3, 0x7000, 4, 5);
    load_tiles(7);
    reset_far_scroll();
    load_palettes(palettes, 64, 0);
}
static void look_7(u16 registers, u16 tiles)    /* $B98CA9 */
{
    begin_look(7, 0x0200, registers, 4);
    load_tiles(tiles);
    draw_far_layer_7();
    reset_far_scroll();
    load_palettes(0xB0A3, 32, 0);
}
static void look_10(u16 palettes)               /* $B98DEC */
{
    begin_look(10, 0x0200, 0x11, 10);
    load_tiles(0x12);
    reset_far_scroll();
    load_palettes(palettes, 32, 0);
}
static void look_13(u16 registers, u16 tiles, u16 palettes)
{
    begin_look(13, 0x0200, registers, 12);
    clear_tilemap(0x6C00);
    load_tiles(tiles);
    draw_far_layer_12();
    reset_far_scroll();
    load_palettes(palettes, 32, 0);
    begin_parade();                             /* the letters of the names at the end of the game */
}
static void cave_light(void) { begin_light(); W16(0x00DD) = 0xFE00; }

/* $B987B7: look 1 in negative colours, under a layer of one tile */
static void look_1_negative(void)
{
    look_1();
    reg16(0x2116, 0x5800);
    for (int i = 0; i < 0x400; i++) reg16(0x2118, 0x1001);
    reg16(0x2116, 0x7000);
    for (int i = 0; i < 0x16; i++) reg16(0x2118, 0x00FF);
    reg16(0x2125, 0);
    reg16(0x2109, 0x0058);
    reg16(0x2130, 0xA422);
    reg16(0x2123, 0x0300);
    reg16(0x212E, 0x0004);
    reg16(0x212C, 0x1304);
    reg8(0x2121, 0);
    for (u16 i = 0; i < 0x100; i++) reg8(0x2122, rom8(0xB9A01C + i) ^ 0xFF);
    reg8(0x2121, 0);
    reg8(0x2122, 0x10);
    reg8(0x2122, 0x42);
    reg8(0x2121, 0x11);
    reg8(0x2122, 0xFF);
    reg8(0x2122, 0xFF);
    sprite_colours_negative();
}

/* $B98000 */
void load_level_pictures(void)
{
    reg8(0x420C, 0);
    switch (routine_of_level(0xB9801E)) {
    case 0x8590: look_0(); sprite_colours_dim(); break;
    case 0x8597: look_0(); sprite_colours_evening(); break;
    case 0x8711: look_1(); sprite_colours_dim(); load_palettes(0xA01C, 32, 0); break;
    case 0x877B: look_1(); sprite_colours_dim(); load_palettes(0xAF65, 32, 0); break;
    case 0x878F: look_1(); sprite_colours_dim(); load_palettes(0xAD65, 32, 0); break;
    case 0x87A3: look_1(); sprite_colours_dim(); load_palettes(0xAE65, 32, 0); break;
    case 0x87B7: look_1_negative(); break;
    case 0x883A: look_1(); sprite_colours_dim(); reg16(0x212C, 0x1313); load_palettes(0xA01C, 32, 0); break;
    case 0x8725:
        begin_look(1, 0x0200, 0x14, 1);
        load_tiles(0x1B);
        reset_far_scroll();
        sprite_colours_dim();
        load_palettes(0xAF65, 32, 0);
        load_palettes(0xD343, 4, 0x50);
        break;
    case 0x890F: look_2(3, 5, false); sprite_colours_mist(); break;
    case 0x8943: look_2(11, 12, true); sprite_colours_dark(); cave_light(); break;
    case 0x898D: look_2(10, 12, true); sprite_colours_dark(); cave_light(); break;
    case 0x89F7: look_3(0x9F1C); break;
    case 0x8A07: look_3(0x9D1C); break;
    case 0x8A17: look_3(0x9E1C); break;
    case 0x8A27: look_3(0x9C1C); break;
    case 0x8A8B:
        begin_look(4, 0x0200, 5, 7);
        clear_tilemap(0x5C00);
        load_tiles(8);
        draw_far_layer_4();
        reg16(0x2111, 0);
        reg16(0x2111, 0);
        W16(0x0889) = 0;
        CameraX = 0;
        CameraY = 0;
        W16(0x0897) = 0;
        load_palettes(0x9B1C, 64, 0);
        break;
    case 0x8B7C:
        begin_look(5, 0x0200, 8, 2);
        load_tiles(11);
        reset_far_scroll();
        load_palettes(0xA2DC, 32, 0);
        cave_light();
        break;
    case 0x8BC8:
        begin_look(6, 0x0200, 6, 2);
        load_tiles(9);
        reset_far_scroll();
        load_palettes(0xA2DC, 32, 0);
        cave_light();
        GameFlags |= 0x0200;
        break;
    case 0x8C1D:                                /* it says look 5, too */
        begin_look(5, 0x0200, 7, 9);
        load_tiles(10);
        reset_far_scroll();
        load_palettes(0x9A14, 32, 0);
        break;
    case 0x8C60: look_7(12, 13); reg8(0x212C, 0x16); break;
    case 0x8C6D: look_7(12, 13); break;
    case 0x8C71: look_7(15, 16); sprite_colours_dark(); break;
    case 0x8CEF:
        begin_look(8, 0x0200, 13, 6);
        unpack(0xE73BDE);                       /* tile set 14 takes it from the buffer */
        load_tiles(14);
        reset_far_scroll();
        load_palettes(0xB3A3, 32, 0);
        break;
    case 0x8D66:
        begin_look(9, 0x7000, 14, 8);
        load_tiles(15);
        draw_far_layer_9();
        reset_far_scroll();
        load_palettes(0xC723, 64, 0);
        break;
    case 0x8DCA: look_10(0xB2A3); break;
    case 0x8DDB: look_10(0xB1A3); break;
    case 0x8E22:
        begin_look(11, 0x0200, 0x12, 11);
        load_tiles(0x13);
        draw_far_layer_11();
        reset_far_scroll();
        load_palettes(0xC623, 32, 0);
        break;
    case 0x8E68:
        begin_look(12, 0x0200, 0x13, 13);
        load_tiles(0x1A);
        draw_far_layer_12();
        reset_far_scroll();
        load_palettes(0xCE63, 28, 0);
        break;
    case 0x8EEC: look_13(0x15, 0x1C, 0xD363); break;
    case 0x8FBB: look_13(0x16, 0x1D, 0xD683); break;
    }
}
NATIVE(0xB98000, load_level_pictures, RTL, 0) { load_level_pictures(); }

/* ---- effects: tables that HDMA reads --------------------------------------------------------------------------- */

static void set_up_hdma(int channel, u8 mode, u8 to, u32 table)
{
    u16 r = 0x4300 + 16 * channel;
    reg16(r, mode | to << 8);
    reg16(r + 2, table);
    reg8(r + 4, table >> 16);
    reg8(r + 7, 0);
}
/* HdmaChannels is given to the picture chip in every frame, from the first one on */
static void start_effects(u8 channels) { FrameMark = 1; HdmaChannels = channels; }

/* a line of such a table: for how many lines of the picture, then the value */
static void lines(u16 at, u8 count, u16 value) { W8(at) = count; W16(at + 1) = value; }

/* $B98659: the sky of look 0, from the palettes that change with the time of day */
static void set_up_sky(void)
{
    enum { COLOURS_BG = 0x1B41, COLOURS_SKY = 0x1D51, SCROLL = 0x0697 };
    for (u16 i = 0; i < 0x220; i += 2) W16(COLOURS_BG + i) = rom16(0xB996E6 + i);
    for (u16 i = 0; i < 0x0A0; i += 2) W16(COLOURS_SKY + i) = rom16(0xB998EA + i);      /* overwrites the last 16 bytes of the first */
    set_up_hdma(1, 0x03, 0x21, COLOURS_SKY);
    set_up_hdma(2, 0x03, 0x21, COLOURS_BG);
    set_up_hdma(3, 0x02, 0x11, SCROLL);
    lines(SCROLL + 0, 0x48, 0);
    lines(SCROLL + 3, 0x08, 0);
    lines(SCROLL + 6, 0x08, 0);
    lines(SCROLL + 9, 0x10, 0);
    W16(SCROLL + 12) = 0;
    start_effects(0x0E);
    W16(0x1DF9) = 0x0024;
    W16(0x1DF5) = 0;
    W16(0x1DF3) = 0;
    W16(0x1DF1) = 0;
    W16(0x1DF7) = 0xFFFF;
}
static void sky_colours_a(void) { original(0x80AC99, RTL); }                            /* the colours of the sky, as three words each, at $7F0200; darker ones at $7F1370 */
static void sky_colours_b(void) { original(0x80ADB0, RTL); }
static void show_sky_colours(void) { jungle_colours_to_palette(); jungle_colours_to_sky(); }
static void run_dusk(void) { original(0x80AF3D, RTL); }                                 /* 256 steps of the change at once */
static void run_storm(void) { original(0x80AF61, RTL); }

/* $B98AF4: look 4 moves sideways like a wave: 288 lines, 32 to a wave */
static void set_up_water_waves(void)
{
    enum { WAVE = 0x11C28, QUARTER_SINE = 0x808BBC, LINES = 0x120 };
    W16(0x1DF3) = 0;
    W16(0x1DF1) = 0;
    set_up_hdma(2, 0x02, 0x12, 0x7F1C28);
    for (u16 line = 0; line < LINES; line++) {
        u16 angle = line * 8;                   /* 256 to a wave */
        u16 place = angle & 0x7F;
        if (place & 0x40) place ^= 0x7F;
        u16 shift = rom8(QUARTER_SINE + place) * 144 / 0x2000;
        if (angle & 0x80) shift = -shift;
        W16(0x004C) = shift;                    /* scratch */
        W8(WAVE + 3 * line) = 1;
        W16(WAVE + 3 * line + 1) = shift;
    }
    W16(0x004E) = 3 * LINES;                    /* scratch */
    original(0x80AA50, RTL);
}


/* $B9887B: look 1 */
static void set_up_look_1_effects(void)
{
    enum { WINDOW = 0x11C28, LINES = 0xE0, SCROLL = 0x0687 };
    set_up_hdma(2, 0x01, 0x26, 0x7F1C28);
    set_up_hdma(4, 0x00, 0x08, 0xB98901);
    for (u16 i = 0; i < LINES; i++) { W8(WINDOW + 3 * i) = 1; W16(WINDOW + 3 * i + 1) = 0xFEFF; }      /* left border right of the right one: no window */
    W16(WINDOW + 3 * LINES) = 0;
    lines(SCROLL, 0x7F, 0);        W16(SCROLL + 3) = 0;
    lines(SCROLL + 5, 0x20, 0);    W16(SCROLL + 8) = 0;
    lines(SCROLL + 10, 0x01, 0);   W16(SCROLL + 13) = 0xFFF0;
    W16(SCROLL + 15) = 0;
    start_effects(0x04);
}

/* $B98F29 */
static void set_up_look_13_effects(void)
{
    enum { A_LINES = 0x10200, B_LINES = 0x10400 };
    for (u16 i = 0; i < 0x180; i += 3) W16(A_LINES + i) = 1;            /* the values are written by the frame */
    W16(A_LINES + 0x180) = 0;
    W16(B_LINES) = 0x60;
    W16(B_LINES + 1) = 0;
    for (u16 i = 3; i != 0x33; i += 6) {
        W16(B_LINES + i) = 4;
        W16(B_LINES + i + 1) = 0;
        W16(B_LINES + i + 3) = 4;
        W16(B_LINES + i + 4) = 1;
    }
    set_up_hdma(1, 0x02, 0x0F, 0x7F0200);
    set_up_hdma(2, 0x02, 0x10, 0x7F0400);
    start_effects(0x06);
}

/* $B98E9C, $B98EAA: look 12, two halves of the picture scroll differently */
static void set_up_look_12_effects(u8 scroll_low, u8 scroll_high)
{
    reg8(0x2110, scroll_low);
    reg8(0x2110, scroll_high);
    set_up_hdma(1, 0x02, 0x0F, 0x000687);
    lines(0x0687, 0x7F, 0);
    lines(0x068A, 0x01, 0);
    W16(0x068D) = 0;
    start_effects(0x02);
}

/* $B98010 */
void set_level_effects(void)
{
    switch (routine_of_level(0xB981EA)) {
    case 0x85F0: set_up_sky(); sky_colours_b(); set_level_colour_maths(); run_dusk(); show_sky_colours(); break;
    case 0x8608: set_up_sky(); sky_colours_b(); set_level_colour_maths(); show_sky_colours(); break;
    case 0x861B: set_up_sky(); sky_colours_a(); set_level_colour_maths(); show_sky_colours(); break;
    case 0x862E:
        set_up_sky();
        sky_colours_a();
        set_level_colour_maths();
        W16(0x1DF5) = 0x0100;                   /* $B98649 */
        W16(0x1DF1) = 1;
        W16(0x1DF3) = 1;
        run_storm();
        show_sky_colours();
        break;
    case 0x887B: set_up_look_1_effects(); set_level_colour_maths(); break;
    case 0x89D7: begin_mist(); start_effects(0x02); set_level_colour_maths(); break;
    case 0x89E6: case 0x8C0B: start_effects(0x0E); set_level_colour_maths(); break;
    case 0x8A5B:
        begin_water();
        set_level_colour_maths();
        reg16(0x212C, 0x1304);
        reg16(0x2130, 0x6402);
        start_effects(0x64);
        break;
    case 0x8A76: begin_water(); start_effects(0x24); set_level_colour_maths(); break;
    case 0x8AD4: set_up_water_waves(); start_effects(0); set_level_colour_maths(); break;
    case 0x8AE2: set_up_water_waves(); original(0x80A9A0, RTL); start_effects(0); set_level_colour_maths(); break;
    case 0x8BB6: case 0x8C4E: case 0x8CDD: case 0x8E10: case 0x8E56: case 0x900B: start_effects(0); set_level_colour_maths(); break;
    case 0x8D2A:
        set_up_hdma(1, 0x00, 0x2C, 0x000687);   /* which layers are shown: the upper part of the picture and the rest */
        W16(0x0687) = 0x1770;
        W16(0x0689) = 0x1501;
        W16(0x068B) = 0;
        start_effects(0x02);
        set_level_colour_maths();
        W16(0x00DD) = 0xFE00;
        break;
    case 0x8D9A:
        reg16(0x4330, 0x2103);
        reg16(0x4332, 0xC823);
        reg16(0x4334, 0x00B9);                  /* 16 bits wide by mistake: the bytes behind are cleared, too */
        reg16(0x4337, 0);
        W16(0x1DFD) = 1;
        start_effects(0x08);
        set_level_colour_maths();
        break;
    case 0x8E9C: set_up_look_12_effects(0xEC, 0x00); set_level_colour_maths(); break;
    case 0x8EAA: set_up_look_12_effects(0xFF, 0xFF); set_level_colour_maths(); break;
    case 0x8F29: set_up_look_13_effects(); set_level_colour_maths(); break;
    }
}
NATIVE(0xB98010, set_level_effects, RTL, 0) { set_level_effects(); }

/* $B98766: the second time level 71 is entered it is level 76 */
void replace_level_71(void) { if (LevelNumber == 0x47 && W16(0x05EB) & 1) LevelNumber = 0x4C; }
NATIVE(0xB98766, replace_level_71, RTL, 0) { replace_level_71(); }

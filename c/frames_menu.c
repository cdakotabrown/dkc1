/* Game over, the choice of the number of players and of the language, the two warnings. docs/frames.md, docs/screens.md */
#include "frames.h"

/* ==== game over ==== */
#define GAME_OVER_FRAME 0xDEAC
#define ANY_BUTTON      0xD0C0          /* B Y Start A X */

/* $80DE2E */
static void game_over_screen(void)
{
    picture_off();
    clear_memory();
    reset_registers();
    song(0x0F);
    reset_draw_order();
    reg16(0x2105, 0x0001);
    reg16(0x212C, 0x0001);
    reg16(0x210B, 0x0001);                              /* tiles at $1000 */
    reg16(0x2107, 0x787C);
    reg16(0x2116, 0x1000);
    copy_far(0x68AA, 0xC4, 0x7000);
    reg16(0x2116, 0x7C00);
    copy_far(0x7728, 0xF8, 0x0700);
    palettes(0xB7E3, 0x40, 0);
    fade_in_from_black();
    start_screen(GAME_OVER_FRAME);
}
NATIVE(0x80DE2E, game_over_screen, GO, 0) { game_over_screen(); }

/* $80DEAC: until a button is pressed. Then the intro; in the game for two in turns the other player goes on, if he has lives left.
 * The stack is at $02FE, in the buffer of sprites, which this screen does not show (docs/screens.md, "Stack"). */
static void game_over_frame(void)
{
    new_stack(0x02FE);
    reg16(0x2102, 0);
    reg8(0x210D, 0); reg8(0x210D, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0);
    reg8(0x2100, Brightness);
    FrameCount++;
    screen_pads();
    fade();
    if (PadPressed & ANY_BUTTON) FadeAndCount = FADE_OUT;
    frame_over(0x80DEE4);
    lda(ScreenLight);
    if (ScreenLight) { wait_at(0x80DF2E); return; }
    cmp(TwoPlayerMode, 2);
    if (TwoPlayerMode == 2) {
        reg8(0x420C, 0);
        reg8(0x4200, 1);
        reg8(0x2100, 0x8F);
        reg8(0x2101, 0);
        reg8(0x2133, 0);
        turn_changed();
        if (!(Lives & 0x8000)) {
            turn_changed();                            /* back: the map changes the turn itself */
            reload_game(GameChosen);
            player_changed_on_map();
            back_to_map();
            return;
        }
    }
    picture_off();
    song(9);
    jump_to(INTRO_SCREEN);
}
NATIVE(0x80DEAC, game_over_frame, GO, 0) { game_over_frame(); }

/* ==== one player, two in turns, two together ==== */
#define PLAYER_CHOICE_FRAME 0xE047
#define ChoiceLine      W16(0x116D)     /* 0-2; becomes TwoPlayerMode */
#define ChoiceFixed     PadMissing      /* $14F9: no second pad: the line stays at 0, one player (seen: with one pad it holds 1 and no button moves the line) */
#define LINE_SCROLL     0x80E03E        /* by line: how far layer 2 is moved up, */
#define LINE_HDMA_HIGH  0x80E041        /* and the table for HDMA channel 1 ($2D), its high and */
#define LINE_HDMA_LOW   0x80E044        /* low byte */
#define DOWN_OR_SELECT  0x2400
#define UP              0x0800
#define CHOOSE          0x90C0          /* B Start A X */
static u8 by_line(u32 table) { return mem8(table + ChoiceLine); }

/* $80DF31 */
static void player_choice_screen(void)
{
    picture_off();
    clear_memory();
    reset_draw_order();
    reg16(0x2105, 0x0001);
    reg16(0x212C, 0x0205);                              /* layers 1 and 3; layer 2 below them, for the colour maths */
    reg16(0x210B, 0x0204);
    reg16(0x2107, 0x7874);
    reg16(0x2109, 0x007C);
    reg16(0x2116, 0x0000);
    copy_far(0xD2C1, 0xC8, 0x2C20);
    reg16(0x2116, 0x2000);
    copy_far(0x6A77, 0xC9, 0x3400);
    reg16(0x2116, 0x4000);
    copy_far(0x0E00, 0xD2, 0x2600);
    clear_tile_map(0x7400);
    clear_tile_map(0x7800);
    clear_tile_map(0x7C00);
    reg16(0x2116, 0x7800);
    for (u16 i = 0; i != 0x0600; i += 2) reg16(0x2118, rom16(0xFA0700 + i) | 0x1C00);   /* the map of layer 2, with palette 7 */
    reg16(0x2116, 0x7400);
    copy_far(0x0700, 0xD2, 0x0700);
    reg16(0x2116, 0x7C00);
    copy_far(0x0000, 0xD2, 0x0700);
    reg16(0x2130, 0x2502);
    palettes(0xD463, 0x40, 0);
    ScreenLight = 0x0200;
    reg16(0x4310, 0x2D00);                              /* HDMA channel 1 writes $212D: which lines layer 2 lights */
    reg16(0x4312, 0xE02B);
    reg8(0x4314, 0);
    reg8(0x4317, 0);
    cpu.x = 0xE02B;                                     /* the registers of the channel are loaded through X */
    rd8(0x804211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 1);
    IdleFrames = 0;
    prepare_oam_dma();
    FrameCount = 0;
    start_screen(PLAYER_CHOICE_FRAME);
}
NATIVE(0x80DF31, player_choice_screen, GO, 0) { player_choice_screen(); }

/* $80E047: Down or Select takes 1 from the line and Up adds 1, both going round. On the screen the lines stand in the order 0, 2, 1 (by LINE_SCROLL: -1, -25 and -17 lines),
 * so Down leads from one player to the contest, then to the team. B, A, X or Start begins the game on the island. 1200 frames without a button: the intro. */
static void player_choice_frame(void)
{
    new_stack(0x01FF);
    reg16(0x2102, 0);
    reg16(0x2111, 0); reg16(0x2111, 0);                 /* 16 bits wide: layer 3's height gets a zero each time, too */
    reg8(0x420C, 0x02);
    reg8(0x210F, 0); reg8(0x210F, 0);
    reg8(0x210D, 0); reg8(0x210D, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0);
    cpu.y = ChoiceLine;
    reg8(0x2110, by_line(LINE_SCROLL)); reg8(0x2110, 0);
    reg8(0x4312, by_line(LINE_HDMA_LOW));
    reg8(0x4313, by_line(LINE_HDMA_HIGH));
    reg8(0x2100, Brightness);
    FrameCount++;
    screen_pads();
    fade();
    IdleFrames++;
    if (IdleFrames < IDLE_TOO_LONG && PadPressed1) IdleFrames = 0;
    if (ScreenLight == SCREEN_LIT) {
        cpu.y = 2;                                      /* the line that follows line 0 downwards */
        if (PadPressed1 & DOWN_OR_SELECT) { if (--ChoiceLine & 0x8000) ChoiceLine = 2; }
        if (PadPressed1 & UP) { if (++ChoiceLine == 3) ChoiceLine = 0; }
    }
    if (ChoiceFixed) ChoiceLine = 0;
    cmp(IdleFrames, IDLE_TOO_LONG);
    if (IdleFrames != IDLE_TOO_LONG) cmp(ScreenLight, SCREEN_LIT);
    if (IdleFrames == IDLE_TOO_LONG || (ScreenLight == SCREEN_LIT && (PadPressed1 & CHOOSE))) FadeAndCount = FADE_OUT;
    frame_over(0x80E101);
    lda(ScreenLight);
    if (ScreenLight) { wait_at(0x80E128); return; }
    cmp(IdleFrames, IDLE_TOO_LONG);
    if (IdleFrames < IDLE_TOO_LONG) {
        lda(ChoiceLine);
        TwoPlayerMode = ChoiceLine;
        picture_off();
        LevelNumber = 0;
        begin_game();
        jump_to(OVERVIEW_MAP);
    } else {
        picture_off();
        song(9);
        jump_to(INTRO_SCREEN);
    }
}
/* The chosen line is 0, 1 or 2: the set-up clears it with all memory from $0687 on ($B88391), and this frame is its only writer while the screen is shown: one down
 * from 0 gives 2, one up from 2 gives 0 ($80E0BD-$80E0D5), and $80E0DD stores 0. The frame reads three tables through it, `lda $E03E,y`: with another number those reads
 * land elsewhere, also in the slow registers at $4000, and then the frame reaches its read of $4212 later in the line than it ever does, which shows in the overflow
 * flag that `bit $4212` leaves (bit 6, horizontal blank). */
NATIVE(0x80E047, player_choice_frame, GO, 0) { ASSUME(ChoiceLine <= 2); player_choice_frame(); }

/* ==== the choice of the language: no button leads here (docs/screens.md, "Never used"); with 4 in GameChosen the choice of game does ==== */
#define LANGUAGE_FRAME  0xFBFB
#define Language        W16(0x0567)     /* 0 English, 4 French, 2 German; on this screen the line: 0, 1 (French), 2 */

/* $80FB8F: drawn over the choice of game, whose picture stays */
static void language_screen(void)
{
    picture_off();
    if (Language == 4) Language = 1;
    reg16(0x2116, 0x4000);
    copy_far(0x0480, 0xE8, 0x1000);
    clear_tile_map(0x7400);
    reg16(0x2116, 0x7460);
    copy_far(0x0000, 0xE8, 0x0480);
    palettes(0xD643, 4, 0x20);
    ScreenLight = 0x0200;
    rd8(0x804211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 1);
    prepare_oam_dma();
    FrameCount = 0;
    start_screen(LANGUAGE_FRAME);
}
NATIVE(0x80FB8F, language_screen, GO, 0) { language_screen(); }

/* $80FBFB: the line of the language that is chosen gets the bright colours. Up goes to the line before and stops at the first, Down or Select to the next and stops
 * at the last. Any of B, Y, Start, A, X takes it. */
static void language_frame(void)
{
    new_stack(0x02FE);
    palettes(0xD5C3, 0x0C, 0x30);
    cpu.c = 0;
    palettes(0xD643, 4, adc(Language << 4, 0x30));      /* the sum's overflow stays to the frame's end */
    reg8(0x2100, Brightness);
    FrameCount++;
    screen_pads();
    cmp(ScreenLight, SCREEN_LIT);
    if (ScreenLight == SCREEN_LIT) {
        cpu.y = 0;                                      /* the first line */
        if (PadPressed1 & UP) { if (--Language & 0x8000) Language = 0; }
        if (PadPressed1 & DOWN_OR_SELECT) { cmp(++Language, 3); if (Language == 3) Language--; }
    }
    fade();
    if (PadPressed1 & ANY_BUTTON) FadeAndCount = FADE_OUT;
    frame_over(0x80FC73);
    lda(ScreenLight);
    if (ScreenLight) { wait_at(0x80FC8A); return; }
    cmp(Language, 1);
    if (Language == 1) Language = 4;
    keep_language();
    cpu.x = 4 * Language; cpu.c = Language >> 14 & 1;   /* $B892E2 copies four words from its table by X */
    lda(rom16(0xB89313 + cpu.x));
    cpu.n = 1; cpu.z = 0;                               /* and ends with `plb`: bank $80 */
    jump_to(GAME_CHOICE_SCREEN);
}
NATIVE(0x80FBFB, language_frame, GO, 0) { language_frame(); }

/* ==== the checks of the hardware and their warnings, which never end ==== */
#define WARNING_FRAME   0xEA43
static void write_battery(u16 at, u16 v) { bus_write(0x306000 + at, v & 0xFF); bus_write(0x306001 + at, v >> 8); }
static u16 read_battery(u16 at) { return mem16(0x306000 + at); }

/* $80E964: the battery memory has 2 KiB: what is written at $0859 must be read at $0059. First that it can be written at all. On a cartridge that fails, the word that
 * was tried stays one too high. */
bool battery_memory_fits(void)
{
    u16 v = read_battery(0x57) + 1;
    write_battery(0x57, v);
    if (read_battery(0x57) != v) return false;
    write_battery(0x57, v - 1);
    v = read_battery(0x59) + 1;
    write_battery(0x859, v);
    if (read_battery(0x59) != v) return false;
    write_battery(0x59, v - 1);
    return true;
}
/* $80E98D: bit 4 of $213F: a console for 50 pictures a second. The register is asked for as $2027 + $0118, and the read takes the sound port $2140 with it. */
bool console_fits(void)
{
    cpu.x = 0x0118;
    return !(regr16(0x213F) & 0x0010);
}

/* $80E9EA: the frame of the warning under its text */
static void show_warning(void)
{
    reg16(0x2116, 0);
    copy_far(0xEC3B, 0xE5, 0x0800);
    stop_sound();
    palettes(0xD783, 0x0A, 0);
    reg16(0x2105, 0x0001);
    reg16(0x212C, 0x0001);
    reg16(0x2107, 0x0020);
    reg16(0x210B, 0);
    reg16(0x210D, 0); reg16(0x210D, 0);
    ScreenLight = 0x0300;
    rd8(0x804211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 1);
    start_screen(WARNING_FRAME);
}
/* $80E999: "this console ..." */
static void wrong_console_screen(void)
{
    clear_tile_map(0x2000);
    reg16(0x2116, 0x20A0);
    copy_far(0xDFBB, 0xE5, 0x0440);
    show_warning();
}
NATIVE(0x80E999, wrong_console_screen, GO, 0) { wrong_console_screen(); }
/* $80E9D1: "this cartridge ..." */
static void wrong_cartridge_screen(void)
{
    clear_tile_map(0x2000);
    reg16(0x2116, 0x20A0);
    copy_far(0xE3FB, 0xE5, 0x04C0);
    show_warning();
}
NATIVE(0x80E9D1, wrong_cartridge_screen, GO, 0) { wrong_cartridge_screen(); }
/* $80E9B5: a third warning of the same form. Nothing leads here (no call, jump or table names it), and its map of tiles at $E5E8BB is nearly empty */
static void unused_third_warning_screen(void)
{
    clear_tile_map(0x2000);
    reg16(0x2116, 0x20C0);
    copy_far(0xE8BB, 0xE5, 0x0380);
    show_warning();
}
NATIVE(0x80E9B5, unused_third_warning_screen, GO, 0) { unused_third_warning_screen(); }

/* $80EA43: it gets bright and stays */
static void warning_frame(void)
{
    new_stack(0x02FE);
    lda8(Brightness);
    reg8(0x2100, Brightness);
    frame_over(0x80EA51);
    fade();
    wait_at(0x80EA54);
}
NATIVE(0x80EA43, warning_frame, GO, 0) { warning_frame(); }

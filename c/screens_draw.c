/* The screens outside the levels: what they draw. The title over water, texts of Cranky, Funky and Candy, the lines of the saved games. docs/screens.md */
#include "game.h"
#include "kernel.h"
#include "screens.h"
#include "loader.h"

/* ---- the title over water ($80DA98) ----
 * HDMA channel 1 gives each line of the picture its own vertical scroll value of BG1 from a table of 3 bytes a line (how many lines: 1, value: 2), channel 3 its brightness. The map
 * holds the title twice: from line 0 on, and upside down from line 256 on. */
#define ScreenFrame     W16(0x28)
#define LINES           224
#define LineScroll(n)   W16(0x0688 + 3 * (n))
#define BRIGHTNESS_TABLE 0x0200                 /* there are no sprites on this screen */
#define set_brightness_table(at) reg16(0x4332, at)

/* $80DB38: frames $0380-$03BF: the picture turns over like a board. The nearer the edge, the fewer lines are left of it, by the table of 1/cos at $80DC07. */
void turn_picture_over(void)
{
    u16 at = 2 * ScreenFrame & 0x7E;
    u16 i = at & 0x40 ? at ^ 0x7E : at;
    u16 step = rom16(0x80DC07 + i);             /* 1/256 line of the picture for each line of the screen */
    u16 pos = 0;
    W16(0x50) = (ScreenFrame - 0x20) & 0x40 ? 1 : 0;        /* 1: the lower half of the map, upside down */
    u16 cosine = rom8(0x80DD2E + at);           /* 127 to 0 and back */
    u16 border = (0x80 - cosine) & 0xFF;        /* so many lines above and below stay empty */
    W16(0x56) = border;
    W16(0x54) = 3 * border;

    /* the board gets darker as it turns away: border, two parts in the middle, the rest */
    W16(BRIGHTNESS_TABLE) = border;
    W16(BRIGHTNESS_TABLE + 1) = 0x000F;
    W16(BRIGHTNESS_TABLE + 2) = 0x7F - border;
    u16 light = (rom16(0x80DD2E + at) >> 4 & 7) + 8;
    W16(BRIGHTNESS_TABLE + 3) = light;
    W16(BRIGHTNESS_TABLE + 5) = light;
    W8(BRIGHTNESS_TABLE + 4) = 0x7F - border;
    W16(BRIGHTNESS_TABLE + 6) = 1;
    W16(BRIGHTNESS_TABLE + 7) = 0x000F;
    set_brightness_table(BRIGHTNESS_TABLE);

    s16 back = 1;                               /* minus the line: the scroll value counts from it */
    int n = 0;
    for (; n < border; n++) LineScroll(n) = back-- + 0xE0;
    do {
        LineScroll(n) = (pos >> 8 | (W16(0x50) & 0xFF) << 8) + back--;
        cpu.v = (~(step ^ pos) & (pos ^ (u16)(pos + step)) & 0x8000) != 0;
        pos += step;
        if (pos >= 0xE000) { step = 0; pos = 0xE000; }      /* behind the last line */
    } while (++n != LINES);
    cpu.x = 3 * LINES;                          /* X counts the table; the overflow is the last addition's (the frame's routine leaves both to the NMI) */
    W16(0x4C) = step;
    W16(0x4E) = pos;
    W16(0x52) = back;
}
NATIVE(0x80DB38, turn_picture_over, RTS, 0) { turn_picture_over(); }

/* Two waves that run up the picture, 128 lines high; a counter each, 0 = none, from 384 down. */
#define WAVE_HEIGHT     0x80
#define WaveIn          W16(0x76)
#define WaveOut         W16(0x78)
static u16 wave_shape(u16 k) { return rom8(0xBCF0DC + (WAVE_HEIGHT - 1 - k)) / 2; }

static void end_line_table(void) { W16(0x0687 + 3 * LINES) = 0; }
/* What both waves leave after k lines: X at the table's end; Y, the index into the wave's shape, which is cut to 7 bits while the wave lasts and counted down for each line;
 * no overflow, since the last sum is a line's number minus another (the frame's routine leaves them to the NMI). */
static void wave_registers(u16 k) { cpu.x = 3 * LINES; cpu.y = 0x7F - k; cpu.v = 0; }

/* $80DC47: the title comes: below the wave it stands still, in it the lines are mixed up, and above it nothing is changed */
void run_wave_in(void)
{
    if (WaveIn == 0) return;
    ASSUME(WaveIn <= 0x180);                    /* $80DAD2 and $80DAE3 set it */
    WaveIn--;
    set_brightness_table(0xD574 + 2 * (0x17F - WaveIn));
    s16 line = WaveIn - 0xA0;
    u16 k = 0;
    do {
        u16 scroll = 0;
        if (k < WAVE_HEIGHT) {
            u16 from = wave_shape(k) + WaveIn + 0xB0;
            while (from >= 0xDF) from -= 0xDF;
            scroll = from - line;
        }
        if (line >= 0) LineScroll(line) = scroll;
        k++;
    } while (++line != LINES);
    W16(0x4C) = k;
    W16(0x4E) = line;
    end_line_table();
    wave_registers(k);
}
NATIVE(0x80DC47, run_wave_in, RTS, 0) { run_wave_in(); }

/* $80DCB7: and goes: below the wave the other half of the map is shown */
void run_wave_out(void)
{
    if (WaveOut == 0) return;
    ASSUME(WaveOut <= 0x180);                   /* $80DAE3 sets it */
    WaveOut--;
    s16 gone = 0x101 - WaveOut;
    if (gone >= 0) set_brightness_table(0xD879 + 2 * (gone + 12));
    s16 line = WaveOut - 0xA0;
    u16 k = 0;
    do {
        u16 scroll = 0x100;
        if (k < WAVE_HEIGHT) {
            u16 from = wave_shape(k) + WaveOut - 0x30;
            scroll = from < LINES ? from - line : 0;
        }
        if (line >= 0) LineScroll(line) = scroll;
        k++;
    } while (++line != LINES);
    W16(0x4C) = k;
    W16(0x4E) = line;
    end_line_table();
    wave_registers(k);
}
NATIVE(0x80DCB7, run_wave_out, RTS, 0) { run_wave_out(); }

/* ---- the texts in the houses of Cranky, Funky and Candy ---- */

/* $80E8C1: 96 empty tiles. The zero is the one of clear_tile_map. */
void clear_text_lines(u16 vram)
{
    reg16(0x2116, vram);
    reg16(0x4302, 0xC233);
    reg16(0x4308, 0xC233);
    reg16(0x4305, 0x00C0);
    reg16(0x4300, 0x1809);
    reg8(0x4304, 0);
    reg8(0x420B, 1);
    cpu.a = 0x1801; cpu.n = 0; cpu.z = 0;       /* `lda #$1809`, then `lda #$01` at 8 bits */
}
NATIVE(0x80E8C1, clear_text_lines, RTS, 0) { clear_text_lines(cpu.a); }

/* $80E8E6: up to three lines, each in the middle of the picture. Bit 7 marks the last letter of a line, a 0 at its beginning the end of the text. */
#define LAST_LETTER     0x80
#define TextAt          W16(0x4C)               /* 3 bytes; the texts are in bank $D2 */
#define TextVram        W16(0x50)
#define TextLineStart   W16(0x52)
#define LineShift(x)    W16(0x0687 + (x))       /* in the HDMA table for BG3's horizontal scroll: 0 or 4 pixels to the right */
void draw_text(u16 text, u16 vram)
{
    TextAt = text;
    W16(0x4E) = 0x00D2;
    u32 letters = 0xD20000 | text;
    u16 entry = 6, start = 0;
    for (;;) {
        TextVram = vram;
        TextLineStart = start;
        u16 last = start;
        while (!(rom8(letters + last) & LAST_LETTER)) last++;       /* behind the end of the text, too: finds some letter of the next one */
        if (entry == 6 && rom8(letters + last + 1) == 0) {          /* a single line goes where the second one of three would be */
            entry += 10;
            vram += 0x20;
            TextVram = vram;
        }
        u16 others = last - start;
        reg16(0x2116, (others / 2 ^ 0x0F) | vram);
        LineShift(entry) = others & 1 ? 0 : 0xFFFC;
        u8 letter;
        do {
            letter = rom8(letters + start);
            if (letter == 0) {                  /* what the frames' routines leave to the NMI: the line's entry in X, the place in the text in Y, and the flags of
                                                 * the line's length: halved, the carry is its lowest bit */
                cpu.x = entry; cpu.y = start; cpu.a = 0; cpu.n = 0; cpu.z = 1;
                cpu.c = others & 1; cpu.v = ((last ^ start) & (last ^ others) & 0x8000) != 0;
                return;
            }
            reg16(0x2118, 0x2000 | (letter & 0x7F));
            start++;
        } while (!(letter & LAST_LETTER));
        entry += 10;
        vram += 0x20;
    }
}
NATIVE(0x80E8E6, draw_text, RTS, 0)
{
    ASSUME(cpu.x >= 0xA000);                    /* the texts and their tables */
    draw_text(cpu.x, cpu.a);
}

/* ---- the lines of the saved games ---- */
#define DrawPos         W16(0x6C)               /* VRAM address of the next digit */
#define SavedMode       W8(0x12091)             /* the saved game that was looked at last lies at $7F2089 */
#define SavedMinutes    W16(0x12094)
#define SavedPercent    W16(0x12097)

/* $80FE0C: with the console's divider. The quotient is in $4214, the remainder in $4216. */
static void divide(u16 a, u8 by) { reg16(0x4204, a); reg8(0x4206, by); }
static u16 quotient(void)  { return regr16(0x4214); }
static u16 remainder_(void) { return regr16(0x4216); }
NATIVE(0x80FE0C, divide, RTS, 0) { divide(cpu.a, cpu.x); cpu.y &= 0xFF; cpu.x &= 0xFF; }

/* $80FE19: a digit has 2 x 2 tiles */
enum { COLON = 10, PERCENT_AFTER_THREE = 11, PERCENT = 12 };
static void draw_big_digit(u16 digit)
{
    u8 tile = 0x50 + 4 * digit;
    reg16(0x2116, DrawPos);
    reg8(0x2118, tile);
    reg8(0x2118, tile + 1);
    reg16(0x2116, DrawPos + 0x20);
    reg8(0x2118, tile + 2);
    reg8(0x2118, tile + 3);
    W8(0x4C) = digit;
    DrawPos += 2;
}
NATIVE(0x80FE19, draw_big_digit, RTS, 0) { draw_big_digit(cpu.y); }

/* $80FD71: hours and minutes that were played, and how much of the game was found */
static void draw_time_and_percent(void)
{
    divide(SavedMinutes, 60);
    u16 hours = quotient();
    W16(0x6E) = hours;
    divide(hours, 10);
    draw_big_digit(quotient());
    draw_big_digit(remainder_());
    draw_big_digit(COLON);
    DrawPos--;                                  /* the colon is only one tile wide */
    W16(0x4C) = 4 * hours;
    W16(0x4E) = 8 * hours;
    W16(0x50) = 16 * hours;
    divide(SavedMinutes - 60 * hours, 10);
    draw_big_digit(quotient());
    draw_big_digit(remainder_());
    DrawPos++;
    divide(SavedPercent, 10);
    u16 tens = quotient();
    if (tens < 10) DrawPos += 2;                /* room for the 1 of 100 and more */
    else { draw_big_digit(1); tens -= 10; }
    draw_big_digit(tens);
    draw_big_digit(remainder_());
    draw_big_digit(SavedPercent >= 101 ? PERCENT_AFTER_THREE : PERCENT);
}
NATIVE(0x80FD71, draw_time_and_percent, RTS, 0) { draw_time_and_percent(); }

/* $B895A2, $B895A3: a saved game to $7F2089; false: there is none. Each of the three has two parts, for the two players of mode 2. */
static bool look_at_game(u16 game) { cpu.a = game; original(0xB895A2, RTL); return cpu.c; }
static void look_at_part(u16 part) { cpu.a = part; original(0xB895A3, RTL); }

/* $80FC8D: picture of the mode, time and percent of a saved game. In mode 2 there are two lines; while a game is being saved (Candy), the one whose turn it is not is darkened. */
#define ActorXSpeed0    W16(0x0E89)             /* only used as a place to keep the number */
#define SAVING          0x0020
void draw_saved_game(u16 game)
{
    ActorXSpeed0 = game;
    if (!look_at_game(game)) return;
    W16(0x4C) = rom16(0xF1EADF + 2 * SavedMode);
    W16(0x4E) = 0x00F1;
    u32 picture = 0xF10000 | W16(0x4C);
    reg8(0x2115, 0);                            /* only the low bytes of the map */
    for (int row = 0; row < 5; row++) {
        DrawPos += 0x20;
        reg16(0x2116, DrawPos);
        for (int i = 0; i < 8; i++) reg8(0x2118, rom8(picture + 8 * row + i));
    }
    if (SavedMode != 2) {
        DrawPos -= 0x55;
        draw_time_and_percent();
        reg8(0x2115, 0x80);
        return;
    }
    DrawPos -= 0x75;
    draw_time_and_percent();
    DrawPos += 0x2E;
    look_at_part(2 * ActorXSpeed0 + 1);
    draw_time_and_percent();
    look_at_game(ActorXSpeed0);
    reg8(0x2115, 0x80);
    if (!(MapFlags & SAVING)) return;
    if (TwoPlayerTurn == 0) DrawPos += 0x40;
    DrawPos -= 0x52;
    for (int row = 0; row < 2; row++) {
        if (row) DrawPos += 0x20;
        reg16(0x2116, DrawPos);
        for (int i = 0; i < 18; i++) reg8(0x2119, 0x18);
    }
}
NATIVE(0x80FC8D, draw_saved_game, RTS, 0) { ASSUME(cpu.a < 3); draw_saved_game(cpu.a); }

/* ---- the houses ---- */

/* $80EDEF: camera, tile maps, the letters, and the HDMA tables that shift the lines of text and give them their brightness */
void set_up_house(void)
{
    W16(0x4A) = 0;
    W16(0x0895) = 0;
    W16(0x0887) = 0x0200;
    reg16(0x2107, 0x787C);
    reg16(0x2109, 0x0074);
    clear_tile_map(0x6000);
    reg16(0x2116, 0x6100);
    copy_to_vram(0xD6DC, 0xE9, 0x0600);
    clear_tile_map(0x7400);
    clear_tile_map(0x7800);
    clear_tile_map(0x7C00);
    for (u16 i = 0; i != 0x20; i += 2) W16(0x0687 + i) = rom16(0x81CEB5 + i);
    for (u16 i = 0; i != 0xB0; i += 2) W16(0x06A7 + i) = rom16(0x81CED4 + i);
}
NATIVE(0x80EDEF, set_up_house, RTS, 0) { set_up_house(); }

/* $80ED7E: the Kong who is played in front, the other one behind, if there are two */
#define ActorKind(a)      W16(0x0D45 + (a))
#define ActorAnimation(a) W16(0x1105 + (a))
#define ActorAttr(a)      W16(0x0C69 + (a))
#define ActorDepth(a)     W16(0x0B8D + (a))
#define KIND_STAND        4
enum { DONKEY_STANDS = 0x32, DIDDY_STANDS = 0x34, DONKEY_ATTR = 0x2800, DIDDY_ATTR = 0x2A40 };
void place_kongs(void)
{
    ActorDepth(0) = 0x0100;
    ActorDepth(2) = 0x0100;
    ActorAnimation(0) = DONKEY_STANDS;
    ActorKind(0) = KIND_STAND;
    ActorAttr(0) = DONKEY_ATTR;
    if (GameFlags & 1) {                        /* both are there */
        ActorAnimation(2) = DIDDY_STANDS;
        ActorKind(2) = KIND_STAND;
        ActorAttr(2) = DIDDY_ATTR;
    }
    if (ActiveKong != 1) {
        ActorAnimation(0) = DIDDY_STANDS;
        ActorAttr(0) = DIDDY_ATTR;
        ActorAnimation(2) = DONKEY_STANDS;
        ActorAttr(2) = DONKEY_ATTR;
    }
    if (TwoPlayerMode == 2 && TwoPlayerTurn) load_palettes(0xBBC3, 8, 0xC0);        /* the second player's Kongs have other colours */
}
NATIVE(0x80ED7E, place_kongs, RTS, 0) { place_kongs(); }

/* $80E65B: result: the first actor from the third on that is not in use */
bool find_free_actor(u16 *actor)
{
    for (*actor = 4; *actor != 0x34; *actor += 2)
        if (ActorKind(*actor) == 0) return true;
    return false;
}
NATIVE(0x80E65B, find_free_actor, RTS, Y | Z) { u16 actor; cpu.z = find_free_actor(&actor); cpu.y = actor; }

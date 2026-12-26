/* The name of a place on the map, as sprites, $B8A02A-$B8A19B, and a number for the makers, $B89F9A. docs/ground.md, "Names on the map" */
#include "ground.h"

enum { LEVELS = 0xE6 };
#define LetterX   W16(0x50)             /* place on the screen as in the sprite buffer: x, y << 8 */
#define DigitX    W16(0x4C)

static u16 sprite(u16 at, u16 place, u16 tile) { W16(at + 2) = tile; W16(at) = place; return at + 4; }

/* $B8A145: a face, 16 x 16 pixels */
static u16 face(u16 at, u16 place, u16 tile)
{
    enum { HIGH_BITS = 0xB8A141 };      /* the two bits of sprite 0-3 of a byte; & $AA the one for the size */
    OamPos = at;
    u16 number = at / 4 & 0x7F;
    W16(0x0400 + number / 4) |= rom16(HIGH_BITS + number % 4) & 0x00AA;
    return sprite(at, place, tile);
}
/* $B8A16B, $B8A187 */
static u16 one_digit(u16 at, u16 digit) { u16 place = DigitX; DigitX += 8; return sprite(at, place, 0x3490 + digit); }
static u16 two_digits(u16 number, u16 place)
{
    u16 at = OamPos, tens = 0;
    ASSUME(at >= OAM_BUFFER && at % 4 == 0 && at + 8 <= 0x400);     /* the caller's ASSUME: the map has few sprites */
    DigitX = place;
    while (!((number - 10) & 0x8000)) { number -= 10; tens++; }     /* the original counts by subtracting while the rest is not negative: $E6 levels at most */
    if (tens) at = one_digit(at, tens);
    W16(0x4E) = number;
    return one_digit(at, number);
}
NATIVE(0xB8A16B, two_digits, RTS, X) { cpu.x = two_digits(cpu.a, cpu.y); }
/* levels finished by the first Kong, or by the second one */
static u16 finished(u8 mark) { u16 count = 0; for (u16 level = 0; level < LEVELS; level++) count += (W8(LEVEL_MARKS_AT + level) & 0x81) == mark; return count; }

/* houses and the way to the last fight stand for a level whose rooms count */
static u16 level_of_place(u16 place)
{
    switch (place) {
    case 0xEA: case 0x71: return 0x01;
    case 0x70: return 0xEE;
    case 0x72: return 0x0C;
    case 0x73: return 0xF4;
    default: return place;
    }
}

/* $B8A02A: in the middle, 16 lines from the top; a mark behind it if there is nothing left to get; in a game for a team how many levels each has finished */
void show_place_name(void)
{
    enum { LETTERS = 0x3460, COMPLETE = 0x3481, NAMES = 0xB8A29C /* by language: addresses of the names' addresses */, NAME_OF_LEVEL = 0xB8A19C, TEAM = 1 };
    ASSUME(LevelNumber < 0x100 && (Language == 0 || Language == 2));        /* two tables of names, English and German, though 4 can be kept as a language: but no player gets to that choice */
    u8 bank = cpu.db;
    u32 names = 0xB80000 | rom16(NAMES + Language), name = 0xB80000 | rom16(names + 2 * rom8(NAME_OF_LEVEL + LevelNumber));
    W16(0x4C) = name;
    W16(0x4E) = 0xB8;
    u16 last = 0;
    while (!(rom8(name + last) & 0x80)) last++;
    LetterX = ((4 * last) ^ 0x7F) + 0x0FFD;
    u16 at = OamPos;
    ASSUME(at >= OAM_BUFFER && at % 4 == 0 && at + 4 * (last + 8) <= 0x400);         /* the map has few sprites */
    for (u16 n = 0; n < last; n++, LetterX += 8) at = sprite(at, LetterX, LETTERS + rom8(name + n));
    at = sprite(at, LetterX, LETTERS + (rom8(name + last) & 0x7F));
    if (level_is_complete(level_of_place(LevelNumber))) at = sprite(at, LetterX + 8, COMPLETE);
    if (TwoPlayerMode == TEAM) {
        at = face(at, 0x1CCA, 0x2C40);
        at = face(at, 0x30CC, 0x2C42);
        OamPos = at;
        at = two_digits(finished(0x01), 0x20DC);
        OamPos = at;
        at = two_digits(finished(0x81), 0x34DC);
    }
    OamPos = at;
    cpu.db = bank;
}
NATIVE(0xB8A02A, show_place_name, RTL, 0) { show_place_name(); }

/* $B89F9A: a number in base 16 as four sprites; the address behind them. Only $BCB159-$BCB32D call it, which nothing reaches */
u16 show_hex_number(u16 number, u16 place, u16 at)
{
    enum { DIGITS = 0xB8A00A };
    ASSUME(at >= OAM_BUFFER && at < 0x400);
    W16(0x76) = number;
    for (int shift = 12; shift >= 0; shift -= 4, place += 8) at = sprite(at, place, rom16(DIGITS + 2 * (number >> shift & 15)) | 0x3200);
    return at;
}
NATIVE(0xB89F9A, show_hex_number, RTL, Y) { cpu.y = show_hex_number(cpu.a, cpu.x, cpu.y); }

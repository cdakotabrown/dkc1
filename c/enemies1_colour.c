/* The palettes of the sprites while the light of a level changes (evening, storm, white): levelrun and ground call these. docs/enemies1.md
 * PalettesHeld: a bit for each of the 8 places that was in use; place 0 is bit 8. Colours are worked on as three numbers each, red, green and blue in 1/256 of
 * the unit: red << 8, green as in the colour ($03E0), blue as in the colour ($7C00). */
#include "enemies1_own.h"

#define PalettesHeld    W16(0x1E1F)
#define COLOURS         0x104A0         /* $7F04A0: 256 colours of 3 words; sprites have the second half, here from 0 on */
#define STEPS           0x10D58         /* $7F0D58: the same: what has to be added 32 times */
#define DARK_COLOURS    0x7F2779        /* the palettes of bank $BC once more, darker (c/objects_slots.c) */
enum { PALETTES = 0x81CC, PALETTES_END = 0x8FBC /* docs/loader.md: $DF0 bytes, those that exist darker, too */, ALL_PALETTES_END = 0x9052 /* two more behind them, $9016 and $9034: area ground, $B6D1A7 */, ENTRY = 0x60, FIRST = 6 };           /* the first colour of a palette is not stored: it is the transparent one */
#define PLACES(place) for (u16 place = 0; place < 0x10; place += 2)

/* $B6B0AC: all of them to the colour memory, from $7F0100-$7F01FF probably, by the queue */
void queue_palettes(void)
{
    ASSUME(PaletteQueueWrite < 16);
    u16 held = PalettesHeld >> 8, at = 4 * PaletteQueueWrite;
    W16(0x76) = 0;
    for (u16 colour = 0x81; colour < 0x100; colour += 0x10, held >>= 1) {
        if (!(held & 1)) continue;
        W16(PALETTE_QUEUE + at) = 2 * colour - 0x20;
        W16(PALETTE_QUEUE + 2 + at) = colour << 8 | 0x7F;
        at = (at + 4) & 0x3F;
    }
    W16(0x76) = PalettesHeld & 0xFF;                            /* the bits below have come to nothing */
    PaletteQueueWrite = at >> 2;
}
NATIVE(0xB6B0AC, queue_palettes, RTL, 0) { queue_palettes(); }

/* $B6B0EA: one user less for each */
void let_palettes_go(void)
{
    for (int place = 0x0E; place >= 0; place -= 2)
        if (PalettesHeld >> (8 + place / 2) & 1 && --PALETTE_USERS(place) == 0) PALETTE_LOADED(place) = 0;
}
NATIVE(0xB6B0EA, let_palettes_go, RTL, 0) { let_palettes_go(); }

/* $B6B102: one user more for each, so that none is given to somebody else meanwhile */
static u16 hold(u16 at)
{
    W16(at) = 0;
    PLACES(place) {
        W16(at) >>= 1;
        if (PALETTE_LOADED(place) == 0) continue;
        W16(at) |= 0x8000;
        PALETTE_USERS(place)++;
    }
    return PalettesHeld = W16(at);
}
void hold_palettes(void) { hold(0x4C); }
NATIVE(0xB6B102, hold_palettes, RTL, 0) { hold_palettes(); }

/* $B6B162: a palette at CurrentEntry. Leaves the next one's */
#define CurrentEntry    W16(0x8C)
static void put_colour(u16 at, u16 colour)
{
    W16(COLOURS + at) = (colour & 0x1F) << 8;
    W16(COLOURS + at + 2) = colour & 0x03E0;
    W16(COLOURS + at + 4) = colour & 0x7C00;
}
static void split_palette(u16 palette)
{
    for (u16 i = 0; i < 15; i++) put_colour(CurrentEntry + 6 * i, rom16(0xBC0000 | (u16)(palette + 2 * i)));
    CurrentEntry += ENTRY;
}
#define CHECK_ENTRY ASSUME(CurrentEntry % ENTRY == FIRST && CurrentEntry < 8 * ENTRY)
NATIVE(0xB6B162, split_palette, RTS, 0) { CHECK_ENTRY; ASSUME(cpu.db == 0xBC && cpu.y >= PALETTES && cpu.y < ALL_PALETTES_END); split_palette(cpu.y); }

/* $B6B127 */
void hold_and_split_palettes(void)
{
    cpu.db = 0xBC;
    hold(0x76);
    CurrentEntry = FIRST;
    PLACES(place) if (PALETTE_LOADED(place)) split_palette(PALETTE_LOADED(place)); else CurrentEntry += ENTRY;
}
static void check_palettes(void) { PLACES(place) ASSUME(PALETTE_LOADED(place) == 0 || (PALETTE_LOADED(place) >= PALETTES && PALETTE_LOADED(place) < ALL_PALETTES_END)); }
NATIVE(0xB6B127, hold_and_split_palettes, RTL, 0) { check_palettes(); hold_and_split_palettes(); }

/* $B6B397: the dark colours, and the steps from the normal ones to them: (dark - normal) * 8 for red, / 32 for green and blue; right modulo $10000 after 32 of them */
static void compare_palette(u16 palette)
{
    for (u16 i = 0; i < 15; i++) {
        u16 at = CurrentEntry + 6 * i;
        u16 dark = mem16(DARK_COLOURS + palette + 2 * i), normal = rom16(0xBC0000 | (PALETTES + palette + 2 * i));
        put_colour(at, dark);
        W16(STEPS + at) = -((((normal & 0x1F) - (dark & 0x1F)) & 0xFF) << 3);
        W16(STEPS + at + 2) = -((u16)((normal & 0x03E0) - (dark & 0x03E0)) >> 5);
        W16(STEPS + at + 4) = ((dark & 0x7C00) - (normal & 0x7C00)) / 32;
        W16(0x54) = dark & 0x7C00;
    }
    CurrentEntry += ENTRY;
}
static void pointers_for_compare(void)
{
    W16(0x4C) = (u16)COLOURS;
    W16(0x4E) = 0x7F;
    W16(0x50) = (u16)STEPS;
    W16(0x52) = 0x7F;
}
NATIVE(0xB6B397, compare_palette, RTS, 0)
{
    CHECK_ENTRY;
    ASSUME(cpu.x < PALETTES_END - PALETTES);
    ASSUME(W16(0x4C) == (u16)COLOURS && W8(0x4E) == 0x7F && W16(0x50) == (u16)STEPS && W8(0x52) == 0x7F);       /* set just before, by the only caller */
    compare_palette(cpu.x);
}

/* $B6B33E */
void hold_and_compare_palettes(void)
{
    pointers_for_compare();
    cpu.db = 0xBC;
    hold(0x76);
    CurrentEntry = FIRST;
    PLACES(place) if (PALETTE_LOADED(place)) compare_palette(PALETTE_LOADED(place) - PALETTES); else CurrentEntry += ENTRY;
}
NATIVE(0xB6B33E, hold_and_compare_palettes, RTL, 0) { check_palettes(); hold_and_compare_palettes(); }

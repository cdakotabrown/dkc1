/* The loader's tools: copies to the picture chip, unpacking, sets of tiles and registers, the music of a level. docs/loader.md */
#include "game.h"
#include "kernel.h"
#include "sound.h"
#include "loader.h"

/* ---- to the picture chip ----------------------------------------------------------------------------------- */

/* $B999AD, $B999B1 */
void copy_to_vram(u16 source, u8 bank, u16 bytes)
{
    ASSUME((bank & 0x40) || (source >= 0x8000 && bytes != 0 && source + bytes <= 0x10000));     /* from ROM or $7E/$7F, never from the registers or the stack of bank 0 */
    ASSUME((bank & 0xFE) != 0x7E || (source >= 0x200 && bytes != 0 && source + bytes <= 0x10000));     /* ... nor over the stack. Banks $FE and $FF are ROM */
    reg16(0x4302, source);
    reg16(0x4305, bytes);
    reg16(0x4300, 0x1801);
    reg8(0x4304, bank);
    reg8(0x420B, 1);
}
static void end_copy(void) { cpu.x &= 0xFF; cpu.y &= 0xFF; }            /* the original makes X and Y 8 bits wide for a moment */
NATIVE(0xB999B1, copy_to_vram, RTS, X | Y) { copy_to_vram(cpu.a, cpu.x, cpu.y); end_copy(); }
NATIVE(0xB999AD, copy_to_vram_far, RTL, X | Y) { copy_to_vram(cpu.a, cpu.x, cpu.y); end_copy(); }

/* $B999CA: the byte that fills the map is the 0 in the middle of an instruction of this routine (lda #$0800 at $B999D6) */
void clear_tilemap(u16 vram)
{
    reg16(0x2116, vram);
    reg16(0x4302, 0x99D7);
    reg16(0x4308, 0x99D7);
    reg16(0x4305, 0x0800);
    reg16(0x4300, 0x1809);                              /* the source stands still */
    reg8(0x4304, 0x39);
    reg8(0x420B, 1);
}
NATIVE(0xB999CA, clear_tilemap, RTS, 0) { clear_tilemap(cpu.a); }

/* $B999F1 */
void load_palettes(u16 source, u16 count, u8 colour)
{
    ASSUME(source >= 0x8000 && count != 0 && source + 8 * count <= 0x10000);                    /* the palettes lie at $B99A14-$B9D7AD: never the registers below $8000 */
    reg16(0x4302, source);
    reg16(0x4305, count * 8);
    reg16(0x4300, 0x2200);
    reg8(0x4304, 0xB9);
    reg8(0x2121, colour);
    reg8(0x420B, 1);
}
NATIVE(0xB999F1, load_palettes, RTL, X | Y) { load_palettes(cpu.a, cpu.x, cpu.y); }

/* ---- packed tiles ------------------------------------------------------------------------------------------- */

/* $B89833: 64 words, then commands. Runs write a byte, copies take bytes that have been written already (from a place counted from the beginning). */
u16 unpack(u32 packed)
{
    enum { WORDS = 64, END = 0, RUN = 1, COPY = 2, WORD = 3 };
#define RunLength   W16(0x00F7)
#define CopyLength  W8(0x00F9)
#define PackedAt    W16(0x00FA)
#define OUT(i)      W8(UNPACK_BUFFER + (i))
    u32 bank = packed & 0xFF0000;
    u16 at = packed, to = 0;
    ASSUME((packed >> 16) >= 0xC0);                     /* all 13 blocks are in ROM */
    RunLength = 0;
    PackedAt = packed;
    for (u8 command; (command = mem8(bank + 2 * WORDS + at)) != END; ) {
        u8 count = command & 0x3F;
        at++;
        switch (command >> 6) {
        case 0:                                         /* the next bytes as they are */
            for (; count; count--) OUT(to++) = mem8(bank + 2 * WORDS + at++);
            break;
        case RUN: {
            ASSUME(count != 0);                         /* the original would write 65536; no block has it */
            RunLength = count;
            u8 byte = mem8(bank + 2 * WORDS + at++);
            for (; count; count--) OUT(to++) = byte;
            break;
        }
        case COPY: {
            ASSUME(count != 0);                         /* it would be 256; no block has it */
            CopyLength = count;
            u16 from = mem16(bank + 2 * WORDS + at);
            at += 2;
            for (; count; count--) OUT(to++) = OUT(from++);
            break;
        }
        case WORD: {
            u16 word = mem16(bank + (u16)(PackedAt + 2 * count));
            OUT(to) = word;
            OUT(to + 1) = word >> 8;
            to += 2;
            break;
        }
        }
        ASSUME(to <= 0x8604);                           /* never beyond $7E */
    }
    return to;
}
NATIVE(0xB89833, unpack, RTS, X) { cpu.x = unpack((u32)(cpu.a & 0xFF) << 16 | cpu.y); cpu.m = cpu.xf = 0; }
NATIVE(0xB8982F, unpack_far, RTL, X) { cpu.x = unpack((u32)(cpu.a & 0xFF) << 16 | cpu.y); cpu.m = cpu.xf = 0; }

/* ---- sets of registers and tiles ---------------------------------------------------------------------------- */

/* $B9A4DC: a set is a list of registers with their values; bit 15 of the register: two bytes for it and the next one. A register 0 ends it. */
void load_registers(u8 set)
{
    enum { SETS = 0xB9A50E, SET_COUNT = 23 };
    ASSUME(set < SET_COUNT);
    RegisterSet = set;
    u32 at = SETS + rom16(SETS + 2 * set);
    for (u16 reg; (reg = rom16(at)) != 0; ) {
        at += 2;
        W16(0x00BC) = reg;
        if (reg & 0x8000) {
            W16(0x00BC) = reg &= 0x7FFF;
            reg8(reg, rom8(at++));
            reg++;
        } else W8(0x00BD) <<= 1;                        /* scratch: how the original gets at the bit */
        reg8(reg, rom8(at++));
    }
    cpu.db = 0xB9;                                      /* the original saves its own bank, not the caller's */
}
NATIVE(0xB9A4DC, load_registers, RTS, 0) { ASSUME(cpu.a < 0x100); load_registers(cpu.a); }

/* $B9A924: blocks for the picture chip, 7 bytes each: bank (0 = end), address, VRAM address with bit 15 = packed, bytes. The size of a packed block may be
 * more than what is unpacked: then the rest of what was in the buffer goes along (set 14). */
void load_tile_set(u16 set)
{
    enum { SETS = 0xB9A994, SET_COUNT = 30 };
    ASSUME(set < SET_COUNT);
    for (u32 block = SETS + rom16(SETS + 2 * set); rom8(block); block += 7) {
        u16 vram = rom16(block + 3);
        if (vram & 0x8000) {
            unpack((u32)rom8(block) << 16 | rom16(block + 1));
            reg16(0x2116, vram & 0x7FFF);
            reg8(0x4304, 0x7E);
            reg16(0x4302, UNPACK_BUFFER);
        } else {
            reg8(0x4304, rom8(block));
            reg16(0x4302, rom16(block + 1));
            reg16(0x2116, vram);
        }
        reg16(0x4305, rom16(block + 5));
        reg8(0x4301, 0x18);
        reg8(0x4300, 0x01);
        reg8(0x420B, 1);
    }
    cpu.db = 0xB9;                                      /* as load_registers */
}
NATIVE(0xB9A924, load_tile_set, RTS, 0) { load_tile_set(cpu.a); }

/* $B9AD17: which layers are mixed with which fixed colour. 230 entries of 4 bytes: CGADSUB, a colour (word), one byte that is not used */
void set_level_colour_maths(void)
{
    enum { COLOUR_MATHS = 0xB9D7AE };
    ASSUME(LevelNumber < 230);
    u32 entry = COLOUR_MATHS + 4 * LevelNumber;
    u16 colour = rom16(entry + 1);
    reg8(0x2131, rom8(entry));
    reg8(0x2132, 0x20 | (colour & 0x1F));
    reg8(0x2132, 0x40 | (colour >> 5 & 0x1F));
    reg8(0x2132, 0x80 | (colour >> 10 & 0x1F));
    W16(0x004C) = colour >> 5;                          /* scratch */
}
NATIVE(0xB9AD17, set_level_colour_maths, RTL, 0) { set_level_colour_maths(); }

/* ---- memory ------------------------------------------------------------------------------------------------- */

/* $BCB791: what a level starts with as 0: 33 pieces, address and size */
void clear_level_memory(void)
{
    enum { PIECES = 0xBCB7B0 };
    for (u32 piece = PIECES; !(rom16(piece) & 0x8000); piece += 4)
        for (u16 i = 0; i < rom16(piece + 2) / 2; i++) W16(rom16(piece) + 2 * i) = 0;
}
NATIVE(0xBCB791, clear_level_memory, RTL, 0) { clear_level_memory(); }

/* ---- music -------------------------------------------------------------------------------------------------- */

/* $B99023, $B99027 */
void load_song_samples(u16 song)
{
    if (song == SongOfSamples) return;
    SongOfSamples = song;
    upload_song_samples(song);
}
NATIVE(0xB99027, load_song_samples, RTS, 0) { load_song_samples(cpu.a); }
NATIVE(0xB99023, load_song_samples_far, RTL, 0) { load_song_samples(cpu.a); }

/* $B99061: no NMI while the sound CPU is fed */
static void stop_nmi(void) { reg8(0x4200, 1); }
NATIVE(0xB99061, stop_nmi, RTS, 0) { stop_nmi(); }

/* $B990E7 */
void stop_sound(void)
{
    SongPlaying = 0;
    if (!SoundOn) return;
    SoundOn = 0;
    send_sound_command(SOUND_STOP, 0);
}
NATIVE(0xB990E7, stop_sound, RTL, 0) { stop_sound(); }

/* $B990CE */
static void start_song(u16 song)
{
    SongPlaying = song;
    upload_song(song);
    SoundOn = 1;
    send_sound_command(SOUND_START, 0);
}
NATIVE(0xB990CE, start_song, RTL, 0) { start_song(cpu.a); }

/* $B99036 */
void play_song(u16 song)
{
    stop_nmi();
    stop_sound();
    load_song_samples(song);
    start_song(song);
}
NATIVE(0xB99036, play_song, RTL, 0) { play_song(cpu.a); }

/* $B99049 */
void change_song(u16 song) { if (song != SongPlaying) play_song(song); }
NATIVE(0xB99049, change_song, RTL, 0) { change_song(cpu.a); }

/* ---- $B9916D-$B991BB: the makers' player of songs. Nothing calls it: no call, jump or table of the listing names it, and no play has run it ---------------- */
#define ChosenSong  W16(0x1E3D)
enum { SONG_COUNT = 27, SONG_NOT_PLAYED = 10 };

/* $B991A2: song 10 is left out. (The interrupts are not stopped as in play_song.) */
static void unused_play_chosen_song(void)
{
    if (ChosenSong == SONG_NOT_PLAYED) return;
    stop_sound();
    load_song_samples(ChosenSong);
    start_song(ChosenSong);
}
NATIVE(0xB991A2, unused_play_chosen_song, RTS, 0) { unused_play_chosen_song(); }

/* $B9916D: B plays the chosen song, L and R choose the one before and the next, round all 27 */
void unused_sound_player(void)
{
    enum { B = 0x8000, L = 0x0020, R = 0x0010 };
    if (PadPressed1 & B) unused_play_chosen_song();
    if (PadPressed1 & L && --ChosenSong & 0x8000) ChosenSong = SONG_COUNT - 1;
    if (PadPressed1 & R && ++ChosenSong == SONG_COUNT) ChosenSong = 0;
}
NATIVE(0xB9916D, unused_sound_player, RTL, 0) { unused_sound_player(); }

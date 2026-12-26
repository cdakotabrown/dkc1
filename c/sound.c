/* The main processor's side of the sound, $8AB0ED-$8AB538: programs, samples, songs and commands go to the sound CPU. docs/sound.md
 *
 * Whoever sends waits until the sound CPU shows the number of the message before (SoundHandshake), puts data on the ports and then shows a new number. There is
 * no time limit: a sound CPU that does not answer stops the game. */
#include "game.h"
#include "sound.h"

#define SoundHandshake W8(0x0000)               /* bit 7 changes with each message; bit 0: 1 = data, 0 = "go to this address" */
#define BlockAt        W16(0x004C)              /* where the block to send lies, with the bank in $4E */
#define BlockBank      W8(0x004E)
#define BlockBytes     W16(0x004F)

/* samples: the state of an upload */
#define DirectoryEnd   W16(0x0004)              /* next free place in the sound CPU's sample directory */
#define SamplesEnd     W16(0x0006)              /* next free place for a sample */
#define NewSample      W16(0x0008)              /* a directory entry: start, loop point */
#define NewSampleLoop  W16(0x000A)
#define SampleLoop     W16(0x000C)              /* the two words at the head of a sample in ROM: loop point from its start, bytes */
#define SampleBytes    W16(0x000E)
#define SampleCount    W16(0x0010)              /* numbers given so far */
#define ListAt         W16(0x0012)              /* list of samples, with the bank in $14 */
#define ListBank       W16(0x0014)
#define DirectoryKept  W16(0x0016)              /* DirectoryEnd, SamplesEnd, SampleCount behind the common samples. A new song starts from there */
#define SamplesKept    W16(0x0018)
#define CountKept      W16(0x001A)

enum { APUIO0 = 0x2140, APUIO1 = 0x2141, APUIO2 = 0x2142 };
enum {
    SOUND_LOADER   = 0x8AA342, LOADER_BYTES = 0x28, LOADER_TO = 0x04B8,
    SOUND_DRIVER   = 0x8AA36E, DRIVER_BYTES = 0x0D7B, DRIVER_TO = 0x04E8,       /* 4 bytes before its data, as if it had a head */
    DRIVER_START   = 0x05E8,
    COMMON_EFFECTS = 0xC92D95,                  /* a block with a head */
    SONGS          = 0x8AB15E,                  /* 27 pointers of 3 bytes to blocks */
    SONG_SAMPLES   = 0x8AB212,                  /* 28 words: lists in bank $8A, of sample numbers up to $FFFF */
    COMMON_SAMPLES = 0x8AB24A,                  /* such a list */
    SAMPLES        = 0x89FF00,                  /* pointers of 3 bytes */
    DIRECTORY_TO   = 0x3200,                    /* in sound memory: 4 bytes for each sample */
    SAMPLES_TO     = 0x3300,
    SAMPLE_NUMBERS = 0x7000,                    /* in $7E: number of a sample in the game -> its place in the directory */
};

static u8 port(u16 r) { return rd8(r); }        /* rd8 lets the clock run on; the sound CPU would never answer otherwise */
static void wait_for_answer(void) { while (port(APUIO0) != SoundHandshake) {} }
static void show_number(u8 number) { SoundHandshake = number; reg8(APUIO0, number); }

/* $8AB0ED: the console's own start program in the sound CPU shows $AA, $BB when it is ready, and takes the first bytes: a better loader. */
void upload_sound_loader(void)
{
    for (;;) {
        u8 low = port(APUIO0);
        if ((low | port(APUIO1) << 8) == 0xBBAA) break;
    }
    reg16(APUIO2, LOADER_TO);
    reg16(APUIO0, 0x01CC);                      /* $CC = begin, 1 = data follow */
    while (port(APUIO0) != 0xCC) {}
    for (u8 i = 0; i < LOADER_BYTES; i++) {
        reg8(APUIO1, rom8(SOUND_LOADER + i));
        reg8(APUIO0, i);
        while (port(APUIO0) != i) {}
    }
    reg16(APUIO0, LOADER_BYTES + 1);            /* a number left out, and 0 in port 1: go to it */
    while (port(APUIO0) != LOADER_BYTES + 1) {}
    SoundHandshake = LOADER_BYTES + 1;
}
NATIVE(0x8AB0ED, upload_sound_loader, RTL, A) { upload_sound_loader(); cpu.a = LOADER_BYTES + 1; cpu.x &= 0xFF; cpu.y &= 0xFF; }

/* True if a block touches the stack page ($0100-$01FF of a bank that shows low memory, or of $7E) or the console's registers ($2000-$7FFF of such a bank). It may run on
 * into the next bank. */
static bool reaches_stack_or_registers(u32 from, u32 bytes)
{
    for (u32 bank = from >> 16; bank <= (from + bytes - 1) >> 16; bank++) {
        bool low = (bank & 0x7F) < 0x40;
        if (!low && (bank & 0xFF) != 0x7E) continue;
        if (from < (bank << 16 | 0x0200) && from + bytes > (bank << 16 | 0x0100)) return true;
        if (low && from < (bank << 16 | 0x8000) && from + bytes > (bank << 16 | 0x2000)) return true;
    }
    return false;
}

/* $8AB504: one byte after the other, each with its address. The data begin 4 bytes behind BlockAt: most blocks have a head of size and address there. */
static void send_block(u16 to)
{
    BlockAt += 4;                               /* never into the next bank */
    /* What is sent: driver, effects, songs and samples from the ROM, the four bytes at $0008 and the table at $7E7000 (all callers are in this file). Nothing in the stack page,
     * where the C leaves other bytes below the pointer than the original, and nothing among the registers, where the beam's position ($213C) depends on time, which the C does
     * not take. Invented blocks that differed in one byte: $00:0008 with $CA60 bytes and $87:FD64 with $14EF (both at $01F6 of a bank), $B8:171E with $3001 (at $213C). */
    ASSUME(!reaches_stack_or_registers(BlockAt | (u32)BlockBank << 16, BlockBytes ? BlockBytes : 0x10000));
    u32 from = BlockAt | (u32)BlockBank << 16;
    u16 i = 0;
    do {
        wait_for_answer();
        reg8(APUIO1, mem8(from + i));
        reg16(APUIO2, to + i);
        show_number((SoundHandshake ^ 0x80) | 1);
    } while (++i != BlockBytes);
}
NATIVE(0x8AB504, send_block, RTS, A)
{
    u16 to = cpu.a >> 8 | cpu.a << 8;           /* the original wants the low byte above the high one */
    send_block(to);
    cpu.a = (to & 0xFF00) | SoundHandshake;
}

static void send_block_from(u32 at, u16 bytes, u16 to)
{
    BlockAt = at;
    BlockBank = at >> 16;
    BlockBytes = bytes;
    send_block(to);
}

/* $8AB4EB: a block with a head: bytes, address in sound memory */
static void send_block_with_head(void)
{
    u32 head = BlockAt | (u32)BlockBank << 16;
    BlockBytes = mem16(head);
    send_block(mem16(head + 2));
}
NATIVE(0x8AB4EB, send_block_with_head, RTS, 0) { send_block_with_head(); }

/* $8AB133: the driver, and the effects that all levels share. The driver does not start before a song is there. */
void upload_sound_driver(void)
{
    send_block_from(SOUND_DRIVER, DRIVER_BYTES, DRIVER_TO);
    BlockAt = COMMON_EFFECTS & 0xFFFF;
    BlockBank = COMMON_EFFECTS >> 16;
    send_block_with_head();
}
NATIVE(0x8AB133, upload_sound_driver, RTL, 0) { upload_sound_driver(); }

/* $8AB1AF: to the running driver */
void send_sound_command(u8 command, u8 value)
{
    wait_for_answer();
    reg16(APUIO1, command | value << 8);
    show_number((SoundHandshake ^ 0x80) | 1);
}
NATIVE(0x8AB1AF, send_sound_command, RTL, Y) { send_sound_command(cpu.x, cpu.x >> 8); }

/* $8AB1CB: the sound CPU has to be in its loader (SOUND_STOP). At the end it is told to run the driver, which shows $FF in port 1 when it does. */
void upload_song(u16 song)
{
    ASSUME(song < 27);                          /* the table has 27 entries; here and not in the NATIVE line, for C of other files calls this, too */
    u32 block = rom24(SONGS + (u16)(3 * song));
    BlockAt = block;
    W16(0x004E) = block >> 16;
    send_block_with_head();
    wait_for_answer();
    reg16(APUIO2, DRIVER_START);
    show_number((SoundHandshake ^ 0x80) & 0x80);
    while (port(APUIO1) != 0xFF) {}
}
NATIVE(0x8AB1CB, upload_song, RTL, 0) { upload_song(cpu.a); cpu.m = cpu.xf = 0; }

/* $8AB44F: the samples of the list at ListAt. Each gets the next number, a place in memory and an entry in the directory; the driver finds the number through
 * the table SAMPLE_NUMBERS, which goes into the first bytes of the driver's own memory. */
static void upload_samples(void)
{
    u32 list = ListAt | (u32)(ListBank & 0xFF) << 16;
    for (u16 i = 0; mem16(list + i) != 0xFFFF; i += 2) {
        u16 sample = mem16(list + i);
        W8(SAMPLE_NUMBERS + sample) = SampleCount++;
        u32 entry = SAMPLES + (u16)(3 * sample);  /* the table has 70 entries and the lists' largest number is 69. From 86 on the place lies behind the bank's end, in bank $8A's
                                                   * low half, which is memory and registers and not the ROM: read as the processor does */
        u32 at = mem16(entry) | (u32)(mem16(entry + 2) & 0xFF) << 16;
        SampleLoop = mem16(at);
        SampleBytes = mem16(at + 2);
        send_block_from(at, SampleBytes, SamplesEnd);
        NewSample = SamplesEnd;
        NewSampleLoop = SamplesEnd + SampleLoop;
        send_block_from(0x000008 - 4, 4, DirectoryEnd);                 /* NewSample and NewSampleLoop */
        DirectoryEnd += 4;
        SamplesEnd += SampleBytes;
    }
    send_block_from(0x7E0000 + SAMPLE_NUMBERS - 4, 0xFF, DRIVER_TO);    /* 255 of the 256: the last number is never sent */
}

/* $8AB429: from the beginning */
static void upload_first_samples(void)
{
    DirectoryEnd = DIRECTORY_TO;
    SamplesEnd = SAMPLES_TO;
    SampleCount = 0;
    upload_samples();
}
NATIVE(0x8AB429, upload_first_samples, RTS, 0) { upload_first_samples(); cpu.m = cpu.xf = 0; }

/* $8AB43C: behind the common ones */
static void upload_further_samples(void)
{
    DirectoryEnd = DirectoryKept;
    SamplesEnd = SamplesKept;
    SampleCount = CountKept;
    upload_samples();
}
NATIVE(0x8AB43C, upload_further_samples, RTS, 0) { upload_further_samples(); cpu.m = cpu.xf = 0; }

/* $8AB3F6 */
void upload_common_samples(void)
{
    ListAt = COMMON_SAMPLES & 0xFFFF;
    ListBank = COMMON_SAMPLES >> 16;
    upload_first_samples();
    DirectoryKept = DirectoryEnd;
    SamplesKept = SamplesEnd;
    CountKept = SampleCount;
}
NATIVE(0x8AB3F6, upload_common_samples, RTL, 0) { upload_common_samples(); cpu.m = cpu.xf = 0; }

/* $8AB414 */
void upload_song_samples(u16 song)
{
    ASSUME(song < 28);                          /* 28 lists */
    ListAt = rom16(SONG_SAMPLES + 2 * song);
    ListBank = SONG_SAMPLES >> 16;
    upload_further_samples();
}
NATIVE(0x8AB414, upload_song_samples, RTL, 0) { upload_song_samples(cpu.a); cpu.m = cpu.xf = 0; }

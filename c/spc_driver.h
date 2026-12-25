/* The sound CPU's program in C: its memory, by the names of cfg/spc.d/ram.txt, and what it needs from outside. docs/sound.md, "The driver"
 *
 * It is not connected with the program: that still runs the original in pc/3rd/lakesnes. tools/spccheck.py compares the two. Like the rest of the readable C it keeps
 * nothing in C variables: everything lies in the sound CPU's 64 KiB, at the original's addresses. Not kept are $01-$06 (scratch, always written before it is read)
 * and the stack. */
#ifndef SPC_DRIVER_H
#define SPC_DRIVER_H
#include <stdint.h>
#include <stdbool.h>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32;

/* What stands around the sound CPU. A read of a timer's count sets it to 0; the driver asks for it again and again, so the time has to go on in there. */
typedef struct SpcHost {
    u8 *ram;                                /* 64 KiB */
    u8 (*read)(u8 reg);                     /* $F0-$FF without the sound chip's two */
    void (*write)(u8 reg, u8 value);
    u8 (*chip_read)(u8 reg);                /* the sound chip (S-DSP), by its own numbers */
    void (*chip_write)(u8 reg, u8 value);
} SpcHost;
extern const SpcHost *spc_host;

#define S8(a)  (spc_host->ram[(u16)(a)])

enum { CONTROL = 0xF1, PORT0 = 0xF4, PORT1 = 0xF5, PORT2 = 0xF6, PORT3 = 0xF7, TIMER0_TARGET = 0xFA, TIMER1_TARGET = 0xFB, TIMER0_COUNT = 0xFD, TIMER1_COUNT = 0xFE };

/* the sound chip: + 16 * voice */
enum { VOL_LEFT = 0, VOL_RIGHT = 1, PITCH_LOW = 2, PITCH_HIGH = 3, SAMPLE = 4, ENVELOPE1 = 5, ENVELOPE2 = 6, GAIN = 7 };
/* and for all voices. FLAGS: $80 stop, $40 silence, $20 the echo does not write into memory, the rest is the clock of the noise */
enum {
    MAIN_LEFT = 0x0C, MAIN_RIGHT = 0x1C, ECHO_LEFT = 0x2C, ECHO_RIGHT = 0x3C, KEY_ON = 0x4C, KEY_OFF = 0x5C, FLAGS = 0x6C,
    ECHO_FEEDBACK = 0x0D, PITCH_MODULATION = 0x2D, NOISE_VOICES = 0x3D, ECHO_VOICES = 0x4D, DIRECTORY = 0x5D, ECHO_PLACE = 0x6D, ECHO_DELAY = 0x7D, ECHO_FILTER = 0x0F,
};

/* tables and blocks */
enum { SAMPLE_NUMBERS = 0x04E8, PITCHES = 0x11E6, SONG = 0x12A0, EFFECTS = 0x2380, ECHO_BUFFER = 0xDF00, ECHO_BUFFER_END = 0xFF00 };

#define FadeAmount       S8(0x0B)           /* its high byte, $0C, is 0 from the console's start on */
#define FadeSpeed        S8(0x0D)
#define NoiseClock       S8(0x0E)
#define EchoLocked       S8(0x0F)
#define KeptLeft(i)      S8(0x10 + (i))
#define KeptRight(i)     S8(0x15 + (i))
#define KeptEnvelope1(i) S8(0x1A + (i))
#define KeptEnvelope2(i) S8(0x1F + (i))
#define Playing          S8(0x24)
#define Mono             S8(0x25)
#define SongCount        S8(0x26)
#define SongTempo        S8(0x27)
#define SongStep         S8(0x28)
#define EffectCount      S8(0x29)
#define EffectTempo      S8(0x2A)
#define EffectStep       S8(0x2B)
#define Clock            S8(0xEC)
#define Part             S8(0xED)
#define MainLeft         S8(0x0230)
#define MainRight        S8(0x0231)
#define EchoLeft         S8(0x0232)
#define EchoRight        S8(0x0233)
#define LastNumber       S8(0x04DE)
#define MessageValue     S8(0x04E0)

/* the 16 channels: 0-7 belong to the song, 8-15 to the effects. Channel c sounds on voice c & 7 */
#define StepsHigh(c)     S8(0x2C + (c))
#define StepsLow(c)      S8(0x3C + (c))
#define PlaceLow(c)      S8(0x4C + (c))
#define PlaceHigh(c)     S8(0x5C + (c))
#define FineTune(c)      S8(0x6C + (c))
#define PitchHigh(c)     S8(0x7C + (c))
#define PitchLow(c)      S8(0x8C + (c))
#define CallPlace(c)     S8(0xDC + (c))
#define Active(c)        S8(0x0110 + (c))
#define FixedLow(c)      S8(0x0120 + (c))
#define FixedHigh(c)     S8(0x0130 + (c))
#define Transpose(c)     S8(0x0140 + (c))
#define LongLengths(c)   S8(0x0190 + (c))
#define Taken(c)         S8(0x01A0 + (c))   /* 0-7: an effect has the voice. For 8-15 always 0: nobody takes a voice from an effect */
#define Sample(c)        S8(0x0244 + (c))
#define VolumeLeft(c)    S8(0x0254 + (c))
#define VolumeRight(c)   S8(0x0264 + (c))
#define Envelope1(c)     S8(0x0274 + (c))
#define Envelope2(c)     S8(0x0284 + (c))
#define EchoOn(c)        S8(0x0294 + (c))

#define Bends(c)         S8(0x0150 + (c))
enum { SLIDE = 1, VIBRATO = 2, TREMOLO = 4 };
/* what is going on in a note ... */
#define SlideLate(c)     S8(0x0160 + (c))
#define SlideWait(c)     S8(0x0100 + (c))
#define SlideLeft(c)     S8(0x9C + (c))
#define SlideBackLeft(c) S8(0x0180 + (c))
#define VibratoLate(c)   S8(0xCC + (c))
#define VibratoWait(c)   S8(0xBC + (c))
#define VibratoLeft(c)   S8(0xAC + (c))
#define TremoloLate(c)   S8(0x02A4 + (c))
#define TremoloWait(c)   S8(0x02B4 + (c))
#define TremoloLeft(c)   S8(0x02E4 + (c))
/* ... and what the commands said, for each new note */
#define SlideDelay(c)       S8(0x01B0 + (c))
#define SlideInterval(c)    S8(0x01C0 + (c))
#define SlideSteps(c)       S8(0x01D0 + (c))
#define SlideBack(c)        S8(0x01E0 + (c))
#define SlideChange(c)      S8(0x0170 + (c))
#define VibratoHalf(c)      S8(0x0200 + (c))
#define VibratoInterval(c)  S8(0x0210 + (c))
#define VibratoDelay(c)     S8(0x0220 + (c))
#define VibratoChange(c)    S8(0x0234 + (c))
#define TremoloHalf(c)      S8(0x02F4 + (c))
#define TremoloInterval(c)  S8(0x02C4 + (c))
#define TremoloDelay(c)     S8(0x0304 + (c))
#define TremoloChange(c)    S8(0x02D4 + (c))
#define TremoloBaseLeft(c)  S8(0x0314 + (c))
#define TremoloBaseRight(c) S8(0x0324 + (c))

/* calls inside each other: 8 places for each channel, numbered through */
#define CallLow(i)       S8(0x0334 + (i))
#define CallHigh(i)      S8(0x03B4 + (i))
#define CallTimes(i)     S8(0x0434 + (i))

static inline void chip(u8 reg, u8 value) { spc_host->chip_write(reg, value); }
static inline void chip_bit(u8 reg, u8 c, bool on)      /* registers with a bit for each voice */
{
    u8 bit = 1 << (c & 7), old = spc_host->chip_read(reg);
    chip(reg, on ? old | bit : old & ~bit);
}
static inline u16 place_of(u8 c) { return PlaceLow(c) | PlaceHigh(c) << 8; }
static inline void set_place(u8 c, u16 place) { PlaceLow(c) = place; PlaceHigh(c) = place >> 8; }

/* spc_driver.c: the program from outside. Both rounds come back wherever the original begins its loop anew. */
u16 spc_loader_round(void);                 /* one look at the ports; not 0: the address at which to go on, SPC_START for the driver */
void spc_driver_start(void);
bool spc_driver_round(void);                /* one message, one tick; false: it is stopped, back to the loader */
enum { SPC_START = 0x05E8 };

/* spc_channel.c */
void spc_step_channel(u8 c);
void spc_bend_channel(u8 c);
void spc_key_off(u8 c);

/* spc_commands.c */
bool spc_run_command(u8 c, u8 command);         /* false: the channel has ended */
#endif

/* The sound CPU's program: the 49 commands of songs and effects ($0A6E-$1003 in its memory, table $1014). docs/sound.md, "Commands of songs and effects" */
#include "spc_driver.h"

static u8 operand(u8 c, u8 n) { return S8(place_of(c) + n); }               /* 1 is the byte behind the command */
static u8 mean(u8 left, u8 right) { return (left + right) >> 1; }           /* of bytes without a sign: -10 and 10 make 128, very loud */

/* ---- the course of a channel ----------------------------------------------------------------------------------------------------- */
static void go_to(u8 c, u8 n) { u8 low = operand(c, n); PlaceHigh(c) = operand(c, n + 1); PlaceLow(c) = low; }

/* An effect gives the voice back, and with it the echo the song's channel had. A voice of noise comes back as a voice of tones. */
static void end(u8 c)
{
    Active(c) = 0;
    if (!Taken(c)) spc_key_off(c);
    if (c < 8) return;
    Taken(c - 8) = 0;
    chip_bit(NOISE_VOICES, c, false);
    chip_bit(ECHO_VOICES, c, EchoOn(c - 8));
}

/* times, address. What is kept is the address of the command itself; `call_back` finds address and times there. */
static void call(u8 c)
{
    u8 i = CallPlace(c)++;
    CallTimes(i) = operand(c, 1);
    CallHigh(i) = PlaceHigh(c);
    CallLow(i) = PlaceLow(c);
    go_to(c, 2);
}
static void call_back(u8 c)
{
    u8 i = --CallPlace(c);
    PlaceHigh(c) = CallHigh(i);
    PlaceLow(c) = CallLow(i);
    if (--CallTimes(i)) { CallPlace(c)++; go_to(c, 2); }
    else set_place(c, place_of(c) + 4);
}

static void go_to_command(u8 c) { go_to(c, 1); }
static void go_to_part(u8 c) { go_to(c, 2 * Part + 1); }                    /* a table of addresses follows */
static void set_part(u8 c) { Part = operand(c, 1); }

/* ---- lengths, tempo -------------------------------------------------------------------------------------------------------------- */
static void long_lengths(u8 c) { LongLengths(c) = 1; }
static void short_lengths(u8 c) { LongLengths(c) = 0; }
static void fixed_length(u8 c)
{
    if (LongLengths(c)) { FixedHigh(c) = operand(c, 1); FixedLow(c) = operand(c, 2); set_place(c, place_of(c) + 3); }
    else { FixedLow(c) = operand(c, 1); set_place(c, place_of(c) + 2); }    /* FixedHigh stays */
}
static void fixed_length_off(u8 c) { FixedLow(c) = FixedHigh(c) = 0; }
static void tempo(u8 c) { SongTempo = operand(c, 1); }                      /* the song's, also from an effect */
static void tempo_add(u8 c) { SongTempo += operand(c, 1); }
static void clock(u8 c) { Clock = operand(c, 1); }

/* ---- how the next notes sound ---------------------------------------------------------------------------------------------------- */
static void take_sample(u8 c) { FineTune(c) = 0; Sample(c) = S8(SAMPLE_NUMBERS + operand(c, 1)); }
static void take_volume(u8 c, u8 n)
{
    VolumeLeft(c) = Mono ? mean(operand(c, n), operand(c, n + 1)) : operand(c, n);
    VolumeRight(c) = Mono ? VolumeLeft(c) : operand(c, n + 1);
}
static void sample(u8 c) { take_sample(c); }
static void volume(u8 c) { take_volume(c, 1); }
static void sample_volume(u8 c) { take_sample(c); take_volume(c, 2); }
static void envelope(u8 c) { Envelope1(c) = operand(c, 1); Envelope2(c) = operand(c, 2); }
static void fine_tune(u8 c) { FineTune(c) = operand(c, 1); }
static void transpose(u8 c) { Transpose(c) = operand(c, 1); }
static void transpose_add(u8 c) { Transpose(c) += operand(c, 1); }

/* Five sets of volume and envelope for all channels. Taken they go straight to the chip, also if an effect has the voice, and the next note replaces them with the channel's
 * own. From an effect they go to registers from $80 up, which do not exist. No song uses them. */
static void keep(u8 c, u8 i) { KeptLeft(i) = operand(c, 1); KeptRight(i) = operand(c, 2); KeptEnvelope1(i) = operand(c, 3); KeptEnvelope2(i) = operand(c, 4); }
static void take(u8 c, u8 i)
{
    u8 voice = c << 4;
    chip(voice | VOL_LEFT, KeptLeft(i));
    chip(voice | VOL_RIGHT, KeptRight(i));
    chip(voice | ENVELOPE1, KeptEnvelope1(i));
    chip(voice | ENVELOPE2, KeptEnvelope2(i));
}
static void keep_1(u8 c) { keep(c, 0); }
static void keep_2(u8 c) { keep(c, 1); }
static void keep_3(u8 c) { keep(c, 2); }
static void keep_4(u8 c) { keep(c, 3); }
static void keep_5(u8 c) { keep(c, 4); }
static void take_1(u8 c) { take(c, 0); }
static void take_2(u8 c) { take(c, 1); }
static void take_3(u8 c) { take(c, 2); }
static void take_4(u8 c) { take(c, 3); }
static void take_5(u8 c) { take(c, 4); }

/* ---- changes within a note --------------------------------------------------------------------------------------------------------- */
static void set_slide(u8 c, u8 steps, u8 back, s8 change)
{
    Bends(c) |= SLIDE;
    SlideDelay(c) = operand(c, 1);
    SlideInterval(c) = operand(c, 2);
    SlideSteps(c) = steps;
    SlideBack(c) = back;
    SlideChange(c) = change;
}
static void slide_up(u8 c) { set_slide(c, operand(c, 3), operand(c, 5), operand(c, 4)); }
static void slide_down(u8 c) { set_slide(c, operand(c, 3), operand(c, 5), -operand(c, 4)); }
/* there and back: as many changes the other way first */
static void swing_up(u8 c) { set_slide(c, 2 * operand(c, 3), operand(c, 3), -operand(c, 4)); }
static void swing_down(u8 c) { set_slide(c, 2 * operand(c, 3), operand(c, 3), operand(c, 4)); }
static void slide_off(u8 c) { Bends(c) &= ~SLIDE; }

static void set_vibrato(u8 c, u8 delay)
{
    Bends(c) |= VIBRATO;
    VibratoHalf(c) = operand(c, 1);
    VibratoInterval(c) = operand(c, 2);
    VibratoChange(c) = operand(c, 3);
    VibratoDelay(c) = delay;
}
static void vibrato(u8 c) { set_vibrato(c, 0); }
static void vibrato_late(u8 c) { set_vibrato(c, operand(c, 4)); }
static void vibrato_off(u8 c) { Bends(c) &= ~VIBRATO; }

/* Each note of a tremolo begins from the volume of now: a new volume (command 2) counts only after the next command $2F. */
static void tremolo(u8 c)
{
    Bends(c) |= TREMOLO;
    TremoloHalf(c) = operand(c, 1);
    TremoloInterval(c) = operand(c, 2);
    TremoloChange(c) = operand(c, 3);
    TremoloDelay(c) = operand(c, 4);
    TremoloBaseLeft(c) = VolumeLeft(c);
    TremoloBaseRight(c) = VolumeRight(c);
}
static void tremolo_off(u8 c) { Bends(c) &= ~TREMOLO; }

/* ---- for all voices ---------------------------------------------------------------------------------------------------------------- */
static void main_volume(u8 c)
{
    chip(MAIN_LEFT, operand(c, 1));             /* a mistake: with Mono, too, the left side gets its own volume, only the right side the mean */
    MainLeft = Mono ? mean(operand(c, 1), operand(c, 2)) : operand(c, 1);
    chip(MAIN_RIGHT, MainRight = Mono ? MainLeft : operand(c, 2));
}
static void fade_speed(u8 c) { FadeSpeed = operand(c, 1); }

/* feedback, left, right. From now on the echo writes into its buffer. */
static void echo(u8 c)
{
    chip(ECHO_FEEDBACK, operand(c, 1));
    chip(ECHO_LEFT, EchoLeft = operand(c, 2));
    chip(ECHO_RIGHT, EchoRight = operand(c, 3));
    EchoLocked = 0;
    chip(FLAGS, 0);
}
static void echo_filter(u8 c) { for (u8 i = 0; i < 8; i++) chip(ECHO_FILTER + 0x10 * i, operand(c, i + 1)); }

/* These four go to the voice, also if an effect has it just now. */
static void echo_on(u8 c) { chip_bit(ECHO_VOICES, c, true); EchoOn(c) = 1; }
static void echo_off(u8 c) { chip_bit(ECHO_VOICES, c, false); EchoOn(c) = 0; }
static void noise_on(u8 c) { chip_bit(NOISE_VOICES, c, true); }
static void noise_off(u8 c) { chip_bit(NOISE_VOICES, c, false); }
static void noise_clock(u8 c) { NoiseClock = operand(c, 1); chip(FLAGS, NoiseClock | EchoLocked); }

/* ---- $1014 -------------------------------------------------------------------------------------------------------------------------- */
enum { MOVES = 0 };                             /* the command sets the place itself */
static const struct { void (*run)(u8 c); u8 bytes; } commands[] = {
    /* 00 */ { end, MOVES }, { sample, 2 }, { volume, 3 }, { go_to_command, MOVES }, { call, MOVES }, { call_back, MOVES }, { fixed_length, MOVES }, { fixed_length_off, 1 },
    /* 08 */ { slide_up, 6 }, { slide_down, 6 }, { slide_off, 1 }, { tempo, 2 }, { tempo_add, 2 }, { vibrato, 4 }, { vibrato_off, 1 }, { vibrato_late, 5 },
    /* 10 */ { envelope, 3 }, { main_volume, 3 }, { fine_tune, 2 }, { transpose, 2 }, { transpose_add, 2 }, { echo, 4 }, { echo_on, 1 }, { echo_off, 1 },
    /* 18 */ { echo_filter, 9 }, { noise_clock, 2 }, { noise_on, 1 }, { noise_off, 1 }, { keep_1, 5 }, { keep_2, 5 }, { keep_3, 5 }, { keep_4, 5 },
    /* 20 */ { keep_5, 5 }, { take_1, 1 }, { take_2, 1 }, { take_3, 1 }, { take_4, 1 }, { take_5, 1 }, { swing_up, 5 }, { swing_down, 5 },
    /* 28 */ { sample_volume, 4 }, { fade_speed, 2 }, { clock, 2 }, { long_lengths, 1 }, { short_lengths, 1 }, { go_to_part, MOVES }, { set_part, 2 }, { tremolo, 5 },
    /* 30 */ { tremolo_off, 1 },
};

/* A command from $31 to $7F would lead the original into bytes that are no addresses; no song and no effect has one (tools/spcsong.py). Here the channel ends. */
bool spc_run_command(u8 c, u8 command)
{
    if (command >= sizeof commands / sizeof *commands) { Active(c) = 0; return false; }
    commands[command].run(c);
    if (commands[command].bytes) set_place(c, place_of(c) + commands[command].bytes);
    return command != 0;
}

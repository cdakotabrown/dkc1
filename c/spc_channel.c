/* The sound CPU's program: one channel of a song or an effect ($074E-$0A6D in its memory): lengths, notes, and what changes within a note. docs/sound.md */
#include "spc_driver.h"

static u8 voice_registers(u8 c) { return (c & 7) << 4; }

/* The chip has one bit for each voice here, and all of the others are written as 0. That works only because the chip has had time to look (it does every 64 cycles)
 * before the next voice's turn: tools/spccheck.py counts how often it had not, and never found one in the game's songs. */
void spc_key_off(u8 c) { chip(KEY_OFF, 1 << (c & 7)); }

static void add_to_pitch(u8 c, s8 change)
{
    u16 pitch = (PitchLow(c) | PitchHigh(c) << 8) + change;
    PitchLow(c) = pitch;
    PitchHigh(c) = pitch >> 8;
    if (Taken(c)) return;
    chip(voice_registers(c) | PITCH_LOW, PitchLow(c));
    chip(voice_registers(c) | PITCH_HIGH, PitchHigh(c));
}

/* ---- in each tick --------------------------------------------------------------------------------------------------------------- */
enum { OVER = 0xFF };                           /* in SlideLate; so a delay of 255 means "never" */

/* a number of equal changes; the first SlideBackLeft of them go the other way */
static void slide(u8 c)
{
    if (SlideLate(c)) {
        if (SlideLate(c) == OVER || --SlideLate(c)) return;
        SlideWait(c) = 1;                       /* after a delay the first change comes at once, without one after SlideInterval */
    }
    if (--SlideWait(c)) return;
    SlideWait(c) = SlideInterval(c);
    s8 change = SlideChange(c);
    if (SlideBackLeft(c)) {
        SlideBackLeft(c)--;
        change = -change;
    }
    add_to_pitch(c, change);
    if (--SlideLeft(c) == 0) SlideLate(c) = OVER;
}

static void vibrato(u8 c)
{
    if (VibratoLate(c)) { VibratoLate(c)--; return; }
    if (--VibratoWait(c)) return;
    VibratoWait(c) = VibratoInterval(c);
    add_to_pitch(c, VibratoChange(c));
    if (--VibratoLeft(c)) return;
    VibratoLeft(c) = VibratoHalf(c);
    VibratoChange(c) = -VibratoChange(c);
}

/* the same with the volume of both sides */
static void tremolo(u8 c)
{
    if (TremoloLate(c)) { TremoloLate(c)--; return; }
    if (--TremoloWait(c)) return;
    TremoloWait(c) = TremoloInterval(c);
    VolumeLeft(c) += TremoloChange(c);
    VolumeRight(c) += TremoloChange(c);
    if (!Taken(c)) {
        chip(voice_registers(c) | VOL_LEFT, VolumeLeft(c));
        chip(voice_registers(c) | VOL_RIGHT, VolumeRight(c));
    }
    if (--TremoloLeft(c)) return;
    TremoloLeft(c) = TremoloHalf(c);
    TremoloChange(c) = -TremoloChange(c);
}

/* $091C */
void spc_bend_channel(u8 c)
{
    if (Bends(c) & SLIDE) slide(c);
    if (Bends(c) & VIBRATO) vibrato(c);
    if (Bends(c) & TREMOLO) tremolo(c);
}

/* ---- a new note ------------------------------------------------------------------------------------------------------------------ */
/* Vibrato and tremolo begin upwards, with half a swing, so that they stay around the note. */
static void begin_bends(u8 c)
{
    if (Bends(c) & SLIDE) {
        SlideLate(c) = SlideDelay(c);
        SlideWait(c) = SlideInterval(c);
        SlideLeft(c) = SlideSteps(c);
        SlideBackLeft(c) = SlideBack(c);
    }
    if (Bends(c) & VIBRATO) {
        if (VibratoChange(c) & 0x80) VibratoChange(c) = -VibratoChange(c);
        VibratoLeft(c) = VibratoHalf(c) >> 1;
        VibratoWait(c) = VibratoInterval(c);
        VibratoLate(c) = VibratoDelay(c);
    }
    if (Bends(c) & TREMOLO) {
        if (TremoloChange(c) & 0x80) TremoloChange(c) = -TremoloChange(c);
        TremoloLeft(c) = TremoloHalf(c) >> 1;
        TremoloWait(c) = TremoloInterval(c);
        TremoloLate(c) = TremoloDelay(c);
        VolumeLeft(c) = TremoloBaseLeft(c);     /* too late for this note: the chip has got the volume where the last tremolo stopped. It is heard with the first change */
        VolumeRight(c) = TremoloBaseRight(c);
    }
}

/* 62 pitches, 12 to the octave; place 37 is the sample's own speed. Nothing keeps a note inside: what lies behind the table (the song) is a pitch, too. */
static u16 pitch_of(u8 c, u8 note)
{
    u8 place = (note + Transpose(c)) << 1;      /* loses the note's bit 7 */
    u8 low = S8(PITCHES + place), high = S8(PITCHES + place + 1);
    u16 pitch = low | high << 8;
    bool down = FineTune(c) & 0x80;
    u8 much = down ? -FineTune(c) : FineTune(c);
    u16 change = (u16)((low * much >> 8) + high * much) >> 2;       /* pitch * much / 1024: 127 is one eighth */
    return down ? pitch - change : pitch + change;
}

enum { REST = 0x80 };
static void play_note(u8 c, u8 note)
{
    u8 voice = voice_registers(c);
    if (note == REST) {
        if (Taken(c)) return;
        spc_key_off(c);
        chip(voice | PITCH_LOW, 0);
        chip(voice | PITCH_HIGH, 0);
        return;
    }
    if (Taken(c)) return;                       /* so PitchLow and PitchHigh stay those of the last note that was heard */
    u16 pitch = pitch_of(c, note);
    chip(voice | VOL_LEFT, VolumeLeft(c));
    chip(voice | VOL_RIGHT, VolumeRight(c));
    begin_bends(c);
    chip(voice | PITCH_LOW, PitchLow(c) = pitch);
    chip(voice | PITCH_HIGH, PitchHigh(c) = pitch >> 8);
    chip(voice | SAMPLE, Sample(c));
    chip(voice | ENVELOPE1, Envelope1(c));
    chip(voice | ENVELOPE2, Envelope2(c));
    chip(voice | GAIN, 0x7F);
    chip(KEY_OFF, 0);
    chip(KEY_ON, 1 << (c & 7));
}

/* $08E3: behind the note, high byte first, or the same for all */
static void take_length(u8 c)
{
    u16 place = place_of(c);
    if (FixedLow(c)) {                          /* so a fixed length of 256, 512 ... counts as none */
        StepsLow(c) = FixedLow(c);
        StepsHigh(c) = FixedHigh(c);
        set_place(c, place + 1);
    } else if (LongLengths(c)) {
        StepsHigh(c) = S8(place + 1);
        StepsLow(c) = S8(place + 2);
        set_place(c, place + 3);
    } else {
        StepsLow(c) = S8(place + 1);            /* StepsHigh is 0 here: only then there is an event */
        set_place(c, place + 2);
    }
}

/* $074E: a step. All commands up to the next note belong to it: each sets StepsLow to 1, so that the count comes to 0 at once. Command $15 (echo) forgets that. It stands
 * where the count is 0 and goes to 255, which is an event, too; but a second one right behind it, or one behind a note of length 0, finds 255 and goes to 254: the channel stands still
 * for 254 steps. No song does that. */
enum { ECHO = 0x15 };
void spc_step_channel(u8 c)
{
    while (Active(c)) {
        u8 left = --StepsLow(c);
        bool event = StepsHigh(c) == 0 && (left == 0 || left == 0xFF);      /* a length of 0 is one of 1 */
        if (!event) {
            if (left == 0xFF) StepsHigh(c)--;
            else if (left == 1 && StepsHigh(c) == 0 && !Taken(c)) spc_key_off(c);       /* each note ends a step early; one of a single step does not */
            spc_bend_channel(c);
            return;
        }
        u8 code = S8(place_of(c));
        if (code & 0x80) {
            play_note(c, code);
            take_length(c);
            spc_bend_channel(c);
            return;
        }
        if (!spc_run_command(c, code)) return;
        if (code != ECHO) StepsLow(c) = 1;
    }
}

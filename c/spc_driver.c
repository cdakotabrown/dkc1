/* The sound CPU's program: the loader ($04B8), messages, the clock, the start of songs and effects ($05E8-$074D, $1076-$11E5 in its memory). docs/sound.md
 *
 * The main processor puts a message on ports 1 and 2 and then a new number on port 0; whoever runs here gives the number back. */
#include "spc_driver.h"

const SpcHost *spc_host;

static u8 in(u8 reg) { return spc_host->read(reg); }
static void out(u8 reg, u8 value) { spc_host->write(reg, value); }

/* $04B8. Bit 0 of the number: a byte for the address on ports 2 and 3; otherwise that is where to go on. */
u16 spc_loader_round(void)
{
    u8 number = in(PORT0);
    if (number != in(PORT0) || number == LastNumber) return 0;      /* twice the same: the other side may be writing just now */
    LastNumber = number;
    if (!(number & 1)) return in(PORT2) | in(PORT3) << 8;
    u8 byte;
    do byte = in(PORT1); while (byte != in(PORT1));
    S8(in(PORT2) | in(PORT3) << 8) = byte;
    out(PORT0, LastNumber);
    return 0;
}

/* $1076: silence, the echo's buffer, then the 8 channels of the song at $12A0. What a song does not set itself stays from the song before: volumes, samples and envelopes of the
 * channels, the sets of command $1C-$20, and EchoOn, which an effect puts into force again when it ends. */
static void begin_song(void)
{
    chip(FLAGS, 0xE0);
    chip(ECHO_LEFT, EchoLeft = 0);
    chip(ECHO_RIGHT, EchoRight = 0);
    chip(KEY_ON, 0);
    chip(KEY_OFF, 0xFF);
    chip(PITCH_MODULATION, 0);
    chip(NOISE_VOICES, 0);
    chip(ECHO_VOICES, 0);
    chip(ECHO_DELAY, 4);                        /* 4 * 16 ms, 4 * 2 KiB */
    chip(ECHO_PLACE, ECHO_BUFFER >> 8);
    chip(ECHO_FEEDBACK, 0);
    for (u16 a = ECHO_BUFFER; a != ECHO_BUFFER_END; a++) S8(a) = 0;
    chip(MAIN_LEFT, MainLeft = 0x7F);
    chip(MAIN_RIGHT, MainRight = 0x7F);
    chip(DIRECTORY, 0x32);
    for (u8 voice = 0; voice < 0x80; voice += 0x10) {
        chip(voice | VOL_LEFT, 0x7F);
        chip(voice | VOL_RIGHT, 0x7F);
        chip(voice | ENVELOPE1, 0);
        chip(voice | ENVELOPE2, 0);
        chip(voice | GAIN, 0xFF);
    }
    Clock = 60;
    EchoLocked = 0x20;
    FadeAmount = 0;
    FadeSpeed = 0;
    NoiseClock = 0;
    for (u8 c = 0; c < 8; c++) {
        StepsLow(c) = 1;                        /* the first event comes with the first step */
        StepsHigh(c) = 0;
        Active(c) = 1;
        PlaceLow(c) = S8(SONG + 2 * c);
        PlaceHigh(c) = S8(SONG + 2 * c + 1);
        CallPlace(c) = 8 * c;
        LongLengths(c) = 0;
        FixedLow(c) = FixedHigh(c) = 0;
        Bends(c) = 0;
        FineTune(c) = 0;
        Transpose(c) = 0;
        Taken(c) = 0;
    }
    SongTempo = S8(SONG + 16);
    EffectTempo = S8(SONG + 17);
    SongCount = EffectCount = 0;
    chip(FLAGS, 0x20);
}

/* $05E8 */
void spc_driver_start(void)
{
    LastNumber = in(PORT0);
    out(PORT0, LastNumber);
    begin_song();
    Playing = 0;
    Part = 0;
    Mono = 0;
    out(CONTROL, 0);
    out(PORT1, 0xFF);                           /* "I am running" */
}

/* $1178: the effect takes the voice at once. The song's channel goes on counting without being heard (Taken) until the effect ends (command 0). */
static void start_effect(u8 effect, u8 voice)
{
    Taken(voice) = 1;
    chip_bit(NOISE_VOICES, voice, false);
    u8 c = voice + 8;
    CallPlace(c) = 8 * c;
    Active(c) = 1;
    FixedLow(c) = FixedHigh(c) = 0;
    LongLengths(c) = 0;
    Taken(c) = 0;
    Bends(c) = 0;
    Transpose(c) = 0;
    FineTune(c) = 0;
    Envelope1(c) = Envelope2(c) = 0;
    EchoOn(c) = 0;
    VolumeLeft(c) = VolumeRight(c) = 0x7F;
    TremoloBaseLeft(c) = TremoloBaseRight(c) = 0x7F;
    u8 at = 2 * effect;                         /* 8 bits: effect $80 would be effect 0 */
    PlaceLow(c) = S8(EFFECTS + at);
    PlaceHigh(c) = S8(EFFECTS + at + 1);
    StepsHigh(c) = 0;
    StepsLow(c) = 2;                            /* the first step lets go what sounds there, the second begins */
    chip_bit(ECHO_VOICES, voice, false);
}

/* $071F: half a tick of the slowest clock, 25 ms, for the voices to die away */
static void stop_driver(void)
{
    chip(KEY_OFF, 0xFF);
    out(CONTROL, 0);
    out(TIMER1_TARGET, 200);
    out(CONTROL, 2);
    while (in(TIMER1_COUNT) == 0) {}
    chip(FLAGS, 0xA0);
    chip(ECHO_VOICES, 0);
    chip(ECHO_LEFT, 0);
    chip(ECHO_RIGHT, 0);
    out(PORT1, 0);
}

/* $0670: a step of the fade that command $29 begins. The echo's volumes are signed for the chip, but not here: a negative one is a loud one that gets quieter. */
static void fade_volume(u8 reg, u8 volume) { chip(reg, volume > FadeAmount ? volume - FadeAmount : 0); }
static void fade_out(void)
{
    if (FadeAmount == 0xFF || FadeSpeed == 0) return;
    FadeAmount = FadeAmount + FadeSpeed < 0xFF ? FadeAmount + FadeSpeed : 0xFF;
    fade_volume(MAIN_LEFT, MainLeft);
    fade_volume(MAIN_RIGHT, MainRight);
    fade_volume(ECHO_LEFT, EchoLeft);
    fade_volume(ECHO_RIGHT, EchoRight);
}

/* the tempo is added in each tick; there is a step when the sum goes over 255 */
static u8 count_up(u8 *count, u8 tempo) { u16 sum = *count + tempo; *count = sum; return sum > 0xFF ? 0x80 : 0; }

static void tick(void)
{
    out(CONTROL, 1);
    SongStep = count_up(&SongCount, SongTempo);
    EffectStep = count_up(&EffectCount, EffectTempo);
    if (SongStep) fade_out();
    for (u8 voice = 0; voice < 8; voice++) {
        if (SongStep) spc_step_channel(voice); else spc_bend_channel(voice);
        if (!Taken(voice)) continue;
        if (EffectStep) spc_step_channel(voice + 8); else spc_bend_channel(voice + 8);
    }
}

/* $0606 */
enum { STOP = 0xFF, PLAY = 0xFE, SET_PART = 0xFD, SET_MONO = 0xFC };        /* the game sends only the first two; everything else is an effect */
bool spc_driver_round(void)
{
    u8 number = in(PORT0);
    bool clock_is_set = false;
    if (number != LastNumber) {
        MessageValue = in(PORT2);
        u8 message = in(PORT1);
        LastNumber = number;
        out(PORT0, number);
        switch (message) {
        case STOP: stop_driver(); return false;
        case SET_PART: Part = MessageValue; tick(); return true;            /* these two do not wait: a tick too many */
        case SET_MONO: Mono = MessageValue; tick(); return true;
        case PLAY: Playing = 1; out(CONTROL, 0); break;
        default: start_effect(message, MessageValue); clock_is_set = true; break;
        }
    }
    if (!clock_is_set) {
        if (!Playing) return true;
        out(TIMER0_TARGET, Clock);
        out(CONTROL, 1);
    }
    while (in(TIMER0_COUNT) == 0) {}            /* for ever, if an effect comes before PLAY: the timer does not run then */
    tick();
    return true;
}

/* Light: colours that change slowly (dusk, snow), storm and lightning in the jungle, the mist of the mine. docs/levelrun.md, "Colours that change"
 *
 * Colours are worked with as 3 words, red, green, blue, each with the 5 bits where they stand in a colour, red moved up by 8, and room for fractions below.
 * $7F0200 has them as they are, $7F1370 as they shall be, $7F0AB8 what is added 32 times. Bank $81 makes colours of them again ($81CF9F, $81CFDF). */
#include "levelrun.h"

#define NOW(at)         W16(0x10200 + (at))
#define GOAL(at)        W16(0x11370 + (at))
#define STEP(at)        W16(0x10AB8 + (at))
#define COLOUR          6                               /* bytes for each */
static u16 red(u16 c)   { return (c & 0x001F) << 8; }
static u16 green(u16 c) { return c & 0x03E0; }
static u16 blue(u16 c)  { return c & 0x7C00; }
#define SET(what, at, r, g, b) (what(at) = (r), what((at) + 2) = (g), what((at) + 4) = (b))
#define SPLIT(what, at, c) SET(what, at, red(c), green(c), blue(c))

static void find_steps(u16 bytes)                       /* a 32nd of the difference, towards 0 */
{
    for (u16 at = 0; at < bytes; at += 2) {
        u16 d = GOAL(at) - NOW(at);
        STEP(at) = d & 0x8000 ? -((u16)-d >> 5) : d >> 5;
    }
}

/* ---- snow and waves: 128 colours at $B99B1C; the first 32 change with the snow ---- */
#define SNOW_COLOURS    0xB99B1C
#define FIRST_32        (32 * COLOUR)
#define ALL_128         (128 * COLOUR)
#define COLOUR_16       (16 * COLOUR)                   /* the lightest one stays lighter than the others */
static void snow_steps(void)
{
    find_steps(ALL_128);
    W16(0x1DF7) = 32;
    W16(0x1DF5) = 32;
    cpu.db = 0x80;                                      /* all of them leave it so */
}
static void load_goals(void) { for (int i = 0; i < 32; i++) SPLIT(GOAL, i * COLOUR, rom16(SNOW_COLOURS + 2 * i)); }

/* $80A9A0: waves: white now; the goals are what an earlier call has left, only one is set */
static void start_white(void)
{
    for (u16 at = 0; at < FIRST_32; at += COLOUR) SET(NOW, at, 0x1000, 0x0200, 0x4000);
    SET(NOW, COLOUR_16, 0x1C00, 0x0380, 0x7000);
    SET(GOAL, COLOUR_16, 0x1C00, 0x0380, 0x7000);
    snow_steps();
}
/* $80A9ED: to grey, by the brightness of each colour. The words are read one byte off, so that the byte behind stands above the number: its carry can make a grey one step lighter. */
static u16 grey_of(u16 r, u16 g, u16 b)
{
    W16(0x4C) = r;
    W16(0x4E) = g;
    u32 sum = b + r;
    sum = (u16)sum + g + (sum >> 16);
    return (((u16)sum >> 2) + 6) & 0x1F;
}
static void set_grey(u16 at, u16 grey) { SET(GOAL, at, grey << 8, grey << 5, grey << 10); }
void turn_grey(void)
{
    for (u16 at = 0; at < FIRST_32; at += COLOUR) set_grey(at, grey_of(NOW(at + 1), NOW(at + 2) >> 5, NOW(at + 5) >> 2));
    SET(GOAL, COLOUR_16, 0x1800, 0x0300, 0x6000);
    snow_steps();
}
/* $80AA50: the level begins: its own colours; the first 32 shall become half as bright, the others half as bright and a little white */
static void start_snow_colours(void)
{
    for (int i = 0; i < 128; i++) { SPLIT(NOW, i * COLOUR, rom16(SNOW_COLOURS + 2 * i)); SPLIT(GOAL, i * COLOUR, rom16(SNOW_COLOURS + 2 * i)); }
    for (u16 at = 0; at < FIRST_32; at += COLOUR)
        SET(GOAL, at, NOW(at) >> 1 & 0x1F00, NOW(at + 2) >> 1 & 0x03E0, NOW(at + 4) >> 1 & 0x7C00);
    for (u16 at = FIRST_32; at < ALL_128; at += COLOUR)
        SET(GOAL, at, ((NOW(at) >> 1) + 0x0500) & 0x1F00, ((NOW(at + 2) >> 1) + 0x00A0) & 0x03E0, ((NOW(at + 4) >> 1) + 0x1400) & 0x7C00);
    snow_steps();
}
/* $80AB07: to white */
void turn_white(void)
{
    for (u16 at = 0; at < FIRST_32; at += COLOUR) SET(GOAL, at, 0x1000, 0x0200, 0x4000);
    SET(GOAL, COLOUR_16, 0x1C00, 0x0380, 0x7000);
    snow_steps();
}
/* $80AB48: to grey, half as bright, from the level's own colours */
void turn_dark_grey(void)
{
    load_goals();
    for (u16 at = 0; at < FIRST_32; at += COLOUR) set_grey(at, grey_of(GOAL(at + 1) >> 1 & 0x1F, GOAL(at + 2) >> 6, GOAL(at + 5) >> 3));
    snow_steps();
}
/* $80ABA0: half as bright; $80ABDD: as the level has them */
void turn_dark(void)
{
    load_goals();
    for (u16 at = 0; at < FIRST_32; at += COLOUR) SET(GOAL, at, GOAL(at) >> 1 & 0x1F00, GOAL(at + 2) >> 1 & 0x03E0, GOAL(at + 4) >> 1 & 0x7C00);
    snow_steps();
}
void turn_back(void) { load_goals(); snow_steps(); }
/* $80AC19: the first four colours come from another place; the low byte of red, a fraction, stays as it was */
void turn_storm(void)
{
    for (int i = 0; i < 4; i++) {
        u16 c = rom16(0xB99B14 + 2 * i), at = i * COLOUR;
        W8(0x11371 + at) = c & 0x1F;
        GOAL(at + 2) = green(c);
        GOAL(at + 4) = blue(c);
    }
    SET(GOAL, 38 * COLOUR, 0x1C00, 0x0380, 0x7000);
    snow_steps();
}
NATIVE(0x80A9A0, start_white, RTL, 0) { start_white(); }
NATIVE(0x80A9ED, turn_grey, RTL, 0) { turn_grey(); }
NATIVE(0x80AA50, start_snow_colours, RTL, 0) { start_snow_colours(); }
NATIVE(0x80AB07, turn_white, RTL, 0) { turn_white(); }
NATIVE(0x80AB48, turn_dark_grey, RTL, 0) { turn_dark_grey(); }
NATIVE(0x80ABA0, turn_dark, RTL, 0) { turn_dark(); }
NATIVE(0x80ABDD, turn_back, RTL, 0) { turn_back(); }
NATIVE(0x80ABE8, load_goals, RTS, 0) { ASSUME(cpu.db == 0xB9); load_goals(); }           /* its callers have set the bank */
NATIVE(0x80AC19, turn_storm, RTL, 0) { turn_storm(); }

/* ---- the jungle: 112 colours at $B9A1FC, then, 128 places further on, 132 that stand in the HDMA table of the sky, one every 5 bytes ---- */
#define JUNGLE_COLOURS  0xB9A1FC
#define SKY_TABLE       0xB996E9
#define SKY_TABLE_2     0xB998ED
#define SKY_AT          (240 * COLOUR)
#define JUNGLE_ALL      (372 * COLOUR)
static u32 sky_colour(int i) { return i < 102 ? SKY_TABLE + 5 * i : SKY_TABLE_2 + 5 * (i - 102); }
static void jungle_steps(u32 sky)                       /* sky: 71 colours that the upper part shall get */
{
    W16(0x4C) = SKY_AT;
    for (int i = 0; i < 71; i++) SPLIT(GOAL, SKY_AT + i * COLOUR, rom16(sky + 2 * i));
    find_steps(JUNGLE_ALL);
    DarkWanted = 32;
    DarkNow = 32;
}
/* $80AC99: goal = night: less red, and as much blue as green; the lower part of the sky black */
static void prepare_night(void)
{
    for (int i = 0; i < 112; i++) {
        u16 c = rom16(JUNGLE_COLOURS + 2 * i), at = i * COLOUR;
        u16 g = ((green(c) >> 1) + (green(c) >> 3)) & 0x03E0;
        SPLIT(NOW, at, c);
        SET(GOAL, at, (red(c) >> 2) + (red(c) >> 4), g, g << 5);
    }
    for (int i = 0; i < 132; i++) { SPLIT(NOW, SKY_AT + i * COLOUR, rom16(sky_colour(i))); SET(GOAL, SKY_AT + i * COLOUR, 0, 0, 0); }
    jungle_steps(0xB99658);
}
NATIVE(0x80AC99, prepare_night, RTL, 0) { prepare_night(); cpu.db = 0x80; }

/* $80ADB0: goal = evening. Blue * 5/4 is not limited: the strongest blue would become dark. */
static void prepare_evening(void)
{
    for (int i = 0; i < 112; i++) {
        u16 c = rom16(JUNGLE_COLOURS + 2 * i), at = i * COLOUR;
        SPLIT(NOW, at, c);
        SET(GOAL, at, (red(c) + (red(c) >> 1)) >> 1, (green(c) + (green(c) >> 2)) >> 1 & 0x03E0, (blue(c) + (blue(c) >> 2)) & 0x7C00);
    }
    for (int i = 0; i < 132; i++) {
        u16 c = rom16(sky_colour(i)), at = SKY_AT + i * COLOUR;
        SPLIT(NOW, at, c);
        if (i < 71) SPLIT(GOAL, at, c);
        else SET(GOAL, at, red(c) << 1, green(c), blue(c) >> 1 & 0x7C00);
    }
    jungle_steps(0xB995CA);
}
NATIVE(0x80ADB0, prepare_evening, RTL, 0) { prepare_evening(); cpu.db = 0x80; }

/* ---- $80B01F: once per frame, jungle only ---- */
#define DARK            0x0002                          /* EffectNow, EffectWanted */
#define LIGHTNING       0x0004
#define ThunderOff      W16(0x1E37)                     /* bit 0: leave one frame out */
#define PLAN_THUNDER    0x81907E                        /* 256 bytes: with a sound in this frame? */
#define PLAN_FLASH      0x81917E                        /* 256 bytes: light in this frame? */
#define SKY_LINES       0x1B44                          /* the HDMA table of the sky in memory */

static void flash(void)                                 /* everything in moonlight, less red, twice the blue; the sky from another table */
{
    for (int i = 1; i < 112; i++) {
        u16 c = rom16(JUNGLE_COLOURS + 2 * i);
        W16(0x4C) = c >> 1 & 0x01EF;
        u16 b = blue(c) << 1;
        W16(0x10000 + 2 * i) = W16(0x4C) | (b & 0x8000 ? 0x7C00 : b);
    }
    ColoursReady++;
    for (int i = 0; i <= 0x0140; i++) W8(SKY_LINES + i) = rom8(0xB9946A + i);
    EffectWanted |= 0x0200;                             /* nothing found asks for it */
}
static void run_lightning(void)
{
    if (FrameCount & 1 && rom16(PLAN_THUNDER + (((FrameCount >> 1) - 0x20) & 0xFF)) && (SongPlaying == 0 || SongPlaying == 0x10)) {
        effect_voice_4(0x3C);
        effect_voice_6(0x3D);
    }
    if (rom16(PLAN_FLASH + (FrameCount & 0xFF))) { flash(); return; }
    if (rom16(PLAN_FLASH + ((FrameCount - 1) & 0xFF))) {                                /* it was light: dark again */
        for (int i = 0; i < 71; i++) W16(SKY_LINES + 5 * i) = rom16(0xB99658 + 2 * i);
        jungle_colours_to_palette();
    }
    if (!(EffectWanted & LIGHTNING)) EffectNow &= ~LIGHTNING;
}
static void run_dusk(void)                              /* one step in 8 frames: half of the numbers, the other half, palette, sky */
{
    s16 way = DarkWanted - DarkNow;
    if (way == 0) return;
    switch (FrameCount & 7) {
    case 0: case 1:
        for (u16 at = FrameCount & 1 ? 0x045C : 0, end = at + 0x045C; at < end; at += 2) NOW(at) += way < 0 ? STEP(at) : -STEP(at);
        break;
    case 2: jungle_colours_to_palette(); break;
    case 3: jungle_colours_to_sky(); break;                    /* counts DarkNow */
    }
}
void run_weather(void)
{
    cpu.db = 0x80;                                      /* for whatever comes next, too */
    if (LevelLook != 0) return;
    bool leave_out = ThunderOff & 1;
    ThunderOff &= ~1;
    if (leave_out) return;
    if (EffectNow & LIGHTNING) run_lightning();
    else run_dusk();
}
NATIVE(0x80B01F, run_weather, RTS, 0) { run_weather(); }

/* $80AFDD: the same fade as run_fade(), standing here a second time */
static void fade_with_weather(void) { run_fade(); run_weather(); }
NATIVE(0x80AFDD, fade_with_weather, RTS, 0) { fade_with_weather(); }

/* $80AFC8: with new colours the sprites' palettes have to become darker, too */
static void darken_sprite_palettes(void) { original(0xB6B0AC, RTL); }
void fade_and_weather(void)
{
    fade_with_weather();
    if (ColoursReady && !(EffectNow & LIGHTNING)) darken_sprite_palettes();
}
NATIVE(0x80AFC8, fade_and_weather, RTS, 0) { fade_and_weather(); }

/* $80AF3D, $80AF61: a level that begins in the dark: the 256 frames of the change at once */
static void count_sprite_palettes(void) { original(0xB6B102, RTL); }                    /* so that all are made darker */
static void begin_dark(u16 effects)
{
    FrameCount = 0;
    count_sprite_palettes();
    DarkWanted = 0;
    for (FrameCount = 0; FrameCount != 256; FrameCount++) run_weather();
    FrameCount = 0;
    EffectNow = effects;
    EffectWanted = effects;
}
NATIVE(0x80AF3D, begin_evening, RTL, 0) { begin_dark(DARK); cpu.db = 0x80; }
NATIVE(0x80AF61, begin_storm, RTL, 0) { begin_dark(1 | DARK | LIGHTNING); cpu.db = 0x80; }

/* ---- $80B4E1: the mist of the mine: its colours, and a wave that runs down the picture ---- */
#define MistDelay       W16(0x1DF1)
#define MistWanted      W16(0x1DF5)                     /* how dense, 0 = none */
#define MistNow         W16(0x1DF7)
#define MIST_1          0x0200                          /* two HDMA tables in $7F take turns: 57 entries: lines, x, y */
#define MIST_2          0x0320
#define MIST_X(t, i)    W16(0x10001 + (t) + 5 * (i))
#define MIST_Y(t, i)    W16(0x10003 + (t) + 5 * (i))
static u16 wave_around_128(u16 t) { u16 v = WAVE(t) + 0x80; return t & 0x80 ? v ^ 0xFF : v; }
void run_mist(void)
{
    if ((MistNow | MistWanted) == 0) { MistDelay = 56; return; }
    if (MistDelay) MistDelay--;
    else {
        W16(0x0A79) = CameraY - W16(0x08A9);            /* how far the camera went */
        W16(0x08A9) = CameraY;
        reg8(0x211B, 0x21);                             /* times $0421: the same number for red, green and blue */
        reg8(0x211B, 0x04);
        if ((FrameCount & 31) == 0 && MistWanted != MistNow) {
            MistNow += MistWanted > MistNow ? 1 : -1;
            W16(0x4C) = MistNow * 8;
            W16(0x4E) = 0;
            for (int i = 1; i < 16; i++) {
                W16(0x4E) += W16(0x4C);
                reg8(0x211C, W16(0x4E) >> 8 & 0x1F);
                W16(0x10000 + 2 * i) = regr16(0x2134);
            }
        }
    }
    W16(0x6E) = wave_around_128(FrameCount * 4);
    W16(0x6C) = wave_around_128(FrameCount * 2);
    u16 wave = W16(0x6C) + W16(0x6E);
    wave = ((u16)(wave + (wave >> 1)) >> 6) + FrameCount;
    W16(0x50) = wave >>= 1;
    u16 table = FrameCount & 1 ? MIST_1 : MIST_2, other = FrameCount & 1 ? MIST_2 : MIST_1;
    u16 x = CameraX + (CameraX >> 2);
    W16(0x6C) = x;
    MIST_Y(table, 0) = wave + CameraY;
    MIST_X(table, 0) = x + wave;
    W16(0x4C) = (FrameCount & 1) + W16(0x0A79);
    W16(0x4E) = (FrameCount & 1) + x - W16(0x0A7B);
    W16(0x0A7B) = x;
    for (int i = 55; i >= 0; i--) {                     /* each entry goes on to the next one of the other table: the wave runs down, moved as far as the camera went */
        MIST_X(other, i + 1) = MIST_X(table, i) + W16(0x4E);
        MIST_Y(other, i + 1) = MIST_Y(table, i) + W16(0x4C);
    }
}
NATIVE(0x80B4E1, run_mist, RTS, 0) { run_mist(); }

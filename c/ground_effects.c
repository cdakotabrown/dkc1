/* Effects of the scenery: a cone of light at a fire, water, light, mist, glitter in the ice, mode 7. $819370-$819854, $819AF2-$81CEB4. docs/ground.md, "Effects"
 * Most are HDMA tables in bank $7F: a byte for the number of lines, then the values. */
#include "ground.h"
#include "things.h"

#define TABLE8(at)      W8(0x10000 + (at))
#define TABLE16(at)     W16(0x10000 + (at))
#define Scratch4C       W16(0x004C)
#define Scratch4E       W16(0x004E)
#define Scratch50       W16(0x0050)
#define Scratch6C       W16(0x006C)

static u16 swap(u16 v) { return v << 8 | v >> 8; }

static void set_hdma(int channel, u16 mode_and_register, u16 table, u8 bank)
{
    u16 r = 0x4300 + 16 * channel;
    reg16(r, mode_and_register);
    reg16(r + 2, table);
    reg8(r + 4, bank);
    reg8(r + 7, 0);
}

/* ---- the fire's light: a window, left and right edge for each line; left = $FF, right = $FE lets nothing through ---- */
#define FireObject      W16(0x00DD)
#define WINDOW(at)      TABLE16(0x1C29 + (at))  /* 3 bytes for a line */
enum { WINDOW_END = 0x029D, LAST_LINE = 0x00DF, NO_WINDOW = 0xFEFF };

/* One half of the cone, from the line of the fire up or down. One edge of it is the edge of the picture, the other moves by slope / 256 in each line, until it leaves the picture. */
static u16 draw_cone(u16 at, s16 step, u16 x, u16 slope)
{
    bool to_left = slope & 0x8000, outside = false;
    do {
        u32 next = (u32)x + slope;
        if (to_left != (next > 0xFFFF)) outside = true;
        if (!outside) x = next;
        WINDOW(at) = outside ? NO_WINDOW : to_left ? x & 0xFF00 : 0xFF00 | x >> 8;
        at += step;
    } while (step < 0 ? !(at & 0x8000) : at < WINDOW_END);
    return x;
}

/* $819374. The six bytes in front of the fire's picture say what its light is like: slope up, slope down, place. */
void place_fire_light(void)
{
    u16 fire = FireObject;
    if (fire == 0) return;
    ASSUME(fire < 0x34 && fire % 2 == 0);                               /* set by the object itself */
    u16 picture = OBJ_PICTURE(fire);
    ASSUME(picture < 4 * 2749 && picture % 4 == 0);                     /* the length of the table */
    u32 light = (u32)(rom8(0xBBCC9E + picture) | 0x80) << 16 | (u16)(rom16(0xBBCC9C + picture) - 6);
    u16 up = rom16(light), down = rom16(light + 2), x = rom8(light + 5);
    if (OBJ_ATTR(fire) & FLIP_X) { up = -up; down = -down; x = -x; }
    W16(0x0052) = up;
    W16(0x0054) = down;

    u16 line = rom8(light + 4) - OBJ_Y(fire) - CameraY + 0x0100;
    if (line & 0x8000) line = 0;
    if (line > LAST_LINE) line = LAST_LINE;
    Scratch4C = 3 * line;
    x = swap(x + OBJ_X(fire) - CameraX);                                /* 1/256 pixel; what is left of the high byte comes in below and does not matter */
    Scratch50 = draw_cone(3 * line, -3, x, up);
    Scratch4E = draw_cone(3 * line, 3, x, down);
    cpu.db = 0;
}
NATIVE(0x819374, place_fire_light, RTS, 0) { place_fire_light(); }
NATIVE(0x819370, place_fire_light_far, RTL, 0) { place_fire_light(); }

/* ---- water: the layers bend. Two sets of tables take turns, so that the one that is shown stays as it is ---- */
enum { WAVES = 0x0200, WAVES_FAR = 0x02C8, OTHER_SET = 0x64, WAVE_ENTRIES = 20, RAYS = 0x0391, RAYS_LAST = 0x029D };
#define WAVE(table, n)  (0x10000 + (u16)(table) + 5 * (n))              /* lines (1), x, y */

/* $8197DD: channel 2: x of layer 2; 5: x and y of layer 1; 6: of layer 3 */
void begin_water(void)
{
    set_hdma(2, 0x0F02, 0x0390, 0x7F);
    set_hdma(5, 0x0D03, WAVES, 0x7F);
    set_hdma(6, 0x1103, WAVES_FAR, 0x7F);
    for (u16 at = 0; at != OTHER_SET; at += 2)                          /* the lines of each entry are all that stays of it */
        for (u16 set = 0; set < 4; set++) TABLE16(WAVES + OTHER_SET * set + at) = rom16(0x819855 + at);
    for (u16 at = 0; at != 0x02A0; at += 3) TABLE16(0x0390 + at) = 1;
    TABLE16(0x0390 + 0x02A0) = 0;
}
NATIVE(0x8197DD, begin_water, RTL, 0) { begin_water(); }

/* The waves are 22, 11, 10 and 21 lines high (64 together) and go up with the time: the table begins with what is left of one of the first four.
 * Result: where. (If it is the first, the second has 12 lines, one more than otherwise.) */
static u16 begin_of_waves(u16 table)
{
    static const u8 lines[4] = { 0, 12, 10, 21 };
    u16 left = (FrameCount - CameraY) & 0x3F;
    if (left == 0) return table + 5 * 4;
    int first = 3;
    if (left >= 22) { left -= 21; first = 2; }
    if (first == 2 && left >= 11) { left -= 10; first = 1; }
    if (first == 1 && left >= 12) { left -= 11; first = 0; }
    W8(WAVE(table, first)) = left;
    for (int i = first + 1; i < 4; i++) W8(WAVE(table, i)) = lines[i];
    return table + 5 * first;
}
static bool green_water(void) { return LevelNumber == 0x22 || LevelNumber == 0x2A; }

/* $819489 */
void run_water(void)
{
    u16 set = FrameCount & 1 ? OTHER_SET : 0;
    for (int i = 0; i < WAVE_ENTRIES; i++) {                            /* every other wave stands one pixel aside */
        W16(WAVE(WAVES + set, i) + 1) = CameraX + !(i & 1);
        W16(WAVE(WAVES + set, i) + 3) = CameraY + !(i & 1);
    }
    if (green_water()) for (int i = 0; i < WAVE_ENTRIES; i++) {         /* 0 1 2 1 pixels; layer 3 also drifts, a pixel in 4 frames */
        u16 aside = i % 4 == 3 ? 1 : i % 4;
        W16(WAVE(WAVES_FAR + set, i) + 1) = FrameCount / 4 + CameraX + aside;
        W16(WAVE(WAVES_FAR + set, i) + 3) = FrameCount / 4 + CameraY + aside;
    }
    Scratch4C = begin_of_waves(WAVES + set) - set;
    Effect1 = Scratch4C + set;
    if (green_water()) {
        Scratch4C = begin_of_waves(WAVES_FAR + set) - set;
        Effect2 = Scratch4C + set;
    }

    /* 160 lines from below: layer 2, which seems the further away the higher it is. The upper half is the lower one upside down, made in the frame after it. */
    if (FrameCount & 1) {
        for (u16 at = 0; at < 80 * 3; at += 3) TABLE16(RAYS + at) = TABLE16(RAYS + RAYS_LAST - at);
    } else {
        u16 way = (u16)(CameraX - 0x0280) / 2;
        Scratch6C = way;
        way = -way;
        u16 step = Scratch4C = way / 2 + way;                           /* way / 256 for each line, times -1.5 */
        u32 x = swap(Scratch6C);                                        /* 1/256 pixel */
        for (u16 n = 0; n < 80; n++) {
            TABLE16(RAYS + RAYS_LAST - 3 * n) = swap(x);
            x = (u16)x + step + (n % 16 == 0 && n != 0 ? 1 : x >> 16);  /* the carry goes on from line to line; each 16 lines one comes in from the count */
        }
    }
    cpu.db = 0x81;
}
NATIVE(0x819489, run_water, RTL, 0) { run_water(); }

/* ---- $819AF2: light of a lamp. Channel 1 moves layer 3 line by line, 2 and 3 set colours: 257 entries of one line each, colour number twice and a colour,
 * and the same again for the other channel. The second set, $2808, has other colours and takes turns with the first one ---- */
/* $819B78: which colours */
static u32 shape_of_light(void)
{
    u16 level = LevelNumber;
    if (LevelLook == 7) return 0x81C3DD;                                /* factory: none of its levels calls this */
    if (LevelLook == 2) {                                               
        bool dark = level == 0x34 || level == 0x36 || level == 0x3D || level == 0x37 || level == 0x84 || level == 0x85;
        return dark ? 0x81C3DD : 0x81BBD9;
    }
    return level == 0x2C || level == 0x2B ? 0x819BC9 : 0x81B3D5;
}
static u16 light_at(u16 at) { return rom16(shape_of_light() + at); }

void begin_light(void)
{
    set_hdma(1, 0x1102, 0x0200, 0x7F);
    set_hdma(2, 0x2103, 0x2000, 0x7E);
    set_hdma(3, 0x2103, 0x2402, 0x7E);
    for (u16 at = 0; at < 0x0806; at += 2) {
        W16(0x2000 + at) = light_at(at);
        W16(0x2808 + at) = rom16(0x81ABD1 + at);
    }
    for (u16 at = 0; at != 0x02A0; at += 3)                             /* one line each, value $1001 */
        for (u16 set = 0x0200; set <= 0x0500; set += 0x0300) { TABLE8(set + at) = 1; TABLE16(set + at + 1) = 0x1001; }
    TABLE16(0x0200 + 0x02A0) = 0;
    TABLE16(0x0500 + 0x02A0) = 0;
}
NATIVE(0x819AF2, begin_light, RTL, 0) { begin_light(); }

/* ---- $81CBE1: mist, 56 bands of 4 lines, still without a colour ---- */
void begin_mist(void)
{
    set_hdma(1, 0x0F03, 0x0200, 0x7F);
    for (u16 at = 0; at != 0x0118; at += 5) TABLE16(0x0200 + at) = TABLE16(0x0320 + at) = 4;
    TABLE16(0x0200 + 0x0118) = 0;                                       /* the end; the second table gets none */
    for (u16 at = 0; at < 0x20; at += 2) TABLE16(at) = 0;
    Effect2 = 0;
    Effect1 = 0;
    EffectNow = 0x38;
}
NATIVE(0x81CBE1, begin_mist, RTL, 0) { begin_mist(); }

/* ---- $81CDED: ice cave: a spark at a chance place for 32 frames, moved 4 times, then a break of 8 to 135 ---- */
#define SparkTime       DarkWanted
#define PatchX          Effect1                 /* 0 32 64 96 */
#define PatchY          Effect2                 /* -64 ... 32 */
#define SparkY          Effect3
#define SparkX          Effect4
void run_sparks(void)
{
    u8 bank = cpu.db;
    cpu.db = 0x81;
    if (--SparkTime & 0x8000) {
        PatchX = random_16() & 0x60;
        PatchY = (random_16() & 0x60) - 0x40;
        SparkTime = (random_16() & 0x7F) + 40;
    }
    if (SparkTime < 32) {
        if (SparkTime % 8 == 0) {
            u16 aside = random_16() & 0x3F;
            SparkY = aside + PatchY;
            SparkX = (aside ^ 0xFF) - 0x10 + PatchX;
        }
        u8 bright = SparkTime << 5;                                     /* four times up and down */
        if (bright & 0x80) bright = ~bright;
        reg8(0x211B, bright << 1);
        reg8(0x211B, 0);
        for (u16 i = 0; i < 16; i++) {
            reg8(0x211C, rom8(0x81CEA5 + i));                           /* the picture chip multiplies */
            u16 grey = regr8(0x2135) & 0x1F;
            u16 blue = 3 * (grey << 9);                                 /* half as much again */
            Scratch4C = grey;
            Scratch4E = grey << 5;
            Scratch50 = grey << 9;
            if (blue > 0x7C00) blue = 0x7C00;
            TABLE16(2 * i) = (blue & 0x7C00) + (grey << 5) + grey;
        }
    }
    cpu.db = bank;
}
NATIVE(0x81CDED, run_sparks, RTL, 0) { run_sparks(); }

/* ---- $81CC34-$81CDEC: the matrix of mode 7 for the title; as in DKC2 at $80B15E ---- */
enum { SINES = 0x81CCED, M7A = 0x211B, M7B = 0x211C };                  /* 256 signed bytes: 128 * sine */
#define ZoomY           W16(0x00E1)             /* 1/256; larger = smaller picture */
#define ZoomX           W16(0x00E3)
#define ZoomAngle       W8(0x00EB)              /* 256 = once round */
static const u8 matrix[4] = { 0xED, 0xE9, 0xE7, 0xE5 };                 /* A B C D: where they are kept */

/* multiplied by the picture chip; at 64 the sine is 1, for which the table has no value */
static u16 times_sine(u16 scale, u8 angle)
{
    reg8(M7A, scale);
    reg8(M7A, scale >> 8);
    if (angle == 0x40) return scale;
    reg8(M7B, rom8(SINES + angle));
    return (s16)scale * (s8)rom8(SINES + angle) >> 7;
}
static u16 times_cosine(u16 scale, u8 angle) { return times_sine(scale, angle + 0x40); }

static void make_matrix(void)
{
    W16(matrix[0]) = times_cosine(ZoomX, ZoomAngle);
    W16(matrix[1]) = times_sine(ZoomX, ZoomAngle);
    W16(matrix[2]) = -times_sine(ZoomY, ZoomAngle);
    W16(matrix[3]) = times_cosine(ZoomY, ZoomAngle);
}
NATIVE(0x81CC64, make_matrix, RTS, 0) { make_matrix(); }

void set_zoom(void)
{
    make_matrix();
    for (int n = 0; n < 4; n++) { reg8(M7A + n, W8(matrix[n])); reg8(M7A + n, W8(matrix[n] + 1)); }
}
NATIVE(0x81CC34, set_zoom, RTL, 0) { set_zoom(); }

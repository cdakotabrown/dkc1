/* Colours of the scenery that change, and the sprites' colours in the light of a level. $818F0E-$819081, $81927E-$81936F, $8198B9-$819AF1, $81CF9F-$81D101.
 * docs/ground.md, "Weather and colours". The colours that wait and their steps are described in docs/levelrun.md: three words each, the fraction below. */
#include "enemies1.h"
#include "ground.h"
#include "levelrun.h"

#define NOW(at)         W16(0x10200 + (at))     /* red << 8, green and blue where a colour word has them */
#define STEP(at)        W16(0x10AB8 + (at))
#define PALETTE(at)     W16(0x10000 + (at))     /* colours for the picture chip */
#define StepsWanted     Effect1                 /* snow, 32 steps from the old colours (32) to the new ones (0) */
#define StepsLeft       Effect2
#define LAST            W16(0x004C)             /* scratch */
enum { COLOUR = 6, SNOW = 4, SNOW_STORM = 5, STEPS = 32 };

/* bank $B6: the colours of the sprites, for the night */
static void assume_palettes(void)
{
    for (u16 place = 0; place < 0x10; place += 2)
        ASSUME(PALETTE_LOADED(place) == 0 || (PALETTE_LOADED(place) >= 0x81CC && PALETTE_LOADED(place) <= 0xFFE2));
        /* only $BDF27B writes them: addresses of palettes in bank $BC. The first palette is at $81CC, and the 15 words of one do not run over the bank's end */
}
static void prepare_night_sprites(void) { assume_palettes(); hold_and_split_palettes(); }
static void prepare_day_sprites(void)   { assume_palettes(); hold_and_compare_palettes(); }
static void release_night_sprites(void) { let_palettes_go(); }

static u16 colour_now(u16 at)
{
    LAST = (NOW(at) >> 8 & 0x1F) | (NOW(at + 2) & 0x03E0);
    return LAST | (NOW(at + 4) & 0x7C00);
}

/* $81927E: in one frame the colours go on by a step, in the next they become a palette */
static void step_snow_colours(void)
{
    if (!(FrameCount & 1)) {
        if (!ColoursReady) return;
        ColoursReady |= 0x8000;                                         /* the vblank sends them */
        for (u16 i = 0; i < 128; i++) PALETTE(2 * i) = colour_now(COLOUR * i);
        PALETTE(0x4C) = PALETTE(0x20);
        cpu.db = 0x80;
        return;
    }
    u16 end = LAST = EffectNow == SNOW_STORM ? 128 * COLOUR : 32 * COLOUR;
    s16 way = StepsLeft - StepsWanted;
    if (way == 0) return;
    ColoursReady++;
    s16 sign = way > 0 ? 1 : -1;
    StepsLeft -= sign;
    for (u16 at = 0; at != end; at += 2) NOW(at) += sign * STEP(at);
}
NATIVE(0x81927E, step_snow_colours, RTS, 0) { step_snow_colours(); }

/* Snow: EffectWanted 0 none ... 5 storm. The events in a level's list ask for it one after the other. */
static void follow_snow(void)
{
    step_snow_colours();
    u16 wanted = EffectWanted, before = EffectNow;
    if (FrameCount & 1 || wanted == before) return;
    bool less = wanted < before;
    switch (wanted) {
    case 0: EffectNow = 0; turn_back(); break;
    case 1: if (less) return; EffectNow = 1; break;
    case 2: EffectNow = 2; if (!less) return; turn_dark(); break;
    case 3:
        if (less) turn_dark_grey();                                 /* EffectNow stays: this comes again and again until 4 is asked for */
        else { EffectNow = 3; turn_grey(); }
        break;
    case 4:
        if (less) {                                                     /* the storm is over when the colours have gone all the way back */
            if (StepsLeft == STEPS) EffectNow = 4; else StepsWanted = STEPS;
            return;
        }
        EffectNow = 4;
        turn_white();
        break;
    case 5: EffectNow = 5; turn_storm(); break;
    default: return;
    }
    StepsWanted = 0;
}

/* Jungle: bit 0 rain, 1 light of day gone, 2 lightning */
enum { RAIN = 1, NIGHT = 2, LIGHTNING = 4 };
#define RainWay  Effect1                /* 0-$1FF, then $100-$1FF again and again; $200-$2FF when it stops */
#define RainY    Effect2                /* of layer 3 */
#define RainMap  Effect3                /* which map layer 3 shows; bits 2-7 the place in VRAM */

static void move_rain(void)
{
    if (!((EffectWanted | EffectNow) & RAIN)) return;
    bool stops = !(EffectWanted & RAIN), begins = !(EffectNow & RAIN);
    if (begins) { EffectNow |= RAIN; RainWay = 0; }
    u16 way = RainWay + 8;
    if (stops && way == 0x0300) {                                       /* the last of it has left the picture */
        EffectNow &= ~RAIN;
        RainMap = 0x24;
        RainY = 0xFFFF;
        return;
    }
    if (!stops && way == 0x0200) way = 0x0100;
    RainWay = way;
    RainY = (way & 0x0200 ? way ^ 0x0100 : way) ^ 0x01FF;
    RainMap = 0x2A + 2 * (way >> 8 & 1);
}

static void follow_jungle_weather(void)
{
    if (((FrameCount + 1) & 7) == 0 && (EffectWanted ^ EffectNow) & NIGHT) {
        if (EffectWanted & NIGHT) {
            EffectNow |= NIGHT;
            DarkWanted = 0;
            begin_night();
        } else {
            EffectNow &= ~NIGHT;
            DarkWanted = 32;
            prepare_day_sprites();
        }
    }
    move_rain();
    if ((EffectWanted ^ EffectNow) & LIGHTNING && EffectWanted & LIGHTNING) {
        EffectNow |= LIGHTNING;
        make_quiet(0x8DA7);
    }
}

/* $818F0E */
void follow_weather(void) { if (LevelLook == SNOW) follow_snow(); else follow_jungle_weather(); }
NATIVE(0x818F0E, follow_weather, RTL, 0) { follow_weather(); }

/* ---- the jungle's colours: 239 for the palette, then the sky's, which an HDMA table brings line by line ---- */

/* $81CFA3 */
void jungle_colours_to_palette(void)
{
    u16 at = COLOUR;
    for (u16 i = 1; i < 0xF0; i++, at += COLOUR) PALETTE(2 * i) = colour_now(at);
    ColoursUsed = at;
    ColoursReady++;
    cpu.db = 0x80;
}
NATIVE(0x81CFA3, jungle_colours_to_palette, RTS, 0) { jungle_colours_to_palette(); }
NATIVE(0x81CF9F, jungle_colours_to_palette_far, RTL, 0) { jungle_colours_to_palette(); }

/* $81CFE3: 103 entries of 5 bytes, 3 left out, 30 more; and one step of the light */
void jungle_colours_to_sky(void)
{
    u16 at = ColoursUsed;
    ASSUME(at == 0xF0 * COLOUR);                /* only jungle_colours_to_palette() sets it */
    for (u16 line = 0x1B44; line < 0x1D42; line += 5, at += COLOUR) W16(line) = colour_now(at);
    for (u16 line = 0x1D54; line < 0x1DEA; line += 5, at += COLOUR) W16(line) = colour_now(at);
    if (DarkWanted == DarkNow) return;
    DarkNow += (s16)(DarkWanted - DarkNow) > 0 ? 1 : -1;
    if (DarkNow == DarkWanted) release_night_sprites();
}
NATIVE(0x81CFE3, jungle_colours_to_sky, RTS, 0) { jungle_colours_to_sky(); }
NATIVE(0x81CFDF, jungle_colours_to_sky_far, RTL, 0) { jungle_colours_to_sky(); }

/* $81D0DB: a Kong itself becomes bright, not dark: the last colour of its palette (probably: the one that shines in the storm) */
static void light_on_kong(u16 kong)
{
    u16 row = (OBJ_ATTR(kong) >> 8 & 0x0E) << 4;                        /* palette * 32 */
    LAST = row;
    STEP(3 * row + 0x2FA) = 0xFFC0;
    STEP(3 * row + 0x2FC) = 0xFFFC;
    STEP(3 * row + 0x2FE) = 0xFF80;
}
NATIVE(0x81D0DB, light_on_kong, RTS, 0) { ASSUME(cpu.x == 2 || cpu.x == 4); light_on_kong(cpu.x); }     /* called with these two only */
static void light_on_kongs(void) { light_on_kong(2); light_on_kong(4); }
NATIVE(0x81D0CE, light_on_kongs, RTS, 0) { light_on_kongs(); }

/* $81D06A: the steps from the colours of the day to those of the night, 1/32 of the way in each (32 are taken) */
void begin_night(void)
{
    prepare_night_sprites();
    for (u16 at = 0x02A6; at != 0x05A0; at += COLOUR) {
        u16 red = NOW(at) << 2, green = NOW(at + 2) << 2, blue = NOW(at + 4);
        STEP(at) = -(u16)(red >> 8 | red << 8);
        STEP(at + 2) = -(green >> 8 & 0x0F);
        LAST = green << 2;
        s16 way = (blue >> 1) + LAST - blue;                            /* blue becomes half of itself and half of the green */
        STEP(at + 4) = way < 0 ? -(u16)(-way >> 5) : way >> 5;
    }
    light_on_kongs();
}
NATIVE(0x81D06A, begin_night, RTL, 0) { begin_night(); }

/* ---- the colours of all sprites, as they look in a level ---- */
#define COLOUR_OF_SPRITES(at)  rom16(0xBC81CC + (at))
#define SPRITE_COLOURS(at)     W16(0x12779 + (at))
#define PART2                  W16(0x004E)
enum { SPRITE_COLOURS_END = 0x0DF0, AS_THEY_ARE = 0x0D8C /* from here on nothing is changed */, KONGS_END = 0x0096 /* the first ones are made darker */ };

/* $8199A9 */
static void copy_colours_from(u16 at) { for (; at != SPRITE_COLOURS_END; at += 2) SPRITE_COLOURS(at) = COLOUR_OF_SPRITES(at); }
NATIVE(0x8199A9, copy_colours_from, RTS, 0) { ASSUME(cpu.x < SPRITE_COLOURS_END && cpu.x % 2 == 0); copy_colours_from(cpu.x); }         /* 0 and $0D8C are given */

/* $8199B9: some colours that shine by themselves: 15 whites that are no more than light grey, one full white, one red */
static void set_bright_colours(void)
{
    static const u16 grey[] = { 0x2A63, 0x29EB, 0x2FE5, 0x2F8B, 0x2D33, 0x29CD, 0x2ADB, 0x2AF9, 0x2B17, 0x2B53, 0x2D6F, 0x2C9D, 0x3021, 0x334B, 0x3387 };
    for (int i = 0; i < 15; i++) W16(0x10000 + grey[i]) = 0x6318;
    W16(0x13549) = 0x7FFF;
    W16(0x1332B) = 0x001F;
}
NATIVE(0x8199B9, set_bright_colours, RTS, 0) { set_bright_colours(); }
static void finish_sprite_colours(void) { copy_colours_from(AS_THEY_ARE); set_bright_colours(); }

/* $8198B9: cave with a cone of light; the picture chip probably takes them away from the light */
void sprite_colours_negative(void)
{
    copy_colours_from(0);
    set_bright_colours();
    for (u16 at = 0; at != SPRITE_COLOURS_END; at += 2) SPRITE_COLOURS(at) ^= 0xFFFF;
}
NATIVE(0x8198B9, sprite_colours_negative, RTL, 0) { sprite_colours_negative(); }

/* $8198D8: red 3/4, green 5/8, blue 5/4 */
void sprite_colours_evening(void)
{
    for (u16 at = 0; at != AS_THEY_ARE; at += 2) {
        u16 c = COLOUR_OF_SPRITES(at), red = c & 0x1F, green = c & 0x03E0, blue = c & 0x7C00;
        PART2 = (red / 2 + red) / 2 | ((green / 4 + green) / 2 & 0x03E0);
        LAST = blue;
        blue += blue / 4;
        if (blue > 0x7C00) blue = 0x7C00;
        SPRITE_COLOURS(at) = (blue & 0x7C00) | PART2;
    }
    finish_sprite_colours();
}
NATIVE(0x8198D8, sprite_colours_evening, RTL, 0) { sprite_colours_evening(); }

/* the first 75 colours without a colour of their own: blue becomes what green is */
static u16 blue_like(u16 green) { return green << 5; }

/* $81992F: jungle by day, most caves, ways in the dark: half of red and green, blue half and a part of the green. Used where LevelFlags bit 4 asks for it */
void sprite_colours_dim(void)
{
    u16 at = 0;
    for (; at != KONGS_END; at += 2) {
        u16 c = COLOUR_OF_SPRITES(at), red = c & 0x1F, green = (c & 0x03E0) / 2;
        green = (green / 4 + green) & 0x01E0;                           /* 5/8 */
        LAST = red * 80 >> 8 | green;                                   /* 5/16 */
        SPRITE_COLOURS(at) = blue_like(green) | LAST;
    }
    for (; at != AS_THEY_ARE; at += 2) {
        u16 c = COLOUR_OF_SPRITES(at), green = c / 2 & 0x01E0;
        LAST = (c & 0x1F) / 2 | green;
        PART2 = blue_like(green);
        SPRITE_COLOURS(at) = (u16)((c / 2 & 0x3C00) + PART2) | LAST;
    }
    finish_sprite_colours();
}
NATIVE(0x81992F, sprite_colours_dim, RTL, 0) { sprite_colours_dim(); }

static u16 darken_kongs(void)
{
    u16 at = 0;
    for (; at != KONGS_END; at += 2) {
        u16 c = COLOUR_OF_SPRITES(at), green = c / 2 & 0x01E0;
        LAST = (c & 0x1F) / 4 | green;
        SPRITE_COLOURS(at) = blue_like(green) | LAST;
    }
    return at;
}

/* $819A07: half of red, 3/8 of green and blue */
void sprite_colours_dark(void)
{
    for (u16 at = darken_kongs(); at != AS_THEY_ARE; at += 2) {
        u16 c = COLOUR_OF_SPRITES(at), green = (c & 0x03E0) / 2;
        LAST = (c & 0x1F) / 2 | ((green / 2 + green) / 2 & 0x03E0);
        PART2 = c / 2;
        SPRITE_COLOURS(at) = ((PART2 / 2 + PART2) / 2 & 0x1C00) | LAST;
    }
    finish_sprite_colours();
}
NATIVE(0x819A07, sprite_colours_dark, RTL, 0) { sprite_colours_dark(); }

/* $819A72: 5/8 of each, and some grey */
void sprite_colours_mist(void)
{
    for (u16 at = darken_kongs(); at != AS_THEY_ARE; at += 2) {
        u16 c = COLOUR_OF_SPRITES(at), red = (c & 0x1F) / 2, green = (c & 0x03E0) / 2, blue = (c & 0x7C00) / 2;
        LAST = (red / 4 + red + 4) | ((green / 4 + green + 0x0060) & 0x03E0);
        PART2 = blue;
        SPRITE_COLOURS(at) = ((blue / 4 + blue + 0x0C00) & 0x7C00) | LAST;
    }
    finish_sprite_colours();
}
NATIVE(0x819A72, sprite_colours_mist, RTL, 0) { sprite_colours_mist(); }

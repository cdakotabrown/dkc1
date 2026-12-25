/* The first screen: the maker's logo turns, lightning, the game's name. docs/frames.md, docs/screens.md */
#include "frames.h"

#define LOGO_FRAME      0xBC9E
#define Colours(n)      W16(0x10000 + (n))      /* $7F0000: 256 colours, sent to CGRAM in every frame */
#define Zoom            W16(0xE3)       /* mode 7: $0100 = as drawn */
#define Zoom2           W16(0xE1)
#define FlashWait       W16(0x1DFD)     /* frames to the next lightning; the flash is on while it is below 32 */
#define FlashSide       W16(0x1DF7)     /* where the lightning stands, */
#define FlashX          W16(0x1DF9)     /* layer 3's place */
#define FlashY          W16(0x1DFB)
#define SOUND_START     0xFE
#define SOUND_STOP      0xFF
#define FLASH_COLOURS   0x80C24B        /* 16 brightnesses */

/* the multiplier of mode 7: `light`/256 of each of three colour parts, 31 at most */
static void set_light(u16 light) { reg8(0x211B, (u8)light); reg8(0x211B, light >> 8); }
static u8 part_lit(u8 part)
{
    reg8(0x211C, part & 0x1F);
    u8 v = regr8(0x2135);
    return v < 0x1F ? v : 0x1F;
}
/* a fade's curve: up to $0300, and from there down again */
static u16 there_and_back(u16 light)
{
    if (light >= 0x0300) light = (light ^ 0x07FF) - 0x0200;
    return light;
}

/* $80BA4E */
static void logo_screen(void)
{
    reset_players();
    W16(0x3C) = 0x002C;
    clear_upper_memory();
    reset_registers();
    clear_vram();
    clear_memory();
    FrameCount = 0;
    clear_effects();
    if (W16(0x0525) == 0) {                             /* nothing in the sound memory yet: the common samples first */
        W16(0x16) = 0x3200; W16(0x18) = 0x3300; W16(0x1A) = 0;
        load_song_samples(0x1B);
    } else load_song_samples(0x0A);
    upload_song(0x0A);
    reg8(0x4200, 1);
    reg8(0x2100, 0x8F);
    reg8(0x2101, 0);
    reg8(0x2133, 0);
    reg16(0x2105, 0x0003);
    reg16(0x212C, 0x0102);
    reg16(0x2130, 0x0202);
    reg16(0x210B, 0x0364);
    reg16(0x2107, 0x787C);
    reg16(0x2109, 0x0070);
    reg16(0x2116, 0);
    for (int i = 0; i < 0x4000; i++) reg16(0x2118, 0);
    reg16(0x2116, 0);
    for (u16 i = 0; i != 0x3400; i++) reg8(0x2119, mem8(0xEE964B + i));    /* the tiles of mode 7: the upper bytes */
    W16(0x4C) = 0x038B;
    draw_mode7_map(0xC50A, 0xE9);
    cpu.c = 0; cpu.v = 0;                               /* the routine's last addition, of a row's 128 to a VRAM address */
    Zoom = 0x0100; Zoom2 = 0x0100;
    reg8(0x211F, 0x05); reg8(0x211F, 0x01);
    reg8(0x2120, 0xD7); reg8(0x2120, 0);
    reg8(0x211A, 0x80);
    clear_tile_map(0x7400);
    clear_tile_map(0x7000);
    clear_tile_map(0x7800);
    clear_tile_map(0x7C00);
    reg16(0x2116, 0x7054); copy_far(0x2398, 0xED, 0x05AC);
    reg16(0x2116, 0x74A0); copy_far(0xBEE4, 0xE6, 0x0340);
    reg16(0x2116, 0x76BA); copy_far(0x32E0, 0xD2, 0x00C8);
    reg16(0x2116, 0x78E0); copy_far(0x2944, 0xED, 0x0380);
    reg16(0x2116, 0x7CE0); copy_far(0x93CB, 0xE1, 0x0380);
    reg16(0x2116, 0x4000); copy_far(0x974B, 0xE1, 0x2400);
    reg16(0x2116, 0x6000); copy_far(0x2CC4, 0xED, 0x1000);
    ScreenLight = SCREEN_LIT;
    for (int i = 0x1FE; i >= 0; i -= 2) Colours(i) = 0;
    for (int i = 0x1C; i >= 0; i -= 2) W16(0x4C + i) = 0;
    /* three HDMA tables of two parts (127 and 24 lines, repeated): the mode, the layers, the layers below */
    static const u8 lines[3][7] = { {0x7F, 3, 0x18, 3, 3, 3, 0}, {0x7F, 2, 0x18, 2, 2, 2, 0}, {0x7F, 1, 0x18, 1, 1, 1, 0} };
    for (int t = 0; t < 3; t++) {
        for (int i = 0; i < 7; i++) W16(0x0687 + 16 * t + i) = lines[t][i];
        reg16(0x4320 + 16 * t, t == 0 ? 0x0500 : t == 1 ? 0x3100 : 0x2D00);
        reg16(0x4322 + 16 * t, 0x0687 + 16 * t);
        reg8(0x4324 + 16 * t, 0);
        reg8(0x4327 + 16 * t, 0);
    }
    rd8(0x804211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 1);
    FlashWait++;
    W16(0x32) = 1;
    cpu.x = 0x06A7;                                     /* the last table's address */
    start_screen(LOGO_FRAME);
}
NATIVE(0x80BA4E, logo_screen, GO, 0) { logo_screen(); }

/* one lightning: every 8 frames at another place, 16 colours by how long ago it struck */
static void run_lightning(void)
{
    if ((s16)--FlashWait < 0) {
        step_random();
        FlashSide = (W8(0x38) & 0x60) - 0x40;
        FlashWait = 8;
    }
    if (FlashWait & 0xFFE0) return;
    if (!(FlashWait & 7)) {
        step_random();
        u16 x = W8(0x38) & 0x3F;
        FlashX = x + FlashSide;
        FlashY = ((x ^ 0xFF) >> 1) - 0x50;
    }
    u8 light = (u8)(FlashWait << 5);
    if (light & 0x80) light = -light;
    W8(0x4C) = light;
    set_light((u8)((light >> 2) + light));
    for (u16 i = 0; i != 16; i++) {
        reg8(0x211C, rom8(FLASH_COLOURS + i));
        u16 v = regr8(0x2135) & 0x1F;
        W16(0x4C) = v; W16(0x4E) = v << 5; W16(0x50) = v << 9;
        u16 blue = v * 0x0600;                          /* one and a half times the others */
        if (blue >= 0x7C00) blue = 0x7C00;
        Colours(2 * i) = (blue & 0x7C00) + W16(0x4E) + W16(0x4C);
    }
    cpu.y = 16;                                         /* the loop's counter */
}
/* frames 280-383: colours 33-79 (two bytes each in the ROM: grey and blue) come and go */
static void fade_greys(u16 time)
{
    u16 light = time << 5;
    if (light >= 0x0CFF) light = 0x0CFF;
    if (light >= 0x0500) light -= 0x0400;
    if (light >= 0x0500) light -= 0x0400;
    set_light(there_and_back(light));
    push16(0x80B9); cpu.db = pull8();
    for (u16 i = 2; i != 0x60; i += 2) {
        W16(0x4C) = 0;
        u8 v = part_lit(rom8(0xB9A11C + i));
        W8(0x4C) = v;
        W16(0x4C) |= v << 5;
        reg16(0x211C, rom16(0xB9A11D + i) & 0x1F);      /* 16 bits wide: the second byte goes to the next register, and comes back with the result */
        u16 blue = regr16(0x2135);
        if (blue >= 0x1F) blue = 0x1F;
        Colours(0x40 + i) = blue << 10 | W16(0x4C);
    }
    cpu.y = 2;                                          /* loaded before the loop and not used */
    cpu.db = pull8();
}
/* 32 colours of three bytes come and go: the logo's (frames 120-160, colours 0-31), then the name's (280-335, colours 80-111) */
static void fade_picture(u16 time, u16 first)
{
    u16 light = time << 5;
    if (light >= 0x04FF) light = 0x04FF;
    set_light(there_and_back(light));
    push16(0x80B9); cpu.db = pull8();
    for (u16 i = 0; i != 0x60; i += 3) {
        W16(0x4C) = 0;
        W8(0x4C) = part_lit(rom8(0xB9A17C + i));
        W16(0x4C) |= part_lit(rom8(0xB9A17D + i)) << 5;
        Colours(first + i / 3 * 2) = part_lit(rom8(0xB9A17E + i)) << 10 | W16(0x4C);
    }
    cpu.x = first + 0x40; cpu.y = 0x60;                 /* the loop's counters */
    cpu.db = pull8();
}

/* $80BC9E. `nmi_a` as in the intro's frame: what the NMI left in A goes to a register that the transfer does not use.
 * Frames 0-113: a white line runs over the colours; 64: the music starts; 120-160: the logo appears; 152-215: sparks; 224-270: it grows (zoom) and layers change;
 * 272-274: the name's pictures; 289-379: lightning; 416: the intro's music is loaded, and the picture goes dark; then the intro. */
static void logo_frame(u16 nmi_a)
{
    new_stack(0x01FF);
    reg16(0x4312, 0);
    reg16(0x4318, nmi_a);
    reg16(0x4315, 0x0200);
    reg16(0x4310, 0x2200);
    reg8(0x4314, 0x7F);
    reg8(0x2121, 0);
    reg8(0x420B, 0x02);                                 /* the colours */
    reg16(0x420B, 0x1C00);                              /* HDMA channels 2-4 */
    if (FrameCount >= 0xE0) { set_zoom(); cpu.y = W8(0xE5); cpu.x = W8(0xE6); }     /* $81CC34 works with 8 bits and ends with these two */
    if (FrameCount == 0xE0) {
        W8(0x0688) = 7; W8(0x068A) = 7; W8(0x068C) = 7;
        reg8(0x2107, 0x74);
        reg8(0x212C, 0x01);
    }
    if (FrameCount == 0x0110) { reg16(0x2116, 0x4000); copy_far(0xC224, 0xE6, 0x1440); }
    if (FrameCount == 0x0111) {
        reg16(0x2116, 0x4A20);
        copy_far(0xD664, 0x1526, 0x1440);               /* bank $26: the same ROM as $E6 */
        for (int i = 0x1E; i != 0; i -= 2) Colours(i) = 0;
    }
    if (FrameCount == 0x0112) {
        reg16(0x2116, 0x3000); copy_far(0x0CF8, 0xED, 0x16A0);
        W8(0x0688) = 1; W8(0x068A) = 1; W8(0x068C) = 5;
        W8(0x0698) = 0x21; W8(0x069A) = 0x21;
        W8(0x06A8) = 4; W8(0x06AA) = 4;
        W8(0x069C) = 0;
    }
    reg8(0x2111, (u8)FlashX); reg8(0x2111, 0);
    reg8(0x2112, (u8)FlashY); reg8(0x2112, 0);
    reg8(0x2100, Brightness);
    u16 grow = FrameCount - 0xE0;
    if (grow < 0x2F) {                                  /* faster, then slower */
        if (grow & 0x20) grow ^= 0x3F;
        W16(0x4C) = grow >> 1;
        Zoom += (W16(0x4C) >> 1) + W16(0x4C) + (W16(0x4C) & 1);
        Zoom2 = Zoom;
    }
    screen_pads();
    FrameCount++;
    if (FrameCount == 0x40) send_sound_command(SOUND_START, 0);
    if (FrameCount == 0xF0) for (int i = 0x3E; i >= 0; i -= 2) Colours(0xA0 + i) = Colours(i);
    if ((u16)(FrameCount - 0x0121) < 0x5B) run_lightning();
    if ((u16)(FrameCount - 0x0118) < 0x68) fade_greys(FrameCount - 0x0118);
    u16 time = FrameCount - 0x0110;
    if (time < 0x40 && time >= 8) fade_picture(time, 0xA0);
    else if ((u16)(FrameCount - 0x78) < 0x29) fade_picture(FrameCount - 0x78, 0);
    else cpu.x = 0;
    if (FrameCount < 0x72) {                            /* the line: white, light blue, then the colour that stays */
        u16 i = (FrameCount & 0xFF) * 2;
        if (i < 0xE0) { Colours(0x40 + i) = 0x7FFF; Colours(0x120 + i) = 0x7FFF; }
        i -= 2;
        if (i < 0xE0) { Colours(0x40 + i) = 0x7E10; Colours(0x120 + i) = 0x7E10; }
        i -= 2;
        if (i < 0xE0) { Colours(0x40 + i) = 0x03E0; Colours(0x120 + i) = 0x01C0; }
        cpu.x = i;
    }
    cpu.c = 1; sbc(FrameCount, 0x98);                   /* the overflow flag of this subtraction is the one the frame ends with */
    u16 spark = FrameCount - 0x98;
    if (spark < 0x40) {                                 /* white, grey, and black behind it, through every fourth colour */
        static const u16 tail[] = { 0x7FFF, 0x4210, 0, 0, 0, 0 };
        s16 i = (spark & 0x7F) * 8;
        int n;
        for (n = 0; n < 6 && i >= 0; n++, i -= 2) Colours(0x40 + i) = tail[n];
        cpu.x = n == 6 ? i + 2 : i;                     /* X is not lowered behind the sixth */
    }
    cmp(FrameCount, 0x01A0);
    if (FrameCount == 0x01A0) {
        reg8(0x4200, 1);
        send_sound_command(SOUND_STOP, 0);
        reg8(0x2101, 0);
        reg8(0x2133, 0);
        upload_common_sounds_once();
        samples_and_song(9);
        W8(0x051B) = 0x82;
        rd8(0x804211);
        reg8(0x2103, 0x80);
        reg8(0x420D, 1);
        start_screen(LOGO_FRAME);
        return;
    }
    if (!ScreenLight) {
        send_sound_command(SOUND_START, 0);
        W16(0x051D) = 1;
        cpu.x = SOUND_START; lda(1);
        jump_to(INTRO_SCREEN);
        return;
    }
    cpu.a = ScreenLight;                                /* its upper half is what the next frame stores (above) */
    frame_over(0x80C0D1);
    fade();
    wait_at(0x80C0D4);
}
NATIVE(0x80BC9E, logo_frame, GO, 0) { logo_frame(cpu.a); }

/* The title after the start and the copyright: two still pictures. docs/frames.md, docs/screens.md */
#include "frames.h"

/* what the two screens share: one layer of 16 colours, tiles at $0000, its map at $7C00 */
static void one_layer(void)
{
    reg16(0x2105, 0x0001);                              /* mode 1; no mosaic */
    reg16(0x212C, 0x0001);                              /* layer 1 alone */
    reg16(0x210B, 0x0000);
    reg16(0x2107, 0x787C);                              /* (and layer 2's map, which is not shown) */
}
/* the beginning of both frames: the layer's place, the brightness, the pads */
static void show_still_picture(void)
{
    new_stack(0x01FF);
    reg16(0x2102, 0);
    reg8(0x210D, 0); reg8(0x210D, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0);                /* one line down: the first line of a picture is never drawn */
    reg8(0x2100, Brightness);
    FrameCount++;
    screen_pads();
}

/* $80F228: the copyright */
#define COPYRIGHT_FRAME 0xF29C
static void copyright_screen(void)
{
    picture_off();
    clear_memory();
    reset_draw_order();
    one_layer();
    reg16(0x2116, 0);
    copy_far(0x0690, 0xE4, 0x2000);
    clear_tile_map(0x7C00);
    reg16(0x2116, 0x7D00);
    copy_far(0x0450, 0xE4, 0x0240);
    palettes(0xC203, 0x40, 0);
    fade_in_from_black();
    start_screen(COPYRIGHT_FRAME);
}
NATIVE(0x80F228, copyright_screen, GO, 0) { copyright_screen(); }

/* $80F29C: 112 frames, then dark. After that: Start was pressed here or in the title: the choice of game; else the intro with its music. */
static void copyright_frame(void)
{
    show_still_picture();
    fade();
    cmp(FrameCount, 0x70);
    if (FrameCount == 0x70) FadeAndCount = FADE_OUT;
    frame_over(0x80F2D3);
    lda(ScreenLight);
    if (ScreenLight) { wait_at(0x80F2FF); return; }
    TitleFlags |= 0x0001;
    lda(TitleFlags);
    bit_imm(TitleFlags, 0x0002);
    if (TitleFlags & 0x0002) {
        TitleFlags &= ~0x0002;
        SongPlaying = 0x00FF;
        lda(0x00FF);
        jump_to(GAME_CHOICE_SCREEN);
        return;
    }
    picture_off();
    song(9);
    jump_to(INTRO_SCREEN);
}
NATIVE(0x80F29C, copyright_frame, GO, 0) { copyright_frame(); }

/* $80F302: the title, once after the console was switched on */
#define TITLE_FRAME     0xF387
static void title_screen(void)
{
    reg8(0x420C, 0);
    reg8(0x4200, 1);
    reg8(0x2100, 0x8F);
    reg8(0x2101, 0);
    reg8(0x2133, 0);
    clear_memory();
    reset_draw_order();
    one_layer();
    reg16(0x2116, 0);
    copy_far(0x0700, 0xEF, 0x7000);
    reg16(0x2116, 0x7C00);
    copy_far(0x0000, 0xEF, 0x0700);
    palettes(0xB4A3, 0x40, 0);
    fade_in_from_black();
    start_screen(TITLE_FRAME);
}
NATIVE(0x80F302, title_screen, GO, 0) { title_screen(); }

/* $80F387: 180 frames, then dark and on to the copyright. Start is remembered for the screen behind that. */
static void title_frame(void)
{
    show_still_picture();
    if (PadPressed1 & START) TitleFlags |= 0x0002;
    fade();
    cmp(FrameCount, 0xB4);
    if (FrameCount == 0xB4) FadeAndCount = FADE_OUT;
    frame_over(0x80F3CC);
    lda(ScreenLight);
    if (ScreenLight) wait_at(0x80F3D1);
    else jump_to(COPYRIGHT_SCREEN);
}
NATIVE(0x80F387, title_frame, GO, 0) { title_frame(); }

/* ==== the title over water: shown between two runs of the intro ==== */
#define WAVING_TITLE_FRAME 0xDA98
#define LineTable       0x0687          /* for HDMA: 224 times "1 line, scroll value of 2 bytes", then 0 */
#define WaveIn          W16(0x76)       /* counts down from 384: the wave that brings the title */
#define WaveOut         W16(0x78)       /* the one that takes it away */
#define ANY_BUTTON      0xD0C0          /* B Y Start A X */

/* $80D478: the title's map at $7400, and at $7800 the same turned by 180 degrees. Each line of the picture gets its own scroll value (HDMA channel 1) and its own
 * brightness (channel 3, table $80D574 at first). */
static void waving_title_screen(void)
{
    picture_off();
    clear_memory();
    reg8(0x4200, 1);
    reg8(0x2100, 0x8F);
    reg8(0x2101, 0);
    reg8(0x2133, 0);
    reg16(0x2105, 0x0001);
    reg16(0x212C, 0x0001);
    reg16(0x210B, 0x0000);
    reg16(0x2107, 0x0074);
    reg16(0x2109, 0x007C);
    reg16(0x2116, 0);
    copy_far(0x0700, 0xEF, 0x7000);
    clear_tile_map(0x7400);
    clear_tile_map(0x7800);
    reg16(0x2116, 0x7800);
    for (u16 i = 0x06FE; !(i & 0x8000); i -= 2) {
        W16(0x4C) = i & 0xFFC1;                         /* the index is taken apart and put together again unchanged */
        reg16(0x2118, rom16(0xEF0000 + i) ^ 0xC000);    /* from the last tile to the first, each one flipped both ways */
    }
    reg16(0x2116, 0x7400);
    copy_far(0x0000, 0xEF, 0x0700);
    palettes(0xB4A3, 0x40, 0);
    ScreenLight = 0x0200;
    reg16(0x4310, 0x0E02);                              /* channel 1: two bytes to $210E, layer 1's height */
    reg16(0x4312, LineTable);
    reg8(0x4314, 0);
    reg8(0x4317, 0);
    reg16(0x4330, 0x0000);                              /* channel 3: one byte to $2100 */
    reg16(0x4332, 0xD574);
    reg8(0x4334, 0);
    reg8(0x4337, 0);
    for (u16 line = 0; line != 224; line++) {
        W16(LineTable + 3 * line) = 1;
        W16(LineTable + 3 * line + 1) = 224 - line;     /* every line shows line 224 of the map: nothing */
    }
    W16(LineTable + 3 * 224) = 0;
    cpu.x = 3 * 224; cpu.y = 0; cpu.c = 1;              /* the loop's counters and its last comparison */
    rd8(0x804211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 1);
    FrameCount = 0;
    start_screen(WAVING_TITLE_FRAME);
}
NATIVE(0x80D478, waving_title_screen, GO, 0) { waving_title_screen(); }

/* $80DA98: the title comes in a wave (frame 0), goes in one (448), the copy comes turning like a board (896-959) and goes (1024). Frame 1440: the intro again. A button:
 * the choice of game. The stack is at $02FE; the buffer of sprites below it holds a table of brightness here (c/screens_draw.c).
 * Bugs: $807FFC, where nothing answers, is compared with $8000, and unless it gives that, full brightness is written over the one just set. The frame is counted to 1472
 * and would begin again, but the screen ends before. */
static void waving_title_frame(void)
{
    new_stack(0x02FE);
    cpu.y = FrameCount < 0x0580 ? 0x0A00 : 0x0200;
    reg16(0x420B, cpu.y);                                               /* no DMA; HDMA channels 1 and 3, at the end only 1 */
    reg8(0x2100, Brightness);
    if (mem16(0x807FFC) != 0x8000) reg8(0x2100, 0x0F);
    screen_pads();
    if (FrameCount == 0) WaveIn = 0x0180;
    if (FrameCount == 0x0400 || FrameCount == 0x01C0) WaveOut = 0x0180;
    if (++FrameCount == 0x05C0) FrameCount = 0;
    cpu.c = 1; sbc(FrameCount, 0x0380);                                 /* the overflow of this stays unless one of the three below runs */
    if ((u16)(FrameCount - 0x0380) < 0x40) turn_picture_over();
    run_wave_in();
    run_wave_out();
    cmp(FrameCount, 0x05A0);
    if (FrameCount == 0x05A0) {
        picture_off();
        song(9);
        jump_to(INTRO_SCREEN);
        return;
    }
    frame_over(0x80DB14);
    lda(PadPressed1);
    bit_imm(PadPressed1, ANY_BUTTON);
    if (!(PadPressed1 & ANY_BUTTON)) { wait_at(0x80DB35); return; }
    picture_off();
    for (u32 n = 0; n < 0x10000; n++) {}                                /* the original counts X round once: about 1/18 second */
    cpu.x = 0;
    SongPlaying = 0x00FF;
    lda(0x00FF);
    jump_to(GAME_CHOICE_SCREEN);
}
NATIVE(0x80DA98, waving_title_frame, GO, 0) { waving_title_frame(); }

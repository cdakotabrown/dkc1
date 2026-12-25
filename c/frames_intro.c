/* The intro: Cranky with his gramophone, then the Kong with the radio. docs/frames.md, docs/screens.md */
#include "frames.h"

#define INTRO_FRAME     0xCC69
#define LineTable       0x0687          /* HDMA: layer 2's place, in two parts */
#define Colours         0x10000         /* $7F0000: 160 colours, sent to CGRAM in every frame */
#define SHOWN_COLOURS   0xB9B5A3        /* the colours of the picture, 3 bytes each: red, green, blue */
#define CODE_BUTTONS    0x80F822        /* the five buttons of the code that leads to the bonus rooms */
#define CodePlace       MapFlags        /* how far the code has been entered, times 2 (the map's word, free here) */
#define DarkWanted      W16(0x1DFD)
#define CameraX         W16(0x088B)
#define CameraY         W16(0x0895)

static void place_actor(u16 a, u16 kind, u16 animation, u16 x, u16 y, u16 depth, u16 attributes)
{
    ActorKind(a) = kind; ActorAnim(a) = animation; ActorX(a) = x; ActorY(a) = y; ActorDepth(a) = depth; ActorAttr(a) = attributes;
}
static void let_fall(u16 a, u16 x_speed, u16 y_speed, u16 gravity) { ActorXSpeed(a) = x_speed; ActorYSpeed(a) = y_speed; ActorYGoal(a) = gravity; }

/* $80C963 */
static void intro_screen(void)
{
    picture_off();
    if (!console_fits()) { push16(0xC968); jump_to(WRONG_CONSOLE_SCREEN); return; }     /* the check's return address stays on the stack */
    reset_players();
    reset_registers();
    clear_memory();
    reset_draw_order();
    reg16(0x2105, 0x0001);
    reg16(0x212C, 0x0213);                              /* layers 1, 2 and sprites; layer 2 also below, for the colour maths */
    reg16(0x210B, 0x0013);
    reg16(0x2107, 0x787C);
    reg16(0x2130, 0x2102);
    reg16(0x2116, 0x1000);
    copy_far(0x095E, 0xE7, 0x4000);
    reg16(0x2116, 0x3000);
    copy_far(0xA88E, 0xF0, 0x8000);
    clear_tile_map(0x7800);
    clear_tile_map(0x7C00);
    reg16(0x2116, 0x7840);
    copy_far(0xFC5D, 0xEE, 0x0240);
    reg16(0x2116, 0x7A60);
    copy_far(0x069E, 0xE7, 0x0380);
    reg16(0x2116, 0x7C00);
    for (int i = 0; i < 0x60; i++) reg16(0x2118, 0x00B8);
    reg16(0x2116, 0x7C00);
    copy_far(0xA18E, 0xF0, 0x0700);
    CameraY = 0x000F;
    W16(0x0887) = 0x0100;
    CameraX = 0x5C00;
    palettes(0xB5A3, 0x28, 0);
    palettes(0xB723, 0x18, 0xA0);
    ScreenLight = 0x0300;

    place_actor(0, 4, 0x00, 0x5C7A, 0x0060, 0x0100, 0x3400);    ActorYGoal(0) = 0x00E0;
    place_actor(2, 4, 0x04, 0x5CA0, 0x0060, 0x00FF, 0x3620);    let_fall(2, 0x0E00, 0x1800, 0x00E0);
    /* the others get their kind later, or from an animation */
    place_actor(4, 0, 0x06, 0x5CA0, 0x0130, 0x0100, 0x3840);    ActorYGoal(4) = 0x00C0;
    place_actor(6, 0, 0x0E, 0x5C68, 0x00B0, 0x00FF, 0x3A80);
    place_actor(8, 0, 0x14, 0x5CA0, 0x0068, 0x0101, 0x3CA0);
    place_actor(10, 0, 0x0A, 0x5CA0, 0x0060, 0x0101, 0x36C0);   let_fall(10, 0xF200, 0x1000, 0x00E0);
    place_actor(12, 0, 0x0A, 0x5CA0, 0x0060, 0x0101, 0x36C0);   let_fall(12, 0x0200, 0x1E00, 0x00E0);
    place_actor(14, 0, 0x0C, 0x5CA0, 0x0060, 0x0101, 0x34E0);   let_fall(14, 0xF600, 0x1800, 0x00E0);
    place_actor(16, 0, 0x30, 0x5CD8, 0xFFE0, 0x0101, 0x3F00);   let_fall(16, 0xF800, 0x1C00, 0x00A0);
    ActorPicture(16) = 0x1C70;

    W16(LineTable) = 0x0050;                            /* 80 lines, */
    W16(LineTable + 1) = 0;                             /* scrolled by this (the frame writes it); */
    W16(LineTable + 3) = 0x0001;                        /* the rest */
    W16(LineTable + 4) = 0;                             /* stands still */
    W16(LineTable + 6) = 0;
    reg16(0x4330, 0x2D00);                              /* HDMA channel 3: $212D from the table $80CC64 */
    reg16(0x4332, 0xCC64);
    reg8(0x4334, 0);
    reg8(0x4337, 0);
    reg16(0x4320, 0x0F02);                              /* channel 2: two bytes to $210F, layer 2's place */
    reg16(0x4322, LineTable);
    reg8(0x4324, 0);
    reg8(0x4327, 0);
    cpu.x = 0x0201;
    reg8(0x420D, 1);                                    /* asked for as $400C + $0201 */
    rd8(0x804211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 1);
    DarkWanted++;
    W16(0x0A7B) = 0x7FFF;
    prepare_oam_dma();
    CodePlace = 0;
    FrameCount = 0;
    /* X, Y and the carry at the `wai`, where the NMI pushes them (start_screen()): X from the write above; Y and the carry as the last load of palettes, $B999F1 with
     * 24 palettes from colour $A0 on, leaves them (Y kept, the count times 8 shifted out), and nothing behind it changes them */
    cpu.x = 0x0201; cpu.y = 0x00A0; cpu.c = 0;
    start_screen(INTRO_FRAME);
}
NATIVE(0x80C963, intro_screen, GO, 0) { intro_screen(); }

static u8 at_most_31(u8 v) { return v < 0x1F ? v : 0x1F; }
/* The picture's 160 colours, each part multiplied by `light`/256 with the console's multiplier; from the 17th colour on by the opposite (255 - light):
 * one half of the palette fades in while the other fades out. */
static void fade_colours_across(u8 light)
{
    W8(0x4E) = light;
    reg8(0x211B, light); reg8(0x211B, 0);
    push16(0x80B9); cpu.db = pull8();                   /* the data bank is $B9 for the loop; the $80 stays on the stack until the end */
    for (u16 i = 0; i != 160; i++) {
        u32 colour = SHOWN_COLOURS + 3 * i;
        W16(0x4C) = 0;
        if (i == 16) { reg8(0x211B, ~W8(0x4E)); reg8(0x211B, 0); }
        reg8(0x211C, rom8(colour) & 0x1F);
        W8(0x4C) = at_most_31(regr8(0x2135));
        reg8(0x211C, rom8(colour + 1) & 0x1F);
        W16(0x4C) |= at_most_31(regr8(0x2135)) << 5;
        reg8(0x211C, rom8(colour + 2) & 0x1F);
        W16(Colours + 2 * i) = at_most_31(regr8(0x2135)) << 10 | W16(0x4C);
    }
    cpu.x = 2 * 160; cpu.y = 3 * 160;                   /* the loop's counters */
    cpu.db = pull8();
}

/* the code: each new press must be the next button of the list, or the first one again. True: complete. */
static bool code_entered(void)
{
    if (CodesEntered || !PadPressed1) return false;
    cpu.x = CodePlace;
    cpu.v = PadPressed1 >> 14 & 1;                      /* `bit PadPressed1` */
    if (!(mem16(CODE_BUTTONS + CodePlace) & PadPressed1)) {
        CodePlace = 0;
        cpu.x = 0;
        if (!(mem16(CODE_BUTTONS) & PadPressed1)) return false;
    }
    CodePlace += 2;
    cmp(CodePlace, 10);
    return CodePlace == 10;
}

/* $80CC69. `nmi_a` is what the NMI left in A, $8F with the high byte from before the wait ($04, or $CC in the first frame): the frame stores it in a register of DMA
 * channel 1 that the transfer does not use (bug of the original: the `lda #$0000` is missing).
 * Frame 1 and frames 928-991: the colours fade across. 776, 816: two actors begin to fall. 1024: 15 new colours. From 1536 the picture shakes, from 1568 it turns white.
 * 1584 or Start: dark, and on to the title (first time), the title over water, or the choice of game (Start). */
static void intro_frame(u16 nmi_a)
{
    new_stack(0x01FF);
    reg16(0x2102, 0);
    reg16(0x4312, 0);
    reg16(0x4318, nmi_a);
    reg16(0x4315, 0x0140);
    reg16(0x4310, 0x2200);
    reg8(0x4314, 0x7F);
    reg8(0x2121, 0);
    reg8(0x420B, 0x02);                                 /* the colours to CGRAM */
    if (FrameCount == 0x0400) {
        for (int i = 0x1C; i >= 0; i -= 2) W16(0x10140 + i) = rom16(0xBC8F44 + i);
        cpu.x = 0xFFFE;                                 /* the loop's counter */
        reg8(0x2121, 0xB1);
        reg16(0x4312, 0x0140);
        reg16(0x4318, 0x0140);
        reg16(0x4315, 0x001E);
        reg16(0x4310, 0x2200);
        reg8(0x4314, 0x7F);
        reg8(0x420B, 0x02);
    }
    reg8(0x2110, 0x0F); reg8(0x2110, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0);
    if (FrameCount >= 0x0600) {                         /* up and down by two lines */
        u8 y = ((FrameCount & 1) << 1) + 0x0F;
        reg8(0x2110, y); reg8(0x2110, 0);
        reg8(0x210E, y - 0x10); reg8(0x210E, 0);
    }
    u16 dma = 0x0C01;                                   /* the sprites; HDMA channels 2 and 3 */
    if (FrameCount >= 0x0620) {
        u16 white = (FrameCount - 0x0620) * 2;
        if (white >= 0x1F) white = 0x1F;
        W16(0x4C) = white | white << 5;
        W16(Colours) = white << 10 | W16(0x4C);
        reg16(0x212C, 0x1300);
        reg16(0x2130, 0x2002);
        dma = 0x0401;
    }
    reg16(0x420B, dma);
    queued_tiles();
    W16(LineTable + 1) = FrameCount >> 2;
    reg8(0x2100, Brightness);
    FrameCount++;
    if (FrameCount == 1) fade_colours_across((u8)~(1 << 2));
    else if ((u16)(FrameCount - 0x03A0) < 0x40) fade_colours_across((u8)~(((FrameCount - 0x03A0) & 0x3F) << 2));
    if (FrameCount == 0x0308) ActorKind(4) = 6;
    if (FrameCount == 0x0330) ActorKind(6) = 10;
    screen_pads();
    fade();
    if (code_entered()) {
        CodePlace = 0;
        CodesEntered = 2;
        voice(4, 0x0A);
        voice(7, 0x0B);
        picture_off();
        /* here the original counts to 655360 */
        cpu.x = 0;
        ActiveKong = 1;
        LevelNumber = 0x34; LevelOnMap = 0x34; W16(0x2E) = 0x34; W16(0x0565) = 0x34;
        lda(0x34);
        CodesEntered = 0;
        jump_to(0x808070);                              /* enter_level() */
        return;
    }
    cmp(FrameCount, 0x0630);
    if (FrameCount != 0x0630) cmp(ScreenLight, SCREEN_LIT);
    if (FrameCount == 0x0630) FadeAndCount = FADE_OUT;
    else if (ScreenLight == SCREEN_LIT && (PadPressed1 & START)) { TitleFlags |= 0x0002; FadeAndCount = FADE_OUT; }
    if (!ScreenLight) {
        lda(TitleFlags);
        bit_imm(TitleFlags, 0x0001);
        if (!(TitleFlags & 0x0001)) { jump_to(TITLE_SCREEN); return; }
        bit_imm(TitleFlags, 0x0002);
        if (!(TitleFlags & 0x0002)) jump_to(WAVING_TITLE_SCREEN);
        else { CodePlace = 0; SongPlaying = 0x00FF; lda(0x00FF); jump_to(GAME_CHOICE_SCREEN); }
        return;
    }
    if (!run_actors(0xCED6)) return;                    /* only a Kong of the map leaves, and the intro has none */
    build_sprites();
    frame_over(0x80CEDA);
    prepare_oam_dma();
    cpu.a = 0x0400;                                     /* what the next frame stores (above) */
    wait_at(0x80CEDD);
}
NATIVE(0x80CC69, intro_frame, GO, 0) { intro_frame(cpu.a); }

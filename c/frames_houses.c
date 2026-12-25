/* The houses on the map: Cranky's cabin, Funky's flights, Candy's save point. docs/frames.md, docs/screens.md "The houses" */
#include "frames.h"

#define TEXT_LINES      0x76E0          /* where the words are drawn, in VRAM */
#define WINDOW_TOP      W8(0x06AC)      /* the speech bubble: a number of lines in two HDMA tables; it opens and closes */
#define WINDOW_TOP_2    W8(0x075A)
#define Language        W16(0x0567)
#define B_BUTTON        0x8000
#define LEFT            0x0200
#define FLEW            0x0002          /* MapFlags: Funky's barrel was taken, */
#define FUNKY_SEEN      0x0100          /* he has been visited (the bit is set by a flight, and then he says one thing only), */
#define CANDY_SAVED     0x0200          /* the game was saved at Candy's (with $0020: the choice of game is hers), */
#define CRANKY_LAST     0x0400          /* Cranky speaks after the end of the game */
#define CRANKY_BEFORE   0x0001          /* Cranky has been visited before */

/* one of a list of texts: the list for the language is in a table of bank $D2 */
static u16 text_of(u32 table, u16 number)
{
    W16(0x4C) = rom16(table + Language);
    W16(0x4E) = 0x00D2;
    return mem16(0xD20000 + (u16)(W16(0x4C) + number));
}
/* HDMA channels 1-3: the bubble's window and where colours are added; then as every set-up ends */
static void start_house(u16 frame_routine)
{
    reg16(0x4310, 0x1103); reg16(0x4312, 0x0687); reg8(0x4314, 0); reg8(0x4317, 0);
    reg16(0x4320, 0x2103); reg16(0x4322, 0x06A7); reg8(0x4324, 0); reg8(0x4327, 0);
    reg16(0x4330, 0x2C01); reg16(0x4332, 0x0757); reg8(0x4334, 0); reg8(0x4337, 0);
    rd8(0x804211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 1);
    cpu.x = 0x0757;                                     /* the channels' registers are loaded through X */
    prepare_oam_dma();
    FrameCount = 0;
    start_screen(frame_routine);
}
static void place(u16 a, u16 kind, u16 x, u16 y, u16 depth, u16 attributes)
{
    ActorKind(a) = kind; ActorX(a) = x; ActorY(a) = y; ActorDepth(a) = depth; ActorAttr(a) = attributes;
}
/* the bubble is closed for the first 48 frames of `time`, open until `shut` - 48, and closes in the last 48 */
static void open_bubble(u16 time, u16 shut)
{
    u16 lines = time;
    if (lines >= 0x30) {
        cpu.c = 1;
        lines = sbc(lines, shut - 0x60);
        if ((s16)(lines - 0x30) < 0) lines = 0x30;
    }
    if (lines == 0) lines = 1;
    WINDOW_TOP = (u8)lines;
    WINDOW_TOP_2 = (u8)lines;
}
static void end_frame(u16 call, u32 hook, u32 wai)
{
    if (!run_actors(call + 2)) return;                  /* only a Kong of the map leaves, and the houses have none */
    build_sprites();
    frame_over(hook);
    prepare_oam_dma();
    wait_at(wai);
}
/* B: the first Kong walks off; Left: both turn round. Only while they stand as they came (animations below $35). */
static bool kong_leaves(void)
{
    if (!(PadPressed & B_BUTTON)) return false;
    cmp(ActorAnim(0), 0x35);
    if (ActorAnim(0) >= 0x35) return false;
    cpu.c = 0;
    ActorAnim(0) = adc(ActorAnim(0), 4);
    return true;
}
static void kongs_turn(void)
{
    cmp(ActorAnim(0), 0x35);
    if (ActorAnim(0) >= 0x35 || !(PadPressed & LEFT)) return;
    cpu.c = 0; ActorAnim(0) = adc(ActorAnim(0), 8);
    cpu.c = 0; ActorAnim(2) = adc(ActorAnim(2), 8);
}

/* ---- Cranky ------------------------------------------------------------------------------------------------------------- */
#define CRANKY_FRAME    0xEE54
#define Saying(n)       W16(0x1B41 + 2 * (n))   /* the texts he will say, ended by 0 */
#define SayingTime      W16(0x1DF5)     /* frames of the saying that is shown: 384 each */
#define SayingNow       W16(0x1DF7)
#define SayingsTwice    W16(0x1DF9)     /* 14: twice the number of the saying that a button skips to */
#define PercentRead     W16(0x12089 + 14)       /* of the saved game that was read to $7F2089 */

/* after the end: who has won (in a contest), and what he thinks of the percentage */
static void choose_last_words(void)
{
    if (read_save_slot(GameChosen * 2 + (TwoPlayerMode == 2 ? TwoPlayerTurn : 0))) cpu.y = 0xFFFF;      /* the counter of the copy; stays outside a contest */
    u16 n = 2;
    if (TwoPlayerMode != 2) {
        Saying(0) = rom16(0xD2A97E); Saying(1) = rom16(0xD2A980);
    } else {
        turn_changed();
        bool other_finished = W16(0x0583 + 104) & 0x0001;
        turn_changed();
        if (other_finished) {
            Saying(0) = rom16(TwoPlayerTurn ? 0xD2A99A : 0xD2A996); Saying(1) = rom16(TwoPlayerTurn ? 0xD2A99C : 0xD2A998);
        } else {
            Saying(0) = rom16(TwoPlayerTurn ? 0xD2A98C : 0xD2A984); Saying(1) = rom16(0xD2A986); Saying(2) = rom16(TwoPlayerTurn ? 0xD2A98A : 0xD2A988);
            n = 3;
        }
    }
    Saying(n) = rom16(0xD2A982);
    bool all = PercentRead >= 101;
    cpu.c = all;                                        /* of that comparison */
    Saying(n + 1) = rom16(all ? 0xD2A992 : 0xD2A98E);
    Saying(n + 2) = rom16(all ? 0xD2A994 : 0xD2A990);
    Saying(n + 3) = 0;
}
/* a greeting, six sayings in a row from a random place of a list of 37, and three endings */
static void choose_sayings(void)
{
    if (!(MapFlags & CRANKY_BEFORE)) Saying(0) = text_of(0xD2A5EA, dice() & 0x1E);
    else { MapFlags &= ~CRANKY_BEFORE; Saying(0) = text_of(0xD2A5D6, dice() & 0x3E); }
    u16 from = dice() & 0x3E;
    for (int n = 1; n != 7; n++) {
        Saying(n) = text_of(0xD2A5DA, from);
        from += 2;
        if (from == 0x4A) from = 0;
    }
    SayingsTwice = 14;
    W16(0x02) = 1;
    W16(0x50) = 0;
    Saying(7) = text_of(0xD2A5DE, (dice() & 0x0E) | W16(0x50));
    Saying(8) = text_of(0xD2A5E2, dice() & 0x3E);
    Saying(9) = text_of(0xD2A5E6, dice() & 0x3E);
    Saying(10) = 0;
    cpu.y = 2 * 10;                                     /* the index of the list's end */
}

/* $80EA57 */
static void cranky_screen(void)
{
    picture_off();
    tune(0x17);
    clear_memory();
    reset_draw_order();
    reg16(0x212C, 0x0413);
    reg16(0x210B, 0x0613);
    reg16(0x2105, 0x0009);
    reg16(0x2130, 0x3302);
    set_up_house();
    reg16(0x2116, 0x1000); copy_far(0x095E, 0xE7, 0x36E0);
    reg16(0x2116, 0x3000); copy_far(0x9DD2, 0xF2, 0x5E00);
    reg16(0x2116, 0x7800); copy_far(0xFC5D, 0xEE, 0x0240);
    reg16(0x2116, 0x7C20); copy_far(0x9712, 0xF2, 0x06C0);
    palettes(0xBCA3, 0x20, 0);
    palettes(0xBDA3, 0x0C, 0xC0);
    ActorX(0) = 0x0054; ActorY(0) = 0x0150;
    ActorX(2) = 0x0020; ActorY(2) = 0x0150;
    place_kongs();
    ActorAnim(4) = 0x2A;
    place(4, 4, 0x0088, 0x0150, 0x0101, 0x6C60);
    ScreenLight = 0x0200;
    reg16(0x2111, 0); reg16(0x2111, 0);
    for (int i = 0; i < 16; i += 2) W16(0x0757 + i) = rom16(0x81CF7F + i);
    cpu.c = 1;                                          /* the loop's last comparison */
    if (MapFlags & CRANKY_LAST) choose_last_words(); else choose_sayings();
    start_house(CRANKY_FRAME);
}
NATIVE(0x80EA57, cranky_screen, GO, 0) { cranky_screen(); }

/* the saying that is shown: read as the original reads it, `lda $1B41,x` with the doubled number in X, whatever the number is */
static u16 saying_now(void) { return mem16(0x801B41 + (u16)(2 * SayingNow)); }

/* $80EE54 */
static void cranky_frame(void)
{
    new_stack(0x01FF);
    reg16(0x2102, 0);
    reg16(0x420B, 0x0E01);
    queued_tiles();
    if (SayingTime == 0) clear_text_lines(TEXT_LINES);
    if (SayingTime == 1) {
        cpu.x = 2 * SayingNow;
        if (saying_now()) draw_text(saying_now(), TEXT_LINES);
    }
    open_bubble(SayingTime, 0x0180);
    reg8(0x210F, (u8)(FrameCount >> 2)); reg8(0x210F, 0);
    reg8(0x210D, 0); reg8(0x210D, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0);
    reg8(0x2110, 0xFF); reg8(0x2110, 0);
    reg8(0x2100, Brightness);
    if (++SayingTime == 0x0180) { SayingTime = 0; SayingNow++; }
    if (!(MapFlags & CRANKY_LAST) && (PadPressed & 0xC0C0)) {           /* a button: the next saying, or straight to the endings */
        u16 endings = SayingsTwice >> 1;
        SayingNow = endings > SayingNow ? endings : SayingNow + 1;
        SayingTime = 0;
    }
    FrameCount++;
    screen_pads();
    fade();
    cmp(ScreenLight, SCREEN_LIT);
    if (ScreenLight == SCREEN_LIT && !(MapFlags & CRANKY_LAST) && (PadPressed & START)) FadeAndCount = FADE_OUT;
    else if (SayingTime == 0) {
        cpu.x = 2 * SayingNow; cpu.c = SayingNow >> 15;         /* the index of the saying, doubled */
        if (saying_now() == 0) FadeAndCount = FADE_OUT;
    }
    if (!ScreenLight) {
        lda(MapFlags & CRANKY_LAST);
        if (!(MapFlags & CRANKY_LAST)) { jump_to(MAP_OF_PLACE); return; }
        MapFlags &= ~CRANKY_LAST;                       /* on to the credits */
        LevelOnMap = LevelNumber = 0x4C;
        W16(0x0565) = 0x5E;
        reg8(0x4200, 1);
        reg8(0x420C, 0);
        reg8(0x2100, 0x8F);
        reg8(0x2133, 0);
        start_step_list(0x81E3);
        cpu.x = 0x81E3; cpu.c = 0; cpu.v = 0;           /* $8081C7: the list's address plus twice the step's number, 0 */
        start_level_frames(0x80A9);
        return;
    }
    end_frame(0xEF81, 0x80EF87, 0x80EF8A);
}
NATIVE(0x80EE54, cranky_frame, GO, 0) { cranky_frame(); }

/* ---- Candy -------------------------------------------------------------------------------------------------------------- */
#define CANDY_FRAME     0xF0F3

/* $80EF8D */
static void candy_screen(void)
{
    picture_off();
    tune(0x16);
    clear_memory();
    reset_draw_order();
    reg16(0x2105, 0x0009);
    reg16(0x212C, 0x0411);
    reg16(0x2130, 0x3102);
    reg16(0x210B, 0x0601);
    set_up_house();
    reg16(0x2116, 0x1000); copy_far(0x1A41, 0xC0, 0x6EE0);
    reg16(0x2116, 0x7C00); copy_far(0x1340, 0xC0, 0x0700);
    palettes(0xBAC3, 0x20, 0);
    palettes(0xBC03, 0x1C, 0x90);
    ActorX(0) = 0x0050; ActorY(0) = 0x0150;
    ActorX(2) = 0x0020; ActorY(2) = 0x0150;
    ActorXSpeed(2) = 0x1500;
    place_kongs();
    ActorAnim(4) = 0x4C;
    place(4, 0x18, 0x00A0, 0x0180, 0x0101, 0x2660);
    ActorAnim(6) = 0x48;
    place(6, 4, 0x00C0, 0x0140, 0x0100, 0x6280);
    ScreenLight = 0x0200;
    FrameCount = 0;
    for (int i = 0; i < 16; i += 2) W16(0x0757 + i) = rom16(0x81CF8F + i);
    cpu.c = 1;                                          /* the loop's last comparison */
    if (MapFlags & CANDY_SAVED) {                       /* back from saving: one of eight sentences */
        W16(0x4C) = rom16(0xD2A5F2 + Language);
        W16(0x4E) = 0x00D2;
        step_random();
        draw_text(text_of(0xD2A5F2, W8(0x38) & 0x0E), TEXT_LINES);
    }
    start_house(CANDY_FRAME);
}
NATIVE(0x80EF8D, candy_screen, GO, 0) { candy_screen(); }

/* $80F0F3. B: the Kong walks to her, and the game is saved when the picture is dark. */
static void candy_frame(void)
{
    new_stack(0x01FF);
    reg16(0x2102, 0);
    reg16(0x420B, 0x0E01);
    if (!(MapFlags & CANDY_SAVED)) {                    /* two sentences in turn, 256 frames each */
        if ((FrameCount & 0xFF) == 0) clear_text_lines(TEXT_LINES);
        if ((FrameCount & 0xFF) == 1) draw_text(text_of(0xD2A5EE, FrameCount & 0x0100 ? 2 : 0), TEXT_LINES);
    }
    if (!(MapFlags & CANDY_SAVED) || FrameCount < 0x80) open_bubble(FrameCount & 0xFF, 0x0100);
    queued_tiles();
    reg8(0x210D, 0); reg8(0x210D, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0);
    reg8(0x2100, Brightness);
    FrameCount++;
    screen_pads();
    fade();
    cmp(ScreenLight, SCREEN_LIT);
    if (ScreenLight == SCREEN_LIT) {
        if (kong_leaves()) ActorXSpeed(0) = 0x0D00;
        kongs_turn();
    }
    if (!ScreenLight) {
        reg8(0x420C, 0);
        reg8(0x4200, 1);
        reg8(0x2100, 0x8F);
        reg8(0x2101, 0);
        reg8(0x2133, 0);
        lda(ActorAnim(0));
        cmp(ActorAnim(0), 0x36);
        if (ActorAnim(0) != 0x36) cmp(ActorAnim(0), 0x38);
        if (ActorAnim(0) == 0x36 || ActorAnim(0) == 0x38) {     /* he went to her */
            MapFlags |= CANDY_SAVED | MAP_SAVING;
            keep_game(GameChosen);
            jump_to(GAME_CHOICE_SCREEN);
        } else jump_to(MAP_OF_PLACE);
        return;
    }
    end_frame(0xF21C, 0x80F222, 0x80F225);
}
NATIVE(0x80F0F3, candy_frame, GO, 0) { candy_frame(); }

/* ---- Funky -------------------------------------------------------------------------------------------------------------- */
#define FUNKY_FRAME     0xF592
#define FLIGHT_GOALS    0x80F6B9        /* by house ($F4-$F9): the place on the island where the barrel lands */

/* $80F3D4 */
static void funky_screen(void)
{
    picture_off();
    FrameCount = 0;
    tune(0x14);
    clear_memory();
    reset_draw_order();
    reg16(0x212C, 0x0411);
    reg16(0x210B, 0x0601);
    reg16(0x2105, 0x0009);
    reg16(0x2130, 0x3102);
    set_up_house();
    reg16(0x2116, 0x1000); copy_far(0xA0FE, 0xF4, 0x7000);
    reg16(0x2116, 0x7C00); copy_far(0x99FD, 0xF4, 0x0700);
    palettes(0xB983, 0x20, 0);
    palettes(0xB8E3, 0x14, 0xB0);
    reg16(0x2111, 0); reg16(0x2111, 0);
    ActorX(0) = 0x0040; ActorY(0) = 0x0148;
    ActorX(2) = 0x0018; ActorY(2) = 0x0148;
    ActorXSpeed(2) = 0x0780;
    place_kongs();
    ActorPicture(4) = 0x16F0;
    place(4, 0x16, 0x0040, 0x0198, 0x0101, 0x2C60);     /* the barrel */
    ActorAnim(6) = 0x42;
    place(6, 4, 0x0080, 0x0148, 0x0100, 0x66A0);
    ActorAnim(8) = 0x44;
    place(8, 4, 0x0080, 0x0148, 0x0101, 0x6EC0);
    ScreenLight = 0x0200;
    FrameCount = 0;
    for (int i = 0; i < 16; i += 2) W16(0x0757 + i) = rom16(0x81CF8F + i);
    cpu.c = 1;                                          /* the loop's last comparison */
    if (MapFlags & FUNKY_SEEN) {                        /* one sentence: for both Kongs one of eight, for one alone one of two */
        step_random();
        u16 text;
        if (GameFlags & 0x0001) text = text_of(0xD2A5FA, W16(0x38) & 0x0E);
        else text = text_of(ActiveKong == 1 ? 0xD2A5FE : 0xD2A602, W16(0x38) & 0x02);
        draw_text(text, TEXT_LINES);
    }
    start_house(FUNKY_FRAME);
}
NATIVE(0x80F3D4, funky_screen, GO, 0) { funky_screen(); }

/* $80F592. B: the Kong climbs into the barrel, and it flies to the island when the picture is dark. */
static void funky_frame(void)
{
    new_stack(0x01FF);
    reg16(0x2102, 0);
    reg16(0x420B, 0x0E01);
    if (!(MapFlags & FUNKY_SEEN)) {                     /* four sentences in turn */
        if ((FrameCount & 0xFF) == 0) clear_text_lines(TEXT_LINES);
        if ((FrameCount & 0xFF) == 1) draw_text(text_of(0xD2A5F6, (FrameCount >> 8 & 3) * 2), TEXT_LINES);
    }
    if (!(MapFlags & FUNKY_SEEN) || FrameCount < 0x80) open_bubble(FrameCount & 0xFF, 0x0100);
    queued_tiles();
    reg8(0x210D, 0); reg8(0x210D, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0);
    reg8(0x2100, Brightness);
    FrameCount++;
    screen_pads();
    fade();
    cmp(ScreenLight, SCREEN_LIT);
    if (ScreenLight == SCREEN_LIT) {
        if (kong_leaves()) { ActorXSpeed(0) = 0; MapFlags |= FLEW; }
        kongs_turn();
    }
    if (!ScreenLight) {
        lda(MapFlags);
        bit_imm(MapFlags, FLEW);
        if (MapFlags & FLEW) {
            cpu.c = 1;
            cpu.x = sbc(LevelNumber, 0xF4);             /* the house's number, with the flags of the subtraction */
            LevelNumber = LevelOnMap = mem8(FLIGHT_GOALS + cpu.x);
            lda(0x0100);
            bit_imm(MapFlags, FUNKY_SEEN);              /* `tsb` */
            MapFlags |= FUNKY_SEEN;
            jump_to(OVERVIEW_MAP);
        } else jump_to(MAP_OF_PLACE);
        return;
    }
    end_frame(0xF6AD, 0x80F6B3, 0x80F6B6);
}
NATIVE(0x80F592, funky_frame, GO, 0) { funky_frame(); }

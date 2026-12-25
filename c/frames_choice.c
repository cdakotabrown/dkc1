/* The choice of game: three saved games and "erase"; also where Candy saves. docs/frames.md, docs/screens.md "Codes" */
#include "frames.h"

#define GAME_CHOICE_FRAME 0xF848
#define Erasing         W16(0x6C)       /* 1: the next game that is chosen is erased (while the set-up draws: the VRAM address of a game's line) */
#define Redraw          W16(0x6E)       /* a game was erased: its lines are sent again */
#define CodePlace(n)    W16(0x70 + 2 * (n))     /* how far each of the three codes has been entered, times 2 */
#define SongTested      W16(0x7A)       /* the music test: the next piece */
#define LINE_ERASE      3
#define LINE_LANGUAGE   4               /* cannot be reached: docs/screens.md, "Never used" */
#define CHOOSE          0xB0C0          /* B Select Start A X */
#define SELECT          0x2000
#define UP              0x0800
#define DOWN            0x0400
#define LEFT            0x0200

/* $80F6BF */
static void game_choice_screen(void)
{
    picture_off();
    TitleFlags &= ~0x0002;
    reset_registers();
    clear_memory();
    reset_draw_order();
    reg16(0x2105, 0x0001);
    reg16(0x212C, 0x0005);
    reg16(0x210B, 0x0204);
    reg16(0x2107, 0x7874);
    reg16(0x2109, 0x007C);
    reg16(0x2116, 0x2000);
    copy_far(0x6A77, 0xC9, 0x0001);                     /* a single byte; the next call sends all of it */
    reg16(0x2116, 0x2000);
    copy_far(0x6A77, 0xC9, 0x3400);
    reg16(0x2116, 0x4000);
    copy_far(0xC987, 0xF1, 0x2600);
    clear_tile_map(0x7400);
    clear_tile_map(0x7800);
    clear_tile_map(0x7C00);
    if (MapFlags & MAP_SAVING) {                        /* the three games, and another headline */
        reg16(0x2116, 0x7460);
        copy_far(0xC2C7, 0xF1, 0x04C0);
        reg16(0x2116, 0x7460);
        copy_far(0xC887, 0xF1, 0x0100);
    } else {                                            /* with the line "erase"; a field of 9 by 3 tiles beside it is cleared (the language) */
        reg16(0x2116, 0x7460);
        copy_far(0xC2C7, 0xF1, 0x05C0);
        for (u16 at = 0x76F3; at < 0x7740; at += 0x20) {
            W16(0x4C) = at;
            reg16(0x2116, at);
            for (int i = 0; i < 9; i++) reg16(0x2118, 0);
        }
    }
    reg16(0x2116, 0x7C00);
    copy_far(0x0000, 0xD2, 0x0700);
    W16(0x6C) = 0x74C1; draw_saved_game(0);
    W16(0x6C) = 0x7561; draw_saved_game(1);
    W16(0x6C) = 0x7601; draw_saved_game(2);
    reg16(0x2130, 0x2502);
    palettes(0xD563, 0x40, 0);
    ScreenLight = 0x0200;
    rd8(0x804211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 1);
    Erasing = 0;
    Redraw = 0;
    CodePlace(0) = 0; CodePlace(1) = 0; CodePlace(2) = 0;
    SongTested = 0;
    IdleFrames = 0;
    prepare_oam_dma();
    FrameCount = 0;
    start_screen(GAME_CHOICE_FRAME);
}
NATIVE(0x80F6BF, game_choice_screen, GO, 0) { game_choice_screen(); }

/* one press of a code: it must be the next button of the list, or the first one again. True: the list is complete. */
static bool code_complete(int n, u32 buttons, u16 length)
{
    if (!PadPressed1) return false;
    cpu.x = CodePlace(n);
    cpu.v = PadPressed1 >> 14 & 1;                      /* `bit PadPressed1` */
    if (!(mem16(buttons + CodePlace(n)) & PadPressed1)) {
        CodePlace(n) = 0;
        cpu.x = 0;
        if (!(mem16(buttons) & PadPressed1)) return false;
    }
    CodePlace(n) += 2;
    cmp(CodePlace(n), length);
    if (CodePlace(n) != length) return false;
    CodePlace(n) = 0;
    return true;
}
static void confirm_code(u16 bit)
{
    CodesEntered |= bit;
    voice(5, 0x0A);
    voice(6, 0x0B);
}
/* the colours of the line that is chosen, and of "erase" while it is switched on (it blinks) */
static void light_chosen_line(void)
{
    palettes(0xD5C3, 0x14, 0x30);
    cpu.c = 0;                                          /* the colour is added up; the sum's overflow stays, perhaps to the frame's end */
    if (GameChosen < 3) palettes(0xD643, 4, adc(GameChosen << 4, 0x30));
    else palettes(0xD663, 2, adc((GameChosen - 3) << 3, 0x60));
    if (Erasing) {
        palettes(0xD603, 4, 0x70);
        if (!(FrameCount & 4)) palettes(0xD673, 2, 0x60);
    }
}
/* the five lines of a game that was erased, from the picture of an empty one */
static void send_erased_game(void)
{
    Redraw = 0;
    W16(0x4C) = GameChosen * 160;
    reg16(0x2116, W16(0x4C) + 0x74E0);
    reg16(0x4302, W16(0x4C) * 2 + 0xC3C7);
    reg16(0x4305, 0x0140);
    reg16(0x4300, 0x1801);
    reg8(0x4304, 0xF1);
    reg8(0x420B, 1);
    cpu.c = 0; adc(W16(0x4C) * 2, 0xC3C7);              /* carry and overflow of the last sum */
    cpu.x = 0xF1; cpu.y &= 0xFF;                        /* the original has X and Y at 8 bits for a moment */
}

/* $80F848. The stack is at $02FE (docs/screens.md, "Stack"). */
static void game_choice_frame(void)
{
    new_stack(0x02FE);
    reg16(0x2102, 0);
    light_chosen_line();
    if (Redraw) send_erased_game();
    reg16(0x2111, 0); reg16(0x2111, 0);
    reg16(0x210F, 0); reg16(0x210F, 0);
    reg8(0x210D, 0); reg8(0x210D, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0);
    reg8(0x2100, Brightness);
    if (++FrameCount == 0) FrameCount = 0x0080;                 /* never 0 again: the first second, without buttons, comes once */
    screen_pads();
    bool saving = MapFlags & MAP_SAVING;
    if (!saving) {
        IdleFrames++;
        cmp(IdleFrames, IDLE_TOO_LONG);
        if (IdleFrames < IDLE_TOO_LONG && PadPressed1) IdleFrames = 0;
        if ((CodesEntered & 0x0008) && (PadPressed1 & SELECT)) {        /* the music test */
            picture_off();
            tune(SongTested);
            cmp(SongTested + 1, 27);
            SongTested = SongTested + 1 == 27 ? 0 : SongTested + 1;
            rd8(0x804211);
            reg8(0x2103, 0x80);
            reg8(0x420D, 1);
            prepare_oam_dma();
            start_screen(GAME_CHOICE_FRAME);
            return;
        }
        if (!(CodesEntered & 0x0004) && code_complete(2, 0x80F83C, 12)) { confirm_code(0x0004); Erasing = 0; }
        if (!(CodesEntered & 0x0008) && code_complete(1, 0x80F82C, 16)) { confirm_code(0x0008); Erasing = 0; }
        if (!(CodesEntered & 0x0001) && code_complete(0, 0x80F812, 16)) { confirm_code(0x0001); Erasing = 1; }
    }
    cmp(FrameCount, 0x40);
    if (FrameCount < 0x40) {                            /* no button counts in the first second */
        if (saving) PadPressed = 0; else PadPressed1 = 0;
    }
    if (!saving) {
        cmp(ScreenLight, SCREEN_LIT);
        if (ScreenLight == SCREEN_LIT) {
            cpu.y = 0;                                  /* the first line */
            if (PadPressed1 & UP) {
                do { if (--GameChosen & 0x8000) GameChosen = 0; cmp(GameChosen, LINE_ERASE); } while (GameChosen == LINE_ERASE);
            }
            if (PadPressed1 & DOWN) { cmp(GameChosen, LINE_ERASE); if (GameChosen < LINE_ERASE) GameChosen++; }
        }
    }
    if (PadPressed & LEFT) { cmp(GameChosen, LINE_LANGUAGE); if (GameChosen == LINE_LANGUAGE) GameChosen--; }
    cmp(ScreenLight, SCREEN_LIT);
    if (ScreenLight == SCREEN_LIT) {
        bool idle = false;
        if (!(CodesEntered & 0x0008)) { cmp(IdleFrames, IDLE_TOO_LONG); idle = IdleFrames == IDLE_TOO_LONG; }
        if (idle) FadeAndCount = FADE_OUT;
        else if ((saving ? PadPressed : PadPressed1) & CHOOSE) {
            cmp(GameChosen & 7, LINE_ERASE);
            if ((GameChosen & 7) == LINE_ERASE) Erasing ^= 1;
            else if (Erasing) { Erasing = 0; game_erased(GameChosen); Redraw++; }
            else FadeAndCount = FADE_OUT;
        }
    }
    fade();
    frame_over(0x80FB2D);
    lda(ScreenLight);
    if (ScreenLight) { wait_at(0x80FB8C); return; }
    cmp(IdleFrames, IDLE_TOO_LONG);
    if (IdleFrames >= IDLE_TOO_LONG) {
        picture_off();
        song(9);
        jump_to(INTRO_SCREEN);
        return;
    }
    lda(GameChosen);
    cmp(GameChosen, LINE_LANGUAGE);
    if (GameChosen == LINE_LANGUAGE) { jump_to(LANGUAGE_SCREEN); return; }
    lda(MapFlags & MAP_SAVING);
    if (MapFlags & MAP_SAVING) {
        MapFlags &= ~MAP_SAVING;
        jump_to(MAP_OF_PLACE);
    } else if (!game_saved(GameChosen)) {
        jump_to(PLAYER_CHOICE_SCREEN);
    } else {
        reg8(0x420C, 0);
        reg8(0x4200, 1);
        reg8(0x2100, 0x8F);
        reg8(0x2101, 0);
        reg8(0x2133, 0);
        game_continued(GameChosen);
        LevelOnMap = 0;
        back_to_map();
    }
}
NATIVE(0x80F848, game_choice_frame, GO, 0) { game_choice_frame(); }

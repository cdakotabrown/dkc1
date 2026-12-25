/* What all screens share: how a routine that never returns ends in C, and the start of a screen. docs/frames.md */
#include "frames.h"

void jump_to(u32 routine) { g_pc = (u32)cpu.k << 16 | (routine & 0xFFFF); }
void jump_far(u32 routine) { cpu.k = routine >> 16; g_pc = routine; }
void wait_at(u32 wai) { jump_to(wai); }
void native_frame_over(u32 pc);                         /* pc/src/native.c */
void frame_over(u32 last) { native_frame_over(last); }

void new_stack(u16 top) { cpu.s = top; ldx(top); }           /* `ldx #top`, `txs` */
void picture_off(void) { screen_off(); cpu.db = 0x80; lda8(0x8F); }           /* $80C904 ends with `lda #$8F` at 8 bits */

/* $80C180 picks the pad with X: in the games for two it is twice the turn, or bit 1 of the Kong; else X stays. Its last comparison is of the mode with 2, then with 1; in the
 * game by turns the turn is doubled after that. It ends with the new buttons in A. */
void screen_pads(void)
{
    read_pads_screens();
    if (TwoPlayerMode == 2) { cpu.x = 2 * TwoPlayerTurn; cpu.c = TwoPlayerTurn >> 15; }
    else if (TwoPlayerMode == 1) { cpu.x = ActiveKong & 2; cpu.c = 1; }
    else cpu.c = TwoPlayerMode >= 1;
    lda(PadPressed1);
}

/* $80AF85 works with A at 8 bits: the step, compared with the counter; when a step is due, 15 compared with the new brightness, or the brightness counted down */
void fade(void)
{
    u8 step = FadeStep;
    if (step == 0) lda8(0);
    else {
        u8 count = FadeCount + 1;
        lda8(step & 0x7F);
        cmp8(step & 0x7F, count);
        if ((step & 0x7F) == count) {
            if (step & 0x80) { u8 light = Brightness - 1; cpu.n = light >> 7; cpu.z = light == 0; }
            else { lda8(0x0F); cmp8(0x0F, Brightness + 1); }
        }
    }
    run_fade();
}

/* $B99036 ends with the command to start in X, the driver's counter of commands ($00) in A, and the address of the song's data in the sound CPU in Y. Flags: the ones of the
 * question whether the song's samples are loaded already; if they were not, the carry of the comparison with the end of the list of samples, and the overflow of the last
 * sample's address plus its length. */
void song(u16 number)
{
    bool loaded = number == SongOfSamples;
    bool samples = mem16(0x8A0000 | rom16(0x8AB212 + 2 * number)) != 0xFFFF;
    play_song(number);
    cpu.c = 1;
    if (!loaded && samples) { u16 end = W16(0x06), length = W16(0x0E), from = end - length; cpu.v = (~(from ^ length) & (from ^ end) & 0x8000) != 0; }
    cpu.a = W8(0x00); cpu.x = 0x00FE; cpu.y = 0x05E8; cpu.n = 0; cpu.z = 0;
}

/* $B99027 and $8AB1CB one after the other, as the logo's screen calls them: the samples if they are not the loaded ones, then the song. $8AB504 counts in X from the
 * address in the sound CPU's memory, over the length of the block; $8AB1CB then sends the driver's address in Y, and gives back the flags it came with. */
void samples_and_song(u16 number)
{
    bool loaded = number == SongOfSamples;
    bool samples = mem16(0x8A0000 | rom16(0x8AB212 + 2 * number)) != 0xFFFF;
    load_song_samples(number);
    cpu.c = 1;
    if (!loaded && samples) { u16 end = W16(0x06), length = W16(0x0E), from = end - length; cpu.v = (~(from ^ length) & (from ^ end) & 0x8000) != 0; }
    upload_song(number);
    u32 block = (u32)rom8(0x8AB160 + 3 * number) << 16 | rom16(0x8AB15E + 3 * number);
    cpu.x = mem16(block + 2) + mem16(block); cpu.y = 0x05E8;
}

/* $BFFB62, $BFFB75, $BFFB93, $BFFBA6 (things): a sound effect on voice 4, 5, 6 or 7. In the levels of look 5 the first three use another voice each: they compare the
 * look with 5, and that carry stays (the flags are kept over the sending). A ends as the command's upper half over the driver's counter of commands. */
void voice(int which, u16 effect)
{
    bool look_5 = LevelLook == 5;
    int used = which;
    switch (which) {
    case 4: effect_voice_4(effect); if (look_5) used = 6; break;
    case 5: effect_voice_5(effect); if (look_5) used = 4; break;
    case 6: effect_voice_6(effect); if (look_5) used = 5; break;
    default: effect_voice_7(effect);
    }
    if (which != 7) cpu.c = LevelLook >= 5;
    cpu.a = used << 8 | W8(0x00); cpu.n = 0; cpu.z = 0;
}

/* $BFFA96 (things) turns $3A left twice: bit 6 of it ends in the carry; the number is in A at 8 bits */
u8 dice(void)
{
    bool carry = W8(0x3A) >> 6 & 1;
    u8 number = random_8();
    cpu.c = carry;
    lda8(number);
    return number;
}

/* The saved games (ground). A slot's checksum, $B897DF, adds up the words of the slot: its last addition leaves the overflow flag. */
#define SLOTS           0xB8957E        /* 6 slots: address and bank */
#define SLOT_WORDS      0x0116
static u32 slot_at(u16 slot) { return rom16(SLOTS + 3 * slot) | (u32)rom8(SLOTS + 3 * slot + 2) << 16; }
static bool sum_overflows(u16 last, u16 sum) { u16 before = sum - last; return (~(last ^ before) & (last ^ sum) & 0x8000) != 0; }

/* $B895A2 for a game that is not there, as far as the first slot's test goes ($B89809): Y is the offset of the word that failed, A that word, X three times the slot;
 * it ends with `plb`. (A game of a contest whose second slot fails is not followed: docs/frames.md.) */
bool game_saved(u16 game)
{
    bool good = read_save(game);
    u32 slot = slot_at(2 * game);
    u16 sum_xor = W16(0x76), sum_add = W16(0x78);
    if (good) { cpu.v = sum_overflows(mem16(slot + SLOT_WORDS - 2), sum_add); return true; }
    if (mem16(slot + 4) == 0) { cpu.a = 0; cpu.y = 4; }
    else if (mem16(slot + 6) == 0) { cpu.a = 0; cpu.y = 6; }
    else if (mem16(slot) != sum_xor) { cpu.a = mem16(slot); cpu.y = 0; }
    else if (mem16(slot + 2) != sum_add) { cpu.a = mem16(slot + 2); cpu.y = 2; }
    cpu.x = 6 * game;
    cpu.v = sum_overflows(mem16(slot + SLOT_WORDS - 2), sum_add);
    cpu.c = 0; cpu.n = 1; cpu.z = 0;
    return false;
}

/* What $B89911 (ground) leaves in X and Y. Its last act is to link the place $EC with the first one, $BCB9D6, after emptying the list of new links at $7EFBFC: a link
 * that was there already ends the search where it stands; a new one is entered at both ends (Y counts the four ways of the second end down) and then in the list,
 * with X as the index there, 0. */
static void first_place_linked(bool added)
{
    u16 island = level_of_room(0xEC), first = level_of_room(1);
    u16 row = added ? first : island, other = added ? island : first;
    u16 x = 4 * row, y = 4;
    do {
        u8 way = W8(0xFC00 + x);
        if (way == 0 || way == other) break;
        x++;
    } while (--y);
    cpu.x = added ? 0 : x; cpu.y = y;
}
/* $B895E8 outside a contest: the slot is read as game_saved() reads it, then the ways are opened */
void game_continued(u16 game)
{
    continue_game(game);
    if (TwoPlayerMode != 2) first_place_linked(W8(0xFBFC) != 0);
}

/* $B893B6 changes the player of a contest: it opens the ways as above and then links the first place once more, $B893D6: that link is there now, so X and Y end where
 * the search found it, with the carry set. Outside a contest it only compares the mode with 2. $B89389, for the map, keeps the list of new links over it and ends
 * with the list's first word. */
void turn_changed(void)
{
    change_player();
    lda(TwoPlayerMode);
    cmp(TwoPlayerMode, 2);
    if (TwoPlayerMode == 2) { first_place_linked(false); cpu.c = 1; }
}
void player_changed_on_map(void)
{
    change_player_on_map();
    cmp(TwoPlayerMode, 2);
    if (TwoPlayerMode == 2) { first_place_linked(false); cpu.c = 1; }
    lda(W16(0xFBFC));
}

/* $B89784 tests both slots of the game, $B89809 (X: three times the slot; the overflow flag of the sum of the slot as it was), marks them as empty and clears them up to
 * their end, with Y as the counter */
void game_erased(u16 game)
{
    u32 at = slot_at(2 * game + 1);
    u16 sum = 0;
    for (u16 n = 4; n != SLOT_WORDS; n += 2) sum += mem16(at + n);
    u16 last = mem16(at + SLOT_WORDS - 2);
    erase_game(game);
    cpu.v = sum_overflows(last, sum);
    cpu.x = 3 * (2 * game + 1); cpu.y = SLOT_WORDS; cpu.c = 1; cpu.a = 0;
}

/* $B8966F ends with `plb`. Before that it has written the game's slot (in a contest: the player's) from its last byte to its first, with X and Y as counters, after
 * adding it up as it was. In a contest it then tests the other player's slot: if that is good, its registers are the test's; if not, an empty game is written there
 * in the same way. */
void keep_game(u16 game)
{
    u16 slot = 2 * game, sum_xor = 0, sum_add = 0;
    bool contest = TwoPlayerMode == 2;
    if (contest) slot += (TwoPlayerTurn ^ 1) & 0xFFFF;
    u32 at = slot_at(slot);
    for (u16 n = 4; n != SLOT_WORDS; n += 2) { sum_xor ^= mem16(at + n); sum_add += mem16(at + n); }
    u16 last = mem16(at + SLOT_WORDS - 2);
    bool good = contest && mem16(at + 4) && mem16(at + 6) && mem16(at) == sum_xor && mem16(at + 2) == sum_add;
    save_game(game);
    cpu.v = sum_overflows(last, sum_add);
    cpu.c = 1; cpu.n = 1; cpu.z = 0;
    if (good) { cpu.a = sum_add; cpu.x = 3 * slot; cpu.y = 2; }
    else { cpu.a = (sum_add & 0xFF00) | W8(0x79FC); cpu.x = 0xFFFF; cpu.y = 0; }
}

/* $818CB0 (ground) sends what the sprites' pictures have queued: 8 bytes each, ended by a word that is not negative. It counts in X at 8 bits, with 1 in Y for $420B,
 * and ends with that last word in A. */
void queued_tiles(void)
{
    u8 x = 0; int n = 0;
    while (n < 32 && (W16(UPLOAD_QUEUE + 6 + x) & 0x8000)) { x += 8; n++; }
    send_queued_tiles();
    cpu.x = x; cpu.y = 1;
    if (n) { cpu.c = 0; cpu.v = 0; }                    /* of X + 8 */
    lda(W16(UPLOAD_QUEUE + 6 + x));
}

/* $B99049: only if it is another song; the comparison's flags stay if it is the same */
void tune(u16 number)
{
    lda(number);
    cmp(number, SongPlaying);
    if (number != SongPlaying) song(number);
}

/* $B999F1 leaves X and Y as they came, the carry of the count times 8, and A from its last two loads */
void palettes(u16 source, u16 count, u16 colour)
{
    load_palettes(source, count, colour);
    cpu.x = count; cpu.y = colour; cpu.c = count >> 13 & 1;
    lda(0x2201);
}

/* loader: copy_to_vram_far(). The routine has X and Y at 8 bits for a moment, which cuts them, and ends with `lda #$1801`, `lda #$01` */
void copy_far(u16 source, u16 bank, u16 bytes)
{
    cpu.a = source; cpu.x = bank; cpu.y = bytes; cpu.m = 0; cpu.xf = 0;
    original(0xB999AD, RTL);
    cpu.x = bank & 0xFF; cpu.y = bytes & 0xFF;
    lda(0x1801);
}
void begin_game(void) { cpu.m = 0; cpu.xf = 0; original(0x8083C5, RTS); }                                                                   /* levelrun: begin_game() */

/* the end of most set-ups: dark, a step brighter every 2 frames; the frames are counted from 0 */
void fade_in_from_black(void)
{
    ScreenLight = 0x0200;
    rd8(0x804211);                                      /* a timer interrupt that may be pending is answered */
    reg8(0x2103, 0x80);
    reg8(0x420D, 1);
    FrameCount = 0;
    lda(0x0201);                                        /* `lda #$0200` at 16 bits, `lda #$01` at 8 */
}

/* $80A202: the objects are drawn in the order of their slots */
#define DrawOrder(i)    W16(0x0AB1 + (i))
void reset_draw_order(void)
{
    for (u16 slot = 0; slot != 0x34; slot += 2) DrawOrder(slot) = slot;
    cpu.a = 0x32; cpu.x = 0x34; cpu.c = 1; cpu.z = 1; cpu.n = 0;       /* the loop's counter and its last comparison */
}
NATIVE(0x80A202, reset_draw_order, RTS, X) { reset_draw_order(); }

/* $80C20B: every screen's set-up ends here, with its frame's routine in A. Waits until no NMI is pending any more, switches NMI, the automatic read of the pads and the timer
 * interrupt on ($B1; the timer's place is 0, 0, and it is never answered: docs/kernel.md) and sleeps. The NMI that ends the sleep goes to the frame's routine and never comes back. */
#define SCREEN_WAIT     0x80C223
void start_screen(u16 frame_routine)
{
    FrameRoutine = frame_routine;
    rd8(0x804210);
    while (rd8(0x804210) & 0x80) {}
    reg8(0x4200, 0xB1);
    frame_over(0x80C220);
    reg8(0x4016, 0);
    cpu.m = 1;                                          /* the original leaves A at 8 bits: the NMI pushes the flags */
    cpu.a = (frame_routine & 0xFF00) | 0xB1;            /* the intro's first frame stores what the NMI makes of this */
    cpu.n = 1; cpu.z = 0;                               /* of `lda #$B1`. The NMI pushes the flags, X and Y; after a screen with its stack at $02FE they land in the buffer of
                                                         * sprites, and the first frame of the intro and of the map sends them to OAM (docs/screens.md, "Stack") */
    wait_at(SCREEN_WAIT);
}
/* no line of its own: every set-up is compared to its end, which is this */

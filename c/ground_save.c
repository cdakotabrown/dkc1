/* Saved games, the two games of the contest, which ways are open on the map, the percentage: $B892E2-$B8982E, $B89911-$B89ACD, $B89B0D-$B89B92, $B89E74. docs/ground.md, "Saved games" */
#include "ground.h"
#include "levelrun.h"
#include "player.h"
#include "screens.h"

/* ---- a saved game: six in the battery's memory, a pair for each of the three on the screen: one player or team, or the two of a contest ---- */
enum {
    SUM_XOR = 0, SUM_ADD = 2,                   /* of all words from 4 on */
    MARK = 4,                                   /* ARER; NULL: erased */
    MODE = 8, TIME = 9, PLACE = 13, DONE = 14 /* for the percentage */, LEVEL_MARKS = 16, FLAGS = 0x115, GAME_BYTES = 0x116,
    CONTEST = 2 /* of MODE */
};
enum { NEW_SAVE = 0x79FC /* put together here, bank $7E */, SAVE_READ = 0x12089 /* the last one read */, SLOTS = 0xB8957E /* addresses, 3 bytes each */ };
#define NEW8(n)         W8(NEW_SAVE + (n))
#define NEW16(n)        W16(NEW_SAVE + (n))
#define SlotAt          W16(0x7A)
#define SlotBank        W16(0x7C)
#define SumXor          W16(0x76)
#define SumAdd          W16(0x78)
#define SlotAsked       W16(0x14C5)
#define SlotOfGame      W16(0x14F9)             /* on these screens; elsewhere PadMissing */

static u16 slot16(u16 n) { return mem16((u32)(u8)SlotBank << 16 | (u16)(SlotAt + n)); }
static u8  slot8(u16 n)  { return mem8((u32)(u8)SlotBank << 16 | (u16)(SlotAt + n)); }
static void set_slot8(u16 n, u8 v)   { bus_write((u32)(u8)SlotBank << 16 | (u16)(SlotAt + n), v); }
static void set_slot16(u16 n, u16 v) { set_slot8(n, v); set_slot8(n + 1, v >> 8); }

/* $B897DF */
static void add_up(u16 bank, u16 at)
{
    SlotAt = at;
    SlotBank = bank;
    u16 x = 0, sum = 0;
    for (u16 n = MARK; n != GAME_BYTES; n += 2) { x ^= slot16(n); sum += slot16(n); }
    SumXor = x;
    SumAdd = sum;
}
/* $B89568 */
static void point_to_slot(u16 slot)
{
    ASSUME(slot < 6);
    W16(0x4C) = slot;
    add_up(rom8(SLOTS + 3 * slot + 2), rom16(SLOTS + 3 * slot));
}
/* $B89809 */
static bool slot_is_good(u16 slot)
{
    point_to_slot(slot);
    return slot16(MARK) != 0 && slot16(MARK + 2) != 0 && slot16(SUM_XOR) == SumXor && slot16(SUM_ADD) == SumAdd;
}

/* $B895AB: to SAVE_READ. A game of a contest counts only with the other one's */
static bool read_slot(u16 slot)
{
    SlotAsked = slot;
    if (!slot_is_good(slot)) return false;
    if (slot8(MODE) == CONTEST) {
        if (!slot_is_good(SlotAsked ^ 1)) return false;
        point_to_slot(SlotAsked);
    }
    for (int n = GAME_BYTES - 1; n >= 0; n--) W8(SAVE_READ + n) = slot8(n);
    return true;
}
bool read_save_slot(u16 slot) { return read_slot(slot); }
bool read_save(u16 game) { return read_slot(2 * game); }
NATIVE(0xB895A3, read_save_slot, RTL, C) { cpu.c = read_save_slot(cpu.a); }
NATIVE(0xB895A2, read_save, RTL, C) { cpu.c = read_save(cpu.a); }

/* $B8961F: into the game's memory; nothing happens if it is not good.
 * Bug of the original: GameFlags are 2 bytes and a save has room for the low one only. The high byte is what lies behind SAVE_READ. */
static void load_slot(u16 slot)
{
    if (!read_slot(slot)) return;
    GameChosen = slot >> 1;
    begin_new_game();
    TwoPlayerMode = W8(SAVE_READ + MODE);
    PlayFrames = W16(SAVE_READ + TIME);
    PlayMinutes = W16(SAVE_READ + TIME + 2);
    LevelNumber = LevelOnMap = W8(SAVE_READ + PLACE);
    GameFlags = W16(SAVE_READ + FLAGS);
    for (u16 n = 0; n < 0x100; n++) W8(LEVEL_MARKS_AT + n) = W8(SAVE_READ + LEVEL_MARKS + n);
    KongLetters = 0;
    MapFlags = 0;
    W16(0x0571) = 0;
}
NATIVE(0xB89619, load_slot, RTL, 0) { load_slot(cpu.a); }

/* $B8948C: the game as it stands, at NEW_SAVE */
static void write_marks_and_sums(void)
{
    add_up(0x7E, NEW_SAVE);
    NEW16(SUM_XOR) = SumXor;
    NEW16(SUM_ADD) = SumAdd;
}
static void begin_save(u8 mode, u8 place)
{
    NEW16(SUM_XOR) = NEW16(SUM_ADD) = 0;
    NEW16(MARK) = 0x5241;
    NEW16(MARK + 2) = 0x5245;
    NEW8(MODE) = mode;
    NEW8(PLACE) = place;
}
static void make_save(void)
{
    for (u16 n = 0; n < GAME_BYTES; n++) NEW8(n) = 0;
    count_done();
    NEW16(FLAGS) = GameFlags;                   /* its high byte lies behind the save, see above */
    begin_save(TwoPlayerMode, LevelNumber);
    NEW16(TIME) = PlayFrames;
    NEW16(TIME + 2) = PlayMinutes;
    NEW8(DONE) = DoneNow;
    for (u16 n = 0; n < 0x100; n++) NEW8(LEVEL_MARKS + n) = W8(LEVEL_MARKS_AT + n);
    write_marks_and_sums();
}
/* the other one of a contest, who has not saved yet */
static void make_empty_save(void)
{
    enum { FIRST_JUNGLE = 0x16 };
    for (u16 n = 0; n < GAME_BYTES; n++) NEW8(n) = 0;
    NEW16(FLAGS) = 0;
    begin_save(CONTEST, FIRST_JUNGLE);
    write_marks_and_sums();
}
static void copy_to_slot(void)                  /* $B89739 */
{
    for (int n = GAME_BYTES - 1; n >= 0; n--) set_slot8(n, NEW8(n));
}

/* $B8966F: game 0-2 */
void save_game(u16 game)
{
    SlotOfGame = 2 * game;
    if (TwoPlayerMode != CONTEST) {
        make_save();
        point_to_slot(SlotOfGame);
        copy_to_slot();
        return;
    }
    make_save();
    point_to_slot(SlotOfGame + (TwoPlayerTurn & 1));
    copy_to_slot();
    if (slot_is_good(SlotOfGame + (TwoPlayerTurn ^ 1))) return;
    make_empty_save();
    point_to_slot(SlotOfGame + (TwoPlayerTurn ^ 1));
    copy_to_slot();
}
NATIVE(0xB8966F, save_game, RTL, 0) { ASSUME(TwoPlayerTurn <= 1); save_game(cpu.a); }

/* $B89766: where a game is saved: in a contest both */
void save_chosen_game(void)
{
    save_game(GameChosen);
    if (TwoPlayerMode != CONTEST) return;
    change_player();
    save_game(GameChosen);
    change_player();
}
NATIVE(0xB89766, save_chosen_game, RTL, 0) { ASSUME(TwoPlayerTurn <= 1); save_chosen_game(); }

/* $B89784: both saves of a game: the sum becomes wrong, and NULL instead of the mark */
static void erase_slot(u16 slot)
{
    point_to_slot(slot);
    set_slot16(SUM_XOR, slot16(SUM_XOR) + 1);
    set_slot16(MARK, 0x554E);
    set_slot16(MARK + 2, 0x4C4C);
    for (u16 n = MODE; n < GAME_BYTES; n += 2) set_slot16(n, 0);
}
void erase_game(u16 game)
{
    SlotOfGame = 2 * game;
    erase_slot(SlotOfGame);
    erase_slot(SlotOfGame + 1);
}
NATIVE(0xB89784, erase_game, RTL, 0) { erase_game(cpu.a); }

/* $B895E8: a game is chosen */
void continue_game(u16 game)
{
    SlotOfGame = 2 * game;
    load_slot(SlotOfGame);
    if (TwoPlayerMode != CONTEST) { open_ways(); return; }
    keep_player();
    u16 turn = TwoPlayerTurn;
    load_slot(SlotOfGame + 1);
    open_ways();
    TwoPlayerTurn = turn ^ 1;
    change_player();
}
NATIVE(0xB895E8, continue_game, RTL, 0) { ASSUME(TwoPlayerTurn <= 1); continue_game(cpu.a); }

/* $B89590: the game of the one whose turn it is, again */
void reload_game(u16 game)
{
    SlotOfGame = 2 * game;
    load_slot(SlotOfGame + (TwoPlayerTurn & 1));
}
NATIVE(0xB89590, reload_game, RTL, 0) { reload_game(cpu.a); }

/* ---- a contest: each player has the game's memory for himself: $3E-$49, $056F-$0686 and who has seen which place on the map, put aside in bank $7F ---- */
enum { GAME_1 = 0x2331, GAME_2 = 0x2555, WORDS_AT = 0x3E, WORDS = 12, GAME_AT = 0x056F, GAME_SIZE = 0x118, SEEN_AT = 0xF9FC };

static void point_to_player(void)               /* $B89466: the port $2180 */
{
    reg16(0x2181, TwoPlayerTurn == 0 ? GAME_1 : GAME_2);
    reg8(0x2183, 0x7F);
}
void keep_player(void)                          /* $B89431 */
{
    point_to_player();
    for (int n = 0; n < WORDS; n++)     reg8(0x2180, W8(WORDS_AT + n));
    for (int n = 0; n < GAME_SIZE; n++) reg8(0x2180, W8(GAME_AT + n));
    for (int n = 0; n < 0x100; n++)     reg8(0x2180, W8(SEEN_AT + n));
}
static void link_first_place(void)              /* $B893D6 */
{
    link_places(0x01, 0xEC);
    W8(0xFBE6) = W8(0xFAFD);
}
/* $B893B6: the other one's turn */
void change_player(void)
{
    if (TwoPlayerMode != CONTEST) return;
    keep_player();
    TwoPlayerTurn ^= 1;
    point_to_player();
    for (int n = 0; n < WORDS; n++)     W8(WORDS_AT + n) = regr8(0x2180);
    for (int n = 0; n < GAME_SIZE; n++) W8(GAME_AT + n) = regr8(0x2180);
    BananasShown = BananasOwned;
    count_banana_digits();
    open_ways();
    for (int n = 0; n < 0x100; n++)     W8(SEEN_AT + n) = regr8(0x2180);
    link_first_place();
}
NATIVE(0xB893B6, change_player, RTL, 0) { change_player(); }

/* $B89389: the same, but what the map keeps of the last places stays */
void change_player_on_map(void)
{
    u16 kept[4];
    for (int n = 0; n < 4; n++) kept[n] = W16(0xFBFC + 2 * n);
    change_player();
    for (int n = 3; n >= 0; n--) W16(0xFBFC + 2 * n) = kept[n];
}
NATIVE(0xB89389, change_player_on_map, RTL, 0) { change_player_on_map(); }

/* $B89371: a contest begins: both have the same */
void begin_contest(void)
{
    keep_player();
    TwoPlayerTurn ^= 1;
    keep_player();
    TwoPlayerTurn ^= 1;
    link_first_place();
}
NATIVE(0xB89371, begin_contest, RTL, 0) { begin_contest(); }

/* ---- the ways of the map ---- */
/* $B89B17 */
static void close_ways(void)
{
    for (u16 a = 0xFAFC; a != 0x0000; a += 2) W16(a) = 0;                   /* up to the end of the bank */
    for (u16 n = 0; n < 0x100; n++) W8(SEEN_AT + n) = n;
    W16(0xFBE7) = 1;
    for (u16 a = 0xFBEA; a <= 0xFBEE; a += 2) W16(a) = 0x0303;              /* places $EE-$F3 Cranky, $F4-$F9 Funky, $FA-$FF Candy */
    for (u16 a = 0xFBF0; a <= 0xFBF4; a += 2) W16(a) = 0x0505;
    for (u16 a = 0xFBF6; a <= 0xFBFA; a += 2) W16(a) = 0x0404;
    W8(0xFFAC) = 0xEC;
    W8(0xFFC0) = 0x14;
    W8(0xFC50) = 0xF0;
    W8(0xFFD4) = 0x42;
    W8(0xFD08) = 0xF5;
}
/* $B89B0D: and no level is finished */
void forget_ways(void)
{
    for (u16 n = 0; n < 0x100; n++) W8(LEVEL_MARKS_AT + n) = 0;
    close_ways();
}
NATIVE(0xB89B0D, forget_ways, RTL, 0) { forget_ways(); }

/* $B89911: from the marks of the levels. The list: a level, and the two places between which the way is open when it is finished; 0 ends it */
void open_ways(void)
{
    enum { WAYS = 0xB89986 };
    close_ways();
    for (u32 way = WAYS; rom8(way); way += 3)
        if (W8(LEVEL_MARKS_AT + rom8(way)) & 1) link_places(rom8(way + 2), rom8(way + 1));
    for (u16 level = 0xFF; level > 0; level--) {
        u8 mark = W8(LEVEL_MARKS_AT + level);
        if (mark & 1) W8(0xFAFC + level) |= mark & 0x80 ? 2 : 1;
    }
    for (u16 a = 0xFBFC; a <= 0xFC02; a += 2) W16(a) = 0;
    link_places(0x01, 0xEC);
}
NATIVE(0xB89911, open_ways, RTL, 0) { open_ways(); }

/* ---- numbers ---- */
enum { MARKS_TO_GET = 0xBCC2B8 /* a byte for each level: how many of the bits 0-6 of its mark there are to get; 101 together */ };
static u16 marks_of(u16 level) { u16 count = 0; for (int bit = 0; bit < 7; bit++) count += W8(LEVEL_MARKS_AT + level) >> bit & 1; return count; }
/* $B89A38: how much of the game is done; the most is 101 */
void count_done(void)
{
    DoneInAll = DoneNow = 0;
    for (u16 level = 0; level < 0x100; level++) {
        if (rom8(MARKS_TO_GET + level) == 0) continue;
        DoneInAll += rom8(MARKS_TO_GET + level);
        DoneNow += W16(0x50) = marks_of(level);
    }
}
NATIVE(0xB89A38, count_done, RTL, 0) { count_done(); }

/* $B89E74: nothing left to get in this level */
bool level_is_complete(u16 level)
{
    W16(0x76) = level_of_room(level);
    ASSUME(W16(0x76) < 0x100);
    W16(0x78) = marks_of(W16(0x76));
    u8 to_get = rom8(MARKS_TO_GET + W16(0x76));
    return to_get != 0 && to_get == W16(0x78);
}
NATIVE(0xB89E74, level_is_complete, RTS, C) { cpu.c = level_is_complete(cpu.a); }

/* $B89A81: BananasOwned, for the counter: ones first */
void count_banana_digits(void)
{
    reg16(0x4204, BananasOwned);
    reg8(0x4206, 100);
    W8(0x052D) = regr8(0x4214);
    reg16(0x4204, regr16(0x4216));
    reg8(0x4206, 10);
    W8(0x052C) = regr8(0x4214);
    W8(0x052B) = regr8(0x4216);
}
NATIVE(0xB89A81, count_banana_digits, RTL, 0) { count_banana_digits(); }

/* ---- the language: four words in the battery's memory, the name of the language. Nothing in this version writes another one than the player's choice ---- */
enum { LANGUAGE_NAMES = 0xB8930D /* ENGLISH, GERMAN, FRENCH, JAPANESE, 8 letters each */, KEPT_LANGUAGE = 0xB06000 };
/* $B892E2 */
void keep_language(void)
{
    ASSUME(Language <= 6 && Language % 2 == 0);
    for (int n = 0; n < 8; n++) bus_write(KEPT_LANGUAGE + n, rom8(LANGUAGE_NAMES + 4 * Language + n));
}
NATIVE(0xB892E2, keep_language, RTL, 0) { keep_language(); }
/* $B8932D: the first three only. A slip of the original: names are told apart by their first two letters, a wrong rest means ENGLISH at once */
void find_language(void)
{
    Language = 0;
    for (u16 name = 0; name < 3; name++) {
        u32 at = LANGUAGE_NAMES + 8 * name;
        if (mem16(KEPT_LANGUAGE) != rom16(at)) continue;
        for (int n = 2; n < 8; n += 2) if (mem16(KEPT_LANGUAGE + n) != rom16(at + n)) return;
        Language = 2 * name;
        return;
    }
}
NATIVE(0xB8932D, find_language, RTL, 0) { find_language(); }

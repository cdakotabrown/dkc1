/* Donkey Kong Country (USA, version 1.2): what the shared front end asks about this game (game_port.h). Addresses are of work RAM, bank $7E;
 * where each comes from is said beside it (docs/kernel.md, docs/screens.md, docs/levelrun.md, cfg/ram.d). Nothing here writes to the console's
 * memory except game_test_level(), which only a test's switch calls. */
#include <stdio.h>
#include <string.h>
#include "snes.h"
#include "game_port.h"

#define WORD(a) (snes.wram[a] | snes.wram[(a) + 1] << 8)

/* ---- the ROM ---- */
void game_rom_trouble(const uint8_t *p, const char *name, char *text, size_t room)
{
    if (memcmp(p + 0xFFC0, "DONKEY KONG COUNTRY  ", 21))
        snprintf(text, room, "%s has the right size but is another game.", name);
    else if (p[0xFFD9] != 1 || p[0xFFDB] != 2)
        snprintf(text, room, "%s is another edition of the game (%s, version 1.%d). I need the American one, version 1.2.", name, p[0xFFD9] == 1 ? "American" : p[0xFFD9] == 0 ? "Japanese" : "not American", p[0xFFDB]);
    else snprintf(text, room, "%s is the right game, but some bytes of it were changed. I need an unchanged copy (SHA-1 %.8s...).", name, GAME_ROM_SHA1);
}

/* ---- where the game is ----
 * The game has no loop outside the NMI: $1C (FrameRoutine) holds what each frame runs (docs/kernel.md), and a checkpoint is the `wai` at
 * that routine's end, so $1C names the screen (docs/screens.md, "Flow"; all in bank $80):
 *   $80A9 LevelFrame: a level, a room, a boss. $0508 (StepRoutine) is the present step of its list: $9723 RunLevel while it is played,
 *         other steps while it begins or ends.
 *   $E677 the map; $EE54 Cranky, $F592 Funky, $F0F3 Candy; $F848 the choice of game, which is also where Candy saves: then the game
 *         holds flag $0020 in $057D (docs/screens.md, "What the map and the shops tell each other").
 *   everything else: logos, intro, titles, choice of players, game over, the warnings: no game is being played.
 * This game's demonstration shows no level. */
enum { FRAME = 0x001C, STEP = 0x0508, LEVEL = 0x003E, BRIGHTNESS = 0x051A, MODE = 0x0042, TURN = 0x0044, MAP_FLAGS = 0x057D,
       LEVEL_FRAME = 0x80A9, RUN_LEVEL = 0x9723, MAP = 0xE677, CRANKY = 0xEE54, FUNKY = 0xF592, CANDY = 0xF0F3, CHOICE = 0xF848 };
int game_where(void)
{
    int frame = WORD(FRAME);
    if (frame == LEVEL_FRAME) return WORD(STEP) == RUN_LEVEL ? WHERE_LEVEL : WHERE_BETWEEN;
    if (frame == MAP || frame == CRANKY || frame == FUNKY || frame == CANDY) return WHERE_MAP;
    if (frame == CHOICE && WORD(MAP_FLAGS) & 0x0020) return WHERE_MAP;
    return WHERE_NO_GAME;
}
/* The front end asks only at the first checkpoint in a level after the map or a screen without a game: rooms and bonus rooms are loaded
 * from inside a level, without either. So every level it asks about is one that was entered. */
bool game_level_starts(void) { return true; }
bool game_picture_bright(void) { return snes.wram[BRIGHTNESS] == 0x0F; }       /* $051A, for INIDISP (docs/kernel.md, "Brightness") */
int game_level_id(void) { return WORD(LEVEL) | (WORD(MODE) == 2 ? WORD(TURN) & 1 : 0) << 16; }      /* $42 = 2: two players in turns, $44 whose turn (docs/screens.md) */

/* ---- rumble ----
 * Looked at after each frame of logic; an event is a change against the frame before. Objects are offsets into arrays of words (docs/objects.md);
 * 2 and 4 are the two Kongs, and arrays that belong to a Kong are indexed by that less 2 (docs/player.md, table of the states; c/player_event.c):
 *   life lost     state $0B, $3B (fell out), $4B (in water), or already at the hit: state $11 with animation $10 (die_alone)
 *   Kong lost     state $0D, in water $3A
 *   thrown back   state $0F
 *   animal lost   what the Kong rides ($0512) becomes 0 and it begins to blink ($16D1 is set to $60) in one frame: lose_animal; getting off does not blink
 *   boss hit      an object of type $70 (docs/enemies2.md): beaver (states 5, 6) animation $195, bee (8) stage 3, bird (9) stage 7 or 9, king ($B) stage 5.
 *                 The drum (7) cannot be hit
 *   barrel        from state $29 or $47 (inside) to $28, $2A, $48, $49 (shot)
 *   ground shakes $1B0B, how far, is set anew ($1B0D: up or down); from then on it only gets smaller (c/levelrun_camera.c), so more than before is a new one
 *   hard landing  the played Kong stands (bit 0 of $12A5) at least 176 pixels below the highest point since it last stood or rose. 176 is chosen, as in ../dkc2 */
enum { OBJ_Y = 0x0BC1, OBJ_TYPE = 0x0D45, OBJ_SPEED_Y = 0x0EF1, OBJ_STATE = 0x1029, OBJ_ANIM = 0x10D1, OBJ_TOUCHES = 0x12A5, OBJ_STAGE = 0x152D, OBJECTS_END = 0x34,
       KONG_ANIMAL = 0x0512, KONG_ANIM = 0x16AD, KONG_BLINKS = 0x16D1, ACTIVE_KONG = 0x056F, LOOK = 0x0032, SHAKE_SIZE = 0x1B0B, BOSS = 0x70, LOOK_WATER = 3, HARD = 176 };
typedef struct { bool dying, lost, back, inside, shot; int animal, blinks; } KongSeen;
static KongSeen kong_seen(int k)
{
    int s = WORD(OBJ_STATE + 2 + k);
    return (KongSeen){ s == 0x0B || s == 0x3B || s == 0x4B || (s == 0x11 && WORD(KONG_ANIM + k) == 0x10), s == 0x0D || s == 0x3A, s == 0x0F, s == 0x29 || s == 0x47,
                       s == 0x28 || s == 0x2A || s == 0x48 || s == 0x49, WORD(KONG_ANIMAL + k), WORD(KONG_BLINKS + k) };
}
static bool boss_is_hit(int o)
{
    int stage = WORD(OBJ_STAGE + o);
    if (WORD(OBJ_TYPE + o) != BOSS) return false;
    switch (WORD(OBJ_STATE + o)) {
    case 5: case 6: return WORD(OBJ_ANIM + o) == 0x195;
    case 8: return stage == 3;
    case 9: return stage == 7 || stage == 9;
    case 0xB: return stage == 5;
    }
    return false;
}
bool game_rumble(const char **what, int *strength, int *ms, int *players)
{
    static KongSeen before[2];
    static uint32_t hit_before;                           /* a bit for each object */
    static int shake_before, active_before, top;
    static uint64_t frame;
    static bool known;
    bool going_on = known && snes.frame > frame && snes.frame - frame < 60;      /* not after a state, a retry, a rewind */
    frame = snes.frame;
    *what = NULL;
    if (game_where() != WHERE_LEVEL) { known = false; return false; }

    int k = WORD(ACTIVE_KONG) == 2 ? 2 : 0, o = k + 2, y = (int16_t)WORD(OBJ_Y + o), shake = WORD(SHAKE_SIZE);
    bool ground = WORD(OBJ_TOUCHES + o) & 1;
    KongSeen now[2] = { kong_seen(0), kong_seen(2) };
    uint32_t hit = 0;
    for (int i = 6; i < OBJECTS_END; i += 2) if (boss_is_hit(i)) hit |= 1u << i / 2;
    if (!going_on || active_before != k) top = y;
    if (going_on) {                                       /* the strongest comes last */
        #define FELT(name, how, long) (*what = (name), *strength = (how), *ms = (long))
        #define NEW(m) ((now[0].m || now[1].m) && !before[0].m && !before[1].m)
        if (ground && active_before == k && top - y >= HARD && WORD(LOOK) != LOOK_WATER) FELT("hard landing", 35, 100);
        if (shake > shake_before && shake >= 0x200) FELT("ground shakes", shake >= 0x800 ? 60 : shake >= 0x400 ? 45 : 30, 150);
        for (int i = 0; i < 2; i++) if (now[i].shot && before[i].inside) FELT("barrel", 45, 120);
        if (hit & ~hit_before) FELT("boss hit", 50, 150);
        for (int i = 0; i < 2; i++) if (before[i].animal && !now[i].animal && now[i].blinks > before[i].blinks + 0x40) FELT("animal lost", 60, 220);
        if (NEW(back)) FELT("thrown back", 60, 220);
        if (NEW(lost)) FELT("Kong lost", 70, 300);
        if (NEW(dying)) FELT("life lost", 100, 500);
        #undef NEW
        #undef FELT
    }
    if (ground || (int16_t)WORD(OBJ_SPEED_Y + o) >= 0 || y > top) top = y;
    known = true;
    before[0] = now[0]; before[1] = now[1]; hit_before = hit; shake_before = shake; active_before = k;
    *players = WORD(MODE) == 1 ? 3 : WORD(MODE) == 2 ? 1 << (WORD(TURN) & 1) : 1;                    /* a team: both feel it; in turns: whose turn it is */
    return *what != NULL;
}

/* ---- for tests ----
 * At $8082AF the number of the level to load is final (docs/kernel.md, "Loading a level"): hook_mode_change() is called there. A new game
 * loads level $16; that one is replaced, each time it comes. */
void game_test_level(int level)
{
    if (WORD(LEVEL) != 0x16) return;
    snes.wram[LEVEL] = level & 0xFF; snes.wram[LEVEL + 1] = level >> 8 & 0xFF;
}

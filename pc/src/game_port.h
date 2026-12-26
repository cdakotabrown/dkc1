/* What the shared files of pc/src have to know about the game they run: its names, its ROM, the few places of its memory that the front end,
 * early.c and savestate.c look at, and which of the features that need to know the game it has. The shared files are the same in every project
 * of this runtime (docs/FROM_DKC2.md); this header and the files named game_*.c are the game's own. Nothing here runs in parity mode
 * except the names: every function is called by the window program or by a test's switch only, and none writes to the console's memory
 * but game_test_level(), which a test asks for. */
#ifndef GAME_PORT_H
#define GAME_PORT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ---- names ---- */
#define GAME_NAME        "Donkey Kong Country"          /* the window's title, the menu's head, the dialogs */
#define GAME_FILE        "dkc1"                         /* the program, dkc1.ini, dkc1.srm, dkc1.sfc, screenshots/dkc1-0001.png, the system's folder */
#define GAME_ENV(name)   "DKC1_" name                   /* the switches of the tests: getenv(GAME_ENV("LOG")) */
#define GAME_MAGIC       0x31434B44u                    /* "DKC1": the machine as bytes (savestate.c) */
#define GAME_STATE_MAGIC "DKC1 state\r\n"               /* 12 bytes: the head of a state's file (ui_states.c) */
#define GAME_ABOUT       "Donkey Kong Country came out for the Super NES in 1994, by Rare and Nintendo."
#define GAME_EDITION     "(USA, version 1.2)"           /* the ROM the start screen asks for */

/* ---- what this game has of the features that must know the game. 0: "not in this game yet": no setting, no key, no line in the menu or the ini file ---- */
#define GAME_ASSETS  1          /* the first start takes the data out of the ROM (assets*.c, game_assets.c); 0: a copy of the ROM is kept in the player's folder */
#define GAME_WIDE    0          /* the wide view (video_wide*.c) */
#define GAME_RETRY   1          /* the level's start again with one key (ui_play.c) */
#define GAME_RUMBLE  1          /* a controller that shakes (ui_play.c, game_rumble) */
#define GAME_RUMBLE_TEXT "The controller shakes when a Kong is hit or lost, a barrel shoots, a boss is hit, the ground shakes, and after a long fall."
#define GAME_VOLUMES 1          /* music and effects apart (apu_glue.c, the sound driver's flags) */

/* ---- the ROM ---- */
enum { GAME_ROM_SIZE = 0x400000 };
#define GAME_ROM_SHA1 "cd606e77ab2034438e06891cd2d067dad69b4d1a"
/* A file of the ROM's size with another sum: the sentence that tells the player what it is instead */
void game_rom_trouble(const uint8_t *image, const char *name, char *text, size_t room);

/* ---- memory the tests' lines print (work RAM, bank $7E) ---- */
enum {
    GAME_AT_LEVEL = 0x003E,             /* the number of the level or room */
    GAME_AT_HELD_1 = 0x0500, GAME_AT_HELD_2 = 0x0502, GAME_AT_NEW_2 = 0x0506,      /* the pads as the game keeps them */
    GAME_AT_FRAME = 0x001C,             /* what the game runs in each frame */
    GAME_SPC_EFFECT_FLAGS = 0x01A0,     /* sound CPU: one byte for each voice, nonzero = an effect has it (`Taken`, docs/sound.md, "Two volumes"). 0 = not known (GAME_VOLUMES) */
};

/* ---- where the game is, at a checkpoint (the end of a frame's logic). Read only ---- */
enum { WHERE_NO_GAME, WHERE_LEVEL, WHERE_MAP, WHERE_BETWEEN };       /* logos, title, demonstration, ending: no game. Between: it loads */
int game_where(void);
bool game_level_starts(void);           /* in WHERE_LEVEL: this is a level one came to from the map, and its frame runs: its start is worth keeping */
bool game_picture_bright(void);         /* the picture has come out of the dark */
int game_level_id(void);                /* which level, and in a game for two in turns whose turn it is: the same number = the same level again */

/* ---- for tests: the game is about to load a level; `level` instead (GAME_ENV("LEVEL")). Called from hook_mode_change() each time ---- */
void game_test_level(int level);

/* ---- rumble: what happened in this frame of a level that a hand should feel. false: nothing. players: bit 0 player 1, bit 1 player 2 ---- */
bool game_rumble(const char **what, int *strength, int *ms, int *players);
#endif

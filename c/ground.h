/* The ground, the map of blocks, effects of the scenery, bananas, saved games: banks $81 and $B8. docs/ground.md */
#ifndef GROUND_H
#define GROUND_H
#include "game.h"
#include "loader.h"
#include "objects.h"

/* ---- memory (cfg/ram.d/ground.txt) ---- */
#define MapAddress      W16(0x00D3)     /* the level's map of blocks; its bank is MapBank */
#define MapBank         W8(0x00D5)
#define BlocksBank      W8(0x00D6)      /* maps in rows: where the blocks' tiles are; the others have them in MapBank */
#define ShapesAddress   W16(0x00D7)     /* two bytes for each block: the shape of its left and of its right half */
#define ShapesBank      W8(0x00D9)
#define BlockCount      W16(0x00DB)     /* blocks from this number on have no shape: nobody stands on them */
#define TerrainRoutine  W16(0x1B0F)     /* what $81800A jumps to */
#define BlocksAddress   W16(0x1B11)     /* 32 bytes for each block: 4 rows of 4 tiles */
#define MapVram         W16(0x1B13)     /* where the picture chip has the map */
#define GroundShape     W16(0x009C)     /* of the last question: bits 0-2 slope, 5 wall, 6 and 7 as in the shape */
#define FirstShape      W16(0x009E)     /* the shape at the place itself, before the search went up or down */
#define MapLayer        W16(0x08A1)     /* 0, or $C0 while the second layer is worked on: distance of its buffers */
#define ColumnSent      W16(0x08A3)     /* CameraX & $FFF8 of the last column sent */
#define RowSent         W16(0x08A7)
#define ROW_BUFFER      0x08AD          /* 64 tiles; the second layer's $C0 further */
#define COLUMN_BUFFER   0x092D          /* 32 tiles; the second layer's $C0 further */
#define CamStepX        W16(0x0A75)     /* also in c/levelrun.h */
#define CamStepY        W16(0x1A5B)
#define FrameCount      W16(0x0028)
#define CamLeftmost     W16(0x1B23)

/* c/ground.c */
u16  ground_below(u16 x, u16 object);           /* $818003: height of the ground at x, seen from the object's height; NO_GROUND: none. Also GroundShape */
u16  ground_below_object(u16 object);           /* $818000 */
void assume_level_map(void);                    /* for the checks: the map is one of the 14 of $818C66 */
#define NO_GROUND       0xFFC0
#define ABOVE_THE_MAP   0x0800                  /* the column is full up to the top */

/* c/ground_map.c: columns and rows of tiles at the edge that the camera comes to */
void choose_level_map(u16 map);                 /* $818C66: 0-13 */
void fetch_map_column(void);                    /* $818705: into COLUMN_BUFFER */
void fetch_map_row(void);                       /* $81890E: into ROW_BUFFER */
void fetch_map(void);                           /* $818B60: both */
void fetch_map_both_layers(void);               /* $818B6B: the second layer's map lies $4B00 behind the first one's */
void fetch_wide_map(void);                      /* $818CE7: maps that are stored in rows: water, ice cave, the game's map */
void fetch_wide_map_row(void);                  /* $818CEF */
void fetch_wide_map_column(void);               /* $818DFA */
void send_map_column(void);                     /* $81883F: to MapVram */
void send_map_row(void);                        /* $818A6F */
void send_map_column_2(void);                   /* $8188A8: the second layer, always at $7800 */
void send_map_row_2(void);                      /* $818AE9 */
void send_queued_tiles(void);                   /* $818CB0: UPLOAD_QUEUE */

/* ---- effects of the scenery; each uses these words in its own way (also in c/levelrun.h) ---- */
#define EffectNow       W16(0x1DF1)
#define EffectWanted    W16(0x1DF3)
#define Effect1         W16(0x1DF5)
#define Effect2         W16(0x1DF7)
#define Effect3         W16(0x1DF9)
#define Effect4         W16(0x1DFB)
#define DarkWanted      W16(0x1DFD)
#define DarkNow         W16(0x1DFF)
#define ColoursReady    W16(0x1E01)
#define ColoursUsed     W16(0x00CF)     /* jungle: offset of the first colour that is the sky's */

/* c/ground_colours.c */
void follow_weather(void);                      /* $818F0E: EffectNow goes to EffectWanted: snow, rain, night */
void jungle_colours_to_palette(void);           /* $81CF9F */
void jungle_colours_to_sky(void);               /* $81CFDF */
void begin_night(void);                         /* $81D06A */
void sprite_colours_negative(void);             /* $8198B9: all colours of sprites into SPRITE_COLOURS, in the light of the level */
void sprite_colours_evening(void);              /* $8198D8 */
void sprite_colours_dim(void);                 /* $81992F */
void sprite_colours_dark(void);                 /* $819A07 */
void sprite_colours_mist(void);                 /* $819A72 */

/* c/ground_effects.c */
void place_fire_light(void);                    /* $819370: the window that lets the cone of light through */
void begin_water(void);                         /* $8197DD */
void run_water(void);                           /* $819489 */
void begin_light(void);                         /* $819AF2 */
void begin_mist(void);                          /* $81CBE1 */
void run_sparks(void);                          /* $81CDED: ice cave */
void set_zoom(void);                            /* $81CC34: mode 7, title */

/* ---- bananas, bubbles, counters ---- */
#define BananaTime      W16(0x052F)     /* frames that the number of bananas stays in the picture */
#define BananaPalette   W16(0x0531)
#define Lives           W16(0x0575)
#define LivesShown      W16(0x0577)     /* goes to the real number, Lives, while the counter is seen */
#define BubbleTile      W16(0x1E23)     /* sprite tile and attributes of the smallest bubble; 0: no bubbles in this level */
#define LifeCounter     W16(0x1E25)     /* the object that shows the lives; negative: asked for */
#define Extra27         W16(0x1E27)     /* object of bank $B6 whose picture is shown 1 to 3 times at places of the screen */
#define Extra2D         W16(0x1E2D)     /* the same for a pair of objects */

/* c/ground_bananas.c */
void begin_bananas(void);                       /* $B8B6AC: the level's groups to $7EC000 */
void run_bananas(void);                         /* $B8B62F: once per frame: draws them, takes the ones that the Kong touches */

/* c/ground_sprites.c */
void run_bubbles(void);                         /* $B8865F */
void blow_bubbles(u16 at);                      /* $B88733: from CurObject; x in the low byte, y in the high one */
void draw_life_counter(void);                   /* $B8883B */
void draw_extras(void);                         /* $B8B655 */
void sort_by_layer(void);                       /* $B88477 */

/* c/ground_zones.c: the camera of levels that go up and down */
void find_zone(void);                           /* $B8A909: at the start and after a jump to another place */
void keep_goal_in_zone(void);                   /* $B8A975 */
void change_camera_speed(void);                 /* $B88000: to the left and right */

/* ---- the game that is played ---- */
#define PlayFrames      W16(0x0046)     /* 0-3599, then a minute more ($8080D0); not while the game stands still */
#define PlayMinutes     W16(0x0048)     /* up to 5999 */
#define Language        W16(0x0567)     /* 0 English, 2 German, 4 French */
#define CodesEntered    W16(0x056B)
#define BananasShown    W16(0x0529)     /* goes to BananasOwned; its digits are at $052B, ones first */
#define BananasOwned    W16(0x057B)
#define GameChosen      W16(0x0581)     /* 0-2 */
#define LEVEL_MARKS_AT  0x0583          /* a byte for each level: bit 0 finished, bits 1-6 its bonus rooms, bit 7 finished by the second Kong */
#define HiddenThings    W16(0x0683)     /* how many $B88296 has given away as nothing: the eighth is something else */
#define DoneInAll       W16(0x004C)     /* results of count_done() */
#define DoneNow         W16(0x004E)

/* c/ground_level.c */
void clear_memory(void);                        /* $B88391 */
void clear_effects(void);                       /* $B88263 */
void begin_new_game(void);                            /* $B883B8 */
void reload_kong_colours(void);                 /* $B881FE */
void second_kong_enters(void);                   /* $B8835B */
void place_new_at_start(void);                      /* $B88425: NewObject */
void restore_types(void);                       /* $B8840C */
void go_on_from_level(void);                          /* $B884B6: the picture is dark. To the map, or to Cranky: does not come back */
void restart_game(void);                         /* $B8974B: does not come back */
void defeat_what_it_touches(u16 who);        /* $B88131: the slap on the ground */
u16  what_is_hidden(u16 twice);                 /* $B88296 */
void set_light_switch(void);                    /* $B89ACE */
void find_middle(void);                         /* $B898CA: of two boxes: $1B07, $1B09 */
void find_middle_y(void);                       /* $B8990D */

/* c/ground_save.c */
bool read_save(u16 game);                       /* $B895A2: is it good? Then it is at $7F2089 */
bool read_save_slot(u16 slot);                  /* $B895A3: game * 2 + player */
void continue_game(u16 game);                   /* $B895E8 */
void reload_game(u16 game);                     /* $B89590 */
void save_game(u16 game);                       /* $B8966F */
void save_chosen_game(void);                    /* $B89766 */
void erase_game(u16 game);                      /* $B89784 */
void begin_contest(void);                       /* $B89371 */
void keep_player(void);                         /* $B89431 */
void change_player(void);                       /* $B893B6: only in a contest */
void change_player_on_map(void);                /* $B89389 */
void forget_ways(void);                         /* $B89B0D */
void open_ways(void);                           /* $B89911 */
void count_done(void);                          /* $B89A38 */
void count_banana_digits(void);                 /* $B89A81 */
void keep_language(void);                       /* $B892E2 */
void find_language(void);                       /* $B8932D */
bool level_is_complete(u16 level);              /* $B89E74: nothing left to get */

/* c/ground_names.c */
void show_place_name(void);                     /* $B8A02A: on the map */
u16  show_hex_number(u16 number, u16 place, u16 at);        /* $B89F9A: the makers' */

/* c/ground_cast.c: the parade of the cast, level $5E */
void begin_parade(void);                        /* $81D302: a level with it begins (the loader) */
void show_cast_name(void);                      /* $81D30C: once per frame */
void show_false_credits(void);                  /* $81D311: once per frame in the last fight */
#define NameShown       W16(0x136B5)    /* the parade: address of the name's text in bank $81, 0 = none. The last fight: its false credits, 1 = begin (set by its boss),
                                         * 2 = they run, 0 = over (show_false_credits clears it) */
bool start_cast_script(u16 script);             /* $81D8CB: CurObject. True: a routine named by the script ended the step (never in the parade) */
void start_script_of_new(u16 script);           /* $81D8BA: NewObject */
bool step_cast_script(void);                    /* $81D8E4; true as above */
#endif

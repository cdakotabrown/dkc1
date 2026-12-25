/* The screens outside the levels: logos, title, choice of game, map, the Kongs' relatives. c/screens.c, c/screens_draw.c. docs/screens.md */
#ifndef SCREENS_H
#define SCREENS_H
#include "game.h"
#define MapFlags     W16(0x057D)        /* what the map and the houses tell each other: docs/screens.md */

void clear_tile_map(u16 vram);          /* $80C226: 1024 tiles */
void prepare_oam_dma(void);             /* $80CC47: channel 0 */
void reset_players(void);              /* $80BA43 */
void upload_common_sounds_once(void);   /* $80C27B */
void turn_picture_over(void);           /* $80DB38 */
void run_wave_in(void);                 /* $80DC47 */
void run_wave_out(void);                /* $80DCB7 */
void move_y_to(u16 actor);              /* $80D036 */
void move_x_to(u16 actor);              /* $80D0D4 */
void draw_saved_game(u16 game);         /* $80FC8D: 0-2; the VRAM address of its line in $6C */
bool find_free_actor(u16 *actor);       /* $80E65B */
void clear_text_lines(u16 vram);        /* $80E8C1 */
void draw_text(u16 text, u16 vram);     /* $80E8E6: a text of bank $D2 */
void set_up_house(void);                /* $80EDEF */
void place_kongs(void);                 /* $80ED7E */
void draw_mode7_map(u16 data, u16 bank); /* $80C0D7; the number of tiles in $4C */
void step_random(void);                 /* $80C25B, the same code as $BFFA96: $38-$3B */
#endif

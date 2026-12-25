/* c/kernel.c: what every area may call. docs/kernel.md */
#ifndef KERNEL_H
#define KERNEL_H
#include "game.h"
void start_step_list(u16 list);         /* $8081C7 */
void next_step(void);                   /* $8081CF */
void run_fade(void);                    /* $80AF85 */
void hide_unused_sprites(void);         /* $80A211 */
void read_pads(void);                   /* $80A265 */
void read_pads_screens(void);           /* $80C180 */
void stop_interrupts(void);             /* $8081F3 */
void screen_off(void);                  /* $80C904 */
void reset_registers(void);             /* $80A8B7 */
#endif

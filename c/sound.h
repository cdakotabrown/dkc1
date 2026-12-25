/* c/sound.c: what the main processor says to the sound CPU. docs/sound.md */
#ifndef SOUND_H
#define SOUND_H
#include "game.h"
void upload_sound_loader(void);                 /* $8AB0ED: once, after the start of the console */
void upload_sound_driver(void);                 /* $8AB133 */
void upload_common_samples(void);               /* $8AB3F6: the samples that stay */
void upload_song_samples(u16 song);             /* $8AB414: behind them, the ones of a song */
void upload_song(u16 song);                     /* $8AB1CB: tune and effects, then the driver starts; silent until SOUND_START */
void send_sound_command(u8 command, u8 value);  /* $8AB1AF */
enum {
    SOUND_START = 0xFE,                         /* the tune begins */
    SOUND_STOP  = 0xFF,                         /* silence; the sound CPU goes back to its loader and takes blocks again */
};
#endif

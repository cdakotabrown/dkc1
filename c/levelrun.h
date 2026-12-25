/* A level's frame: loading, the start, the camera, what is sent in the vblank, effects by colour, sprites. docs/levelrun.md */
#ifndef LEVELRUN_H
#define LEVELRUN_H
#include "game.h"
#include "kernel.h"
#include "loader.h"
#include "objects.h"
#include "ground.h"
#include "things.h"

/* ---- memory (cfg/ram.d/levelrun.txt) ---- */
#define PictureCount    W16(0x002A)     /* goes on in the pause */
#define LevelOnMap      W16(0x0040)     /* the level that a room belongs to; where to go next */
#define SwayX           W16(0x00DD)     /* place of the lamp or light that moves by itself */
#define SwayY           W16(0x00DF)
#define ANIMAL_OF(k)    W16(0x0512 + (k) - 2)   /* object that the Kong rides; 1, 2 = shall get one; 0 = none */
#define AnimalKind      W16(0x0516)     /* 9-12 */
#define KongLetters     W16(0x057F)     /* bits 0-3 found; the same in the high byte: shown */
/* the camera; 4-byte numbers in 1/256 pixel */
#define CamYPlace       0x1A4B
#define CamYGoal        0x1A4F
#define CamYWay         0x1A53
#define CamYSpeed       0x1A57
#define CamXGoal        0x1A5D
#define CamXPlace       0x1A61
#define CamXSpeed       0x1A65
#define CamXFraction    W16(0x0889)     /* below CameraX; the high byte counts */
#define CamYFraction    W16(0x0897)
#define CamAhead        W16(0x1A69)     /* added to the goal */
#define CamLeftmost     W16(0x1B23)
#define CamRightmost    W16(0x1B25)
#define KongDepth       W16(0x1AF3)     /* the Kong's place below the top of the map */
#define ShakeNow        W16(0x1AF5)     /* added to the camera once */
#define ShakeForLayer   W16(0x1AF7)     /* the same for the ship's sky and sea, which take it themselves */
#define ShakeSize       W16(0x1B0B)     /* pixels; halves until it is 0 */
#define ShakeTurn       W16(0x1B0D)     /* 0 or $FFFF: down or up */
/* effects; each scenery uses these words in its own way */

u32 get32(u16 at);
void put32(u16 at, u32 v);
u16 triangle(u16 t);                    /* 0 up to 63 and down again, 128 steps */
#define WAVE(t)         rom8(0x808BBC + triangle(t))    /* 0-127: a quarter of a sine there and back */

#ifndef CollectedLevel
#define CollectedLevel  W16(0x0537)     /* the level whose things were kept while a room was played */
#endif

/* c/levelrun_camera.c */
u16  which_kong(void);                 /* $809BAE: the object that is played, 2 or 4 */
void run_camera(void);                  /* $809BFA */
void start_camera(void);                /* $809E2C: at once where it belongs, and the picture drawn */

/* c/levelrun_sprites.c */
void draw_sprites(void);                /* $80A15E: everything into the sprite buffer */
void draw_ropes(void);                  /* $80A7C8 */

/* c/levelrun_light.c */
void run_weather(void);                 /* $80B01F */
void fade_and_weather(void);            /* $80AFC8 */
/* the snow's colours: other goals; follow_weather() goes there. They leave the data bank at $80, as the original does */
void turn_grey(void);                   /* $80A9ED */
void turn_white(void);                  /* $80AB07 */
void turn_dark_grey(void);              /* $80AB48 */
void turn_dark(void);                   /* $80ABA0 */
void turn_back(void);                   /* $80ABDD */
void turn_storm(void);                  /* $80AC19 */
void run_mist(void);                    /* $80B4E1 */

/* c/levelrun_start.c */
void load_level_parts(void);            /* $808301 */
void assume_queues(void);               /* what waits for the vblank does not come from the stack */
void assume_level_step(void);           /* c/levelrun_frame.c: all that the step of a running level ($809723) relies on at its entry; ASSUMEs only */
#endif

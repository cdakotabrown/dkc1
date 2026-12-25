/* Object types of bank $BF behind the player: barrels, animals, tyres, ropes, platforms, bananas, enemies; and what every object of the game
 * calls from there: the movements by number, moving with the ground, hurting a Kong, sounds, random numbers. docs/things.md */
#ifndef THINGS_H
#define THINGS_H
#include "game.h"
#include "objects.h"

#ifndef IS_OBJECT
#define IS_OBJECT(o) ((o) < 0x34 && (o) % 2 == 0)       /* the offset of one of the 26 objects, also in c/player.h */
#endif

/* ---- c/things_sound.c ---- */
void effect_voice_4(u16 number);        /* $BFFB62, far $BFFB5E */
void effect_voice_5(u16 number);        /* $BFFB75, far $BFFB71 */
void effect_voice_6(u16 number);        /* $BFFB93, far $BFFB8F */
void effect_voice_7(u16 number);        /* $BFFBA6, far $BFFBA2 */
void sound_of_defeat(void);             /* $BFFAEE: what CurObject says when it is defeated */
void count_defeated(void);              /* $BFFAD5: HitsInARow; from the eighth on a life */
void cheer_with(u16 animation);         /* $BFFD8C ($63), $BFFDA6 ($64): the Kong; a second one too */
u16  random_16(void);                   /* $BFFABA, far $BFFAB6: also in $34 */
u8   random_8(void);                    /* $BFFA96, far $BFFA92: another row of numbers, $38-$3B */
void add_bananas(u16 count);            /* $BFD957: BananasOwned, up to 999 */

/* ---- c/things_move.c ---- */
void move_with_ground(void);            /* $BFFBE7: CurObject by its speed; OBJ_TOUCHES, OBJ_GROUND_... */
void move_by_number(u16 number);        /* $BFF1ED: the movements 0-$70, most often with OBJ_STAGE */

/* ---- c/things_touch.c: what CurObject and a Kong do to each other. OtherObject = the Kong ---- */
bool take_defeat(void);                 /* $BFC726, far $BFC722: has something defeated CurObject? Clears OBJ_MESSAGE */
bool strike_kong(void);                   /* $BFC79E, far $BFC7AF: OtherObject; always true */
bool hurt_on_touch(void);               /* $BFC74B, far $BFC747: whatever the Kong does */
bool hurt_unless_beaten(void);          /* $BFC768, far $BFC75C: not one who rolls or comes from above */
bool hurt_unless_beaten_in_box(u16 number);     /* far $BFC760: with a box of its own */
#define FEET_BOX 0xA534                 /* box in bank $BB: 18 pixels wide, from 31 above the feet to 2 below them */
bool hurt_unless_from_barrel(void);     /* $BFC7C3, far $BFC7BF: nor one who rolls */
bool stands_on(void);                   /* $BFDC7A, far $BFDC76: the played Kong, with FEET_BOX */

/* ---- c/things_barrel.c ---- */
void stay_with_owner(void);             /* $BFCD54: OBJ_OWN1 at the distance OBJ_OWN2, OBJ_OWN3 */
bool hit_enemies(u16 box);              /* $BFD32C, far $BFD320: the first object from $06 on that touches this numbered box */
void make_splinters(void);              /* $BFD2FC, far $BFD2F8 */
bool has_landed(void);                  /* $BFD3D0: in this frame */

/* ---- c/things_pickup.c ---- */
bool fly_to_counter(u16 o);             /* $BFD8DB: a banana goes from object o to the number in the corner and counts there; true: there was no room for it */
bool drop_and_land(void);               /* $BFD946: falls, moves with the ground; true: has just landed */
void move_with_riders(void);            /* $BFEB23, far $BFEB1F: move_by_number(OBJ_STAGE), and all that stand on it */
#endif

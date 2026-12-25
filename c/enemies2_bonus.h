/* What the files about bonus rooms and boss rooms share: types $6C to $6E, $70. */
#ifndef ENEMIES2_BONUS_H
#define ENEMIES2_BONUS_H
#include "enemies2_own.h"

#define PictureZone     W16(0x1E0F)             /* here: how far the last fight's false credits are */
#include "ground.h"                             /* NameShown ($7F36B5): the false credits, 1 = begin; c/ground_cast.c shows them and clears it at their end */
enum { ENDS = 1 };                              /* state of type $6C */

void make_reward(void);                         /* c/enemies2_bonus.c */
bool show_prize(u16 o, u16 kind);               /* c/enemies2_prize.c, $B6D496 */
void other_palette(u16 o, u16 palette);         /* $B6D22A */
#endif

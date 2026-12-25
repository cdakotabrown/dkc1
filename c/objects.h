/* What all objects of a level share: their fields, slots, tiles, palettes, animations, making them. docs/objects.md
 * An object is an offset o = 2 * slot: $02 and $04 the two Kongs, $06-$1C most others, $1E-$32 the ones without contact, $34-$72 small ones.
 * C functions are added below as they pass. */
#ifndef OBJECTS_H
#define OBJECTS_H
#include "game.h"

#define CurObject        W16(0x0082)    /* whose turn it is */
#define CurKong          W16(0x0084)    /* 0 or 2 */
#define NewObject        W16(0x0086)    /* being made, 0 none */
#define OtherObject      W16(0x0088)    /* the one that touches CurObject */

/* The address wraps at $FFFF for slots like $FFFE ("none" - 2): with DB = $80-$BE `lda $0B19,x` comes to $0B17 of the next bank, a mirror of the same RAM.
 * (Not so with DB = $BF: $C00B17 is ROM. Nobody has looked whether such a slot occurs there.) */
/* fields that the small objects have, too */
#define OBJ_X(o)        W16((u16)(0x0B19 + (o)))
#define OBJ_Y(o)        W16((u16)(0x0BC1 + (o)))       /* upwards */
#define OBJ_ATTR(o)     W16((u16)(0x0C69 + (o)))       /* as in the picture chip: flips, priority, palette, first tile */
#define OBJ_TYPE(o)     W16((u16)(0x0D45 + (o)))       /* 0 = free */
#define OBJ_STATE(o)    W16((u16)(0x1029 + (o)))
#define OBJ_OWN1(o)     W16((u16)(0x1375 + (o)))       /* each type's own use */
#define OBJ_OWN2(o)     W16((u16)(0x13E9 + (o)))
/* fields of the 25 objects $02-$32 */
#define OBJ_LOADED(o)   W16((u16)(0x0AE5 + (o)))       /* picture whose tiles are in VRAM */
#define OBJ_LAYER(o)    W16((u16)(0x0B8D + (o)))
#define OBJ_GROUND_Y(o) W16((u16)(0x0C35 + (o)))       /* height of the ground below */
#define OBJ_DRAWN(o)    W16((u16)(0x0CDD + (o)))       /* picture shown */
#define OBJ_PICTURE(o)  W16((u16)(0x0D11 + (o)))       /* picture wanted: offset in the table $BBCC9C, 4 for each */
#define OBJ_FRAC_X(o)   W16((u16)(0x0DB9 + (o)))       /* 1/65536 pixel */
#define OBJ_OWNER(o)    W16((u16)(0x0DED + (o)))       /* object it belongs to; some types: a number of their own */
#define OBJ_FRAC_Y(o)   W16((u16)(0x0E21 + (o)))
#define OBJ_KEPT_ATTR(o) W16((u16)(0x0E55 + (o)))      /* OBJ_ATTR as it was, while bit $4000 of OBJ_FLAGS is set */
#define OBJ_SPEED_X(o)  W16((u16)(0x0E89 + (o)))       /* 1/256 pixel a frame */
#define OBJ_OWN7(o)     W16((u16)(0x0EBD + (o)))
#define OBJ_SPEED_Y(o)  W16((u16)(0x0EF1 + (o)))
#define OBJ_WANTED_X(o) W16((u16)(0x0F25 + (o)))       /* the speed goes to this one */
#define OBJ_OWN8(o)     W16((u16)(0x0F59 + (o)))
#define OBJ_WANTED_Y(o) W16((u16)(0x0F8D + (o)))
#define OBJ_LAST_X(o)   W16((u16)(0x0FC1 + (o)))       /* the Kongs: place in the last frame; others: own use */
#define OBJ_LAST_Y(o)   W16((u16)(0x0FF5 + (o)))
#define OBJ_PROOF(o)    W16((u16)(0x109D + (o)))       /* bit 0 against a jump on it, bit 1 against a roll */
#define OBJ_ANIM_NUMBER(o) W16((u16)(0x10D1 + (o)))
#define OBJ_ANIM_TIME(o)  W16((u16)(0x1105 + (o)))     /* left for the picture, 1/256 frame */
#define OBJ_ANIM_SPEED(o) W16((u16)(0x1139 + (o)))     /* taken off each frame, $0100 = normal */
#define OBJ_ANIM_PLACE(o) W16((u16)(0x116D + (o)))     /* place in the script, bank $BE */
#define OBJ_CONTACT(o)  W16((u16)(0x11A1 + (o)))       /* bits: who may touch it */
#define OBJ_SMOOTHING(o) W16((u16)(0x11D5 + (o)))      /* 0-8 */
#define OBJ_GROUND_SHAPE(o) W16((u16)(0x1209 + (o)))
#define OBJ_PUSH_X(o)   W16((u16)(0x123D + (o)))       /* added to OBJ_WANTED_X */
#define OBJ_FLAGS(o)    W16((u16)(0x1271 + (o)))
#define OBJ_TOUCHES(o)  W16((u16)(0x12A5 + (o)))       /* bits 0-3 ground, wall, edge; high byte: the low one of the last frame */
#define OBJ_BONUS_NUMBER(o) W16((u16)(0x12D9 + (o)))
#define OBJ_EACH_FRAME_BANK(o) W16((u16)(0x130D + (o)))        /* routine of the animation for every frame; bank 0: none */
#define OBJ_EACH_FRAME(o) W16((u16)(0x1341 + (o)))
#define OBJ_OWN3(o)     W16((u16)(0x145D + (o)))
#define OBJ_OWN4(o)     W16((u16)(0x1491 + (o)))
#define OBJ_OWN5(o)     W16((u16)(0x14C5 + (o)))
#define OBJ_OWN6(o)     W16((u16)(0x14F9 + (o)))
#define OBJ_STAGE(o)    W16((u16)(0x152D + (o)))       /* state inside the state */
#define OBJ_STEP(o)     W16((u16)(0x1561 + (o)))
#define OBJ_MESSAGE(o)  W16((u16)(0x1595 + (o)))       /* what another one did to it, 0 nothing */
#define OBJ_SENDER(o)   W16((u16)(0x15C9 + (o)))
#define OBJ_LIST_PLACE(o) W16((u16)(0x15FD + (o)))     /* number in the level's list of objects; negative: not from there */
#define OBJ_GROUND_GAP(o) W16((u16)(0x1631 + (o)))     /* OBJ_GROUND_Y - OBJ_Y */
#define OBJ_KEPT_TYPE(o) W16((u16)(0x1665 + (o)))

#define FLIP_X  0x4000                  /* bits of OBJ_ATTR */
#define FLIP_Y  0x8000

#define ObjectsWait      W16(0x1929)
#define ShowOnly         W16(0x0535)
#define TILES_OWNER(lot) W16(0x1A6F + (lot))    /* lot 0, 2 .. $1E: 32 sprite tiles each; 0 = free */
#define PALETTE_QUEUE    0x1A8F                 /* 16 entries: address, bank | first colour << 8 */
#define PaletteQueueWrite W16(0x1AD1)
#define PALETTE_LOADED(place) W16(0x1AD3 + (place))     /* place 0, 2 .. $E: address in bank $BC, 0 = free */
#define PALETTE_USERS(place)  W16(0x1AE3 + (place))
#define A_SLOT(o)        ((o) < 0x74 && (o) % 2 == 0)       /* what CurObject, NewObject and X hold: the offset of a slot */
#define NOT_FROM_LIST    0x8000                 /* OBJ_LIST_PLACE of an object that another one has made */

/* c/objects_slots.c. "New" ones: the result is false when there is none left; the object is in NewObject. Removing always means CurObject. */
u16  use_palette(u16 palette);                  /* $BDF214: address in bank $BC -> bits for OBJ_ATTR */
void change_palette(u16 object, u16 palette);   /* $BDF24F: for all objects with the same palette */
void reload_palette(u16 object, u16 palette);   /* $BDF269: even if it is loaded */
void release_palette(u16 attr);                 /* $BDF2EF */
bool tiles_left(void);                          /* $BDF383 */
bool take_tiles(u16 object);                    /* $BDF35B: false: none left */
void free_tiles(u16 object);                    /* $BDF3A1 */
bool new_object(void);                          /* $BDF3B7: slot $02-$1C */
bool new_quiet_object(void);                    /* $BDF3D8: slot $1E-$32 */
bool new_small_object(void);                    /* $BDF4B8: slot $34-$72 */
bool new_object_with_tiles(void);               /* $BDF408 */
bool new_object_with_many_tiles(u16 lots);      /* $BDF3F5 */
bool new_quiet_object_with_tiles(void);         /* $BDF419 */
void clear_slot(void);                          /* $BDF49D: without tiles and palette */
void remove_object_keep_palette(void);          /* $BDF498 */
void remove_object(void);                       /* $BDF48B */
void remove_object_keep_tiles(void);            /* $BDF4A6 */
void remove_sharing_object(void);               /* $BDF460: tiles only with the last one of its type */
bool out_of_picture(void);                      /* $BDF7AE: 32 pixels around it */
bool far_out_of_picture(void);                  /* $BDF7F6: 128 to the sides */
bool far_beside_picture(void);                  /* $BDF83E: 192 to the sides, any height */
void remove_if_out(void);                       /* $BDF436 */
void remove_if_far_out(void);                   /* $BDF44A */
void remove_if_left_or_above_or_below(void);    /* $BDF42A */
void remove_if_beside_or_below(void);           /* $BDF430 */
void remove_if_flown_out(void);                 /* $BDF874: falling below, rising above */
void clear_slot_if_out(void);                   /* $BDF450 */
void remove_sharing_if_out(void);               /* $BDF45A */
void remove_sharing_if_flown_out(void);         /* $BDF86B */
void collect_if_out(void);                      /* $BDF43C */

/* c/objects_list.c. "Put back": the entry of the level's list may make it again later */
void start_object_list(void);                   /* $BDFDD7: a level begins */
void set_make_range(void);                      /* $BDF8AC: MakeLeft, MakeRight from the camera */
void make_objects(void);                        /* $BDF8C4: once per frame */
bool put_back_if_far(void);                     /* $BDF517: true: put back */
void put_back_if_out(void);                     /* $BDF4F4: 32 pixels around the picture */
void put_back_if_far_out(void);                 /* $BDF503: 128 to the sides */
void put_back_if_long_out(void);                /* $BDF4CF: after OBJ_OWN5 frames outside */
void put_back(void);                            /* $BDF6CB: at once */
void put_back_slot(void);                       /* $BDF6F6: the same without tiles and palette */

/* c/objects_make.c. A slot, and a script of bank $B5 fills it, seen from CurObject. False: no room. Bank and D are $B5 and 0 afterwards. */
bool make_touchable(u16 script);                   /* $B5804C: slot $02-$1C, one lot of tiles */
bool make_large(u16 script);                    /* $B58041: three lots */
bool make_without_tiles(u16 script);            /* $B58000 */
bool make_quiet(u16 script);                    /* $B5802F: slot $1E-$32, only seen */
bool make_quiet_without_tiles(u16 script);      /* $B5801C */
bool make_small(u16 script);                    /* $B58037: slot $34-$72 */
bool set_up_new(u16 script);                    /* $B58052: for a slot that NewObject names already */

/* c/objects_run.c */
void run_objects(void);                         /* $BF8000: every object's routine, once per frame */
void make_room_for_tiles(void);                 /* $BF8151: removes the least important object when no lot is free */

/* c/objects_steps.c */
void set_shaking(u16 strength);                 /* $BE9702: $1B0B, $1B0D; its size counts */

/* c/objects_anim.c. Always CurObject, if nothing else is said. The bank is $BE afterwards, when a new step began. */
void start_animation(u16 number);               /* $BE80AF */
void step_animation(void);                      /* $BE80E1: once per frame */
void step_animation_keep_state(void);           /* $BE80D2 */
void start_animation_of_new(u16 number);        /* $BE802F: NewObject */
void start_animation_from_type_22(u16 number);  /* $BE8044: number + type - $22 */
void start_animation_of_animal(u16 number);     /* $BE8086: number + type - 9 */
void start_animation_of_kong(u16 number);          /* $BE80A4: $68 further for the second Kong */
void start_rider_animation(u16 number);         /* $BE8092: by the animal it sits on */
void start_ridden_animation(u16 number);        /* $BE8054: the animal under CurKong */
void start_simple_animation(u16 number);        /* $BE83F1: small objects */
void step_simple_animation(void);               /* $BE8414 */
bool animation_possible(u16 object);            /* for ASSUMEs before original(): the fields of its animation are as the interpreter leaves them */
void turn_by_clock(void);                       /* $BE8000 */
#endif

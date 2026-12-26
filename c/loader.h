/* The loader: how pictures, colours and tables get to the picture chip, music of a level, sprites. docs/loader.md */
#ifndef LOADER_H
#define LOADER_H
#include "game.h"
#include "objects.h"

/* memory (cfg/ram.d/loader.txt) */
#define LevelLook       W16(0x0032)     /* 0-13: what kind of scenery */
#define UploadLimit     W16(0x003C)     /* no more tiles of sprites are queued in this frame when UploadUsed has reached this */
#define ScreenBottom    W16(0x004A)     /* $0200 or $7000: height that the y of objects is subtracted from */
#define SpriteX         W16(0x0090)
#define SpriteY         W16(0x0092)
#define SoundOn         W16(0x051D)     /* the sound CPU runs its driver (0: it waits in the loader) */
#define SongOfSamples   W16(0x0521)     /* whose samples are loaded; $FFFF = none */
#define SongPlaying     W16(0x0523)
#define CameraX         W16(0x088B)
#define CameraY         W16(0x0895)
#define UploadUsed      W16(0x170D)     /* bytes used in UPLOAD_QUEUE */
#define UPLOAD_QUEUE    0x170F          /* entries of 4 words: bytes, VRAM address, address, bank with $FF00; a bank without bit 15 ends it */
#define HdmaChannels    W8(0x1B04)      /* for $420C, a bit for each channel */
#define FrameMark       W8(0x1B03)
#define RegisterSet     W8(0x1B15)      /* the set that load_registers was asked for last */
#define LevelFlags      W16(0x1E15)     /* $81D102 for the level */

#define OBJECT_COUNT    26
#define SLOT_COUNT      58                      /* OBJ_X, OBJ_Y, OBJ_ATTR, OBJ_TYPE, OBJ_STATE go on for things that are no sprites (docs/objects.md) */
#define DRAW_ORDER      0x0AB1                  /* 26 words: objects from front to back */

/* c/loader.c */
void copy_to_vram(u16 source, u8 bank, u16 bytes);      /* $B999B1: to the address set in VMADDL */
void clear_tilemap(u16 vram);                           /* $B999CA: $800 zeros */
void load_palettes(u16 source, u16 count, u8 colour);   /* $B999F1: count times 4 colours from bank $B9, from this colour on */
u16  unpack(u32 packed);                                /* $B89833: to UNPACK_BUFFER; how many bytes */
#define UNPACK_BUFFER   0x79FC                          /* in $7E */
void load_registers(u8 set);                            /* $B9A4DC */
void load_tile_set(u16 set);                            /* $B9A924 */
void set_level_colour_maths(void);                      /* $B9AD17 */
void clear_level_memory(void);                          /* $BCB791 */
void load_song_samples(u16 song);                       /* $B99027 */
void play_song(u16 song);                               /* $B99036 */
void change_song(u16 song);                             /* $B99049: only if it is another one */
void stop_sound(void);                                  /* $B990E7 */

/* c/loader_level.c: the parts of loading a level that depend on its number, called in this order by $808301; clear_level_memory comes behind the first */
void replace_level_71(void);                            /* $B98766 */
void play_level_song(void);                             /* $B98017 */
void load_level_pictures(void);                         /* $B98000 */
void set_level_effects(void);                           /* $B98010 */

/* c/loader_sprite.c */
void draw_all_sprites(void);                            /* $BBA849 */
void draw_sprite_at(u16 object, u16 x16, u16 y16);      /* $BBA772: place in 1/16 pixels */

/* c/loader_box.c: does the current object (CurObject) touch another one? First place_..., then touches_... ; who: a mask for OBJ_CONTACT */
void place_numbered_box(u16 number);                    /* $BBA4C8: 0-19 */
void place_picture_box(void);                           /* $BBA4D5: the box of its picture */
bool touches_played_kong(u16 who);                      /* $BBA574 */
bool touches_played_kong_box(u16 who, u16 box);         /* $BBA64A: with this box (address in bank $BB) instead of the Kong's own */
bool touches_object(u16 who);                           /* $BBA58D: any object 2-$1C; which one is in $88 */
bool touches_object_box(u16 who, u16 box);              /* $BBA663 */
u16  box_address(void);                                 /* $BBA6EF: of CurObject's picture, in bank $BB, which is the data bank afterwards */
u16  pictures_with_same_box(void);                      /* $BBA6FE */
u16  tiles_of_picture(void);                            /* $BBA71D: of the first Kong's */
void box_to_scratch(void);                              /* $BBA74D: the four words of CurObject's box to $4C-$53 */

/* c/loader_map.c */
u16  current_zone(void);                                /* $BCB051: the address in bank $BC of the zone the camera is in */
u16  limit_camera_y(u16 y);                             /* $BCB079 */
void make_way(void);                                    /* $BCB882: a straight way for the Kong behind */
void make_way_state_2(void);                            /* $BCB874 */
void make_way_to_last_place(void);                      /* $BCB83A */
u16  level_of_room(u16 room);                           /* $BCBABD */
void mark_level(u16 bit, bool carry);                   /* $BCB922 */
void remember_entry(void);                              /* $BCB962 */
void remember_who_finished(void);                       /* $BCB9A9 */
void finish_level(void);                                /* $BCB973 */
void link_places(u16 from, u16 to);                     /* $BCB9D2 */
void keep_collected(void);                              /* $BCBBCA */
void restore_collected(bool carry);                     /* $BCBBDF */
void mark_collected(void);                              /* $BCBC47 */
u16  sine(u8 angle);                                    /* $BCBD00: -255 * sin, 256 to a full circle */
u16  cosine(u8 angle);                                  /* $BCBD04: -255 * cos */
void draw_ways(void);                                   /* $BCF15C */

/* c/loader_makers.c: the makers' own, which nothing calls */
void unused_show_zones(void);                           /* $BCB27C */
void unused_show_object(void);                          /* $BCB14A */
void unused_edit_boxes(void);                           /* $BCB4B6 */

/* c/loader_show.c */
void run_animation(u16 object);                         /* $BCEFCA */
#endif

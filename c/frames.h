/* Screens and frames: the routines that never return (docs/frames.md). */
#ifndef FRAMES_H
#define FRAMES_H
#include "game.h"
#include "kernel.h"
#include "screens.h"
#include "loader.h"

void clear_memory(void);                /* ground: $B88391 */
void find_language(void);               /* ground: $B8932D */
void change_player_on_map(void);        /* ground: $B89389 */
void clear_vram(void);                  /* $80A8C2 */
void clear_upper_memory(void);          /* $80A920 */
void set_up_oam_dma(void);              /* $80A94D */

/* the screens, by their set-up routine (docs/screens.md, "Flow") */
enum {
    LOGO_SCREEN = 0x80BA4E, INTRO_SCREEN = 0x80C963, TITLE_SCREEN = 0x80F302, COPYRIGHT_SCREEN = 0x80F228, WAVING_TITLE_SCREEN = 0x80D478,
    GAME_CHOICE_SCREEN = 0x80F6BF, PLAYER_CHOICE_SCREEN = 0x80DF31, OVERVIEW_MAP = 0x80E12B, MAP_OF_PLACE = 0x80E1BE, CRANKY_SCREEN = 0x80EA57,
    FUNKY_SCREEN = 0x80F3D4, CANDY_SCREEN = 0x80EF8D, GAME_OVER_SCREEN = 0x80DE2E, LANGUAGE_SCREEN = 0x80FB8F, WRONG_CONSOLE_SCREEN = 0x80E999, WRONG_CARTRIDGE_SCREEN = 0x80E9D1,
};
#ifndef FrameCount
#define FrameCount      W16(0x0028)     /* frames of the screen that is shown */
#endif
#define FadeAndCount    W16(0x051B)     /* FadeStep with its counter */
#define ScreenLight     W16(0x051A)     /* Brightness and FadeStep in one word: 0 = dark, and the fade is over */
#define TitleFlags      W16(0x0569)     /* $0001 the copyright was shown, $0002 Start was pressed in intro or title */
#define Lives           W16(0x0575)
#define PictureCount    W16(0x002A)
#define LevelOnMap      W16(0x0040)
#define IdleFrames      W16(0x056D)     /* frames without a button */
#define IDLE_TOO_LONG   1200
#define GameChosen      W16(0x0581)
#define SCREEN_LIT      0x000F          /* ScreenLight: full brightness and no fade */
#define CodesEntered    W16(0x056B)     /* docs/screens.md, "Codes" */
/* the actors of the screens: the level's tables of objects, by slot (0, 2, .. 50) */
#define ActorKind(a)    W16(0x0D45 + (a))
#define ActorX(a)       W16(0x0B19 + (a))
#define ActorY(a)       W16(0x0BC1 + (a))
#define ActorDepth(a)   W16(0x0B8D + (a))
#define ActorAttr(a)    W16(0x0C69 + (a))
#define ActorPicture(a) W16(0x0D11 + (a))
#define ActorXSpeed(a)  W16(0x0E89 + (a))
#define ActorYSpeed(a)  W16(0x0EF1 + (a))
#define ActorXGoal(a)   W16(0x0F25 + (a))
#define ActorYGoal(a)   W16(0x0F8D + (a))
#define ActorAnim(a)    W16(0x1105 + (a))
#define MAP_SAVING      0x0020          /* MapFlags: the choice of game is Candy's, to save */
#define FADE_OUT        0x0082          /* a step darker every 2 frames */
#define START           0x1000          /* the pad */

/* The registers at the end of a routine of the kind GO. The NMI that ends the `wai` pushes A, X, Y and the flags, and the next routine begins with what the last one left:
 * they are part of the game's state, so the C leaves them as the listing does. Named after the instructions whose result they are. */
static inline void lda(u16 v) { cpu.a = v; set_nz(v); }
static inline void lda8(u8 v) { cpu.a = (cpu.a & 0xFF00) | v; cpu.n = v >> 7; cpu.z = v == 0; }
static inline void ldx(u16 v) { cpu.x = v; set_nz(v); }
static inline void ldy(u16 v) { cpu.y = v; set_nz(v); }
static inline void cmp(u16 a, u16 v) { cpu.c = a >= v; set_nz((u16)(a - v)); }
static inline void cmp8(u8 a, u8 v) { cpu.c = a >= v; cpu.n = (u8)(a - v) >> 7; cpu.z = a == v; }
static inline void bit_imm(u16 a, u16 mask) { cpu.z = (a & mask) == 0; }        /* `bit #`: only z */
static inline u16 adc(u16 a, u16 v) { u32 r = a + v + cpu.c; cpu.v = (~(a ^ v) & (a ^ r) & 0x8000) != 0; cpu.c = r > 0xFFFF; cpu.a = (u16)r; set_nz(cpu.a); return cpu.a; }
static inline u16 sbc(u16 a, u16 v) { return adc(a, (u16)~v); }
void screen_pads(void);                 /* read_pads_screens() ($80C180), and what it leaves in A, X and the carry */
void fade(void);                        /* run_fade() ($80AF85), and what it leaves in A and the carry */
void song(u16 number);                  /* play_song() ($B99036), and what it leaves */
bool game_saved(u16 game);              /* read_save() ($B895A2), and what it leaves when there is no game */
void keep_game(u16 game);               /* save_game() ($B8966F), and what it leaves */
void turn_changed(void);                /* change_player() ($B893B6), and what it leaves */
void player_changed_on_map(void);       /* change_player_on_map() ($B89389), the same */
void game_erased(u16 game);             /* erase_game() ($B89784), the same */
void game_continued(u16 game);          /* continue_game() ($B895E8), and what it leaves outside a contest */
void samples_and_song(u16 number);      /* load_song_samples() and upload_song(), and what they leave */
void voice(int which, u16 effect);      /* effect_voice_4() to _7() ($BFFB62-$BFFBA6), and what they leave */
u8 dice(void);                          /* random_8() ($BFFA96), and what it leaves */
void queued_tiles(void);                /* send_queued_tiles() ($818CB0), and what it leaves */
void tune(u16 number);                  /* change_song() ($B99049), and what it leaves */
void palettes(u16 source, u16 count, u16 colour);   /* load_palettes() ($B999F1) as the screens call it: lda, ldy, ldx, jsl */

/* Where the game goes on when a routine of the kind GO is over. The C returns right after one of these. */
void jump_to(u32 routine);              /* `jmp`: another routine, in the bank that runs (the start runs in $00, the mirror of $80) */
void jump_far(u32 routine);             /* `jml` */
void wait_at(u32 wai);                  /* the game sleeps in the `wai` at this address until the next NMI */
/* The logic of a frame is over: the program takes its fingerprint, and a saved state may be taken in the `wai` that follows. `last` is the last instruction before the
 * `wai` (or the branch to it); the translated code tells the program before that instruction runs, so the C calls this before what that instruction does. */
void frame_over(u32 last);
void start_screen(u16 frame_routine);   /* $80C20B: the end of every screen's set-up */
void copy_far(u16 source, u16 bank, u16 bytes);  /* $B999AD: to VRAM, at the address that was set */
void begin_game(void);                  /* $8083C5 */
void fade_in_from_black(void);
void back_to_map(void);                 /* $808179 */
void change_player(void);               /* ground: $B893B6 */
void reload_game(u16 game);             /* ground: $B89590 */
void keep_language(void);               /* ground: $B892E2 */
bool battery_memory_fits(void);         /* $80E964; false: the caller goes to WRONG_CARTRIDGE_SCREEN, with the return address left on the stack */
bool console_fits(void);                /* $80E98D; false: WRONG_CONSOLE_SCREEN, in the same way */
void effect_voice_4(u16 number);        /* things: $BFFB62 */
void effect_voice_7(u16 number);        /* things: $BFFBA6 */
void send_queued_tiles(void);           /* ground: $818CB0 */
bool run_actors(u16 from);              /* $80CEE0 (c/screens.c); false: a Kong has walked off the map, and the game goes on at the next map's set-up. `from`: the call's return address */
void build_sprites(void);               /* $80C91E */
void effect_voice_5(u16 number);        /* things: $BFFB75 */
void effect_voice_6(u16 number);        /* things: $BFFB93 */
void erase_game(u16 game);              /* ground: $B89784 */
bool read_save(u16 game);               /* ground: $B895A2 */
void continue_game(u16 game);           /* ground: $B895E8 */
void draw_ways(void);                   /* loader: $BCF15C */
void show_place_name(void);             /* ground: $B8A02A */
u8 random_8(void);                      /* things: $BFFA96 */
void save_game(u16 game);               /* ground: $B8966F */
bool read_save_slot(u16 slot);          /* ground: $B895A3 */
void start_level_frames(u16 frame_routine);     /* $80810E (c/frames_kernel.c) */
void clear_effects(void);               /* ground: $B88263 */
void set_zoom(void);                    /* ground: $81CC34 */
void load_song_samples(u16 song);       /* loader: $B99027 */
void upload_song(u16 song);             /* sound: $8AB1CB */
void send_sound_command(u8 command, u8 value);  /* sound: $8AB1AF */
void new_stack(u16 top);                /* a frame's routine begins with an empty stack: $01FF, five screens $02FE */
void reset_draw_order(void);            /* $80A202 */
void picture_off(void);                 /* $80C904 as its callers see it: with the data bank $80 */
#endif

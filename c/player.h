/* The two Kongs and the animals they ride: names, states, what the parts call from each other. docs/player.md
 * A Kong is an object (o = 2 or 4, c/objects.h) and has a second set of arrays, index k = o - 2 (CurKong while its state runs). */
#ifndef PLAYER_H
#define PLAYER_H
#include "game.h"
#include "objects.h"
#include "loader.h"

/* ---- arrays of the two Kongs ---- */
#define KONG_ANIMAL(k)     W16((u16)(0x0512 + (k)))    /* the animal it rides, 0 none */
#define KONG_FLAGS(k)      W16((u16)(0x1699 + (k)))    /* KF_... */
#define KONG_Y_TIME(k)     W16((u16)(0x169D + (k)))    /* nobody found reads it */
#define KONG_Y_PRESSED(k)  W16((u16)(0x16A1 + (k)))    /* FrameCount */
#define KONG_B_PRESSED(k)  W16((u16)(0x16A5 + (k)))
#define KONG_ROLL_START(k) W16((u16)(0x16A9 + (k)))
#define KONG_ANIM(k)       W16((u16)(0x16AD + (k)))    /* as asked for: the same number for both Kongs */
#define KONG_GOAL_X(k)     W16((u16)(0x16B9 + (k)))
#define KONG_GOAL_Y(k)     W16((u16)(0x16BD + (k)))
#define KONG_KEPT_X(k)     W16((u16)(0x16C1 + (k)))    /* speed when it was hit */
#define KONG_KEPT_Y(k)     W16((u16)(0x16C5 + (k)))
#define KONG_MARKS(k)      W16((u16)(0x16CD + (k)))    /* go into the way: MARK_... */
#define KONG_BLINKS(k)     W16((u16)(0x16D1 + (k)))    /* frames left */
#define KONG_PROTECTED(k)  W16((u16)(0x16D5 + (k)))
#define KONG_PICTURE(k)    W16((u16)(0x16D9 + (k)))    /* while blinking hides it */
#define KONG_Y_HELD(k)     W16((u16)(0x16DD + (k)))    /* last frame with Y held ... */
#define KONG_Y_HELD_BEFORE(k) W16((u16)(0x16E1 + (k))) /* ... and the one before */
#define ROLL_PHASE(k)      W16((u16)(0x16E5 + (k)))
#define KONG_PRESSED(k)    W16((u16)(0x16E9 + (k)))
#define KONG_HELD(k)       W16((u16)(0x16ED + (k)))
#define ROLL_SPEED(k)      W16((u16)(0x16F1 + (k)))
#define KONG_CARRIES(k)    W16((u16)(0x16F5 + (k)))    /* the barrel in its hands, 0 none */
#define KONG_GRAVITY(k)    W16((u16)(0x16F9 + (k)))    /* of this jump, with KF_OWN_GRAVITY */
#define KONG_TYRE(k)       W16((u16)(0x16FD + (k)))    /* bit 0: something bouncy below */

enum { KF_B_HELD = 1, KF_OWN_GRAVITY = 2, KF_RUN = 4, KF_BESIDE = 8, KF_10 = 0x10, KF_FAST_ROLL = 0x40, KF_ROLLS = 0x80, KF_RUN_ON = 0x200 };
enum { MARK_JUMPED = 1 };

/* ---- single words ---- */
#define FrameCount      W16(0x0028)
#define GroundShape     W16(0x009C)     /* of the last question for the ground ($818000) */
#define SlopeLimit      W16(0x00F3)     /* ground this steep cannot be stood on */
#define OnTyre          W16(0x00BA)     /* KONG_TYRE of this frame */
#define ButtonsHeld     W16(0x007E)     /* the actions may take buttons away from the ones after them */
#define ButtonsPressed  W16(0x0080)
#define AnimalType      W16(0x0516)
#define AnimalType2     W16(0x0518)     /* only ever cleared */
#define TyresFly        W16(0x0533)     /* a test of the makers, probably */
#define Bananas         W16(0x057B)
#define WayRead         W16(0x1811)
#define WayWrite        W16(0x1813)
#define WAY_X(p)        W16(0x1815 + (p))       /* p = 0, 2 ... $3E */
#define WAY_Y(p)        W16(0x1855 + (p))
#define WAY_FLAGS(p)    W16(0x1895 + (p))
#define WAY_ANIM(p)     W16(0x18D5 + (p))
#define ActionSet       W16(0x180F)
#define WayAnimWait     W16(0x1915)
#define WayMarks        W16(0x1917)
#define LeadWantedX     W16(0x1919)
#define LeadSpeedX      W16(0x191B)
#define LeadGroundGap   W16(0x191D)
#define LeadAnim        W16(0x191F)
#define WayAnim         W16(0x1921)
#define WayStop         W16(0x1925)
#define WayEnd          W16(0x1927)
#define CameraAhead     W16(0x1A69)
#define TouchedRope     W16(0x1AFD)
#define TouchedRope2    W16(0x1AFF)
#define HeldRope        W16(0x1B01)
#define HighestY        W16(0x1B21)
#define BorderLeft      W16(0x1B23)
#define BorderRight     W16(0x1B25)
#define HitsInARow      W16(0x1E17)
#define StateChanged    W16(0x1E19)
#define LevelEnd        W16(0x1E2B)
#define PauseTime       W16(0x1E33)

enum { GF_TWO_KONGS = 1, GF_NO_WAY = 2, GF_CAMERA_UP = 8, GF_PAUSE = 0x40, GF_CAMERA = 0x80, GF_CHANGE = 0x400, GF_CHANGING = 0x800, GF_JUMPS = 0x1000, GF_CHEER = 0x2000 };
enum { B = 0x8000, Y_BUTTON = 0x4000, SELECT = 0x2000, START = 0x1000, UP = 0x0800, DOWN = 0x0400, LEFT = 0x0200, RIGHT = 0x0100, A_BUTTON = 0x0080, X_BUTTON = 0x0040 };
enum { RAMBI = 9, EXPRESSO = 10, WINKY = 11, ENGUARDE = 12 };           /* types of objects */
enum { TYPE_ROPE = 0x30, TYPE_LEVEL_ROPE = 0x31, TYPE_HOLDER = 0x51 };
enum { LOOK_WATER = 3, LOOK_ICE = 4, LOOK_ICE_CAVE = 9 };               /* LevelLook */
enum { CONTACT_NORMAL = 0xC1, CONTACT_PROTECTED = 0xC0 };
enum { BEHIND = 0x8000 };                                               /* OBJ_FLAGS: this Kong walks behind the other one */
enum { LF_BONUS_ROOM = 0x20, LF_OPEN_BELOW = 0x200, LF_OWN_RETURN = 0x400 };    /* LevelFlags; the last one: the animals' rooms */

/* ---- the states (table in docs/player.md) ---- */
enum {
    ST_WALK, ST_JUMP, ST_FOLLOW, ST_SWAP_COME, ST_SWAP_GO, ST_FOLLOW_BESIDE, ST_FOLLOW_BACK, ST_TOSSED,
    ST_08, ST_HURT_RUN, ST_TAKEOVER, ST_DYING, ST_ABSENT, ST_HURT, ST_TAKEOVER_WAIT, ST_THROWN_BACK,
    ST_CART_JUMP, ST_PLAYS, ST_ROLL_START, ST_ROLL, ST_RIDE, ST_RIDE_JUMP, ST_MOUNTING, ST_CARRY,
    ST_TAKE_OR_THROW, ST_TYRE_JUMP, ST_CARRY_JUMP, ST_EXIT, ST_EXIT_FALL, ST_EXIT_WALK, ST_EXIT_DARK, ST_DOOR,
    ST_DOOR_WALK, ST_FLOAT, ST_DUCK, ST_SWAP_ARC, ST_GONE, ST_ROPE, ST_LEVEL_ROPE, ST_CRAWL,
    ST_SHOT, ST_IN_BARREL, ST_SHOT_AWAY, ST_SWIM, ST_GLIDE, ST_2D, ST_IN_CART, ST_HELD_51,
    ST_SWORDFISH, ST_WALK_IN, ST_WALK_IN_BEHIND, ST_FOLLOW_LEVEL_ROPE, ST_FOLLOW_ROPE, ST_FOLLOW_BARREL, ST_FOLLOW_SWIM, ST_SWIM_SWAP,
    ST_SWIM_SWAP_OTHER, ST_SWIM_HURT_AWAY, ST_SWIM_HURT, ST_FALLEN, ST_EXIT_SLOW, ST_EXIT_SLOW_WALK, ST_EXIT_SLOW_DARK, ST_BONUS_FALLEN,
    ST_LEFT_51, ST_WALK_IN_FAR, ST_SPEAKS, ST_SPEAKS_BEHIND, ST_WON_DARK, ST_WON_NOTHING, ST_COME_OUT, ST_IN_START_BARREL,
    ST_START_SHOT, ST_SHOT_AWAY_DARK, ST_SWIM_THROWN, ST_SWIM_DYING, ST_THRUST_READY, ST_THRUST, ST_TO_SIGN_ROOM, ST_FROM_SIGN_ROOM,
    ST_LEAVE_DARK, ST_STILL, ST_SLAP, ST_WAIT_START, ST_HURT_JUMP, ST_WON, ST_SWIM_WAIT_START
};

#define IS_OBJECT(o) ((o) < 0x34 && (o) % 2 == 0)       /* the offset of one of the 26 objects */
static inline u16 magnitude(u16 v) { return v & 0x8000 ? -v : v; }      /* $8000 stays what it is, as in the original */
static inline bool negative(u16 v) { return v & 0x8000; }
static inline bool below(u16 a, u16 b) { return (s16)(u16)(a - b) < 0; }        /* cmp, bmi: as the game compares */

/* the animation of a Kong that rides. The animal: 0, a slot ($80864C, $BF88C1, $BFCCC8), at the start of a level 1 or 2, which $80864C replaces before a Kong runs */
/* Only types 9-$C are ridden: $BF8899 takes what has bit 3 in $11A1, and that is set by eight scripts (types 9-$C), the animals' own code ($BFC9CB-$BFCA06) and the mine
 * cart, which $BF8899 refuses; $80864C and $BFCCC8 know no others. That the slot keeps its type while it is ridden has not been followed. With some other types ($1-$4, $14,
 * $1C, $25, $29, $69 ...) $26 becomes an animation whose first step $BEBB15 starts the same one again, until the stack is in page 0. */
static inline void animate_rider(u16 number)
{
    ASSUME(IS_OBJECT(KONG_ANIMAL(CurKong)));
    ASSUME(number != 0x26 || (OBJ_TYPE(KONG_ANIMAL(CurKong)) >= RAMBI && OBJ_TYPE(KONG_ANIMAL(CurKong)) <= ENGUARDE));
    start_rider_animation(number);
}

/* ---- c/player_move.c: used by every kind of object ---- */
void take_touches(void);                        /* $BFA8E3 */
u16  fallen(u16 speed, u16 gravity, u16 limit);
void fall(u16 o);                               /* $BFB174: gravity $70 */
void fall_slowly(u16 o);                        /* $BFB18B: gravity $30 */
void fall_kong(void);                           /* $BFAF81: the jump's own gravity, or $70 */
void fall_70(u16 o);                            /* $BFAF97 */
void sink_kong(void);                           /* $BFAFB2: in water */
bool step_x(void);                              /* $BFAFE4 */
bool step_y(void);                              /* $BFB012 */
bool step_both(void);                           /* $BFB0BE; the carry it leaves: of the sum of the whole pixels in Y */
void step_x_of(u16 o);                          /* $BFB11A */
void step_by(u16 pixels, u16 fraction, u16 speed);  /* adds a speed to a place, given by the addresses of its two halves */
void step_y_of(u16 o);                          /* $BFB147 */
void approach_x(u16 number, u16 o);             /* $BFB1DA: to OBJ_WANTED_X + OBJ_PUSH_X */
void approach_x_smooth(void);                   /* $BFB1D5: the object's own number */
void approach_x_kong(void);                     /* $BFB1A2: by the ground: ice or not */
bool approach_y(u16 number);                    /* $BFB22E; the carry it leaves (c/player_move.c) */
void approach_x_plain(u16 number);              /* $BFB268: without OBJ_PUSH_X */
void swim_with_ground(void);                    /* $BFAD23 */
bool ground_drops_ahead(void);                  /* $BFAC49 */
bool at_an_edge(void);                          /* $BFAC8E */

/* ---- c/player_buttons.c ---- */
bool run_buttons(u16 set);                      /* $BFB2C5: what the pad does; true: the state has changed, leave the rest */
bool step_in_front(u16 dx);                     /* $BFB84A: a step of 8 pixels or more, dx pixels away */
void begin_roll(u16 k);                         /* $BFBD98: its speed */
void roll_on(u16 o, u16 k);                     /* $BFBDF2: with the speed ROLL_SPEED */
void clear_flag_10(void);                       /* $BFBF0E */
void remember_places(void);                     /* $BFC121: each Kong's goal = the other one's place */

/* ---- c/player_event.c ---- */
bool lose_ground(void);                         /* $BFA176: falls, with what it rides or carries; always true */
void change_animation(u16 number);              /* $BFA9FC: unless it is the one that runs */
void stop_at_edge(void);                        /* $BF9044 */
void thrust(void);                              /* $BF98DB: Enguarde */
bool take_message(void);                        /* $BFA132: hit, thrown up, lost its ground: true: the frame is over */
bool take_message_swimming(void);               /* $BFA3CA */
void follow_state(u16 o);                       /* $BFA067: FOLLOW, or FOLLOW_SWIM under water */
void drop_carried(void);                        /* $BFA29B */
void throw_carried(void);                       /* $BFA8B3 */
void count_protection(void);                    /* $BFA485: blinks; C as in the original */
void begin_protection(void);                    /* $BFA4D5 */
bool low_ceiling(void);                         /* $BFA55F: not 32 pixels high */
void push_out(void);                            /* $BFA527: to the side, until there is room */
void crawl_or_push_out(void);                   /* $BFA4F2 */
void push_out_if_low(void);                     /* $BFA51E */
bool slope_pushes(void);                        /* $BFA5BE: sets OBJ_PUSH_X; true: too steep */
void slide(void);                               /* $BFA599 */
void fall_out(void);                            /* $BFA6E0: below the level? takes C from the caller */
void jump_on_enemies(void);                     /* $BFA75B */
void set_animation_speed(void);                 /* $BFAACB */
void roll_again_on_landing(void);               /* $BFA110 */
void drop_from_rope(void);                      /* $BF953F */
void check_rope_end(void);                      /* $BFA0F9 */
void limit_climbing(void);                      /* $BFA0D0 */
void stay_at_holder(void);                      /* $BFA07C */

static inline u16 with_palette(u16 attr, u16 from) { return (attr & ~0x0E00) | (from & 0x0E00); }       /* OBJ_ATTR with the palette of another one */
static inline bool too_steep(u16 o) { return !below(OBJ_GROUND_SHAPE(o) & 7, SlopeLimit); }

/* ---- c/player_way.c: the Kong behind, and changing places ---- */
void write_way(void);                           /* $BFC392: once a frame, for the one who is played */
void follow(void);                              /* the states */
void swap_come(void);
void swap_go(void);
void follow_beside(void);
void follow_back(void);
void swap_arc(void);
void follow_level_rope(void);
void follow_rope(void);
void follow_barrel(void);
void follow_swim(void);
void swim_swap(void);
void walk_and_animate(void);
void fly_to_goal(void);                         /* $BFAA08 */
void swap_layers(u16 o);

/* ---- c/player_state.c ---- */
void run_kong(u16 k);                           /* $BF84AB, $BF84A4 */
#endif

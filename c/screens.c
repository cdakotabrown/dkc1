/* The screens outside the levels: what their frames share, and the actors that move on them. docs/screens.md
 * The frames themselves ($1C) wait at a `wai` and never return: they are still the original's. */
#include "game.h"
#include "kernel.h"
#include "screens.h"
#include "loader.h"

/* ---- what the screens share ---- */

/* $80BA43 */
void reset_players(void) { TwoPlayerTurn = 0; TwoPlayerMode = 0; ActiveKong = 1; }
NATIVE(0x80BA43, reset_players, RTS, 0) { reset_players(); }

/* $80C0D7: a rectangle of the map of mode 7, 128 tiles to a row. The data begins with its width and height; only the low bytes of VRAM are written, the high ones hold the tiles' pixels. */
#define MapRow      W16(0x4C)           /* VRAM address of the row */
#define MapData     0x4E                /* where the data is, 3 bytes */
#define MapWidth    W16(0x52)
#define MapHeight   W16(0x53)
void draw_mode7_map(u16 data, u16 bank)
{
    ASSUME((bank & 0xFF) >= 0xC0);      /* the same: it is in ROM */
    W16(MapData) = data;
    W16(MapData + 2) = bank;
    MapHeight = 0;                      /* the high byte; the next write brings the low one */
    reg8(0x2115, 0);                    /* VRAM address + 1 after a write to the low byte */
    u32 from = (u32)(bank & 0xFF) << 16 | data;
    MapWidth = mem16(from);
    ASSUME(W8(0x52) && W8(0x53));       /* the only picture is the logo's, $E9C50A; 0 would mean 65536 */
    u16 at = 2;
    do {
        reg16(0x2116, MapRow);
        for (u16 left = W8(0x52); left; left--) reg8(0x2118, mem8(from + at++));
        MapRow += 0x80;
    } while (--MapHeight);
    reg8(0x2115, 0x80);
}
NATIVE(0x80C0D7, draw_mode7_map, RTS, 0) { draw_mode7_map(cpu.a, cpu.x); }

/* $80C226: the zero that fills the map is the low byte of this routine's own `lda #$0800` */
void clear_tile_map(u16 vram)
{
    reg16(0x2116, vram);
    reg16(0x4302, 0xC233);
    reg16(0x4308, 0xC233);
    reg16(0x4305, 0x0800);
    reg16(0x4300, 0x1809);
    reg8(0x4304, 0);
    reg8(0x420B, 1);
}
NATIVE(0x80C226, clear_tile_map, RTS, 0) { clear_tile_map(cpu.a); }

/* $80C25B: one step of the random numbers in $38-$3B, all four of them new; the result is the first one */
void step_random(void)
{
    u8 a = W8(0x38), b = W8(0x39), c = W8(0x3A), d = W8(0x3B);
    W8(0x39) = c ^ d;
    W8(0x3B) = b;
    W8(0x38) = b ^ (u8)(c << 2 | (b >> 7) << 1 | c >> 7);
    W8(0x3A) = a;
    cpu.c = c >> 6 & 1;                         /* $3A is turned left twice: its bit 6 ends in the carry (a set-up may leave it to the NMI) */
    cpu.n = W8(0x38) >> 7; cpu.z = W8(0x38) == 0;
}
NATIVE(0x80C25B, step_random, RTS, A) { step_random(); cpu.a = (cpu.a & 0xFF00) | W8(0x38); }        /* the upper half of A stays the caller's */

/* $80C27B: the sound data that all music uses goes to the sound CPU once, while the logos are shown */
#define SoundUploaded W16(0x0525)
static void upload_common_sounds(void) { original(0x8AB3F6, RTL); }
void upload_common_sounds_once(void)
{
    if (SoundUploaded) return;
    SoundUploaded++;
    upload_common_sounds();
}
NATIVE(0x80C27B, upload_common_sounds_once, RTL, 0) { upload_common_sounds_once(); }

/* $80CC47: channel 0 carries the buffer of sprites to OAM; the frame starts it with $420B. The bytes behind the buffer's 544 bytes are not sent. */
void prepare_oam_dma(void)
{
    reg16(0x4302, OAM_BUFFER);
    reg16(0x4308, OAM_BUFFER);
    reg16(0x4305, 0x0220);
    reg16(0x4300, 0x0400);
    reg8(0x4304, 0);
    cpu.a = 0x0400; cpu.n = 0; cpu.z = 0;       /* most frames end with this call: the NMI pushes A and the flags */
}
NATIVE(0x80CC47, prepare_oam_dma, RTS, 0) { prepare_oam_dma(); }

/* $80C91E: after the actors have moved: their sprites into the buffer, what is left of it hidden */
static void sort_by_depth(void)
{
    /* the actors' indices in the order of their depth, each of the 26 once: $80A202 writes 0, 2, ... 50, and all that writes there afterwards exchanges two entries
     * (this sort, and $B6E7DC in a level) */
    u32 listed = 0;
    for (u16 p = 0x0AB1; p <= 0x0AE3; p += 2) {
        u16 actor = W16(p);
        ASSUME(actor < 0x34 && actor % 2 == 0 && !(listed >> (actor / 2) & 1));
        listed |= 1u << (actor / 2);
    }
    original(0xB88477, RTL);
}
void build_sprites(void)
{
    sort_by_depth();
    OamPos = OAM_BUFFER;
    W16(0x6E) = 0x0400;                 /* where the high bits go */
    for (u16 p = 0x0400; p != 0x0420; p += 2) W16(p) = 0;
    draw_all_sprites();
    bool hides = OamPos != 0x0400;
    hide_unused_sprites();
    /* What is left in the registers, for the frames that end here. X: the end of the buffer, with the flags of the comparison with it. A: the value that hides a sprite,
     * or the count of the objects. Y: $BBA849 loads it with each object of the draw order, so the last one's index stays if that one is not drawn: no kind, no
     * picture, or outside the screen. The overflow flag is the one of the last sum for the last object that has a kind and a picture: outside the screen that is a
     * sum of its place. (If that object is drawn, Y and the flag come out of the loader's drawing of it: not followed here, docs/frames.md.) */
    cpu.x = 0x0400; cpu.c = 1; cpu.z = 1; cpu.n = 0;
    cpu.a = hides ? 0xF0FF : 0x0034;
    u16 last = W16(0x0AB1 + 0x32);
    for (int i = 0x32; i >= 0; i -= 2) {
        u16 object = W16(0x0AB1 + i);
        if (!W16(0x0D45 + object) || !W16(0x0CDD + object)) { if (i == 0x32) cpu.y = last; continue; }
        /* as $BBA8AC-$BBA915: 23 pictures are larger than the others and get a wider frame */
        bool large = (u16)(W16(0x0D11 + object) - 0x2670) < 0x5C;
        u32 sum = (u16)(W16(0x4A) - W16(0x0BC1 + object) - 0x80 - W16(0x0895)) + W16(0x0887);
        u16 y = sum, shown = y + 0x90 + (sum >> 16);
        bool outside = true;
        if (shown >= (large ? 0x0150 : 0x0130)) cpu.v = (~(y ^ 0x90) & (y ^ shown) & 0x8000) != 0;
        else {
            u16 x = W16(0x0B19 + object) - W16(0x088B) - 1, wide = x + (large ? 0x58 : 0x30);
            if (wide >= (large ? 0x01B0 : 0x0160)) cpu.v = (~x & wide & 0x8000) != 0;
            else outside = false;
        }
        if (outside && i == 0x32) cpu.y = last;
        break;
    }
}
NATIVE(0x80C91E, build_sprites, RTS, 0) { build_sprites(); }

/* ---- the actors: the same tables as a level's objects, one word for each of 26. `a` is the index in bytes, 0-50 ---- */
#define ActorX(a)       W16(0x0B19 + (a))       /* pixels */
#define ActorY(a)       W16(0x0BC1 + (a))       /* pixels, upwards */
#define ActorXFrac(a)   W16(0x0DB9 + (a))       /* 1/65536 pixel */
#define ActorYFrac(a)   W16(0x0E21 + (a))
#define ActorXSpeed(a)  W16(0x0E89 + (a))       /* signed; the unit depends on the routine that moves: 1/2048 or 1/1024 pixel a frame */
#define ActorYSpeed(a)  W16(0x0EF1 + (a))
#define ActorXGoal(a)   W16(0x0F25 + (a))       /* where move_x_to stops */
#define ActorYGoal(a)   W16(0x0F8D + (a))       /* where move_y_to stops, or how much a falling actor gets faster in a frame */
#define StepWhole       W16(0x6C)               /* whole pixels of the last step, without what the fractions brought */

/* RunActors ($80CEE0) goes from 0 to 50 in steps of 2 */
#define ACTOR(x) (native_actor(x))
static u16 native_actor(u16 x) { ASSUME(x < 0x34 && x % 2 == 0); return x; }

/* $BCEFCA (loader), and what it leaves at the end of a sequence of pictures (the kind whose first entry is not 0; the other kind is not followed): it has compared the
 * entry's word with $FFFE by subtracting, with the entry's offset in Y, and ends with `plb`. Where nothing behind it adds or subtracts, a frame ends with that
 * overflow flag. */
static void animate(u16 a)
{
    cpu.x = a;
    original(0xBCEFCA, RTL);
    u32 sequence = 0xBC0000 | rom16(0xBCC3B8 + W16(0x1105 + a));
    if (rom16(sequence + 4) == 0) return;
    cpu.y = (W16(0x116D + a) & 0x0FF8) | 4;
    u16 word = rom16(sequence + cpu.y), left = word + 2;
    cpu.c = 0; cpu.v = (~word & left & 0x8000) != 0;
    cpu.a = left; cpu.n = 1; cpu.z = 0;
}

static void add_step(u16 *at, u16 *frac, u16 speed, int shift)
{
    s32 step = (s32)(s16)speed * (1 << shift);
    StepWhole = (u32)step >> 16;
    u32 sum = ((u32)*at << 16 | *frac) + (u32)step;
    *frac = (u16)sum;
    *at = sum >> 16;
}
#define MOVE(axis, a, shift) do { \
    u16 at = Actor##axis(a), frac = Actor##axis##Frac(a); \
    add_step(&at, &frac, Actor##axis##Speed(a), shift); \
    Actor##axis##Frac(a) = frac; Actor##axis(a) = at; } while (0)

/* What a move to a goal leaves in the registers; the map's frame can end right behind one, when a Kong leaves the map. Y: the upper half of the step's sign.
 * The overflow flag is the one of the place plus the step, the carry the one of the comparison with the goal. */
static void move_begins(s16 speed) { cpu.y = speed < 0 ? 0xFFFF : 0; cpu.a = speed; cpu.n = speed < 0; cpu.z = speed == 0; }
static void move_ends(u16 was, u16 now, u16 goal)
{
    cpu.v = (~(was ^ StepWhole) & (was ^ now) & 0x8000) != 0;
    cpu.c = now >= goal; cpu.n = (u16)(now - goal) >> 15; cpu.z = now == goal;
    cpu.a = now;
}
static void move_stops(u16 goal) { cpu.a = goal; cpu.n = goal >> 15; cpu.z = goal == 0; }

/* $80D036: up or down with 1/2048 pixel, not past the goal; there the speed becomes 0 */
void move_y_to(u16 a)
{
    W16(0x4C) = ActorY(a);
    s16 speed = ActorYSpeed(a);
    move_begins(speed);
    if (speed == 0) return;
    u16 was = ActorY(a);
    MOVE(Y, a, 5);
    move_ends(was, ActorY(a), ActorYGoal(a));
    bool there = speed < 0 ? ActorY(a) < ActorYGoal(a) : ActorY(a) >= ActorYGoal(a);
    if (there) { ActorYSpeed(a) = 0; ActorY(a) = ActorYGoal(a); move_stops(ActorYGoal(a)); }
}
NATIVE(0x80D036, move_y_to, RTS, X) { move_y_to(ACTOR(cpu.x)); }

/* $80D0D4: the same to the left or right. Here the comparison is signed: a place on the map can be 256 pixels to the left of the picture. */
void move_x_to(u16 a)
{
    s16 speed = ActorXSpeed(a);
    move_begins(speed);
    if (speed == 0) return;
    u16 was = ActorX(a);
    MOVE(X, a, 5);
    move_ends(was, ActorX(a), ActorXGoal(a));
    bool left_of_goal = (s16)(u16)(ActorX(a) - ActorXGoal(a)) < 0;
    if (left_of_goal == (speed < 0)) { ActorXSpeed(a) = 0; ActorX(a) = ActorXGoal(a); move_stops(ActorXGoal(a)); }
}
NATIVE(0x80D0D4, move_x_to, RTS, X) { move_x_to(ACTOR(cpu.x)); }

/* $80D0A0: up or down with 1/1024 pixel, without a goal */
static void move_y(u16 a) { W16(0x4C) = ActorY(a); MOVE(Y, a, 6); }
NATIVE(0x80D0A0, move_y, RTS, X) { move_y(ACTOR(cpu.x)); }

/* Falling: the goal's field is what the speed loses in a frame. */
#define FASTEST_FALL 0xC000             /* 16 pixels a frame */
static void fall_faster(u16 a)
{
    u16 speed = ActorYSpeed(a) - ActorYGoal(a);
    if (speed < 0x8000 || speed >= FASTEST_FALL) ActorYSpeed(a) = speed;
}

/* $80D40A, kind 12 */
static void actor_fall_sideways(u16 a) { animate(a); move_x_to(a); fall_faster(a); move_y(a); }
NATIVE(0x80D40A, actor_fall_sideways, RTS, 0) { actor_fall_sideways(ACTOR(cpu.x)); }

/* $80D426, kind 8: always changes the speed of actor 0, whoever it is. */
static void actor_fall_as_first(u16 a) { animate(a); fall_faster(0); move_y(a); move_x_to(a); }
NATIVE(0x80D426, actor_fall_as_first, RTS, 0) { actor_fall_as_first(ACTOR(cpu.x)); }

/* $80D442, kind 10, and once more at $80D454, kind 6: without a fastest speed */
static void actor_fall(u16 a) { animate(a); ActorYSpeed(a) -= ActorYGoal(a); move_y(a); }
NATIVE(0x80D442, actor_fall, RTS, 0) { actor_fall(ACTOR(cpu.x)); }
NATIVE(0x80D454, actor_fall_again, RTS, 0) { actor_fall(ACTOR(cpu.x)); }

/* $80CFE2: to the left or right with 1/2048 pixel, without a goal */
static void move_x(u16 a) { MOVE(X, a, 5); }
NATIVE(0x80CFE2, move_x, RTS, X) { move_x(ACTOR(cpu.x)); }

/* $80CF69, kind 26 */
static void actor_drift(u16 a) { animate(a); move_x(a); }
NATIVE(0x80CF69, actor_drift, RTS, 0) { actor_drift(ACTOR(cpu.x)); }

/* What hangs in the air swings around a height: it is pulled up below `low` and down from `low` + 4 on. */
static void swing(u16 a, u16 low)
{
    u16 y = ActorY(a);
    if (y >= low + 4) ActorYSpeed(a) -= 0x80;
    else if (y < low) ActorYSpeed(a) += 0x80;
}
/* $80CF71, kind 24: at Candy's */
static void actor_swing_animated(u16 a) { animate(a); move_y(a); swing(a, 0x178); }
NATIVE(0x80CF71, actor_swing_animated, RTS, 0) { actor_swing_animated(ACTOR(cpu.x)); }
/* $80D011, kind 22: at Funky's */
static void actor_swing(u16 a) { move_y(a); swing(a, 0x190); }
NATIVE(0x80D011, actor_swing, RTS, 0) { actor_swing(ACTOR(cpu.x)); }

#define ActorKind(a)      W16(0x0D45 + (a))
#define ActorAnimation(a) W16(0x1105 + (a))
#define KIND_STAND        4
#define FADE_OUT          0x82                  /* one step darker every 2 frames */
static void play_sound(u16 sound) { cpu.a = sound; original(0xBFFB71, RTL); }
static void fade_out(void) { FadeStep = FADE_OUT; FadeCount = 0; }

/* $80CF9A, kind 20: a Kong jumps aboard. On the way down he vanishes as soon as he is as low as actor 2 (index 4), the barrel, which gets a push. Then the other Kong follows, or the
 * screen ends. */
static void actor_jump_aboard(u16 a)
{
    animate(a);
    move_y(a);
    move_x(a);
    ActorYSpeed(a) -= 0x180;
    if (ActorYSpeed(a) < 0x8000 || ActorY(a) >= ActorY(4)) return;
    ActorYSpeed(4) = 0xF800;
    play_sound(0x26);
    ActorKind(a) = 0;
    if (ActorKind(2) == KIND_STAND) ActorAnimation(2) += 4;
    else fade_out();
}
NATIVE(0x80CF9A, actor_jump_aboard, RTS, 0) { actor_jump_aboard(ACTOR(cpu.x)); }

/* $80CF20, kind 28: walks away to the left. His legs keep up with his speed: the animation's clock runs by it. When the first Kong is out of the picture, the screen ends. */
#define MovedActor        W16(0x82)             /* for the routines of the objects */
#define AnimationTimer(a) W16(0x10D1 + (a))
#define AnimationPlace(a) W16(0x116D + (a))
static void change_speed_to_goal(u16 a) { MovedActor = a; cpu.a = 0; original(0xBFB264, RTL); }
static void step_x_as_object(u16 a) { MovedActor = a; original(0xBFAFE0, RTL); }
static void actor_walk_away(u16 a)
{
    MovedActor = a;
    animate(a);
    change_speed_to_goal(a);
    if (a == 0 && ActorX(0) < 0x8000) {
        step_x_as_object(a);
        if (ActorX(0) >= 0x8000) { fade_out(); step_x_as_object(a); }       /* one step more in this frame */
    } else step_x_as_object(a);
    u32 clock = (u16)(-ActorXSpeed(a) << 6) + (u32)AnimationTimer(a);
    AnimationTimer(a) = clock;
    AnimationPlace(a) += clock >> 16;
}
NATIVE(0x80CF20, actor_walk_away, RTS, 0) { actor_walk_away(ACTOR(cpu.x)); }

/* $80D466, kind 4 */
static void actor_stand(u16 a) { animate(a); }
NATIVE(0x80D466, actor_stand, RTS, 0) { actor_stand(ACTOR(cpu.x)); }

/* $80D46C, kind 2: a picture that somebody else moves */
NATIVE(0x80D46C, actor_nothing, RTS, 0) { }

NATIVE(0x80D46B, actor_nobody, RTS, 0) { }       /* kind 0: RunActors does not call it */

/* $80D46D, kind 14: rides 36 pixels above the first actor */
static void actor_above_first(u16 a) { ActorY(a) = ActorY(0) + 0x24; }
NATIVE(0x80D46D, actor_above_first, RTS, 0) { actor_above_first(ACTOR(cpu.x)); }

/* $80CEE0, $80CEFF: every actor that has a kind runs its routine (table $80CF02, 15 entries). ActorNow ($08AB) says which one is running.
 * false: a Kong has walked off the map: the game goes on at the next map's set-up, and the other actors do not run any more. `from`: the return address that the frame's
 * call pushes (the address of its last byte), which stays on the stack then; 0 if it is there already. */
#define ActorNow        W16(0x08AB)
bool actor_kong_on_map(u16 from);       /* c/frames_map.c */
bool actor_follower_on_map(u16 from);
bool run_actors(u16 from)
{
    for (u16 a = 0; a != 0x34; a += 2) {
        ActorNow = a;
        u16 kind = ActorKind(a);
        if (kind == 0) continue;
        ASSUME(kind < 30 && kind % 2 == 0);             /* the table ends at $80CF20; the set-ups write only these kinds */
        W16(0x7A) = rom16(0x80CF02 + kind);
        switch (kind) {
        case 2: break;
        case 4: actor_stand(a); break;
        case 6: case 10: actor_fall(a); break;
        case 8: actor_fall_as_first(a); break;
        case 12: actor_fall_sideways(a); break;
        case 14: actor_above_first(a); break;
        case 16: if (!actor_kong_on_map(from)) return false; break;
        case 18: if (!actor_follower_on_map(from)) return false; break;
        case 20: actor_jump_aboard(a); break;
        case 22: actor_swing(a); break;
        case 24: actor_swing_animated(a); break;
        case 26: actor_drift(a); break;
        case 28: actor_walk_away(a); break;
        }
    }
    cpu.x = 0x34; cpu.c = 1; cpu.z = 1; cpu.n = 0;      /* the loop's counter and its last comparison */
    return true;
}
NATIVE(0x80CEE0, run_actors, RTS, 0) { run_actors(0); }      /* a call that leaves the map does not come back: compared in the map's frame */

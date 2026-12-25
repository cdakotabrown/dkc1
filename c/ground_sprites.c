/* Small sprites of a level: bubbles, the counter of lives, things that stand on the screen and not in the level. $B8865F-$B888E1, $B8B655-$B8B6AB; the order of drawing, $B88477.
 * docs/ground.md, "Bubbles", "Counters" */
#include "ground.h"
#include "things.h"

static u16 signed_byte(u16 v) { return v & 0x80 ? v | 0xFF00 : v & 0x00FF; }

static bool is_object(u16 o) { return o < 2 * OBJECT_COUNT && o % 2 == 0; }

/* ---- bubbles under water: 18, five lists of words in $7F; places in 1/4 pixel, as on the map of the level ---- */
#define BUBBLE_TILE(i)  W16(0x136B5 + (i))      /* 0 = free */
#define BUBBLE_X(i)     W16(0x136FD + (i))
#define BUBBLE_Y(i)     W16(0x13745 + (i))
#define BUBBLE_SWAY(i)  W16(0x1378D + (i))      /* 0: straight up; $80xx: thrown out, a speed that dies away; else place in SWAYS and frames left there */
#define BUBBLE_RISE(i)  W16(0x137D5 + (i))
enum { BUBBLES_END = 0x24, SWAYS = 0xB88728 /* bytes: speed, frames, ...; 0 frames = from the beginning */ };

static bool free_bubble(u16 *i)                 /* $B8882D: from *i on */
{
    for (; ; ) {
        if (BUBBLE_TILE(*i) == 0) return true;
        *i += 2;
        if (*i >= 0x23) return false;
    }
}
static void begin_bubble(u16 i, u16 size, u16 sway)
{
    BUBBLE_TILE(i) = BubbleTile + size;
    BUBBLE_RISE(i) = size + 6;                  /* the larger the faster */
    BUBBLE_SWAY(i) = sway;
}

/* $B887C5: every fourth frame one from below, if one of the last ten is free */
static void new_bubble_from_below(void)
{
    u16 i = 0x10;
    if (FrameCount & 3 || !free_bubble(&i)) return;
    u16 random = random_16(), across = W16(0x4C) = random & 0x01FF;
    BUBBLE_X(i) = (3 * across / 4 - 32 + CameraX) * 4;
    BUBBLE_Y(i) = (0xF0 + CameraY) * 4;
    u16 size = random >> 8 & 7;
    if (size >= 6) size = (FrameCount & 0x0C) / 4;
    begin_bubble(i, size, 0);
}

/* $B88678 */
static void move_bubble(u16 i)
{
    if (BUBBLE_TILE(i) == 0) return;
    BUBBLE_Y(i) -= BUBBLE_RISE(i);
    u16 y = BUBBLE_Y(i) / 4 - CameraY + 16, x = BUBBLE_X(i) / 4 - CameraX;
    bool beside = BUBBLE_X(i) / 4 < CameraX ? x < 0xFFE0 : x >= 0x0120;                 /* more than 32 pixels */
    if (y & 0x8000 || beside) { BUBBLE_TILE(i) = 0; return; }      /* out of the picture */

    u16 sway = BUBBLE_SWAY(i);
    if (sway & 0x8000) {
        u16 speed = signed_byte(sway);
        if (speed != 0) {
            BUBBLE_X(i) += speed;
            BUBBLE_SWAY(i) += speed & 0x8000 ? 1 : -1;
            return;
        }
        BUBBLE_SWAY(i) = sway = 0;
    }
    if (sway == 0) {
        if (y % 8 == 0) BUBBLE_SWAY(i) = 0x0100;                        /* begins to sway at one of these lines */
        return;
    }
    u8 left = (u8)sway - 1, place = sway >> 8;
    if (left & 0x80) {
        place += 2;
        left = rom8(SWAYS + 1 + place);
        if (left == 0) place = 0;
        W8(0x1378E + i) = place;
    }
    W8(0x1378D + i) = left;
    BUBBLE_X(i) += signed_byte(rom8(SWAYS + place));
}

/* $B8865F */
void run_bubbles(void)
{
    if (BubbleTile == 0) return;
    cpu.db = 0xB8;
    new_bubble_from_below();
    for (u16 i = 0; i < BUBBLES_END; i += 2) move_bubble(i);
}
NATIVE(0xB8865F, run_bubbles, RTL, 0) { run_bubbles(); }

/* $B88733: three bubbles out of the current object, at x (low byte), y (high byte) from it, thrown backwards */
void blow_bubbles(u16 at)
{
    ASSUME(CurObject < 0x34 && CurObject % 2 == 0);                     /* called by animations */
    u16 self = CurObject, x = signed_byte(at);
    bool turned = OBJ_ATTR(self) & FLIP_X;
    if (turned) x = -x - 8;
    W16(0x4E) = (x + OBJ_X(self)) * 4;
    W16(0x4C) = (signed_byte(at >> 8) + ScreenBottom - OBJ_Y(self)) * 4;
    static const u8 size[3] = { 5, 3, 2 };
    for (u16 n = 0; n < 3; n++) {
        u16 i = 0;
        if (!free_bubble(&i)) continue;
        BUBBLE_X(i) = W16(0x4E);
        BUBBLE_Y(i) = W16(0x4C);
        begin_bubble(i, size[n], turned ? 0x80F0 + 2 * n : 0x8010 - 2 * n);
    }
}
NATIVE(0xB88733, blow_bubbles, RTL, 0) { blow_bubbles(cpu.y); }

/* ---- $B8883B: the counter of lives: the balloon with the Kong's face, the thing that hangs on it, and the number ---- */
static void digit(u16 value, u16 x)             /* $B888BC: two tiles, one below the other */
{
    u16 at = OamPos;
    ASSUME(at >= OAM_BUFFER && at <= 0x400 && at % 4 == 0);             /* all who write sprites start at $0200 and add 4 */
    W16(at + 2) = (value + 0x66) | W16(0x4E);
    W16(at + 6) = W16(at + 2) | 0x0010;
    W16(at) = x | W16(0x4C);
    W16(at + 4) = W16(at) + 0x0800;
    OamPos = at + 8;
}
void draw_life_counter(void)
{
    cpu.db = 0xB8;
    u16 counter = LifeCounter;
    if (counter == 0 || counter & 0x8000) return;
    draw_sprite_at(counter, OBJ_X(counter), OBJ_LAYER(counter));        /* place on the screen in 1/16 pixel; y stands where others have their layer */
    u16 second = OBJ_OWN6(counter);
    if (second != 0) draw_sprite_at(second, OBJ_X(second), OBJ_LAYER(second));
    u16 y = OBJ_LAYER(LifeCounter), lives = LivesShown;
    if (y < 0x0920 || lives & 0x8000) return;
    if (lives >= 99) lives = 99;
    reg16(0x4204, lives);
    reg8(0x4206, 10);
    W16(0x4C) = (y / 16 - 0xA2) << 8;
    W16(0x4E) = (BananaPalette & 0xFE00) | 0x3000;
    u16 tens = regr16(0x4214), ones = regr16(0x4216);
    if (tens == 0) { digit(ones, 0xDC); return; }
    digit(tens, 0xD7);
    digit(ones, 0xE1);
}
NATIVE(0xB8883B, draw_life_counter, RTL, 0) { draw_life_counter(); }

/* ---- $B8B655: up to five more sprites at places of the screen in 1/16 pixel, which their objects keep in fields that others use for something else ---- */
void draw_extras(void)
{
    u16 pair = Extra2D, boss = Extra27;
    ASSUME(is_object(pair) && is_object(boss));                         /* the objects write their own offset there ($B683D8, $B6F8C4) */
    if (pair != 0) {                            /* a thing and a second one */
        draw_sprite_at(pair, OBJ_X(pair), OBJ_OWN3(pair));
        pair = OBJ_OWN5(pair);
        ASSUME(is_object(pair));
        draw_sprite_at(pair, OBJ_X(pair), OBJ_OWN3(pair));
    }
    if (boss == 0 || OBJ_OWN6(boss) == 0) return;                       /* how many times the same picture */
    if (OBJ_OWN6(boss) > 2) draw_sprite_at(boss, OBJ_WANTED_X(boss), OBJ_OWN8(boss));
    if (OBJ_OWN6(boss) >= 2) draw_sprite_at(boss, OBJ_SPEED_X(boss), OBJ_OWN7(boss));
    draw_sprite_at(boss, OBJ_X(boss), OBJ_LAYER(boss));
}
NATIVE(0xB8B655, draw_extras, RTL, 0) { draw_extras(); }

/* ---- $B88477: the order of drawing: two passes through the list in each frame, neighbours change places if the second one has the larger number. After a few frames all is in order.
 * What is compared is always the layer read last, also when that object has just moved: so an object goes one place in a pass, not further ---- */
#define ORDER(n)        W16(DRAW_ORDER + 2 * (n))
#define SORT_BY(o)      W16(0x0A7D + (o))       /* layer + what the picture adds */
#define LayerBefore     W16(0x006C)
static void change_order(int n) { u16 object = ORDER(n); ORDER(n) = ORDER(n + 1); ORDER(n + 1) = object; }
void sort_by_layer(void)
{
    for (int n = 0; n < OBJECT_COUNT; n++) ASSUME(ORDER(n) < 2 * OBJECT_COUNT && ORDER(n) % 2 == 0);       /* each object once, from $80833D's on */
    LayerBefore = SORT_BY(ORDER(0));
    for (int n = 1; n < OBJECT_COUNT; n++) {
        u16 layer = SORT_BY(ORDER(n));
        if (layer > LayerBefore) change_order(n - 1);
        LayerBefore = layer;
    }
    for (int n = OBJECT_COUNT - 2; n >= 0; n--) {
        u16 layer = SORT_BY(ORDER(n));
        if (layer < LayerBefore) change_order(n);
        LayerBefore = layer;
    }
}
NATIVE(0xB88477, sort_by_layer, RTL, 0) { sort_by_layer(); }

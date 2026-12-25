/* All sprites of a level's frame into the buffer at $0200, in this order: small objects, bananas, what bank $B8 shows, the objects, bubbles; later the ropes. docs/levelrun.md */
#include "levelrun.h"

/* A sprite is 4 bytes: x, y, tile and attributes. The ninth bit of x and "large" stand at $0400, 2 bits for each. The table $80A54D has for each sprite the address and the bit for "large". */
#define SPRITE_BITS     0x80A54D
#define OAM_HIGH        0x0400
static u16 high_word(u16 pos) { return rom16(SPRITE_BITS + pos - OAM_BUFFER); }
static u16 large_bit(u16 pos) { return rom16(SPRITE_BITS + 2 + pos - OAM_BUFFER); }
static void put_sprite(u16 pos, u16 yx, u16 attr) { W16(pos) = yx; W16(pos + 2) = attr; }
static void set_large_bit(u16 pos) { W16(high_word(pos)) |= large_bit(pos); }
static bool in_buffer(u16 pos) { return pos >= OAM_BUFFER && pos <= OAM_HIGH && pos % 4 == 0; }        /* all who write sprites start at $0200 and add 4 */

/* $80A50D: objects $34-$72: one large sprite each. Their x and y are places in the picture, in 1/256 pixel */
static void draw_small_objects(void)
{
    cpu.db = 0x80;                                      /* others go on with it */
    ASSUME(OamPos == OAM_BUFFER);                       /* they are the first, so the 32 of them always fit: nothing is checked here */
    u16 pos = OamPos;
    for (u16 o = 0x34; o < 0x74; o += 2) {
        if (OBJ_TYPE(o) == 0) continue;
        CurObject = o;
        put_sprite(pos, (OBJ_Y(o) & 0xFF00) | OBJ_X(o) >> 8, OBJ_ATTR(o));
        set_large_bit(pos);
        pos += 4;
    }
    OamPos = pos;
}
NATIVE(0x80A50D, draw_small_objects, RTS, 0) { draw_small_objects(); }

/* ---- the letters K O N G ---- */
#define LettersShown    W16(0x1B05)                     /* negative: show them; then frames left */
/* $80A7B2: bit = the letter */
static void show_letter(u16 bit, u16 script)
{
    KongLetters |= (u16)(bit << 8 | bit >> 8);
    if (make_small(script)) OBJ_STATE(NewObject) = 2;
}
NATIVE(0x80A7B2, show_letter, RTS, 0) { show_letter(cpu.a, cpu.y); }
/* $80A74D */
static void run_letters(void)
{
    if (LettersShown == 0) return;
    if (!(LettersShown & 0x8000)) {
        if (--LettersShown == 0) KongLetters &= 0x00FF;
        return;
    }
    LettersShown = 120;
    CurObject = 0;
    static const u16 script[4] = { 0x8771, 0x875B, 0x8745, 0x872F };       /* in bank $B5 */
    for (int i = 0; i < 4; i++)
        if ((KongLetters & 0x0101 << i) == 1 << i) show_letter(1 << i, script[i]);     /* found and not shown yet */
}
NATIVE(0x80A74D, run_letters, RTS, 0) { run_letters(); }

/* ---- the number of bananas ---- */
#define BananasShown    W16(0x0529)                     /* the number in the picture, goes up by one a frame ... */
#define BananasOwned    W16(0x057B)                     /* ... to this one */
#define DIGIT(i)        W8(0x052B + (i))                /* of BananasShown, ones first */
static u16 load_palette(u16 palette) { cpu.a = palette; original(0xBDF210, RTL); return cpu.a; }       /* objects': the bits for ObjAttr */
static void one_life_more(void) { original(0xB6A85D, RTL); }

/* a digit is 8 x 16: two small sprites */
static u16 draw_digit(u16 pos, u8 x, u16 digit)
{
    u16 tile = (0x66 + digit) | BananaPalette;
    put_sprite(pos, 0x0800 | x, tile);
    put_sprite(pos + 4, 0x1000 | x, tile | 0x10);
    return pos + 8;
}
static bool count_one_more(void)                        /* false: 999 -> 000 */
{
    BananasShown++;
    for (int i = 0; i < 3; i++) {
        u8 d = DIGIT(i) + 1;
        if (d != 10) { DIGIT(i) = d; return true; }
        DIGIT(i) = 0;
    }
    return false;
}
/* $80A34F */
static void draw_bananas(void)
{
    run_letters();
    if ((s16)(BananasShown - BananasOwned) >= 0) {
        if (BananaTime == 0) return;
    } else {
        bool start_again = false, stays = true;
        if (LevelFlags & 0x0400) start_again = (s16)(BananasShown - 999) >= 0;          /* bonus rooms with an animal: counted up to 999, no lives */
        else if ((s16)(BananasShown - 99) >= 0) {
            start_again = true;
            BananasOwned -= 100;
            u16 counter = LifeCounter - 1;
            if (counter & 0x8000) LifeCounter = counter;                                /* it is not there: $B8B62F will make it and count */
            else one_life_more();
        }
        if (start_again) { BananasShown = 0; W16(0x052B) = 0; W16(0x052D) = 0; }
        else stays = count_one_more();
        if (stays) BananaTime = 60;
    }
    BananaTime--;
    if (BananaPalette == 0) BananaPalette = load_palette(0x86F2) | 0x3000;

    u16 pos = OamPos;
    ASSUME(in_buffer(pos) && pos <= OAM_HIGH - 7 * 4);
    put_sprite(pos, 0x0810, (0x01E0 + (FrameCount >> 1 & 0x0E)) | BananaPalette);       /* the banana turns: 8 pictures */
    set_large_bit(pos);
    pos += 4;
    int digits = DIGIT(2) & 15 ? 3 : DIGIT(1) & 15 ? 2 : 1;
    for (int i = digits - 1, x = 0x20; i >= 0; i--, x += 8) pos = draw_digit(pos, x, DIGIT(i) & 15);
    OamPos = pos;
}
NATIVE(0x80A34F, draw_bananas, RTS, 0) { draw_bananas(); }

/* $80A4A7: under water: 18 bubbles; places in 1/4 pixel */
#define BUBBLE_ATTR(i)  W16(0x136B5 + (i))              /* 0 = none */
#define BUBBLE_X(i)     W16(0x136FD + (i))
#define BUBBLE_Y(i)     W16(0x13745 + (i))
static void draw_bubbles(void)
{
    if (LevelLook != 3) return;
    cpu.db = 0x80;
    ASSUME(in_buffer(OamPos));
    u16 pos = OamPos;
    for (u16 i = 0; i < 36 && pos < OAM_HIGH; i += 2) {
        if (BUBBLE_ATTR(i) == 0) continue;
        u16 x = (BUBBLE_X(i) >> 2) - CameraX;
        W8(pos) = x;
        W8(pos + 1) = (BUBBLE_Y(i) >> 2) - CameraY;
        W16(pos + 2) = BUBBLE_ATTR(i);
        if (x >> 8) { CurObject = i; W16(high_word(pos)) |= large_bit(pos) >> 1; }      /* left of the picture, or anywhere else outside: the ninth bit of x */
        pos += 4;
    }
    OamPos = pos;
}
NATIVE(0x80A4A7, draw_bubbles, RTS, 0) { draw_bubbles(); }

/* $80A15E */
static u16 draw_corners_at(u16 yx, u16 pos) { cpu.x = yx; cpu.y = pos; original(0xBCB39E, RTL); return cpu.y; }
void draw_sprites(void)
{
    sort_by_layer();
    OamPos = OAM_BUFFER;
    W16(0x6E) = OAM_HIGH;                               /* the loader's drawing keeps its place in the high bits here */
    for (u16 p = OAM_HIGH; p < OAM_HIGH + 0x20; p += 2) W16(p) = 0;
    if (LevelLook == 4) UploadLimit = EffectNow ? 0x14 : 0x2C;          /* snow needs time in the vblank, too: fewer pictures of sprites */
    if (ShowOnly) {                                     /* left from the makers: four corners around object $1E4B; nothing found sets $0535 */
        u16 o = W16(0x1E4B);
        ASSUME(o < 0x34);
        W16(0x76) = OBJ_X(o) - CameraX;
        W16(0x77) = ScreenBottom - OBJ_Y(o) - CameraY;
        OamPos = draw_corners_at(W16(0x76), OamPos);
    }
    draw_small_objects();
    draw_bananas();
    draw_extras();
    draw_life_counter();
    draw_all_sprites();
    draw_bubbles();
}
NATIVE(0x80A15E, draw_sprites, RTS, 0) { draw_sprites(); }

/* $80A7F7: a rope from the object up to the upper edge: tile $60 with the object's palette, one large sprite below the other, from the bottom to the top */
#define ROPE_TILE       0x0060
#define ROPE_LEFT       W16(0x50)
#define ROPE_TOP        W16(0x52)
#define SPRITE_AT       W16(0x76)
static void draw_rope(u16 o)
{
    ASSUME(o < 0x34);
    W16(0x4C) = (OBJ_ATTR(o) & ~0x41FF) | ROPE_TILE;
    u16 x = OBJ_X(o) - CameraX - ROPE_LEFT;
    SPRITE_AT = x;
    if (x >= 0x100) return;
    u16 y = ScreenBottom - OBJ_Y(o) - 1 - CameraY - ROPE_TOP;                           /* - 1: the borrow of the comparison before */
    u16 pieces;
    if (y & 0x8000) {
        if (y < 0xFFF1) return;
        pieces = 1;
    } else {
        if (y >= 0xE0) y = (y & 15) | 0xE0;                                             /* it ends below the picture */
        pieces = (y + 15) >> 4;
    }
    W16(0x78) = y;
    SPRITE_AT = y << 8 | x;
    if (pieces == 0) return;
    ASSUME(in_buffer(OamPos));
    u16 room = W16(0x56) = (OAM_HIGH - OamPos) / 4;
    u16 n = pieces + 1 < room ? pieces + 1 : room;
    for (; n > 0; n--) {
        put_sprite(OamPos, SPRITE_AT, W16(0x4C));
        set_large_bit(OamPos);
        OamPos += 4;
        SPRITE_AT -= 0x1000;
    }
}
NATIVE(0x80A7F7, draw_rope, RTS, 0) { draw_rope(cpu.x); }

/* $80A7C8: $1B2B: a list of objects that hang on a rope, made anew in every frame ($BFEF2E); $1B29 = its bytes */
void draw_ropes(void)
{
    u16 n = W16(0x1B29);
    if ((s16)(n - 2) < 0) return;
    ASSUME(n <= 52 && n % 2 == 0);
    ROPE_LEFT = 3;
    ROPE_TOP = 40;
    for (int i = n - 2; i >= 0; i -= 2) if (W16(0x1B2B + i)) draw_rope(W16(0x1B2B + i));
    if (!(ObjectsWait & 0x000A)) { W16(0x1B2B) = 0; W16(0x1B29) = 0; }                  /* the objects stand still: keep the list */
}
NATIVE(0x80A7C8, draw_ropes, RTS, 0) { draw_ropes(); }

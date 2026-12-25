/* Parts of the levels that lie between the screens: the camera of levels that go up and down ($80C288-$80C52F) and two effects ($80B760-$80BA42).
 * They belong to the frame of a level by what they do, only their addresses are here. docs/screens.md, "Parts of the levels" */
#include "game.h"
#include "kernel.h"
#include "screens.h"
#include "ground.h"

/* ---- effects by colours and HDMA ---- */
#define LevelKind       W16(0x32)
#define ColourBuffer(i) W16(0x10000 + 2 * (i))          /* $7F0000: 16 colours that go to CGRAM each frame */
#define CAVE_COLOURS    0xB9A2FC
static u16 there_and_back(u16 t) { t &= 0x7F; return t & 0x40 ? t ^ 0x7F : t; }      /* 0 up to 63 and down again */

/* $80B760: in the vblank: colours $11-$1F from the buffer */
static bool has_lights(void) { return LevelKind == 2 || LevelKind == 5 || LevelKind == 6; }
static void send_light_colours(void)
{
    if (!has_lights()) return;
    reg8(0x2121, 0x11);
    reg16(0x4352, 0x0002);
    reg16(0x4358, 0x0002);
    reg16(0x4355, 0x001E);
    reg16(0x4350, 0x2200);
    reg8(0x4354, 0x7F);
    reg8(0x420B, 0x20);
}
NATIVE(0x80B760, send_light_colours, RTS, 0) { send_light_colours(); }

/* $80B79F: the light flickers: all colours darker by 0 to 4 steps, by two triangle waves of different length. In two rooms it is brighter instead as long as a flag is not set. */
#define LIGHT_ON        0x0200                          /* in GameFlags; probably */
static u16 brighter(u16 colour, u16 mask, u16 by) { u16 c = (colour & mask) + by; return c < mask ? c : mask; }
static u16 darker(u16 colour, u16 mask, u16 by) { s16 c = (colour & mask) - by; return c >= 0 ? c : 0; }
static void flicker_lights(void)
{
    if (!has_lights()) return;
    if (LevelKind == 2 && (LevelNumber == 0x36 || LevelNumber == 0x3D) && !(GameFlags & LIGHT_ON)) {
        for (int i = 15; i >= 0; i--) {
            u16 c = rom16(CAVE_COLOURS + 2 * i);
            W16(0x6C) = brighter(c, 0x001F, 4) | brighter(c, 0x03E0, 4 << 5);
            ColourBuffer(i) = W16(0x6C) | brighter(c, 0x7C00, 4 << 10);
        }
        return;
    }
    u16 slow = FrameCount >> 2;
    u16 sum = there_and_back(slow) + there_and_back((u16)(slow + FrameCount) >> 1);
    u16 by = FrameCount & 1 ? (sum + 0x10) >> 5 : sum >> 5;                 /* rounded in every other frame */
    W16(0x4C) = by;
    W16(0x4E) = by << 5;
    W16(0x50) = by << 10;
    for (int i = 15; i >= 0; i--) {
        u16 c = rom16(CAVE_COLOURS + 2 * i);
        W16(0x6C) = darker(c, 0x001F, by) | darker(c, 0x03E0, by << 5);
        ColourBuffer(i) = W16(0x6C) | darker(c, 0x7C00, by << 10);
    }
}
NATIVE(0x80B79F, flicker_lights, RTS, 0) { flicker_lights(); }

/* $80B8A8: a table for HDMA, one scroll value for each of 201 lines, that leans to and fro around the place $DD: each line is the one before plus a slope in 1/65536 pixel.
 * Two tables take turns, at $7F0200 and $7F0500, 3 bytes for each entry. */
#define SwayingThingX   W16(0xDD)
#define CameraX         W16(0x088B)
static void sway(void)
{
    if ((u16)(SwayingThingX - CameraX + 0x40) >= 0x180) return;             /* not in the picture */
    u16 lean = rom8(0x808BBC + there_and_back(FrameCount * 2)) >> 1;
    if (FrameCount * 2 & 0x80) lean = ~lean;
    s32 slope = (s32)(s16)lean >> 1;                                        /* 1/256 pixel for a line; $4C holds what is below that, whatever was left there */
    W16(0x4D) = slope;
    W16(0x4F) = slope >> 16;
    u16 first = ((s16)slope >> 4) + 0x83 - SwayingThingX + CameraX;
    W16(0x10201) = first;
    W16(0x10501) = first;
    u16 fraction = 0;
    u32 carry = 0;                                                          /* the carry goes on from one addition to the next */
    u32 entry = FrameCount & 1 ? 0x10201 : 0x10501;
    for (int n = 0; n <= 200; n++, entry += 3) {
        if (n % 8 == 0) carry = 0;
        if (n == 200) { carry = 1; entry += 0x18; }                         /* a slip of the original: X has moved on already, so line 201 stays as it was and line 209 gets a value */
        u32 sum = W16(0x4C) + fraction + carry;
        fraction = sum;
        sum = W16(0x4E) + W16(entry) + (sum >> 16);
        W16(entry + 3) = sum;
        carry = sum >> 16;
    }
    W16(0x51) = fraction;
}
NATIVE(0x80B8A8, sway, RTS, 0) { sway(); }

/* ---- the camera of levels that go up and down ----
 * Places and speeds are numbers of 4 bytes in 1/256 pixel. */
#define CamYPlace       0x1A4B
#define CamYGoal        W16(0x1A50)                     /* the pixels of $1A4F-$1A52 */
#define CamYSpeed       W16(0x1A57)                     /* and its sign in $1A59 */
#define CamXPlace       0x1A61
#define CamXGoal        W16(0x1A5E)                     /* the pixels of $1A5D-$1A60 */
#define CamXSpeed       0x1A65
#define CamXLeast       W16(0x1B23)
#define CameraY         W16(0x0895)
#define KongLooked      W16(0x82)                       /* index of the Kong the camera follows, 2 or 4 */
#define KongX(k)        W16(0x0B19 + (k))
#define KongY(k)        W16(0x0BC1 + (k))
#define KongYSpeed(k)   W16(0x0EF1 + (k))
#define KongAttr(k)     W16(0x0C69 + (k))
#define MapHeightPixels W16(0x4A)
#define KongDepth       W16(0x1AF3)                     /* how far the Kong is below the top of the map */
static u32 get32(u16 at) { return W16(at) | (u32)W16(at + 2) << 16; }
static void put32(u16 at, u32 v) { W16(at) = v; W16(at + 2) = v >> 16; }
static void set_goal(u16 at, u16 pixels) { W16(at) = pixels; W16(at + 1) = (s16)pixels >> 8; }

/* levelrun's */
static void look_at_kong(void)                          /* leaves a carry that kong_x_goal uses */
{
    ASSUME(ActiveKong <= 2);                            /* 0 before a game (cleared memory), else 1 or 2: every write is a 1, a 2 or `eor #3` of a value that is not 0
                                                         * ($80814B, $BF8EBA, $BF8F60, $BF93BB), and $B89406 puts back what was kept of the same word */
    original(0x809BAE, RTS);
    KongLooked = cpu.y;
}
static void limit_goal(void) { keep_goal_in_zone(); }         /* $B8A975, ground's: called as C so that its ASSUMEs (the zone is even and in the table) are asked */
static void change_x_speed(void) { original(0xB88000, RTL); }
static void glide(void) { original(0x80A06C, RTS); }

/* $80C288: the goal stays inside the level */
static void keep_goal_inside(void)
{
    if (CamXLeast >= CamXGoal || CamXGoal >= 0x8000) CamXGoal = CamXLeast;
    if (CamYGoal >= 0x8000) CamYGoal = 0;
    limit_goal();
}
NATIVE(0x80C288, keep_goal_inside, RTS, 0) { keep_goal_inside(); }

/* $80C3B7, $80C3D2: the camera's fastest speed up and down follows the Kong's own, in steps of half a pixel, 1 to 4 pixels a frame */
static u16 limit_backward(s16 speed)
{
    if (speed >= 0) return 0xFF00;
    u16 v = (speed - 0xE0) & 0xFF80;
    return v >= 0xFF00 ? 0xFF00 : v >= 0xFC00 ? v : 0xFC00;
}
static u16 limit_forward(s16 speed)
{
    if (speed < 0) return 0x0100;
    u16 v = (speed + 0xE0) & 0xFF80;
    return v < 0x0100 ? 0x0100 : v < 0x0400 ? v : 0x0400;
}
NATIVE(0x80C3B7, limit_backward, RTS, A) { ASSUME(cpu.n == cpu.a >> 15); cpu.a = limit_backward(cpu.a); }   /* comes right after an `inc a` */
NATIVE(0x80C3D2, limit_forward, RTS, A) { ASSUME(cpu.n == cpu.a >> 15); cpu.a = limit_forward(cpu.a); }

/* $80C31F: speeds up towards the goal by 1/8 pixel a frame and slows down again in time */
static void change_y_speed(void)
{
    if (CamYGoal == W16(CamYPlace + 1)) { put32(0x1A57, 0); return; }
    u32 way = get32(0x1A4F) - get32(CamYPlace);
    put32(0x4C, way);
    s16 speed = CamYSpeed;
    bool forward;
    if ((s32)way < 0 ? speed >= 0 : speed <= 0) forward = (s32)way >= 0;    /* it stands, or goes the wrong way */
    else forward = (u16)(speed >> 4) < W16(0x4D);                           /* W16($4D): the way in pixels */
    if (forward) {
        put32(0x1A57, get32(0x1A57) + 0x20);
        if (W16(0x1A59) >= 0x8000) return;
        u16 most = limit_forward(-KongYSpeed(KongLooked));
        if (most < CamYSpeed) CamYSpeed = most;
    } else {
        put32(0x1A57, get32(0x1A57) - 0x20);
        if (W16(0x1A59) < 0x8000) return;
        u16 most = limit_backward(-KongYSpeed(KongLooked));
        if (most >= CamYSpeed) CamYSpeed = most;
    }
}
NATIVE(0x80C31F, change_y_speed, RTS, 0) { ASSUME(KongLooked < 0x34); change_y_speed(); }

/* $80C2DE */
static void move_camera_x(void)
{
    change_x_speed();
    W16(0x0A75) = W16(CamXSpeed);
    put32(CamXPlace, get32(CamXPlace) + get32(CamXSpeed));
    if (W16(CamXPlace + 2) >= 0x8000) put32(CamXPlace, 0);
    CameraX = W16(CamXPlace + 1);
    if (CamXLeast >= CameraX || CameraX >= 0x8000) CameraX = CamXLeast;
    if (CameraY >= 0x8000) CameraY = 0;
}
NATIVE(0x80C2DE, move_camera_x, RTS, 0) { move_camera_x(); }

/* $80C2BF */
static void move_camera(void)
{
    change_y_speed();
    W16(0x1A5B) = CamYSpeed;
    put32(CamYPlace, get32(CamYPlace) + get32(0x1A57));
    CameraY = W16(CamYPlace + 1);
    move_camera_x();
}
NATIVE(0x80C2BF, move_camera, RTS, 0) { ASSUME(KongLooked < 0x34); move_camera(); }

/* $80C3ED: the Kong in the middle, or one pixel beside it: nobody clears the carry here */
static void kong_x_goal(bool carry) { set_goal(0x1A5E, KongX(KongLooked) - 0x80 + carry); }
NATIVE(0x80C3ED, kong_x_goal, RTS, 0) { ASSUME(KongLooked < 0x34); kong_x_goal(cpu.c); }

/* $80C40A: the Kong 120 pixels below the picture's upper edge, one more when he is above the map */
static void kong_y_goal(void)
{
    bool above = MapHeightPixels < KongY(KongLooked);
    KongDepth = MapHeightPixels - KongY(KongLooked);
    set_goal(0x1A50, KongDepth - 0x78 - above);
}
NATIVE(0x80C40A, kong_y_goal, RTS, 0) { ASSUME(KongLooked < 0x34); kong_y_goal(); }

#define CAMERA_HELD     (W16(0x1929) & 1)               /* somebody else moves it, probably */

/* $80C2A5 */
static void follow_kong_vertical(void)
{
    if (CAMERA_HELD) return;
    look_at_kong();
    kong_x_goal(cpu.c);
    kong_y_goal();
    keep_goal_inside();
    move_camera();
}
NATIVE(0x80C2A5, follow_kong_vertical, RTS, 0) { follow_kong_vertical(); }

/* The other camera looks ahead to where the Kong looks. */
#define LOOKS_LEFT      0x4000
#define KongBob(k)      W16(0x1631 + (k))               /* open: something that moves the Kong's picture; only counts between -256 and -1 */
/* $80C456 */
static void kong_x_goal_ahead(void)
{
    set_goal(0x1A5E, KongX(KongLooked) - (KongAttr(KongLooked) & LOOKS_LEFT ? 0xA8 : 0x58));
}
NATIVE(0x80C456, kong_x_goal_ahead, RTS, 0) { ASSUME(KongLooked < 0x34); kong_x_goal_ahead(); }

/* $80C47C */
static void kong_y_goal_low(void)
{
    KongDepth = MapHeightPixels - KongY(KongLooked);
    u16 bob = KongBob(KongLooked);
    set_goal(0x1A50, KongDepth - (bob >= 0xFF00 ? bob : 0) - 0xB0);
}
NATIVE(0x80C47C, kong_y_goal_low, RTS, 0) { ASSUME(KongLooked < 0x34); kong_y_goal_low(); }

/* $80C42D */
static void follow_kong_ahead(void)
{
    if (CAMERA_HELD) return;
    look_at_kong();
    kong_x_goal_ahead();
    kong_y_goal_low();
    keep_goal_inside();
    W16(0x1B1D) = 3;
    W16(0x1B1F) = 4;
    glide();
    move_camera_x();
}
NATIVE(0x80C42D, follow_kong_ahead, RTS, 0) { follow_kong_ahead(); }

/* $80C4B3: when a level begins: the camera at once where it belongs, and the picture drawn: 33 columns from the left, as if the camera came from there */
static void draw_column_data(void) { original(0x818DFA, RTL); }
static void draw_row_data(void) { original(0x818CEF, RTL); }
static void column_to_vram(void) { original(0x81883F, RTL); }
static void finish_picture(void) { original(0x819489, RTL); }
static void limit_first_goal(void) { original(0xB8A909, RTL); }
static void start_vertical_camera(void)
{
    CamXLeast = 0;
    W16(0x1B25) = 0x0700;
    W16(0x1A5D) = 0;
    W16(0x1A5F) = 0;
    W16(0x1A4F) = 0;
    W16(0x1A51) = 0;
    look_at_kong();
    if (LevelKind == 3) { kong_x_goal(true); kong_y_goal(); }              /* the carry of this comparison */
    else { kong_x_goal_ahead(); kong_y_goal_low(); }
    limit_first_goal();
    keep_goal_inside();
    put32(CamYPlace, get32(0x1A4F));
    put32(CamXPlace, get32(0x1A5D));
    CameraY = CamYGoal;
    put32(CamXSpeed, 0);
    put32(0x1A57, 0);
    CameraX = CamXGoal - 0x0108;
    W16(0x0A75) = 8;
    W16(0x1A5B) = 0;
    for (int i = 0; i < 33; i++) {
        draw_column_data();
        column_to_vram();
        W16(0x0A75) = 8;
        CameraX += 8;
    }
    W16(0x08A7) = CameraY + 8;
    draw_row_data();
    draw_column_data();
    W16(0x08A5) = CameraX + 1;
    FrameCount = 0;
    finish_picture();
    W16(0x08A5)++;
}
NATIVE(0x80C4B3, start_vertical_camera, RTS, 0)
{
    /* banks of the level's map and of its blocks: $818C66 has set them from its tables ($818B96: all 14 are $C3 or more; $818BC0: $D0 or more, or 0, which it turns into $80).
     * Below that lie mirrors of the stack, which differs between C and original */
    ASSUME(W8(0xD5) >= 0xC0 && (W8(0xD6) >= 0xC0 || W8(0xD6) == 0x80));
    start_vertical_camera();
}

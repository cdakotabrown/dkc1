/* The camera of levels that go to the side. It follows a goal beside the Kong like a weight on a spring: the speed is taken nearer to what is missing, and a part of the
 * speed is added to the place. Levels that go up and down have their own (c/screens_levels.c). docs/levelrun.md */
#include "levelrun.h"

u32 get32(u16 at) { return W16(at) | (u32)W16(at + 2) << 16; }
void put32(u16 at, u32 v) { W16(at) = v; W16(at + 2) = v >> 16; }
u16 triangle(u16 t) { t &= 0x7F; return t & 0x40 ? t ^ 0x7F : t; }
static u32 halved(u32 v, u16 times)                     /* signed; the original counts down from `times`, so 0 would be 65536 times */
{
    ASSUME(times >= 1 && times <= 6);                   /* from the tables $809C5D (1-5) and $BCB0C1 (3-6), or constants */
    return (u32)((s32)v >> times);
}

/* $809BAE. The carry is not meant as a result, but $80C3ED adds it to a place. */
u16 which_kong(void)
{
    ASSUME(ActiveKong <= 2);                            /* 0, 1 or 2: who is played */
    return ActiveKong ? 2 * ActiveKong : 2;
}
static void which_kong_registers(void)
{
    cpu.y = which_kong();
    cpu.a = cpu.y == 2 && ActiveKong != 1 ? ActiveKong : cpu.y;
    if (ActiveKong) cpu.c = 0;
}
NATIVE(0x809BAE, which_kong, RTS, A | X | Y | C) { which_kong_registers(); }
NATIVE(0x809BAA, which_kong_far, RTL, A | X | Y | C) { which_kong_registers(); }

/* $809BBE: something heavy has landed: every fourth frame up and down in turn, and after each pair half as far */
static void run_shaking(void)
{
    if (FrameCount & 3) return;
    ShakeNow = ShakeForLayer = ShakeTurn & 0x8000 ? -ShakeSize : ShakeSize;
    ShakeTurn = ~ShakeTurn;
    if (ShakeTurn == 0) ShakeSize = ShakeSize < 2 ? 0 : ShakeSize - ShakeSize / 2;
}
NATIVE(0x809BBE, run_shaking, RTS, 0) { run_shaking(); }

/* $809C9D */
static void limit_camera(void)
{
    if ((s16)(CamLeftmost - CameraX) >= 0) { CameraX = CamLeftmost; CamXFraction = 0; }
    else if ((s16)(CamRightmost - CameraX) < 0) { CameraX = CamRightmost; CamXFraction = 0; }
    if (CameraY & 0x8000) { CameraY = 0; CamYFraction = 0; }
    else if (LevelLook != 9 && (s16)(0x0200 - CameraY) < 0) { CameraY = 0x0200; CamYFraction = 0; }
}
NATIVE(0x809C9D, limit_camera, RTS, 0) { limit_camera(); }

/* $809CDE: the goal lies behind the Kong by 3/32 of the speed in 1/256 pixel, that is: the faster it runs, the more of the way ahead is seen */
#define X_GAIN          W16(0x1B17)                     /* how often the missing speed is halved */
#define X_PART          W16(0x1B19)                     /* how often the speed is halved before it is added */
#define X_STEP_MOST     0x0800                          /* 8 pixels: one column of tiles in a frame can be drawn */
static void follow_x(u16 kong)
{
    ASSUME(kong < 0x34);
    put32(0x4C, get32(CamXGoal));                       /* nobody reads it any more: the code that did stands behind this, at $809D45, and is jumped over */
    u16 ahead = (s16)-OBJ_SPEED_X(kong) >> 4;
    ahead += ((s16)ahead >> 1) + 0x80;                  /* 0x80: half a picture */
    W16(0x76) = ahead;
    u16 fraction = OBJ_FRAC_X(kong);
    u16 goal = OBJ_X(kong) - ahead + CamAhead + (OBJ_X(kong) >= ahead);     /* the carry of the subtraction gets in: one pixel */
    W8(CamXGoal) = fraction >> 8;
    W16(CamXGoal + 1) = goal;
    W8(CamXGoal + 3) = goal >= 0xE800 ? 0xFF : 0;       /* left of the level */

    u32 missing = get32(CamXGoal) - get32(CamXPlace) - get32(CamXSpeed);
    u32 speed = get32(CamXSpeed) + halved(missing, X_GAIN);
    put32(CamXSpeed, speed);
    bool back = speed >> 31;
    ASSUME(X_PART >= 1 && X_PART <= 5);
    u32 step = (back ? -speed : speed) >> X_PART;
    if ((s16)(X_STEP_MOST - (u16)step) < 0) step = (step & 0xFFFF0000) | X_STEP_MOST;
    if (back) step = -step;
    put32(0x76, step);
    CamStepX = step >> 8;
    put32(CamXPlace, get32(CamXPlace) + step);
    W16(0x088A) = W16(CamXPlace);
    W8(0x088C) = W8(CamXPlace + 2);
}
NATIVE(0x809CDE, follow_x, RTS, 0) { follow_x(cpu.y); }

/* $80A152: the zones of the level say how high and low the camera may go */
static u16 limit_y(u16 y) { y = limit_camera_y(y); cpu.db = 0x80; return y; }
NATIVE(0x80A152, limit_y, RTS, A) { cpu.a = limit_y(cpu.a); }

/* $809FA8: the Kong shall stand 160 pixels below the picture's upper edge */
#define KEEP_HEIGHT     0x0008                          /* GameFlags: look at the Kong itself; otherwise at the ground below it */
static void look_y(u16 kong)
{
    ASSUME(kong < 0x34);
    CurObject = kong;
    W16(CamYGoal) = 0x80;
    W16(CamYGoal + 2) = 0;
    KongDepth = ScreenBottom - OBJ_Y(kong);
    u16 depth = KongDepth;
    if (!(GameFlags & KEEP_HEIGHT) && !(OBJ_GROUND_Y(kong) & 0x8000)) {
        if ((u16)(KongDepth - CameraY) < 0x30) depth = KongDepth = CameraY;     /* high up in the picture: go up as far as the Kong is above that line */
        else depth -= OBJ_GROUND_GAP(kong);
    }
    u16 goal = limit_y(depth - 0xA0);
    W8(CamYGoal + 3) = goal & 0x8000 ? 0xFF : 0;
    W16(CamYGoal + 1) = goal;
}
NATIVE(0x809FA8, look_y, RTS, 0) { look_y(cpu.y); }

/* $80A06C */
#define Y_GAIN          W16(0x1B1D)
#define Y_PART          W16(0x1B1F)
static void glide_y(void)
{
    u16 gain, part;
    s16 below = KongDepth - CameraY;                    /* the Kong's place in the picture */
    if (GameFlags & KEEP_HEIGHT) { gain = 1; part = 2; }
    else if ((s16)(below - 0x40) < 0 || ((s16)(below - 0xD0) < 0 && (s16)(OBJ_SPEED_Y(CurObject) - 0xFA00) >= 0)) { gain = Y_GAIN; part = Y_PART; }
    else if (LevelLook == 9) { gain = 2; part = 3; }
    else { gain = 3; part = 4; }                        /* it is about to leave the picture below, or falls fast */

    u32 way = get32(CamYGoal) - get32(CamYPlace);
    if (way < 0x20) way = 0;                            /* near enough */
    put32(CamYWay, way);
    u32 speed = get32(CamYSpeed) + halved(way - get32(CamYSpeed), gain);
    put32(CamYSpeed, speed);
    u32 step = halved(speed, part) + (s16)ShakeNow;
    ShakeNow = 0;
    s16 low = step;                                     /* only the low word is limited */
    if (low >= 0 ? low >= 0x0801 : (s16)(low - 0xF800) < 0) step = (step & 0xFFFF0000) | (low >= 0 ? 0x0800 : 0xF800);
    put32(0x76, step);
    put32(CamYPlace, get32(CamYPlace) + step);
    CameraY = W16(CamYPlace + 1);
    CamStepY = step >> 8;
}
NATIVE(0x80A06C, glide_y, RTS, 0) { ASSUME(CurObject < 0x34); glide_y(); }
static void follow_y(u16 kong) { look_y(kong); glide_y(); }
NATIVE(0x80A069, follow_y, RTS, 0) { follow_y(cpu.y); }

/* $809BFA: once per frame */
#define HURRY           0x0080                          /* GameFlags: the camera has been left behind and catches up; probably when the Kongs change places */
#define HurryFrames     W16(0x1B1B)
#define LookAtOnce      W16(0x1E29)                     /* another object than the Kong, for one frame */
void run_camera(void)
{
    run_shaking();
    if (ObjectsWait & 0x8001) return;
    u16 kong = which_kong();
    if (LookAtOnce == 0 && GameFlags & HURRY) {
        GameFlags &= ~HURRY;
        if (HurryFrames != 15) HurryFrames++;
        ASSUME(HurryFrames < 16);
        X_GAIN = rom16(0x809C5D + 4 * HurryFrames);     /* 16 pairs: softer at first, then harder */
        X_PART = rom16(0x809C5F + 4 * HurryFrames);
    } else {
        if (LookAtOnce) { kong = LookAtOnce; LookAtOnce = 0; }
        HurryFrames = 0;
        X_GAIN = 3;
        X_PART = 5;
    }
    follow_x(kong);
    follow_y(kong);
    limit_camera();
}
NATIVE(0x809BFA, run_camera, RTS, 0) { run_camera(); }

/* ---- the first picture of a level ---- */
/* bank $81 draws the edge that the camera comes to (area rest): a column or a row of blocks into a buffer, and that buffer to VRAM */
static void start_camera_vertical(void)   { original(0x80C4B3, RTS); }         /* screens: c/screens_levels.c */

#define TORCH_MINE      0x2E                            /* the only level with a second layer that is as wide as the first */
static bool goes_up_and_down(void) { return LevelLook == 3 || LevelLook == 9; }
/* $809F6F */
static bool has_two_layers(void) { return level_of_room(LevelNumber) == TORCH_MINE; }
NATIVE(0x809F6F, has_two_layers, RTS, C) { cpu.c = has_two_layers(); }

/* $809F30, $809F4F */
static void read_row_any(void)
{
    if (!goes_up_and_down()) {
        if (!has_two_layers()) { fetch_map_row(); return; }
        fetch_map_both_layers();                             /* and, a slip that does no harm, the next one as well */
    }
    fetch_wide_map_row();
}
static void read_column_any(void)
{
    if (goes_up_and_down()) fetch_wide_map_column();
    else if (has_two_layers()) fetch_map_both_layers();
    else fetch_map_column();
}
/* $818C66 sets the map (addresses: $818B94), c/loader_level.c the look with it: the looks 3 and 9 have the maps 5 and 8, which are stored in rows, and no other look has them */
static bool map_is(int map) { return MapAddress == rom16(0x818B94 + 3 * map) && MapBank == rom8(0x818B96 + 3 * map); }
static void assume_look_of_map(void)
{
    ASSUME(LevelLook <= 13);
    ASSUME((LevelLook == 3) == map_is(5) && (LevelLook == 9) == map_is(8));
}
NATIVE(0x809F30, read_row_any, RTS, 0) { assume_look_of_map(); read_row_any(); }
NATIVE(0x809F4F, read_column_any, RTS, 0) { assume_look_of_map(); read_column_any(); }

/* $809F7E: the ship has no scrolling map: its whole width is drawn once, 66 columns */
static void draw_ship(void)
{
    CameraY = 0;
    CamYFraction = 0;
    CamStepX = 8;
    for (CameraX = 0xFEF8; CameraX != 0x0100; CameraX += 8) { fetch_map_column(); send_map_column(); CamStepX = 8; }
    CameraX = 0;
}
NATIVE(0x809F7E, draw_ship, RTS, 0) { assume_look_of_map(); ASSUME(LevelLook != 3 && LevelLook != 9); draw_ship(); }          /* only called for level 104 */

/* $809E2C */
#define HOUSE           0x5C
#define SHIP            0x68
void start_camera(void)
{
    assume_look_of_map();
    if (LevelNumber == HOUSE) return;
    if (LevelLook == 3 || (LevelLook == 9 && !(LevelFlags & 0x0020))) { start_camera_vertical(); return; }
    original(0xBCB062, RTL);                            /* level_borders() of the loader: it leaves both in registers */
    CamLeftmost = cpu.a;
    CamRightmost = cpu.y;
    X_GAIN = X_PART = 1;
    HurryFrames = 0;
    OBJ_GROUND_GAP(2) = OBJ_GROUND_GAP(4) = 0xFFFF;
    u16 kong = which_kong();
    CurObject = kong;
    u16 speed = OBJ_SPEED_X(kong);
    OBJ_SPEED_X(kong) = 0;
    OBJ_GROUND_GAP(kong) = 0;
    CamAhead = 0x30;
    follow_x(kong);                                     /* only for the goal */
    OBJ_SPEED_X(kong) = speed;
    put32(CamXPlace, get32(CamXGoal));
    CameraX = W16(CamXGoal + 1);
    CamXFraction = 0;
    look_y(kong);
    CameraY = W16(CamYGoal + 1);
    limit_camera();
    put32(CamYGoal, 0x80);
    put32(CamXGoal, 0x80);
    put32(CamYPlace, 0x80);
    put32(CamXPlace, 0x80);
    W16(CamYGoal + 1) = W16(CamYPlace + 1) = CameraY;

    CameraX -= 0x0100;                                  /* as if it came from the left: 32 columns */
    CamStepX = 8;
    CamStepY = 1;
    for (int i = 0; i < 32; i++) {
        read_column_any();
        if (has_two_layers()) send_map_column_2();
        send_map_column();
        CamStepX = 8;
        CameraX += 8;
    }
    RowSent = CameraY + 8;                          /* the row drawn last: another one than now, so that the first is drawn */
    read_row_any();
    read_column_any();
    W16(CamXGoal + 1) = W16(CamXPlace + 1) = CameraX;
    put32(CamXSpeed, 0);
    if (LevelNumber == SHIP) draw_ship();
}
NATIVE(0x809E2C, start_camera, RTS, 0) { start_camera(); }

/* A level's frame. The step ($809723 RunLevel) calls two routines from the table $80C56C: first what is sent in the vblank (c/levelrun_vblank.c), then the logic, for each kind of scenery one.
 *
 * Each of the 18 begins with the pads and all objects. A Kong's death or a finished level begins the map or another screen from inside of an object, and Select in the pause does the same: the
 * original sets up a new stack and never comes back here. original() then drops the C that called (docs/TRAPS.md), so nothing may stand behind such a call that the original does before it.
 * What follows the objects has a name of its own (frame_...): it was the first part to be ported, and the comparison sees it in every frame, also in those whose beginning does not return. */
#include "levelrun.h"

/* others' routines */
static void run_flicker(void)           { original(0x80B79F, RTS); }           /* screens: flicker_lights() */
static void run_swaying_light(void)     { original(0x80B8A8, RTS); }           /* screens: sway() */

static void draw_all(void)      { draw_sprites(); draw_ropes(); run_bananas(); hide_unused_sprites(); }
static void draw_no_ropes(void) { draw_sprites(); run_bananas(); hide_unused_sprites(); }
static void follow_and_read(void) { run_camera(); fetch_map(); }

/* $809ADB: four scroll values of the far clouds for an HDMA table: 1/16, 2/16, 3/16, 4/16 of the way; not in the rain, which has the table for itself */
static void scroll_clouds(void)
{
    if (EffectNow & 1) return;
    W16(0x0698) = 0;
    u16 part = CameraX << 4;                            /* 1/16 of the camera's x, in 1/256 pixel */
    W16(0x4C) = part;
    u16 at = W16(0x088A) >> 3;                          /* the camera's fraction and the low byte of its x */
    for (int i = 0; i < 4; i++, at += part) W8(0x0698 + 3 * i) = at >> 8;
}
NATIVE(0x809ADB, scroll_clouds, RTS, 0) { scroll_clouds(); }

static void frame_jungle(void)
{
    follow_and_read();
    draw_all();
    fade_and_weather();
    follow_weather();
    scroll_clouds();
}
static void frame_cave(void)                            /* and the treasure below the house */
{
    follow_and_read();
    if (LevelFlags & 0x0004) place_fire_light();
    draw_all();
    fade_and_weather();
    run_flicker();
}
static void frame_water(void)
{
    original(0x80C2A5, RTS);                            /* screens: follow_kong_vertical() */
    fetch_wide_map();
    if (BubbleTile == 0) make_quiet_without_tiles(0x8CCD);             /* probably the object that gets the bubbles their tiles */
    draw_no_ropes();
    run_water();
    run_bubbles();
    fade_and_weather();
}
static void frame_snow(void)
{
    follow_and_read();
    draw_all();
    follow_weather();
    fade_and_weather();
}
static void frame_mine(void)       { follow_and_read(); draw_all(); fade_and_weather(); run_flicker(); }
static void frame_torches(void)    { run_camera(); fetch_map_both_layers(); draw_no_ropes(); fade_and_weather(); }
static void frame_lamps(void)      { follow_and_read(); draw_no_ropes(); fade_and_weather(); run_flicker(); run_swaying_light(); }
static void frame_mist(void)       { follow_and_read(); place_fire_light(); draw_all(); fade_and_weather(); run_mist(); }
static void frame_dark_mine(void)
{
    follow_and_read();
    draw_all();
    if (W16(0x00FC) & 0x8000) original(0xBFFD71, RTL);  /* a sound asked for with $80xx ($BEE34A): played in the next frame that divides by 8 */
    fade_and_weather();
    run_flicker();
    run_swaying_light();
}
static void frame_factory(void)                         /* and the temple */
{
    follow_and_read();
    if (LevelFlags & 0x0004) place_fire_light();          /* no level with this scenery has the flag */
    draw_all();
    fade_and_weather();
}
static void frame_ice(void)
{
    if (LevelFlags & 0x0020) run_camera();              /* a bonus room */
    else original(0x80C42D, RTS);                       /* screens: follow_kong_ahead() */
    fetch_wide_map();
    draw_all();
    run_sparks();
    fade_and_weather();
}
static void frame_dark_factory(void)                    /* what is not lit does not exist: $BF845F takes the types of the objects away while they are drawn, $B8840C gives them back */
{
    follow_and_read();
    original(0xBF845F, RTL);
    draw_sprites();
    restore_types();
    draw_ropes();
    run_bananas();
    hide_unused_sprites();
    fade_and_weather();
}
static void frame_trees(void)      { follow_and_read(); draw_all(); fade_and_weather(); }    /* village, forest, bosses */
/* $809A30: here the camera's height is kept over the objects and the camera: it belongs to the waves (vblank_ship) */
static void frame_ship(void)
{
    if (ShakeForLayer) ShakeForLayer = (s16)ShakeForLayer >> 9;                         /* only the sign is left */
    draw_sprites();
    show_false_credits();
    if (SwayX) draw_sprite_at(SwayX, 0x10A0, 0x0E10);
    run_bananas();
    hide_unused_sprites();
    /* the deck: 128 lines, each scrolled a little less than the one below, the same up and down from the middle.
     * x is counted with its bytes changed over: 1/256 pixel above, pixels below */
    u16 x = CameraX >> 2;
    W16(0x6C) = x;
    W16(0x4C) = ~((x >> 2) + CameraX);
    for (int i = 0; i < 64; i++) {
        W16(0x10201 + 3 * i) = x;
        W16(0x103E1 - 3 * i) = x;
        u16 sum = (u16)(x << 8 | x >> 8) + W16(0x4C);
        x = sum << 8 | sum >> 8;
    }
    fade_and_weather();
}
static void frame_house(void)
{
    run_camera();
    draw_sprites();
    show_cast_name();
    hide_unused_sprites();
    fade_and_weather();
}
NATIVE(0x809745, frame_jungle, RTS, 0)       { frame_jungle(); }
NATIVE(0x809773, frame_cave, RTS, 0)         { frame_cave(); }
NATIVE(0x8097A9, frame_water, RTS, 0)        { frame_water(); }
NATIVE(0x8097DE, frame_snow, RTS, 0)         { frame_snow(); }
NATIVE(0x809807, frame_mine, RTS, 0)         { frame_mine(); }
NATIVE(0x80983C, frame_torches, RTS, 0)      { frame_torches(); }
NATIVE(0x80985D, frame_lamps, RTS, 0)        { frame_lamps(); }
NATIVE(0x809887, frame_mist, RTS, 0)         { frame_mist(); }
NATIVE(0x8098B2, frame_dark_mine, RTS, 0)    { frame_dark_mine(); }
NATIVE(0x8098E7, frame_factory, RTS, 0)      { frame_factory(); }
NATIVE(0x809917, frame_temple, RTS, 0)       { frame_factory(); }
NATIVE(0x80994A, frame_ice, RTS, 0)          { frame_ice(); }
NATIVE(0x80997F, frame_dark_factory, RTS, 0) { frame_dark_factory(); }
NATIVE(0x8099AE, frame_village, RTS, 0)      { frame_trees(); }
NATIVE(0x8099D2, frame_forest, RTS, 0)       { frame_trees(); }
NATIVE(0x8099F6, frame_boss, RTS, 0)         { frame_trees(); }
NATIVE(0x809A30, frame_ship, RTS, 0)         { frame_ship(); }
NATIVE(0x809ACA, frame_house, RTS, 0)        { frame_house(); }

/* ==== the pause ==== */
#define PAUSED          0x0040                          /* GameFlags */
#define SELECT          0x2000                          /* the pad */
#define START           0x1000
#define PauseTime      W16(0x1E33)                     /* set to 16 when the pause begins ($BFBF65), so that the same press does not end it */
#define LevelOnWay      W16(0x0563)                     /* the place of the map that the level was entered from */
#define PLACE_OF_1      0xEA                            /* stands for level 1 */

/* $809B86 */
static void end_pause(void)
{
    W16(0x1E43) = 0;
    GameFlags &= ~PAUSED;
    effect_voice_6(0x2D);
}
NATIVE(0x809B86, end_pause, RTS, 0) { end_pause(); }
/* $809B9A */
static void forget_ways_back(void) { for (u16 p = 0x0559; p <= 0x0561; p += 2) W16(p) = 0; }
NATIVE(0x809B9A, forget_ways_back, RTS, 0) { forget_ways_back(); }

/* $809B0D: Start goes on. Select leaves a level that was finished before, but not a boss, the ship or a room */
static void run_pause(void)
{
    FrameCount--;                                       /* the frame has counted it already */
    if (!(--PauseTime & 0x8000)) {
        if (PadPressed & START) PauseTime = 16;
        return;
    }
    PauseTime = 0xFFFF;
    if (!(PadPressed & (START | SELECT))) return;
    if (PadPressed & START) { end_pause(); return; }
    if (LevelNumber == 0x68 || LevelNumber >= 0xE0 || LevelFlags & 0x0400) return;
    u16 level = LevelOnWay == PLACE_OF_1 ? 1 : LevelOnWay;
    ASSUME(level < 256);                                /* a number of a level: LevelMarks has a byte for each */
    if (!(W16(0x0583 + level) & 1)) return;
    AnimalKind = 0;
    W16(0x0518) = 0;
    ANIMAL_OF(2) = 0;
    ANIMAL_OF(4) = 0;
    forget_ways_back();
    GameFlags &= ~PAUSED;
    LevelOnMap = LevelNumber = LevelOnWay;
    CollectedLevel = 0;
    original(0x80E1BE, RTS);                            /* the map: does not come back */
}
NATIVE(0x809B0D, run_pause, RTS, 0) { run_pause(); }

/* ==== the logic of a frame ==== */
/* false: the frame belongs to the pause */
static bool begin_frame(void)
{
    read_pads();
    if (!(GameFlags & PAUSED)) return true;
    run_pause();
    return false;
}
/* The jump table of the types, $BF817C, has 121 entries. What would be the next one leads into the middle of other code, which reads the stack. */
static void assume_objects(void)
{
    for (u16 o = 2; o < 0x74; o += 2) ASSUME(OBJ_TYPE(o) < 121);
    /* Type $70 (the bosses and what they throw, $B6D957) jumps through a table of 15 states, $B6D961-$B6D97E; behind it stands code. An invented state $FFCD led to
     * $B6BD9D, a `plb` whose push was never made: a byte of a return address became the data bank, and those bytes differ under C (logic_boss, recording
     * playlevel227, seed 17). The type's own C says the same, but it is not in force when this file is checked alone. */
    for (u16 o = 2; o < 0x74; o += 2) ASSUME(OBJ_TYPE(o) != 0x70 || OBJ_STATE(o) < 15);
    /* whose turn: 0 or 1. Its writers clear it ($80BA43), turn its lowest bit over ($B89376, $B89380, $B893C3, $B8960F) or store bit 1 of ActiveKong shifted down ($BFB2D5).
     * RunButtons ($BFB310) takes the pad's words at $0504 + 2 * turn: an invented $FE72 made it read the stack's page, which holds other return addresses under C
     * (logic_forest forced in level 150: the Kong's buttons differed) */
    ASSUME(TwoPlayerTurn < 2);
    for (u16 o = 2; o < 6; o += 2) ASSUME((OBJ_TYPE(o) != 1 && OBJ_TYPE(o) != 2) || OBJ_STATE(o) < 87);     /* a Kong jumps through $BF84CA by its state; the table ends at $BF8578 */
    /* Nothing is said here about OBJ_ANIM_PLACE: only an object with a running animation has a script's address there, and the code that steps it says so itself
     * (c/objects_anim.c, in_scripts). Others use the word as they like: the last boss's list of moves stood at $0110 in the recording beatlast, which an ASSUME
     * "below $100 or in the ROM" here refused in real calls until 2026-12-24 23:30. */
    for (u16 i = 0; i < 0x34; i += 2) ASSUME(W16(0x0AB1 + i) < 0x34 && W16(0x0AB1 + i) % 2 == 0);          /* DrawOrder: $80A202 fills it with the slots 0-$32; the sorting ($B88477) and $B6E7DC only exchange two entries. With $F5xx there the drawing reads below the stack's pointer (level 171, seed 82) */
}
/* all objects: a call that may not come back */
static void run_all_objects(void)
{
    /* The map of blocks is one of the 14 of $818C66: that routine is the only one in the listing that stores MapBank ($D5), the addresses of blocks and shapes, their
     * count and the terrain's routine; MapAddress is also moved to the second layer and back by $818B6B. An invented bank $26 made the look at the ground
     * ($818103, `lda [MapAddress],y`) read $26:01EE, the stack in use, which holds other return addresses under C (logic_cave, recording playlevel1, seed 13). */
    assume_level_map();
    make_objects();
    assume_objects();
    run_objects();
}
static void logic(void (*rest)(void))
{
    if (!begin_frame()) return;
    run_all_objects();
    rest();
}
/* $809821: the plain mines and the one of torches have a sound that must stop in the pause */
static void logic_with_sound(void (*rest)(void))
{
    read_pads();
    if (GameFlags & PAUSED) {
        W16(0x13769) = 0;
        effect_voice_4(0);
        run_pause();
        return;
    }
    run_all_objects();
    rest();
}
static void logic_ship(void)                            /* the camera's height belongs to the waves: vblank_ship() */
{
    if (!begin_frame()) return;
    u16 y = CameraY, fraction = CamYFraction;
    run_all_objects();
    run_camera();
    CamYFraction = fraction;
    CameraY = y;
    frame_ship();
}
#define SECOND_HOUSE    0x5E                            /* no pads and no pause there */
static void logic_house(void)
{
    if (LevelNumber != SECOND_HOUSE && !begin_frame()) return;
    run_all_objects();
    frame_house();
}
NATIVE(0x809738, logic_jungle, RTS, 0)       { logic(frame_jungle); }
NATIVE(0x809766, logic_cave, RTS, 0)         { logic(frame_cave); }
NATIVE(0x80979C, logic_water, RTS, 0)        { logic(frame_water); }
NATIVE(0x8097D1, logic_snow, RTS, 0)         { logic(frame_snow); }
NATIVE(0x8097FA, logic_mine, RTS, 0)         { logic_with_sound(frame_mine); }
NATIVE(0x80982F, logic_torches, RTS, 0)      { logic_with_sound(frame_torches); }
NATIVE(0x809850, logic_lamps, RTS, 0)        { logic(frame_lamps); }
NATIVE(0x80987A, logic_mist, RTS, 0)         { logic(frame_mist); }
NATIVE(0x8098A5, logic_dark_mine, RTS, 0)    { logic(frame_dark_mine); }
NATIVE(0x8098DA, logic_factory, RTS, 0)      { logic(frame_factory); }
NATIVE(0x80990A, logic_temple, RTS, 0)       { logic(frame_factory); }
NATIVE(0x80993D, logic_ice, RTS, 0)          { logic(frame_ice); }
NATIVE(0x809972, logic_dark_factory, RTS, 0) { logic(frame_dark_factory); }
NATIVE(0x8099A1, logic_village, RTS, 0)      { logic(frame_trees); }
NATIVE(0x8099C5, logic_forest, RTS, 0)       { logic(frame_trees); }
NATIVE(0x8099E9, logic_boss, RTS, 0)         { logic(frame_trees); }
NATIVE(0x809A10, logic_ship, RTS, 0)         { logic_ship(); }
NATIVE(0x809AB6, logic_house, RTS, 0)        { logic_house(); }

/* $809723: the step of a level's frame */
#define LEVEL_ROUTINES  0x80C56C                        /* 230 pairs: vblank, logic */
/* What the step relies on, at its entry. Also for a caller whose C hands the step to the original's code (the frame of a level, c/frames_kernel.c): an invented state that
 * breaks one of these is no test case there either. */
void assume_level_step(void)
{
    ASSUME(LevelNumber < 230);
    /* the bank of the map's blocks: $818C66 takes it from the table of the 14 maps ($818BC0), 0 there meaning $80; the two maps in rows have $D0 and $E1. An invented $07
     * made the map's code read the console's registers as blocks (recording travel167: a Kong's X came out as $21, $2E or $3B) */
    ASSUME(BlocksBank == 0x80 || BlocksBank == 0xD0 || BlocksBank == 0xE1);
    assume_objects();
    assume_queues();
}
static void run_level(void)
{
    assume_level_step();
    u32 pair = LEVEL_ROUTINES + 4 * LevelNumber;
    original(0x800000 | rom16(pair), RTS);
    original(0x800000 | rom16(pair + 2), RTS);          /* may not come back */
}
NATIVE(0x809723, run_level, RTS, 0) { run_level(); }

/* Animations of the screens outside the levels (intro, title, map, Cranky, Funky, Candy, endings), $BCC3B8-$BCF0DB. docs/loader.md
 *
 * 39 scripts of records of 4 words: a routine, when it is called (0 never, 1 when the record begins, 2 in each frame), for how many frames, the picture.
 * Instead of frames: $FFFE = from the beginning again, $FFFF = go on with the animation that stands in place of the picture.
 * A script whose first record has 0 frames does not run by itself: OBJ_ANIM_PLACE is then the number of the record that is shown (the actor's routine sets it). */
#include "game.h"
#include "loader.h"

enum { SCRIPTS = 0xBCC3B8, SCRIPT_COUNT = 39, RECORD = 8, AGAIN = 0xFFFE, GO_TO = 0xFFFF, NEVER = 0, AT_BEGIN = 1, EACH_FRAME = 2 };
#define Script      W16(0x007A)
#define JustBegun   W16(0x006C)
/* the screens use these arrays in another way than the levels do (c/objects.h) */
#define OBJ_LIMIT_X(o)  W16(0x0F25 + (o))
#define OBJ_GRAVITY(o)  W16(0x0F8D + (o))       /* taken off the speed in each frame */
#define OBJ_COUNTDOWN(o) W16(0x10D1 + (o))      /* frames left */
#define OBJ_ANIMATION(o) W16(0x1105 + (o))      /* wanted: number * 2 */
#define OBJ_ANIM_RUNS(o) W16(0x1139 + (o))      /* the one that runs */

static u16 script_word(u16 place, u16 i) { return rom16(0xBC0000 | (u16)(Script + place + 2 * i)); }
static void check_object(u16 object) { ASSUME(object < 2 * OBJECT_COUNT && object % 2 == 0); }     /* an offset in the arrays of objects */

/* 37 small routines, below. They are called by address, since that is what the script holds. */
static void call_routine(u16 object, u16 place)
{
    u16 when = script_word(place, 1);
    if (!(when == EACH_FRAME || (when == AT_BEGIN && JustBegun))) return;
    W16(0x007C) = script_word(place, 0);
    cpu.x = object;
    original(0xBC0000 | W16(0x007C), RTS);
}

static void begin_record(u16 object, u16 place)
{
    OBJ_ANIM_PLACE(object) = place;
    OBJ_COUNTDOWN(object) = script_word(place, 2);
    JustBegun = 1;
}

/* $BCEFCA: one frame */
void run_animation(u16 object)
{
    check_object(object);
    cpu.db = 0xBC;                              /* the routines of the scripts run with it */
    for (;;) {                                  /* once more after each GO_TO */
        JustBegun = 0;
        ASSUME(OBJ_ANIMATION(object) < 2 * SCRIPT_COUNT && OBJ_ANIMATION(object) % 2 == 0);
        bool other = OBJ_ANIMATION(object) != OBJ_ANIM_RUNS(object);
        if (other) {
            OBJ_ANIM_PLACE(object) = 0;
            OBJ_ANIM_RUNS(object) = OBJ_ANIMATION(object);
        }
        Script = rom16(SCRIPTS + OBJ_ANIMATION(object));
        u16 frames, place;

        if (script_word(0, 2) == 0) {           /* a list of pictures to choose from */
            call_routine(object, OBJ_ANIM_PLACE(object) * RECORD & 0x0FF8);
            place = OBJ_ANIM_PLACE(object) * RECORD & 0x0FF8;
            frames = script_word(place, 2);
            if (frames != GO_TO) {
                if (frames == AGAIN) OBJ_COUNTDOWN(object) = OBJ_ANIM_PLACE(object) = place = 0;
                OBJ_PICTURE(object) = script_word(place, 3);
                break;
            }
        } else {
            if (other) begin_record(object, 0);
            else if (--OBJ_COUNTDOWN(object) & 0x8000) {
                ASSUME(OBJ_ANIM_PLACE(object) < 0x0FF8 && OBJ_ANIM_PLACE(object) % RECORD == 0);   /* the longest script has less than 512 records */
                begin_record(object, OBJ_ANIM_PLACE(object) + RECORD);
            }
            for (;;) {
                place = OBJ_ANIM_PLACE(object) & 0x0FF8;
                if (script_word(place, 2) < AGAIN) OBJ_PICTURE(object) = script_word(place, 3);
                call_routine(object, place);
                place = OBJ_ANIM_PLACE(object) & 0x0FF8;
                frames = script_word(place, 2);
                if (frames != AGAIN) break;
                begin_record(object, 0);
            }
            if (frames != GO_TO) break;
        }
        OBJ_ANIMATION(object) = script_word(place, 3);
    }
    cpu.x = object;
    cpu.db = 0x80;                              /* not the caller's: the original pushes $80 for its last `plb` (all callers come with $80) */
}
NATIVE(0xBCEFCA, run_animation, RTL, X) { run_animation(cpu.x); }

/* ---- the routines of the scripts ------------------------------------------------------------------------------ */

static void play_effect(u16 effect) { cpu.a = effect; original(0xBFFB71, RTL); }                /* voice 5 */
static void play_effect_voice_6(u16 effect) { cpu.a = effect; original(0xBFFB8F, RTL); }
#define ROUTINE(o) u16 o = cpu.x; check_object(o)

/* sounds */
NATIVE(0xBCC488, show_effect_59, RTS, X) { play_effect(0x59); }
NATIVE(0xBCC490, show_effect_2e, RTS, X) { play_effect(0x2E); }
NATIVE(0xBCCB41, show_effect_40, RTS, X) { play_effect(0x40); }
NATIVE(0xBCD368, show_effect_42_voice_6, RTS, X) { play_effect_voice_6(0x42); }
NATIVE(0xBCD370, show_effect_59_voice_6, RTS, X) { play_effect_voice_6(0x59); }
NATIVE(0xBCE7D4, show_effect_4a_voice_6, RTS, X) { play_effect_voice_6(0x4A); }
NATIVE(0xBCE7DC, show_effect_28, RTS, X) { play_effect(0x28); }
NATIVE(0xBCE9EE, show_effect_3f_voice_6, RTS, X) { play_effect_voice_6(0x3F); }
NATIVE(0xBCEDB3, show_effect_14, RTS, X) { play_effect(0x14); }

/* $BCC484 */
NATIVE(0xBCC484, show_stop_sideways, RTS, X) { ROUTINE(o); OBJ_SPEED_X(o) = 0; }

/* $BCC8A4: the first object from this one on that has this type */
static bool find_type(u16 type, u16 *object)
{
    for (; OBJ_TYPE(*object) != type; ) if ((*object += 2) == 2 * OBJECT_COUNT) return false;
    return true;
}
NATIVE(0xBCC8A4, find_type, RTS, X | Y | Z) { check_object(cpu.y); cpu.z = find_type(cpu.a, &cpu.y); }

/* $BCC84E: throws something to the left, to the one side and to the other by turns */
NATIVE(0xBCC84E, show_throw, RTS, X)
{
    ROUTINE(o);
    u16 thrown = 4;
    if (!find_type(0, &thrown)) return;
    OBJ_TYPE(thrown) = 0x1A;
    OBJ_X(thrown) = OBJ_X(o) - 0x1C;
    OBJ_LAYER(thrown) = 0x0110;
    OBJ_Y(thrown) = OBJ_Y(o) + 0x20;
    OBJ_SPEED_X(o) = (OBJ_SPEED_X(o) + 0x20) & 0x20;    /* the thrower does not move: a switch between two pictures of the thing */
    OBJ_ATTR(thrown) = OBJ_SPEED_X(o) + 0x0220 + OBJ_ATTR(o);
    OBJ_ANIMATION(thrown) = 0x4A;
    OBJ_SPEED_X(thrown) = -0x0C00;
}

/* $BCC8B3, $BCE920: the object is gone */
static void end_object(u16 o) { OBJ_TYPE(o) = 0; OBJ_LOADED(o) = 0; OBJ_ANIM_RUNS(o) = 0; }
NATIVE(0xBCC8B3, show_end_object, RTS, X) { ROUTINE(o); end_object(o); }
NATIVE(0xBCE920, show_end_object_too, RTS, X) { ROUTINE(o); end_object(o); }

/* $BCCE4F: both Kongs begin to run to the left */
NATIVE(0xBCCE4F, show_run_off, RTS, X)
{
    ROUTINE(o);
    OBJ_TYPE(o) = 0x1C;
    OBJ_SPEED_X(0) = OBJ_SPEED_X(2) = o;
    OBJ_LIMIT_X(0) = OBJ_LIMIT_X(2) = -0x0200;
}
NATIVE(0xBCCF91, show_turn_round, RTS, X) { ROUTINE(o); OBJ_ATTR(o) ^= 0x4000; }
NATIVE(0xBCCF9B, show_jump, RTS, X) { ROUTINE(o); OBJ_TYPE(o) = 0x14; OBJ_SPEED_Y(o) = 0x2600; }
NATIVE(0xBCD886, show_first_changes, RTS, X) { if (OBJ_ANIMATION(0) == 0x32) OBJ_ANIMATION(0) = 0x28; }
NATIVE(0xBCDA55, show_redraw_map, RTS, X) { W16(0x057D) |= 0x0080; }
NATIVE(0xBCDA5C, show_next_but_one, RTS, X) { ROUTINE(o); if (W16(0x0028) >= 0x90) OBJ_ANIMATION(o) += 4; }

/* $BCE11C: comes down: first lets go of something, then lands and throws the first one up */
NATIVE(0xBCE11C, show_land_on_first, RTS, X)
{
    ROUTINE(o);
    if ((u16)(OBJ_Y(o) - 0x88) < 8) {
        OBJ_X(8) = 0x5C68;
        OBJ_TYPE(8) = 4;
        OBJ_Y(8) = 0x70;
        OBJ_ANIMATION(8) = 0x16;
        play_effect(0x08);
    }
    if (OBJ_Y(o) >= 0x70) return;
    OBJ_SPEED_Y(o) = 0x0C00;
    OBJ_COUNTDOWN(o) = 0;
    OBJ_COUNTDOWN(0) = 0;
    OBJ_GRAVITY(0) = 0x0180;
    OBJ_SPEED_Y(0) = 0x1800;
    OBJ_SPEED_X(0) = -0x0600;
}
NATIVE(0xBCE16E, show_begin_to_fall, RTS, X) { ROUTINE(o); OBJ_GRAVITY(o) = 0x00C0; }
NATIVE(0xBCE175, show_land, RTS, X)
{
    ROUTINE(o);
    if (OBJ_Y(o) >= 0x5F) return;
    OBJ_Y(o) = 0x60;
    OBJ_SPEED_Y(o) = 0;
    OBJ_GRAVITY(o) = 0;
    play_effect(0x4D);
}
NATIVE(0xBCE727, show_float_down, RTS, X) { ROUTINE(o); OBJ_GRAVITY(o) = 0x000C; play_effect_voice_6(0x63); }
NATIVE(0xBCE735, show_object_8_moves, RTS, X) { OBJ_TYPE(0x10) = 0x0C; play_effect(0x59); }
NATIVE(0xBCE743, show_stop_at_top, RTS, X)
{
    ROUTINE(o);
    if (!(OBJ_SPEED_Y(o) & 0x8000)) return;
    OBJ_SPEED_Y(o) = 0;
    OBJ_GRAVITY(o) = 0;
    OBJ_COUNTDOWN(o) = 0;
}
NATIVE(0xBCE752, show_rise, RTS, X) { ROUTINE(o); OBJ_TYPE(0x10) = 0x0E; OBJ_Y(o) = -0x30; OBJ_SPEED_Y(o) = 0x0400; OBJ_GRAVITY(o) = 0x000C; }
NATIVE(0xBCE76B, show_rise_slowly, RTS, X)
{
    ROUTINE(o);
    OBJ_Y(o) = -0x20;
    OBJ_SPEED_Y(o) = 0x01E0;
    OBJ_GRAVITY(o) = 0x0004;
    OBJ_SPEED_X(o) = 0;
    OBJ_X(o) = 0x5CD0;
}
NATIVE(0xBCE787, show_object_7_to_first, RTS, X) { OBJ_X(0x0E) = OBJ_X(0); OBJ_Y(0x0E) = OBJ_Y(0); OBJ_TYPE(0x0E) = 0x0C; }
NATIVE(0xBCE7A1, show_first_bounces, RTS, X)
{
    if (OBJ_Y(0) >= 0x60) return;
    OBJ_Y(0) = 0x61;
    OBJ_GRAVITY(0) = 0x0080;
    OBJ_SPEED_Y(0) = 0x0800;
}
NATIVE(0xBCE7BC, show_first_lands, RTS, X)
{
    if (OBJ_Y(0) >= 0x60) return;
    OBJ_Y(0) = 0x61;
    OBJ_SPEED_Y(0) = 0;
    OBJ_GRAVITY(0) = 0;
    OBJ_SPEED_X(0) = 0;
}
NATIVE(0xBCE9DA, show_hop, RTS, X) { ROUTINE(o); OBJ_SPEED_Y(o) = 0x0300; OBJ_GRAVITY(o) = 0x0010; play_effect(0x13); }

/* $BCEC94: lands on the gramophone (probably): everything there flies apart */
NATIVE(0xBCEC94, show_land_and_break, RTS, X)
{
    ROUTINE(o);
    if (OBJ_Y(o) >= 0x64) return;
    OBJ_Y(o) = 0x65;
    OBJ_SPEED_Y(o) = 0x1000;
    OBJ_COUNTDOWN(o) = 0;
    OBJ_ANIMATION(0) = 0x02;
    OBJ_TYPE(0) = 0x08;
    OBJ_SPEED_Y(0) = 0x1000;
    OBJ_SPEED_X(0) = -0x0200;
    OBJ_ANIMATION(2) = 0x12;
    OBJ_TYPE(0x02) = 0x0C;
    OBJ_TYPE(0x0A) = 0x0C;
    OBJ_TYPE(0x0C) = 0x0C;
    OBJ_TYPE(0x08) = 0x04;
    play_effect(0x0C);
}
NATIVE(0xBCECE3, show_bounce, RTS, X)
{
    ROUTINE(o);
    if (OBJ_Y(o) >= 0x64) return;
    OBJ_Y(o) = 0x65;
    OBJ_SPEED_Y(o) = 0x0800;
    OBJ_COUNTDOWN(o) = 0;
    play_effect(0x0D);
}
NATIVE(0xBCED02, show_come_to_rest, RTS, X)
{
    ROUTINE(o);
    if (OBJ_Y(o) >= 0x64) return;
    OBJ_Y(o) = 0x65;
    OBJ_SPEED_Y(o) = 0;
    OBJ_GRAVITY(o) = 0;
    OBJ_COUNTDOWN(o) = 0;
    play_effect(0x0D);
}
NATIVE(0xBCED21, show_other_palette, RTS, X) { ROUTINE(o); OBJ_ATTR(o) ^= 0x0800; OBJ_Y(o) += 0x10; }

/* $BCEE21: two pieces, left and right of it */
NATIVE(0xBCEE21, show_two_pieces, RTS, X)
{
    ROUTINE(o);
    OBJ_TYPE(2) = OBJ_TYPE(8) = 4;
    OBJ_X(2) = OBJ_X(o) + 0x10;
    OBJ_X(8) = OBJ_X(2) - 0x28;
    OBJ_Y(2) = OBJ_Y(o) + 0x10;
    OBJ_Y(8) = OBJ_Y(2) - 0x08;
    OBJ_ANIMATION(2) = OBJ_ANIMATION(8) = 0x2E;
    OBJ_ATTR(2) = 0x3620;
    OBJ_ATTR(8) = 0x36A0;
    OBJ_LAYER(2) = OBJ_LAYER(8) = 0x0102;
}
NATIVE(0xBCEE6B, show_land_and_rise, RTS, X)
{
    ROUTINE(o);
    if (!(OBJ_SPEED_Y(o) & 0x8000) || OBJ_Y(o) >= 0x60) return;
    OBJ_SPEED_Y(o) = 0;
    OBJ_GRAVITY(o) = 0;
    play_effect(0x4E);
    OBJ_COUNTDOWN(o) = 0;
    OBJ_SPEED_X(o) = 0;
    OBJ_SPEED_Y(o) = 0x0060;
    OBJ_ANIMATION(6) = 0x2C;
}

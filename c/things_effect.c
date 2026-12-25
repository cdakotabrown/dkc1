/* Things that only show an animation, and the last small routines of the range. docs/things.md, "Effects" */
#include "things.h"
#include "player.h"
#include "ground.h"

static u16 here(void) { ASSUME(IS_OBJECT(CurObject)); return CurObject; }
static u16 small_here(void) { ASSUME(CurObject < 0x74 && CurObject % 2 == 0); return CurObject; }

/* types $08, $17, $3A: until a command of their script removes them */
NATIVE(0xBFC940, run_animated, RTL, 0) { small_here(); step_animation(); }
NATIVE(0xBFD4DB, run_animated_17, RTL, 0) { small_here(); step_animation(); }
NATIVE(0xBFEA7B, run_animated_3a, RTL, 0) { small_here(); step_animation(); }
/* type $67; type $33 */
NATIVE(0xBFC938, run_animated_in_picture, RTL, 0) { small_here(); step_animation(); remove_if_out(); }
NATIVE(0xBFE3A2, run_animated_of_list, RTL, 0) { here(); step_animation(); put_back_if_out(); }
/* types $32 and $37, $3C, $3B, $0F: splinters, stars, smoke that fly straight on */
static void fly_on(void) { small_here(); step_both(); step_animation(); }
NATIVE(0xBFECCA, run_flying_37, RTL, 0) { fly_on(); }
NATIVE(0xBFEFCC, run_flying_3c, RTL, 0) { fly_on(); }
NATIVE(0xBFEFD3, run_flying_3b, RTL, 0) { fly_on(); }
NATIVE(0xBFEFDA, run_flying_0f, RTL, 0) { fly_on(); }

/* type $66: OBJ_OWN1 frames */
static void run_for_a_time(void)
{
    u16 o = small_here();
    step_animation();
    if (negative(--OBJ_OWN1(o))) remove_object();
}
NATIVE(0xBFFD54, run_for_a_time, RTL, 0) { run_for_a_time(); }

/* type $40: the bubbles take its OBJ_ATTR (tiles and palette) from BubbleTile */
NATIVE(0xBFFD64, run_model, RTL, 0) { small_here(); step_animation(); BubbleTile = OBJ_ATTR(CurObject); }

/* type $07: jumps up and is gone when it is back; state 2 falls to the ground and stays */
static void run_jumping_out(void)
{
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 3);                           /* table $BFEFEC */
    switch (OBJ_STATE(o)) {
    case 0: OBJ_OWN2(o) = OBJ_Y(o); OBJ_STATE(o)++; break;
    case 1:
        if (negative(OBJ_Y(o) - OBJ_OWN2(o) - 1)) { remove_object(); return; }
        break;
    case 2: move_with_ground(); step_animation(); return;
    }
    u16 speed = OBJ_SPEED_Y(o) - 0x20;
    OBJ_SPEED_Y(o) = negative(speed) && speed < 0xFB00 ? 0xFB00 : speed;
    step_y();
    step_animation();
    remove_if_out();
}
NATIVE(0xBFEFE1, run_jumping_out, RTL, 0) { run_jumping_out(); }

/* $BFDBC3: the direction from OtherObject to CurObject in 16ths, in the upper four bits: $0 up, $4 right, $8 down, $C left. Quirk: when CurObject is below, the comparisons
 * are made with the negative number, so that only some of the 16 come out there */
static u16 half(u16 v) { return (u16)((s16)v >> 1); }
static u16 direction_from_other(void)
{
    u16 o = CurObject, other = OtherObject;
    ASSUME(IS_OBJECT(o) && IS_OBJECT(other));
    u16 across = W16(0x0076) = OBJ_X(o) - OBJ_X(other), up = W16(0x0078) = OBJ_Y(o) - OBJ_Y(other);
    if (!negative(across) && !negative(up)) {
        if (below(across, up)) return below(across << 1, up) ? 0x0000 : 0x1000;
        return below(across >> 1, up) ? 0x2000 : 0x3000;
    }
    if (!negative(across)) {
        across = -across;
        if (below(across, up)) return below(half(across), up) ? 0x4000 : 0x5000;
        return below(across << 1, up) ? 0x6000 : 0x7000;
    }
    if (!negative(up)) {
        across = -across;
        if (below(across, up)) return below(across << 1, up) ? 0xF000 : 0xE000;
        return below(across >> 1, up) ? 0xD000 : 0xC000;
    }
    if (below(across, up)) return below(half(across), up) ? 0xB000 : 0xA000;
    return below(across << 1, up) ? 0x9000 : 0x8000;
}
NATIVE(0xBFDBC3, direction_from_other, RTS, A) { cpu.a = direction_from_other(); }
NATIVE(0xBFDB5A, direction_from_other_far, RTL, A) { cpu.a = direction_from_other(); }

/* type $03, for the makers' test (ShowOnly): the object $1E4B blinks. No script has this type; ShowOnly is set by nothing */
static void run_shown_only(void)
{
    u16 o = here();
    if (ShowOnly == 0) { put_back(); return; }
    if (W16(0x1E4B) == o && FrameCount & 2) { OBJ_PICTURE(o) = OBJ_LOADED(o) = 0; return; }
    OBJ_PICTURE(o) = OBJ_OWN1(o);
    put_back_if_far_out();
}
NATIVE(0xBFC697, run_shown_only, RTL, 0) { run_shown_only(); }

/* type $04, without a script, too: OBJ_STATE is the number of its movement */
static void run_plain_mover(void)
{
    move_by_number(OBJ_STATE(here()));
    step_animation();
    if (take_defeat()) remove_object();
    else put_back_if_far_out();
}
NATIVE(0xBFC707, run_plain_mover, RTL, 0) { run_plain_mover(); }

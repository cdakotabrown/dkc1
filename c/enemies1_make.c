/* What makes other objects: $48 by a list, $4C (a solid thing that enemies come out of), snow and what is like it ($36, $3E), lightning ($4E). docs/enemies1.md */
#include "enemies1_own.h"

#define EffectNow       W16(0x1DF1)
#define EffectWanted    W16(0x1DF3)
static u16 from_below(void) { return ScreenBottom - CameraY; }          /* y of an object at the upper edge of the picture */

/* ---- type $48: OBJ_OWN1 = place in a list of bank $B6 (they begin at $B68813), OBJ_OWN2 = frames until the next record --------------------
 * Records of 5 words: routine, speed upwards, wait, x as seen from this object, y in the level. A word of 0 ends it; the next one says where it goes on. */

/* $B687ED: all lists name only this one */
static bool make_falling(void)
{
    u16 o = CurObject;
    if (!make_quiet_without_tiles(0x8C87)) return false;
    OBJ_SPEED_Y(NewObject) = OBJ_SPEED_Y(o);
    OBJ_Y(NewObject) = OBJ_WANTED_X(o);                 /* the maker does not move: its speeds carry the record's numbers */
    OBJ_X(NewObject) += OBJ_SPEED_X(o);
    return true;
}
NATIVE(0xB687ED, make_falling, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); make_falling(); }

/* $B6879F */
static void type_48(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o) && o != 0);
    if (!COUNT_DOWN(OBJ_OWN2(o))) { if (far_beside_picture()) put_back_slot(); return; }
    own_bank();
    u16 record = OBJ_OWN1(o);
    ASSUME(record >= 0x8813 && word(record) == 0x87ED);         /* the lists, and what stands in all of them */
    OBJ_SPEED_Y(o) = word(record + 2);
    OBJ_SPEED_X(o) = word(record + 6);
    OBJ_WANTED_X(o) = word(record + 8);
    OBJ_OWN2(o) = word(record + 4);
    make_falling();
    own_bank();
    record += 10;
    OBJ_OWN1(o) = word(record) ? record : word(record + 2);
}
NATIVE(0xB6879F, type_48, RTL, 0) { type_48(); }

/* $B69387: type $49: nothing found makes one */
static void type_49(void) { ASSUME(IS_OBJECT(CurObject)); step_both(); step_animation(); remove_if_flown_out(); }
NATIVE(0xB69387, type_49, RTL, 0) { type_49(); }
/* $B69392: the same as $BFB0BE */
NATIVE(0xB69392, step_both_b6, RTS, A | X | Y) { ASSUME(IS_OBJECT(CurObject)); step_both(); cpu.x = CurObject; cpu.a = OBJ_Y(CurObject); }

/* ---- a solid thing: the box of the object against the box $BBA534 of the Kong ------------------------------------------------------------- */
enum { AT_LEFT = 0xA6, AT_TOP = 0xA8, AT_RIGHT = 0xAA, AT_BOTTOM = 0xAC, KONG = 8 };        /* 4 words of this object, then the same of the Kong; c/loader_box.c */
#define SIDE(of)  W16(of)
static u16 middle(u16 low, u16 high) { return low + ((u16)(high - low) >> 1); }

/* $B6967C: is it above or below, and can be put there? */
static bool put_above_or_below(u16 kong)
{
    u16 its = W16(0x4C) = middle(SIDE(AT_BOTTOM + KONG), SIDE(AT_TOP + KONG)), up;
    if (!below(middle(SIDE(AT_BOTTOM), SIDE(AT_TOP)), its)) {         /* its middle is lower: only when it is not more than 8 pixels inside */
        up = SIDE(AT_BOTTOM) - SIDE(AT_TOP + KONG);
        if (below(up, -8)) return false;
        OBJ_Y(kong) += up;
        return true;
    }
    if (!negative(OBJ_SPEED_Y(kong))) return true;
    up = SIDE(AT_TOP) - SIDE(AT_BOTTOM + KONG);
    if (!below(up, 12)) return false;
    OBJ_Y(kong) += up;
    OBJ_SPEED_Y(kong) = -0x0100;
    OBJ_GROUND_GAP(kong) = 0;
    OBJ_TOUCHES(kong) |= 0x10;                                  /* it stands */
    return true;
}
NATIVE(0xB6967C, put_above_or_below, RTS, X | C) { ASSUME(cpu.x == OtherObject && IS_OBJECT(cpu.x)); cpu.c = put_above_or_below(cpu.x); }

/* $B695EE */
static void put_outside(u16 kong)
{
    u16 its = W16(0x4C) = middle(SIDE(AT_LEFT + KONG), SIDE(AT_RIGHT + KONG)), in;
    bool on_the_left = !below(middle(SIDE(AT_LEFT), SIDE(AT_RIGHT)), its);
    if (put_above_or_below(kong)) return;
    if (on_the_left) {
        in = SIDE(AT_RIGHT + KONG) - SIDE(AT_LEFT);
        if (below(in, 4)) { OBJ_X(kong) -= in + 1; OBJ_FRAC_X(kong) = 0xFFFF; }
        else OBJ_X(kong) -= 4;
        if (negative(OBJ_SPEED_X(kong))) return;
    } else {
        in = SIDE(AT_RIGHT) - SIDE(AT_LEFT + KONG);
        if (below(in, 4)) { OBJ_X(kong) += in + 1; OBJ_FRAC_X(kong) = 0; }
        else OBJ_X(kong) += 4;
        if (!negative(OBJ_SPEED_X(kong))) return;
    }
    OBJ_SPEED_X(kong) = 0;
    OBJ_TOUCHES(kong) |= 0x20;                                  /* a wall */
}
NATIVE(0xB695EE, put_outside, RTS, 0) { ASSUME(cpu.x == OtherObject && IS_OBJECT(cpu.x)); put_outside(cpu.x); }

/* $B696D8 */
void be_solid(void)
{
    place_picture_box();
    if (touches_played_kong_box(0x40, 0xA534)) put_outside(OtherObject);
}
NATIVE(0xB696D8, be_solid, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); be_solid(); }

/* ---- type $4C: enemies come out of it -------------------------------------------------------------------------------------------------------
 * OBJ_OWN1 = place in a list (they begin at $B68A4E), records of 3 words: routine, wait, OBJ_WANTED_X of the enemy; ended like those above.
 * OBJ_OWN4: bits 0-1 where they come out (0 above; 1-3 are in the code, but 2 and 3 in no script), bit 15: not this time. */
#define COMES_OUT(o)    (OBJ_OWN4(o) & 3)
#define NOT_NOW         0x8000

/* $B69820: a barrel (or what else sends $20) breaks it */
static bool is_broken(void)
{
    u16 o = CurObject;
    if (OBJ_MESSAGE(o) != 0x20) return false;
    OBJ_MESSAGE(o) = 0;
    OBJ_CONTACT(o) = 0;
    OBJ_STATE(o) = 2;
    OBJ_SPEED_Y(o) = 0x0600;
    OBJ_LAYER(o) = 0x00F4;
    start_animation(0x156);
    return true;
}
NATIVE(0xB69820, is_broken, RTS, C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = is_broken(); }

/* $B697F4 */
static void aim_flash(u16 o, u16 flash) { if (COMES_OUT(o) == 1) OBJ_SPEED_Y(flash) = -OBJ_SPEED_Y(flash); }
NATIVE(0xB697F4, aim_flash, RTS, 0) { ASSUME(IS_OBJECT(cpu.x) && IS_OBJECT(cpu.y)); aim_flash(cpu.y, cpu.x); }

static void put_new_at(u16 o, u16 table)
{
    W16(0x4C) = word(table + 4 * COMES_OUT(o)) + OBJ_X(o);
    OBJ_Y(NewObject) = word(table + 2 + 4 * COMES_OUT(o)) + OBJ_Y(o);
    OBJ_X(NewObject) = W16(0x4C);
}

/* a flash first; the enemy follows 16 frames later. Not when the Kong is within 48 pixels, or when three objects that others have made are there. */
static bool announce(u16 o)
{
    u16 kong = kong_now();
    if (below(magnitude(OBJ_X(kong) - OBJ_X(o)), 0x30)) return false;
    int made = 0;
    for (u16 other = 6; other < 0x1E; other += 2) made += OBJ_TYPE(other) && OBJ_LIST_PLACE(other) == NOT_FROM_LIST;
    if (made >= 3) return false;
    OBJ_OWN4(o) &= ~NOT_NOW;
    OBJ_STATE(o) = 1;
    if (!make_quiet(0x89ED)) return false;
    put_new_at(o, 0x9861);
    aim_flash(o, NewObject);
    effect_voice_5(0x26);
    return true;
}

/* $B698E1, $B698B1 */
static void place_enemy(void) { put_new_at(CurObject, 0x9851); }
NATIVE(0xB698E1, place_enemy, RTS, X) { ASSUME(IS_OBJECT(CurObject) && IS_OBJECT(NewObject)); place_enemy(); cpu.x = NewObject; }
static void send_enemy(u16 enemy)
{
    u16 o = CurObject;
    OBJ_WANTED_X(enemy) = OBJ_OWN5(o);
    look_to(enemy, OBJ_OWN5(o));
    if (COMES_OUT(o)) OBJ_SPEED_Y(enemy) = COMES_OUT(o) == 3;   /* only out of the top it is thrown up; 1 is what the count leaves in A */
}
NATIVE(0xB698B1, send_enemy, RTS, 0) { ASSUME(IS_OBJECT(CurObject) && IS_OBJECT(cpu.x)); send_enemy(cpu.x); }

/* $B69871, $B69881, $B69891, $B698A1: types $29, $4D, $1A, $2F */
static void make_enemy(u16 script) { ASSUME(IS_OBJECT(CurObject)); if (make_touchable(script)) { place_enemy(); send_enemy(NewObject); } }
NATIVE(0xB69871, make_enemy_29, RTS, 0) { make_enemy(0x8D3F); }
NATIVE(0xB69881, make_enemy_4d, RTS, 0) { make_enemy(0x8D55); }
NATIVE(0xB69891, make_enemy_1a, RTS, 0) { make_enemy(0x8D6B); }
NATIVE(0xB698A1, make_enemy_2f, RTS, 0) { make_enemy(0x8D81); }

/* $B696EC */
static void type_4c(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 3);
    if (OBJ_STATE(o) == 2) { move_by_number(0x64); step_animation(); remove_if_out(); return; }
    be_solid();
    if (is_broken()) return;
    bool now = COUNT_DOWN(OBJ_OWN2(o));
    if (OBJ_STATE(o) == 0) {
        if (!now) { put_back_if_far_out(); return; }
        if (!announce(o)) OBJ_OWN4(o) |= NOT_NOW;
        OBJ_OWN2(o) = 0x10;
        return;
    }
    if (!now) return;
    own_bank();
    u16 record = OBJ_OWN1(o);
    ASSUME(record >= 0x8A4E && record < 0x8B16);
    OBJ_OWN5(o) = word(record + 4);
    OBJ_OWN2(o) = word(record + 2);
    if (!(OBJ_OWN4(o) & NOT_NOW)) {
        u16 routine = word(record);
        ASSUME(routine == 0x9871 || routine == 0x9881 || routine == 0x9891 || routine == 0x98A1);       /* nothing else in the 17 lists */
        make_enemy(routine == 0x9871 ? 0x8D3F : routine == 0x9881 ? 0x8D55 : routine == 0x9891 ? 0x8D6B : 0x8D81);
        own_bank();
    }
    record += 6;
    OBJ_OWN1(o) = word(record) ? record : word(record + 2);
    OBJ_STATE(o) = 0;
}
NATIVE(0xB696EC, type_4c, RTL, 0) { type_4c(); }

/* ---- type $4E: lightning ---------------------------------------------------------------------------------------------------------------------- */
#define FLASH 0x0200    /* EffectWanted: one is wanted */
static void type_4e(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o) && o != 0);
    if (!(EffectWanted & FLASH)) {
        if (OBJ_STATE(o)) step_animation();
        else if (!((EffectWanted | EffectNow) & 4)) remove_object();
        else OBJ_Y(o) = 0x0240;                         /* outside */
        return;
    }
    if (OBJ_STATE(o) == 0 && !((EffectWanted | EffectNow) & 4)) { remove_object(); return; }
    EffectWanted &= ~FLASH;
    OBJ_Y(o) = (random_16() & 0x0F) + from_below() - 0x13;
    u16 number = random_16();
    W16(0x4C) = number;
    OBJ_OWN2(o) ^= 0x80;                                /* once in the left half, once in the right one */
    OBJ_X(o) = (number & 0x7F) + OBJ_OWN2(o) + CameraX;
    look_to(o, number << 8);
    OBJ_STATE(o)++;
    start_animation(0x15F);
}
NATIVE(0xB6990B, type_4e, RTL, 0) { type_4e(); }

/* ---- type $36 makes the pieces of type $3E, that drift down over the picture and come in again above: snow --------------------------------------- */
static void type_36(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o) && o != 0);
    if (OBJ_OWN2(o)) { OBJ_OWN2(o)--; return; }
    if (FrameCount & 0x3F) return;
    if (COUNT_DOWN(OBJ_OWN1(o))) { clear_slot(); return; }
    if (!make_quiet_without_tiles(0x8CAB)) return;
    u16 piece = NewObject;
    OBJ_OWN1(piece) = OBJ_OWN1(o);                      /* the last one, 0, is larger and faster */
    if (OBJ_OWN1(o) == 0) OBJ_PICTURE(piece) = 0x0048;
    OBJ_Y(piece) = from_below();
    OBJ_X(piece) = (random_16() & 0xFF) + CameraX;
    OBJ_SPEED_X(piece) = (random_16() & 0x01FF) - 0x0400;
    OBJ_SPEED_Y(piece) = 16 * piece - 0x0580;           /* each one a little different, by its slot */
    if (OBJ_OWN1(o) == 0) OBJ_SPEED_Y(piece) -= 0x0200;
}
NATIVE(0xB69990, type_36, RTL, 0) { type_36(); }

/* $B69B16: sideways by this speed */
static void drift(u16 speed)
{
    ASSUME(W8(0x0020) == 0 && W8(0x0023) == 0xFF && W8(0x0024) == 0 && W8(0x0027) == 0);        /* written once, at power on ($808023) */
    u16 o = CurObject;
    W16(negative(speed) ? 0x0021 : 0x0025) = speed;
    u32 sum = OBJ_FRAC_X(o) + (u32)(u16)(speed << 8);
    OBJ_FRAC_X(o) = sum;
    OBJ_X(o) += (u16)((s16)speed >> 8) + (sum >> 16);
}
NATIVE(0xB69B16, drift, RTS, 0) { ASSUME(IS_OBJECT(CurObject) && cpu.n == cpu.a >> 15); drift(cpu.a); }         /* the sine before it sets the flag */

static bool snows_on(void) { return (EffectWanted & 7) == 5; }

/* $B69A0A */
static void type_3e(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o) && o != 0);
    drift(sine(8 * FrameCount + o));
    step_both();
    if (OBJ_OWN1(o)) {                                  /* the size by OBJ_OWN1, and four pictures one after the other */
        u16 size = OBJ_OWN1(o) << 2 & 0x0C;
        if (size >= 8) size <<= 1;
        W16(0x4C) = size;
        OBJ_ATTR(o) = (((OBJ_ATTR(o) & ~3) | ((OBJ_ATTR(o) + 1) & 3)) & ~0x1C) | size;
    } else OBJ_ATTR(o) = (OBJ_ATTR(o) & ~6) | ((OBJ_ATTR(o) + 2) & 6) | 8;
    u16 left = CameraX - 0x20;
    if (!below(left, OBJ_X(o))) {
        if (!snows_on()) { remove_sharing_object(); return; }
        OBJ_X(o) += 0x140;
    } else if (below(left + 0x140, OBJ_X(o))) {
        if (!snows_on()) { remove_sharing_object(); return; }
        OBJ_X(o) -= 0x140;
    }
    W16(0x76) = ScreenBottom + 0x20 - OBJ_Y(o);
    if (!below(CameraY + 0x120, W16(0x76))) return;
    if (!snows_on()) { remove_sharing_object(); return; }
    OBJ_Y(o) += 0x120;                                  /* below the picture: a new one from above */
    OBJ_X(o) = (random_16() & 0xFF) + CameraX;
    OBJ_SPEED_X(o) = (random_16() & 0x01FF) - 0x0500;
    if (OBJ_OWN1(o)) return;
    OBJ_SPEED_X(o) -= 0x0200;
    OBJ_SPEED_Y(o) = -0x0500;
    OBJ_Y(o) += 0x100;
}
NATIVE(0xB69A0A, type_3e, RTL, 0) { type_3e(); }

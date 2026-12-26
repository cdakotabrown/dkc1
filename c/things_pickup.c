/* Bananas and letters: types $15 (a bunch), $16 (a letter), $41 (a letter in the corner), $42 (a banana on its way to the number). docs/things.md, "Pick-ups" */
#include "things.h"
#include "player.h"
#include "things_ext.h"

#define BananaTime      W16(0x052F)     /* frames that the number stays in the picture */
#define Lives           W16(0x0575)
#define KongLetters     W16(0x057F)     /* bits 0-3: K, O, N, G has been found; 4 and 7: all of them, shown blinking */
#define LettersShown    W16(0x1B05)     /* negative: show them; then frames left */

enum { ANIM_K = 0x0105, ANIM_O, ANIM_N, ANIM_G };       /* OBJ_ANIM_NUMBER of type $16 */
enum { OUT_OF_SIGHT = 0xF000 };         /* OBJ_Y of a small object that is not shown. Their places are in 256ths of a pixel, from the picture's corner */

static u16 here(void) { ASSUME(IS_OBJECT(CurObject)); return CurObject; }
static u16 small_here(void) { ASSUME(CurObject < 0x74 && CurObject % 2 == 0); return CurObject; }

static void scatter(u16 o, u16 mask, u16 less)
{
    OBJ_X(o) += (random_16() & mask) - less;
    OBJ_Y(o) += (random_16() & mask) - less;
}

/* $BFD790: one of four sounds, by the letter's picture */
static void sound_of_letter(u16 o) { effect_voice_7(((u16)((OBJ_ATTR(o) & 0x01FE) - 0x28) >> 1) + 0x4F); }

/* ---- type $42 ---- */
static void run_flying_banana(void)
{
    u16 o = small_here();
    OBJ_Y(o) += OBJ_OWN2(o);
    if (OBJ_Y(o) < 0xF000) {
        OBJ_X(o) += OBJ_OWN1(o);
        if (OBJ_X(o) < 0xF000) return;
    }
    add_bananas(1);
    OBJ_TYPE(o) = 0;
}
NATIVE(0xBFD4DF, run_flying_banana, RTL, 0) { run_flying_banana(); }

bool fly_to_counter(u16 o)
{
    ASSUME(IS_OBJECT(o));
    u16 across = OBJ_X(o) - 10 - CameraX, down = ScreenBottom - (OBJ_Y(o) + 11) - CameraY;
    if (negative(across) || negative(down)) { add_bananas(1); return false; }           /* not in the picture: counts at once */
    if (across > 0xFF) across = 0xFF;
    if (down > 0xF0) down = 0xF0;
    if (!make_small(0x8795)) return true;
    u16 banana = NewObject;
    OBJ_Y(banana) = down << 8;
    OBJ_OWN2(banana) = -(OBJ_Y(banana) >> 4);           /* there in 16 frames */
    OBJ_X(banana) = across << 8;
    OBJ_OWN1(banana) = -(OBJ_X(banana) >> 4);
    return false;
}
NATIVE(0xBFD8DB, fly_to_counter, RTL, C) { cpu.c = fly_to_counter(cpu.x); }

/* ---- type $15: ten bananas, one every six frames ---- */
static bool taken(void) { place_numbered_box(8); return touches_played_kong(0x41); }
static void pour(void)
{
    u16 o = CurObject;
    if (!negative(--OBJ_OWN2(o))) {
        if ((FrameCount & 7) == 0 && make_quiet_without_tiles(0x8C73)) scatter(NewObject, 0x0F, 0);     /* a spark */
        return;
    }
    OBJ_OWN2(o) = 5;
    if (fly_to_counter(o)) return;
    effect_voice_5(0x22);
    if (--OBJ_OWN1(o) == 0) remove_object();
}
static void begin_to_pour(void)
{
    u16 o = CurObject;
    OBJ_STATE(o) = 2;
    BananaTime = 0x3C;
    OBJ_OWN2(o) = 0;
    OBJ_PICTURE(o) = 0;
    pour();
}
/* $BFD89C, $BFD8AD: $F0 frames, blinking in the second half; false: the time is over */
static void begin_to_blink(void)
{
    u16 o = CurObject;
    OBJ_OWN7(o) = 0xF0;
    OBJ_OWN8(o) = OBJ_PICTURE(o);
    OBJ_STATE(o)++;
}
static bool blink(void)
{
    u16 o = CurObject, left = --OBJ_OWN7(o);
    if (negative(left)) return false;
    if (left >= 0x78) return true;
    if (left & 8) {
        if (OBJ_PICTURE(o) == 0) OBJ_PICTURE(o) = OBJ_OWN8(o);
    } else if (OBJ_PICTURE(o)) {
        OBJ_OWN8(o) = OBJ_PICTURE(o);
        OBJ_PICTURE(o) = 0;
    }
    return true;
}
NATIVE(0xBFD89C, begin_to_blink, RTL, 0) { here(); begin_to_blink(); blink(); }        /* it runs on into $BFD8AD */
NATIVE(0xBFD8AD, blink, RTL, N) { here(); cpu.n = !blink(); }
static void run_bunch(void)
{
    u16 o = here(), group;
    ASSUME(OBJ_STATE(o) < 9);                           /* table $BFD7AD */
    switch (OBJ_STATE(o)) {
    case 0:
        step_animation();
        if (!taken()) { put_back_if_far_out(); return; }                /* fall through */
    case 1:
        mark_collected();
        OBJ_OWN1(o) = 10;
        begin_to_pour();
        return;
    case 2: pour(); return;
    /* one of a group, for a short time. OBJ_OWN6 the object that made it; that one's OBJ_OWN5 how many this one is worth, more each time */
    case 3:
        begin_to_blink();
        blink();                                        /* fall through */
    case 4:
        step_animation();
        if (!blink()) { remove_object(); return; }
        if (!taken()) {
            group = OBJ_OWN6(o);
            ASSUME(IS_OBJECT(group));
            if (negative(OBJ_OWN6(group))) remove_object();
            return;
        }                                               /* fall through */
    case 5:
        group = OBJ_OWN6(o);
        ASSUME(IS_OBJECT(group));
        OBJ_OWN1(o) = OBJ_OWN5(group)++;
        OBJ_OWN6(group)--;
        begin_to_pour();
        return;
    case 6:
        begin_to_blink();
        blink();                                        /* fall through */
    case 7:
        step_animation();
        if (!blink()) { remove_object(); return; }
        if (!taken()) return;                           /* fall through */
    case 8: begin_to_pour(); return;
    }
}
NATIVE(0xBFD7A3, run_bunch, RTL, 0) { run_bunch(); }

/* ---- type $16: a letter ---- */
static u16 bit_of_letter(u16 animation) { return animation == ANIM_K ? 8 : animation == ANIM_O ? 4 : animation == ANIM_N ? 2 : 1; }
static void take_letter(void)
{
    static const u16 IN_CORNER[] = { 0x872F, 0x8745, 0x875B, 0x8771 };  /* scripts: type $41 */
    u16 letter = OBJ_ANIM_NUMBER(CurObject) - ANIM_K;
    LettersShown = 0xFFFF;
    if (letter > ANIM_G - ANIM_K) return;
    make_small(IN_CORNER[letter]);
    sound_of_letter(NewObject);
    mark_collected();
    remove_object();
}
static void run_letter(void)
{
    u16 o = here();
    if (KongLetters & (0x10 | bit_of_letter(OBJ_ANIM_NUMBER(o)))) { remove_object(); return; }
    if (OBJ_STATE(o)) { take_letter(); return; }
    place_numbered_box(8);
    if (touches_played_kong(0x43)) { take_letter(); return; }
    if ((ObjectsWait & 0xFFFE) == 0 && ((FrameCount + 1) & 0x0F) == 0 && make_quiet_without_tiles(0x8C5F)) scatter(NewObject, 0x1F, 8);
    put_back_if_out();
}
NATIVE(0xBFD6CF, run_letter, RTL, 0) { run_letter(); }

/* ---- type $41: a letter in the corner. OBJ_OWN1: its place, y in the high byte, x in the low one; OBJ_OWN2 its bit, later frames ---- */
static u16 way_to_go(u16 at, u16 to)                    /* $BFD6A4: an eighth of the way, but at least half a pixel, and the last pixel at once */
{
    u16 way = to - at;
    if (to >= at) return way < 0x0100 ? way : (way >> 3) >= 0x80 ? way >> 3 : 0x80;
    if (way >= 0xFF00) return way;
    way = way >> 3 | 0xE000;
    return way < 0xFF80 ? way : 0xFF80;
}
static bool go_to_place(u16 o)                          /* $BFD674: true: it was there already */
{
    u16 right = way_to_go(OBJ_X(o), OBJ_OWN1(o) << 8);
    OBJ_X(o) += right;
    u16 down = way_to_go(OBJ_Y(o), OBJ_OWN1(o) & 0xFF00);
    OBJ_Y(o) += down;
    return right == 0 && down == 0;
}
static void run_letter_in_corner(void)
{
    enum { ALL = 0x0F, SHOWN_ALL = 0x90, BLINKS = 0x80 };
    enum { STAYS = 1, DROPS_IN, LEAVES, DROPS, COMES, BLINK, WAITS, GOES_TO_LIVES };
    u16 o = small_here();
    ASSUME(OBJ_STATE(o) < 9);                           /* table $BFD516 */
    switch (OBJ_STATE(o)) {
    case 0: {
        u16 y = OBJ_Y(o), pixels = y >> 8 | y << 8;     /* quirk: the comparison sees the low byte on top. It is 0 for a letter that has just been made */
        if (negative(pixels)) pixels = 0;
        else if (pixels > 0xF0) pixels = 0xF0;
        OBJ_Y(o) = pixels << 8 | pixels >> 8;
        OBJ_STATE(o) = COMES;                           /* fall through */
    }
    case COMES:
        if (!go_to_place(o)) return;
        OBJ_STATE(o) = STAYS;
        KongLetters |= OBJ_OWN2(o);
        if ((KongLetters & ALL) != ALL) return;
        KongLetters = (KongLetters & 0xFF00) | SHOWN_ALL;
        one_more_life();
        return;
    case STAYS:
        if (KongLetters & 0x10) { OBJ_STATE(o) = BLINK; OBJ_OWN2(o) = 0x40; }
        else if (LettersShown == 0) OBJ_STATE(o) = LEAVES;
        return;
    case DROPS_IN:                                      /* it was found before and is shown again */
        OBJ_Y(o) = OUT_OF_SIGHT;
        OBJ_X(o) = OBJ_OWN1(o) << 8;
        OBJ_STATE(o) = DROPS;
        return;
    case LEAVES:
        OBJ_Y(o) -= 0x0400;
        if (negative(OBJ_Y(o)) && OBJ_Y(o) < 0xF200) remove_object_keep_tiles();
        return;
    case DROPS:
        if (!negative(OBJ_Y(o)) && negative((OBJ_OWN1(o) & 0xFF00) - OBJ_Y(o))) { OBJ_Y(o) = OBJ_OWN1(o); OBJ_STATE(o) = STAYS; }
        else OBJ_Y(o) += 0x0400;
        return;
    case BLINK:
        if (!negative(--OBJ_OWN2(o))) { OBJ_Y(o) = OBJ_OWN2(o) & 8 ? OUT_OF_SIGHT : OBJ_OWN1(o); return; }
        OBJ_OWN1(o) = 0x0CC0;                           /* the lives' corner */
        OBJ_STATE(o) = WAITS;
        OBJ_OWN2(o) = (u16)((OBJ_ATTR(o) & 0x01FF) - 0x28) << 3;             /* one after the other: 12 frames for each place in the word */
        OBJ_OWN2(o) += OBJ_OWN2(o) >> 1;
        if (OBJ_OWN2(o) == 0) OBJ_OWN3(counter_of_lives()) = 0x78;
        return;
    case WAITS:
        if (!negative(--OBJ_OWN2(o))) return;
        OBJ_STATE(o)++;
        sound_of_letter(o);
        return;
    case GOES_TO_LIVES:
        if (!go_to_place(o)) return;
        if ((OBJ_ATTR(o) & 0x01FF) == 0x2E) {           /* the last one */
            KongLetters &= ~BLINKS;
            OBJ_OWN3(counter_of_lives()) = 0;
            effect_voice_6(0x2F);
        }
        remove_object_keep_tiles();
        return;
    }
}
NATIVE(0xBFD50C, run_letter_in_corner, RTL, 0) { run_letter_in_corner(); }

/* $BFD946: for things that are thrown out of something (bank $B6) */
bool drop_and_land(void)
{
    here();
    fall(CurObject);
    take_touches();
    move_with_ground();
    return has_landed();
}
NATIVE(0xBFD946, drop_and_land, RTL, X | C) { cpu.c = drop_and_land(); cpu.x = CurObject; }

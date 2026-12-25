/* What a boss leaves (type $74), and the room with the big bananas: its clock (type $72) and what doubles the number (type $76). docs/enemies2.md */
#include "enemies2_own.h"
#include "ground.h"

#define DOUBLED         W8(0x0685)              /* bits 0-6: which of the type $76 are taken; bit 7: one of them runs, the clock stands still */
#define DOUBLED_16      W16(0x0685)
#define PairShown       W16(0x1E2D)             /* two objects at places of the screen: the digits of the clock */
#define KINDS_SHOWN     W16(0x00C4)             /* BananaKindsShown, and with its high byte the lower part of TakerLeft */
enum { SPARK = 0x8C5F, SHOWN_FRAMES = 0x3C };

/* $B6FA2F: BananasOwned at once in its three digits */
static u16 split(u16 number) { reg16(0x4204, number); reg8(0x4206, 10); return regr16(0x4216); }      /* the remainder; the quotient is at $4214 */
static void show_bananas_owned(void)
{
    BananasShown = BananasOwned;
    W8(0x052B) = split(BananasOwned);
    u16 tens = regr16(0x4214);
    W8(0x052C) = split(tens);
    W8(0x052D) = regr8(0x4214);
}
NATIVE(0xB6FA2F, show_bananas_owned, RTS, Y) { show_bananas_owned(); cpu.y &= 0xFF; }      /* 8 bits for a moment */

/* ---- type $72: the clock: two digits; at 0 the bananas become lives, a hundred each ---------------------------------------------------- */
#define SECONDS(o)      OBJ_OWN1(o)
#define DIGITS(o)       OBJ_OWN2(o)             /* the same number in decimal, tens in bits 4-7 */
#define CLOCK(o)        OBJ_OWN4(o)             /* 1/256 second in the high byte, probably: the low byte is put into it when it runs out */
#define SECOND_DIGIT(o) OBJ_OWN5(o)
#define DIGIT_ON(o)     OBJ_OWN3(o)
enum { BEGINS, RUNS, NOTHING_MORE, BEGINS_LATER, COUNTS, OVER };

/* $B6F9E3: the last five seconds blink */
static void show_clock(void)
{
    enum { DIGIT_0 = 0x221C, ON = 0x0B00 };
    u16 o = CurObject, second = SECOND_DIGIT(o);
    ASSUME(IS_OBJECT(o) && IS_OBJECT(second));
    if (negative(SECONDS(o) - 6) && FrameCount & 4) { DIGIT_ON(o) = DIGIT_ON(second) = 0; return; }
    OBJ_PICTURE(o) = DIGIT_0 + ((DIGITS(o) & 0xF0) >> 2);
    DIGIT_ON(o) = ON;
    OBJ_PICTURE(second) = DIGIT_0 + ((DIGITS(o) & 0x0F) << 2);
    DIGIT_ON(second) = ON;
}
NATIVE(0xB6F9E3, show_clock, RTS, 0) { show_clock(); }

/* $B6F984 */
static void second_over(void)
{
    u16 o = CurObject;
    if (SECONDS(o) == 0) {
        OBJ_STATE(o) = COUNTS;
        SECONDS(o) = 0x5A;                              /* frames from now on */
        KINDS_SHOWN = 0;
        ObjectsWait = 9;
        effect_voice_5(0x31);
        show_lives();
        return;
    }
    SECONDS(o)--;
    if (DIGITS(o) & 0x0F) DIGITS(o)--;
    else DIGITS(o) = ((DIGITS(o) - 0x10) & 0xFFF0) | 9;
}
NATIVE(0xB6F984, second_over, RTS, 0) { ASSUME(IS_OBJECT(CurObject) && cpu.x == CurObject); second_over(); }
/* $B6F965 */
static void run_clock(void)
{
    u16 o = CurObject;
    CLOCK(o) -= 0x0100;
    if (!negative(CLOCK(o))) return;
    CLOCK(o) = (CLOCK(o) & 0xFF) * 0x0101;
    second_over();
}
NATIVE(0xB6F965, run_clock, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); run_clock(); }

/* $B6F9C9: the Kong leaves the room */
static void leave_room(void)
{
    OBJ_STATE(which_kong()) = 0x4F;
    ScreenDark = DARKER;
    OBJ_STATE(CurObject) = NOTHING_MORE;
}
NATIVE(0xB6F9C9, leave_room, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); leave_room(); }

static void bananas_to_lives(u16 o)
{
    BananaTime = SHOWN_FRAMES;
    if (OBJ_OWN1(o)) {                                  /* first the number blinks. A full one, 999, counts as 1000 */
        if (!(OBJ_OWN1(o)-- & 8)) BananaTime = 0;
        DIGITS(o) = BananasOwned >= 999 ? 2 : 0;
        show_lives();
        return;
    }
    if (negative(BananasOwned - 2)) {
        BananasOwned = 0;
        show_bananas_owned();
        OBJ_OWN1(o) = 0x3C;
        OBJ_STATE(o) = OVER;
        return;
    }
    BananasOwned -= 2;
    show_bananas_owned();
    u16 counted = DIGITS(o) + 2;
    if (counted >= 100) { DIGITS(o) = 0; win_life(); return; }
    DIGITS(o) = counted;
    if ((counted & 6) == 0) effect_voice_5(0x21);
}

static void type_72(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 6);
    switch (OBJ_STATE(o)) {
    case BEGINS_LATER:
        if (!COUNT_DOWN(OBJ_OWN6(o))) break;
        OBJ_STATE(o) = BEGINS;
        /* fall through */
    case BEGINS: {
        DOUBLED &= 0x7F;
        if (!make_quiet(0x8FF9)) break;
        u16 second = SECOND_DIGIT(o) = NewObject;
        OBJ_X(o) = 0x0F80;                              /* on the screen: x in the high byte */
        OBJ_X(second) = 0x1080;
        DIGIT_ON(o) = DIGIT_ON(second) = 0x0B00;
        PairShown = o;
        OBJ_STATE(o)++;
        show_clock();
        break;
    }
    case RUNS:
        if (DOUBLED & 0x80) break;
        BananaTime = SHOWN_FRAMES;
        run_clock();
        show_clock();
        break;
    case NOTHING_MORE: break;
    case COUNTS: bananas_to_lives(o); break;
    case OVER:
        BananaTime = SHOWN_FRAMES;
        if (--OBJ_OWN1(o) == 0) { ObjectsWait = 0; leave_room(); }
        break;
    }
}
NATIVE(0xB6F875, type_72, RTL, 0) { type_72(); }

/* ---- type $76: doubles the bananas ----------------------------------------------------------------------------------------------------- */
#define ITS_BIT(o)      OBJ_OWN2(o)             /* in DOUBLED; later the number of bananas */
#define FLICKER(o)      OBJ_OWN3(o)             /* frames until it goes out of the picture or comes back: OBJ_OWN4, OBJ_OWN5 eighths */

/* $B6FB81 */
static void sparkle_wide(void)
{
    if (FrameCount & 0x0F || !make_quiet_without_tiles(SPARK)) return;
    u16 star = NewObject;
    OBJ_X(star) += (random_16() & 0x3F) - 0x10;
    OBJ_Y(star) += (random_16() & 0x1F) - 0x08;
}
NATIVE(0xB6FB81, sparkle_wide, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); sparkle_wide(); }

static void type_76(void)
{
    enum { TAKEN = 1, HIDDEN, DOUBLES };
    u16 o = CurObject;
    TYPE_ROUTINE(o, 4);
    switch (OBJ_STATE(o)) {
    case 0: {
        bool touched = false;
        if (!(ObjectsWait & 9)) { place_picture_box(); touched = touches_played_kong(0x41); }
        if (!touched) { sparkle_wide(); break; }
        FLICKER(o) = 0;
        OBJ_OWN4(o) = 0;
        OBJ_OWN5(o) = 0x12;
        OBJ_OWN6(o) = 0;
        OBJ_STATE(o)++;
        DOUBLED_16 |= ITS_BIT(o) | 0x80;
        effect_voice_4(0x0A);
        effect_voice_5(0x0B);
        break;
    }
    case TAKEN:                                         /* longer and longer in sight, shorter and shorter away */
        if (COUNT_DOWN(FLICKER(o))) {
            OBJ_X(o) ^= 0x4000;
            FLICKER(o) = OBJ_OWN4(o)++ >> 3;
            if (COUNT_DOWN(OBJ_OWN5(o))) {
                OBJ_STATE(o) = HIDDEN;
                KINDS_SHOWN = 3;
                W16(0x00C5) = 0;                        /* the Kong takes no bananas meanwhile. */
                W16(0x00C9) = 0;
                OBJ_OWN1(o) = 0x50;
                ITS_BIT(o) = BananasOwned;
            }
            OBJ_STATE(o)++;
        }
        sparkle_wide();
        BananaTime = SHOWN_FRAMES;
        break;
    case HIDDEN:
        if (COUNT_DOWN(FLICKER(o))) {
            OBJ_X(o) ^= 0x4000;
            FLICKER(o) = OBJ_OWN5(o) >> 3;
            OBJ_STATE(o)--;
        }
        sparkle_wide();
        BananaTime = SHOWN_FRAMES;
        break;
    case DOUBLES:                                       /* the number blinks, then it is twice as high */
        if (--OBJ_OWN1(o)) {
            if ((OBJ_OWN1(o) & 0x0F) == 0) effect_voice_4(0x60);
            BananaTime = OBJ_OWN1(o) & 8;
            break;
        }
        DOUBLED &= 0x7F;
        u16 more = BananasOwned - OBJ_OWN2(o), sum = more + OBJ_OWN2(o) * 2 + (OBJ_OWN2(o) >> 15);     /* the carry of the shift */
        OBJ_OWN2(o) <<= 1;
        BananasOwned = sum < 999 ? sum : 999;
        show_bananas_owned();
        effect_voice_4(0x61);
        remove_object();
        break;
    }
}
NATIVE(0xB6FA6A, type_76, RTL, 0) { type_76(); }

/* ---- type $74: the reward of a boss: a heap of bananas that falls down beside the Kong ------------------------------------------------- */
/* $B6FC39 */
static void fall_to_ground(void)
{
    u16 o = CurObject, speed = OBJ_SPEED_Y(o) - 0xA0;
    OBJ_SPEED_Y(o) = negative(speed) && speed < 0xF800 ? 0xF800 : speed;
}
NATIVE(0xB6FC39, fall_to_ground, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); fall_to_ground(); }

/* $B6FC50: on the side where there is more room */
static void place_beside_kong(void)
{
    ObjectsWait = 0;
    u16 kong = which_kong();
    ASSUME(IS_OBJECT(kong));
    OBJ_X(CurObject) = OBJ_X(kong) + (negative(OBJ_X(kong) - CameraX - 0x80) ? 0x38 : -0x20);
}
NATIVE(0xB6FC50, place_beside_kong, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); place_beside_kong(); }

/* $B6FC7D: four bounces, each lower */
static void bounce(u16 o)
{
    enum { SPEEDS = 0xFCA8, SHAKING = 0xFCB2 };         /* 5 words, 0 = the end; 4 words */
    if ((OBJ_TOUCHES(o) & 0x0101) != 1) return;
    own_bank();
    u16 number = OBJ_OWN1(o);
    ASSUME(number < 10 && number % 2 == 0);
    if (word(SPEEDS + number) == 0) { OBJ_STATE(o)++; return; }
    OBJ_SPEED_Y(o) = word(SPEEDS + number);
    OBJ_OWN1(o) += 2;
    set_shaking(word(SHAKING + number));
}
NATIVE(0xB6FC7D, bounce, RTS, 0) { ASSUME(IS_OBJECT(cpu.x)); bounce(cpu.x); }

static void type_74(void)
{
    enum { CHEERED = 0x63 };                            /* the Kong's animation after a boss */
    u16 o = CurObject;
    TYPE_ROUTINE(o, 4);
    switch (OBJ_STATE(o)) {
    case 0:
        OBJ_STATE(o)++;
        OBJ_OWN1(o) = 0;
        LevelEnd = 1;
        break;
    case 1:
        if (KONG_ANIM(which_kong() - 2) != CHEERED) break;
        OBJ_STATE(o)++;
        mark_level(0, true);
        place_beside_kong();
        break;
    case 2:
        fall_to_ground();
        take_touches();
        move_with_ground();
        bounce(o);
        break;
    case 3: break;
    }
}
NATIVE(0xB6FBEC, type_74, RTL, 0) { type_74(); }

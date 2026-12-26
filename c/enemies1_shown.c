/* What is collected and then flies over the picture: animal tokens ($45), lives ($34, and their counter $69). docs/enemies1.md
 * From that moment on such an object has its place on the picture, in 1/16 pixel: OBJ_X = x, OBJ_LAYER = y (levelrun draws it so because of bit 15 of OBJ_Y). */
#include "enemies1_own.h"

#define TokenShown      W16(0x1E27)             /* the token that flies, or stands above; $B8B676 draws the ones found before beside it */
#define TOKENS(kind)    W8(0x0571 + (kind))     /* how many of each animal */
#define ThingsShownY    W16(0x0887)             /* probably the same shift as for the other sprites */
#define KONG_EXIT(kong) W16(0x1703 + (kong))    /* player: the level or room it leaves for; the array begins at $1705 for the first Kong's slot 2 */

/* $B68599 */
u16 part_of_way(u16 way)
{
    u16 far = way & 0x8000 ? -way : way;
    if (far >= 0x10) { far >>= 3; if (far < 8) far = 8; }
    return way & 0x8000 ? -far : far;
}
NATIVE(0xB68599, part_of_way, RTS, A | X | Y) { ASSUME(cpu.z == (cpu.a == 0) && cpu.n == cpu.a >> 15);  /* the difference has just been taken */ if (cpu.a == 0) cpu.y--; cpu.a = part_of_way(cpu.a); }      /* Y counts what has arrived */
/* a step to the goal; true: it was there */
static bool glide(u16 field, u16 goal) { u16 way = goal - W16(field); W16(field) += part_of_way(way); return way == 0; }
#define X_OF(o)      (0x0B19 + (o))
#define LAYER_OF(o)  (0x0B8D + (o))

/* $B6C128 */
void put_on_picture(u16 o)
{
    OBJ_X(o) = (u16)(OBJ_X(o) + 0x7F - CameraX) << 4;
    OBJ_LAYER(o) = (u16)(ScreenBottom - OBJ_Y(o) + 0x90 - CameraY + ThingsShownY) << 4;
    OBJ_Y(o) ^= 0x8000;
}
NATIVE(0xB6C128, put_on_picture, RTS, X | Y) { ASSUME(IS_OBJECT(cpu.x)); put_on_picture(cpu.x); }

/* ---- type $45: a golden animal. OBJ_ANIM_NUMBER is its kind from here on, 0-3; OBJ_OWN6 how many of them there are now -----------------------------
 * OBJ_OWN1 = x it goes to, OBJ_OWN5 = y. The third one leads to a room of its own: everything stands still, the three blink, and the Kong leaves. */
enum { LIES, FLIES, LEAVES, BLINKS, GIVEN, GOES_THERE };
static bool rises_up(u16 field, u16 limit) { u16 v = W16(field) + 0x40; bool there = v >= limit; W16(field) = there ? limit : v; return there; }

static void collect_token(void)
{
    mark_collected();
    u16 o = CurObject;
    TokenShown = o;
    put_on_picture(o);
    u16 animation = OBJ_ANIM_NUMBER(o), kind = animation == 0x14C ? 0 : animation == 0x14B ? 1 : animation == 0x14A ? 2 : 3;
    OBJ_ANIM_NUMBER(o) = kind;
    u8 count = TOKENS(kind) + 1;
    if (count >= 4) count = 1;
    TOKENS(kind) = count;
    OBJ_OWN6(o) = count;
    effect_voice_7(0x5F + count);
    if (count >= 3) {
        ObjectsWait = 0x0011;
        OBJ_STATE(kong_now()) = ST_STILL;
    }
    own_bank();
    u32 places = 0xB68462 + (u16)(2 * (count - 1));     /* three words, each count one further. Quirk: for one or two the first ones are code in front of the table; */
    OBJ_OWN1(o) = rom16(places + 4);                    /* they stand for tokens that are not there, and nobody draws those. A count of 0 (a byte $FF before) reads bank $B7, as the index does */
    OBJ_OWN5(o) = 0x0B00;
    OBJ_OWN2(o) = OBJ_SPEED_X(o) = rom16(places + 2);
    OBJ_OWN7(o) = OBJ_OWN8(o) = 0x0800;                 /* y of the ones before it, that come from above */
    OBJ_OWN3(o) = OBJ_WANTED_X(o) = rom16(places);
    OBJ_STATE(o)++;
}

/* $B6836E */
static void type_45(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 6);
    switch (OBJ_STATE(o)) {
    case LIES:
        place_picture_box();
        if (touches_played_kong(0x41)) { collect_token(); return; }
        step_animation();
        if ((FrameCount & 0x0F) == 0 && make_quiet_without_tiles(0x8C5F)) {     /* it glitters */
            OBJ_X(NewObject) += (random_16() & 0x1F) - 8;
            OBJ_Y(NewObject) += (random_16() & 0x1F) - 8;
        }
        put_back_if_out();
        return;
    case FLIES: {
        int there = glide(X_OF(o), OBJ_OWN1(o));
        there += glide(LAYER_OF(o), OBJ_OWN5(o));
        there += rises_up(0x0EBD + o, OBJ_OWN5(o));
        there += rises_up(0x0F59 + o, OBJ_OWN5(o));
        if (there < 4) return;
        OBJ_OWN1(o) = 60;
        OBJ_STATE(o)++;
        if (OBJ_OWN6(o) < 3) return;
        OBJ_STATE(o)++;
        OBJ_STAGE(o) = 0;
        OBJ_OWN1(o) = 15;
        u16 x = OBJ_X(o);                               /* the third one changes places with the first one, so that they are counted from the left */
        OBJ_X(o) = OBJ_WANTED_X(o);
        OBJ_WANTED_X(o) = x;
        return;
    }
    case LEAVES:
        if (!COUNT_DOWN(OBJ_OWN1(o))) return;
        OBJ_LAYER(o) -= 0x40;
        OBJ_OWN7(o) -= 0x40;
        OBJ_OWN8(o) -= 0x40;
        if (OBJ_OWN8(o) >= 0x0800) return;
        if (o == TokenShown) TokenShown = 0;
        remove_object();
        return;
    case BLINKS: {
        if (!COUNT_DOWN(OBJ_OWN1(o))) return;
        u16 step = ++OBJ_STAGE(o) >> 1;
        if (OBJ_STAGE(o) & 1) { OBJ_OWN6(o) = 0; OBJ_OWN1(o) = 10; return; }
        if (step < 5) {                                 /* one, two, three, three */
            OBJ_OWN6(o) = step;
            effect_voice_7(0x5F + (step < 3 ? step : 3));
            OBJ_OWN1(o) = 20;
            return;
        }
        OBJ_OWN6(o) = 3;
        OBJ_OWN1(o) = 45;
        OBJ_STATE(o) = GOES_THERE;
        effect_voice_5(0x62);
        return;
    }
    case GIVEN: OBJ_STATE(o) = LIES; collect_token(); return;           /* collected without being touched; no script has this state */
    case GOES_THERE:
        if (!COUNT_DOWN(OBJ_OWN1(o))) return;
        ASSUME(OBJ_ANIM_NUMBER(o) < 4);
        KONG_EXIT(kong_now()) = rom16(0xB990C6 + 2 * byte(0x85BC + OBJ_ANIM_NUMBER(o)));
        LevelEnd = 4;
        return;
    }
}
NATIVE(0xB6836E, type_45, RTL, 0) { type_45(); }

/* ---- lives ------------------------------------------------------------------------------------------------------------------------------------------
 * The counter: OBJ_OWN1 = won and not shown yet, OBJ_OWN2 = one is lost, OBJ_OWN3 = frames, OBJ_OWN6 = the balloon that is on its way to it */

/* $B6A816 */
u16 show_lives(void)
{
    if (LifeCounter) return LifeCounter;
    make_room_for_tiles();
    make_touchable(0xE627);
    u16 o = LifeCounter = NewObject;                    /* quirk: 0 without a free slot; the words of slot 0 are written then */
    u16 colours = OBJ_ATTR(2);
    if (PALETTE_LOADED(2) >= 0x849A && PALETTE_LOADED(2) < 0x8512) colours = 0x0200;
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~0x0E00) | (colours & 0x0E00);
    LivesShown = Lives;
    OBJ_OWN1(o) = 0;
    OBJ_OWN2(o) = 0;
    OBJ_OWN6(o) = 0;
    return o;
}
/* LifeCounter can be $FFFF, "asked for" ($80A380: a hundred bananas, and no counter there). $B8B62F takes that back in the same frame, before objects run again,
 * except in the house (levels 92, 94), whose frame does not call it; and 92 has a balloon. show_lives() then finds "a counter", and the fields are those one byte
 * before slot 0: the original's index runs over into the next bank, which has the same memory there. So the index has a sign: COUNTER. */
#define COUNTER(o) ((s16)(o))
static void check_counter(void)
{
    ASSUME(IS_OBJECT(LifeCounter) || (LifeCounter == 0xFFFF && ((cpu.db + 1) & 0x7F) < 0x40));
}
NATIVE(0xB6A816, show_lives, RTL, X) { check_counter(); cpu.x = show_lives(); }

/* $B6A85D, $B6A868 */
void win_life(void) { int o = COUNTER(show_lives()); Lives++; OBJ_OWN1(o)++; }
NATIVE(0xB6A85D, win_life, RTL, 0) { check_counter(); win_life(); }
void take_life(void) { int o = COUNTER(show_lives()); if (OBJ_OWN2(o) == 0) { Lives--; OBJ_OWN2(o)++; } }
NATIVE(0xB6A868, take_life, RTL, 0) { check_counter(); take_life(); }

/* $B6A87A */
void show_life_lost(u16 back)
{
    CurObject = LifeCounter;
    start_animation(0x18A);
    effect_voice_6(0x07);
    CurObject = back;
}
NATIVE(0xB6A87A, show_life_lost, RTL, X) { ASSUME(IS_OBJECT(LifeCounter));      /* not in the house: no Kong loses a life there, probably */ u16 back = cpu.x; show_life_lost(back); cpu.x = back; }

/* $B6A892: type $69: comes in from above, counts, goes */
static void counter_comes(u16 o)
{
    u16 y = OBJ_LAYER(o) + 0x40;
    if (y >= 0x0AC0) { y = 0x0AC0; OBJ_STATE(o)++; }
    OBJ_LAYER(o) = y;
    OBJ_OWN3(o) = 10;
    step_animation();
}
static void counter_counts(u16 o)
{
    if (OBJ_OWN2(o) == 0 && OBJ_OWN1(o) == 0) { OBJ_OWN3(o) = 120; OBJ_STATE(o)++; return; }
    if (OBJ_OWN1(o) == 0 || (W16(0x057E) & 0x8000 && OBJ_OWN1(o) == 1)) return;         /* that bit is of the word at $057F; what it keeps back is open */
    if (OBJ_OWN6(o) || !COUNT_DOWN(OBJ_OWN3(o))) return;
    LivesShown++;
    if (--OBJ_OWN1(o)) OBJ_OWN3(o) = 15;
    effect_voice_6(0x2F);
}
static void type_69(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 3);
    switch (OBJ_STATE(o)) {
    case 0: counter_comes(o); break;
    case 1: counter_counts(o); step_animation(); break;
    case 2: {
        step_animation();
        u16 x = cpu.x;                                  /* the original goes on with X as $BE80E1 leaves it: this object, unless its each-frame routine has left another one there */
        if (OBJ_OWN1(x) | OBJ_OWN2(x)) { OBJ_STATE(x) = 0; counter_comes(CurObject); break; }
        if (!COUNT_DOWN(OBJ_OWN3(x))) break;
        OBJ_LAYER(x) -= 0x40;
        if (OBJ_LAYER(x) >= 0x0880) break;
        LifeCounter = 0;
        remove_object_keep_palette();
        break;
    }
    }
}
NATIVE(0xB6A892, type_69, RTL, 0) { type_69(); }

/* ---- type $34: a balloon, OBJ_OWN3 = how many lives (1-3); it rises when OBJ_OWN1 has run out ------------------------------------------------------- */
static void collect_balloon(u16 o)
{
    int counter = COUNTER(show_lives());
    mark_collected();
    effect_voice_7(0x73);
    Lives += OBJ_OWN3(o);
    OBJ_OWN1(counter) += OBJ_OWN3(o);
    OBJ_OWN6(counter) = o;
    put_on_picture(o);
    OBJ_OWN1(o) = 0x1480;
    OBJ_OWN5(o) = 0x0B40;
    OBJ_STATE(o) = 2;
}

/* $B6A801, $B6A806, $B6A80B: a balloon that is given at once, with 1 to 3 lives */
static void give_at_once(u16 o, u16 lives) { OBJ_OWN3(o) = lives; collect_balloon(o); }

/* $B6A702 */
static void type_34(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 10);
    check_counter();
    ASSUME(OBJ_ANIM_PLACE(o) >= 0x88E2 && OBJ_ANIM_PLACE(o) <= 0xEF56);      /* each of the 11 scripts with this type starts an animation; the 5686 steps of all 440 lie there */
    switch (OBJ_STATE(o)) {
    case 0: case 1:
        if (OBJ_STATE(o)) { OBJ_SPEED_Y(o) += OBJ_OWN2(o); step_both(); }
        else if (COUNT_DOWN(OBJ_OWN1(o))) OBJ_STATE(o)++;
        place_picture_box();
        if (touches_played_kong(0x41)) { collect_balloon(o); return; }
        step_animation();
        remove_if_beside_or_below();
        return;
    case 2: {                                           /* to the counter */
        bool there = glide(X_OF(o), OBJ_OWN1(o));
        there &= glide(LAYER_OF(o), OBJ_OWN5(o));
        if (there) OBJ_STATE(o)++;
        step_animation();
        return;
    }
    case 3: {
        step_animation();
        int counter = COUNTER(LifeCounter);
        if (counter) {
            if (OBJ_LAYER(counter) < 0x0AC0) return;
            if (OBJ_OWN6(counter) == o) OBJ_OWN6(counter) = 0;
        }
        remove_object();
        return;
    }
    case 4: case 5: case 6:                             /* the rest: made in the middle of a level */
        OBJ_OWN3(o) = OBJ_STATE(o) - 3;
        OBJ_SPEED_Y(o) = 0;
        OBJ_OWN2(o) = 0;
        OBJ_STATE(o) = 1;
        return;
    default: give_at_once(o, OBJ_STATE(o) - 6); return; /* 7-9 */
    }
}
NATIVE(0xB6A702, type_34, RTL, 0) { type_34(); }
/* $B6A80B: the last entry of the table $B6A70C, state 9, also compared by itself. No script and no code sets the states 7 to 9 (docs/enemies1.md) */
NATIVE(0xB6A80B, balloon_of_three, RTL, 0) { u16 o = CurObject; ASSUME(IS_OBJECT(o) && o != 0); check_counter(); give_at_once(o, 3); }

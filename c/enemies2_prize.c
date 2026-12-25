/* Barrels, cards and prizes of the bonus rooms: types $6D and $6E. docs/enemies2.md. Their master is type $6C, c/enemies2_bonus.c */
#include "enemies2_bonus.h"

enum { HIT_STARS = 0x884B };
#define KIND(o)     OBJ_OWN5(o)                 /* of a prize: 1-20, the table below; $80 and more: a sign on a card */
#define MASTER(o)   OBJ_OWN1(o)                 /* of a barrel */
#define SHOWN(o)    OBJ_OWN2(o)                 /* the prize that a barrel shows, 0 none */

/* $B6D22A: another palette for one object */
void other_palette(u16 o, u16 palette)
{
    enum { PRIZES = 0x86F2 };                   /* this one stays loaded, even if nobody uses it for a moment */
    W16(0x8C) = palette;
    u16 place = OBJ_ATTR(o) >> 8 & 0xE;
    if (PALETTE_LOADED(place) == PRIZES) PALETTE_USERS(place)--;
    else release_palette(OBJ_ATTR(o));
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~0x0E00) | (use_palette(W16(0x8C)) & 0x0E00);
}
NATIVE(0xB6D22A, other_palette, RTS, X | Y) { u16 o = cpu.x; ASSUME(IS_OBJECT(o)); other_palette(o, cpu.a); cpu.x = cpu.y = o; }

/* $B6D496: picture, height (from CurObject's) and palette of a prize; true: it got another palette (then the original leaves its number in Y, which $B6DAC2 counts on) */
bool show_prize(u16 o, u16 kind)
{
    enum { PRIZES = 0xF0FD, KINDS = 21, SIGNS = 0x18E0 };   /* records of 6 bytes: picture, palette (0: any), height */
    u16 record;
    ASSUME(IS_OBJECT(o) && IS_OBJECT(CurObject));
    own_bank();
    if (kind < 0x80) {
        ASSUME(KIND(o) == kind && kind < KINDS);        /* all who call have just written it there; the kinds come from the lists and scripts in ROM */
        record = PRIZES + 6 * kind;
        OBJ_PICTURE(o) = word(record);
        if (OBJ_PICTURE(o) == 0) OBJ_LOADED(o) = 0;
    } else {
        OBJ_PICTURE(o) = kind + SIGNS;
        record = PRIZES + 6;                            /* the rest as kind 1 */
    }
    OBJ_Y(o) = word(record + 4) + OBJ_Y(CurObject);
    u16 palette = word(record + 2);
    if (palette == 0 || palette == OBJ_OWN3(o)) return false;
    OBJ_OWN3(o) = palette;
    other_palette(o, palette);
    return true;
}
NATIVE(0xB6D496, show_prize, RTS, Y) { u16 o = cpu.x, kind = cpu.a; cpu.y = show_prize(o, kind) ? o : kind < 0x80 ? 6 * kind : 6; }

/* ---- type $6D: a barrel that shows prizes in turn, until the Kong hits it ----------------------------------------------------------- */
enum { STARTS, SHOWS, HIT, BLINK_1, BLINKS_1, GOES_TO_1, THERE, BLINK_2, BLINKS_2, SHOWS_LATER, HIDES, HIDDEN /* the game with the hidden prize */ };
#define PRIZE_LIST(o)   OBJ_OWN6(o)             /* the number of a list; later the time of the way to barrel 1 */
#define LIST_PLACE(o)   OBJ_ANIM_PLACE(o)

/* the next entry of its list: how long, what; a negative one: from the start */
static void show_next(u16 o)
{
    own_bank();
    ASSUME(PRIZE_LIST(o) < 6 && IS_OBJECT(SHOWN(o)));   /* six lists; the number is the master's OBJ_ANIM_NUMBER, from its script */
    u16 list = word(0xF21B + 2 * PRIZE_LIST(o));
    ASSUME(LIST_PLACE(o) < 0x20);                       /* the longest has 26 bytes */
    u16 entry = word(list + LIST_PLACE(o));
    if (negative(entry)) {
        LIST_PLACE(o) = 0;
        entry = word(list);
    }
    LIST_PLACE(o) += 2;
    OBJ_ANIM_TIME(o) = entry & 0xFF;
    KIND(o) = KIND(SHOWN(o)) = entry >> 8;
    show_prize(SHOWN(o), entry >> 8);
    if (KIND(o)) effect_voice_5(0x21);
}

/* $B6D394: the letters 1 to 4 have sounds of their own */
static void sound_of_prize(void)
{
    u16 number = KIND(CurObject) - 1;
    effect_voice_4(number < 4 ? number + 0x4F : 0x2F);
}
NATIVE(0xB6D394, sound_of_prize, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); sound_of_prize(); }

static void blink(u16 shown, u16 timer, u16 picture)
{
    if (timer & 8) { OBJ_PICTURE(shown) = 0; return; }
    if ((timer & 7) == 0) effect_voice_5(0x21);
    OBJ_PICTURE(shown) = picture;
}

static void show_prizes(u16 o)
{
    ASSUME(IS_OBJECT(MASTER(o)) && IS_OBJECT(SHOWN(o)));
    if (OBJ_GROUND_SHAPE(MASTER(o)) == 0) {             /* the game goes on */
        place_picture_box();
        if (!touches_played_kong(0x01)) {
            if (COUNT_DOWN(OBJ_ANIM_TIME(o))) show_next(o);
            return;
        }
        make_quiet(HIT_STARS);
        OBJ_STATE(o)++;
        sound_of_prize();
    }
    if (OBJ_PICTURE(SHOWN(o)) == 0) show_next(o);       /* not in a pause of the list */
}

static void type_6d(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 12);
    u16 master = MASTER(o), shown = SHOWN(o);
    ASSUME(IS_OBJECT(master) && IS_OBJECT(shown));      /* written by make_member(), $B6D26B-$B6D2C9 */
    switch (OBJ_STATE(o)) {
    case STARTS: {
        u16 list = OBJ_ANIM_NUMBER(master);
        if (negative(list)) { OBJ_STATE(o) = list & 0xFF; break; }      /* $800A: the game with the hidden prize */
        PRIZE_LIST(o) = list;
        OBJ_STATE(o) = OBJ_OWN4(master) ? BLINK_2 : SHOWS;      /* quirk: with a fourth barrel in OBJ_OWN4 that would be 7, but then it is never made in this order, probably */
        if (make_touchable(0xF45F)) {
            SHOWN(o) = NewObject;
            OBJ_OWN1(NewObject) = o;
        }
        if (COUNT_DOWN(OBJ_ANIM_TIME(o))) show_next(o);
        break;
    }
    case SHOWS_LATER:
        OBJ_ANIM_TIME(o) = OBJ_ANIM_SPEED(o);
        OBJ_STATE(o) = SHOWS;
        /* fall through */
    case SHOWS: show_prizes(o); break;
    case HIT:                                           /* the game is won: to the place of barrel 1, in 16 frames */
        if (OBJ_GROUND_SHAPE(master) != 1) break;
        OBJ_SPEED_X(o) = (OBJ_X(master) - OBJ_X(o)) * 16;
        OBJ_SPEED_Y(o) = 0;
        OBJ_OWN6(o) = 0x0F;
        OBJ_STATE(o)++;
        break;
    case BLINK_1: case BLINK_2:                         /* the time stands with the prize, if there is one */
        if (shown) OBJ_OWN6(shown) = OBJ_PICTURE(shown);
        OBJ_ANIM_TIME(shown ? shown : o) = 0x40;
        OBJ_STATE(o)++;
        break;
    case BLINKS_1: case BLINKS_2:
        if (shown == 0) {
            if (COUNT_DOWN(OBJ_ANIM_TIME(o))) { OBJ_STATE(o)++; effect_voice_4(0x26); }
        }
        else if (COUNT_DOWN(OBJ_ANIM_TIME(shown))) OBJ_STATE(o)++;
        else blink(shown, OBJ_ANIM_TIME(shown), OBJ_OWN6(shown));
        break;
    case GOES_TO_1:
        if (COUNT_DOWN(OBJ_OWN6(o))) OBJ_STATE(o)++;
        step_both();
        if (shown) OBJ_X(shown) = OBJ_X(o);
        break;
    case THERE: OBJ_OWN6(master)++; break;              /* the master counts them in each frame */
    case HIDES:
        SHOWN(o) = 0;
        OBJ_STATE(o)++;
        break;
    case HIDDEN:
        if (OBJ_GROUND_SHAPE(master) == 1) { OBJ_STATE(o) = HIT; break; }
        place_picture_box();
        if (touches_played_kong(0x01)) OBJ_GROUND_SHAPE(master) = o;    /* "the Kong has chosen me" */
        break;
    }
}
NATIVE(0xB6D2CA, type_6d, RTL, 0) { type_6d(); }

/* ---- type $6E: prizes, and the cards of the game with the circle ------------------------------------------------------------------- */
enum {
    IN_BARREL, FALLS, BOUNCES, BOUNCES_AGAIN, FOR_THE_COUNTER, CARD_OPENS, CARD_LEAVES, CARD_GOES, CARD_WAITS_TURN, CARD_TURNS_BACK, CARD_TO_MIDDLE,
    FLIES_IN_ARC, FALLS_TO_KONG, FOLLOWS_KONG
};
/* of a card. The master, its OBJ_SMOOTHING, is type $6C; the angle, the size of the circle and the speeds belong to the movement OBJ_STAGE */
#define CARD_MASTER(o)  OBJ_SMOOTHING(o)
#define CARD_NUMBER(o)  OBJ_GROUND_SHAPE(o)
#define RADIUS(o)       OBJ_OWN4(o)
#define RADIUS_GOAL(o)  OBJ_WANTED_Y(o)
#define RADIUS_SPEED(o) OBJ_SPEED_Y(o)
#define SPARKLES(o)     OBJ_OWNER(o)            /* frames left */
#define BLINK(o)        OBJ_OWN8(o)
#define KEPT_PICTURE(o) OBJ_OWN7(o)

static u16 card(void) { ASSUME(IS_OBJECT(CurObject) && IS_OBJECT(CARD_MASTER(CurObject))); return CurObject; }

/* $B6D7B9 */
static void animate_card(void) { if (OBJ_ANIM_NUMBER(CurObject)) step_animation(); }
NATIVE(0xB6D7B9, animate_card, RTS, X) { ASSUME(IS_OBJECT(CurObject)); animate_card(); cpu.x = CurObject; }

/* $B6D7C5: what the master wants in this frame (ORDER in c/enemies2_bonus.c): the low byte what, the high byte who: a number, or from $80 on all.
 * OBJ_OWN6 of the master goes with it */
static void obey(void)
{
    u16 o = card(), master = CARD_MASTER(o), order = OBJ_OWN5(master) & 0xFF, who = OBJ_OWN5(master) >> 8, with = OBJ_OWN6(master);
    ASSUME(order < 6);                                  /* the masters write 0, 1, 3, 4, 5 */
    if (order == 0 || (who < 0x80 && who != CARD_NUMBER(o))) return;
    switch (order) {
    case 1: OBJ_STATE(o) = with; break;
    case 2:                                             /* another circle. Nobody asks for it */
        RADIUS_GOAL(o) = with & 0xFF00;
        RADIUS_SPEED(o) = (with & 0xFF) << 4;
        break;
    case 3:                                             /* faster */
        if (negative(OBJ_SPEED_X(o))) {
            u16 speed = OBJ_SPEED_X(o) - with;
            OBJ_SPEED_X(o) = speed < 0xFA00 ? 0xFA00 : speed;
        } else {
            u16 speed = OBJ_SPEED_X(o) + with;
            OBJ_SPEED_X(o) = speed >= 0x0600 ? 0x0600 : speed;
        }
        break;
    case 4: OBJ_SPEED_X(o) = -OBJ_SPEED_X(o); break;
    case 5:
        OBJ_GROUND_GAP(o) = RADIUS_GOAL(o);
        RADIUS_GOAL(o) = 0;
        OBJ_STATE(o) = CARD_TO_MIDDLE;
        break;
    }
}
NATIVE(0xB6D7C5, obey, RTS, 0) { obey(); }

/* $B6D887 */
static void change_radius(void)
{
    u16 o = CurObject, now = RADIUS(o), goal = RADIUS_GOAL(o), speed = RADIUS_SPEED(o);
    if (now == goal) return;
    if (now > goal) RADIUS(o) = now < speed || (u16)(now - speed) < goal ? goal : now - speed;
    else RADIUS(o) = now + speed > 0xFFFF || (u16)(now + speed) >= goal ? goal : now + speed;
}
NATIVE(0xB6D887, change_radius, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); change_radius(); }

/* $B6D902 */
static void show_card(u16 o) { if (OBJ_PICTURE(o) == 0) OBJ_PICTURE(o) = KEPT_PICTURE(o); }
NATIVE(0xB6D902, show_card, RTS, 0) { ASSUME(IS_OBJECT(cpu.x)); show_card(cpu.x); }

/* $B6D8B0: the card that was just taken flickers while it sparkles; the one whose turn it is does so, too, in some rooms (OBJ_FRAC_X) */
static void flicker_card(void)
{
    u16 o = card(), master = CARD_MASTER(o);
    bool hide;
    if ((OBJ_OWN2(master) & 0x1F) == o) hide = SPARKLES(o) && !(--BLINK(o) & 2);
    else hide = OBJ_FRAC_X(o) && OBJ_OWN1(master) == CARD_NUMBER(o) && (--BLINK(o) & 0xF) < 6;
    if (!hide) show_card(o);
    else if (OBJ_PICTURE(o)) {
        KEPT_PICTURE(o) = OBJ_PICTURE(o);
        OBJ_PICTURE(o) = 0;
    }
}
NATIVE(0xB6D8B0, flicker_card, RTS, 0) { flicker_card(); }

/* $B6D90E: a small star every second frame. Its place: 4 to 11 pixels to the right and above; -4 to 3 was meant, probably: `sbc #$FFFC` adds 4 */
static void sparkle(void)
{
    u16 o = CurObject;
    if (SPARKLES(o) == 0) return;
    SPARKLES(o)--;
    if (FrameCount & 1 || !make_quiet_without_tiles(0x8C5F)) return;
    u16 star = NewObject;
    OBJ_ANIM_SPEED(star) = 0x0300;
    OBJ_X(star) += (random_16() & 7) + 4;
    OBJ_Y(star) += (random_16() & 7) + 4;
}
NATIVE(0xB6D90E, sparkle, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); sparkle(); }

/* $B6D797: not while the last touched one still holds the word */
static bool card_is_touched(void)
{
    u16 o = card();
    if (negative(OBJ_OWN2(CARD_MASTER(o)))) return false;
    place_picture_box();
    if (!touches_played_kong(0x41)) return false;
    make_quiet(HIT_STARS);
    return true;
}
NATIVE(0xB6D797, card_is_touched, RTS, C) { cpu.c = card_is_touched(); }

static void open_card(u16 o)
{
    obey();
    animate_card();
    change_radius();
    flicker_card();
    sparkle();
    move_by_number(OBJ_STAGE(o));
    if (!card_is_touched()) return;
    OBJ_OWN2(CARD_MASTER(o)) = o | 0x8000;
    SPARKLES(o) = 0x3C;
    if (KIND(o) >= 0x15) {                              /* a sign: other colours */
        other_palette(o, 0x8E72);
        effect_voice_4(0x21);
        effect_voice_5(0x21);
    } else if (KIND(o) >= 0x12) {                       /* an order */
        start_animation(0x191);
        OBJ_ANIM_SPEED(o) = 0x0200;
        effect_voice_4(0x49);
        effect_voice_5(0x49);
    }
}

/* the circle closes, until all are in the middle */
static void close_circle(u16 o)
{
    if (RADIUS(o) == 0) {
        effect_voice_5(0x22);
        remove_object();
        return;
    }
    OBJ_OWN6(CARD_MASTER(o))++;                         /* the master waits until nobody counts any more */
    sparkle();
    animate_card();
    change_radius();
    flicker_card();
    move_by_number(OBJ_STAGE(o));
}

/* a banana: taken by touching it */
static void banana_waits(u16 o)
{
    step_animation();
    place_picture_box();
    if (!touches_played_kong(0x41)) return;
    fly_to_counter(o);
    remove_object();
}

/* a prize becomes the real thing: a record of 8 bytes for each kind: type, animation, state after a touch, state when it has come to rest by itself */
static void take_prize(u16 o, bool touched)
{
    enum { TAKEN = 0xF17B, BANANA_BUNCH = 0x15, NINE_BANANAS = 0x78 / 8 + 1 };
    u16 kind = KIND(o);
    if (kind == 8) {                                    /* a single banana */
        W16(0x4C) = W16(0x4C) << 1 | touched;           /* where the original keeps `touched` for a while; below it is shifted back, without its highest bit */
        OBJ_STATE(o)++;
        start_animation(0x190);
        banana_waits(o);                                /* in the same frame */
        return;
    }
    W16(0x4C) &= 0x7FFF;
    ASSUME(kind >= 1 && kind <= 20);                    /* 0, a pause of the list, is never won: show_prizes() takes the next entry when the barrel is hit then */
    own_bank();
    u16 record = TAKEN + 8 * (kind - 1), state = word(record + (touched ? 6 : 4));
    if (touched && negative(state)) return;
    OBJ_STATE(o) = state;
    OBJ_TYPE(o) = word(record);
    if (OBJ_TYPE(o) == BANANA_BUNCH) OBJ_OWN1(o) = kind == NINE_BANANAS ? 1 : 10;       /* how many */
    start_animation(word(record + 2));
}
static void take_if_touched(u16 o)
{
    place_picture_box();
    if (touches_played_kong(0x41)) take_prize(o, true);
}

/* $B6D711, $B6D731: keeps the distance to the Kong, and goes a sixteenth of it */
static void pull_x(u16 o, u16 kong)
{
    OBJ_X(o) += OBJ_X(kong) - OBJ_LAST_X(o);
    OBJ_LAST_X(o) = OBJ_X(kong);
    OBJ_SPEED_X(o) = (OBJ_X(kong) - OBJ_X(o)) * 16;
}
static void pull_y(u16 o, u16 kong)
{
    OBJ_Y(o) += OBJ_Y(kong) - OBJ_LAST_Y(o);
    OBJ_LAST_Y(o) = OBJ_Y(kong);
    OBJ_SPEED_Y(o) = (OBJ_Y(kong) - OBJ_Y(o)) * 16;
}
NATIVE(0xB6D711, pull_x, RTS, X | Y) { ASSUME(IS_OBJECT(cpu.x) && IS_OBJECT(cpu.y)); pull_x(cpu.x, cpu.y); }
NATIVE(0xB6D731, pull_y, RTS, X | Y) { ASSUME(IS_OBJECT(cpu.x) && IS_OBJECT(cpu.y)); pull_y(cpu.x, cpu.y); }

static void type_6e(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 14);
    switch (OBJ_STATE(o)) {
    case IN_BARREL: break;
    case FALLS: case BOUNCES:
        if (drop_and_land()) {
            OBJ_SPEED_Y(o) = OBJ_STATE(o) == FALLS ? 0x0500 : 0x0300;
            OBJ_STATE(o)++;
        }
        take_if_touched(o);
        break;
    case BOUNCES_AGAIN:
        if (drop_and_land()) take_prize(o, false);
        else take_if_touched(o);
        break;
    case FOR_THE_COUNTER:
        banana_waits(o);
        break;
    case CARD_OPENS: open_card(o); break;
    case CARD_LEAVES:                                   /* a wrong one was taken: all go back */
        RADIUS_GOAL(o) = 0;
        RADIUS_SPEED(o) = 0x0100;
        OBJ_WANTED_X(o) = OBJ_SPEED_X(o) = -OBJ_WANTED_X(o);
        OBJ_STATE(o)++;
        effect_voice_5(0x58);
        /* fall through */
    case CARD_GOES: card(); close_circle(o); break;
    case CARD_WAITS_TURN: {                             /* all taken: one after the other, by their number */
        u16 turn = CARD_NUMBER(card()) >= OBJ_OWN3(CARD_MASTER(o)) ? 0 : CARD_NUMBER(o) + 1;
        OBJ_OWN3(o) = (turn << 4) + ((u16)(turn << 4) >> 1);
        RADIUS_SPEED(o) = 0x0140;
        OBJ_STATE(o)++;
    }   /* fall through */
    case CARD_TURNS_BACK:
        card();
        if (COUNT_DOWN(OBJ_OWN3(o))) RADIUS_GOAL(o) = 0;
        close_circle(o);
        break;
    case CARD_TO_MIDDLE:                                /* after the order 5: together, and out again */
        sparkle();
        animate_card();
        show_card(o);
        change_radius();                                /* twice as fast */
        change_radius();
        if (RADIUS(o) == 0) {
            RADIUS_GOAL(o) = OBJ_GROUND_GAP(o);
            OBJ_STATE(o) = CARD_OPENS;
            OBJ_OWN1(CARD_MASTER(card())) = 0;          /* begin with the first one again */
            if (KIND(o) >= 0x80) other_palette(o, 0x86F2);
        }
        move_by_number(OBJ_STAGE(o));
        break;
    case FLIES_IN_ARC:
        step_both();
        OBJ_SPEED_Y(o) += OBJ_WANTED_Y(o);
        if (COUNT_DOWN(OBJ_OWN6(o))) take_prize(o, false);
        else take_if_touched(o);
        break;
    case FALLS_TO_KONG: {
        u16 kong = which_kong();
        OBJ_SPEED_Y(o) -= 0x70;
        if (negative(OBJ_SPEED_Y(o))) OBJ_STATE(o)++;
        pull_x(o, kong);
        step_both();
        step_animation();
        break;
    }
    case FOLLOWS_KONG: {
        step_animation();
        u16 kong = which_kong();
        pull_x(o, kong);
        pull_y(o, kong);
        step_both();
        if (distance(OBJ_X(o), OBJ_X(kong)) < 8 && OBJ_Y(o) >= OBJ_Y(kong) && (u16)(OBJ_Y(o) - OBJ_Y(kong)) < 0x1C) {
            fly_to_counter(o);
            effect_voice_5(0x21);
            remove_object();
        } else put_back_if_far_out();
        break;
    }
    }
}
NATIVE(0xB6D4D8, type_6e, RTL, 0) { type_6e(); }

/* Pieces of a level's beginning and end: memory, a new game, the Kongs' places and colours, objects that wait for a bonus room, what the ground tells the middle of two boxes.
 * $B88131-$B88476, $B8864D, $B898CA-$B89910, $B89ACE. docs/ground.md, "Beginning and end of a level" */
#include "ground.h"
#include "levelrun.h"
#include "player.h"
#include "screens.h"
#include "things.h"
#include "frames.h"

/* ---- memory ---- */
static void clear(u16 from, u16 end) { for (u16 a = end; a != from; ) W8(--a) = 0; }

/* $B88391: all but what a screen hands to the next one ($00-$49, $0500-$0686) and the stack */
void clear_memory(void)
{
    clear(0x004A, 0x0100);
    clear(0x0687, 0x2000);
}
NATIVE(0xB88391, clear_memory, RTL, 0) { clear_memory(); }

/* $B88263: a screen begins without effects */
void clear_effects(void)
{
    Effect1 = Effect2 = Effect3 = Effect4 = 0;
    DarkWanted = DarkNow = 0;
    for (u16 a = 0xE1; a <= 0xED; a += 2) W16(a) = 0;       /* what the screens of the game's beginning move */
    W16(0x4C) = W16(0x4E) = W16(0x50) = 0;
    reg16(0x211B, 0); reg16(0x211D, 0); reg16(0x211F, 0); reg16(0x2120, 0);        /* 16 bits each: also the registers behind them */
}
NATIVE(0xB88263, clear_effects, RTL, 0) { clear_effects(); }

/* $B883B8 */
void begin_new_game(void)
{
    enum { MORE_LIVES = 4 /* bit of CodesEntered */, FIRST_LEVEL = 0xEB, FIRST_PLACE = 0xEC };
    forget_ways();
    KONG_ANIMAL(0) = KONG_ANIMAL(2) = 0;
    AnimalKind = AnimalType2 = 0;
    ActiveKong = 1;
    BananasOwned = BananasShown = 0;
    W16(0x052B) = W16(0x052D) = 0;                          /* BananaDigits */
    W16(0x0571) = 0;
    PlayFrames = PlayMinutes = 0;
    GameFlags = MapFlags = 0;
    Lives = LivesShown = CodesEntered & MORE_LIVES ? 50 : 5;
    HiddenThings = 0;
    LevelNumber = FIRST_LEVEL;
    LevelOnMap = FIRST_PLACE;
}
NATIVE(0xB883B8, begin_new_game, RTL, 0) { begin_new_game(); }

/* ---- the Kongs ---- */
/* $B881FE: colours of the two Kongs: the one who is played bright, the other one as he is when he follows. The second player's Kongs have their own */
static u16 played_or_animal(u16 k) { u16 animal = KONG_ANIMAL(k - 2); return animal ? animal : k; }    /* $B88258: the animal under this one wears the Kong's palette, probably */
void reload_kong_colours(void)
{
    u16 player = W16(0x4C) = TwoPlayerMode == 2 && TwoPlayerTurn != 0 ? 60 : 0;
    if (ActiveKong == 1) {
        reload_palette(played_or_animal(2), 0x849A + player);
        reload_palette(4, 0x8440 + player);
    } else {
        reload_palette(played_or_animal(4), 0x8422 + player);
        reload_palette(2, 0x84B8 + player);
    }
}
NATIVE(0xB881FE, reload_kong_colours, RTL, 0) { reload_kong_colours(); }

/* $B8835B: the second Kong comes into the level: behind the first one, if he is in the game; else he waits for his barrel */
void second_kong_enters(void)
{
    enum { TWO_KONGS = 1 /* bit of GameFlags */ };
    ASSUME(CurObject < 2 * OBJECT_COUNT && CurObject % 2 == 0);
    CurKong = CurObject - 2;
    OBJ_LAYER(CurObject) = 0xD8;
    if (GameFlags & TWO_KONGS) {
        OBJ_STATE(CurObject) = 0x36;
        start_animation_of_kong(0x60);
        return;
    }
    OBJ_PICTURE(CurObject) = 0;
    OBJ_LOADED(CurObject) = 0;
    OBJ_CONTACT(CurObject) = 0;
    OBJ_STATE(CurObject) = 0x0C;
}
NATIVE(0xB8835B, second_kong_enters, RTL, 0) { second_kong_enters(); }

/* $B88425: NewObject to where the level begins: x, y for each level at $BCBF20 */
void place_new_at_start(void)
{
    enum { START_PLACES = 0xBCBF20 };
    u16 o = NewObject;
    ASSUME(A_SLOT(o) && LevelNumber < 0x100);
    OBJ_X(o) = OBJ_LAST_X(o) = rom16(START_PLACES + 4 * LevelNumber);
    OBJ_Y(o) = OBJ_LAST_Y(o) = rom16(START_PLACES + 4 * LevelNumber + 2);
}
NATIVE(0xB88425, place_new_at_start, RTL, 0) { place_new_at_start(); }

/* ---- the objects of a level ---- */
/* $B8840C: they come back into view: their types were taken away while something else was shown */
void restore_types(void)
{
    enum { STAY_AWAY = 0x0200 /* bit of GameFlags */ };
    if (GameFlags & STAY_AWAY) return;
    for (u16 o = 6; o != 2 * OBJECT_COUNT; o += 2) OBJ_TYPE(o) = OBJ_KEPT_TYPE(o);
}
NATIVE(0xB8840C, restore_types, RTL, 0) { restore_types(); }

/* $B88131: the first Kong slaps the ground (animation $67 calls $BEA0EF): whoever stands in box $13 before him is told that it is defeated; for some types something flies up.
 * who: bits of OBJ_CONTACT, who can be hit; the animation asks with 2 and a little later with 1 */
static bool has_no_star(u16 type)               /* $B881BE: most types */
{
    switch (type) {
    case 0x05: case 0x06: case 0x0E: case 0x1A: case 0x29: case 0x2F: case 0x46: case 0x4B: case 0x4D: case 0x4F: case 0x50: return false;
    default: return true;
    }
}
#define StarsMade   W16(0x13775)                /* 0 again at $BEA0EF, when the next slap begins */
void defeat_what_it_touches(u16 who)
{
    enum { STAR = 0xF45F, PUFF = 0x884B };
    if (!touches_object(who)) return;
    if ((OtherObject - 6) & 0x8000) return;     /* a Kong */
    if (LevelNumber >= 0xE0 || LevelNumber == 0x68) return;                 /* the bosses */
    if (StarsMade) return;
    ASSUME(A_SLOT(OtherObject) && (CurKong == 0 || CurKong == 2));          /* who sets CurKong takes 2 from a Kong's slot, 2 or 4 */
    if (!has_no_star(OBJ_TYPE(OtherObject))) {
        u16 self = CurObject;
        CurObject = OtherObject;                /* its place, for the new object */
        bool made = make_touchable(STAR);
        CurObject = self;
        if (!made) return;
        StarsMade++;
        start_animation_of_new(0x190);
        OBJ_SPEED_Y(NewObject) = 0x0900;
        OBJ_STATE(NewObject) = 0x0C;
        OBJ_LAST_X(NewObject) = OBJ_X(CurObject);
        OBJ_LAST_Y(NewObject) = OBJ_Y(CurObject);
    }
    OBJ_MESSAGE(OtherObject) = 1;
    OBJ_SENDER(OtherObject) = CurObject;
    ROLL_PHASE(CurKong) = 2;
    make_quiet(PUFF);
    ObjectsWait = -2;
    HitsInARow = 0;
    count_defeated();
}
NATIVE(0xB88131, defeat_what_it_touches, RTL, 0) { ASSUME(IS_OBJECT(CurObject)); defeat_what_it_touches(cpu.a); }       /* called from the Kong's animation: it is the Kong's slot */

/* $B88296: what an object that bursts gives: `twice` is 2 * its number, 2, 4, 6, 8 the four letters. A letter that is there already, or 0, gives nothing; every eighth time something else */
u16 what_is_hidden(u16 twice)
{
    enum { EVERY = 8, SPECIAL = 0x15 };
    if (twice != 0) {
        if (twice >= 10 || !(rom16(0xB882C5 + twice) & KongLetters)) return twice;
        OBJ_OWN1(CurObject) = twice = 0;
    }
    if (++HiddenThings != EVERY) return twice;
    HiddenThings = 0;
    OBJ_OWN1(CurObject) = SPECIAL;
    return 2 * SPECIAL;
}
NATIVE(0xB88296, what_is_hidden, RTL, X) { ASSUME(cpu.a == cpu.x && cpu.z == (cpu.x == 0) && A_SLOT(CurObject)); cpu.x = what_is_hidden(cpu.x); }

/* $B89ACE: the switch for the lights, NewObject: it stands as GameFlags say */
void set_light_switch(void)
{
    enum { LIGHT_ON = 0x0200, OFF_PICTURES = 0x185, ON_PICTURES = 0x188 };
    ASSUME(NewObject < 2 * OBJECT_COUNT && NewObject % 2 == 0);
    u8 bank = cpu.db;
    bool on = GameFlags & LIGHT_ON;
    OBJ_STATE(NewObject) = on;
    OBJ_CONTACT(NewObject) &= 0x0040;
    OBJ_PROOF(NewObject) = 0;
    start_animation_of_new(on ? ON_PICTURES : OFF_PICTURES);
    cpu.db = bank;
}
NATIVE(0xB89ACE, set_light_switch, RTL, 0) { set_light_switch(); }

/* ---- the middle of what two boxes have in common: the one in $A6-$AD and the one in $AE-$B5 (left, lower, right, upper edge) ---- */
#define BOX(n)          ((s16)W16(0x00A6 + 2 * (n)))
#define MiddleX         W16(0x1B07)
#define MiddleY         W16(0x1B09)
static bool less(u16 a, u16 b) { return (u16)(a - b) & 0x8000; }            /* as the game compares places */
static u16 middle(u16 low1, u16 low2, u16 high1, u16 high2)
{
    u16 low = W16(0x76) = less(low1, low2) ? low2 : low1, high = less(high1, high2) ? high1 : high2;
    return low + ((s16)(u16)(high - low) >> 1);
}
void find_middle_y(void) { MiddleY = middle(BOX(3), BOX(7), BOX(1), BOX(5)); }
void find_middle(void)
{
    MiddleX = middle(BOX(0), BOX(4), BOX(2), BOX(6));
    find_middle_y();
}
NATIVE(0xB8990D, find_middle_y, RTL, 0) { find_middle_y(); }
NATIVE(0xB898CA, find_middle, RTL, Y) { find_middle(); }

/* $B8864D: after a boss */
static void mark_boss(void)
{
    remember_who_finished();
    mark_level(0, false);                                   /* 0: finished; no carry goes in */
}
NATIVE(0xB8864D, mark_boss, RTS, A | X | Y | C)
{
    u16 a = cpu.a, x = cpu.x, y = cpu.y;
    mark_boss();
    cpu.a = a; cpu.x = x; cpu.y = y;
    cpu.c = LevelNumber >= 0x61;                            /* from $BCB922 */
}

/* ---- a level is left ----
 * The picture is dark; where does it go on? Into another room of the level: then the level's frames get the steps that build the room. Or to the map or to Cranky: these set up a stack
 * of their own and never come back, so everything must be written before. */
#define KONG_GOES_TO(k)     W16(0x1705 + (k))       /* the room or level behind the exit that this Kong took */
#define ReturnLevel         W16(0x0565)             /* from a bonus room back to here; negative: another bonus room comes first */
#define KeptAnimal          W16(0x055F)             /* the animal that waits outside the bonus room, and its kind */
#define KeptAnimalKind      W16(0x0561)
#define AnimalBrought       W16(0x055D)
#define LevelOnWay          W16(0x0563)
enum { ROOM_BONUS = 0x0020, ROOM_ANIMAL = 0x0400, ROOM_OF_LEVEL = 0x0800, ANY_ROOM = ROOM_BONUS | ROOM_ANIMAL | ROOM_OF_LEVEL,      /* $81D102 */
       STEPS_NEXT_ROOM = 0x81E3 };

static u16 flags_behind(u16 k) { return mem16(0x81D102 + (u16)(2 * KONG_GOES_TO(k))); }
static void go_to_room(u16 room)
{
    LevelOnMap = room;
    start_step_list(STEPS_NEXT_ROOM);
}
static void go_back(void)
{
    u16 room = ReturnLevel;
    ReturnLevel = 0;
    go_to_room(room);
}

static void leave_bonus_room(u16 k)
{
    if (ReturnLevel & 0x8000) {                     /* $B88578 */
        ReturnLevel = -ReturnLevel;
        go_to_room(KONG_GOES_TO(k));
    } else if (LevelNumber == 0x61 && flags_behind(k) & ROOM_BONUS)
        go_to_room(KONG_GOES_TO(k));
    else
        go_back();
}

static void to_the_map(void) { original(0x808157, RTL); }

/* $B885E7: a boss is beaten: the way to the next world */
static void leave_boss(u16 place, u16 from)
{
    mark_boss();
    LevelOnMap = place;
    LevelNumber = from;
    mark_boss();
    link_places(place, from);
    MapFlags &= ~0x0010;
    to_the_map();
}

/* $B8860A: after the last fight */
static void leave_last_fight(void)
{
    enum { HOARD = 0x4C, PARADE = 0x5E, FIRST_LEVEL = 0x16, TO_THE_END = 0x0400 /* MapFlags */, CRANKY_SCREEN = 0x80EA57 };
    mark_boss();
    LevelNumber = LevelOnMap = HOARD;
    MapFlags |= TO_THE_END;
    GameFlags |= 0x0001;
    ActiveKong = 1;
    LevelNumber = PARADE;
    mark_level(0, false);
    LevelOnMap = LevelNumber = ReturnLevel = LevelOnWay = FIRST_LEVEL;
    save_chosen_game();
    original(CRANKY_SCREEN, RTL);
}

/* $B884B6 */
void go_on_from_level(void)
{
    MapFlags |= 0x0001;
    W16(0x1A6D) = W16(0x1A6B) = 0;                  /* no slow motion (probably that) */
    u16 k = which_kong() - 2;
    if (LevelFlags & ROOM_BONUS) { leave_bonus_room(k); return; }
    if (LevelFlags & ROOM_ANIMAL) {
        KONG_ANIMAL(k) = KeptAnimal;
        AnimalKind = KeptAnimalKind;
        go_back();
        return;
    }
    LevelOnMap = KONG_GOES_TO(k);
    if (flags_behind(k) & ANY_ROOM) {
        if (KONG_ANIMAL(k)) AnimalBrought = AnimalKind;
        keep_collected();
        start_step_list(STEPS_NEXT_ROOM);
        return;
    }
    KONG_ANIMAL(0) = KONG_ANIMAL(2) = 0;
    switch (level_of_room(LevelNumber)) {
    case 0xE0: leave_boss(0xED, 0xEC); break;
    case 0xE1: leave_boss(0xE9, 0xED); break;
    case 0xE5: leave_boss(0xE8, 0xE9); break;
    case 0xE2: leave_boss(0xE7, 0xE8); break;
    case 0xE3: leave_boss(0xE6, 0xE7); break;
    case 0xE4: leave_boss(0x68, 0xE6); break;
    case 0x68: leave_last_fight(); break;
    default:
        finish_level();
        to_the_map();
    }
}
NATIVE(0xB884B6, go_on_from_level, RTL, 0) { go_on_from_level(); }

/* $B8974B: the game begins again, as after the reset but for the logos' first part. It is entered by a jump ($81D600) and ends with one: of the kind GO (docs/frames.md), so that its
 * calls are compared up to the entry of restart() ($808047). The registers are the original's: `sep #$20`, the last `lda #$8F` at 8 bits, `rep #$30`. */
NATIVE(0xB8974B, restart_game, GO, 0)
{
    reg8(0x420C, 0);
    lda8(0x01);
    reg8(0x4200, 0x01);
    lda8(0x8F);
    reg8(0x2100, 0x8F);
    reg8(0x2101, 0);
    reg8(0x2133, 0);
    cpu.m = 0; cpu.xf = 0;
    jump_far(0x808047);
}
/* for C that ends there: the original's `jml`. Does not come back (pc/src/native.c: the game goes on from the top at a GO routine) */
void restart_game(void) { original(0xB8974B, RTL); }

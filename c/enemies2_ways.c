/* Ways in and out: types $6B and $6A (the end of a level), $14 (into a bonus room), $6F (out of one), $4A (the barrel half way). docs/enemies2.md */
#include "enemies2_own.h"

/* what flies away when a wall breaks, scripts of bank $B5 */
static void make_debris(void)
{
    static const u16 pieces[] = { 0x8985, 0x8B01, 0x8B17, 0x8B2D, 0x8B43 };
    for (int i = 0; i < 5; i++) make_quiet(pieces[i]);
}
static void go_to(u16 kong, u16 level) { KONG_GOES_TO(kong - 2) = level; }

/* ---- type $6B: the end of a level under water ------------------------------------------------------------------------------------- */

/* $B6C438 */
static void swim_out(u16 o, u16 kong)
{
    OBJ_STATE(o)++;
    OBJ_CONTACT(kong) = 0;
    OBJ_STATE(kong) = ST_EXIT_SLOW;
    go_to(kong, OBJ_OWN1(o) ? OBJ_OWN1(o) : ReturnLevel);
}
NATIVE(0xB6C438, swim_out, RTS, 0) { ASSUME(IS_OBJECT(cpu.x) && IS_KONG(cpu.y)); swim_out(cpu.x, cpu.y); }

static void type_6b(void)
{
    u16 o = CurObject, kong = which_kong();
    ASSUME(IS_OBJECT(o));
    if (OBJ_STATE(o) != 0) {
        if (OBJ_STATE(kong) == ST_EXIT_SLOW || OBJ_STATE(kong) == ST_EXIT_SLOW_WALK) {
            mark_level(0, false);
            clear_slot();
        } else swim_out(o, kong);                       /* something else has happened to the Kong in between: again */
    }
    else if (!below(OBJ_X(kong), OBJ_X(o))) swim_out(o, kong);
    else if (out_of_picture()) put_back_slot();
}
NATIVE(0xB6C3F1, type_6b, RTL, 0) { type_6b(); }

/* ---- type $6A: the end of a level or a room on land ------------------------------------------------------------------------------- */

/* $B6C4E2 */
static void walk_out(u16 o, u16 kong)
{
    OBJ_STATE(o)++;
    OBJ_Y(kong) = OBJ_Y(o);
    OBJ_STATE(kong) = ST_EXIT;
    go_to(kong, OBJ_OWN1(o) ? OBJ_OWN1(o) : ReturnLevel);
}
NATIVE(0xB6C4E2, walk_out, RTS, 0) { ASSUME(IS_OBJECT(cpu.x) && IS_KONG(cpu.y)); walk_out(cpu.x, cpu.y); }

static void type_6a(void)
{
    enum { PICTURE_HEIGHT = 0xE0 };
    u16 o = CurObject, kong = which_kong();
    ASSUME(IS_OBJECT(o));
    if (OBJ_STATE(o) != 0) {
        if (OBJ_STATE(kong) == ST_EXIT || OBJ_STATE(kong) == ST_EXIT_WALK) {
            if (!(LEVEL_FLAGS(LevelNumber) & LF_BONUS_ROOM)) mark_level(0, false);
            clear_slot();
        } else walk_out(o, kong);
        return;
    }
    if (!below(ScreenBottom - OBJ_Y(o) - CameraY, PICTURE_HEIGHT)) return;      /* below the picture. Quirk: such a one is not put back into the list */
    if (OBJ_CONTACT(kong) == 0 || !(KONG_HELD(kong - 2) & RIGHT)) return;
    if (below(OBJ_X(kong), OBJ_X(o))) {
        if (out_of_picture()) put_back_slot();
    } else if (below(distance(OBJ_Y(kong), OBJ_Y(o)), 5) && OBJ_TOUCHES(kong) & 1) walk_out(o, kong);
}
NATIVE(0xB6C455, type_6a, RTL, 0) { type_6a(); }

/* ---- type $14: the door to a bonus room ------------------------------------------------------------------------------------------- */
enum { IN_WALL /* closed */, NOTHING, GOES_IN, GETS_DARK, OPEN_PIECES, IN_WALL_START, IN_WALL_2, OPEN, OPEN_NOT_KEPT };
#define DOOR_ON_LEFT(o) (OBJ_OWN3(o) & 1)       /* the Kong walks to the left through it */

/* $B6C644 */
static bool walks_away(u16 door, u16 kong)
{
    u16 speed = OBJ_SPEED_X(kong);
    return DOOR_ON_LEFT(door) ? !negative(speed - 1) : negative(speed);
}
NATIVE(0xB6C644, walks_away, RTS, C | X) { ASSUME(IS_OBJECT(CurObject) && IS_KONG(cpu.x)); cpu.c = walks_away(CurObject, cpu.x); }

/* $B6C691 */
static void break_wall(void)
{
    make_debris();
    set_shaking(0x0500);
    mark_collected();                                   /* it stays open */
    two_effects();
}
NATIVE(0xB6C691, break_wall, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); break_wall(); }

/* $B6C5A3: through the door, and where the room lets it out again */
static void set_ways(u16 o)
{
    go_to(which_kong(), OBJ_OWN1(o));
    ReturnLevel = OBJ_OWN2(o);
}
NATIVE(0xB6C5A3, set_ways, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); set_ways(CurObject); }

/* $B6C5B8, $B6C5C1: left from the makers; nothing calls or jumps to them (docs/enemies2.md, "Never reached"). $B6C5C1 notes for the map where the room leads back to, if that is
 * known. If it is not (0), it runs on into $B6C5B8, which takes A for the map and the door's OBJ_OWN2 as the way back, and ends with `rts`, where $B6C5C1 itself ends with `rtl`:
 * called with `jsl` that case would leave a byte of the return address on the stack and go on somewhere else. */
static void unused_set_way_back(u16 map, u16 o) { LevelOnMap = map; ReturnLevel = OBJ_OWN2(o); }
NATIVE(0xB6C5B8, unused_set_way_back, RTS, 0)
{
    ASSUME(IS_OBJECT(cpu.x));                           /* the door, as in the live code beside it ($B6C5A9 loads CurObject): nothing says what X would be, nothing gets here */
    unused_set_way_back(cpu.a, cpu.x);
}
static void unused_note_way_back(void)
{
    ASSUME(ReturnLevel != 0);                           /* with 0 the original leaves by the `rts` of $B6C5B8: no return that a caller with `jsl` could come back from */
    LevelOnMap = ReturnLevel;
}
NATIVE(0xB6C5C1, unused_note_way_back, RTL, 0) { unused_note_way_back(); }

/* $B6C604: OtherObject is the Kong */
static void send_in(u16 o)
{
    u16 kong = OtherObject;
    ASSUME(IS_OBJECT(kong));
    OBJ_STATE(kong) = ST_DOOR;
    OBJ_STATE(o) = GOES_IN;
    OBJ_OWN3(kong) = OBJ_OWN3(o);
    OBJ_Y(kong) = OBJ_Y(o) - 1 + OBJ_OWN4(o);
    if (!(LEVEL_FLAGS(OBJ_OWN1(o)) & 0x0800) && OBJ_BONUS_NUMBER(o))    /* not the rooms that are no bonus rooms */
        mark_level(OBJ_BONUS_NUMBER(o), negative(OBJ_OWN1(o)));         /* the carry from the shift that made the index */
}

/* open: does the Kong come through? */
static bool comes_through(u16 o, u16 who)
{
    u16 kong = played_kong(), state = OBJ_STATE(kong);
    W16(0x76) = kong;
    if (state == ST_PLAYS || state == ST_SWAP_COME) return false;
    if (walks_away(o, kong) || (state != ST_SHOT && !(OBJ_TOUCHES(kong) & 1))) return false;
    place_numbered_box(7);
    return touches_played_kong(who);
}

static void type_14(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 9);
    switch (OBJ_STATE(o)) {
    case IN_WALL:                                       /* a wall with a picture and a palette of its own */
        if (OBJ_MESSAGE(o) == 0) { put_back_if_out(); break; }
        OBJ_CONTACT(o) = 0;
        OBJ_MESSAGE(o) = 0;
        OBJ_STATE(o) = OPEN;
        OBJ_LAYER(o) = 0x00EC;
        OBJ_PICTURE(o) = OBJ_LOADED(o) = 0;
        free_tiles(o);
        release_palette(OBJ_ATTR(o));
        break_wall();
        break;
    case NOTHING: break;
    case GOES_IN: {                                     /* 4 pixels behind the door it is gone */
        u16 kong = which_kong(), way = DOOR_ON_LEFT(o) ? OBJ_X(o) - OBJ_X(kong) : OBJ_X(kong) - OBJ_X(o);
        if (negative(way) || way < 4) break;
        ObjectsWait = 1;
        OBJ_STATE(kong) = ST_GONE;
        ScreenDark = DARKER;
        OBJ_STATE(o)++;
        break;
    }
    case GETS_DARK:
        if (Brightness & 0x0F) break;
        set_ways(o);
        original(0xB884B6, RTL);                        /* go_on_from_level: does not come back */
        break;
    case OPEN_PIECES:
        if (comes_through(o, 0x03)) send_in(o);
        else put_back_if_out();
        break;
    case IN_WALL_START:                                 /* one that has no picture, the wall belongs to the scenery */
        OBJ_PICTURE(o) = OBJ_LOADED(o) = 0;
        OBJ_STATE(o)++;
        /* fall through */
    case IN_WALL_2:
        if (OBJ_MESSAGE(o) == 0) { put_back_if_out(); break; }
        OBJ_CONTACT(o) = 0;
        OBJ_MESSAGE(o) = 0;
        OBJ_STATE(o) = OPEN_PIECES;
        OBJ_LAYER(o) = 0x00C0;
        start_animation(0x157);
        break_wall();
        break;
    case OPEN: case OPEN_NOT_KEPT:
        if (comes_through(o, 0x43)) {
            if (OBJ_STATE(o) == OPEN_NOT_KEPT) mark_collected();
            send_in(o);
        } else if (out_of_picture()) put_back_slot();
        break;
    }
}
NATIVE(0xB6C4FF, type_14, RTL, 0) { type_14(); }

/* ---- type $6F: here the Kong comes back from the bonus room OBJ_OWN1 --------------------------------------------------------------- */

/* $B6F3D4: the wall breaks from behind, so its pieces fly the other way than the object looks */
static void break_from_behind(void)
{
    u16 o = CurObject;
    effect_voice_5(0x14);
    ObjectsWait = 0;
    OBJ_PICTURE(o) = OBJ_LOADED(o) = OBJ_CONTACT(o) = 0;
    OBJ_ATTR(o) ^= FLIP_X;
    make_debris();
    OBJ_ATTR(o) ^= FLIP_X;
    set_shaking(0x0500);
}
NATIVE(0xB6F3D4, break_from_behind, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); break_from_behind(); }

static void type_6f(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 7);
    switch (OBJ_STATE(o)) {
    case 0: case 3:
        if (OBJ_OWN1(o) != LevelNumber) { put_back_if_out(); break; }           /* LevelNumber is still the room at this moment */
        OBJ_OWN2(o) = 0x30;
        OBJ_STATE(o)++;
        break;
    case 1: case 4:
        if (COUNT_DOWN(OBJ_OWN2(o))) OBJ_STATE(o)++;
        else if (OBJ_OWN2(o) == 8) break_from_behind();
        break;
    case 2: shoot_kong(); remove_object(); break;       /* states 0-2: nothing is left of it */
    case 5:                                             /* states 3-6: the hole stays to be seen */
        shoot_kong();
        OBJ_STATE(o)++;
        start_animation(0x157);
        break;
    case 6: remove_if_out(); break;
    }
}
NATIVE(0xB6F375, type_6f, RTL, 0) { ASSUME(ActiveKong < 3 && IS_OBJECT(KONG_ANIMAL(0)) && IS_OBJECT(KONG_ANIMAL(2))); type_6f(); }

/* ---- type $4A: the barrel half way: from now on the level begins at the room OBJ_OWN1 ------------------------------------------------ */
enum { WAIT_IN_BARREL = 0x3C };
#define KEPT_STATE(o)        OBJ_OWN3(o)        /* of the Kong, and of the other one, while they are in the barrel */
#define KEPT_STATE_BEHIND(o) OBJ_OWN4(o)

static void hide(u16 o) { OBJ_PICTURE(o) = OBJ_LOADED(o) = OBJ_ANIM_TIME(o) = 0; }

/* $B6F856 */
static void hide_animal(u16 k)
{
    u16 animal = KONG_ANIMAL(k);
    if (animal == 0) return;
    hide(animal);
    OBJ_ANIM_SPEED(animal) = 0;
    OBJ_STATE(animal) = 5;
}
NATIVE(0xB6F856, hide_animal, RTS, X) { u16 k = cpu.y - 2; ASSUME(k < 4 && IS_OBJECT(KONG_ANIMAL(k))); hide_animal(k); }

/* $B6F7DB. Quirk: without an animal it writes to the slot 0, which nobody uses */
static void show_animal(u16 k)
{
    OBJ_STATE(KONG_ANIMAL(k)) = LevelLook == LOOK_WATER ? 4 : 1;
}
NATIVE(0xB6F7DB, show_animal, RTS, X) { u16 k = cpu.y - 2; ASSUME(k < 4 && IS_OBJECT(KONG_ANIMAL(k))); show_animal(k); }

/* $B6F7F6 */
static void hide_kongs(u16 o)
{
    u16 kong = which_kong();
    OBJ_X(kong) = OBJ_X(o);
    OBJ_Y(kong) = OBJ_Y(o) + 8;
    OBJ_SPEED_X(kong) = OBJ_SPEED_Y(kong) = 0;
    hide(kong);
    KEPT_STATE(o) = OBJ_STATE(kong);
    OBJ_STATE(kong) = ST_ABSENT;
    hide_animal(kong - 2);
    if (!(GameFlags & GF_TWO_KONGS)) return;
    kong ^= 6;
    KEPT_STATE_BEHIND(o) = OBJ_STATE(kong);
    OBJ_STATE(kong) = ST_ABSENT;
    hide(kong);
}
NATIVE(0xB6F7F6, hide_kongs, RTS, 0) { ASSUME(IS_OBJECT(CurObject) && IS_OBJECT(KONG_ANIMAL(0)) && IS_OBJECT(KONG_ANIMAL(2))); hide_kongs(CurObject); }

/* $B6F7B5 */
static void show_kongs(u16 o)
{
    u16 kong = which_kong();
    OBJ_STATE(kong) = KEPT_STATE(o);
    show_animal(kong - 2);
    if (GameFlags & GF_TWO_KONGS) OBJ_STATE(kong ^ 6) = KEPT_STATE_BEHIND(o);
}
NATIVE(0xB6F7B5, show_kongs, RTS, 0) { ASSUME(IS_OBJECT(CurObject) && IS_OBJECT(KONG_ANIMAL(0)) && IS_OBJECT(KONG_ANIMAL(2))); show_kongs(CurObject); }

static void enter_here_next_time(u16 o)
{
    W16(0x2E) = OBJ_OWN1(o);
    remember_entry();
}

static void type_4a(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 3);
    switch (OBJ_STATE(o)) {
    case 0:
        if (OBJ_OWN1(o) != LevelNumber) { OBJ_STATE(o)++; break; }
        OBJ_STATE(o) = 2;                               /* the level has begun here: the Kongs are inside */
        OBJ_OWN2(o) = WAIT_IN_BARREL;
        hide_kongs(o);
        break;
    case 1:
        place_picture_box();
        if (!touches_played_kong(0x01)) { step_animation(); put_back_if_far_out(); break; }
        mark_collected();
        enter_here_next_time(o);
        hit_enemies(0x0A);
        remove_object();
        make_without_tiles(LevelLook == LOOK_ICE ? 0xFD23 : 0x8FC7);
        make_splinters();
        effect_voice_5(0x14);
        break;
    case 2:                                             /* shakes more and more, then it bursts */
        if (COUNT_DOWN(OBJ_OWN2(o))) {
            enter_here_next_time(o);
            show_kongs(o);
            hit_enemies(0x0D);
            remove_object();
            make_splinters();
            effect_voice_5(0x14);
        } else if (!(FrameCount & 1) && OBJ_OWN2(o) < 0x30)
            OBJ_X(o) ^= OBJ_OWN2(o) < 6 ? 8 : OBJ_OWN2(o) < 0x12 ? 4 : 1;
        break;
    }
}
NATIVE(0xB6F6DC, type_4a, RTL, 0) { ASSUME(IS_OBJECT(KONG_ANIMAL(0)) && IS_OBJECT(KONG_ANIMAL(2))); type_4a(); }

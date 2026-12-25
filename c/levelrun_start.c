/* A level begins: its parts are loaded, the Kongs and their animal made, and each level says how they come in. docs/levelrun.md */
#include "levelrun.h"

/* ---- others' routines ---- */
static void choose_draw_order(void)     { original(0x80A202, RTS); }
static void make_life_counter(void)     { original(0xB6A816, RTL); }
static void load_palette(u16 palette)   { cpu.a = palette; original(0xBDF210, RTL); }

/* flags of a level, $81D102 */
#define A_LEVEL         0x0001                          /* not a room */
#define SPECIAL         0x0004                          /* fires in the dark cave, or with ... */
#define SPECIAL_LAMP    0x0100                          /* ... a thing that goes with the Kong */
#define BRINGS_ANIMAL   0x0040
#define OWN_RETURN      0x0400
static u16 flags_of(u16 level) { return rom16(0x81D102 + 2 * level); }
#define LevelBefore     W16(0x1E39)                     /* $3E as it was asked for */
#define AnimalBrought   W16(0x055D)

/* ---- the Kongs come in ----
 * These set the state of the Kong and an animation. CurObject = the Kong, $84 = the same - 2. `how`: */
enum { STANDS = 0, WALKS = 1, WALKS_SNOW = 2, RUNS = 3 };       /* 1 and 2 differ only in the state, $31 and $41 */
#define HOW             W16(0x76)
static void take_kong(u16 kong) { CurObject = kong; CurKong = kong - 2; }
static void clear_pictures(u16 o) { OBJ_PICTURE(o) = 0; OBJ_LOADED(o) = 0; }

/* $80869A: the script that makes the animal */
static u16 animal_script(void)
{
    switch (AnimalKind) {
    case 10: return 0x888B;
    case 11: return 0x88B7;
    case 12: return 0x88E3;
    default: return 0x885F;                             /* 9 */
    }
}
NATIVE(0x80869A, animal_script, RTS, Y) { cpu.y = animal_script(); }

/* $80863F: the animal is made below the Kong */
static u16 with_palette_of(u16 attr, u16 other) { return (attr & ~0x0E00) | (other & 0x0E00); }
static void ride_animal(void)
{
    make_touchable(animal_script());
    u16 kong = CurObject, animal = NewObject;
    ANIMAL_OF(kong) = animal;
    OBJ_OWN1(animal) = kong;
    u16 attr = HOW = OBJ_ATTR(kong);                    /* the two change palettes: picture and tiles of the pair are the animal's */
    OBJ_ATTR(kong) = with_palette_of(attr, OBJ_ATTR(animal));
    OBJ_X(animal) = OBJ_X(kong);
    OBJ_Y(animal) = OBJ_Y(kong);
    OBJ_ATTR(animal) = with_palette_of(OBJ_ATTR(animal), attr);
    OBJ_LAYER(kong) = 0xDC;
    OBJ_LAYER(animal) = 0xE4;
    start_rider_animation(0x1E);
}

/* $8085CB: the one who is played */
static void first_kong_comes(u16 how)
{
    HOW = how;
    u16 kong = CurObject;
    ASSUME(kong == 2 || kong == 4);
    take_kong(kong);
    if (ANIMAL_OF(kong)) {
        OBJ_STATE(kong) = how == RUNS ? 0x46 : how == WALKS ? 0x31 : 0x14;
        ride_animal();
        return;
    }
    OBJ_LAYER(kong) = 0xE4;
    switch (how) {
    case WALKS:      OBJ_STATE(kong) = 0x31; start_animation_of_kong(3); break;
    case WALKS_SNOW: OBJ_STATE(kong) = 0x41; start_animation_of_kong(3); break;
    case RUNS:       OBJ_STATE(kong) = 0x46; start_animation_of_kong(2); break;
    default:         start_animation_of_kong(OBJ_TYPE(kong) == 2 ? 1 : 9);
    }
}
NATIVE(0x8085CB, first_kong_comes, RTS, X) { u16 kong = CurObject; first_kong_comes(cpu.a); cpu.x = kong; }

/* $808571: the other one, if he is there */
#define BOTH_KONGS      0x0001                          /* GameFlags */
static void second_kong_comes(u16 how)
{
    HOW = how;
    u16 kong = CurObject;
    ASSUME(kong == 2 || kong == 4);
    take_kong(kong);
    OBJ_LAYER(kong) = 0xD8;
    if (!(GameFlags & BOTH_KONGS)) {
        clear_pictures(kong);
        OBJ_CONTACT(kong) = 0;
        OBJ_STATE(kong) = 0x0C;
    }
    else if (how == WALKS) { OBJ_STATE(kong) = 0x32; start_animation_of_kong(3); }
    else if (how == RUNS)  { OBJ_STATE(kong) = 0x32; start_animation_of_kong(2); }
    else                   { OBJ_STATE(kong) = 0x02; start_animation_of_kong(1); }
}
NATIVE(0x808571, second_kong_comes, RTS, 0) { second_kong_comes(cpu.a); }

/* $808540, $80856C: under water */
static void first_kong_swims(void)
{
    u16 kong = CurObject;
    ASSUME(kong == 2 || kong == 4);
    take_kong(kong);
    if (ANIMAL_OF(kong)) { OBJ_STATE(kong) = 0x30; ride_animal(); return; }
    OBJ_STATE(kong) = 0x2B;
    start_animation_of_kong(0x60);
    OBJ_LAYER(CurObject) = 0xE4;
}
static void second_kong_swims(void) { second_kong_enters(); }
NATIVE(0x808540, first_kong_swims, RTS, 0) { first_kong_swims(); }
NATIVE(0x80856C, second_kong_swims, RTS, 0) { second_kong_swims(); }

/* $80890C: two rooms with something of their own */
static void make_things_of_room(void)
{
    if (LevelNumber == 0x38) make_touchable(0x8DF9);
    if (LevelNumber == 0x3B) make_touchable(0x8E21);
}
NATIVE(0x80890C, make_things_of_room, RTS, 0) { ASSUME(CurObject < 0x34); make_things_of_room(); }      /* a Kong: the scripts take its place */

static u16 other(u16 kong) { return kong ^ 6; }
static void both_come(u16 how_first, u16 how_second)
{
    first_kong_comes(how_first);
    CurObject = other(CurObject);
    second_kong_comes(how_second);
}
static void set_priority_2(u16 o) { OBJ_ATTR(o) = (OBJ_ATTR(o) & 0xCFFF) | 0x2000; }
static void set_speeds(u16 kong, u16 x)
{
    OBJ_SPEED_X(kong) = OBJ_SPEED_X(other(kong)) = x;
    OBJ_SPEED_Y(kong) = OBJ_SPEED_Y(other(kong)) = 0;
}
static void let_only_kongs_run(u16 kong)
{
    ASSUME(ANIMAL_OF(kong) < 0x34);                     /* an object, made by ride_animal() ($B58052 gives $86), or 0-2 */
    set_priority_2(kong);
    set_priority_2(other(kong));
    if (ANIMAL_OF(kong)) set_priority_2(ANIMAL_OF(kong));
    ObjectsWait = 1;                                    /* until he has arrived: the state ends it */
}
#define KONGS_APART     28                              /* pixels */

/* The ways to begin, one for each level: the table $BFFDC8 names one of the eleven that have a NATIVE line with "start_" */

/* $8088F6: they just stand there */
static void start_standing(void) { both_come(STANDS, STANDS); make_things_of_room(); }
NATIVE(0x8088F6, start_standing, RTS, 0) { start_standing(); }

/* $8086E3: shot in from below, alone */
static void start_shot_in(void)
{
    ObjectsWait = 8;
    first_kong_comes(STANDS);
    u16 kong = CurObject;
    OBJ_STATE(kong) = 0x47;
    OBJ_SPEED_X(kong) = 0;
    OBJ_WANTED_X(kong) = 0;
    OBJ_SPEED_Y(kong) = 0x0C00;
    clear_pictures(kong);
    if (ANIMAL_OF(kong)) clear_pictures(ANIMAL_OF(kong));
    kong = other(kong);
    take_kong(kong);
    second_kong_comes(STANDS);
    clear_pictures(kong);
    OBJ_STATE(kong) = 0x0C;
}
NATIVE(0x8086E3, start_shot_in, RTS, 0) { start_shot_in(); }

/* $80879B: they run in from outside, to where the level starts. How far and how fast stands in the unused object 0. */
static void run_in(s16 way, u16 speed)
{
    OBJ_X(0) = way;
    OBJ_SPEED_X(0) = speed;
    both_come(RUNS, RUNS);
    make_things_of_room();
    u16 kong = which_kong();
    OBJ_OWN1(kong) = OBJ_X(kong);                       /* where he stops */
    set_speeds(kong, speed);
    OBJ_X(kong) -= way;
    OBJ_X(other(kong)) = OBJ_X(kong) + (speed & 0x8000 ? KONGS_APART : -KONGS_APART);
    let_only_kongs_run(kong);
}
static void start_running_right(void) { run_in(80, 0x0300); }
static void start_running_left(void)  { run_in(-80, 0xFD00); }
NATIVE(0x80878F, start_running_right, RTS, 0) { start_running_right(); }
NATIVE(0x808739, start_running_left, RTS, 0) { start_running_left(); }

/* $808747, $808753, $80875F, $80876B: the four rooms with an animal of their own */
NATIVE(0x808781, wish_animal, RTS, Y) { ASSUME(CurObject == 2 || CurObject == 4); AnimalKind = cpu.a; ANIMAL_OF(CurObject) = 1; cpu.y = CurObject - 2; }
static void start_swimming(void);
static void start_with_animal(u16 kind, void (*way_in)(void))
{
    u16 kong = CurObject;
    AnimalKind = kind;
    ANIMAL_OF(kong) = 1;                                /* first_kong_comes() puts the animal there */
    way_in();
    OBJ_STATE(ANIMAL_OF(kong)) = 7;
}
NATIVE(0x808747, start_with_animal_9, RTS, 0)  { start_with_animal(9, start_running_right); }
NATIVE(0x808753, start_with_animal_11, RTS, 0) { start_with_animal(11, start_running_left); }
NATIVE(0x80875F, start_with_animal_10, RTS, 0) { start_with_animal(10, start_running_right); }
NATIVE(0x80876B, start_with_animal_12, RTS, 0) { start_with_animal(12, start_swimming); }

/* $8088A8: how far they walk out of a house or a cave */
static u16 way_out(void)
{
    switch (LevelLook) {
    case 4: return 0x30;                                /* snow */
    case 8: return 0x70;
    case 0:
        switch (LevelNumber) {
        case 0x16: return 0x80;                         /* these four begin in other ways in this version: left over */
        case 0x6C: return 0x90;
        case 0x0C: case 0x17: return 0x60;
        }
        return 0x40;
    }
    return LevelNumber == 0x33 ? 0x50 : 0x40;
}
NATIVE(0x8088A8, way_out, RTS, A | X | Y) { cpu.a = way_out(); }

/* $808832 */
static void walk_out(u16 how)
{
    both_come(how, WALKS);
    make_things_of_room();
    u16 kong = which_kong();
    OBJ_OWN1(kong) = way_out();
    OBJ_X(kong) -= 0x40;
    OBJ_X(other(kong)) = OBJ_X(kong) - KONGS_APART;
    set_speeds(kong, 0x0100);
    let_only_kongs_run(kong);
}
NATIVE(0x80882C, start_walking, RTS, 0) { walk_out(WALKS); }
NATIVE(0x808824, start_walking_2, RTS, 0) { walk_out(WALKS_SNOW); }

/* $808929 */
static void start_swimming(void)
{
    first_kong_swims();
    take_kong(other(CurObject));
    second_kong_swims();
    OBJ_LAYER(CurObject) = 0xD8;
}
NATIVE(0x808929, start_swimming, RTS, 0) { start_swimming(); }

/* $8086C5 */
static void let_them_in(void)
{
    cpu.db = 0x80;
    take_kong(which_kong());
    W16(0x7A) = rom16(0xBFFDC8 + 2 * LevelNumber);
    W16(0x7C) = 0x0080;
    original(0x800000 | W16(0x7A), RTS);
}
NATIVE(0x8086C5, let_them_in, RTS, 0) { ASSUME(LevelNumber < 230); let_them_in(); }

/* ---- loading ---- */
/* $80839D */
static void take_animal_along(void)
{
    if (!(LevelFlags & BRINGS_ANIMAL)) { ANIMAL_OF(2) = 0; ANIMAL_OF(4) = 0; return; }
    if (AnimalBrought == 0) return;
    AnimalKind = AnimalBrought;
    AnimalBrought = 0;
    ANIMAL_OF(which_kong()) = 2;
}
NATIVE(0x80839D, take_animal_along, RTS, 0) { take_animal_along(); }

/* $808517: in the looks 7 and 12 the Kongs get priority 2: a part of the scenery stands in front of them */
static void set_kong_priority(void)
{
    if (LevelLook == 12 || LevelLook == 7) set_priority_2(NewObject);
}
NATIVE(0x808517, set_kong_priority, RTS, 0) { ASSUME(NewObject < 0x34); set_kong_priority(); }

/* $808535: takes back the palette that has just been put into the queue for the vblank: a level has loaded them all already */
#define PaletteWrite    W16(0x1AD1)
static void take_back_palette(void) { PaletteWrite = (PaletteWrite - 1) & 15; }
NATIVE(0x808535, take_back_palette, RTS, 0) { take_back_palette(); }

/* $8084D0 */
static void make_kong(u16 kong, u16 script)
{
    NewObject = kong;
    set_up_new(script);
    set_kong_priority();
    take_back_palette();
    place_new_at_start();
}
static void make_kongs(void)
{
    take_animal_along();
    CamAhead = 0;
    W16(0x1A6F) = 2;                                    /* the first two lots of sprite tiles belong to them */
    W16(0x1A8D) = 2;
    make_kong(2, 0x856D);
    W16(0x1A71) = 4;
    make_kong(4, 0x859F);
    make_way();
    let_them_in();
    reload_kong_colours();
}
NATIVE(0x8084D0, make_kongs, RTS, 0) { ASSUME(LevelNumber < 230); make_kongs(); }       /* the tables by level end there */

/* $80845B: rooms with a light of their own */
static void set_light_on(u16 palette)
{
    load_palette(palette);
    W16(0x1E21) = 5;
    GameFlags |= 0x0100;
}
static void set_up_specials(void)
{
    if (!(LevelFlags & SPECIAL)) {
        if (LevelNumber == 0x36 || LevelNumber == 0x3D || LevelNumber == 0x84 || LevelNumber == 0x85) set_light_on(0x8CCE);
        return;
    }
    if (!(LevelFlags & SPECIAL_LAMP)) { set_light_on(0x8F80); return; }
    make_touchable(0x8817);
    u16 o = NewObject;
    OBJ_X(o) = OBJ_X(which_kong());
    OBJ_STATE(o) = 2;
    OBJ_Y(o) = 0x0200;
}
NATIVE(0x80845B, set_up_specials, RTS, 0) { set_up_specials(); }

/* $808367 */
static void clear_for_level(void)
{
    choose_draw_order();
    clear_level_memory();
    /* a new level: the letters are lost, except when it is a room that comes back by itself */
    W16(0x4C) = LevelFlags & A_LEVEL && !(flags_of(LevelBefore) & OWN_RETURN) ? 0 : 0x001F;
    KongLetters &= W16(0x4C);
    GameFlags &= 0xDFC3;
}
NATIVE(0x808367, clear_for_level, RTS, 0) { ASSUME(LevelBefore < 256); clear_for_level(); }        /* it was LevelNumber */

/* $808943 */
static void picture_off(void) { reg8(0x2100, 0x8F); }
NATIVE(0x808943, picture_off, RTS, 0) { picture_off(); }

/* $8082EB: a level (not a room) is where the player comes back to */
static void note_level(void)
{
    LevelFlags = flags_of(LevelOnMap);
    if (LevelFlags & A_LEVEL) W16(0x2E) = LevelOnMap;
}
NATIVE(0x8082EB, note_level, RTS, 0) { ASSUME(LevelOnMap < 256); note_level(); }                 /* a number of a level or room */

/* $8083C5: level 0 = a new game */
static void begin_game(void)
{
    if (LevelNumber) return;
    begin_new_game();
    begin_contest();                                    /* for each of two players */
}
NATIVE(0x8083C5, begin_game, RTS, 0) { begin_game(); }

/* $8083D3: the last part, for both ways in */
static void finish_loading(void)
{
    GameFlags &= ~0x0040;                               /* no pause */
    UploadLimit = LevelLook == 3 && !(LevelFlags & OWN_RETURN) ? 0x1C : 0x2C;           /* bubbles need time in the vblank, too */
    set_up_specials();
    W16(0x16F9) = 0xFF90;
    W16(0x16FB) = 0xFF90;
    W16(0x00F3) = LevelLook == 8 || LevelLook == 10 ? 5 : 6;
    Brightness = 0;
    FadeStep = 3;
    OamPos = OAM_BUFFER;
    hide_unused_sprites();
    start_camera();
    start_object_list();
    if (LevelNumber != 0x5E) make_life_counter();
    if (LevelNumber != 0x34) {
        W16(0x4C) = level_of_room(LevelNumber);
        if (level_of_room(CollectedLevel) == W16(0x4C)) {   /* back from a room: what was taken stays away */
            CollectedLevel = 0;
            restore_collected(true);                    /* the carry is the one of the comparison */
        }
    }
    next_step();
}
NATIVE(0x8083D3, finish_loading, RTS, 0)
{
    ASSUME(LevelNumber < 230 && CollectedLevel < 256);
    ASSUME(StepList >= 0x8000 && StepIndex < 16);       /* the lists of steps lie at $8081xx and are short */
    finish_loading();
}
static void load_first_parts(void)
{
    clear_for_level();
    picture_off();
    play_level_song();
    load_level_pictures();
    set_level_effects();
    load_palette(0x86F2);
}
/* $808301 */
void load_level_parts(void)
{
    replace_level_71();
    load_first_parts();
    if (LevelNumber == 0x68) { load_palette(0x8CCE); load_palette(0x8F80); load_palette(0x829E); }      /* the ship: the fight throws things with these */
    make_kongs();
    begin_bananas();
    finish_loading();
}
/* $808344: without the two things that belong to a new level */
static void load_level_parts_again(void)
{
    load_first_parts();
    make_kongs();
    begin_bananas();
    finish_loading();
}
#define CHECK_NUMBER() ASSUME(LevelNumber < 230)      /* the tables by level end there */
NATIVE(0x808301, load_level_parts, RTS, 0) { CHECK_NUMBER(); load_level_parts(); }
NATIVE(0x808344, load_level_parts_again, RTS, 0) { CHECK_NUMBER(); load_level_parts_again(); }

/* $8082AF: the end of LoadLevel. The part before it stays the original's: the test's jump into any level comes between the two (hook_mode_change). */
static void allow_nmi(void) { reg8(0x4200, 0x81); }
static void load_chosen_level(void)
{
    if (LevelNumber == 0) LevelNumber = 0x16;           /* the first level */
    LevelFlags = flags_of(LevelNumber);
    load_level_parts();
    allow_nmi();
}
NATIVE(0x8082AF, load_chosen_level, RTS, 0) { CHECK_NUMBER(); load_chosen_level(); }

/* $8082D2: a step of the list $81EF, which nothing found starts */
static void load_level_again(void)
{
    stop_interrupts();
    cpu.db = 0x80;
    note_level();
    LevelNumber = LevelOnMap;
    load_level_parts_again();
    allow_nmi();
}
NATIVE(0x8082D2, load_level_again, RTS, 0) { ASSUME(LevelOnMap < 230); load_level_again(); }

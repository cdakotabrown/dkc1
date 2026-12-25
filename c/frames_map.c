/* The map: the Kongs that walk on it; its set-up and its frame. docs/frames.md, docs/screens.md "The map" */
#include "frames.h"

#define MapShown        W16(0x02)       /* 0 the island, else a world's map */
#define ActorNow        W16(0x08AB)
#define LastButton      W16(0x1DF5)     /* the direction that was pressed last, */
#define ButtonTime      W16(0x1DF7)     /* and for how many frames it still counts: a press during a step is not lost */
#define FollowerDelay   W16(0x11A1)     /* frames until the second Kong sets out */
#define PLACE_MAP       0xBCF47B        /* by place: the map it is on, */
#define PLACE_X         0xBCF57B        /* where it is, */
#define PLACE_Y         0xBCF67B
#define PLACE_RIGHT     0xBCF77B        /* and the places next to it: right, left, up, down; 0 = none */
#define OpenWays(place) (0xFC00 + 4 * (place))  /* $7EFC00: the four places a way is open to */
#define BENDS           0x80D13C        /* places $70-$73 are bends of a way: "from, to" for both directions */
#define BARREL_FLIGHT   0x46            /* the animation of Funky's barrel */

/* the map that the place is on is the one to the right or to the left of the one shown: the goal lies outside the picture */
static u16 across_maps(u16 x, u16 map)
{
    if (map == MapShown) return x;
    if (map < MapShown) x -= 0x0200;
    return x + 0x0100;
}
/* speed and looking direction for the way to the goal: 1/32 of the way a frame (in 1/2048 pixel: the step takes 64 frames) */
static void set_out(u16 a)
{
    ActorYSpeed(a) = (ActorYGoal(a) - ActorY(a)) << 5;
    ActorXSpeed(a) = (ActorXGoal(a) - ActorX(a)) << 5;
    ActorAttr(a) ^= ((ActorXSpeed(a) >> 1) ^ ActorAttr(a)) & 0x4000;
}

/* $BCEFCA (loader) and what it leaves at the end of a sequence of pictures (the kind whose first entry is not 0; the other kind is not followed): it has compared the
 * entry's word with $FFFE by subtracting, with the entry's offset in Y, and ends with `plb`. The frame can end behind it, when a Kong that stands has left the map. */
static void animation_run(u16 a)
{
    run_animation(a);
    u32 sequence = 0xBC0000 | rom16(0xBCC3B8 + ActorAnim(a));
    if (rom16(sequence + 4) == 0) return;
    cpu.y = (W16(0x116D + a) & 0x0FF8) | 4;
    cpu.c = 1; sbc(rom16(sequence + cpu.y), 0xFFFE);
    cpu.n = 1; cpu.z = 0;
}

/* $80D3CB: the step itself. When the first Kong crosses x = 256 he has left the map: the next one is set up, from inside the calls of the frame. */
static bool walk_on_map(u16 from)
{
    u16 a = ActorNow;
    animation_run(a);
    move_y_to(a);
    move_x_to(a);
    if (ActorX(0) & 0x0100) {
        LevelOnMap = LevelNumber;
        MapFlags |= 0x0004;
        MapFlags &= ~0x0010;
        W16(0xFBFC) = 0; W16(0xFBFE) = 0; W16(0xFC00) = 0; W16(0xFC02) = 0;
        if (from) push16(from);                         /* the frame's call of the actors and their call of this one stay on the stack */
        push16(0xCEF3);
        cpu.x = a;
        lda(0);
        jump_to(MAP_OF_PLACE);
        return false;
    }
    cpu.y = ActorNow;
    return true;
}

/* where the buttons lead from here: 0 = nowhere */
static u16 place_in_direction(void)
{
    u16 buttons = PadHeld | LastButton;
    u32 table;
    if (buttons & 0x0100) table = PLACE_RIGHT;
    else if (buttons & 0x0200) table = PLACE_RIGHT + 0x100;
    else if (buttons & 0x0800) table = PLACE_RIGHT + 0x200;
    else if (buttons & 0x0400) table = PLACE_RIGHT + 0x300;
    else return 0;
    u16 next = mem8(table + LevelNumber);
    if (next == 0) return 0;
    W16(0x4C) = next;
    u16 ways = OpenWays(LevelNumber & 0xFF);
    for (int i = 0; i < 4; i++) if (W8(ways + i) == next) return next;
    return 0;
}
/* $80D14C, kind 16: the Kong on the map. While he stands (and the picture is bright), a direction with an open way begins a step to the next place. */
bool actor_kong_on_map(u16 from)
{
    if (PadPressed) { LastButton = PadPressed; ButtonTime = 0x20; }
    if (ButtonTime && --ButtonTime == 0) LastButton = 0;
    if ((u16)(ScreenLight - SCREEN_LIT) | ActorXSpeed(0) | ActorYSpeed(0)) return walk_on_map(from);

    u16 goal = 0, bend = LevelNumber - 0x70;
    bool led = false;
    if (bend < 0x20) {                                  /* in a bend he goes on by himself, away from where he came */
        u32 pairs = BENDS + 4 * bend;
        if (rom8(pairs) == LevelOnMap) { goal = rom8(pairs + 1); led = true; }
        else if (rom8(pairs + 2) == LevelOnMap) { goal = rom8(pairs + 3); led = true; }
    }
    if (!led) {
        goal = place_in_direction();
        if (goal == 0) return walk_on_map(from);
        /* the ways with a bend: from one end to the other leads through it, and the bend must know where he came from */
        static const struct { u8 to, from, bend; } through[] = {
            {0xEA, 0xEE, 0x70}, {0x0C, 0x16, 0x72}, {0x16, 0x0C, 0x72}, {0xEE, 0xEA, 0x71}, {0xBF, 0xF4, 0x73}, {0xF4, 0xBF, 0x73},
        };
        for (int i = 0; i < 6; i++) {
            if (goal != through[i].to) continue;
            if (LevelNumber == through[i].from) { LevelOnMap = goal; goal = through[i].bend; }
            break;
        }
    }
    LevelNumber = goal;
    u16 place = LevelNumber & 0xFF;
    ActorXGoal(0) = rom8(PLACE_X + place);
    ActorYGoal(0) = rom8(PLACE_Y + place) | 0x0100;
    ActorXGoal(0) = across_maps(ActorXGoal(0), rom8(PLACE_MAP + place));
    if (ActorKind(2)) {                                 /* with a second Kong the first one stops a little further on, */
        if ((s16)(ActorXGoal(0) - ActorX(0)) < 0) ActorXGoal(0) -= 8;
        else ActorXGoal(0) += 0x10;
    }
    set_out(0);
    FollowerDelay = 12;                                 /* and the second one follows 12 frames later */
    if (ActorAnim(0) == BARREL_FLIGHT) {                /* the barrel flies backwards, twice as fast */
        ActorAttr(0) ^= 0x4000;
        ActorXSpeed(0) <<= 1;
        ActorYSpeed(0) <<= 1;
    }
    return walk_on_map(from);
}

/* $80D353, kind 18: the second Kong: to a place beside the first one's goal */
bool actor_follower_on_map(u16 from)
{
    if (FollowerDelay && --FollowerDelay == 0) {
        u16 x = rom8(PLACE_X + (LevelNumber & 0xFF));
        if (x < ActorXGoal(0)) x -= 0x18;
        ActorXGoal(2) = x + 0x10;
        ActorYGoal(2) = ActorYGoal(0);
        ActorXGoal(2) = across_maps(ActorXGoal(2), mem8(PLACE_MAP + LevelNumber));
        set_out(2);
    }
    return walk_on_map(from);
}

#define MAP_FRAME       0xE677
#define MAP_TILES       0x80E170        /* by map, 4 bytes: address and bank of its tile map, */
#define MAP_PICTURE     0x80E13C        /* of its tiles, */
#define MAP_COLOURS     0x80E1A4        /* 2 bytes: its colours */
#define MAP_PLACES      0xBCF412        /* 2 bytes: the list of its places in bank $BC, ended by 0 */
#define WayMark(place)  W8(0xFAFC + (place))    /* what stands at the place: 0 nothing done, 1-4 and more: done, and by whom */
#define MAP_AGAIN       0x0002          /* MapFlags: Funky's barrel has brought the Kong, */
#define MAP_MOVED       0x0004          /* he has walked over from the map beside this one, */
#define MAP_NEW_WORLD   0x0010          /* a boss was beaten: the way to the next world is shown, */
#define MAP_SHOWN_ONLY  0x0040          /* the map is only shown and left by itself, */
#define MAP_SONG_AGAIN  0x0080          /* the map's music is to begin again */
#define ObjAnimSpeed(a) W16(0x1139 + (a))

static void two_at_place(u16 first, u16 second, u16 x_apart, u16 y_more)
{
    ActorX(second) = mem8(PLACE_X + LevelNumber) - x_apart;
    ActorX(first) = ActorX(second) + 2 * x_apart;
    ActorY(first) = ActorY(second) = mem8(PLACE_Y + LevelNumber) + y_more;
    cpu.v = 0;                                          /* its sums are of a byte and a small number */
}
/* the Kongs at their place; false: the cartridge is not the right one */
static bool place_kongs_on_map(void)
{
    if (!(MapFlags & MAP_AGAIN)) tune(MapFlags & MAP_NEW_WORLD ? 0x1A : 0x0C);
    cpu.db = 0x80;
    clear_memory();
    if (!battery_memory_fits()) { push16(0xE281); jump_to(WRONG_CARTRIDGE_SCREEN); return false; }
    ActorKind(0) = 0x10; ActorAttr(0) = 0x2C00; ActorDepth(0) = 0x0100;
    if (MapFlags & MAP_AGAIN) {
        ActorAnim(0) = BARREL_FLIGHT;
        ActorAttr(0) = 0x6800;
    } else {
        if (GameFlags & 0x0001) { ActorKind(2) = 0x12; ActorAttr(2) = 0x2C20; ActorDepth(2) = 0x0100; }
        bool diddy = ActiveKong == 1;
        ActorAnim(0) = diddy ? 0x1E : 0x1C;
        ActorAnim(2) = diddy ? 0x1C : 0x1E;
        if (MapShown == 0) { ActorAnim(0) -= 4; ActorAnim(2) -= 4; }    /* smaller on the island */
    }
    if (MapFlags & MAP_NEW_WORLD) { ActorAnim(0) += 4; ActorAnim(2) += 4; }
    two_at_place(0, 2, 8, 0x0100);
    return true;
}
/* in a game of two teams the other team stands at its place, too, if that is on this map */
static void place_other_team(void)
{
    if (W16(0x42) != 2) { ActorKind(4) = 0; ActorKind(6) = 0; return; }
    push16(mem8(PLACE_MAP + LevelNumber));
    player_changed_on_map();
    W16(0x4C) = pull16();
    if (mem8(PLACE_MAP + LevelNumber) == W16(0x4C)) {
        ActorKind(4) = 4; ActorAttr(4) = 0x2208; ActorDepth(4) = 0x0100;
        if (GameFlags & 0x0001) { ActorKind(6) = 4; ActorAttr(6) = 0x2228; ActorDepth(6) = 0x0100; }
        bool diddy = ActiveKong == 1;
        ActorAnim(4) = diddy ? 0x1A : 0x18;
        ActorAnim(6) = diddy ? 0x18 : 0x1A;
        two_at_place(4, 6, 6, 0x010C);
    }
    player_changed_on_map();
    if (W16(0x44)) {                                    /* the second player's turn: the colours change places */
        if (!(MapFlags & MAP_AGAIN)) {
            ActorAttr(0) = (ActorAttr(0) & 0xF1FF) | 0x0200;
            ActorAttr(2) = (ActorAttr(2) & 0xF1FF) | 0x0200;
        }
        ActorAttr(4) = (ActorAttr(4) & 0xF1FF) | 0x0C00;
        ActorAttr(6) = (ActorAttr(6) & 0xF1FF) | 0x0C00;
    }
}
/* a mark at each place of the map that a way leads to. Result: the carry as the loop leaves it (for the NMI at the end of the set-up: start_screen()) */
static bool place_marks(void)
{
    bool carry = false;                                 /* clear after the shifts, */
    W16(0x4C) = rom16(MAP_PLACES + 2 * MapShown);
    W16(0x4E) = 0x00BC;
    u16 a = 8;
    for (u16 i = 0; ; i++) {
        u16 place = mem8(0xBC0000 + (u16)(W16(0x4C) + i));
        if (place == 0) break;
        W16(0x50) = place;
        carry = false;
        if (W8(OpenWays(place)) == 0) continue;
        ActorX(a) = rom8(PLACE_X + place);
        ActorY(a) = rom8(PLACE_Y + place) | 0x0100;
        ActorDepth(a) = 1;
        static const u16 marks[] = { 0x2E46, 0x2C40, 0x2C42, 0x2C44, 0x2A48 };
        u8 mark = WayMark(place);
        carry = mark != 0;                              /* and set by the comparisons of a mark that is not 0 */
        ActorAttr(a) = mark < 5 ? marks[mark] : 0x264A;
        ActorKind(a) = 2;
        ActorPicture(a) = 0x0088;
        W16(0x0AE5 + a) = 0x0088;
        a += 2;
    }
    return carry;
}
/* on the island: the picture of the furthest world that is open (4 apart), in the corner. X, Y and the carry end as the original's: start_screen() */
static void place_world_picture(void)
{
    if (MapShown || !W16(0xFFB1)) return;
    W16(0x4C) = 0x1804;
    u16 i;
    for (i = 0; W16(OpenWays(mem8(0x80E670 + i))) == 0; i++) W16(0x4C) += 4;
    if (i) cpu.v = 0;                                   /* of the addition */
    cpu.x = 4 * mem8(0x80E670 + i);
    u16 a;
    bool free = find_free_actor(&a);
    cpu.y = a; cpu.c = 1;                               /* the comparison that ended the search: equal, with the kind or with the end */
    if (!free) return;
    ActorPicture(a) = W16(0x4C);
    ActorKind(a) = 2; ActorX(a) = 0x002C; ActorY(a) = 0x0174; ActorDepth(a) = 0; ActorAttr(a) = 0x20E0;
}

static void show_map(u16 map)
{
    MapShown = map;
    if (MapFlags & MAP_MOVED) {                         /* everything one picture to the side */
        MapFlags &= ~MAP_MOVED;
        ActorKind(4) = 0; ActorKind(6) = 0;
        u16 by = ActorX(0) & 0x8000 ? 0x0100 : 0xFF00;
        ActorXGoal(0) += by; ActorXGoal(2) += by; ActorX(2) += by;
        cpu.c = by == 0xFF00;                           /* `clc`, `adc #$0100` or `sec`, `sbc #$0100`: the last sum's overflow flag stays */
        ActorX(0) = by == 0xFF00 ? sbc(ActorX(0), 0x0100) : adc(ActorX(0), 0x0100);
    } else if (!place_kongs_on_map()) return;
    place_other_team();
    for (u16 a = 8; a != 0x34; a += 2) { ActorKind(a) = 0; W16(0x0AE5 + a) = 0; ObjAnimSpeed(a) = 0; }
    reset_registers();
    reset_draw_order();
    reg16(0x2105, 0x0001);
    reg16(0x212C, 0x0011);
    reg16(0x210B, 0x0001);
    reg16(0x2107, 0x787C);
    reg16(0x2116, 0x7C00);
    copy_far(mem16(MAP_TILES + 4 * MapShown), rom16(MAP_TILES + 2 + 4 * MapShown), 0x0001);     /* a single byte, then all of it */
    reg16(0x2116, 0x7C00);
    copy_far(mem16(MAP_TILES + 4 * MapShown), rom16(MAP_TILES + 2 + 4 * MapShown), 0x0700);
    reg16(0x2116, 0x1000);
    copy_far(mem16(MAP_PICTURE + 4 * MapShown), rom16(MAP_PICTURE + 2 + 4 * MapShown), 0x7000);
    palettes(rom16(MAP_COLOURS + 2 * MapShown), 0x40, 0);
    palettes(0xBF03, 0x20, 0x80);
    reg16(0x2116, 0x0400);
    copy_far(0x0000, 0xC2, 0x0300);
    ScreenBottom = 0;
    W16(0x0895) = 0;
    W16(0x0887) = 0x0200;
    bool carry = place_marks();
    reg16(0x2116, 0x0600);
    copy_far(0x0A74, 0xF8, 0x0020);
    reg16(0x2116, 0x0800);
    for (u16 i = 0; i != 0x60; i++) {                   /* 96 tiles of 2 bit planes become tiles of 4 */
        for (u16 j = 0; j != 16; j += 2) reg16(0x2118, mem16(0xE9D6DC + 16 * i + j));
        for (int j = 0; j < 8; j++) reg16(0x2118, 0);
    }
    cpu.x = 0x0600; cpu.y = 0; cpu.c = carry;           /* the loop's counters at its end; the copies and this loop leave the carry alone */
    place_world_picture();
    ScreenLight = 0x0200;
    FadeAndCount = 0x0002;
    FrameCount = MapFlags & MAP_NEW_WORLD ? 0 : 0x0080;
    rd8(0x804211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 1);
    prepare_oam_dma();
    start_screen(MAP_FRAME);
}

/* $80E1BE: the map that the place LevelNumber is on. A place on no map is a level: it begins. */
static void map_of_place(void)
{
    FrameCount = 0;
    W16(0x0527) = 1;
    picture_off();
    W8(0xFBE6) = W8(0xFAFD);
    cpu.x = LevelNumber & 0xFF;
    u16 map = rom8(PLACE_MAP + cpu.x);
    if (map == 0) { LevelNumber = LevelOnMap; lda(LevelOnMap); jump_to(0x808070); return; }
    show_map(map);
}
NATIVE(0x80E1BE, map_of_place, GO, 0) { map_of_place(); }

/* $80E12B: the island */
static void overview_map(void)
{
    picture_off();
    FrameCount = 0;
    W16(0x0527) = 1;
    show_map(0);
}
NATIVE(0x80E12B, overview_map, GO, 0) { overview_map(); }

/* the direction that leads back to where the Kong came from: the map presses it for him */
static u16 direction_back(void)
{
    static const u16 pad[4] = { 0x0100, 0x0200, 0x0800, 0x0400 };          /* right, left, up, down */
    u16 place = LevelNumber & 0xFF;
    for (int way = 0; way < 4; way++) {
        u16 to = rom8(PLACE_RIGHT + 0x100 * way + place);
        cmp(to, LevelOnMap);
        if (to == LevelOnMap) return pad[way];
    }
    return 0;
}
/* the picture is dark: where the place leads */
static void leave_map(void)
{
    W16(0xFBFC) = 0; W16(0xFBFE) = 0; W16(0xFC00) = 0; W16(0xFC02) = 0;
    original(0x809B9A, RTS);                            /* levelrun: forget_ways_back() */
    W16(0x0563) = LevelNumber;
    LevelOnMap = 0;
    MapFlags &= ~MAP_NEW_WORLD;
    lda(MapFlags & MAP_SHOWN_ONLY);
    if (MapFlags & MAP_SHOWN_ONLY) {
        MapFlags &= ~MAP_SHOWN_ONLY;
        picture_off();
        player_changed_on_map();
        back_to_map();
        return;
    }
    static const struct { u8 place, to; } worlds[] = { {0xEC, 0x16}, {0xED, 0xD9}, {0xE8, 0x24}, {0xE7, 0x40}, {0xE6, 0x30}, {0xE9, 0xA5} };
    lda(LevelNumber);
    for (int i = 0; i < 6; i++) {
        cmp(LevelNumber, worlds[i].place);
        if (LevelNumber == worlds[i].place) { LevelNumber = LevelOnMap = worlds[i].to; lda(worlds[i].to); jump_to(MAP_OF_PLACE); return; }
    }
    MapFlags &= ~MAP_AGAIN;
    lda(LevelNumber);
    cmp(LevelNumber, 0xEA);
    if (LevelNumber == 0xEA) { LevelNumber = 1; lda(1); jump_to(0x808070); return; }
    cmp(LevelNumber, 0xFA);
    if (LevelNumber >= 0xFA) { jump_to(CANDY_SCREEN); return; }
    cmp(LevelNumber, 0xF4);
    if (LevelNumber >= 0xF4) { jump_to(FUNKY_SCREEN); return; }
    cmp(LevelNumber, 0xEE);
    if (LevelNumber >= 0xEE) jump_to(CRANKY_SCREEN);
    else jump_to(0x808070);                             /* enter_level() */
}

/* $B8A02A (ground) writes the name's letters as sprites and ends with the place behind them in X. Outside the game for a team: Y is the index of the name's last letter,
 * the carry the one of its last comparison (of the mode with 1), the overflow the one of its last sum: the last letter's tile, or, behind a place where nothing is left
 * to get, the mark's x. In the game for a team it ends with the tens of the second Kong's count in Y and the sums of the last digit. The frame ends right behind it. */
static void place_name(void)
{
    u16 before = OamPos;
    show_place_name();
    cpu.x = OamPos;
    if (TwoPlayerMode == 1) {
        u16 finished = 0;
        for (u16 level = 0; level != 0xE6; level++) if ((W8(0x0583 + level) & 0x81) == 0x81) finished++;
        u16 x = W16(0x4C) - 8;
        cpu.y = finished / 10;
        cpu.c = x > 0xFFF7; cpu.v = (~x & (x + 8) & 0x8000) != 0;
        return;
    }
    u32 name = 0xB80000 | W16(0x4C);
    u16 last = 0;
    while (!(rom8(name + last) & 0x80)) last++;
    bool complete = OamPos - before == 4 * (last + 2);
    cpu.y = last;
    cpu.c = TwoPlayerMode >= 1;
    cpu.v = complete && (~W16(0x50) & (W16(0x50) + 8) & 0x8000);
}

/* $80E677 */
static void map_frame(void)
{
    new_stack(0x01FF);
    reg16(0x2102, 0);
    reg16(0x420B, 0x0001);
    queued_tiles();
    reg16(0x2116, 0x0400);
    u16 wave = (FrameCount >> 3) & 0x0F;                /* the water: 8 pictures of $380 bytes, there and back */
    if (wave & 8) wave ^= 0x0F;
    W16(0x4C) = wave << 8;
    W16(0x4E) = (wave << 7) + (wave << 8);
    cpu.c = 0; cpu.v = 0;                               /* of these sums, which are small */
    copy_far((u16)((wave << 9) + W16(0x4E)), 0xC2, 0x0380);
    reg8(0x210D, 0); reg8(0x210D, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0);
    reg8(0x2100, Brightness);
    dice();
    if (MapFlags & MAP_SONG_AGAIN) {
        MapFlags &= ~MAP_SONG_AGAIN;
        reg8(0x4200, 1);
        reg8(0x2133, 0);
        tune(0x0C);
        rd8(0x804211);
        reg8(0x2103, 0x80);
        reg8(0x420D, 1);
        prepare_oam_dma();
        start_screen(MAP_FRAME);
        return;
    }
    if (++FrameCount == 0) FrameCount = 0x0300;
    screen_pads();
    cmp(FrameCount, 0xC0);
    if ((MapFlags & MAP_SHOWN_ONLY) || FrameCount < 0xC0) { PadPressed = 0; PadHeld = 0; }      /* nobody steers yet */
    if (FrameCount == 0xC0) {
        cpu.x = LevelNumber & 0xFF;
        if (cpu.x) {
            u16 back = direction_back();
            if (back) PadPressed = back;
        }
    }
    fade();
    cpu.c = 1;
    u16 behind_bends = sbc(LevelNumber, 0x70);          /* its overflow flag stays if the Kongs stand and the map is left */
    cmp(behind_bends, 0x20);
    bool stands = behind_bends >= 0x20 && !(ActorXSpeed(0) | ActorXSpeed(2) | ActorYSpeed(0) | ActorYSpeed(2));
    if (stands) {
        cmp(ScreenLight, SCREEN_LIT);
        if (ScreenLight == SCREEN_LIT) {
            u16 end = MapFlags & MAP_NEW_WORLD ? 0x0150 : 0x0180;
            bool time_up = false;
            if (MapFlags & MAP_SHOWN_ONLY) { cmp(FrameCount, end); time_up = FrameCount == end; }
            if (time_up || (PadPressed & 0xD0C0)) FadeAndCount = FADE_OUT;
        }
        if (!ScreenLight) { leave_map(); return; }
    }
    if (!run_actors(0xE8AF)) return;
    build_sprites();
    draw_ways();
    place_name();
    frame_over(0x80E8BB);
    prepare_oam_dma();
    wait_at(0x80E8BE);
}
NATIVE(0x80E677, map_frame, GO, 0) { map_frame(); }

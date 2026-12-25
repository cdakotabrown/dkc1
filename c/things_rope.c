/* Ropes: types $30 (upright) and $31 (level, swinging). docs/things.md, "Ropes" */
#include "things.h"
#include "player.h"
#include "levelrun.h"
#include "things_ext.h"

#define RopesUsed       W16(0x1B29)     /* bytes of RopeList */
#define ROPE_LIST(i)    W16(0x1B2B + (i))
#define LevelRope       W16(0x1B3B)     /* the word behind the list: the last type $31 that ran */
enum { ROPE_LIST_SIZE = 0x10 };

static u16 here(void) { ASSUME(IS_OBJECT(CurObject)); return CurObject; }

/* ---- type $30 ---- */
static void note_rope(void)                             /* $BFEF2E: RopeList is made anew in each frame */
{
    ASSUME(RopesUsed < ROPE_LIST_SIZE && RopesUsed % 2 == 0);
    ROPE_LIST(RopesUsed) = CurObject;
    RopesUsed = RopesUsed + 2 == ROPE_LIST_SIZE ? 0 : RopesUsed + 2;
}
/* $BFEF44: to and fro around OBJ_OWN1; OBJ_OWN2: how far, to the left in the high byte, to the right in the low one */
static void slide_rope(u16 o)
{
    bool past;
    if (negative(OBJ_WANTED_X(o))) {
        W16(0x0076) = OBJ_OWN1(o) - (OBJ_OWN2(o) >> 8);
        past = below(OBJ_X(o), W16(0x0076));
    } else past = below((OBJ_OWN2(o) & 0xFF) + OBJ_OWN1(o), OBJ_X(o));
    if (past) OBJ_WANTED_X(o) = -OBJ_WANTED_X(o);
    approach_x_plain(2);
}
/* $BFEF83: the Kong is at it: 4 pixels to each side, 12 for one who hardly moves sideways. The carry goes on to the question for the gap only while
 * ActiveKong is 0: with 1 or 2 $809BAE clears it (cmp #$0003, asl), so a rope without a gap is always felt */
static void feel_kong(void)
{
    u16 o = CurObject, kong = kong_registers();
    if (in_gap_of_rope(o, kong, cpu.c)) return;
    u16 speed = OBJ_SPEED_X(kong), reach;
    if (negative(speed)) speed = -speed;
    reach = W16(0x0076) = below(speed, 0x40) ? 12 : 4;
    if (negative(OBJ_Y(kong) - OBJ_Y(o) + 0x18)) return;
    u16 beside = OBJ_X(kong) - OBJ_X(o);
    if (negative(beside)) beside = -beside;
    if (below(beside, reach)) TouchedRope = o;
}
static void run_rope(void)
{
    enum { BEGINS, SLIDES, FLOATS, FLIES, WAITS, RUNS_AWAY };
    u16 o = here();
    ASSUME(OBJ_STATE(o) < 6);                           /* table $BFEE6B */
    switch (OBJ_STATE(o)) {
    case BEGINS:
        OBJ_OWN1(o) = OBJ_X(o);
        OBJ_SMOOTHING(o) = 2;
        OBJ_SPEED_X(o) = OBJ_WANTED_X(o);
        note_rope();
        OBJ_STATE(o) = OBJ_STAGE(o) == 2 ? WAITS : SLIDES;
        return;
    case SLIDES:
        slide_rope(o);
        cpu.c = step_x();
        feel_kong();
        break;
    case FLOATS:                                        /* 2 and 3: no rope gets there. All scripts begin in 0, and the routine sets only 1, 4 and 5 */
        move_by_number(0x1C);                           /* the carry it leaves goes on, see feel_kong() */
        feel_kong();
        break;
    case FLIES:
        move_by_number(0x6A);
        feel_kong();
        break;
    case WAITS:                                         /* until a Kong holds it */
        slide_rope(o);
        cpu.c = step_x();
        feel_kong();
        if (TouchedRope == 0 || TouchedRope != HeldRope || TouchedRope != o) break;
        OBJ_STATE(o)++;
        OBJ_SPEED_X(o) = 0;
        OBJ_WANTED_X(o) = OBJ_OWN3(o);
        break;
    case RUNS_AWAY: {                                   /* OBJ_OWN4 pixels */
        approach_x_plain(1);
        step_x();
        u16 way = OBJ_X(o) - OBJ_OWN1(o);
        if (negative(way)) way = -way;
        if (!below(way, OBJ_OWN4(o))) OBJ_WANTED_X(o) = 0;
        cpu.c = way >= OBJ_OWN4(o);
        feel_kong();
        break;
    }
    }
    park_if_far();
    if (OBJ_TYPE(CurObject)) note_rope();
}
NATIVE(0xBFEE60, run_rope, RTL, 0) { run_rope(); }

/* ---- type $31 ---- */
enum { FIRST_PICTURE = 0x2670, PICTURES = 0x78 };       /* 16 pictures, 8 apart: how far it hangs */
/* $BFED48: its place by its picture; every second frame OBJ_OWN3 more */
static void swing(void)
{
    u16 o = CurObject, aside = (u16)(OBJ_PICTURE(o) - FIRST_PICTURE) >> 3;
    if (OBJ_ATTR(o) & FLIP_X) aside = ~aside + 0x10;
    OBJ_OWN2(o) = aside;
    OBJ_X(o) = OBJ_OWN1(o) + aside;
    if (PictureCount & 1) OBJ_X(o) += OBJ_OWN3(o);
}
static u16 widened(u8 v) { return v & 0x80 ? v | 0xFF00 : v; }
/* $BFEDAA: a Kong who hangs on it: his picture and his place by the rope's picture */
static void hang_on(u16 kong)
{
    enum { X_KONG_1 = 0xBF959E, Y_KONG_1 = 0xBF95BD, X_KONG_2 = 0xBF95DC, Y_KONG_2 = 0xBF95FB };        /* $1F bytes each, by picture / 4 */
    u16 o = CurObject;
    ASSUME(kong == 2 || kong == 4);
    W16(0x0078) = kong;
    u16 pictures = W16(0x0052) = kong == 2 ? 0x063C : 0x0E38;
    if (o != HeldRope) return;
    cpu.db = 0xBF;
    u16 picture = OBJ_PICTURE(o) - FIRST_PICTURE;
    if (OBJ_ATTR(o) & FLIP_X) picture = PICTURES - picture;
    W16(0x004C) = picture;
    OBJ_PICTURE(kong) = (OBJ_OWN4(o) ? PICTURES : picture) + pictures;
    u32 i = picture >> 2;
    ASSUME(i < 0x1F);                                   /* the pictures of the rope's animations */
    W16(0x0076) = rom16((kong == 2 ? Y_KONG_1 : Y_KONG_2) + i);
    OBJ_X(kong) = OBJ_X(o) - widened(rom8((kong == 2 ? X_KONG_1 : X_KONG_2) + i)) - 0x16;
    /* quirk: at $BFEE2B it works out OBJ_OWN3 more for every second frame, as for the rope, and does not store it */
    if (OBJ_OWN4(o) == 0) { OBJ_Y(kong) = (W16(0x0076) & 0xFF) + OBJ_Y(o) - 0x0100; return; }
    OBJ_Y(kong) += OBJ_OWN4(o);                         /* he climbs up at its end, to OBJ_OWN5 */
    OBJ_X(kong) = OBJ_OWN5(o);
}
static void move_kongs(void)                            /* $BFED7A */
{
    u16 o = CurObject, kong = kong_registers();
    W16(0x1923) = cpu.a;                                /* quirk: what the search leaves in A; that is the Kong as long as ActiveKong is 1 or 2 */
    ASSUME(kong == 2 || kong == 4);
    if (OBJ_STATE(kong) != ST_LEVEL_ROPE) return;
    hang_on(kong);
    u16 other = W16(0x1923) ^ 6;
    ASSUME(other == 2 || other == 4);
    if (!negative(OBJ_FLAGS(other)) || OBJ_STATE(other) != ST_FOLLOW_LEVEL_ROPE) return;
    OBJ_OWN4(o) = 0;
    hang_on(other);
}
static void run_level_rope(void)
{
    enum { BEGINS, SWINGS, BEGINS_STILL, HANGS };
    u16 o = LevelRope = here();
    ASSUME(OBJ_STATE(o) < 4);                           /* table $BFECDF */
    switch (OBJ_STATE(o)) {
    case BEGINS_STILL: OBJ_OWN3(o) = 0;                 /* fall through */
    case BEGINS:
        OBJ_OWN1(o) = OBJ_X(o);
        OBJ_STATE(o)++;
        return;
    case SWINGS:
        turn_by_clock();
        swing();
        on_slanted_rope();
        break;
    case HANGS:                                         /* until a Kong takes it */
        if (on_slanted_rope() && OBJ_STATE(which_kong()) == ST_LEVEL_ROPE) {
            OBJ_STATE(o) = SWINGS;
            W16(0x0076) = PictureCount >> 1;
            OBJ_OWN6(o) = (0x55 - W16(0x0076)) & 0x3F;  /* so that turn_by_clock() begins in the middle, probably */
        }
        swing();
        break;
    }
    move_kongs();
    put_back_if_far_out();
}
NATIVE(0xBFECD1, run_level_rope, RTL, 0) { run_level_rope(); }

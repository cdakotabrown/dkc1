/* Bananas, $B8B62F-$B8BEC7, and their list in the ROM. docs/ground.md, "Bananas"
 * They are no objects: a level has groups of them, each a small picture of up to 16 rows with one bit for each banana, 8 pixels apart. A Kong that touches one clears its bit; the banana
 * becomes a small object that flies to the counter. */
#include "ground.h"
#include "things.h"

/* ---- a group, 16 bytes each from $7EC000, in the order of the level's list: column by column, in a column from top to bottom. One more with x = $FFFF ends them ---- */
#define GROUP(g, n)      W16(0xC000 + (u16)(g) + (n))
#define GROUP_X(g)       GROUP(g, 0)    /* from the left end of the level */
#define GROUP_Y(g)       GROUP(g, 2)    /* downwards */
#define GROUP_SPAN(g)    GROUP(g, 4)    /* columns of bananas * 2 */
#define GROUP_WIDTH(g)   GROUP(g, 6)    /* pixels */
#define GROUP_KIND(g)    GROUP(g, 8)    /* 1 or 2; shown if the bit is in ShownKinds */
#define GROUP_BITS(g)    GROUP(g, 10)   /* address in $7E: a word for each column of bananas, bit 15 = upper row */
#define GROUP_BACK(g)    GROUP(g, 12)   /* where to look in the column before, $FFFF = none */
#define GROUP_ON(g)      GROUP(g, 14)   /* where to look in the next column */
enum { GROUP_SIZE = 16, FIRST_BITS = 0xD000, GROUPS_MOST = 165 /* list $66, counted in the ROM */, BITS_END = 0xDD1C /* list $50 */,
       GROUP_TALL = 0x167 /* rows of the screen and of the largest group, and a little */ };

#define ViewX            W16(0x00BE)    /* camera as the groups count: from the left end */
#define ViewY            W16(0x00C0)
#define FirstGroup       W16(0x00C2)    /* where drawing begins: near the picture's upper left corner */
#define ShownKinds       W8(0x00C4)     /* always 1, but for $B6FAEB, which sets 3 (not seen) */
#define TAKER_LEFT       W16(0x00C5)    /* the box that takes bananas: the Kong's who is played ($BF8718). Width 0 = none */
#define TAKER_TOP        W16(0x00C7)
#define TAKER_WIDTH      W16(0x00C9)
#define TAKER_HEIGHT     W16(0x00CB)
#define BananaTile       W16(0x00D1)    /* as in the picture chip: palette, priority, first tile */

/* scratch; later code gets the last values, so they lie where the original has them */
#define T4C  W16(0x4C)
#define T4E  W16(0x4E)
#define T50  W16(0x50)
#define HighBitsAt   W8(0x52)           /* $60 + byte of the sprites' high bits; $80 = the sprite table is full */
#define BitsAt       W16(0x53)
#define T56  W16(0x56)
#define T58  W16(0x58)
#define T5A  W16(0x5A)
#define T5C  W16(0x5C)
#define T5E  W16(0x5E)
#define T60  W16(0x60)
#define T62  W16(0x62)
#define HighBits     W8(0x64)           /* two for each sprite, with a 1 behind them that falls out when the byte is full */
#define ColumnStart  W16(0x68)
#define YBefore      W16(0x6A)

/* tables in this bank */
enum {
    BANK = 0xB80000, LIST_OF_LEVEL = 0xB8B549,
    BIT_WORDS = 0xB8B8D9,               /* [n] = 1 << (n - 1) */
    ROWS_BELOW_TOP = 0xB8BE04, ROWS_ABOVE_BOTTOM = 0xB8BE26,        /* masks of the rows on the screen */
    ROWS_TO = 0xB8BE46, ROWS_FROM = 0xB8BE66,                       /* rows 0..n and n..15 */
    COLUMN_TILE = 0xB8BE88, COLUMN_X = 0xB8BEC8,
    WITHOUT_FIRST = 0xB8BF0A,           /* a byte without its highest bit that is 1 */
    ROW_Y_LOW = 0xB8C00A, ROW_Y = 0xB8C10A,                         /* place of that bit: row * 8, for the upper byte and for the lower one */
    LISTS = 0xC20D
};

/* ---- a level begins, $B8B6AC ------------------------------------------------------------------------------------------------------------ */
/* The bits of one group, column after column from the left. A column ends when a 1 falls out that was put in at the top: so the number of rows is given by where it starts. */
static void unpack_group(u32 from)
{
    u16 at = BitsAt, fresh = rom16(BIT_WORDS + (rom8(from) * 2 & 0x7F));
    from++;
    u16 left = 0; int have = 0;
    do {
        u16 column = fresh;
        for (bool full = false; !full; ) {
            if (have == 0) { left = rom16(from); from += 2; have = 16; }
            full = column & 1;
            column = column >> 1 | (left & 1) << 15;
            left >>= 1; have--;
        }
        W16(at) = column;
        T4C = left | 1 << have;         /* the original's reader, with its own mark behind the bits that are left */
        at += 2;
    } while (--T5A);
    W16(0x66) = fresh;
    W16(0x64) = fresh;
    BitsAt = at;
}

/* $B8B7EA: from every group a way back to the column before and on to the next one, so that the groups near the picture are found without looking at all */
static void link_columns(u16 end)
{
    T5E = end;
    for (;;) {
        T5C = T5E - GROUP_SIZE;
        u16 start = GROUP_BACK(T5E);                        /* for a column's first group: the start of the column before */
        if (start == 0) break;
        T5E = start;
        if (start == T5C) continue;                         /* a single group */
        T60 = start - GROUP_SIZE;
        T62 = GROUP_BACK(start);
        T50 = GROUP_Y(T60);
        for (u16 g = T5C; g != T5E; ) {
            if (GROUP_Y(g) >= T50) { GROUP_BACK(g) = T60; g -= GROUP_SIZE; continue; }
            if (T60 == T62) { for (;; g -= GROUP_SIZE) { GROUP_BACK(g) = T60; if (g == T5E) break; } break; }
            T60 -= GROUP_SIZE;
            T50 = GROUP_Y(T60);
        }
    }
    for (int g = T5C; g >= 0; g -= GROUP_SIZE) GROUP_BACK(g) = 0xFFFF;

    T5E = 0;
    for (;;) {
        T5C = T5E + GROUP_SIZE;
        u16 start = GROUP_ON(T5E);
        if (start == 0) break;
        T5E = start;
        if (start == T5C) continue;
        T60 = start;
        T62 = GROUP_ON(start);
        T50 = GROUP_Y(start) + GROUP_TALL;
        for (u16 g = T5C; g < T5E; ) {
            if (GROUP_Y(g - GROUP_SIZE) < T50) { GROUP_ON(g) = T60; g += GROUP_SIZE; continue; }
            if ((u16)(T60 + GROUP_SIZE) >= T62) { for (; g < T5E; g += GROUP_SIZE) GROUP_ON(g) = T60; break; }
            T60 += GROUP_SIZE;
            T5C = g;
            T50 = GROUP_Y(T60) + GROUP_TALL;
        }
    }
}

/* $B8B6AC: the level's list, 4 bytes a group: kind (1 bit), picture (9), y (11), x (11), each in units of 1 or 8 pixels; 0 ends it */
void begin_bananas(void)
{
    enum { PALETTE = 0x86F2 };
    ASSUME(LevelNumber < 230);
    BananaTile = LevelLook == 7 ? 0x61E0 : 0x71E0;
    BananaPalette = use_palette(PALETTE) | 0x3000;
    for (u16 i = 0; i < 0x26; i++) W8(0x136B5 + i) = 0;     /* no bubbles */
    BubbleTile = 0;
    LifeCounter = 0;
    Extra27 = 0;
    cpu.db = 0xB8;
    W16(0x30) = rom8(LIST_OF_LEVEL + LevelNumber);
    ShownKinds = 1;
    FirstGroup = 0;
    ColumnStart = 0;
    YBefore = 0;
    BitsAt = FIRST_BITS;

    u32 at = BANK | (u16)(LISTS + rom16(BANK + LISTS + 2 * W16(0x30)));
    u16 g = 0;
    for (; rom16(at); g += GROUP_SIZE, at += 4) {
        GROUP_KIND(g) = (rom16(at) & 1) + 1;
        GROUP_X(g) = (rom16(at + 2) & 0xFFE0) / 4;
        GROUP_Y(g) = (rom16(at + 1) & 0x1FFC) * 2;
        GROUP_BITS(g) = BitsAt;
        u16 pictures = rom16(BANK + LISTS - 2);             /* a table of offsets, and what they count from */
        T5C = pictures + rom16(BANK | (u16)(pictures + (rom16(at) & 0x03FE)));
        u32 picture = BANK | T5C;
        T5A = rom8(picture);
        GROUP_SPAN(g) = T5A * 2;
        GROUP_WIDTH(g) = T5A * 8;
        if ((u16)(GROUP_Y(g) - YBefore - 1) & 0x8000) {     /* not below the one before: a new column */
            GROUP_BACK(g) = ColumnStart;
            GROUP_ON(ColumnStart) = g;
            ColumnStart = g;
        }
        YBefore = GROUP_Y(g);
        unpack_group(picture + 1);
    }
    T5E = g;
    GROUP_Y(g) = GROUP_BITS(g) = GROUP_ON(g) = 0;
    GROUP_X(g) = 0xFFFF;
    GROUP_BACK(g) = ColumnStart;
    GROUP_ON(ColumnStart) = g;
    if (g) link_columns(g);
}
NATIVE(0xB8B6AC, begin_bananas, RTL, 0) { begin_bananas(); }

/* ---- each frame -------------------------------------------------------------------------------------------------------------------------- */
static bool is_group(u16 g) { return g % GROUP_SIZE == 0 && g <= GROUPS_MOST * GROUP_SIZE; }
static bool is_sound(u16 g)                                 /* as begin_bananas() makes them */
{
    return is_group(g) && (GROUP_X(g) == 0xFFFF || (GROUP_X(g) < 0x8000 && GROUP_WIDTH(g) == GROUP_SPAN(g) * 4 && GROUP_SPAN(g) <= 0x40
        && GROUP_BITS(g) >= FIRST_BITS && GROUP_BITS(g) + GROUP_SPAN(g) <= BITS_END));
}
static bool goes_on(u16 g) { return GROUP_Y(g) >= GROUP_Y(g - GROUP_SIZE); }        /* g is in the same column as the group before it */

/* $B8B8FB: FirstGroup goes one step towards the place 7 pixels to the left of the picture and 143 lines above it: a column on or back if x is on the wrong side, else up or down in
 * the column. One step in a frame is enough. */
static void find_first_group(void)
{
    u16 left = ViewX - 0x107, top = ViewY - 0x8F;
    if (left & 0x8000) left = 0;
    if (top & 0x8000) top = 0;
    T5E = left; T60 = top;
    u16 g = FirstGroup;
    ASSUME(is_group(g));
    bool below = GROUP_Y(g) >= top;
    if (GROUP_X(g) < left) {
        u16 on = GROUP_ON(g);
        ASSUME(is_group(on));
        if (GROUP_X(on) < left) { FirstGroup = on; return; }
    } else {
        if (GROUP_X(g) == 0xFFFF) return;                   /* the end of the list */
        u16 back = GROUP_BACK(g);
        if (!(back & 0x8000)) {
            ASSUME(is_group(back));
            FirstGroup = back;
            if (GROUP_X(back) >= left) return;
            g = back;
        }
    }
    if (below) {                                            /* up */
        u16 up = g - GROUP_SIZE;
        if (!(up & 0x8000) && GROUP_Y(up) < GROUP_Y(g) && GROUP_Y(up) >= top) FirstGroup = up;
    } else {                                                /* down */
        u16 down = g + GROUP_SIZE;
        if (goes_on(down) && GROUP_Y(down) < top) FirstGroup = down;
    }
}
NATIVE(0xB8B8FB, find_first_group, RTL, 0) { find_first_group(); }

/* A sprite of 16 x 16 pixels straight into the sprite buffer, through the WRAM port; false = the table is full.
 * Bug of the original: "full" ends only the group that is being drawn. Each further group in the picture writes one more sprite, over the high bits at $0400, and a byte of high bits
 * behind them at $0420. */
static bool put_sprite(u16 x, u8 y, u8 tile, u8 attributes)
{
    reg8(0x2180, (u8)x); reg8(0x2180, y); reg8(0x2180, tile); reg8(0x2180, attributes);
    u8 bits = x & 0x8000 ? HighBits >> 1 | 0x80 : HighBits >> 1;
    bool full = bits & 1;
    bits = bits >> 1 | 0x80;                                /* large */
    if (!full) { HighBits = bits; return true; }
    W8(0x03A0 + HighBitsAt) = bits;
    if (++HighBitsAt & 0x80) return false;
    HighBits = 0x80;
    return true;
}

/* $B8BAE1: the bananas of a group that are on the screen */
static void draw_group(u16 g)
{
    u16 y = T58 = GROUP_Y(g) - ViewY;
    if (GROUP_Y(g) < ViewY) T5A = rom16(ROWS_BELOW_TOP + ((u16)(y + 0x8F) >> 3) * 2);
    else T5A = rom16(ROWS_ABOVE_BOTTOM + (y < 0x60 ? 0 : (y - 0x60) >> 3) * 2);
    u16 x = T56 = GROUP_X(g) - ViewX;
    if (GROUP_X(g) < ViewX && x < 0xFFF1) {                 /* begins to the left of the screen: the first columns are left out */
        T4C = (u16)(x + 0x0F + GROUP_WIDTH(g)) >> 3 << 1;   /* 2 * the columns to be drawn */
        u16 skipped = GROUP_SPAN(g) - T4C;
        BitsAt = GROUP_BITS(g) + skipped;
        T56 += skipped * 4;
    } else {
        T4C = (u16)(0x107 - x) >> 3 << 1;
        if (T4C >= GROUP_SPAN(g)) T4C = GROUP_SPAN(g);
        BitsAt = GROUP_BITS(g);
    }
    /* they turn: 8 pictures, two frames each; which one hangs on the place, too */
    u16 turn = (u16)((FrameCount >> 1) * 4 + (FrameCount >> 15) + GROUP_X(g)) + GROUP_Y(g);
    T5C = ((u16)((turn >> 2) + BitsAt - GROUP_BITS(g)) & 0x0E) | BananaTile;
    T58--;
    u8 column = (u8)T4C;
    while (!((column -= 2) & 0x80)) {                       /* from right to left */
        u16 rows = W16(BitsAt + column) & T5A;
        for (int part = 0; part < 2; part++) {              /* the upper eight rows, the lower eight */
            u32 row_y = part == 0 ? ROW_Y_LOW : ROW_Y;
            for (u8 bits = part == 0 ? rows >> 8 : rows & 0xFF; bits; bits = rom8(WITHOUT_FIRST + bits)) {
                u8 down = rom8(row_y + bits);
                u8 tile = (((down >> 2) + rom8(COLUMN_TILE + column)) & 0x0E) + (u8)T5C;
                if (!put_sprite(T56 + rom16(COLUMN_X + column), (u8)(T58 + down + 1), tile & 0xEE, T5C >> 8)) { OamPos = 0x400; return; }
            }
        }
    }
}

/* One more flies to the counter: a small object at this place of the screen, with a speed that brings it there in 32 frames.
 * Slips of the original: if no small object is free the banana is lost, and so is one to the left of the picture; only above the picture it is counted at once. */
static u16 speed_to_counter(u16 place) { return -(place >> 5); }
static u16 swap(u16 v) { return v << 8 | v >> 8; }

static void take_banana(u16 column, u16 row_y)
{
    enum { FLYING_BANANA = 0x8787 };
    bool free = make_small(FLYING_BANANA);
    if (free) {
        cpu.db = 0xB8;
        u16 x = rom16(COLUMN_X + column) + T56 + CamLeftmost - CameraX, y = row_y + T58 - T4C;
        if (x & 0x8000) OBJ_TYPE(NewObject) = 0;
        else {
            OBJ_X(NewObject) = swap(x);                     /* 1/256 pixel */
            OBJ_OWN1(NewObject) = speed_to_counter(swap(x));
        }
        BananaTime = 60;
        if (y & 0x8000) {
            OBJ_TYPE(NewObject) = 0;
            add_bananas(1);
        } else {
            OBJ_Y(NewObject) = swap(y);
            OBJ_OWN2(NewObject) = speed_to_counter(swap(y));
        }
        effect_voice_5(0x21);
    }
}

/* $B8BC5A: the box takes the bananas of a group: first the columns, then the rows, 8 pixels each */
static void take_from_group(u16 g)
{
    ASSUME(TAKER_HEIGHT < 0x100 && TAKER_WIDTH < 0x100);        /* the box of a picture: a byte's worth in the table $BB8000; the tables of masks are no longer */
    u16 columns, last = GROUP_SPAN(g) - 2;
    T56 = GROUP_X(g);
    T58 = GROUP_Y(g);
    T4C = last;
    u16 left = T4E = TAKER_LEFT - T56;
    if (TAKER_LEFT < GROUP_X(g) || left < 8) {
        u16 right = left - 1 + TAKER_WIDTH;
        if (right & 0x8000) return;
        columns = right >> 3 << 1;
        if (columns > last) columns = last;
        BitsAt = GROUP_BITS(g);
    } else {
        u16 first = (left - 8) >> 3 << 1;
        if (first > last) return;
        T56 += first * 4;
        columns = (u16)(--T4E + TAKER_WIDTH) >> 3 << 1;
        if (columns > last) columns = last;
        columns -= first;
        BitsAt = GROUP_BITS(g) + first;
    }
    T4C = CameraY & 0x3FFF;
    u16 top = T50 = (TAKER_TOP & 0x3FFF) - T58;
    if (top & 0x8000 || top < 8) {
        u16 bottom = top - 1 + TAKER_HEIGHT;
        if (bottom & 0x8000) return;
        T5A = rom16(ROWS_TO + (bottom >> 3) * 2);
    } else {
        if (top - 8 >= 0x80) return;
        T5A = rom16(ROWS_FROM + ((top - 8) >> 3) * 2);
        T5A &= rom16(ROWS_TO + ((u16)(top - 1 + TAKER_HEIGHT) >> 3) * 2);
    }
    for (u16 column = columns; !(column & 0x8000); column -= 2) {
        u16 taken = W16(BitsAt + column) & T5A;
        if (!taken) continue;
        W16(BitsAt + column) ^= taken;
        for (u8 bits = taken & 0xFF; bits; bits = rom8(WITHOUT_FIRST + bits)) take_banana((u8)column, rom8(ROW_Y + bits));
        for (u8 bits = taken >> 8; bits; bits = rom8(WITHOUT_FIRST + bits))   take_banana((u8)column, rom8(ROW_Y_LOW + bits));
    }
}

/* $B8BA44: all groups that touch the screen, from FirstGroup on, column by column */
static void draw_groups(void)
{
    T5E = ViewX + 0x100;
    T60 = ViewY + 0xE0;
    u16 above = T60 - GROUP_TALL;
    T62 = above & 0x8000 ? 0 : above;
    ASSUME(is_group(FirstGroup) && ViewX < 0x8000 && ViewY < 0x8000);                   /* no level is that large */
    for (u16 g = FirstGroup; GROUP_X(g) < T5E; ) {
        ASSUME(is_sound(g));
        u16 to_screen = GROUP_X(g) - T5E;                   /* negative; then + the width and the screen's: does it reach into the picture? */
        bool carry = to_screen + GROUP_WIDTH(g) > 0xFFFF, next_column;
        if ((u16)(to_screen + GROUP_WIDTH(g) + 0x10F + carry) & 0x8000) {
            next_column = GROUP_Y(g) >= GROUP_Y(g + GROUP_SIZE) || GROUP_Y(g) >= T60;
            if (!next_column) g += GROUP_SIZE;
        } else if (GROUP_Y(g) >= T60) next_column = true;
        else if (GROUP_Y(g) >= T62) {
            if (GROUP_KIND(g) & W16(0x00C4)) { draw_group(g); take_from_group(g); }     /* (16 bits: the box's x is behind it, but no kind has such a bit) */
            next_column = !goes_on(g + GROUP_SIZE);
            if (!next_column) g += GROUP_SIZE;
        } else {                                            /* above the picture: down to the first one that is not, wherever the ones between are */
            while (!(next_column = !goes_on(g + GROUP_SIZE)) && GROUP_Y(g += GROUP_SIZE) < T62) ASSUME(is_group(g));
        }
        if (next_column) g = GROUP_ON(g);
    }
}

/* $B8B9CB: behind the sprites that are there already */
static void draw_all_bananas(void)
{
    u16 at = OamPos;
    ASSUME(at >= OAM_BUFFER && at % 4 == 0);                /* all who write sprites start at $0200 and add 4 */
    if (at >= 0x400) return;
    reg16(0x2181, at);
    reg16(0x2183, 0);
    u8 sprite = W8(0x4C) = (u16)(at - 0x200) >> 2;
    HighBitsAt = 0x60 + (sprite >> 2);
    W8(0x4C) = sprite;
    HighBits = (W8(0x03A0 + HighBitsAt) & rom8(0xB8BA3C + (sprite & 3))) | rom8(0xB8BA40 + (sprite & 3));
    for (bool carry = true, out = false; !out; carry = out) {               /* the bits of the sprites there move up, the 1 that ends them behind them */
        for (int i = 0; i < 2; i++) { out = HighBits & 0x80; HighBits = HighBits << 1 | carry; carry = out; }
    }
    W8(0x55) = 0x7E;
    u8 bank = cpu.db;
    cpu.db = 0xB8;
    draw_groups();
    cpu.db = bank;
    if (HighBitsAt & 0x80) return;
    u16 byte = (u16)(W16(0x52) - 0x60) & 0x1F, more = 4;
    u8 bits = HighBits;
    for (bool end = false; !end; bits >>= 2) { more--; end = bits & 2; }
    W8(0x0400 + byte) = bits;
    OamPos = 0x200 + byte * 16 + more * 4;
}
NATIVE(0xB8B9CB, draw_all_bananas, RTL, 0) { draw_all_bananas(); }

/* $B8B62F: called by the levels' frames */
void run_bananas(void)
{
    if (LifeCounter & 0x8000) {                             /* asked for from outside */
        LifeCounter = 0;
        original(0xB6A85D, RTL);                            /* enemies: the counter of lives comes down */
    }
    ViewX = CameraX - CamLeftmost;
    ViewY = CameraY & 0x3FFF;
    find_first_group();
    draw_all_bananas();
}
NATIVE(0xB8B62F, run_bananas, RTL, 0) { run_bananas(); }

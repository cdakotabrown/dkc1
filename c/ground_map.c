/* The map of blocks on its way to the picture chip: $818705-$818F0D. docs/ground.md, "Map"
 * When the camera has gone on by 8 pixels, the column (or row) of tiles that it comes to is put together in a buffer (fetch_...) and sent in the next vblank (send_...).
 * The buffers are laid out as the chip's map, 64 x 32 tiles that repeat: a tile's place in them follows from the camera's place. */
#include "ground.h"

#define MapPointer      W16(0x004C)     /* the word of the map that comes next */
#define TileOffset      W16(0x004E)     /* the column or row inside of the block, in bytes ... */
#define TileOffsetTurned W16(0x0050)    /* ... and for a block that is turned round */
#define TILES           0x0A2D          /* 9 blocks of 4 tiles, before they are put where they belong */
enum { TILES_END = 0x0A75, FLIP_X_BLOCK = 0x4000, FLIP_Y_BLOCK = 0x8000, LAYER_2 = 0x00C0, LAYER_2_MAP = 0x4B00, LAYER_2_VRAM = 0x7800 };

/* the edge at which the picture grows */
static u16 edge_x(void) { return CamStepX & 0x8000 ? CameraX : CameraX + 0x0100; }
static u16 edge_y(void) { return CamStepY & 0x8000 ? CameraY : CameraY + 0x00E0; }

/* Four tiles of a block, one below the other or side by side. A tile is a word as in the picture chip; bits 14 and 15 of the map's word turn the block and with it each tile.
 * along: the bit that turns the order of the four; across: the one that takes the column or row on the other side. */
static u16 tile_word(u32 at) { return at >= 0xC00000 ? rom16(at) : mem16(at); }        /* (bank $80 only by the bug at fetch_wide_map_row) */
static void take_block(u16 to, u8 bank, u16 step, u16 along, u16 across)
{
    u16 block = rom16((u32)MapBank << 16 | MapPointer);
    u16 at = (block << 5) + (block & across ? TileOffsetTurned : TileOffset) + (block >> 11 & 1);       /* (the last: a carry; no map has so many blocks) */
    for (u16 i = 0; i < 4; i++)
        W16(to + 2 * i) = tile_word(((u32)bank << 16 | at) + step * (block & along ? 3 - i : i)) ^ (block & 0xC000);
}
static void take_column(u8 bank, u16 x, u16 to_next)
{
    assume_level_map();
    TileOffset = BlocksAddress + (x & 0x18) / 4;
    TileOffsetTurned = BlocksAddress + (~x & 0x18) / 4;
    for (u16 to = TILES; to != TILES_END; to += 8, MapPointer += to_next) take_block(to, bank, 8, FLIP_Y_BLOCK, FLIP_X_BLOCK);
}
static void take_row(u8 bank, u16 y, u16 to_next, u32 map_pointer)
{
    assume_level_map();
    MapPointer = map_pointer;
    TileOffset = BlocksAddress + (y & 0x18) + (map_pointer >> 16);      /* (a carry, which spoils all tiles that are not turned upside down; not seen) */
    TileOffsetTurned = BlocksAddress + (~y & 0x18);
    for (u16 to = TILES; to != TILES_END; to += 8, MapPointer += to_next) take_block(to, bank, 2, FLIP_X_BLOCK, FLIP_Y_BLOCK);
}

/* From the first tile that is in the picture on, into the buffer */
static void put_column(void)
{
    ASSUME(MapLayer == 0 || MapLayer == LAYER_2);               /* set below only */
    u16 at = (CameraY & 0xF8) / 4 | MapLayer;
    u16 from = at & 6;
    TileOffset = from + 0x40;                                   /* 32 tiles */
    for (; from != TileOffset; from += 2) {
        W16(COLUMN_BUFFER + at) = W16(TILES + from);
        at = ((at + 2) & 0x3E) | MapLayer;
    }
}
static void put_row(void)
{
    u16 buffer = MapLayer ? ROW_BUFFER + LAYER_2 : ROW_BUFFER;
    u16 at = (CameraX & 0x01F8) / 4;
    u16 from = at & 6;
    TileOffset = from + 0x42;                                   /* 33 tiles */
    for (; from != TileOffset; from += 2) {
        W16(buffer + at) = W16(TILES + from);
        at = (at + 2) & 0x7E;
    }
}

/* ---- maps stored column by column, 16 blocks each, as most levels have them. Afterwards the data bank is the one that the tables call the blocks' ($80) ---- */
/* The original pushes MapBank as a word, with BlocksBank as its high byte, and pulls one byte before the blocks and one behind them: the buffer is filled, and whatever the caller
 * does next is done, with BlocksBank as data bank. That is $80 for the 12 maps of this kind. The two maps in rows have $D0 and $E1 (5 and 8, table $818BC0); with them camera
 * and tiles would be read from the ROM and nothing written. They never come here: only the loading of looks 3 and 9 chooses them ($B98A44, $B98D73), all 18 levels with these
 * looks have a logic routine that calls $818CE7 and all others one that does not (table $80C56C against $B9801E, 230 of 230), $809F30 and $809F4F ask for the look, the ship
 * ($809F90) is level $68 with map 12, and no loading routine calls a routine of the other kind (docs/ground.md, "Checks"). */
static void assume_map_in_columns(void) { ASSUME(BlocksBank == 0x80); }

/* $818705 */
void fetch_map_column(void)
{
    assume_map_in_columns();
    if ((CameraX & 0xFFF8) == ColumnSent) return;
    u16 x = edge_x();
    MapPointer = (x & 0xFFE0) + MapAddress + (CameraY & 0x01E0) / 16;
    take_column(MapBank, x, 2);
    cpu.db = BlocksBank;
    put_column();
}
NATIVE(0x818705, fetch_map_column, RTL, 0) { fetch_map_column(); }

/* $81890E */
void fetch_map_row(void)
{
    assume_map_in_columns();
    if ((CameraY & 0xFFF8) == RowSent) return;
    u16 y = edge_y();
    take_row(MapBank, y, 0x20, (u16)((CameraX & 0xFFE0) + MapAddress) + (y & 0x01E0) / 16);
    cpu.db = BlocksBank;
    put_row();
}
NATIVE(0x81890E, fetch_map_row, RTL, 0) { fetch_map_row(); }

/* $818B60 */
void fetch_map(void) { MapLayer = 0; fetch_map_column(); fetch_map_row(); }
NATIVE(0x818B60, fetch_map, RTL, 0) { fetch_map(); }

/* $818B6B: mine carts, among others: behind the ways there is a second map of the same blocks */
void fetch_map_both_layers(void)
{
    MapLayer = LAYER_2;
    MapAddress += LAYER_2_MAP;
    fetch_map_column();
    fetch_map_row();
    MapAddress -= LAYER_2_MAP;
    fetch_map();
}
NATIVE(0x818B6B, fetch_map_both_layers, RTL, 0) { fetch_map_both_layers(); }

/* ---- maps stored row by row, 64 blocks each, for places that are higher than one column: water, ice cave, the map of the game ---- */

/* $818CEF. A bug of the original brings levels with two layers here, too: an `rts` is missing at $809F4A, behind the call for them. Their map is not stored like this, and the blocks
 * are looked for in bank $80, so the row is nonsense, made of code and registers; the call after it ($809F65) puts the right row in its place */
void fetch_wide_map_row(void)
{
    if ((CameraY & 0xFFF8) == RowSent) return;
    u16 y = edge_y();
    take_row(BlocksBank, y, 2, (u16)((CameraX & 0xFFE0) / 16 + MapAddress) + (u16)((y & 0xFFE0) * 4) + (y >> 14 & 1));      /* (the last: a carry again) */
    cpu.db = 0x81;
    put_row();
}
NATIVE(0x818CEF, fetch_wide_map_row, RTL, 0) { fetch_wide_map_row(); }

/* $818DFA */
void fetch_wide_map_column(void)
{
    if ((CameraX & 0xFFF8) == ColumnSent) return;
    u16 x = edge_x();
    MapPointer = (x & 0xFFE0) / 16 + MapAddress + (CameraY & 0xFFE0) * 4;
    take_column(BlocksBank, x, 0x80);
    cpu.db = 0x81;
    put_column();
}
NATIVE(0x818DFA, fetch_wide_map_column, RTL, 0) { fetch_wide_map_column(); }

/* $818CE7 */
void fetch_wide_map(void) { fetch_wide_map_row(); fetch_wide_map_column(); }
NATIVE(0x818CE7, fetch_wide_map, RTL, 0) { fetch_wide_map(); }

/* ---- to the picture chip, in the vblank ---- */

/* DMA channel 0, words */
static void dma_words(u16 vram, u16 from, u16 bytes, bool twice)
{
    reg16(0x2116, vram);
    reg16(0x4302, from);
    if (twice) reg16(0x4308, from);                             /* the table address of HDMA: means nothing here */
    reg16(0x4305, bytes);
    reg16(0x4300, 0x1801);
    reg8(0x4304, 0);
    reg8(0x420B, 1);
}
static void send_column_to(u16 vram, u16 buffer)
{
    reg8(0x2115, 0x81);                                         /* 32 words further after each: downwards */
    u16 column = edge_x() / 8 & 0x3F;
    if (column & 0x20) column += 0x03E0;                        /* the right half of the map lies behind the left one */
    dma_words(vram + column, buffer, 0x40, true);
    reg8(0x2115, 0x80);
}
#define RowVram W16(0x004C)
static void send_row_to(u16 vram, u16 buffer)
{
    RowVram = (edge_y() * 4 & 0x03E0) + vram;
    dma_words(RowVram, buffer, 0x40, true);
    dma_words(RowVram + 0x0400, buffer + 0x40, 0x40, true);
}

/* $81883F */
void send_map_column(void)
{
    if ((CameraX & 0xFFF8) == ColumnSent) return;
    ColumnSent = CameraX & 0xFFF8;
    send_column_to(MapVram, COLUMN_BUFFER);
}
NATIVE(0x81883F, send_map_column, RTL, 0) { send_map_column(); }

/* $8188A8: before the first layer's, which notes that the column is sent */
void send_map_column_2(void)
{
    if ((CameraX & 0xFFF8) == ColumnSent) return;
    send_column_to(LAYER_2_VRAM, COLUMN_BUFFER + LAYER_2);
}
NATIVE(0x8188A8, send_map_column_2, RTL, 0) { send_map_column_2(); }

/* $818A6F */
void send_map_row(void)
{
    if ((CameraY & 0xFFF8) == RowSent) return;
    RowSent = CameraY & 0xFFF8;
    send_row_to(MapVram, ROW_BUFFER);
}
NATIVE(0x818A6F, send_map_row, RTL, 0) { send_map_row(); }

/* $818AE9 */
void send_map_row_2(void)
{
    if ((CameraY & 0xFFF8) == RowSent) return;
    send_row_to(LAYER_2_VRAM, ROW_BUFFER + LAYER_2);
}
NATIVE(0x818AE9, send_map_row_2, RTL, 0) { send_map_row_2(); }

/* $818CB0: the tiles of sprites that were queued in the last frame. A bank without bit 15 ends the queue; each entry is taken out by clearing it. */
void send_queued_tiles(void)
{
    reg16(0x4300, 0x1801);
    for (u8 at = 0; ; at += 8) {
        u16 entry = UPLOAD_QUEUE + at;
        u16 bank = W16(entry + 6);
        if (!(bank & 0x8000)) return;
        ASSUME((bank & 0xFF) >= 0xC0 || ((bank & 0xFF) >= 0x80 && W16(entry + 4) >= 0x8000 && W16(entry) != 0 && W16(entry) <= 0x10000 - W16(entry + 4)));        /* the tiles are in ROM: all addresses of the picture table $BBCC9C are */
        reg16(0x4304, bank);                                    /* writes one register too many; the next line sets it right */
        reg16(0x4305, W16(entry));
        reg16(0x2116, W16(entry + 2));
        reg16(0x4302, W16(entry + 4));
        W16(entry + 6) = 0;
        reg8(0x420B, 1);
    }
}
NATIVE(0x818CB0, send_queued_tiles, RTL, 0) { send_queued_tiles(); }

/* ---- $818C66: which map is the level's ---- */
#define MapNumber W16(0x004C)
void choose_level_map(u16 map)
{
    ASSUME(map < 14);                                           /* a number in the code of each routine of loading, 0-13; the tables have 14 rows */
    MapNumber = map;
    u32 row = 0x818B94 + 3 * map;                               /* four tables of 14 rows: map, blocks, (VRAM), shapes */
    MapAddress = rom16(row);
    u8 bank = rom8(row + 0x2C);
    MapBank = rom8(row + 2);
    BlocksBank = bank ? bank : 0x80;
    ShapesAddress = rom16(row + 0x70);
    W16(0x00D9) = 0x8000 | rom8(row + 0x72);
    BlocksAddress = rom16(row + 0x2A);
    MapVram = rom16(0x818BE8 + 2 * map);
    BlockCount = rom16(0x818C2E + 2 * map);
    TerrainRoutine = rom16(0x818C4A + 2 * map);
}
NATIVE(0x818C66, choose_level_map, RTL, 0) { choose_level_map(cpu.a); }

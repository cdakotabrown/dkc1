/* What a level sends to the picture chip in the vblank: one routine for each kind of scenery (table $80C56C, first word). They all send the sprites' tiles, one column and one row of
 * the map and one palette, then set brightness and scrolling. Layers further away move slower. docs/levelrun.md, "In the vblank" */
#include "levelrun.h"

enum { INIDISP = 0x2100, COLDATA = 0x2132, BG3SC = 0x2109, TM = 0x212C, CGWSEL = 0x2130, CGADD = 0x2121, CGDATA = 0x2122, VMADD = 0x2116,
       BG1H = 0x210D, BG1V, BG2H, BG2V, BG3H, BG3V, MDMAEN = 0x420B, HDMAEN = 0x420C };
#define DMA(ch, r)      (0x4300 + 16 * (ch) + (r))
enum { MODE = 0, FROM = 2, BANK = 4, COUNT = 5, LINES = 8 };    /* registers of a channel; LINES: where HDMA is in its table; they set it for DMA, too, which does not look at it */

/* Nobody puts an address in the stack page into a queue: below the stack's pointer the C leaves something else than the original */
static bool in_stack(u8 bank, u16 at) { return at < 0x0200 && (bank == 0x7E || (bank & 0x7F) < 0x40); }
/* the queue at $170F: bytes, place in VRAM, address, bank */
/* Its writers name pictures in the ROM: $BBA7DD and $BBA9AE take address and bank from the table of pictures ($BBCC9C: 2748 entries in banks $8A, $BB and $C0-$FE, and an empty
 * one), $B58366 from a list of the ROM. A source at $2000-$7FFF of a low bank would send the console's own registers to VRAM, among them the beam's position ($2137, $213C,
 * $213D), which depends on time, and the C takes none: an invented $00:20C7 gave one byte of VRAM that differed (level 171, seed 82; with these registers read as 0, none). */
static bool in_registers(u8 bank, u16 at, u16 bytes)            /* a DMA stays in its bank: behind $FFFF it goes on at $0000; 0 bytes are $10000 */
{
    u32 end = (u32)at + (bytes ? bytes : 0x10000);
    return (bank & 0x7F) < 0x40 && ((at < 0x8000 && end > 0x2000) || end > 0x12000);
}
static bool reaches_stack(u8 bank, u16 at, u16 bytes)           /* the same for the stack's page */
{
    u32 end = (u32)at + (bytes ? bytes : 0x10000);
    return (bank == 0x7E || (bank & 0x7F) < 0x40) && ((at < 0x0200 && end > 0x0100) || end > 0x10100);
}
static void assume_tiles(void)
{
    for (int i = 0; i < 6 && W16(UPLOAD_QUEUE + 8 * i + 6) & 0x8000; i++) {
        u8 bank = W8(UPLOAD_QUEUE + 8 * i + 6); u16 at = W16(UPLOAD_QUEUE + 8 * i + 4);
        ASSUME(!in_stack(bank, at) && !reaches_stack(bank, at, W16(UPLOAD_QUEUE + 8 * i)) && !in_registers(bank, at, W16(UPLOAD_QUEUE + 8 * i)));
    }
}
static void send_sprite_tiles(void) { assume_tiles(); send_queued_tiles(); }

/* ---- pieces ---- */
static void scroll(u16 reg, u16 v) { reg8(reg, v); reg8(reg, v >> 8); }
static void show_brightness(void) { reg8(INIDISP, Brightness); }
static void start_hdma(void) { reg16(MDMAEN, W16(0x1B03)); }                    /* FrameMark to $420B: no DMA; HdmaChannels to $420C */
static u16 with_limit(u16 v, s16 most) { return (s16)(v - most) < 0 ? v : most; }
static u16 double_x(void) { return CameraX << 1 | CamXFraction >> 15; }         /* a layer in front of everything goes twice as fast, to half a pixel */
enum { COLOUR_FIRST, COLOUR_LAST };                                              /* the order in which it is written: no difference for the chip */
static void colours_dma(int ch, u8 colour, u16 lines, u16 bytes, int order)     /* from $7F0000 to CGRAM */
{
    if (order == COLOUR_FIRST) reg8(CGADD, colour);
    reg16(DMA(ch, FROM), 0);
    reg16(DMA(ch, LINES), lines);
    reg16(DMA(ch, COUNT), bytes);
    reg16(DMA(ch, MODE), 0x2200);
    reg8(DMA(ch, BANK), 0x7F);
    if (order == COLOUR_LAST) reg8(CGADD, colour);
    reg8(MDMAEN, 1 << ch);
}
static void tiles_dma(u8 bank, u16 from, u16 bytes)                             /* channel 1 to VRAM */
{
    reg16(DMA(1, FROM), from);
    reg16(DMA(1, LINES), from);
    reg16(DMA(1, COUNT), bytes);
    reg16(DMA(1, MODE), 0x1801);
    reg8(DMA(1, BANK), bank);
    reg8(MDMAEN, 0x02);
}

/* $80A2DB: one palette of 15 colours for sprites a frame. $1A8F: 16 entries of 4 bytes: address, bank, first colour. */
#define PaletteRead     W16(0x1ACF)
#define PaletteWrite    W16(0x1AD1)
#define PALETTES_WAIT(i) (0x1A8F + 4 * (i))
void assume_queues(void)                                                       /* for run_level(), where the vblank may be the original's */
{
    ASSUME(W8(0x1B03) <= 1);                            /* FrameMark goes to $420B: each write puts 1 there; more would start channels that nobody has set */
    assume_tiles();
    if (PaletteRead != PaletteWrite) ASSUME(PaletteRead < 16 && !in_stack(W8(PALETTES_WAIT(PaletteRead) + 2), W16(PALETTES_WAIT(PaletteRead))));
}
static u16 send_sprite_palette(void)                                            /* the original's A at the end */
{
    W16(0x1E49) = 0;                                    /* how many were sent */
    u16 i = PaletteRead;
    if (i == PaletteWrite) return i;
    ASSUME(i < 16);
    PaletteRead = (i + 1) & 15;
    W16(0x1E49)++;
    reg16(DMA(0, MODE), 0x2200);
    reg16(DMA(0, COUNT), 30);
    reg16(DMA(0, FROM), W16(PALETTES_WAIT(i)));
    reg8(DMA(0, BANK), W8(PALETTES_WAIT(i) + 2));
    reg8(CGADD, W8(PALETTES_WAIT(i) + 3));
    reg8(MDMAEN, 0x01);
    regr8(0x2137);                                      /* which line is it? There must have been a loop here that sent more while there was time: the answer is not used */
    regr8(0x213F);
    u16 line = regr8(0x213D);
    line |= regr8(0x213D) << 8;
    return line & 0x01FF;
}
NATIVE(0x80A2DB, send_sprite_palette, RTS, A) { cpu.a = send_sprite_palette(); }     /* read by accident: send_mist() */

static void send_map_and_sprites(void)
{
    send_sprite_tiles();
    send_map_column();
    send_map_row();
    send_sprite_palette();
}
static void begin(void) { start_hdma(); send_map_and_sprites(); }

/* A slip of the original: in the vblank nobody sets the data bank, and the tables in bank $80 are read through it. Behind the loading and behind some objects it is another one; then
 * something else is read for one picture. Seen on the ship (104): the first picture has $B5, and the sea and the camera are 30 pixels lower than they should be. */
static u16 here16(u32 at) { return rom16(cpu.db << 16 | (at & 0xFFFF)); }
#define HERE_WAVE(t)    rom8(cpu.db << 16 | ((0x8BBC + triangle(t)) & 0xFFFF))          /* 0-127: a quarter of a sine there and back */

/* ---- snow, $8089B4: three stages of falling snow on layer 3, 8 pictures each, and a moving light ---- */
#define SNOW_1          0x808BFC                        /* addresses in bank $DE of the 8 pictures, 32 tiles each */
#define SNOW_2          0x808C0C                        /* ... of the storm, 64 tiles each */
#define SnowTurn        W16(0x1DF5)
#define NO_SNOW         0xEE74                          /* in bank $DE: a zero, sent again and again */
static void empty_tiles(u16 vram)
{
    reg16(VMADD, vram);
    reg16(DMA(1, FROM), NO_SNOW);
    reg16(DMA(1, LINES), NO_SNOW);
    reg16(DMA(1, COUNT), 0x0200);
    reg16(DMA(1, MODE), 0x1809);
    reg8(DMA(1, BANK), 0xDE);
    reg8(MDMAEN, 0x02);
}
static void send_snow(void)
{
    u16 line = W16(0x4C) = ~(FrameCount >> 1) & 31;
    reg16(DMA(2, FROM), 0x1C28 + 3 * line);             /* table of colours for each line, moved by one every second frame */
    if (ColoursReady & 0x8000) {                        /* only when it is "negative": $81927E */
        colours_dma(1, 0, ColoursReady, 0x0100, COLOUR_LAST);
        ColoursReady = 0;
    }
    if (EffectNow >= 2) {
        reg16(VMADD, 0x5E00);
        if (FrameCount & 1) tiles_dma(0xDE, here16(SNOW_1 + (FrameCount & 0x0E)), 0x0200);
        if (EffectNow == 2 && EffectWanted == 1) { EffectNow = 1; empty_tiles(0x5E00); }
    }
    if (EffectNow >= 4) {                               /* the second lot falls twice as fast */
        reg16(VMADD, 0x5F00);
        tiles_dma(0xDE, here16(SNOW_1 + (FrameCount << 1 & 0x0E)), 0x0200);
    }
    if (EffectNow == 4 && EffectWanted == 3 && SnowTurn != 32) {
        EffectNow = 3;
        empty_tiles(0x5F00);
        reg16(VMADD, 0x6000);
        reg16(DMA(1, FROM), 0x0680);
        reg16(DMA(1, LINES), 0x0680);
        reg16(DMA(1, COUNT), 0x0400);
        reg16(DMA(1, MODE), 0x1801);
        reg8(DMA(1, BANK), 0xDF);
        scroll(BG3H, 0);
        reg16(MDMAEN, 0x0002);                          /* 16 bits: switches HDMA off for this picture */
    }
    reg16(BG3SC, 0x0078);
    if (EffectNow != 5) return;
    reg8(HDMAEN, 0x04);                                 /* storm: a map and tiles of its own, only one HDMA channel left */
    reg16(BG3SC, 0x007C);
    reg16(VMADD, 0x6000);
    if (!(FrameCount & 1)) return;
    tiles_dma(0xDE, here16(SNOW_2 + (FrameCount & 0x0E)), 0x0400);
    W16(0x4C) = HERE_WAVE(FrameCount) >> 1;
    if (FrameCount & 0x80) W16(0x4C) = ~W16(0x4C);
    scroll(BG3H, (u8)(W16(0x4C) + FrameCount));
    scroll(BG3V, (FrameCount & 1) ^ 1);
}
NATIVE(0x8089B4, send_snow, RTS, 0) { send_snow(); }

/* ---- jungle, $808C1C: new colours $10-$7F, and five scroll values of the rain ---- */
#define RAIN            0x0001                          /* EffectNow */
static void send_jungle(void)
{
    if (StepRoutine != 0x81FE && StepRoutine != 0x8218) {                       /* two steps that no list names */
        W16(0x1B41) = (PictureCount & 1) + 1;
        if (ColoursReady) { colours_dma(4, 0x10, (ColoursReady & 0xFF00) | 0x10, 0x00E0, COLOUR_FIRST); ColoursReady = 0; }
    }
    if (EffectNow & RAIN) for (int i = 0; i < 5; i++) W16(0x0698 + 3 * i) = W16(0x1DF5) + CameraX;
}
NATIVE(0x808C1C, send_jungle, RTS, 0) { send_jungle(); }

/* ---- a light that moves: a lamp, or a lantern that an animal carries ----
 * It lies at SwayX, SwayY. Its cone is made of HDMA tables. If its top is above the picture they are entered further on; otherwise the first entry says how many lines are free above it. */
#define LIGHT_ON        0x0200                          /* GameFlags */
#define LIGHT_1         0x0200                          /* two tables in $7F take turns */
#define LIGHT_2         0x0500
static bool light_in_picture(void) { return (u16)(SwayX - CameraX + 0x40) < 0x0180; }
static void place_light(u16 more, bool four)            /* more: how far the tables of the other brightness lie; four: these exist */
{
    u16 odd = FrameCount & 1;
    u16 table = odd ? LIGHT_2 : LIGHT_1;
    u16 top = 0x01F8 - SwayY - CameraY;
    if (top & 0x8000) {
        u16 lines = -top;
        if (lines >= 0xC0) lines = 0xC0;
        reg16(DMA(1, FROM), table + 3 * lines);
        W16(0x4E) = table + 3 * lines - (four ? LIGHT_1 : 0);
        lines += 2 * odd;
        W16(0x4C) = four ? 5 * lines : lines;
        reg16(DMA(2, FROM), 0x2000 + 5 * lines + more);
        reg16(DMA(3, FROM), 0x2402 + 5 * lines + more);
    } else {
        W16(0x4E) = top;
        reg16(DMA(1, FROM), table);
        u8 lines = top + 1;
        W8(0x10200) = lines;
        W8(0x10500) = lines;
        W8(0x2000) = lines;
        W8(0x2402) = lines;
        if (four) { W8(0x2808) = lines; W8(0x2C0A) = lines; }
        if (odd) {                                      /* only then: in even frames channels 2 and 3 keep the start they had */
            lines += 2;
            W8(0x2000) = lines;
            W8(0x2402) = lines;
            if (four) { W8(0x2808) = lines; W8(0x2C0A) = lines; }
            reg16(DMA(2, FROM), 0x2000 + more);
            reg16(DMA(3, FROM), 0x2402 + more);
        }
    }
    scroll(BG3V, CameraY + SwayY + 0x14);
}
/* $80B3EE is the end that the lamp and the light in the dark share */
NATIVE(0x80B3EE, place_light, RTS, 0) { place_light(0, false); }

/* $80B1D1: mine with swinging lamps */
static void first_table(void) { reg16(DMA(1, FROM), FrameCount & 1 ? LIGHT_1 : LIGHT_2); }      /* the wrong way round, but place_light() sets it again */
static void send_lamp(void)
{
    reg8(CGADD, 0);
    scroll(CGDATA, 0);
    if (!light_in_picture()) { reg16(TM, 0x1300); return; }
    first_table();
    reg16(TM, GameFlags & LIGHT_ON ? 0x1304 : 0x0013);
    place_light(0, false);
}
NATIVE(0x80B1D1, send_lamp, RTS, 0) { send_lamp(); }

/* $80B21D: green mine: the lantern of the animal. Colours 0-15 all the same */
static void send_lantern(void)
{
    u16 more = GameFlags & LIGHT_ON ? 0x0808 : 0;
    reg8(CGADD, 0);
    for (int i = 0; i < 16; i++) scroll(CGDATA, more ? 0x0002 : 0x0060);
    if (!light_in_picture()) { reg16(TM, 0x1300); return; }
    reg16(TM, 0x1304);
    place_light(more, true);
}
NATIVE(0x80B21D, send_lantern, RTS, 0) { send_lantern(); }

/* $80B3A2: dark mine: nearly nothing is seen outside of the light */
static void send_light_in_dark(void)
{
    reg8(COLDATA, GameFlags & LIGHT_ON ? 0xE3 : 0xE9);
    if (!light_in_picture()) { reg16(TM, 0x0013); return; }
    first_table();
    reg16(TM, GameFlags & LIGHT_ON ? 0x0413 : 0x0013);
    place_light(0, false);
}
NATIVE(0x80B3A2, send_light_in_dark, RTS, 0) { send_light_in_dark(); }

/* $80B38C: dark factory: the light goes on and off */
static void send_darkness(void) { reg8(COLDATA, GameFlags & LIGHT_ON ? 0xE4 : 0xFE); }
NATIVE(0x80B38C, send_darkness, RTS, 0) { send_darkness(); }

/* $80B4A7: mist: colours 1-15 and the table of the wave, c/levelrun_light.c. Register $4379 gets the high byte of whatever was in A: it means nothing there */
static void send_mist(u16 a)
{
    colours_dma(7, 1, (a & 0xFF00) | 1, 30, COLOUR_FIRST);
    reg16(DMA(1, FROM), FrameCount & 1 ? 0x0200 : 0x0320);
}
NATIVE(0x80B4A7, send_mist, RTS, 0) { send_mist(cpu.a); }

static void flicker(void) { original(0x80B760, RTS); }                          /* screens: send_light_colours() */

/* $809288: temple: a big thing at SwayX, SwayY on layer 2, 4 pictures; layer 2 is on only for the lines where it is */
#define LAYER_TABLE(i)  W16(0x0687 + 2 * (i))           /* HDMA table for $212C: lines, layers */
static void send_big_thing(void)
{
    u16 turn = ~FrameCount;
    if ((turn & 3) == 0) {
        W16(0x4C) = (turn & 0x0C) << 8;
        reg16(VMADD, 0x7000);
        copy_to_vram(0x5B5E + W16(0x4C) - (W16(0x4C) >> 3), 0xF9, 0x0380);
    }
    u16 x = CameraX + 0x80 - SwayX;
    if (x >= 0x00C0 && x < 0xFF40) x = 0x0100;          /* beside the picture */
    scroll(BG2H, x);
    u16 y = SwayY - 0x01C0 + CameraY;
    scroll(BG2V, y);
    if (y >= 0x80 && y < 0xFF20) { LAYER_TABLE(0) = 0x1501; LAYER_TABLE(1) = 0; }                       /* nowhere */
    else if (y >= 0xFF80) { LAYER_TABLE(0) = 0x1701; LAYER_TABLE(1) = 0; }                              /* everywhere */
    else if (y & 0x8000) { LAYER_TABLE(0) = 0x1570; LAYER_TABLE(1) = 0x1701; LAYER_TABLE(2) = 0; }      /* from line 112 on */
    else { LAYER_TABLE(0) = 0x1770; LAYER_TABLE(1) = 0x1501; LAYER_TABLE(2) = 0; }                      /* down to line 112 */
}
NATIVE(0x809288, send_big_thing, RTS, 0) { send_big_thing(); }

/* ==== the 21 routines ==== */
/* $808C80 jungle; $808D53 tree tops: the same with less of the sky moving */
#define SkyScroll       W16(0x1DF7)                     /* layer 3: rain or clouds */
#define SkyMap          W8(0x1DF9)
static void scroll_jungle(int far)
{
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG2H, CameraX >> 1);
    scroll(BG2V, CameraY >> far);
    scroll(BG3V, SkyScroll);
    reg8(BG3SC, SkyMap);
}
static void vblank_jungle(void)
{
    start_hdma();
    send_jungle();
    send_map_and_sprites();
    show_brightness();
    scroll_jungle(2);
}
static void vblank_tree_tops(void)
{
    begin();
    send_jungle();
    show_brightness();
    scroll_jungle(3);
}
NATIVE(0x808C80, vblank_jungle, RTS, 0) { vblank_jungle(); }
NATIVE(0x808D53, vblank_tree_tops, RTS, 0) { vblank_tree_tops(); }

/* $808CF0 */
static void vblank_snow(void)
{
    begin();
    send_snow();
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG2H, CameraX >> 1);
    scroll(BG2V, with_limit(CameraY >> 3, 0x1F));
    show_brightness();
}
NATIVE(0x808CF0, vblank_snow, RTS, 0) { vblank_snow(); }

/* $808DC4: the layers are bent by HDMA tables ($819489); two of them take turns */
static void vblank_water(void)
{
    begin();
    reg16(DMA(5, FROM), W16(0x1DF5));
    reg16(DMA(6, FROM), W16(0x1DF7));
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG2H, CameraX >> 1);
    scroll(BG3H, CameraX + (CameraX >> 1));
    scroll(BG2V, 0xFFFF);
    scroll(BG3V, CameraY);
}
NATIVE(0x808DC4, vblank_water, RTS, 0) { vblank_water(); }

/* $808E48: caves. Two flags of the level: $0008 a colour that comes and goes on the way, $0004 fires that light the cave */
#define FlashFrames     W16(0x1E1D)                     /* set when a fire is lit ($BEA8C7) */
#define FLASH_COLOURS   0x808F30
static void vblank_cave(void)
{
    begin();
    W8(0x11C28) = 2 * (PictureCount & 1) + 1;           /* first line of an HDMA table: moves by 2 lines in every other picture */
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG2H, CameraX >> 1);
    scroll(BG3H, CameraX + (CameraX >> 1));
    u16 y = W16(0x4C) = with_limit(CameraY, 0x011F);
    scroll(BG2V, y >> 3);
    scroll(BG3V, (y & 0xFF) | (CameraY & 0xFF00));      /* a slip: the high byte is not limited */
    if (LevelFlags & 0x0008) {
        u16 part = CameraX >> 8 & 15;
        reg8(COLDATA, ((part & 8 ? part ^ 15 : part) >> 1) + 0xE0);
    }
    if (LevelFlags & 0x0004) {
        reg16(TM, 0x1304);
        reg16(CGWSEL, 0xA422);
        if (FlashFrames) {                              /* for 4 pictures only the background, in a light colour */
            ASSUME(FlashFrames <= 4);                   /* the table has 4 colours */
            reg8(CGADD, 0);
            FlashFrames--;
            scroll(CGDATA, rom16(FLASH_COLOURS + 2 * FlashFrames));
            reg16(TM, 0);
            reg16(CGWSEL, 0);
        }
    }
}
NATIVE(0x808E48, vblank_cave, RTS, 0) { vblank_cave(); }

/* $808F38: the bananas' cave below the house (71, 76). When the last boss is beaten the Kong cannot go further to the left than x = $B080 */
#define SHIP            0x68
static void vblank_treasure(void)
{
    begin();
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG2H, CameraX >> 1);
    scroll(BG2V, 4);
    if (!(W16(0x0583 + SHIP) & 1)) return;
    u16 kong = which_kong();
    if (OBJ_X(kong) > 0xB080) return;
    OBJ_X(kong) = 0xB080;
    OBJ_FRAC_X(kong) = 0x8000;
}
NATIVE(0x808F38, vblank_treasure, RTS, 0) { vblank_treasure(); }

/* $808FAC: mine with swinging lamps; $80906C: without */
static void vblank_lamps(void)
{
    begin();
    flicker();
    send_lamp();
    scroll(BG2H, CameraX >> 1);
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG2V, with_limit(CameraY >> 3, 0x1F));
    show_brightness();
}
static void vblank_mine(void)
{
    begin();
    flicker();
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG2H, CameraX >> 1);
    scroll(BG2V, with_limit(CameraY >> 3, 0x1F));
}
NATIVE(0x808FAC, vblank_lamps, RTS, 0) { vblank_lamps(); }
NATIVE(0x80906C, vblank_mine, RTS, 0) { vblank_mine(); }

/* $80900E */
static void vblank_mist(void)
{
    start_hdma();
    send_sprite_tiles();
    send_map_column();
    send_map_row();
    send_mist(send_sprite_palette());
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG3H, CameraX >> 1);
    reg16(BG3V, CameraY);                               /* a slip: 16 bits wide, so $2113 is written, too, and what the chip gets is nonsense; */
    reg16(BG3V, W16(0x0896));                           /* it is not seen, since the HDMA table of the mist gives layer 3 its place */
}
NATIVE(0x80900E, vblank_mist, RTS, 0) { vblank_mist(); }

/* $8090D3: mine of torches: layer 2 is as large as layer 1 and is sent the same way */
static void vblank_torches(void)
{
    start_hdma();
    send_sprite_tiles();
    send_map_column_2();
    send_map_row_2();
    send_map_column();
    send_map_row();
    send_sprite_palette();
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG2H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG2V, CameraY);
    scroll(BG3H, CameraX >> 1);
    scroll(BG3V, CameraY >> 1);
}
NATIVE(0x8090D3, vblank_torches, RTS, 0) { vblank_torches(); }

/* $809147 green mine with a lantern, $8091A6 dark mine */
static void scroll_dark_mine(void)
{
    flicker();
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG2H, CameraX >> 1);
    scroll(BG2V, (u8)(CameraY >> 1));
}
static void vblank_lantern(void) { begin(); send_lantern(); scroll_dark_mine(); }
static void vblank_dark_mine(void) { begin(); send_light_in_dark(); scroll_dark_mine(); }
NATIVE(0x809147, vblank_lantern, RTS, 0) { vblank_lantern(); }
NATIVE(0x8091A6, vblank_dark_mine, RTS, 0) { vblank_dark_mine(); }

/* $809205 factory, $809456 dark factory: the level is layer 2; layer 1 has pipes in front of everything */
static void scroll_factory(void)
{
    show_brightness();
    scroll(BG2H, CameraX);
    scroll(BG2V, CameraY);
    scroll(BG1H, double_x());
    scroll(BG3H, CameraX >> 1);
    scroll(BG3V, with_limit(CameraY >> 3, 0x1F));
    scroll(BG1V, CameraY);
}
static void vblank_factory(void) { begin(); scroll_factory(); }
static void vblank_dark_factory(void) { begin(); send_darkness(); scroll_factory(); }
NATIVE(0x809205, vblank_factory, RTS, 0) { vblank_factory(); }
NATIVE(0x809456, vblank_dark_factory, RTS, 0) { vblank_dark_factory(); }

/* $809336 temple */
static void vblank_temple(void)
{
    begin();
    send_big_thing();
    if ((FrameCount & 3) == 0) {                        /* 8 pictures of 6 tiles that move */
        W16(0x4C) = FrameCount << 4 & 0x01C0;
        reg16(VMADD, 0x3160);
        copy_to_vram(3 * W16(0x4C), 0xD3, 0x00C0);
    }
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG3H, CameraX >> 1);
    scroll(BG3V, with_limit(CameraY >> 3, 0x1F));
}
NATIVE(0x809336, vblank_temple, RTS, 0) { vblank_temple(); }

/* $8093C5 ice cave: 16 colours that glitter ($81CDED), layer 3 as sparks */
static void vblank_ice(void)
{
    begin();
    reg16(DMA(5, FROM), W16(0x1DF5));
    colours_dma(0, 0, W16(0x1DF5), 32, COLOUR_LAST);
    scroll(BG3H, W8(0x1DF9));
    scroll(BG3V, W8(0x1DFB));
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, (u8)CameraY);
    scroll(BG2H, CameraX >> 1);
    scroll(BG2V, (u8)(CameraY >> 1));
}
NATIVE(0x8093C5, vblank_ice, RTS, 0) { vblank_ice(); }

/* $8094DC village in the trees, $809553 forest. The layers behind repeat after 256 pixels, probably: only the low byte is sent */
static void scroll_trees(u16 y)
{
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    scroll(BG2H, (u8)(CameraX >> 1));
    scroll(BG3H, (u8)(CameraX >> 2));
    scroll(BG2V, (u8)y);
    scroll(BG3V, 0);
}
static void vblank_village(void) { begin(); scroll_trees(with_limit(CameraY >> 3, 0x1F)); }
static void vblank_forest(void) { begin(); scroll_trees((u16)(CameraY - 0x0180) >> 3); }
NATIVE(0x8094DC, vblank_village, RTS, 0) { vblank_village(); }
NATIVE(0x809553, vblank_forest, RTS, 0) { vblank_forest(); }

/* $8095C6 caves of the bosses: layers 2 and 3 are scrolled by HDMA; here are its numbers */
static void vblank_boss(void)
{
    begin();
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    W16(0x0688) = CameraX >> 1;
    W16(0x068B) = double_x();
}
NATIVE(0x8095C6, vblank_boss, RTS, 0) { vblank_boss(); }

/* $809614 the ship: its map stands still, and the camera goes up and down with the waves */
static void vblank_ship(void)
{
    start_hdma();
    send_sprite_tiles();
    send_sprite_palette();
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, CameraY);
    W16(0x10400) = (FrameCount >> 2 & 7) + 0x5C;        /* 8 maps of the water, probably */
    s16 swell = HERE_WAVE(FrameCount >> 1) >> 3;             /* 0-15; $1E when read from bank $B5 */
    if (FrameCount & 0x0100) swell = -swell;
    W16(0x4C) = swell;
    u16 y = swell + 16;
    scroll(BG3V, (u8)y);
    s16 camera = (y >> 1) + 15 + (y & 1) + ShakeForLayer;
    CameraY = camera < 0 ? 0 : camera < 0x1F ? camera : 0x1F;
    ShakeForLayer = 0;
    W16(0x0688) = CameraX >> 1;
    scroll(BG3H, double_x() + 0x80);
}
NATIVE(0x809614, vblank_ship, RTS, 0) { vblank_ship(); }

/* $8096D4 the house: two colours that change ($7F36BD: which) */
static void vblank_house(void)
{
    start_hdma();
    send_sprite_tiles();
    send_sprite_palette();
    if (W16(0x136BD)) {
        reg8(CGADD, W8(0x136BD));
        for (int i = 0; i < 4; i++) reg8(CGDATA, W8(0x136BF + i));
    }
    show_brightness();
    scroll(BG1H, CameraX);
    scroll(BG1V, 0xFFFF);
}
NATIVE(0x8096D4, vblank_house, RTS, 0) { vblank_house(); }

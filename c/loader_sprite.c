/* The sprites of the picture, $BBA772-$BBB153: from the objects to the table for the picture chip, and the tiles they need. docs/loader.md
 *
 * A picture (its address: 4 bytes in the table PICTURES; the top byte is added to the object's layer):
 *   +0 how many sprites of 16 x 16   +1 how many of 8 x 8   +2 their first tile   +3 a second lot of 8 x 8   +4 its first tile   (from the object's own first tile)
 *   only pictures that bring tiles along: +5 tiles to load   +6 where the second part of them goes   +7 low 4 bits: how many that are
 *   then x, y (bytes) for each sprite, then the tiles.
 * The picture's middle is about at x = $80, y = $80 of these bytes. */
#include "game.h"
#include "loader.h"

enum { OAM_END = 0x0400, HIDDEN_FROM = 0xF0, HFLIP = 0x4000, VFLIP = 0x8000 };
enum { PICTURES = 0xBBCC9C, FIRST_LOADED_LATER = 0x008C };      /* from this one on the tiles come with the picture */
#define FirstAttr    W16(0x4C)                  /* first tile and attributes of the object */
#define NextAttr     W16(0x4E)                  /* of the next sprite */
#define PictureHead  0x50                       /* the 8 bytes at the start of a picture; the counts run down to -1 */
#define HighMask     W8(0x58)                   /* the 2 bits of the next sprite in the table of high bits */
#define PictureAt    W16(0x5A)
#define PictureBank  W16(0x5C)
#define HighBitsAt   W16(0x6E)                  /* in the table of high bits (x bit 8, size: 2 bits for each sprite) at $0400 */

static bool room_for_upload(void) { return UploadUsed < UploadLimit; }
static u32 picture_address(void) { return PictureAt | (u32)W8(0x5C) << 16; }

static void find_picture(u16 picture)
{
    ASSUME(picture <= 0x2AF0 && picture % 4 == 0);              /* a place in the table: 2749 pictures */
    PictureAt = rom16(PICTURES + picture);
    PictureBank = rom16(PICTURES + picture + 2);
    W16(0x5E) = PictureAt + 1;                  /* a pointer to the y bytes */
    W16(0x60) = PictureBank;
}

/* the original loads words; of a short head the last one is already the first x */
static u16 load_head(bool brings_tiles)
{
    int size = brings_tiles ? 8 : 6;
    for (int i = 0; i < size; i++) W8(PictureHead + i) = mem8(picture_address() + i);
    ASSUME(W8(0x50) < 0x80 && W8(0x51) < 0x80 && W8(0x53) < 0x80);      /* the largest counts of all 2749 pictures are 17, 26, 18 */
    return brings_tiles ? 8 : 5;
}

/* Is there room for `count` more? No, too, when the last one is taken and none is wanted. */
static bool room_for(u8 count) { return (u8)(OamPos / 4 + count) & 0x80; }

static u16 byte_at(u16 offset, bool mirrored) { return mem8(picture_address() + offset) ^ (mirrored ? 0xFF : 0); }

static u16 draw_large_sprites(u16 at, u16 flips)
{
    u8 number = OamPos / 4;
    W8(0x6E) = number / 4 & 0x1F;
    HighMask = 3 << number % 4 * 2;
    u16 carry = 0;                              /* a slip of the original: tiles that run over the end of the number make the next sprite 1 lower */
    for (int n = W8(0x50); n > 0; n--, at += 2) {
        u16 y = byte_at(at + 1, flips & VFLIP) + SpriteY + carry;
        if (y < HIDDEN_FROM) {
            u16 x = byte_at(at, flips & HFLIP) + SpriteX;
            W8(OamPos) = x;
            W8(OamPos + 1) = y - 0x10;
            W16(OamPos + 2) = NextAttr;
            W8(HighBitsAt) |= x >= 0x100 ? HighMask : HighMask & 0xAA;      /* left of the picture, too; the upper bit makes it large */
            if (HighMask & 0x80) { W8(0x6E)++; HighMask = 3; }
            else HighMask <<= 2;
            OamPos += 4;
        }
        NextAttr += 2;                          /* the next pair of tiles, or the row after the next one */
        carry = NextAttr >= 0xFFF0;
        if (NextAttr & 0x10) NextAttr += 0x10;
    }
    W8(0x50) = 0xFF;
    return at;
}

static u16 draw_small_sprites(u16 at, u16 flips, u16 count_at, u8 first_tile)
{
    W8(0x4E) = first_tile + W8(0x4C);
    for (int n = W8(count_at); n > 0; n--, at += 2, NextAttr++) {
        u16 y = byte_at(at + 1, flips & VFLIP) + SpriteY;
        if (y >= HIDDEN_FROM) continue;
        u16 x = byte_at(at, flips & HFLIP) + SpriteX;
        W8(OamPos) = x;
        W8(OamPos + 1) = y - 0x10;
        W16(OamPos + 2) = NextAttr;
        if (x & 0x100) {
            u16 number = OamPos % 0x200 / 4;
            W8(0x6E) = number / 4;
            W8(HighBitsAt) |= 1 << number % 4 * 2;
            W16(0x6C) = OamPos;                 /* scratch */
        }
        OamPos += 4;
    }
    W8(count_at) = 0xFF;
    return at;
}

/* $BBAAC4 (tiles stay in VRAM), $BBAADF, and mirrored: $BBAC63, $BBAC7E, $BBAE17, $BBAFAD. One picture at SpriteX, SpriteY. `at` comes back as the place behind the
 * sprites, where the tiles are; false: the table is full. (The original then gives up all other objects of the frame, by throwing away its return address.)
 * The position is written back to OamPos only now and then, which nobody can see. */
static bool draw_picture(u16 flips, bool brings_tiles, u16 *at)
{
    *at = load_head(brings_tiles);
    ASSUME(OamPos >= OAM_BUFFER && OamPos <= OAM_END && OamPos % 4 == 0 && W8(0x6F) == 4);     /* set at $80A162 and $80A167 before each frame's sprites */
    if (!room_for(W8(0x50))) return false;
    *at = draw_large_sprites(*at, flips);
    if (!room_for(W8(0x51))) return false;
    if (flips & HFLIP) SpriteX += 8;            /* a small sprite's other side is 8 pixels nearer */
    if (flips & VFLIP) SpriteY += 8;
    *at = draw_small_sprites(*at, flips, 0x51, W8(0x52));
    if (!room_for(W8(0x53))) return false;
    *at = draw_small_sprites(*at, flips, 0x53, W8(0x54));
    return true;
}

/* the tiles of a picture, behind its sprites at offset `at`, in one or two pieces */
static void queue_tiles(u16 at)
{
    ASSUME(UploadLimit <= 0x2C);                /* the largest of its five writers' values; UploadUsed is below it here */
    u16 entry = UPLOAD_QUEUE + UploadUsed;
    u16 vram = (FirstAttr & 0x1FF) * 16, bytes = W8(0x55) * 32, second = (W8(0x57) & 15) * 32;
    u16 source = PictureAt + at, bank = PictureBank | 0xFF00;
    W16(entry) = bytes;
    W16(entry + 2) = vram;
    W16(entry + 4) = source;
    W16(entry + 6) = bank;
    entry += 8;
    if (second) {
        W16(entry) = second;
        W16(entry + 2) = vram + W8(0x56) * 16;
        W16(entry + 4) = source + bytes;
        W16(entry + 6) = bank;
        entry += 8;
    }
    W16(entry + 6) = 0;
    UploadUsed = entry - UPLOAD_QUEUE;
}

/* The picture an object can be shown with: the one it wants, or, when no more tiles can be sent in this frame, the one that is loaded. ($8C is the last
 * without tiles of its own here, and the first with them in draw_listed_object.) */
static u16 picture_to_show(u16 object)
{
    u16 picture = OBJ_PICTURE(object);
    if (!room_for_upload() && picture > FIRST_LOADED_LATER) picture = OBJ_LOADED(object);
    OBJ_DRAWN(object) = picture;
    return picture;
}

/* $BBA772: never mirrored, always with a long head */
void draw_sprite_at(u16 object, u16 x16, u16 y16)
{
    ASSUME(object < 2 * OBJECT_COUNT && object % 2 == 0);
    SpriteY = y16 / 16 - 0x100;
    SpriteX = x16 / 16 - 0x100;
    FirstAttr = NextAttr = OBJ_ATTR(object);
    if (!OBJ_PICTURE(object)) return;           /* OBJ_DRAWN stays then; draw_all_sprites clears it */
    u16 picture = picture_to_show(object), at;
    if (!picture) return;
    find_picture(picture);
    if (!draw_picture(0, true, &at)) UploadUsed = 0;    /* bug of the original: the table is full, and it goes on with an `at` that is not the end: wrong tiles are loaded */
    if (!room_for_upload() || OBJ_PICTURE(object) == OBJ_LOADED(object)) return;
    OBJ_LOADED(object) = OBJ_PICTURE(object);
    queue_tiles(at);
}
NATIVE(0xBBA772, draw_sprite_at, RTL, 0) { draw_sprite_at(cpu.y, cpu.x, cpu.a); }

/* Where an object is on the screen; false: outside. The borrow is the original's: everything stands one pixel further left than x - camera. */
static bool place_object(u16 object)
{
    bool large = (u16)(OBJ_PICTURE(object) - 0x2670) < 0x5C;    /* 23 pictures that are larger than all others */
    u16 y = ScreenBottom - OBJ_Y(object) - 0x80 - CameraY;
    u32 sum = y + W16(0x0887);
    SpriteY = sum;
    if ((u16)(sum + 0x90 + (sum >> 16)) >= (large ? 0x150 : 0x130)) return false;
    SpriteX = OBJ_X(object) - CameraX - 1;
    return large ? (u16)(SpriteX + 0x58) < 0x1B0 : (u16)(SpriteX + 0x30) < 0x160;
}

/* $BBA918: with the flips of the object's attributes. False: the table is full. */
static bool draw_listed_object(u16 object, u16 picture)
{
    u16 attr = OBJ_ATTR(object), at;
    FirstAttr = NextAttr = attr;
    SpriteX -= attr & HFLIP ? 0x8F : 0x80;
    SpriteY += attr & VFLIP ? 0x01 : 0x10;
    bool brings_tiles = picture >= FIRST_LOADED_LATER;
    if (!draw_picture(attr, brings_tiles || attr & VFLIP, &at)) return false;      /* bug of the original: upside down, a short head is read as a long one */
    if (!brings_tiles && !(attr & VFLIP)) return true;
    if (!room_for_upload() || OBJ_PICTURE(object) == OBJ_LOADED(object)) return true;
    OBJ_LOADED(object) = OBJ_PICTURE(object);
    queue_tiles(at);
    W16(0x6C) = W8(0x57) & 15 ? W8(0x56) * 16 : W8(0x55) * 32;  /* scratch */
    return true;
}

/* $BBA849: all objects, in the order of DRAW_ORDER */
void draw_all_sprites(void)
{
    cpu.db = 0x80;
    for (W16(0x08AB) = 0; W16(0x08AB) < 2 * OBJECT_COUNT; W16(0x08AB) += 2) {
        if (OamPos == OAM_END) {                /* all 128 are in use: the rest of the picture gets darker, to show the makers. The queue is not emptied then. */
            reg8(0x2100, 7);
            return;
        }
        u16 object = W16(DRAW_ORDER + W16(0x08AB));
        ASSUME(object < 2 * OBJECT_COUNT && object % 2 == 0);           /* $80A202 fills the list with all of them, later only their order changes */
        if (!OBJ_TYPE(object)) continue;
        u16 picture = picture_to_show(object);
        if (!picture) continue;
        find_picture(picture);
        W16(0x0A7D + object) = OBJ_LAYER(object) + W8(0x5D);
        if (place_object(object) && !draw_listed_object(object, picture)) break;
    }
    UploadUsed = 0;
}
NATIVE(0xBBA849, draw_all_sprites, RTL, 0) { draw_all_sprites(); }

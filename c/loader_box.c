/* Boxes for "do these two touch": $BB8000 has one for each picture, some more are asked for by number. $BBA4C8-$BBA771. docs/loader.md
 *
 * A box is 4 words: x and y of its corner as seen from the object's place, width, height. y of the box counts downwards, y of the game upwards. The flips of the
 * object's attributes mirror it. */
#include "game.h"
#include "loader.h"

enum { BOX_OF_PICTURE = 0xBB8000, NUMBERED_BOXES = 0xBBA428, BOX_COUNT = 20, PICTURE_LIMIT = 0x2AF0 };
enum { OWN_BOX = 0xA6, OTHER_BOX = 0xAE };      /* 4 words: left, top, right, bottom */
enum { LEFT = 0, TOP = 2, RIGHT = 4, BOTTOM = 6 };
#define NotThisOne  W16(0x00B6)                 /* the object that asks */
#define WhoCounts   W16(0x00B8)                 /* mask for OBJ_CONTACT */

static u16 box_word(u16 box, u16 i) { return mem16(0xBB0000 | (u16)(box + 2 * i)); }
static void check_object(u16 object) { ASSUME(object < 2 * OBJECT_COUNT && object % 2 == 0); }  /* an offset in the arrays of objects */
static u16 box_of_object(u16 object)
{
    ASSUME(OBJ_PICTURE(object) <= PICTURE_LIMIT);
    return mem16(BOX_OF_PICTURE + OBJ_PICTURE(object) / 2);
}

static void place_box_sideways(u16 object, u16 box, u16 to)
{
    if (OBJ_ATTR(object) & 0x4000) {
        W16(to + RIGHT) = OBJ_X(object) - box_word(box, 0);
        W16(to + LEFT) = W16(to + RIGHT) - box_word(box, 2);
    } else {
        W16(to + LEFT) = OBJ_X(object) + box_word(box, 0);
        W16(to + RIGHT) = W16(to + LEFT) + box_word(box, 2);
    }
}
static void place_box_upwards(u16 object, u16 box, u16 to)
{
    if (OBJ_ATTR(object) & 0x8000) {
        W16(to + BOTTOM) = OBJ_Y(object) + box_word(box, 1);
        W16(to + TOP) = W16(to + BOTTOM) + box_word(box, 3);
    } else {
        W16(to + TOP) = OBJ_Y(object) - box_word(box, 1);
        W16(to + BOTTOM) = W16(to + TOP) - box_word(box, 3);
    }
}
static void place_own_box(u16 box)
{
    place_box_sideways(CurObject, box, OWN_BOX);
    place_box_upwards(CurObject, box, OWN_BOX);
}

/* $BBA4C8 */
void place_numbered_box(u16 number)
{
    ASSUME(number < BOX_COUNT);                 /* all callers give constants up to $13 */
    ASSUME(CurObject < 2 * SLOT_COUNT && CurObject % 2 == 0);
    NotThisOne = CurObject;
    place_own_box(NUMBERED_BOXES + 8 * number);
}
NATIVE(0xBBA4C8, place_numbered_box, RTL, X) { place_numbered_box(cpu.a); cpu.x = CurObject; }

/* $BBA4D5 */
void place_picture_box(void)
{
    check_object(CurObject);
    NotThisOne = CurObject;
    place_own_box(box_of_object(CurObject));
}
NATIVE(0xBBA4D5, place_picture_box, RTL, X) { place_picture_box(); cpu.x = CurObject; }

/* a - b as the game compares places */
static bool less(u16 a, u16 b) { return (s16)(a - b) < 0; }

/* $BBA594, $BBA66A: the first object below OtherObject that touches the own box; false, and OtherObject is 0: none. box 0: each with the box of its own picture. */
static bool find_touching(u16 box)
{
    ASSUME(OtherObject <= 2 * OBJECT_COUNT && OtherObject % 2 == 0 && OtherObject != 0);
    while (OtherObject -= 2) {
        u16 object = cpu.x = OtherObject;         /* callers go on with X as the object that was found */
        if (!OBJ_TYPE(object) || object == NotThisOne || !(WhoCounts & OBJ_CONTACT(object))) continue;
        u16 its = box ? box : box_of_object(object);
        place_box_sideways(object, its, OTHER_BOX);
        if (less(W16(OTHER_BOX + RIGHT), W16(OWN_BOX + LEFT)) || less(W16(OWN_BOX + RIGHT), W16(OTHER_BOX + LEFT))) continue;
        place_box_upwards(object, its, OTHER_BOX);
        if (less(W16(OTHER_BOX + TOP), W16(OWN_BOX + BOTTOM)) || less(W16(OWN_BOX + TOP), W16(OTHER_BOX + BOTTOM))) continue;
        return true;
    }
    return false;
}
NATIVE(0xBBA594, find_touching, RTL, X | C) { cpu.c = find_touching(0); }
NATIVE(0xBBA66A, find_touching_box, RTL, X | C) { ASSUME(cpu.y >= 0x8000); cpu.c = find_touching(cpu.y); }

/* $BBA564: the Kong that is played, as an object: 2 or 4 */
static u16 played_kong(void) { return ActiveKong == 0 || (s16)(ActiveKong - 3) >= 0 ? 2 : 2 * ActiveKong; }
NATIVE(0xBBA564, played_kong, RTS, A | X | Y) { cpu.a = played_kong(); }

static bool touches_kong(u16 who, u16 box)
{
    u16 kong = played_kong();
    WhoCounts = who;
    OtherObject = kong + 2;
    return find_touching(box) && OtherObject == kong;     /* the other one may have been found instead */
}

/* $BBA574 */
bool touches_played_kong(u16 who) { return touches_kong(who, 0); }
NATIVE(0xBBA574, touches_played_kong, RTL, X | C) { cpu.c = touches_played_kong(cpu.a); }

/* $BBA64A */
bool touches_played_kong_box(u16 who, u16 box) { return touches_kong(who, box); }
NATIVE(0xBBA64A, touches_played_kong_box, RTL, X | C) { ASSUME(cpu.y >= 0x8000); cpu.c = touches_played_kong_box(cpu.a, cpu.y); }

/* $BBA623: the same with two boxes, one for each Kong. Nothing calls it. */
static bool touches_played_kong_boxes(u16 who, u16 boxes) { return touches_kong(who, played_kong() == 2 ? boxes : boxes + 8); }
NATIVE(0xBBA623, touches_played_kong_boxes, RTL, X | C) { ASSUME(cpu.y >= 0x8000 && cpu.y < 0xFFF0); cpu.c = touches_played_kong_boxes(cpu.a, cpu.y); }

/* $BBA58D: any of the objects 2 to $1C */
bool touches_object(u16 who)
{
    WhoCounts = who;
    OtherObject = 0x1E;
    return find_touching(0);
}
NATIVE(0xBBA58D, touches_object, RTL, C) { cpu.c = touches_object(cpu.a); }

/* $BBA663 */
bool touches_object_box(u16 who, u16 box)
{
    WhoCounts = who;
    OtherObject = 0x1E;
    return find_touching(box);
}
NATIVE(0xBBA663, touches_object_box, RTL, C) { ASSUME(cpu.y >= 0x8000); cpu.c = touches_object_box(cpu.a, cpu.y); }

/* ---- $BBA6EF-$BBA771: only the makers' own displays ($BCB14A, $BCB4B6) use these, and nothing calls those ----------- */

/* $BBA6EF: where the box of the object's picture is. Leaves the data bank at $BB. */
static u16 box_address(void)
{
    check_object(CurObject);
    cpu.db = 0xBB;
    return box_of_object(CurObject);
}
NATIVE(0xBBA6EF, box_address, RTL, Y) { cpu.y = box_address(); }

/* $BBA6FE: how many pictures right before this one have the same box */
static u16 pictures_with_same_box(void)
{
    check_object(CurObject);
    ASSUME(OBJ_PICTURE(CurObject) <= PICTURE_LIMIT && OBJ_PICTURE(CurObject) >= 0x100);         /* the first ones would be compared with what is in front of the table */
    u32 entry = BOX_OF_PICTURE + OBJ_PICTURE(CurObject) / 2;
    u16 count = 0;
    for (; mem16(entry) == mem16(entry - 2); entry -= 2) count++;
    return count;
}
NATIVE(0xBBA6FE, pictures_with_same_box, RTL, A) { cpu.a = pictures_with_same_box(); }

/* $BBA71D: how many tiles the picture of the first Kong loads */
static u16 tiles_of_picture(void)
{
    ASSUME(OBJ_PICTURE(2) <= PICTURE_LIMIT && OBJ_PICTURE(2) % 4 == 0);
    W16(0x007A) = rom16(0xBBCC9C + OBJ_PICTURE(2));
    W16(0x007C) = rom16(0xBBCC9E + OBJ_PICTURE(2));
    u32 picture = W16(0x007A) | (u32)W8(0x007C) << 16;
    u8 second = mem8(picture + 6);
    return second ? (second + mem8(picture + 7)) & 0xFF : mem8(picture + 5);
}
NATIVE(0xBBA71D, tiles_of_picture, RTL, A) { cpu.a = tiles_of_picture(); }

/* $BBA74D */
static void box_to_scratch(void)
{
    check_object(CurObject);
    u16 box = box_of_object(CurObject);
    for (int i = 0; i < 4; i++) W16(0x004C + 2 * i) = box_word(box, i);
}
NATIVE(0xBBA74D, box_to_scratch, RTL, 0) { box_to_scratch(); }

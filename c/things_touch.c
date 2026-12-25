/* What a thing or an enemy and the played Kong do to each other. docs/things.md, "Contact" */
#include "things.h"
#include "player.h"

enum { HIT_STARS = 0x884B };            /* script of bank $B5 */
enum { HIT = 1, HIT_BY_THROWN = 0x20 }; /* OBJ_MESSAGE */
static bool is_kong(u16 o) { return o == 2 || o == 4; }

/* $BFC726 */
bool take_defeat(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o));
    u16 message = OBJ_MESSAGE(o);
    if (message == 0) return false;
    OBJ_MESSAGE(o) = 0;
    if (message != HIT && message != HIT_BY_THROWN) return false;
    sound_of_defeat();
    return true;
}
NATIVE(0xBFC726, take_defeat, RTS, X | C) { cpu.c = take_defeat(); cpu.x = CurObject; }
NATIVE(0xBFC722, take_defeat_far, RTL, X | C) { cpu.c = take_defeat(); cpu.x = CurObject; }

/* $BFC79E */
bool strike_kong(void)
{
    ASSUME(is_kong(OtherObject));                       /* found by touches_played_kong() */
    OBJ_MESSAGE(OtherObject) = HIT;
    make_quiet(HIT_STARS);
    return true;
}
NATIVE(0xBFC79E, strike_kong, RTS, X | C) { cpu.c = strike_kong(); }
NATIVE(0xBFC7AF, strike_kong_far, RTL, C) { cpu.c = strike_kong(); }

/* $BFC7B3: only when its box reaches 10 pixels or more into this one's from above; otherwise it is about to jump on it */
static bool hurt_if_deep(void)
{
    u16 depth = W16(0x00A8) - W16(0x00B4);              /* top of the own box, bottom of the Kong's (c/loader_box.c) */
    return !below(depth, 10) && strike_kong();
}

static bool kong_touches(void) { return touches_played_kong(1); }
bool hurt_on_touch(void) { place_picture_box(); return kong_touches() && strike_kong(); }
NATIVE(0xBFC74B, hurt_on_touch, RTS, C) { cpu.c = hurt_on_touch(); }
NATIVE(0xBFC747, hurt_on_touch_far, RTL, C) { cpu.c = hurt_on_touch(); }

enum { ANIM_THROWN = 0x16, ANIM_FREED = 0x17 };         /* KONG_ANIM: $16 falls off something ($BE96D6); $17 out of a barrel */
/* $BFC76C */
static bool hurt_weaker_kong(void)
{
    if (!kong_touches()) return false;
    u16 kong = OtherObject, k = cpu.x = kong - 2;       /* X is a result: $B6DB8A goes on with it */
    if (KONG_FLAGS(k) & KF_ROLLS || KONG_ANIM(k) == ANIM_FREED) return false;
    if (KONG_ANIM(k) == ANIM_THROWN || (OBJ_TOUCHES(kong) & 0x0101) != 0x0101) return hurt_if_deep();    /* in the air now or a frame ago */
    return strike_kong();
}
NATIVE(0xBFC76C, hurt_weaker_kong, RTS, X | C) { cpu.c = hurt_weaker_kong(); }
bool hurt_unless_beaten(void) { place_picture_box(); return hurt_weaker_kong(); }
NATIVE(0xBFC768, hurt_unless_beaten, RTS, X | C) { cpu.c = hurt_unless_beaten(); }
NATIVE(0xBFC75C, hurt_unless_beaten_far, RTL, X | C) { cpu.c = hurt_unless_beaten(); }
bool hurt_unless_beaten_in_box(u16 number) { place_numbered_box(number); return hurt_weaker_kong(); }
NATIVE(0xBFC760, hurt_unless_beaten_in_box, RTL, C) { cpu.c = hurt_unless_beaten_in_box(cpu.a); }

/* $BFC7C3: rolling does not help; only out of a barrel may it come down on it */
bool hurt_unless_from_barrel(void)
{
    place_picture_box();
    if (!kong_touches()) return false;
    return KONG_ANIM(OtherObject - 2) == ANIM_FREED ? hurt_if_deep() : strike_kong();
}
NATIVE(0xBFC7C3, hurt_unless_from_barrel, RTS, C) { cpu.c = hurt_unless_from_barrel(); }
NATIVE(0xBFC7BF, hurt_unless_from_barrel_far, RTL, C) { cpu.c = hurt_unless_from_barrel(); }

/* $BFDC7A */
bool stands_on(void) { place_picture_box(); return touches_played_kong_box(0x80, FEET_BOX); }
NATIVE(0xBFDC7A, stands_on, RTS, C) { cpu.c = stands_on(); }
NATIVE(0xBFDC76, stands_on_far, RTL, C) { cpu.c = stands_on(); }

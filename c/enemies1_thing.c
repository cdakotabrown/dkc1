/* Things of single levels: lamps and their switches ($64, $63), the light that swings ($5A), lines that change the camera under water ($5D), what flies out of a
 * barrel ($5E), $61 under water that shoots; two that do nothing ($5F, $60). Bent ropes and pipes. docs/enemies1.md */
#include "enemies1_own.h"

/* ---- lamps: GameFlags --------------------------------------------------------------------------------------------------------------------------- */
#define LAMP_WANTED     0x0100  /* somebody has touched a switch */
#define LAMP_ON         0x0200  /* what the picture shows; flickers */
#define LampTime        W16(0x1E21)     /* frames until it goes out by itself */

/* $B6C06F: pictures and colours of a switch */
void lamp_picture(void)
{
    static const u8 own_look[5] = { 0x31, 0x3C, 0x82, 0x83, 0xCD };
    bool other = false, on = GameFlags & LAMP_WANTED;
    for (int i = 0; i < 5; i++) if (LevelNumber == own_look[i]) other = true;
    OBJ_PICTURE(CurObject) = other ? (on ? 0x185C : 0x1858) : (on ? 0x1860 : 0x1864);
    change_palette(CurObject, other ? (on ? 0x8D0A : 0x8CEC) : (on ? 0x8CCE : 0x8CB0));
}
NATIVE(0xB6C06F, lamp_picture, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); lamp_picture(); }

/* $B6BFF2: type $63: a switch; OBJ_OWN1 = how long the lamp burns */
static bool is_touched(void) { place_picture_box(); return touches_played_kong(0x41); }
static void type_63(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 3);
    switch (OBJ_STATE(o)) {
    case 0:
        if (is_touched()) {
            OBJ_OWN2(o) = 32;
            GameFlags &= ~LAMP_WANTED;                  /* for one frame, so that the lamp notices when it is on already */
            LampTime = OBJ_OWN1(o);
            OBJ_STATE(o) = 2;
        }
        lamp_picture();
        put_back_if_out();
        return;
    case 1:                                             /* 33 frames, and until nobody touches it any more */
        if (!negative(OBJ_OWN2(o))) OBJ_OWN2(o)--;
        else if (!is_touched()) OBJ_STATE(o)--;
        lamp_picture();
        return;
    case 2:
        GameFlags |= LAMP_WANTED;
        OBJ_STATE(o) = 1;
        lamp_picture();
        return;
    }
}
NATIVE(0xB6BFF2, type_63, RTL, 0) { type_63(); }

/* $B6BF96: only one of its type may be there */
static bool gone_as_second(void)
{
    u16 o = CurObject;
    for (u16 other = 6; other < 0x34; other += 2)
        if (other != o && OBJ_TYPE(other) == OBJ_TYPE(o)) { clear_slot(); return true; }
    return false;
}
NATIVE(0xB6BF96, gone_as_second, RTS, C | Y) { ASSUME(IS_OBJECT(CurObject)); cpu.c = gone_as_second(); }

/* $B6BFB6: OBJ_OWN1 = place in a row of bytes (frames; 0 = the end), after each of them the light changes; OBJ_OWN2 = left */
#define FLICKER_ON      0xBFE2
#define FLICKER_OFF     0xBFE5
static void flicker(void)
{
    u16 o = CurObject;
    if (OBJ_OWN2(o)) { if (--OBJ_OWN2(o) == 0) GameFlags ^= LAMP_ON; return; }
    own_bank();
    ASSUME(OBJ_OWN1(o) >= 0x8000);
    u8 frames = byte(OBJ_OWN1(o));
    if (frames) { OBJ_OWN2(o) = frames; OBJ_OWN1(o)++; }
}
NATIVE(0xB6BFB6, flicker, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); flicker(); }

static void no_picture(u16 o) { OBJ_PICTURE(o) = 0; OBJ_LOADED(o) = 0; }
/* another flicker begins; and light on or off */
static void lamp_goes(u16 o, u16 row, bool on)
{
    OBJ_OWN1(o) = row;
    OBJ_OWN2(o) = 0;
    if (on) GameFlags |= LAMP_ON; else GameFlags &= ~LAMP_ON;
}

/* $B6BE58: type $64: the light of the room. States 0-2: by the switches, OBJ_OWN3 = how long it burns at first. 3-5: by itself, OBJ_OWN3 frames on, OBJ_OWN4 frames off. */
static void type_64(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 6);
    no_picture(o);
    OBJ_X(o) = 0;
    OBJ_Y(o) = 0;
    switch (OBJ_STATE(o)) {
    case 0:
        if (gone_as_second()) return;
        LampTime = OBJ_OWN3(o);
        OBJ_OWN3(o) = 0;
        GameFlags |= LAMP_WANTED | LAMP_ON;
        OBJ_STATE(o) = 1;
        /* fall through */
    case 1:
        if (LampTime && --LampTime == 0) GameFlags &= ~LAMP_WANTED;
        if (!(GameFlags & LAMP_WANTED)) {
            OBJ_STATE(o) = 2;
            OBJ_OWN3(o) = 0;
            effect_voice_6(0x58);
            lamp_goes(o, FLICKER_OFF, false);
        }
        break;
    case 2:
        if (GameFlags & LAMP_WANTED) {
            OBJ_STATE(o) = 1;
            OBJ_OWN3(o) = 0;
            effect_voice_6(0x2D);
            lamp_goes(o, FLICKER_ON, true);
        }
        break;
    case 3:
        if (gone_as_second()) return;
        OBJ_OWN5(o) = OBJ_OWN3(o);
        OBJ_STATE(o)++;
        GameFlags |= LAMP_ON;
        return;
    case 4: case 5: {
        bool on = OBJ_STATE(o) == 5;                    /* what comes next */
        if (COUNT_DOWN(OBJ_OWN5(o))) {
            OBJ_STATE(o) = on ? 4 : 5;
            OBJ_OWN5(o) = on ? OBJ_OWN3(o) : OBJ_OWN4(o);
            lamp_goes(o, FLICKER_ON, on);
        }
        flicker();
        no_picture(o);
        return;
    }
    }
    flicker();
    lamp_picture();
    no_picture(o);
}
NATIVE(0xB6BE58, type_64, RTL, 0) { type_64(); }

/* ---- type $5A: a lamp that swings: its place is where the light is ------------------------------------------------------------------------------------ */
#define SwayX           W16(0x00DD)
#define SwayY           W16(0x00DF)

/* $B6BA71 */
static void swing_picture(void)
{
    own_bank();
    OBJ_PICTURE(CurObject) = 0x26B0 + 4 * byte(0xBA91 + ((u16)(FrameCount - 0x20) >> 2 & 0x1F));
}
NATIVE(0xB6BA71, swing_picture, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); swing_picture(); }

static void type_5a(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o) && o != 0);
    swing_picture();
    SwayX = OBJ_X(o);
    SwayY = OBJ_Y(o);
    original(0xBCBCB2, RTL);                            /* loader: gone, when far away */
    if (OBJ_TYPE(CurObject) == 0) SwayX = 0xFE00;       /* no light */
}
NATIVE(0xB6BA50, type_5a, RTL, 0) { type_5a(); }

/* ---- type $5D: a rectangle from its place to OBJ_OWN1, OBJ_OWN2. While the Kong is in it, bit 0 of $1E11 is set; the camera's zones under water
 * ($B8AAAD) ask for that, and note in $1E12 which zone it was. When the Kong leaves it, OBJ_OWN3 says on which side the new zone lies: bit 0 = behind the
 * line, bit 15 = the line is upright; on the other side the first zones hold again. Probably. */
#define InPassage       W16(0x1E11)
#define PassageZone     W8(0x1E12)
#define CameraZone      W16(0x1E0F)

static void note(u16 at, bool behind) { W16(at) = (u16)(W16(at) << 1) | behind; }

/* $B6BC13: X = the object, Y = the Kong */
static void watch_passage(u16 o, u16 kong)
{
    u16 x = OBJ_X(kong), y = OBJ_Y(kong);
    note(0x4C, x >= OBJ_X(o));
    W16(0x4E) = ((u16)(x << 1) | (x >= OBJ_OWN1(o))) ^ W16(0x4C);
    note(0x4C, y >= OBJ_Y(o));
    W16(0x4C) ^= y >= OBJ_OWN2(o);
    if (W16(0x4C) & 1) {
        bool inside = W16(0x4E) & 1;
        W16(0x4E) >>= 1;
        if (inside) { InPassage |= 1; return; }
    }
    if (!(InPassage & 1)) { InPassage = 0; return; }
    InPassage &= ~1;                                    /* has just left it */
    if (!negative(OBJ_OWN3(o))) W16(0x4C) >>= 1;
    if (!((OBJ_OWN3(o) ^ W16(0x4C)) & 1)) return;
    if (PassageZone) CameraZone = 2 * PassageZone;
    else if (CameraZone == 2) CameraZone = 0;
}
NATIVE(0xB6BC13, watch_passage, RTS, 0) { ASSUME(IS_OBJECT(cpu.x) && IS_OBJECT(cpu.y)); watch_passage(cpu.x, cpu.y); }

static void type_5d(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o) && o != 0);
    watch_passage(o, kong_now());
    if (!(InPassage & 1) && out_of_picture()) put_back_slot();
}
NATIVE(0xB6BBF9, type_5d, RTL, 0) { type_5d(); }

/* ---- type $5E: what was in a barrel or the like: flies up, comes down, and where it lands it becomes what it is: OBJ_OWN1 = which of 22 scripts ------------- */

/* $B6BD04 */
static void thing_falls(void)
{
    u16 speed = OBJ_SPEED_Y(CurObject) - 0x40;
    OBJ_SPEED_Y(CurObject) = negative(speed) && speed < (u16)-0x600 ? -0x600 : speed;
}
NATIVE(0xB6BD04, thing_falls, RTS, X) { ASSUME(IS_OBJECT(CurObject)); thing_falls(); cpu.x = CurObject; }

static void type_5e(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 3);
    switch (OBJ_STATE(o)) {
    case 0:
        thing_falls();
        step_both();
        if (negative(OBJ_SPEED_Y(o))) OBJ_STATE(o)++;
        return;
    case 1:
        thing_falls();
        walk();
        if ((OBJ_TOUCHES(o) & 0x0101) == 0x0101) OBJ_STATE(o)++;        /* on the ground for the second frame */
        else remove_if_out();
        return;
    case 2:
        NewObject = o;
        release_palette(OBJ_ATTR(o));
        ASSUME(OBJ_OWN1(o) < 22);                       /* the table $B6BCD8 */
        set_up_new(word(0xBCD8 + 2 * OBJ_OWN1(o)));
        OBJ_LIST_PLACE(o) = NOT_FROM_LIST;
        return;
    }
}
NATIVE(0xB6BC78, type_5e, RTL, 0) { type_5e(); }

/* ---- types $5F and $60: nothing found makes them ---------------------------------------------------------------------------------------------------------- */
static void type_5f(void)
{
    u16 o = CurObject;
    ASSUME(IS_OBJECT(o) && o != 0);
    if (OBJ_STATE(o)) return;
    OBJ_STATE(o)++;
    OBJ_Y(o) += 0x40;
    OBJ_Y(o) -= 0x0D;
}
NATIVE(0xB6BD1B, type_5f, RTL, 0) { type_5f(); }
static void type_60(void) {}
NATIVE(0xB6BD3D, type_60, RTL, 0) { type_60(); }

/* ---- type $61: opens and shoots, by a list of commands (OBJ_OWN2); OBJ_OWN3 = speed of its animations ---------------------------------------------------------- */

/* $B6BE47 */
static void animation_with_speed(u16 number) { start_animation(number); OBJ_ANIM_SPEED(CurObject) = OBJ_OWN3(CurObject); }
NATIVE(0xB6BE47, animation_with_speed, RTS, X | Y) { ASSUME(IS_OBJECT(CurObject)); u16 x = cpu.x, y = cpu.y; animation_with_speed(cpu.a); cpu.x = x; cpu.y = y; }

/* $B6BDA3: the commands from `at` on, up to one that takes time */
static void shooter_commands_from(u16 at)
{
    static const u16 animation[7] = { 0x17F, 0, 0, 0x181, 0, 0, 0x180 };
    u16 o = CurObject;
    for (;;) {
        ASSUME(at >= 0x91CE && at < 0x929B);            /* all lists that scripts of this type name, followed to their ends, lie there without a gap */
        u8 command = byte(at++);
        ASSUME(command < 7);                            /* the table $B6BDAF */
        switch (command) {
        case 1:                                         /* stand for so many frames */
            OBJ_OWN1(o) = byte(at++);
            OBJ_STATE(o) = 1;
            break;
        case 2:                                         /* a shot: speed sideways, upwards */
            if (make_touchable(0x8FAB)) {
                own_bank();
                OBJ_SPEED_X(NewObject) = word(at);
                OBJ_SPEED_Y(NewObject) = word(at + 2);
                effect_voice_5(0x18);
            }
            own_bank();
            at += 4;
            continue;
        case 4: at = word(at); continue;
        case 5: OBJ_OWN3(o) = word(at); at += 2; continue;
        default:                                        /* an animation, that sets the state when it is over */
            animation_with_speed(animation[command]);
            OBJ_STATE(o) = 3;
            break;
        }
        OBJ_OWN2(o) = at;
        return;
    }
}
/* $B6BD9C */
static void shooter_command(void) { own_bank(); shooter_commands_from(OBJ_OWN2(CurObject)); }
NATIVE(0xB6BD9C, shooter_command, RTS, 0) { ASSUME(IS_OBJECT(CurObject)); shooter_command(); }
/* $B6BE29: command 5, the sixth entry of the table $B6BDAF, also compared by itself: Y is the place behind the command's byte. No list has this command (docs/enemies1.md) */
NATIVE(0xB6BE29, shooter_command_5, RTS, 0)
{
    u16 o = CurObject, at = cpu.y;
    ASSUME(IS_OBJECT(o) && cpu.db == 0xB6);             /* reached from $B6BDAC alone, behind the `phk`, `plb` of $B6BD9C */
    ASSUME(at >= 0x91CE && at < 0x929B);                /* as in shooter_commands_from() */
    OBJ_OWN3(o) = word(at);
    shooter_commands_from(at + 2);
}

static void type_61(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 4);
    if (OBJ_STATE(o) == 0) OBJ_OWN3(o) = 0x0100;
    else {
        if (OBJ_STATE(o) == 1) {
            hurt_kong_always();
            if (!COUNT_DOWN(OBJ_OWN1(o))) { step_animation(); put_back_if_out(); return; }
        } else if (OBJ_STATE(o) == 3) { hurt_kong_always(); step_animation(); put_back_if_out(); return; }
    }
    hurt_kong_always();                                 /* a second time, when the waiting is over */
    shooter_command();
    put_back_if_out();
}
NATIVE(0xB6BD56, type_61, RTL, 0) { type_61(); }

/* ---- $B6BB67: mines with carts: places where the ground does not count, so that one falls through ------------------------------------------------------------ */
bool in_open_pipe(void)
{
    u16 at, x = OBJ_X(CurObject), y = OBJ_Y(CurObject);
    switch (LevelNumber) {
    case 0x27: case 0x3B: case 0x8C: case 0x8D: case 0x8E: at = 0xBBC5; break;
    case 0x2E: case 0x38: case 0xCC: at = 0xBBF1; break;
    default: return false;
    }
    own_bank();
    for (;; at += 6) {                                  /* 3 words: lowest y, x from, x to */
        if (!below(x, word(at + 2)) && below(x, word(at + 4))) return !below(y, word(at));
        if (!(word(at + 6) & x)) return false;          /* a word of 0 ends the list. Quirk: tested with "bit", so x below $40 ends it, too */
    }
}
NATIVE(0xB6BB67, in_open_pipe, RTL, C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = in_open_pipe(); }

/* ---- $B68000: ropes that hang to the side --------------------------------------------------------------------------------------------------------------------- */

/* $B682B5: v * part / 16, in shifts, each rounded down by itself */
static u16 sixteenths(u16 v, u16 part)
{
    ASSUME(part < 16);
    u16 term[4], sum = 0; int n = 0;
    if (part == 15) { W16(0x7A) = v; return v - (v >> 4); }
    for (int bit = 3; bit >= 0; bit--) if (part >> bit & 1) sum += term[n++] = v >> (4 - bit);
    if (n >= 2) W16(0x7A) = term[0];
    if (n == 3) W16(0x7C) = term[1];
    return sum;
}
NATIVE(0xB682B5, sixteenths, RTS, A) { cpu.a = sixteenths(cpu.y, cpu.a); }

/* CurObject = the rope. Its picture says how far it hangs over; $B680B5 has for each of the 16 pictures from $2670 on how far it is to the side, every 16 pixels down. */
bool on_slanted_rope(void)
{
    own_bank();
    u16 o = CurObject, kong = kong_now();
    W16(0x76) = kong;
    OBJ_OWN4(o) = 0;
    u16 down = OBJ_Y(o) + 0x80 - OBJ_Y(kong);
    W16(0x4C) = down;
    if (negative(down) || !below(down, 0xE0)) return false;
    u16 row = down < 0xBF ? down : 0xBF;
    if (below(row, 0xA8)) OBJ_OWN4(o) = -4;
    W16(0x78) = row >> 4 << 1;
    ASSUME(OBJ_PICTURE(o) >= 0x2670 && OBJ_PICTURE(o) <= 0x26AC);
    u16 at = 0x80B5 + 8 * (OBJ_PICTURE(o) - 0x2670) + W16(0x78), here = word(at), next = word(at + 2), side;
    if (next) side = here - sixteenths(magnitude(next - here), down & 0x0F);
    else { side = here; if (here == 0) return false; }
    if (flipped(o)) side = -side;
    OBJ_OWN5(o) = side + OBJ_X(o);
    if (!below(magnitude(OBJ_OWN5(o) - OBJ_X(kong)), 0x10)) return false;
    TouchedRope2 = o;
    return true;
}
NATIVE(0xB68000, on_slanted_rope, RTL, C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = on_slanted_rope(); }

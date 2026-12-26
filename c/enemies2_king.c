/* Type $70, the last boss: the king (state 11), his crown (12), what blinks (13) and his balls (14). docs/enemies2.md
 * The fight is a list in bank $B6 from $EB7A on: an entry sets fields of the master, among them the next stage of the king and the frames until then. */
#include "enemies2_boss.h"

/* the master's fields, as the list writes them */
#define NEXT_STAGE(m)   OBJ_EACH_FRAME_BANK(m)
#define UNTIL_THEN(m)   OBJ_EACH_FRAME(m)
#define LIST(m)         OBJ_ANIM_PLACE(m)
#define FIGURES(m)      OBJ_OWN3(m)             /* address and bank of numbers for a jump or for balls */
#define FIGURES_BANK(m) OBJ_OWN4(m)
#define CAMERA_STILL(m) OBJ_STEP(m)
#define EDGE_LEFT(m)    OBJ_FRAC_X(m)           /* where he turns */
#define EDGE_RIGHT(m)   OBJ_LAST_X(m)
#define GRAVITY(m)      OBJ_WANTED_Y(m)
#define PAUSE(m)        OBJ_SMOOTHING(m)
enum { CREDITS_DONE = 0x4000 /* GameFlags */, NEXT = 2 /* the stage that reads the list */ };

/* the next word of the numbers */
static void figures_from(u16 m, u16 length) { W16(0x4C) = FIGURES(m); W16(0x4E) = FIGURES_BANK(m); FIGURES(m) += length; ASSUME(W16(0x4E) == 0xB6 && W16(0x4C) >= 0xED00 && W16(0x4C) < 0xEF5A); }
static u16 figure(u16 number) { return word(W16(0x4C) + 2 * number); }

/* $B6F047, $B6F03B: a step; true: it has come to OBJ_LAST_X, or past it. The second one puts it there */
static bool passes_goal(void)
{
    u16 o = CurObject;
    W16(0x4C) = W16(0x4C) >> 1 | (OBJ_X(o) >= OBJ_LAST_X(o)) << 15;
    stay_in_arena();                                    /* quirk: at the border it uses $4C, too; then its side counts as the left one */
    return OBJ_X(o) == OBJ_LAST_X(o) || (OBJ_X(o) >= OBJ_LAST_X(o)) != negative(W16(0x4C));
}
NATIVE(0xB6F047, passes_goal, RTS, X | C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = passes_goal(); cpu.x = CurObject; }
static bool come_to_goal(void)
{
    u16 o = CurObject;
    if (!passes_goal()) return false;
    OBJ_X(o) = OBJ_LAST_X(o);
    return true;
}
NATIVE(0xB6F03B, come_to_goal, RTS, X | C) { ASSUME(IS_OBJECT(CurObject)); cpu.c = come_to_goal(); cpu.x = CurObject; }

static void read_list(u16 o, u16 m)
{
    enum { FIGHT = 0xEB7A };
    if (--UNTIL_THEN(m) == 0 || negative(UNTIL_THEN(m))) {
        W16(0x50) = m;
        W16(0x4C) = FIGHT + LIST(m);
        W16(0x4E) = 0xB6;
        ASSUME(LIST(m) < 0x0284);                       /* the numbers of the jumps begin there */
        for (u16 field; (field = figure(0)) != 0; W16(0x4C) += 4) {
            ASSUME(field >= 0x0A00 && field < 0x1700);  /* arrays of objects: true for all entries that the list itself leads to */
            W16(field + m) = figure(1);
        }
        W16(0x4C) += 2;
        LIST(m) = figure(0);
    }
    OBJ_STAGE(o) = NEXT_STAGE(m);
}

/* the false end: the Kong is put into the middle of the picture, 3 pixels a frame, and looks like after a boss */
static void false_end(u16 o, u16 m)
{
    enum { MIDDLE = 0x80 };
    u16 kong = o;                                       /* quirk: at the second time the king himself gets the two sevens; that is right, probably, since he may not be hit now */
    if (GameFlags & CREDITS_DONE) OBJ_STAGE(o) = NEXT;
    else {
        kong = which_kong();
        ASSUME(IS_OBJECT(kong));
        OBJ_ATTR(kong) &= ~FLIP_X;
        u16 x = FIGURES(m);
        if (x == 0) { LevelEnd = 3; x = OBJ_X(kong); }
        if (x < MIDDLE - 2) x += 3;
        else if (x >= MIDDLE + 2) x -= 3;
        OBJ_X(kong) = FIGURES(m) = x;
        if ((LevelEnd & 3) == 0) OBJ_STAGE(o) = NEXT;
        OBJ_SPEED_X(kong) = 0;
        OBJ_WANTED_X(kong) = 0;
    }
    OBJ_PROOF(kong) = 7;
    OBJ_CONTACT(kong) = 7;
    step_animation();
}

void king_boss(u16 o)
{
    u16 m = BOSS_MASTER(o);
    ASSUME(IS_OBJECT(m));
    if (CAMERA_STILL(m) == 0) camera_to_kong();
    ASSUME(OBJ_STAGE(o) < 21);
    switch (OBJ_STAGE(o)) {
    case 0: if (COUNT_DOWN(OBJ_OWN1(o))) { OBJ_STAGE(o)++; OBJ_OWN1(o) = 0xB4; } break;
    case 1: if ((u16)(CameraX - CamLeftmost) >= 0x80 || COUNT_DOWN(OBJ_OWN1(o))) OBJ_STAGE(o)++; break;
    case NEXT: read_list(o, m); break;
    /* 3 to 5: he takes the crown off: it lies there and may be jumped on, probably */
    case 3:
        OBJ_FRAC_X(o) = 0;
        OBJ_STAGE(o)++;
        start_animation(0x1A6);
        break;
    case 4:
        hurt_unless_beaten();
        if (!take_defeat()) { step_animation(); break; }
        OBJ_CONTACT(o) = 0;
        OBJ_STAGE(o)++;
        start_animation(OBJ_ANIM_NUMBER(m));
        effect_voice_4(0x00);
        CurObject = OBJ_OWN6(o);                        /* the crown disappears */
        ASSUME(IS_OBJECT(CurObject));
        make_touchable(0xF6B9);
        remove_object();
        CurObject = o;
        break;
    case 5: step_animation(); blink_ends(after_animation()); break;
    /* 6 to 8: runs to the other side */
    case 6: {
        hurt_on_touch();
        OBJ_STAGE(o)++;
        OBJ_SPEED_Y(o) = 0;
        OBJ_LAST_X(o) = flipped(o) ? EDGE_LEFT(m) : EDGE_RIGHT(m);
        u16 speed = OBJ_SPEED_X(m);
        OBJ_SPEED_X(m) += OBJ_WANTED_X(m);
        OBJ_SPEED_X(o) = ahead(o, speed);
        start_animation(0x1A5);
        break;
    }
    case 7:
        hurt_on_touch();
        if (!come_to_goal()) { step_animation(); break; }
        OBJ_STAGE(o)++;
        OBJ_ATTR(o) ^= FLIP_X;
        start_animation(0x1A9);
        break;
    case 8: hurt_on_touch(); step_animation(); break;
    /* 9 and 10: jumps: 5 words: 0-2 (2 to the right, 1 to the left with OBJ_OWN2 * 8, others: the speed itself), speed up, gravity, height, animation */
    case 9: {
        W16(0x0100) = o;                                /* the lowest word of the stack page; nobody reads it, probably */
        OBJ_SPEED_X(o) = 0;
        OBJ_SPEED_Y(o) = 0;
        OBJ_STAGE(o)++;
        figures_from(m, 10);
        OBJ_OWN1(o) = PAUSE(m);
        u16 speed = figure(0);
        if (speed == 2) speed = OBJ_OWN2(m) << 3;
        else if (speed == 1) speed = -OBJ_OWN2(m) << 3;
        OBJ_SPEED_X(m) = speed;
        OBJ_SPEED_Y(m) = figure(1);
        GRAVITY(m) = figure(2);
        OBJ_FRAC_Y(m) = figure(3);
        start_animation(figure(4));
        break;
    }
    case 10:
        hurt_on_touch();
        OBJ_SPEED_Y(o) -= GRAVITY(m);
        take_touches();
        move_with_ground();
        step_animation();
        break;
    /* 11 to 13: balls fall from the ceiling: 6 words: how many, their speed, frames until they fall, gravity, frames between two, pause; then their places */
    case 11:
        hurt_on_touch();
        start_animation(0x1AA);
        figures_from(m, 12);
        OBJ_OWN5(m) = 0;
        OBJ_OWN6(m) = figure(0);
        OBJ_SPEED_Y(m) = figure(1);
        OBJ_ANIM_TIME(m) = figure(2);
        GRAVITY(m) = figure(3);
        PAUSE(m) = figure(4);
        OBJ_GROUND_GAP(m) = figure(5);
        OBJ_OWN1(o) = 0;
        OBJ_STAGE(o)++;
        step_animation();
        break;
    case 12:
        hurt_on_touch();
        if (COUNT_DOWN(OBJ_OWN1(o))) {
            OBJ_OWN1(o) = PAUSE(m);
            make_touchable(0xFCDF);
            u16 ball = NewObject;
            BOSS_MASTER(ball) = m;
            figures_from(m, 2);
            OBJ_X(ball) = figure(0) + OBJ_X(m);
            OBJ_SPEED_Y(ball) = OBJ_SPEED_Y(m);
            if (--OBJ_OWN6(m) == 0) { PAUSE(m) = OBJ_GROUND_GAP(m); OBJ_STAGE(o)++; }
        }
        step_animation();
        break;
    case 13:
        hurt_on_touch();
        if (COUNT_DOWN(PAUSE(m))) OBJ_STAGE(o) = NEXT;
        step_animation();
        break;
    case 15: hurt_on_touch();                           /* fall through */
    case 14:                                            /* an animation that the list asks for */
        if (OBJ_ANIM_NUMBER(m)) {
            u16 number = OBJ_ANIM_NUMBER(m);
            OBJ_ANIM_NUMBER(m) = 0;
            start_animation(number);
        }
        step_animation();
        break;
    case 16:                                            /* tells the master what to do: 1 the false credits, 5 beaten */
        OBJ_GROUND_Y(m) = PictureZone = FIGURES(m);
        OBJ_STAGE(o)++;
        break;
    case 17: step_animation(); break;
    case 18: false_end(o, m); break;
    case 19: OBJ_STAGE(o) = NEXT; stop_camera(); step_animation(); break;
    case 20: if (COUNT_DOWN(PAUSE(m))) OBJ_STAGE(o) = NEXT; step_animation(); break;
    }
}

/* ---- the crown: thrown, turns round and comes back ----------------------------------------------------------------------------------- */
#define FIRST_SPEED(o)  OBJ_OWN2(o)
#define PULL(o)         OBJ_OWN3(o)
#define TURNS_AT(o)     OBJ_OWN4(o)

/* $B6F021: slower behind TURNS_AT. Quirk: bit 1 of TURNS_AT is added, too: it is in the carry */
static void pull_back(u16 o)
{
    if ((TURNS_AT(o) >= OBJ_X(o)) == flipped(o)) OBJ_SPEED_X(o) += PULL(o) + (TURNS_AT(o) >> 1 & 1);
}
NATIVE(0xB6F021, pull_back, RTS, X) { ASSUME(IS_OBJECT(cpu.x)); pull_back(cpu.x); }

void king_crown(u16 o)
{
    ASSUME(OBJ_STAGE(o) < 4);
    switch (OBJ_STAGE(o)) {
    case 0: {
        u16 m = BOSS_MASTER(o);
        ASSUME(IS_OBJECT(m));
        OBJ_LAST_X(o) = OBJ_X(o);
        OBJ_SPEED_X(o) = FIRST_SPEED(o) = ahead(o, OBJ_SPEED_X(m));
        u16 sixteenth = OBJ_SPEED_X(m) >> 4;            /* the way until it stands: v * v / 2 / pull */
        reg8(0x4202, sixteenth & 0xFF);
        reg8(0x4203, ((sixteenth >> 1) + 1) & 0xFF);
        PULL(o) = flipped(o) ? 0x20 : -0x20;
        u16 way = OBJ_FRAC_X(o) - ((u16)(regr16(0x4216) << 3) >> 8);
        TURNS_AT(o) = OBJ_X(o) + (negative(OBJ_SPEED_X(o)) ? -way : way);
        OBJ_OWN5(o) = 0;
        OBJ_OWN6(o) = 0;
        OBJ_STAGE(o)++;
        step_animation();
        break;
    }
    case 1:
        pull_back(o);
        OBJ_OWN5(o)++;
        if (OBJ_SPEED_X(o) == 0 || negative(OBJ_SPEED_X(o) ^ FIRST_SPEED(o))) { OBJ_STAGE(o)++; OBJ_OWN6(o)--; }
        step_both();
        step_animation();
        hurt_on_touch();
        break;
    case 2:
        pull_back(o);
        OBJ_OWN5(o)--;
        if (!passes_goal()) { step_animation(); hurt_on_touch(); break; }
        OBJ_STAGE(o)++;
        OBJ_X(o) = OBJ_LAST_X(o);
        OBJ_OWN5(o) = 0;
        start_animation(OBJ_ANIM_NUMBER(o));
        break;
    case 3: break;
    }
}

void king_blinks(u16 o) { (void)o; step_animation(); blink_ends(after_animation()); }

/* ---- a ball: waits at the ceiling, falls, bounces once, falls out ---------------------------------------------------------------------- */
void king_ball(u16 o)
{
    u16 m = BOSS_MASTER(o);
    ASSUME(OBJ_STAGE(o) < 4 && IS_OBJECT(m));
    switch (OBJ_STAGE(o)) {
    case 0:
        if (--OBJ_OWN2(o) == 0) OBJ_STAGE(o)++;
        step_both();
        step_animation();
        break;
    case 1:
        if (COUNT_DOWN(OBJ_OWN1(o))) { OBJ_STAGE(o)++; effect_voice_5(0x04); }
        hurt_on_touch();
        step_animation();
        break;
    case 2:
        OBJ_SPEED_Y(o) += GRAVITY(m);
        step_both();
        if (OBJ_Y(m) >= OBJ_Y(o)) {
            OBJ_Y(o) = OBJ_Y(m);
            OBJ_SPEED_Y(o) = 0x0600;
            OBJ_STAGE(o)++;
            set_shaking(0x0800);
            effect_voice_5(0x1E);
        }
        hurt_on_touch();
        break;
    case 3:
        OBJ_SPEED_Y(o) += GRAVITY(m);
        step_both();
        if ((u16)(OBJ_Y(o) + 0x40) >= OBJ_Y(m)) hurt_on_touch();
        else remove_object();
        break;
    }
}

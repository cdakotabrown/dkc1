/* The interpreter of the animations: which picture, for how long, and what happens with it. docs/objects.md, "Animations" */
#include "objects.h"
#include "loader.h"
#include "things.h"

#define FrameCounter   W16(0x002A)                      /* goes on in the pause */

/* the scripts, bank $BE */
enum { ANIMATIONS = 440, ANIMATION_TABLE = 0xBE8572, BANK = 0xBE0000 };
static u16 script8(u16 place)  { ASSUME(place >= 0x8000); return rom8(BANK | place); }
/* A word at the bank's last byte: the original's `lda a:$0000,y` goes on into the next bank, whose address 0 is the RAM's. No script lies there; a "go to" read from
 * the middle of a step can lead there ($BECA4B names $FFFE). */
static u16 script16(u16 place) { ASSUME(place >= 0x8000); return place == 0xFFFF ? (u16)(rom8(BANK | place) | W8(0x0000) << 8) : rom16(BANK | place); }
/* Where an object can stand in its script: behind the table; the last of the 5686 steps of all 440, every "go to" followed, is at $EF56. Behind $FFFD the original would read on in bank $BF. */
static bool in_scripts(u16 place) { return place >= 0x88E2 && place <= 0xEF56; }
static u16 animation_script(u16 number) { ASSUME(number < ANIMATIONS); return script16((u16)ANIMATION_TABLE + 2 * number); }

#define NORMAL_SPEED   0x0100                           /* ANIM_TIME and ANIM_SPEED: 256ths of a frame */
#define AnimReturn     W16(0x008A)
static u16 kong(void) { ASSUME(CurKong == 0 || CurKong == 2); return CurKong; }        /* who sets it takes 2 from the slot, 2 or 4, of a Kong */
#define Ridden         W16((u16)(0x0512 + kong()))             /* slot of the animal */
#define Carried        W16((u16)(0x16F5 + kong()))             /* slot of the barrel */
#define KongAnimation  W16((u16)(0x16AD + kong()))
enum { SECOND_KONG = 0x68, FIRST_ANIMAL = 9 };          /* the second Kong's animations stand this much further; types 9-$C are the animals */

/* What a step calls; X = the object, bank $BE */
static void call_step(u32 routine, u16 place)
{
    cpu.a = cpu.y = place;
    cpu.x = CurObject;
    cpu.c = 0;
    original(routine, RTL);
    cpu.db = 0xBE;
}

/* the 39 routines that command $84 names in the scripts, all in bank $BE. Nothing else writes a bank there: only the interpreters, and two places a 0. */
static bool scripts_name_it(u16 routine)
{
    switch (routine) {
    case 0x8C82: case 0x8CFB: case 0x8D72: case 0x8DA9: case 0x9134: case 0x91B7: case 0x94AB: case 0x9630: case 0x981C: case 0x9A71: case 0x9E6F:
    case 0xA596: case 0xA759: case 0xABD2: case 0xAC3D: case 0xACB7: case 0xBB15: case 0xBCA6: case 0xBD9A: case 0xCAB0: case 0xCC4A: case 0xCC91:
    case 0xCDA9: case 0xCE58: case 0xCFF1: case 0xD383: case 0xD590: case 0xD659: case 0xDA53: case 0xDB25: case 0xDC72: case 0xDCF9: case 0xDF4F:
    case 0xE069: case 0xE0E8: case 0xE1F9: case 0xE3EA: case 0xE581: case 0xE5C7:
        return true;
    }
    return false;
}

/* What an object's animation can be, once one has been started. For ASSUMEs. The exceptions, all without this interpreter: a Kong in the mine cart (objects_run.c), wheels and lights of
 * enemies1, the interpreter of bank $81, the pictures of the menus. */
bool animation_possible(u16 object)
{
    u16 bank = OBJ_EACH_FRAME_BANK(object);
    return in_scripts(OBJ_ANIM_PLACE(object)) && (bank == 0 || (bank == 0xBE && scripts_name_it(OBJ_EACH_FRAME(object))));
}

/* the routine that command $84 has set for every frame */
static void do_each_frame(void)
{
    u16 bank = OBJ_EACH_FRAME_BANK(CurObject);
    cpu.x = CurObject;
    cpu.a = bank;
    if (bank == 0) return;
    ASSUME(bank == 0xBE && scripts_name_it(OBJ_EACH_FRAME(CurObject)));
    W16(0x7C) = bank;
    W16(0x7A) = cpu.a = OBJ_EACH_FRAME(CurObject);
    original((bank & 0xFF) << 16 | W16(0x7A), RTL);     /* its results are the animation's */
}

/* The carry is a result, also that of a routine for each frame and of starting an animation from there: $BFA6E0 subtracts with it after a Kong's animation, and
 * its limit below the picture is one pixel lower or higher. So it is kept where the original leaves it. */

/* Command $83: may it go on behind this place? Some do something at that moment. */
static bool step_may_go_on(u16 condition)
{
    u16 object = CurObject;
    s16 gap = OBJ_GROUND_GAP(object);
    cpu.c = 0;
    switch (condition) {
    case 0x811B: return false;                                          /* the last picture stays */
    case 0x849E: cpu.c = OBJ_STATE(object) >= 0x55; return OBJ_STATE(object) == 0x55 && W16(0x1E0F) == 0;
    case 0x84AE: return !(W16(0x0579) & 0x0200);
    case 0x84B9: return W16((u16)(0x16CD + kong())) & 0x0100;
    case 0x84DA: return OBJ_TOUCHES(object) & 1;
    case 0x84E3: return !(W16(0x0579) & 0x0800);
    case 0x84EE: {                                                      /* or below the picture */
        if (OBJ_TOUCHES(object) & 1) return true;
        u16 below = ScreenBottom - OBJ_Y(object) - CameraY;
        cpu.c = below >= 0xF0;
        return (s16)(below - 0xF0) >= 0;
    }
    case 0x8506: return OBJ_FLAGS(object) & 0x8000 || OBJ_SPEED_Y(object) & 0x8000;
    case 0x8513: return OBJ_SPEED_Y(object) & 0x8000;
    case 0xE652:                                                        /* the same and ... */
        if (!(OBJ_SPEED_Y(object) & 0x8000)) return false;
        if (OBJ_OWN4(object) == 0) { OBJ_CONTACT(object) = 7; OBJ_PROOF(object) = 2; }
        /* fall through */
    case 0x851B: return gap <= 0 && gap >= -71;                         /* close above or in the ground */
    case 0x852C: cpu.c = (OBJ_GROUND_SHAPE(object) & 7) >= W16(0x00F3); return (s16)((OBJ_GROUND_SHAPE(object) & 7) - W16(0x00F3)) < 0 && gap >= 0;
    case 0x8541: cpu.c = W16((u16)(0x16BD + kong())) >= OBJ_Y(object); return (s16)(W16((u16)(0x16BD + kong())) - OBJ_Y(object)) >= 0;
    case 0x8550: {                                                      /* high byte: how often, again from the low byte */
        u16 count = OBJ_OWN6(object) - 0x0100;
        bool over = count & 0x8000;
        if (over) count = (count & 0xFF) * 0x0101;
        OBJ_OWN6(object) = count;
        cpu.c = !over;
        return over;
    }
    case 0xE902:
        if (!(OBJ_TOUCHES(object) & 1)) return false;
        OBJ_SPEED_Y(object) = 0x0200;
        effect_voice_5(0x58);
        return true;
    case 0xE91B:
        if (!(OBJ_TOUCHES(object) & 1)) return false;
        OBJ_WANTED_X(object) = 0;
        OBJ_STATE(object) = 4;
        effect_voice_5(0x58);
        return true;
    case 0xEA95: cpu.c = OBJ_STAGE(object) >= 3; return OBJ_STAGE(object) == 3 && (s16)(OBJ_OWN1(object) - 1) >= 0;
    case 0xEAB0: return !(OBJ_OWN1(object) & 0x8000);
    case 0xEAFB:
        if (OBJ_SPEED_Y(object) & 0x8000) return false;
        OBJ_SPEED_Y(object) = 0x047F;
        effect_voice_5(0x58);
        return true;
    case 0xEB10:
        if (OBJ_SPEED_Y(object) & 0x8000) return false;
        effect_voice_5(0x58);
        OBJ_SPEED_Y(object) = 0x0301;
        return true;
    case 0xEB25:
        if (OBJ_SPEED_X(object) | OBJ_SPEED_Y(object)) return false;
        OBJ_STATE(object) = 4;
        return true;
    }
    ASSUME(!"a condition that no script names");
    return false;
}

/* Commands $85-$8C: the picture of who rides or carries, together with the other's picture and place (OBJ_OWN2 / OWN3: the distance) */
static void set_offset(u16 other, u16 place) { ASSUME(A_SLOT(other)); OBJ_OWN2(other) = script16(place); OBJ_OWN3(other) = script16(place + 2); }

/* From this step on, until one lasts. A step: how long (1-$7F frames), picture (2 bytes); or a command from $80 on. */
static void run_steps(u16 place)
{
    u16 object = CurObject;
    cpu.db = 0xBE;
    for (;;) {
        u16 op = script8(place), other = 0, size = 3;
        if (op >= 0x80) switch (op) {
        case 0x80: case 0x91:                           /* from the start */
            place = OBJ_ANIM_PLACE(object) = animation_script(OBJ_ANIM_NUMBER(object));
            continue;
        case 0x81:                                      /* call; when that has begun another animation, this one is over */
            W16(0x7A) = script16(place + 1);
            W16(0x7C) = script16(place + 3);            /* the high byte is of the next step */
            place += 4;
            AnimReturn = OBJ_ANIM_PLACE(object) = place;
            call_step(script8(place - 1) << 16 | W16(0x7A), place);
            object = CurObject;
            cpu.x = object;
            cpu.a = cpu.y = OBJ_ANIM_PLACE(object);
            cpu.c = cpu.y >= AnimReturn;
            if (cpu.y != AnimReturn) return;
            continue;
        case 0x82:
            place = script16(place + 1);
            continue;
        case 0x83:                                      /* wait: the same command again in the next frame */
            OBJ_ANIM_PLACE(object) = place;
            W16(0x7A) = script16(place + 1);
            if (step_may_go_on(script16(place + 1))) { place += 3; continue; }
            OBJ_ANIM_TIME(object) = 0;
            do_each_frame();
            return;
        case 0x84:                                      /* call that in each frame; bank 0: nothing */
            OBJ_EACH_FRAME(object) = script16(place + 1);
            OBJ_EACH_FRAME_BANK(object) = script8(place + 3);
            place += 4;
            continue;
        case 0x88: set_offset(Ridden, place + 1);  place += 5; continue;
        case 0x8C: set_offset(Carried, place + 1); place += 5; continue;
        case 0x8D: if (OBJ_OWN1(object)) set_offset(OBJ_OWN1(object), place + 1); place += 5; continue;
        case 0x8E: effect_voice_4(script8(place + 1)); place += 2; continue;
        case 0x8F: effect_voice_5(script8(place + 1)); place += 2; continue;
        case 0x90: effect_voice_6(script8(place + 1)); place += 2; continue;
        case 0x85: case 0x86: case 0x87: other = Ridden;  break;
        case 0x89: case 0x8A: case 0x8B: other = Carried; break;
        default: ASSUME(!"no such command");
        }
        u16 time = op, picture = place + 1;
        if (op >= 0x80) {
            u16 kind = (op - 0x85) & 3;                 /* 0: both pictures; 1: and the offset; 2: only the offset */
            time = script8(place + 1);
            picture = place + 2;
            size = kind == 0 ? 6 : kind == 1 ? 10 : 8;
            OBJ_ANIM_TIME(object) += time << 8;
            if (!(OBJ_ANIM_TIME(object) & 0x8000)) {
                OBJ_PICTURE(object) = script16(picture);
                ASSUME(A_SLOT(other));
                if (kind != 2) OBJ_PICTURE(other) = script16(place + 4);
                if (kind != 0) set_offset(other, place + size - 4);
                if (kind != 2) OBJ_ANIM_SPEED(other) = 0;        /* the other's own animation stands still */
            }
            cpu.c = 0;
        } else {
            cpu.c = OBJ_ANIM_TIME(object) + (time << 8) > 0xFFFF;
            OBJ_ANIM_TIME(object) += time << 8;
            if (!(OBJ_ANIM_TIME(object) & 0x8000)) OBJ_PICTURE(object) = script16(picture);
        }
        place += size;
        if (OBJ_ANIM_TIME(object) & 0x8000) continue;            /* already over */
        OBJ_ANIM_PLACE(object) = place;
        cpu.y = place;
        do_each_frame();
        return;
    }
}

/* $BE80AF */
void start_animation(u16 number)
{
    u16 object = CurObject;
    ASSUME(A_SLOT(object));
    OBJ_ANIM_NUMBER(object) = number;
    OBJ_ANIM_SPEED(object) = NORMAL_SPEED;
    OBJ_ANIM_TIME(object) = 0;
    OBJ_EACH_FRAME_BANK(object) = 0;
    OBJ_ANIM_PLACE(object) = animation_script(number);
    run_steps(OBJ_ANIM_PLACE(object));
}
NATIVE(0xBE80AF, start_animation, RTL, X | C) { start_animation(cpu.a); }

/* $BE80E1: one frame further */
void step_animation(void)
{
    u16 object = CurObject;
    ASSUME(A_SLOT(object) && in_scripts(OBJ_ANIM_PLACE(object)));
    cpu.c = OBJ_ANIM_TIME(object) >= OBJ_ANIM_SPEED(object);
    OBJ_ANIM_TIME(object) -= OBJ_ANIM_SPEED(object);
    if ((s16)OBJ_ANIM_TIME(object) > 0) do_each_frame();
    else run_steps(OBJ_ANIM_PLACE(object));
}
NATIVE(0xBE80E1, step_animation, RTL, X | C) { step_animation(); }

/* $BE80D2: whatever the animation does to the state is undone */
void step_animation_keep_state(void)
{
    u16 object = CurObject, state = OBJ_STATE(object);
    step_animation();
    OBJ_STATE(cpu.x) = state;                           /* X as the animation leaves it: the object, as long as no routine of its script changes it */
}
NATIVE(0xBE80D2, step_animation_keep_state, RTL, X | C) { step_animation_keep_state(); }

static void start_animation_of(u16 object, u16 number)
{
    u16 current = CurObject;
    CurObject = object;
    start_animation(number);
    CurObject = current;
}

/* $BE802F */
void start_animation_of_new(u16 number)
{
    u16 object = NewObject;
    start_animation_of(object, number);
    NewObject = object;
}
NATIVE(0xBE802F, start_animation_of_new, RTL, C) { start_animation_of_new(cpu.a); }

/* $BE8044, $BE8086: types that follow each other have animations that do so, too: the number is for the first type */
void start_animation_from_type_22(u16 number) { W16(0x7A) = number; start_animation(number + OBJ_TYPE(CurObject) - 0x22); }
NATIVE(0xBE8044, start_animation_from_type_22, RTL, C) { start_animation_from_type_22(cpu.a); }
void start_animation_of_animal(u16 number) { start_animation(number + OBJ_TYPE(CurObject) - FIRST_ANIMAL); }
NATIVE(0xBE8086, start_animation_of_animal, RTL, C) { start_animation_of_animal(cpu.a); }

/* $BE80A4: the number is for the first Kong */
void start_animation_of_kong(u16 number)
{
    KongAnimation = number;
    start_animation(CurKong ? number + SECOND_KONG : number);
}
NATIVE(0xBE80A4, start_animation_of_kong, RTL, X | C) { start_animation_of_kong(cpu.a); }

/* $BE8092: the Kong on an animal; the number is for the first animal */
void start_rider_animation(u16 number)
{
    ASSUME(A_SLOT(Ridden) && OBJ_TYPE(Ridden) >= FIRST_ANIMAL && OBJ_TYPE(Ridden) < FIRST_ANIMAL + 4);        /* the scripts make them with 4 animations each, one after the other */
    W16(0x7A) = number;
    start_animation_of_kong(OBJ_TYPE(Ridden) - FIRST_ANIMAL + number);
}
NATIVE(0xBE8092, start_rider_animation, RTL, X | C) { start_rider_animation(cpu.a); }

/* $BE8054: the animal under the Kong, unless it is already playing that */
void start_ridden_animation(u16 number)
{
    u16 animal = Ridden;
    ASSUME(A_SLOT(animal));
    if (CurKong) number += SECOND_KONG;
    W16(0x7A) = number;
    if (OBJ_ANIM_NUMBER(animal) != number) { start_animation_of(animal, number); return; }
    if (OBJ_ANIM_SPEED(animal) == 0) OBJ_ANIM_SPEED(animal) = NORMAL_SPEED;
    cpu.c = 1;
}
NATIVE(0xBE8054, start_ridden_animation, RTL, C) { start_ridden_animation(cpu.a); }

/* ---- the simple one: only pictures and "go to", but forwards and backwards ------------------------------------- */
static void show_step(u16 place, u16 next)
{
    OBJ_PICTURE(CurObject) = script16(place + 1);
    OBJ_ANIM_PLACE(CurObject) = next;
}
static void run_simple_steps(u16 place, int step)
{
    cpu.db = 0xBE;
    for (;;) {
        u16 time = script8(place);
        if (time >= 0x80) { place = script16(place + 1); continue; }
        OBJ_ANIM_TIME(CurObject) += time << 8;
        if (!(OBJ_ANIM_TIME(CurObject) & 0x8000)) { show_step(place, place + step); return; }
        place += step;
    }
}

/* $BE83F1 */
void start_simple_animation(u16 number)
{
    u16 object = CurObject;
    ASSUME(A_SLOT(object));
    OBJ_ANIM_NUMBER(object) = number;
    OBJ_ANIM_SPEED(object) = NORMAL_SPEED;
    OBJ_ANIM_TIME(object) = 0;
    OBJ_EACH_FRAME_BANK(object) = 0;
    OBJ_ANIM_PLACE(object) = animation_script(number);
    run_simple_steps(OBJ_ANIM_PLACE(object), 3);
}
NATIVE(0xBE83F1, start_simple_animation, RTL, 0) { start_simple_animation(cpu.a); }

/* $BE8414 */
void step_simple_animation(void)
{
    u16 object = CurObject, speed = OBJ_ANIM_SPEED(object);
    ASSUME(A_SLOT(object) && in_scripts(OBJ_ANIM_PLACE(object)));
    bool back = speed & 0x8000;
    OBJ_ANIM_TIME(object) -= back ? -speed : speed;
    if ((s16)OBJ_ANIM_TIME(object) <= 0) run_simple_steps(OBJ_ANIM_PLACE(object), back ? -3 : 3);
}
NATIVE(0xBE8414, step_simple_animation, RTL, 0) { step_simple_animation(); }

/* $BE8000: 32 pictures of something that turns, by the level's clock; the second half is the same mirrored */
void turn_by_clock(void)
{
    u16 object = CurObject, step = ((FrameCounter >> 1) + OBJ_OWN6(object)) & 0x3F;
    ASSUME(A_SLOT(object));
    OBJ_OWN3(object)    = script16(0xD82D + 4 * step);
    OBJ_PICTURE(object) = script16(0xD82F + 4 * step);
    OBJ_ATTR(object) = (OBJ_ATTR(object) & ~FLIP_X) | (step & 0x20 ? FLIP_X : 0);
}
NATIVE(0xBE8000, turn_by_clock, RTL, 0) { turn_by_clock(); }

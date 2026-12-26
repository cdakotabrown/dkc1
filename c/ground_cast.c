/* The parade of the cast in level $5E, the credits, and the names that some levels show at their beginning: $81D302-$81D9F9, $81E889-$81EFFB. docs/ground.md, "The parade"
 * One object (type of $BF8364, state 0-3) is the director: it goes through a list of records and sends the others in. These walk through the picture in one of the states 4-16, animated
 * by scripts like those in bank $BE, with an interpreter of their own, and their name brightens and darkens in the middle. */
#include "ground.h"
#include "frames.h"
#include "levelrun.h"
#include "things.h"

/* ---- the name below them, sprites. (The bubbles use the same memory.) ---- */
/* NameShown ($7F36B5) is in ground.h: the last fight (enemies2) sets it. Address of the text in bank $81; the last letter has bit 7 */
#define NameLight       W16(0x136B7)    /* 0 dark ... 31 white */
#define NameLightStep   W16(0x136B9)
#define NameAttr        W16(0x136BB)    /* attributes of the letters, in the low byte once the parade runs, in the high one for the credits */
#define NameColourAt    W16(0x136BD)    /* for the vblank: which colour ... */
#define NameColour      W16(0x136BF)    /* ... and what it is */
#define NameHalfLight   W16(0x136C1)
#define PairFirst       W16(0x136C3)    /* the two objects that play a scene together */
#define PairSecond      W16(0x136C5)
#define CreditsAt       W16(0x1376B)    /* the uppermost line that is still in the picture */
#define CreditsPlace    W16(0x1376D)    /* its place on the screen: x, y << 8 */
#define CreditsEnd      W16(0x1376F)
#define Letter          W16(0x4C)
#define LetterPlace     W16(0x50)
enum { BANK = 0x810000, CREDITS = 0xF08F, CREDITS_END = 0xF405, FALSE_CREDITS = 0xEFFC /* KREDITS, before the last fight goes on */, FALSE_CREDITS_END = 0xF08E,
       ABOVE = 0xDFFD, LETTER_TILES = 0x80, LINE = 0x1800, FIRST_STEP = 2 * 13 };

static u16 length_of(u16 text) { u16 n = 0; while (!(rom8(BANK | (u16)(text + n)) & 0x80)) n++; return n + 1; }

/* $81D302: the letters' tiles: two bit planes are stored, the other two are 0 */
void begin_parade(void)
{
    enum { LETTERS = 0xE9D6DC, VRAM = 0x1A00 };
    reg16(0x2116, VRAM);
    for (u16 tile = 0; tile < 0x60; tile++) {
        for (u16 n = 0; n < 16; n += 2) reg16(0x2118, rom16(LETTERS + 16 * tile + n));
        for (u16 n = 0; n < 16; n += 2) reg16(0x2118, 0);
    }
    TILES_OWNER(FIRST_STEP) = TILES_OWNER(FIRST_STEP + 2) = TILES_OWNER(FIRST_STEP + 4) = -1;      /* the letters lie there: no object may have these */
    NameLight = NameLightStep = NameColourAt = 0;
    cpu.db = 0x81;
}
NATIVE(0x81D302, begin_parade, RTL, 0) { begin_parade(); }

/* $81D3F4: one step brighter or darker. The palette's colour is grey: the light in all three parts */
static void change_light(void)
{
    u16 light = NameLight + NameLightStep;
    if (light & 0x8000) light = 0;
    if (light >= 31) light = 31;
    NameLight = light;
    NameAttr &= ~0x0030;                        /* behind the others, but for the credits, whose attributes are in the high byte */
    W16(0x4C) = light;
    NameColour = light << 10 | light << 5 | light;
    NameHalfLight = light / 2;
}

/* $81EEEE: the credits move up by half a line of the screen a frame; a text ends with bit 7, a byte 0 behind it is an empty line more. */
static void scroll_credits(void)
{
    enum { UPPER_LIMIT = 0xE800, ONE = 0x100, BESIDE = 0x17FD /* to the next line, 3 pixels to the left of the middle */ };
    ASSUME(OamPos >= OAM_BUFFER && OamPos <= 0x400 && OamPos % 4 == 0);
    ASSUME(CreditsAt >= FALSE_CREDITS && CreditsAt <= CREDITS_END);
    W16(0x4E) = BANK >> 16;
    u16 at = W16(0x4C) = CreditsAt;
    if (at == CreditsEnd) { NameShown = 0; return; }
    if (FrameCount & 1) {
        bool gone = CreditsPlace < ONE;
        CreditsPlace -= ONE;
        if (gone) {                             /* the uppermost line has left the picture */
            at += length_of(at);
            if (rom8(BANK | at) == 0) { at++; CreditsPlace += LINE; }
            CreditsPlace += LINE;
            W16(0x4C) = CreditsAt = at;
            if (at == CreditsEnd) return;
        }
    }
    LetterPlace = CreditsPlace;
    for (;;) {
        u16 letters = length_of(at), sprite = OamPos;
        LetterPlace += (letters - 1) * 4 ^ 0x7F;
        for (u16 n = 0; n < letters; n++, LetterPlace += 8) {
            u8 letter = rom8(BANK | (u16)(at + n)) & 0x7F;
            if (letter == ' ') continue;
            W16(sprite + 2) = letter + NameAttr;
            W16(sprite) = LetterPlace - 0x800;
            sprite += 4;
        }
        OamPos = sprite;
        u16 next = (LetterPlace & 0xFF00) + BESIDE;
        if (next >= UPPER_LIMIT) return;
        LetterPlace = next;
        if (rom8(BANK | (u16)(at + letters)) == 0) {
            letters++;
            if (rom8(BANK | (u16)(at + letters)) == 0) return;
            if ((u16)(next + LINE) >= UPPER_LIMIT) return;
            LetterPlace = next + LINE;
        }
        at = W16(0x4C) = at + letters;
    }
}

NATIVE(0x81EEEE, scroll_credits, RTL, 0) { scroll_credits(); }      /* entered by jumps only ($81D398, $81EEC6, $81EEEB); it keeps the caller's data bank */

/* $81D3B7: one line in the middle of the picture. The bytes for a space are written, too; the next letter overwrites them */
static void show_line(u16 text)
{
    enum { Y_PLACE = 0xC8 };
    u16 letters = length_of(text), sprite = OamPos;
    ASSUME(sprite >= OAM_BUFFER && sprite <= 0x400 && sprite % 4 == 0);
    Letter = 0x80 - 4 * letters;
    W16(0x4E) = Y_PLACE;
    for (u16 n = 0; n < letters; n++) {
        u8 letter = rom8(BANK | (u16)(text + n));
        W8(sprite) = W8(0x4C);
        W8(sprite + 1) = Y_PLACE;
        W8(sprite + 3) = NameAttr;
        if (letter != ' ') { W8(sprite + 2) = (letter & 0x7F) + LETTER_TILES; sprite += 4; }
        if (n + 1 < letters) W8(0x4C) += 8;
    }
    OamPos = sprite;
}

/* $81D30C: once per frame */
void show_cast_name(void)
{
    cpu.db = 0x81;
    change_light();
    if (NameLight == 0 || NameShown == 0) return;
    ASSUME((NameShown >= 0xDFD4 && NameShown <= 0xE19F) || NameShown == CREDITS);       /* the names of the 67 records at $81D9FA; $81D5BD */
    W16(0x7A) = NameShown;
    if (NameShown == CREDITS) scroll_credits(); else show_line(NameShown);
}
NATIVE(0x81D30C, show_cast_name, RTL, 0) { show_cast_name(); }

/* $81D311: the same for the false credits of the last fight. NameShown: 1 begin, 2 they run, 0 over */
void show_false_credits(void)
{
    cpu.db = 0x81;
    if (NameShown == 0) return;
    if (NameShown == 1) {
        NameShown = 2;
        CreditsAt = FALSE_CREDITS;
        CreditsPlace = ABOVE;
        CreditsEnd = FALSE_CREDITS_END;
        NameAttr = 0x3380;
    }
    scroll_credits();
}
NATIVE(0x81D311, show_false_credits, RTL, 0) { show_false_credits(); }

/* ---- the scripts: as in bank $BE (docs/objects.md), but named by their address and with fewer commands ---- */
#define AnimReturn      W16(0x008A)
static bool is_script(u16 place) { return place >= 0xE1BC && place <= 0xEEA6; }         /* where the scripts of the 67 records and of the scenes lie */
static u8  script8(u16 at)  { return rom8(BANK | at); }
static u16 script16(u16 at) { return script8(at) | script8(at + 1) << 8; }
enum { SCENE_LEAVE = 0xE1BC, SCENE_BACK = 0xE1FA, SCENE_WAIT = 0xEBCA, SCENE_ANSWER = 0xEDB9 };

/* what scripts call */
static void walk_off(void)                      /* $81E889: to where it looks */
{
    start_cast_script(SCENE_LEAVE);
    OBJ_SPEED_X(CurObject) = OBJ_ATTR(CurObject) & FLIP_X ? -0x200 : 0x200;
}
static void go_off_left(void)       { OBJ_SPEED_X(CurObject) = -0x200; start_cast_script(SCENE_LEAVE); }        /* $81EACD */
static void go_off_right(void)      { OBJ_SPEED_X(CurObject) = 0x200; start_cast_script(SCENE_LEAVE); }         /* $81EDAC */
static void go_off_right_too(void)  { OBJ_SPEED_X(CurObject) = 0x200; start_cast_script(SCENE_BACK); }          /* $81EEB2 */
static void wait_in_scene(void)   { start_cast_script(SCENE_WAIT); }                                            /* $81EBC3 */
static void second_one_answers(void) { NewObject = PairSecond; start_script_of_new(SCENE_ANSWER); }            /* $81ED9F */
static void look_back(void)      { OBJ_ATTR(CurObject) ^= FLIP_X; }                                           /* $81EEA8 */
NATIVE(0x81E889, walk_off, RTL, 0) { ASSUME(A_SLOT(CurObject)); walk_off(); }
NATIVE(0x81EACD, go_off_left, RTL, 0) { ASSUME(A_SLOT(CurObject) && cpu.x == CurObject); go_off_left(); }           /* the interpreter has X so */
NATIVE(0x81EDAC, go_off_right, RTL, 0) { ASSUME(A_SLOT(CurObject) && cpu.x == CurObject); go_off_right(); }
NATIVE(0x81EBC3, wait_in_scene, RTL, 0) { ASSUME(A_SLOT(CurObject)); wait_in_scene(); }
NATIVE(0x81ED9F, second_one_answers, RTL, 0) { ASSUME(A_SLOT(PairSecond) && A_SLOT(CurObject)); second_one_answers(); }
NATIVE(0x81EEA8, look_back, RTL, 0) { ASSUME(A_SLOT(CurObject) && cpu.x == CurObject); look_back(); }

static void call_from_script(u32 routine)
{
    switch (routine) {
    case 0x81E889: walk_off(); return;
    case 0x81EACD: go_off_left(); return;
    case 0x81EDAC: go_off_right(); return;
    case 0x81EEB2: go_off_right_too(); return;
    case 0x81EBC3: wait_in_scene(); return;
    case 0x81ED9F: second_one_answers(); return;
    case 0x81EEA8: look_back(); return;
    }
    ASSUME(!"a routine that no script of the parade names");
}

/* $81D937: the routine for each frame that the objects' animations have, too. Nothing in the parade sets one: $81D8CB clears the bank, these scripts have no command for it, and the states 4-16
 * call nothing that writes the two fields (see the comment in run_steps). The original jumps there with the step's registers and that routine's `rtl` ends the step. */
static bool each_frame(u16 object)
{
    if (!OBJ_EACH_FRAME_BANK(object)) return false;
    W16(0x7C) = OBJ_EACH_FRAME_BANK(object);
    W16(0x7A) = OBJ_EACH_FRAME(object);
    lda(W16(0x7A)); cpu.x = object;                                /* carry and overflow are those of the step's last sum, set by the callers */
    original((u32)W8(0x7C) << 16 | W16(0x7A), RTL);                /* jml [$007A] */
    return true;
}

/* $81D8F9: from this step on, until one lasts. A step: how long (1-$7F frames), picture (2 bytes); or a command from $80 on. `op` is the first one (the table's entries $81D981 and $81D992 are entered
 * with theirs). True: a routine that the script or the object names has ended the step, and the registers are what it left. */
static bool run_steps_with(u16 place, u8 op)
{
    u16 object = CurObject;
    for (;; op = script8(place)) {
        ASSUME(is_script(place));                       /* every way through the scripts stays in them: walked from all their starts, all commands $82 and $88 followed */
        switch (op) {
        case 0x80: case 0x89:                           /* from the start */
            /* An object of the parade has the start of one of these scripts there. $81D8CF writes it, from the table of records or a constant. The other writers of the field ($80CF5C, and in
             * the banks $B6, $BC and $BE) are not reached from the states 4-16: these call this interpreter, movement $6D, the light and the end of an object, nothing else. (One, $B6EABE,
             * writes for the owner of the object that runs; it belongs to another type, by the table at $B6E821.) What the model's script does in make_large() or make_touchable() comes before
             * $81D8BA, which writes the field anew. */
            ASSUME(is_script(OBJ_ANIM_NUMBER(object)));
            place = OBJ_ANIM_PLACE(object) = OBJ_ANIM_NUMBER(object);
            continue;
        case 0x81:                                      /* call; when that has begun another script, this one is over */
            W16(0x7A) = script16(place + 1);
            W16(0x7C) = script16(place + 3);            /* the high byte is of the next step */
            place += 4;
            AnimReturn = OBJ_ANIM_PLACE(object) = place;
            call_from_script((u32)script8(place - 1) << 16 | W16(0x7A));
            if (OBJ_ANIM_PLACE(object) != AnimReturn) return false;
            continue;
        case 0x82: place = script16(place + 1); continue;
        case 0x83:                                      /* $81D981, wait: the script stays at this command, and a routine of this bank decides in each frame. No script has it. */
            OBJ_ANIM_PLACE(object) = place;
            W16(0x7A) = script16(place + 1);
            cpu.a = W16(0x7A); cpu.x = object; cpu.y = place + 3;
            original(BANK | W16(0x7A), RTL);            /* jmp ($007A): its `rtl` ends the step; to go on it would jump to $81D8F9 with Y, which then is the original's to finish */
            return true;
        case 0x84: effect_voice_4(script8(place + 1)); place += 2; continue;                                /* $81D992; no script has it */
        case 0x85: effect_voice_5(script8(place + 1)); place += 2; continue;
        case 0x86: effect_voice_6(script8(place + 1)); place += 2; continue;
        case 0x87: OBJ_OWN6(object) = script8(place + 1); place += 2; continue;                             /* a counter ... */
        case 0x88: place = --OBJ_OWN6(object) ? script16(place + 1) : place + 3; continue;                 /* ... and back until it is 0 */
        }
        ASSUME(op < 0x80);                              /* $8A-$FF would jump through what lies behind the table of ten commands */
        cpu.c = 0;
        OBJ_ANIM_TIME(object) = adc(OBJ_ANIM_TIME(object), op << 8);
        place += 3;
        if (OBJ_ANIM_TIME(object) & 0x8000) continue;   /* already over */
        OBJ_PICTURE(object) = script16(place - 2);
        OBJ_ANIM_PLACE(object) = place;
        cpu.y = place;
        return each_frame(object);
    }
}
static bool run_steps(u16 place) { ASSUME(is_script(place)); return run_steps_with(place, script8(place)); }
/* the two commands that no script has, as the table $81D9E6 enters them: Y = the command's place */
NATIVE(0x81D981, cast_command_wait, RTL, X) { ASSUME(A_SLOT(CurObject)); if (!run_steps_with(cpu.y, 0x83)) cpu.x = CurObject; }
NATIVE(0x81D992, cast_command_voice_4, RTL, X) { ASSUME(A_SLOT(CurObject)); if (!run_steps_with(cpu.y, 0x84)) cpu.x = CurObject; }

/* $81D8CB */
bool start_cast_script(u16 script)
{
    u16 object = CurObject;
    cpu.db = 0x81;
    OBJ_ANIM_NUMBER(object) = script;
    OBJ_ANIM_PLACE(object) = script;
    OBJ_ANIM_SPEED(object) = 0x100;
    OBJ_ANIM_TIME(object) = 0;
    OBJ_EACH_FRAME_BANK(object) = 0;
    return run_steps(script);
}
NATIVE(0x81D8CB, start_cast_script, RTL, X) { ASSUME(A_SLOT(CurObject) && is_script(cpu.a)); if (!start_cast_script(cpu.a)) cpu.x = CurObject; }

/* $81D8BA: for NewObject */
void start_script_of_new(u16 script)
{
    u16 self = CurObject;
    CurObject = NewObject;
    start_cast_script(script);
    CurObject = self;
}
NATIVE(0x81D8BA, start_script_of_new, RTL, 0) { ASSUME(A_SLOT(NewObject) && is_script(cpu.a)); start_script_of_new(cpu.a); }

/* $81D8E4: one frame further. True: as run_steps_with() */
bool step_cast_script(void)
{
    u16 object = CurObject;
    cpu.c = 1;
    OBJ_ANIM_TIME(object) = sbc(OBJ_ANIM_TIME(object), OBJ_ANIM_SPEED(object));
    if ((s16)OBJ_ANIM_TIME(object) > 0) return each_frame(object);
    cpu.db = 0x81;
    ASSUME(is_script(OBJ_ANIM_PLACE(object)));
    return run_steps(OBJ_ANIM_PLACE(object));
}
NATIVE(0x81D8E4, step_cast_script, RTL, X) { ASSUME(A_SLOT(CurObject)); if (!step_cast_script()) cpu.x = CurObject; }

/* ---- the director: states 0-3 ---- */
#define Record          W16(0xBE)
#define SELF            CurObject
#define record16(n)     rom16(BANK | (u16)(Record + (n)))
enum { RECORDS = 0xD9FA, RECORD_SIZE = 18, /* words: */ WAIT = 0, STATE = 2, X_FROM = 4, Y_FROM = 6, SPEED = 8, LAYER = 10, PALETTE = 12, SCRIPT = 14, NAME = 16 };
/* Each state is entered by the jump at $81D44C, which has just put CurObject into Y */
#define THE_CAST        ASSUME(cpu.y == CurObject && CurObject % 2 == 0 && CurObject < 2 * OBJECT_COUNT); cpu.db = 0x81

static void director_begins(void)               /* $81D471 */
{
    enum { NAME_PALETTE = 0x849B };
    NameShown = NameLight = NameLightStep = 0;
    OBJ_STATE(2) = OBJ_STATE(4) = 0x0C;         /* the Kongs are not there */
    OBJ_PICTURE(2) = OBJ_PICTURE(4) = 0;
    OBJ_ANIM_PLACE(SELF) = RECORDS;
    OBJ_OWN1(SELF) = 0;
    OBJ_STATE(SELF)++;
    W16(0x8C) = NAME_PALETTE;
    u16 attr = use_palette(NAME_PALETTE) | 0x0100;
    attr = attr << 8 | attr >> 8;
    NameAttr = attr;
    NameColourAt = (attr & 0x000E) << 3 | 0x0081;
    for (u16 lot = 0; lot <= FIRST_STEP - 2; lot += 2) TILES_OWNER(lot) = 0;
    TILES_OWNER(FIRST_STEP) = TILES_OWNER(FIRST_STEP + 2) = TILES_OWNER(FIRST_STEP + 4) = -2;
}
NATIVE(0x81D471, director_begins, RTL, 0) { THE_CAST; director_begins(); }

/* $81D4CE: when the time of the next record has come, somebody goes in.
 * Slip of the original: nobody looks whether an object was free. */
static void send_in(void)
{
    enum { CAST_MEMBER = 0xFDFD, LEFT = 0xC8, GROUND = 0x13C };
    Record = OBJ_ANIM_PLACE(SELF);
    ASSUME(Record >= RECORDS && Record <= RECORDS + 67 * RECORD_SIZE && (Record - RECORDS) % RECORD_SIZE == 0);
    if (record16(WAIT) & 0x8000) {              /* the end: so many frames, then the credits */
        OBJ_STATE(SELF) = 2;
        OBJ_OWN1(SELF) = record16(2);
        return;
    }
    if (record16(WAIT) != OBJ_OWN1(SELF)) { OBJ_OWN1(SELF)++; return; }
    if (record16(NAME)) make_large(CAST_MEMBER); else make_touchable(CAST_MEMBER);
    cpu.db = 0x81;
    u16 o = NewObject;
    ASSUME(o != 0);
    OBJ_STATE(o) = record16(STATE);
    OBJ_STAGE(o) = OBJ_STEP(o) = 0;
    OBJ_X(o) = LEFT + record16(X_FROM);
    OBJ_Y(o) = GROUND + record16(Y_FROM);
    OBJ_SPEED_X(o) = record16(SPEED);
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~FLIP_X) | (record16(SPEED) >> 1 & FLIP_X);
    OBJ_LAYER(o) = W16(0x0A7D + o) = record16(LAYER);
    W16(0x8C) = record16(PALETTE);
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~0x0E00) | (use_palette(record16(PALETTE)) & 0x0E00) | 0x3000;
    start_script_of_new(record16(SCRIPT));
    if (record16(NAME)) {
        W16(0xC0) = record16(NAME);
        NameShown = rom16(BANK | W16(0xC0));
        NameLight = NameLightStep = 0;
    }
    OBJ_ANIM_PLACE(SELF) = Record + RECORD_SIZE;
    OBJ_OWN1(SELF) = 0;
}
NATIVE(0x81D4CE, send_in, RTL, 0) { THE_CAST; send_in(); }

static void wait_for_credits(void)              /* $81D5AD */
{
    if (!(--OBJ_OWN1(SELF) & 0x8000)) return;
    OBJ_STATE(SELF)++;
    CreditsAt = NameShown = CREDITS;
    CreditsPlace = ABOVE;
    CreditsEnd = CREDITS_END;
    NameLightStep = 1;
    NameLight = 63;                             /* 31 from the next frame on */
    NameAttr = (u16)(NameAttr << 8 | NameAttr >> 8) | 0x3080;
}
NATIVE(0x81D5AD, wait_for_credits, RTL, 0) { THE_CAST; wait_for_credits(); }
static void wait_for_end_of_credits(void)       /* $81D5EA */
{
    if (NameShown) return;
    LevelOnMap = LevelNumber = W16(0x0565) = 0;
    W16(0x0563) = 0x16;                         /* LevelOnWay */
    lda(0x16); leave_to(0xB8974B);
}
NATIVE(0x81D5EA, wait_for_end_of_credits, RTL_OR_JMP, 0) { THE_CAST; wait_for_end_of_credits(); }

/* ---- the others ---- */
enum { WALK = 0x6D /* movement, $BFF1E9 */, OUT_LEFT = 0xC8, NAME_ON = 0x120, NAME_OFF = 0x1E0, OUT_RIGHT = 0x238 };

static void brighter(void) { NameLightStep = 1; }                                                  /* $81D877, carry clear */
static void darker(void)   { NameLightStep = -1; NameAttr &= ~0x0030; }                            /* ... set */
static void light_name(bool off) { if (off) darker(); else brighter(); }

/* $81D894: all its tiles: the lots of an object lie side by side */
static void leaves(void)
{
    u16 lot = (OBJ_ATTR(SELF) & 0x01E0) >> 4, owner = TILES_OWNER(lot);
    do { TILES_OWNER(lot) = 0; lot += 2; ASSUME(lot <= 0x20 || owner); } while (TILES_OWNER(lot) == owner);
    release_palette(OBJ_ATTR(SELF));
    clear_slot();
}
static void walk(void)                          /* $81D680 */
{
    step_cast_script();
    OBJ_STAGE(SELF) = WALK;
    move_by_number(WALK);
}
static void look_right_way(void) { OBJ_ATTR(SELF) = (OBJ_ATTR(SELF) & ~FLIP_X) | (OBJ_SPEED_X(SELF) >> 1 & FLIP_X); }       /* $81D864 */
static bool still_outside(void) { return OBJ_X(SELF) & 0x8000; }

static void cross_to_left(void)                 /* state 4, $81D605 */
{
    walk();
    OBJ_ATTR(SELF) |= FLIP_X;
    if (OBJ_X(SELF) < 0xE0) leaves(); else light_name(OBJ_X(SELF) <= NAME_ON);
}
static void cross(void)                         /* state 5, $81D623 */
{
    walk();
    u16 x = OBJ_X(SELF);
    if (still_outside()) return;
    if (x >= OUT_RIGHT) leaves(); else if (x >= NAME_ON) light_name(x >= NAME_OFF);
}
static void cross_as_first(void)                /* state 6, $81D63C: several with one name: the first one lights it ... */
{
    walk();
    u16 x = OBJ_X(SELF);
    if (still_outside()) return;
    if (x >= OUT_RIGHT) leaves(); else if (x >= NAME_ON && x < NAME_OFF) brighter();
}
static void cross_without_name(void)            /* state 7, $81D657 */
{
    walk();
    if (!still_outside() && OBJ_X(SELF) >= OUT_RIGHT) leaves();
}
static void cross_as_last(void)                 /* state 8, $81D665: ... and the last one puts it out */
{
    walk();
    u16 x = OBJ_X(SELF);
    if (still_outside()) return;
    if (x >= OUT_RIGHT) leaves(); else if (x >= NAME_OFF) darker();
}
NATIVE(0x81D605, cross_to_left, RTL, 0) { THE_CAST; cross_to_left(); }
NATIVE(0x81D623, cross, RTL, 0) { THE_CAST; cross(); }
NATIVE(0x81D63C, cross_as_first, RTL, 0) { THE_CAST; cross_as_first(); }
NATIVE(0x81D657, cross_without_name, RTL, 0) { THE_CAST; cross_without_name(); }
NATIVE(0x81D665, cross_as_last, RTL, 0) { THE_CAST; cross_as_last(); }

static void come_and_stop(void)                 /* state 11, $81D692: in from the left, looks back, stands ... */
{
    walk();
    OBJ_ATTR(SELF) |= FLIP_X;
    if (still_outside() || OBJ_X(SELF) < 0xE8) return;
    brighter();
    if (OBJ_X(SELF) < 0x118) return;
    OBJ_OWN5(SELF) = OBJ_SPEED_X(SELF);
    OBJ_SPEED_X(SELF) = 0;
    OBJ_OWN4(SELF) = 60;
    OBJ_STATE(SELF)++;
}
static void stand_and_go_back(void)             /* state 12, $81D6C7: ... and goes back */
{
    walk();
    if (!(--OBJ_OWN4(SELF) & 0x8000)) { light_name(OBJ_OWN4(SELF) <= 30); return; }
    OBJ_SPEED_X(SELF) = -OBJ_OWN5(SELF);
    if (OBJ_X(SELF) < OUT_LEFT) leaves();
}
NATIVE(0x81D692, come_and_stop, RTL, 0) { THE_CAST; come_and_stop(); }
NATIVE(0x81D6C7, stand_and_go_back, RTL, 0) { THE_CAST; stand_and_go_back(); }

/* states 13-16, $81D6EC-$81D727: 4, 6, 7, 8 with a faster animation */
static void faster(u16 speed, u16 state) { OBJ_ANIM_SPEED(SELF) = speed; OBJ_STATE(SELF) = state; }
static void run_to_left(void)       { faster(0x180, 4); cross_to_left(); }
static void run_as_first(void)      { faster(0x1C0, 6); cross_as_first(); }
static void run_without_name(void)  { faster(0x180, 7); cross_without_name(); }
static void run_as_last(void)       { faster(0x180, 8); cross_as_last(); }
NATIVE(0x81D6EC, run_to_left, RTL, 0) { THE_CAST; run_to_left(); }
NATIVE(0x81D6FB, run_as_first, RTL, 0) { THE_CAST; run_as_first(); }
NATIVE(0x81D70A, run_without_name, RTL, 0) { THE_CAST; run_without_name(); }
NATIVE(0x81D719, run_as_last, RTL, 0) { THE_CAST; run_as_last(); }

/* ---- the scene of the two Kongs, states 9 and 10 ---- */
static void act(void) { move_by_number(OBJ_STAGE(SELF)); step_cast_script(); }          /* first the movement, then the picture */
static void next_scene(u16 script)
{
    OBJ_SPEED_X(SELF) = 0;
    OBJ_STEP(SELF)++;
    start_cast_script(script);
}
static void first_of_pair(void)                 /* $81D728 */
{
    switch (OBJ_STEP(SELF)) {
    case 0:                                     /* $81D73A */
        PairFirst = SELF;
        walk();
        if (OBJ_X(SELF) >= 0x1C0) next_scene(0xE834);
        else if (OBJ_X(SELF) >= NAME_ON) brighter();
        break;
    case 1:                                     /* $81D76E */
        act();
        if (OBJ_X(SELF) < 0x180) next_scene(0xE89F);
        darker();
        break;
    case 2:                                     /* $81D796 */
        act();
        if (OBJ_X(SELF) < 0x120) next_scene(0xE834);
        break;
    case 3:                                     /* $81D7BA */
        act();
        if (OBJ_X(SELF) < 0x174) break;
        next_scene(0xEC72);
        ASSUME(A_SLOT(PairFirst) && A_SLOT(PairSecond));
        u16 layer = OBJ_LAYER(PairFirst);       /* the other one in front */
        OBJ_LAYER(PairFirst) = OBJ_LAYER(PairSecond);
        OBJ_LAYER(PairSecond) = layer;
        break;
    case 4:                                     /* $81D7F6 */
        act();
        if (OBJ_X(SELF) >= 0x220) leaves();
        break;
    default: ASSUME(!"five steps");
    }
}
static void second_of_pair(void)                /* $81D810 */
{
    ASSUME(OBJ_STEP(SELF) <= 1);
    if (OBJ_STEP(SELF) == 0) {                  /* $81D81C */
        PairSecond = SELF;
        look_right_way();
        walk();
        if (OBJ_X(SELF) < 0x1A0) next_scene(0xEADB);
    } else {                                    /* $81D84A */
        act();
        if (OBJ_X(SELF) >= 0x220) leaves();
    }
}
NATIVE(0x81D728, first_of_pair, RTL, 0) { THE_CAST; first_of_pair(); }
NATIVE(0x81D810, second_of_pair, RTL, 0) { THE_CAST; second_of_pair(); }

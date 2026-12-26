/* The master of a room with a game or a boss: type $6C. docs/enemies2.md
 * One object without a picture sits in the room. Its state says what to set up in the first frame; then state 0 runs the game itself, by OBJ_STAGE, and
 * state 1 waits until the prize is taken and ends the room. The barrels, cards and bosses of the game are its members: their numbers stand in OBJ_OWN1 to
 * OBJ_OWN5 of the master, and its number in their OBJ_OWN1 or OBJ_OWNER. */
#include "enemies2_own.h"
#include "enemies2_bonus.h"

enum { ENEMY_24 = 0x24, TYPE_PRIZE = 0x45, NEVER_MADE = 0 };
enum { SMOKE = 0xF63B, FLASH = 0xF6C5, SIGN = 0xF6B9 };         /* scripts of bank $B5: things that are only seen */

/* ---- members ---------------------------------------------------------------------------------------------------------------------- */
static u16 here(void) { ASSUME(IS_OBJECT(CurObject)); return CurObject; }

#define MEMBER(o, n) W16(word(0xCCEA + 2 * ((n) - 1)) + (o))   /* OBJ_OWN1 ... OBJ_OWN5: a table of the six arrays' addresses */
/* $B6D26B, $B6D27E, $B6D291, $B6D2A4, $B6D2B7: false: no slot was free */
static bool make_member(u16 n, u16 script)
{
    u16 o = CurObject;
    if (!make_touchable(script)) return false;
    ASSUME(CurObject == o && IS_OBJECT(NewObject));     /* no script of bank $B5 writes to $82 or $86; an invented address of one may do so */
    MEMBER(CurObject, n) = NewObject;
    OBJ_OWN1(NewObject) = CurObject;
    return true;
}
#define MAKER(n) { here(); cpu.c = !make_member(n, cpu.y); cpu.x = CurObject; if (!cpu.c) cpu.y = NewObject; }   /* not made: Y as $B5804C leaves it, which need not be the script */
NATIVE(0xB6D26B, make_member_1, RTS, X | Y | C) MAKER(1)
NATIVE(0xB6D27E, make_member_2, RTS, X | Y | C) MAKER(2)
NATIVE(0xB6D291, make_member_3, RTS, X | Y | C) MAKER(3)
NATIVE(0xB6D2A4, make_member_4, RTS, X | Y | C) MAKER(4)
NATIVE(0xB6D2B7, make_member_5, RTS, X | Y | C) MAKER(5)

/* $B6D25D: a boss: more tiles. Without a free slot member 1 is 0, and the slot 0 gets the owner */
static void make_boss(u16 script)
{
    make_large(script);
    OBJ_OWN1(CurObject) = NewObject;
}
NATIVE(0xB6D25D, make_boss, RTS, A | X | Y) { here(); make_boss(cpu.y); cpu.a = cpu.x = CurObject; cpu.y = NewObject; }

/* $B6E7EB: what a beaten boss leaves: type $74, falls from above into the middle of the picture */
void make_reward(void)
{
    if (!make_touchable(0x9013)) return;
    OBJ_X(NewObject) = CameraX + 0x80;
    OBJ_Y(NewObject) = ScreenBottom + 0x10 - CameraY;
}
NATIVE(0xB6E7EB, make_reward, RTS, 0) { make_reward(); }

/* $B6CA79: who comes alone finds a barrel with the other Kong */
static void help_single_kong(void)
{
    if (GameFlags & GF_TWO_KONGS) return;
    make_touchable(0x9357);
    u16 kong = which_kong();
    OBJ_X(NewObject) = OBJ_X(kong) + 0x70;
    OBJ_Y(NewObject) = OBJ_Y(kong);
}
NATIVE(0xB6CA79, help_single_kong, RTS, 0) { here(); help_single_kong(); }

/* $B6CA65: a palette that is loaded although nobody here needs it */
static void let_palette_go(u16 palette)
{
    for (int place = 0xE; place >= 0; place -= 2) if (PALETTE_LOADED(place) == palette) { release_palette(place << 8); return; }
}
NATIVE(0xB6CA65, let_palette_go, RTS, 0) { let_palette_go(cpu.a); }

/* ---- the end of a game ------------------------------------------------------------------------------------------------------------- */

/* $B6CD81: a member and the prize that it shows (OBJ_OWN2) disappear; CurObject is the member then */
static void remove_with_prize(u16 member)
{
    ASSUME(IS_OBJECT(member));
    ASSUME(IS_OBJECT(OBJ_OWN2(member)));                /* the prize or partner: 0, or a slot that this file has written there */
    if (OBJ_OWN2(member)) { CurObject = OBJ_OWN2(member); remove_object(); }
    CurObject = member;
    remove_object();
}
static void remove_member(u16 member) { if (member) remove_with_prize(member); }        /* the original looks at the zero flag of its caller's `ldy` */
NATIVE(0xB6CD81, remove_member, RTS, X) { u16 x = cpu.x; if (!cpu.z) remove_with_prize(cpu.y); cpu.x = x; }
/* $B6CDDC, $B6CE31: ... with smoke */
static void smoke_member(u16 member)
{
    if (member == 0) return;
    remove_member(member);
    make_quiet(SMOKE);
}
NATIVE(0xB6CDDC, smoke_member, RTS, X) { u16 x = cpu.x; ASSUME(cpu.z == (cpu.y == 0)); smoke_member(cpu.y); cpu.x = x; }
static void smoke_alone(u16 member)
{
    ASSUME(IS_OBJECT(member));
    if (member == 0) return;
    CurObject = member;
    remove_object();
    make_quiet(SMOKE);
}
NATIVE(0xB6CE31, smoke_alone, RTS, X) { u16 x = cpu.x; ASSUME(cpu.z == (cpu.y == 0)); smoke_alone(cpu.y); cpu.x = x; }

/* $B6CDB5: nothing won */
static void game_lost(u16 o)
{
    for (int n = 4; n >= 1; n--) smoke_member(MEMBER(o, n));
    OBJ_STATE(o) = ENDS;
    OBJ_OWN1(o) = 0;                                    /* no prize: the room ends at once */
    OBJ_OWN2(o) = 0;
    CurObject = o;
}
NATIVE(0xB6CDB5, game_lost, RTS, 0) { ASSUME(IS_OBJECT(cpu.x)); game_lost(cpu.x); }

/* $B6CD99: prizes 5 to 7 are real objects of their own: scripts in the table $CDAF; $4C is the master */
static void make_real_prize(u16 kind)
{
    ASSUME(kind >= 5 && kind < 8);
    own_bank();
    make_touchable(word(0xCDAF + 2 * (kind - 5)));
    u16 o = W16(0x4C);
    OBJ_OWN1(o) = NewObject;
    OBJ_OWN2(o) = 0;
}
NATIVE(0xB6CD99, make_real_prize, RTS, X) { ASSUME(IS_OBJECT(W16(0x4C))); make_real_prize(cpu.a); cpu.x = W16(0x4C); }

/* $B6CCF6: the prize of member 1 is won. OBJ_GROUND_Y of the master may change it: the low byte for the high one (0: for any) */
static void game_won(void)
{
    u16 o = here(), change = OBJ_GROUND_Y(o);
    OBJ_STATE(o) = ENDS;
    for (int n = 4; n >= 2; n--) remove_member(MEMBER(o, n));
    u16 winner = OBJ_OWN1(o);
    ASSUME(IS_OBJECT(winner));
    if (change && (change < 0x0100 || change >> 8 == OBJ_OWN5(winner))) {
        u16 shown = OBJ_OWN2(winner);
        ASSUME(IS_OBJECT(shown));
        OBJ_OWN5(shown) = OBJ_OWN5(winner) = change & 0xFF;
        show_prize(shown, change & 0xFF);
    }
    u16 kind = OBJ_OWN5(winner);
    if (kind >= 5 && kind < 8) {
        remove_with_prize(winner);                      /* called with `lda #1` before it: not asked whether there is one */
        W16(0x4C) = o;
        CurObject = OBJ_OWN1(o);
        make_real_prize(kind);
    } else {                                            /* the shown one falls out and may be taken */
        u16 prize = OBJ_OWN1(o) = OBJ_OWN2(winner);
        ASSUME(IS_OBJECT(prize));
        OBJ_OWN2(o) = 0;
        OBJ_STATE(prize)++;
        OBJ_SPEED_Y(prize) = 0x0500;
        OBJ_SPEED_X(prize) = 0;
        CurObject = winner;
        remove_object();
    }
    make_splinters();
    effect_voice_5(0x14);
}
NATIVE(0xB6CCF6, game_won, RTS, 0) { game_won(); }

/* ---- the games: OBJ_STAGE 0: barrels that show changing prizes, and the Kong has to hit the same ones ------------------------------ */
enum { NOT_YET, WON, LOST };
#define RESULT(o)   OBJ_GROUND_SHAPE(o)         /* of the master: NOT_YET, WON, LOST; in the game with the hidden prize also which barrel was touched */
#define ARRIVED(o)  OBJ_OWN6(o)                 /* barrels that have finished the move to their place */
enum { STOPPED = 2 };                           /* state of a barrel that was hit */

/* $B6CB5F, $B6CB6E */
static void all_match(u16 o) { ARRIVED(o) = 0; RESULT(o) = WON; OBJ_STEP(o) = 2; }
static void do_not_match(u16 o)
{
    effect_voice_4(0x58);
    RESULT(o) = LOST;
    OBJ_STEP(o) = 3;
    OBJ_ANIM_TIME(o) = 0x1E;
}
/* $B6CAF8: in $4C the hit ones that are like the one before, in $4E all hit ones, in $50 the last prize */
static void compare_with_last(u16 barrel)
{
    ASSUME(IS_OBJECT(barrel));
    if (OBJ_STATE(barrel) != STOPPED) return;
    W16(0x4E)++;
    bool same = OBJ_OWN5(barrel) == W16(0x50);
    W16(0x50) = OBJ_OWN5(barrel);
    if (same) W16(0x4C)++;
}
NATIVE(0xB6CAF8, compare_with_last, RTS, Y) { compare_with_last(cpu.x); }
/* $B6CB42: in $4C the hit ones that show the prize wanted, in $4E all hit ones */
static void compare_with_place(u16 barrel, u16 wanted)
{
    ASSUME(IS_OBJECT(barrel));
    if (OBJ_STATE(barrel) != STOPPED) return;
    if (OBJ_OWN5(barrel) == wanted) W16(0x4C)++;
    W16(0x4E)++;
}
NATIVE(0xB6CB42, compare_with_place, RTS, Y) { compare_with_place(cpu.x, cpu.a); }

static void match_game(u16 o)
{
    ASSUME(OBJ_STEP(o) < 6);
    switch (OBJ_STEP(o)) {
    case 0:                                             /* three alike */
        W16(0x4C) = W16(0x4E) = W16(0x50) = 0;
        for (int n = 3; n >= 1; n--) compare_with_last(MEMBER(o, n));
        if (W16(0x4E) < 2) break;
        W16(0x4C)++;
        if (W16(0x4C) != W16(0x4E)) do_not_match(o);
        else if (W16(0x4E) == 3) all_match(o);
        break;
    case 1:                                             /* four, the prizes 1 to 4 in their order: K, O, N, G */
        W16(0x4C) = W16(0x4E) = 0;
        for (int n = 4; n >= 1; n--) compare_with_place(MEMBER(o, n), n);
        if (W16(0x4C) != W16(0x4E)) do_not_match(o);
        else if (W16(0x4E) == 4) all_match(o);
        break;
    case 2:                                             /* won: the barrels move together (type $6D counts ARRIVED), all in the same frame */
        if (ARRIVED(o) == (OBJ_OWN4(o) ? 4 : 3)) game_won();
        else ARRIVED(o) = 0;
        break;
    case 3:
        if (COUNT_DOWN(OBJ_ANIM_TIME(o))) game_lost(o);
        break;
    case 4:                                             /* only one barrel: whatever it shows */
        ASSUME(IS_OBJECT(OBJ_OWN1(o)));
        if (OBJ_STATE(OBJ_OWN1(o)) != STOPPED) break;
        RESULT(o) = WON;
        OBJ_STEP(o)++;
        ARRIVED(o) = 0;
        break;
    case 5:
        if (ARRIVED(o)) game_won();
        break;
    }
}

/* ---- OBJ_STAGE 1: a prize jumps from barrel to barrel, faster and faster, then it hides in one -------------------------------------- */
#define TURNS_LEFT(o)   OBJ_LAYER(o)
#define TURN_TIME(o)    OBJ_ANIM_PLACE(o)       /* frames for a turn; goes down to ... */
#define SHORTEST(o)     OBJ_ANIM_SPEED(o)
#define HIDDEN_IN(o)    OBJ_LAST_X(o)           /* the barrel */

static void hide_and_seek(u16 o)
{
    u16 prize = OBJ_OWN5(o);
    ASSUME(OBJ_STEP(o) < 4 && IS_OBJECT(prize));
    switch (OBJ_STEP(o)) {
    case 0:
        if (!COUNT_DOWN(OBJ_ANIM_TIME(o))) break;
        OBJ_ANIM_TIME(o) = TURN_TIME(o);
        if ((u16)(TURN_TIME(o) - 1) >= SHORTEST(o)) TURN_TIME(o)--;
        if (COUNT_DOWN(TURNS_LEFT(o))) {
            OBJ_OWN6(prize) = OBJ_PICTURE(prize);
            OBJ_PICTURE(prize) = 0;
            OBJ_STEP(o)++;
            RESULT(o) = NOT_YET;
            OBJ_MESSAGE(2) = OBJ_MESSAGE(4) = 1;        /* lets the Kongs go, probably: until now they were held (their state) */
            break;
        }
        own_bank();
        ASSUME(IS_OBJECT(HIDDEN_IN(o)));
        if (HIDDEN_IN(o)) OBJ_OWN2(HIDDEN_IN(o)) = 0;
        ASSUME(!(OBJ_OWN1(o) == OBJ_OWN2(o) && OBJ_OWN1(o) == OBJ_OWN3(o) && OBJ_OWN1(o) == OBJ_OWN4(o)));      /* four barrels, made by set_up() */
        u16 barrel;
        do barrel = MEMBER(o, (random_16() & 6) / 2 + 1); while (barrel == HIDDEN_IN(o));
        ASSUME(IS_OBJECT(barrel));
        HIDDEN_IN(o) = barrel;
        OBJ_OWN2(barrel) = prize;
        OBJ_X(prize) = OBJ_X(barrel);
        effect_voice_5(0x21);
        break;
    case 1:                                             /* a touched barrel writes its number into RESULT */
        if (RESULT(o) == NOT_YET) break;
        ASSUME(IS_OBJECT(RESULT(o)));
        CurObject = RESULT(o);
        make_quiet(SIGN);
        OBJ_STEP(o)++;
        ARRIVED(o) = 0;
        if (HIDDEN_IN(o) == CurObject) {
            RESULT(o) = WON;
            OBJ_PICTURE(prize) = OBJ_OWN6(prize);
        } else RESULT(o) = LOST;
        break;
    case 2:
        if (RESULT(o) != WON) { OBJ_ANIM_TIME(o) = 0x40; OBJ_STEP(o)++; break; }
        if (ARRIVED(o) != 4) { ARRIVED(o) = 0; break; }
        ASSUME(IS_OBJECT(HIDDEN_IN(o)) && IS_OBJECT(OBJ_OWN1(o)));
        u16 shown = OBJ_OWN2(HIDDEN_IN(o));             /* member 1 becomes the winner, the barrels are at the same place now */
        ASSUME(IS_OBJECT(shown));
        OBJ_OWN2(HIDDEN_IN(o)) = 0;
        OBJ_OWN2(OBJ_OWN1(o)) = shown;
        OBJ_OWN5(OBJ_OWN1(o)) = OBJ_OWN5(shown);
        game_won();
        break;
    case 3:                                             /* the wrong one: the prize blinks */
        if (COUNT_DOWN(OBJ_ANIM_TIME(o))) { game_lost(o); break; }
        if (OBJ_ANIM_TIME(o) & 8) { OBJ_PICTURE(prize) = 0; break; }
        if ((OBJ_ANIM_TIME(o) & 7) == 0) effect_voice_5(0x21);
        OBJ_PICTURE(prize) = OBJ_OWN6(prize);
        break;
    }
}

/* ---- OBJ_STAGE 2: a row of enemies (its state 6 has made them); all beaten: the prize OBJ_ANIM_NUMBER ------------------------------- */
/* $B6CE43: all are beaten and the smoke is gone: the prize appears in the middle of the row */
static void row_gives_prize(u16 o)
{
    if (!COUNT_DOWN(OBJ_ANIM_TIME(o))) return;
    /* the middle of the row, probably: OBJ_FRAC_X holds two borders. Quirk: the code that would make a negative half ($B6CE5D) never runs, since the shift of a byte clears bit 7 */
    OBJ_X(o) += (u8)(W8(0x0DB9 + o) - W8(0x0DBA + o)) >> 1;
    OBJ_Y(o) += 0x60;
    make_quiet(SMOKE);
    u16 kind = OBJ_ANIM_NUMBER(o);
    if (kind >= 5 && kind < 8) {
        W16(0x4C) = o;
        make_real_prize(kind);
        effect_voice_4(0x31);
    } else {
        make_touchable(0xF45F);
        u16 prize = NewObject;
        OBJ_OWN5(prize) = kind;
        show_prize(prize, kind);
        OBJ_STATE(prize)++;
        OBJ_SPEED_Y(prize) = 0x0500;
        OBJ_SPEED_X(prize) = 0;
        OBJ_OWN1(o) = prize;
        OBJ_OWN2(o) = 0;
    }
    OBJ_STATE(o) = ENDS;
}
static void row_of_enemies(u16 o)
{
    ASSUME(OBJ_STEP(o) < 2);
    if (OBJ_STEP(o) == 0) {
        if (!negative(OBJ_OWN6(o))) return;
        OBJ_STEP(o)++;
        OBJ_ANIM_TIME(o) = 0x2D;
        for (int n = 1; n <= 4; n++) smoke_alone(MEMBER(o, n));
        return;
    }
    row_gives_prize(o);
}

/* ---- OBJ_STAGE 3: cards that circle; the Kong takes them in their order -------------------------------------------------------------- */
#define NEXT_CARD(o)    OBJ_OWN1(o)
#define TOUCHED(o)      OBJ_OWN2(o)     /* bits 0-4 the card (it writes itself there), bit 15 the Kong has not stood on the ground since, bit 14 seen here */
#define CARDS(o)        OBJ_OWN3(o)
#define ORDER(o)        OBJ_OWN5(o)     /* what all cards shall do in this frame: how, and in the high byte who; $FF all */

/* $B6CFF1: the prize is taken: this master goes, the next one comes (its script is OBJ_OWN3) */
static void next_master_comes(u16 o)
{
    ASSUME(IS_OBJECT(OBJ_OWN1(o)));
    if (OBJ_TYPE(OBJ_OWN1(o))) return;
    u16 next = OBJ_OWN3(o);
    clear_slot();
    make_without_tiles(next);
    OBJ_PICTURE(NewObject) = 0;
}

/* $B6D00E: what is won here */
static void give_prize(u16 kind)
{
    if (kind == 0) return;
    make_touchable(0xF4AB);
    effect_voice_5(0x31);
    u16 prize = NewObject, o = CurObject;
    OBJ_OWN5(prize) = kind;
    show_prize(prize, kind);
    if (kind < 5 || kind >= 8) return;
    OBJ_STATE(prize) = 0x0B;                            /* flies up in an arc first */
    OBJ_SPEED_Y(prize) = OBJ_SPEED_Y(o);
    OBJ_WANTED_Y(prize) = OBJ_WANTED_Y(o);
    OBJ_OWN6(prize) = OBJ_ANIM_TIME(o);
}
NATIVE(0xB6D00E, give_prize, RTS, 0) { here(); ASSUME(cpu.z == (cpu.a == 0)); give_prize(cpu.a); }

static void cards_in_order(u16 o)
{
    ASSUME(OBJ_STEP(o) < 4);
    OBJ_OWN5(o) = 0;
    switch (OBJ_STEP(o)) {
    case 0: {
        if (OBJ_TOUCHES(which_kong()) & 1) TOUCHED(o) &= 0x7FFF;
        u16 card = TOUCHED(o) & 0x1F;
        if (card == 0) break;
        ASSUME(IS_OBJECT(card));
        if (TOUCHED(o) & 0x4000) {
            if (OBJ_OWNER(card) == 0) TOUCHED(o) &= 0x8000;     /* it has finished to sparkle */
            break;
        }
        TOUCHED(o) |= 0x4000;
        u16 number = OBJ_GROUND_SHAPE(card);
        if (number >= 0x80) {                           /* a card that gives an order */
            ASSUME((number & 0x7F) < 6);
            switch (number & 0x7F) {
            case 3: ORDER(o) = 0xFF03; OBJ_OWN6(o) = 0x40; break;       /* faster */
            case 4: ORDER(o) = 0xFF04; break;                           /* the other way round */
            case 5: ORDER(o) = 0xFF05; break;                           /* to the middle */
            }
        } else if (number != NEXT_CARD(o)) { ORDER(o) = 0xFF01; OBJ_OWN6(o) = 6; OBJ_STEP(o) = 1; }     /* wrong: all of them into state 6 */
        else if (++NEXT_CARD(o) >= CARDS(o)) { ORDER(o) = 0xFF01; OBJ_OWN6(o) = 8; OBJ_STEP(o) = 2; }   /* the last one: into state 8 */
        break;
    }
    case 1: case 2: {                                   /* until no card counts itself in OBJ_OWN6 any more */
        u16 there = OBJ_OWN6(o);
        OBJ_OWN6(o) = 0;
        if (there) break;
        make_quiet(FLASH);
        if (OBJ_STEP(o) == 1) {
            OBJ_STATE(o)++;
            OBJ_OWN1(o) = OBJ_OWN2(o) = 0;
            break;
        }
        u16 prize = OBJ_EACH_FRAME_BANK(o);
        if (!negative(prize)) {
            give_prize(prize);
            OBJ_STATE(o)++;
            OBJ_OWN1(o) = NewObject;
            OBJ_OWN2(o) = 0;
        } else {                                        /* another game follows: its script */
            give_prize(OBJ_EACH_FRAME(o));
            OBJ_OWN1(o) = NewObject;
            OBJ_OWN3(o) = prize;
            OBJ_STEP(o) = 3;
        }
        break;
    }
    case 3: next_master_comes(o); break;
    }
}

/* ---- OBJ_STAGE 4 to 8: a boss -------------------------------------------------------------------------------------------------------- */
enum { BEATEN = 4 };                            /* OBJ_STATE of a boss */

static void reward_when_beaten(u16 o)
{
    ASSUME(IS_OBJECT(OBJ_OWN1(o)));
    if (OBJ_STATE(OBJ_OWN1(o)) != BEATEN) return;
    OBJ_STATE(o)++;
    make_reward();
    OBJ_OWN1(o) = NewObject;
    OBJ_OWN2(o) = 0;
}

/* $B6D0F9: is the helper gone? */
static bool is_gone(u16 helper) { ASSUME(IS_OBJECT(helper)); return helper == 0 || OBJ_TYPE(helper) != ENEMY_24; }
NATIVE(0xB6D0F9, is_gone, RTS, X | C) { ASSUME(cpu.z == (cpu.y == 0)); cpu.c = is_gone(cpu.y); }
/* $B6D107 */
static void show_arrival(void)
{
    u16 o = CurObject;
    CurObject = NewObject;
    make_quiet(0xFB55);
    effect_voice_5(0x26);
    CurObject = o;
}
NATIVE(0xB6D107, show_arrival, RTS, 0) { here(); ASSUME(IS_OBJECT(NewObject)); show_arrival(); }

/* a boss with two helpers: who is gone comes back OBJ_GROUND_GAP frames later */
static void boss_with_helpers(u16 o)
{
    enum { PAUSE_1 = 0x14F9 /* OBJ_OWN6 */, PAUSE_2 = 0x10D1 /* OBJ_ANIM_NUMBER */ };
    for (int n = 2; n <= 3; n++) {
        u16 left = (n == 2 ? PAUSE_1 : PAUSE_2) + o, script = n == 2 ? OBJ_OWN4(o) : OBJ_OWN5(o);
        if (!is_gone(MEMBER(o, n))) continue;
        if (W16(left) == 0) W16(left) = OBJ_GROUND_GAP(o);
        if (--W16(left) != 0) continue;
        bool made = make_member(n, script);
        if (NewObject == MEMBER(o, 5 - n)) MEMBER(o, 5 - n) = 0;        /* the other one's slot, free since it is gone */
        if (made) show_arrival();
        else W16(left)++;                               /* again in the next frame */
    }
    reward_when_beaten(o);
}

/* $B6D210: the picture gets darker (sub or add colour: set by the level) with the way of the camera's lead, from 48 pixels on. Bit 0 of the difference is the caller's carry */
static void darken(bool carry)
{
    u16 dark = CamAhead - 0x30 + carry;
    if (negative(dark)) dark = 0;
    reg8(0x2132, (dark >> 4 | 0xE0) & 0xFF);
}
NATIVE(0xB6D210, darken, RTS, 0) { darken(cpu.c); }

/* the last boss: when he asks for it (OBJ_GROUND_Y), the false credits are shown. PictureZone is the step */
static void flip_height(u16 o) { OBJ_Y(o) ^= 0x4000; }          /* far out of the picture and back again */
static void show_or_hide_all(u16 boss) { flip_height(boss); flip_height(4); flip_height(2); }

static void last_boss(u16 o)
{
    enum { CREDITS_DONE = 0x4000 /* GameFlags */, FAR = 0xB0 };
    u16 boss = OBJ_OWN1(o);
    if (OBJ_GROUND_Y(o) == 0) return;
    ASSUME(PictureZone < 6 && IS_OBJECT(boss));
    switch (PictureZone) {
    case 0:
        OBJ_GROUND_Y(o) = 0;
        OBJ_STAGE(boss) = 2;
        break;
    case 1:
        if (GameFlags & CREDITS_DONE) { PictureZone = 0; break; }       /* only once */
        PictureZone++;
        OBJ_OWN3(o) = 0x78;
        break;
    case 2:
        if (!COUNT_DOWN(OBJ_OWN3(o))) break;
        OBJ_STEP(o) = 1;
        if (++CamAhead < FAR) { darken(false); break; }
        PictureZone++;
        NameShown = 1;
        show_or_hide_all(boss);
        use_palette(0x9034);
        break;
    case 3:
        if (NameShown) break;
        PictureZone++;
        show_or_hide_all(boss);
        break;
    case 4:
        CamAhead -= 2;
        if (!negative(CamAhead)) { darken(false); break; }
        PictureZone = 0;
        CamAhead = 0;
        GameFlags |= CREDITS_DONE;
        break;
    case 5:                                             /* beaten */
        OBJ_STATE(boss) = BEATEN;
        OBJ_STATE(o)++;
        make_reward();
        OBJ_OWN1(o) = NewObject;
        OBJ_OWN2(o) = 0;
        break;
    }
}

/* ---- setting up: the states 2 to 12 -------------------------------------------------------------------------------------------------- */
#define BARREL_LEFT     0xF3E5                  /* scripts of the four barrels in a row */
static const u16 row_of_four[] = { BARREL_LEFT, 0xF3F9, 0xF40D, 0xF421 }, row_of_three[] = { 0xF3AD, 0xF3BD, 0xF3D1 };
static void make_members(const u16 *scripts, int count) { for (int n = 1; n <= count; n++) make_member(n, scripts[n - 1]); }

static void begin(u16 o, u16 stage) { OBJ_STATE(o) = 0; OBJ_STAGE(o) = stage; OBJ_STEP(o) = 0; }

/* $B6C87B: puts an enemy of the row in its place: $4C how many are left, $4E the way to the next one, $50 the place of this one, $52 its speed.
 * Over the border on one side the row goes on to the other side, in the opposite direction. */
static bool place_in_row(u16 o, u16 enemy)
{
    u16 speed = W16(0x52), width = OBJ_FRAC_X(o) & 0xFF;
    OBJ_STAGE(enemy) = OBJ_STAGE(o);
    OBJ_OWN5(enemy) = OBJ_FRAC_Y(o);
    OBJ_X(enemy) = OBJ_X(o) + W16(0x50);
    OBJ_OWN2(enemy) = OBJ_FRAC_X(o);
    OBJ_WANTED_X(enemy) = OBJ_SPEED_X(enemy) = OBJ_OWN3(enemy) = speed;
    if (!negative(speed)) OBJ_ATTR(enemy) &= ~FLIP_X;
    W16(0x50) += W16(0x4E);
    if (!negative(W16(0x50)) && width <= W16(0x50)) {
        W16(0x50) = (width - W16(0x50) + OBJ_FRAC_X(o)) & 0xFF;
        W16(0x4E) = -W16(0x4E);
        W16(0x52) = -W16(0x52);
    }
    return --W16(0x4C) != 0;
}
NATIVE(0xB6C87B, place_in_row, RTS, X | Z) { ASSUME(IS_OBJECT(cpu.x) && IS_OBJECT(cpu.y)); cpu.z = !place_in_row(cpu.x, cpu.y); }

/* $B6C93B: a card: its number and kind; $4E: the highest number so far */
static void make_card(u16 number_and_kind)
{
    u16 o = CurObject, number = number_and_kind >> 8, kind = number_and_kind & 0xFF;
    make_touchable(OBJ_OWN1(o));
    u16 card = NewObject;
    OBJ_SMOOTHING(card) = o;                            /* their way to know the master */
    OBJ_OWN2(card) = OBJ_OWN2(o);                       /* the angle */
    OBJ_OWN2(o) += OBJ_OWN3(o);
    OBJ_WANTED_Y(card) = OBJ_OWN4(o);                   /* the circle's size; it grows from 0 */
    OBJ_OWN4(card) = 0;
    OBJ_SPEED_Y(card) = 0x0080;
    OBJ_WANTED_X(card) = OBJ_WANTED_X(o);
    OBJ_GROUND_SHAPE(card) = number;
    if (number < 0x80 && number >= W16(0x4E)) W16(0x4E) = number;
    OBJ_OWNER(card) = 0;
    OBJ_OWN5(card) = kind;
    show_prize(card, kind);
}
NATIVE(0xB6C93B, make_card, RTS, 0) { here(); make_card(cpu.a); }

static void set_up_cards(u16 o)
{
    own_bank();
    ASSUME(OBJ_ANIM_NUMBER(o) < 12);                    /* from the scripts: 0-12 (12 only where another state uses it); the table has 12 pointers */
    u16 list = word(0xF2AB + 2 * OBJ_ANIM_NUMBER(o));
    reg16(0x4204, 0xFFFF);                              /* a full circle divided by the number of cards */
    reg8(0x4206, byte(list));
    W16(0x4C) = byte(list) - 1;
    begin(o, 3);
    CARDS(o) = regr16(0x4214);
    list++;
    W16(0x4E) = 0;
    do {
        own_bank();
        make_card(word(list));
        list += 2;
    } while (!COUNT_DOWN(W16(0x4C)));
    OBJ_OWN1(o) = OBJ_OWN2(o) = OBJ_OWN5(o) = 0;
    CARDS(o) = W16(0x4E) + 1;
}

static void set_up_row(u16 o)
{
    W16(0x4C) = OBJ_OWN6(o) & 0xFF;                     /* how many, and how far apart */
    W16(0x4E) = OBJ_OWN6(o) >> 8;
    W16(0x50) = 0;
    W16(0x52) = OBJ_WANTED_X(o);
    OBJ_OWN4(o) = OBJ_OWN3(o) = OBJ_OWN2(o) = 0;
    u16 script = OBJ_SMOOTHING(o);
    for (int n = 1; n <= 4; n++) {
        bool made = make_member(n, script);
        ASSUME(made);                                   /* the first thing that is made in the room: the slots are free */
        if (!place_in_row(o, NewObject)) break;
    }
    OBJ_OWN5(o) = 1;
    OBJ_OWN6(o) = 9;                                    /* goes down as they are beaten, probably */
    begin(o, 2);
}

static void type_6c(void)
{
    u16 o = CurObject;
    TYPE_ROUTINE(o, 13);
    switch (OBJ_STATE(o)) {
    case 0:
        ASSUME(OBJ_STAGE(o) < 9);
        switch (OBJ_STAGE(o)) {
        case 0: match_game(o); break;
        case 1: hide_and_seek(o); break;
        case 2: row_of_enemies(o); break;
        case 3: cards_in_order(o); break;
        case 4: case 5: case 7: reward_when_beaten(o); break;
        case 6: boss_with_helpers(o); break;
        case 8: last_boss(o); break;
        }
        break;
    case ENDS: {                                        /* the room is over when the prize is */
        u16 prize = OBJ_OWN1(o);
        ASSUME(IS_OBJECT(prize) || negative(prize));
        if (prize && !negative(prize) && OBJ_TYPE(prize) && !(OBJ_TYPE(prize) == TYPE_PRIZE && OBJ_STATE(prize) >= 2 && OBJ_STATE(prize) < 4)) break;
        LevelEnd = prize ? 1 : 2;
        break;
    }
    case 2:                                             /* one barrel. No room uses it */
        make_member(1, 0xF3BD);
        begin(o, 0);
        OBJ_STEP(o) = 4;
        RESULT(o) = NOT_YET;
        OBJ_OWN4(o) = OBJ_OWN3(o) = OBJ_OWN2(o) = 0;
        break;
    case 3:
        make_members(row_of_three, 3);
        begin(o, 0);
        RESULT(o) = NOT_YET;
        OBJ_OWN4(o) = 0;
        break;
    case 4:
        make_members(row_of_four, 4);
        begin(o, 0);
        OBJ_STEP(o) = 1;
        RESULT(o) = NOT_YET;
        break;
    case 5: {
        make_members(row_of_four, 4);
        bool made = make_member(5, 0xF46F);             /* the prize */
        ASSUME(made);                                   /* the fifth thing in the room: the slots are free */
        OBJ_OWN5(NewObject) = OBJ_OWN6(o);
        show_prize(NewObject, OBJ_OWN6(o));
        begin(o, 1);
        RESULT(o) = NOT_YET;
        HIDDEN_IN(o) = 0;
        OBJ_OWN6(o) = 0;
        break;
    }
    case 6: set_up_row(o); break;
    case 7: set_up_cards(o); break;
    case 8:
        make_member(1, OBJ_OWN1(o));
        begin(o, 4);
        help_single_kong();
        break;
    case 9:
        if (OBJ_ANIM_TIME(o) == 0x5A) help_single_kong();
        if (!COUNT_DOWN(OBJ_ANIM_TIME(o))) break;
        make_boss(OBJ_OWN1(o));
        OBJ_OWNER(NewObject) = o;
        begin(o, 5);
        break;
    case 10:
        make_boss(OBJ_OWN1(o));
        OBJ_OWNER(NewObject) = o;
        begin(o, 6);
        help_single_kong();
        break;
    case 11:
        make_boss(OBJ_OWN1(o));
        OBJ_OWNER(NewObject) = o;
        make_touchable(OBJ_OWN2(o));
        begin(o, 7);
        help_single_kong();
        break;
    case 12:
        OBJ_FRAC_X(o) = OBJ_X(o) - OBJ_OWN2(o);         /* the borders of the ship for the last boss */
        OBJ_LAST_X(o) = OBJ_X(o) + OBJ_OWN2(o);
        make_boss(OBJ_OWN1(o));
        OBJ_OWNER(NewObject) = o;
        begin(o, 8);
        OBJ_GROUND_Y(o) = 0;
        let_palette_go(0x8CCE);
        let_palette_go(0x8F80);
        let_palette_go(0x829E);
        help_single_kong();
        break;
    }
}
NATIVE(0xB6C718, type_6c, RTL, 0) { type_6c(); }
/* $B6CE43, $B6CFF1: the last entries of the tables $B6CE05 (row of enemies) and $B6CED6 (cards), also compared by themselves, entered as the tables do it.
 * $B6CE43 takes the object from Y: $B6CDFB loads it there for the jump through the table, the only way to this address */
NATIVE(0xB6CE43, row_gives_prize, RTL, 0) { ASSUME(cpu.y == CurObject); row_gives_prize(here()); }
NATIVE(0xB6CFF1, next_master_comes, RTL, 0) { next_master_comes(here()); }

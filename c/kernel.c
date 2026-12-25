/* The kernel: a level's list of steps, pads, brightness, the buffer of sprites, hardware registers. docs/kernel.md */
#include "game.h"
#include "kernel.h"

/* A level's frame ($8080A9) calls one routine, StepRoutine. It comes from a list in bank $80; a step goes on to the next one itself. */
static void take_step(void) { StepRoutine = rom16(0x800000 | (u16)(StepList + 2 * StepIndex)); }

/* $8081C7 */
void start_step_list(u16 list) { StepList = list; StepIndex = 0; take_step(); }
NATIVE(0x8081C7, start_step_list, RTS, 0) { ASSUME(cpu.a >= 0x8000 && cpu.a < 0xFFFF); start_step_list(cpu.a); }      /* the lists are in ROM, none at its last byte */

/* $8081CF */
void next_step(void) { StepIndex++; take_step(); }
NATIVE(0x8081CF, next_step, RTS, 0) { u16 at = StepList + 2 * StepIndex + 2; ASSUME(at >= 0x8000 && at < 0xFFFF); next_step(); }      /* as above */

/* $80AF85: once per frame. Going up it stops at 15, going down at 0. */
void run_fade(void)
{
    u8 step = FadeStep;
    if (step == 0) return;
    if (++FadeCount != (step & 0x7F)) return;
    FadeCount = 0;
    if (step & 0x80) {
        Brightness--;
        if (Brightness == 0 || (Brightness & 0x80)) { FadeStep = 0; Brightness = 0; }
    } else {
        Brightness++;
        if (Brightness > 15) { Brightness = 15; FadeStep = 0; }
    }
}
NATIVE(0x80AF85, run_fade, RTS, 0) { run_fade(); }
/* The same code stands a second time at $80AFDD, for the levels; there it runs on into the next routine, so it is not a routine of its own here. */

/* $80A211: sprites from OamPos to the end of the buffer go below the picture (y = $F0) */
void hide_unused_sprites(void)
{
    ASSUME(OamPos >= OAM_BUFFER && OamPos <= 0x400 && OamPos % 4 == 0);     /* all who write sprites start at $0200 and add 4 */
    for (u16 p = OamPos; p != 0x400; p += 4) W16(p) = 0xF0FF;
}
NATIVE(0x80A211, hide_unused_sprites, RTS, 0) { hide_unused_sprites(); }

/* $80C11B: a pad answers 1 to a seventeenth read of its port, a mouse has a number in the low bits, nothing at all answers 0. What is no pad has no buttons. */
static bool is_pad(u16 port, u16 held)
{
    if ((held & 7) == 0) return regr8(port) & 1;
    for (int i = 0; i < 16; i++) regr8(port);       /* the rest of what the other device has to say */
    cpu.y = 0;                                      /* the original counts in Y; otherwise Y stays, and callers go on with it */
    return false;
}
static void check_pads_plugged_in(void)
{
    PadMissing = 0;
    if (!is_pad(0x4016, PadHeld1)) { PadHeld1 = 0; PadPressed1 = 0; }
    if (!is_pad(0x4017, PadHeld2)) { PadHeld2 = 0; PadPressed2 = 0; PadMissing++; }
}
NATIVE(0x80C11B, check_pads_plugged_in, RTS, Y) { check_pads_plugged_in(); }

/* What the automatic read has got; new are the buttons that were not held in the last frame. The screens' routine asks the register a third time for what it keeps.
 * On the console that is the same value, but a recording hands out one entry for each read of $4218: with one read less it runs out of step. */
static void take_pads(bool ask_again)
{
    u8 busy; do busy = rd8(0x804212); while (busy & 1);     /* the automatic read is still going on */
    cpu.v = busy >> 6 & 1;                          /* `bit $4212` leaves bit 6 in the overflow flag, and the NMI at the frame's end pushes the flags */
    u16 pad = regr16(0x4218);
    PadPressed1 = (pad ^ PadHeld1) & regr16(0x4218);
    PadHeld1 = ask_again ? regr16(0x4218) : pad;
    pad = regr16(0x421A);
    PadPressed2 = (pad ^ PadHeld2) & regr16(0x421A);
    PadHeld2 = ask_again ? regr16(0x421A) : pad;
    check_pads_plugged_in();
}
/* the pad that counts: the one of the player whose turn it is, or of the Kong who is played */
static void pick_pad(void)
{
    u16 second = TwoPlayerMode == 2 ? 2 * TwoPlayerTurn : TwoPlayerMode == 1 ? ActiveKong & 2 : 0;
    ASSUME(second <= 2);                            /* TwoPlayerTurn is 0 or 1 */
    PadHeld = W16(0x0500 + second);
    PadPressed = W16(0x0504 + second);
}

/* $80A265: in a level. The caller asks whether the logic stands still. */
void read_pads(void) { take_pads(false); pick_pad(); }
NATIVE(0x80A265, read_pads, RTS, A | Y | Z | N) { read_pads(); cpu.a = GameFlags & 0x0040; set_nz(cpu.a); }

/* $80C180: in the screens. With two players either pad works the menus: both count as the first one from the next look on. */
void read_pads_screens(void)
{
    take_pads(true);
    pick_pad();
    if (TwoPlayerMode == 1 || TwoPlayerMode == 2) { PadHeld1 |= PadHeld2; PadPressed1 |= PadPressed2; }
}
NATIVE(0x80C180, read_pads_screens, RTS, Y) { read_pads_screens(); }

/* $8081F3 */
void stop_interrupts(void) { reg8(0x420C, 0); reg8(0x4200, 0); }
NATIVE(0x8081F3, stop_interrupts, RTS, 0) { stop_interrupts(); }

/* $80C904: between two screens: no HDMA, no NMI, picture off */
void screen_off(void)
{
    reg8(0x420C, 0);
    reg8(0x4200, 1);
    reg8(0x2101, 0);
    reg8(0x2133, 0);
    reg8(0x2100, 0x8F);
}
NATIVE(0x80C904, screen_off, RTS, 0) { screen_off(); cpu.db = 0x80; }

/* $80A8B7 (jsr), $B882CF (jsl): every register of the picture, the maths and the DMA to a known state */
void reset_registers(void)
{
    for (u16 r = 0; r < 0x2D; r++) { reg8(0x2101 + r, 0); reg8(0x2101 + r, 0); }        /* twice: some take two bytes */
    for (u16 r = 0; r < 0x0B; r++) reg8(0x4202 + r, 0);
    reg8(0x2100, 0x8F);
    reg8(0x2115, 0x80);
    reg8(0x211A, 0x80);
    reg8(0x2131, 0);
    reg8(0x2133, 0);
    reg8(0x4200, 0);
    reg8(0x4201, 0xFF);
    reg8(0x2132, 0xE0);
    reg8(0x2130, 0x30);
    reg8(0x2106, 0);
    static const u8 scroll[] = { 0x0D, 0x0F, 0x11, 0x0E, 0x10, 0x12 };                  /* BG1-3 horizontally, then vertically */
    for (int i = 0; i < 6; i++) { reg8(0x2100 | scroll[i], 0); reg8(0x2100 | scroll[i], 0); }
    for (int r = 10; r >= 0; r--)
        for (u16 channel = 0; channel < 8; channel++) reg8(0x4300 + 16 * channel + r, 0);
}
NATIVE(0x80A8B7, reset_registers, RTS, 0) { reset_registers(); }
NATIVE(0xB882CF, reset_registers_far, RTL, 0) { reset_registers(); }

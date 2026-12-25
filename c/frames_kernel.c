/* The kernel's rest: the start of the console, the NMI, a level's frame, the end of a life. docs/frames.md, docs/kernel.md */
#include "frames.h"
#include "sound.h"
#include "levelrun.h"

#define ZERO_BYTE       0xA91F          /* in bank $80: what fills the memory */
#define LEVEL_FRAME     0x80A9          /* $1C while a level runs, */
#define LOGIC_RUNNING   0xA98E          /* and while its logic has not finished */
#define LEVEL_WAIT      0x8080F5

/* a register of the hardware as the interrupt reaches it: through the data bank that happens to be set */
static void write_through_bank(u16 r, u8 v) { bus_write((u32)cpu.db << 16 | r, v); }

/* $80A8C2: all of VRAM gets the word at $80A8BC (0): a DMA of 65536 bytes from a fixed address */
void clear_vram(void)
{
    reg16(0x2116, 0);
    reg16(0x4302, 0xA8BC);
    reg16(0x4308, 0xA8BC);
    reg16(0x4305, 0);
    reg16(0x4300, 0x1809);
    reg8(0x4304, 0x80);
    reg8(0x420B, 1);
}
NATIVE(0x80A8C2, clear_vram, RTS, 0) { clear_vram(); }

/* the DMA that fills 64 KiB of work memory with zeros */
static void aim_fill_at_memory(u8 upper)
{
    reg16(0x4302, ZERO_BYTE);
    reg16(0x4304, 0x0080);
    reg16(0x4305, 0);
    reg16(0x2181, 0);
    reg8(0x2183, upper);
    reg8(0x4301, 0x80);
    reg8(0x4300, 0x08);
}
/* $80A920: $7F0000-$7FFFFF */
void clear_upper_memory(void)
{
    aim_fill_at_memory(1);
    reg8(0x420B, 1);
}
NATIVE(0x80A920, clear_upper_memory, RTS, 0) { clear_upper_memory(); cpu.m = 0; }

/* $80A94D: channel 0 will send the buffer of sprites, 544 bytes, to OAM */
void set_up_oam_dma(void)
{
    reg16(0x4302, 0x0200);
    reg16(0x4308, 0x0200);
    reg16(0x4305, 0x0220);
    reg16(0x4300, 0x0400);
    reg8(0x4304, 0);
}
NATIVE(0x80A94D, set_up_oam_dma, RTS, 0) { set_up_oam_dma(); }

/* $80C1F8: both pads count as the first one */
static void merge_pads(void) { PadHeld1 |= PadHeld2; PadPressed1 |= PadPressed2; }
NATIVE(0x80C1F8, merge_pads, RTS, 0) { merge_pads(); }

/* $8081C3, $8081BF: for callers in other banks */
NATIVE(0x8081C3, start_step_list_far, RTL, 0) { ASSUME(cpu.a >= 0x8000 && cpu.a < 0xFFFF); start_step_list(cpu.a); }     /* as $8081C7: the lists are in ROM */
NATIVE(0x8081BF, next_step_far, RTL, 0) { ASSUME((u16)(StepList + 2 * StepIndex + 2) >= 0x8000 && (u16)(StepList + 2 * StepIndex + 2) != 0xFFFF); next_step(); }      /* as $8081CF; and no list ends at the bank's last byte */

/* ==== the start ==== */
#define RandomSeed1     W16(0x38)
#define RandomSeed2     W16(0x3A)
#define SongOfSamples   W16(0x0521)

/* $808047: also the way back to the logos from the game ($B89762) */
static void restart(void)
{
    cpu.db = cpu.k;                                     /* $80; $00 after the console's reset, whose vector lies in bank $00 */
    reset_players();
    reg8(0x4200, 1);
    reg8(0x420C, 0);
    reg8(0x2100, 0x80);
    LevelNumber = 0;
    bool sound_was_on = W16(0x051D) != 0;
    stop_sound();
    if (sound_was_on) cpu.x = 0x00FF;                   /* $B990E7 sends the command $FF, in X, only then */
    RandomSeed1 = 0xAA55;
    RandomSeed2 = 0x3765;
    lda(0x3765);
    jump_to(LOGO_SCREEN);
}
NATIVE(0x808047, restart, GO, 0) { restart(); }

/* What $B8932D (ground) leaves: it compares the first word of the battery memory with the mark of each of the three languages, X going up by 8 to 24; at a mark that
 * is equal it compares three words more, and the first unequal one ends it. Its last instruction is `plb`. */
static void language_found(void)
{
    u16 x = 0, a;
    bool found = false;
    cpu.v = 0;
    for (;;) {
        a = mem16(0xB06000);
        cmp(a, rom16(0xB8930D + x));
        if (a == rom16(0xB8930D + x)) {
            found = true;
            for (int i = 2; i != 8; i += 2) {
                a = mem16(0xB06000 + i);
                cmp(a, rom16(0xB8930D + x + i));
                if (a != rom16(0xB8930D + x + i)) { found = false; break; }
            }
            if (found) { a = x >> 2; cpu.c = x >> 1 & 1; }
            break;
        }
        a = x += 8;
        cmp(x, 0x18);
        if (x == 0x18) break;
    }
    cpu.a = a; cpu.x = x;
    cpu.n = cpu.db >> 7; cpu.z = cpu.db == 0;
}

/* $808000 (reset), $80A8E6, $808020: the console is switched on. Native mode, fast ROM, all registers and all memory cleared (the stack with it: nothing is on it), the sound
 * CPU gets its program, the battery memory is looked through. */
static void start(void)
{
    cpu.e = 0; cpu.c = 1; cpu.i = 1;
    cpu.d = 0;
    cpu.db = 0;
    reg8(0x420D, 1);
    reg8(0x4200, 1);
    cpu.m = 0; cpu.xf = 0;
    new_stack(0x01FF);
    reset_registers();
    aim_fill_at_memory(0);
    reg8(0x420B, 1);                                    /* $7E0000-$7EFFFF, */
    reg8(0x420B, 1);                                    /* and the place has moved on to $7F0000 */
    new_stack(0x01FF);
    clear_vram();
    W16(0x24) = 0; W16(0x20) = 0; W16(0x26) = 0;
    W16(0x22) = 0xFF00;
    SongOfSamples = 0xFFFF;
    W16(0x34) = 0x1234; W16(0x36) = 0x1234;
    upload_sound_loader();
    upload_sound_driver();
    cpu.y = rom16(0xC92D95);                            /* $8AB504 counts in Y up to the length of the block it sends: the driver's second one */
    find_language();
    language_found();
    jump_to(0x808047);                                  /* restart() */
}
NATIVE(0x808000, start, GO, 0) { start(); }

/* ==== the NMI ==== */
/* $80A976, $80A97A: saves the registers, answers the NMI, switches the picture off for what the frame sends, and goes on at the frame's routine */
static void nmi(void)
{
    cpu.m = 0; cpu.xf = 0;
    push16(cpu.a); push16(cpu.x); push16(cpu.y);
    rd8((u32)cpu.db << 16 | 0x4210);
    write_through_bank(0x2100, 0x8F);
    cpu.a = (cpu.a & 0xFF00) | 0x8F;
    jump_far(0x800000 | FrameRoutine);
}
NATIVE(0x80A976, nmi, IRQ, A) { nmi(); }

/* $80A998 */
static void return_from_interrupt(void)
{
    cpu.m = 0; cpu.xf = 0;
    cpu.y = pull16(); cpu.x = pull16(); cpu.a = pull16();
    set_p(pull8());
    u16 pc = pull16();
    jump_far((u32)pull8() << 16 | pc);
}
/* $80A98E: the NMI's routine while a level's logic is still at work: the picture stays as it is, and the logic goes on */
static void nmi_while_logic_runs(void)
{
    write_through_bank(0x2100, Brightness);
    return_from_interrupt();
}
NATIVE(0x80A98E, nmi_while_logic_runs, IRQ, A | X | Y | C | Z | N | V) { nmi_while_logic_runs(); }

/* ==== a level's frame ==== */
#define SlowMotion      W16(0x1A6B)     /* negative: the frame is left out (probably slow motion; nobody has seen it) */
#define SlowMotionStep  W16(0x1A6D)
/* PlayFrames ($46, 0-3599) and
   PlayMinutes ($48, up to 5999) are in c/ground.h */
#define ShowOnly        W16(0x0535)

/* $80810E: the frames of a level begin: NMI and the automatic read of the pads on, no timer */
void start_level_frames(u16 frame_routine)
{
    FrameRoutine = frame_routine;
    rd8(0x804211);
    rd8(0x804210);
    while (rd8(0x804210) & 0x80) {}
    reg8(0x4200, 0x81);
    reg8(0x4016, 0);
    cpu.m = 1;
    cpu.a = (frame_routine & 0xFF00) | 0x81; cpu.n = 1; cpu.z = 0;     /* A is 8 bits wide from here to the first NMI */
    frame_over(0x808127);
    wait_at(LEVEL_WAIT);
}
/* no line of its own: compared as the end of enter_level() */

/* $808070: from the map (and from the intro's code) into a level: the list of steps that loads it */
static void enter_level(void)
{
    reg8(0x4200, 1);
    reg8(0x420C, 0);
    reg8(0x2100, 0x8F);
    reg8(0x2133, 0);
    upload_common_sounds_once();
    SlowMotionStep = 0;
    SlowMotion = 0;
    ShowOnly = 0;
    start_step_list(0x81E1);
    cpu.x = 0x81E1; cpu.c = 0; cpu.v = 0;               /* $8081C7 adds the list's address to twice the step's number, 0, and reads through X */
    set_up_oam_dma();
    ScreenLight = 0x0080;
    reg16(0x2102, 0);
    start_level_frames(LEVEL_FRAME);
}
NATIVE(0x808070, enter_level, GO, 0) { enter_level(); }

static void count_play_time(void)
{
    u16 frames = PlayFrames + 1;
    cpu.x = 0;
    cmp(frames, 3600);
    if (frames == 3600) {
        u16 minutes = PlayMinutes + 1;
        cmp(minutes, 5999);
        PlayMinutes = minutes < 5999 ? minutes : 5999;
        frames = 0;
    }
    PlayFrames = frames;
}
/* $8080A9: what the NMI jumps to while a level runs. The step may load a level, lose a life or leave for the map: then it does not come back, and this frame is over with it. */
static void level_frame(void)
{
    cpu.s = 0x01FF;                                     /* through A here, not through X as in the screens' frames */
    if (SlowMotion & 0x8000) {
        cpu.c = 0;
        SlowMotion = adc(0x0100, SlowMotion);
        write_through_bank(0x2100, Brightness);
    } else {
        u16 was = SlowMotion;
        SlowMotion -= SlowMotionStep;
        /* the step gets the flags of this subtraction and of the `ldx #0` before the call: a routine deep inside may add with the carry that it finds */
        cpu.c = was >= SlowMotionStep;
        cpu.v = ((was ^ SlowMotionStep) & (was ^ SlowMotion) & 0x8000) != 0;
        cpu.z = 1; cpu.n = 0;
        PictureCount++;
        FrameRoutine = LOGIC_RUNNING;
        FrameCount++;
        cpu.a = LOGIC_RUNNING; cpu.x = 0; cpu.m = 0; cpu.xf = 0;
        original_from(0x800000 | StepRoutine, RTS, 0x80C7);    /* jsr (StepRoutine,x) at $8080C5: a step may leave the frame, and its return address stays */
        if (!(GameFlags & 0x0040)) count_play_time();
        set_up_oam_dma();
    }
    lda(LEVEL_FRAME);
    frame_over(0x8080F3);
    FrameRoutine = LEVEL_FRAME;
    wait_at(LEVEL_WAIT);
}
/* the step is one of the five routines that the lists $81E1-$81F1 name: start_step_list() and next_step() take it from there */
static bool is_step(u16 routine)
{
    for (u32 list = 0x8081E1; list != 0x8081F3; list += 2) if (rom16(list) == routine) return true;
    return false;
}
#define RUN_LEVEL       0x9723          /* the step of a running level */
/* What the step of a running level ($809723) relies on is said in one place, c/levelrun_frame.c (assume_level_step): the types of the objects are entries of the table $BF817C,
 * a Kong's state one of $BF84CA, and the rest. Asked here too, because the frame's comparison runs that step with invented memory. */
/* RopesUsed ($1B29), the count of the ropes to draw, times 2: written by name in two places only, $BFEF40 (0 to $0E: `inx`, `inx`, `cpx #$0010`, and 0 in its place)
 * and $80A7F3 (0). The tables below it that are written through an index, $1AD3 and $1AE3, are written with a palette's slot, at most $10. $80A7C8 reads the list
 * from RopesUsed - 2 down: with any other number it would run through the hardware registers. */
#define RopesUsed       W16(0x1B29)
NATIVE(0x8080A9, level_frame, GO, 0)
{
    ASSUME(is_step(StepRoutine));
    ASSUME(RopesUsed < 0x10 && RopesUsed % 2 == 0);
    if (StepRoutine == RUN_LEVEL) assume_level_step();
    level_frame();
}

/* ==== the end of a life, or of a level: back to the map ==== */
#define MapFlags_AFTER_LEVEL 0x0008
#define MapFlags_TURN_CHANGES 0x0040

/* $808179: which map: the island for the places on it (and for the ship, $68) */
void back_to_map(void)
{
    static const u16 on_the_island[] = { 0xE6, 0xE7, 0xE8, 0xE9, 0xEC, 0xED, 0x68 };
    u16 place = LevelOnMap;
    if (place == 0) LevelOnMap = place = LevelNumber;
    lda(place);
    cmp(place, 0xEB);
    if (place == 0xEB) { LevelOnMap = 0xEC; cpu.a = 0xEC; cpu.z = 0; jump_to(OVERVIEW_MAP); return; }
    for (int i = 0; i < 7; i++) {
        cmp(place, on_the_island[i]);
        if (place == on_the_island[i]) { jump_to(OVERVIEW_MAP); return; }
    }
    jump_to(MAP_OF_PLACE);
}
/* $808157: in the game for two in turns the other player is next, if he has lives left. The first change is there to look at his lives; the second one changes back,
 * and the map changes for good when it sees the flag. */
static void leave_for_map(void)
{
    cmp(TwoPlayerMode, 2);
    if (TwoPlayerMode == 2) {
        player_changed_on_map();
        u16 others_lives = Lives;
        player_changed_on_map();
        if (!(others_lives & 0x8000)) MapFlags |= MapFlags_TURN_CHANGES;
    }
    back_to_map();
}
NATIVE(0x808157, leave_for_map, GO, 0) { leave_for_map(); }

/* $80812F: a life is lost (called with jsl; the return address is never used). No lives left: game over. In the game for two together the other Kong's player goes on. */
static void lose_life(void)
{
    lda(Lives);
    if (Lives & 0x8000) {
        LevelNumber = 0;
        jump_far(GAME_OVER_SCREEN);
        return;
    }
    cpu.x = LevelNumber;                                /* $BCBAC1 reads its table through X */
    LevelNumber = level_of_room(LevelNumber);
    cmp(TwoPlayerMode, 1);
    if (TwoPlayerMode == 1 && ActiveKong != 0) ActiveKong ^= 3;
    MapFlags |= MapFlags_AFTER_LEVEL;
    lda(MapFlags);
    jump_to(0x808157);                                  /* leave_for_map() */
}
NATIVE(0x80812F, lose_life, GO, 0) { lose_life(); }

/* $80822C: the one step of the list $81E1, with which a level is entered (enter_level()): everything of a level's frame to nothing, then the list $81E3 (load the level,
 * run it), with the NMI on again */
static void begin_level_steps(void)
{
    stop_interrupts();
    cpu.db = cpu.k;
    FrameCount = 0;
    PictureCount = 0;
    W16(0x7E) = 0; W16(0x80) = 0;
    PadHeld1 = 0; PadHeld2 = 0; PadPressed1 = 0; W16(0x0506) = 0;
    W16(0x1AF5) = 0;                                    /* the shaking */
    W16(0x1AFD) = 0; W16(0x1AFF) = 0; W16(0x1B01) = 0;  /* ropes */
    W16(0x1DF1) = 0; W16(0x1DF3) = 0; W16(0x1DF5) = 0;  /* the effect of the picture */
    W16(0x1E01) = 0;
    W16(0x1E15) = 0;
    W16(0x1E17) = 0;
    W16(0x0565) = 0x16;
    start_step_list(0x81E3);
    reg8(0x4200, 0x81);
}
NATIVE(0x80822C, begin_level_steps, RTS, 0) { begin_level_steps(); }

/* $809ADA: a step that does nothing (in the lists $81E7 and $81EB); never seen running */
NATIVE(0x809ADA, step_nothing, RTS, 0) { }

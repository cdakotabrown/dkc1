/* Headless program for tests. After snes-libble (same author).
 *
 *   dkc1_headless [--parity|--enhanced] <rom.sfc or a folder with asset files> [replay.txt]
 *   dkc1_headless --import <rom.sfc> <folder>      writes the asset files (docs/assets.md), as the window program does at its first start
 *   dkc1_headless --image <folder> <file>          for tools/check_start.py: the 4 MiB that the program makes of the asset files
 *
 * With a replay file (tools/pclockstep.py makes it from a run in Mesen) the game reads exactly the joypad values the real game read, and the
 * program prints for each logic frame a fingerprint ("LS <n> 0 <hash> [<hashes>]", as tools/lua/lockstep.lua) and the beam position ("TM <n>
 * <line> <h clocks> <frame>"). Without one it runs freely: FRAMES=n (video frames) and SEED=n (random input as tools/lua/random_input.lua
 * makes it), LEVEL=n, RIGHT=1; it prints a fingerprint every 60 logic frames. REC=file plays a recording of buttons, PLAY=1 lets tools/play.py search for one (below).
 *
 * For tools/check_early.py (from ../dkc2), never with --parity: EARLY=1 (or 2) switches "less button delay" on, 3 without early_go_on (early.h). PICTURES=1 prints at each vertical blank
 * the picture a player would now be shown ("PIC <frame> <fingerprint>", "same" when the one before stays; INLEVEL and LATE lines say where the play is; =2: also of each line).
 * MEMORY=1 prints a fingerprint of the whole machine there, sound CPU and chip included, and of the sound made. QUIET=n: no buttons from
 * the n-th reading of the pads on; COST=1: processor time per picture, printed at the end; PRESS=n:hex: these buttons are held from the n-th on ("PRESSED" is
 * printed there), and with PICTURES the program ends 24 pictures later. ALL_SPRITES=1: the picture without the console's limit of sprites on a line. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "cpu.h"
#include "snes.h"
#include "profile.h"
#include "savestate.h"
#include "native.h"
#include "video.h"
#include "early.h"
#include "game_port.h"
#include "assets.h"
#include "assets_files.h"

#ifdef PC_COVER
uint8_t cover[0x400000];
static void cover_write(void)               /* COVER=file: ORed into what is there */
{
    const char *p = getenv("COVER");
    if (!p) return;
    static uint8_t old[0x400000];
    FILE *f = fopen(p, "rb");
    if (f) { size_t n = fread(old, 1, sizeof old, f); (void)n; fclose(f); }
    for (size_t i = 0; i < sizeof old; i++) old[i] |= cover[i];
    if ((f = fopen(p, "wb"))) { fwrite(old, 1, sizeof old, f); fclose(f); }
}
#endif
#ifdef PC_TRACE
static uint32_t trace_ring[64];
static unsigned trace_pos;
static unsigned long long trace_from, trace_to;      /* TRACE=from,to (master clocks): every instruction */
void trace_step(uint32_t pc)
{
    trace_ring[trace_pos++ & 63] = pc;
    if (mclk >= trace_from && mclk < trace_to)
        printf("T %06X %llu A%04X X%04X Y%04X S%04X D%04X B%02X P%02X %d %d next %d\n", pc, (unsigned long long)mclk, cpu.a, cpu.x, cpu.y, cpu.s, cpu.d, cpu.db, get_p(), snes.line, (int)(mclk - snes.line_start), (int)(next_event - snes.line_start));
}
void trace_dump(void)
{
    fprintf(stderr, "last instructions:");
    for (unsigned k = 0; k < 64; k++) fprintf(stderr, "%s%06X", k % 12 ? " " : "\n  ", trace_ring[(trace_pos + k) & 63]);
    fprintf(stderr, "\n");
}
#endif

#define FULL_EVERY 30

unsigned long logic_frames_now(void);
static FILE *replay;
static unsigned long replay_logic;          /* stop after this many logic frames */
static long dump_at = -1;          /* env DUMP_AT=n: print "DUMP <hex low WRAM>" at logic frame n */
static long level = -1;                     /* LEVEL, below */
static unsigned long logic_frames, frames_max, hash_every, waits;
static int logic_over, counted;       /* logic_over: a frame's logic is done and no video frame has ended since: the next one ends it, by its wai or because the time was up. counted: this one */
extern int frame_by_wai;                    /* timing.c */
static int replay_still;               /* env STILL=1: FRAMES ends a replay, too (pclockstep: does the program stand still where the original does?) */
/* SHOT_AT=n,n,... / SHOT_EVERY=k (env) + SHOT_DIR: after logic frame n, write the next completed frame to
 * SHOT_DIR/<n>.ppm (tools/pclockstep.py --shots compares them with Mesen's screenshots) */
static unsigned long shot_at[256]; static int nshot_at; static unsigned long shot_every, shot_pending;
static const char *shot_dir;
unsigned long logic_frames_now(void) { return logic_frames; }

static uint32_t hash(const uint8_t *p, size_t from, size_t to)
{
    uint32_t h = 0;
    for (size_t i = from; i <= to; i += 4) h = h * 31 + (p[i] | p[i + 1] << 8 | p[i + 2] << 16 | (uint32_t)p[i + 3] << 24);
    return h;
}

static void dump(const char *area, const uint8_t *p, int n)
{
    for (int off = 0; off < n; off += 0x2000) {
        printf("DUMP %s %05X ", area, off);
        for (int i = off; i < n && i < off + 0x2000; i++) printf("%02X", p[i]);
        printf("\n");
    }
}

static void fingerprint(void)
{
    uint32_t h = 0;
    h = hash(snes.wram, 0, 0x1FFF);         /* all of it, the stack too: the program's CPU is the original's */
    printf("LS %lu 0 %08X", logic_frames, h);
    if (logic_frames % FULL_EVERY == 0)
        printf(" %08X %08X %08X %08X %08X", hash(snes.wram, 0x2000, 0x1FFFF), hash(snes.vram, 0, 0xFFFF),
               hash(snes.cgram, 0, 0x1FF), hash(snes.oam, 0, 0x21F), hash(snes.sram, 0, 0x7FF));
    printf("\n");
}

/* STATE_TEST=n[,k] (env): at the wait point after logic frame n save a state, record k (default 300)
 * frames of fingerprints, load the state, replay the same frames and require identical fingerprints */
static unsigned long st_at, st_len = 300;
static int st_pass;                      /* 0 before the save, 1 recording, 2 replaying */
static uint8_t *st_blob; static size_t st_n;
static long st_replay_pos;
static uint32_t st_hash[4096];
static int st_fail;
static struct { uint32_t state; uint16_t held; int left; } rnd_in, st_rnd;      /* random_input(): not in the saved state, so the test keeps it beside */
static unsigned long st_waits;
static int level_step, st_level_step;       /* hook_mode_change(): done */
static size_t st_lpoke_next, lpoke_next;

static uint32_t full_hash(void)
{
    uint32_t h = 0;
    for (int i = 0; i < 0x20000; i++) h = h * 31 + snes.wram[i];
    return h * 7 + hash(snes.vram, 0, 0xFFFF) * 3 + hash(snes.cgram, 0, 0x1FF) + hash(snes.oam, 0, 0x21F);
}

static void state_test_checkpoint(uint32_t resume_pc)
{
    if (st_pass == 0 && logic_frames == st_at) {
        st_n = state_save(&st_blob, resume_pc);
        st_replay_pos = replay ? ftell(replay) : 0;
        st_rnd = rnd_in; st_waits = waits; st_lpoke_next = lpoke_next; st_level_step = level_step;
        st_pass = 1;
        fprintf(stderr, "state test: saved at logic frame %lu (%zu bytes)\n", logic_frames, st_n);
    } else if (st_pass && logic_frames > st_at) {
        unsigned long k = logic_frames - st_at - 1;
        uint32_t h = full_hash();
        if (st_pass == 1) st_hash[k] = h;
        else if (st_hash[k] != h && !st_fail) { st_fail = 1; fprintf(stderr, "state test: FAIL, differs %lu frames after the load\n", k + 1); }
        if (k + 1 == st_len) {
            if (st_pass == 1) {
                st_pass = 2;
                if (replay) fseek(replay, st_replay_pos, SEEK_SET);
                logic_frames = st_at;
                rnd_in = st_rnd; waits = st_waits; lpoke_next = st_lpoke_next; level_step = st_level_step;
                state_load(st_blob, st_n);
                fprintf(stderr, "state test: load failed\n");
                exit(1);
            }
            fprintf(stderr, "state test: %s over %lu logic frames\n", st_fail ? "FAIL" : "OK", st_len);
            exit(st_fail);
        }
    }
}

static void random_input(unsigned long frame);
static void apply_lpokes(void);
static int rec_on, play_on, peek_on;
static long play_left;
static unsigned play_count_at, play_count_value, play_count_last, play_count;
static void rec_frame(void);
static void play_answer(void);
/* tools/playcheck.py: some screens keep their stack at $02FE, inside the buffer of sprites. What lies below the stack pointer there is left over from calls: the C makes fewer
 * of them, so it differs without meaning anything, and the frame after it may send it to the sprite memory (sprites 54-63, below the picture; seen: the title over water, the
 * overflow flag that the NMI pushes, $02FB, which comes from the beam position). Both plays get zeros there at the end of a frame as long as the stack is there, and once more at the first
 * frame after it. Sprites 54-63 of that one frame are thereby not compared. The overflow flag itself is dropped, too: the NMI never comes back to code that could use it. */
static void tidy_dead_stack(void)
{
    static int high_before;
    int high = cpu.s >= 0x200 && cpu.s < 0x300;
    if (high || high_before) for (unsigned a = 0x2D8; a <= (high ? cpu.s : 0x2FEu); a++) snes.wram[a] = 0;
    if (high) cpu.v = 0;
    high_before = high;
}
void hook_logic_done(uint32_t pc)
{
    extern uint8_t logic_fresh;
    if (early_running) return;                  /* early.c's copy of the machine: nothing is counted or kept */
    logic_fresh = 1;
    native_force();
    if (hash_every) tidy_dead_stack();
    logic_frames++; logic_over = 1;
    if (rec_on) rec_frame();
    if (peek_on) play_answer();
    if (play_on && play_count_at) {             /* "C": how often a word of memory has come to a value */
        unsigned v = snes.wram[play_count_at] | snes.wram[play_count_at + 1] << 8;
        if (v == play_count_value && play_count_last != v) play_count++;
        play_count_last = v;
    }
    if (play_on && play_left > 0) play_left--;      /* pads go by logic frames; a few of them end without the wai's checkpoint */
    static unsigned level_frames;           /* tools/playcheck.py wants to know that the play got into the level */
    if (hash_every && pc == 0x8080F3 && (level < 0 || snes.wram[0x3E] == (level & 0xFF)) && ++level_frames == 60) printf("LEVEL FRAMES\n");
    if (shot_dir && !shot_pending) {
        int want = shot_every && logic_frames % shot_every == 0;
        for (int i = 0; i < nshot_at && !want; i++) want = shot_at[i] == logic_frames;
        if (want) shot_pending = logic_frames;
    }
    if ((long)logic_frames == dump_at) {
        dump("W", snes.wram, getenv("FULL_DUMP") ? 0x20000 : 0x2000);
        if (getenv("FULL_DUMP")) { dump("V", snes.vram, 0x10000); dump("C", snes.cgram, 0x200); dump("O", snes.oam, 0x220); dump("S", snes.sram, 0x800); }
    }
    if (replay) {
        if (logic_frames > replay_logic) { fflush(stdout); exit(0); }
        if (!hash_every) fingerprint();
        else if (logic_frames % hash_every == 0) {
            uint8_t page[0x100];
            memcpy(page, snes.wram, sizeof page);
            page[0x2C] = page[0x2D] = 0;
            printf("LS %lu %08X %08X %08X %08X %08X %08X %08X\n", logic_frames, hash(page, 0, 0xFF), hash(snes.wram, 0x200, 0x1FFF), hash(snes.wram, 0x2000, 0x1FFFF),
                   hash(snes.vram, 0, 0xFFFF), hash(snes.cgram, 0, 0x1FF), hash(snes.oam, 0, 0x21F), hash(snes.sram, 0, 0x7FF));
        }
        uint64_t at = mclk;                     /* the hook runs as the stz starts, like Mesen's exec callback */
        printf("TM %lu %d %lld %lu\n", logic_frames, snes.line, (long long)(at - snes.line_start), snes.frame);
        apply_lpokes();
    } else if (hash_every && logic_frames % hash_every == 0) {      /* tools/playcheck.py: everything but the stack page */
        /* without $2C/$2D: the NMI counter also counts the NMIs during a load, and a load with C in place takes fewer of them. Nothing but the NMI handler reads it:
         * docs/kernel.md, "The NMI counter" */
        uint8_t page[0x100];
        memcpy(page, snes.wram, sizeof page);
        page[0x2C] = page[0x2D] = 0;
        printf("LS %lu %08X %08X %08X %08X %08X %08X %08X\n", logic_frames, hash(page, 0, 0xFF), hash(snes.wram, 0x200, 0x1FFF), hash(snes.wram, 0x2000, 0x1FFFF),
               hash(snes.vram, 0, 0xFFFF), hash(snes.cgram, 0, 0x1FF), hash(snes.oam, 0, 0x21F), hash(snes.sram, 0, 0x7FF));
    } else if (logic_frames % 60 == 0 && !play_on && !rec_on) fingerprint();
}

static void apu_show(void);
/* ---- tools/check_early.py ---- */
static int show_pictures, show_memory;
static unsigned long pads_read, quiet_from = -1ul, press_from = -1ul;
static unsigned press_what;
static uint64_t mix(uint64_t h, const void *p, size_t n)
{
    const uint8_t *b = p;
    for (; n >= 8; b += 8, n -= 8) { uint64_t v; memcpy(&v, b, 8); h = (h ^ v) * 0x9E3779B97F4A7C15ull; h ^= h >> 29; }
    while (n--) h = (h ^ *b++) * 0x100000001B3ull;
    return h;
}
static void press_buttons(void)
{
    if (++pads_read >= quiet_from) snes.joy[0] = snes.joy[1] = 0;
    if (pads_read >= press_from) snes.joy[0] |= press_what;
    if (pads_read == press_from) printf("PRESSED %lu %02X%02X %d\n", snes.frame, snes.wram[GAME_AT_FRAME + 1], snes.wram[GAME_AT_FRAME], game_where());     /* and what runs: game_port.h */
    static uint16_t before[2];
    if (show_pictures && memcmp(before, snes.joy, sizeof before)) printf("BUTTONS %lu %04X %04X\n", snes.frame, snes.joy[0], snes.joy[1]);
    memcpy(before, snes.joy, sizeof before);
}
/* COST=1: the processor time this program needs from one vertical blank to the next, in microseconds, printed at the end */
static unsigned *cost, cost_n;
static int by_size(const void *a, const void *b) { unsigned x = *(const unsigned *)a, y = *(const unsigned *)b; return (x > y) - (x < y); }
static void cost_report(void)
{
    double sum = 0;
    if (cost_n < 101) return;
    unsigned *c = cost + 100, n = cost_n - 100;         /* without the first ones: the program's pages come in */
    for (unsigned i = 0; i < n; i++) sum += c[i];
    qsort(c, n, sizeof *c, by_size);
    printf("COST %u blanks: mean %.0f, median %u, 99 %% below %u, most %u microseconds; coming pictures %lu, none %lu\n", n, sum / n, c[n / 2], c[n - 1 - n / 100], c[n - 1], early_made, early_missed);
}
static void cost_note(void)
{
    static struct timespec before;
    struct timespec now;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &now);
    if (before.tv_sec | before.tv_nsec) {
        if (!(cost_n & 4095) && !(cost = realloc(cost, (cost_n + 4096) * sizeof *cost))) exit(1);
        cost[cost_n++] = (unsigned)((now.tv_sec - before.tv_sec) * 1000000 + (now.tv_nsec - before.tv_nsec) / 1000);
    }
    before = now;
}
static int show_cost;
static void check_early(void)
{
    if (show_pictures) {
        const VideoPicture *p = early_picture();
        static int after;
        if (pads_read >= press_from && ++after > 24) { fflush(stdout); exit(0); }
        if (early_port_reads > 1000) printf("NOANSWER %lu\n", snes.frame);
        if (level >= 0 && snes.wram[GAME_AT_LEVEL] == (level & 0xFF) && game_where() == WHERE_LEVEL) printf("INLEVEL %lu\n", snes.frame);
        if (!logic_over) printf("LATE %lu\n", snes.frame);          /* loading, or the game lags */
        uint64_t h = 0;
        if (p) for (int y = 0; y < VIDEO_H_LINES; y++) h = mix(h, p->px[y], (size_t)p->w * 4);
        if (p) printf("PIC %lu %016llX", snes.frame, (unsigned long long)h); else printf("PIC %lu same", snes.frame);
        if (p) {                                             /* what it looks like: the mean brightness of 16 x 14 blocks */
            printf(" ");
            for (int b = 0; b < 224; b++) {
                unsigned sum = 0, w = (unsigned)p->w / 16;
                for (int y = 0; y < 16; y++) for (unsigned x = 0; x < w; x++) {
                    uint32_t c = p->px[b / 16 * 16 + y][(unsigned)b % 16 * w + x];
                    sum += (c >> 16 & 255) + (c >> 8 & 255) + (c & 255);
                }
                printf("%02X", sum / (16 * w * 3));
            }
        }
        if (p && show_pictures > 1) {
            printf(" ");
            for (int y = 0; y < VIDEO_H_LINES; y++) printf("%04X", (unsigned)(mix(0, p->px[y], (size_t)p->w * 4) >> 48));
        }
        printf("\n");
    }
    if (show_memory) {
        static int16_t sound[2 * 1024];
        uint8_t *b;
        int n = apu_take_samples(sound, 1024);
        uint64_t s = mix(0, sound, (size_t)n * 4);
        /* We are inside run_events() (timing.c), which works out next_event anew when it is done; until then the variable holds what is left of the
         * last time. So the hash gets the value it stands for. */
        extern uint64_t beam_event, irq_at;
        uint64_t left = next_event;
        next_event = beam_event < irq_at ? beam_event : irq_at;
        size_t size = state_save(&b, 0);
        next_event = left;
        printf("MEM %lu %016llX %d %016llX\n", snes.frame, (unsigned long long)mix(0, b, size), n, (unsigned long long)s);
        free(b);
    }
}

void frontend_vblank(void)
{
    static int span;
    if (show_pictures | show_memory) check_early();
    if (show_cost) cost_note();
    apu_show();
    /* tools/playcheck.py: one draw for each counted wait, whether the pads are read in this blank or not. The original still loads with the reading switched on where the C, which takes
     * no console time, has no blank: drawn there, every button after a set-up in C came one draw late ($0500, logic frame 1105 of level 1). */
    if (hash_every && (frame_by_wai || logic_over)) { waits++; counted = 1; random_input(waits); } else counted = 0;
    logic_over = 0;
    if (frames_max && (hash_every ? waits : snes.frame) >= frames_max && (!replay || replay_still)) { fflush(stdout); exit(0); }
    if (!shot_pending) return;
    char path[512];
    if (span) snprintf(path, sizeof path, "%s/%lu_%d.ppm", shot_dir, shot_pending, span);
    else snprintf(path, sizeof path, "%s/%lu.ppm", shot_dir, shot_pending);
    if (!video_write_ppm(path)) perror(path);
    if (getenv("SHOT_SPAN") && ++span < atoi(getenv("SHOT_SPAN"))) return;   /* debug: also the next frames */
    span = 0;
    shot_pending = 0;
}

/* the input of tools/lua/random_input.lua, for runs without Mesen */
static int use_random, lean_right, start_every = 180;
/* the low bits of this generator only count: 0, 1, 2, 3, 0 ... With 12 calls for each choice (RIGHT=1) the pad never changed at all, with 11 there were four pads. So the high ones are used. */
static uint32_t rnd(void) { rnd_in.state = (uint32_t)(((uint64_t)rnd_in.state * 1103515245u + 12345u) % 2147483648u); return rnd_in.state >> 16; }
static uint16_t drawn;                          /* what the pads show at the next reading */
static void random_input(unsigned long frame)
{
    static const uint16_t bit[10] = {0x0080, 0x8000, 0x0040, 0x4000, 0x0020, 0x0010, 0x0800, 0x0400, 0x0200, 0x0100};   /* a b x y l r up down left right */
    if (replay || !use_random || play_on || rec_on) return;
    if (rnd_in.left <= 0) {
        rnd_in.held = 0;
        for (int i = 0; i < 10; i++) if (rnd() % 4 == 0) rnd_in.held |= bit[i];
        if ((rnd_in.held & 0x0C00) == 0x0C00) rnd_in.held &= ~0x0400;
        if ((rnd_in.held & 0x0300) == 0x0300) rnd_in.held &= ~0x0100;
        if (lean_right && rnd() % 4 != 0) rnd_in.held = (rnd_in.held & ~0x0200) | 0x4100;
        rnd_in.left = 4 + (int)(rnd() % 30);
    }
    rnd_in.left--;
    drawn = rnd_in.held | (start_every && frame % (unsigned)start_every < 3 ? 0x1000 : 0);
}
/* tools/playcheck.py (HASH_EVERY): input and length count the times the game has waited for a frame, since a load takes less console time with readable C in place and may
 * end a video frame sooner */

/* ---- recordings of buttons (tools/play.py, docs/play.md) ----
 * A recording names the pads for each logic frame: entry n is what is held from the end of logic frame n until the end of logic frame n + 1 (before the first
 * one nothing is held). tools/lua/steps.lua's step `play` does the same in Mesen. Nothing but pads: no memory is written, except the level's number by
 * LEVEL at $8082AF, if the recording asks for one (as `room:n` of tools/pclockstep.py).
 *   REC=file (env): plays it, goes on for its TAIL frames without buttons, prints "END <logic frames> <$1C> <$3E> <$0575> ...", the states of the Kongs and the
 *                   types of objects that were there in a level ("STATES", "TYPES"), the levels' marks ("MARKS") and stops.
 *   PLAY=1 (env): tools/play.py searches. After each answer the program reads commands from stdin, at the checkpoint in the wai:
 *     W a:n ...            the bytes of WRAM that an answer shows
 *     R n p1 p2            hold these pads (hex) for n logic frames, then answer "F <logic frame> <video frame> <hex bytes>" at the next checkpoint (the
 *                          logic frame it names says how long they were really held)
 *     S k | L k n p1 p2 | D k ...  keep the machine in slot k | go back to slot k and then as R | forget slots
 *     B ... | T ...        many stretches in one exchange, below
 *     C a v                from now on count how often the word at a comes to the value v (a hit on a boss shows as an animation of its object); every answer
 *                          ends with that count, and it is kept and restored with the slots
 *     Q                    stop */
static uint16_t play_pad[2];
static struct { uint16_t pad[2]; } *rec;
static unsigned long rec_n, rec_tail;
static struct { uint8_t *b; size_t n; unsigned long logic; int level_step; unsigned count, last; } play_slot[4096];
static struct { unsigned a, n; } play_watch[64];
static int play_watches;

static void rec_load(const char *path)         /* "DKC1PLAY LEVEL <n or -1> TAIL <frames> PADS <1 or 2>", then lines "<pad 1> <pad 2> <logic frames>" (hex, hex, decimal); "WANT ..." is for tools/pclockstep.py */
{
    FILE *f = fopen(path, "r");
    char line[4096];
    unsigned long room = 0, count;
    unsigned p1, p2, pads;
    if (!f) { perror(path); exit(1); }
    if (!fgets(line, sizeof line, f) || sscanf(line, "DKC1PLAY LEVEL %ld TAIL %lu PADS %u", &level, &rec_tail, &pads) != 3) { fprintf(stderr, "%s: not a recording\n", path); exit(1); }
    snes_pad2 = pads == 2;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == 'W' || line[0] == '\n') continue;
        if (sscanf(line, "%x %x %lu", &p1, &p2, &count) != 3) { fprintf(stderr, "%s: not understood at \"%s\"\n", path, line); exit(1); }
        while (count--) {
            if (rec_n == room && !(rec = realloc(rec, (room = room * 2 + 4096) * sizeof *rec))) exit(1);
            rec[rec_n].pad[0] = (uint16_t)p1; rec[rec_n++].pad[1] = (uint16_t)p2;
        }
    }
    fclose(f);
    rec_on = 1;
}
static uint8_t rec_states[256], rec_types[256];     /* what was there at the end of a level's logic frame: states of the Kongs, types of all objects */
static void rec_frame(void)                 /* from hook_logic_done */
{
    if (snes.wram[0x1D] == 0xA9 && snes.wram[0x1C] == 0x8E) {           /* a level's frame (docs/dispatch.md: $1C = $A98E while the logic runs) */
        for (int o = 2; o <= 4; o += 2) if (snes.wram[0xD45 + o]) rec_states[snes.wram[0x1029 + o]] = 1;
        for (int o = 2; o < 0x74; o += 2) rec_types[snes.wram[0xD45 + o]] = 1;
    }
    if (logic_frames <= rec_n) { play_pad[0] = rec[logic_frames - 1].pad[0]; play_pad[1] = rec[logic_frames - 1].pad[1]; return; }
    play_pad[0] = play_pad[1] = 0;
    if (logic_frames < rec_n + rec_tail) return;
    printf("END %lu 1C=%04X 3E=%04X 0575=%04X 056F=%04X 051A=%04X\n", logic_frames, snes.wram[0x1C] | snes.wram[0x1D] << 8, snes.wram[0x3E] | snes.wram[0x3F] << 8,
           snes.wram[0x575] | snes.wram[0x576] << 8, snes.wram[0x56F] | snes.wram[0x570] << 8, snes.wram[0x51A] | snes.wram[0x51B] << 8);
    printf("STATES");
    for (int i = 0; i < 256; i++) if (rec_states[i]) printf(" %02X", i);
    printf("\nTYPES");
    for (int i = 1; i < 256; i++) if (rec_types[i]) printf(" %02X", i);
    printf("\nMARKS ");                     /* $0583 + level: bit 0 = finished */
    for (int i = 0; i < 0xE6; i++) printf("%02X", snes.wram[0x583 + i]);
    printf("\n");
    fflush(stdout);
    exit(0);
}
static void play_answer(void)
{
    printf("F %lu %lu ", logic_frames, snes.frame);
    for (int i = 0; i < play_watches; i++) for (unsigned k = 0; k < play_watch[i].n; k++) printf("%02X", snes.wram[(play_watch[i].a + k) & 0x1FFFF]);
    if (play_on) printf(" %u", play_count);
    printf("\n");
    fflush(stdout);
}
/* B <slot or -1> <lives> <two Kongs: 0, 1> {n p1 p2 <slot or -1>}...: go back to a slot (or go on), then one stretch of buttons after the other, the machine kept in the stretch's slot at its
 * end; one answer for each, then "." - or "!" when it stopped early, because the game left the level's frames or the bright picture, a life or a Kong went, or the Kong
 * who is played got into one of the states named by "T ss ss ..." (hex). So a search needs one exchange for many stretches (each costs two waits for the processor). */
static struct { long n; unsigned p1, p2; int slot; } play_q[256];
static int play_qn, play_qpos = -1;
static uint8_t play_stop[256];
static unsigned play_lives, play_two;
static unsigned ww(unsigned a) { return snes.wram[a] | snes.wram[a + 1] << 8; }
static int play_stopped(void)
{
    unsigned k = ww(0x56F) == 2 ? 4 : 2, state = ww(0x1029 + k);
    return ww(0x1C) != 0x80A9 || (ww(0x51A) & 0xFF) != 0x0F || ww(0x575) != play_lives || (ww(0x579) & 1) < play_two || state > 0xFF || play_stop[state]
        || (state == 0x11 && ww(0x10D1 + k) == 0x10);
}
static void play_keep(unsigned k, uint32_t resume_pc)
{
    free(play_slot[k].b);
    play_slot[k].n = state_save(&play_slot[k].b, resume_pc);
    play_slot[k].logic = logic_frames; play_slot[k].level_step = level_step; play_slot[k].count = play_count; play_slot[k].last = play_count_last;
}
static void play_checkpoint(uint32_t resume_pc)
{
    static char line[8192];
    unsigned k, p1, p2;
    long n;
    int used;
    if (play_left > 0) return;
    play_answer();
    if (play_qpos >= 0) {
        int stop = play_stopped();
        if (!stop && play_q[play_qpos].slot >= 0) play_keep((unsigned)play_q[play_qpos].slot, resume_pc);
        if (!stop && ++play_qpos < play_qn) { play_left = play_q[play_qpos].n; play_pad[0] = (uint16_t)play_q[play_qpos].p1; play_pad[1] = (uint16_t)play_q[play_qpos].p2; return; }
        play_qpos = -1;
        printf(stop ? "!\n" : ".\n");
        fflush(stdout);
    }
    while (fgets(line, sizeof line, stdin)) {
        if (sscanf(line, "R %ld %x %x", &n, &p1, &p2) == 3 && n > 0) { play_left = n; play_pad[0] = (uint16_t)p1; play_pad[1] = (uint16_t)p2; return; }
        if (line[0] == 'B') {
            int from = -1;
            char *p = line + 1;
            if (sscanf(p, " %d %u %u%n", &from, &play_lives, &play_two, &used) != 3 || from >= 4096 || (from >= 0 && !play_slot[from].b)) { printf("NO\n"); fflush(stdout); continue; }
            p += used;
            for (play_qn = 0; play_qn < 256 && sscanf(p, " %ld %x %x %d%n", &play_q[play_qn].n, &play_q[play_qn].p1, &play_q[play_qn].p2, &play_q[play_qn].slot, &used) == 4; p += used)
                if (play_q[play_qn].n > 0 && play_q[play_qn].slot < 4096) play_qn++;
            if (!play_qn) { printf("NO\n"); fflush(stdout); continue; }
            play_qpos = 0;
            play_left = play_q[0].n; play_pad[0] = (uint16_t)play_q[0].p1; play_pad[1] = (uint16_t)play_q[0].p2;
            if (from >= 0) {
                logic_frames = play_slot[from].logic; level_step = play_slot[from].level_step; play_count = play_slot[from].count; play_count_last = play_slot[from].last;
                state_load(play_slot[from].b, play_slot[from].n);
            }
            return;
        }
        if (sscanf(line, "S %u", &k) == 1 && k < 4096) {
            play_keep(k, resume_pc);
            printf(play_slot[k].b ? "OK\n" : "NO\n");
        } else if (sscanf(line, "L %u %ld %x %x", &k, &n, &p1, &p2) == 4 && k < 4096 && play_slot[k].b && n > 0) {
            play_left = n; play_pad[0] = (uint16_t)p1; play_pad[1] = (uint16_t)p2;
            logic_frames = play_slot[k].logic; level_step = play_slot[k].level_step; play_count = play_slot[k].count; play_count_last = play_slot[k].last;
            state_load(play_slot[k].b, play_slot[k].n);
            printf("NO\n");
        } else if (line[0] == 'D') {
            for (char *p = line + 1; sscanf(p, " %u%n", &k, &used) == 1; p += used) if (k < 4096) { free(play_slot[k].b); play_slot[k].b = NULL; }
            printf("OK\n");
        } else if (sscanf(line, "C %x %x", &p1, &p2) == 2) {
            play_count_at = p1 & 0x1FFFF; play_count_value = p2; play_count = 0; play_count_last = p2;
            printf("OK\n");
        } else if (line[0] == 'T') {
            memset(play_stop, 0, sizeof play_stop);
            for (char *p = line + 1; sscanf(p, " %x%n", &k, &used) == 1; p += used) play_stop[k & 0xFF] = 1;
            printf("OK\n");
        } else if (line[0] == 'W') {
            play_watches = 0;
            for (char *p = line + 1; play_watches < 64 && sscanf(p, " %x:%u%n", &play_watch[play_watches].a, &play_watch[play_watches].n, &used) == 2; p += used) play_watches++;
            printf("OK\n");
        } else if (line[0] == 'Q') break;
        else printf("NO\n");
        fflush(stdout);
    }
    fflush(stdout);
    exit(0);
}
void frontend_joypad(void)
{
    if (play_on || rec_on) { snes.joy[0] = play_pad[0]; snes.joy[1] = play_pad[1]; return; }
    if (!hash_every) random_input(snes.frame);
    if (!replay && use_random && (!hash_every || counted)) snes.joy[0] = drawn;
    if (!replay) press_buttons();
}
/* LEVEL (tools/lua/random_input.lua): the first level that is loaded is this one instead of the one the map chose */
int hook_mode_change_waits(void) { return level >= 0 && !level_step; }      /* pc/src/native.c: the interpreter has no hooks */
void hook_mode_change(void)
{
    if (early_running) return;
    if (level < 0 || level_step) return;
    level_step = 1;
    snes.wram[0x3E] = level & 0xFF; snes.wram[0x3F] = level >> 8 & 0xFF;
}

/* replay "POKE <from frame> <wram addr> <value>" lines: the RAM pokes the Mesen scenario applied at the
 * start of every frame from <from> on (tools/lua/random_input.lua POKES / POKE_FROM) */
static struct { unsigned long from; unsigned addr, val; } pokes[16];
static int npokes;
/* "LP <logic frame> <wram addr> <byte>" lines: what a scenario's steps wrote after that logic frame (tools/lua/steps.lua) */
static struct { unsigned long at; unsigned addr, val; } *lpokes;
static size_t nlpokes;
static void apply_lpokes(void)
{
    for (; lpoke_next < nlpokes && lpokes[lpoke_next].at <= logic_frames; lpoke_next++)
        snes.wram[lpokes[lpoke_next].addr & 0x1FFFF] = lpokes[lpoke_next].val;
}
/* APU_LOG=n (env): every n frames, "APU <frame> <SPC RAM hash> <DSP register hash> <echo buffer hash> <hash of the RAM that has never been echo buffer>":
 * the sound driver's state (RAM without the I/O registers and the echo buffer), all 128 registers of the DSP, and separately what the DSP writes by itself, the
 * echo buffer (the same as tools/lua/apu_log.lua). Shown at both moments of a frame at which both programs' sound CPUs stand at a known clock:
 *   "APU"   when line 225 begins (frontend_vblank): with --parity the SPC has just been caught up to the clock of that line's start, as Mesen2's has
 *           (apu_glue.c, apu_sync_line), without the game having touched a port (found by dkc1);
 *   "APU0"  at line 0 behind it: the second catch-up (timing.c, unit_end) has brought it to the end of the CPU's instruction that crossed into line 225, and
 *           the game's NMI has usually talked to it since. A program without the second catch-up differs here (dkc3's finding on the board, 2026-12-25).
 * Without --parity: as far as the SPC has been run by then. The frame's number is in both the one that line 0 has. */
const uint8_t *apu_debug_ram(void), *apu_debug_dsp(void);
uint8_t *apu_debug_ram_w(void);
void apu_debug_dsp_write(uint8_t adr, uint8_t val);
static unsigned long apu_log;
static long apu_dump[64], apu_dumps;      /* APU_DUMP=frame[,frame...]: "APUDUMP <hex SPC RAM><hex DSP regs>" in each, in rising order (tools/lua/apu_log.lua takes one) */
static int apu_dump_next;
/* APU_POKE=frame:kind:address:value[,...] (kind r = the sound CPU's memory, d = a register of the sound chip, through the chip's write): written at the
 * moment of the look at line 225 in that frame, behind the look; tools/lua/apu_log.lua does the same in Mesen2 at the same clock of the sound CPU. For constructed cases only. */
static struct { long frame; int kind; unsigned addr, val; } apu_poke[1024];
static int apu_pokes;
static uint8_t apu_was_echo[0x10000];       /* every frame, at line 225: where the sound chip may write now */
static void apu_print(const char *tag, long frame)
{
    const uint8_t *r = apu_debug_ram(), *d = apu_debug_dsp();
    unsigned echo = d[0x6D] << 8, echo_end = echo + (d[0x7D] & 15 ? (d[0x7D] & 15) * 2048 : 4);
    uint32_t hr = 0, he = 0, hd = 0, hn = 0;
    for (unsigned i = 0; i < 0x10000; i++) {
        if (i >= 0xF0 && i <= 0xFF) continue;               /* I/O registers */
        int in_echo = (i >= echo && i < echo_end) || (echo_end > 0x10000 && i < echo_end - 0x10000);
        if (!apu_was_echo[i]) hn = hn * 31 + r[i];
        if (in_echo) he = he * 31 + r[i]; else hr = hr * 31 + r[i];
    }
    for (int i = 0; i < 0x80; i++) hd = hd * 31 + d[i];     /* ENVX and OUTX, too */
    printf("%s %ld %08X %08X %08X %08X\n", tag, frame, hr, hd, he, hn);
}
static void apu_show(void)          /* frontend_vblank: line 225 has begun */
{
    if (!apu_log && !apu_dumps && !apu_pokes) return;
    long frame = (long)snes.frame + (sw[SW_CYCLE_TIMING] != 0);       /* parity: the counter goes on at line 0; otherwise it has already */
    while (apu_dump_next < apu_dumps && apu_dump[apu_dump_next] < frame) apu_dump_next++;
    if (apu_dump_next < apu_dumps && apu_dump[apu_dump_next] == frame) {
        printf("APUDUMP ");
        for (int i = 0; i < 0x10000; i++) printf("%02X", apu_debug_ram()[i]);
        for (int i = 0; i < 0x80; i++) printf("%02X", apu_debug_dsp()[i]);
        printf("\n");
    }
    if (apu_log) {
        const uint8_t *d = apu_debug_dsp();
        unsigned echo = d[0x6D] << 8, echo_end = echo + (d[0x7D] & 15 ? (d[0x7D] & 15) * 2048 : 4);
        if (!(d[0x6C] & 0x20)) for (unsigned i = echo; i < echo_end; i++) apu_was_echo[i & 0xFFFF] = 1;
        if (frame % (long)apu_log == 0) apu_print("APU", frame);
    }
    for (int i = 0; i < apu_pokes; i++) if (apu_poke[i].frame == frame) {
        if (apu_poke[i].kind == 'r') apu_debug_ram_w()[apu_poke[i].addr & 0xFFFF] = (uint8_t)apu_poke[i].val;
        else apu_debug_dsp_write(apu_poke[i].addr & 0x7F, (uint8_t)apu_poke[i].val);
    }
}

static void apply_pokes(void);
static void line0_hook(void)
{
    if (npokes) apply_pokes();
    if (apu_log && sw[SW_CYCLE_TIMING] && snes.frame % apu_log == 0) apu_print("APU0", (long)snes.frame);     /* the second moment (parity only: the beam's line 0) */
}

static void apply_pokes(void)
{
    for (int i = 0; i < npokes; i++)
        if (snes.frame >= pokes[i].from) snes.wram[pokes[i].addr & 0x1FFFF] = pokes[i].val;
}

/* a line the program does not know: never play on with other input than the original had */
static void replay_unknown(void)
{
    char line[64] = "";
    if (!fgets(line, sizeof line, replay)) return;
    line[strcspn(line, "\n")] = 0;
    fprintf(stderr, "replay file: not understood at \"%s\" (is the program older than tools/pclockstep.py?)\n", line);
    fflush(stdout);
    exit(1);
}

/* replay: the joypad values the real game read, in order (one per read of JOY1L) */
static void replay_joy(void)
{
    unsigned j1, j2;
    if (fscanf(replay, " J %x %x", &j1, &j2) == 2) { snes.joy[0] = j1; snes.joy[1] = j2; press_buttons(); }
    else if (!feof(replay)) replay_unknown();
}

int main(int argc, char **argv)
{
    profile_init(&argc, argv, 0);           /* headless: parity unless asked otherwise */
    if (argc < 2) { fprintf(stderr, "usage: %s [--parity|--enhanced] <rom.sfc or assets folder> [replay.txt]\n       %s --import <rom.sfc> <folder>\n", argv[0], argv[0]); return 1; }
    static uint8_t rom[0x400000];
    static char sram_hex[4097];             /* replay: "SRAM <hex>", the battery memory at the start */
    /* start (from ../dkc2/pc/src/main.c): the game's data from a folder of asset files, or those files written from a ROM. With a ROM as before nothing of this runs. */
    char why[1400];
    bool import = argc == 4 && !strcmp(argv[1], "--import");
    bool image = argc == 4 && !strcmp(argv[1], "--image");
    if (import || image) argv++;
    if (!import && GAME_ASSETS && assets_there(argv[1])) {
        if (!assets_load(argv[1], rom, why, sizeof why)) { fprintf(stderr, "%s\n", why); return 1; }
    } else {
        FILE *f = fopen(argv[1], "rb");
        if (!f) { perror(argv[1]); return 1; }
        size_t size = fread(rom, 1, sizeof rom, f);
        uint8_t rest[513];
        size_t more = import ? fread(rest, 1, sizeof rest, f) : 0;
        fclose(f);
        if (more == 512) { memmove(rom, rom + 512, sizeof rom - 512); memcpy(rom + sizeof rom - 512, rest, 512); }      /* a copier's header */
        else if (more) size += more;
        if (size != sizeof rom) { fprintf(stderr, "expected a 4 MiB ROM without a copier header\n"); return 1; }
    }
    if (image) {
        FILE *f = fopen(argv[2], "wb");
        if (!f || fwrite(rom, 1, sizeof rom, f) != sizeof rom || fclose(f)) { perror(argv[2]); return 1; }
        return 0;
    }
    if (import) {                           /* only the ROM this program is for: what is written must be the game */
        char sum[41];
        sha1_text(rom, sizeof rom, sum);
        if (strcmp(sum, GAME_ROM_SHA1)) { game_rom_trouble(rom, argv[1], why, sizeof why); fprintf(stderr, "%s\n", why); return 1; }
        if (assets_install(rom, argv[2], why, sizeof why)) return 0;
        fprintf(stderr, "%s\n", why); return 1;
    }
    /* end of start */
    if (argc > 2) {
        if (!(replay = fopen(argv[2], "r"))) { perror(argv[2]); return 1; }
        if (fscanf(replay, "LOGIC %lu", &replay_logic) != 1) { fprintf(stderr, "bad replay file\n"); return 1; }
        if (fscanf(replay, " LEVEL %ld", &level) != 1) { fprintf(stderr, "bad replay file\n"); return 1; }
        while (npokes < 16 && fscanf(replay, " POKE %lu %x %x", &pokes[npokes].from, &pokes[npokes].addr, &pokes[npokes].val) == 3)
            npokes++;
        unsigned pads;
        if (fscanf(replay, " CONTROLLERS %u", &pads) == 1) snes_pad2 = pads == 2;
        if (fscanf(replay, " SRAM %4096s", sram_hex) == 1 && strlen(sram_hex) != 4096) { fprintf(stderr, "bad replay file\n"); return 1; }
        size_t room = 0;
        for (;;) {
            if (nlpokes == room) lpokes = realloc(lpokes, (room = room * 2 + 1024) * sizeof *lpokes);
            if (!lpokes || fscanf(replay, " LP %lu %x %x", &lpokes[nlpokes].at, &lpokes[nlpokes].addr, &lpokes[nlpokes].val) != 3) break;
            nlpokes++;
        }
        int c = fgetc(replay);                              /* only pads from here on */
        while (c == '\n' || c == ' ') c = fgetc(replay);
        if (c != EOF) { ungetc(c, replay); if (c != 'J') replay_unknown(); }
        frame_start_hook = line0_hook;
        joy_read_hook = replay_joy;
    }

#ifdef PC_TRACE
    if (getenv("TRACE")) sscanf(getenv("TRACE"), "%llu,%llu", &trace_from, &trace_to);
#endif
#ifdef PC_COVER
    atexit(cover_write);
#endif
    if (getenv("SEED")) { rnd_in.state = strtoul(getenv("SEED"), NULL, 10); use_random = 1; }
    if (getenv("RIGHT")) lean_right = 1;
    if (getenv("LEVEL") && !replay) level = atol(getenv("LEVEL"));
    replay_still = getenv("STILL") != NULL;
    if (getenv("FRAMES")) frames_max = strtoul(getenv("FRAMES"), NULL, 10);
    if (getenv("HASH_EVERY")) hash_every = strtoul(getenv("HASH_EVERY"), NULL, 10);
    if (getenv("DUMP_AT")) dump_at = atol(getenv("DUMP_AT"));
    if (getenv("APU_LOG")) apu_log = atol(getenv("APU_LOG"));
    if (!profile_parity) {                      /* tools/check_early.py; nothing of it exists in parity mode */
        early_on = (getenv("EARLY") && atoi(getenv("EARLY")));
        early_go_on = !early_on || atoi(getenv("EARLY")) != 3;
        video_all_sprites = getenv("ALL_SPRITES") && atoi(getenv("ALL_SPRITES"));
    }
    show_memory = getenv("MEMORY") != NULL;
    if (getenv("COST")) { show_cost = video_on = 1; atexit(cost_report); }
    if (getenv("PICTURES")) { video_on = 1; show_pictures = atoi(getenv("PICTURES")); }
    if (getenv("QUIET")) quiet_from = strtoul(getenv("QUIET"), NULL, 10);
    if (getenv("PRESS")) { char *p = getenv("PRESS"); press_from = strtoul(p, &p, 10); if (*p == ':') press_what = (unsigned)strtoul(p + 1, NULL, 16); }
    for (char *p = getenv("APU_DUMP"); p && *p && apu_dumps < 64; ) {
        apu_dump[apu_dumps++] = strtol(p, &p, 10);
        if (*p == ',') p++; else break;
    }
    for (char *p = getenv("APU_POKE"); p && *p; ) {         /* a write that is not understood or has no room is an error, never a shorter test */
        char *q = p;
        if (apu_pokes == 1024) { fprintf(stderr, "APU_POKE: more than 1024 writes\n"); return 2; }
        apu_poke[apu_pokes].frame = strtol(p, &p, 10);
        if (p == q || *p != ':' || (p[1] != 'r' && p[1] != 'd') || p[2] != ':') { fprintf(stderr, "APU_POKE: not understood at \"%.20s\"\n", q); return 2; }
        apu_poke[apu_pokes].kind = p[1];
        apu_poke[apu_pokes].addr = (unsigned)strtoul(p + 3, &p, 16);
        if (*p != ':') { fprintf(stderr, "APU_POKE: not understood at \"%.20s\"\n", q); return 2; }
        apu_poke[apu_pokes].val = (unsigned)strtoul(p + 1, &p, 16);
        apu_pokes++;
        if (*p == ',') p++; else if (*p) { fprintf(stderr, "APU_POKE: not understood at \"%.20s\"\n", q); return 2; }
    }
    if (getenv("STATE_TEST")) {
        char *p = getenv("STATE_TEST");
        st_at = strtoul(p, &p, 10);
        if (*p == ',') st_len = strtoul(p + 1, NULL, 10);
        if (st_len > 4096) st_len = 4096;
        checkpoint_hook = state_test_checkpoint;
    }
    if ((shot_dir = getenv("SHOT_DIR"))) {
        video_on = 1;
        if (getenv("SHOT_EVERY")) shot_every = atol(getenv("SHOT_EVERY"));
        for (char *p = getenv("SHOT_AT"); p && *p && nshot_at < 256; ) {
            shot_at[nshot_at++] = strtoul(p, &p, 10);
            if (*p == ',') p++; else break;
        }
    }
    if (getenv("PEEK")) {                       /* PEEK=a:n,a:n (hex:decimal): "F <logic frame> <video frame> <hex>" of these bytes of WRAM after every logic frame, with any input */
        for (char *p = getenv("PEEK"); play_watches < 64 && sscanf(p, "%x:%u", &play_watch[play_watches].a, &play_watch[play_watches].n) == 2; ) {
            play_watches++;
            if (!(p = strchr(p, ','))) break;
            p++;
        }
        peek_on = 1;
    }
    if (getenv("REC") && !replay) rec_load(getenv("REC"));
    if (getenv("PLAY") && !replay && !rec_on) { play_on = 1; checkpoint_hook = play_checkpoint; snes_pad2 = getenv("PADS") && atoi(getenv("PADS")) == 2; }
    native_init();
    if (native_mode && sw[SW_CYCLE_TIMING]) { fprintf(stderr, "NATIVE needs --enhanced: readable C takes no console time\n"); return 1; }
    snes_init(rom, sizeof rom);
    for (int i = 0; i < 2048 && *sram_hex; i++) sscanf(sram_hex + 2 * i, "%2hhx", &snes.sram[i]);
    if (getenv("APU_VOLUMES")) {                            /* APU_VOLUMES=music,effects in %: the two volumes of the window program, to show that nothing the console can read knows of them */
        void apu_set_volumes(double tune, double effects);
        double tune, effects;
        if (sscanf(getenv("APU_VOLUMES"), "%lf,%lf", &tune, &effects) != 2) { fprintf(stderr, "APU_VOLUMES: two numbers with a comma\n"); return 2; }
        apu_set_volumes(tune / 100, effects / 100);
    }
    timing_set_mode(sw[SW_CYCLE_TIMING]);
    game_top(rom[0xFFFC] | rom[0xFFFD] << 8);            /* the reset vector */
    return 0;
}

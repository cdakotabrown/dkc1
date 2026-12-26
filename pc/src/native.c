/* Readable C (c/) in place of the original's routines, and the check that both do the same.
 *
 * NATIVE=1      every routine that has a NATIVE line runs as C.
 * NATIVE=check  the original stays in charge. When it enters such a routine: the original is run first, instruction by instruction, to its return;
 *               the machine is put back; the C runs on the same state; then ALL of WRAM, SRAM, VRAM, CGRAM, OAM, the picture and DMA registers, S, D,
 *               DB, the widths, the named results, and every write to the hardware in its order must be equal. Only stack bytes below the routine's
 *               own stack pointer are left out: nothing can read them but the next push. The game goes on with the original's result.
 * NATIVE_FUZZ=n after a real call, n more with 1 to 4 of the values changed that the original READ from WRAM or got in A, X, Y. States on which the
 *               original itself fails (crash, no return within the limit) are counted as "impossible", not as passed.
 * Works without cycle timing only (--enhanced): C takes no time.
 *
 * Routines that leave (JMP, RTS_OR_JMP, RTL_OR_JMP in the NATIVE line; idea, names and leave_to() from ../dkc2): the C may end with leave_to(place), however deep. In the comparison
 * the original runs to its return or to the first LEAVING PLACE it reaches, and the place is compared like S and everything else. Leaving places are the `wai` of a frame, and the
 * entry of every NATIVE line of the kinds GO and JMP: no code that gets there ever returns to who called it. (../dkc2 has no kind GO and keeps a list of places instead.) */
#ifdef _WIN32            /* there the check (NATIVE=check) has no time limit, and a jump out of a memory fault is not promised */
#define sigjmp_buf jmp_buf
#define sigsetjmp(buf, mask) setjmp(buf)
#define siglongjmp longjmp
#define SIGVTALRM SIGTERM
#else
#include <sys/time.h>
#endif
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "statehandler.h"
#include "cpu.h"
#include "savestate.h"
#include "snes.h"
#include "native.h"

int native_mode;
int bus_watch;
extern uint16_t dead_top; extern int dead_read; void rehearsal_begins(void);       /* bus.c */
extern int nmi_hold;                        /* timing.c */
extern int stack_watch; extern uint32_t stack_dead_read, stack_dead_pc; void stack_watch_begins(void);      /* bus.c: the original reads the free stack */
static uint8_t *is_native;                  /* by ROM offset: a quick look before the table */
typedef struct { unsigned long calls, forced, checked, changed, fuzzed, impossible, fails, lost; uint8_t off; } Stat;
static Stat *stat;
static unsigned long samples = 400, fuzz_n, force_n;
static uint32_t rng = 12345;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

/* ---- what the bus tells ---- */
#define NREADS 4096
static uint32_t reads[NREADS]; static int nreads;
static uint8_t read_seen[0x20800];                                      /* from 0x20000 on: the battery memory */
typedef struct { uint32_t a; uint8_t v; } Wr;
#define NWR 200000
static Wr *wr_log[2]; static int wr_n[2], wr_side;
void bus_note_read(uint32_t a) { if (!read_seen[a] && nreads < NREADS) { read_seen[a] = 1; reads[nreads++] = a; } }
/* A call that does not come back (it ends the level, say) is wound back and made again by the game itself: the sound CPU must not have heard the first try, or it waits for ever for the rest of
   what was sent, and the game for its answer. So its state is kept at the first touch of its ports in a call of the game, and put back if that call is lost. */
void apu_glue_state(StateHandler *sh);
static int real_call; static StateHandler *sound_was;
static void keep_sound(void) { if (real_call && !sound_was) { sound_was = sh_init(true, NULL, 0); apu_glue_state(sound_was); } }
static void sound_back(int lost)
{
    real_call = 0;
    if (!sound_was) return;
    if (lost) { StateHandler *sh = sh_init(false, sound_was->data, sound_was->offset); apu_glue_state(sh); sh_free(sh); }
    sh_free(sound_was); sound_was = NULL;
}
void bus_note_write(uint32_t a, uint8_t v) { if (a >= 0x2140 && a < 0x2180) keep_sound(); if (wr_n[wr_side] >= NWR) cpu_fail("check: more hardware writes than can be kept", g_pc); wr_log[wr_side][wr_n[wr_side]] = (Wr){a, v}; wr_n[wr_side]++; }

/* the answers of the sound CPU: the C gets the ones the original got (bus_watch 8) */
#define NPORTS 1000000
static uint8_t ports[NPORTS]; static int nports, port_at;
int bus_port_read(uint8_t *v, int have)
{
    keep_sound();
    if (have) {
        if (nports >= NPORTS) cpu_fail("check: more answers of the sound CPU than can be kept", g_pc);     /* a failure, never a shorter comparison */
        ports[nports++] = *v;
        return 0;
    }
    if (!(bus_watch & 8)) return 0;
    if (port_at >= nports) cpu_fail("check: the C reads the sound ports more often than the original", g_pc);
    *v = ports[port_at++];
    return 1;
}

/* ---- the machine, saved and put back ---- */
typedef struct { Snes s; Cpu c; uint64_t mclk, next_event; uint32_t pc; } Machine;
static Machine before, truth;
static void keep(Machine *m) { m->s = snes; m->c = cpu; m->mclk = mclk; m->next_event = next_event; m->pc = g_pc; }
static void put(const Machine *m) { snes = m->s; cpu = m->c; mclk = m->mclk; next_event = m->next_event; g_pc = m->pc; }

/* A recording gives a line of buttons for each time the game reads the pads (twice in read_pads). A call of the game under comparison takes its lines once, on the original's side; the C gets the same
   ones, and has to read as often. If the call is lost, the game makes it again and gets them again. Without this the buttons come later and later (2026-12-24: "brk executed" in the recordings of the
   shops, when read_pads was compared). */
#define NJOY 64
static uint16_t joy_line[NJOY][2], joy_owed[NJOY][2];       /* of this call; of a lost one, to be given again */
static int njoy, joy_at, nowed;
int joy_read_now(void)
{
    if (bus_watch & 4) {                        /* invented values (then there are no lines), or the C's side */
        if (joy_at < njoy) memcpy(snes.joy, joy_line[joy_at], sizeof joy_line[0]);
        joy_at++;
        return 0;
    }
    if (!bus_watch && !nowed) return 1;
    if (nowed) { memcpy(snes.joy, joy_owed[0], sizeof joy_owed[0]); nowed--; memmove(joy_owed[0], joy_owed[1], nowed * sizeof joy_owed[0]); }
    else joy_read_hook();
    if (bus_watch) {
        if (njoy >= NJOY) cpu_fail("check: more reads of the pads than can be kept", g_pc);
        memcpy(joy_line[njoy++], snes.joy, sizeof joy_line[0]);
    }
    return 0;
}
static void joy_lost(void)                      /* what the call has taken goes before what is still owed */
{
    if (njoy + nowed > NJOY) { fprintf(stderr, "check: too many buttons of lost calls\n"); exit(2); }
    memmove(joy_owed[njoy], joy_owed[0], nowed * sizeof joy_owed[0]); memcpy(joy_owed[0], joy_line[0], njoy * sizeof joy_line[0]);
    nowed += njoy; njoy = 0;
}

static sigjmp_buf out;
static volatile int guarded; static const char *why; static char why_buf[128];
extern int (*cpu_fail_hook)(const char *what, uint32_t pc);
static int on_cpu_fail(const char *what, uint32_t pc)
{
    if (!guarded) return 0;
    snprintf(why_buf, sizeof why_buf, "%s at $%06X", what, pc); why = why_buf;
    siglongjmp(out, 1);
}
/* seconds of computing, not of the clock on the wall: on a busy computer a right routine would fail */
#ifdef _WIN32
static void time_limit(int seconds) { (void)seconds; }
#else
static void time_limit(int seconds) { struct itimerval t = { { 0, 0 }, { seconds, 0 } }; setitimer(ITIMER_VIRTUAL, &t, NULL); }
#endif
static void on_signal(int sig)
{
    if (!guarded) { signal(sig, SIG_DFL); raise(sig); return; }
    why = sig == SIGVTALRM ? "no end within a second" : "memory fault"; siglongjmp(out, 1);
}

static const Native *find(uint32_t pc)
{
    int lo = 0, hi = native_count - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (native_table[m].addr == pc) return &native_table[m]; if (native_table[m].addr < pc) lo = m + 1; else hi = m - 1; }
    return NULL;
}
static uint32_t return_address(int ret)     /* of the routine just entered */
{
    if (ret == 0) return (snes.wram[0x5A9] | snes.wram[0x5AA] << 8 | (uint32_t)snes.wram[0x5AB] << 16);   /* objects: jml [$05A9] */
    uint16_t r = snes.wram[(cpu.s + 1) & 0x1FFF] | snes.wram[(cpu.s + 2) & 0x1FFF] << 8;
    uint8_t k = ret == 3 ? snes.wram[(cpu.s + 3) & 0x1FFF] : cpu.k;
    return (uint32_t)k << 16 | (uint16_t)(r + 1);
}
enum { GO = 4, IRQ = 5 };                   /* c/game.h: routines that never return; their C sets g_pc, cpu.k and cpu.s */
#define NEVER(n) ((n)->ret == GO || (n)->ret == IRQ)
enum { NATIVE_SANDBOX = 3 };                /* native_mode while the C of such a routine is compared and has called original(): the labels still ask native_call() */
static int inside_original;                 /* C is waiting for a routine of the original to return */
static jmp_buf *leave_jmp;                  /* the innermost C in progress that may leave with leave_to(); NULL: none */
static int c_left;                          /* the last run_c ended with leave_to() */
static int c_gone;                          /* the C under comparison has left through original(): it is over where that got to */
enum { LEAVES = 8 };                        /* in Native.ret: JMP 8, RTS_OR_JMP 10, RTL_OR_JMP 11: may end with leave_to(); the low bits are the bytes of the return address, 0: it never returns */
#define MAY_LEAVE(n) ((n)->ret & LEAVES)
#define RETURNS(n) (!NEVER(n) && (!MAY_LEAVE(n) || ((n)->ret & 3)))
static int popped(const Native *n) { return NEVER(n) ? 0 : n->ret & 3; }        /* bytes of the return address that the routine takes off the stack */
static const Native *left_for(uint32_t pc)  /* the GO or JMP routine whose entry is a leaving place */
{
    const Native *o = is_native[pc & 0x3FFFFF] == 1 ? find(pc | 0x800000) : NULL;
    return o && (o->ret == GO || o->ret == LEAVES) ? o : NULL;
}
void leave_to(uint32_t place)               /* called by the C: the game goes on at a leaving place, in the bank that runs or in the one named */
{
    if (!leave_jmp) cpu_fail("leave_to() in a routine whose NATIVE line does not say JMP", place);
    if (!left_for(place) && snes.rom[place & 0x3FFFFF] != 0xCB) cpu_fail("leave_to(): not a leaving place", place);
    if ((cpu.k ^ place >> 16) & 0x7F) cpu.k = place >> 16;              /* the start runs in $00, the mirror of $80 */
    g_pc = (uint32_t)cpu.k << 16 | (place & 0xFFFF);
    longjmp(*leave_jmp, 1);
}
static void run_c(const Native *n)
{
    if (!MAY_LEAVE(n) && n->ret != GO) {
        uint32_t back = n->ret == IRQ ? 0 : return_address(n->ret);
        n->fn();
        if (n->ret != IRQ) { cpu.s += n->ret; cpu.k = back >> 16; g_pc = back; }
        return;
    }
    /* leave_to() comes back here from any depth. The C keeps no state of its own, so the C functions in between can be dropped as the original drops its return addresses. A GO
     * routine may use it, too, in place of jump_to() and a return through all its functions (c/frames.h). */
    int mode = native_mode, watch = bus_watch, waiting = inside_original;
    uint32_t back = RETURNS(n) ? return_address(popped(n)) : 0;
    jmp_buf here, *outer = leave_jmp;
    leave_jmp = &here;
    if (setjmp(here)) {
        leave_jmp = outer; native_mode = mode; bus_watch = watch; inside_original = waiting;
        c_left = 1;
        return;
    }
    c_left = 0;
    n->fn();
    leave_jmp = outer; c_left = 0;
    if (n->ret == GO) return;
    if (!back) cpu_fail("the C returns, but its NATIVE line says JMP: it must end with leave_to()", n->addr);
    cpu.s += popped(n); cpu.k = back >> 16; g_pc = back;
}
/* the original, one instruction after the other, to its return; 0 = it did not come back */
uint8_t *native_cover;                      /* by ROM offset: instructions of the original that ran in a comparison (NATIVE_COVER=file) */
static int new_path;                        /* the last run reached some for the first time */
/* The limits in the original's code: every cmp, cpx, cpy that the last run met, by how much the number was away from the limit, and whether it was exactly on it. In native_cover: 1 the
 * instruction ran, 2 it is a limit, 4 it was met exactly in a run that was compared, 8 it ran in a run that was compared (not one that broke an ASSUME), 16 in the last run. An "off by one" in the C shows only there. */
enum { LIMITS = 256 };
typedef struct { uint32_t at; uint16_t away; uint8_t hit, byte; } Limit;
static Limit lim[LIMITS]; static int nlim;
enum { PENDING = 8192 };
static uint32_t pending[PENDING]; static int npending;      /* what the last run reached and no compared run has: news only when the comparison counts */
static uint16_t lim_index[0x400000 / 2]; static uint8_t *lim_tries;
extern int cmp_n; extern uint16_t cmp_log[128][4];
static int compares(uint8_t op)             /* 1 A, 2 X, 3 Y */
{
    switch (op) {
    case 0xC9: case 0xC5: case 0xCD: case 0xDD: case 0xD9: case 0xD5: case 0xC1: case 0xD1: case 0xD2: case 0xC7: case 0xD7: case 0xCF: case 0xDF: case 0xC3: case 0xD3: return 1;
    case 0xE0: case 0xE4: case 0xEC: return 2;
    case 0xC0: case 0xC4: case 0xCC: return 3;
    }
    return 0;
}
/* `sbc` and `adc` with a branch on the sign or the carry behind them are comparisons, too: the limit is the result 0. */
static int sums(uint8_t op) { int l = op & 0x1F; return (op & 0x60) == 0x60 && (l == 1 || l == 3 || l == 5 || l == 7 || l == 9 || l == 13 || l == 15 || l == 17 || l == 18 || l == 19 || l == 21 || l == 23 || l == 25 || l == 29 || l == 31); }
static int branches(uint8_t op) { return op == 0x10 || op == 0x30 || op == 0x90 || op == 0xB0; }
static void note_sum(uint32_t at, int byte);
static void note_limit(uint32_t at, uint16_t r, int byte)       /* behind the instruction: Z says whether it was met */
{
    int i = lim_index[at / 2];
    if (i >= nlim || lim[i].at != at) for (i = 0; i < nlim && lim[i].at != at; i++) {}
    if (i == nlim) { if (nlim == LIMITS) return; nlim++; lim_index[at / 2] = i; lim[i].at = at; lim[i].hit = 0; lim[i].byte = byte; lim[i].away = 0; }
    if (cpu.z) { lim[i].hit = 1; return; }
    if (byte) r &= 0xFF;
    for (int k = cmp_n - 1; k >= 0; k--) if (cmp_log[k][0] == r && !cmp_log[k][2]) { lim[i].away = cmp_log[k][1] - r; break; }
}
static void note_sum(uint32_t at, int byte)
{
    int i = lim_index[at / 2];
    if (i >= nlim || lim[i].at != at) for (i = 0; i < nlim && lim[i].at != at; i++) {}
    if (i == nlim) { if (nlim == LIMITS) return; nlim++; lim_index[at / 2] = i; lim[i].at = at; lim[i].hit = 0; lim[i].byte = byte; lim[i].away = 0; }
    if (cpu.z) lim[i].hit = 1; else lim[i].away = -(byte ? cpu.a & 0xFF : cpu.a);
}
/* instructions of the original, and for each comparison what copying and comparing the memory costs, measured in them */
enum { WORK_PER_SECOND = 45000000, WORK_COMPARE = 3000 };
static uint64_t work;
/* NATIVE_CODE: a byte for each byte of the ROM, 1 = an instruction of the listing begins here (tools/ccheck.py makes it from src/). When the ORIGINAL runs something else in an invented call it
 * has jumped through a table that has no such entry, and what garbage does depends on every byte of the stack: that state is impossible. Only the original decides that, before the C has run.
 * In a call of the game itself it is a hole in the listing: said, and compared as always. */
static uint8_t *is_code; static uint32_t strayed;
/* An invented counter of 0 makes a loop of 65536 rounds, and such calls would use up the work. An invented call may take 16 times as long as the longest that was compared, at least 5000 instructions; 300000 as long as none was. */
static uint32_t *longest, last_steps;
static unsigned long steps_allowed(const Native *n)
{
    if (!longest) longest = calloc(native_count, sizeof *longest);
    uint32_t most = longest[n - native_table];
    return !most ? 300000 : most * 16ul < 5000 ? 5000 : most * 16ul > 300000 ? 300000 : most * 16ul;
}
int hook_mode_change_waits(void);          /* main.c, sdl_main.c: LEVEL of the environment or of a recording has not been used yet */
static uint16_t lowest_s;                   /* of the original's last run, since its last tcs */
static int run_original(const Native *n, unsigned long limit)
{
    int never = NEVER(n), goes = n->ret == GO || MAY_LEAVE(n), returns = RETURNS(n);
    lowest_s = cpu.s;
    new_path = 0; nlim = 0;
    for (int i = 0; i < npending; i++) native_cover[pending[i]] &= ~16;
    npending = 0; strayed = 0;
    uint32_t back = returns ? return_address(popped(n)) : 0; uint16_t s = returns ? cpu.s + popped(n) : 0;
    g_pc = n->addr;
    if ((cpu.k ^ n->addr >> 16) != 0x80) cpu.k = n->addr >> 16;        /* the start runs in bank $00, the mirror of $80: it returns there */
    for (unsigned long i = 0; i < limit; i++) {
        work++; last_steps = i;
        int ends = 0, new_stack = 0;
        if (cpu.s < lowest_s) lowest_s = cpu.s;
        if (never || goes) {
            /* GO, and a routine that may leave, is over at a leaving place: a `wai` (not run here: it is the frame's end) and the entry of another GO or JMP routine; IRQ behind its jump through a pointer or its `rti` */
            uint8_t op = snes.rom[g_pc & 0x3FFFFF];
            if (goes) {
                if (op == 0xCB) return 2;
                if (i && left_for(g_pc)) return 2;
            } else ends = op == 0x40 || op == 0x6C;
            new_stack = op == 0x1B || (op == 0x9A && !cpu.xf);
            /* LEVEL (main.c, hook_mode_change; also the LEVEL of a recording): the translated code changes the level's number at $8082AF; the interpreter does not, and the C's side would */
            if ((g_pc & 0x7FFFFF) == 0x0082AF && hook_mode_change_waits()) { why = "the test's change of the level at $8082AF lies inside"; return 0; }
        }
        if (is_code && !strayed && !((g_pc & 0x8000 || (g_pc >> 16 & 0x7F) >= 0x40) && (g_pc >> 16 & 0x7F) < 0x7E && is_code[g_pc & 0x3FFFFF])) {
            strayed = g_pc | 0x80000000;
            if (bus_watch & 4) { why = "not code"; return 0; }
            printf("NOTCODE %s $%06X: a call of the game runs $%06X, which the listing does not have\n", n->name, n->addr, g_pc);
        }
        if (g_pc & 0x8000 || (g_pc >> 16 & 0x7F) >= 0x40) {
            uint8_t *c = &native_cover[g_pc & 0x3FFFFF];
            *c |= 1;
            if (!(*c & 24) && npending < PENDING) { *c |= 16; pending[npending++] = g_pc & 0x3FFFFF; new_path = 1; }
            int which = compares(snes.rom[g_pc & 0x3FFFFF]);
            if (which) {
                uint32_t at = g_pc & 0x3FFFFF; uint16_t v = which == 1 ? cpu.a : which == 2 ? cpu.x : cpu.y; int byte = which == 1 ? cpu.m : cpu.xf;
                interp_one();
                note_limit(at, v, byte); *c |= 2;
                if (!never && cpu.s == s && g_pc == back) return 1;
                continue;
            }
            if (sums(snes.rom[g_pc & 0x3FFFFF])) {
                uint32_t at = g_pc & 0x3FFFFF; int byte = cpu.m;
                interp_one();
                if (branches(snes.rom[g_pc & 0x3FFFFF])) { note_sum(at, byte); *c |= 2; }
                if (!never && cpu.s == s && g_pc == back) return 1;
                continue;
            }
        }
        interp_one();
        if (new_stack) lowest_s = cpu.s;        /* tcs, txs: the stack begins anew */
        if (ends) return 1;
        if (!never && cpu.s == s && g_pc == back) return 1;
    }
    why = "no return";
    return 0;
}

/* called by the C: a routine that has not been ported. `from`: the return address that the original's call pushes (the address of the call's last byte), or 0. With it the
   stack holds what the original's holds while the routine runs: a step of a level's frame that never comes back (a life lost, the level left) leaves it there. */
static void original_back(uint32_t addr, int ret, uint16_t from);
void original(uint32_t addr, int ret) { original_back(addr, ret, 0); }
void original_from(uint32_t addr, int ret, uint16_t from) { original_back(addr, ret, from); }
static void original_back(uint32_t addr, int ret, uint16_t from)
{
    int mode = native_mode, watch = bus_watch; uint16_t s = cpu.s; uint8_t k = cpu.k;
    if (mode == NATIVE_CHECK) native_mode = NATIVE_OFF;
    inside_original++;
    cpu.k = addr >> 16;
    if (ret == 3) push8(k);
    uint32_t back;
    if (ret == 0) back = return_address(0);     /* OBJ: no return address on the stack, it ends with jml [$05A9] */
    else { uint16_t r = from ? from : 0xFFFE; push16(r); back = (uint32_t)(ret == 3 ? k : addr >> 16) << 16 | (uint16_t)(r + 1); }
    g_pc = addr;
    unsigned long steps = 0;
    while (!(g_pc == back && cpu.s == s)) {
        game_step();
        /* A life is lost, a level is left: the game sets up a new stack ($01FF, some screens $02FE) and never comes back. Then the C that called this is over, too: the
         * game goes on from here at the top, or all the rest would run inside this call, one deeper with each death. */
        if (cpu.s > s || (s >= 0x200 && cpu.s < 0x200)) {
            /* (in a comparison of a routine that may leave, native_call() ends the C's run at the leaving place, and what was called is on its way there) */
            if (guarded && native_mode == NATIVE_SANDBOX) { if (++steps > 20000000) cpu_fail("original() does not return", addr); continue; }
            if (guarded) cpu_fail("check: the C calls something that does not come back, the original did", addr);
            native_mode = mode; bus_watch = watch; inside_original = 0; leave_jmp = NULL;
            game_go_on();
        }
        if (++steps > 20000000) cpu_fail("original() does not return", addr);
    }
    cpu.k = k; native_mode = mode; bus_watch = watch; inside_original--;
}

static void complain(const Native *n, Stat *st, const char *what, int fuzz)
{
    st->fails++;
    if (getenv("NATIVE_DUMP") && st->fails <= 3) {              /* NATIVE_DUMP=<folder>: the memory a differing call began with, <routine>_<n>.bin: $7E0000-$7FFFFF */
        char name[300]; snprintf(name, sizeof name, "%s/%s_%lu.bin", getenv("NATIVE_DUMP"), n->name, st->fails);
        FILE *f = fopen(name, "wb"); if (f) { fwrite(before.s.wram, 1, 0x20000, f); fclose(f); }
    }
    if (st->fails > 3 && !getenv("NATIVE_ALLFAILS")) return;         /* NATIVE_ALLFAILS=1: every difference is printed, not the first three of a routine */
    printf("NFAIL %s $%06X%s: %s\n", n->name, n->addr, fuzz ? " (changed values)" : "", what);
    printf("      in: A=%04X X=%04X Y=%04X S=%04X D=%04X DB=%02X P m%d x%d c%d\n", before.c.a, before.c.x, before.c.y, before.c.s, before.c.d, before.c.db, before.c.m, before.c.xf, before.c.c);
}

/* ASSUME in the C (c/game.h): invented values that break it are no test case; a call of the game itself that breaks it is a failure */
static int assumed_wrong;
void native_assume(const char *what, const char *file, int line)
{
    if (!guarded) return;                   /* plain play: go on */
    snprintf(why_buf, sizeof why_buf, "ASSUME(%s) is wrong, %s:%d", what, strrchr(file, '/') ? strrchr(file, '/') + 1 : file, line); why = why_buf;
    assumed_wrong = 1;
    siglongjmp(out, 1);
}

static int diff_mem(char *msg, size_t n, const char *area, const uint8_t *orig, const uint8_t *mine, const uint8_t *was, int len, int skip_from, int skip_to)
{
    if (!memcmp(orig, mine, len)) return 0;
    int bad = 0; size_t at = strlen(msg);
    for (int i = 0; i < len; i++) {
        if (orig[i] == mine[i] || (i >= skip_from && i < skip_to)) continue;
        if (bad++ < 8 && at < n) at += snprintf(msg + at, n - at, " %s%04X:%02X/%02X(was %02X)", area, i, orig[i], mine[i], was[i]);
    }
    return bad;
}

/* c/frames.c: the logic of a frame is over. The translated code tells the program (hook_logic_done) at the last instruction before each `wai`; the C says it at the same place. */
static uint32_t over_at;
void native_frame_over(uint32_t pc)
{
    if (guarded) { over_at = pc; return; }  /* inside a comparison: native_call() tells the program afterwards */
    hook_logic_done(pc);
}

/* NATIVE_WHY=1: why an invented call counts as impossible (the original does not come back, or an ASSUME of the C does not hold), the first five of each routine. Changes no result. */
static void say_why(const Native *n, Stat *st)
{
    static int on = -1; static uint8_t said[8192]; unsigned i = n - native_table;
    if (on < 0) on = getenv("NATIVE_WHY") != NULL;
    if (on && i < 8192 && said[i] < 5) { said[i]++; printf("WHY %s $%06X: %s (at $%06X)\n", n->name, n->addr, why ? why : "?", g_pc); }
}
static int dead_mode = -1;                 /* NATIVE_DEAD=report */
static int bus_mode = -1;                  /* NATIVE_BUS=report (bus.c, nothing()) */
/* both versions from the state in `before`; 1 = equal, 0 = different, -1 = the original fails there. Leaves the original's result in the machine. */
extern int cmp_watch, cmp_n; extern uint16_t cmp_log[128][4];       /* build/pc/gen/interp.c */
static int compare(const Native *n, Stat *st, int fuzz)
{
    static char msg[2000];
    msg[0] = 0; why = NULL;
    wr_n[0] = wr_n[1] = 0;
    for (int i = 0; i < nreads; i++) read_seen[reads[i]] = 0;
    nreads = 0;
    native_mode = NATIVE_OFF;
    put(&before); next_event = UINT64_MAX;
    if (bus_mode < 0) { const char *e = getenv("NATIVE_BUS"); bus_mode = e && !strcmp(e, "report") ? 0 : 16; }
    const int invented = fuzz ? bus_mode : 0;
    wr_side = 0; bus_watch = (fuzz ? 7 : 3) | invented; nports = 0; guarded = 1;
    cmp_n = 0; cmp_watch = 1;
    work += WORK_COMPARE;
    real_call = !fuzz; njoy = joy_at = 0;
    rehearsal_begins();
    dead_read = 0; dead_top = fuzz && before.c.s >= 0x100 && before.c.s < 0x2000 ? before.c.s : 0;
    stack_watch_begins(); stack_watch = fuzz;
    nmi_hold = !NEVER(n);                       /* timing.c: a routine that returns is compared without the NMI that falls into it; it comes behind it, as with the C */
    volatile int came_back = 0;                 /* 1 it returned (or an IRQ routine is over), 2 it left */
    if (!sigsetjmp(out, 1)) came_back = run_original(n, fuzz ? steps_allowed(n) : 20000000);
    cmp_watch = 0; dead_top = 0; stack_watch = 0;
    if (!came_back) nmi_hold = 0;
    if (dead_read) { came_back = 0; why = "a DMA reads the free stack"; }       /* invented values only (bus.c) */
    /* the same for the code itself. NATIVE_DEAD=report: such a call is compared all the same, and a difference says that it read there (to see how many differences are of this kind) */
    static char dead_buf[100];
    if (dead_mode < 0) { const char *e = getenv("NATIVE_DEAD"); dead_mode = e && !strcmp(e, "report") ? 1 : 0; }
    if (stack_dead_read && came_back && !dead_mode) {
        snprintf(dead_buf, sizeof dead_buf, "the original reads the free stack at $%04X (code at $%06X)", stack_dead_read, stack_dead_pc);
        came_back = 0; why = dead_buf;
    }
    sound_back(!came_back);
    if (!came_back && fuzz) say_why(n, st);
    if (!came_back && !fuzz) joy_lost();
    joy_at = 0;
    if (!came_back) {
        guarded = 0; bus_watch = 0;
        if (!fuzz && ++st->lost <= 3)           /* a call that ends the level or waits for a frame: it cannot be compared. Counted and shown, and the next calls are compared again */
            printf("NOTBACK %s $%06X: the original does not come back from this call: %s\n", n->name, n->addr, why);
        put(&before); native_mode = NATIVE_CHECK;
        return -1;
    }
    guarded = 0; bus_watch = 0;
    uint32_t steps = last_steps;
    keep(&truth);
    put(&before); next_event = UINT64_MAX;
    wr_side = 1; bus_watch = 2 | 4 | 8 | invented; port_at = 0; guarded = 1;
    int ok = 1;
    assumed_wrong = 0;
    time_limit(2); rehearsal_begins();
    c_gone = 0; inside_original = 0;
    if (NEVER(n) || MAY_LEAVE(n)) native_mode = NATIVE_SANDBOX;
    leave_jmp = NULL;
    if (sigsetjmp(out, 1)) {
        native_mode = NATIVE_OFF; inside_original = 0; leave_jmp = NULL;
        if (c_gone) goto over;                  /* the C handed over to the original's code, and that has reached the end of the routine */
        if (assumed_wrong && fuzz) { time_limit(0); guarded = 0; bus_watch = 0; native_mode = NATIVE_CHECK; nmi_hold = 0; say_why(n, st); return -1; }
        ok = 0; snprintf(msg, sizeof msg, "the C: %s", why); }
    else run_c(n);
over:
    native_mode = NATIVE_OFF; nmi_hold = 0;
    time_limit(0); guarded = 0; bus_watch = 0;
    if (ok) {
        int bad = 0, low = before.c.s >= 0x100 && before.c.s < 0x2000 ? before.c.s + 1 : 0;       /* the stack below the entry's S */
        /* ... down to the bottom of the stack page only (taken from ../dkc2 on 2026-12-25; "the 256 bytes below S" left $00F4-$00FF out with S = $01F3,
         * where this game has SoundAsked, $00FC) */
        int stack_floor = low > 0x100 && low <= 0x200 ? 0x100 : low > 0x100 ? low - 0x100 : 0;
        if (NEVER(n)) {
            /* The routine sets the stack pointer itself ($01FF; five screens $02FE). What lies between the lowest place the original's pushes reached since then and the pointer
             * at the end was written by `jsr` and `pha` only and is free again: the C has no return addresses to put there. Everything else is compared, the bytes above the
             * pointer at the end included. An interrupt's routine leaves what it pushed in use: all is compared. */
            stack_floor = lowest_s + 1; low = n->ret == GO ? truth.c.s + 1 : stack_floor;
        } else if (came_back == 2) {
            /* The original left. What lies at or below the S it leaves with is free: down to the bottom of the stack page, elsewhere (the screens with the stack at $02FE) down to
             * the lowest place its pushes reached, as for GO. Everything above, the return addresses of the calls it left included, is compared. */
            low = truth.c.s + 1; stack_floor = truth.c.s >= 0x100 && truth.c.s < 0x200 ? 0x100 : lowest_s + 1;
        }
        if (NEVER(n) || MAY_LEAVE(n)) {
            if ((truth.pc ^ g_pc) & 0xFFFF) { bad++; snprintf(msg + strlen(msg), sizeof msg - strlen(msg), " goes on at:%06X/%06X", truth.pc, g_pc); }
        }
        if (!fuzz && joy_read_hook && joy_at != njoy) { bad++; snprintf(msg + strlen(msg), sizeof msg - strlen(msg), " reads the pads %d/%d times", njoy, joy_at); }
        bad += diff_mem(msg, sizeof msg, "W", truth.s.wram, snes.wram, before.s.wram, 0x20000, stack_floor, low);
        bad += diff_mem(msg, sizeof msg, "S", truth.s.sram, snes.sram, before.s.sram, 0x800, 0, 0);
        bad += diff_mem(msg, sizeof msg, "V", truth.s.vram, snes.vram, before.s.vram, 0x10000, 0, 0);
        bad += diff_mem(msg, sizeof msg, "CG", truth.s.cgram, snes.cgram, before.s.cgram, 0x200, 0, 0);
        bad += diff_mem(msg, sizeof msg, "O", truth.s.oam, snes.oam, before.s.oam, 0x220, 0, 0);
        bad += diff_mem(msg, sizeof msg, "R21", truth.s.ppureg, snes.ppureg, before.s.ppureg, 0x40, 0, 0);
        bad += diff_mem(msg, sizeof msg, "DMA", truth.s.dmareg[0], snes.dmareg[0], before.s.dmareg[0], 0x80, 0, 0);
        size_t at = strlen(msg);
#define REG(cond, name, f) if ((cond) && truth.c.f != cpu.f) { bad++; at += at < sizeof msg ? snprintf(msg + at, sizeof msg - at, " %s:%04X/%04X", name, truth.c.f, cpu.f) : 0; }
        REG(1, "S", s) REG(1, "D", d) REG(1, "DB", db) REG(1, "K", k) REG(1, "m", m) REG(1, "x", xf) REG(1, "i", i) REG(1, "dec", dec)
        /* A GO routine ends at a `wai` or in the next GO routine. Nothing compared A, X, Y and the flags there until 2026-12-24; only a play with a fingerprint in every
         * frame saw them. They are results all the same:
         * - into the next GO routine they go as they are: all are compared;
         * - at a `wai` the NMI ($80A97A) pushes them, loads $8F into A's low byte and jumps to the frame's routine: X, Y, A's high byte, carry and overflow arrive there
         *   unchanged (the intro's and the logo's frame store that A into $4318), so they are always compared. A's low byte and the flags n and z exist only in what
         *   was pushed after that; with the stack in $0100-$01FF nothing reads those bytes again (the frame's routine sets S anew), with the stack at $02FE they lie
         *   in the buffer of sprites and are seen for a frame: compared when the ten bytes pushed do not all lie in the stack's page. */
        /* A routine that may leave: the same, and into a JMP routine the registers that the fourth field of ITS line names (what it takes; it has no results). */
        int res = n->results;
        const Native *to = came_back == 2 ? left_for(truth.pc) : NULL;
        if (to && to->ret == LEAVES) res = to->results;
        else if (came_back == 2) {
            int at_wai = snes.rom[truth.pc & 0x3FFFFF] == 0xCB, pushed_seen = truth.c.s >= 0x0200 || truth.c.s < 0x0109;
            res |= !at_wai || pushed_seen ? 0x7F : 2 | 4 | 8 | 64;
            if (at_wai && !pushed_seen && !(res & 1) && (truth.c.a ^ cpu.a) & 0xFF00) { bad++; at += at < sizeof msg ? snprintf(msg + at, sizeof msg - at, " AH:%02X/%02X", truth.c.a >> 8, cpu.a >> 8) : 0; }
        }
        REG(res & 1, "A", a) REG(res & 2, "X", x) REG(res & 4, "Y", y)
        REG(res & 8, "c", c) REG(res & 16, "z", z) REG(res & 32, "n", n) REG(res & 64, "v", v)
        if ((res & 128) && !(res & 1) && (truth.c.a ^ cpu.a) & 0xFF) { bad++; at += at < sizeof msg ? snprintf(msg + at, sizeof msg - at, " AL:%02X/%02X", truth.c.a & 0xFF, cpu.a & 0xFF) : 0; }
        int m = wr_n[0] < wr_n[1] ? wr_n[0] : wr_n[1];
        int w = 0; while (w < m && wr_log[0][w].a == wr_log[1][w].a && wr_log[0][w].v == wr_log[1][w].v) w++;
        if (w < m || wr_n[0] != wr_n[1]) {
            bad++;
            if (at < sizeof msg) at += snprintf(msg + at, sizeof msg - at, " hardware write %d of %d/%d:", w, wr_n[0], wr_n[1]);
            if (w < m && at < sizeof msg) snprintf(msg + at, sizeof msg - at, " %04X=%02X/%04X=%02X", wr_log[0][w].a, wr_log[0][w].v, wr_log[1][w].a, wr_log[1][w].v);
        }
        if (bad) { ok = 0; if (at < sizeof msg - 40) snprintf(msg + strlen(msg), sizeof msg - strlen(msg), " | %d differences (original/C)", bad); }
        if (bad && stack_dead_read) snprintf(msg + strlen(msg), sizeof msg - strlen(msg), " [the original read the free stack at $%04X, code at $%06X]", stack_dead_read, stack_dead_pc);
    }
    for (int i = 0; i < nlim; i++) if (lim[i].hit) native_cover[lim[i].at] |= 4;
    for (int i = 0; i < npending; i++) native_cover[pending[i]] |= 8;
    steps_allowed(n);
    if (steps > longest[n - native_table]) longest[n - native_table] = steps;
    if (!ok) complain(n, st, msg, fuzz);
    else if (memcmp(truth.s.wram, before.s.wram, 0x100) || memcmp(truth.s.wram + 0x200, before.s.wram + 0x200, 0x1FE00) || wr_n[0]) st->changed++;
    truth.next_event = before.next_event;       /* the clock stays where the original got to: the sound CPU has followed it */
    put(&truth);
    native_mode = NATIVE_CHECK;
    return ok;
}

static const uint16_t EDGE[] = {0, 1, 2, 3, 4, 7, 8, 0x0F, 0x10, 0x20, 0x3F, 0x40, 0x7F, 0x80, 0xFF, 0x100, 0x101, 0x1FF, 0x200, 0x7FFF, 0x8000, 0x8001, 0xFF00, 0xFFF0, 0xFFFE, 0xFFFF};
static uint16_t odd_value(uint16_t was)
{
    switch (rnd() % 6) {
    case 0: return EDGE[rnd() % (sizeof EDGE / sizeof *EDGE)];
    case 1: return was + 1;
    case 2: return was - 1;
    case 3: return was ^ (1 << (rnd() & 15));
    case 4: return -was;
    default: return rnd();
    }
}

/* NATIVE_POISON=1 (tools/playcheck.py): registers and flags that the C does not name as results get random values. If a caller does use one of them, the
 * play goes another way than the original's: a result has been forgotten. */
static int poison;
static void spoil_unnamed(const Native *n)
{
    int r = n->results;
    if (!(r & 1)) cpu.a = r & 128 ? (cpu.a & 0xFF) | (rnd() & 0xFF00) : rnd();
    if (!(r & 2)) cpu.x = rnd() & (cpu.xf ? 0xFF : 0xFFFF);
    if (!(r & 4)) cpu.y = rnd() & (cpu.xf ? 0xFF : 0xFFFF);
    if (!(r & 8)) cpu.c = rnd() & 1;
    if (!(r & 16)) cpu.z = rnd() >> 3 & 1;
    if (!(r & 32)) cpu.n = rnd() >> 5 & 1;
    if (!(r & 64)) cpu.v = rnd() >> 7 & 1;
}

/* what a run of the original read, and what it compared: where invented values go, and which ones make a difference */
typedef struct { uint32_t at[NREADS]; int n; uint16_t cmp[128][4]; int ncmp; } Seen;
static void note_seen(Seen *s)
{
    s->n = nreads; memcpy(s->at, reads, nreads * sizeof *reads);
    s->ncmp = cmp_n; memcpy(s->cmp, cmp_log, sizeof cmp_log);
}
static uint8_t *cell(const Native *n, uint32_t a)   /* a byte of memory that may be invented */
{
    if (a >= 0x20000) return before.s.sram + (a & 0x7FF);
    if (a > (uint32_t)before.c.s && a < 0x200) return NULL;             /* not the way back */
    /* ... which for an object's routine is the pointer at $05A9. Only the object loop writes it ($B38042, $B3808A). An invented one can be an
     * address inside the routine (the shared tail $B38000): the original then counts as returned too early. Writes to it are still compared. */
    if (n->ret == 0 && a >= 0x5A8 && a < 0x5AC) return NULL;
    return before.s.wram + a;
}
/* A word must not begin at memory's last byte: its second byte would go into whatever follows (taken from ../dkc3 on 2026-12-25).
 * Every place that writes two bytes takes its pointer from here. */
static uint8_t *word_cell(const Native *n, uint32_t a)
{
    if ((a & 0x207FF) == 0x207FF || a == 0x1FFFF) return NULL;
    return cell(n, a);
}
/* The number that was compared has been calculated, from two things in memory for example: moves one of the things that were read by just as much as the number was away from the
 * limit, up or down. Not every try hits it, but limits that are off by one in the C are hardly found otherwise. */
static int move_an_input(const Native *n, const Seen *s, uint16_t by, int byte)
{
    for (int tries = 0; s->n && tries < 6; tries++) {
        uint32_t where = s->at[rnd() % s->n];
        uint8_t *p = byte ? cell(n, where) : word_cell(n, where);
        if (!p) continue;
        uint16_t w = byte ? p[0] : p[0] | p[1] << 8, d = rnd() % 6 == 0 ? by * 2 : by;      /* twice: halved on the way */
        w = rnd() & 1 ? w + d : w - d;
        p[0] = w;
        if (!byte) p[1] = w >> 8;
        return 1;
    }
    return 0;
}
/* Takes a number that the original compared, looks for where it came from (a register, or something read: the same number, one or two beside it, or half
 * of it), and puts there what makes the comparison come out the other way. Not found, and now and then anyway: move_an_input(). 0 = nothing done. */
static int plant_compared(const Native *n, const Seen *s)
{
    if (!s->ncmp) return 0;
    const uint16_t *c = s->cmp[rnd() % s->ncmp];
    uint16_t r = c[0], v = c[1], want;
    if (c[2]) want = rnd() % 3 == 0 ? r | v : rnd() % 2 ? r & ~v : r ^ (v & (1 << (rnd() & 15)));
    else want = v + (rnd() % 3 ? 0 : rnd() % 2 ? 1 : -1);
    int all = s->n + 3, from = rnd() % all;
    if (!c[2] && rnd() % 4 == 0) return move_an_input(n, s, want - r, c[3]);
    for (int i = 0; i < all; i++) {
        int k = (from + i) % all;
        if (k < 3) {
            uint16_t *g = k == 0 ? &before.c.a : k == 1 ? &before.c.x : &before.c.y;
            if (*g == r) { *g = before.c.xf && k ? want & 0xFF : want; return 1; }
            continue;
        }
        uint8_t *p = cell(n, s->at[k - 3]);
        if (!p) continue;
        if (c[3]) { if (*p == (uint8_t)r) { *p = want; return 1; } continue; }
        if (!word_cell(n, s->at[k - 3])) continue;
        uint16_t w = p[0] | p[1] << 8; int16_t d = w - r;
        if (d >= -2 && d <= 2) want += d;
        else if ((uint16_t)(w * 2) == r) want /= 2;
        else if (r < 0x100 && *p == r && want < 0x100) { *p = want; return 1; }
        else continue;
        p[0] = want; p[1] = want >> 8;
        return 1;
    }
    return c[2] ? 0 : move_an_input(n, s, want - r, c[3]);
}

static void invent_one(const Native *n, const Seen *seen)      /* a register or something that was read gets another value */
{
    unsigned pick = rnd() % (seen->n + 3);
    if (pick < 3) {
        uint16_t *r16 = pick == 0 ? &before.c.a : pick == 1 ? &before.c.x : &before.c.y;
        *r16 = odd_value(*r16);
        if (before.c.xf) { before.c.x &= 0xFF; before.c.y &= 0xFF; }
    } else {
        uint8_t *p = cell(n, seen->at[pick - 3] & 0x3FFFE);
        if (!p) return;
        uint16_t v = odd_value(p[0] | p[1] << 8);
        p[0] = v; p[1] = v >> 8;
    }
}
/* Invented values that led to code not seen before, kept for each routine: what differed from the game's own state. Later rounds begin from them again, or a limit behind three
 * conditions would be tried a few times, when it is reached first, and never after that. */
enum { DEEP = 12, DEEP_CELLS = 64 };
typedef struct { int n; uint16_t a, x, y; uint8_t c, z, neg, v; uint32_t at[DEEP_CELLS]; uint8_t val[DEEP_CELLS]; } Deep;
static struct { Deep *d; int n; } *deep;
static void remember(const Native *n, const Machine *tried, const Machine *real)
{
    if (!deep) deep = calloc(native_count, sizeof *deep);
    int i = n - native_table;
    if (!deep[i].d) deep[i].d = calloc(DEEP, sizeof(Deep));
    Deep e = {0, tried->c.a, tried->c.x, tried->c.y, tried->c.c, tried->c.z, tried->c.n, tried->c.v};
    for (uint32_t a = 0; a < 0x20800; a++) {
        if (a >= 0x100 && a < 0x200) continue;                      /* the stack belongs to the call */
        uint8_t t = a < 0x20000 ? tried->s.wram[a] : tried->s.sram[a - 0x20000], w = a < 0x20000 ? real->s.wram[a] : real->s.sram[a - 0x20000];
        if (t == w) continue;
        if (e.n == DEEP_CELLS) return;
        e.at[e.n] = a; e.val[e.n++] = t;
    }
    deep[i].d[deep[i].n < DEEP ? deep[i].n++ : (int)(rnd() % DEEP)] = e;
}
static int begin_deep(const Native *n)              /* puts one of them into `before` */
{
    int i = n - native_table;
    if (!deep || !deep[i].n) return 0;
    const Deep *e = &deep[i].d[rnd() % deep[i].n];
    before.c.a = e->a; before.c.x = e->x; before.c.y = e->y; before.c.c = e->c; before.c.z = e->z; before.c.n = e->neg; before.c.v = e->v;
    if (before.c.xf) { before.c.x &= 0xFF; before.c.y &= 0xFF; }
    for (int k = 0; k < e->n; k++) if (e->at[k] < 0x20000) before.s.wram[e->at[k]] = e->val[k]; else before.s.sram[e->at[k] - 0x20000] = e->val[k];
    return 1;
}

/* Work that went into invented calls of a routine, not computing time: a run has to give the same result however busy the computer is. When it is used up there are no more of them, and the report says so ("TIMEUP"); calls of the game itself are always compared. */
static uint64_t *spent, invent_time;
static uint64_t spent_on(const Native *n)
{
    if (!spent) { const char *t = getenv("NATIVE_SECONDS"); spent = calloc(native_count, sizeof *spent); invent_time = (t ? atof(t) : 3) * WORK_PER_SECOND; }
    return spent[n - native_table];
}
/* Each limit in the routine's own code (up to the next routine in the table) that has not been met exactly: moves one input after the other by what is missing, until it is; then one
 * below and one above it. `from_`: the state of the last run. Three different states for each limit at most, and half of the routine's time for invented calls (NATIVE_SECONDS): a run of the unpacker is long. What was not met is named by
 * tools/ccheck.py -v, so nothing is lost silently. */
static void meet_limits(const Native *n, Stat *st, const Machine *from_, const Seen *seen, int forced)
{
    uint64_t began = work;
    static Machine from; from = *from_;
    static Limit l[LIMITS]; int nl = nlim;
    memcpy(l, lim, nl * sizeof *l);
    if (!lim_tries) lim_tries = calloc(0x400000, 1);
    uint32_t a = n->addr & 0x3FFFFF, end = n + 1 < native_table + native_count ? n[1].addr & 0x3FFFFF : 0x400000;
    if (end > (a | 0xFFFF)) end = (a | 0xFFFF) + 1;
    /* First the limits in the routine's own lines, then those in code it reaches by `jsr` that lies elsewhere: a helper without a NATIVE line of its own, or one that the game
     * never calls alone, had its limits aimed at by nobody until 2026-12-24 (a fault planted at $B8BCF9, the taker of bananas, reached from $B8B62F: not found). The tries
     * are counted for each address, whoever aims, so a helper of many callers costs no more than one routine. */
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < nl; i++) {
        uint32_t at = l[i].at;
        if ((at < a || at >= end) != pass) continue;
        if (l[i].hit || native_cover[at] & 4 || (lim_tries[at] & 3) == 3 || lim_tries[at] >= 240 || !l[i].away) continue;
        int tried = 0, possible = 0;
        int all = seen->n + 3, first = rnd() % all, todo = all < 80 ? all : 80, met = 0;
        for (int j = 0; j < todo && !met; j++) for (int sign = 0; sign < 2 && !met; sign++) {
            if (spent_on(n) + (work - began) > invent_time / 2) return;
            int k = (first + j) % all;
            for (int beside = 0; beside < 3; beside++) {            /* on it, and when that works, one below, one above */
                uint16_t d = l[i].away + (beside == 1 ? -1 : beside == 2 ? 1 : 0);
                if (sign) d = -d;
                before = from;
                if (k < 3) {
                    uint16_t *g = k == 0 ? &before.c.a : k == 1 ? &before.c.x : &before.c.y;
                    *g += d; if (k && before.c.xf) *g &= 0xFF;
                } else {
                    uint8_t *p = cell(n, seen->at[k - 3]);
                    if (!p) break;
                    uint16_t w = (l[i].byte ? p[0] : p[0] | p[1] << 8) + d;
                    p[0] = w; if (!l[i].byte) p[1] = w >> 8;
                }
                st->fuzzed++; if (forced) st->forced++;
                int came = compare(n, st, 1) >= 0;
                if (!came) st->impossible++;
                tried++; possible += came;
                if (beside) continue;
                for (int m = 0; came && m < nlim; m++) if (lim[m].at == at && lim[m].hit) met = 1;
                if (!met) break;
            }
        }
        lim_tries[at] += possible * 4 >= tried ? 1 : 4;         /* three tries; those from a state that is impossible itself do not count, but end after 60 */
    }
}

/* NATIVE_SWEEP (ccheck.py --sweep; idea and values by area things): slides both Kongs pixel by pixel past CurObject, so that limits on calculated distances are met exactly */
static void sweep(const Native *n, Stat *st, const Machine *from)
{
    static uint8_t done[8192]; static int on = -1; unsigned i = n - native_table;
    if (on < 0) on = getenv("NATIVE_SWEEP") != NULL;
    if (!on || NEVER(n) || i >= 8192 || done[i] >= 60) return;
    unsigned o = from->s.wram[0x82] | from->s.wram[0x83] << 8;
    if (o < 6 || o > 0x32 || (o & 1)) return;
    if (!from->s.wram[0x0D45 + 2] || !from->s.wram[0x1B10] || !from->s.wram[0x0D45 + o]) return;      /* a level, a Kong, an object */
    done[i]++;
#define P16(a, v) do { uint16_t v_ = (v); before.s.wram[a] = v_; before.s.wram[(a) + 1] = v_ >> 8; } while (0)
#define G16(a) (uint16_t)(from->s.wram[a] | from->s.wram[(a) + 1] << 8)
    for (int axis = 0; axis < 2; axis++) for (int d = -44; d <= 44; d++) {
        before = *from;
        for (unsigned k = 2; k <= 4; k += 2) {
            P16(0x0B19 + k, G16(0x0B19 + o) + (axis ? d : (int)(rnd() % 7) - 3)); P16(0x0BC1 + k, G16(0x0BC1 + o) + (axis ? (int)(rnd() % 7) - 3 : d));
            if (rnd() % 4) P16(0x0EF1 + k, 0xFE00);
            if (rnd() % 3) P16(0x12A5 + k, rnd() % 2 ? 0x0101 : 0);
            if (rnd() % 3) P16(0x16AD + k - 2, 0x15 + rnd() % 3);
            if (rnd() % 2) P16(0x1699 + k - 2, 0);
            if (rnd() % 2) P16(0x11A1 + k, 0xFFFF);
        }
        if (rnd() % 2) P16(0x00F3, 0xFFFF);
        st->fuzzed++;
        if (compare(n, st, 1) < 0) st->impossible++;
    }
}

int native_call(uint32_t pc)
{
    static int know_waits;
    if (!know_waits) {                          /* `wai` and a branch back to it: where a frame ends (NATIVE_SANDBOX) */
        know_waits = 1;
        for (uint32_t o = 0; o + 2 < 0x400000; o++) if (snes.rom[o] == 0xCB && snes.rom[o + 1] == 0x80 && snes.rom[o + 2] == 0xFD && !is_native[o]) is_native[o] = 2;
    }
    if (!is_native[pc & 0x3FFFFF]) return 0;
    const Native *n = find(pc);
    if (native_mode == NATIVE_SANDBOX) {
        /* The C of a routine that never returns has called original(), and that has come to a `wai` or to another routine of the kind: the C's run is over here,
         * as the original's was (run_original). Everything else runs as the original's code, as in every comparison. */
        if (inside_original && (n ? n->ret == GO || n->ret == LEAVES : snes.rom[pc & 0x3FFFFF] == 0xCB)) { g_pc = (uint32_t)cpu.k << 16 | (pc & 0xFFFF); c_gone = 1; siglongjmp(out, 1); }
        return 0;
    }
    if (!n) return 0;
    Stat *st = &stat[n - native_table];
    if (st->off) return 0;
    st->calls++;
    if (native_mode == NATIVE_ON) {
        /* A frame's routine or a screen's set-up never comes back: C that was waiting for original() to return is over, too (a level that is left, a `wai` and the NMI behind it).
         * It goes on from the top, with nothing left on the computer's stack. */
        if ((n->ret == GO || n->ret == LEAVES) && inside_original) { inside_original = 0; leave_jmp = NULL; g_pc = (uint32_t)cpu.k << 16 | (pc & 0xFFFF); game_go_on(); }
        run_c(n);
        if (poison && !NEVER(n)) {
            const Native *to = MAY_LEAVE(n) && c_left ? left_for(g_pc) : NULL;
            if (!MAY_LEAVE(n) || !c_left) spoil_unnamed(n);
            else if (to && to->ret == LEAVES) spoil_unnamed(to);        /* what it does not take; into a GO routine or a `wai` everything goes */
        }
        return 1;
    }
    /* the first calls all, later ones now and then; a quarter is left alone, so that routines called from here are met in play themselves */
    if (st->checked >= 3 && rnd() % 4 == 0) return 0;
    if (st->checked >= samples && rnd() % (1 + st->calls / samples)) return 0;
    g_pc = pc; keep(&before);
    static Machine real; real = before;
    over_at = 0;
    int r = compare(n, st, 0);
    if (r < 0) { if (st->lost >= 8) st->off = 2; put(&real); return 0; }       /* this call cannot be compared (it waits, or never returns); after 8 of them the routine is given up */
    st->checked++;
    static Machine result; keep(&result);
    static Seen of_real, of_base; note_seen(&of_real); of_base = of_real;
    unsigned long rounds = st->checked <= samples / 4 + 1 ? fuzz_n : fuzz_n / 8;
    if (spent_on(n) > invent_time) rounds = 0;
    uint64_t began = work;
    if (rounds) meet_limits(n, st, &real, &of_real, 0);
    sweep(n, st, &real);
    static Machine base; base = real;           /* invented values that led to code not seen before are the start for further ones */
    for (unsigned long k = 0; k < rounds; k++) {
        if (spent[n - native_table] + (work - began) > invent_time) break;
        before = real;
        if (k % 8 == 4 && begin_deep(n)) {              /* as it is; the next rounds change it */
            static Machine again; again = before;
            st->fuzzed++;
            if (compare(n, st, 1) < 0) st->impossible++; else { base = again; note_seen(&of_base); }
            continue;
        }
        if (k & 1) before = base;
        const Seen *seen = k & 1 ? &of_base : &of_real;
        for (int c = 1 + rnd() % 4; c > 0; c--) {
            if (rnd() % 2 && plant_compared(n, seen)) continue;
            invent_one(n, seen);
        }
        st->fuzzed++;
        static Machine tried; tried = before;
        unsigned long failed = st->fails;
        if (compare(n, st, 1) < 0) { st->impossible++; continue; }
        if (st->fails != failed && getenv("NATIVE_STATE")) {        /* NATIVE_STATE=1: what was invented, against the real call: address:invented(real) */
            printf("STATE %s:", n->name);
            for (unsigned i = 0; i < 0x20000; i++) if (tried.s.wram[i] != real.s.wram[i]) printf(" %05X:%02X(%02X)", i, tried.s.wram[i], real.s.wram[i]);
            for (unsigned i = 0; i < 0x800; i++) if (tried.s.sram[i] != real.s.sram[i]) printf(" S%03X:%02X(%02X)", i, tried.s.sram[i], real.s.sram[i]);
            printf(" A %04X(%04X) X %04X(%04X) Y %04X(%04X)\n", tried.c.a, real.c.a, tried.c.x, real.c.x, tried.c.y, real.c.y);
        }
        if (new_path) { base = tried; note_seen(&of_base); remember(n, &tried, &real); if (rounds < fuzz_n * 20) rounds += fuzz_n; meet_limits(n, st, &base, &of_base, 0); }
    }
    spent[n - native_table] += work - began;
    put(&result);
    /* the original has run in the interpreter, which tells nobody that a frame's logic is over: done here, one instruction later than the translated code would have */
    if ((n->ret == GO || MAY_LEAVE(n)) && (over_at || snes.rom[g_pc & 0x3FFFFF] == 0xCB)) hook_logic_done(over_at ? over_at : g_pc);
    return 1;
}

/* A routine play has hardly met: both versions run on the machine as it is at the end of a frame, with invented arguments. The game's own state is
 * put back afterwards. Counted as "forced": it says that C and original agree, not that the game ever gets there. */
/* Before a level is there most routines of the levels find nothing to work on ("impossible"): what they use up in the menus does not count when the first level is loaded. */
static unsigned long menu_forced[8192];
static void level_is_there(void)
{
    static int seen;
    if (seen || !(snes.wram[0x1B0F] | snes.wram[0x1B10])) return;               /* the map of blocks (area ground) */
    seen = 1;
    for (int i = 0; i < native_count && i < 8192; i++) { menu_forced[i] = stat[i].forced; if (spent) spent[i] = 0; }      /* (half of it was kept until 2026-12-24 22:20: a routine whose forced calls in the menus had used up twice its work got no invented calls from its real ones in the level; draw_all_bananas, a planted fault at $B8BCF9) */
    if (lim_tries) for (int i = 0; i < 0x400000; i++) if (lim_tries[i] >= 4) lim_tries[i] &= 3;
}
void native_force(void)
{
    if (native_mode != NATIVE_CHECK || !force_n || snes.frame < 1200 || rnd() % 8) return;
    static Machine real;
    int kept = 0;
    level_is_there();
    for (int i = 0; i < native_count; i++) {
        const Native *n = &native_table[i]; Stat *st = &stat[i];
        if (NEVER(n)) continue;                 /* a whole frame from an invented stack: nothing to learn */
        if (st->off == 1 || st->checked >= force_n || st->forced - menu_forced[i] >= force_n * 20 || spent_on(n) > invent_time) continue;
        uint64_t began = work;
        if (!kept) { keep(&real); kept = 1; }
        for (int k = 0; k < 4; k++) {
            put(&real);
            uint16_t obj = 2 * (rnd() % 26), other = 2 * (rnd() % 26);      /* an object is an offset in the arrays by slot: $00-$32, */
            if (rnd() % 6 == 0) obj = 0x34 + 2 * (rnd() % 32);              /* small ones $34-$72 (loops at $BF815E, $BDF4B8) */
            cpu.d = 0; cpu.db = n->addr >> 16; cpu.k = n->addr >> 16; cpu.m = n->m8; cpu.xf = n->x8; cpu.dec = 0; cpu.i = 1;
            uint16_t v[3];
            for (int j = 0; j < 3; j++) v[j] = rnd() % 3 == 0 ? rnd() % 64 : rnd() % 3 == 0 ? rnd() : rnd() % 2 ? obj : other;
            cpu.a = v[0]; cpu.x = v[1]; cpu.y = v[2]; cpu.c = rnd() & 1; cpu.z = rnd() & 1; cpu.n = !cpu.z && (rnd() & 1); cpu.v = 0;
            if (cpu.xf) { cpu.x &= 0xFF; cpu.y &= 0xFF; }
            if (rnd() % 4) { snes.wram[0x82] = obj; snes.wram[0x83] = 0; }      /* CurObject */
            cpu.s = 0x1F8;
            if (popped(n) == 3) { snes.wram[cpu.s--] = 0x80; }
            if (popped(n)) { snes.wram[cpu.s--] = 0xFF; snes.wram[cpu.s--] = 0xFE; }
            else if (!n->ret) { snes.wram[0x5A9] = 0x42; snes.wram[0x5AA] = 0x80; snes.wram[0x5AB] = 0xB3; }
            g_pc = n->addr;
            keep(&before);
            if (k & 1) begin_deep(n);
            st->forced++; st->fuzzed++;
            static Machine from; from = before;
            int came = compare(n, st, 1) >= 0;
            if (!came) st->impossible++;
            if (came && new_path) remember(n, &from, &real);
            static Seen seen; note_seen(&seen);
            if (came) { static Machine m; m = from; sweep(n, st, &m); }
            meet_limits(n, st, &from, &seen, 1);
            for (int j = 0; j < 8 && spent[i] + (work - began) <= invent_time; j++) {      /* and from there with what it compares */
                before = from;
                /* a value that is only looked at for zero or its sign is in no comparison: those need invent_one() */
                if (rnd() % 3 == 0 || !plant_compared(n, &seen)) invent_one(n, &seen);
                static Machine tried; tried = before;
                st->forced++; st->fuzzed++;
                if (compare(n, st, 1) < 0) { st->impossible++; continue; }
                if (new_path) { from = tried; note_seen(&seen); j = 0; remember(n, &tried, &real); meet_limits(n, st, &from, &seen, 1); }
            }
        }
        spent[i] += work - began;
    }
    if (kept) put(&real);
}

void native_report(void)
{
    if (!stat || native_mode == NATIVE_OFF) return;
    if (getenv("NATIVE_COVER")) {
        FILE *f = fopen(getenv("NATIVE_COVER"), "wb");
        if (f) { fwrite(native_cover, 1, 0x400000, f); fclose(f); }
    }
    for (int i = 0; i < native_count; i++)
        printf("NATIVE %s %s $%06X calls %lu checked %lu changed %lu fuzzed %lu impossible %lu fails %lu forced %lu lost %lu%s%s\n", native_table[i].file, native_table[i].name, native_table[i].addr,
               stat[i].calls, stat[i].checked, stat[i].changed, stat[i].fuzzed, stat[i].impossible, stat[i].fails, stat[i].forced, stat[i].lost, stat[i].off == 2 && stat[i].calls ? " NOCHECK" : "", spent && spent[i] > invent_time ? " TIMEUP" : "");
}

/* NATIVE_ONLY: names of files or routines with commas between them; a * at the end stands for any rest of a file's name */
static int wanted(const char *list, const Native *n)
{
    for (const char *p = list; *p; p += strcspn(p, ","), p += *p == ',') {
        size_t len = strcspn(p, ",");
        const char *of[2] = {n->file, n->name};
        for (int i = 0; i < 2 && len; i++)
            if (p[len - 1] == '*' ? i == 0 && !strncmp(p, of[i], len - 1) : strlen(of[i]) == len && !strncmp(p, of[i], len)) return 1;
    }
    return 0;
}

void native_init(void)
{
    const char *m = getenv("NATIVE"), *only = getenv("NATIVE_ONLY");
    if (!m || !*m || !strcmp(m, "0")) return;
    stat = calloc(native_count + 1, sizeof *stat);
    is_native = calloc(0x400000, 1);
    for (int i = 0; i < native_count; i++) is_native[native_table[i].addr & 0x3FFFFF] = 1;
    poison = getenv("NATIVE_POISON") != NULL;
    if (getenv("NATIVE_CODE")) {
        FILE *f = fopen(getenv("NATIVE_CODE"), "rb"); is_code = calloc(0x400000, 1);
        if (!f || fread(is_code, 1, 0x400000, f) != 0x400000) { fprintf(stderr, "NATIVE_CODE cannot be read\n"); exit(2); }
        fclose(f);
    }
    if (getenv("NATIVE_SAMPLES")) samples = strtoul(getenv("NATIVE_SAMPLES"), NULL, 10);
    if (getenv("NATIVE_FUZZ")) fuzz_n = strtoul(getenv("NATIVE_FUZZ"), NULL, 10);
    if (getenv("NATIVE_FORCE")) force_n = strtoul(getenv("NATIVE_FORCE"), NULL, 10);
    if (getenv("NATIVE_SEED")) rng = strtoul(getenv("NATIVE_SEED"), NULL, 10) * 2654435761u | 1;
    for (int i = 0; i < native_count; i++)
        if (only && !wanted(only, &native_table[i])) stat[i].off = 1;
    native_mode = !strcmp(m, "check") ? NATIVE_CHECK : NATIVE_ON;
    if (native_mode == NATIVE_CHECK) {
        wr_log[0] = malloc(NWR * sizeof(Wr)); wr_log[1] = malloc(NWR * sizeof(Wr));
        cpu_fail_hook = on_cpu_fail;
        signal(SIGSEGV, on_signal); signal(SIGVTALRM, on_signal); signal(SIGFPE, on_signal);
    }
    native_cover = calloc(0x400000, 1);
    atexit(native_report);
}

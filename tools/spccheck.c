/* The sound CPU's original program beside the C of c/spc_*.c. Built and used by tools/spccheck.py.
 *
 * The original runs on the SPC700 of pc/3rd/lakesnes with a small machine of its own here: memory, the timers by cycles, the ports, the 128 registers of the sound
 * chip as plain memory. There is no sound chip behind them, so nothing but the program writes into the memory. A round goes from one beginning of the program's
 * loop ($0606, in the loader $04BA) to the next. After each round are compared: every write to the sound chip, to $F0-$FF (ports, timers) in their order, which of
 * the two loops it is, the chip's registers, and the memory.
 *
 * Not compared: $01-$06, scratch (test "scratch": the original with random bytes there between the rounds does the same); the stack, only as deep as
 * it was used; $F0-$FF as memory (their writes are). */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spc.h"
#include "spc_driver.h"

enum { LOOP_LOADER = 0x04BA, LOOP_DRIVER = 0x0606, MAX_WRITES = 20000, MAX_CYCLES = 3000000 };
typedef struct { u16 reg; u8 value; } Write;                    /* reg: $00-$FF the chip's, $1F0-$1FF the CPU's */
typedef struct {
    u8 ram[0x10000], regs[0x80], ports_in[4], ports_out[4];
    Write log[MAX_WRITES];
    int writes;
    u8 chip_address, control;
    unsigned target[3], count[3], divider[3];
    u32 cycles;                                                 /* since the round began */
    u32 clock;
    u32 key_off_at; u8 key_off_value;
    Spc *spc;                                                   /* NULL: the C */
    bool in_loader, hangs;
} Machine;

static Machine *one, *two, *now;                                /* one: the original; two: the C, or the original again */
static char message[4000];
static u8 seen[0x10000], seen_ok[0x10000];                      /* instructions run; and in rounds without a difference */
static u8 lowest_stack = 0xFF;
static jmp_buf c_hangs;
static int scramble;
static struct { long rounds, writes, ticks, lost_ticks, key_offs, key_offs_close, hangs, notes; u32 longest; } stat;

static void put(Machine *m, u16 reg, u8 value)
{
    if (m->writes < MAX_WRITES) m->log[m->writes++] = (Write){ reg, value };
}
static void chip_put(Machine *m, u8 reg, u8 value)
{
    put(m, reg, value);
    if (reg < 0x80) m->regs[reg] = value;
}
static void own_put(Machine *m, u8 reg, u8 value)               /* $F1, $F4-$F7, $FA-$FC */
{
    put(m, 0x100 | reg, value);
    if (reg == 0xF1) {
        for (int t = 0; t < 3; t++) if (!(m->control >> t & 1) && value >> t & 1) m->count[t] = m->divider[t] = 0;
        if (value & 0x10) m->ports_in[0] = m->ports_in[1] = 0;
        if (value & 0x20) m->ports_in[2] = m->ports_in[3] = 0;
        m->control = value;
    }
    if (reg >= 0xF4 && reg <= 0xF7) m->ports_out[reg - 0xF4] = value;
    if (reg >= 0xFA && reg <= 0xFC) m->target[reg - 0xFA] = value;
}

/* ---- the original ------------------------------------------------------------------------------------------------ */
static void cycle(Machine *m)
{
    m->cycles++;
    if (++m->clock & 15) return;
    for (int t = 0; t < 3; t++) {
        if (m->clock % (t == 2 ? 16 : 128) || !(m->control >> t & 1)) continue;
        m->divider[t] = (m->divider[t] + 1) & 0xFF;                  /* 8 bits: a target set below it is met only after going round */
        if (m->divider[t] == m->target[t]) { m->divider[t] = 0; m->count[t] = (m->count[t] + 1) & 15; }
    }
}
static u8 spc_reads(void *mem, u16 a)
{
    Machine *m = mem;
    cycle(m);
    if (a < 0xF0 || a > 0xFF) return m->ram[a];
    switch (a) {
    case 0xF2: return m->chip_address;
    case 0xF3: return m->regs[m->chip_address & 0x7F];
    case 0xF4: case 0xF5: case 0xF6: case 0xF7: return m->ports_in[a - 0xF4];
    case 0xFD: case 0xFE: case 0xFF: {
        u8 n = m->count[a - 0xFD];
        m->count[a - 0xFD] = 0;
        if (n && a == 0xFD && m == one) { stat.ticks++; stat.lost_ticks += n - 1; }
        return n;
    }
    }
    return 0;
}
static void spc_writes(void *mem, u16 a, u8 v)
{
    Machine *m = mem;
    cycle(m);
    if (a < 0xF0 || a > 0xFF) { m->ram[a] = v; return; }
    if (a == 0xF2) { m->chip_address = v; return; }
    if (a != 0xF3) { own_put(m, a, v); return; }
    if (m->chip_address == 0x5C && m == one) {
        if (v && v != 0xFF) stat.key_offs++;
        /* the sound chip looks at this register every 64 cycles: what stood there for less may never be seen */
        if (m->key_off_value && !(v & m->key_off_value) && m->clock - m->key_off_at < 64) stat.key_offs_close++;
        m->key_off_at = m->clock;
        m->key_off_value = v == 0xFF ? 0 : v;
    }
    if (m->chip_address == 0x4C && m == one) stat.notes++;
    chip_put(m, m->chip_address, v);
}
static void spc_idles(void *mem, bool waiting) { (void)waiting; cycle(mem); }

static void run_original(Machine *m)
{
    m->writes = 0;
    m->cycles = 0;
    u32 waited = 0;
    do {
        if (m == one) seen[m->spc->pc] = 1;
        u16 before = m->spc->pc;
        u32 c = m->cycles;
        spc_runOpcode(m->spc);
        if (before == 0x0653 || before == 0x0655) waited += m->cycles - c;
        if (m == one && m->spc->pc >= 0x05EC && m->spc->sp < lowest_stack) lowest_stack = m->spc->sp;
        if (m->cycles > MAX_CYCLES) { m->hangs = true; return; }
    } while (m->spc->pc != LOOP_LOADER && m->spc->pc != LOOP_DRIVER);
    m->in_loader = m->spc->pc == LOOP_LOADER;
    if (m == one && m->control & 1 && !m->in_loader && m->cycles - waited > stat.longest) stat.longest = m->cycles - waited;
}

/* ---- the C ---------------------------------------------------------------------------------------------------------- */
static u8 c_read(u8 reg)
{
    if (reg >= 0xF4 && reg <= 0xF7) return now->ports_in[reg - 0xF4];
    if (reg == 0xFD || reg == 0xFE) {
        if (!(now->control >> (reg - 0xFD) & 1)) longjmp(c_hangs, 1);           /* the timer stands still: it would wait for ever */
        return 1;
    }
    return 0;
}
static void c_write(u8 reg, u8 value) { own_put(now, reg, value); }
static u8 c_chip_read(u8 reg) { return now->regs[reg & 0x7F]; }
static void c_chip_write(u8 reg, u8 value) { chip_put(now, reg, value); }
static SpcHost host = { 0, c_read, c_write, c_chip_read, c_chip_write };

static void run_c(Machine *m)
{
    now = m;
    host.ram = m->ram;
    spc_host = &host;
    m->writes = 0;
    if (setjmp(c_hangs)) { m->hangs = true; return; }
    if (m->in_loader) {
        u16 go = spc_loader_round();
        if (go == SPC_START) { spc_driver_start(); m->in_loader = false; }
    } else m->in_loader = !spc_driver_round();
}

/* ---- for the script ------------------------------------------------------------------------------------------------ */
const char *chk_message(void) { return message; }
void chk_stats(long *out) { long v[] = { stat.rounds, stat.writes, stat.ticks, stat.lost_ticks, stat.key_offs, stat.key_offs_close, stat.hangs, stat.longest, lowest_stack, stat.notes }; memcpy(out, v, sizeof v); }
const u8 *chk_seen(void) { return seen_ok; }
u8 *chk_ram(int which) { return which ? two->ram : one->ram; }
int chk_hangs(void) { return one->hangs; }

static Machine *make(bool original, const u8 *loader, int bytes, u16 to)
{
    Machine *m = calloc(1, sizeof *m);
    memcpy(m->ram + to, loader, bytes);
    m->in_loader = true;
    if (original) {
        m->spc = spc_init(m, spc_reads, spc_writes, spc_idles);
        spc_reset(m->spc, true);
        m->spc->resetWanted = false;
        m->spc->pc = LOOP_LOADER;
        m->spc->sp = 0xEF;                                      /* as the console's start program leaves it */
    }
    return m;
}
static void drop(Machine *m) { if (m) { if (m->spc) spc_free(m->spc); free(m); } }
/* scratch != 0: no C, but the original twice, the second one with random bytes in $01-$06 at each beginning of a round */
void chk_new(const u8 *loader, int bytes, u16 to, int scratch)
{
    drop(one); drop(two);
    scramble = scratch;
    one = make(true, loader, bytes, to);
    two = make(scratch != 0, loader, bytes, to);
    srand(scratch);
}
void chk_ports(u8 a, u8 b, u8 c, u8 d) { u8 p[4] = { a, b, c, d }; memcpy(one->ports_in, p, 4); memcpy(two->ports_in, p, 4); }

static const char *reg_name(u16 reg) { static char t[2][20]; static int k; k ^= 1; sprintf(t[k], reg & 0x100 ? "cpu %02X" : "chip %02X", reg & 0xFF); return t[k]; }

static bool compare(void)
{
    char *t = message;
    int faults = 0;
    message[0] = 0;
    if (one->hangs != two->hangs) { t += sprintf(t, "waits for ever: %d, %d\n", one->hangs, two->hangs); faults++; }
    if (one->in_loader != two->in_loader) { t += sprintf(t, "in the loader: %d, %d\n", one->in_loader, two->in_loader); faults++; }
    if (one->ports_out[0] != two->ports_out[0] || one->ports_out[1] != two->ports_out[1]) { t += sprintf(t, "ports differ\n"); faults++; }
    if (one->writes == MAX_WRITES || two->writes == MAX_WRITES) { t += sprintf(t, "too many writes for the log\n"); faults++; }
    for (int i = 0; i < one->writes || i < two->writes; i++) {
        Write *a = i < one->writes ? &one->log[i] : NULL, *b = i < two->writes ? &two->log[i] : NULL;
        if (a && b && a->reg == b->reg && a->value == b->value) continue;
        t += sprintf(t, "write %d of %d, %d: original ", i, one->writes, two->writes);
        t += a ? sprintf(t, "%s = %02X", reg_name(a->reg), a->value) : sprintf(t, "none");
        t += b ? sprintf(t, ", other %s = %02X\n", reg_name(b->reg), b->value) : sprintf(t, ", other none\n");
        faults++;
        break;
    }
    if (memcmp(one->regs, two->regs, 0x80)) { t += sprintf(t, "the chip's registers differ\n"); faults++; }
    int bytes = 0;
    if (memcmp(one->ram + 0x200, two->ram + 0x200, 0xFE00) || memcmp(one->ram, two->ram, 1) || memcmp(one->ram + 7, two->ram + 7, 0xE9) || memcmp(one->ram + 0x100, two->ram + 0x100, 0x100))
        for (int a = 0; a < 0x10000; a++) {
            if (one->ram[a] == two->ram[a]) continue;
            if (a >= 1 && a <= 6) continue;
            if (a >= 0xF0 && a <= 0xFF) continue;
            if (a > 0x100 + lowest_stack && a <= 0x1FF) continue;
            if (bytes++ < 12) t += sprintf(t, "memory %04X: %02X, %02X\n", a, one->ram[a], two->ram[a]);
        }
    if (bytes) t += sprintf(t, "%d bytes of memory\n", bytes);
    return faults == 0 && bytes == 0;
}

/* rounds with the ports as they are. Returns how many went well; fewer than asked for: a difference, or both hang (chk_hangs) */
int chk_run(int rounds)
{
    for (int i = 0; i < rounds; i++) {
        if (one->hangs) return i;
        if (scramble) for (int a = 1; a <= 6; a++) two->ram[a] = rand() >> 7;
        run_original(one);
        if (two->spc) run_original(two); else run_c(two);
        if (!compare()) return i;
        stat.rounds++;
        stat.writes += one->writes;
        if (one->hangs) { stat.hangs++; return i + 1; }
    }
    for (int a = 0; a < 0x10000; a++) seen_ok[a] |= seen[a];
    return rounds;
}

/* bytes through the loader, one message each, as the main processor sends them */
int chk_load(const u8 *data, int bytes, u16 to)
{
    static u8 number;
    number = one->ram[0x04DE];
    for (int i = 0; i < bytes; i++, to++) {
        number = (number ^ 0x80) | 1;
        chk_ports(number, data[i], to & 0xFF, to >> 8);
        if (chk_run(1) != 1) return i;
        if (one->ports_out[0] != number || one->ram[to] != data[i]) { sprintf(message, "the loader did not take byte %d\n", i); return i; }
    }
    return bytes;
}

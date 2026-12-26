/* The original's memory as the readable C sees it. Rules: docs/PORT.md.
 * The C keeps no state of its own: everything lives in the console's memory (snes, pc/src/snes.h), so that the original's routines and the C
 * can take turns, and saved states, rewind and the comparison with the original keep working. */
#ifndef GAME_H
#define GAME_H
#include <stdint.h>
#include <stdbool.h>
#include "cpu.h"
#include "snes.h"

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32;

/* WRAM by its offset ($0000-$1FFFF); 16-bit values may lie at odd addresses */
typedef struct { u16 v; } __attribute__((packed, may_alias)) u16_any;
#define W8(a)  (snes.wram[(a) & 0x1FFFF])
#define W16(a) (((u16_any *)&snes.wram[(a) & 0x1FFFF])->v)
#define SRAM16(a) (((u16_any *)&snes.sram[(a) & 0x7FF])->v)

/* ROM (or anything else) by its CPU address */
static inline u8  rom8(u32 a)  { return snes.rom[a & 0x3FFFFF]; }
static inline u16 rom16(u32 a) { return (u16)(rom8(a) | rom8(a + 1) << 8); }
static inline u32 rom24(u32 a) { return rom16(a) | (u32)rom8(a + 2) << 16; }
static inline u8  mem8(u32 a)  { return bus_read(a & 0xFFFFFF); }                /* a pointer that may go anywhere */
static inline u16 mem16(u32 a) { u8 lo = mem8(a); return (u16)(lo | mem8(a + 1) << 8); }

/* hardware registers: the order of the writes is compared */
static inline void reg8(u16 r, u8 v)   { bus_write(r, v); }
static inline void reg16(u16 r, u16 v) { bus_write(r, v & 0xFF); bus_write(r + 1, v >> 8); }
static inline u8   regr8(u16 r)        { return bus_read(r); }
static inline u16  regr16(u16 r)       { u8 lo = bus_read(r); return (u16)(lo | bus_read(r + 1) << 8); }

/* ---- a routine of the original in C ---------------------------------------------------------------------
 *
 *   NATIVE(0x8081C7, start_step_list, RTS, 0) { start_step_list(cpu.a); }
 *
 * at the start of a line, below the C function: address, name, how it returns (RTS, RTL or OBJ), and which registers carry a RESULT. The body moves the
 * registers into arguments and results back. tools/stage.py finds these lines by itself, and the program calls the body in place of the
 * original wherever the game enters that address. S, D, DB and the M/X widths are always compared, A/X/Y and flags only if named: name
 * everything a caller uses. */
enum { OBJ = 0 /* jml [$05A9]: the end of an object's routine */, RTS = 2, RTL = 3, GO = 4, IRQ = 5 /* they do not return: below */,
       JMP = 8 /* never returns: ends with leave_to() */, RTS_OR_JMP = 10, RTL_OR_JMP = 11 /* returns, or ends with leave_to() */ };
/* GO: a routine that the game enters by a jump and that never comes back: the set-up of a screen, a frame's routine that the NMI jumps to. Its C ends by saying where the game goes
 * on (c/frames.h: wait_at(), jump_to()): at a `wai`, where the frame is over, or at another routine. It sets the stack as the original does. Nothing of the C is in use on the
 * computer's stack then: a saved state is taken inside the `wai`, which stays the runtime's.
 * IRQ: the routine of an interrupt. It ends where it jumps through a pointer, or behind its `rti`, and may run in the middle of anything. */
enum { A = 1, X = 2, Y = 4, C = 8, Z = 16, N = 32, V = 64, AL = 128 /* the low byte of A only */ };
#define NATIVE(addr, name, ret, results) void native_##name(void)
/* ---- routines that leave (from ../dkc2) ----------------------------------------------------------------------
 *
 *   NATIVE(0x81D5EA, wait_for_end_of_credits, RTL_OR_JMP, 0) { ... }        and somewhere inside:   leave_to(0xB8974B);
 *
 * leave_to() ends the C, however deep in C functions it is called, and the game goes on at `place` with the registers and the stack as the C left them: the original drops its
 * callers there. `place` is a leaving place: the entry of a routine whose NATIVE line says GO or JMP, or a `wai` (after frame_over(), c/frames.h). The comparison runs the
 * original to its return or to the first leaving place; the C must get to the same one with the same S, memory, registers and hardware writes. What is compared of the registers:
 * into a GO routine all of them, as there; at a `wai` what the NMI keeps; into a JMP routine what the fourth field of ITS line names, which are the registers it TAKES.
 * For RTS_OR_JMP and RTL_OR_JMP the field names the results of a return, as ever. A GO routine may end with leave_to(), too. */
__attribute__((noreturn)) void leave_to(u32 place);

/* call a routine that is still the original's (RTS: jsr, RTL: jsl, OBJ: a jump to one that ends with jml [$05A9]). Registers go in and out through cpu. It must return, and must not wait for a frame. */
void original(u32 addr, int ret);
void original_from(u32 addr, int ret, u16 from);       /* the same, with the return address that the original's call pushes: for a routine that may not come back */

/* the same with `at`, the address of the original's jsr or jsl. And for a C function called in its place: the return address goes on the stack, because what lies above S at the
 * leaving place is compared; after a call that came back, returned_near() or returned_far() take it off again. (names of ../dkc2) */
static inline void original_at(u32 at, u32 addr, int ret) { original_from(addr, ret, (u16)(at + ret)); }
static inline void call_near(u32 at) { push16((u16)(at + 2)); }
static inline void call_far(u32 at)  { push8(at >> 16); push16((u16)(at + 3)); }
static inline void returned_near(void) { cpu.s += 2; }
static inline void returned_far(void)  { cpu.s += 3; }

/* What the game always keeps to, with the reason in a comment beside it: "the sprite pointer is inside the buffer". In the check, invented values
 * that break it do not count; a real call that breaks it is reported as a failure. Never use it to hide a difference. */
void native_assume(const char *what, const char *file, int line);
#define ASSUME(cond) do { if (!(cond)) native_assume(#cond, __FILE__, __LINE__); } while (0)

/* flags for results */
static inline void set_nz(u16 v) { cpu.n = v >> 15; cpu.z = v == 0; }

/* ---- memory everybody uses (names: cfg/ram.d/, docs/kernel.md) ---------------------------------------- */
#include "ram.h"
#endif

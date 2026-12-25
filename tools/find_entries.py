#!/usr/bin/env python3
"""Code that only data reaches: walks the game's scripts, records and lists in the ROM and writes cfg/entries.d/dispatch.txt from nothing.

  tools/find_entries.py            writes the file and says how many entries each mechanism gave
  tools/find_entries.py --check    writes nothing; fails if the file in cfg/ differs from what the ROM gives
  tools/find_entries.py --gaps     after make disasm: the stretches of the code banks that are not decoded, and what is known of them
  tools/find_entries.py --verify   after make disasm: is the decoded code code? One line for each check, fails on a finding

Plain tables of addresses are not here but in cfg/jump_tables.txt, which tools/disasm.py reads itself. What each mechanism is, who sets the
pointer and why a list ends where it ends: docs/dispatch.md. Every walker checks the layout it expects and stops with a message if the ROM
is another one. All routines found here run with A and the index registers 16 bits wide (no walker has met a script that says otherwise).
An address that another file of cfg/entries.d names already is left out. The file holds addresses and our own words only, no byte of the ROM."""
import glob, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game

OUT = os.path.join(game.DIR, "cfg/entries.d/dispatch.txt")
rom = open(os.path.join(game.DIR, game.ROM), "rb").read()


def off(a): return (a & 0x3F0000) | (a & 0xFFFF)
def b(a): return rom[off(a)]
def w(a): return rom[off(a)] | rom[off(a) + 1] << 8
def far(a): return w(a) | b(a + 2) << 16
def need(ok, text):
    if not ok: sys.exit("find_entries: " + text)


found = {}          # address -> why (the first reason wins)
counts = {}
data = {}           # ROM offset -> what the walkers know this byte to be (for --gaps)


def mark(a, n, kind):
    for k in range(off(a), off(a) + n): data.setdefault(k, kind)


def entry(a, why, kind):
    need(a >> 16 >= 0x80 and a & 0x8000, "%06X (%s) is not an address of code" % (a, why))
    if a not in found:
        found[a] = why
        counts[kind] = counts.get(kind, 0) + 1


# ---- 1. animation scripts of bank $BE -------------------------------------------------------------------------------------------
# $BE8572: one word for each animation, the address of its script in bank $BE. The table ends where the first script begins.
# A script is a row of steps. A byte below $80 begins a picture: time, then the picture's number (3 bytes). $80 and above is a command;
# the interpreter ($BE80F6) takes its routine from the table at $BE83CD. Bytes each command takes, itself included:
ANIM_TABLE, ANIM_COMMANDS = 0xBE8572, 0xBE83CD
ANIM_LEN = {0x80: 1, 0x81: 4, 0x82: 3, 0x83: 3, 0x84: 4, 0x85: 6, 0x86: 10, 0x87: 8, 0x88: 5, 0x89: 6, 0x8A: 10, 0x8B: 8, 0x8C: 5, 0x8D: 5,
            0x8E: 2, 0x8F: 2, 0x90: 2, 0x91: 1}
ANIM_STAY = 0xBE811B          # what a $83 routine jumps to while its condition does not hold; as an operand: stay here for ever


def animations():
    first = min(w(ANIM_TABLE + 2 * i) for i in range(4))
    n = 0
    while ANIM_TABLE + 2 * n < (0xBE0000 | first):
        first = min(first, w(ANIM_TABLE + 2 * n)); n += 1
    need(ANIM_TABLE + 2 * n == (0xBE0000 | first), "the animation table does not end where its first script begins")
    need(w(ANIM_COMMANDS) == 0x814C and w(ANIM_COMMANDS + 2 * 0x11) == 0x814C, "the animation commands are not where they were")
    mark(ANIM_TABLE, 2 * n, "table of the animation scripts")
    seen, work = set(), [0xBE0000 | w(ANIM_TABLE + 2 * i) for i in range(n)]
    while work:
        a = work.pop()
        while a not in seen:
            seen.add(a)
            c = b(a)
            mark(a, 3 if c < 0x80 else ANIM_LEN.get(c, 1), "animation script")
            if c < 0x80: a += 3; continue
            need(c in ANIM_LEN, "animation script: unknown command %02X at %06X" % (c, a))
            if c == 0x81: entry(far(a + 1), "animation script at %06X: call" % a, "animation scripts ($BE): routine called once (command $81)")
            if c == 0x83: entry(0xBE0000 | w(a + 1), "animation script at %06X: wait until" % a, "animation scripts ($BE): condition to go on (command $83)")
            if c == 0x84 and far(a + 1): entry(far(a + 1), "animation script at %06X: every frame" % a, "animation scripts ($BE): routine for every frame (command $84)")
            if c == 0x82: work.append(0xBE0000 | w(a + 1))
            if c in (0x80, 0x82, 0x91) or c == 0x83 and (0xBE0000 | w(a + 1)) == ANIM_STAY: break
            a += ANIM_LEN[c]
    return n, len(seen)


# ---- 2. scripts that make objects, bank $B5 --------------------------------------------------------------------------------------
# One after the other from $B5856D to the first word that is neither a field of an object nor a command nor zero. A word below $8000 is the
# address of a field, the next word its value. $80xx and above is a command (table $B58080); command $95 calls the routine named in
# its operand, in bank $B5.
SPAWN_FIRST = 0xB5856D
SPAWN_LEN = {0x80: 0, 0x81: 4, 0x82: 4, 0x83: 0, 0x84: 2, 0x85: 2, 0x86: 4, 0x87: 2, 0x88: 4, 0x89: 2, 0x8A: 2, 0x8B: 2, 0x8C: 2, 0x8D: 4, 0x8E: 4,
             0x8F: 6, 0x90: 6, 0x91: 4, 0x92: 6, 0x93: 2, 0x94: 8, 0x95: 4, 0x96: 4, 0x97: 4}


def spawn_scripts():
    def script(a):                      # -> the address behind it and the routines it calls, or None if this is no script
        calls = []
        while a < 0xB5FFFC:
            v = w(a)
            if v < 0x8000:
                if not 0x0AE5 <= v < 0x1800: return None            # the fields of the objects lie there
                a += 4; continue
            c = v >> 8
            if c not in SPAWN_LEN or v & 0xFF: return None
            if c == 0x95: calls.append((a, 0xB50000 | w(a + 2)))
            if c == 0x82: called.add(0xB50000 | w(a + 2))
            if not SPAWN_LEN[c]: return a + 2, calls
            a += SPAWN_LEN[c]
        return None
    a, starts, called = SPAWN_FIRST, set(), set()
    while True:
        r = script(a)
        if r is None:
            if w(a): break
            a += 2; continue                # a word of zero stands between some scripts
        starts.add(a)
        mark(a, r[0] - a, "script that makes objects")
        for at, routine in r[1]: entry(routine, "object script at %06X" % at, "scripts that make objects ($B5): routine called (command $95)")
        a = r[0]
    need(len(starts) > 1000 and called <= starts, "the scripts that make objects do not parse as one row: %d, %s" % (len(starts), ["%06X" % x for x in sorted(called - starts)][:5]))
    return len(starts), a


# ---- 3. what a level's list of things calls, bank $BD --------------------------------------------------------------------------
# $BD8000: one word for each of the 230 levels, the address of its list. A list is a row of records of 8 bytes: kind (1-16), x, two more
# words; kind 0 ends it. $BDFE8A calls the routine of the kind (table $BDF8D2). Kind 8 ($BDFD22) calls the routine named in the
# record's last word, in bank $BD, when the camera gets there.
LEVELS = 230


def level_lists():
    # $BFFDC8: one word for each level, what it sets up when it is loaded: lda $BFFDC8,x / jml [$7A] at $8086D5, with $7C = $80
    for level in range(LEVELS):
        entry(0x800000 | w(0xBFFDC8 + 2 * level), "level %d, word at %06X" % (level, 0xBFFDC8 + 2 * level), "set-up of a level (table $BFFDC8, routines in bank $80)")
    mark(0xBFFDC8, 2 * LEVELS, "table of the levels' set-up")
    mark(0xBD8000, 2 * LEVELS, "table of the levels' lists")
    records = 0
    for level in range(LEVELS):
        a = 0xBD0000 | w(0xBD8000 + 2 * level)
        mark(a, 2, "list of a level")                     # also the end mark of an empty list
        while w(a):
            mark(a, 10, "list of a level")
            need(w(a) <= 16, "level %d: record of kind %d at %06X" % (level, w(a), a))
            if w(a) == 8: entry(0xBD0000 | w(a + 6), "level %d, record at %06X" % (level, a), "lists of the levels ($BD): routine of a record of kind 8")
            a += 8; records += 1
    return records


# ---- 4. sequences of bank $BC -----------------------------------------------------------------------------------------------------
# $BCC3B8: one word for each sequence ($1105,x of an object, read at $BCEFCE), the address of its records of 8 bytes: routine in bank
# $BC, when to call it (0 never, 1 when the record begins, 2 in every frame), time, picture. A time of $FFFE or $FFFF ends the sequence;
# those without such an end are stepped from outside and end where the next sequence begins.
def sequences():
    table = 0xBCC3B8
    n, first = 0, 0xFFFF
    while table + 2 * n < (0xBC0000 | first):
        first = min(first, w(table + 2 * n)); n += 1
    need(table + 2 * n == (0xBC0000 | first), "the table of sequences does not end where the first sequence begins")
    starts = {0xBC0000 | w(table + 2 * i) for i in range(n)}
    mark(table, 2 * n, "table of the sequences")
    for start in sorted(starts):
        a = start
        while a == start or a not in starts:
            routine, when, time = w(a), w(a + 2), w(a + 4)
            if when > 2 or (when and routine < 0x8000): break
            mark(a, 8, "sequence")
            if when: entry(0xBC0000 | routine, "sequence at %06X, record at %06X" % (start, a), "sequences ($BC): routine of a record")
            if time >= 0xFFFE: break
            a += 8
    return n


# ---- 5. what the NMI jumps to, and the steps of a level's frame, bank $80 ---------------------------------------------------------
# The NMI ($80A97A) ends in jmp ($001C). $1C is set in three ways only, each time from a number in the code: lda #routine and then
# jmp $80C20B, jmp $80810E or sta $1C. The level's frame ($8080A9) calls the step $0508, which $8081C7 takes from a list of words whose
# address is in A (lda #list, then jsr $8081C7, jsl or jml $8081C3). The lists stand one behind the other from $8081E1 to the routine
# at $8081F3; a step goes on to the next one with jmp $8081CF, so a list has no end mark.
STEP_LISTS_END = 0x8081F3


def frame_routines():
    lists = set()
    for bank in range(0x40):
        base = bank << 16 | 0x8000
        for k in range(base, base + 0x7FF8):
            if rom[k] != 0xA9: continue
            v, nxt = rom[k + 1] | rom[k + 2] << 8, rom[k + 3:k + 7]
            if bank == 0 and (nxt[:3] in (b"\x4C\x0B\xC2", b"\x4C\x0E\x81") or nxt[:2] == b"\x85\x1C"):
                entry(0x800000 | v, "lda #$%04X at %06X" % (v, 0x800000 | k), "what the NMI jumps to ($1C)")
            if bank == 0 and nxt[:3] == b"\x20\xC7\x81" or nxt in (b"\x22\xC3\x81\x80", b"\x5C\xC3\x81\x80"):
                need(0x81E1 <= v < STEP_LISTS_END & 0xFFFF, "a list of steps at %04X, named at %06X" % (v, 0x800000 | k))
                lists.add(0x800000 | v)
    need(lists, "no list of steps found")
    mark(min(lists), STEP_LISTS_END - min(lists), "lists of steps")
    for a in range(min(lists), STEP_LISTS_END, 2):
        entry(0x800000 | w(a), "list of steps, word at %06X" % a, "steps of a level's frame ($0508)")
    return len(lists)


# ---- 6. the scripts of bank $81 (the Kongs' family at the end of the game, probably) ---------------------------------------------
# A second interpreter of the same kind as the animations', at $81D8F9, with its own commands (table $81D9E6). Its scripts are named
# by address: in word 14 of the 18-byte records from $81D9FA (the row ends with a negative word; $81D4CE reads it), and in the code as
# lda #script, then jsl or jml $81D8CB (for CurObject) or $81D8BA (for a new object; found by hand on 2026-12-24, it had been missed here).
CAST_RECORDS, CAST_STAY = 0x81D9FA, 0x81D91E
CAST_LEN = {0x80: 1, 0x81: 4, 0x82: 3, 0x83: 3, 0x84: 2, 0x85: 2, 0x86: 2, 0x87: 2, 0x88: 3, 0x89: 1}


def cast_scripts():
    need(w(0x81D9E6) == 0xD94F and w(0x81D9E6 + 18) == 0xD94F, "the commands of bank $81's scripts are not where they were")
    work, a = [], CAST_RECORDS
    while w(a) < 0x8000:
        mark(a, 18, "records of bank $81")
        work.append(0x810000 | w(a + 14)); a += 18
    need(len(work) > 20, "the records at $81D9FA are not what they were")
    base = 0x018000
    for k in range(base, base + 0x7FF8):
        if rom[k] == 0xA9 and rom[k + 3:k + 7] in (b"\x22\xCB\xD8\x81", b"\x5C\xCB\xD8\x81", b"\x22\xBA\xD8\x81", b"\x5C\xBA\xD8\x81"): work.append(0x810000 | rom[k + 1] | rom[k + 2] << 8)
    entry(0x81D911, "where command $81 of bank $81's scripts comes back to (pea $D910)", "scripts of bank $81: return of command $81")
    roots, seen = len(set(work)), set()
    while work:
        a = work.pop()
        while a not in seen:
            seen.add(a)
            c = b(a)
            mark(a, 3 if c < 0x80 else CAST_LEN.get(c, 1), "script of bank $81")
            if c < 0x80: a += 3; continue
            need(c in CAST_LEN, "script of bank $81: unknown command %02X at %06X" % (c, a))
            if c == 0x81: entry(far(a + 1), "script of bank $81 at %06X: call" % a, "scripts of bank $81: routine called once (command $81)")
            if c == 0x83: entry(0x810000 | w(a + 1), "script of bank $81 at %06X: wait until" % a, "scripts of bank $81: condition to go on (command $83)")
            if c in (0x82, 0x88): work.append(0x810000 | w(a + 1))
            if c in (0x80, 0x82, 0x89) or c == 0x83 and (0x810000 | w(a + 1)) == CAST_STAY: break
            a += CAST_LEN[c]
    return roots, len(seen)


# ---- 7. two rows of lists in bank $B6 (type $48 makes platforms, type $4C enemies) ------------------------------------------------------------
# A list is a row of records that begin with the address of a routine in bank $B6; a word of zero ends it, and the word behind that is
# the list to go on with. $B687B1 reads records of 10 bytes (jsr ($0000,x) at $B687D2), $B697BC records of 6 bytes ($B697D6). The
# objects get the address of their list from the script that makes them. Each row begins behind a routine and ends where the next
# word is neither a routine nor the end of a list.
def boss_lists():
    n = 0
    for first, size in ((0xB68813, 10), (0xB68A4E, 6)):
        a = first
        while True:
            start = a
            while 0x8000 <= w(a) < 0xB000:
                entry(0xB60000 | w(a), "record of %d bytes at %06X" % (size, a), "lists of bank $B6: routine of a record")
                a += size
            if a == start or w(a) or not first <= (0xB60000 | w(a + 2)) <= a: break
            mark(start, a + 4 - start, "list of bank $B6")
            a += 4; n += 1
        need(a > first, "no list at %06X" % first)
    return n


# tables whose end has another reason than the three that --verify knows
OTHER_ENDS = {0x81D9E6: "commands $80-$89, as the interpreter at $81D941 counts them; the records of $81D9FA follow",
              0xBFF84A: "nine states; behind it stand the numbers that $BFF87E reads with $F85C,y"}


# ---- --verify: is what tools/disasm.py decoded code? --------------------------------------------------------------------------------
def verify():
    """Reads build/disasm.json and build/game.cdl. One line for each check; the return value is the number of findings that must be none."""
    import json
    from disasm import OPS, decode, cpu_addr, rom_off, branch_target
    cdl = open(os.path.join(game.DIR, game.CDL), "rb").read()
    d = json.load(open(os.path.join(game.DIR, "build/disasm.json")))
    ins = {o: (s, bool(m), bool(x), inf) for o, s, m, x, inf in d["insns"]}
    inner = {o + k for o, (s, *_) in ins.items() for k in range(1, s)}
    falls, inside, lost, joins, hard, bad, odd = [], [], [], [], [], [], []
    for o in sorted(ins):
        s, m8, x8, inf = ins[o]
        i = decode(rom, o, m8, x8)
        pc = cpu_addr(o)
        if i.name in ("brk", "cop", "wdm", "stp"): bad.append("%06X %s%s" % (pc, i.name, "" if inf else " (seen running)"))
        if inf and i.name in ("mvn", "mvp", "xce", "sed"): odd.append("%06X %s" % (pc, i.name))
        if inf and i.mode in ("long", "longx") and not (i.operand >> 16 in (0, 0x7E, 0x7F) or i.operand >> 16 >= 0x80):
            odd.append("%06X %s $%06X" % (pc, i.name, i.operand))
        nm, nx = m8, x8
        if i.name == "rep": nm, nx = m8 and not i.operand & 0x20, x8 and not i.operand & 0x10
        if i.name == "sep": nm, nx = m8 or bool(i.operand & 0x20), x8 or bool(i.operand & 0x10)

        def join(to, how):
            tm, tx = ins[to][1], ins[to][2]
            if (tm, tx) == (nm, nx): return
            text = "%06X %s %06X: comes with m%d x%d, decoded m%d x%d" % (pc, how, cpu_addr(to), 8 if nm else 16, 8 if nx else 16, 8 if tm else 16, 8 if tx else 16)
            mode = OPS[rom[to]][1]
            (hard if mode == "immM" and tm != nm or mode == "immX" and tx != nx else joins).append(text)
        t = branch_target(i)
        if t is not None:
            to = rom_off(t)
            if to is None:
                if inf and i.name in ("jsr", "jmp", "jsl", "jml"): odd.append("%06X %s to $%06X, which is not ROM" % (pc, i.name, t))
            elif to in inner: inside.append("%06X -> %06X" % (pc, t))
            elif to not in ins: lost.append("%06X %s %06X" % (pc, i.name, t))
            else: join(to, i.name + " ->")
        if i.name in ("rts", "rtl", "rti", "jmp", "jml", "bra", "brl", "stp"): continue
        n = o + s
        if n in inner: inside.append("%06X runs into the middle of %06X" % (pc, cpu_addr(n)))
        elif n not in ins:
            if i.name not in ("plp", "wai"): falls.append("%06X %s" % (pc, i.name))       # after plp the widths are unknown; a wai that an NMI never returns to
        elif i.name != "plp": join(n, "runs on into")
    seen = sum(1 for o in ins if cdl[o] & 1)
    unseen_code = [o for o in range(len(rom)) if cdl[o] & 1 and o not in ins and o not in inner]
    widths = [o for o, (s, m8, x8, inf) in ins.items() if cdl[o] & 1 and (bool(cdl[o] & 0x20), bool(cdl[o] & 0x10)) != (m8, x8)]
    # tables: each ends where the lowest routine it names begins, where the next table begins, or where decoded code follows
    tables = sorted((int(base), len(t)) for base, (_, t) in d["tables"].items())
    loose = []
    lines = [l.split("#")[0].split(";")[0].split() for l in open(os.path.join(game.DIR, "cfg/jump_tables.txt"))]
    step = {rom_off(int(f[0], 16)): 4 if "step4" in f else 2 for f in lines if f}
    for base, n in tables:
        end = base + step.get(base, 2) * n
        lowest = min([x for x in d["tables"][str(base)][1] if x > base] or [0])
        if not (end == lowest or end in ins or any(end == b2 for b2, _ in tables) or cpu_addr(base) in OTHER_ENDS):
            loose.append("%06X: %d entries, ends at %06X" % (cpu_addr(base), n, cpu_addr(end)))
    unpinned = ["%06X" % cpu_addr(base) for base, n in tables if base not in step]

    def line(what, found, must_be_none=True):
        print("%-78s %5d%s" % (what, len(found), "" if not found or not must_be_none else "   <-- FINDING"))
        for f in found[:12 if must_be_none else 0]: print("      " + f)
        return len(found) if must_be_none else 0
    print("%d instructions decoded, %d of them seen running, %d only inferred" % (len(ins), seen, len(ins) - seen))
    n = line("decoded code that runs on into bytes that are not decoded", falls)
    n += line("jumps, branches and calls into the middle of an instruction", inside)
    n += line("jumps, branches and calls to ROM that is not decoded", lost)
    n += line("joins where an instruction's length depends on a width that differs", hard)
    line("joins with other widths at an instruction that does not depend on them", joins, False)
    n += line("brk, cop, wdm, stp", bad)
    n += line("inferred code with mvn, mvp, xce, sed or a long address outside ROM and RAM", odd)
    n += line("bytes the log saw as code that are not decoded", ["%06X" % cpu_addr(o) for o in unseen_code])
    # the log keeps "ran with 8 bits at least once": code that is reached both ways is in it with 8. That matters only where the length depends on it (as for the joins above).
    matters = [o for o in widths if OPS[rom[o]][1] == "immM" and bool(cdl[o] & 0x20) != ins[o][1] or OPS[rom[o]][1] == "immX" and bool(cdl[o] & 0x10) != ins[o][2]]
    n += line("instructions seen running with other widths than decoded, length depends on it", ["%06X" % cpu_addr(o) for o in matters])
    line("the same, length does not depend on it: %s" % " ".join("%06X" % cpu_addr(o) for o in widths if o not in matters), [o for o in widths if o not in matters], False)
    n += line("tables that end neither at their lowest routine, the next table, nor at code", loose)
    n += line("tables that cfg/jump_tables.txt does not name", unpinned)
    return n


# ---- --gaps: what is not decoded in the banks that hold code ------------------------------------------------------------------------
def gaps(least=64):
    """Every stretch of bytes without an instruction or a table word in the upper halves of the code banks: how much of it the walkers
    above know as data, how much the log saw read as data, and how much is neither."""
    import json
    from disasm import cpu_addr, rom_off
    cdl = open(os.path.join(game.DIR, game.CDL), "rb").read()
    d = json.load(open(os.path.join(game.DIR, "build/disasm.json")))
    used = bytearray(len(rom))
    for o, s, *_ in d["insns"]: used[o:o + s] = b"\x01" * s
    for f in (l.split("#")[0].split(";")[0].split() for l in open(os.path.join(game.DIR, "cfg/jump_tables.txt"))):
        if f:
            for k in range(int(f[1])): used[rom_off(int(f[0], 16)) + 2 * k * (2 if "step4" in f else 1):][:2] = b"\x01\x01"; \
                used[rom_off(int(f[0], 16)) + 2 * k * (2 if "step4" in f else 1)] = used[rom_off(int(f[0], 16)) + 2 * k * (2 if "step4" in f else 1) + 1] = 1
    total = [0, 0, 0]
    rows = []
    for bank in sorted({o >> 16 for o, *_ in d["insns"]}):
        k, end = bank << 16 | 0x8000, (bank + 1) << 16
        while k < end:
            if used[k]: k += 1; continue
            e = k
            while e < end and not used[e]: e += 1
            known = sum(1 for j in range(k, e) if j in data)
            read = sum(1 for j in range(k, e) if j not in data and cdl[j] & 2)
            rest = e - k - known - read
            for n, v in enumerate((known, read, rest)): total[n] += v
            if e - k >= least:
                kinds = sorted({data[j] for j in range(k, e) if j in data})
                rows.append((cpu_addr(k), cpu_addr(e - 1), e - k, known, read, rest, ", ".join(kinds)))
            k = e
    print("not decoded in the code banks' upper halves: %d bytes; %d are scripts, lists and tables walked here, %d more were read as data in play, %d neither" % (sum(total), *total))
    print("stretches of %d bytes and more:   from-to  bytes  walked  read  neither" % least)
    for r in rows: print("  %06X-%06X %6d %6d %6d %6d  %s" % r)


def main():
    if "--verify" in sys.argv[1:]:
        sys.exit(1 if verify() else 0)
    n, steps = animations()
    print("animations: %d scripts, %d steps" % (n, steps))
    n, end = spawn_scripts()
    print("scripts that make objects: %d, up to $%06X" % (n, end))
    print("lists of the levels: %d records" % level_lists())
    print("sequences of bank $BC: %d" % sequences())
    print("lists of steps: %d" % frame_routines())
    print("scripts of bank $81: %d, %d steps" % cast_scripts())
    print("lists of bank $B6: %d" % boss_lists())
    text = ["# made by tools/find_entries.py from the ROM; do not edit. What each mechanism is: docs/dispatch.md",
            "# <CPU address> m16 x16      code that only a script, a record or a list reaches"]
    others = set()                      # what the other files of cfg/entries.d name already is not named twice
    for path in glob.glob(os.path.join(os.path.dirname(OUT), "*.txt")):
        if os.path.abspath(path) != os.path.abspath(OUT):
            for line in open(path):
                f = line.split("#")[0].split(";")[0].split()
                if f: others.add(int(f[0], 16))
    for a in sorted(found):
        if a not in others: text.append("%06X m16 x16    ; %s" % (a, found[a]))
    print("%5d  of them are in other files of cfg/entries.d already and left out here" % len(others & set(found)))
    text = "\n".join(text) + "\n"
    for kind, n in counts.items(): print("%5d  %s" % (n, kind))
    print("%5d  entries in all" % len(found))
    if "--gaps" in sys.argv[1:]:
        gaps()
        return
    if "--check" in sys.argv[1:]:
        need(os.path.exists(OUT) and open(OUT).read() == text, "cfg/entries.d/dispatch.txt is not what the ROM gives: run tools/find_entries.py")
        print("cfg/entries.d/dispatch.txt is what the ROM gives")
    else:
        os.makedirs(os.path.dirname(OUT), exist_ok=True)
        open(OUT, "w").write(text)


if __name__ == "__main__":
    main()

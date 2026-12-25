#!/usr/bin/env python3
"""Where the main processor asks for songs and effects, from the listing in src/ (make disasm). docs/sound.md

  tools/spccalls.py            one line for each number: the routines and addresses that ask for it
  tools/spccalls.py --open     only the places where the number is no constant right before the call, with the lines before
  tools/spccalls.py --table    the two tables of docs/sound.md: songs with the scenery of their levels, effects with who asks for them

A place counts for a number if `lda #number` stands before the call with no label, jump or other change of A between them; BY_HAND has those where it is calculated. All others are listed as open. Animation scripts ($BE, commands $8E-$90) and those of bank $81 ($84-$86) name effects, too; tools/find_entries.py knows their layout."""
import collections, pathlib, re, sys

import find_entries as scripts
import spcsong

ROOT = pathlib.Path(__file__).resolve().parent.parent
EFFECT = {f"EffectVoice{v}{far}": v for v in (4, 5, 6, 7) for far in ("", "Far")}
SONG = {"PlaySong": "play", "ChangeSong": "change"}
CALL = re.compile(r"^\s+(?:jsl|jsr|jml|jmp)\s+(?:f:|a:)?(\w+)\s*;\s*([0-9A-F]{6})")
LOAD = re.compile(r"^\s+lda\s+#\$([0-9A-F]+)")
KEEP = re.compile(r"^\s+(?:sta|stx|sty|stz|ldx|ldy|phx|phy|inx|iny|dex|dey|php|phb|phk|plb|tax|tay|clc|sec|tsb|trb|bit|sep|rep|nop|inc\s+[az]:|dec\s+[az]:)\b|^\s*\.[ai](?:8|16)\b|^\s*$|^\s*;")


# places where the number is calculated, read by hand on 2026-12-24: address -> numbers
BY_HAND = {
    "80F961": ("song", range(0, 27)),               # the test of music: number in $7A, counted to 27
    "B68415": ("effect", range(0x60, 0x63)),        # 1 to 3 of a kind + $5F
    "B6853F": ("effect", range(0x60, 0x63)),        # the same, at most 3
    "B69F3D": ("effect", (0x17, 0x00)),             # $17 while the cart rolls, 0 ends it
    "B6D3AA": ("effect", range(0x4F, 0x53)),        # 0 to 3 + $4F
    "BFD79E": ("effect", range(0x4F, 0x53)),        # the four letters + $4F
    "BED474": ("effect", (0x5D, 0x5E)), "BFBC0D": ("effect", (0x75, 0x76)), "BFCABB": ("effect", (0x3E, 0x3F)), "BFD113": ("effect", (0x3E, 0x3F)),      # by Kong
    "BFFB1F": ("effect", (0x49, 0x43, 0x53, 0x42, 0x28, 0x1D, 0x0F, 0x48)),         # by type of object
    "BFFD85": ("effect", (0x33,)),                  # $FC, which only $BEE34D sets, to $8033
}
INNER = {"81D99B", "81D9AC", "81D9BD", "BE81B8", "BE81C9", "BE81DA", "BFFB5E", "BFFB71", "BFFB8F", "BFFBA2"}       # the scripts' commands, read below, and the far entries themselves


def from_scripts(found):
    b, w = scripts.b, scripts.w
    n = 0
    first = 0xFFFF
    while scripts.ANIM_TABLE + 2 * n < (0xBE0000 | first): first = min(first, w(scripts.ANIM_TABLE + 2 * n)); n += 1
    # each kind: the starts with their numbers, bank, lengths, commands of sound -> voice, those that go to another place, those that end, the "stay here" of $83
    a, cast = scripts.CAST_RECORDS, []
    while w(a) < 0x8000: cast.append((f"record {len(cast)}", w(a + 14))); a += 18
    for k in range(0x018000, 0x01FFF8):                        # the four `lda #script` in the code, as find_entries.py looks for them
        r = scripts.rom
        if r[k] == 0xA9 and r[k + 3:k + 7] in (b"\x22\xCB\xD8\x81", b"\x5C\xCB\xD8\x81", b"\x22\xBA\xD8\x81", b"\x5C\xBA\xD8\x81"): cast.append((f"code {k | 0x800000:06X}", r[k + 1] | r[k + 2] << 8))
    for kind, starts, bank, length, sound, go, end, stay in (
            ("animation", [(f"{i:03X}", w(scripts.ANIM_TABLE + 2 * i)) for i in range(n)], 0xBE0000, scripts.ANIM_LEN, {0x8E: 4, 0x8F: 5, 0x90: 6}, (0x82,), (0x80, 0x82, 0x91), scripts.ANIM_STAY),
            ("cast", cast, 0x810000, scripts.CAST_LEN, {0x84: 4, 0x85: 5, 0x86: 6}, (0x82, 0x88), (0x80, 0x82, 0x89), scripts.CAST_STAY)):
        for name, start in starts:
            work, seen = [bank | start], set()
            while work:
                a = work.pop()
                while a not in seen:
                    seen.add(a)
                    c = b(a)
                    if c < 0x80: a += 3; continue
                    if c in sound: found["effect", b(a + 1)].append((f"{kind} {name}", f"{a:06X}", sound[c], False))
                    if c in go: work.append(bank | w(a + 1))
                    if c in end or c == 0x83 and (bank | w(a + 1)) == stay: break
                    a += length[c]


def song_levels():
    """song -> levels, by the table $B983B6 and the routines it leads to: `lda #song` first, in $B99018 behind a jump"""
    rows = collections.defaultdict(list)
    for level in range(1, 230):
        r = 0xB90000 | scripts.w(0xB983B6 + 2 * level)
        if scripts.b(r) != 0xA9: sys.exit(f"level {level}: no lda # at {r:06X}")
        rows[scripts.w(r + 1)].append(level)
    return rows


def tables(found):
    scenery = {}
    for line in (ROOT / "docs/levels.md").read_text().splitlines():
        f = [x.strip() for x in line.split("|")]
        if len(f) > 5 and f[1].isdigit(): scenery[int(f[1])] = f[4]
    levels = song_levels()
    print("| song | block | tempo | ends | asked for by |\n|---|---|---|---|---|")
    for n in range(spcsong.SONG_COUNT):
        b, ch, tempo, fx = spcsong.song(n)
        who = sorted({f"{r} ${a}{' (never seen running)' if never else ''}" for r, a, h, never in found["song", n] if int(a, 16) >> 16 != 0xB9 and a != "80F961"})      # the test of music plays all
        places = sorted({scenery[l] for l in levels[n]})
        if places: who.insert(0, f"{len(levels[n])} level{'s' if len(levels[n]) > 1 else ''}: " + "; ".join(places))
        last = max(c.steps for c in ch)
        ends = "repeats" if any(c.end.startswith("rep") for c in ch) else f"{last * 256 / tempo * CLOCK(ch) / 8000:.0f} s"
        print(f"| ${n:02X} | ${b.rom:06X}, {b.size} | {tempo} | {ends} | {', '.join(who) or 'nobody'} |")
    print("\n| effect | at | steps | samples | asked for by |\n|---|---|---|---|---|")
    b, ch = spcsong.effects()
    for n, c in enumerate(ch):
        who = collections.OrderedDict()
        for r, a, h, never in found["effect", n]:
            r = "$" + a if r.startswith(("tbl_", "func_")) else r + ("" if r.startswith(("animation", "cast")) else " $" + a)
            who.setdefault(r, set()).add(str(h))
        text = [f"{r} v{''.join(sorted(v))}" for r, v in who.items()]
        anim = [t[10:] for t in text if t.startswith("animation ")]
        rest = [t for t in text if not t.startswith("animation ")]
        if anim: rest.append(f"animation{'s' if len(anim) > 1 else ''} " + ", ".join("$" + t for t in anim[:6]) + (f" and {len(anim) - 6} more" if len(anim) > 6 else ""))
        length = c.end.startswith("rep") and "no end" or str(c.steps)
        print(f"| ${n:02X} | ${c.start:04X} | {length} | {' '.join(map(str, sorted(c.samples)))} | {', '.join(rest) or '-'} |")


def CLOCK(channels):
    """the clock a song sets, or the driver's own"""
    return next((int(t.split("$")[1], 16) for c in channels for t in c.lines.values() if t.startswith("clock")), 0x3C)


def main():
    found, open_places = collections.defaultdict(list), []
    for path in sorted((ROOT / "src").glob("bank*.s")):
        value, routine, before = None, "?", []
        for line in path.read_text().splitlines():
            label = re.match(r"^(\w+):", line)
            if label:
                if not label.group(1).startswith("loc_"): routine = label.group(1)
                value = None
            elif m := CALL.match(line):
                target, at = m.groups()
                if target in EFFECT or target in SONG:
                    kind = "effect" if target in EFFECT else "song"
                    how = EFFECT.get(target, SONG.get(target))
                    if at in BY_HAND:
                        for n in BY_HAND[at][1]: found[BY_HAND[at][0], n].append((routine, at, how, "?" in line.split(";")[1]))
                    elif at in INNER: pass
                    elif value is None: open_places.append((at, routine, target, before[-6:]))
                    else: found[kind, value & 0xFF].append((routine, at, how, "?" in line.split(";")[1]))
                value = None
            elif m := LOAD.match(line): value = int(m.group(1), 16)
            elif not KEEP.match(line): value = None
            before.append(line.split(";")[0].strip())
    from_scripts(found)
    if "--table" in sys.argv: return tables(found)
    if "--open" not in sys.argv:
        for (kind, n), places in sorted(found.items()):
            print(f"{kind} {n:02X}: " + ", ".join(f"{r} {a}{' (never seen running)' if never else ''} {'voice ' if kind == 'effect' else ''}{h}" for r, a, h, never in places))
    for at, routine, target, before in open_places:
        print(f"open {at} {routine} {target}: {' | '.join(b for b in before if b)}")
    print(f"{sum(map(len, found.values()))} places with a constant, {len(open_places)} open")


if __name__ == "__main__":
    main()

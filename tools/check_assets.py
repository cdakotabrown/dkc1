#!/usr/bin/env python3
"""Checks of the readers tools/data_*.py and of the account cfg/assets.txt. The judge is the original's code: in Mesen2 (packed), and translated in the PC program in parity
mode (levels), which tools/pclockstep.py compares with Mesen2.

  tools/check_assets.py packed [--levels ...]      Mesen2 runs the levels that between them unpack every packed block (tools/lua/unpack_probe.lua prints a checksum of the
                                                   whole buffer after each call of the original's routine); tools/unpack.py must give the same bytes. All blocks, or it fails
  tools/check_assets.py levels [--levels all|1,22] [--part i/n] [--later 300]
                                                   for each level the program's memory two logic frames after the level began (and --later frames after that), against the readers:
                                                   tiles in VRAM (every block of every tile set the level loads, packed and plain), the unpack buffer in WRAM, the palettes,
                                                   the tile map on the screen (map and blocks), the tiles of every object's picture, the groups of bananas
  tools/check_assets.py sound                      the sound memory while a song plays: the song's block, the effects, the driver, the samples and their directory
  tools/check_assets.py texts                      the texts against what the plays read: each text that was shown was read whole and no further; letters and lists have different readers
  tools/check_assets.py transfers                  every transfer by DMA from the ROM that a play made is one that a reader names: source, bytes, place in VRAM
  tools/check_assets.py catalogue                  cfg/assets.txt: every byte once, zeros are zeros, code is what the listing says, a second run of find_assets.py gives the same
                                                   (into a file of its own: the check writes nothing in cfg/); --account FILE looks at another file than cfg/assets.txt
                                                   file; every transfer by DMA that a play made from ROM lies in data whose format is known, or is listed
  tools/check_assets.py faults                     plants one fault in a copy of each reader and expects `levels`, `sound` or `packed` to fail

--tools DIR takes the readers from another folder (the copies with a fault). --exe PROGRAM is the program that `levels` (only for a dump that is not kept yet) and `sound` run.
Dumps are kept in build/assets/dumps. Exit status 1 if anything fails."""
import argparse, json, os, shutil, subprocess, sys, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
if "--tools" in sys.argv: sys.path.insert(0, os.path.abspath(sys.argv[sys.argv.index("--tools") + 1]))
sys.path.insert(1, HERE)
import game
from data_rom import *
import data_levels, data_maps, data_sound, data_sprites, data_tiles, unpack

EXE = os.path.join(game.ROOT, "build/play/dkc1_headless")
DUMPS = os.path.join(OUT, "dumps")
LEVEL_FRAME, LOGIC_RUNNING = 0x80A9, 0xA98E          # $1C: the level's frame; while its logic runs
BUFFER, BANANAS = 0x79FC, (0xC000, 0xE000)           # the unpack buffer in $7E; the bananas' groups and bits lie inside of it
UPLOAD_USED, UPLOAD_QUEUE = 0x170D, 0x170F
CAMERA_X, CAMERA_Y = 0x088B, 0x0895
COLUMN_SENT, ROW_SENT, ROW_BUFFER, COLUMN_BUFFER = 0x08A3, 0x08A7, 0x08AD, 0x092D      # cfg/ram.d/ground.txt
LETTERS_IN_LEVEL = {92, 94, 104}    # the two rooms of the ship (routine $B98FBB) and the parade: the set-up ($81D323) spreads the letters over the tiles from VRAM $1A00 on, the sign's among them
TORCH_MINE, LAYER_2_VRAM, LAYER_2_BUFFERS = 0x2E, 0x7800, 0xC0      # c/levelrun_camera.c, c/ground_map.c: the rooms of level $2E have a second map, always shown from VRAM $7800
notes = set()


def run(env, exe=None, timeout=300):
    clean = {k: v for k, v in os.environ.items() if k not in ("FRAMES", "LEVEL", "SEED", "RIGHT", "NATIVE", "HASH_EVERY", "REC", "DUMP_AT", "PEEK")}
    return subprocess.run(["nice", exe or EXE, "--parity", os.path.join(game.DIR, game.ROM)], env=dict(clean, **env), capture_output=True, text=True, timeout=timeout).stdout


def level_start(level, seed=1):
    """the logic frame in which the level is loaded"""
    path = os.path.join(DUMPS, "starts3_%d.json" % seed)
    known = json.load(open(path)) if os.path.exists(path) else {}
    if str(level) not in known:
        out = run({"PEEK": "1c:2,3e:1", "FRAMES": "2600", "LEVEL": str(level), "SEED": str(seed), "RIGHT": "1"})
        # the frame in which the level is loaded takes many video frames (about a hundred): the first such one with $3E = the level. At its end everything is
        # loaded and no frame of the level has run yet (the frames change colours and tiles of their own)
        lines = [(int(f[1]), int(f[2]), f[3]) for f in (l.split() for l in out.splitlines()) if len(f) == 4 and f[0] == "F"]
        known[str(level)] = next((lines[i][0] for i in range(1, len(lines)) if lines[i][1] - lines[i - 1][1] > 30 and lines[i][2].endswith("%02X" % level) and lines[i][0] > 600), None)
        os.makedirs(DUMPS, exist_ok=True)
        json.dump(known, open(path, "w"))
    return known[str(level)]


def dump(level, frame, seed=1):
    """W, V, C, O: the program's memory after that logic frame"""
    path = os.path.join(DUMPS, "level_%03d_%d_%d.z" % (level, seed, frame))
    if not os.path.exists(path):
        out = run({"DUMP_AT": str(frame), "FULL_DUMP": "1", "FRAMES": str(frame + 900), "LEVEL": str(level), "SEED": str(seed), "RIGHT": "1"})
        parts = {}
        for line in out.splitlines():
            f = line.split()
            if f and f[0] == "DUMP": parts.setdefault(f[1], {})[int(f[2], 16)] = bytes.fromhex(f[3])
        mem = {k: b"".join(v[a] for a in sorted(v)) for k, v in parts.items()}
        if set(mem) < set("WVCO"): return None
        os.makedirs(DUMPS, exist_ok=True)
        open(path, "wb").write(zlib.compress(b"".join(mem[k] for k in "WVCO")))
    d = zlib.decompress(open(path, "rb").read())
    return {"W": d[:0x20000], "V": d[0x20000:0x30000], "C": d[0x30000:0x30200], "O": d[0x30200:]}


def check_level(level, later):
    """-> (counts {what: (compared, differ)}, problems [text])"""
    counts, problems = {}, []

    def count(what, n, bad, text=""):
        old = counts.get(what, (0, 0))
        counts[what] = (old[0] + n, old[1] + bad)
        if bad: problems.append("level %d, %s: %d of %d differ%s" % (level, what, bad, n, text))
    start = level_start(level)
    if start is None: return counts, ["level %d: the play did not get into it" % level]
    v = data_levels.Level(level)
    m = data_maps.Map(v.map)
    regs = dict(data_tiles.register_set(v.registers)[0])
    for k, frame in enumerate([start] + ([start + later] if later else [])):     # start: loaded, and no frame of the level has changed a colour yet
        mem = dump(level, frame)
        if mem is None: problems.append("level %d: no dump at frame %d" % (level, frame)); continue
        W, V, C = mem["W"], mem["V"], mem["C"]
        ww = lambda a: W[a] | W[a + 1] << 8
        if W[0x3E] != level:
            if k == 0: problems.append("level %d: at frame %d the game is in %d" % (level, frame, W[0x3E]))
            continue                                                    # later: the play has left the level; nothing to compare
        if k == 0:
            # tiles: every block of every set, as the reader says VRAM is afterwards. A later block may lie over an earlier one: compared is the final state
            vram = v.vram()
            if level in LETTERS_IN_LEVEL:
                import data_screens
                d = data_screens.letters_spread()
                to = 2 * data_screens.LETTERS_SPREAD[1][1]
                vram[to:to + len(d)] = d
                count("letters spread to tiles in VRAM", len(d), sum(1 for i in range(len(d)) if V[to + i] != d[i]))
            two_layers = v.parent == TORCH_MINE
            def second_layer(i):
                """the bytes that the second map can have put at byte i of VRAM: its tile map of 64 x 32 is written column by column as the camera goes"""
                cell = (i - 2 * LAYER_2_VRAM) // 2
                col, row = cell % 32 + (32 if cell >= 0x400 else 0), cell // 32 % 32
                return {m.tiles(tx // 4, ty // 4, 1)[(ty % 4) * 4 + tx % 4] >> (8 * (i & 1)) & 0xFF for tx in range(col, 4 * m.across, 64) for ty in (row, row + 32)}
            for s in v.tile_sets:
                for address, to, size, packed in data_tiles.tile_set(s):
                    differ = [(2 * to + i) & 0xFFFF for i in range(size) if vram[(2 * to + i) & 0xFFFF] != V[(2 * to + i) & 0xFFFF]]
                    if two_layers:                          # a block that lies where the second map is shown: each byte is the block's, or the second map's for that place
                        over = [i for i in differ if 2 * LAYER_2_VRAM <= i < 2 * LAYER_2_VRAM + 0x1000]
                        ok = [i for i in over if V[i] in second_layer(i)]
                        if over: count("bytes of a block that the second map has written over", len(over), len(over) - len(ok), " (set %d, $%06X)" % (s, address))
                        differ = [i for i in differ if i not in set(over)]; size -= len(over)
                    count("packed tiles in VRAM" if packed or address >> 16 == 0x7E else "plain tiles in VRAM", size, len(differ), " (set %d, $%06X)" % (s, address))
            # the unpack buffer as the last packed block left it, but for the part where the bananas lie
            last = [address for s in v.tile_sets for address, _, _, packed in data_tiles.tile_set(s) if packed]
            if v.unpacks_single and not last: last = [data_tiles.SINGLE]
            if last:
                data = unpack.unpack(ROM, last[-1])[0]
                idx = [i for i in range(len(data)) if not BANANAS[0] <= BUFFER + i < BANANAS[1]]
                count("unpack buffer in WRAM", len(idx), sum(1 for i in idx if W[BUFFER + i] != data[i]), " ($%06X)" % last[-1])
            # palettes: the colours that the level's loading routine sends
            cg, sent = v.cgram_bytes()
            # a colour of the picture chip has 15 bits: bit 15 of a word of the ROM (set in some palettes, level 98's for one) is not kept
            count("colour bytes", len(sent), sum(1 for i in sent if (cg[i] & 0x7F if i & 1 else cg[i]) != C[i]))
            # bananas: the groups as $B8B6AC puts them into memory: 16 bytes each, x at 0, y at 2 (docs/ground.md)
        # the tile map on the screen: 32 x 28 tiles from the camera on
        # where the picture chip has the map is the map's own word (table $818BE8); the layer that shows it is the one whose register names that place (not always layer 1)
        sc = next((regs[r] for r in (0x2107, 0x2108, 0x2109, 0x210A) if r in regs and (regs[r] & 0xFC) << 8 == m.vram), None)
        if sc is None:
            # No layer shows that place (the ship, levels 92 and 94). The far layer is drawn once: the camera goes over the map, which writes it where the near layer's map lies,
            # and that is read back and put where the far layer is shown (docs/loader.md). What is left at the map's place are two screens of 32 x 32, each a quarter of the map
            for screen in (0, 0x400):
                best = max((sum(1 for y in range(32) for x in range(32) if m.tiles((x + dx) // 4, (y + dy) // 4)[(y + dy) % 4 * 4 + (x + dx) % 4] ==
                                V[2 * (m.vram + screen + y * 32 + x) & 0xFFFF] | V[(2 * (m.vram + screen + y * 32 + x) + 1) & 0xFFFF] << 8), dx, dy) for dx in (0, 32) for dy in (0, 32))
                count("tile map words left by drawing the far layer", 1024, 1024 - best[0], " (frame %d, VRAM $%04X, best with the quarter at %d, %d)" % (frame, m.vram + screen, best[1], best[2]))
            notes.add("level %d: no layer of register set %d shows VRAM $%04X, where map %d is written: compared are the two screens that drawing the far layer left there" % (level, v.registers, m.vram, v.map))
            continue
        base, wide, tall = (sc & 0xFC) << 8, sc & 1, sc & 2
        cx, cy, bad, waiting = ww(CAMERA_X), ww(CAMERA_Y), 0, 0
        for ty in range(cy // 8, cy // 8 + 28):
            for tx in range(cx // 8, cx // 8 + 32):
                t = m.tiles(tx // 4, ty // 4)[(ty % 4) * 4 + tx % 4]
                a = base + (ty & 31) * 32 + (tx & 31) + (0x400 if wide and tx & 32 else 0) + ((0x800 if wide else 0x400) if tall and ty & 32 else 0)
                if (V[2 * a & 0xFFFF] | V[(2 * a + 1) & 0xFFFF] << 8) == t: continue
                # The dump is from the end of the logic frame. A column or row that the camera has just reached lies in its buffer until the vblank (docs/ground.md):
                # at the edge the buffer is compared instead, when the game says that it has not been sent (ColumnSent, RowSent are not the camera's place)
                if tx == cx // 8 and ww(COLUMN_SENT) != cx & 0xFFF8 and ww(COLUMN_BUFFER + 2 * (ty & 31)) == t: waiting += 1
                elif ty == cy // 8 and ww(ROW_SENT) != cy & 0xFFF8 and ww(ROW_BUFFER + 2 * (tx & 63)) == t: waiting += 1
                else: bad += 1
        count("tile map words", 896 - waiting, bad, " (frame %d, camera %d, %d)" % (frame, cx, cy))
        if waiting: count("tile map words waiting in the buffer", waiting, 0)
        if v.parent == TORCH_MINE:                              # the second map, on the screen
            bad = waiting = 0
            for ty in range(cy // 8, cy // 8 + 28):
                for tx in range(cx // 8, cx // 8 + 32):
                    t = m.tiles(tx // 4, ty // 4, 1)[(ty % 4) * 4 + tx % 4]
                    a = LAYER_2_VRAM + (ty & 31) * 32 + (tx & 31) + (0x400 if tx & 32 else 0)
                    if (V[2 * a & 0xFFFF] | V[(2 * a + 1) & 0xFFFF] << 8) == t: continue
                    if tx == cx // 8 and ww(COLUMN_SENT) != cx & 0xFFF8 and ww(COLUMN_BUFFER + LAYER_2_BUFFERS + 2 * (ty & 31)) == t: waiting += 1
                    else: bad += 1
            count("tile map words of the second map", 896 - waiting, bad, " (frame %d, camera %d, %d)" % (frame, cx, cy))
            if waiting: count("tile map words waiting in the buffer", waiting, 0)
        # sprites: the tiles of the picture each object has loaded, where its first tile says
        for o in range(2, 2 * 26, 2):
            loaded, attr = ww(0x0AE5 + o), ww(0x0C69 + o)
            if not ww(0x0D45 + o) or loaded < data_sprites.FIRST_WITH_TILES or loaded != ww(0x0D11 + o) or loaded % 4 or loaded >= 4 * data_sprites.PICTURE_COUNT: continue
            p = data_sprites.Picture(loaded)
            tiles = p.tile_data()
            # The dump is from the end of the logic frame: tiles queued in it ($170F, docs/loader.md) reach VRAM in the vblank behind it. For such an object the queue's
            # entry is compared instead: it must name the bytes and the place that the reader gives.
            waiting = [(ww(UPLOAD_QUEUE + q), ww(UPLOAD_QUEUE + q + 2), (ww(UPLOAD_QUEUE + q + 6) & 0xFF) << 16 | ww(UPLOAD_QUEUE + q + 4))
                       for q in range(0, 48, 8) if ww(UPLOAD_QUEUE + q + 6) & 0x8000]            # the vblank clears bit 15 of what it has sent; UploadUsed is 0 again by now
            first = (attr & 0x1FF) * 16
            if any(e[1] == first for e in waiting):                     # each object has tiles of its own: an entry for this object's first tile is this object's
                want = p.queue_entries(first)
                count("sprite tiles in the queue", len(want), sum(1 for e in want if e not in waiting), " (frame %d, slot $%02X, picture $%04X: %s, reader %s)" % (frame, o, loaded, waiting, want))
                continue
            bad = sum(1 for t, data in tiles.items() for i in range(32) if V[(((attr & 0x1FF) + t) * 32 + i) & 0xFFFF] != data[i])
            count("sprite tile bytes", 32 * len(tiles), bad, " (frame %d, slot $%02X, picture $%04X)" % (frame, o, loaded))
    return counts, problems


def levels(a):
    todo = list(range(1, 230)) if a.levels == "all" else [int(x) for x in a.levels.split(",")]
    if a.part:
        i, n = (int(x) for x in a.part.split("/"))
        todo = todo[i - 1::n]
    total, problems = {}, []
    for level in todo:
        try: counts, bad = check_level(level, a.later)
        except subprocess.TimeoutExpired: counts, bad = {}, ["level %d: time limit" % level]
        problems += bad
        for k, (n, d) in counts.items(): total[k] = (total.get(k, (0, 0))[0] + n, total.get(k, (0, 0))[1] + d)
        for t in bad: print("  " + t, flush=True)
    for t in sorted(notes): print("  note: " + t)
    for k, (n, d) in sorted(total.items()): print("%-38s %9d compared, %d differ" % (k, n, d))
    print("%d levels, %d problems" % (len(todo), len(problems)))
    return not problems and bool(total)


def packed(a):
    import mesen
    mesen.ensure_controller()
    blocks = unpack.packed_blocks(ROM)
    path = os.path.join(OUT, "unpack_calls.txt")
    seen = {}
    if os.path.exists(path) and not a.fresh:
        for line in open(path):
            f = line.split()
            if len(f) == 4 and f[0] == "U": seen[int(f[1], 16)] = line
    # for each block a level that unpacks it; a level's last packed block is not the only one that is seen: the probe prints every call
    for block in blocks:
        if block in seen: continue
        level = next((n for n in range(1, 230) for v in [data_levels.Level(n)] if block in [x for s in v.tile_sets for x, _, _, p in data_tiles.tile_set(s) if p] or (block == data_tiles.SINGLE and v.unpacks_single)), None)
        if level is None: print("  $%06X: no level unpacks it" % block); continue
        out = mesen.run(os.path.join(HERE, "lua/unpack_probe.lua"), 1, a.frames, {"LEVEL": level})
        for line in out.splitlines():
            f = line.split()
            if len(f) == 4 and f[0] == "U": seen[int(f[1], 16)] = line
        print("  level %d in Mesen2: %s" % (level, "$%06X seen" % block if block in seen else "$%06X NOT seen" % block), flush=True)
        open(path, "w").write("\n".join(seen[k].strip() for k in sorted(seen)) + "\n")
    bad = 0
    for block in blocks:
        if block not in seen: bad += 1; continue
        _, _, n, crc = seen[block].split()
        data = unpack.unpack(ROM, block)[0]
        if (len(data), zlib.crc32(data)) != (int(n), int(crc, 16)): bad += 1; print("  $%06X differs: %d bytes here, %s in the original" % (block, len(data), n))
    print("%d packed blocks in the ROM, %d unpacked by the original in Mesen2, %d differ or were not seen" % (len(blocks), len([b for b in blocks if b in seen]), bad))
    return bad == 0


def sound_memory(replay, parts=(0.46, 0.42, 0.37, 0.33, 0.3, 0.25, 0.2)):
    """the sound CPU's memory at some moments of a recorded play, the latest first (the program prints it only while it plays a recording: APU_DUMP is looked at in main.c's hook for replays)"""
    path = os.path.join(game.ROOT, "build/lockstep", replay + ".replay")
    if not os.path.exists(path): return
    frames = sum(1 for line in open(path) if line.startswith("J "))
    clean = {k: v for k, v in os.environ.items() if k not in ("FRAMES", "LEVEL", "SEED", "RIGHT", "NATIVE", "HASH_EVERY", "REC", "DUMP_AT", "PEEK")}
    # the file does not say in which frame of the picture the play ends (it has more lines of pads than the play uses): as late as a dump still comes
    # and a play may have lost a life by then, which loads another song: the caller takes the latest dump in which the song it looks for is in memory
    for part in parts:
        out = subprocess.run(["nice", EXE, "--parity", os.path.join(game.DIR, game.ROM), path], capture_output=True, text=True, timeout=300, env=dict(clean, APU_DUMP=str(int(frames * part)))).stdout
        ram = next((bytes.fromhex(l.split()[1]) for l in out.splitlines() if l.startswith("APUDUMP ")), None)          # 64 KiB of memory, then the 128 registers of the sound chip
        # FLG bit 7: the chip is stopped, which the program does only to hand over to the loader (docs/sound.md, command $FF): songs or samples are on their way, nothing plays
        if ram is not None and not ram[0x10000 + 0x6C] & 0x80: yield ram


def song_in_memory(ram, song):
    address = l(data_sound.SONGS + 3 * song)
    size, to = data_sound.block(address)
    return size > 4 and all(ram[(to + i) & 0xFFFF] == b(address + 4 + i) for i in range(size - 4))


def sound_compare(ram, song, name, any_list=False):
    """-> bytes compared, bytes that differ: the song's block and the effects where their heads say, each sample of the common list and of the song's where the directory at $3200 says.
    any_list: a screen may load the samples of one number and play the song of another ($B99027 and $B99036 are called apart): then the list that fits whole is taken, and named"""
    samples, alone = song, False
    if any_list and samples_differ(ram, song):
        # the first logos load list 27 alone, before the common samples (docs/sound.md: the flag $0525)
        fits = [(n, x) for x in (False, True) for n in range(data_sound.SONG_COUNT + 1) if not samples_differ(ram, n, x)]
        if fits:
            samples, alone = fits[0]
            print("  note: %s plays song $%02X with the samples of list $%02X%s" % (name, song, samples, " alone, without the common ones" if alone else ""))
    total = bad = 0
    for what, address in (("song $%02X" % song, l(data_sound.SONGS + 3 * song)), ("effects", data_sound.EFFECTS)):
        size, to = data_sound.block(address)
        d = sum(1 for i in range(size - 4) if ram[(to + i) & 0xFFFF] != b(address + 4 + i))
        total += size - 4; bad += d
        if d: print("  %s, %s: %d of %d bytes differ" % (name, what, d, size - 4))
    common = [] if alone else sample_list(data_sound.SAMPLE_LISTS)
    own = sample_list(0x8A0000 | w(data_sound.SONG_SAMPLES + 2 * samples))
    for k, n in enumerate(common + own):
        at, size, loop = data_sound.sample(n)
        to = ram[0x3200 + 4 * k] | ram[0x3201 + 4 * k] << 8
        d = sum(1 for i in range(size) if ram[(to + i) & 0xFFFF] != b(at + i))
        d += (ram[0x3202 + 4 * k] | ram[0x3203 + 4 * k] << 8) != to + loop
        total += size; bad += d
        if d: print("  %s, sample %d (place %d of list $%02X): %d of %d bytes differ" % (name, n, k, samples, d, size))
    return total, bad


def samples_differ(ram, number, alone=False):
    common = [] if alone else sample_list(data_sound.SAMPLE_LISTS)
    own = sample_list(0x8A0000 | w(data_sound.SONG_SAMPLES + 2 * number))
    for k, n in enumerate(common + own):
        at, size, loop = data_sound.sample(n)
        to = ram[0x3200 + 4 * k] | ram[0x3201 + 4 * k] << 8
        if (ram[0x3202 + 4 * k] | ram[0x3203 + 4 * k] << 8) != to + loop or any(ram[(to + i) & 0xFFFF] != b(at + i) for i in range(size)): return True
    return False


OTHER_REPLAYS = ("attract_1", "cranky_1", "funky_1", "candy_1", "ending_1", "gameover_1", "contest_1", "bonus_1", "goal22_1", "beatlast_1", "load_1", "random_1", "practice_1", "houseA_1")


def sound(a):
    """While a song plays, the sound CPU's memory has the song's block at the address in its head, the effects, and each sample of the song's list where the directory says.
    For every song that a level's routine names: one room with it (the recorded plays build/lockstep/room<n>_1.replay). The other songs are looked for in recordings of the
    screens: there the song is the one whose block is found in memory at its address (the others are counted only if that one fits whole)."""
    bad = total = 0
    by_song = {}
    for n in range(1, data_levels.LEVELS):
        song = data_levels.Level(n).song
        if song is not None: by_song.setdefault(song, []).append(n)
    if a.levels != "all": by_song = {data_levels.Level(int(x)).song: [int(x)] for x in a.levels.split(",")}
    done = set()
    for song, rooms in sorted(by_song.items()):
        ram = next((r for n in rooms[:3] for r in sound_memory("room%d_1" % n) if song_in_memory(r, song)), None)
        if ram is None: print("  FAIL: song $%02X: not found in the sound memory at its address at any of the moments looked at (rooms %s)" % (song, rooms[:3])); bad += 1; continue
        t, d = sound_compare(ram, song, "room %d" % rooms[0])
        total += t; bad += d; done.add(song)
    if a.levels == "all":
        import glob, re
        others = [n for n in sorted(os.path.basename(p)[:-7] for p in glob.glob(os.path.join(game.ROOT, "build/lockstep/*.replay"))) if not re.match(r"(room|level|playlevel)\d", n)]
        for replay in list(OTHER_REPLAYS) + [n for n in others if n not in OTHER_REPLAYS]:
            if len(done) == data_sound.SONG_COUNT: break
            for ram in sound_memory(replay, (0.44, 0.38, 0.3, 0.27, 0.15) if replay in OTHER_REPLAYS else (0.44, 0.3, 0.15)):
                for song in range(data_sound.SONG_COUNT):
                    if song not in done and song_in_memory(ram, song):
                        t, d = sound_compare(ram, song, replay, any_list=True)
                        total += t; bad += d; done.add(song)
        print("songs compared: %s; not met in any of these plays: %s" % (" ".join("%02X" % x for x in sorted(done)), " ".join("%02X" % x for x in range(data_sound.SONG_COUNT) if x not in done) or "none"))
    print("sound memory: %d bytes of songs, effects and samples compared in %d songs, %d differ" % (total, len(done), bad))
    return bad == 0 and total > 0


def sample_list(address):
    out = []
    while w(address) != 0xFFFF: out.append(w(address)); address += 2
    return out


def catalogue(a):
    import tempfile, data_watch
    path = os.path.abspath(a.account)
    ok = True
    def fail(text):
        nonlocal ok
        ok = False; print("  FAIL: " + text)
    seen = bytearray(SIZE)
    kinds, entries = {}, []
    for line in open(path):
        if line.startswith("#") or not line.strip(): continue
        f = line.split(";")[0].split()
        at, n = off(int(f[0], 16)), int(f[1])
        if any(seen[at:at + n]): fail("%s is in the account twice" % f[0])
        seen[at:at + n] = b"\1" * n
        kinds[f[2]] = kinds.get(f[2], 0) + n
        entries.append((at, n, f[2], f[3]))
        if f[2] == "zeros" and any(ROM[at:at + n]): fail("%s: not zeros" % f[0])
    if seen.count(1) != SIZE: fail("%d bytes are in no entry" % (SIZE - seen.count(1)))
    code = bytearray(SIZE)
    for at, size, _, _, inferred in json.load(open(os.path.join(game.ROOT, "build/disasm.json")))["insns"]: code[at:at + size] = bytes([2 if inferred else 1]) * size
    for at, n, kind, name in entries:
        want = {"code_seen_running": 1, "code_inferred": 2}.get(kind, 0)
        if any(v != want for v in code[at:at + n]): fail("%06X, %s: the listing says otherwise about code in it" % (cpu(at), kind))
    print("account: %d lines, every byte once: %s; %d bytes of code as the listing has them" % (len(entries), "yes" if seen.count(1) == SIZE else "NO", SIZE - code.count(0)))
    # the check only reads: the second run writes to a file of its own, and nothing here changes the account
    os.makedirs(OUT, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT, prefix="account_") as d:
        again = os.path.join(d, "assets.txt")
        p = subprocess.run([sys.executable, os.path.join(HERE, "find_assets.py"), "--out", again], capture_output=True, text=True, timeout=600)
        if p.returncode or not os.path.exists(again): fail("a second run of tools/find_assets.py ended with %d: %s" % (p.returncode, (p.stderr.strip().splitlines() or ["(nothing said)"])[-1]))
        else:
            here, there = open(path).read().splitlines(), open(again).read().splitlines()
            differ = [k for k in range(max(len(here), len(there))) if here[k:k + 1] != there[k:k + 1]]
            if open(path, "rb").read() == open(again, "rb").read(): print("a second run of tools/find_assets.py: the same file")
            else: fail("a second run of tools/find_assets.py writes another file (after `make disasm` run tools/find_assets.py); the first line that differs is %s" % (differ[0] + 1 if differ else "none: only the ends of lines"))
    # DMA: every transfer from ROM that a play made. Counted are the bytes the transfer really read (one byte for a transfer with a fixed address, which fills)
    kind_at = [None] * SIZE
    for at, n, kind, name in entries: kind_at[at:at + n] = [kind] * n
    unknown_kinds = ("read_format_unknown", "not_read_inside_a_read_table", "zeros")
    who, reader, dma, runs = data_watch.load()
    inside = 0
    listed, wrong = {}, {}
    for (src, n, reg, vaddr), pc in sorted(dma.items()):
        places = [off((src & 0xFF0000) | ((src + i) & 0xFFFF)) for i in range(n or 0x10000)]
        places = [p for p in places if who[p] & 2]
        code = sum(1 for p in places if kind_at[p].startswith("code"))
        never = sum(1 for p in places if kind_at[p].startswith("never") or kind_at[p].startswith("sprite_picture_no"))
        unknown = sum(1 for p in places if kind_at[p] in unknown_kinds)
        key = (cpu(off(src)), n, reg, pc)
        if (key[0], n) not in CODE_BY_DMA and (key[0], None) in CODE_BY_DMA: CODE_BY_DMA[(key[0], n)] = CODE_BY_DMA[(key[0], None)]
        if never or (code and (key[0], n) not in CODE_BY_DMA): wrong[key] = (code, never)
        elif code or unknown: listed[key] = (code, unknown)
        else: inside += 1
    print("DMA from ROM in %d plays: %d different transfers; %d lie in data of a known format, %d in data that was read but has no format here, or in code with a reason:" % (
        len(runs), len(dma), inside, len(listed)))
    for (src, n, reg, pc), (code, unknown) in sorted(listed.items()):
        print("    $%06X %5d bytes to $21%02X, instruction $%06X: %s" % (src, n, reg, pc, "%d bytes of code: %s" % (code, CODE_BY_DMA[(src, n)]) if code else "%d bytes without a format" % unknown))
    for (src, n, reg, pc), (code, never) in sorted(wrong.items()):
        fail("DMA $%06X %5d bytes to $21%02X, instruction $%06X: %d bytes of code without a reason, %d bytes the account calls never read" % (src, n, reg, pc, code, never))
    return ok


SEND_QUEUED, SEND_SPRITE_COLOURS, SEND_TILE_SET, SEND_PALETTES, SEND_COPY = 0x818CDC, 0x80A319, 0x80A95D | 0xB90000, 0xB99A11, 0xB999C7     # the instruction behind each routine's write to $420B
SEND_TURNS = (0x808B74, 0x808AA9, 0x808A32)
FILLS = {0xB999EE: (0xB999D7, 0x800), 0x80C248: (0x80C233, 0x800), 0x80E8E3: (0x80C233, None), 0x80A94A: (0x80A91F, 0), 0x80A911: (0x80A91F, 0), 0x80A8E3: (0x80A8BC, 0)}   # fixed address: source, bytes (None: any)


def transfers(a):
    """Every transfer by DMA from the ROM that a play made (tools/data_watch.py: source, bytes, register, VRAM word address, the instruction that started it) must be one
    that a reader names, with the same source and the same number of bytes, and the same place in VRAM where the reader knows it:
    tiles of a picture of an object (data_sprites), colours of an object (data_sprites), a block of a set of tiles (data_tiles), palettes (data_tiles, data_screens),
    a piece of a screen (data_screens: the calls of $B999AD, the map's tables, tiles that take turns), a fill from a fixed address. Any other is a FAIL."""
    import data_screens, data_watch
    who, reader, dma, runs = data_watch.load()
    parts = {}
    for p in data_sprites.pictures().values():
        parts[(off(p.tiles_at), 32 * p.tiles)] = 1
        if p.second: parts[(off(p.tiles_at + 32 * p.tiles), 32 * p.second)] = 1
    sets = {(off(address), size, to) for n in range(data_tiles.TILE_SET_COUNT) for address, to, size, packed in data_tiles.tile_set(n) if not packed and address >> 16 != 0x7E}
    pals = {(off(address), 8 * pieces) for address, pieces, first, caller in data_tiles.palette_calls() + data_tiles.extra_palettes() if address and pieces}
    pals |= {(off(data_screens.map_picture(n)[2]), 8 * data_screens.MAP_PALETTE_PIECES) for n in range(data_screens.MAPS)}
    copies = {}                                              # (source, bytes) -> VRAM word addresses the code names (None: not named)
    for caller, source, size, vram in data_screens.copies():
        if source is not None and size: copies.setdefault((off(source), size), set()).add(vram)
    for n in range(data_screens.MAPS):
        tiles, tile_map, _ = data_screens.map_picture(n)
        copies.setdefault((off(tiles), data_screens.MAP_TILE_BYTES), set()).add(None); copies.setdefault((off(tile_map), data_screens.MAP_TILE_MAP_BYTES), set()).add(None)
        copies.setdefault((off(tile_map), 1), set()).add(0x7C00)            # $80E470 sends one byte of the tile map first (docs/formats.md 9)
    turns = {(off(address), size) for address, size, sender in data_screens.turns()}
    import data_scripts
    own = {(off(address), size) for address, size in data_scripts.script_tiles().items()}       # tiles that a script that makes objects names (command $94)
    counts, bad = {}, []
    def count(what, good, text):
        counts[what] = (counts.get(what, (0, 0))[0] + 1, counts.get(what, (0, 0))[1] + (not good))
        if not good: bad.append("%s: %s" % (what, text))
    for (src, n, reg, vaddr), pc in sorted(dma.items()):
        text = "$%06X %d bytes to $21%02X, VRAM $%04X, instruction $%06X" % (cpu(off(src)), n, reg, vaddr, pc)
        key = (off(src), n)
        if pc == SEND_QUEUED and key in own: count("tiles named by a script that makes objects", True, text)
        elif pc == SEND_QUEUED: count("tiles of objects' pictures", key in parts, text)
        elif pc == SEND_SPRITE_COLOURS:
            count("colours of objects", n == 30 and data_sprites.SPRITE_PALETTES <= cpu(off(src)) and cpu(off(src)) + n <= data_sprites.SPRITE_PALETTES + data_sprites.SPRITE_PALETTE_BYTES, text)
        elif pc == SEND_TILE_SET: count("blocks of sets of tiles", (off(src), n, vaddr) in sets, text)
        elif pc == SEND_PALETTES: count("palettes", key in pals, text)
        elif pc == SEND_COPY: count("pieces of screens", (key in copies and (vaddr in copies[key] or None in copies[key])) or key in turns, text)
        elif pc in SEND_TURNS: count("tiles that take turns", key in turns, text)
        elif pc in [d[0] for d in data_screens.DIRECT]: count("pieces of screens", (pc, off(src), n, vaddr) in [(d[0], off(d[1]), d[2], d[3]) for d in data_screens.DIRECT], text)
        elif pc in [d[0] for d in data_screens.AGAIN]:
            count("parts of a piece of a screen, sent again", any(d[0] == pc and n == d[4] and off(d[1]) <= off(src) and off(src) + n <= off(d[1]) + d[2] and (off(src) - off(d[1])) % 2 == 0 and
                                                               vaddr == d[3] + (off(src) - off(d[1])) // 2 and (off(d[1]), d[2]) in copies and d[3] in copies[(off(d[1]), d[2])] for d in data_screens.AGAIN), text)
        elif pc in FILLS: count("fills from a fixed address", cpu(off(src)) == FILLS[pc][0] and FILLS[pc][1] in (None, n), text)
        else: count("sent by an instruction no reader knows", False, text)
    for t in bad[:40]: print("  FAIL: " + t)
    if len(bad) > 40: print("  ... and %d more" % (len(bad) - 40))
    for k, (n, d) in sorted(counts.items()): print("%-40s %5d different transfers, %d that no reader names" % (k, n, d))
    print("DMA from ROM in %d plays: %d different transfers, %d that no reader names" % (len(runs), len(dma), len(bad)))
    return not bad and len(dma) > 0


# the instructions that fetch a letter: the houses' talk ($80E8F9 measures a line, $80E907 and $80E936 write it), the credits ($81EF71-$81EFDD), a level's name ($B8A04D measures, $B8A067 writes)
LETTER_READERS = {0x80E8F9, 0x80E907, 0x80E936, 0x81EF71, 0x81EF8A, 0x81EFD5, 0x81EFDD, 0xB8A04D, 0xB8A067}


def texts(a):
    """The texts against what the plays read (tools/data_watch.py notes for each byte of the ROM the instruction that read it first):
    1. a text that a play read at all was read from its first byte on without a hole (a play may leave before it is written out); counted are those read to their end
       with the byte behind them unread: there the game stopped where the reader says the text ends;
    2. the letters are read by other instructions than the words of the lists that lead to them: where the reader says "letters", the game read letters.
    Texts that no play showed are counted and stay unproved."""
    import data_texts, data_watch
    who, reader, dma, runs = data_watch.load()
    c = Claims()
    data_texts.claims(c)
    ok, whole, part, unread, letters, ends, by_kind = True, 0, 0, 0, 0, 0, {"text": {}, "table": {}}
    for at, n, kind, name, source in c.list:
        got = [i for i in range(at, at + n) if who[i] & 1]
        if kind.startswith("unused"):
            if got: ok = False; print("  FAIL: $%06X (%s) is called unused, and a play read %d bytes of it" % (cpu(at), name, len(got)))
            continue
        if name == "texts/parade": continue                # names inside the parade's script: fetched by the script's own instruction ($81D8FA) like its commands, so rule 3 says nothing about them
        for i in got: by_kind[kind][reader[i]] = by_kind[kind].get(reader[i], 0) + 1
        if kind != "text" or name in ("texts/credits", "texts/false_credits", "texts/credits_read_behind_the_end"): continue
        if not got: unread += 1
        elif len(got) == n:
            whole += 1; letters += n
            ends += not who[at + n] & 1                   # read to its end and the byte behind it not: the end is where the game stopped
        elif got == list(range(at, at + len(got))): part += 1      # a play that left while the text was being written: the beginning is right, the end unproved
        else: ok = False; print("  FAIL: the text at $%06X (%d bytes): read from $%06X on, not from its beginning, or with a hole" % (cpu(at), n, cpu(got[0])))
    # the credits are one stretch each: lines one after the other
    for name, x, y in (("credits", data_texts.CREDITS, data_texts.CREDITS_END), ("false credits", data_texts.FALSE_CREDITS, data_texts.CREDITS)):
        got = sum(1 for i in range(off(x), off(y)) if who[i] & 1)
        print("%s: %d of %d bytes read by a play%s" % (name, got, y - x, "" if got in (0, y - x) else ": NOT whole"))
        if got not in (0, y - x): ok = False
    # 3. an instruction that reads letters reads nothing but letters: every byte it read anywhere in the ROM lies in a text of the reader.
    #    This is what finds a text that the reader ends too early or looks for in the wrong place: the game went on reading where the reader has no text
    is_text = bytearray(SIZE)
    for at, n, kind, name, source in c.list:
        if kind == "text": is_text[at:at + n] = b"\1" * n
    # the instructions are named here, from the listing, not taken from what the reader calls text: a reader that looks for its texts in the wrong place must not choose them
    for pc in sorted(set(by_kind["text"]) ^ LETTER_READERS):
        ok = False; print("  FAIL: $%06X %s" % (pc, "reads letters by the listing and read no text of the reader" if pc in LETTER_READERS else "read %d bytes of the reader's texts and is not known to read letters" % by_kind["text"][pc]))
    outside = [i for i in range(SIZE) if who[i] & 1 and not is_text[i] and reader[i] in LETTER_READERS]
    # $B8A067 reads each letter of a name as a word: the one byte behind a name's last letter is read along (behind the last name of all it is the first byte of the routine at $B8A909)
    along = [i for i in outside if is_text[i - 1] and reader[i] == 0xB8A067]
    outside = [i for i in outside if i not in along]
    for i in outside[:10]: print("  FAIL: $%06X was read by $%06X, which reads letters, and the reader has no text there" % (cpu(i), reader[i]))
    if outside: ok = False; print("  FAIL: %d bytes read by instructions that read letters lie in no text of the reader" % len(outside))
    both = set(by_kind["text"]) & set(by_kind["table"])
    for pc in sorted(both): ok = False; print("  FAIL: the instruction $%06X read %d bytes that the reader calls letters and %d that it calls a list" % (pc, by_kind["text"][pc], by_kind["table"][pc]))
    print("letters are read by %s; lists and tables by %s" % (", ".join("$%06X" % pc for pc in sorted(by_kind["text"])) or "nobody", ", ".join("$%06X" % pc for pc in sorted(by_kind["table"])) or "nobody"))
    print("texts in %d plays: %d read whole (%d bytes; %d of them with the byte behind unread), %d read from the beginning but not to the end, %d never shown; %d bytes read as letters outside the reader's texts (and %d behind a name, read along as the high byte of a word)" %
          (len(runs), whole, letters, ends, part, unread, len(outside), len(along)))
    return ok and whole > 0


# transfers that read code, each with its reason: (source, bytes): why
CODE_BY_DMA = {
    (0x80A8BC, 0): "fills VRAM with the value at a fixed address, a byte of the program",
    (0x80A91F, 0): "fills WRAM with the value at a fixed address, a byte of the program",
    (0x80C233, None): "fills VRAM with the word at a fixed address, bytes of the program ($80C226; the text's lines at $80E8D0)",
    (0xC116F1, 28672): "the island's picture of the map: $7000 bytes are sent as for every picture of the map, on into $818000 (docs/formats.md 9)",
    (0xB999D7, 2048): "fills VRAM with the word at a fixed address ($B999CA, clear)",
    (0xC01A41, 28384): "Candy's screen ($80EFC8) sends more than the picture has: on into $808000 (docs/formats.md 9)",
}


FAULTS = [   # (file, text, replaced by, the check that must fail, its arguments)
    ("unpack.py", "at, out = base + 0x80, bytearray()", "at, out = base + 0x7E, bytearray()", "levels", ["--levels", "22"]),
    ("unpack.py", "out += rom[at:at + 1] * n; at += 1", "out += rom[at:at + 1] * (n + 1); at += 1", "packed", []),
    ("data_tiles.py", "to, size, packed in tile_set(s):\n            if address >> 16 == 0x7E:", "to, size, packed in tile_set(s):\n            to += 1\n            if address >> 16 == 0x7E:", "levels", ["--levels", "22"]),
    ("data_levels.py", "put(2 * c[3] + i, b((0xB90000 | c[1]) + i))", "put(2 * c[3] + i, b((0xB90000 | c[1]) + i + 2))", "levels", ["--levels", "22"]),
    ("data_maps.py", "out.append(w(at + 8 * rr + 2 * cc) ^ (v & 0xC000))", "out.append(w(at + 8 * cc + 2 * rr) ^ (v & 0xC000))", "levels", ["--levels", "22"]),
    ("data_maps.py", "i = y * 64 + x if self.rows else x * 16 + y", "i = y * 32 + x if self.rows else x * 16 + y", "levels", ["--levels", "34"]),
    ("data_levels.py", "return [sign, 0x04, 0x14]", "return [sign, 0x04, 0x13]", "levels", ["--levels", "22"]),
    ("data_sprites.py", "self.head = 8 if self.brings_tiles else 5", "self.head = 7 if self.brings_tiles else 5", "levels", ["--levels", "22", "--later", "300"]),
    ("data_sound.py", "return a + 4, w(a + 2), w(a)", "return a + 5, w(a + 2), w(a)", "sound", ["--levels", "22"]),
    ("data_sprites.py", "self.tiles_at = a + self.head + 2 * n", "self.tiles_at = a + self.head + 2 * n + 2", "transfers", []),
    ("data_sprites.py", "SPRITE_PALETTES, SPRITE_PALETTE_BYTES = 0xBC81CC, 0xE86", "SPRITE_PALETTES, SPRITE_PALETTE_BYTES = 0xBC81CC, 0xE68", "transfers", []),
    ("data_screens.py", "MAP_TILE_BYTES, MAP_TILE_MAP_BYTES, MAP_PALETTE_PIECES = 0x7000, 0x0700, 64", "MAP_TILE_BYTES, MAP_TILE_MAP_BYTES, MAP_PALETTE_PIECES = 0x7000, 0x0800, 64", "transfers", []),
    ("data_screens.py", "MAP_TILES, MAP_TILE_MAPS, MAP_PALETTES, MAPS = 0x80E13C, 0x80E170, 0x80E1A4, 13", "MAP_TILES, MAP_TILE_MAPS, MAP_PALETTES, MAPS = 0x80E13C, 0x80E170, 0x80E1A6, 13", "transfers", []),
    ("data_scripts.py", "32 * b(a + 7))", "16 * b(a + 7))", "transfers", []),
    ("data_tiles.py", "TILE_SETS, TILE_SET_COUNT = 0xB9A994, 30", "TILE_SETS, TILE_SET_COUNT = 0xB9A994, 20", "transfers", []),
    ("data_texts.py", "if c & 0x80: return out, a", "if c & 0x80 or c == 0x20: return out, a", "texts", []),
    ("data_texts.py", "NAME_OF_LEVEL, NAME_TABLES, LANGUAGES = 0xB8A19C, 0xB8A29C, (0, 2)", "NAME_OF_LEVEL, NAME_TABLES, LANGUAGES = 0xB8A19C, 0xB8A29E, (0, 2)", "texts", []),
    ("data_levels.py", "for i in range(c[2]): put(c[3] + i, b(c[1] + i) ^ 0xFF)", "for i in range(c[2]): put(c[3] + i, b(c[1] + i))", "levels", ["--levels", "193"]),
    ("data_levels.py", "if c[0] == \"fill\": self.steps.append((\"fill\", c[3], c[1], c[2]))", "if c[0] == \"fill\": self.steps.append((\"fill\", c[3] + 1, c[1], c[2]))", "levels", ["--levels", "193"]),
]


def faults(a):
    found = 0
    for k, (name, old, new, check, args) in enumerate(FAULTS):
        d = os.path.join(game.ROOT, "build/scratch/assets/fault_%d" % k)
        shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
        for f in os.listdir(HERE):
            if f.startswith("data_") and f.endswith(".py") or f in ("unpack.py", "game.py"): shutil.copy(os.path.join(HERE, f), d)
        text = open(os.path.join(d, name)).read()
        if text.count(old) != 1: print("  fault %d: the place in %s was not found once" % (k, name)); continue
        open(os.path.join(d, name), "w").write(text.replace(old, new))
        open(os.path.join(d, "game.py"), "a").write("\nROOT = DIR = %r\n" % game.ROOT)
        p = subprocess.run([sys.executable, os.path.abspath(__file__), check] + args + ["--tools", d, "--exe", EXE], capture_output=True, text=True, timeout=1200)
        last = (p.stdout.strip().splitlines() or [""])[-1]
        crashed = "Traceback" in p.stderr                    # the reader fell over its own fault: found, but not by a comparison
        print("  fault %d in %s (%s -> %s): %s: %s" % (k, name, old.split("\n")[-1].strip()[:50], new.split("\n")[-1].strip()[:50],
              "FOUND, the reader stops with an error" if crashed else "FOUND" if p.returncode == 1 else "NOT FOUND (exit %d)" % p.returncode, (p.stderr.strip().splitlines() or [""])[-1] if crashed else last), flush=True)
        found += p.returncode == 1
    print("%d of %d planted faults found" % (found, len(FAULTS)))
    return found == len(FAULTS)


def main():
    global EXE
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("what", choices=["packed", "levels", "sound", "texts", "transfers", "catalogue", "faults"])
    ap.add_argument("--levels", default="all"); ap.add_argument("--part"); ap.add_argument("--later", type=int, default=0); ap.add_argument("--tools"); ap.add_argument("--frames", type=int, default=2600)
    ap.add_argument("--fresh", action="store_true"); ap.add_argument("--songs", default="0")
    ap.add_argument("--exe", default=EXE, help="the headless program for `levels` (a dump that is not kept yet), `sound` and the `faults` of both (default build/play/dkc1_headless)")
    ap.add_argument("--account", default=os.path.join(game.ROOT, "cfg/assets.txt"), help="the account that `catalogue` looks at (default cfg/assets.txt)")
    a = ap.parse_args()
    EXE = os.path.abspath(a.exe)
    sys.exit(0 if {"packed": packed, "levels": levels, "sound": sound, "texts": texts, "transfers": transfers, "catalogue": catalogue, "faults": faults}[a.what](a) else 1)


if __name__ == "__main__":
    main()

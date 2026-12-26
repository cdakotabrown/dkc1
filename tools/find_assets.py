#!/usr/bin/env python3
"""An account of all 4 MiB of the cartridge: what each stretch is, and where that knowledge comes from. Writes cfg/assets.txt.

  tools/find_assets.py             writes cfg/assets.txt and prints how many bytes there are of each kind
  tools/find_assets.py --holes N   lists the stretches of N bytes and more that no format explains, with who read them

Sources, in this order (a byte belongs to the first that has it):
  1. build/disasm.json: instructions seen running or only inferred (`make disasm`), and the tables of routines of cfg/jump_tables.txt
  2. the readers tools/data_*.py: each says which stretches it can read (its function claims). Formats: docs/formats.md
  3. build/assets/romwatch.bin (tools/data_watch.py: the PC program, parity mode, notes each read of ROM and the instruction that did it) and the data bit of
     build/game.cdl (Mesen2): read by a play, format not known
  4. zeros; the rest was never read by anything

cfg/assets.txt holds addresses, sizes, kinds and names; no byte of the ROM. Two runs on the same sources give the same file. The numbers: docs/assets.md."""
import argparse, bisect, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from data_rom import *
import data_levels, data_maps, data_scripts, data_screens, data_sound, data_sprites, data_texts, data_tiles, data_watch

READERS = [data_sound, data_sprites, data_maps, data_levels, data_scripts, data_texts, data_tiles, data_screens]      # the order decides who keeps a byte that two of them claim
HOLE = 16                # unread bytes between read ones that stay with the table around them (counted apart)
ZEROS = 16               # so many zeros in a row that nobody read are "zeros", fewer are "never read"
HEADER = (0x00FFB0, 0x50, "header", "cartridge/header_and_vectors", "the console's fixed format, docs/ROM.md")
PLAIN = ("tiles", "tiles or tile map of a screen", "sent with a picture, not shown", "tiles of mode 7")
CODE_SEEN, CODE_INFERRED = "code seen running", "code inferred"
ORPHAN = "sprite picture no table names"
READ, UNREAD_INSIDE, ZERO, NEVER = "read, format unknown", "not read, inside a read table", "zeros", "never read"
FILLED, CODE_LIKE, GOES_ON = "filled with $FF", "never read: reads as code", "never read: behind a table that is read"
CODE_BANKS = (0x80, 0x81, 0x8A, 0xB5, 0xB6, 0xB8, 0xB9, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF)      # banks with code in the listing
NAMED = "never read: a table that an instruction names"
UNUSED = "unused: "         # a kind that begins so: nothing reads it, and somebody looked at what it is (the readers' claims of that kind, and LOOKED_AT)

# Stretches that no play read and no table names, looked at one by one: (address, bytes, kind, name, what was seen). Only what is still free of it is taken.
LOOKED_AT = [
    (0x81A3CF, 0x802, UNUSED + "HDMA table of a light", "levels/light_nobody_uses", "the second of six tables in a row ($81A3CD, $804 bytes each), in the format of the five that $819AF2 and $819B78 name (entries begin with 1, end bytes 0); its first two bytes are read behind the end of the first"),
    (0x82FD00, 177, UNUSED + "list of addresses", "unknown/addresses_bank_82", "59 addresses of 3 bytes between zeros, the first in bank $81; 3 of them are beginnings of instructions. Probably left by the makers' tools"),
    (0xEF83EA, 25216, UNUSED + "tiles of 8 bits a pixel", "screens/picture_nobody_loads", "on the 64-byte grid of the title's tiles ($EF0700) and inside the length that set 17 of tiles names; drawn so, parts of a picture show (a Kong's face, a butterfly)"),
    (0xE9DCDC, 64, UNUSED + "letters", "screens/letters_nobody_loads", "four more letters behind the 96 that are loaded (2 bits a pixel)"),
    (0xE9DD2D, 1583, UNUSED + "letters", "screens/letters_nobody_loads", "a second set of letters, 2 bits a pixel, drawn and looked at: marks, digits, capitals, small letters"),
    (0xCA7701, 2303, UNUSED + "tiles", "screens/map_11_tiles_nobody_sends", "drawn with 4 bits a pixel: goes on as the tiles before it, which picture 11 of the map sends without showing them; behind the $7000 bytes that are sent"),
    (0xE81480, 0xE87A4A - 0xE81480, UNUSED + "tiles", "screens/tiles_nobody_sends_bank_E8", "probably: drawn from $E80EC0 on the grid of 64 bytes (8 bits a pixel) the first part shows smoothly shaded surfaces, drawn with 4 bits a pixel the later part shows pieces of a leafy texture on the grid of 8 x 8; no pointer to it, no copy elsewhere. The choice of language sends its first $5C0 bytes ($E80EC0-$E8147F) along with its letters"),
    (0xCC0010, 1584, UNUSED + "letters", "screens/letters_nobody_loads_bank_CC", "drawn with 2 bits a pixel from $CC0000 (the first is the space): a third set of 100 letters of 16 bytes with shadows, with accented ones; no pointer to it"),
    (0xEFE67E, 3212, UNUSED + "copy of sprite pictures", "sprites/second_copy_bank_EF", "byte for byte the 3212 bytes at $EF775E (five pictures of sprites with the zeros between them); only the first copy is named by the table"),
    (0xB8DEB7, 6084, UNUSED + "copy of the bananas' lists", "levels/bananas_second_copy", "the 4796 bytes from $B8CBFA on once more, then the last 521 and the last 762 bytes before $B8DEB7 once more (5 bytes between differ): what was left in the makers' buffer; no table names it"),
    (0xB9E145, 480, UNUSED + "palettes", "palettes/nobody_loads", "probably: 90 % of it is found in pieces of 16 bytes and more in palettes that are loaded ($B9B723 and others)"),
    (0xBEEF57, 355, UNUSED + "animation script", "scripts/animations_second_copy", "probably an older copy: 322 of its bytes are found in animation scripts (222 at $BEC222)"),
    (0xD4E752, 1024, UNUSED + "tile map", "tiles/tile_map_nobody_loads", "words with a high byte below $20, between the two blocks of set 14; probably a piece of tile map"),
    (0xE5F43B, 2943, UNUSED + "tile map", "screens/tile_map_nobody_loads", "words with a high byte below $20, behind the piece that $80E9F6 sends; probably a tile map"),
    # ---- settled on 2026-12-25 (fin_screens): what was "unknown" or "reads as code" ----
    (0x80FE51, 351, UNUSED + "remains of older code", "code/older_copy_bank_80", "221 of its 351 bytes are the code 333 bytes before it and 89 more the code 84 bytes before it: an older copy of the routines at $80FD04-$80FE50 behind the bank's last one. It begins inside an instruction, and its calls go to the addresses of that older copy"),
    (0xB6FDB0, 412, UNUSED + "remains of older code", "code/older_copy_bank_B6", "339 of its 412 bytes are the code 412 bytes before it ($B6FC14-$B6FDAF): an older copy of the bank's last routines, left behind them. It begins inside an instruction"),
    (0xBDFFF6, 10, UNUSED + "remains of older code", "code/older_copy_bank_BD", "the last 8 bytes of the code before it once more, then two zeros"),
    (0x80A1F3, 1, UNUSED + "stray bytes", "unknown/stray_bank_80", "one byte between a `bra` and a routine that nothing reaches; no instruction begins there"),
    (0xB89D67, 47, UNUSED + "text", "texts/makers_page", "three lines of capital letters, each ended by $FF (a line of dividers, the label of a date, a heading), between two pieces of code that nothing reaches ($B89B93, $B89D96): a page of the makers' own"),
    (0xB89E17, 93, UNUSED + "table", "texts/makers_page_letters", "the tile for each character from '!' on; with the 33 zeros before it the table that the unreachable routine at $B89D96 reads (`lda $9DF6,y`)"),
    (0xB9998A, 3, UNUSED + "code", "code/nothing_reaches_bank_B9", "the operand of a `jsl` whose first byte ($B99989) a play read as the byte behind the table before it; the routine that nothing reaches goes on behind it"),
    (0xBE8E79, 1, ZERO, "-", "one zero between the end of a script and a routine that nothing reaches"),
    (0xBE9BF5, 1, ZERO, "-", "one zero between the end of a script and routines that nothing reaches"),
    (0xBECEF8, 10, UNUSED + "animation script", "scripts/animations_nothing_reaches", "behind a script's end: an end, a zero, one step, a command $81 with its address, an end; no entry of $BE8572 and no jump leads there"),
    (0xBFA6A2, 14, UNUSED + "table", "code/table_of_unreachable_code_BF", "seven words between two pieces of a routine that nothing reaches; its first piece reads them (`lda $BFA6A2,x` at $BFA68F)"),
    (0xB990CC, 2, UNUSED + "table", "levels/rooms_with_a_sign_fourth", "a fourth word behind the three numbers of rooms that $B9908F compares ($B990C6-$B990CB); no instruction names it"),
    (0xBBA426, 2, UNUSED + "stray bytes", "unknown/stray_bank_BB", "two bytes between the boxes of the pictures and the 20 boxes by number ($BBA428); no box of either table reaches them"),
    (0xBBAAB6, 14, GOES_ON, "unknown/bank_BB", "the rest of the table before it: the same four bytes again, three and a half times; a play read the table up to $BBAAB5"),
    (0x81E24B, 1, UNUSED + "script of the parade", "scripts/parade_nothing_reaches", "a command $80 (the end) behind a script's jump ($82); nothing leads there"),
    (0x81E77A, 1, UNUSED + "script of the parade", "scripts/parade_nothing_reaches", "a command $80 (the end) behind a script's jump ($82); nothing leads there"),
    (0x81E274, 19, UNUSED + "script of the parade", "scripts/parade_nothing_reaches", "behind a script's end: steps of three bytes, a jump ($82) and an end, in the scripts' form; no record of the parade and no jump leads there"),
    (0x81D2CE, 16, UNUSED + "table", "levels/by_level_flags_rest", "eight more words, all the same, behind the 230 of the table of the levels' flags: entries for numbers that no level has"),
    (0xB6BD3E, 24, UNUSED + "table", "unknown/table_bank_B6", "twelve words below $00C0 that rise and fall, between two routines; no instruction of the listing names their address"),
    (0xB8C2E7, 6, UNUSED + "table", "levels/banana_lists_rest", "three more offsets behind the table of the lists of bananas; no level's list number reaches them"),
    (0xB8D757, 7, UNUSED + "bananas", "levels/bananas_nobody_names", "three empty lists (a word 0 each) and one byte before the patterns; no entry of the table names them"),
    (0xB8D80F, 4, UNUSED + "table", "levels/banana_table_start", "two words of the same kind as the table that BeginBananas reads from $B8D813 on, before it; no instruction names their address"),
    (0xBFFF94, 108, UNUSED + "table", "code/table_older_copy_bank_BF", "54 words from the end of the levels' table of routines ($BFFDC8, 230 words) to the end of the bank: addresses of the same routines, 19 of them 7 bytes lower than in this build: what an earlier build left there"),
    (0xC01A40, 1, UNUSED + "stray bytes", "unknown/between_blocks", "one byte between two blocks that screens send; neither names it"),
    (0xC116F0, 1, UNUSED + "stray bytes", "unknown/between_blocks", "one byte between a map's tile map ($700 bytes, table $80E170) and its tiles (table $80E13C)"),
    (0xD10700, 1, UNUSED + "stray bytes", "unknown/between_blocks", "one byte between a map's tile map ($700 bytes, table $80E170) and its tiles (table $80E13C)"),
    (0xF41557, 1, UNUSED + "stray bytes", "unknown/between_blocks", "one byte between a map's tile map ($700 bytes, table $80E170) and its tiles (table $80E13C)"),
    (0xFF0700, 1, UNUSED + "stray bytes", "unknown/between_blocks", "one byte between a map's tile map ($700 bytes, table $80E170) and its tiles (table $80E13C)"),
    (0xB4A0FD, 1, UNUSED + "stray bytes", "unknown/between_blocks", "one byte between two blocks that screens send; neither names it"),
    (0x84FFFE, 2, UNUSED + "stray bytes", "unknown/bank_end", "the last two bytes of the bank, behind zeros"),
    (0x8EFFCC, 1, UNUSED + "stray bytes", "unknown/bank_end", "one byte inside the zeros at the bank's end"),
    (0x8EFFFE, 2, UNUSED + "stray bytes", "unknown/bank_end", "the last two bytes of the bank, behind zeros"),
    (0x90FFFF, 1, UNUSED + "stray bytes", "unknown/bank_end", "the last byte of the bank, behind zeros"),
    (0x91FFFF, 1, UNUSED + "stray bytes", "unknown/bank_end", "the last byte of the bank, behind zeros"),
    (0xB8FFFF, 1, UNUSED + "stray bytes", "unknown/bank_end", "the last byte of the bank, behind zeros"),
    (0xA8E73B, 2, UNUSED + "stray bytes", "unknown/bank_end", "two bytes inside the zeros behind the bank's last data"),
    (0xBEFAEA, 1, UNUSED + "stray bytes", "unknown/bank_end", "one byte inside the zeros at the bank's end"),
    (0xBEFFEE, 1, UNUSED + "stray bytes", "unknown/bank_end", "one byte inside the zeros at the bank's end"),
    (0x90F4B4, 524, FILLED, "-", "469 bytes $FF in runs, and between them 55 bytes in groups of four that repeat (bytes of a sprite's picture, $C01090), all between two runs of zeros: filler, no format reads it"),
    (0xCC649E, 64, UNUSED + "tile map", "tiles/tile_map_row_nobody_loads", "32 words with an attribute byte of the same kind (a row of a tile map), between two blocks of tiles that the sets' table names"),
    (0x8DF32E, 9, UNUSED + "sprite picture", "sprites/heads_nobody_names", "reads as a picture with the short head of 5 bytes and two sprites of 8 x 8 (formats.md 6), without tiles; no entry of $BBCC9C names it"),
    (0xA2B612, 49, UNUSED + "sprite picture", "sprites/heads_nobody_names", "reads as seven pictures with the short head of 5 bytes, each one sprite of 8 x 8 with tile 0 to 6 (formats.md 6), without tiles; no entry of $BBCC9C names them"),
    (0xCE171E, 32, UNUSED + "tiles", "scripts/tile_behind_CE", "one more tile of 32 bytes behind the seven that a script's command $94 names"),
    (0xD7610A, 256, UNUSED + "tiles", "tiles/rest_behind_D7590A", "probably the rest of the block of tiles before it, of which the sets' table names $800 bytes: 8 tiles more, bit planes of the same look"),
    (0x92C4E5, 45, UNUSED + "text", "texts/talk_nobody_names", "a sentence in the texts' form (bit 7 on a line's last letter, 0 at the end) between the texts of the lists; no list names it"),
    (0x92C978, 32, UNUSED + "text", "texts/talk_nobody_names", "a sentence in the texts' form between the texts of the lists; no list names it"),
    (0x92F63B, 18, UNUSED + "text", "texts/talk_nobody_names", "the end of a German sentence in the texts' form between the texts of the lists; no list names it"),
    (0xE700E9, 1461, UNUSED + "tiles", "tiles/sparse_nobody_sends_bank_E7", "probably tiles of 4 bits a pixel with few pixels set: a third of the bytes are 0, most others a single bit, and a byte equals the one two places on 128 times (one place on: 46 times), as bit planes in pairs do. Drawn on the grids of both neighbours only scattered lines show. Not packed (tools/unpack.py), no copy of 13 bytes or more elsewhere, no pointer to it. With the 233 bytes before it, which a block at the bank's end sends along, it fills the bank from its start to the piece at $E7069E"),
    (0xB9B065, 62, UNUSED + "palettes", "palettes/nobody_loads", "31 colours between two palettes that are loaded; no call of $B999F1 names them"),
    (0xB9BA83, 64, UNUSED + "palettes", "palettes/nobody_loads", "32 colours between two palettes that are loaded; no call of $B999F1 names them"),
    (0xB9E363, 2, UNUSED + "palettes", "palettes/nobody_loads", "one colour (white) behind the zeros that follow the palettes at $B9E145: the last of that block of 34 rows of 16 bytes"),
    (0xB9FF65, 85, UNUSED + "tiles", "tiles/rest_bank_B9", "probably tiles: bytes with few bits set, as bit planes, behind the bank's last block of tiles and before zeros"),
    (0xB9FFD0, 19, UNUSED + "tiles", "tiles/rest_bank_B9", "as $B9FF65, between zeros"),
    (0xBD938C, 24, UNUSED + "list of objects", "levels/objects_nobody_names", "8 zeros and two entries of 8 bytes in the lists' form, without an end, before zeros; no list names them"),
    (0xBDC620, 24, UNUSED + "list of objects", "levels/objects_nobody_names", "8 zeros and two entries of 8 bytes in the lists' form, without an end, before zeros; no list names them"),
    (0xBDC648, 16, UNUSED + "list of objects", "levels/objects_nobody_names", "two entries of 8 bytes in the lists' form between zeros; no list names them"),
    (0xBDC6A8, 32, UNUSED + "list of objects", "levels/objects_nobody_names", "8 zeros and three entries of 8 bytes in the lists' form, without an end, before zeros; no list names them"),
    (0xB882C7, 4, NAMED, "tables/bank_B8", "two more words of the table that WhatIsHidden reads from $B882C5 on (`lda $B882C5,x` at $B8829D); no play asked for them"),
    (0xB89E9E, 252, UNUSED + "code", "code/nothing_reaches_bank_B8", "decodes whole (m16 x16, 106 instructions), ends with `rts`: five routines that write numbers of the level, of the camera and of objects with $B89F9E, for the makers' page; two instructions are `eor long,x`, which no other code of the game uses. No instruction and no table of the listing leads there, no play ran it"),
    (0x80A99E, 2, UNUSED + "code", "code/irq_handler", "`sei`, `rti`: the handler that the IRQ vector of the header ($FFEE) names. The game switches the timer's IRQ on ($4200 = $B1) but runs with interrupts masked, so that it only ends a `wai`; no play ran the handler (docs/ROM.md)"),
    (0xB8C20A, 1, UNUSED + "code", "code/nothing_reaches_bank_B8", "one `rtl` behind the 118 equal bytes that follow the bananas' pictures: a routine that was emptied. Only the two pieces of code at $8081FE and $808218 call it, and nothing reaches those"),
    (0xBCB3EE, 200, UNUSED + "table", "texts/digit_pairs_of_the_makers_tool", "100 pairs of letters, the numbers 0-99, which the makers' routine at $BCB14A reads (`lda $BCB3EE,x` at $BCB247, UnusedShowObject; docs/loader.md); nothing reaches that routine"),
]


# Code that nothing reaches, but that a transfer reads: a DMA that sends more than its picture has runs on into the bank's code (docs/formats.md 9) and reads these
# bytes as it reads the listing's code around them. They are named here, before what the plays read, so that they do not count as data of an unknown format.
SENT_ALONG = [
    (0x8081B4, 11, "five instructions that end with `rtl`: `lda $2E`, `sta $40`, the address $81EF of a list of steps and a call of $8081C7, as the two routines beside it ($8081AC, $8081BF) do with other lists; no instruction and no table leads there"),
    (0x8081FE, 46, "two pieces: one clears two words, calls the emptied routine $B8C20A and ends with `jmp $8081CF`; the other ($808218) calls $809730, $80A265, $B8B8FB, $B8C20A and $80A211 and ends with `jmp $80AFC8`. The list of steps before them ($8081E1) does not name them, no instruction leads there"),
]


def code_like(at, n, starts):
    """Does a stretch read as instructions? -> (offset of the first, bytes of instructions, calls and jumps to instructions of the listing, returns) or None.
    Tried from its first four bytes on, with 16 and 8 bits; no brk, cop, stp, wdm; no call or jump to a place that is not an instruction; at least one return or one call into the listing."""
    import disasm as D
    best = None
    for skip in range(0, min(4, n)):
        for m8, x8 in ((False, False), (True, False), (True, True)):
            o, calls, rets, same = at + skip, 0, 0, 0
            while o < at + n:
                try: i = D.decode(ROM, o, m8, x8)
                except Exception: break
                if i.name in ("brk", "cop", "stp", "wdm") or o + i.size > at + n: break
                t = D.branch_target(i)
                if t is not None and i.name in ("jsr", "jsl", "jmp", "jml") and i.mode in ("abs", "long"):
                    if off(t) in starts: calls += 1
                    elif not at <= off(t) < at + n: break
                if i.name == "rep": m8, x8 = m8 and not i.operand & 0x20, x8 and not i.operand & 0x10
                if i.name == "sep": m8, x8 = m8 or bool(i.operand & 0x20), x8 or bool(i.operand & 0x10)
                if i.name in ("rts", "rtl", "rti"): rets += 1
                same += ROM[o] == ROM[at + skip]
                o += i.size
            got = o - at - skip
            cand = (got >= 0.9 * (n - skip) and same < got // 2, calls + rets, got, skip, calls, rets)
            if best is None or cand > best: best = cand
    return (best[3], best[2], best[4], best[5]) if best and best[0] and (best[4] or best[5]) and best[2] >= 6 else None


def dead_code(at, n, starts, used, others):
    """Is a stretch that nothing reads code that nothing reaches? -> (widths, instructions, how it ends) or None.
    It must decode whole from its first byte, with opcodes that the listing's code uses, too (so no brk, cop, stp, wdm); every branch, call and jump with a fixed
    target goes to the beginning of an instruction (of the listing, of this stretch, or of another stretch that nothing read); and it ends with a return, a jump or
    a `bra`, or runs into an instruction of the listing. Tried with A and the index registers 16 bits wide first, as nearly all of the game's code runs."""
    import disasm as D
    for m8, x8 in ((False, False), (True, False), (False, True), (True, True)):
        o, out, bounds, wide = at, [], set(), (m8, x8)
        while o < at + n:
            i = D.decode(ROM, o, m8, x8)
            if ROM[o] not in used or o + i.size > at + n: break
            bounds.add(o); out.append(i)
            if i.name == "rep": m8, x8 = m8 and not i.operand & 0x20, x8 and not i.operand & 0x10
            if i.name == "sep": m8, x8 = m8 or bool(i.operand & 0x20), x8 or bool(i.operand & 0x10)
            o += i.size
        if o != at + n or not out: continue
        targets = [off(t) for t in map(D.branch_target, out) if t is not None]
        if any(t not in bounds if at <= t < at + n else t not in starts and not others(t) for t in targets): continue
        last = out[-1].name
        if last in ("rts", "rtl", "rti", "jmp", "jml", "bra", "brl"): end = "ends with `%s`" % last
        elif at + n in starts: end = "runs into the listing's code at $%06X" % cpu(at + n)
        else: continue
        return "m%d x%d" % (8 if wide[0] else 16, 8 if wide[1] else 16), len(out), end
    return None


def script_rest(at, n):
    """Bytes behind an animation script of bank $BE that read as its steps (3 bytes: time, picture) and commands ($80-$91, tools/find_entries.py ANIM_LEN); up to two zeros
    may stand at the end. -> (steps, commands) or None"""
    import find_entries as fe
    o, steps, commands = at, 0, 0
    while o < at + n:
        c = ROM[o]
        if not any(ROM[o:at + n]) and at + n - o <= 2: break
        size = 3 if c < 0x80 else fe.ANIM_LEN.get(c)
        if size is None or o + size > at + n: return None
        steps, commands, o = steps + (c < 0x80), commands + (c >= 0x80), o + size
    return steps, commands


def zone_lists(at, n):
    """Bytes between the lists of camera zones of bank $BC that read as such lists (two words, zones of four words, $FFFF: tools/data_levels.py zones) -> number of lists, or None"""
    o, lists = at, 0
    while o < at + n:
        o += 4
        while o + 2 <= at + n and w(cpu(o)) != 0xFFFF: o += 8
        if o + 2 > at + n: return None
        o += 2; lists += 1
    return lists


def banana_lists(at, n):
    """Bytes between the lists of bananas of bank $B8 that read as such lists (groups of 4 bytes, a word 0 ends: tools/data_levels.py bananas) -> (lists, groups) or None"""
    o, lists, groups = at, 0, 0
    while o < at + n:
        while o + 2 <= at + n and w(cpu(o)): o += 4; groups += 1
        if o + 2 > at + n: return None
        o += 2; lists += 1
    return lists, groups


def named_by_code(dis):
    """{ROM offset: text}: the addresses of data that instructions of the listing name (absolute and long operands, and immediate words that an indexed read of the same bank uses)"""
    import disasm as D
    labels = sorted((int(k), v) for k, v in dis["labels"].items() if not v.startswith("loc_"))
    keys = [k for k, _ in labels]
    out = {}
    for at, size, m8, x8, *_ in dis["insns"]:
        i = D.decode(ROM, at, bool(m8), bool(x8))
        if i.name in ("jsr", "jmp", "jsl", "jml", "pea", "per"): continue
        if i.mode in ("abs", "absx", "absy") and i.operand >= 0x8000: t = cpu(at) & 0xFF0000 | i.operand
        elif i.mode in ("long", "longx") and i.operand >> 16 >= 0x80 and i.operand & 0x8000: t = i.operand
        elif i.mode in ("immM", "immX") and i.size == 3 and i.operand >= 0x8000: t = cpu(at) & 0xFF0000 | i.operand
        else: continue
        k = bisect.bisect_right(keys, at) - 1
        out.setdefault(off(t), "`%s` at $%06X (%s)" % (i.name, cpu(at), labels[k][1] if k >= 0 and labels[k][0] >> 16 == at >> 16 else "?"))
    return out


def stretches(flags):
    """[(from, to)] of the runs where flags is true (a bytes object of 0 and 1)"""
    out, at = [], 0
    while True:
        at = flags.find(1, at)
        if at < 0: return out
        end = flags.find(0, at)
        if end < 0: end = len(flags)
        out.append((at, end)); at = end


def account():
    """-> entries [(offset, bytes, kind, name, source)] that cover the ROM once, overlaps [(offset, bytes, who has it, who wanted it too)], notes"""
    dis = json.load(open(os.path.join(game.ROOT, "build/disasm.json")))
    owner = [None] * SIZE
    entries, overlaps = [], []

    def put(at, n, kind, name, source):
        """gives the bytes that are still free to a new entry; what is taken already is an overlap, unless both are the same kind and name"""
        at2 = at
        while at2 < at + n:
            free = owner[at2] is None
            end = at2
            while end < at + n and (owner[end] is None) == free and (free or owner[end] == owner[at2]): end += 1
            if free:
                owner[at2:end] = [len(entries)] * (end - at2)
                entries.append((at2, end - at2, kind, name, source))
            elif entries[owner[at2]][2:4] != (kind, name) and not (kind == "palette" == entries[owner[at2]][2]): overlaps.append((at2, end - at2, entries[owner[at2]][2:4], (kind, name)))
            at2 = end

    code = bytearray(SIZE)
    for at, size, _, _, inferred in dis["insns"]: code[at:at + size] = bytes([2 if inferred else 1]) * size
    for flag, kind in ((1, CODE_SEEN), (2, CODE_INFERRED)):
        for x, y in stretches(bytes(1 if v == flag else 0 for v in code)):
            for p in range(x >> 16, (y - 1 >> 16) + 1): put(max(x, p << 16), min(y, p + 1 << 16) - max(x, p << 16), kind, "code/bank_%02X" % (cpu(max(x, p << 16)) >> 16), "build/disasm.json")
    for line in open(os.path.join(game.ROOT, "cfg/jump_tables.txt")):
        f = line.split(";")[0].split()
        if len(f) < 3 or line.startswith("#"): continue
        at, count, step = off(int(f[0], 16)), int(f[1]), 4 if "step4" in f else 2
        put(at, count * step, "table of routines", "code/tables_bank_%02X" % (cpu(at) >> 16), "cfg/jump_tables.txt, docs/dispatch.md")
    put(*HEADER)
    c = Claims()
    for r in READERS: r.claims(c)
    for at, n, kind, name, source in c.list:
        if at + n > SIZE: sys.exit("%s at %06X runs over the end of the ROM" % (name, at))
        if kind in PLAIN:                                    # sent as it is, often with more bytes than it has: it ends where something else begins
            end = next((i for i in range(at, at + n) if owner[i] is not None and entries[owner[i]][2:4] != (kind, name)), at + n)
            if end < at + n: overlaps.append((end, at + n - end, entries[owner[end]][2:4], (kind, name)))
            n = end - at
        put(at, n, kind, name, source)

    in_listing = lambda at, n: all(code[i] for i in range(off(at), off(at) + n))      # an entry of cfg/entries.d has made it code of the listing since
    for at, n, source in SENT_ALONG:
        if in_listing(at, n): continue
        put(off(at), n, UNUSED + "code", "code/nothing_reaches_bank_%02X" % (at >> 16), "looked at: " + source + "; read only by a transfer that runs on into the bank's code")
    who, reader, dma, runs = data_watch.load()
    cdl = open(os.path.join(game.DIR, game.CDL), "rb").read()
    labels = sorted((int(k), v) for k, v in dis["labels"].items() if not v.startswith("loc_"))
    keys = [k for k, _ in labels]

    def routine(pc):
        if not pc: return "Mesen2's log only"
        i = bisect.bisect_right(keys, off(pc)) - 1
        return labels[i][1] if i >= 0 and labels[i][0] >> 16 == off(pc) >> 16 else "$%06X" % pc
    free = bytes(1 if o is None else 0 for o in owner)
    read = bytes(1 if free[i] and (who[i] or cdl[i] & 2) else 0 for i in range(SIZE))
    # a read stretch, with holes of a few unread bytes, as long as bank, reading routine and way of reading stay the same
    runs_read = stretches(read)
    groups = []
    for x, y in runs_read:
        key = (x >> 16, routine(reader[x]), who[x])
        if groups and groups[-1][2] == key and x - groups[-1][1] <= HOLE and all(free[groups[-1][1]:x]): groups[-1][1] = y
        else: groups.append([x, y, key])
    by = {1: "the CPU", 2: "DMA", 3: "the CPU and DMA", 4: "HDMA", 5: "the CPU and HDMA", 6: "DMA and HDMA", 7: "the CPU, DMA and HDMA", 0: "the CPU (Mesen2)"}
    for x, y, (bank, name, w_) in groups:
        for p, q in stretches(read[x:y]): put(x + p, q - p, READ, "unknown/bank_%02X" % (cpu(x) >> 16), "read by %s in %s" % (by[w_], name))
        for p, q in stretches(bytes(1 - v for v in read[x:y])): put(x + p, q - p, UNREAD_INSIDE, "unknown/bank_%02X" % (cpu(x) >> 16), "between bytes that %s reads" % name)
    for at, n, kind, name, source in LOOKED_AT:
        if kind == UNUSED + "code" and in_listing(at, n): continue
        if any(owner[i] is not None for i in range(off(at), off(at) + n)): sys.exit("looked at: $%06X is taken by a reader or was read by a play; look again" % at)
        put(off(at), n, kind, name, "looked at: " + source)
    starts = {at for at, *_ in dis["insns"]}
    used = {ROM[at] for at, *_ in dis["insns"]}             # the opcodes the game's code uses
    named = named_by_code(dis)
    others = lambda t: owner[t] is None or entries[owner[t]][2] == UNUSED + "code"      # a call from dead code to dead code
    for x, y in stretches(bytes(1 if o is None else 0 for o in owner)):
        for p in range(x >> 16, (y - 1 >> 16) + 1):
            lo, hi = max(x, p << 16), min(y, p + 1 << 16)
            # pictures of sprites that the table $BBCC9C does not name: two or more in a row at the start of a stretch nobody read, or one that fills it
            found = data_sprites.chain(lo, hi)
            if len(found) >= 2 or (found and not any(ROM[found[-1][0] + found[-1][1]:hi])):
                for at, n in found: put(at, n, ORPHAN, "sprites/not_in_the_table_bank_%02X" % (cpu(lo) >> 16), "reads as a picture of sprites; no entry of $BBCC9C names it, no play read it")
                lo = found[-1][0] + found[-1][1]
            zero = bytes(1 if v == 0 else 0 for v in ROM[lo:hi])
            for s, e in stretches(zero):
                if e - s >= ZEROS: put(lo + s, e - s, ZERO, "-", "nothing reads them")
            for s, e in stretches(bytes(1 if owner[i] is None else 0 for i in range(lo, hi))):
                at, n, bank = lo + s, e - s, "unknown/bank_%02X" % (cpu(lo) >> 16)
                before = entries[owner[at - 1]] if at & 0xFFFF and owner[at - 1] is not None else None
                code = code_like(at, n, starts) if n >= 6 else None
                dead = dead_code(at, n, starts, used, others) if cpu(at) >> 16 in CODE_BANKS else None
                if dead and not code and before and before[2] in (READ, UNREAD_INSIDE): dead = None       # a few bytes behind a table that is read are its rest, whatever they decode as
                rest = script_rest(at, n) if at >> 16 == 0x3E and before and before[2] in ("animation script", UNUSED + "animation script") else None
                zones = zone_lists(at, n) if at >> 16 == 0x3C and before and before[2] in ("camera zones", UNUSED + "camera zones", "palette") else None
                bananas = banana_lists(at, n) if at >> 16 == 0x38 and before and before[2] in ("bananas", UNUSED + "bananas") else None
                by = named.get(at) if cpu(at) >> 16 in CODE_BANKS else None
                if not any(ROM[at:at + n]): put(at, n, ZERO, "-", "nothing reads them")              # fewer than 16, but nothing else in the gap
                elif n >= 4 and ROM[at:at + n] == b"\xFF" * n: put(at, n, FILLED, "-", "nothing reads them")
                elif at >> 16 == 0x3D and n >= 16 and any(data_levels.object_list(at + h)[0] and at + n - 8 <= data_levels.object_list(at + h)[1] <= at + n for h in (0, 8) if not any(ROM[at:at + h])):
                    put(at, n, UNUSED + "list of objects", "levels/objects_nobody_names", "reads as a group of objects (8 bytes 0, entries of 8 bytes, the end) or as a list; no entry of kind 5 and no level names it")
                elif rest: put(at, n, UNUSED + "animation script", "scripts/animations_nothing_reaches", "behind a script that ends or jumps before it: reads as %d steps and %d commands; no entry of $BE8572 and no jump of a script leads there" % rest)
                elif zones: put(at, n, UNUSED + "camera zones", "levels/zones_nobody_names", "reads as %d list%s of camera zones (two words, zones of four words, $FFFF) between the lists of the levels; no level's entry of the table of zones names it" % (zones, "s" if zones > 1 else ""))
                elif bananas: put(at, n, UNUSED + "bananas", "levels/bananas_nobody_names", "reads as %d list%s of bananas with %d groups (4 bytes each, a word 0 ends) between the lists of the levels; no entry of the table names it" % (bananas[0], "s" if bananas[0] > 1 else "", bananas[1]))
                elif by: put(at, n, NAMED, "tables/bank_%02X" % (cpu(lo) >> 16), "%s names this address; no play read these %d bytes" % (by, n))
                elif dead: put(at, n, UNUSED + "code", "code/nothing_reaches_bank_%02X" % (cpu(lo) >> 16), "decodes whole (%s, %d instructions), %s; no instruction and no table of the listing leads there, no play ran it" % dead)
                elif code: put(at, n, CODE_LIKE, "code/not_in_the_listing_bank_%02X" % (cpu(lo) >> 16), "from +%d on %d bytes read as instructions, %d calls into the listing, %d returns; no play ran it, the listing does not have it" % code)
                elif before and before[2] in (READ, UNREAD_INSIDE): put(at, n, GOES_ON, bank, "follows what was %s" % before[4].replace("between bytes that ", "read by ").replace(" reads", ""))
                else: put(at, n, NEVER, bank, "no play read it, no format names it")
    if any(o is None for o in owner): sys.exit("bytes without an entry")
    entries.sort()
    return entries, overlaps, runs


def write(entries, overlaps, runs, path):
    lines = []
    for at, n, kind, name, source in entries:                # neighbours of one kind, name and source share a line
        if lines and lines[-1][0] + lines[-1][1] == at and lines[-1][2:5] == [kind, name, source] and at & 0xFFFF: lines[-1][1] += n; lines[-1][5] += 1
        else: lines.append([at, n, kind, name, source, 1])
    with open(path, "w") as f:
        f.write("# An account of the cartridge's 4,194,304 bytes. Written by tools/find_assets.py: do not edit. Addresses, sizes, kinds and names; no contents.\n"
                "# address, bytes (decimal), kind, name ; where the knowledge comes from. Kinds and numbers: docs/assets.md; formats: docs/formats.md.\n"
                "# Reads of the ROM were noted in %d plays (tools/data_watch.py).\n\n" % len(runs))
        for at, n, kind, name, source, pieces in lines:
            f.write("%06X %7d  %-30s  %s ; %s%s\n" % (cpu(at), n, kind.replace(" ", "_").replace(",", ""), name, source, ", %d pieces" % pieces if pieces > 1 else ""))
        f.write("\n# Stretches that two formats claim; the first named keeps them (reasons: docs/assets.md)\n")
        for at, n, has, wanted in sorted(overlaps): f.write("# overlap %06X %6d  %s %s | %s %s\n" % (cpu(at), n, has[0].replace(" ", "_"), has[1], wanted[0].replace(" ", "_"), wanted[1]))
    return len(lines)


GROUPS = [("code seen running", lambda k: k == CODE_SEEN), ("code inferred", lambda k: k == CODE_INFERRED),
          ("data of a known format", lambda k: k not in (CODE_SEEN, CODE_INFERRED, READ, UNREAD_INSIDE, ZERO, NEVER, ORPHAN, FILLED, CODE_LIKE, GOES_ON, NAMED) and not k.startswith(UNUSED)),
          ("read by a play, format unknown", lambda k: k == READ), ("not read, a few bytes inside such a table", lambda k: k == UNREAD_INSIDE),
          ("zeros, or filled with $FF", lambda k: k in (ZERO, FILLED)), ("never read: pictures of sprites that no table names", lambda k: k == ORPHAN),
          ("never read: looked at, what it is", lambda k: k.startswith(UNUSED)), ("never read: reads as code that the listing does not have", lambda k: k == CODE_LIKE),
          ("never read: a table that an instruction of the listing names", lambda k: k == NAMED),
          ("never read: behind a table that a play read", lambda k: k == GOES_ON), ("never read by anything, unknown", lambda k: k == NEVER)]


def totals(entries):
    kinds = {}
    for _, n, kind, _, _ in entries: kinds[kind] = kinds.get(kind, 0) + n
    out = []
    for name, test in GROUPS:
        out.append((name, sum(n for k, n in kinds.items() if test(k)), sorted(((k, n) for k, n in kinds.items() if test(k)), key=lambda t: -t[1])))
    return out


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--holes", type=int); ap.add_argument("--out", default=os.path.join(game.ROOT, "cfg/assets.txt"), help="the file to write (default cfg/assets.txt)")
    a = ap.parse_args()
    entries, overlaps, runs = account()
    if a.holes:
        merged = []
        for at, n, kind, name, source in entries:
            if kind not in (READ, UNREAD_INSIDE, NEVER, GOES_ON, CODE_LIKE): continue
            if merged and merged[-1][0] + merged[-1][1] == at and merged[-1][2] == (kind == NEVER) and at & 0xFFFF: merged[-1][1] += n
            else: merged.append([at, n, kind == NEVER, source])
        for at, n, never, source in merged:
            if n >= a.holes: print("%06X-%06X %6d  %s  %s  %s" % (cpu(at), cpu(at + n - 1), n, "never read" if never else "read      ", source, take(at, 12).hex()))
        return
    lines = write(entries, overlaps, runs, a.out)
    print("%s: %d lines, %d overlaps, reads from %d plays" % (os.path.relpath(a.out, game.ROOT), lines, len(overlaps), len(runs)))
    for name, n, parts in totals(entries):
        print("%-52s %8d  %6.2f %%" % (name, n, 100.0 * n / SIZE))
        if name.startswith("data") or "looked at" in name:
            for k, m in parts: print("    %-38s %8d" % (k, m))
    print("%-52s %8d" % ("all", sum(n for _, n, _ in totals(entries))))


if __name__ == "__main__":
    main()

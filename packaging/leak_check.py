#!/usr/bin/env python3
"""The leak check: does a finished package hold anything that must not be passed on?

  packaging/leak_check.py [--rom FILE] PACKAGE...      .tar.gz, .zip, or a file as it is
  packaging/leak_check.py --plant PACKAGE [KIND...]    the test of this script: copies of the package with one planted leak each; every one has to be found

For every file inside each package this prints a line for each finding, and ends with status 1 if there is one:
  LIST     a file that a package may not hold (WHAT_A_PACKAGE_MAY_HOLD), an empty file, a link
  ROM      32 bytes in a row that are also in the ROM (rom_check.py: which runs are nobody's data): graphics, samples, songs, maps, lists, code, whatever it is
  GAME     32 bytes in a row of the ROM's contents in another form: the packed tiles unpacked; tiles and sprites with one byte a dot, tile after tile; samples as sound of
           16 bits; colours with 8 bits each (RGB, RGBA, BGRA)
           Both are looked for in the file as it is; with its bytes spread out to 16 or 32 bits, or with the bytes of each word changed over; in everything inside that
           is deflated (zlib, gzip, zip, PNG); and in numbers written as text: rows of numbers, hex digits, hex dumps, base64
  TEXT     a line of the game's texts (12 letters and more; what the Kongs say, names of levels, credits), in letters of 8 or 16 bits, whatever stands between them
  MEDIA    a picture, sound or archive inside a file, by its first bytes and its structure: a package has none
  PRIVATE  a path of this computer or into anybody's home folder, the user's or computer's name, a name or address that git or the system know; an email address (other
           people's licences may name their authors). packaging/public_names.txt: names the user publishes under
and a NOTE, which is no finding, for each program that holds the game's code translated to C (tools/recomp.py): the user has decided that such a program may be packaged.
What it cannot see: data that was encrypted, xored, resampled, written backwards or compressed in a way it does not know, runs shorter than 32 bytes, and what the translated code says.
--plant has two such leaks and says "not found (expected)" for them, so that nobody takes this check for more than it is.

After ../dkc2/packaging/make_packages.py and ../dkc3/tools/package_check.py (same author, MIT), which are after umihara-kawase/packaging; GAME, TEXT, MEDIA and the search in
numbers and packed streams of a package are new here."""
import argparse, base64, functools, gzip, hashlib, io, os, re, socket, struct, subprocess, sys, tarfile, zipfile, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(HERE)
sys.path[:0] = [HERE, os.path.join(TOP, "tools")]
import rom_check
from rom_check import RUN

WHAT_A_PACKAGE_MAY_HOLD = r"(dkc1|dkc1\.exe|README\.txt|licences/[\w.-]+\.txt)"
LETTERS = 12


# ---------------------------------------------------------------- what is looked for
class Game:
    """the ROM, and its contents in other forms"""
    def __init__(self, path):
        import numpy as np
        if os.path.realpath(path) != os.path.realpath(os.path.join(TOP, "baserom/game.sfc")): sys.exit("leak_check: the readers in tools/ read baserom/game.sfc: give that one")
        self.rom = open(path, "rb").read()
        wanted = open(os.path.join(TOP, "baserom/game.sha1")).read().split()[0]
        if hashlib.sha1(self.rom).hexdigest() != wanted: sys.exit("leak_check: %s is not the ROM (SHA-1 %s)" % (path, wanted))
        import unpack, data_sound, data_sprites, data_texts
        from data_rom import cpu, off
        parts, gap = [], b""
        rom = np.frombuffer(self.rom, dtype=np.uint8)
        def dots(raw, planes):                        # tiles of 8 x 8 with 2 or 4 bit planes -> one byte a dot, tile after tile
            size = 8 * planes
            t = np.frombuffer(raw[:len(raw) // size * size], dtype=np.uint8).reshape(-1, size)
            out = np.zeros((len(t), 8, 8), dtype=np.uint8)
            for p in range(planes):
                row = t[:, [16 * (p // 2) + 2 * y + p % 2 for y in range(8)]]
                for x in range(8): out[:, :, x] |= (row >> (7 - x) & 1) << p
            return out.tobytes()
        for a in unpack.packed_blocks(self.rom):
            data = unpack.unpack(self.rom, a)[0]
            parts += [("the tiles packed at $%06X, unpacked" % a, data), ("the tiles packed at $%06X, one byte a dot" % a, dots(data, 4))]
        accounted = [l.split(";")[0].split() for l in open(os.path.join(TOP, "cfg/assets.txt")) if l.strip() and l[0] != "#"]
        for f in accounted:
            at, size, kind = off(int(f[0], 16)), int(f[1]), f[2]
            if "tiles" in kind and "packed" not in kind and "8_bits" not in kind or kind == "sent_with_a_picture_not_shown":
                parts.append(("the tiles at $%s, one byte a dot" % f[0], dots(self.rom[at:at + size], 4)))
            if "letters" in kind: parts.append(("the letters at $%s, one byte a dot" % f[0], dots(self.rom[at:at + size], 2)))
            if "palette" in kind:
                words = [self.rom[k] | self.rom[k + 1] << 8 for k in range(at, at + size - 1, 2)]
                for how, eight in (("v << 3 | v >> 2", lambda v: v << 3 | v >> 2), ("v * 255 / 31", lambda v: v * 255 // 31), ("v << 3", lambda v: v << 3)):
                    rgb = [tuple(eight(c >> 5 * k & 31) for k in range(3)) for c in words]
                    for order, form in (("RGB", lambda c: c), ("BGR", lambda c: c[::-1]), ("RGBA", lambda c: c + (255,)), ("BGRA", lambda c: c[::-1] + (255,))):
                        parts.append(("the colours at $%s as %s (%s)" % (f[0], order, how), bytes(x for c in rgb for x in form(c))))
        seen = set()
        for number in range(data_sprites.FIRST_WITH_TILES, 4 * data_sprites.PICTURE_COUNT, 4):
            p = data_sprites.Picture(number)
            if p.address in seen: continue
            seen.add(p.address)
            parts.append(("the sprite picture at $%06X, one byte a dot" % p.address, dots(self.rom[off(p.tiles_at):off(p.tiles_at) + 32 * (p.tiles + p.second)], 4)))
        for n in range(data_sound.SAMPLE_COUNT):
            sound = data_sound.decode(n)
            parts.append(("sample %d as sound of 16 bits" % n, struct.pack("<%dh" % len(sound), *sound)))
        self.names, at, body = [], 0, bytearray()
        for name, data in parts:
            self.names.append((at, name)); body += data; at = len(body)
        self.other = rom_check.Rom(bytes(body))
        self.plain = rom_check.Rom(self.rom)
        # the texts
        _, _, texts = data_texts.talk()
        lines = {" ".join(t[0]) for t in texts.values()} | {l for t in texts.values() for l in t[0]}
        lines |= {s for v in data_texts.names()[0].values() for _, s in v}
        for a, b in ((data_texts.CREDITS, data_texts.CREDITS_END), (data_texts.FALSE_CREDITS, data_texts.CREDITS), (data_texts.PARADE, data_texts.PARADE_END),
                     (data_texts.OTHER_CREDITS, data_texts.OTHER_CREDITS_END), (data_texts.UNUSED_TALK, data_texts.UNUSED_TALK_END)): lines |= set(data_texts.credits(a, b))
        self.lines = {}
        for l in lines:
            k = only_letters(l.encode("latin-1"))
            if len(k) >= LETTERS and k != b"DONKEYKONGCOUNTRY": self.lines[k] = l     # the game's own name: README and program say which ROM they want
    def where(self, at):
        import bisect
        k = bisect.bisect_right(self.names, (at, "\xff")) - 1
        return "%s, from byte %d" % (self.names[k][1], at - self.names[k][0])


NOT_LETTERS = bytes(i for i in range(256) if not chr(i & 0x7F).isascii() or not chr(i & 0x7F).isalpha())
UPPER = bytes(ord(chr(i & 0x7F).upper()) for i in range(256))          # bit 7 marks the last letter of a line in the ROM
def only_letters(data): return data.translate(UPPER, NOT_LETTERS)


# ---------------------------------------------------------------- the forms a leak may have
NUMBER = re.compile(r"(?:0[xX]|\$)([0-9A-Fa-f]{1,8})\b|\b(\d{1,10})\b")
ROW = re.compile(rb"(?:(?:0[xX]|\$)[0-9A-Fa-f]{1,8}|\b\d{1,10})(?:[uUlL]*[\s,;{}\[\]]+(?:(?:0[xX]|\$)[0-9A-Fa-f]{1,8}|\d{1,10})){15,}")
HEX = re.compile(rb"(?<![0-9A-Fa-f])(?:[0-9A-Fa-f]{2}){32,}(?![0-9A-Fa-f])")
DUMP = re.compile(rb"(?<![0-9A-Fa-f$x])[0-9A-Fa-f]{2}(?:[\s,;|:\-]+(?:[0-9A-Fa-f]{4,8}[:\s|]+)?[0-9A-Fa-f]{2}(?![0-9A-Fa-f])){31,}")
ESCAPES = re.compile(rb"(?:\\x[0-9A-Fa-f]{2}){32,}")
BASE64 = re.compile(rb"[A-Za-z0-9+/_-]{44,}(?:\r?\n[A-Za-z0-9+/_-]+)*")


def numbers_as_bytes(row):
    """the numbers of one row as bytes, as 16-bit words and as 24-bit values, whichever they fit into"""
    values = [int(h, 16) if h else int(d) for h, d in NUMBER.findall(row)]
    for size in 1, 2, 3, 4:
        if all(v < 1 << (8 * size) for v in values):
            yield "numbers as %d byte%s each" % (size, "" if size == 1 else "s"), b"".join(v.to_bytes(size, "little") for v in values)
            if size > 1: yield "numbers as %d bytes each, high byte first" % size, b"".join(v.to_bytes(size, "big") for v in values)
            return


def written_out(data):
    """(how, bytes) for what stands in a file as text"""
    for m in ROW.finditer(data):
        for how, b in numbers_as_bytes(m.group().decode()): yield "at $%X, %s" % (m.start(), how), b
    for m in HEX.finditer(data): yield "at $%X, hex digits" % m.start(), bytes.fromhex(m.group().decode())
    for m in DUMP.finditer(data): yield "at $%X, a hex dump" % m.start(), bytes.fromhex("".join(re.findall(r"(?<![0-9A-Fa-f])[0-9A-Fa-f]{2}(?![0-9A-Fa-f])", m.group().decode())))
    for m in ESCAPES.finditer(data): yield "at $%X, \\x.." % m.start(), bytes.fromhex(m.group().decode().replace("\\x", ""))
    for m in BASE64.finditer(data):
        s = re.sub(rb"\s", b"", m.group()).replace(b"-", b"+").replace(b"_", b"/")
        for skip in range(4):                         # it may begin inside of a word that looks the same
            part = s[skip:]
            yield "at $%X, base64" % (m.start() + skip), base64.b64decode(part[:len(part) // 4 * 4])


def inflate(data, at, form):
    """(what is deflated from there on, was it whole); a piece at a time: most places that look like a beginning are none"""
    z, out = zlib.decompressobj(form), []
    try:
        for k in range(at, len(data), 4096):
            out.append(z.decompress(data[k:k + 4096]))
            if z.eof or sum(map(len, out)) > 32 << 20: break
    except zlib.error: pass                           # broken off or damaged: what came out until then counts all the same
    return b"".join(out), z.eof


def streams(data):
    """(how, bytes) for everything deflated inside a file, 48 bytes and more; what came out of streams that broke off is put together at the end"""
    broken = []
    def one(what, at, form):
        out, whole = inflate(data, at, form)
        if len(out) < 48: return
        if whole: yield "%s at $%X" % (what, at), out
        else: broken.append(out[:1 << 20])
    for m in re.finditer(rb"[\x08\x18\x28\x38\x48\x58\x68\x78](?=([\0-\xff]))", data):
        if (data[m.start()] << 8 | m[1][0]) % 31 == 0 and not m[1][0] & 0x20: yield from one("zlib", m.start(), 15)
    for m in re.finditer(rb"\x1f\x8b\x08", data): yield from one("gzip", m.start(), 31)
    for m in re.finditer(rb"PK\x03\x04", data):
        head = data[m.start():m.start() + 30]
        if len(head) == 30 and struct.unpack("<H", head[8:10])[0] == 8: yield from one("zip", m.start() + 30 + sum(struct.unpack("<HH", head[26:30])), -15)
    if broken: yield BROKEN, b"".join(broken)


def png_dots(data, at):
    """the dots of a PNG with a list of colours or grey steps, tile after tile; None if it is another one"""
    try:
        w, h, depth, kind = struct.unpack(">IIBB", data[at + 16:at + 26])
        if depth != 8 or kind not in (0, 3) or w % 8 or h % 8 or not 0 < w * h < 64 << 20: return None
        body, k = b"", at + 8
        while True:
            n, tag = struct.unpack(">I4s", data[k:k + 8])
            if tag == b"IDAT": body += data[k + 8:k + 8 + n]
            if tag == b"IEND": break
            k += 12 + n
        raw = zlib.decompress(body)
    except (struct.error, zlib.error): return None
    rows, before = [], bytes(w)
    for y in range(h):
        f, line = raw[y * (w + 1)], bytearray(raw[y * (w + 1) + 1:(y + 1) * (w + 1)])
        for x in range(len(line)):
            a, b, c = line[x - 1] if x else 0, before[x], before[x - 1] if x else 0
            if f == 1: line[x] = line[x] + a & 255
            elif f == 2: line[x] = line[x] + b & 255
            elif f == 3: line[x] = line[x] + (a + b) // 2 & 255
            elif f == 4: p = a + b - c; line[x] = line[x] + min((a, b, c), key=lambda v: abs(p - v)) & 255
        rows.append(bytes(line)); before = rows[-1]
    return bytes(v & 15 for ty in range(0, h, 8) for tx in range(0, w, 8) for y in range(8) for v in rows[ty + y][tx:tx + 8])


BROKEN = "streams that broke off"
# the program itself has the words at the head of a state and of contents.txt, not what follows them in a file
MEDIA = [("a PNG picture", rb"\x89PNG\r\n\x1a\n....IHDR"), ("a WAV sound", rb"RIFF....WAV[E]fmt "), ("a BMP picture", rb"BM....\0\0\0\0....[\x0c\x28\x6c\x7c]\0\0\0"), ("a GIF picture", rb"GIF8[79]a"),
         ("a JPEG picture", rb"\xff\xd8\xff[\xe0\xe1\xdb]..(?:JFIF|Exif)"), ("an Ogg file", rb"OggS\0[\0-\x07]"), ("a FLAC sound", rb"fLaC\0\0\0\x22"), ("an SPC sound", rb"SNES-SPC70[0] Sound"),
         ("a zip archive", rb"PK\x03\x04..[\0-\x0f]\0(?:\0\0|\x08\0)"), ("a 7z archive", rb"7z\xbc\xaf\x27\x1c"), ("a saved state", rb"DKC1 state\r\n[\x01-\x40]\0\0\0"), ("a list of asset files", rb"dkc1 assets 2\n#")]
MEDIA = [(n, re.compile(p, re.S)) for n, p in MEDIA]


def look(game, name, data, tell, depth=0):
    """all of ROM, GAME, TEXT, MEDIA in one file"""
    def runs(how, body, spread=False):
        if len(body) < RUN: return
        for a, b, n in game.plain.find(body, spread=spread)[:8]: tell("ROM", "%s%s: %d bytes at $%X are ROM offset $%X" % (name, how, n, a, b))
        for a, b, n in game.other.find(body, spread=spread)[:8]: tell("GAME", "%s%s: %d bytes at $%X are %s" % (name, how, n, a, game.where(b)))
    for how, view in rom_check.views(data): runs(how, view, bool(how))
    turned = bytearray(data[:len(data) // 2 * 2])
    turned[0::2], turned[1::2] = turned[1::2], turned[0::2]
    runs(" (the bytes of each word changed over)", bytes(turned))
    for how, body in written_out(data): runs(" (%s)" % how, body)
    wide = [data[k::2] for k in (0, 1)]
    for how, body in [("", data)] + [(" (16 bits a letter)", w) for w in wide]:
        letters = only_letters(body)
        for k, line in game.lines.items():
            if k in letters: tell("TEXT", "%s%s: a line of the game's texts, %d letters: %s..." % (name, how, len(k), line[:4]))
    for what, pattern in MEDIA:
        for m in list(pattern.finditer(data))[:8]:
            tell("MEDIA", "%s: %s at $%X" % (name, what, m.start()))
            if what == "a PNG picture":
                dots = png_dots(data, m.start())
                if dots: runs(" (the dots of the PNG at $%X, tile after tile)" % m.start(), dots)
    if depth < 3:
        for how, body in streams(data):
            if how == BROKEN: runs(" (%s)" % how, body)
            else: look(game, "%s > %s" % (name, how), body, tell, depth + 1)


# ---------------------------------------------------------------- this computer, this person
def private_words():
    user = os.environ.get("USER") or os.path.basename(os.path.expanduser("~"))
    words = {os.path.expanduser("~"), TOP, socket.gethostname(), "home/" + user, "Users/" + user, "Users\\" + user}
    for scope in "--local", "--global", "--system":
        for key in "user.name", "user.email":
            value = subprocess.run(["git", "config", scope, key], cwd=TOP, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True).stdout.strip()
            words |= {value, value.split("@")[0]} if "@" in value else {value}
    try:
        import pwd
        words.add(pwd.getpwnam(user).pw_gecos.split(",")[0])
    except (ImportError, KeyError): pass
    public = os.path.join(HERE, "public_names.txt")
    words -= set(open(public).read().split()) if os.path.exists(public) else set()
    return {w for w in words if len(w) > 3}           # a name of three letters is part of too many words: it is looked for as home/<name>


PATHS = re.compile(rb"(?:/home/|/Users/|[A-Za-z]:\\Users\\|/mnt/[a-z]/)[A-Za-z0-9_.-]+")           # somebody's folder, whoever it is
WIDE = re.compile(rb"(?:[\x20-\x7e]\x00){6,}")
EMAIL = re.compile(rb"[A-Za-z0-9][A-Za-z0-9._%+-]*@[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}(?![A-Za-z0-9])")


def private(name, data, words, tell):
    low = data.lower()
    for word in sorted(words):
        if any(form.lower() in low for form in (word.encode(), word.encode("utf-16-le"))): tell("PRIVATE", "%s mentions this computer or its user (%d letters, %s...)" % (name, len(word), word[:2]))
    wide = b"\n".join(w.replace(b"\0", b"") for w in WIDE.findall(data))      # text as Windows keeps it, 16 bits a letter
    found = PATHS.search(data) or PATHS.search(wide)
    if found: tell("PRIVATE", "%s: a path of somebody's computer: %s" % (name, found.group().decode(errors="replace")))
    if not name.startswith("licences/"):
        found = EMAIL.search(data) or EMAIL.search(wide)
        if found: tell("PRIVATE", "%s: an email address: %s" % (name, found.group().decode(errors="replace")))


# ---------------------------------------------------------------- packages
def contents(path):
    """name inside, without the top folder -> bytes; None for a link or a device"""
    out = {}
    if path.endswith(".zip"):
        with zipfile.ZipFile(path) as z:
            for n in z.namelist():
                if not n.endswith("/"): out[n.split("/", 1)[-1]] = z.read(n)
    elif path.endswith((".tar.gz", ".tgz")):
        with tarfile.open(path) as t:
            for m in t:
                if not m.isdir(): out[m.name.split("/", 1)[-1]] = t.extractfile(m).read() if m.isfile() else None
    else: out[os.path.basename(path)] = open(path, "rb").read()
    return out


@functools.lru_cache
def beginnings():
    """the list of addresses where the pieces of the translated code begin, as it stands in every program that holds them; None if nothing was translated here"""
    try: text = open(os.path.join(TOP, "build/pc/gen/game_table.c")).read()
    except OSError: return None
    row = re.search(r"chunk_start\[\d+\] = \{([^}]*)\}", text)
    return b"".join(int(v, 0).to_bytes(4, "little") for v in row[1].split(",") if v.strip())


def check_files(game, files, listed=True, words=None, tell=print):
    """-> the findings [(kind, text)]"""
    found, words = [], private_words() if words is None else words
    def add(kind, text): found.append((kind, text)); tell("%-8s %s" % (kind, text))
    for name, data in sorted(files.items()):
        if listed and not re.fullmatch(WHAT_A_PACKAGE_MAY_HOLD, name): add("LIST", "%s does not belong into a package" % name)
        if data is None: add("LIST", "%s is a link or no file" % name); continue
        if not data.strip(): add("LIST", "%s is empty" % name); continue
        private(name, data, words, add)
        look(game, name, data, add)
        if beginnings() and beginnings()[:64] in data:
            tell("NOTE     %s holds the game's code translated to C and compiled (%d pieces): decided by the user (docs/packages.md); no check of bytes sees what it says" % (name, len(beginnings()) // 4))
    return found


# ---------------------------------------------------------------- the test of this script
def plants(game, files):
    """{kind: (what, file, its new contents, the finding that is expected or None)}; places are chosen in the ROM by the catalogue"""
    import data_rom, data_sound, data_sprites, data_texts, unpack
    rom, off = game.rom, data_rom.off
    program = next(n for n in files if n.startswith("dkc1"))
    exe, readme = files[program], files["README.txt"]
    rows = [l.split(";")[0].split() for l in open(os.path.join(TOP, "cfg/assets.txt")) if l.strip() and l[0] != "#"]
    def bytes_of(kind, n, skip=0):
        """n bytes of the first stretch of a kind whose runs are not trivial"""
        for f in rows:
            at, size = off(int(f[0], 16)) + skip, int(f[1]) - skip
            if f[2] == kind and size >= n + 32:
                for k in range(at, at + size - n - 32, 7):
                    if not any(rom_check.trivial(rom[j:j + 32]) for j in range(k, k + n - 31)): return rom[k:k + n]
        raise SystemExit("no such kind: " + kind)
    middle = len(exe) // 2
    def into(b):
        """2 MiB out of the program's middle with b in it: look() asks nowhere where in a file something stands, and the rest of the program is read whole in "clean", in every
        real check and in `make_packages.py --plant leak`. With the whole program each of 25 plants took half a minute"""
        return exe[max(0, middle - (1 << 20)):middle] + b + exe[middle:middle + (1 << 20)]
    def spread(b, step): return b"".join(bytes([v]) + bytes(step - 1) for v in b)
    tiles, song, level = bytes_of("sprite_picture", 40, 200), bytes_of("song", 40, 64), bytes_of("list_of_objects", 40)
    picture = next(p for p in (data_sprites.Picture(n) for n in range(0x400, 0x2000, 4)) if p.tiles >= 12)
    dots = bytes(v for k in range(p_tiles(picture)) for v in data_rom.tile4(rom, off(picture.tiles_at) + 32 * k))
    side = 32
    dots_in_rows = bytes(dots[64 * (y // 8 * (side // 8) + x // 8) + y % 8 * 8 + x % 8] for y in range(len(dots) // 64 // (side // 8) * 8) for x in range(side))
    def chunk(t, b): return struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
    high = len(dots_in_rows) // side
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", side, high, 8, 3, 0, 0, 0)) + chunk(b"PLTE", bytes(48)) + chunk(b"IDAT", zlib.compress(b"".join(b"\0" + dots_in_rows[y * side:(y + 1) * side] for y in range(high)))) + chunk(b"IEND", b"")
    sound = data_sound.decode(7)
    pcm = struct.pack("<%dh" % len(sound), *sound)
    wav = b"RIFF" + struct.pack("<I", 36 + len(pcm)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 1, 32000, 64000, 2, 16) + b"data" + struct.pack("<I", len(pcm)) + pcm
    talk = max((t[0] for t in data_texts.talk()[2].values()), key=lambda t: len(" ".join(t)))
    level_name = max((s for _, s in data_texts.names()[0][0]), key=len)
    colours = next(f for f in rows if f[2] == "palette" and int(f[1]) >= 64)
    c = [rom[off(int(colours[0], 16)) + k] | rom[off(int(colours[0], 16)) + k + 1] << 8 for k in range(0, 64, 2)]
    rgba = b"".join(bytes((v >> 5 * k & 31) << 3 | (v >> 5 * k & 31) >> 2 for k in range(3)) + b"\xff" for v in c)
    unpacked = unpack.unpack(rom, unpack.packed_blocks(rom)[0])[0]
    at = next(k for k in range(0, len(unpacked), 7) if not rom_check.trivial(unpacked[k:k + 32]) and rom.find(unpacked[k:k + 32]) < 0)
    folder = os.path.expanduser("~")
    user = os.path.basename(folder)
    git = sorted(w for w in private_words() if "@" in w)
    big = off(data_sound.sample(3)[0])
    table = [f for f in rows if f[2] == "table" and int(f[1]) >= 80][0]
    numbers = rom[off(int(table[0], 16)):off(int(table[0], 16)) + 80]
    out = {
        "clean": ("the package as it is", {}, None),
        "rom-file": ("the ROM as a file", {"dkc1.sfc": rom}, "LIST"),
        "rom-in-program": ("the whole ROM inside the program", {program: into(rom)}, "ROM"),
        "sprite": ("40 bytes of a sprite's picture in the program", {program: into(tiles)}, "ROM"),
        "sample": ("40 bytes of a sample as the sound chip takes it, in the program", {program: into(rom[big + 90:big + 130])}, "ROM"),
        "song": ("40 bytes of a song in the program", {program: into(song)}, "ROM"),
        "level": ("40 bytes of a level's list of objects in the program", {program: into(level)}, "ROM"),
        "map": ("40 bytes of a level's map in the program", {program: into(bytes_of("map_of_blocks", 40, 3000))}, "ROM"),
        "code": ("40 bytes of the original's code in the program", {program: into(bytes_of("code_seen_running", 40))}, "ROM"),
        "table-32-bits": ("a table of the ROM as numbers of 32 bits", {program: into(spread(level, 4))}, "ROM"),
        "words-turned": ("40 bytes with the bytes of each word changed over", {program: into(bytes(level[k ^ 1] for k in range(40)))}, "ROM"),
        "unpacked-tiles": ("48 bytes of a packed block, unpacked", {program: into(unpacked[at:at + 48])}, "GAME"),
        "dots": ("a sprite's tiles with one byte a dot", {program: into(dots)}, "GAME"),
        "png": ("a sprite's tiles as a PNG inside the program", {program: into(png)}, "GAME"),
        "wav": ("a sample as a WAV inside the program", {program: into(wav)}, "MEDIA"),
        "pcm": ("a sample as sound of 16 bits without a head", {program: into(pcm)}, "GAME"),
        "colours": ("32 colours of a palette as RGBA", {program: into(rgba)}, "GAME"),
        "zlib": ("60 bytes of a song, deflated", {program: into(zlib.compress(bytes_of("song", 60, 64), 9))}, "ROM"),
        "gzip": ("80 bytes of a level's map, gzipped", {program: into(gzip.compress(bytes_of("map_of_blocks", 40, 3000) * 2, 9))}, "ROM"),
        "hex": ("40 bytes of the ROM as hex digits in the README", {"README.txt": readme + b"\n" + level.hex().encode() + b"\n"}, "ROM"),
        "base64": ("48 bytes of the ROM in base64 in the README", {"README.txt": readme + b"\n" + base64.b64encode(level + song[:8]) + b"\n"}, "ROM"),
        "numbers": ("a table of the ROM as a row of numbers in the README", {"README.txt": readme + b"\n" + ", ".join("0x%02X" % v for v in numbers).encode() + b"\n"}, "ROM"),
        "words-as-numbers": ("a table of the ROM as a row of decimal words in the README", {"README.txt": readme + b"\n" + ", ".join(str(numbers[k] | numbers[k + 1] << 8) for k in range(0, 80, 2)).encode() + b"\n"}, "ROM"),
        "text": ("what a Kong says, in the README, broken into other lines", {"README.txt": readme + "\n".join(" ".join(talk).split(" ")).encode()}, "TEXT"),
        "text-16-bits": ("the longest name of a level in the program, 16 bits a letter", {program: into(level_name.title().encode("utf-16-le"))}, "TEXT"),
        "home-path": ("this computer's home path in the program", {program: into((folder + "/x.c").encode())}, "PRIVATE"),
        "project-path": ("the project's path in the program", {program: into((TOP + "/pc/src/main.c").encode())}, "PRIVATE"),
        "windows-path": ("a path into the user's folder on Windows, 16 bits a letter", {program: into(("C:\\Users\\%s\\x" % user).encode("utf-16-le"))}, "PRIVATE"),
        "host": ("this computer's name in the README", {"README.txt": readme + socket.gethostname().encode()}, "PRIVATE"),
        "email": ("an email address in the README", {"README.txt": readme + b"Questions to someone" + b"@" + b"example.org\n"}, "PRIVATE"),
        "foreign-file": ("a file that is not on the list", {"notes/todo.txt": b"remember the milk\n"}, "LIST"),
        "asset-folder": ("one asset file beside the program", {"assets/sound/driver.bin": bytes(100) + b"x"}, "LIST"),
        "state": ("a saved state beside the program", {"states/quick.state": b"DKC1 state\r\n" + bytes(40)}, "LIST"),
        "empty": ("an empty licence", {"licences/SDL2.txt": b""}, "LIST"),
        "short-run": ("31 bytes of the ROM (one fewer than a run)", {"README.txt": readme + b"\n" + tiles[:31] + b"\n"}, "not found"),
        "xored": ("4 KiB of the ROM, each byte xored with $5A", {program: into(bytes(v ^ 0x5A for v in rom[0x200000:0x201000]))}, "not found"),
    }
    if git: out["git-address"] = ("the address git knows, in a licence", {"licences/own.txt": b"by " + git[0].encode()}, "PRIVATE")
    return out


def p_tiles(p): return (p.tiles // 4) * 4


def plant(game, path, kinds):
    files, words = contents(path), private_words()
    cases = plants(game, files)
    unknown = set(kinds) - set(cases)
    if unknown: sys.exit("no such plant: %s; there are %s" % (" ".join(sorted(unknown)), " ".join(cases)))
    good = 0
    clean = {}                                        # the findings of a file that was not touched need not be looked for again
    for kind, (what, change, expected) in cases.items():
        if kinds and kind not in kinds: continue
        said = check_files(game, files if kind == "clean" else change, words=words, tell=lambda t: None)
        got = {k for k, _ in said}
        right = expected in got if expected not in (None, "not found") else not got
        good += right
        verdict = "not found (expected: what this check cannot see)" if expected == "not found" and right else "nothing found" if not got else "found: " + ", ".join(sorted(got))
        print("%-8s %-18s %s: %s" % ("ok" if right else "WRONG", kind, what, verdict), flush=True)
        for k, text in said[:1]: print("             " + re.sub(r"(/home/|Users.)[A-Za-z0-9_.-]+", r"\1<cut>", "%s %s" % (k, text))[:170])
    total = len([k for k in cases if not kinds or k in kinds])
    print("leak_check --plant: %s: %d of %d as they should be" % ("PASS" if good == total else "FAIL", good, total))
    return good == total


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--rom", default=os.path.join(TOP, "baserom/game.sfc")); ap.add_argument("--plant", action="store_true")
    ap.add_argument("package"); ap.add_argument("more", nargs="*")
    a = ap.parse_args()
    if not os.path.exists(a.rom): sys.exit("leak_check: no ROM at %s, so it cannot be checked that the packages hold nothing of it" % a.rom)
    game = Game(a.rom)
    if a.plant: sys.exit(not plant(game, a.package, a.more))
    bad = 0
    for path in [a.package] + a.more:
        files = contents(path)
        found = check_files(game, files, listed=path.endswith((".zip", ".tar.gz", ".tgz")))
        bad += len(found)
        print("%s: %d files, %d bytes inside, %d findings" % (os.path.basename(path), len(files), sum(len(d or b"") for d in files.values()), len(found)))
    print("leak_check: %s" % ("FAIL: %d findings" % bad if bad else "PASS: nothing of the game's data and nothing private found in %d packages" % (1 + len(a.more))))
    sys.exit(bad != 0)


if __name__ == "__main__":
    main()

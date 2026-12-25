#!/usr/bin/env python3
"""Drives the window program without a display: first start, menu, settings, battery memory, saved states, rewind, pads, sound, pace.
After umihara-kawase/tools/check_frontend.py (same author).

  tools/check_window.py [--program build/frontend/dkc1] [--rom baserom/game.sfc] [--out FOLDER] [--jobs 2] [name...]
  tools/check_window.py --list

Each test is a scripted player (DKC1_ACTIONS, see pc/src/sdl_main.c) in a folder of its own; what the program says it does (DKC1_LOG,
DKC1_TRACE) is checked, and pictures of all pages are left in --out/shots for looking at. Never opens a window: SDL's offscreen and dummy
drivers. "pace" and "sound" measure time and want a machine that is not overloaded. Exit status 1 if anything fails."""
import argparse, os, random, re, shutil, struct, subprocess, sys, tempfile, time, zlib
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ap = argparse.ArgumentParser()
ap.add_argument("--program", default=os.path.join(HERE, "build/frontend/dkc1"))
ap.add_argument("--rom", default=os.path.join(HERE, "baserom/game.sfc"))
ap.add_argument("--headless", help="normally dkc1_headless beside the program")
ap.add_argument("--out", help="normally check_window beside the program")
ap.add_argument("--jobs", type=int, default=2)
ap.add_argument("--list", action="store_true")
ap.add_argument("--short", action="store_true", help="a few minutes, for `make test`: the tests of SHORT with smaller amounts, then tools/check_video.py with title and one level. Nothing that measures time: that needs a quiet computer")
ap.add_argument("--native", action="store_true", help="every start with --enhanced and NATIVE=1: the readable C in place of the translated code (docs/PORT.md)")
ap.add_argument("--recordings", default="cranky,candy,funky,world,bonus,pause,gameover,goal224", help="for states_recordings and rewind_recordings: names in build/lockstep, without _1.replay")
ap.add_argument("--moments", type=int, default=4, help="states_recordings: so many states in each recording")
ap.add_argument("names", nargs="*")
args = ap.parse_args()
PROGRAM, ROM = os.path.abspath(args.program), os.path.abspath(args.rom)
HEADLESS = os.path.abspath(args.headless or os.path.join(os.path.dirname(PROGRAM), "dkc1_headless"))
OUT = os.path.abspath(args.out or os.path.join(os.path.dirname(PROGRAM), "check_window"))
SHOTS = os.path.join(OUT, "shots")
HIRES = 420          # ticks until "Nintendo presents" stands (512 pixels wide; the game waits each frame from 371 to 505, then loads until 689)
TITLE = 760          # ticks until the scene with the gramophone runs: a quiet picture, and the game waits for each frame
LEVEL = 2000         # with DKC1_RANDOM and DKC1_LEVEL: ticks until the level runs (seen: logic frames 1856 and 1883)


class Failed(Exception): pass


def need(condition, text):
    if not condition: raise Failed(text)


class Script:
    """Builds DKC1_ACTIONS; at(n) moves on by n ticks."""
    def __init__(self, start=10): self.t, self.actions = start, []
    def at(self, ticks): self.t += ticks; return self
    def do(self, *actions, gap=5):
        for a in actions: self.actions.append("%d:%s" % (self.t, a)); self.t += gap
        return self
    def key(self, *names, gap=5): return self.do(*["key=" + n for n in names], gap=gap)
    def button(self, *names, gap=8): return self.do(*["button=" + n for n in names], gap=gap)
    def __str__(self): return ",".join(self.actions)


def run(folder, script, *extra, env=(), program=PROGRAM, real_time=False, forced=True, timeout=300, code=0, kill_after=None):
    e = {k: v for k, v in os.environ.items() if not k.startswith("DKC1_")}
    e.update(SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", SDL_RENDER_DRIVER="software", DKC1_LOG="1", DKC1_NO_DIALOG="1", DKC1_ACTIONS=str(script))
    if not real_time: e["DKC1_FAST"] = "1"
    e.update({k: str(v) for k, v in dict(env).items()})
    if args.native: e.setdefault("NATIVE", "1"); extra = ("--enhanced",) + tuple(x for x in extra if x != "--enhanced")
    command = [program] + (["--folder", folder] if forced else []) + list(extra)
    if kill_after: command = ["timeout", "-s", "KILL", str(kill_after)] + command
    with tempfile.TemporaryFile(dir=OUT) as out:
        try: status = subprocess.run(command, stdout=out, stderr=subprocess.STDOUT, timeout=timeout, env=e, cwd=OUT).returncode
        except subprocess.TimeoutExpired: status = None
        out.seek(0)
        text = out.read().decode("utf-8", "replace")
    with open(os.path.join(OUT, "logs", os.path.basename(folder.rstrip("/")) + ".txt"), "a") as f: f.write(text + "-" * 40 + "\n")
    need(status is not None, "hangs:\n" + text[-1500:])
    need(kill_after or code is None or status == code, "exit status %d\n%s" % (status, text[-1500:]))
    need("script:" not in text, "the script went wrong:\n" + text[-1500:])
    need("Sanitizer" not in text and "runtime error" not in text, "a sanitizer complains:\n" + text[-3000:])
    return text


def fresh(name, rom=True):
    folder = os.path.join(OUT, "players", name)
    if os.path.isdir(folder): os.chmod(folder, 0o755); shutil.rmtree(folder)
    os.makedirs(folder)
    if rom: shutil.copy(ROM, folder + "/dkc1.sfc")
    return folder


def png(path):
    data = open(path, "rb").read()
    need(data[:8] == b"\x89PNG\r\n\x1a\n", path + " is no PNG")
    at, body = 8, b""
    while at < len(data):
        n, kind = struct.unpack(">I4s", data[at:at + 8])
        chunk = data[at + 8:at + 8 + n]
        need(struct.unpack(">I", data[at + 8 + n:at + 12 + n])[0] == zlib.crc32(kind + chunk), "bad checksum in " + path)
        if kind == b"IHDR": w, h = struct.unpack(">II", chunk[:8])
        if kind == b"IDAT": body += chunk
        at += 12 + n
    raw = zlib.decompress(body)
    need(len(raw) == h * (1 + w * 3), "wrong length in " + path)
    return w, h, [raw[y * (1 + w * 3) + 1:(y + 1) * (1 + w * 3)] for y in range(h)]


def colours(picture): return len({row[i:i + 3] for row in picture[2] for i in range(0, len(row), 3)})
def memory(text): return [(m[0], int(m[1])) for m in re.findall(r"memory: (\w+), frame (\d+)", text)]
def ini(folder): return open(os.path.join(folder, "dkc1.ini"), encoding="utf-8").read()
def setting(folder, name): m = re.search(r"^%s = ([^#\n]*)" % name, ini(folder), re.M); return m and m[1].strip()
def data(path): return open(path, "rb").read() if os.path.exists(path) else None
def checks(text): return [(int(a), b, c) for a, b, c in re.findall(r"^CHECK (\d+) (\w+) level (\d+)", text, re.M)]
def pictures(text): return [(int(a), int(w), c) for a, w, c in re.findall(r"^PICTURE (\d+) (\d+) (\w+)", text, re.M)]


# ---- first start -----------------------------------------------------------------------------------------------------

def first_start():
    """nothing there: wrong files are explained, then the right one starts the game; the second start does not ask"""
    folder, files = fresh("first", rom=False), fresh("first_files", rom=False)
    def file(name, content):
        open(os.path.join(files, name), "wb").write(content)
        return os.path.join(files, name)
    rom = open(ROM, "rb").read()
    other = bytearray(rom); other[0xFFDB] = 0
    bad = {file("notes.txt", b"hello"): "is not the ROM: it has 5 bytes", file("rom.zip", b"PK\3\4" + bytes(100)): "unpack",
           file("empty.sfc", b""): "0 bytes", file("other.sfc", bytes(0x400000)): "another game", file("edition.sfc", other): "version 1.0",
           file("changed.sfc", rom[:0x9000] + bytes([rom[0x9000] ^ 255]) + rom[0x9001:]): "were changed",
           os.path.join(files, "missing.sfc"): "cannot be read", files: "cannot be read"}
    s = Script().do("shot=%s/start.png" % SHOTS)
    for b in bad: s.do("drop=" + b)
    s.do("shot=%s/start_trouble.png" % SHOTS, "size=400x300").at(3).do("shot=%s/start_trouble_small.png" % SHOTS, "drop=" + ROM).at(200).do("memory", "quit")
    text = run(folder, s)
    troubles = re.findall(r"trouble: (.*)", text)
    need(len(troubles) == len(bad), "expected %d explanations, got %s" % (len(bad), troubles))
    for t, wanted in zip(troubles, bad.values()): need(wanted in t, "%s: %s" % (wanted, t))
    need(memory(text) and memory(text)[0][1] > 50, "the game did not start")
    need(data(folder + "/dkc1.sfc") == rom, "no copy of the ROM was kept")
    text = run(folder, Script(200).do("memory", "quit"))
    need("start screen" not in text and "trouble" not in text and memory(text)[0][1] > 50, "the second start was not silent")
    open(folder + "/dkc1.sfc", "r+b").write(b"rubbish")
    text = run(folder, Script().key("Escape").at(300))
    need("is damaged" in text and not memory(text), "a damaged copy: " + text[-300:])


def first_start_quit():
    """the player gives up: Esc, the Quit button with a pad and with the mouse; no file dialog: said so"""
    folder = fresh("quit", rom=False)
    run(folder, Script().key("Escape").at(500))
    run(folder, Script().do("pad+").at(10).button("dpright", "a").at(500))
    run(folder, Script().do("size=896x672").at(3).do("click=578x432").at(500))
    text = run(folder, Script().key("Return").at(5).do("shot=%s/start_no_dialog.png" % SHOTS).key("Escape").at(500))
    need(not os.path.exists(folder + "/dkc1.sfc"), "a ROM from nowhere")


def rom_beside_program():
    """program and ROM alone in a folder with a foreign name; the copier's 512 bytes; the path as argument; the system's usual folder"""
    folder, home = fresh("dö nkey 海", rom=False), fresh("home", rom=False)
    program = shutil.copy(PROGRAM, folder)
    open(folder + "/a wrong game.sfc", "wb").write(bytes(0x400000))
    open(folder + "/Dönkey 海.SMC", "wb").write(b"\xAA" * 512 + open(ROM, "rb").read())
    s, env = Script(200).do("memory", "quit"), {"HOME": home, "XDG_DATA_HOME": home + "/data"}
    text = run(folder, s, program=program, forced=False, env=env)
    need("start screen" not in text and memory(text), "the ROM beside the program was not used")
    need(data(home + "/data/dkc1/dkc1.sfc") == open(ROM, "rb").read() and os.path.exists(home + "/data/dkc1/dkc1.ini"), "the player's files are not in the usual folder")
    need(sorted(os.listdir(folder)) == sorted(["dkc1", "a wrong game.sfc", "Dönkey 海.SMC"]), "something was written beside the program")
    for i, rom in enumerate((ROM, folder + "/Dönkey 海.SMC")): need(memory(run(fresh("argument%d" % i, rom=False), s, rom)), "the path as argument: " + rom)
    text = run(fresh("argument_bad", rom=False), Script().key("Escape").at(300), folder + "/a wrong game.sfc")
    need("another game" in text, "a wrong ROM as argument is not explained")


def not_writable():
    """the player's folder cannot be written: said so, and the game runs all the same"""
    folder = fresh("closed", rom=False)
    os.chmod(folder, 0o555)
    try: text = run(folder, Script().do("drop=" + ROM).at(200).key("F5").at(5).do("memory", "quit"))
    finally: os.chmod(folder, 0o755)
    need("not writable" in text and "Not saved" in text and memory(text), "a closed folder is not reported: " + text[-600:])


# ---- the settings ----------------------------------------------------------------------------------------------------

def ini_by_hand():
    """comments, unknown names and order stay; bad values are reported and ignored; rubbish is put aside"""
    folder = fresh("ini")
    before = ("\ufeff; my file\r\n[video]\r\nscaling = SMOOTH   # mine\r\nfuture_thing = 12 parsecs\r\nvolume = 900\r\ndead_zone = big\r\n"
              "key_b = Space, Comma, Blorb\r\nkey_l =\r\nthis is no setting\r\n" + "x" * 3000 + "\r\n")
    open(folder + "/dkc1.ini", "w", encoding="utf-8", newline="").write(before)
    text = run(folder, Script(60).do("size=640x480").at(5).do("quit"))
    after = ini(folder)
    for line in ("; my file", "[video]", "future_thing = 12 parsecs", "this is no setting", "x" * 3000): need(line in after, "lost: " + line[:40])
    need(re.search(r"scaling = smooth +# mine", after), "scaling or its comment")
    need(setting(folder, "volume") == "100" and setting(folder, "dead_zone") == "35", "bad numbers did not go back to normal")
    need(setting(folder, "key_b") == "Space, Comma" and setting(folder, "key_l") == "none", "keys: %s / %s" % (setting(folder, "key_b"), setting(folder, "key_l")))
    need("line 5" in text and "volume cannot be" in text and "Blorb" in text, "the bad values are not reported")
    run(folder, Script(60).do("size=700x500").at(5).do("quit"))
    need(re.sub(r"window_\w+ = .*", "", ini(folder)) == re.sub(r"window_\w+ = .*", "", after), "writing twice changes the file")
    folder, rubbish = fresh("ini_damaged"), bytes(range(256)) * 40
    open(folder + "/dkc1.ini", "wb").write(rubbish)
    text = run(folder, Script(60).do("quit"))
    need("damaged" in text and data(folder + "/dkc1.ini.damaged") == rubbish and setting(folder, "scaling") == "sharp", "a file of rubbish")
    folder = fresh("ini_folder")
    os.mkdir(folder + "/dkc1.ini")
    need(memory(run(folder, Script(60).do("size=640x480").at(5).do("memory", "quit"))), "dkc1.ini is a folder")


# every setting of the menu: page (its place in the main menu), row, what turning it once to the right gives
SETTINGS = {"fullscreen": ("Video", 3, 0, "on"), "scaling": ("Video", 3, 2, "integer"), "pixel_aspect": ("Video", 3, 3, "square"), "vsync": ("Video", 3, 4, "on"),
            "volume": ("Sound", 4, 0, "95"), "sound_buffer": ("Sound", 4, 1, "safe"), "swap_controllers": ("Controls", 5, 2, "on"),
            "stick": ("Controls", 5, -3, "off"), "dead_zone": ("Controls", 5, -2, "40"), "rewind": ("Game", 6, 0, "off"), "pause_unfocused": ("Game", 6, 1, "off")}

def settings_restart():
    """each setting: changed in the menu, in the file, still there and shown after a restart; and what the menu offers is what this test knows"""
    known = set(re.findall(r'^    \{ "(\w+)", &settings', open(os.path.join(HERE, "pc/src/settings.c")).read(), re.M)) - {"window_width", "window_height"}
    need(known == set(SETTINGS), "settings without a test: %s" % (known ^ set(SETTINGS)))
    def one(name):
        page, place, row, value = SETTINGS[name]
        folder = fresh("set_" + name)
        def go(s):
            s.key("Escape").key(*["Down"] * place).key("Return").key(*(["Down"] * row if row >= 0 else ["Up"] * -row))
            return s
        first = setting(folder, name) if os.path.exists(folder + "/dkc1.ini") else None
        text = run(folder, go(Script(TITLE)).key("Right" if name != "volume" else "Left").key("Escape", "Escape").at(5).do("quit"))
        need(setting(folder, name) == value, "%s is %s, not %s\n%s" % (name, setting(folder, name), value, text[-900:]))
        title = re.findall(r"menu: %s / (.*)" % page, text)[-1]
        text = run(folder, go(Script(TITLE)).at(5).do("shot=%s/set_%s.png" % (SHOTS, name)).key("Escape", "Escape").at(5).do("memory", "quit"))
        need(setting(folder, name) == value and memory(text), "%s after the restart: %s" % (name, setting(folder, name)))
        need("%s / %s" % (page, title) in text, "the menu went elsewhere: " + title)
    with ThreadPoolExecutor(args.jobs) as pool: list(pool.map(one, SETTINGS))
    return "%d settings" % len(SETTINGS)


# ---- menu ------------------------------------------------------------------------------------------------------------

PAGES = ["save", "load", "video", "sound", "controls", "game", "files", "help"]

def tour(name, size, extra=()):
    folder = fresh("tour_" + name)
    s = Script(TITLE)
    if size: s.do("size=" + size).at(5)
    s.key("F5").at(300 if not size else 5).do("shot=%s/%s_playing.png" % (SHOTS, name)).key("Escape").do("shot=%s/%s_main.png" % (SHOTS, name))
    for p in PAGES:
        s.key("Down", "Return").at(3).do("shot=%s/%s_%s.png" % (SHOTS, name, p))
        if p in ("controls", "help"): s.key(*["PageDown"] * 6).do("shot=%s/%s_%s_end.png" % (SHOTS, name, p))
        if p == "files": s.key("Down", "Return").at(3).do("shot=%s/%s_about.png" % (SHOTS, name)).key("Escape")
        s.key("Escape")
    s.key("Down", "Return").at(3).do("shot=%s/%s_ask.png" % (SHOTS, name)).key("Escape", "Escape").at(5).do("memory", "quit")
    text = run(folder, s, *extra)
    shots = re.findall(r"shot: (\S+) (\d+)x(\d+) (\w+)", text)
    need(len(shots) == len(PAGES) + 6, "only %d pictures" % len(shots))
    titles = set(re.findall(r"menu: ([^/]+) /", text))
    need({"Save state", "Load state", "Video", "Sound", "Controls", "Game", "Files", "Help", "About", "One moment"} <= titles, "pages seen: %s" % titles)
    need("menu: closed" in text, "the menu did not close")
    if size: need(all("%sx%s" % s[1:3] == size for s in shots), "pictures of the wrong size: %s" % (shots[0],))
    for path, *_ in shots: need(colours(png(path)) > 20, path + " looks empty")
    return shots

def pages_small(): "every page at 400 x 300"; tour("small", "400x300")
def pages_normal(): "every page at 896 x 672"; tour("normal", "896x672")
def pages_large(): "every page at 1920 x 1080"; tour("large", "1920x1080")
def pages_fullscreen():
    "every page in fullscreen"
    shots = tour("full", None, ("--fullscreen",))
    need(len({s[1:3] for s in shots}) == 1, "the size changes on the way")


def menu_mouse():
    """hover, click, wheel, right button; the slider follows the click"""
    folder = fresh("mouse")
    s = Script(300).do("size=896x672").key("Escape").do("mouse=300x240", "mouse=300x283", "click=300x283").at(3)       # Sound
    s.do("click=640x110").at(3).do("shot=%s/mouse_slider.png" % SHOTS, "rightclick=300x300").at(3).do("rightclick=300x300").at(5).do("memory", "quit")
    text = run(folder, s)
    need("Sound / Volume" in text and "menu: closed" in text, "the mouse does not get around:\n" + text[-800:])
    need(0 < int(setting(folder, "volume")) < 100, "the slider stayed at " + setting(folder, "volume"))


def menu_pad():
    """the whole way with a controller: Select + Start held opens it, the game sees neither; change a value; save and load a state"""
    folder = fresh("pad")
    s = Script(300).do("pad+").at(20).do("button+back", "button+start", gap=1).at(20).do("pads").at(25).do("button-back", "button-start").at(5)
    s.button("dpdown", "dpdown", "dpdown", "a", "dpdown", "dpdown", "dpright").do("shot=%s/pad_video.png" % SHOTS).button("b")
    s.button("dpup", "dpup", "a", "dpright", "a", "b", "dpdown", "a", "dpright", "a").at(30).do("memory", "pad-").at(10).do("shot=%s/pad_gone.png" % SHOTS).key("Escape").do("memory", "quit")
    text = run(folder, s)
    need("Player 1" in text and "controller is gone" in text, "plugging in and out is not noticed")
    need("pads: 0000" in text, "the game saw Select and Start: %s" % re.findall("pads: .*", text))
    need("Video / Scaling" in text and "Saved: Slot 1" in text and "Loaded: Slot 1" in text, "the pad does not get around:\n" + text[-1500:])
    need(setting(folder, "scaling") == "integer", "scaling is " + setting(folder, "scaling"))
    need(text.count("menu: open") == 2, "the menu did not open when the controller went away")


def bindings():
    """a new key and a new button; the old owner loses it; Delete clears; the file has it; it works after a restart"""
    folder = fresh("bindings")
    s = Script(300).do("pad+").at(20).key("Escape", *["Down"] * 5).key("Return").key(*["Down"] * 7).key("Return").at(5).do("shot=%s/binding.png" % SHOTS)
    s.key("Q").at(5).do("shot=%s/binding_done.png" % SHOTS).key("Up", "Delete").key(*["Up"] * 5).key("Right").key(*["Down"] * 6).key("Return").button("rightshoulder")
    s.at(5).key("Escape", "Escape").at(5).do("quit")
    text = run(folder, s)
    need(setting(folder, "key_b") == "Q" and setting(folder, "key_l") == "none", "key: b %s, l %s\n%s" % (setting(folder, "key_b"), setting(folder, "key_l"), text[-1500:]))
    need(setting(folder, "key_right") == "none", "Delete did not clear a key: " + setting(folder, "key_right"))
    need(setting(folder, "pad_b") == "rightshoulder" and setting(folder, "pad_r") == "none", "button: b %s, r %s\n%s" % (setting(folder, "pad_b"), setting(folder, "pad_r"), text[-1500:]))
    text = run(folder, Script(300).do("pad+").at(10).do("key+Q").at(4).do("pads", "key-Q").at(6).do("button+rightshoulder").at(4).do("pads", "button-rightshoulder").at(6).do("pads", "quit"))
    need(re.findall(r"pads: (\w+)", text) == ["8000", "8000", "0000"], "after the restart: %s" % re.findall(r"pads: .*", text))


# ---- pads ------------------------------------------------------------------------------------------------------------

def two_players():
    """two controllers and the keyboard: each reaches its own port and the game's own memory ($0500, $0502); plugged in and out while playing; swapped"""
    folder = fresh("two")
    s = Script(300).do("pads", "key+Right").at(3).do("pads", "key-Right").at(6)                                       # no pad 2
    s.do("pad=1", "pad+").at(6).do("pads", "pad=2", "pad+").at(6)
    s.do("button+dpup").at(3).do("pads", "button-dpup").at(6).do("pad=1", "button+x").at(3).do("pads", "pad=2", "button+b").at(3).do("pads", "button-b", "pad=1", "button-x").at(6)
    s.do("pad=2", "pad-").at(8).do("key=Escape").at(3).do("pads").at(6).do("memory", "quit")
    text = run(folder, s)
    got = [tuple(m) for m in re.findall(r"pads: (\w+) (\w+), port 2 (\d), game (\w+) (\w+)", text)]
    wanted = [("0000", "0000", "0", "0000", "0000"), ("0100", "0000", "0", "0100", "0000"), ("0000", "0000", "0", "0000", "0000"),
              ("0000", "0800", "1", "0000", "0800"), ("4000", "0000", "1", "4000", "0000"), ("4000", "0080", "1", "4000", "0080"), ("0000", "0000", "0", "0000", "0000")]
    need(got == wanted, "got    %s\nwanted %s" % (got, wanted))
    folder = fresh("two_swapped")
    open(folder + "/dkc1.ini", "w").write("swap_controllers = on\np2_key_a = K\n")
    text = run(folder, Script(300).do("pad+").at(6).do("button+x").at(3).do("pads", "button-x").at(6).do("key+K").at(3).do("pads", "key-K").at(6).do("key+Z").at(3).do("pads", "key-Z").at(5).do("quit"))
    got = re.findall(r"pads: (\w+) (\w+), port 2 (\d), game (\w+) (\w+)", text)
    need(got == [("0000", "4000", "1", "0000", "4000"), ("0000", "0080", "1", "0000", "0080"), ("8000", "0000", "1", "8000", "0000")], "swapped: %s" % got)


def pad_2_plugging():
    """$4017 says "pad" from the first frame, or changes its mind 15 times while the game is played: nothing fails, and with no buttons from player 2 the
    game's own two words for them are 0 whenever there is no pad"""
    folder = fresh("plugging")
    s = Script(200).do("pad=1", "pad+", "pad=2")
    for i in range(15): s.at(110).do("pad+").at(60 + 7 * i).do("pad-").at(10).key("Escape")            # the last one closes a menu, if player 2 was using it
    text = run(folder, s.do("memory", "quit"), env={"DKC1_RANDOM": 5, "DKC1_LEVEL": 1, "DKC1_TRACE": 1})
    lines = re.findall(r"^CHECK (\d+) \w+ level (\d+) pads (\w+) (\w+) held (\w+) (\w+) new (\w+)", text, re.M)
    seen = [l for l in lines if l[3] != "0000" and l[5] != "0000"]
    need(len(seen) > 200, "player 2's buttons hardly reach the game: %d frames of %d" % (len(seen), len(lines)))
    need(any(l[6] != "0000" for l in lines), "no new press of player 2 in $0506")
    need(memory(text) and int(lines[-1][1]) == 1, "level 1 was not reached")
    return "%d frames of logic, player 2 held something in %d of them" % (len(lines), len(seen))


def presses():
    """a press shorter than a frame counts once; opposite directions cancel out; a stick near an edge does not flicker; focus lost with a key down"""
    folder = fresh("presses")
    s = Script(300).do("pad+").at(10).do("tap=a").at(6).do("key+Left", "key+Right", gap=1).at(4).do("pads", "key-Left", "key-Right").at(5)
    s.do("axis=leftx:80", "axis=lefty:30").at(3).do("pads", "axis=lefty:36").at(3).do("pads", "axis=lefty:75").at(3).do("pads", "axis=leftx:0", "axis=lefty:0").at(4)
    s.do("key+Left").at(4).do("focus-").at(10).do("focus+").at(6).do("pads").do("key-Left").at(5).do("quit")
    text = run(folder, s, env={"DKC1_TRACE": 1})
    need(len(re.findall(r"^CHECK .* held 8000 0000", text, re.M)) == 1, "the short press was seen in %d frames" % len(re.findall(r"^CHECK .* held 8000 0000", text, re.M)))
    need(re.findall(r"pads: (\w+)", text) == ["0000", "0100", "0100", "0500", "0000"], "%s" % re.findall(r"pads: .*", text))


# ---- nothing of the player's is ever lost ----------------------------------------------------------------------------

FAULTS = r"""
/* Counts what a program does to files under FAULT_FOLDER, and at number FAULT_AT kills it (in the middle, if it is a write), or with
 * FAULT_FULL from there on nothing can be written any more: a full disk. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static FILE *ours[64];
static char names[64][300];
static int count;
static int point(const char *what, const char *name) {
    const char *at = getenv("FAULT_AT"), *log = getenv("FAULT_LOG");
    static FILE *(*open)(const char *, const char *);
    static int (*close)(FILE *);
    count++;
    if (!open) { *(void **)&open = dlsym(RTLD_NEXT, "fopen"); *(void **)&close = dlsym(RTLD_NEXT, "fclose"); }
    FILE *f = log ? open(log, "a") : NULL;
    if (f) { fprintf(f, "%s %s\n", what, name); close(f); }
    return at && (getenv("FAULT_FULL") ? count >= atoi(at) : count == atoi(at));
}
static void die(void) { kill(getpid(), SIGKILL); pause(); }
static int full(void) { return getenv("FAULT_FULL") != NULL; }
static int mine(const char *p) { const char *f = getenv("FAULT_FOLDER"); return f && !strncmp(p, f, strlen(f)) && !strchr(p, '~'); }
static int find(FILE *f) { for (int i = 0; i < 64; i++) if (f && ours[i] == f) return i; return -1; }
#define REAL(type, name, ...) static type (*real)(__VA_ARGS__); if (!real) *(void **)&real = dlsym(RTLD_NEXT, name)
FILE *fopen(const char *p, const char *mode) {
    REAL(FILE *, "fopen", const char *, const char *);
    int track = *mode != 'r' && mine(p);
    FILE *f = real(p, mode);
    if (track && f) {
        int i = 0;
        while (ours[i]) i++;
        ours[i] = f; snprintf(names[i], sizeof names[i], "%s", p);
        if (point("open", p) && !full()) die();
    }
    return f;
}
FILE *fopen64(const char *p, const char *mode) { return fopen(p, mode); }
size_t fwrite(const void *d, size_t size, size_t n, FILE *f) {
    REAL(size_t, "fwrite", const void *, size_t, size_t, FILE *);
    int i = find(f);
    if (i < 0 || !point("write", names[i])) return real(d, size, n, f);
    real(d, 1, size * n / 2, f);
    fflush(f);
    if (!full()) die();
    errno = ENOSPC;
    return 0;
}
int fsync(int fd) {
    REAL(int, "fsync", int);
    const char *name = "?";
    for (int i = 0; i < 64; i++) if (ours[i] && fileno(ours[i]) == fd) name = names[i];
    if (point("sync", name) && !full()) die();
    return real(fd);
}
int fclose(FILE *f) {
    REAL(int, "fclose", FILE *);
    int i = find(f);
    if (i >= 0) { ours[i] = NULL; if (point("close", names[i]) && !full()) die(); }
    return real(f);
}
int rename(const char *a, const char *b) {
    REAL(int, "rename", const char *, const char *);
    if (!mine(a)) return real(a, b);
    if (point("rename", a) && !full()) die();
    int r = real(a, b);
    if (point("renamed", b) && !full()) die();
    return r;
}
int remove(const char *p) {
    REAL(int, "remove", const char *);
    if (mine(p) && point("remove", p) && !full()) die();
    return real(p);
}
"""

class Saving:
    """a player's folder, and something that writes one of its files"""
    def __init__(self, test, name, file, script, before=None):
        self.test, self.name, self.file, self.script = test, name, file, script
        self.start = fresh("%s_%s" % (test, name))
        if before: run(self.start, before)
        if name == "rom": open(self.start + "/dkc1.sfc", "wb").write(b"an older file")
        self.old = data(os.path.join(self.start, file))
    def go(self, tag, **faults):
        folder = os.path.join(OUT, "players", "%s_%s_%s" % (self.test, self.name, tag))
        shutil.rmtree(folder, ignore_errors=True)
        shutil.copytree(self.start, folder)
        env = {"LD_PRELOAD": "%s/%s.so" % (OUT, self.test), "FAULT_FOLDER": folder, "FAULT_LOG": folder + ".log"}
        if os.path.exists(folder + ".log"): os.remove(folder + ".log")
        env.update(faults)
        text = run(folder, self.script, *([ROM] if self.name == "rom" else []), env=env, code=None)
        return folder, text, data(os.path.join(folder, self.file))

def savings(test):
    """what can be interrupted: each writes over an older file of the same name"""
    library = os.path.join(OUT, test)
    open(library + ".c", "w").write(FAULTS)
    subprocess.run(["gcc", "-shared", "-fPIC", "-O1", "-o", library + ".so", library + ".c", "-ldl"], check=True)
    return [Saving(test, "state", "states/quick.state", Script(TITLE).key("F5").at(5).do("quit"), Script(TITLE).key("F5").at(5).do("quit")),
            Saving(test, "load", "states/before-loading.state", Script(TITLE).key("F7").at(5).do("quit"), Script(TITLE).key("F5").at(8).key("F7").at(5).do("quit")),
            Saving(test, "settings", "dkc1.ini", Script(TITLE).key("Escape", "Down", "Down", "Down", "Return").key("Down", "Down", "Right").key("Escape", "Escape").at(5).do("quit"), Script(50).do("quit")),
            Saving(test, "battery", "dkc1.srm", Script(100).do("battery=99").at(60).do("quit"), Script(100).do("battery=3").at(60).do("quit")),
            Saving(test, "rom", "dkc1.sfc", Script(30).do("quit"))]

def killed():
    """killed at every single step of writing a state, the settings, the battery memory, the ROM's copy: the old file or the new one is whole"""
    told = []
    for s in savings("killed"):
        folder, text, new = s.go("whole")
        need(new and new != s.old, "%s: nothing new was written\n%s" % (s.name, text[-800:]))
        steps = open(folder + ".log").read().splitlines()
        versions = re.findall(r"battery: written (\w+)", text)
        synced = {l[5:] for l in steps if l.startswith("sync ")}
        for l in steps: need(not l.startswith("rename ") or l[7:] in synced, "%s: renamed before it was on the disk: %s" % (s.name, l))
        if s.name == "battery": need(len(versions) == 1, "battery: written %d times, not once" % len(versions))    # this game leaves a battery memory it does not know alone at the start
        def one_kill(k):
            folder, text, now = s.go(str(k), FAULT_AT=k)
            left = "nothing" if now is None else "%d bytes" % len(now)
            same = now in (s.old, new)
            if s.name == "battery" and now: same = same or "%08X" % zlib.crc32(now) in versions      # any whole version that was written
            if not same and s.name in ("state", "load") and now:              # the time in it differs from run to run
                same = "Loaded" in run(folder, Script(TITLE).key(*(["F7"] if s.name == "state" else ["Escape", "Down", "Down", "Return", "Left", "Return"])).at(5).do("quit"))
            need(same, "%s, killed at step %d of %d (%s): %s left, neither the old nor the new file" % (s.name, k, len(steps), steps[k - 1], left))
            if k % 4 == 0:                            # and what lies about does not trouble the next start
                after = run(folder, Script(TITLE).key("F5").at(5).do("memory", "quit"), *([ROM] if s.name == "rom" else []))
                need("Saved" in after and memory(after), "%s, killed at step %d: the next start: %s" % (s.name, k, after[-500:]))
            shutil.rmtree(folder)
        with ThreadPoolExecutor(args.jobs) as pool: list(pool.map(one_kill, range(1, len(steps) + 1)))
        told.append("%s %d" % (s.name, len(steps)))
    return "steps: " + ", ".join(told)

def disk_full():
    """nothing can be written any more: the old files stay, the player is told, the game goes on"""
    for s in savings("full"):
        folder, text, now = s.go("full", FAULT_AT=1, FAULT_FULL=1)
        need(now == s.old, "%s: the old file is gone" % s.name)
        word = {"state": "Not saved", "load": "Loaded", "settings": "cannot be saved", "battery": "cannot be written", "rom": "could not be copied"}[s.name]
        need(word in text, "%s: the player is not told: %s" % (s.name, text[-500:]))

def battery():
    """the battery memory: written soon after the game writes it, also if the program is killed then; read at the next start; a damaged file is replaced by the copy"""
    folder = fresh("battery")
    run(folder, Script(100).do("battery=5").at(100000), kill_after=20, code=None, timeout=60, real_time=True)
    wanted = bytes((5 + i * 7) & 255 for i in range(2048))
    need(data(folder + "/dkc1.srm") == wanted, "killed: the save is not in the file")
    text = run(folder, Script(100).do("quit"))
    need(data(folder + "/dkc1.srm.bak") == wanted, "no copy of the last start's")
    now = data(folder + "/dkc1.srm")
    for bad in (b"", b"\0" * 2048, wanted[:700]):
        open(folder + "/dkc1.srm", "wb").write(bad)
        text = run(folder, Script(100).do("quit"))
        need("the copy from the last start is used" in text, "a damaged battery file is not noticed: %d bytes" % len(bad))
    need(data(folder + "/dkc1.srm.damaged") == wanted[:700], "the damaged file is not kept")
    return "the game itself changed it after the start: %s" % (now != wanted)

def older_state():
    """an old state does not bring back an old battery memory: not when loaded, not in the file, not after a restart; nor does rewinding"""
    folder = fresh("older")
    newer = lambda n: bytes((n + i * 7) & 255 for i in range(2048))
    s = Script(200).do("battery=1").at(30).key("F5").at(20).do("battery=2").at(30).key("F7").at(60).do("quit")
    text = run(folder, s)
    need("Loaded" in text, "not loaded")
    need(data(folder + "/dkc1.srm") == newer(2), "the older battery memory came back by loading")
    text = run(folder, Script(100).key("F7").at(60).do("battery=3").at(100).do("key+R").at(150).do("key-R").at(60).do("quit"))
    need("Loaded" in text and data(folder + "/dkc1.srm") == newer(3), "the older battery memory came back by rewinding")


# ---- saved states ----------------------------------------------------------------------------------------------------

def same_from(first, second, what, least):
    """second = the lines after a load: from its first frame on all must be in the uninterrupted run"""
    one = {}
    for l in first: one.setdefault(l[0], []).append(l[1:])           # a video frame can have several checkpoints
    need(len(second) >= least, "%s: only %d lines to compare" % (what, len(second)))
    for i, l in enumerate(second):
        there, n = one.get(l[0], []), sum(k[0] == l[0] for k in second[max(0, i - 8):i])
        ok = l[1:] in there if l[0] == second[0][0] else there[n:n + 1] == [l[1:]]
        need(ok, "%s: frame %d differs: %s, was %s" % (what, l[0], l[1:], there))
    return len(second)

def new_process(seed, level, moments, length=400, recording=None, keep=None):
    """saves at these ticks of one run, then loads each in a process of its own and plays on: -> lines of memory compared, widths of the pictures"""
    what = "recording %s" % recording if recording else "seed %s, level %s" % (seed, level)
    folder = fresh("state_%s" % recording if recording else "state_%s_%s" % (seed, level))
    env = {"DKC1_TRACE": 1, "DKC1_STATE_BATTERY": 1}        # the battery memory as it was then, or a save of the game after that moment would make another run of it
    if recording: env["DKC1_REPLAY"] = os.path.join(HERE, "build/lockstep/%s_1.replay" % recording)
    else: env["DKC1_RANDOM"] = seed
    if level is not None: env["DKC1_LEVEL"] = level
    s, total, widths = Script(), 0, set()
    for i, m in enumerate(moments):                  # quick save, then away with the file
        s.t = m
        s.do("save=%d" % (i + 1))
    first = run(folder, Script.__str__(s) + ",%d:quit" % (moments[-1] + length + 60), env=env)
    need(first.count("say: Saved") == len(moments), "%s: %d of %d saved" % (what, first.count("say: Saved"), len(moments)))
    over = re.search(r"^(\d+) replay: over", first, re.M)
    need(not over or int(over[1]) > moments[-1] + length, "%s: it ends at tick %s, before the last state's %d frames are played" % (what, over and over[1], length))
    chosen = list(enumerate(moments))
    if recording:                                    # only a moment after which the pads change can show a wrong place in the recording: those first, and one at least
        pads = re.findall(r"^J (\w+ \w+)", open(env["DKC1_REPLAY"]).read(), re.M)
        def sighted(i):
            reads = int(open("%s/replay-%d.at" % (folder, i + 1)).read().split()[1])
            return len(set(pads[max(reads - 2, 0):reads + 2 * (length - 60)])) > 1          # the game reads them more than twice a frame
        seeing = [im for im in chosen if sighted(im[0])]
        need(seeing, "%s: after none of the moments %s do the pads change in the %d frames played on: a wrong place in the recording would not show" % (what, moments, length))
        chosen = sorted((seeing + [im for im in chosen if im not in seeing])[:keep or len(chosen)])
        new_process.seeing = len([im for im in chosen if im in seeing])
    for i, m in chosen:
        text = run(folder, Script(30 + 17 * i).do("load=%d" % (i + 1)).at(length).do("quit"), env=env)
        need("Loaded: Slot %d" % (i + 1) in text, "%s, slot %d: %s" % (what, i + 1, text[-500:]))
        after = text[text.index("Loaded: Slot"):]
        total += same_from(checks(first), checks(after), "%s, saved at %d: memory" % (what, m), 50)
        same_from(pictures(first), pictures(after), "%s, saved at %d: picture" % (what, m), 200)
        widths |= {w for _, w, _ in pictures(after)}
        sound, before = re.findall(r"^SOUND .*", after, re.M), set(re.findall(r"^SOUND .*", first, re.M))
        wrong = [l for l in sound[1:] if l not in before]
        need(len(sound) > 200 and not wrong, "%s, saved at %d: %d of %d pieces of sound differ" % (what, m, len(wrong), len(sound)))
    return total, widths

def recording_length(name):
    return int(re.match(r"LOGIC (\d+)", open(os.path.join(HERE, "build/lockstep/%s_1.replay" % name)).read(40))[1])

def states_recordings():
    """the same with the recordings of tools/pclockstep.py (--recordings: menus, map, shops, bosses): saved at random moments, loaded in a new process"""
    n, r, told = 0, random.Random(11), []
    for name in args.recordings.split(",")[:1 if args.short else None]:
        last = recording_length(name) - 460
        need(last > 400, "%s is too short" % name)
        # six are saved: three anywhere, three shortly before the pads change (a tick is a frame of logic, plus the 185 pictures of the first loading without one; 45 ticks before);
        # those played on are first the ones after which the pads really change (new_process looks that up)
        pads = re.findall(r"^J (\w+ \w+)", open(os.path.join(HERE, "build/lockstep/%s_1.replay" % name)).read(), re.M)
        each = len(pads) / recording_length(name)                    # reads of the pads in a frame of logic: about three
        turns = [int(i / each) + 140 for i in range(1, len(pads)) if pads[i] != pads[i - 1]]
        turns = sorted({t for t in turns if 200 <= t < last})
        # at least 220 ticks apart: a save asked for while the game loads waits for the next checkpoint, and a second one asked for in the same loading would take its place
        moments, tries = [], r.sample(turns, len(turns)) + [r.randrange(200, last) for _ in range(300)]
        for t in tries[:3] + tries[len(turns):] + tries[3:len(turns)]:
            if len(moments) < 6 and all(abs(t - m) >= 220 for m in moments): moments.append(t)
        moments.sort()
        need(len(moments) >= 2, "%s: no room for two moments" % name)
        n += new_process(None, None, moments, recording=name, keep=2 if args.short else args.moments)[0]
        told.append("%s: %d of %s, %d with pads that change" % (name, min(len(moments), 2 if args.short else args.moments), " ".join(map(str, moments)), new_process.seeing))
    return "%d frames of logic; %s" % (n, "; ".join(told))

def states_title():
    """saved in the title and demonstrations, loaded in a new process: memory, picture and sound of every frame as in the uninterrupted run"""
    n, widths = new_process(0, None, [330, 1500] if args.short else [100, 330, 600, 900, 1500, 2100])
    need(widths == {256, 512}, "only pictures of width %s" % widths)
    return "%d frames of logic, pictures %s wide" % (n, sorted(widths))

def states_play():
    """the same with random buttons, from the start through the menus into levels"""
    n, r = 0, random.Random(7)
    for seed, level in ((1, 1), (2, 10), (3, None), (4, 7)):
        n += new_process(seed, level, sorted(r.sample(range(300, 3000, 90), 5)))[0]
    return "%d frames of logic" % n

def states_other_timing():
    """a state of the original's timing loaded in the developers' timing model and back: the game goes on"""
    folder = fresh("state_timing")
    run(folder, Script(900).key("F5").at(5).do("quit"), env={"DKC1_RANDOM": 1, "DKC1_LEVEL": 1})
    for extra in (["--enhanced"], []):
        text = run(folder, Script(50).key("F7").at(300).key("F5").at(250).do("memory", "quit"), *extra, env={"DKC1_RANDOM": 1})     # 250: the key may come while the game loads, without a checkpoint
        need("Loaded" in text and "Saved" in text and memory(text), text[-500:])

def widths():
    """the picture changes between 512 and 256 while the game runs, and back by loading: shown right, and small pictures of both; compared with the picture itself"""
    folder = fresh("widths")
    s = Script(HIRES).do("size=896x672", "save=1", "shot=%s/width_512.png" % SHOTS).at(400).do("random=1").at(1100)
    s.do("random=0", "save=2").at(10).do("shot=%s/width_256.png" % SHOTS).key("Escape", "Down", "Return").at(4).do("shot=%s/width_slots.png" % SHOTS).key("Escape", "Escape")
    s.do("load=1").at(20).do("shot=%s/width_512_again.png" % SHOTS, "quit")
    text = run(folder, s, env={"DKC1_LEVEL": 1, "DKC1_TRACE": 1})
    kinds = [w for _, w, _ in pictures(text)]
    changes = sum(a != b for a, b in zip(kinds, kinds[1:]))
    need(set(kinds) == {256, 512} and changes >= 2, "widths seen: %s, %d changes" % (set(kinds), changes))
    for n in (1, 2):
        d = data(folder + "/states/slot-%d.state" % n)
        need(d, "slot %d was not saved" % n)
        small = d[32:32 + 128 * 112 * 3]
        need(len({small[i:i + 3] for i in range(0, len(small), 3)}) > 30, "the small picture of slot %d looks empty" % n)
        halves = [sum(small[y * 384 + x * 3] for y in range(112) for x in r) for r in (range(64), range(64, 128))]
        need(min(halves) > 0, "slot %d: half of the small picture is black: %s" % (n, halves))
    return "%d changes of width" % changes

def picture_shown():
    """what the window shows is the game's picture, pixel for pixel: square pixels in a window of 1024 x 896, so a 512 wide picture is enlarged 2 x 4 and a 256 wide one 4 x 4"""
    folder, told = fresh("shown"), []
    open(folder + "/dkc1.ini", "w").write("pixel_aspect = square\nscaling = sharp\n")
    s = Script(HIRES).do("size=1024x896").at(5).do("nomessage", "picture=%s/shown_512_game.png" % SHOTS, "shot=%s/shown_512.png" % SHOTS, gap=0)
    s.at(LEVEL + 150 - s.t).do("nomessage", "picture=%s/shown_256_game.png" % SHOTS, "shot=%s/shown_256.png" % SHOTS, gap=0).at(5).do("quit")
    run(folder, s, env={"DKC1_RANDOM": 1, "DKC1_LEVEL": 1})
    for width in (512, 256):
        w, h, rows = png("%s/shown_%d.png" % (SHOTS, width))
        gw, gh, game = png("%s/shown_%d_game.png" % (SHOTS, width))
        need((w, h) == (1024, 896) and (gw, gh) == (width, 224), "sizes: the window %d x %d, the game's picture %d x %d, wanted %d wide" % (w, h, gw, gh, width))
        need(colours((gw, gh, game)) > (30 if width == 256 else 2), "the %d wide picture is blank" % width)
        fx, wrong = w // gw, 0
        for y in range(h):
            row, g = rows[y], game[y // 4]
            if row != b"".join(g[x * 3:x * 3 + 3] * fx for x in range(gw)): wrong += sum(row[x * 3:x * 3 + 3] != g[x // fx * 3:x // fx * 3 + 3] for x in range(w))
        need(not wrong, "%d wide: %d pixels of the window are not the game's" % (width, wrong))
        told.append("%d wide: %d x %d equal, %d colours" % (width, w, h, colours((gw, gh, game))))
    return "; ".join(told)

def damaged_states():
    """cut, changed, foreign and swapped files: refused with a sentence, the running game untouched; also with a right checksum over wrong content"""
    folder = fresh("damaged")
    run(folder, Script(1500).key("F5").at(150).do("quit"), env={"DKC1_RANDOM": 1, "DKC1_LEVEL": 1})
    path = folder + "/states/quick.state"
    good, r = data(path), random.Random(1)
    head = 32 + 128 * 112 * 3
    def sealed(d): d = bytearray(d); d[16:20] = struct.pack("<I", zlib.crc32(d[20:])); return bytes(d)
    def change(d, at, v): d = bytearray(d); d[at:at + len(v)] = v; return bytes(d)
    cases = [("empty", b""), ("12 bytes", good[:12]), ("no machine", good[:head]), ("foreign", b"PK\3\4" + good[4:]), ("text", b"hello" * 10000), ("longer", good + b"x"),
             ("version", sealed(change(good, 12, b"\7"))), ("machine's version", sealed(change(good, head + 4, b"\x63")))]
    cases += [("cut at %d" % n, good[:n]) for n in r.sample(range(len(good)), 8)]
    cases += [("changed at %d" % n, change(good, n, bytes([good[n] ^ 1 << r.randrange(8)]))) for n in r.sample(range(12, len(good)), 12)]
    slots = ["quick"] + ["slot-%d" % i for i in range(1, 7)]                 # seven files are tried in one run
    end = 300 + 12 * len(slots) + 40
    plain = checks(run(folder, "10:memory,%d:quit" % end, env={"DKC1_TRACE": 1}))       # nobody loads anything
    def seven(first):
        mine = os.path.join(OUT, "players", "damaged_%d" % first)
        shutil.rmtree(mine, ignore_errors=True)
        shutil.copytree(folder, mine)
        some = cases[first:first + len(slots)]
        s = Script(300)
        for i, (name, d) in enumerate(some):
            open("%s/states/%s.state" % (mine, slots[i]), "wb").write(d)
            s.do("load=%d" % i, gap=12)
        text = run(mine, "%s,%d:quit" % (s, end), env={"DKC1_TRACE": 1})
        need(text.count("Not loaded.") == len(some) and "Loaded:" not in text, "%d of %d refused (%s): %s" % (text.count("Not loaded."), len(some), [c[0] for c in some], re.findall("say: .*", text)))
        need(checks(text) == plain and len(plain) > 100, "the running game changed: %s" % [c[0] for c in some])
    with ThreadPoolExecutor(args.jobs) as pool: list(pool.map(seven, range(0, len(cases), len(slots))))
    open(path, "wb").write(cases[-1][1])
    text = run(folder, Script(TITLE).key("Escape", "Down", "Down", "Return").at(3).do("shot=%s/damaged_slot.png" % SHOTS).key("Return").at(5).key("Escape", "Escape").at(5).do("memory", "quit"))
    need("Not loaded." in text and memory(text), "the menu and a damaged state")
    # a right checksum: made by somebody on purpose. Refused or played, but never a crash or a hang
    made = []
    for i in range(12 if args.short else 40):
        d = bytearray(good)
        for _ in range(r.choice((1, 4, 40, 400))):
            at = r.choice((r.randrange(head, head + 130), r.randrange(len(good) - 900, len(good)), r.randrange(head, len(good)), r.randrange(len(good) - 67000, len(good))))
            d[at] = r.choice((0, 255, r.randrange(256)))
        made.append(sealed(d))
    def own(i):
        mine = fresh("sealed_%d" % i)
        os.mkdir(mine + "/states")
        open(mine + "/states/quick.state", "wb").write(made[i])
        text = run(mine, "150:load=0,300:quit", code=None, timeout=60)
        need("say: Loaded" in text or "Not loaded" in text, "neither loaded nor refused: %s" % text[-300:])
        need(" end: " in text or "failure:" in text, "the program died without a word (%s): %s" % (mine, text[-500:]))
        return "Not loaded" in text
    with ThreadPoolExecutor(args.jobs) as pool: answers = list(pool.map(own, range(len(made))))
    refused, played = sum(answers), len(answers) - sum(answers)
    return "%d files refused; of %d with a right checksum %d refused, %d loaded" % (len(cases), refused + played, refused, played)


# ---- rewind ----------------------------------------------------------------------------------------------------------

def rewind_same():
    """back and on again, many times: buttons depend on the frame's number only, so every frame played again must be the frame it was: memory and picture"""
    told = []
    for seed, level, begin in ((1, 1, LEVEL), (2, 10, LEVEL + 200), (0, None, 500))[:1 if args.short else None]:
        folder = fresh("rewind_%d" % seed)
        s, r = Script(begin), random.Random(seed)
        for i in range(8): s.do("key+R").at(r.choice((3, 20, 100, 250))).do("key-R").at(r.choice((10, 60, 200)))
        s.do("key+R").at(4000).do("shot=%s/rewind_end_%d.png" % (SHOTS, seed), "key-R").at(200).do("quit")
        env = {"DKC1_RANDOM": seed, "DKC1_TRACE": 1}
        if level is not None: env["DKC1_LEVEL"] = level
        text = run(folder, s, env=env, timeout=500)
        end = re.search(r"rewind (\d+) frames, (\d+) bytes, wrong (\d+)", text)
        lines, seen, again, newest = checks(text), {}, 0, 0
        for frame, h, lv in lines:
            if frame < newest: again += 1; need(h in seen.get(frame, ()), "seed %d: frame %d is another one the second time" % (seed, frame))
            seen.setdefault(frame, set()).add(h)
            newest = max(newest, frame)
        shown = {}
        for frame, w, h in pictures(text):
            need(shown.setdefault(frame, (w, h)) == (w, h), "seed %d: picture %d is another one the second time" % (seed, frame))
        need(end[3] == "0", "seed %d: %s frames were not those of the history" % (seed, end[3]))
        need(again > 1000 and "as far back as it goes" in text, "seed %d: only %d frames again" % (seed, again))
        told.append("%d frames again, %d bytes" % (again, int(end[2])))
    return "; ".join(told)

def rewind_recordings():
    """the same with the first three of --recordings: back and on again at random moments, to the recording's end"""
    told = []
    for name in args.recordings.split(",")[:1 if args.short else 3]:
        folder, r = fresh("rewind_" + name), random.Random(name)
        s, last = Script(300), recording_length(name) - 300
        while s.t < last: s.at(r.choice((40, 150, 400))).do("key+R").at(r.choice((3, 20, 100, 250))).do("key-R")
        s.at(200).do("quit")
        text = run(folder, s, env={"DKC1_TRACE": 1, "DKC1_REPLAY": os.path.join(HERE, "build/lockstep/%s_1.replay" % name)}, timeout=600)
        end = re.search(r"rewind (\d+) frames, (\d+) bytes, wrong (\d+)", text)
        seen, again, newest, shown = {}, 0, 0, {}
        for frame, h, lv in checks(text):
            if frame < newest: again += 1; need(h in seen.get(frame, ()), "%s: frame %d is another one the second time" % (name, frame))
            seen.setdefault(frame, set()).add(h)
            newest = max(newest, frame)
        for frame, w, h in pictures(text): need(shown.setdefault(frame, (w, h)) == (w, h), "%s: picture %d is another one the second time" % (name, frame))
        need(end and end[3] == "0", "%s: %s frames were not those of the history" % (name, end and end[3]))
        need(again > 300, "%s: only %d frames again" % (name, again))
        told.append("%s %d frames again" % (name, again))
    return "; ".join(told)

def rewind_size():
    """what the history costs"""
    folder = fresh("rewind_size")
    text = run(folder, Script(4500).do("quit"), env={"DKC1_RANDOM": 1, "DKC1_LEVEL": 1}, timeout=400)
    end = re.search(r"rewind (\d+) frames, (\d+) bytes", text)
    n, b = int(end[1]), int(end[2])
    need(n > 2000, "only %d frames" % n)
    return "%.0f bytes a frame: 64 MiB last %.0f minutes" % (b / n, 64 * 2**20 / (b / n) / 3606)


# ---- time ------------------------------------------------------------------------------------------------------------

def quiet_moment(what, once):
    """once() returns (good, text). Up to four tries, all of them told: a computer busy with other things stops the program now and then for longer than the
    sound lasts (the log says for each gap how much of the time was our own work); a fault of the program is there in every try"""
    tries = []
    for _ in range(4):
        good, text = once()
        tries.append(text)
        if good: return "%s: %s%s" % (what, text, " (try %d; before: %s)" % (len(tries), " | ".join(tries[:-1])) if len(tries) > 1 else "")
    raise Failed("%s, 4 tries: %s" % (what, " | ".join(tries)))

def pace():
    """60.0988 pictures a second by the clock, with vsync on and off"""
    def once(vsync):
        folder = fresh("pace_" + vsync)
        open(folder + "/dkc1.ini", "w").write("vsync = %s\n" % vsync)
        text = run(folder, Script(120).do("memory").at(900).do("memory", "quit"), real_time=True)
        (f0, t0), (f1, t1) = [(int(a), float(b)) for a, b in re.findall(r"frame (\d+), sound \w+, clock ([\d.]+)", text)]
        rate, late = (f1 - f0) / (t1 - t0), int(re.search(r"late (\d+)", text)[1])
        return abs(rate - 60.0988) < 0.02 and not late, "%.4f a second, much too late %d times" % (rate, late)
    return "; ".join(quiet_moment("vsync " + v, lambda: once(v)) for v in ("off", "on"))

def sound():
    """no gaps, and a steady delay, with sound cards whose clocks are 0.3 % fast and slow; the device goes away and comes back"""
    def once(clock):
        text = run(fresh("sound_%d" % clock), Script(60).at(1200).do("quit"), real_time=True, env={"DKC1_SOUND_CLOCK": clock})
        gaps, level, target, most, late = re.search(r"sound gaps (\d+), waiting (\d+) of (\d+), at most (\d+); late (\d+)", text).groups()
        whose = ", ".join("%s ms, ours %s" % g for g in re.findall(r"gap in the sound: (\d+) ms .* of which (\d+) ms", text))
        return gaps == "0" and 0.5 < int(level) / int(target) < 1.6, "%s gaps%s, %s of %s waiting" % (gaps, " (%s)" % whose if whose else "", level, target)
    told = [quiet_moment("clock %+d" % c, lambda: once(c)) for c in (0, 3000, -3000)]
    text = run(fresh("sound_gone"), Script(100).do("noaudio").at(20).do("memory").at(200).do("memory", "quit"), real_time=True)
    seen = re.findall(r"sound (on|off), clock", text)
    need(len(seen) == 2 and seen[1] == "on", "the device went away and did not come back: %s" % seen)
    return "; ".join(told)

def sound_heard():
    """what goes to the sound device is the console's sound: every frame of the resampler against a cubic curve computed here (Catmull-Rom through the four samples around), both channels;
    each piece sent is the resampler's, times the volume; at volume 100 and 50"""
    told = []
    for volume in (50,) if args.short else (100, 50):
        folder = fresh("heard_%d" % volume)
        open(folder + "/dkc1.ini", "w").write("volume = %d\n" % volume)
        path = folder + "/sound.dump"
        run(folder, Script(TITLE + 600).do("quit"), real_time=True, env={"DKC1_SOUND_DUMP": path})
        d, at = open(path, "rb").read(), 0
        stream, place, made, wrong, loud, pieces, same, begun, other, last, sides = [0, 0, 0], None, 0, 0, 0, 0, 0, 0, 0, None, 0
        gain = volume * volume / 10000.0
        cut = lambda v: int(v)                                                     # as C: towards zero
        while at < len(d):
            kind, n, m, step, first = struct.unpack_from("<ciidd", d, at); at += 25
            if kind == b"T":
                new = struct.unpack_from("<%dh" % (2 * n), d, at); at += 4 * n
                out = struct.unpack_from("<%dh" % (2 * m), d, at); at += 4 * m
                base = len(stream) - 3                                              # the stream's sample that the resampler calls 0 in this piece
                stream += [new[2 * i:2 * i + 2] for i in range(n)]
                for j in range(m):
                    p = first + j * step
                    i = int(p); t = p - i
                    for c in (0, 1):
                        p0, p1, p2, p3 = (stream[base + i + k][c] if stream[base + i + k] else 0 for k in range(4))
                        v = 0.5 * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (3 * p1 - p0 - 3 * p2 + p3) * t ** 3)
                        v = max(-32768, min(32767, v))
                        wrong += abs(out[2 * j + c] - v) > 1.01
                        loud += abs(out[2 * j + c]) > 500
                    sides += out[2 * j] != out[2 * j + 1]
                made += m
                need(abs(step * 48000 / 32040 - 1) < 0.0095, "the step is %.5f of the ratio of the rates" % (step * 48000 / 32040))
                last = out
            else:
                piece = struct.unpack_from("<%dh" % (2 * n), d, at); at += 4 * n
                pieces += 1
                if last is not None and len(piece) == len(last):
                    if all(a == cut(b * gain) for a, b in zip(piece, last)): same += 1
                    elif all(a == cut(cut(b * (i // 2) / 256 if i < 512 else b) * gain) for i, (a, b) in enumerate(zip(piece, last))): begun += 1
                    else: raise Failed("volume %d: piece %d sent to the device is not what the resampler made" % (volume, pieces))
                    last = None
                else:                                                               # silence in front of a beginning, or the 256 frames that fade out
                    other += 1
                    need(not any(piece) or n == 256, "volume %d: piece %d of %d frames comes from nowhere" % (volume, pieces, n))
        need(made > 48000 * 10 and loud > made // 4 and sides > made // 20, "too little to judge: %d frames, %d loud samples, %d frames with two different sides" % (made, loud, sides))
        need(not wrong, "volume %d: %d of %d samples are not on the curve" % (volume, wrong, 2 * made))
        need(same > 500, "volume %d: only %d pieces as made, %d begun with a fade" % (volume, same, begun))      # how often it begins again is the test `sound`
        told.append("volume %d: %d frames on the curve (%d samples loud, %d frames with different sides); %d pieces as made, %d faded in, %d of silence" % (volume, made, loud, sides, same, begun, other))
    return "; ".join(told)

def frame_time():
    """the computing time of each frame (game, picture, sound, window; this process alone), through the start, a level and a recording: slowest places first"""
    told, worst = [], 0
    runs = [("start and level 1", {"DKC1_RANDOM": 1, "DKC1_LEVEL": 1}, 3600)]
    runs += [(n, {"DKC1_REPLAY": os.path.join(HERE, "build/lockstep/%s_1.replay" % n)}, recording_length(n) - 50) for n in args.recordings.split(",")[:2]]
    for name, env, ticks in runs:
        best = {}
        for again in range(3):                      # a busy computer makes single frames slow: the shortest of three runs for each frame
            text = run(fresh("time_" + name.split()[0]), Script(ticks).do("quit"), env=dict(env, DKC1_TIMES=1), timeout=600)
            for f, us, mode, level, window in re.findall(r"^TIME (\d+) (\d+) (\w+) (\d+) (\d+)", text, re.M):
                t = (float(us) / 1000, int(f), mode, int(level), float(window) / 1000)
                if int(f) not in best or t < best[int(f)]: best[int(f)] = t
        times = sorted(best.values(), reverse=True)
        need(len(times) > ticks * 0.9, "%s: only %d frames timed" % (name, len(times)))
        first = best.pop(min(best))                   # the first picture, told by itself: before the window made its textures ahead of the game (sdl_main.c, main) it took 11 to 27 ms
        need(first[0] < 8.3, "%s: the first picture takes %.1f ms" % (name, first[0]))
        times = sorted(best.values(), reverse=True)
        ms = [t[0] for t in times]
        worst = max(worst, ms[0])
        told.append("%s: %d frames, the first %.1f ms, then mean %.2f ms (the window %.2f), 99 %% under %.2f, slowest %s" % (name, len(ms), first[0], sum(ms) / len(ms), sum(t[4] for t in times) / len(ms), ms[len(ms) // 100],
                    ", ".join("%.1f ms (frame %d, routine $%s, level %d)" % t[:4] for t in times[:3])))
    need(worst < 8.3, "a frame takes %.1f ms, more than half of the 16.6 there are: %s" % (worst, " | ".join(told)))
    return " | ".join(told)

def background():
    """focus lost: the game stands still and says so; it goes on with the focus, and with the setting off it never stops; minimised"""
    folder, seen = fresh("focus"), []
    for name in ("background", "background_going_on"):
        s = Script(200).do("focus-").at(10).do("memory", "shot=%s/%s.png" % (SHOTS, name)).at(50).do("memory", "focus+").at(50).do("memory", "minimise").at(50).do("memory", "restore").at(5).do("quit")
        frames = [f for _, f in memory(run(folder, s))]
        w, h, rows = png("%s/%s.png" % (SHOTS, name))
        seen.append((frames, sum(any(row[x * 3:x * 3 + 3]) for row in rows[:h // 8] for x in range(w // 2, w))))        # the game's picture is black at the top right here
        open(folder + "/dkc1.ini", "w").write("pause_unfocused = off\n")
    (still, note), (going, none) = seen
    need(still[0] == still[1] and still[2] > still[1] + 30 and still[3] > still[2] + 30, "frames: %s" % still)
    need(going[1] > going[0] + 30, "with the setting off: %s" % going)
    need(note > 1000 and none == 0, "the note: %d and %d pixels" % (note, none))


# ---- the game itself -------------------------------------------------------------------------------------------------

def as_headless():
    """the window program is the same machine as the headless one, which is compared with Mesen2: work memory at three moments; a reset starts the same game again"""
    text = run(fresh("same"), Script(3300).do("reset").at(700).do("quit"), env={"DKC1_TRACE": 1}, timeout=400)
    lines = [(int(a), b) for a, b in re.findall(r"^LOGIC (\d+) (\w+)", text, re.M)]
    mine = dict(lines)
    for n in (300, 1100, 1900):
        out = subprocess.run([HEADLESS, "--parity", ROM], stdout=subprocess.PIPE, env=dict(os.environ, DUMP_AT=str(n), FULL_DUMP="1", FRAMES="3200"), timeout=90).stdout.decode()
        h = "%08X" % zlib.crc32(bytes.fromhex("".join(re.findall(r"^DUMP W \w+ (\w+)", out, re.M))))
        need(mine.get(n) == h, "logic frame %d: %s, headless %s" % (n, mine.get(n), h))
    at = text.index("say: Reset")
    before, after = re.findall(r"^LOGIC \d+ (\w+)", text[:at], re.M), re.findall(r"^LOGIC \d+ (\w+)", text[at:], re.M)
    need(len(after) > 300, "after the reset: %d frames" % len(after))
    return "3 of 3 identical; after the reset %d of %d frames as after switching on" % (sum(a == b for a, b in zip(before, after)), len(after))

def state_complete():
    """no member of the console's memory is missing in the state (savestate.c, state_unlisted)"""
    text = run(fresh("complete"), Script(20).do("quit"))
    need("state: complete" in text, re.findall("state: .*", text)[0])


# Every variable of the machine's files that is not in the state's table, with the reason why a state does not need it. The table's own fields outside the structures were
# taken out one by one (docs/frontend.md, "Planted faults"): that shows which of them the other tests can see.
NOT_STATE = {
    "bus": {"cpu_fail_hook": "a hook, set at the start", "fatal_hook": "a hook, set at the start", "joy_read_hook": "a hook, set at the start",
            "dead_top": "the check of the readable C with invented values only (native.c)", "dead_read": "the same",
            "stack_watch": "the same check: 1 only while native.c runs the original with invented values inside one comparison, 0 again before the game goes on", "stack_dead_read": "the same: what that run read; cleared when the next one begins",
            "stack_dead_pc": "the same", "stack_written": "the same",
            "echo": "the check's rehearsal only (bus_watch)", "echoed": "the same", "snes_pad2": "set again at every read of the pads (frontend_joypad)"},
    "timing": {"checkpoint_hook": "a hook", "frame_start_hook": "a hook", "dma_active": "a DMA in flight: none while the CPU sleeps in the wai where a state is taken",
               "dma_clocks": "the same", "nmi_hold": "the check of the readable C only (native.c): 1 inside one comparison, 0 before the game goes on", "frame_by_wai": "set at each wai before the headless program reads it", "logic_fresh": "set when the logic is done and cleared by the wai, before the checkpoint",
               "resuming": "set by loading itself", "timing_in_read": "true inside one read access only", "wai_over": "set and used inside the sleep after the checkpoint"},
    "ppu": {"hdma_cost": "taken by the CPU's next cycle; no HDMA runs between that and the checkpoint", "hdma_cpu_speed": "set by timing.c at each cycle", "in_hdma": "true inside HDMA only"},
    "apu_glue": {"apu": "the sound CPU: saved by apu_glue_state behind the table", "host": "its hooks", "main_ctx": "its coroutine, started anew by a load", "spc_ctx": "the same", "spc_stack": "the same",
                 "at_boundary": "the same", "boundary_stop": "the same", "spc_target": "set to spc_done by a load", "spc_done": "saved by apu_glue_state", "pend_at": "saved by apu_glue_state",
                 "pend_mask": "saved by apu_glue_state", "pend_val": "saved by apu_glue_state", "ring_read": "set by a load: sound from before it is dropped"},
    "run": {"chunk_at": "a table made from the ROM", "g_pc": "where the game goes on: in the state's head", "interpret_all.0": "a switch of the environment", "missed": "a note of code that was not translated",
            "missed_count": "the same"},
    "video_beam": {"B": "the line being drawn (video_state): a load comes in the middle of a picture, and that picture is not shown (half_picture)", "pic": "the picture, drawn anew", "out.0": "a file's buffer",
                   "ppu_fb": "the front end's", "video_on": "the front end's", "video_state": "a constant", "level": "a table", "spread": "a table", "mask.2": "a table", "ready.1": "the tables are made",
                   "edge.3": "scratch of one line", "made.4": "scratch of one line"},
}

def state_globals():
    """every variable of the machine's files (bus, timing, ppu, video_beam, apu_glue, run: `nm` of the objects beside the program) is a field of the state or has a written reason why not;
    a new one fails here until somebody decides"""
    text = run(fresh("globals"), Script(20).do("quit"))
    listed = re.search(r"state fields: (.*)", text)
    need(listed, "the program does not print its state's fields")
    fields = {re.split(r"[.\[]", f)[0] for f in listed[1].split()}
    need(len(fields) > 10, "only %d fields" % len(fields))
    objects, unknown, stale, n = os.path.join(os.path.dirname(PROGRAM), "obj"), [], [], 0
    for o, known in NOT_STATE.items():
        path = os.path.join(objects, o + ".o")
        need(os.path.exists(path), "no %s: the objects of the program are not beside it, nothing was compared" % path)
        names = {l.split()[-1] for l in subprocess.run(["nm", path], stdout=subprocess.PIPE, text=True).stdout.splitlines() if len(l.split()) >= 3 and l.split()[-2] in "bBdDC" and not l.split()[-1].startswith("__")}      # __: the compiler's own (sanitizers)
        n += len(names)
        unknown += ["%s.c: %s" % (o, v) for v in sorted(names - fields - set(known))]
        stale += ["%s.c: %s" % (o, v) for v in sorted(set(known) - names)]
    need(not unknown, "neither in the state nor known as not needed there: %s" % ", ".join(unknown))
    need(not stale, "known as not needed, but no longer there (take them out of NOT_STATE): %s" % ", ".join(stale))
    return "%d variables: %d fields of the state, the others with a reason" % (n, len(fields))

TESTS = [first_start, first_start_quit, rom_beside_program, not_writable, ini_by_hand, settings_restart, pages_small, pages_normal, pages_large, pages_fullscreen, menu_mouse,
         menu_pad, bindings, two_players, pad_2_plugging, presses, killed, disk_full, battery, older_state, state_complete, state_globals, states_title, states_play, states_recordings, states_other_timing, widths, picture_shown,
         damaged_states, rewind_same, rewind_recordings, rewind_size, frame_time, pace, sound, sound_heard, background, as_headless]

SHORT = [first_start, ini_by_hand, settings_restart, battery, older_state, state_complete, state_globals, states_title, states_recordings, widths, picture_shown, damaged_states, rewind_same, rewind_recordings,
         sound_heard, as_headless]

def main():
    if args.short and not args.names: args.names = [t.__name__ for t in SHORT]
    if args.list: print("\n".join(t.__name__ for t in TESTS if not args.short or t.__name__ in args.names)); return 0
    unknown = set(args.names) - {t.__name__ for t in TESTS}
    if unknown: sys.exit("no such test: " + " ".join(sorted(unknown)))
    for d in (OUT, SHOTS, OUT + "/logs", OUT + "/players"): os.makedirs(d, exist_ok=True)
    failed = 0
    for t in TESTS:
        if args.names and t.__name__ not in args.names: continue
        log, start = None, time.time()
        try: said, word = t(), "ok"
        except Failed as e: said, word = str(e), "FAILED"; failed += 1
        except Exception as e: said, word = "the test itself: %s: %s" % (type(e).__name__, e), "FAILED"; failed += 1
        print("%-6s %-20s %5.1f s  %s" % (word, t.__name__, time.time() - start, said or ""), flush=True)
    print("check_window: %s" % ("%d FAILED" % failed if failed else "all passed"), flush=True)
    if args.short:                                    # the picture itself, against Mesen2's (kept in build/video_ref; made once if they are not there)
        video = subprocess.run([sys.executable, os.path.join(HERE, "tools/check_video.py"), "--scenes", "title,room:1", "--jobs", "1", "--exe", HEADLESS]).returncode
        failed += video != 0
    return failed > 0

if __name__ == "__main__": sys.exit(main())

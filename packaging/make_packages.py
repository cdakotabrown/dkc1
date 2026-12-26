#!/usr/bin/env python3
"""Makes the packages for players: build/dist/dkc1-linux.tar.gz and dkc1-windows.zip.

  packaging/make_packages.py [--no-build] [--area NAME] [--jobs 2] [--wine] [--plant NAME]

Both hold the program (dkc1, dkc1.exe), a README for players and the licences of the code that is not ours, and nothing else. The game's data is not in them: the program
takes it out of the player's own ROM at the first start (docs/assets.md, "The asset files"). The program does hold the game's code, translated to C and compiled
(docs/packages.md, "What a program holds"): the user has decided that such a program may be packaged. Nothing here uploads anything; build/dist is ignored by git.
Before a package stays in build/dist this checks, and says NOT PACKAGED if one fails:
  1. packaging/leak_check.py: only the files a package may hold, nothing of the game's data in any form it knows, nothing of this computer or its user;
  2. a licence for each part by others that is linked in;
  3. the exe imports only DLLs that Windows has and opens no console window; the Linux program needs only glibc up to 2.34 and nothing else;
  4. no source file differs from what the programs were built from, or is newer than they are;
  5. each package, unpacked into a folder with a space and an accent, takes the ROM once and plays; then, in another folder and with no ROM, starts from its folder "assets"
     alone and plays the same game: the same asset files and the same memory on both systems. The exe runs on Windows itself when this is WSL (never if the player has files
     of this game in AppData there: the program would move them), with --wine or elsewhere under Wine: a test under Wine is NOT a test on Windows.

Builds: `make window` (pc/window.mk) into build/release-linux with a static SDL2 of its own (packaging/linux/build_sdl2.sh) and old_glibc.c, and into build/release-windows
with MinGW-w64, SDL2's MinGW release (both unpacked in build/, docs/packages.md) and the resources of packaging/windows. --area NAME: only that area's files from the tree,
the others as published (tools/stage.py). --plant NAME, the test of this script: see PLANTS; each must end in NOT PACKAGED (leaks: packaging/leak_check.py --plant).

After ../dkc2/packaging/make_packages.py and umihara-kawase/packaging/make_packages.py (same author, MIT)."""
import argparse, glob, gzip, hashlib, io, os, re, shutil, subprocess, sys, tarfile, tempfile, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import leak_check

os.environ["TMPDIR"] = tempfile.tempdir = os.path.join(TOP, "build/release-tmp")             # /tmp can be memory, and small
os.makedirs(tempfile.tempdir, exist_ok=True)
DIST = os.path.join(TOP, "build/dist")
LINUX, WINDOWS = "build/release-linux", "build/release-windows"
WINE = "build/release-wine"       # a prefix of its own: in one where dkc1 has been played before, the program goes on with the files it left in the user's folder
SDL_LINUX = "build/sdl2-linux"
WINDOWS_DLLS = set("""advapi32 comdlg32 comctl32 gdi32 imm32 kernel32 msvcrt ole32 oleaut32 opengl32 setupapi shell32 user32
                      version winmm ws2_32 dbghelp cfgmgr32""".split())
GLIBC = (2, 34)
WRAPS = """fmod fmodf hypot hypotf acosf asinf atan2f log10f sqrtf __isoc23_strtol __isoc23_strtoul __isoc23_strtoll __isoc23_strtoull
           __isoc23_vsscanf __isoc23_vfscanf __isoc23_sscanf __isoc23_fscanf""".split()
WHEN = (2026, 1, 1, 0, 0, 0)                          # the same input gives the same package
FLAGS = "-fno-strict-aliasing -fwrapv -ffile-prefix-map=%s=." % TOP
PLANTS = {"leak": "a sprite's picture in the Linux program", "path": "a path of this computer in the Windows program", "old-program": "a program older than its source",
          "no-licence": "a package without LakeSnes's licence", "library": "a program that needs a library of this system", "new-glibc": "a program that needs a glibc newer than 2.34"}


def fail(text):
    sys.exit("NOT PACKAGED: " + text)


def run(*command, **more):
    p = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace", cwd=TOP, **more)
    if p.returncode:
        fail("%s\n%s" % (" ".join(command), p.stdout[-3000:]))
    return p.stdout


def mingw():
    found = glob.glob(os.path.join(TOP, "build/mingw-root/usr"))
    if not found:
        fail("no MinGW-w64 in build/mingw-root (docs/packages.md)")
    return found[0]


def sdl_windows():
    found = glob.glob(os.path.join(TOP, "build/sdl2-mingw/SDL2-*/x86_64-w64-mingw32"))
    if not found:
        fail("no SDL2 for MinGW in build/sdl2-mingw (docs/packages.md)")
    return found[0]


def build(jobs, area):
    if not os.path.exists(os.path.join(TOP, SDL_LINUX, "lib/libSDL2.a")):
        fail("no static SDL2 in %s: run packaging/linux/build_sdl2.sh first" % SDL_LINUX)
    common = ["make", "-j" + jobs, "window", "AREA=" + area, "PC_CFLAGS=-O2 -Wall -Wno-unused " + FLAGS, "PC_GENFLAGS=-O1 -w " + FLAGS]
    os.makedirs(os.path.join(TOP, LINUX), exist_ok=True)
    os.makedirs(os.path.join(TOP, WINDOWS), exist_ok=True)
    run("gcc", "-std=c11", "-O2", "-U_FORTIFY_SOURCE", "-fno-builtin", "-c", "-o", LINUX + "/old_glibc.o", "packaging/linux/old_glibc.c")
    for program in LINUX + "/dkc1", WINDOWS + "/dkc1.exe":     # make does not know of old_glibc.o, the resources and the flags: link anew
        if os.path.exists(os.path.join(TOP, program)):
            os.remove(os.path.join(TOP, program))
    run(*common, "PCB=" + LINUX, "SDL_CONFIG=packaging/linux/sdl_config.sh",
        "PC_LDFLAGS=-s %s/old_glibc.o %s" % (LINUX, " ".join("-Wl,--wrap=" + w for w in WRAPS)))
    tools = mingw() + "/bin/x86_64-w64-mingw32-"
    run(tools + "windres", "--preprocessor=" + tools + "cpp-posix", "--preprocessor-arg=-xc", "--preprocessor-arg=-DRC_INVOKED",
        "-I", "packaging/windows", "-o", WINDOWS + "/resources.o", "packaging/windows/dkc1.rc")
    run(*common, "PCB=" + WINDOWS, "PC_CC=" + tools + "gcc-posix", "SDL_CONFIG=packaging/windows/sdl_config.sh", "PC_DEFS=-D__USE_MINGW_ANSI_STDIO=1",
        "PC_LDFLAGS=-s -static -mwindows %s/resources.o" % WINDOWS)


def sources(area):
    """(file as it is now, the copy a build used or None): what the programs are made from"""
    out = []
    owned = []
    if area:
        for line in open(os.path.join(TOP, "cfg/owners.txt")):
            f = line.split("#")[0].split()
            if f and f[0] == area:
                owned += f[1:]
        if not owned:
            fail("no area %s in cfg/owners.txt" % area)
    import fnmatch
    for folder in "c", "pc/src":
        names = {os.path.basename(p) for base in (TOP, os.path.join(TOP, "build/good")) for p in glob.glob(os.path.join(base, folder, "*.[ch])"[:-1]))}
        for name in sorted(names):
            f = folder + "/" + name
            mine = not area or any(fnmatch.fnmatch(f, p) for p in owned)
            now = os.path.join(TOP, f) if mine else os.path.join(TOP, "build/good", f)
            if not os.path.exists(now):
                continue                              # not in the tree any more, or not published yet: tools/stage.py leaves it out, too
            out.append((now, f))
    for p in sorted(glob.glob(os.path.join(TOP, "pc/3rd/*/*.[ch]")) + glob.glob(os.path.join(TOP, "build/pc/gen/*.c"))
                    + [os.path.join(HERE, f) for f in ("linux/old_glibc.c", "linux/sdl_config.sh", "windows/dkc1.rc", "windows/dkc1.manifest", "windows/sdl_config.sh")]
                    + [os.path.join(TOP, SDL_LINUX, "lib/libSDL2.a"), os.path.join(TOP, "pc/window.mk"), os.path.join(TOP, "Makefile")]):
        out.append((p, None))
    return out


def check_fresh(area, programs):
    """every program is newer than all it is made from, and the staged copies it was compiled from are what the sources are now"""
    for folder, program in programs:
        made = os.path.getmtime(program)
        for now, staged in sources(area):
            if staged:
                copy = os.path.join(TOP, folder, "s", staged)
                if staged == "pc/src/main.c":
                    continue                          # the headless program's
                if not os.path.exists(copy) or open(copy, "rb").read() != open(now, "rb").read():
                    fail("%s was built from another %s than there is now: build again (without --no-build)" % (os.path.relpath(program, TOP), staged))
                now = copy
            if (folder == LINUX and "/windows/" in now) or (folder == WINDOWS and ("/linux/" in now or SDL_LINUX in now)):
                continue
            if os.path.getmtime(now) > made:
                fail("%s is older than %s: build again (without --no-build)" % (os.path.relpath(program, TOP), os.path.relpath(now, TOP)))


def licences():
    """name in the package -> text, for everything that is linked in and not ours"""
    out = {}
    for folder in sorted(glob.glob(os.path.join(TOP, "pc/3rd/*/"))):
        name, texts = os.path.basename(folder[:-1]), [f for f in os.listdir(folder) if re.match(r"(?i)(licen[cs]e|copying|ofl)", f)]
        if not texts:
            fail("pc/3rd/%s has no licence file" % name)
        for t in texts:
            out[name + ("" if len(texts) == 1 else "-" + os.path.splitext(t)[0]) + ".txt"] = os.path.join(folder, t)
    out["dkc1.txt"] = os.path.join(TOP, "LICENSE")
    out["umihara-kawase.txt"] = os.path.join(TOP, "licences/umihara-kawase.txt")
    return {n: open(f, "rb").read() for n, f in out.items()}


def readme():
    """packaging/README-players.txt; a block "[GAME_X ... ]" stands only if pc/src/game_port.h has that feature, "[!GAME_X" only if not"""
    port = dict(re.findall(r"^#define (GAME_\w+) +([01])\b", open(os.path.join(TOP, "pc/src/game_port.h")).read(), re.M))
    text = open(os.path.join(HERE, "README-players.txt"), encoding="utf-8").read()
    text = re.sub(r"(?ms)^\[(!?)(GAME_\w+)\n(.*?)^\]\n", lambda m: m[3] if (port[m[2]] == "1") != bool(m[1]) else "", text)
    if "GAME_" in text:
        fail("README-players.txt: a block was not read")
    return text


def collect():
    linux = {"dkc1": open(os.path.join(TOP, LINUX, "dkc1"), "rb").read()}
    windows = {"dkc1.exe": open(os.path.join(TOP, WINDOWS, "dkc1.exe"), "rb").read()}
    for files, sdl in (linux, os.path.join(TOP, SDL_LINUX, "LICENSE.txt")), (windows, sdl_windows() + "/../LICENSE.txt"):
        if not os.path.exists(sdl):
            fail("SDL2's LICENSE.txt was not found at " + sdl)
        for name, text in licences().items():
            files["licences/" + name] = text
        files["licences/SDL2.txt"] = open(sdl, "rb").read()
    windows["licences/MinGW-w64.txt"] = open(os.path.join(mingw(), "share/doc/mingw-w64-common/copyright"), "rb").read()
    linux["README.txt"] = readme().encode()
    windows["README.txt"] = readme().replace("\n", "\r\n").encode("utf-8-sig")       # Notepad of older Windows
    for f in windows:
        if f.startswith("licences/"):
            windows[f] = windows[f].replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
    return linux, windows


def check_licences(files, program):
    wanted = {program, "README.txt", "licences/SDL2.txt", "licences/lakesnes.txt", "licences/umihara-kawase.txt", "licences/dkc1.txt"} | ({"licences/MinGW-w64.txt"} if program.endswith(".exe") else set())
    for name in sorted(wanted - set(files)):
        fail("%s is missing in the package of %s" % (name, program))


def check_programs(linux, windows):
    with tempfile.TemporaryDirectory() as d:
        a, b = os.path.join(d, "dkc1"), os.path.join(d, "dkc1.exe")
        open(a, "wb").write(linux["dkc1"]); open(b, "wb").write(windows["dkc1.exe"])
        dynamic = run("objdump", "-p", "-T", a)
        needed = re.findall(r"NEEDED\s+(\S+)", dynamic)
        odd = [n for n in needed if not re.match(r"(libc|libm|libdl|libpthread|librt|ld-linux.*)\.so", n)]
        if odd:
            fail("the Linux program needs " + ", ".join(odd))
        newest = max(tuple(map(int, v.split("."))) for v in re.findall(r"GLIBC_(\d+(?:\.\d+)+)", dynamic))
        if newest > GLIBC:
            late = sorted({l.split()[-1] for l in dynamic.splitlines() if "GLIBC_%s" % ".".join(map(str, newest)) in l})
            fail("the Linux program needs glibc %s (for %s)" % (".".join(map(str, newest)), ", ".join(late[:12])))
        if re.search(r"\b(RPATH|RUNPATH)\b", dynamic):
            fail("the Linux program has a search path for libraries in it")
        dlls = re.findall(r"DLL Name: (\S+)", run(mingw() + "/bin/x86_64-w64-mingw32-objdump", "-p", b))
        odd = [n for n in dlls if n.lower().removesuffix(".dll") not in WINDOWS_DLLS]
        if odd or not dlls:
            fail("the exe imports " + ", ".join(odd or ["nothing?"]))
        header = windows["dkc1.exe"]
        pe = int.from_bytes(header[0x3C:0x40], "little")
        if int.from_bytes(header[pe + 0x5C:pe + 0x5E], "little") != 2:
            fail("the exe would open a console window (not linked with -mwindows)")
    print("Linux: needs %s, glibc %s\nWindows: imports %s; no console window" % (" ".join(needed), ".".join(map(str, newest)), " ".join(sorted(set(dlls)))))


def write(linux, windows):
    os.makedirs(DIST, exist_ok=True)
    tar_path, zip_path = os.path.join(DIST, "dkc1-linux.tar.gz"), os.path.join(DIST, "dkc1-windows.zip")
    raw = io.BytesIO()
    with tarfile.open(fileobj=raw, mode="w") as t:
        for name, data in sorted(linux.items()):
            m = tarfile.TarInfo("dkc1/" + name)
            m.size, m.mode, m.mtime = len(data), 0o755 if name == "dkc1" else 0o644, 1767225600
            t.addfile(m, io.BytesIO(data))
    with open(tar_path, "wb") as f, gzip.GzipFile("", "wb", 9, f, 0) as g:
        g.write(raw.getvalue())
    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, data in sorted(windows.items()):
            m = zipfile.ZipInfo("dkc1/" + name, WHEN)
            m.compress_type, m.external_attr = zipfile.ZIP_DEFLATED, 0o644 << 16
            z.writestr(m, data)
    return tar_path, zip_path


def play(name, command, folder, env, actions, limit):
    try:
        p = subprocess.run(command, cwd=folder, env=dict(env, DKC1_ACTIONS=actions), timeout=limit, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    except subprocess.TimeoutExpired:
        fail("%s: still running after %d s" % (name, limit))
    text = p.stdout.decode(errors="replace")
    if p.returncode:
        fail("%s: exit status %d\n%s" % (name, p.returncode, text[-2000:]))
    return text


def in_windows(path):
    return subprocess.run(["wslpath", "-w", path], stdout=subprocess.PIPE, text=True, check=True).stdout.strip()


def windows_itself():
    """the folder this player's files of the game would be in on the Windows around this WSL; None if there is no such Windows"""
    if not shutil.which("wslpath") or not shutil.which("cmd.exe"):
        return None
    p = subprocess.run(["cmd.exe", "/c", "echo %APPDATA%"], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, cwd="/mnt/c" if os.path.isdir("/mnt/c") else TOP)
    there = p.stdout.strip()
    if p.returncode or ":" not in there:
        return None
    return os.path.join(subprocess.run(["wslpath", "-u", there], stdout=subprocess.PIPE, text=True).stdout.strip(), "dkc1")


def try_out(tar_path, zip_path, rom, limit, wine):
    """as a player would, but without a window: unpack, start with the ROM as argument; then the program and its folder "assets" in
    another folder, no ROM anywhere: through the title into the game, with keys. Memory and asset files must be the same on both systems"""
    keys = ",".join("%d:key=Return" % t for t in range(600, 1500, 90)) + ",1500:key+Right,1560:key=Z,1700:key-Right,1800:key=Return"
    actions = keys + ",2000:memory,2000:quit"
    memories = {}
    with tempfile.TemporaryDirectory(prefix="dkc1 é ") as d:
        with tarfile.open(tar_path) as t:
            t.extractall(os.path.join(d, "l"), filter="data")
        with zipfile.ZipFile(zip_path) as z:
            z.extractall(os.path.join(d, "w"))
        env = {k: v for k, v in os.environ.items() if not k.startswith("DKC1_") and k not in ("DISPLAY", "WAYLAND_DISPLAY", "NATIVE")}
        env.update(DKC1_FAST="1", DKC1_NEW="1", DKC1_LOG="1", DKC1_NO_DIALOG="1", SDL_AUDIODRIVER="dummy", SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                   WINEDEBUG="-all", WINEPREFIX=os.path.join(TOP, WINE), XDG_DATA_HOME=os.path.join(d, "data"), HOME=os.path.join(d, "home"))
        os.mkdir(env["HOME"])
        todo = [("Linux", [], "l", "dkc1", lambda p: p)]
        usual = None if wine else windows_itself()
        if usual:
            if os.path.exists(usual):
                fail("%s exists: this player has files of the game on this Windows, and the program would move them beside itself. Not started; use --wine" % usual)
            env["WSLENV"] = ":".join(k for k in env if k.startswith(("DKC1_", "SDL_"))) + ":DKC1_ACTIONS"          # WSL hands over only what is named here
            todo.append(("Windows itself", [], "w", "dkc1.exe", in_windows))
        elif shutil.which("wine"):
            todo.append(("Windows (under Wine, not on Windows)", ["wine"], "w", "dkc1.exe", lambda p: p))
            env["HOME"] = os.environ["HOME"]          # Wine wants the prefix's owner's home
            if not os.path.exists(os.path.join(TOP, WINE, "system.reg")):
                print("making the Wine prefix %s" % WINE)
                subprocess.run(["wineboot", "--init"], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
            if glob.glob(os.path.join(TOP, WINE, "drive_c/users/*/AppData/Roaming/dkc1/*")):
                fail("the Wine prefix %s has a player's files from before in AppData/Roaming/dkc1: the program would go on using those" % WINE)
        else:
            print("Windows: NOT RUN, there is no Windows and no Wine here")
        for name, before, folder, program, path in todo:
            first, second = os.path.join(d, folder, "dkc1"), os.path.join(d, folder, "other computer")
            os.chmod(os.path.join(first, program), 0o755)
            copy = shutil.copy(rom, os.path.join(d, "game é.sfc"))
            text = play(name, before + [os.path.join(first, program), path(copy)], first, env, "400:memory,400:quit", limit)
            os.unlink(copy)
            if not os.path.exists(os.path.join(first, "assets", "contents.txt")) or "assets: written" not in text or not re.search(r"memory: \w+, frame [1-9]", text):
                fail("%s: no assets/ in the program's folder, or no game:\n%s" % (name, text[-2000:]))
            left = [f for at, _, names in os.walk(os.path.join(d, folder)) for f in names if f.lower().endswith((".sfc", ".smc")) or os.path.getsize(os.path.join(at, f)) == 0x400000]
            if left:
                fail("%s: the program kept a copy of the ROM: %s" % (name, left))
            os.mkdir(second)
            shutil.copy(os.path.join(first, program), second)
            shutil.copytree(os.path.join(first, "assets"), os.path.join(second, "assets"))
            text = play(name, before + [os.path.join(second, program)], second, env, actions, limit)
            found = re.search(r"memory: (\w+), frame (\d+)", text)
            if not found or "start screen" in text or "trouble" in text or "failure" in text:
                fail("%s: does not play from assets/:\n%s" % (name, text[-2000:]))
            files = sorted(os.path.join(at, f) for at, _, names in os.walk(os.path.join(second, "assets")) for f in names)
            memories[name] = found.group(1), tuple((os.path.relpath(f, second), hashlib.sha1(open(f, "rb").read()).hexdigest()) for f in files)
            print("%s: wrote %d files from the ROM; elsewhere, without the ROM, played 2000 ticks with keys (frame %s, memory %s)"
                  % (name, len(files), found.group(2), found.group(1)))
        if usual and os.path.exists(usual):
            fail("the program left %s behind on this Windows" % usual)
    if len(set(memories.values())) > 1:
        fail("not the same files or memory on both systems")
    return list(memories)


def plant(what, linux, windows, rom):
    """spoils the package on purpose; the checks must refuse it"""
    if what == "leak":
        sprite = next(l.split() for l in open(os.path.join(TOP, "cfg/assets.txt")) if " sprite_picture " in l)
        at = (int(sprite[0], 16) & 0x3FFFFF) + 200
        linux["dkc1"] += rom[at:at + 200]
    elif what == "path":
        windows["dkc1.exe"] += (TOP + "/pc/src/sdl_main.c").encode()
    elif what == "no-licence":
        del windows["licences/lakesnes.txt"]
    elif what in ("library", "new-glibc"):
        with tempfile.TemporaryDirectory() as d:      # a program that wants the system's SDL2 beside it; the program as it was before old_glibc.c knew the function
            open(os.path.join(d, "p.c"), "w").write("#include <stdlib.h>\nint main(int n, char **a) { return (int)strtol(a[0], 0, 10); }\n" if what == "new-glibc" else "int main(void) { return 0; }\n")
            run("gcc", "-std=gnu23", "-s", "-o", os.path.join(d, "p"), os.path.join(d, "p.c"), *([] if what == "new-glibc" else ["-Wl,--no-as-needed", "-lSDL2"]))
            linux["dkc1"] = open(os.path.join(d, "p"), "rb").read()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--no-build", action="store_true", help="package what build/release-* holds")
    ap.add_argument("--area", default="", help="see above")
    ap.add_argument("--jobs", default="2")
    ap.add_argument("--limit", type=int, default=400, help="seconds for each start of a program")
    ap.add_argument("--wine", action="store_true", help="the exe under Wine also where there is a Windows")
    ap.add_argument("--plant", choices=sorted(PLANTS), help="spoil the packages on purpose: " + "; ".join("%s = %s" % i for i in PLANTS.items()))
    a = ap.parse_args()
    sys.stdout.reconfigure(line_buffering=True)
    rom_path = os.path.join(TOP, "baserom/game.sfc")
    if not os.path.exists(rom_path):
        fail("no ROM at baserom/game.sfc, so it cannot be checked that the packages contain nothing of it")
    game = leak_check.Game(rom_path)                  # it checks that this is the ROM
    if not a.no_build:
        build(a.jobs, a.area)
    programs = [(LINUX, os.path.join(TOP, LINUX, "dkc1")), (WINDOWS, os.path.join(TOP, WINDOWS, "dkc1.exe"))]
    for _, p in programs:
        if not os.path.exists(p):
            fail("there is no %s" % os.path.relpath(p, TOP))
    if a.plant == "old-program":
        saved = [(p, os.stat(p)) for _, p in programs]
        os.utime(programs[0][1], (1e9, 1e9))
    try:
        check_fresh(a.area, programs)
    finally:
        if a.plant == "old-program":
            for p, s in saved:
                os.utime(p, ns=(s.st_atime_ns, s.st_mtime_ns))
    linux, windows = collect()
    if a.plant:
        print("PLANTED: " + PLANTS[a.plant])
        plant(a.plant, linux, windows, game.rom)
    check_licences(linux, "dkc1")
    check_licences(windows, "dkc1.exe")
    check_programs(linux, windows)
    paths = write(linux, windows)
    try:
        for p in paths:
            found = leak_check.check_files(game, leak_check.contents(p))
            if found:
                fail("%s: %d findings, see above" % (os.path.basename(p), len(found)))
            print("%s: nothing of the game's data and nothing private found" % os.path.basename(p))
        if a.plant:
            fail("the planted fault was NOT noticed")
        systems = try_out(*paths, rom_path, a.limit, a.wine)
    except BaseException:
        for p in paths:
            if os.path.exists(p):
                os.remove(p)
        raise
    for p in paths:
        data = open(p, "rb").read()
        print("%s  %d bytes  sha256 %s" % (os.path.relpath(p, TOP), len(data), hashlib.sha256(data).hexdigest()))
    print("packaged: 2 packages, played on: %s" % ", ".join(systems))


if __name__ == "__main__":
    main()

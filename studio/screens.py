"""screens.py — whole screens: a piece of development/<name>/ that is a firmware of its own, <name>.ino on lib/Halo — one
screen, a game, a tool — with nothing of PopkaWatch in it (20 Dec 2026, the user: "projects that have little to do with the
studio: one separate screen, like the map").

Its sketch for one board — sketch(): the folder as it is, and what the studio adds beside it:
  src/halo_assets.h, .cpp   the fonts and the pictures of piece.json at this board's size, and PIECE_K — that size's share
                            of the screen it was drawn for ("made_for"); a halo.conf in its assets/ — as it stands
  popkastudio.cpp           (the board's) the answer to "hello", the computer's time after a Load, its time zone
In the page — page(): the same .ino compiled for the browser with engine/halo_web.cpp in place of the board's half of Halo,
as the studio's own engine (engine/build.sh), without the editor's calls: it draws, feels the finger, hears commands.

Nothing here knows a piece by name; which board, which way up and the compilers are studio.py's to say.
"""
import contextlib
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time
import zlib

import pieces

ASSETS = ("assets/halo.conf", "src/halo_assets.h", "src/halo_assets.cpp")  # (made here; the author's own header — only without fonts)
WHO = "popkastudio.cpp"
HALO = ("halo_draw.cpp", "halo_ui.cpp", "halo_list.cpp", "halo_nav.cpp", "halo_roll.cpp")  # (Halo's half that draws)
EXPORTS = "_main,_web_frame,_web_touch,_web_command,_web_rgba,_web_dirty,_web_clock_ms,_web_brightness,_web_display_on,_malloc,_free"
FLAGS = ["-ffast-math", "-std=gnu++17", "-Wno-everything"]  # (as on the board: "O3, fast-math"; the errors are enough)


class Wrong(RuntimeError):
    """What is wrong with the piece itself, for a person: one line."""


def _write(path, text):
    pieces._put(path, text.encode())


def _run(cmd, env, cwd):
    return subprocess.run(cmd, env=env, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace")


def blame(log):
    """The compiler's first error, as a person reads it: "tea.ino, line 21: use of undeclared identifier 'rol'"."""
    m = re.search(r"([^\s/\\:]+\.(?:ino|h|hpp|cpp|c|cc)):(\d+)(?::\d+)?:\s*(?:fatal )?error:\s*([^\n]+)", log)
    if m:
        return f"{m.group(1)}, line {m.group(2)}: {m.group(3).strip()}"
    m = re.search(r"undefined (?:symbol|reference to)[:\s]+([^\n]+)", log)
    if m:
        return f"it calls what is nowhere written: {m.group(1).strip()[:200]}"
    m = re.search(r"^.*\berror\b:?.*$", log, re.M)
    return m.group(0).strip()[:300] if m else ""


# ---------- The sketch ----------
def lines(p, k):
    """halo.conf's lines of piece.json's fonts and pictures, at this share of their sizes."""
    q = pieces.shlex.quote
    return [f"font  {key}  {q(f[0])}  {max(6, round(f[1] * k))}  {f[2]}" for key, f in p["fonts"].items()] + \
           [f"image {key}  {q(f[0])}  {max(1, round(f[1] * k))}" for key, f in p["images"].items()]


def sketch(p, to, k, le, root, py, who=None):
    """The piece's sketch in to/<its .ino's name>/ (arduino-cli wants the folder named so) → that folder. Written only
    where it changed: the compilers keep their work. who — {"board", "fw", "loaded", "tz"}: for a board (None — the page)."""
    at = os.path.join(to, p["main"][:-4])
    for old in os.listdir(to) if os.path.isdir(to) else []:
        if old != os.path.basename(at):  # (its .ino has another name now)
            shutil.rmtree(os.path.join(to, old), ignore_errors=True)
    own, crc = set(), 0
    for name in pieces.files_of(p["folder"]):
        if name in (pieces.PASSPORT, *pieces.PICTURES) or name.lower().endswith(".md"):
            continue
        with open(os.path.join(p["folder"], *name.split("/")), "rb") as f:
            data = f.read()
        own.add(name)
        if not name.endswith((".ino", ".cpp", ".c", ".cc", *pieces.HEADERS)):  # (what the fonts and pictures are made of)
            crc = zlib.crc32(data, zlib.crc32(name.encode(), crc))
        if name != ASSETS[0]:
            pieces._put(os.path.join(at, *name.split("/")), data)
    conf = ""
    with contextlib.suppress(OSError), open(os.path.join(p["folder"], *ASSETS[0].split("/")), encoding="utf-8") as f:
        conf = f.read().rstrip("\n") + "\n"
    conf += "".join(line + "\n" for line in lines(p, k))
    header = os.path.join(at, *ASSETS[1].split("/"))
    if conf.strip():
        tool = os.path.join(root, "tools/halo_assets.py")
        key = f"{crc:08x} {zlib.crc32(conf.encode()):08x} {int(le)} {k} {os.path.getmtime(tool):.0f}"
        mark = os.path.join(at, "assets", ".baked")
        have = ""
        with contextlib.suppress(OSError), open(mark, encoding="utf-8") as f:
            have = f.read()
        if have != key or not all(os.path.exists(os.path.join(at, *n.split("/"))) for n in ASSETS):
            _write(os.path.join(at, *ASSETS[0].split("/")), conf)
            r = _run([py, tool, at], {**os.environ, "PYTHONUTF8": "1", **({"HALO_PX_LE": "1"} if le else {})}, root)
            if r.returncode:
                last = [x for x in r.stdout.strip().splitlines() if x.strip()]
                raise Wrong("the fonts and pictures: " + (last[-1].strip()[:300] if last else "they were not made"))
            with open(header, "a", encoding="utf-8") as f:
                f.write(f"\n{_share(k)}")
            _write(mark, key)
        own.update(ASSETS)
    elif ASSETS[1] not in own:  # (no fonts, no pictures: the header all the same — a sketch may be about to have some)
        _write(header, f"#pragma once\n#include <Halo.h>\n\n{_share(k)}")
        own.add(ASSETS[1])
    if who:
        _write(os.path.join(at, WHO), _who(p, who))
        own.add(WHO)
    for name in pieces.files_of(at):
        if name not in own:
            os.remove(os.path.join(at, *name.split("/")))
    return at


def _share(k):
    return f"#define PIECE_K {pieces._float(k)}  // this screen against the one it was drawn for (piece.json \"made_for\")\n"


def _who(p, who):
    """popkastudio.cpp: what every firmware of ours answers the studio (PopkaWatch: hello.h, the command time). Made before
    setup(): a sketch with a command of the same name keeps its own."""
    q = json.dumps
    if not any("Halo.h" in pieces._read(os.path.join(p["folder"], *n.split("/"))) for n in pieces.files_of(p["folder"]) if n.endswith((".ino", ".cpp", *pieces.HEADERS))):
        # (not on Halo — Soft3D, lib/Soft3D/src/lcd4b_240.h: the words alone, it answers itself; Halo stays out of it)
        hello = f"POPKA 1 board={who['board']} fw={who['fw']} project=- piece={p['id']} rev=0 loaded={who['loaded']} live=0"
        return f"""// Generated by PopkaStudio (studio/screens.py) — do not edit by hand. Who this firmware is, its time zone.
extern const char popka_hello[], popka_tz[];
const char popka_hello[] = {q(hello)};
const char popka_tz[] = {q(who["tz"])};
"""
    return f"""// Generated by PopkaStudio (studio/screens.py) — do not edit by hand. Who this firmware is, the computer's time.
#include <Halo.h>
#include <sys/time.h>
#include <time.h>

static const struct PopkaStudio {{
  PopkaStudio() {{
    setenv("TZ", {q(who["tz"])}, 1), tzset();
    halo_command("hello", [](const char *) {{
      LOG("POPKA 1 board=%s fw=%s project=- piece=%s rev=0 loaded=%s live=0\\n", {q(who["board"])}, {q(who["fw"])}, {q(p["id"])}, {q(who["loaded"])});
    }});
    halo_command("time", [](const char *a) {{
      const long long t = atoll(a);
      if (t < 1735689600) return;
      const timeval tv = {{(time_t)t, 0}};
      settimeofday(&tv, nullptr);
      LOG("time: set by the computer\\n");
    }});
  }}
}} popkastudio;
"""


# ---------- The page's engine of a whole screen ----------
locks, locks_lock = {}, threading.Lock()


def told(at):
    """What was built there last: {"stamp", "js", "error", "at"} ({} — nothing yet)."""
    try:
        with open(os.path.join(at, "screen.json"), encoding="utf-8") as f:
            out = json.load(f)
        return out if isinstance(out, dict) else {}
    except (OSError, ValueError):
        return {}


def sources(root):
    """What such an engine is made of besides the piece."""
    return [os.path.join(root, *x.split("/")) for x in ("studio/screens.py", "studio/engine/halo_web.cpp", "tools/halo_assets.py")] + \
        glob.glob(os.path.join(root, "studio/engine/shim/*")) + glob.glob(os.path.join(root, "lib/Halo/src/*.*")) + glob.glob(os.path.join(root, "lib/Soft3D/src/**/*.h"), recursive=True)


def fresh(at, p, root=None):
    """Is the one there this piece as it is now (root — and as new as Halo itself)?"""
    was = told(at)
    if was.get("stamp") != p["stamp"] or not (was.get("error") or os.path.exists(os.path.join(at, was.get("js") or "-"))):
        return False
    return not root or was.get("at", 0) >= max(os.path.getmtime(f) for f in sources(root))


def page(p, v, at, root, py, env):
    """The piece compiled for the page, for this board's way up v, into the folder at → told(at). One build at a time;
    every build's files have a number of their own: a page that is loading one gets all of it."""
    with locks_lock:
        lock = locks.setdefault(at, threading.Lock())
    with lock, pieces.alone(at):
        if fresh(at, p, root):
            return told(at)
        started, n = time.time(), 0
        for f in glob.glob(os.path.join(at, "screen-*.js")):
            m = re.fullmatch(r"screen-(\d+)\.js", os.path.basename(f))
            n = max(n, int(m.group(1)) if m else 0)
        name, error = f"screen-{n + 1}", ""
        try:
            _compile(p, v, at, name, root, py, env)
        except Wrong as e:
            error = str(e)
        was = told(at)
        now = {"stamp": p["stamp"], "js": was.get("js", "") if error else name + ".js", "error": error, "at": started}
        os.makedirs(at, exist_ok=True)
        _write(os.path.join(at, "screen.json"), json.dumps(now, ensure_ascii=False) + "\n")
        keep = {now["js"][:-3], (was.get("js") or "")[:-3]}
        for f in glob.glob(os.path.join(at, "screen-*.js")) + glob.glob(os.path.join(at, "screen-*.wasm")):
            if os.path.splitext(os.path.basename(f))[0] not in keep:
                with contextlib.suppress(OSError):
                    os.remove(f)
        return now


def _compile(p, v, at, name, root, py, env):
    side = min(v["w"], v["h"])
    folder = sketch(p, os.path.join(at, "sketch"), pieces.fit(p, side), v.get("px") == "le", root, py)
    halo, engine = os.path.join(root, "lib/Halo/src"), os.path.join(root, "studio/engine")
    wrap = os.path.join(at, "wrap.cpp")
    _write(wrap, f'#include <Arduino.h>\n#include "{os.path.join(folder, p["main"]).replace(os.sep, "/")}"\n')
    cpp = [os.path.join(folder, *n.split("/")) for n in pieces.files_of(folder) if n.endswith((".cpp", ".c", ".cc"))
           and ("/" not in n or n.startswith("src/"))]  # (as Arduino: the folder's own, and src/ with all in it)
    inc = [f"-I{d}" for d in (os.path.join(engine, "shim"), halo, os.path.join(root, "lib/ArduinoJson/src"), os.path.join(root, "lib/Soft3D/src"), folder)]
    flags = FLAGS + inc + [f"-D{d}" for d in v.get("engine_defines", v.get("defines", []))]
    em = shutil.which("em++", path=env.get("PATH")) or "em++"
    objs = _halo(os.path.join(os.path.dirname(os.path.dirname(at)), ".halo"), v, root, em, env, halo, engine)
    out = os.path.join(at, "new")
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    r = _run([em, "-O2", *flags, *cpp, wrap, *objs, "-sMODULARIZE=1", "-sEXPORT_ES6=1", "-sEXPORT_NAME=createHalo", "-sENVIRONMENT=web,node",
              "-sALLOW_MEMORY_GROWTH=1", "-sINITIAL_MEMORY=33554432", "-sSTACK_SIZE=1048576", f"-sEXPORTED_FUNCTIONS={EXPORTS}",
              "-sEXPORTED_RUNTIME_METHODS=HEAPU8,stringToNewUTF8,UTF8ToString", "-o", os.path.join(out, name + ".js")], env, root)
    if r.returncode:
        raise Wrong(blame(r.stdout) or "it did not build for the page")
    for ext in (".wasm", ".js"):
        os.replace(os.path.join(out, name + ext), os.path.join(at, name + ext))
    shutil.rmtree(out, ignore_errors=True)


def _halo(at, v, root, em, env, halo, engine):
    """Halo's own files, compiled once for a board's way up (they are most of the work): the next builds take them."""
    defines = v.get("engine_defines", v.get("defines", []))
    at = os.path.join(at, f"{zlib.crc32(' '.join(defines).encode()):08x}")
    srcs = [os.path.join(engine, "halo_web.cpp"), *(os.path.join(halo, f) for f in HALO)]
    objs = [os.path.join(at, os.path.basename(s) + ".o") for s in srcs]
    with locks_lock:
        lock = locks.setdefault(at, threading.Lock())
    with lock, pieces.alone(at):
        newest = max(os.path.getmtime(f) for f in sources(root))
        if all(os.path.exists(o) and os.path.getmtime(o) >= newest for o in objs):
            return objs
        os.makedirs(at, exist_ok=True)
        flags = ["-O3", *FLAGS, f"-I{os.path.join(engine, 'shim')}", f"-I{halo}", *(f"-D{d}" for d in defines)]
        work = [subprocess.Popen([em, "-c", *flags, s, "-o", o + ".new"], env=env, cwd=root, stdout=subprocess.PIPE,
                                 stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace") for s, o in zip(srcs, objs)]
        logs = [w.communicate()[0] for w in work]
        for w, log, o in zip(work, logs, objs):
            if w.returncode:
                raise RuntimeError("Halo did not build for the page: " + (blame(log) or log[-500:]))
            os.replace(o + ".new", o)
    return objs


if __name__ == "__main__":
    sys.exit(__doc__)

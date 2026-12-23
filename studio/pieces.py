"""pieces.py — what people make with PopkaStudio: every piece in a folder of its own, development/<name>/, and not a line of
it in the studio's files — so an update of the studio has nothing of theirs to break, and a piece goes from one person to
another (and to GitHub) as a folder (20 Dec 2026, the user's word).

A folder's passport — piece.json; what it is — by its main file:
  piece.h        "layer"    a widget, a clock: a layer on any screen (Home → Development); firmware/PopkaWatch/piece.h
  <name>.ino     "screen"   a whole firmware of its own on lib/Halo: one screen, a game, a tool
  project.json   "project"  a ready project of the studio
Where they are looked for — FOLDERS of studio.py: the person's own folder first (outside the studio: an update never
touches it), then the ones that came with PopkaStudio. DEVELOPMENT.md tells people (and their AI assistants) how to make one.

Here: the passports read and checked, a layer's numbers packed for the board, and what goes into the sketch (pieces_in.h,
the fonts' lines). Nothing here runs a piece's code or trusts its passport: a broken one is listed with what is wrong.
"""
import contextlib
import json
import os
import re
import shlex
import shutil
import time
import zlib

ID = re.compile(r"[a-z0-9][a-z0-9-]{0,31}")
STAGES = ("mine", "trial", "ready")  # (only with its author; with everybody, on the shelf Development; on its own shelf)
PASSPORT, LAYER, PROJECT = "piece.json", "piece.h", "project.json"
HEADERS = (".h", ".hpp", ".inc", ".ipp")
PICTURES = ("picture.png", "picture.webp", "picture.jpg")
WORDS, BITS = 3, 24  # (FaceLayer p, p2, p3: a float holds 24 bits exactly — and Live sends them as they are)
TEXT_ROOM = (191, 39)  # (bytes: engine/studio_api.h st_long, st_text)
BIGGEST = 400  # px, a font — the passport's, and baked at a layer's size
# Names a field, a font or a picture can't have: Piece's own words (piece.h: inside a piece they would mean something
# else; tools/test_studio.py checks this list against it) and C++'s
TAKEN = set("""start frame paint tap grabs grabs_bottom drag command items color number on choice words ms still now clock battery
charging weather steps russian preview screen_w screen_h size mix circle pill ring arc text roll image width px py scale shown tinted
changed covers share later waits finish fw make
int float bool char void short long double signed unsigned auto const static struct class enum union if else for while do
switch case default break continue return new delete this true false nullptr template typename using namespace virtual
override final public private protected friend operator sizeof inline extern volatile register goto try catch throw and or not
xor constexpr explicit mutable typedef min max abs sin cos tan sqrt pow round floor ceil time log exp""".split())
NAME = re.compile(r"[a-z][a-z0-9_]{0,23}")
LETTERS, DIGITS = "@wght=620,wdth=104,ROND=100", "@wght=660,ROND=100"  # (the interface's look: one for everything)


class Bad(ValueError):
    """What is wrong with a piece, for a person: one line."""


def _read(path, limit=2 << 20):
    with open(path, encoding="utf-8", errors="replace") as f:
        return f.read(limit)


def files_of(folder):
    """Its files, by their paths in it — nothing hidden, no links out of it, nothing over 8 MB."""
    out = []
    for d, dirs, names in os.walk(folder):
        dirs[:] = sorted(x for x in dirs if not x.startswith(".") and x not in ("build", "__pycache__"))
        for n in sorted(names):
            p = os.path.join(d, n)
            if not n.startswith(".") and not os.path.islink(p) and os.path.isfile(p) and os.path.getsize(p) < 8 << 20:
                out.append(os.path.relpath(p, folder).replace(os.sep, "/"))
    return out


def stamp_of(folder):
    """A number of what is in it: another one — something changed (its picture and its README aside: nothing is built of
    them). Windows' line ends count as the others': git may write them, and the engine that came was built without."""
    crc = 0
    for name in files_of(folder):
        if name in PICTURES or name.lower().endswith(".md"):
            continue
        with open(os.path.join(folder, name), "rb") as f:
            data = f.read()
        if name.lower().endswith((*HEADERS, ".ino", ".cpp", ".c", ".cc", ".json", ".txt", ".conf", ".svg")):
            data = data.replace(b"\r\n", b"\n")
        crc = zlib.crc32(data, zlib.crc32(name.encode(), crc))
    return f"{crc:08x}"


@contextlib.contextmanager
def alone(folder):
    """One program at a time builds in this folder: the studio, and `popkastudio check` beside it (an AI assistant runs it
    while the page is open). The lock goes by itself with a program that was closed."""
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, ".lock"), "a+b") as f:
        if os.name == "nt":
            import msvcrt
            while True:
                try:
                    f.seek(0)
                    msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1)
                    break
                except OSError:
                    time.sleep(0.2)
        else:
            import fcntl
            fcntl.flock(f, fcntl.LOCK_EX)
        try:
            yield
        finally:
            if os.name == "nt":
                f.seek(0)
                with contextlib.suppress(OSError):
                    msvcrt.locking(f.fileno(), msvcrt.LK_UNLCK, 1)


# ---------- The passport ----------
def _text(v, n):
    return " ".join(str(v if v is not None else "").split())[:n]


def _cut(v, n):  # (by bytes: the firmware's room)
    v = "".join(c for c in str(v) if c >= " ")
    while len(v.encode()) > n:
        v = v[:-1]
    return v


def _color(v):
    return isinstance(v, str) and bool(re.fullmatch(r"#[0-9a-fA-F]{6}", v))


def _near(f, v):
    """A number at the nearest step of its field."""
    n = round((min(max(float(v), f["min"]), f["max"]) - f["min"]) / f["step"])
    v = round(f["min"] + n * f["step"], 6)
    return int(v) if v == int(v) else v


def _named(key, what, used):
    if not NAME.fullmatch(str(key)):
        raise Bad(f"{what} can’t be called “{key}”: small letters, digits and _")
    if key in TAKEN or key in used:
        raise Bad(f"{what} can’t be called “{key}”: the word is taken")
    used.add(key)


def _fields(raw, used):
    """{"speed": {"number": 1, "min": 0, "max": 3, "step": 0.1}, "dot": {"color": "#FFB547"}, "ticks": {"switch": true},
    "style": {"choice": "thin", "of": ["thin", "thick"]}, "title": {"text": "breathe"}} → a list, each with its place in
    FaceLayer's numbers: slot (a color's 0..2, a text's 0..1) or word, shift, bits."""
    if not isinstance(raw, dict):
        raise Bad('fields are {"name": {…}, …}')
    out, colors, texts, room = [], 0, 0, [BITS] * WORDS

    def place(f, bits):
        for w in range(WORDS):
            if room[w] >= bits:
                f.update(word=w, shift=BITS - room[w], bits=bits)
                room[w] -= bits
                return
        raise Bad(f"too many numbers, switches and choices: no room for “{f['key']}” (a bigger step takes less)")

    for key, v in raw.items():
        _named(key, "a field", used)
        kind = next((k for k in ("color", "number", "switch", "choice", "text") if isinstance(v, dict) and k in v), None)
        if not kind:
            raise Bad(f"the field “{key}” is a color, a number, a switch, a choice or a text")
        f = {"key": key, "kind": kind, "name": _text(v.get("name"), 24) or key.replace("_", " ").capitalize()}
        if kind == "color":
            if not _color(v["color"]):
                raise Bad(f"the color “{key}” is written as \"#FFB547\"")
            if colors == 3:
                raise Bad("three colors at most")
            f.update(value=v["color"].upper(), slot=colors)
            colors += 1
        elif kind == "text":
            if texts == 2:
                raise Bad("two texts at most")
            f.update(value=_cut(v["text"], TEXT_ROOM[texts]), slot=texts)
            texts += 1
        elif kind == "switch":
            f["value"] = bool(v["switch"])
            place(f, 1)
        elif kind == "choice":
            of = [_text(x, 24) for x in v["of"]] if isinstance(v.get("of"), list) else []
            if not 2 <= len(of) <= 16 or len(set(of)) != len(of) or "" in of:
                raise Bad(f"the choice “{key}” has \"of\": 2 to 16 different words")
            f.update(of=of, value=v["choice"] if v["choice"] in of else of[0])
            place(f, (len(of) - 1).bit_length())
        else:
            try:
                lo, hi, value = float(v.get("min", 0)), float(v.get("max", 100)), float(v["number"])
                step = float(v.get("step", 1 if hi - lo >= 20 else 0.1 if hi - lo >= 2 else 0.01))
                n = round((hi - lo) / step) if step > 0 and hi > lo else 0
            except (TypeError, ValueError, OverflowError):
                raise Bad(f"the number “{key}” has a number, min, max and step") from None
            if not 1 <= n < 1 << BITS:
                raise Bad(f"the number “{key}” goes from min to a bigger max by a step over 0")
            f.update(min=lo, max=round(lo + n * step, 6), step=step, unit=_text(v.get("unit"), 8))
            f["value"] = _near(f, value)
            place(f, int(n).bit_length())
        out.append(f)
    return out


def _font(folder, name, line):
    """"22 latin", "Orbitron.ttf 40 digits \\":\\" @wght=700" → [the file, its size, the rest of halo.conf's line]. The short
    one — the interface's own letters (Google Sans Flex, its weight); a .ttf of the piece's folder — from there."""
    try:
        shlex.split(str(line))
    except ValueError:
        raise Bad(f"the font “{name}”: a quote is not closed") from None
    t = str(line).split(None, 1)
    if t and re.fullmatch(r"\d+", t[0]):
        t = ["GoogleSansFlex.ttf", str(line).strip()]
    m = re.fullmatch(r"(\d+)\s+(\S.*)", t[1].strip()) if len(t) == 2 else None
    if not m or not t[0].lower().endswith((".ttf", ".otf")):
        raise Bad(f"the font “{name}” is written as \"22 latin\" or \"File.ttf 40 digits\"")
    file, size, rest = t[0], int(m.group(1)), m.group(2)
    if not 6 <= size <= BIGGEST:
        raise Bad(f"the font “{name}” is 6 to {BIGGEST} px")
    if file == "GoogleSansFlex.ttf" and not re.search(r"(^|\s)@", rest):
        rest += "  " + (LETTERS if re.search(r"\b(latin|cyrillic|lower|upper)\b", rest) else DIGITS)
    if file == "GoogleSansFlex.ttf" and "+else=" not in rest and re.search(r"\bcyrillic\b|[\u0400-\u04ff]", rest):
        m = re.search(r"wght=(\d+)", rest)  # (it has no Russian letters: Nunito's, a step heavier — studio.py cyrillic())
        rest += f"  +else=Nunito.ttf:{min(1000, max(200, round(int(m.group(1) if m else 620) * 1.15 / 50) * 50))}"
    if "/" in file or "\\" in file or os.path.isfile(os.path.join(folder, file)):
        if file.replace("\\", "/") not in files_of(folder):
            raise Bad(f"the font “{name}”: no {file} in the folder")
        file = os.path.join(os.path.abspath(folder), *file.replace("\\", "/").split("/"))
    return [file, size, rest]


def _image(folder, name, line, names):
    """"ship.png" or "ship.png 120" (its width on the screen, px) → [the file, the width]."""
    t = str(line).rsplit(None, 1)
    file, width = (t[0], int(t[1])) if len(t) == 2 and t[1].isdigit() else (str(line).strip(), 0)
    if file not in names:
        raise Bad(f"the picture “{name}”: no {file} in the folder")
    path = os.path.join(os.path.abspath(folder), *file.split("/"))
    if not width:
        from PIL import Image
        try:
            with Image.open(path) as im:
                width = im.size[0]
        except OSError:
            raise Bad(f"the picture “{name}”: {file} can’t be read") from None
    if not 1 <= width <= 1280:
        raise Bad(f"the picture “{name}” is up to 1280 px wide")
    return [path, width]


def _boards(v, boards):
    """"all", "round", "rect", "amoled206" or a list of them → the boards' ids (None — all)."""
    items = [v] if isinstance(v, str) else v
    if not isinstance(items, list) or not items or not all(isinstance(x, str) for x in items):
        raise Bad('boards are "all", "round", "rect" or their ids: ["amoled206"]')
    if "all" in items:
        return None
    out, known = [], {b["id"] for b in boards}
    for x in items:
        if x in ("round", "rect"):
            out += [b["id"] for b in boards if (b.get("shape") == "round") == (x == "round")]
        elif x in known or not known:
            out.append(x)
        else:
            raise Bad(f"there is no board “{x}”")
    return list(dict.fromkeys(out))


def read(folder, boards=()):
    """A piece from its folder, checked: what the page and the sketch need of it. Broken — with "error" (its name is there
    all the same: it must be seen to be repaired)."""
    pid = os.path.basename(os.path.normpath(folder)).lstrip("_")  # (_starter — what a new one is made from: on no shelf)
    p = {"id": pid, "name": pid.replace("-", " ").capitalize(), "about": "", "author": "", "form": "", "stage": "mine", "boards": None,
         "fields": [], "fonts": {}, "images": {}, "at": [0, 0], "made_for": 0, "way": "", "shelf": "", "ru": {}, "picture": "",
         "main": "", "of": "", "folder": os.path.abspath(folder), "stamp": "", "error": ""}
    where = PASSPORT
    try:
        names = files_of(folder)
        p["stamp"] = stamp_of(folder)
        p["picture"] = next((n for n in PICTURES if n in names), "")
        ino = [n for n in names if n.endswith(".ino") and "/" not in n]
        p["main"] = ino[0] if ino else LAYER if LAYER in names else PROJECT if PROJECT in names else ""
        p["form"] = "screen" if ino else {LAYER: "layer", PROJECT: "project"}.get(p["main"], "")
        if not ID.fullmatch(pid):
            where = ""
            raise Bad("a folder’s name is small letters, digits and -, up to 32")
        try:
            raw = json.loads(_read(os.path.join(folder, PASSPORT))) if PASSPORT in names else {}
        except ValueError as e:
            raise Bad(str(e)) from None
        if not isinstance(raw, dict):
            raise Bad("it is {…}")
        p["name"] = _text(raw.get("name"), 40) or p["name"]
        p["about"], p["author"], p["shelf"] = _text(raw.get("about"), 200), _text(raw.get("author"), 60), _text(raw.get("shelf"), 24)
        ru = raw.get("ru") if isinstance(raw.get("ru"), dict) else {}
        words = ru.get("words") if isinstance(ru.get("words"), dict) else {}
        p["ru"] = {"name": _text(ru.get("name"), 40), "about": _text(ru.get("about"), 200),
                   "words": {_text(k, 40): _text(v, 40) for k, v in words.items()}}
        if raw.get("stage", "mine") not in STAGES:
            raise Bad(f"stage is one of {', '.join(STAGES)}")
        p["stage"] = raw.get("stage", "mine")
        p["boards"] = _boards(raw.get("boards", "all"), boards)
        if isinstance(raw.get("project"), str) and not p["main"]:  # (the author's own project, by its id: studio.py finds it)
            p["main"], p["form"], p["of"] = PROJECT, "project", _text(raw["project"], 48)
        if len(ino) > 1:
            where = ""
            raise Bad("one .ino in a folder, not more")
        if not p["form"]:
            where = ""
            raise Bad(f"no {LAYER}, .ino or {PROJECT} in the folder")
        if p["form"] in ("layer", "screen"):
            used = set()
            if p["form"] == "layer":
                p["fields"] = _fields(raw.get("fields") or {}, used)
            for key, line in (raw.get("fonts") or {}).items():
                _named(key, "a font", used)
                p["fonts"][key] = _font(folder, key, line)
            for key, line in (raw.get("images") or {}).items():
                _named(key, "a picture", used)
                p["images"][key] = _image(folder, key, line, names)
            if raw.get("made_for") is not None:
                if not isinstance(raw["made_for"], (int, float)) or not 60 <= raw["made_for"] <= 2000:
                    raise Bad("made_for is the shorter side of the screen it was drawn for, px")
                p["made_for"] = int(raw["made_for"])
            p["way"] = _text(raw.get("way"), 24)  # (a screen's: which way up its board stands — a passport's orientation)
            if p["form"] == "screen" and not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_.-]{0,62}\.ino", ino[0]):
                where = ""
                raise Bad(f"{ino[0]}: its name is letters, digits, - and _")
        if p["form"] == "layer":
            at = raw.get("at", [0, 0])
            if not isinstance(at, list) or len(at) != 2 or not all(isinstance(x, (int, float)) and -0.5 <= x <= 0.5 for x in at):
                raise Bad("at is its place from the screen’s middle in parts of the screen: [0, 0.25]")
            p["at"] = [float(x) for x in at]
            where = ""
            odd = next((n for n in names if n.endswith((".cpp", ".c", ".cc", ".cxx", ".S"))), None)
            if odd:
                raise Bad(f"{odd}: a piece is {LAYER} and other .h files — its code goes into them")
            where = LAYER
            code = re.sub(r"//[^\n]*|/\*.*?\*/", "", _read(os.path.join(folder, LAYER)), flags=re.S)
            if not re.search(r"^\s*PIECE\s*\(\s*\w+\s*\)", code, re.M):
                raise Bad("no PIECE(…) line at its end")
    except Bad as e:
        p["error"] = f"{where}: {e}" if where else str(e)
    except OSError as e:
        p["error"] = f"{os.path.basename(str(e.filename or folder))}: {e.strerror}"
    return p


def fits(p, board):
    return p["boards"] is None or board in p["boards"]


def fit(p, side):
    """The size a new layer of it has on a screen whose shorter side is this: as on the one it was drawn for."""
    return round(side / p["made_for"], 2) if p["made_for"] else 1


_seen = {}  # (folder, how many boards) -> (its files' times and sizes, the piece)


def scan(folders, boards=()):
    """{id: piece} of these folders [(path, is it the person's own)] — the first one's wins (one's own piece over a
    shipped one of the same name). Read again only what changed."""
    out = {}
    for root, mine in folders:
        try:
            names = sorted(os.listdir(root))
        except OSError:
            continue
        for name in names:
            folder = os.path.join(root, name)
            if name.startswith((".", "_")) or name in out or not os.path.isdir(folder):
                continue
            try:
                look = tuple((f, s.st_mtime_ns, s.st_size) for f in files_of(folder) for s in [os.stat(os.path.join(folder, f))])
            except OSError:  # (a file went while it was looked at: the next time)
                look = None
            if look == ():
                continue  # (an empty folder: not a piece yet)
            key = (folder, len(boards))
            if look is None or key not in _seen or _seen[key][0] != look:
                _seen[key] = (look, read(folder, boards))
            times = {f: t / 1e9 for f, t, _ in look or ()}
            out[name] = {**_seen[key][1], "mine": mine, "edited": max((t for f, t in times.items() if f not in PICTURES), default=0),
                         "pictured": times.get(_seen[key][1]["picture"], 0)}
    return out


# ---------- A layer of the project that is a piece ----------
def values(p, raw):
    """Its fields' values from the project, checked; not set there — the passport's."""
    raw = raw if isinstance(raw, dict) else {}
    out = {}
    for f in p["fields"]:
        v = raw.get(f["key"], f["value"])
        if f["kind"] == "color":
            v = v.upper() if _color(v) else f["value"]
        elif f["kind"] == "text":
            v = _cut(v, TEXT_ROOM[f["slot"]]) if isinstance(v, str) else f["value"]
        elif f["kind"] == "switch":
            v = bool(v)
        elif f["kind"] == "choice":
            v = v if v in f["of"] else f["value"]
        else:
            try:
                v = _near(f, v)
            except (TypeError, ValueError, OverflowError):
                v = f["value"]
        out[f["key"]] = v
    return out


def numbers(p, vals):
    """What FaceLayer carries for them: the colors c, c2, c3; the texts t, u; p, p2, p3 — the rest, packed (piece.h reads
    them; js/pieces.js pieceNumbers — the same for the page)."""
    c, t, w = [0, 0, 0], ["", ""], [0] * WORDS
    for f in p["fields"]:
        v = vals[f["key"]]
        if f["kind"] == "color":
            c[f["slot"]] = int(v[1:], 16)
        elif f["kind"] == "text":
            t[f["slot"]] = v
        else:
            n = int(v) if f["kind"] == "switch" else f["of"].index(v) if f["kind"] == "choice" else round((v - f["min"]) / f["step"])
            w[f["word"]] |= n << f["shift"]
    return {"c": c[0], "c2": c[1], "c3": c[2], "t": t[0], "u": t[1], "p": w[0], "p2": w[1], "p3": w[2]}


# ---------- Into a sketch: pieces_in.h, the folders beside it, the fonts' lines ----------
def c_name(pid):
    return "pc_" + pid.replace("-", "_")


def share_of(p, k):
    """Its fonts and pictures are baked at the size its layer has (k), so nothing is stretched on the board — as far as
    the biggest font goes."""
    top = max([f[1] for f in p["fonts"].values()] + [w / 3 for _, w in p["images"].values()] + [1])
    return round(min(max(float(k), 0.2), BIGGEST / top), 3)


def conf(pieces, shares):
    """halo.conf's lines of their fonts and pictures."""
    out = []
    for p in pieces:
        s = shares.get(p["id"], 1)
        out += [f"font  {c_name(p['id'])}_{k}  {shlex.quote(f[0])}  {max(6, round(f[1] * s))}  {f[2]}" for k, f in p["fonts"].items()]
        out += [f"image {c_name(p['id'])}_{k}  {shlex.quote(f[0])}  {max(1, round(f[1] * s))}" for k, f in p["images"].items()]
    return out


def _float(v):
    s = format(float(v), ".9g")
    return (s if re.search(r"[.e]", s) else s + ".0") + "f"


def header(pieces, shares, at):
    """pieces_in.h: each piece in a namespace of its own, with its fonts, pictures and fields by their names in piece.json —
    and the table of them all. at — the folder with their files, beside it."""
    h = ["// Generated by PopkaStudio (studio/pieces.py) — do not edit by hand. The pieces in this firmware (piece.h)."]
    for p in pieces:
        ns = c_name(p["id"])
        h += ["", f"// development/{p['id']}"]
        seen, macros = [], []  # (the system's own headers — ahead of its namespace: inside it their second time is nothing;
        for name in files_of(p["folder"]):  # its macros end with it: they are no other piece's, nor the firmware's)
            if name.endswith(HEADERS):
                text = _read(os.path.join(p["folder"], name))
                seen += re.findall(r"^\s*#\s*include\s*(<[^>\n]+>)", text, re.M)
                macros += re.findall(r"^\s*#\s*define\s+([A-Za-z_]\w*)", text, re.M)
        seen, macros = dict.fromkeys(seen), dict.fromkeys(macros)
        for inc in seen:
            h += [f"#if __has_include({inc})", f"#include {inc}", "#endif"]
        for m in macros:
            h += [f'#pragma push_macro("{m}")', f"#undef {m}"]
        h += [f"extern const HaloFont {ns}_{k};" for k in p["fonts"]] + [f"extern const HaloImage {ns}_{k};" for k in p["images"]]
        # (the unnamed one inside: its code is this file's own. Without it a function written in a class is the linker's to
        # merge, GCC keeps the copies it makes of its helpers in their caller's group, and a group has one pool of constants:
        # in a big firmware — PopkaWatch with two pieces, 22 Dec 2026 — the pool lay by the first of them, further from the
        # last than the 256 KB an l32r reaches: "dangerous relocation: l32r: literal target out of range")
        h += [f"namespace {ns} {{", "namespace {"]
        h += [f"static constexpr const HaloFont &{k} = {ns}_{k};" for k in p["fonts"]]
        h += [f"static constexpr const HaloImage &{k} = {ns}_{k};" for k in p["images"]]
        for f in p["fields"]:
            kind, at_ = f["kind"], f"{{{f.get('word')}, {f.get('shift')}"
            h.append({"color": f"static constexpr PieceColor {f['key']}{{{f.get('slot')}}};",
                      "text": f"static constexpr PieceWords {f['key']}{{{f.get('slot')}}};",
                      "switch": f"static constexpr PieceSwitch {f['key']}{at_}}};",
                      "choice": f"static constexpr PieceChoice {f['key']}{at_}, {f.get('bits')}}};",
                      "number": f"static constexpr PieceNumber {f['key']}{at_}, {f.get('bits')}, "
                                f"{_float(f.get('min', 0))}, {_float(f.get('step', 0))}}};"}[kind])
        h += [f'#include "{at}/{p["id"]}/{LAYER}"', "}", f"}}  // namespace {ns}"]
        h += [f'#pragma pop_macro("{m}")' for m in macros]
    h += ["", "static const PieceDef PIECES[] = {"]
    h += [f'    {{"{p["id"]}", {c_name(p["id"])}::make, {_float(shares.get(p["id"], 1))}}},' for p in pieces] or ["    {nullptr, nullptr, 1},"]
    return "\n".join(h + ["};"]) + "\n"


def put(pieces, shares, folder, at="pieces"):
    """Their headers into folder/at/<id>/ and pieces_in.h into folder — written only when they changed, so an unchanged
    one keeps the compiler's work; what is of no piece of these goes."""
    base = os.path.join(folder, *at.split("/"))
    keep = {p["id"] for p in pieces}
    for old in os.listdir(base) if os.path.isdir(base) else []:
        if old not in keep:
            shutil.rmtree(os.path.join(base, old), ignore_errors=True)
    for p in pieces:
        to, have = os.path.join(base, p["id"]), set()
        for name in files_of(p["folder"]):
            if name.endswith(HEADERS):
                have.add(name)
                # (whose it is in its first line: for GCC's #pragma once two equal files of two pieces are one file)
                with open(os.path.join(p["folder"], name), "rb") as f:
                    _put(os.path.join(to, *name.split("/")), f'// development/{p["id"]}\n#line 1 "{at}/{p["id"]}/{name}"\n'.encode() + f.read())
        for name in files_of(to):
            if name not in have:
                os.remove(os.path.join(to, *name.split("/")))
    _put(os.path.join(folder, "pieces_in.h"), header(pieces, shares, at).encode())


def _put(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if os.path.isfile(path):
        with open(path, "rb") as f:
            if f.read() == data:
                return
    with open(path, "wb") as f:
        f.write(data)


def blame(log, ids):
    """The compiler's words about pieces: {id: its first error, as a person reads it}."""
    out, one = {}, "|".join(sorted(map(re.escape, ids), key=len, reverse=True)) or "-"
    for m in re.finditer(rf"pieces[/\\]({one})[/\\]([^\s:]+):(\d+)(?::\d+)?:\s*(?:fatal )?error:\s*([^\n]+)", log):
        out.setdefault(m.group(1), f"{m.group(2)}, line {m.group(3)}: {m.group(4).strip()}")
    by = {c_name(i): i for i in ids}
    for line in re.findall(r"^.*\berror:.*$|^.*undefined (?:symbol|reference).*$", log, re.M):  # (the wrapper's, the linker's)
        for ns in re.findall(r"\bpc_[a-z0-9_]+", line):
            pid = next((by[n] for n in sorted(by, key=len, reverse=True) if ns == n or ns.startswith(n + "_")), None)
            if pid:
                out.setdefault(pid, re.sub(r"^\S+?:\d+(?::\d+)?:\s*", "", line).strip())
    return {k: v for k, v in out.items() if k in ids}


# ---------- A new one ----------
RUSSIAN = {**dict(zip("абвгдеёжзийклмнопрстуфхцчшщыэюя", "a b v g d e e zh z i y k l m n o p r s t u f kh ts ch sh shch y e yu ya".split())), "ъ": "", "ь": ""}


def free_id(name, taken):
    """A folder's name from a person's words: “My gauge!” → my-gauge, my-gauge-2; “Мой экран” → moy-ekran."""
    base = "".join(RUSSIAN.get(c, c) for c in str(name).lower())
    base = re.sub(r"[^a-z0-9]+", "-", base).strip("-")[:26].strip("-") or "piece"
    pid, n = base, 1
    while pid in taken:
        n += 1
        pid = f"{base}-{n}"
    return pid


def copy(p, to_root, taken, name="", more=None):
    """One's own copy of a piece, its code and all, into to_root/<a free name>/ → its id. An .ino takes the folder's name
    (the Arduino IDE wants it so). more — what else its passport says (a new one: its board, its way up)."""
    name = _text(name, 40) or p["name"]
    pid = free_id(name, taken)
    os.makedirs(to_root, exist_ok=True)
    part = os.path.join(to_root, f".{pid}.part")
    shutil.rmtree(part, ignore_errors=True)
    for f in files_of(p["folder"]):
        if f in PICTURES:
            continue  # (its own will be made)
        dst = os.path.join(part, *f.split("/"))
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copyfile(os.path.join(p["folder"], *f.split("/")), dst)
    if p["form"] == "screen":
        os.rename(os.path.join(part, p["main"]), os.path.join(part, pid + ".ino"))
    path = os.path.join(part, PASSPORT)
    try:
        raw = json.loads(_read(path))
        raw = raw if isinstance(raw, dict) else {}
    except (OSError, ValueError):
        raw = {}
    raw = {"name": name, **{k: v for k, v in raw.items() if k not in ("name", "stage", "shelf")}, "stage": "mine", **(more or {})}
    if isinstance(raw.get("ru"), dict):  # (its Russian name was the first one's)
        raw["ru"] = {k: v for k, v in raw["ru"].items() if k != "name"}
    with open(path, "w", encoding="utf-8") as f:
        f.write(json.dumps(raw, ensure_ascii=False, indent=2) + "\n")
    os.rename(part, os.path.join(to_root, pid))
    return pid


def rename(p, name, ru=False):
    """Another name in its passport — nothing else in the file moves: its lines are its author's. ru — the window speaks
    Russian: the piece's Russian name, if it has one."""
    name, path = _text(name, 40), os.path.join(p["folder"], PASSPORT)
    text = _read(path) if os.path.exists(path) else "{}\n"
    try:
        want = json.loads(text)
        if not name or not isinstance(want, dict):
            raise ValueError
    except ValueError:
        raise Bad(f"{PASSPORT} can’t be read: the name is in it" if name else "a name is needed") from None
    ours = want["ru"] if ru and isinstance(want.get("ru"), dict) and want["ru"].get("name") else want
    ours["name"] = name
    now = json.dumps(want, ensure_ascii=False, indent=2) + "\n"  # (no name in it yet)
    for m in re.finditer(r'"name"\s*:\s*("(?:[^"\\]|\\.)*")', text):
        there = text[:m.start(1)] + json.dumps(name, ensure_ascii=False) + text[m.end(1):]
        if json.loads(there) == want:
            now = there
            break
    with open(path + ".new", "w", encoding="utf-8") as f:
        f.write(now)
    os.replace(path + ".new", path)


def away(p):
    """Not gone: into .trash beside it, under the time it went there (as a deleted project does)."""
    trash = os.path.join(os.path.dirname(p["folder"]), ".trash")
    os.makedirs(trash, exist_ok=True)
    to = at = os.path.join(trash, f"{p['id']}-{time.strftime('%Y%m%d-%H%M%S')}")
    n = 1
    while os.path.exists(to):
        n += 1
        to = f"{at}-{n}"
    os.rename(p["folder"], to)
    return to

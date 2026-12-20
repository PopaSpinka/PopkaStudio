"""keep.py — someone's own changes to PopkaStudio's files: they come along with an update, and there is a way back.

Why (20 Dec 2026): Update refused when a file had been changed by hand and offered `git stash -u && ./install.sh`. The
changes vanished from the folder, `git stash pop` then left <<<<<<< marks in studio.py, and the studio didn't start.

How: the folder as it is — commits of its owner's, edited files, new ones; all that git doesn't ignore — is written down
as one git tree, with an index of its own (Folder.now). The rest is arithmetic over trees, done before a single file is
touched: what the owner changed since the version they stand on goes onto the new version, file by file, by git's
three-way merge (carry). The result goes into the folder in one step, or not at all (switch). The branch then stands on
the new version — or, with commits of the owner's own, on a merge of the two (stand); their stash is never used.

  * Everything fits and the studio starts with it (check: studio.py --selfcheck) — the new version with their changes in.
  * It doesn't — the folder is as it was, and they are asked (Ask). "Without them" puts in the new version as it came;
    their changes are kept as files and a patch (save), all of them: half of someone's work doesn't run.
  * Anything fails — the folder, the branch: as they were.
  * Back (go_back): the very folder from before the update, under refs/popkastudio/before.

studio.py runs it behind the Update button. On its own it is a command — for the installer (install.sh of a newer version
runs the newer keep.py over an older copy), and when the studio itself doesn't start:
  python3 keep.py update [FOLDER] [--without-mine]      python3 keep.py back [FOLDER]
Only Python's own library (3.9) and git here."""
import contextlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

WINDOWS = os.name == "nt"
BEFORE = "refs/popkastudio/before"  # the folder before the last update,
LEFT = "refs/popkastudio/left"      # as the update left it (what changed since is the owner's),
AFTER = "refs/popkastudio/after"    # before the last way back,
NOW = "refs/popkastudio/now"        # and while an update goes on (a power cut half way: nothing of theirs is lost)
BIG, ROOM = 20 << 20, 300 << 20     # a new file bigger than BIG, or beyond ROOM of them, stays where it is: not in git
BUILT = "studio/web/build/"         # the page's engines: they come with a version, nobody writes them by hand
NOT_OURS = ("projects", "mine")     # (the owner's own folders, should an older .gitignore not know them)
# Files people are told to change: one that doesn't fit is the new version's, and the rest goes on (studio.py says what to do)
SOFT = ("ios/PopkaWatch.xcodeproj/project.pbxproj",)
WHO = {f"GIT_{who}_{k}": v for who in ("AUTHOR", "COMMITTER") for k, v in (("NAME", "PopkaStudio"), ("EMAIL", "popkastudio@localhost"))}


class Trouble(Exception):
    """It can't be done; the folder is as it was. detail — git's own words."""
    def __init__(self, text, detail=""):
        super().__init__(text)
        self.detail = detail


class Ask(Exception):
    """Their changes don't go with the new version, nothing is changed yet: bad — the files that don't fit; none — it
    doesn't start with them (why)."""
    def __init__(self, bad, mine, why=""):
        super().__init__("Your changes don't go with the new version")
        self.bad, self.mine, self.why = bad, mine, why


class Folder:
    def __init__(self, root, env=None):
        self.root, self.env = root, dict(env or os.environ)
        self.dir = os.path.join(root, self.git("rev-parse", "--git-dir").strip())
        self.index = os.path.join(self.dir, "popkastudio.index")  # (its own: theirs is left alone)
        self.info_path = os.path.join(self.dir, "popkastudio.json")

    # ---------- git ----------
    def run(self, *a, data=None, own=False, env=None):
        e = {**self.env, **(env or {}), **({"GIT_INDEX_FILE": self.index} if own else {})}
        if isinstance(data, str):
            data = data.encode("utf-8", "surrogateescape")
        return subprocess.run(["git", "-C", self.root, "-c", "core.quotepath=off", "-c", "core.safecrlf=false", *a], env=e, capture_output=True,
                              **({"stdin": subprocess.DEVNULL} if data is None else {"input": data}))

    def git(self, *a, **kw):
        r = self.run(*a, **kw)
        if r.returncode:
            raise Trouble("Git could not do it", f"git {' '.join(a[:3])}: " + (r.stderr or r.stdout).decode("utf-8", "replace").strip()[-1500:])
        return r.stdout.decode("utf-8", "surrogateescape")

    def rev(self, what):
        """A commit's or a tree's full name, "" — there is none."""
        r = self.run("rev-parse", "-q", "--verify", what)
        return r.stdout.decode().strip() if not r.returncode else ""

    def files(self, tree):
        """{path: (mode, blob)} of a commit or a tree."""
        out = {}
        for row in self.git("ls-tree", "-r", "-z", "--full-tree", tree).split("\0"):
            if row:
                meta, path = row.split("\t", 1)
                mode, _, blob = meta.split()
                out[path] = (mode, blob)
        return out

    def version(self, commit):
        """The PopkaStudio version of a commit ("" — can't tell)."""
        r = self.run("show", f"{commit}:studio/studio.py")
        m = re.search(rb'^VERSION = "([^"]+)"', r.stdout, re.M) if not r.returncode else None
        return m.group(1).decode() if m else ""

    # ---------- The folder as it is ----------
    def now(self, *trees):
        """Its tree. Our index matches the files after it — switch() needs that. trees — what it is compared with, what it is
        to become: a file git ignores here by now (a newer .gitignore names it) that one of them has counts too — or it
        would be written over unseen."""
        if self.git("ls-files", "-u"):
            raise Trouble("A merge is not finished in PopkaStudio's folder: finish it, or undo it with git merge --abort")
        with contextlib.suppress(FileNotFoundError):
            os.remove(self.index + ".lock")  # (left by a run that was killed)
        theirs = os.path.join(self.root, self.git("rev-parse", "--git-path", "index").strip())
        if os.path.exists(theirs):
            shutil.copy2(theirs, self.index)  # (it knows which files are unchanged: the others alone are read; its time with
            # it — by that git knows which were saved in the very second the index was written: those it reads anyway)
        else:
            self.git("read-tree", "HEAD", own=True)
        take = [n for n in self.git("ls-files", "-z", "-m", "-d", own=True).split("\0") if n]
        new = []
        for n in self.git("ls-files", "-z", "-o", "--exclude-standard", own=True).split("\0"):
            if n and not n.endswith("/") and n.split("/")[0] not in NOT_OURS:  # ("x/" — another git repository inside)
                with contextlib.suppress(OSError):
                    new.append((os.lstat(os.path.join(self.root, n)).st_size, n))
        seen = {n for _, n in new} | set(self.git("ls-files", "-z", own=True).split("\0"))
        for n in sorted({n for t in trees for n in self.files(t)} - seen):
            p = os.path.join(self.root, n)
            if (os.path.islink(p) or os.path.isfile(p)) and os.path.realpath(os.path.dirname(p)) == os.path.join(os.path.realpath(self.root), *n.split("/")[:-1]):
                new.append((os.lstat(p).st_size, n))
        room = ROOM
        for size, n in sorted(new):  # (the small ones first: sources)
            room -= size
            if size <= BIG and room >= 0:
                take.append(n)
        self.git("update-index", "--add", "--remove", "-z", "--stdin", data="".join(n + "\0" for n in dict.fromkeys(take)), own=True)
        return self.git("write-tree", own=True).strip()

    # ---------- Trees ----------
    def merge(self, was, my, his):
        """One file changed on both sides → (mode, blob); None — the changes don't fit together."""
        mode = my[0] if my[0] != was[0] else his[0]
        if my[1] in (was[1], his[1]):
            return mode, his[1]
        if his[1] == was[1]:
            return mode, my[1]
        if any(x[0] not in ("100644", "100755") for x in (was, my, his)):
            return None
        with tempfile.TemporaryDirectory(prefix="popkastudio-") as d:
            paths = []
            for name, x in (("mine", my), ("was", was), ("new", his)):
                paths.append(os.path.join(d, name))
                r = self.run("cat-file", "blob", x[1])
                if r.returncode:
                    return None
                with open(paths[-1], "wb") as f:
                    f.write(r.stdout)
            r = self.run("merge-file", "-p", *paths)
            text = r.stdout if not r.returncode else self.beside(was[1], my[1], his[1])  # (how many places clash; 255 — not a text)
            return (mode, self.git("hash-object", "-w", "--stdin", data=text).strip()) if text is not None else None

    def beside(self, was, my, his):
        """The same for what git calls a clash though the two changes only touch: new lines of theirs right by a line the new
        version changed, new lines of both at one place (a list both made longer). → the text; None — the same lines changed."""
        def hunks(blob):
            r = self.run("diff", "-U0", "--no-color", "--no-ext-diff", "--no-textconv", was, blob)
            out = []
            for line in r.stdout.split(b"\n"):
                m = re.match(rb"@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@", line)
                if m:
                    at, n, to, k = (int(x) if x is not None else 1 for x in m.groups())
                    at, to = at - (n > 0), to - (k > 0)  # (from 0; n = 0: put in after the line `at`)
                    out.append((at, at + n, texts[blob][to:to + k]))
            return out
        texts = {b: self.run("cat-file", "blob", b).stdout.splitlines(keepends=True) for b in (was, my, his)}
        if any(b"\0" in line for t in texts.values() for line in t):
            return None
        ours, theirs = hunks(his), hunks(my)
        for a0, a1, a in ours:
            for b0, b1, b in theirs:
                if (a0, a1, a) != (b0, b1, b) and a0 < b1 and b0 < a1:
                    return None
        out, at = [], 0
        for b0, b1, lines in [h for k, h in sorted([((h[0], h[1], 0), h) for h in ours] + [((h[0], h[1], 1), h) for h in theirs if h not in ours], key=lambda x: x[0])]:
            out += texts[was][at:b0] + lines
            at = b1
        return b"".join(out + texts[was][at:])

    def carry(self, base, mine, new):
        """The changes base → mine made once more on new → (its files, the paths they touch, the paths that don't fit)."""
        a, m, u = self.files(base), self.files(mine), self.files(new)
        folders = {p[:k] for p in u for k in range(len(p)) if p[k] == "/"}
        out, done, bad = dict(u), [], []
        for p in sorted(set(a) | set(m)):
            was, my, his = a.get(p), m.get(p), u.get(p)
            if my == was or my == his or (p.startswith(BUILT) and (was or his)):
                continue
            done.append(p)
            if my is None:  # (deleted by them: gone here too — unless it is another file by now)
                if his == was:
                    out.pop(p, None)
                continue
            if was and his:
                got = self.merge(was, my, his)
            elif his or p in folders or any(p[:k] in u for k in range(len(p)) if p[k] == "/"):
                got = None  # (a new file of theirs where the new version has another — or a folder of that name)
            else:  # (new — fine; a file they changed and the new version has no more — nothing would use it)
                got = None if was else my
            if got:
                out[p] = got
            else:
                bad.append(p)
        return out, done, bad

    def tree(self, files, like):
        """A tree of these files, made from the tree `like`."""
        have, index = self.files(like), self.index + ".new"
        env = {"GIT_INDEX_FILE": index}
        with contextlib.suppress(FileNotFoundError):
            os.remove(index)
        self.git("read-tree", like, env=env)
        rows = [f"0 {'0' * 40}\t{p}" for p in have if p not in files]
        rows += [f"{mode} {blob}\t{p}" for p, (mode, blob) in files.items() if have.get(p) != (mode, blob)]
        self.git("update-index", "-z", "--index-info", data="".join(r + "\0" for r in rows), env=env)
        made = self.git("write-tree", env=env).strip()
        os.remove(index)
        return made

    def commit(self, tree, parents, message):
        return self.git("commit-tree", tree, *[x for p in parents for x in ("-p", p)], "-m", message, env=WHO).strip()

    # ---------- The folder changes ----------
    def switch(self, a, b, force=False):
        """The folder from the tree it is (a: now()) to the tree b — whole, or it stays a. force — putting an update back:
        over whatever its installer has touched meanwhile."""
        if a == b and not force:
            return
        have = self.files(a)
        fresh = [p for p in self.files(b) if p not in have and not os.path.lexists(os.path.join(self.root, p))]
        r = self.run("read-tree", "--reset" if force else "-m", "-u", a, b, own=True)
        if not r.returncode:
            return
        for p in fresh:  # (a full disk: some are in — out with them, they were not there)
            with contextlib.suppress(OSError):
                os.remove(os.path.join(self.root, p))
                os.removedirs(os.path.dirname(os.path.join(self.root, p)))
        back = self.run("read-tree", "--reset", "-u", a, own=True)
        raise Trouble("The new files can't be put in place", (r.stderr + back.stderr).decode("utf-8", "replace").strip()[-1500:])

    def stand(self, commit, why):
        """The branch on this commit; the files stay as they are (their own changes: not committed, as they were)."""
        self.git("update-ref", "-m", why, "HEAD", commit)
        self.run("reset", "-q")

    def remember(self, ref, tree, head, message):
        commit = self.commit(tree, [head], message)
        self.git("update-ref", ref, commit)
        return commit

    # ---------- Their changes as files ----------
    def save(self, base, mine, paths, changes, was, why):
        """Their changes, whole: <changes>/<version> <day>/ — changes.patch, files/… and a word on what it is → the folder."""
        day = time.strftime("%Y-%m-%d")
        to = unique(os.path.join(changes or os.path.join(self.dir, "popkastudio-changes"), f"{was} {day}"))
        a, m = self.files(base), self.files(mine)
        only = {**a, **{p: m[p] for p in paths if p in m}}
        for p in paths:
            if p not in m:
                only.pop(p, None)
        os.makedirs(to)
        r = self.run("diff", "--binary", "--full-index", "--no-renames", "--no-ext-diff", "--no-textconv", "--no-color", base, self.tree(only, base))
        with open(os.path.join(to, "changes.patch"), "wb") as f:
            f.write(r.stdout)
        for p in paths:
            if p in m and m[p][0] in ("100644", "100755"):
                path = os.path.join(to, "files", *p.split("/"))
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as f:
                    f.write(self.run("cat-file", "blob", m[p][1]).stdout)
        with open(os.path.join(to, "README.txt"), "w", encoding="utf-8", errors="surrogateescape") as f:
            f.write(KEPT.format(was=was, day=day, why=why, patch=os.path.join(to, "changes.patch"),
                                files="".join(f"  {p}{'' if p in m else '   (you deleted it)'}\n" for p in paths)))
        return to

    # ---------- What is written down about the last update ----------
    def info(self):
        try:
            with open(self.info_path, encoding="utf-8") as f:
                d = json.load(f)
            return d if isinstance(d, dict) else {}
        except (OSError, ValueError):
            return {}

    def note(self, **kw):
        d = {**self.info(), **kw}
        with open(self.info_path + ".new", "w", encoding="utf-8") as f:
            json.dump(d, f, indent=1)
        os.replace(self.info_path + ".new", self.info_path)


def unique(path):
    """This folder's name, or with a number if there is one already."""
    n, out = 2, path
    while os.path.lexists(out):
        out, n = f"{path} ({n})", n + 1
    return out


KEPT = """Your own changes to PopkaStudio {was}'s files, kept on {day}.

{why}
Nothing is lost:
  files/         every file you changed or added, whole, as it was
  changes.patch  the changes alone, against PopkaStudio {was}

To bring them back, give your AI assistant this folder and PopkaStudio's — or try, in PopkaStudio's folder:
  git apply --3way "{patch}"

A widget or a screen of your own keeps better in a folder of its own: no update touches it. DEVELOPMENT.md in
PopkaStudio's folder tells how.

Files:
{files}"""


def update(root, new="FETCH_HEAD", env=None, aside=False, changes=None, install=None, check=None):
    """The fetched version `new` into the folder, the owner's own changes with it → {"to", "mine": [paths], "kept": folder or
    "", "soft": [paths]}. aside — without those changes: they are kept in the folder `changes`; install() — what the new
    version needs, check() → "" or why it doesn't start. Raises Ask or Trouble: the folder is as it was."""
    f = Folder(root, env)
    head, new = f.rev("HEAD^{commit}"), f.rev(new + "^{commit}")
    base = f.run("merge-base", "HEAD", new).stdout.decode().strip() if head and new else ""
    if not base:
        raise Trouble("This copy has nothing in common with PopkaStudio's history")
    now = f.now(new)
    was, to = f.version(base) or "?", f.version(new)
    files, mine, bad = f.carry(base, now, new)
    stand, committed = new if base != new else head, head != base
    if committed and base != new:  # (commits of their own: the branch becomes a merge of both)
        both, _, also = f.carry(base, head, new)
        bad += [p for p in also if p not in bad]
        if all(p in SOFT for p in bad):
            stand = f.commit(f.tree(both, new), [head, new], f"Merge PopkaStudio {to or new[:7]}")
    soft, bad = [p for p in bad if p in SOFT], [p for p in bad if p not in SOFT]
    if bad and not aside:
        raise Ask(bad, mine)
    plans = [(f.tree(files, new), stand)]
    if aside:  # (files of their own, in nobody's way, stay where they are — unless it is they that don't let it start)
        ours, theirs = f.files(base), f.files(new)
        plain = f.rev(new + "^{tree}")
        beside = f.tree({**theirs, **{p: files[p] for p in mine if p in files and p not in ours and p not in theirs}}, new)
        plans = [(beside, new)] + ([(plain, new)] if beside != plain else [])
    snapshot = f.remember(NOW, now, head, f"PopkaStudio {was} as it was before the update" + (f" to {to}" if to else ""))
    at, wrong = now, ""
    try:
        for tree, commit in plans:
            f.switch(at, tree)
            at = tree
            f.stand(commit, f"PopkaStudio: update to {to or new[:7]}")
            if install:
                install()
                install = None
            wrong = check() if check else ""
            if not wrong:
                break
        else:
            raise Ask([], mine, wrong) if mine and not aside else Trouble("The new version doesn't start here", wrong)
    except BaseException:
        f.switch(at, now, force=at != now)
        f.stand(head, "PopkaStudio: the update put back")
        f.run("update-ref", "-d", NOW)
        raise
    if base != new:  # (nothing new came — the installer run once more: the way back stays the one it was)
        f.git("update-ref", BEFORE, snapshot)
        f.remember(LEFT, at, commit, f"PopkaStudio {to} as the update left it")
        f.note(**{"from": was, "to": to, "at": int(time.time()), "plain": False})
    f.run("update-ref", "-d", NOW)
    kept, (old, put) = "", (f.files(now), f.files(at))
    if aside and any(put.get(p) != old.get(p) for p in mine):
        kept = f.save(base, now, mine, changes, was, f"They did not go with PopkaStudio {to}: it went in without them."
                      + ("\nThe lines they change are others there:\n" + "".join(f"  {p}\n" for p in bad) if bad else "\n"))
    if committed and commit == new:  # (their commits: a branch of their own keeps them)
        f.run("branch", next(n for n in [f"before-{to}"] + [f"before-{to}-{k}" for k in range(2, 99)] if not f.rev(f"refs/heads/{n}")), head)
    return {"to": to, "mine": mine, "kept": kept, "soft": soft, "bad": bad}


def stashed(root, env=None, changes=None, check=None):
    """Up to 3.10 Update sent whoever had changed PopkaStudio's files to `git stash -u && ./install.sh`: the new version came,
    their changes stayed in git's stash. Now they go over it as an update would have carried them; what doesn't fit, or
    doesn't start, is kept as files. The stash itself stays. → {"mine", "kept"}; None — there is nothing of the kind."""
    f = Folder(root, env)
    old, stash = f.rev(BEFORE + "^1"), f.rev("refs/stash^{commit}")
    if not old or not stash or f.rev(stash + "^1") != old or not f.git("log", "-1", "--format=%s", stash).startswith("WIP on "):
        return None
    theirs = f.files(stash)
    if f.rev(stash + "^3"):  # (-u: the files git didn't know)
        theirs.update(f.files(stash + "^3"))
    theirs = f.tree(theirs, old)
    now = f.now(theirs)
    files, mine, bad = f.carry(old, theirs, now)
    if not mine:
        return None
    to, wrong = f.tree(files, now), ""
    if not bad:
        f.switch(now, to)
        wrong = check() if check else ""
        if not wrong:
            return {"mine": mine, "kept": ""}
        f.switch(to, now, force=True)
    why = "They don't go with the new version" + (":\n" + "".join(f"  {p}\n" for p in bad) if bad else f" (it doesn't start with them):\n  {wrong.splitlines()[-1]}\n")
    return {"mine": mine, "kept": f.save(old, theirs, mine, changes, f.version(old) or "?", why)}


def can_go_back(root, version, env=None):
    """{"v", "at"} — the version the last update replaced, if this one (`version`) came with it; None — nowhere to go."""
    with contextlib.suppress(Trouble, OSError):
        f = Folder(root, env)
        d = f.info()
        if d.get("to") == version and d.get("from") and f.rev(BEFORE):
            return {"v": d["from"], "at": d.get("at", 0)}
    return None


def look_back(root, version, env=None):
    """A version that came some other way (an older studio's Update, git pull): the one before it is in git's own record of
    where this branch has been. → its number, "" — none."""
    f = Folder(root, env)
    if f.info().get("to") == version:
        return f.info().get("from", "")
    for commit in dict.fromkeys(f.run("reflog", "show", "--format=%H", "-n", "20", "HEAD").stdout.decode().split()):
        v = f.version(commit)
        if v and v != version and not f.run("merge-base", "--is-ancestor", commit, "HEAD").returncode:
            f.remember(BEFORE, f.rev(commit + "^{tree}"), commit, f"PopkaStudio {v}, before {version}")
            f.note(**{"from": v, "to": version, "at": int(time.time()), "plain": True})
            return v
    return ""


def go_back(root, env=None, changes=None, install=None):
    """The folder as it was before the last update → {"to", "kept"}. What its owner changed since is kept as files."""
    f = Folder(root, env)
    d, before = f.info(), f.rev(BEFORE + "^{commit}")
    if not before or not d.get("from") or not d.get("to"):
        raise Trouble("There is no version before this one here")
    head, old, to = f.rev("HEAD^{commit}"), f.rev(before + "^1"), f.rev(before + "^{tree}")
    left = f.rev("HEAD^{tree}") if d.get("plain") else f.rev(LEFT + "^{tree}") or f.rev("HEAD^{tree}")
    now = f.now(left, to)
    files, mine, bad = f.carry(left, now, to)
    if d.get("plain") and not bad:  # (it was not us who updated: their changes were not written down then — they come along)
        to, mine = f.tree(files, to), []
    f.remember(AFTER, now, head, f"PopkaStudio {d['to']} as it was before going back to {d['from']}")
    f.switch(now, to)
    f.stand(old, f"PopkaStudio: back to {d['from']}")
    kept = f.save(left, now, mine, changes, d["to"], f"You made them after the update; the folder went back to {d['from']}.\n") if mine else ""
    f.note(to="")
    if install:  # (the older version had all it needs: what its installer can't do now doesn't matter)
        with contextlib.suppress(Trouble):
            install()
    return {"to": d["from"], "kept": kept}


def projects_back(root, mine):
    """After the way back: the projects where that version looks for them. One that knows only its own projects/ (3.10 and
    older) has a link there (studio.py settle_in), or gets them back — on Windows there is no link. And the word which
    version ran here last goes: the next newer one copies them again and finds its own way back (studio.py first_start)."""
    here, there = os.path.join(root, "projects"), os.path.join(mine, "projects")
    for d in (here, there):
        with contextlib.suppress(OSError):
            os.remove(os.path.join(d, ".version"))
    with open(os.path.join(root, "studio", "studio.py"), encoding="utf-8") as f:
        knows = "def settle_in" in f.read()
    if knows or os.path.lexists(here) or not os.path.isdir(there):
        return
    try:
        os.rename(there, here)
    except OSError:  # (a file in it is open in another program)
        shutil.copytree(there, here)


def installer(root, env, line=lambda s: None):
    """What a version needs: its own install.sh / install.ps1, told not to fetch anything itself (an older one doesn't know
    the word: no protocol is allowed then — its git pull fails and it goes on). Raises Trouble."""
    cmd = (["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", os.path.join(root, "install.ps1")]
           if WINDOWS else ["bash", os.path.join(root, "install.sh")])
    p = subprocess.Popen(cmd, cwd=root, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace", bufsize=1,
                         env={**env, "POPKASTUDIO_UPDATING": "1", "GIT_ALLOW_PROTOCOL": "none"})
    out = []
    for s in p.stdout:
        s = re.sub(r"\x1b\[[0-9;]*m", "", s).rstrip()
        out = (out + [s])[-40:]
        line(s)
    if p.wait():
        raise Trouble("The update's install step failed", "\n".join(out))


def checker(root, env):
    """Does the studio in the folder start: studio.py --selfcheck, with the Python the installer made → "" or why not."""
    py = os.path.join(root, ".venv", *(("Scripts", "python.exe") if WINDOWS else ("bin", "python")))
    try:
        r = subprocess.run([py if os.path.exists(py) else sys.executable, os.path.join(root, "studio", "studio.py"), "--selfcheck"], cwd=root, env=env,
                           stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace", timeout=180)
    except subprocess.TimeoutExpired:
        return "its check did not end in 3 minutes"
    return "" if not r.returncode else (r.stderr or r.stdout or "it stopped").strip()[-1500:]


def page_links(web):
    """The page's scripts name each other's parts: a name one of them asks for and the other no longer has stops the whole
    page (two sides of a merge may leave one). → "" or the first such."""
    text = {}
    for folder, _, names in os.walk(os.path.join(web, "js")):
        for n in names:
            if n.endswith(".js"):
                with open(os.path.join(folder, n), encoding="utf-8") as f:
                    text[os.path.normpath(os.path.join(folder, n))] = f.read()
    for path, t in sorted(text.items()):
        me = os.path.relpath(path, web)
        for what, frm in re.findall(r"^(?:import|export)\s+([^;'\"]*?)\s*from\s*['\"](\.[^'\"]+)['\"]", t, re.M):
            to = os.path.normpath(os.path.join(os.path.dirname(path), frm))
            if to not in text:
                if os.path.exists(to):  # (a .json)
                    continue
                return f"{me}: there is no {frm}"
            braces = re.search(r"\{(.*)\}", re.sub(r"//.*", "", what), re.S)
            for name in (braces.group(1).split(",") if braces else []):
                name = re.escape(name.split(" as ")[0].strip())
                # (in an export up to its first ";" — or declared further on in a long one: export const a = …, b = …)
                if name and name != "default" and not re.search(rf"^export\b[^;]*?(?<![\w$.]){name}(?![\w$])|^export \*|"
                                                                rf"(?:\b(?:const|let|var|function\*?|class)\s+|,\s*){name}\s*(?:=(?!=)|\()", text[to], re.M):
                    return f"{me}: {name} is not in {frm}"
    with open(os.path.join(web, "index.html"), encoding="utf-8") as f:
        parts = re.findall(r"(?:src|href)=\"([\w./-]+\.(?:js|css))\"", f.read())
    for part in parts:
        if not os.path.exists(os.path.join(web, part)):
            return f"index.html: there is no {part}"
    return ""


# ---------- The command ----------
def says_yes(question):
    """Asked in the terminal itself: the installer comes through a pipe (curl … | bash). No terminal — no."""
    try:
        with open("CONIN$" if WINDOWS else "/dev/tty", encoding="utf-8", errors="replace") as tty:
            print(question, end="", flush=True)
            return tty.readline().strip().lower() in ("y", "yes")
    except OSError:
        return False


def main(args):
    words, flags = [a for a in args if not a.startswith("--")], [a for a in args if a.startswith("--")]
    what = (words + ["update"])[0]
    root = os.path.abspath(os.path.expanduser(words[1])) if len(words) > 1 else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if what not in ("update", "back") or not os.path.isdir(os.path.join(root, ".git")):
        print("python3 keep.py update [FOLDER] [--without-mine] | back [FOLDER]   (FOLDER: PopkaStudio's, made by its installer)", file=sys.stderr)
        return 1
    env, changes = dict(os.environ), os.path.join(root + "-mine", "changes")
    run = dict(env=env, changes=changes, install=lambda: installer(root, env, line=print))
    try:
        if what == "back":
            look_back(root, Folder(root, env).version("HEAD"), env)
            r = go_back(root, **run)
            projects_back(root, root + "-mine")
        else:
            if "--fetched" not in flags and subprocess.run(["git", "-C", root, "fetch", "origin", "main"], env=env).returncode:
                raise Trouble("Can't download the update")
            run["check"] = lambda: checker(root, env)
            try:
                r = update(root, aside="--without-mine" in flags, **run)
            except Ask as e:
                print("\nYour own changes don't go with the new version" + (", in these files:\n  " + "\n  ".join(e.bad) if e.bad else f" — it doesn't start with them:\n  {e.why.splitlines()[-1]}")
                      + f"\nNothing is changed yet. It can go in without them: they will be kept in {changes}")
                if not says_yes("Update without them? [y/N] "):
                    print("Left as it was. Run it again and answer y to update without them.")
                    return 2
                r = update(root, aside=True, **run)
    except Trouble as e:
        print(f"\n{e}. PopkaStudio's folder is as it was.\n{e.detail}", file=sys.stderr)
        return 1
    print(f"\nPopkaStudio {r['to']}" + (f", with your own changes ({len(r['mine'])} files)" if r.get("mine") and not r["kept"] else "")
          + (f"\nYour changes are kept in {r['kept']}" if r["kept"] else "") + "\nIf PopkaStudio is open, start it again.")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

"""What an RP2350 board needs of the studio, where the ESP32 ones have esptool (studio.py): its Arduino core — put in the
first time such a board is Loaded, not with PopkaStudio; the chip's BOOT mode — a small drive a firmware (UF2) is copied to,
no serial port; Raspberry Pi's picotool from that core — what the board is, a copy of its flash.

A Load itself is arduino-cli's, as everywhere: the core's own upload asks the board into BOOT (the port opened at 1200
baud), waits for the drive and copies the firmware there; the board starts it by itself. A board already in BOOT — its
button held while it was plugged in, the way out of any firmware — has no port: it is listed as BOOT_PORT."""

import contextlib
import glob
import os
import re
import shutil
import string
import subprocess
import sys
import tempfile
import time

BOOT_PORT = "UF2_Board"  # (the core's own name for "no port, the drive is there": its uf2conv.py)
BOOT_USB = "2E8A:000F"  # an RP2350 in BOOT
FLASH = 0x10000000  # where the flash is in the chip's memory
WINDOWS = sys.platform == "win32"


def is_rp(board):
    return str(board.get("chip", "")).startswith("RP2")


# ---------- The Arduino core ----------
def core_ready(board, cli, env):
    """The passport's "core" (name@version) is there: that version or a newer one. A board without "core" — the ESP32's,
    install.sh has put it in."""
    if not board.get("core"):
        return True
    name, want = board["core"].split("@")
    out = subprocess.run([cli, "core", "list"], env=env, capture_output=True, text=True).stdout
    have = re.search(rf"^{re.escape(name)}\s+([\d.]+)", out, re.M)
    number = lambda v: [int(n) for n in v.split(".")]
    return bool(have) and number(have.group(1)) >= number(want)


def ensure_core(board, cli, env, log, step):
    if core_ready(board, cli, env):
        return
    step(step=f"Getting the tools for {board['short']} — once, a few minutes", progress=3)
    log(f"The Arduino core {board['core']} (1.7 GB on the disk): only boards of this chip need it")
    url = ["--additional-urls", board["core_url"]]
    for cmd in (["core", "update-index"], ["core", "install", board["core"]]):
        proc = subprocess.Popen([cli, *cmd, *url], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
        for line in proc.stdout:
            if not re.search(r"\d+(\.\d+)?%", line):  # (its progress bars are no news)
                log(line)
        if proc.wait():
            raise RuntimeError(f"The tools for {board['short']} could not be downloaded (the log above): is there internet?")


# ---------- BOOT: the drive ----------
def boot_drive():
    """The RP2350's drive, "" — there is none."""
    if WINDOWS:
        tops = [f"{c}:\\" for c in string.ascii_uppercase[3:]]
    elif sys.platform == "darwin":
        tops = glob.glob("/Volumes/*")
    else:
        tops = glob.glob("/media/*/*") + glob.glob("/run/media/*/*") + glob.glob("/media/*")
    for top in tops:
        with contextlib.suppress(OSError), open(os.path.join(top, "INFO_UF2.TXT"), encoding="ascii", errors="replace") as f:
            if "RP2350" in f.read(400):
                return top
    return ""


def boot_port():
    """A board in BOOT as usb_ports() lists one: [] or [it]."""
    return [{"port": BOOT_PORT, "name": "BOOT", "usb": BOOT_USB, "mac": ""}] if boot_drive() else []


def into_boot(port, seconds=12):
    """The board into BOOT → its drive."""
    if port != BOOT_PORT and not boot_drive():
        import serial
        with contextlib.suppress(Exception):  # (it goes while the port is still open: that is no error)
            s = serial.Serial()
            s.port, s.baudrate, s.dtr = port, 1200, True
            s.open()
            time.sleep(0.1)
            s.dtr = False
            s.close()
    end = time.time() + seconds
    while time.time() < end:
        if at := boot_drive():
            return at
        time.sleep(0.3)
    raise RuntimeError("BOOT: The board didn't go into its BOOT mode")


# ---------- picotool ----------
def picotool():
    homes = [os.path.join(os.environ.get("LOCALAPPDATA", ""), "Arduino15")] if WINDOWS else \
        [os.path.expanduser("~/Library/Arduino15"), os.path.expanduser("~/.arduino15")]
    if os.environ.get("ARDUINO_DIRECTORIES_DATA"):  # (arduino-cli's own word for another folder)
        homes.insert(0, os.environ["ARDUINO_DIRECTORIES_DATA"])
    homes.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), ".tools", "arduino15"))
    hits = [h for home in homes for h in sorted(glob.glob(os.path.join(home, "packages/rp2040/tools/pqt-picotool/*/picotool" + (".exe" if WINDOWS else ""))))]
    if hits or shutil.which("picotool"):
        return hits[-1] if hits else shutil.which("picotool")
    raise RuntimeError("The RP2350 tools aren't here yet: they come with the first Load to this board, or with Save its firmware")


def run(args, progress=None):
    proc = subprocess.Popen([picotool(), *args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
    out = []
    for line in proc.stdout:
        out.append(line.rstrip())
        if progress and (m := re.search(r"(\d+)%", line)):
            progress(float(m.group(1)))
    text = "\n".join(out)
    if proc.wait():
        if "unable to connect" in text or "permission" in text.lower():
            raise RuntimeError("picotool can't open the board" + (": Linux needs Raspberry Pi's udev rule for it (docs/install.md)" if sys.platform.startswith("linux") else ""))
        raise RuntimeError(next((x for x in reversed(out) if x.strip()), "picotool failed"))
    return text


def restart():
    """Out of BOOT, its firmware again."""
    with contextlib.suppress(RuntimeError):
        run(["reboot"])


def check(port):
    """What the board is (nothing is written; it restarts) — studio.py's board_check, in its words. The chip does not tell of
    a PSRAM: none is taken for granted."""
    into_boot(port)
    try:
        text = run(["info", "-a"])
        with tempfile.TemporaryDirectory(prefix="popka-check-") as tmp:
            head = os.path.join(tmp, "head.bin")
            run(["save", "-r", hex(FLASH), hex(FLASH + 0x100), head])
            with open(head, "rb") as f:
                here = f.read().strip(b"\xff") != b""  # (an Arduino firmware tells nothing of itself — but it is there)
    finally:
        restart()
    grab = lambda name: (re.search(rf"^ *{name}: +(.+)$", text, re.M) or [None, ""])[1].strip()
    return {"chip": grab("type"), "package": grab("package"), "rev": "" if grab("revision") == "Unknown" else grab("revision"), "features": "", "psram": 0,
            "flash": int(re.sub(r"\D", "", grab("flash size")) or 0) // 1024, "usb": "", "mac": grab("chipid").replace("0x", "").upper(),
            "parts": [], "app": None, "empty": not here,
            "firmware": {"project": grab("name"), "version": grab("version"), "date": grab("build date"), "idf": "", "family": ""} if here else None,
            "copy": {"bytes": 16 << 20, "seconds": 55} if here else None}


def save(port, folder, progress):
    """The whole flash into folder/flash.uf2, and how to put it back."""
    into_boot(port)
    try:
        run(["save", "-a", os.path.join(folder, "flash.uf2")], progress)
    finally:
        restart()
    with open(os.path.join(folder, "restore.txt"), "w", encoding="utf-8") as f:
        f.write("All that was in this board's flash before PopkaStudio (saved by PopkaStudio). To put it back: hold BOOT, plug the\n"
                "board in, let go — and copy flash.uf2 to the drive RP2350 that appears.\n")


def write(port, path, offset, tmp):
    """A file's bytes into the flash at offset: as a UF2 on the BOOT drive — no driver, on any system."""
    uf2 = os.path.join(tmp, "data.uf2")
    run(["uf2", "convert", path, "-t", "bin", uf2, "-o", hex(FLASH + offset), "--family", "data"])
    shutil.copyfile(uf2, os.path.join(into_boot(port), "DATA.UF2"))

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
class Stuck(RuntimeError):
    """The board is still in BOOT, dark, and nothing here brings it back: its cable does."""


def label(top):
    """A Windows drive's name — only a removable one's: a network drive is not even asked."""
    import ctypes
    name = ctypes.create_unicode_buffer(64)
    ctypes.windll.kernel32.SetThreadErrorMode(1, None)  # (an empty card reader: no "There is no disk" window)
    if ctypes.windll.kernel32.GetDriveTypeW(top) != 2:
        return ""
    return name.value if ctypes.windll.kernel32.GetVolumeInformationW(top, name, len(name), None, None, None, None, 0) else ""


def boot_drives():
    """The drives of the RP2350s in BOOT. By the name first: this is asked every second and a half, with any board — nobody
    else's disk is opened for it (a slow network one would hold the page up)."""
    if WINDOWS:
        tops = [top for top in (f"{c}:\\" for c in string.ascii_uppercase[3:]) if label(top) == "RP2350"]
    elif sys.platform == "darwin":
        tops = glob.glob("/Volumes/RP2350*")  # (a second one — "RP2350 1")
    else:
        tops = glob.glob("/media/*/RP2350*") + glob.glob("/run/media/*/RP2350*") + glob.glob("/media/RP2350*") + glob.glob("/mnt/RP2350*")
    out = []
    for top in dict.fromkeys(os.path.realpath(t) for t in tops):
        with contextlib.suppress(OSError), open(os.path.join(top, "INFO_UF2.TXT"), encoding="ascii", errors="replace") as f:
            if "RP2350" in f.read(400):
                out.append(top)
    return out


def boot_drive():
    """The RP2350's drive, "" — there is none."""
    return next(iter(boot_drives()), "")


def boot_disks():
    """Linux: the same boards as disks, mounted or not."""
    return glob.glob("/dev/disk/by-id/usb-RPI_RP2*-part1") if sys.platform.startswith("linux") else []


def boot_port():
    """A board in BOOT as usb_ports() lists one: [] or [it]."""
    return [{"port": BOOT_PORT, "name": "BOOT", "usb": BOOT_USB, "mac": ""}] if boot_drive() else []


def alone(port, seconds=3):
    """No other RP2350 in BOOT: picotool talks to any of them, and the core's upload copies a firmware to every such drive. (A
    few seconds: the drive of a board just Loaded may still be going.)"""
    end = time.time() + seconds
    while max(len(boot_drives()), len(boot_disks())) > (port == BOOT_PORT):
        if time.time() > end:
            raise RuntimeError("Another RP2350 board is in its BOOT mode (a drive RP2350): unplug it and try again")
        time.sleep(0.3)


def mount():
    """Linux without automount: the drive by hand, as the core's own upload does it (uf2conv.py)."""
    for disk in boot_disks():
        with contextlib.suppress(OSError, subprocess.SubprocessError):
            subprocess.run(["udisksctl", "mount", "--no-user-interaction", "--block-device", os.path.realpath(disk)],
                           stdin=subprocess.DEVNULL, capture_output=True, timeout=30)


def touch(port):
    """The port opened at 1200 baud and closed: the board goes into BOOT."""
    import serial
    with contextlib.suppress(Exception):  # (it goes while the port is still open: that is no error)
        s = serial.Serial()
        s.port, s.baudrate, s.dtr = port, 1200, True
        s.open()
        time.sleep(0.1)
        s.dtr = False
        s.close()


def into_boot(port, seconds=12):
    """The board into BOOT → its drive."""
    end, again = time.time() + seconds, 0
    while time.time() < end:
        if port != BOOT_PORT and time.time() >= again and (not again or running(port, 0)):
            touch(port)  # (once more while its port is there: lost, if BoardWatch was just asking the board who it is)
            again = time.time() + 2
        if at := boot_drive():
            return at
        mount()
        time.sleep(0.3)
    raise RuntimeError("BOOT: The board didn't go into its BOOT mode")


@contextlib.contextmanager
def boot(port, leave=True):
    """The board in BOOT → its drive; then its firmware again: after a failure always, after a success if leave (a file copied
    to the drive restarts it by itself)."""
    picotool()  # (not here — said before the board is touched: nothing else brings it back)
    alone(port)
    wrong = None
    try:
        yield into_boot(port)
    except Exception as e:  # noqa: BLE001 — whatever it was, the board first
        wrong = e
    if (wrong or leave) and not restart() and not running(port):
        raise Stuck(f"{wrong or 'The board did not restart'}. Unplug the board and plug it back in") from wrong
    if wrong:
        raise wrong


def running(port, seconds=6):
    """The board's port is there: its firmware runs. (A few seconds: it may be just coming back.)"""
    from serial.tools import list_ports
    end = time.time() + seconds
    while not (here := any(p.device == port for p in list_ports.comports())) and time.time() < end:
        time.sleep(0.3)
    return here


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
    """Out of BOOT, its firmware again → did it go."""
    try:
        run(["reboot"])
    except RuntimeError:
        return False
    return True


def check(port):
    """What the board is (nothing is written; it restarts) — studio.py's board_check, in its words. The chip does not tell of
    a PSRAM: none is taken for granted."""
    with boot(port):
        text = run(["info", "-a"])
        with tempfile.TemporaryDirectory(prefix="popka-check-") as tmp:
            head = os.path.join(tmp, "head.bin")
            run(["save", "-r", hex(FLASH), hex(FLASH + 0x100), head])
            with open(head, "rb") as f:
                here = f.read().strip(b"\xff") != b""  # (an Arduino firmware tells nothing of itself — but it is there)
    grab = lambda name: (re.search(rf"^ *{name}: +(.+)$", text, re.M) or [None, ""])[1].strip()
    return {"chip": grab("type"), "package": grab("package"), "rev": "" if grab("revision") == "Unknown" else grab("revision"), "features": "", "psram": 0,
            "flash": int(re.sub(r"\D", "", grab("flash size")) or 0) // 1024, "usb": "", "mac": grab("chipid").replace("0x", "").upper(),
            "parts": [], "app": None, "empty": not here,
            "firmware": {"project": grab("name"), "version": grab("version"), "date": grab("build date"), "idf": "", "family": ""} if here else None,
            "copy": {"bytes": 16 << 20, "seconds": 55} if here else None}


def save(port, folder, progress):
    """The whole flash into folder/flash.uf2, and how to put it back."""
    with boot(port):
        run(["save", "-a", os.path.join(folder, "flash.uf2")], progress)
    with open(os.path.join(folder, "restore.txt"), "w", encoding="utf-8") as f:
        f.write("All that was in this board's flash before PopkaStudio (saved by PopkaStudio). To put it back: hold BOOT, plug the\n"
                "board in, let go — and copy flash.uf2 to the drive RP2350 that appears.\n")


def write(port, path, offset, tmp):
    """A file's bytes into the flash at offset: as a UF2 on the BOOT drive — no driver, on any system."""
    uf2 = os.path.join(tmp, "data.uf2")
    run(["uf2", "convert", path, "-t", "bin", uf2, "-o", hex(FLASH + offset), "--family", "data"])
    with boot(port, leave=False) as drive:
        shutil.copyfile(uf2, os.path.join(drive, "DATA.UF2"))

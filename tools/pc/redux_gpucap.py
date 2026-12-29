#!/usr/bin/env python3
"""The GPU input of one game moment, played through gpu_soft and through PCSX-Redux's GPU (docs/pc-port/gpu-input-capture.md, "GPU input capture").

    .venv/bin/python tools/pc/redux_gpucap.py [--moment cd:12+1100] [--lead 3] [--out build/pc/gpucap] [--name NAME]
                                              [--redux-picture PNG] [--reuse] [--timeout 900] [--keep-redux-vram]

The question it answers: at a moment where the PC's picture and Redux's in-game picture differ, does gpu_soft draw the **same** GP0/GP1
words differently from Redux's GPU (a renderer difference: the R items of `docs/pc-redux.md`, "What Redux does"), or does the game hand the two
GPUs different words or VRAM (a difference above the GPU)? It needs `make disc`'s inputs (`disks/us/MML.cue`), `make pc-game`'s program
and `pc_gpusoft`, and `make redux`.

  1. `pc_game --dump-gpu-at MOMENT OUT/NAME.scn --dump-at MOMENT OUT/pc-NAME.png` (through tools/pc/game_run.py): the VRAM and the GPU
     state `--lead` passes before the moment and every GP0/GP1 word after, as a one-scene `GPUSCN02` file, and the PC's own picture;
  2. (a) `pc_gpusoft --play-scenes`: the scene through gpu_soft again. Its VRAM hash must equal the one the game run printed (the capture
     is exact), and its display area must equal the PC's picture;
  3. (b) the same scene through Redux (the player of tools/pc/redux/gpu_player.S built with BIG_INPUT: the scene carries a whole VRAM, so
     the readback shares the input buffer; one headless run as tools/pc/redux_vram.py);
  4. the display areas are compared: (a) with (b) [the renderers on the same words], (b) with Redux's picture of the game at that moment
     (`--redux-picture`, the PNG `tools/pc/redux_frame.py` wrote) [Redux's GPU on the captured words against Redux running the game],
     and (a) with the PC's picture. For every pair with a difference: the count, the bounding box, the size of the steps, the rows, and
     the primitives of the captured stretch that cover the differing pixels (kind, textured, shaded, size).
  5. a verdict: (a) != (b) and (b) = Redux's picture: the difference is the renderers' (gpu_soft against Redux's GPU) on words both got;
     (b) != Redux's picture: the words or the VRAM differ above the GPU.

Everything is game output and stays under build/ (an --out outside it is exit 2, as for every runner); nothing of it is quoted or
committed. Last line `gpucap: <verdict>`; exit 0 the measurement was made, 1 the capture was not exact or a run failed, 2 setup error.
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import threading
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import buildpath  # noqa: E402
import redux_frame  # noqa: E402
import redux_vram as rv  # noqa: E402
import smoke  # noqa: E402

BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "gpucap"
SCRATCH_PARENT = BUILD / "pc" / "gpucap-work"
GAME_RUN = ROOT / "tools" / "pc" / "game_run.py"
EXPORTER = ROOT / "build" / "pc" / "pc_gpusoft"
CAPTURE_PROGRAM = ROOT / "build" / "pc" / "pc_game"       # what game_run.py runs by default

CAPTURE_RE = re.compile(r"^pc_game: captured GPU input up to moment (\S+) to (\S+): (\d+) words, (\d+) primitives, pass=(\d+) cd=(\d+) "
                        r"since=(\d+) vblank=(\d+) vram_hash=0x([0-9a-f]{8}) sx=(\d+) sy=(\d+) mode=(\d+)$", re.M)
MOMENT_RE = re.compile(r"^(pass:[0-9]+|cd:[0-9]+\+[0-9]+)$")


class SetupError(Exception):
    """Something the run needs is missing: exit status 2."""


class RunError(Exception):
    """A step ran and failed (the capture is not exact, Redux stopped): exit status 1."""


# --- the scene ---------------------------------------------------------------------------------------------------

def vram_hash(vram):
    """The FNV-1a (32 bit) over the VRAM bytes, gpu_soft_vram_hash's definition (src/pc/gpu/gpu_soft.c)."""
    h = 2166136261
    for b in vram:
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return h


class Display:
    """The display area GP1 left: start in VRAM, size from the mode bits, blanked (src/pc/gpu/display.c)."""

    WIDTHS = (256, 320, 512, 640)

    def __init__(self, start_x=0, start_y=0, mode=0, off=1):
        self.x, self.y, self.mode, self.off = start_x, start_y, mode, off
        self.w = 368 if mode & 0x40 else self.WIDTHS[mode & 3]
        self.h = 480 if mode & 0x24 == 0x24 else 240
        self.depth24 = (mode >> 4) & 1


def display_of(chunks):
    """The Display after the scene's GP1 words (GP1(00h) resets: blanked, start 0,0, mode 0)."""
    x = y = mode = 0
    off = 1
    for kind, words in chunks:
        if kind != rv.KIND_GP1:
            continue
        for w in words:
            cmd = (w >> 24) & 0x3F
            if cmd == 0:
                x = y = mode = 0
                off = 1
            elif cmd == 3:
                off = w & 1
            elif cmd == 5:
                x, y = w & 0x3FF, (w >> 10) & 0x1FF
            elif cmd == 8:
                mode = w & 0x7F
    return Display(x, y, mode, off)


def sext11(v):
    v &= 0x7FF
    return v - 0x800 if v & 0x400 else v


class Prim:
    """One primitive of the captured stretch: `index` (its number among the primitives), command byte, a label, its vertices on the screen
    (the drawing offset applied), the drawing area at the time and the colours' flags."""

    def __init__(self, index, cmd, verts, area, offset):
        self.index, self.cmd, self.verts, self.area, self.offset = index, cmd, verts, area, offset
        self.rect = 0x60 <= cmd <= 0x7F
        self.textured = bool(cmd & 4)
        self.semi = bool(cmd & 2)
        self.gouraud = (not self.rect) and bool(cmd & 0x10)
        self.quad = (not self.rect) and bool(cmd & 8)
        self.raw = bool(cmd & 1) if self.textured else False

    def label(self):
        if self.rect:
            size = {0: "var", 1: "1x1", 2: "8x8", 3: "16x16"}[(self.cmd >> 3) & 3]
            kind = f"rect-{size}"
        else:
            kind = "quad" if self.quad else "tri"
        flags = [f for f, on in (("textured", self.textured), ("gouraud", self.gouraud), ("semi", self.semi), ("raw", self.raw)) if on]
        return f"{kind} {'+'.join(flags) or 'flat'} (cmd {self.cmd:02X})"

    def bbox(self):
        xs, ys = [v[0] for v in self.verts], [v[1] for v in self.verts]
        return min(xs), min(ys), max(xs), max(ys)

    def triangles(self):
        v = self.verts
        if self.rect:
            return []
        return [(v[0], v[1], v[2])] + ([(v[1], v[2], v[3])] if self.quad else [])

    def covers(self, x, y, slack=1.0):
        """True when the pixel (x, y) lies in the primitive, to within `slack` pixels outside its edges (the attribution is about which
        primitive a pixel belongs to, not about the rasterizer's edge rule)."""
        a1, b1, a2, b2 = self.area
        if not (a1 <= x <= a2 and b1 <= y <= b2):
            return False
        if self.rect:
            x0, y0, x1, y1 = self.bbox()
            return x0 <= x < x1 and y0 <= y < y1
        for (ax, ay), (bx, by), (cx, cy) in self.triangles():
            area2 = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax)
            if area2 == 0:
                continue
            sign = 1 if area2 > 0 else -1
            inside = True
            for (px, py), (qx, qy) in (((ax, ay), (bx, by)), ((bx, by), (cx, cy)), ((cx, cy), (ax, ay))):
                length = ((qx - px) ** 2 + (qy - py) ** 2) ** 0.5
                if length == 0 or sign * ((qx - px) * (y - py) - (qy - py) * (x - px)) / length < -slack:
                    inside = False
                    break
            if inside:
                return True
        return False


def primitives(chunks):
    """The polygons and rectangles of the scene's GP0 commands after the preamble, in order, with the drawing environment each saw
    (GP0(E3h..E5h)). The preamble is everything up to and including the last GP1 chunk before the first command that is not an
    environment word, a reset fill, the upload or a GP1 chunk of the preamble: gpucap.c writes it, so it ends at the display words."""
    area = (0, 0, 0, 0)
    off = (0, 0)
    tl = (0, 0)
    out = []
    n = 0
    for kind, words in chunks:
        if kind != rv.KIND_GP0_CMD or not words:
            continue
        w0 = words[0]
        cmd = w0 >> 24
        if cmd == 0xE3:
            tl = (w0 & 0x3FF, (w0 >> 10) & 0x3FF)
            area = (tl[0], tl[1], area[2], area[3])
        elif cmd == 0xE4:
            area = (area[0], area[1], w0 & 0x3FF, (w0 >> 10) & 0x3FF)
        elif cmd == 0xE5:
            off = (sext11(w0), sext11(w0 >> 11))
        elif 0x20 <= cmd <= 0x7F and not 0x40 <= cmd <= 0x5F:
            verts = decode_vertices(cmd, words, off)
            if verts:
                out.append(Prim(n, cmd, verts, area, off))
            n += 1
    return out


def decode_vertices(cmd, words, off):
    """The vertices (x, y) of a polygon or rectangle command's words with the offset added; None for a command this does not decode."""
    ox, oy = off
    tex, gou = bool(cmd & 4), bool(cmd & 0x10)
    if 0x60 <= cmd <= 0x7F:
        if len(words) < 2:
            return None
        x, y = sext11(words[1]) + ox, sext11(words[1] >> 16) + oy
        size = (cmd >> 3) & 3
        if size == 0:
            idx = 3 if tex else 2
            if len(words) <= idx:
                return None
            w, h = words[idx] & 0xFFFF, words[idx] >> 16
        else:
            w = h = (0, 1, 8, 16)[size]
        return [(x, y), (x + w, y + h)]
    nverts = 4 if cmd & 8 else 3
    verts, i = [], 1
    for k in range(nverts):
        if k and gou:
            i += 1
        if i >= len(words):
            return None
        verts.append((sext11(words[i]) + ox, sext11(words[i] >> 16) + oy))
        i += 1 + (1 if tex else 0)
    return verts


# --- pictures ----------------------------------------------------------------------------------------------------

_EXPAND = [(c << 3) | (c >> 2) for c in range(32)]


def display_rgb(vram, d):
    """The display area of a 1 MiB VRAM image (bytes) as w * h * 3 RGB bytes, as src/pc/gpu/display.c makes it (15-bit only; 24-bit is a
    ValueError); a blanked display is black."""
    if d.depth24:
        raise ValueError("a 24-bit display area is not supported here")
    if d.off:
        return bytes(d.w * d.h * 3)
    hw = rv.halfwords(vram)
    out = bytearray()
    for row in range(d.h):
        base = ((d.y + row) % rv.VRAM_H) * rv.VRAM_W
        for col in range(d.w):
            p = hw[base + (d.x + col) % rv.VRAM_W]
            out += bytes((_EXPAND[p & 31], _EXPAND[(p >> 5) & 31], _EXPAND[(p >> 10) & 31]))
    return bytes(out)


class PicDiff:
    """What differs between two pictures of w x h (8-bit RGB bytes)."""

    def __init__(self, a, b, w, h):
        self.w, self.h = w, h
        self.pixels = []                    # (x, y)
        self.max_step = {}                  # max channel difference in 5-bit steps -> pixel count
        self.max_diff = 0
        self.lighter = self.darker = 0      # a brighter / darker than b (sum of channels)
        for i in range(w * h):
            p, q = a[3 * i:3 * i + 3], b[3 * i:3 * i + 3]
            if p == q:
                continue
            d = max(abs(p[0] - q[0]), abs(p[1] - q[1]), abs(p[2] - q[2]))
            self.max_diff = max(self.max_diff, d)
            step = -(-d // 8)
            self.max_step[step] = self.max_step.get(step, 0) + 1
            if sum(p) > sum(q):
                self.lighter += 1
            else:
                self.darker += 1
            self.pixels.append((i % w, i // w))
        self.count = len(self.pixels)

    def __bool__(self):
        return self.count != 0

    def bbox(self):
        if not self.pixels:
            return None
        xs, ys = [p[0] for p in self.pixels], [p[1] for p in self.pixels]
        return min(xs), min(ys), max(xs), max(ys)

    def rows_above(self, y):
        return sum(1 for p in self.pixels if p[1] < y)

    def describe(self):
        if not self:
            return "MATCH"
        x0, y0, x1, y1 = self.bbox()
        steps = ", ".join(f"{n} px of {s} step{'s' if s != 1 else ''}" for s, n in sorted(self.max_step.items())[:4])
        more = "" if len(self.max_step) <= 4 else f", {sum(n for s, n in self.max_step.items() if s > 4)} px of more than 4"
        return (f"{self.count} px differ, bbox ({x0},{y0})-({x1},{y1}), max channel difference {self.max_diff}, "
                f"largest channel step of a pixel: {steps}{more}; a brighter in {self.lighter}, darker in {self.darker}")


def attribute(diff, prims, disp):
    """{label: (pixels, distinct primitives)} for the differing pixels of `diff`: each is given to the last primitive of the stretch
    that covers it (VRAM position = display position + the display start); pixels no primitive covers are 'none'."""
    out = {}
    seen = {}
    for x, y in diff.pixels:
        vx, vy = (x + disp.x) % rv.VRAM_W, (y + disp.y) % rv.VRAM_H
        owner = None
        for p in reversed(prims):
            if p.covers(vx, vy):
                owner = p
                break
        key = owner.label() if owner else "none"
        n, ids = out.get(key, (0, set()))
        ids.add(owner.index if owner else -1)
        out[key] = (n + 1, ids)
    return {k: (n, len(ids)) for k, (n, ids) in out.items()}


def size_stats(prims, label):
    """(min, max) of the bounding boxes' width and height among the primitives with this label."""
    ws, hs = [], []
    for p in prims:
        if p.label() == label:
            x0, y0, x1, y1 = p.bbox()
            ws.append(x1 - x0)
            hs.append(y1 - y0)
    return (min(ws), max(ws), min(hs), max(hs)) if ws else None


# --- the steps ---------------------------------------------------------------------------------------------------

def file_identity(path):
    """(the path behind every link, (device, inode) or None when it does not exist): two names of one file agree in at least one."""
    real = os.path.realpath(path)
    try:
        st = os.stat(real)
    except OSError:
        return real, None
    return real, (st.st_dev, st.st_ino)


def reject_collisions(outputs, inputs):
    """Every file the run writes (`outputs`) differs from every other one and from every file it reads (`inputs`), by resolved path and by
    file identity (a hard link or a link in an input's path is the same file as its target); each is a list of (path, what). Raises
    SetupError naming the pair: an output over an input would replace what the comparison reads (a reference picture the replay then
    overwrites makes the verdict true by construction), and two outputs over one file would leave only the last."""
    seen = [(role, what, *file_identity(p)) for role, items in (("output", outputs), ("input", inputs)) for p, what in items]
    for i, (role_a, what_a, real_a, id_a) in enumerate(seen):
        for role_b, what_b, real_b, id_b in seen[:i]:
            if "output" not in (role_a, role_b):
                continue
            if real_a == real_b or (id_a is not None and id_a == id_b):
                raise SetupError(f"{what_a} and {what_b} are the same file ({real_a}): one run's outputs must not overwrite each other or "
                                 f"anything it reads")


def cue_images(cue, resolve=False):
    """The image files a CUE sheet names (its FILE lines, beside the sheet), as paths; a sheet that cannot be read names none. `resolve`
    follows a link the sheet itself is first (the Redux step's reader: `run_words` copies the BIN from beside the resolved sheet);
    without it the images lie beside the path as given (the capture's reader, pc_game's `join_path(cue_path, ...)`)."""
    cue = Path(cue).resolve() if resolve else Path(cue)
    try:
        text = cue.read_text(errors="replace")
    except OSError:
        return []
    return [cue.parent / m for m in re.findall(r'^\s*FILE\s+"([^"/]+)"', text, re.M)]


def run_inputs(args, redux_pic):
    """Every file a step of the run reads, as (path, what): the destinations of the outputs must not be any of them. The capture's game
    run (game_run.py, `pc_game`: the program, the disc image it opens, which is game_run.py's default and not --cue), Redux (binary, the
    private copy's source image, ELF, EXE, scripts), the exporter and the reference picture."""
    inputs = []
    for cue, tag, resolve in ((args.cue, "--cue", True), (ROOT / game_run_default_cue(), "the capture's disc image", False)):
        inputs.append((Path(cue).resolve() if resolve else Path(cue), tag))
        inputs += [(img, f"the disc image's BIN ({tag})") for img in cue_images(cue, resolve)]
    inputs += [(Path(a), what) for a, what in ((args.elf, "--elf"), (args.exe, "--exe"), (args.redux, "--redux"),
                                               (args.exporter, "--exporter"), (CAPTURE_PROGRAM, "the capture program (pc_game)"),
                                               (GAME_RUN, "game_run.py"), (BOOT, "the boot script"), (PROBE, "the probe script"))]
    if redux_pic is not None:
        inputs.append((redux_pic, "--redux-picture"))
    return inputs


def game_run_default_cue():
    """game_run.py's default --cue (what the capture's `pc_game` opens), read from the script so the two cannot drift apart."""
    m = re.search(r'^DEFAULT_CUE = "([^"]+)"', GAME_RUN.read_text(), re.M)
    return m.group(1) if m else "disks/us/MML.cue"


def under_build(path, what):
    return buildpath.under_build(path, what, build=BUILD, error=SetupError)


def run_capture(moment, lead, scn, pic, log, timeout):
    """pc_game through game_run.py: the scene and the PC's picture of `moment`. Returns the capture line's fields (a dict)."""
    cmd = [sys.executable, str(GAME_RUN), "--timeout", str(timeout), "--log", str(log), "--",
           "--dump-gpu-at", moment, str(scn), "--gpu-lead", str(lead), "--dump-at", moment, str(pic)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    text = log.read_text(errors="replace") if log.is_file() else ""
    if r.returncode == 2:
        raise SetupError((r.stdout + r.stderr).strip().splitlines()[-1] if (r.stdout + r.stderr).strip() else "game_run.py: setup error")
    if r.returncode != 0:
        raise RunError(f"the game run failed: {r.stdout.strip().splitlines()[0] if r.stdout.strip() else r.returncode}")
    m = CAPTURE_RE.search(text)
    if m is None:
        raise RunError("the game run printed no capture line")
    keys = ("moment", "file", "words", "prims", "pass", "cd", "since", "vblank", "hash", "sx", "sy", "mode")
    got = dict(zip(keys, m.groups()))
    for k in ("words", "prims", "pass", "cd", "since", "vblank", "sx", "sy", "mode"):
        got[k] = int(got[k])
    got["hash"] = int(got["hash"], 16)
    return got


def run_ours(exporter, scn, out):
    Path(out).mkdir(parents=True, exist_ok=True)         # the C command wants an existing plain directory under build/
    r = subprocess.run([str(exporter), "--play-scenes", str(scn), str(out)], capture_output=True, text=True)
    if r.returncode != 0:
        raise RunError(f"{exporter} --play-scenes failed ({r.returncode}): {(r.stdout + r.stderr).strip()[-300:]}")
    return (Path(out) / "0000.vram").read_bytes()


def make_scratch(parent):
    parent.mkdir(parents=True, exist_ok=True)
    import tempfile
    return Path(tempfile.mkdtemp(prefix="mml-gpucap-", dir=parent))


def run_theirs(redux, scene, work, timeout, log):
    ok, message, got, bios = rv.run_redux(Path(redux), [scene], work, timeout, log, big=True)
    if not ok or 0 not in got:
        raise RunError(f"Redux: {message}")
    r = got[0]
    if r.error:
        raise RunError("Redux: the player reported: " + rv.guest_error_text(r.error))
    if len(r.vram) != rv.VRAM_BYTES:
        raise RunError("Redux: no VRAM image")
    return r.vram, bios


def read_picture(path):
    w, h, rgb = redux_frame.read_png(Path(path).read_bytes())
    return w, h, rgb


def write_png(path, w, h, rgb):
    buildpath.write_output_file(path, redux_frame.png_bytes(w, h, rgb), "a picture", SetupError)


def diff_picture(a, b, w, h):
    """The b picture dimmed, the pixels where a differs red."""
    out = bytearray()
    for i in range(w * h):
        p, q = a[3 * i:3 * i + 3], b[3 * i:3 * i + 3]
        out += b"\xff\x00\x00" if p != q else bytes(c // 3 for c in q)
    return bytes(out)


def report_pair(name, left, right, diff, prims, disp, width_note=""):
    """Prints the lines about one comparison and returns its PicDiff."""
    print(f"gpucap: {name}: {diff.describe()}{width_note}")
    if diff:
        top = diff.rows_above(140)
        print(f"gpucap:   {top} of the {diff.count} differing pixels lie above row 140")
        attr = attribute(diff, prims, disp)
        for label, (n, k) in sorted(attr.items(), key=lambda kv: -kv[1][0])[:6]:
            st = size_stats(prims, label)
            size = f"; bounding boxes of this kind in the stretch: width {st[0]}..{st[1]}, height {st[2]}..{st[3]}" if st else ""
            print(f"gpucap:   {n} px on {k} primitive{'s' if k != 1 else ''} of kind {label}{size}")
    return diff


# --- Redux running the game: the words it hands its GPU ---------------------------------------------------------

PROBE = ROOT / "redux" / "gpuwords_probe.lua"
BOOT = ROOT / "redux" / "boot_smoke.lua"
GW_MOMENT_RE = re.compile(r"^moment (\S+) pass=(\d+) cd=(\d+) since=(\d+) w=(\d+) h=(\d+) bpp=(\d+) bytes=(\d+)$")
GW_END_RE = re.compile(r"^end errors=(\d+) calls=(\d+) packets=(\d+)$")


def cmd_length(words, i):
    """The number of words of the GP0 command that starts at words[i] (a packet's words are one or several commands: a DR_ENV holds six
    Exx commands); an unknown or partial command takes the rest."""
    w = words[i]
    cmd = w >> 24
    n = len(words) - i
    if 0x20 <= cmd <= 0x3F:
        verts = 4 if cmd & 8 else 3
        per = 2 if cmd & 4 else 1
        need = 1 + verts * per + ((verts - 1) if cmd & 0x10 else 0)
    elif 0x60 <= cmd <= 0x7F:
        need = 2 + (1 if cmd & 4 else 0) + (1 if ((cmd >> 3) & 3) == 0 else 0)
    elif cmd == 0x02:
        need = 3
    elif cmd in (0x80, 0xA0, 0xC0):
        need = 4 if cmd == 0x80 else 3
    elif 0x40 <= cmd <= 0x5F:
        need = (3 + (1 if cmd & 0x10 else 0)) if not cmd & 8 else n
    else:
        need = 1
    return min(need, n)


def redux_commands(text):
    """(moment record, [(call, slot, addr, [word, ...])]): the probe's log as GP0 commands in order (a packet split into its commands:
    `addr` is the packet's, `slot` the OT entry before it). A log without its `end` line, or with an `error` line, is a RunError."""
    moment, packets, ended = None, [], None
    for line in text.splitlines():
        f = line.split()
        if not f:
            continue
        if f[0] == "moment":
            m = GW_MOMENT_RE.match(line)
            if m is None:
                raise RunError(f"the words log has a malformed moment line: {line[:80]}")
            moment = dict(zip(("spec", "pass", "cd", "since", "w", "h", "bpp", "bytes"), m.groups()))
            for k in ("pass", "cd", "since", "w", "h", "bpp", "bytes"):
                moment[k] = int(moment[k])
        elif f[0] == "p":
            call, slot, addr, n = int(f[1]), int(f[2], 16), int(f[3], 16), int(f[4])
            words = [int(x, 16) for x in f[5:]]
            if len(words) != n:
                raise RunError(f"the words log has a packet of {len(words)} words that says {n}")
            i = 0
            while i < len(words):
                k = cmd_length(words, i)
                packets.append((call, slot, addr, words[i:i + k]))
                i += k
        elif f[0] == "error":
            raise RunError("the words probe reported: " + line[:200])
        elif f[0] == "end":
            ended = GW_END_RE.match(line)
    if moment is None or ended is None:
        raise RunError("the words log is incomplete (no moment line or no end line)")
    if int(ended.group(1)) != 0:
        raise RunError("the words probe ended with errors")
    return moment, packets


def pc_commands(chunks):
    """([ot], [direct]): the capture's recorded GP0 commands after the 14 start-state chunks (gpucap.c: reset, four fills, the upload with
    its data, six environment words, the display words), each a list of words, split by provenance: `ot` the commands of the packets the
    ordering-table walker delivered, `direct` the others (libgpu's PutDrawEnv, LoadImage, ... sent them straight to the GPU). The
    provenance is in the metadata chunks (kind 4, one word: the packet's word count; written before the packet's words, outside the words
    any GPU receives), so every command word is the game's own: a NOP of the game's is a command like any other and keeps its provenance.
    The next `count` words of GP0 command and image chunks are the packet's (the image words of an upload that continues across
    packets count); a command recorded when it completes may take words of two packets, which the counts allow. Counts that do not
    frame the commands exactly (a command that outlasts the counts, a packet whose words never come, any other chunk inside a packet)
    are a RunError."""
    ot, direct = [], []
    left = 0                                            # words of the announced OT packets still to come
    for kind, ws in chunks[14:]:
        if kind == rv.KIND_META:
            if len(ws) != 1:
                raise RunError("the capture's metadata chunk does not hold exactly one word")
            left += ws[0]
            continue
        if kind not in (rv.KIND_GP0_CMD, rv.KIND_GP0_DATA):
            if left:
                raise RunError("the capture's ordering-table packets do not frame its words (a GP1 or read chunk inside a packet)")
            continue
        from_ot = left > 0
        if from_ot:
            if len(ws) > left:
                raise RunError("the capture's ordering-table packets do not frame its commands (a command is longer than the packets "
                               "announced)")
            left -= len(ws)
        if kind == rv.KIND_GP0_CMD:
            (ot if from_ot else direct).append(list(ws))
    if left:
        raise RunError("the capture's last ordering-table packet is incomplete")
    return ot, direct


def compare_commands(pc, theirs):
    """The first difference between the PC's OT command list and Redux's: None when equal, else a dict (index, pc command, redux entry)
    and the counts. Both lists are the commands of ordering-table packets only (`pc_commands`' `ot`, `redux_commands`' packets): what the
    game hands either GPU directly, GP1 words, upload data and GPUREAD words are not in them, so equal lists say nothing about those."""
    n = min(len(pc), len(theirs))
    for i in range(n):
        if pc[i] != theirs[i][3]:
            return {"index": i, "pc": pc[i], "redux": theirs[i], "pc_count": len(pc), "redux_count": len(theirs)}
    if len(pc) != len(theirs):
        return {"index": n, "pc": pc[n] if n < len(pc) else None, "redux": theirs[n] if n < len(theirs) else None,
                "pc_count": len(pc), "redux_count": len(theirs)}
    return None


def differing_words(a, b):
    """The number of word positions at which two commands differ (a missing word counts)."""
    return sum(1 for i in range(max(len(a), len(b))) if i >= len(a) or i >= len(b) or a[i] != b[i])


def describe_command(ws):
    """The kind, the word count and, for a polygon or rectangle, the vertex coordinates of a command; never the words themselves (captured
    packets are game output: they stay in the files under build/ the run was asked to keep)."""
    cmd = ws[0] >> 24
    if 0x20 <= cmd <= 0x3F or 0x60 <= cmd <= 0x7F:
        verts = decode_vertices(cmd, ws, (0, 0))
        if verts:
            p = Prim(0, cmd, verts, (0, 0, 0, 0), (0, 0))
            return f"{p.label()}, {len(ws)} words, vertices " + " ".join(f"({x},{y})" for x, y in verts)
    return f"command {cmd:02X}, {len(ws)} words"


def direct_summary(direct):
    """'E1 x2, A0 x1': the command bytes of the directly sent commands with their counts."""
    counts = {}
    for ws in direct:
        counts[ws[0] >> 24] = counts.get(ws[0] >> 24, 0) + 1
    return ", ".join(f"{c:02X} x{n}" for c, n in sorted(counts.items())) or "none"


def free_port():
    import socket
    with socket.socket() as sk:
        sk.bind(("127.0.0.1", 0))
        return sk.getsockname()[1]


BUILD_REDUX = ROOT / "tools" / "build_redux.sh"
BUILT_REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
REDUX_STAGE = "pcsx-redux-build"


def webserver_loopback_build(redux):
    """True when `redux` is the Redux binary `make redux` built with the current patch set. Redux (pin 6a5223a1) binds its web server to
    0.0.0.0 unless tools/redux-patches/0002-webserver-loopback.patch is in the build: the API reads and writes the emulated machine and has
    no authentication. tools/build_redux.sh knows what the patch set is (its BUILD_ID covers tools/redux-patches/*.patch): `--check-stamp`
    exits 0 when the stage's stamp holds the current BUILD_ID and its output is there. Any other binary (`--redux PATH`) is not known to
    be that build."""
    if Path(redux).resolve() != Path(BUILT_REDUX).resolve():
        return False
    return subprocess.run([str(BUILD_REDUX), "--check-stamp", REDUX_STAGE], capture_output=True).returncode == 0


def require_webserver_policy(args):
    """The web-server rule of --redux-words, before any subprocess starts: the Redux binary was built with the current patch set (so its
    web server listens on 127.0.0.1 only), or --allow-open-webserver says to accept a server on every interface (a warning line). Else
    SetupError naming `make redux`."""
    if not args.redux_words:
        return
    if webserver_loopback_build(args.redux):
        return
    if args.allow_open_webserver:
        print("gpucap: warning: --allow-open-webserver: Redux's web server listens on every interface (0.0.0.0, no authentication; it can "
              "read and write the emulated machine) for the minutes of the run", file=sys.stderr)
        return
    raise SetupError(f"--redux-words: {args.redux} is not the Redux build of the current patch set ({REDUX_STAGE} stamp stale or missing, "
                     f"or another binary), and its web server listens on every interface (0.0.0.0, no authentication) unless built with "
                     f"tools/redux-patches/0002-webserver-loopback.patch: run `make redux`. --allow-open-webserver accepts the "
                     f"exposure for the run")


def fetch_vram(flag, port, timeout, out):
    """Thread: when the probe has paused Redux at the moment (`flag` exists), GET the whole VRAM from its web server into out['vram'], then
    resume it; an error goes to out['error']. Ends when out['stop'] is set or after `timeout` seconds."""
    import urllib.request
    t0 = time.monotonic()
    while not flag.exists():
        if out.get("stop") or time.monotonic() - t0 > timeout:
            return
        time.sleep(0.2)
    base = f"http://127.0.0.1:{port}/api/v1"
    try:
        err = None
        for attempt in range(50):
            try:
                with urllib.request.urlopen(base + "/gpu/vram/raw", timeout=30) as r:
                    data = r.read()
                err = None
                break
            except OSError as e:           # the server may need a moment after the pause
                err = e
                time.sleep(0.2)
        if err is not None:
            raise err
        out["vram"] = data
    except Exception as e:                 # noqa: BLE001 -- reported by the caller
        out["error"] = str(e)
    finally:
        try:
            req = urllib.request.Request(base + "/execution-flow?function=resume", method="POST", data=b"")
            urllib.request.urlopen(req, timeout=30).read()
        except Exception as e:             # noqa: BLE001
            out.setdefault("error", f"resume: {e}")


DRAW_OTAG_SYMBOL = "DrawOTag"


def run_words(args, moment, lead, out, pre_paths):
    """One boot of the game in Redux with gpuwords_probe.lua: returns (moment record, commands, the display area as RGB bytes, the whole
    VRAM at the moment as Redux's web server gives it)."""
    cue, elf, exe, redux = (Path(p).resolve() for p in (args.cue, args.elf, args.exe, args.redux))
    for what, p in (("disc image cue (make disc)", cue), ("ELF (make)", elf), ("EXE (make)", exe), ("boot script", BOOT),
                    ("probe script", PROBE)):
        if not p.is_file():
            raise SetupError(f"no {what}: {p}")
    parent = pre_paths
    parent.mkdir(parents=True, exist_ok=True)
    work = make_scratch(parent)
    try:
        symbols = smoke.elf_symbols(elf)
        by_name = {n: a for n, a, _, _ in symbols}
        if DRAW_OTAG_SYMBOL not in by_name:
            raise SetupError(f"{DRAW_OTAG_SYMBOL} is not in the ELF")
        try:
            syms = redux_frame.probe_syms(symbols, exe)
        except redux_frame.SetupError as e:
            raise SetupError(str(e)) from e
        smoke_syms = work / "smoke_syms.lua"
        smoke.write_syms(elf, smoke_syms, ranges=smoke.SMOKE_RANGES)
        gw_syms = work / "gw_syms.lua"
        gw_syms.write_text(smoke.syms_lua({"Main_gp": syms["Main_gp"], "Main_entry": syms["Main_entry"], "Loop_top": syms["Loop_top"],
                                           "Cd_request_finish": syms["Cd_request_finish"], "DrawOTag": by_name[DRAW_OTAG_SYMBOL]}))
        result, log, raw = work / "result.txt", work / "gw.log", work / "shot.raw"
        env = dict(os.environ, MML_SMOKE_RESULT=str(result), MML_SMOKE_SYMS=str(smoke_syms), MML_SMOKE_NO_INPUT="1",
                   MML_SMOKE_PROBE=str(PROBE), MML_GW_LOG=str(log), MML_GW_RAW=str(raw), MML_GW_MOMENT=moment,
                   MML_GW_LEAD=str(lead), MML_GW_SYMS=str(gw_syms))
        for k in ("MML_SMOKE_SHOTS", "MML_SMOKE_MENU_DWELL"):
            env.pop(k, None)
        # a private copy of the image (0.5 GB): the run takes many minutes and `make disc` rewrites build/us/MML.bin meanwhile
        images = cue_images(cue, resolve=True)               # the reader run_inputs() registered the collision check with
        if not images or not images[0].is_file():
            raise SetupError(f"{cue}: no FILE line naming an image beside it")
        shutil.copyfile(images[0], work / images[0].name)
        shutil.copyfile(cue, work / "MML.cue")
        cmd = smoke.redux_command(redux, work / "MML.cue", BOOT, (work / "mc1.mcd", work / "mc2.mcd"))
        cmd.insert(cmd.index("-interpreter") + 1, "-softgpu")
        port = free_port()
        cmd[cmd.index("-no-ui") + 1:cmd.index("-no-ui") + 1] = ["-webserver", "-webserver-port", str(port)]
        env["MML_GW_PAUSE"] = str(work / "paused.flag")
        fetched = {}
        fetcher = threading.Thread(target=fetch_vram, args=(work / "paused.flag", port, args.timeout, fetched), daemon=True)
        fetcher.start()
        with smoke.terminate_guard() as guard:
            guard.check()
            r = smoke.run_group(cmd, cwd=work, env=env, timeout=args.timeout, grace=5.0, log=work / "redux.log")
            guard.check()
        fetched["stop"] = True
        fetcher.join(timeout=5)
        text = result.read_text() if result.is_file() else ""
        log_text = log.read_text() if log.is_file() else ""
        data = raw.read_bytes() if raw.is_file() else b""
        tail = ""
        if (work / "redux.log").is_file():
            lines = (work / "redux.log").read_text(errors="replace").strip().splitlines()[-6:]
            tail = " | " + " | ".join(lines) if lines else ""
        if r.exception:
            raise RunError(f"Redux reported a CPU exception: {r.exception.strip()}{tail}")
        if r.timed_out:
            raise RunError(f"Redux: wall-clock timeout of {args.timeout:g} s{tail}")
        if "gpuwords-probe" not in text or r.returncode != 0:
            raise RunError(f"Redux: the run did not end by the probe: {text.strip() or 'no result'} (status {r.returncode}){tail}")
        if args.keep_words_log:                    # only once the run's result is checked: a failed run publishes nothing
            buildpath.write_output_file(args.keep_words_log, log_text, "the words log", SetupError)
        rec, packets = redux_commands(log_text)
        if len(data) != rec["bytes"]:
            raise RunError("the screenshot is missing or has the wrong size")
        rgb = redux_frame.to_rgb(data, rec["w"], rec["h"], rec["bpp"], 0)
        if "error" in fetched:
            raise RunError(f"Redux: reading the VRAM through the web server failed: {fetched['error']}")
        if len(fetched.get("vram", b"")) != rv.VRAM_BYTES:
            raise RunError("Redux: no VRAM image from the web server")
        return rec, packets, rgb, fetched["vram"], r.bios
    finally:
        shutil.rmtree(work, ignore_errors=True)


def vram_regions(a, b, top=12, block=64):
    """[(count, (x0, y0, x1, y1), (bx, by))] of the blocks (block x block pixels) where two VRAM images differ, most pixels first, and the
    total count."""
    ha, hb = rv.halfwords(a), rv.halfwords(b)
    cells = {}
    total = 0
    for i in range(rv.VRAM_W * rv.VRAM_H):
        if ha[i] == hb[i]:
            continue
        total += 1
        y, x = divmod(i, rv.VRAM_W)
        key = (x // block, y // block)
        c = cells.get(key)
        if c is None:
            cells[key] = [1, x, y, x, y]
        else:
            c[0] += 1
            c[1], c[2], c[3], c[4] = min(c[1], x), min(c[2], y), max(c[3], x), max(c[4], y)
    rows = sorted(((c[0], (c[1], c[2], c[3], c[4]), k) for k, c in cells.items()), key=lambda t: -t[0])
    return rows[:top], total, len(cells)


def report_vram(name, a, b, disp):
    rows, total, nblocks = vram_regions(a, b)
    if total == 0:
        print(f"gpucap: {name}: the whole VRAM is equal")
        return 0
    inside = 0
    ha, hb = rv.halfwords(a), rv.halfwords(b)
    for y in range(disp.y, disp.y + disp.h):
        for x in range(disp.x, disp.x + disp.w):
            i = (y % rv.VRAM_H) * rv.VRAM_W + x % rv.VRAM_W
            inside += ha[i] != hb[i]
    print(f"gpucap: {name}: {total} of {rv.VRAM_W * rv.VRAM_H} VRAM pixels differ in {nblocks} 64x64 blocks; {inside} of them in the "
          f"display area, {total - inside} elsewhere")
    for n, (x0, y0, x1, y1), (bx, by) in rows:
        print(f"gpucap:   block ({bx * 64},{by * 64}): {n} px, bbox ({x0},{y0})-({x1},{y1})")
    return total


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--moment", default="cd:12+1100", help="the game moment (pc_game --dump-at syntax), default cd:12+1100")
    ap.add_argument("--lead", type=int, default=3, help="passes before the moment at which the capture starts (default 3)")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="the output directory (default build/pc/gpucap; must be under build/)")
    ap.add_argument("--name", help="file stem of the outputs (default from the moment)")
    ap.add_argument("--redux-picture", metavar="PNG", help="Redux's picture of the game at the moment (tools/pc/redux_frame.py's PNG)")
    ap.add_argument("--reuse", action="store_true", help="use OUT/NAME.scn, OUT/pc-NAME.png and OUT/NAME.capture.txt of an earlier run")
    ap.add_argument("--timeout", type=float, default=900, help="wall-clock seconds for each of the game run and the Redux run")
    ap.add_argument("--exporter", default=str(EXPORTER))
    ap.add_argument("--redux", default=str(rv.REDUX))
    ap.add_argument("--keep-redux-vram", action="store_true", help="keep Redux's whole VRAM (1 MiB) as OUT/redux-NAME.vram")
    ap.add_argument("--redux-words", action="store_true",
                    help="also boot the game in Redux with redux/gpuwords_probe.lua (3-8 min): its GP0 commands of the same passes are "
                         "compared with the capture's, and its screenshot is the reference picture unless --redux-picture is given")
    ap.add_argument("--allow-open-webserver", action="store_true",
                    help="run --redux-words with a Redux not built from the current patch set (its web server then listens on every "
                         "interface: tools/redux-patches/0002-webserver-loopback.patch; `make redux`); without it such a run is refused")
    ap.add_argument("--keep-words-log", metavar="FILE", help="keep the probe's words log (under build/)")
    ap.add_argument("--cue", default=str(ROOT / "build/us/MML.cue"))
    ap.add_argument("--elf", default=str(ROOT / "build/us/main.elf"))
    ap.add_argument("--exe", default=str(ROOT / "build/us/ROCK_NEO.EXE"))
    args = ap.parse_args(argv)
    try:
        if not MOMENT_RE.match(args.moment):
            raise SetupError(f"--moment {args.moment!r} is not pass:P or cd:N+K")
        if args.lead < 1:
            raise SetupError("--lead must be at least 1")
        name = args.name or re.sub(r"[^A-Za-z0-9]+", "_", args.moment).strip("_")
        if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_.-]*", name):
            raise SetupError(f"--name {name!r}: letters, digits, '_', '.' and '-' only, starting with a letter or digit")
        pre = buildpath.Preflight(under_build, SetupError)
        out = pre.dir(args.out, "--out")
        scn = pre.file(out / f"{name}.scn", "the scene")
        pc_png = pre.file(out / f"pc-{name}.png", "the PC picture")
        cap_txt = pre.file(out / f"{name}.capture.txt", "the capture record")
        gamelog = pre.file(out / f"{name}.pc_game.log", "the game log")
        pre.tree(out / "ours", "OUT/ours", rv.GENERATED_OURS)
        words_log = pre.file(args.keep_words_log, "--keep-words-log") if args.keep_words_log else None
        args.keep_words_log = words_log
        redux_vram_file = pre.file(out / f"redux-{name}.vram", "Redux's VRAM") if args.keep_redux_vram else None
        if args.keep_redux_vram:
            pre.file(out / f"redux-game-{name}.vram", "Redux's in-game VRAM")
        pics = {k: pre.file(out / f"{k}-{name}.png", f"the {k} picture") for k in ("a", "b", "ab", "bgame")}
        parent = pre.scratch(SCRATCH_PARENT)
        redux_pic = Path(args.redux_picture) if args.redux_picture else None
        if redux_pic is not None and not redux_pic.is_file():
            raise SetupError(f"--redux-picture {redux_pic}: no such file")
        if not Path(args.exporter).is_file():
            raise SetupError(f"no {args.exporter}: build it with `make pc-vram` (ninja -f build/pc/build.ninja build/pc/pc_gpusoft)")
        if not Path(args.redux).is_file():
            raise SetupError(f"no Redux binary {args.redux}: make redux")
        require_webserver_policy(args)
        # nothing is written yet: every output must be its own file and none may be a file the run reads, and the reference picture is
        # read now, before the first write
        outputs = [(scn, "the scene"), (pc_png, "the PC picture"), (cap_txt, "the capture record"), (gamelog, "the game log"),
                   (out / "ours" / "0000.vram", "gpu_soft's VRAM image")]
        outputs += [(pics[k], f"the {k} picture") for k in pics]
        if words_log is not None:
            outputs.append((words_log, "--keep-words-log"))
        if redux_vram_file is not None:
            outputs += [(redux_vram_file, "Redux's VRAM"), (out / f"redux-game-{name}.vram", "Redux's in-game VRAM")]
        inputs = run_inputs(args, redux_pic)
        reject_collisions(outputs, inputs)
        ref_pic = None
        if redux_pic is not None:
            try:
                ref_pic = read_picture(redux_pic)
            except (OSError, ValueError, struct.error, zlib.error) as e:
                raise SetupError(f"--redux-picture {redux_pic}: {e}") from e
        out.mkdir(parents=True, exist_ok=True)
        # 1: the capture
        if args.reuse:
            for f in (scn, pc_png, cap_txt):
                if not f.is_file():
                    raise SetupError(f"--reuse: {f} does not exist")
            cap = dict(re.findall(r"(\w+)=(\S+)", cap_txt.read_text()))
            cap = {k: (int(v, 16) if k == "hash" else int(v)) for k, v in cap.items()}
        else:
            cap = run_capture(args.moment, args.lead, scn, pc_png, gamelog, args.timeout)
            keys = ("words", "prims", "pass", "cd", "since", "vblank", "hash", "sx", "sy", "mode")
            buildpath.write_output_file(cap_txt, "".join(f"{k}={cap[k]:x}\n" if k == "hash" else f"{k}={cap[k]}\n" for k in keys),
                                        "the capture record", SetupError)
        print(f"gpucap: capture of {args.moment}, lead {args.lead}: {cap['words']} words, {cap['prims']} primitives, PC VRAM hash "
              f"0x{cap['hash']:08x}, display start ({cap['sx']},{cap['sy']}) mode {cap['mode']}")
        try:
            scenes = rv.parse_scenes(scn.read_bytes())
        except (OSError, ValueError) as e:
            raise SetupError(f"{scn}: {e}") from e
        if len(scenes) != 1:
            raise SetupError(f"{scn}: expected one scene, found {len(scenes)}")
        scene = scenes[0]
        chunks = scene.chunks()
        disp = display_of(chunks)
        prims = primitives(chunks)
        print(f"gpucap: the scene: {len(scene.words) // 4} words, {len(chunks)} chunks, {len(prims)} polygons and rectangles after the "
              f"start state; display ({disp.x},{disp.y}) {disp.w}x{disp.h}{' blanked' if disp.off else ''}")
        # 2: (a) gpu_soft again
        ours = run_ours(args.exporter, scn, out / "ours")
        h = vram_hash(ours)
        if h != cap["hash"]:
            raise RunError(f"the capture is not exact: gpu_soft's replay has VRAM hash 0x{h:08x}, the game run's was 0x{cap['hash']:08x}")
        print(f"gpucap: (a) gpu_soft replay: VRAM hash 0x{h:08x} equals the game run's: the capture is exact")
        w, hh, pc_rgb = read_picture(pc_png)
        if (w, hh) != (disp.w, disp.h):
            raise RunError(f"the PC picture is {w}x{hh}, the scene's display area {disp.w}x{disp.h}")
        a_rgb = display_rgb(ours, disp)
        d_pc = PicDiff(a_rgb, pc_rgb, w, hh)
        print(f"gpucap: (a) vs the PC's picture: {d_pc.describe()}")
        if d_pc:
            raise RunError("(a) does not reproduce the PC's picture")
        # 3: (b) Redux
        work = make_scratch(parent)
        try:
            with smoke.terminate_guard() as guard:
                guard.check()
                theirs, bios_b = run_theirs(args.redux, scene, work, args.timeout, work / "redux.log")
                guard.check()
        finally:
            shutil.rmtree(work, ignore_errors=True)
        b_rgb = display_rgb(theirs, disp)
        print(f"gpucap: Redux's GPU ran on {smoke.bios_text(bios_b)}")
        if redux_vram_file is not None:
            rv.write_output(redux_vram_file, theirs, "Redux's VRAM")
        # 4: the comparisons
        d_ab = report_pair("(a) gpu_soft vs (b) Redux's GPU, same words", a_rgb, b_rgb, PicDiff(a_rgb, b_rgb, w, hh), prims, disp)
        full = rv.compare(ours, theirs)
        print(f"gpucap: whole VRAM, (a) vs (b): {full.count} px differ" + (f", bbox {full.bbox}" if full else ""))
        write_png(pics["a"], w, hh, a_rgb)
        write_png(pics["b"], w, hh, b_rgb)
        write_png(pics["ab"], w, hh, diff_picture(a_rgb, b_rgb, w, hh))
        d_bg = None
        g_rgb = None
        cmp_words = None
        if args.redux_words:
            rec, rcmds, shot, game_vram, bios_g = run_words(args, args.moment, args.lead, out, parent)
            _, why = smoke.common_bios([bios_b, bios_g])
            if why:
                raise RunError(f"(b) and Redux running the game: {why}")
            print(f"gpucap: Redux running the game ran on {smoke.bios_text(bios_g)}")
            print(f"gpucap: Redux running the game: {rec['spec']} at pass {rec['pass']} (cd {rec['cd']}, since {rec['since']}); "
                  f"{len(rcmds)} GP0 commands handed to its GPU in the {args.lead} passes before it")
            if (rec["w"], rec["h"]) != (w, hh):
                raise RunError(f"Redux's screenshot is {rec['w']}x{rec['h']}, the display area {w}x{hh}")
            g_rgb = shot
            if redux_pic is not None:
                rw, rh, other = ref_pic
                same = (rw, rh) == (w, hh) and other == shot
                print(f"gpucap: Redux's screenshot of this run {'equals' if same else 'DIFFERS from'} --redux-picture")
            if args.keep_redux_vram:
                rv.write_output(out / f"redux-game-{name}.vram", game_vram, "Redux's in-game VRAM")
            report_vram("VRAM at the moment, the PC (replay) vs Redux running the game", ours, game_vram, disp)
            report_vram("VRAM at the moment, Redux's GPU on the captured words vs Redux running the game", theirs, game_vram, disp)
            pc_ot, pc_direct = pc_commands(chunks)
            cmp_words = compare_commands(pc_ot, rcmds)
            print(f"gpucap: command comparison, OT input only (partial): the PC's {len(pc_ot)} commands in ordering-table packets "
                  f"against the {len(rcmds)} Redux's probe saw at DrawOTag")
            print(f"gpucap:   not compared: {len(pc_direct)} commands the PC sent directly to the GPU (command bytes: "
                  f"{direct_summary(pc_direct)}), every GP1 word, the upload data and the GPUREAD words; Redux's side of those was not "
                  f"captured")
            if cmp_words is None:
                print("gpucap:   the OT packets' commands are identical word for word (OT input only: the directly sent commands, GP1 "
                      "words and upload data were not compared)")
            else:
                i = cmp_words["index"]
                r = cmp_words["redux"]
                print(f"gpucap:   the OT commands first differ at command {i} (the PC has {cmp_words['pc_count']}, "
                      f"Redux {cmp_words['redux_count']})")
                p = cmp_words["pc"]
                if p is not None:
                    print(f"gpucap:   PC:    {describe_command(p)}")
                if r is not None:
                    print(f"gpucap:   Redux: {describe_command(r[3])} (DrawOTag call {r[0]}, OT slot at 0x{r[1]:06x}, "
                          f"packet at 0x{r[2]:06x})")
                if p is not None and r is not None:
                    print(f"gpucap:   {differing_words(p, r[3])} of {max(len(p), len(r[3]))} word positions differ")
        if g_rgb is not None or redux_pic is not None:
            if g_rgb is None:
                rw, rh, g_rgb = ref_pic
                if (rw, rh) != (w, hh):
                    raise RunError(f"--redux-picture is {rw}x{rh}, the display area {w}x{hh}")
            d_bg = report_pair("(b) Redux's GPU on the captured words vs Redux running the game", b_rgb, g_rgb,
                               PicDiff(b_rgb, g_rgb, w, hh), prims, disp)
            report_pair("(a) the PC's picture vs Redux running the game", a_rgb, g_rgb, PicDiff(a_rgb, g_rgb, w, hh), prims, disp)
            write_png(pics["bgame"], w, hh, diff_picture(b_rgb, g_rgb, w, hh))
        # 5: the verdict
        if not d_ab:
            verdict = "the renderers agree on these words: gpu_soft and Redux's GPU draw the captured frame identically"
        elif d_bg is None:
            verdict = (f"gpu_soft and Redux's GPU draw the same words differently in {d_ab.count} px (no --redux-picture: not compared "
                       f"with the game run)")
        elif not d_bg:
            verdict = (f"the renderers differ on the same words ({d_ab.count} px) and Redux's GPU on the captured words reproduces "
                       f"Redux's own picture: the difference is gpu_soft against Redux's GPU, not the words")
        else:
            verdict = (f"Redux's GPU on the captured words does not reproduce Redux's picture of the game ({d_bg.count} px): the "
                       f"words or the VRAM it was given differ above the GPU")
            if args.redux_words:
                if cmp_words is None:
                    verdict += ("; the ordering-table commands are identical word for word (OT input only: the directly sent commands, "
                                "GP1 words and upload data were not compared), so the VRAM or those directly sent words differ")
                else:
                    verdict += f"; the ordering-table commands differ, first at OT command {cmp_words['index']} (OT input only: partial)"
        print(f"gpucap: {verdict}")
        return 0
    except SetupError as e:
        print(f"gpucap: setup error: {e}", file=sys.stderr)
        return 2
    except (smoke.SetupError, redux_frame.SetupError) as e:
        print(f"gpucap: setup error: {e}", file=sys.stderr)
        return 2
    except rv.SetupError as e:
        print(f"gpucap: setup error: {e}", file=sys.stderr)
        return 2
    except RunError as e:
        print(f"gpucap: FAIL {e}", file=sys.stderr)
        print(f"gpucap: FAIL ({e})")
        return 1
    except smoke.Terminated as e:
        print(f"gpucap: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""Compare the software GPU's VRAM with PCSX-Redux's, scene by scene (docs/pc-redux.md, "Comparing with PCSX-Redux").

    .venv/bin/python tools/pc/redux_vram.py [--out build/pc/vram] [--only SUBSTRING ...] [--timeout 900] [--keep-all]
                                            [--exporter build/pc/pc_gpusoft] [--redux PATH] [--no-export]

  1. `pc_gpusoft --export-scenes OUT` writes OUT/scenes.bin (each scene's exact GP0/GP1 word stream, beginning with a GPU
     reset and a VRAM clear) and OUT/ours/NNNN.vram (gpu_soft's resulting 1 MiB VRAM);
  2. the guest program tools/pc/redux/gpu_player.S is assembled and linked with the MIPS binutils and wrapped in a PS-X EXE
     (tools/psxexe.py), together with the Lua plan and symbol files;
  3. Redux runs once, headless (`-no-ui -interpreter -softgpu`, a process group of its own, a scratch directory, `nice -n 10`,
     the wall-clock timeout, as tools/smoke.py): redux/gpu_vram.lua feeds the scenes to the guest one by one and dumps the VRAM
     the guest reads back with GP0(C0h) after each;
  4. every scene's two VRAMs are compared, and the words its GP0(C0h) reads delivered through GPUREAD (gpu_soft's are in
     scenes.bin, Redux's come back from the guest's read log). A line per scene:
         MATCH  <name>[ (GPUREAD N words equal)]
         DIFF   <name>: N px differ, bbox (x0,y0)-(x1,y1), max |d| r/g/b = a/b/c, mask-bit diffs M[, cells K of T]
                [, GPUREAD K of N words differ (first at word i: ours 0x.., Redux 0x..)][, guest: <what stalled>]
     and for a differing scene OUT/diff/NNNN-<name>-{ours,redux,diff}.png plus OUT/redux/NNNN.vram (never tracked: build/ only).
  5. the differences are judged against config/pc_vram_acknowledged.yaml (`--acknowledged FILE`): the scenes where gpu_soft keeps
     psx-spx against a measured Redux behaviour (docs/pc-redux.md, "What Redux does", the R items), each with its R item(s), a one-line reason and,
     optionally, the number of differing pixels. A differing scene that is listed prints as `ACK    <name>: ... [R1: reason]`;
     an unlisted one stays `DIFF   <name>: ...` and fails; a listed one whose pixel count is not the recorded one prints
     `DIFF   <name>: ... [acknowledged, but the count changed: listed N, now M]` and fails; a listed scene that now matches is
     `MATCH` plus a `note:` line (remove the entry). An entry that is malformed or names a scene that does not exist is a setup
     error before Redux starts.
Everything the tool writes (OUT, the scratch directory, --log) is under this repository's build/; an --out or --log outside
it is a setup error before anything runs.
The last line is `pc-vram: N scenes, M match, K acknowledged, U unexpected (Redux <commit> ...)` (or the failure); exit 0 every
difference acknowledged / 1 an unacknowledged difference or a Redux failure / 2 setup error (no exporter, no Redux, no MIPS
binutils, no scenes, a bad acknowledged list).
"""
import argparse
import array
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import buildpath  # noqa: E402
import psxexe  # noqa: E402
import smoke  # noqa: E402

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
EXPORTER = ROOT / "build" / "pc" / "pc_gpusoft"
PLAYER_S = ROOT / "tools" / "pc" / "redux" / "gpu_player.S"
PLAYER_LD = ROOT / "tools" / "pc" / "redux" / "gpu_player.ld"
LUA = ROOT / "redux" / "gpu_vram.lua"
ACK_FILE = ROOT / "config" / "pc_vram_acknowledged.yaml"
BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "vram"
SCRATCH_PARENT = BUILD / "pc" / "vram-work"

SCENES_MAGIC = b"GPUSCN02"
OLD_SCENES_MAGIC = b"GPUSCN01"                  # before the capture metadata chunk (kind 4): refused by name
VRAM_W, VRAM_H = 1024, 512
VRAM_BYTES = VRAM_W * VRAM_H * 2
# the guest's memory map (gpu_player.S): the Lua side copies a scene into IN_BUF and reads VRAM_BUF and LOG_BUF
IN_BUF, IN_BUF_SIZE = 0x80020000, 0xA0000
VRAM_BUF = 0x800C0000
BIG_IN_BUF_SIZE = 0x1A0000                       # BIG_INPUT build: IN_BUF up to LOG_BUF (0x80020000..0x801C0000), VRAM_BUF = IN_BUF
LOG_BUF, LOG_SIZE = 0x801C0000, 0x30000          # the GPUREAD words of a scene's kind-3 chunks
STACK_TOP = 0x801FFF00
PLAYER_SYMBOLS = ("mailbox", "sync_point", "finished_spin")

# chunk kinds of a scene's word stream (src/pc/gpusoft/scenes.c, tools/pc/redux/gpu_player.S)
KIND_GP0_CMD, KIND_GP1, KIND_GP0_DATA, KIND_READ, KIND_META = 0, 1, 2, 3, 4
GUEST_ERRORS = {1: "GPUSTAT bit 26 never set (command word not accepted)", 2: "GPUSTAT bit 27 never set (GPUREAD data not offered)",
                4: "GPUSTAT bit 27 still set after the last expected GPUREAD word (more data offered)",
                8: "the final VRAM readback stalled or is missing (its image is partial or absent)",
                16: "the final readback command was sent but no read data came (bit 27 never set; GP1(00h) and a second try followed)",
                32: "GPUSTAT bit 26 never set before the final readback command (nothing was written; GP1(00h) and a second try followed)",
                64: "bit 26 never set (or no read data came) after the recovery GP1(00h) either: no VRAM image for this scene"}


def guest_error_text(code):
    """The guest's error bits (gpu_player.S: mailbox +1Ch) in words."""
    return "; ".join(t for bit, t in GUEST_ERRORS.items() if code & bit) or f"error {code}"


class SetupError(Exception):
    """Something the run needs is missing: exit status 2."""


# --- the scene pack ----------------------------------------------------------------------------------------------

class Scene:
    """name, the cell size of a grid scene (0 = none) and `words`: the chunk stream as bytes (little-endian u32s). A chunk is
    `kind << 24 | n` and n words: kind 0 one GP0 command (command word, parameters), 1 GP1 words, 2 the image words of a GP0(A0h),
    3 GPUREAD words (the values gpu_soft read: the reference, not input), 4 capture metadata (src/pc/gpu/gpucap.h: one OT packet's word
    count; not GPU input: no player feeds it to a GPU, `guest_words` leaves it out)."""

    def __init__(self, name, cell_w, cell_h, words):
        self.name, self.cell_w, self.cell_h, self.words = name, cell_w, cell_h, words

    def __eq__(self, other):
        return isinstance(other, Scene) and vars(self) == vars(other)

    def chunks(self):
        """[(kind, [word, ...])] of the stream."""
        data, out, i = self.words, [], 0
        while i < len(data):
            (hdr,) = struct.unpack_from("<I", data, i)
            kind, n = hdr >> 24, hdr & 0xFFFFFF
            if kind > KIND_META or i + 4 + 4 * n > len(data):
                raise ValueError(f"{self.name}: bad chunk header 0x{hdr:08x} at byte {i}")
            out.append((kind, list(struct.unpack_from(f"<{n}I", data, i + 4))))
            i += 4 + 4 * n
        return out


    def guest_words(self):
        """The stream without its metadata chunks: what a GPU is given (the Redux guest reads this, never the metadata)."""
        data, out, i = self.words, bytearray(), 0
        for kind, ws in self.chunks():
            size = 4 + 4 * len(ws)
            if kind != KIND_META:
                out += data[i:i + size]
            i += size
        return bytes(out)

    def reads(self):
        """The GPUREAD words gpu_soft delivered in this scene, in order."""
        return [w for kind, ws in self.chunks() if kind == KIND_READ for w in ws]


def parse_scenes(data):
    """The scenes.bin pc_gpusoft writes: 'GPUSCN02', u32 count, per scene {u16 len, name, u16 cell_w, u16 cell_h,
    u32 nwords, nwords * u32}. A malformed file is a ValueError."""
    if data[:8] == OLD_SCENES_MAGIC:
        raise ValueError("an old scenes file (GPUSCN01: no capture metadata chunk): write it again")
    if data[:8] != SCENES_MAGIC:
        raise ValueError("not a scenes file (magic)")
    try:
        (count,) = struct.unpack_from("<I", data, 8)
        pos, out = 12, []
        for _ in range(count):
            (nlen,) = struct.unpack_from("<H", data, pos)
            pos += 2
            name = data[pos:pos + nlen].decode("ascii")
            if len(name) != nlen:
                raise ValueError("truncated name")
            pos += nlen
            cw, ch, nwords = struct.unpack_from("<HHI", data, pos)
            pos += 8
            words = data[pos:pos + 4 * nwords]
            if len(words) != 4 * nwords:
                raise ValueError("truncated words")
            pos += 4 * nwords
            out.append(Scene(name, cw, ch, words))
    except struct.error as e:
        raise ValueError(f"truncated scenes file ({e})") from e
    if pos != len(data):
        raise ValueError("trailing bytes after the last scene")
    return out


def write_scenes(scenes):
    """The inverse of `parse_scenes` (the tests build files with it)."""
    out = bytearray(SCENES_MAGIC + struct.pack("<I", len(scenes)))
    for s in scenes:
        name = s.name.encode("ascii")
        out += struct.pack("<H", len(name)) + name + struct.pack("<HHI", s.cell_w, s.cell_h, len(s.words) // 4) + s.words
    return bytes(out)


def make_pack(scenes, limit=IN_BUF_SIZE):
    """(pack bytes, [(offset, length)]): every scene's chunk stream back to back, for redux/gpu_vram.lua. A scene larger than
    the guest's input buffer (`limit` bytes) is a ValueError."""
    pack, index = bytearray(), []
    for s in scenes:
        words = s.guest_words()
        if len(words) > limit:
            raise ValueError(f"{s.name}: {len(words)} bytes do not fit the guest's {limit}-byte input buffer")
        index.append((len(pack), len(words)))
        pack += words
    return bytes(pack), index


def plan_lua(pack_path, out_dir, index):
    """The Lua chunk redux/gpu_vram.lua reads: where the pack and the output directory are, and every scene's extent."""
    scenes = ", ".join(f"{{off={off}, len={ln}}}" for off, ln in index)
    return f'return {{ pack={str(pack_path)!r}, out={str(out_dir)!r}, scenes={{{scenes}}} }}\n'.replace("'", '"')


def syms_lua(syms):
    """The symbols file for redux/gpu_vram.lua (hex addresses)."""
    body = ", ".join(f"{k}=0x{v:08X}" for k, v in sorted(syms.items()))
    return f"-- generated by tools/pc/redux_vram.py\nreturn {{ {body} }}\n"


# --- the guest ---------------------------------------------------------------------------------------------------

def build_guest(workdir, source, link_script, stem, symbols, defsyms=()):
    """Assemble and link a guest program of ours (`source` with `link_script`: tools/pc/redux/*.S and *.ld) and wrap it as a
    PS-X EXE. Returns (exe path, {symbol: address} for `symbols`). SetupError when the MIPS binutils are missing or the build
    fails or a symbol is absent. `defsyms` are assembler symbols (`as --defsym NAME=1`). Shared by the VRAM player and the GTE player
    (tools/pc/redux_gte.py)."""
    for tool in ("mipsel-linux-gnu-as", "mipsel-linux-gnu-ld"):
        if shutil.which(tool) is None:
            raise SetupError(f"{tool} not found (apt: binutils-mipsel-linux-gnu)")
    workdir = Path(workdir)
    obj, elf, exe = workdir / f"{stem}.o", workdir / f"{stem}.elf", workdir / f"{stem}.exe"
    defs = [a for name in defsyms for a in ("--defsym", f"{name}=1")]
    for cmd in (["mipsel-linux-gnu-as", "-march=r3000", "-no-pad-sections", *defs, "-o", str(obj), str(source)],
                ["mipsel-linux-gnu-ld", "-T", str(link_script), "-o", str(elf), str(obj)]):
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode != 0:
            raise SetupError(f"{cmd[0]} failed: {r.stderr.strip()}")
    entry, load, payload = psxexe.read_elf(elf)
    exe.write_bytes(psxexe.pack(payload, load_addr=load, entry=entry, s_addr=STACK_TOP))
    by_name = {n: a for n, a, _, _ in smoke.elf_symbols(elf)}
    missing = [s for s in symbols if s not in by_name]
    if missing:
        raise SetupError("symbol(s) missing from the player: " + ", ".join(missing))
    return exe, {s: by_name[s] for s in symbols}


def build_player(workdir, big=False):
    """The GPU player (gpu_player.S) as an EXE. Returns (exe path, {symbol: address}) with in_buf, in_size, vram_buf and log_buf
    added. `big`: the BIG_INPUT build (the GPU input capture, tools/pc/redux_gpucap.py): the readback lands on the input buffer,
    which then holds BIG_IN_BUF_SIZE bytes."""
    exe, syms = build_guest(workdir, PLAYER_S, PLAYER_LD, "gpu_player", PLAYER_SYMBOLS, ("BIG_INPUT",) if big else ())
    syms.update(in_buf=IN_BUF, in_size=BIG_IN_BUF_SIZE if big else IN_BUF_SIZE, vram_buf=IN_BUF if big else VRAM_BUF, log_buf=LOG_BUF)
    return exe, syms


# --- comparison --------------------------------------------------------------------------------------------------

class Diff:
    """What differs between two VRAM images (1024 x 512 halfwords)."""

    def __init__(self):
        self.count = 0
        self.bbox = None                # (x0, y0, x1, y1)
        self.max_d = (0, 0, 0)          # max |difference| of the 5-bit r, g, b
        self.mask_diffs = 0             # pixels whose bit 15 differs
        self.cells = 0                  # differing cells of the scene's grid
        self.total_cells = 0

    def __bool__(self):
        return self.count != 0


def halfwords(data):
    a = array.array("H")
    a.frombytes(bytes(data))
    if sys.byteorder == "big":
        a.byteswap()
    return a


def compare(ours, theirs, cell_w=0, cell_h=0):
    """Diff of two VRAM images given as bytes (little-endian halfwords, row-major). A wrong size is a ValueError."""
    if len(ours) != VRAM_BYTES or len(theirs) != VRAM_BYTES:
        raise ValueError(f"a VRAM image is {VRAM_BYTES} bytes, got {len(ours)} and {len(theirs)}")
    d = Diff()
    if cell_w and cell_h:
        d.total_cells = -(-VRAM_W // cell_w) * -(-VRAM_H // cell_h)
    if ours == theirs:
        return d
    a, b = halfwords(ours), halfwords(theirs)
    x0 = y0 = None
    x1 = y1 = -1
    mr = mg = mb = 0
    cells = set()
    for i in range(VRAM_W * VRAM_H):
        p, q = a[i], b[i]
        if p == q:
            continue
        d.count += 1
        y, x = divmod(i, VRAM_W)
        x0 = x if x0 is None else min(x0, x)
        y0 = y if y0 is None else min(y0, y)
        x1, y1 = max(x1, x), max(y1, y)
        mr = max(mr, abs((p & 31) - (q & 31)))
        mg = max(mg, abs(((p >> 5) & 31) - ((q >> 5) & 31)))
        mb = max(mb, abs(((p >> 10) & 31) - ((q >> 10) & 31)))
        d.mask_diffs += (p ^ q) >> 15
        if cell_w and cell_h:
            cells.add((x // cell_w, y // cell_h))
    d.bbox = (x0, y0, x1, y1)
    d.max_d = (mr, mg, mb)
    d.cells = len(cells)
    return d


class ReadDiff:
    """What differs between the GPUREAD words gpu_soft delivered (`ours`) and the ones Redux did (`theirs`), lists of u32."""

    def __init__(self, ours, theirs):
        self.expected, self.got = len(ours), len(theirs)
        pairs = [(i, a, b) for i, (a, b) in enumerate(zip(ours, theirs)) if a != b]
        self.differ = len(pairs)
        self.first = pairs[0] if pairs else None        # (index, ours, theirs)

    def __bool__(self):
        return self.differ != 0 or self.expected != self.got

    def describe(self):
        parts = []
        if self.differ:
            i, a, b = self.first
            parts.append(f"GPUREAD {self.differ} of {min(self.expected, self.got)} words differ "
                         f"(first at word {i}: ours 0x{a:08x}, Redux 0x{b:08x})")
        if self.expected != self.got:
            parts.append(f"Redux delivered {self.got} of {self.expected} GPUREAD words")
        return ", ".join(parts)


class Outcome:
    """One scene's comparison: the VRAM `diff`, the GPUREAD `reads` (a ReadDiff, None for a scene without reads) and the
    guest's `error` bits (0 = none; GUEST_ERRORS: a wait on GPUSTAT that timed out, which abandons the scene, or a read that
    left more data than expected)."""

    def __init__(self, diff, reads=None, error=0):
        self.diff, self.reads, self.error = diff, reads, error

    def __bool__(self):
        return bool(self.diff) or bool(self.reads) or self.error != 0


def describe(name, outcome):
    """The report line of a scene; `outcome` is an Outcome (a bare Diff counts as one without reads)."""
    if isinstance(outcome, Diff):
        outcome = Outcome(outcome)
    d, rd = outcome.diff, outcome.reads
    if not outcome:
        return f"MATCH  {name}" + (f" (GPUREAD {rd.expected} words equal)" if rd is not None and rd.expected else "")
    parts = []
    if d:
        x0, y0, x1, y1 = d.bbox
        cells = f", cells {d.cells} of {d.total_cells}" if d.total_cells else ""
        parts.append(f"{d.count} px differ, bbox ({x0},{y0})-({x1},{y1}), max |d| r/g/b = "
                     f"{d.max_d[0]}/{d.max_d[1]}/{d.max_d[2]}, mask-bit diffs {d.mask_diffs}{cells}")
    else:
        parts.append("VRAM equal")
    if rd:
        parts.append(rd.describe())
    elif rd is not None and rd.expected and (d or outcome.error):
        parts.append(f"GPUREAD {rd.expected} words equal")
    if outcome.error:
        parts.append("guest: " + guest_error_text(outcome.error))
    return f"DIFF   {name}: " + ", ".join(parts)


# --- the acknowledged differences --------------------------------------------------------------------------------

class Ack:
    """One entry of the acknowledged list: the R items (docs/pc-redux.md, "What Redux does") a scene's difference comes from, a one-line reason and
    the number of differing VRAM pixels (None: not recorded)."""

    def __init__(self, items, note, px):
        self.items, self.note, self.px = items, note, px

    def label(self):
        return f"{'+'.join(self.items)}: {self.note}"


class _UniqueKeyLoader(yaml.SafeLoader):
    """SafeLoader for the acknowledged list: rejects a repeated key in any mapping (yaml.safe_load keeps the last one silently,
    which could drop an entry's `px` or a whole scene), and also every merge key (`<<`), anchor and alias, which would flatten or
    share mappings before this check sees them."""

    def compose_node(self, parent, index):
        if self.check_event(yaml.events.AliasEvent):
            raise yaml.constructor.ConstructorError(
                None, None, "aliases are not allowed", self.peek_event().start_mark)
        event = self.peek_event()
        if getattr(event, "anchor", None) is not None:
            raise yaml.constructor.ConstructorError(
                None, None, "anchors are not allowed", event.start_mark)
        return super().compose_node(parent, index)

    def construct_mapping(self, node, deep=False):
        if isinstance(node, yaml.MappingNode):
            seen = set()
            for key_node, _ in node.value:
                if key_node.tag == "tag:yaml.org,2002:merge":
                    raise yaml.constructor.ConstructorError(
                        None, None, "merge keys (<<) are not allowed", key_node.start_mark)
                key = self.construct_object(key_node, deep=True)
                try:
                    dup = key in seen
                except TypeError:  # unhashable: the parent's construct_mapping reports it
                    continue
                if dup:
                    raise yaml.constructor.ConstructorError(
                        None, None, f"duplicate key {key!r}", key_node.start_mark)
                seen.add(key)
        return super().construct_mapping(node, deep)


def load_acknowledged(path, known):
    """{scene name: Ack} from the YAML list at `path`; `known` is the set of the scene names that exist. The file is a mapping
    `scenes:` of name -> {items: [R1, ...], note: "...", px: N (optional)}. A missing or malformed file, a duplicate key at any level, a merge key, anchor or alias, an unknown key, a
    scene that does not exist, an empty or ill-formed `items`, an empty `note` or a bad `px` is a SetupError."""
    path = Path(path)
    try:
        doc = yaml.load(path.read_text(), Loader=_UniqueKeyLoader)  # noqa: S506 (SafeLoader subclass)
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"acknowledged list {path}: {e}") from e
    if not isinstance(doc, dict) or set(doc) != {"scenes"} or not isinstance(doc["scenes"], dict):
        raise SetupError(f"acknowledged list {path}: expected a mapping with the single key `scenes`")
    acks = {}
    for name, e in doc["scenes"].items():
        where = f"acknowledged list {path}: scene {name!r}"
        if not isinstance(name, str) or name not in known:
            raise SetupError(f"{where}: no such scene")
        if not isinstance(e, dict) or not set(e) <= {"items", "note", "px"} or not {"items", "note"} <= set(e):
            raise SetupError(f"{where}: expected a mapping with `items`, `note` and optionally `px`")
        items = e["items"]
        if (not isinstance(items, list) or not items or not all(isinstance(i, str) and re.fullmatch(r"R[0-9]+", i) for i in items)
                or len(set(items)) != len(items)):
            raise SetupError(f"{where}: `items` must be a list of distinct R item names such as R1")
        if not isinstance(e["note"], str) or not e["note"].strip() or "\n" in e["note"].strip():
            raise SetupError(f"{where}: `note` must be a one-line, non-empty string")
        px = e.get("px")
        if "px" in e and (not isinstance(px, int) or isinstance(px, bool) or px < 0):
            raise SetupError(f"{where}: `px` must be a non-negative integer")
        acks[name] = Ack(list(items), e["note"].strip(), px)
    return acks


def judge(name, outcome, acks):
    """(status, report lines) of one scene against the acknowledged list. Status: `match`, `ack` (a listed difference),
    `unexpected` (not listed, or listed with another pixel count). A listed scene that matches is a `match` with a note line."""
    line = describe(name, outcome)
    ack = acks.get(name)
    if not outcome:
        if ack is None:
            return "match", [line]
        return "match", [line, f"note:  {name} is in the acknowledged list ({ack.label()}) but now matches: remove the entry"]
    if ack is None:
        return "unexpected", [line]
    got = outcome.diff.count
    if ack.px is not None and got != ack.px:
        return "unexpected", [f"{line} [acknowledged ({ack.label()}), but the count changed: listed {ack.px} px, now {got}]"]
    return "ack", ["ACK    " + line[len("DIFF   "):] + f" [{ack.label()}]"]


# --- images ------------------------------------------------------------------------------------------------------

def png_bytes(w, h, rgb):
    """A PNG (8-bit RGB) from w * h * 3 bytes; stdlib only."""
    raw = b"".join(b"\0" + rgb[y * w * 3:(y + 1) * w * 3] for y in range(h))

    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def _expand5(c):
    return (c << 3) | (c >> 2)


_RGB = [bytes((_expand5(v & 31), _expand5((v >> 5) & 31), _expand5((v >> 10) & 31))) for v in range(0x8000)]


def vram_png(vram):
    """The VRAM as an image (bit 15, the mask bit, not shown)."""
    return png_bytes(VRAM_W, VRAM_H, b"".join(_RGB[p & 0x7FFF] for p in halfwords(vram)))


def diff_png(ours, theirs):
    """Equal pixels dimmed, differing ones magenta (ours is brighter) or yellow (Redux's is brighter or the same)."""
    a, b = halfwords(ours), halfwords(theirs)
    out = bytearray()
    for p, q in zip(a, b):
        if p == q:
            r, g, bl = _RGB[p & 0x7FFF]
            out += bytes((r // 3, g // 3, bl // 3))
        else:
            lum_p = (p & 31) + ((p >> 5) & 31) + ((p >> 10) & 31)
            lum_q = (q & 31) + ((q >> 5) & 31) + ((q >> 10) & 31)
            out += b"\xff\x00\xff" if lum_p > lum_q else b"\xff\xff\x00"
    return png_bytes(VRAM_W, VRAM_H, bytes(out))


def safe_name(name):
    return re.sub(r"[^A-Za-z0-9._-]", "_", name)


# --- running Redux -----------------------------------------------------------------------------------------------

def redux_command(redux, exe, script, memcards):
    """The headless command: the CPU interpreter (the dynarec hangs on some programs: docs/emulator.md) and the software
    renderer (the OpenGL one needs a window: `-no-ui -openglgpu` aborts at startup)."""
    return ["nice", "-n", "10", str(redux), "-no-ui", "-lua_stdout", "-interpreter", "-softgpu", "-debugger",
            "-memcard1", str(memcards[0]), "-memcard2", str(memcards[1]),
            "-exe", str(exe), "-run", "-dofile", str(script)]


def redux_version(redux):
    """The short commit of the Redux checkout next to the binary, or '?'."""
    try:
        r = subprocess.run(["git", "-C", str(Path(redux).parent), "rev-parse", "--short", "HEAD"], capture_output=True,
                           text=True, timeout=20)
        return r.stdout.strip() or "?"
    except (OSError, subprocess.SubprocessError):
        return "?"


class Result:
    """What Redux produced for one scene: `vram` (bytes), `reads` (the GPUREAD words of the scene's kind-3 chunks, a list of
    u32) and `error` (the guest's code, 0 = none)."""

    def __init__(self, vram, reads=(), error=0):
        self.vram, self.reads, self.error = vram, list(reads), error


def read_words(data):
    if len(data) % 4:
        raise ValueError(f"a read log of {len(data)} bytes")
    return list(struct.unpack(f"<{len(data) // 4}I", data))


def run_redux(redux, scenes, work, timeout, log=None, grace=5.0, big=False):
    """Run `scenes` through Redux in the scratch directory `work`; returns (ok, message, {index: Result}, the BIOS Redux says it loaded). `ok` is True
    when the Lua side reported PASS for every scene and Redux exited with status 0. `big`: the big-input player (build_player)."""
    exe, syms = build_player(work, big)
    pack, index = make_pack(scenes, syms["in_size"])
    out = work / "redux"
    out.mkdir()
    (work / "pack.bin").write_bytes(pack)
    (work / "plan.lua").write_text(plan_lua(work / "pack.bin", out, index))
    (work / "syms.lua").write_text(syms_lua(syms))
    result = work / "result.txt"
    env = dict(os.environ, MML_VRAM_SYMS=str(work / "syms.lua"), MML_VRAM_PLAN=str(work / "plan.lua"),
               MML_VRAM_RESULT=str(result))
    cmd = redux_command(redux, exe, LUA, (work / "mc1.mcd", work / "mc2.mcd"))
    run = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, grace=grace, log=log)
    text = result.read_text().strip() if result.is_file() else ""
    got = {}
    for i in range(len(scenes)):
        f, rf, ef = out / f"{i:04d}.vram", out / f"{i:04d}.reads", out / f"{i:04d}.err"
        if f.is_file():
            got[i] = Result(f.read_bytes(), read_words(rf.read_bytes()) if rf.is_file() else [],
                            int(ef.read_text().strip()) if ef.is_file() else 0)
    if run.exception:
        return False, f"Redux reported a CPU exception: {run.exception.strip()}", got, run.bios
    if text.startswith("PASS") and run.returncode == 0 and len(got) == len(scenes):
        return True, text, got, run.bios
    if run.timed_out:
        return False, f"wall-clock timeout of {timeout:g} s after {len(got)} of {len(scenes)} scenes ({text or 'no result'})", got, run.bios
    tail = " | ".join(list(run.tail)[-3:])
    return False, f"Redux stopped after {len(got)} of {len(scenes)} scenes (status {run.returncode}): {text or 'no result'}" \
        f"{' | ' + tail if tail else ''}", got, run.bios


# --- main --------------------------------------------------------------------------------------------------------

def under_build(path, what):
    """The absolute path of an output, which must lie under build/ **by its own spelling**: no `..` component and no symbolic link
    among the existing components from build/ down (`buildpath.under_build`, shared by every runner; lstat before anything is
    resolved). Missing components are fine. Returns the lexical path."""
    return buildpath.under_build(path, what, build=BUILD, error=SetupError)


def make_scratch(parent=None):
    """A fresh scratch directory under build/pc/vram-work/ (the player, the pack, Redux's raw dumps); `parent` is the validated
    parent (main's preflight), else it is judged here."""
    parent = under_build(SCRATCH_PARENT, "the scratch directory") if parent is None else parent
    parent.mkdir(parents=True, exist_ok=True)
    return Path(tempfile.mkdtemp(prefix="mml-vram-", dir=parent))


def run_exporter(exporter, out):
    exporter = Path(exporter)
    if not exporter.is_file():
        raise SetupError(f"no exporter {exporter}: build it with `make pc-vram` "
                         f"(ninja -f build/pc/build.ninja build/pc/pc_gpusoft)")
    r = subprocess.run([str(exporter), "--export-scenes", str(out)], capture_output=True, text=True)
    if r.returncode != 0:
        raise SetupError(f"{exporter} --export-scenes failed ({r.returncode}): {(r.stdout + r.stderr).strip()[-400:]}")


def write_output(path, data, what):
    """`data` (bytes) as `path` without following a link, a plain file with one hard link checked on the open descriptor."""
    buildpath.write_output_file(path, data, what, SetupError)


def diff_names(i, name):
    """The three image names of scene `i` (its index in the file) called `name`."""
    stem = f"{i:04d}-{safe_name(name)}"
    return [f"{stem}-ours.png", f"{stem}-redux.png", f"{stem}-diff.png"]


# the file names this tool generates (`compare_all` writes OUT/redux and OUT/diff; the exporter writes OUT/ours): the preflight judges
# what exists under these shapes, which covers every destination of every scene
# (`{i:04d}` is a minimum width: index 10000 and up make five digits or more, so the shapes take four or more)
GENERATED_OURS = re.compile(r"[0-9]{4,}\.vram")
GENERATED_REDUX = (re.compile(r"[0-9]{4,}\.vram"), re.compile(r"[0-9]{4,}\.reads"))
GENERATED_DIFF = re.compile(r"[0-9]{4,}-.*\.png", re.DOTALL)


def check_destinations(indexes, scenes, out):
    """The exact files `compare_all` may write for the selected scenes (`indexes`: their numbers in the file, `scenes`: the Scenes):
    OUT/redux/NNNN.vram and .reads and the three OUT/diff images each must not be a link, a directory or a second name. Reads
    only (lstat); main calls it once the scenes are parsed, before the scratch directory or Redux."""
    for i, s in zip(indexes, scenes):
        for f in (out / "redux" / f"{i:04d}.vram", out / "redux" / f"{i:04d}.reads"):
            buildpath.check_output_file(f, "the Redux output", SetupError)
        for n in diff_names(i, s.name):
            buildpath.check_output_file(out / "diff" / n, "a diff image", SetupError)


def diff_images(i, name, ours, theirs):
    """[(file name, PNG bytes)] for a differing scene."""
    a, b, c = diff_names(i, name)
    return [(a, vram_png(ours)), (b, vram_png(theirs)), (c, diff_png(ours, theirs))]


def compare_all(scenes, indexes, theirs, out, keep_all=False):
    """Compare the scenes' two VRAM images and GPUREAD words (`theirs`: Results); writes images for the differing ones.
    Returns [(name, Outcome)]."""
    results = []
    out = Path(out)
    for k, i in enumerate(indexes):
        s, r = scenes[k], theirs[k]
        ours = (out / "ours" / f"{i:04d}.vram").read_bytes()
        ours_reads = s.reads()
        d = compare(ours, r.vram, s.cell_w, s.cell_h)
        o = Outcome(d, ReadDiff(ours_reads, r.reads) if (ours_reads or r.reads) else None, r.error)
        results.append((s.name, o))
        if o or keep_all:
            (out / "redux").mkdir(parents=True, exist_ok=True)
            write_output(out / "redux" / f"{i:04d}.vram", r.vram, "the Redux VRAM")
            if r.reads:
                write_output(out / "redux" / f"{i:04d}.reads", struct.pack(f"<{len(r.reads)}I", *r.reads), "the Redux GPUREAD words")
        if d:
            img = out / "diff"
            img.mkdir(parents=True, exist_ok=True)
            for name, data in diff_images(i, s.name, ours, r.vram):
                write_output(img / name, data, "a diff image")
    return results


def select(scenes, only):
    """[(index in the file, Scene)] for the scenes whose name contains any of `only` (all when empty)."""
    return [(i, s) for i, s in enumerate(scenes) if not only or any(o in s.name for o in only)]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="scenes, our VRAMs, images (default build/pc/vram; must be under build/)")
    ap.add_argument("--exporter", default=str(EXPORTER))
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--only", action="append", default=[], metavar="SUBSTR", help="only scenes whose name contains this")
    ap.add_argument("--no-export", action="store_true", help="reuse OUT/scenes.bin and OUT/ours from an earlier run")
    ap.add_argument("--timeout", type=float, default=900, help="wall-clock seconds for the Redux run")
    ap.add_argument("--keep-all", action="store_true", help="keep Redux's VRAM of every scene, not only the differing ones")
    ap.add_argument("--log", metavar="FILE", help="also write Redux's stdout here (under build/)")
    ap.add_argument("--acknowledged", default=str(ACK_FILE), metavar="FILE",
                    help="the list of differences that are kept on purpose (default config/pc_vram_acknowledged.yaml)")
    ap.add_argument("--grace", type=float, default=5.0, help="seconds between SIGINT and SIGKILL")
    args = ap.parse_args(argv)
    try:
        # every path this run writes is judged here, before the first directory is created, file written or subprocess started
        # (the exporter included): the directories the exporter and the comparison write into, with what they already hold (a
        # link or a second name among the generated files is the hazard; the names are index-based, a missing one is not)
        pre = buildpath.Preflight(under_build, SetupError)
        out = pre.dir(args.out, "--out")
        scenes_bin = pre.file(out / "scenes.bin", "scenes.bin") if not args.no_export else under_build(out / "scenes.bin", "scenes.bin")
        # (only the generated file-name shapes: an unrelated entry of the user's in these directories is not ours to refuse). With
        # --no-export OUT/ours is an input, only read: no output rule applies to it
        if not args.no_export:
            pre.tree(out / "ours", "OUT/ours", GENERATED_OURS)
        pre.tree(out / "redux", "OUT/redux", GENERATED_REDUX)
        pre.tree(out / "diff", "OUT/diff", GENERATED_DIFF)
        log = pre.file(args.log, "--log") if args.log else None
        parent = pre.scratch(SCRATCH_PARENT)
        if not Path(args.redux).is_file():
            raise SetupError(f"no Redux binary {args.redux}: make redux")
        if not args.no_export:
            run_exporter(args.exporter, out)
        try:
            scenes = parse_scenes(scenes_bin.read_bytes())
        except (OSError, ValueError) as e:
            raise SetupError(f"{scenes_bin}: {e}") from e
        acks = load_acknowledged(args.acknowledged, {s.name for s in scenes})
        picked = select(scenes, args.only)
        if not picked:
            raise SetupError("no scene matches --only " + ", ".join(args.only))
        check_destinations([i for i, _ in picked], [s for _, s in picked], out)
        work = make_scratch(parent)
        try:
            with smoke.terminate_guard() as guard:
                guard.check()
                redux_log = work / "redux.log"
                try:
                    ok, message, got, bios = run_redux(Path(args.redux), [s for _, s in picked], work, args.timeout, redux_log, args.grace)
                finally:
                    if log:         # Redux's stdout to --log, kept for a failed or interrupted run too (written without following a link)
                        try:
                            write_output(log, redux_log.read_text(errors="replace") if redux_log.is_file() else "", "--log")
                        except SetupError as e:
                            print(f"pc-vram: --log not written: {e}", file=sys.stderr)
                guard.check()
        finally:
            shutil.rmtree(work, ignore_errors=True)
    except SetupError as e:
        print(f"pc-vram: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.SetupError as e:
        print(f"pc-vram: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"pc-vram: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum
    done = sorted(got)
    try:
        results = compare_all([picked[k][1] for k in done], [picked[k][0] for k in done], [got[k] for k in done], out, args.keep_all)
    except SetupError as e:         # an output that became a link or got a second name since the preflight
        print(f"pc-vram: setup error: {e}", file=sys.stderr)
        return 2
    judged = []
    for name, d in results:
        status, lines = judge(name, d, acks)
        judged.append(status)
        print("\n".join(lines))
    n_match, n_ack, n_bad = (judged.count(k) for k in ("match", "ack", "unexpected"))
    if not ok:
        print(f"pc-vram: FAIL {message}", file=sys.stderr)
        print(f"pc-vram: FAIL {len(results)} of {len(picked)} scenes compared, {n_ack} acknowledged, {n_bad} unexpected ({message}; "
              f"{smoke.bios_text(bios)})")
        return 1
    print(f"pc-vram: {len(results)} scenes, {n_match} match, {n_ack} acknowledged, {n_bad} unexpected (Redux "
          f"{redux_version(args.redux)} -interpreter -softgpu, {smoke.bios_text(bios)})")
    return 1 if n_bad else 0


if __name__ == "__main__":
    sys.exit(main())

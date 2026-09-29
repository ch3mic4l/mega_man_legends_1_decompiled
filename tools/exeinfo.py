#!/usr/bin/env python3
"""Derive PS-X EXE layout facts for the disc's executables from disassembly evidence.

Parses the PS-X EXE header, derives gp and the BSS-clear range from the crt0 code at the entry
point (the header's own gp0/b_addr/b_size are usually 0 on this game), estimates the game-code /
library-code / data boundary from a windowed valid-instruction-density scan, and estimates the
.sdata/.sbss extent from the range of gp-relative accesses. All of this seeds config/*.yaml and
splat configs later (docs/PLAN.md 1.4 item 1); nothing here is asm, a hex dump, or game bytes
(docs/legal.md) -- only addresses, sizes, counts and prose.

Usage:
  exeinfo.py --version us              human-readable summary for every EXE in config/disc.us.yaml
  exeinfo.py --version us --json       machine-readable summary (one object per EXE) on stdout
  exeinfo.py --version us --md         write docs/exe-layout.md
  exeinfo.py --exe path/to/FOO.EXE     analyze one EXE directly instead of the configured set
"""
import argparse
import dataclasses
import json
import struct
import sys
from pathlib import Path

import rabbitizer
import yaml

ROOT = Path(__file__).resolve().parents[1]

HEADER_SIZE = 0x800
MAGIC = b"PS-X EXE"
GP_REG = rabbitizer.RegGprO32.gp.value
ZERO_REG = rabbitizer.RegGprO32.zero.value

# Facts already established by exploration (CLAUDE.md "Key facts (US)", docs/PLAN.md 1.3), used
# only to populate the "derived vs. expected" comparison in the doc -- never assumed by the derivation.
# library_text for both EXEs is ground truth from Psy-Q signature matching (tools/psyq_detect.py, docs/psyq.md;
# docs/PLAN.md 1.4 item 2): the first/last byte covered by a >=40-byte confident signature match,
# which disproves this file's own instruction-density heuristic for SLUS_006.03 (off by ~228KB --
# the heuristic decoded non-code data as plausible instructions) and refines it slightly for
# ROCK_NEO.EXE (heuristic end 0x80082c00 vs. signature-confirmed 0x800806c8). This envelope is not a
# claim that every byte inside it is library code: `embedded_game_code` lists ROCK_NEO's game-code
# ranges inside it, as tools/psyq_detect.py's per-function gap analysis finds them (docs/psyq.md,
# "Game code inside the envelope"); psyq_detect.py fails if the two ever disagree.
EXPECTED = {
    "SLUS_006.03": {
        "gp_access_count": 0, "note": "LOGO.EXE: no gp-relative *accesses* expected"
                    " (crt0 may still write a gp value that nothing uses)",
        "library_text": (0x80012624, 0x8001D2C8),
    },
    "ROCK_NEO.EXE": {
        "load_addr": 0x80010000,
        "entry": 0x80068000,
        "gp": 0x80097864,
        "library_text": (0x80067FF8, 0x800806C8),
        "embedded_game_code": [(0x800680BC, 0x80069038)],
        "gp_access_count": 689,
    },
}


# Where the heuristic split above is superseded by what the matching build proved (static prose,
# checked against config/splat.us.logo.yaml and the linked ELF; the analysis itself is unchanged).
LAYOUT_NOTES = {
    "SLUS_006.03": (
        "**The heuristic split above is superseded for this EXE.** The matching build "
        "(`config/splat.us.logo.yaml`) shows the real layout starts with `.rodata`, not game "
        "`.text`; addresses are vram:\n\n"
        "| Section | Range |\n"
        "|---|---|\n"
        "| `.rodata` (library strings and jump tables, one game jump table) | `0x80010000`..`0x800107e8` |\n"
        "| game `.text` (`logo_main` at `0x800107e8`) | `0x800107e8`..`0x80012624` |\n"
        "| library `.text` (crt0 at `0x8001262c`) | `0x80012624`..`0x8001d3b4` |\n"
        "| `.data` | `0x8001d3b4`..`0x80059b14` |\n"
        "| `.sdata` | `0x80059b14`..`0x80059b40` |\n"
        "| zero tail (sector padding) | `0x80059b40`..`0x8005a000` |\n\n"
        "The library `.text` end is `0x8001d3b4`, not the `0x8001d2c8` of the signature envelope: two "
        "small SPU functions at `0x8001d2c8` and `0x8001d2e4` are code that `tools/psyq_detect.py` did "
        "not match (docs/psyq.md). The real `.bss` (`0x80059b40`..`0x8005da40`, cleared by crt0) is not "
        "in the file; the zero tail is only the file's padding to `0x8005a000`. The gp-relative scan "
        "below still covers `0x80010000`..pc0, so it includes `.rodata` and library code as well as "
        "game `.text`; its no-access result stands (game `.text` makes none).\n"
    ),
    "ROCK_NEO.EXE": (
        "**The heuristic split above is superseded for this EXE.** The matching build "
        "(`config/splat.us.main.yaml`) shows the real layout starts with `.rodata`, not game "
        "`.text`, and the library is not one block; addresses are vram:\n\n"
        "| Section | Range |\n"
        "|---|---|\n"
        "| `.rodata` (library strings and jump tables, game jump tables) | `0x80010000`..`0x80011c90` |\n"
        "| game `.text` | `0x80011c90`..`0x80067ff8` |\n"
        "| library `.text` envelope (crt0 at `0x80068000`) | `0x80067ff8`..`0x800806c8` |\n"
        "| game code the linker placed inside the envelope, between two library objects | "
        "`0x800680bc`..`0x80069038` |\n"
        "| `.data` | `0x800806c8`..`0x80097864` |\n"
        "| `.sdata` (`gp` = its start) | `0x80097864`..`0x80098158` |\n"
        "| zero fill (crt0 clears from `0x80098158`; the file holds zeros) | `0x80098158`..`0x800d8800` |\n"
        "| one word (the first word of the SHL overlay slot) | `0x800d8800`..`0x800d8804` |\n"
        "| zero padding to the sector | `0x800d8804`..`0x800d9000` |\n\n"
        "So the library `.text` is the envelope `0x80067ff8`..`0x800806c8` minus the game code inside it, "
        "not the estimate `0x80068000`..`0x80082c00`, whose end lies in `.data`. The real `.bss` is not "
        "in the file: `0x800c5688` is where crt0 stops clearing (BSS-clear range above), and the zero "
        "fill is only the image up to the SHL slot. The gp-relative scan below covers "
        "`0x80010000`..pc0, so it includes `.rodata` as well as game `.text`; its 689 count stands (the "
        "game code inside the envelope makes no `$gp` access).\n"
    ),
}


@dataclasses.dataclass
class PsxExeHeader:
    pc0: int
    gp0: int
    t_addr: int
    t_size: int
    d_addr: int
    d_size: int
    b_addr: int
    b_size: int
    s_addr: int
    s_size: int
    saved_sp: int
    saved_fp: int
    saved_gp: int
    saved_ra: int
    saved_base: int
    region: str


def parse_header(data: bytes) -> PsxExeHeader:
    if len(data) < HEADER_SIZE:
        raise ValueError(f"{len(data)} bytes, shorter than the {HEADER_SIZE}-byte PS-X EXE header")
    if data[0:8] != MAGIC:
        raise ValueError(f"bad magic {data[0:8]!r}, expected {MAGIC!r}")
    ten = struct.unpack_from("<10I", data, 0x10)
    saved = struct.unpack_from("<5I", data, 0x38)
    region = data[0x4C:HEADER_SIZE].split(b"\0", 1)[0].decode("ascii", "replace")
    return PsxExeHeader(*ten, *saved, region)


def file_offset(header: PsxExeHeader, vaddr: int) -> int | None:
    """File offset of a vaddr inside the loaded .text blob, or None if it falls outside it."""
    if header.t_addr <= vaddr < header.t_addr + header.t_size:
        return HEADER_SIZE + (vaddr - header.t_addr)
    return None


def vaddr_of(header: PsxExeHeader, offset: int) -> int | None:
    if HEADER_SIZE <= offset < HEADER_SIZE + header.t_size:
        return header.t_addr + (offset - HEADER_SIZE)
    return None


def decode_words(code: bytes, base_vaddr: int):
    for i in range(len(code) // 4):
        vaddr = base_vaddr + i * 4
        (word,) = struct.unpack_from("<I", code, i * 4)
        yield vaddr, rabbitizer.Instruction(word, vram=vaddr)


def _reg(instr, attr):
    """A register operand's number, or None if this instruction has no such operand."""
    try:
        r = getattr(instr, attr)
    except RuntimeError:
        return None
    return r.value if r is not None else None


@dataclasses.dataclass
class GpSetup:
    value: int
    hi_vaddr: int
    lo_vaddr: int
    lo_op: str


def find_gp_setup(words, search_limit=600) -> GpSetup | None:
    """Find crt0's `lui $gp,hi` / `addiu|ori $gp,$gp,lo` pair and resolve the gp value it loads."""
    words = list(words)[:search_limit]
    for i, (vaddr, instr) in enumerate(words):
        if not instr.isValid() or instr.getOpcodeName() != "lui" or _reg(instr, "rt") != GP_REG:
            continue
        hi = instr.getImmediate()
        for lo_vaddr, lo_instr in words[i + 1 : i + 5]:
            if not lo_instr.isValid():
                continue
            op = lo_instr.getOpcodeName()
            if op in ("addiu", "ori") and _reg(lo_instr, "rt") == GP_REG and _reg(lo_instr, "rs") == GP_REG:
                lo = lo_instr.getProcessedImmediate() if op == "addiu" else lo_instr.getImmediate()
                value = ((hi << 16) + lo if op == "addiu" else (hi << 16) | lo) & 0xFFFFFFFF
                return GpSetup(value, vaddr, lo_vaddr, op)
    return None


@dataclasses.dataclass
class BssClear:
    start: int
    end: int
    start_vaddr: int
    end_vaddr: int
    store_vaddr: int


def _match_clear_loop(words, store_idx, base_reg, known):
    """From a `sw $zero, 0(base_reg)` at `store_idx`, confirm it is the body of a real ascending
    clear loop, not just a coincidental store-then-compare:

    - the next non-nop instruction must increment `base_reg` by itself, by exactly the store's
      width (4 bytes for `sw` -- the only opcode that reaches here, see `find_bss_clear`). A
      stride of 0 never advances the pointer; any other stride skips or overlaps words instead of
      clearing them one at a time.
    - the one after that must compare `base_reg` against a register with a known constant, with
      `base_reg` as the *first* operand -- either directly with `bne` (loops while base != end),
      or via `sltu`/`slt at,base,end` (base < end) into a result register that a following `bnez`
      then tests. A `slt end,base` (operands reversed) or a `beqz` after the compare both invert
      the direction to "loop while base >= end", which isn't an ascending clear.
    - that branch must close the loop by targeting the store exactly -- not merely at-or-before
      it, which would also accept a back edge that lands above the store and re-runs the
      register's `lui`/`addiu` load, resetting the pointer every iteration instead of advancing it.

    Returns the end register's (value, defining vaddr), or None if the shape doesn't match."""
    STORE_WIDTH = 4  # bytes; only a 4-byte `sw` reaches this function

    def skip_nops(i):
        while i < len(words) and words[i][1].isValid() and words[i][1].isNop():
            i += 1
        return i

    store_vaddr = words[store_idx][0]

    j = skip_nops(store_idx + 1)
    if j >= len(words):
        return None
    incr = words[j][1]
    if not (incr.isValid() and incr.getOpcodeName() == "addiu"
            and _reg(incr, "rs") == base_reg and _reg(incr, "rt") == base_reg):
        return None
    if incr.getProcessedImmediate() != STORE_WIDTH:
        return None

    k = skip_nops(j + 1)
    if k >= len(words):
        return None
    cmp_instr = words[k][1]
    if not cmp_instr.isValid():
        return None
    cop = cmp_instr.getOpcodeName()
    crs, crt = _reg(cmp_instr, "rs"), _reg(cmp_instr, "rt")
    if crs != base_reg:
        return None  # base_reg must be the compare's first operand -- see direction note above
    other = crt
    if other not in known:
        return None

    if cop == "bne":
        if cmp_instr.getBranchVramGeneric() != store_vaddr:
            return None
        return known[other]
    if cop not in ("sltu", "slt"):
        return None

    cmp_result_reg = _reg(cmp_instr, "rd")
    m = skip_nops(k + 1)
    if m >= len(words):
        return None
    branch = words[m][1]
    if not (branch.isValid() and branch.isBranch()):
        return None
    if branch.getOpcodeName() != "bnez" or _reg(branch, "rs") != cmp_result_reg:
        return None
    if branch.getBranchVramGeneric() != store_vaddr:
        return None
    return known[other]


def find_bss_clear(words, search_limit=600) -> BssClear | None:
    """Track simple lui/addiu-or-ori register constants and match crt0's zero-clear loop: a
    `sw $zero, 0(base)` whose base register is a known constant, confirmed by `_match_clear_loop`
    to actually be a store-increment-compare-branch-back loop against a second known register.
    Any register write this doesn't model (a clobber) drops that register's tracked constant, so a
    stale value can't be mistaken for the loop bound."""
    words = list(words)[:search_limit]
    known = {}  # reg number -> (value, defining vaddr)
    for i, (vaddr, instr) in enumerate(words):
        if not instr.isValid():
            continue
        op = instr.getOpcodeName()
        rs, rt = _reg(instr, "rs"), _reg(instr, "rt")
        if op == "lui" and rt is not None:
            known[rt] = (instr.getImmediate() << 16, vaddr)
            continue
        if op in ("addiu", "ori") and rt is not None and rs == rt and rs in known:
            base_val, _ = known[rs]
            delta = instr.getProcessedImmediate() if op == "addiu" else instr.getImmediate()
            new_val = (base_val + delta) if op == "addiu" else (base_val | delta)
            known[rt] = (new_val & 0xFFFFFFFF, vaddr)
            continue
        if (op == "sw" and rt == ZERO_REG and rs is not None and rs in known
                and instr.getProcessedImmediate() == 0):
            loop = _match_clear_loop(words, i, rs, known)
            if loop is not None:
                start_val, start_vaddr = known[rs]
                end_val, end_vaddr = loop
                return BssClear(start_val, end_val, start_vaddr, end_vaddr, vaddr)
            continue
        for attr in ("rt", "rd"):
            r = _reg(instr, attr)
            if r is not None:
                known.pop(r, None)
    return None


@dataclasses.dataclass
class GpAccessRange:
    count: int
    min_offset: int
    min_vaddr: int
    max_offset: int
    max_vaddr: int


def gp_relative_range(words, skip_vaddrs=frozenset()) -> GpAccessRange | None:
    """Min/max signed offset of every load/store/addiu based on $gp, excluding gp's own setup."""
    count = 0
    min_off = min_vaddr = max_off = max_vaddr = None
    for vaddr, instr in words:
        if vaddr in skip_vaddrs or not instr.isValid() or _reg(instr, "rs") != GP_REG:
            continue
        if not (instr.doesLoad() or instr.doesStore() or instr.getOpcodeName() == "addiu"):
            continue
        imm = instr.getProcessedImmediate()
        count += 1
        if min_off is None or imm < min_off:
            min_off, min_vaddr = imm, vaddr
        if max_off is None or imm > max_off:
            max_off, max_vaddr = imm, vaddr
    if count == 0:
        return None
    return GpAccessRange(count, min_off, min_vaddr, max_off, max_vaddr)


@dataclasses.dataclass
class CodeBoundary:
    vaddr: int
    window_bytes: int
    lookahead_windows: int
    threshold: float


def find_code_data_boundary(code: bytes, base_vaddr: int, window_bytes=0x200, lookahead=20,
                             threshold=0.15) -> CodeBoundary | None:
    """First address starting `lookahead` *consecutive* windows that are each individually above
    `threshold` invalid-instruction density -- a proxy for "code ends, data begins". Heuristic:
    real code has jump/case tables that look like data in short bursts, so a single high-density
    window is not enough evidence on its own; we require every window in the run to clear the
    threshold (not just their average, which one very dense window could drag over the line while
    most of the run is still ordinary code -- an early-boundary bias). The tradeoff runs the other
    way: a single low-density window inside a genuine data region (an embedded pointer or a small
    integer that happens to decode as a valid opcode) restarts the run and pushes the detected
    boundary later than the true one."""
    win_words = window_bytes // 4
    n = len(code) // 4
    fractions = []
    for wstart in range(0, n, win_words):
        total = min(win_words, n - wstart)
        invalid = 0
        for i in range(wstart, wstart + total):
            (word,) = struct.unpack_from("<I", code, i * 4)
            if not rabbitizer.Instruction(word, vram=base_vaddr + i * 4).isValid():
                invalid += 1
        fractions.append((base_vaddr + wstart * 4, invalid / total))
    for idx, (addr, _frac) in enumerate(fractions):
        window = fractions[idx : idx + lookahead]
        if len(window) < lookahead:
            break
        if all(f > threshold for _, f in window):
            return CodeBoundary(addr, window_bytes, lookahead, threshold)
    return None


@dataclasses.dataclass
class ExeAnalysis:
    name: str
    path: str
    size: int
    header: PsxExeHeader
    gp_setup: GpSetup | None
    bss_clear: BssClear | None
    code_data_boundary: CodeBoundary | None
    game_text: tuple | None
    library_text: tuple | None
    gp_access: GpAccessRange | None
    gp_access_library: GpAccessRange | None
    sdata_range: tuple | None
    sbss_bss_range: tuple | None


def analyze_exe(path: Path) -> ExeAnalysis:
    data = path.read_bytes()
    header = parse_header(data)
    code = data[HEADER_SIZE : HEADER_SIZE + header.t_size]

    entry_off_in_code = header.pc0 - header.t_addr
    entry_window = code[entry_off_in_code : entry_off_in_code + 2400] if 0 <= entry_off_in_code < len(code) else b""
    entry_words = list(decode_words(entry_window, header.pc0))

    gp_setup = find_gp_setup(entry_words)
    bss_clear = find_bss_clear(entry_words)
    boundary = find_code_data_boundary(code, header.t_addr)

    game_text = None
    if header.t_addr < header.pc0 <= header.t_addr + header.t_size:
        game_text = (header.t_addr, header.pc0)
    library_text = None
    if boundary is not None and boundary.vaddr > header.pc0:
        library_text = (header.pc0, boundary.vaddr)

    # Headline count: game .text only, [t_addr, pc0). This range is principled, not heuristic --
    # game objects are conventionally linked before crt0 on this toolchain (game_text above), so
    # it can't include misdecoded data the way scanning up to the heuristic library/data boundary
    # can. Library-range accesses are reported separately, and clearly marked provisional, since
    # that range's upper bound *is* the heuristic boundary.
    gp_access = None
    if gp_setup is not None and game_text is not None:
        game_code = code[: game_text[1] - header.t_addr]
        gp_access = gp_relative_range(decode_words(game_code, header.t_addr))

    gp_access_library = None
    if gp_setup is not None and library_text is not None:
        lib_code = code[library_text[0] - header.t_addr : library_text[1] - header.t_addr]
        gp_access_library = gp_relative_range(decode_words(lib_code, library_text[0]),
                                               skip_vaddrs={gp_setup.lo_vaddr})

    sdata_range = None
    if gp_setup is not None and bss_clear is not None and bss_clear.start >= gp_setup.value:
        sdata_range = (gp_setup.value, bss_clear.start)
    sbss_bss_range = (bss_clear.start, bss_clear.end) if bss_clear is not None else None

    return ExeAnalysis(
        name=path.name, path=str(path.relative_to(ROOT)) if path.is_relative_to(ROOT) else str(path),
        size=len(data), header=header, gp_setup=gp_setup, bss_clear=bss_clear,
        code_data_boundary=boundary, game_text=game_text, library_text=library_text,
        gp_access=gp_access, gp_access_library=gp_access_library, sdata_range=sdata_range,
        sbss_bss_range=sbss_bss_range,
    )


def to_jsonable(analysis: ExeAnalysis) -> dict:
    return json.loads(json.dumps(dataclasses.asdict(analysis)))


def render_summary(analysis: ExeAnalysis) -> str:
    a, h = analysis, analysis.header
    lines = [f"{a.name} ({a.path}, {a.size} bytes)"]
    lines.append(f"  header: pc0={h.pc0:#x} gp0={h.gp0:#x} t_addr={h.t_addr:#x} t_size={h.t_size:#x}"
                 f" region={h.region!r}")
    if a.gp_setup:
        lines.append(f"  gp: {a.gp_setup.value:#x} (crt0 lui@{a.gp_setup.hi_vaddr:#x} /"
                     f" {a.gp_setup.lo_op}@{a.gp_setup.lo_vaddr:#x})")
    else:
        lines.append("  gp: not set by crt0 in the scanned window")
    if a.bss_clear:
        lines.append(f"  bss-clear range: {a.bss_clear.start:#x}..{a.bss_clear.end:#x}"
                     f" ({a.bss_clear.end - a.bss_clear.start:#x} bytes)")
    if a.game_text:
        lines.append(f"  game .text (heuristic): {a.game_text[0]:#x}..{a.game_text[1]:#x}")
    if a.library_text:
        lines.append(f"  library .text (heuristic): {a.library_text[0]:#x}..{a.library_text[1]:#x}")
    if a.gp_access:
        lines.append(f"  gp-relative accesses (game .text): {a.gp_access.count}, offsets"
                     f" {a.gp_access.min_offset:#x}..{a.gp_access.max_offset:#x}")
    if a.gp_access_library:
        lines.append(f"  gp-relative accesses (library .text, provisional):"
                     f" {a.gp_access_library.count}, offsets"
                     f" {a.gp_access_library.min_offset:#x}..{a.gp_access_library.max_offset:#x}")
    if a.sdata_range:
        lines.append(f"  .sdata (est.): {a.sdata_range[0]:#x}..{a.sdata_range[1]:#x}")
    if a.sbss_bss_range:
        lines.append(f"  .sbss+.bss (est.): {a.sbss_bss_range[0]:#x}..{a.sbss_bss_range[1]:#x}")
    return "\n".join(lines)


def render_markdown(analyses: list[ExeAnalysis]) -> str:
    out = []
    out.append("# EXE layout (US)\n")
    out.append("Generated by `tools/exeinfo.py --md`. Per `docs/legal.md`, this file holds only "
                "addresses, sizes, counts and prose -- no asm listings, hex dumps or game bytes. "
                "gp and the BSS range are derived from crt0's own setup code, not assumed; the "
                "library/game code split and the .sdata/.sbss extent are heuristic estimates, "
                "marked **provisional** below and refined by `tools/psyq_detect.py` "
                "(docs/PLAN.md 1.4 item 2).\n")

    for a in analyses:
        h = a.header
        out.append(f"## {a.name}\n")
        out.append(f"`{a.path}`, {a.size} bytes.\n")
        out.append("### Header\n")
        out.append("| Field | Value |")
        out.append("|---|---|")
        out.append(f"| magic | `PS-X EXE` (valid) |")
        out.append(f"| pc0 (entry) | `{h.pc0:#010x}` |")
        out.append(f"| gp0 | `{h.gp0:#010x}` |")
        out.append(f"| t_addr / t_size | `{h.t_addr:#010x}` / `{h.t_size:#x}` ({h.t_size} bytes) |")
        out.append(f"| d_addr / d_size | `{h.d_addr:#010x}` / `{h.d_size:#x}` |")
        out.append(f"| b_addr / b_size | `{h.b_addr:#010x}` / `{h.b_size:#x}` |")
        out.append(f"| s_addr / s_size | `{h.s_addr:#010x}` / `{h.s_size:#x}` |")
        out.append(f"| saved sp/fp/gp/ra/base | `{h.saved_sp:#x}` / `{h.saved_fp:#x}` /"
                    f" `{h.saved_gp:#x}` / `{h.saved_ra:#x}` / `{h.saved_base:#x}` |")
        out.append(f"| region | {h.region} |\n")
        out.append(f"File offset {HEADER_SIZE:#x} maps to vaddr `{h.t_addr:#x}`, growing 1:1 up to"
                    f" `{h.t_addr + h.t_size:#x}` (offset `{HEADER_SIZE + h.t_size:#x}`); `pc0`/`gp0`"
                    " are runtime addresses, not file offsets.\n")

        out.append("### gp (derived from crt0, not the header)\n")
        if a.gp_setup:
            gs = a.gp_setup
            out.append(f"gp0 in the header is `{h.gp0:#x}` (unused by this game's crt0). The actual "
                       f"value, `{gs.value:#010x}`, comes from a `lui`/`{gs.lo_op}` pair at entry+"
                       f"`{gs.hi_vaddr - h.pc0:#x}` (vaddr `{gs.hi_vaddr:#x}`) and entry+"
                       f"`{gs.lo_vaddr - h.pc0:#x}` (vaddr `{gs.lo_vaddr:#x}`).\n")
            if not a.gp_access:
                out.append("crt0 writes this value unconditionally (it's boilerplate shared with "
                           "the main EXE's crt0), but no load/store/`addiu` in this EXE's game "
                           "`.text` uses `$gp` as a base register -- i.e. gp is set but never used "
                           "for gp-relative addressing by this EXE's own code. (A provisional "
                           "library-range access may still be reported below; see the gp-relative "
                           "access section.)\n")
        else:
            out.append("No `lui`/`addiu|ori $gp` pair found in the first 600 instructions from "
                       "entry -- consistent with this EXE not using gp-relative addressing.\n")

        out.append("### BSS-clear range (derived from crt0)\n")
        if a.bss_clear:
            bc = a.bss_clear
            out.append(f"crt0 zeroes `{bc.start:#010x}`..`{bc.end:#010x}` "
                       f"({bc.end - bc.start:#x} bytes) via a store-increment-compare loop whose "
                       f"bounds are set at vaddr `{bc.start_vaddr:#x}` (start) and `{bc.end_vaddr:#x}`"
                       f" (end), cleared starting at `{bc.store_vaddr:#x}`. This covers the game's "
                       ".sbss and .bss together -- the header's own b_addr/b_size are 0 and play no "
                       "part.\n")
        else:
            out.append("No zero-clear loop found in the first 600 instructions from entry.\n")

        out.append("### Game code / library code / data split (**provisional**, heuristic)\n")
        out.append("Boundary evidence: `pc0` is assumed to be crt0's first instruction, i.e. the "
                   "start of Psy-Q library code (game `.o`s are conventionally linked before the "
                   "library on this toolchain); the library/data boundary is the first address "
                   "starting a run of undecodable-instruction density "
                   f"(window `{a.code_data_boundary.window_bytes:#x}` bytes) where *every* one of "
                   f"{a.code_data_boundary.lookahead_windows} consecutive windows individually "
                   f"exceeds {a.code_data_boundary.threshold:.0%}, if such a run was found. This "
                   "biases the reported boundary a little *late*: a single low-density window "
                   "inside real data (e.g. a pointer that happens to decode as a valid opcode) "
                   "resets the run.\n"
                   if a.code_data_boundary else
                   "No sustained rise in undecodable-instruction density was found, so no "
                   "library/data boundary is reported.\n")
        out.append("| Region | Range | Size |")
        out.append("|---|---|---|")
        if a.game_text:
            out.append(f"| game `.text` | `{a.game_text[0]:#x}`..`{a.game_text[1]:#x}` |"
                       f" `{a.game_text[1]-a.game_text[0]:#x}` |")
        if a.library_text:
            out.append(f"| library `.text` (provisional) | `{a.library_text[0]:#x}`.."
                       f"`{a.library_text[1]:#x}` | `{a.library_text[1]-a.library_text[0]:#x}` |")
        if a.sdata_range:
            out.append(f"| `.sdata` (est.) | `{a.sdata_range[0]:#x}`..`{a.sdata_range[1]:#x}` |"
                       f" `{a.sdata_range[1]-a.sdata_range[0]:#x}` |")
        if a.sbss_bss_range:
            out.append(f"| `.sbss`+`.bss` (est.) | `{a.sbss_bss_range[0]:#x}`.."
                       f"`{a.sbss_bss_range[1]:#x}` | `{a.sbss_bss_range[1]-a.sbss_bss_range[0]:#x}` |")
        out.append("")
        if a.name in LAYOUT_NOTES:
            out.append(LAYOUT_NOTES[a.name])

        out.append("### gp-relative access range\n")
        out.append("Scanned over game `.text` only, `{:#x}`..`{:#x}` -- game objects are linked "
                   "before crt0 on this toolchain, so this range comes from the header's own "
                   "`pc0` and needs no heuristic boundary. (Scanning further, into library code, "
                   "would need the provisional library/data boundary above, and could double-count "
                   "misdecoded data as gp-relative accesses.)\n".format(*a.game_text)
                   if a.game_text else
                   "No game `.text` range was found, so this scan was not run.\n")
        if a.gp_access:
            ga = a.gp_access
            out.append(f"{ga.count} load/store/`addiu` instructions use `$gp` as their base "
                       f"register, offsets `{ga.min_offset:#x}` (vaddr `{ga.min_vaddr:#x}`) to "
                       f"`{ga.max_offset:#x}` (vaddr `{ga.max_vaddr:#x}`). The `.sdata`/`.sbss` "
                       "estimate above extends this range to the crt0-derived BSS-clear start.\n")
        else:
            out.append("No gp-relative accesses found in game `.text` (or gp was never set).\n")
        if a.gp_access_library:
            gl = a.gp_access_library
            out.append(f"**Provisional**, library `.text` range only (depends on the heuristic "
                       f"boundary above, may include misdecoded data): {gl.count} more accesses, "
                       f"offsets `{gl.min_offset:#x}` to `{gl.max_offset:#x}`. Not counted in "
                       "the headline figure or the comparison table below.\n")

        expected = EXPECTED.get(a.name, {})
        out.append("### Derived vs. expected\n")
        out.append("Expected values are the facts already recorded in `CLAUDE.md` and "
                   "`docs/PLAN.md` (1.3), from earlier exploration; not assumed by this script.\n")
        out.append("| Fact | Derived | Expected | Match |")
        out.append("|---|---|---|---|")
        if "load_addr" in expected:
            out.append(f"| load address | `{h.t_addr:#x}` | `{expected['load_addr']:#x}` |"
                       f" {'yes' if h.t_addr == expected['load_addr'] else 'NO'} |")
        if "entry" in expected:
            out.append(f"| entry point | `{h.pc0:#x}` | `{expected['entry']:#x}` |"
                       f" {'yes' if h.pc0 == expected['entry'] else 'NO'} |")
        if "gp" in expected:
            got = a.gp_setup.value if a.gp_setup else None
            got_str = f"`{got:#x}`" if got is not None else "not found"
            out.append(f"| gp | {got_str} | `{expected['gp']:#x}` |"
                       f" {'yes' if got == expected['gp'] else 'NO'} |")
        if "library_text" in expected:
            lo, hi = expected["library_text"]
            got = f"`{a.library_text[0]:#x}`..`{a.library_text[1]:#x}`" if a.library_text else "not found"
            out.append(f"| library `.text` | {got} | `{lo:#x}`..`{hi:#x}` | approximate, see notes |")
        if "gp_access_count" in expected:
            got = a.gp_access.count if a.gp_access else 0
            out.append(f"| gp-relative access count (game `.text`) | {got} |"
                       f" {expected['gp_access_count']} |"
                       f" {'yes' if got == expected['gp_access_count'] else 'NO'} |")
        if expected.get("embedded_game_code"):
            ranges = ", ".join(f"`{lo:#010x}`-`{hi:#010x}`" for lo, hi in expected["embedded_game_code"])
            out.append("")
            out.append("Note on the library `.text` range above: not every byte in it is library code."
                       f" Game code inside it: {ranges} (every function in it classified with its own"
                       " evidence; see docs/psyq.md, \"Game code inside the envelope\").")
        out.append("")

    return "\n".join(out) + "\n"


def default_exe_paths(version: str) -> list[Path]:
    cfg = yaml.safe_load((ROOT / "config" / f"disc.{version}.yaml").read_text())
    base = ROOT / cfg["extract_dir"]
    return [base / name for name in cfg["files"]]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    ap.add_argument("--exe", action="append", type=Path, help="analyze this EXE instead of the configured set")
    ap.add_argument("--json", action="store_true", help="print a machine-readable summary to stdout")
    ap.add_argument("--md", action="store_true", help="write docs/exe-layout.md")
    args = ap.parse_args()

    paths = args.exe if args.exe else default_exe_paths(args.version)
    missing = [p for p in paths if not p.exists()]
    if missing:
        for p in missing:
            print(f"exeinfo: {p} not found (run `make extract`)", file=sys.stderr)
        return 1

    analyses = [analyze_exe(p) for p in paths]

    if args.json:
        print(json.dumps([to_jsonable(a) for a in analyses], indent=2))
    if args.md:
        out_path = ROOT / "docs" / "exe-layout.md"
        out_path.write_text(render_markdown(analyses))
        print(f"wrote {out_path.relative_to(ROOT)}")
    if not args.json and not args.md:
        for a in analyses:
            print(render_summary(a))
            print()
    return 0


if __name__ == "__main__":
    sys.exit(main())

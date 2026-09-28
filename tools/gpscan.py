#!/usr/bin/env python3
"""Whole-binary gp-relative / small-data-window scan for the main EXE (docs/PLAN.md M2, gate D1).

Collects every `$gp`-based memory access and address-take in game `.text`, plus every *absolute*
`lui`/`addiu`-or-`ori` construction whose target lands in the small-data window, plus 32-bit words
elsewhere in game `.text` that point into the window. This is evidence for `docs/compiler.md`'s
`-G4` vs `-G8` and aspsx `gp_allow_offset`/`gp_allow_la` decisions -- it draws no conclusions itself
and adds no `tools/compiler_corpus` entries. See the task report for the analysis.

Per docs/legal.md: this file and everything it prints/writes hold only addresses, sizes, counts and
prose -- never instruction text, mnemonics-as-disassembly-listing, or other game bytes. (Opcode
*names* like "lw"/"addiu" are classification labels, not a disassembly listing, and are already used
the same way in docs/exe-layout.md.)

Usage:
  gpscan.py --exe extract/us/disc/ROCK_NEO.EXE            human-readable summary on stdout
  gpscan.py --exe extract/us/disc/ROCK_NEO.EXE --csv build/gpscan.csv   also write a per-address CSV
  gpscan.py --exe extract/us/disc/ROCK_NEO.EXE --json     machine-readable summary on stdout
"""
import argparse
import bisect
import csv
import dataclasses
import struct
import sys
from pathlib import Path

import rabbitizer

sys.path.insert(0, str(Path(__file__).resolve().parent))
import exeinfo

ROOT = Path(__file__).resolve().parents[1]
GP_REG = exeinfo.GP_REG
ZERO_REG = exeinfo.ZERO_REG
RA_REG = rabbitizer.RegGprO32.ra.value

# Ground truth (docs/psyq.md "Game code inside the envelope", CLAUDE.md "Key facts (US)"), not the
# heuristic boundary in tools/exeinfo.py -- see docs/exe-layout.md's own note that not every byte
# inside the heuristic library range is library code. The first range ends at 0x80067ff8, not
# 0x80068000: config/symbols.us.main.psyq.txt identifies the eight-byte `__main` at 0x80067ff8, and
# docs/psyq.md confirms that address as the library envelope's own start, so 0x80067ff8..0x80068000
# is library, not game.
MAIN_GAME_RANGES = [(0x80010000, 0x80067FF8), (0x800680BC, 0x80069038)]
MAIN_LIBRARY_ENVELOPE = (0x80067FF8, 0x800806C8)

# WORD_LEFT/WORD_RIGHT/DOUBLEWORD_LEFT/DOUBLEWORD_RIGHT (lwl/lwr/swl/swr and their unused-on-r3000
# doubleword counterparts) are deliberately absent here: they're partial-word accesses whose true
# width depends on the effective address's own alignment, not a fixed constant -- see
# `_access_span`/`_PARTIAL_WORD_MASK`, which handles them separately.
_ACCESS_WIDTH = {
    "BYTE": 1, "SHORT": 2, "WORD": 4,
    "FLOAT": 4, "DOUBLEFLOAT": 8, "QUADWORD": 16,
}


def _reg(instr, attr):
    try:
        r = getattr(instr, attr)
    except RuntimeError:
        return None
    return r.value if r is not None else None


def _dest(instr):
    try:
        r = instr.getDestinationGpr()
    except RuntimeError:
        return None
    return r.value if r is not None else None


# MIPS little-endian `lwl`/`swl`/`lwr`/`swr` are *partial*-word accesses: for effective address E,
# a left access (`lwl`/`swl`) touches bytes `(E & ~3)..E` (E itself is the *last* byte it merges),
# and a right access (`lwr`/`swr`) touches bytes `E..(E | 3)` (E is the *first* byte) -- see
# https://psx-spx.consoledev.net/ps1/system/partialwordwrites/. Neither one always covers a full
# aligned word: at aligned E, a left access touches exactly 1 byte (E itself, the start of a new
# word) and a right access touches all 4; the two are only both "full width" together as a matched
# pair emitted for a value whose *runtime* alignment the compiler couldn't assume statically (r3's
# fix treated every left/right access as a full aligned word unconditionally, which is exactly
# right for an aligned pair like the target's own struct-return copy, but fabricates reached bytes
# for a standalone or genuinely unaligned access -- m2-gpscan-r4-review.md finding 1). The
# doubleword forms (`&~7`/`E|7`) are kept for completeness; no r3000 instruction emits them.
_PARTIAL_WORD_MASK = {"WORD_LEFT": 3, "WORD_RIGHT": 3, "DOUBLEWORD_LEFT": 7, "DOUBLEWORD_RIGHT": 7}


def _access_span(instr, effective_addr: int):
    """(target, width) for a load/store at `effective_addr`: the full access-type width for an
    ordinary (aligned-by-construction) access, or the true partial-word span for `lwl`/`lwr`/`swl`/
    `swr`, derived from `effective_addr`'s own low bits rather than assumed to always be 4."""
    try:
        at = instr.getAccessType()
    except RuntimeError:
        return effective_addr, None
    mask = _PARTIAL_WORD_MASK.get(at.name)
    if mask is None:
        return effective_addr, _ACCESS_WIDTH.get(at.name)
    if at.name in ("WORD_LEFT", "DOUBLEWORD_LEFT"):
        start = effective_addr & ~mask
        width = (effective_addr & mask) + 1
    else:  # WORD_RIGHT, DOUBLEWORD_RIGHT
        start = effective_addr
        width = mask + 1 - (effective_addr & mask)
    return start, width


def subtract_ranges(envelope, holes):
    """`envelope` minus every overlapping range in `holes`, as a list of (lo, hi) pairs."""
    lo, hi = envelope
    cuts = sorted(h for h in holes if h[1] > lo and h[0] < hi)
    out = []
    cur = lo
    for hlo, hhi in cuts:
        if hlo > cur:
            out.append((cur, min(hlo, hi)))
        cur = max(cur, hhi)
    if cur < hi:
        out.append((cur, hi))
    return out


# --- Records -----------------------------------------------------------------------------------


@dataclasses.dataclass
class GpAccess:
    vaddr: int
    opcode: str
    offset: int          # signed, relative to gp
    target: int
    width: int | None    # None for `addiu` (address-take, not a memory access)
    is_address_take: bool


@dataclasses.dataclass
class AbsAccess:
    vaddr: int            # vaddr of the access/address-forming instruction itself
    opcode: str
    hi_vaddr: int
    lo_vaddr: int          # vaddr of the instruction that supplied the low half (may equal vaddr)
    target: int
    width: int | None      # None for a pure address-take (addiu/ori forming an address, no memory op)
    is_address_take: bool
    extra_offset: int = 0  # nonzero when reached via a previously-formed address register + offset
    via: str = "hi_lo"     # "hi_lo" (direct 2-insn %hi/%lo) | "addr_reg" (3+-insn, through a formed address)


@dataclasses.dataclass
class DataPointer:
    location: int
    target: int
    decodes_as_valid_instr: bool  # weaker evidence if True -- may just be code, not a real pointer


@dataclasses.dataclass
class ScanResult:
    gp_accesses: list
    abs_accesses: list
    data_pointers: list


def _direct_targets(words):
    """Vaddrs targeted by a direct branch or jump within `words` (`beq`/`bne`/.../`j`/`jal`, whose
    target is statically known from the instruction's own encoding) -- these are basic-block
    entries where tracked state must be cleared, since a path reaching one from its branch/jump may
    carry different (or no) state than the linear scan order would otherwise assume.
    `jr`/`jalr` (register-indirect -- notably jump-table dispatch) have no statically known target
    and are NOT included: entry via one is an unresolved limitation, since we have no way to know
    what, if anything, reaches that address and with what state. This under-counts rather than
    over-counts, consistent with `_track`'s other lower-bound biases."""
    targets = set()
    for vaddr, instr in words:
        if not instr.isValid():
            continue
        if instr.isBranch() or instr.isJumpWithAddress():
            try:
                targets.add(instr.getBranchVramGeneric())
            except RuntimeError:
                pass
    return targets


def _track(words, gp):
    """One straight-line pass collecting every $gp access/address-take and every absolute
    lui/[addiu|ori] construction (direct 2-insn %hi/%lo, or a longer-lived address register used by
    later loads/stores/addius at further offsets). Tracked register state is cleared: after the
    delay slot of any branch or jump (so it never survives a `jal`/`jalr` call, approximating
    "callee clobbers everything," and never carries past an outgoing edge); on entering any address
    that's the statically-known target of a direct branch or jump anywhere in `words` (so tracking
    doesn't cross an *incoming* edge either -- a branch can join at a point whose state, built up by
    the intervening straight-line code, was never actually live on the taken path; see
    `_direct_targets`); and whenever the scanned vaddr sequence isn't consecutive (`words` may
    concatenate disjoint ranges, e.g. `MAIN_GAME_RANGES`' two carve-outs -- state must never survive
    that seam either). Indirect jumps (`jr`/`jalr`, e.g. jump-table dispatch) are a remaining,
    unresolved limitation: an entry reached only that way isn't recognized as a block boundary, so
    state formed just before it could be wrongly carried in if the scan's linear order happens to
    reach it consecutively. Misses: a value that *does* survive a call (e.g. a callee-saved register
    spilled/restored around it) or a branch to a block that still holds a live address (e.g. an
    if/else that both use one address computed before the branch) -- both undercount rather than
    overcount, so absolute/address-take evidence below is a lower bound. `lwl`/`lwr`/`swl`/`swr`
    pairs are each recorded independently as separate accesses (their pairing into one unaligned
    access is not reconstructed as a single record); `_access_span` reports each one's true
    partial-word span (which may be less than 4 bytes at an unaligned effective address), so a
    genuine full-word-aligned `lwr`+`lwl` pair for one load still ends up recorded as two
    same-target, same-width accesses, but a standalone or genuinely unaligned one no longer
    fabricates reached bytes it doesn't touch.

    An incoming-edge reset only clears register *state*, not a pending outgoing delay-slot
    countdown: a direct target can coincide with another branch/call's delay slot (e.g. a loop's
    back edge lands exactly on the instruction after a call), and that countdown must keep advancing
    so the call's own clobber-everything reset still fires on schedule -- only a range discontinuity
    discards it outright, since there the entire instruction stream context is gone."""
    words = list(words)  # `words` is iterated twice below (once for the prepass); a generator would
    # otherwise be exhausted after `_direct_targets` and `_track`'s own loop would see nothing.
    direct_targets = _direct_targets(words)
    reg = {}  # regnum -> ('hi', hi_val, hi_vaddr) | ('addr', target, (formed_at...), 'gp'|'abs')
    gp_accesses, abs_accesses = [], []
    delay_countdown = None
    prev_vaddr = None

    for vaddr, instr in words:
        if prev_vaddr is not None and vaddr != prev_vaddr + 4:
            reg = {}
            delay_countdown = None
        prev_vaddr = vaddr

        if vaddr in direct_targets:
            reg = {}

        if delay_countdown is not None:
            delay_countdown -= 1
            if delay_countdown == 0:
                reg = {}
                delay_countdown = None

        if not instr.isValid():
            reg = {}
            continue

        op = instr.getOpcodeName()
        rs, rt = _reg(instr, "rs"), _reg(instr, "rt")
        is_mem = instr.doesLoad() or instr.doesStore()
        handled_dest = None

        if rs == GP_REG and (is_mem or op == "addiu"):
            is_take = op == "addiu"
            raw_off = instr.getProcessedImmediate()
            raw_target = (gp + raw_off) & 0xFFFFFFFF
            if is_take:
                target, width = raw_target, None
            else:
                target, width = _access_span(instr, raw_target)
            off = target - gp
            gp_accesses.append(GpAccess(vaddr, op, off, target, width, is_take))
            if is_take and rt is not None:
                reg[rt] = ("addr", target, (vaddr,), "gp")
                handled_dest = rt

        elif op == "lui" and rt is not None:
            reg[rt] = ("hi", (instr.getImmediate() << 16) & 0xFFFFFFFF, vaddr)
            handled_dest = rt

        elif (op in ("addiu", "ori") and rs is not None and rt is not None and rs in reg
                and reg[rs][0] == "hi"):
            _, hi_val, hi_vaddr = reg[rs]
            imm = instr.getProcessedImmediate() if op == "addiu" else instr.getImmediate()
            full = ((hi_val + imm) if op == "addiu" else (hi_val | imm)) & 0xFFFFFFFF
            reg[rt] = ("addr", full, (hi_vaddr, vaddr), "abs")
            handled_dest = rt
            abs_accesses.append(AbsAccess(vaddr, op, hi_vaddr, vaddr, full, None, True, via="hi_lo"))

        elif rs is not None and rs in reg and reg[rs][0] == "hi" and is_mem:
            _, hi_val, hi_vaddr = reg[rs]
            raw_target = (hi_val + instr.getProcessedImmediate()) & 0xFFFFFFFF
            target, width = _access_span(instr, raw_target)
            abs_accesses.append(AbsAccess(vaddr, op, hi_vaddr, vaddr, target, width, False, via="hi_lo"))

        elif rs is not None and rs in reg and reg[rs][0] == "addr" and (is_mem or op == "addiu"):
            _, base_val, formed_at, kind = reg[rs]
            raw_imm = instr.getProcessedImmediate()
            is_take = op == "addiu" and rt is not None
            if is_take:
                target, width = (base_val + raw_imm) & 0xFFFFFFFF, None
            else:
                raw_target = (base_val + raw_imm) & 0xFFFFFFFF
                target, width = _access_span(instr, raw_target)
            abs_accesses.append(AbsAccess(vaddr, op, formed_at[0], formed_at[-1], target,
                                           width, is_take,
                                           extra_offset=target - base_val, via=f"addr_reg({kind})"))
            if is_take:
                reg[rt] = ("addr", target, formed_at + (vaddr,), kind)
                handled_dest = rt

        d = _dest(instr)
        if d is not None and d != handled_dest:
            reg.pop(d, None)

        if instr.isBranch() or instr.isJump():
            delay_countdown = 2

    return gp_accesses, abs_accesses


def scan_words(words, gp, window):
    """Scan a decoded word stream. `window` is (lo, hi) -- only absolute accesses landing in
    [lo, hi) are kept (gp accesses are kept regardless of target, since offsets past the window are
    themselves evidence about the window's true extent -- see `find_window`)."""
    gp_accesses, abs_accesses = _track(words, gp)
    lo, hi = window
    abs_in_window = [a for a in abs_accesses if lo <= a.target < hi]
    return ScanResult(gp_accesses, abs_in_window, [])


def scan_data_pointers(words_with_raw, window):
    """`words_with_raw` is an iterable of (vaddr, instr, raw_word); flags every raw 32-bit word
    whose little-endian value lands in the window, whether or not it also decodes as a valid
    instruction (a valid decode is weaker evidence -- it may simply be code that happens to look
    like a window address)."""
    lo, hi = window
    out = []
    for vaddr, instr, raw in words_with_raw:
        if lo <= raw < hi:
            out.append(DataPointer(vaddr, raw, instr.isValid()))
    return out


def find_window(gp, gp_accesses, bss_clear_end=None):
    """The small-data window's extent, from the gp accesses themselves: gp is the start (CLAUDE.md
    -- gp is the start of `.sdata` and every observed gp offset is non-negative), and the end is one
    past the highest reached byte (offset + width, or +4 for an address-take/addiu since we don't
    know the pointed-to object's size). Returns (lo, hi, capped) -- `capped` is True if
    `bss_clear_end` truncated the naive end (a bug in the caller/crt0 derivation, not expected)."""
    if not gp_accesses:
        return gp, gp, False
    hi = gp
    for a in gp_accesses:
        width = a.width if a.width else 4
        hi = max(hi, gp + a.offset + width)
    capped = False
    if bss_clear_end is not None and hi > bss_clear_end:
        capped = True
        hi = bss_clear_end
    return gp, hi, capped


# --- Approximate function-start heuristic (no real function table exists yet at M2) -------------


def approx_function_starts(words):
    """First instruction after the delay slot of every `jr $ra`, plus the very first word -- a
    common auto-split heuristic. This is NOT a function table: an early `return` inside a function
    (followed by more of the *same* function) produces a spurious split here. Used only to give the
    per-address report a rough "which code touches this" label; never used to draw conclusions
    about function boundaries themselves."""
    starts = []
    words = list(words)
    if words:
        starts.append(words[0][0])
    i = 0
    while i < len(words):
        vaddr, instr = words[i]
        if instr.isValid() and instr.isJrRa() and i + 2 < len(words):
            starts.append(words[i + 2][0])
            i += 2
            continue
        i += 1
    return sorted(set(starts))


def nearest_function_start(vaddr, sorted_starts):
    idx = bisect.bisect_right(sorted_starts, vaddr) - 1
    return sorted_starts[idx] if idx >= 0 else None


# --- Whole-EXE driver ----------------------------------------------------------------------------


def _region_words(data, header, lo, hi):
    code = data[exeinfo.file_offset(header, lo) : exeinfo.file_offset(header, hi)]
    return list(exeinfo.decode_words(code, lo))


def _region_words_with_raw(data, header, lo, hi):
    code = data[exeinfo.file_offset(header, lo) : exeinfo.file_offset(header, hi)]
    out = []
    for i in range(len(code) // 4):
        vaddr = lo + i * 4
        (raw,) = struct.unpack_from("<I", code, i * 4)
        out.append((vaddr, rabbitizer.Instruction(raw, vram=vaddr), raw))
    return out


@dataclasses.dataclass
class MainExeScan:
    gp: int
    window: tuple
    window_capped: bool
    game: ScanResult
    library: ScanResult
    game_data_pointers: list
    library_data_pointers: list
    game_func_starts: list


def scan_main_exe(path: Path) -> MainExeScan:
    data = path.read_bytes()
    header = exeinfo.parse_header(data)
    entry_off = header.pc0 - header.t_addr
    code = data[exeinfo.HEADER_SIZE : exeinfo.HEADER_SIZE + header.t_size]
    entry_words = list(exeinfo.decode_words(code[entry_off : entry_off + 2400], header.pc0))
    gp_setup = exeinfo.find_gp_setup(entry_words)
    if gp_setup is None:
        raise ValueError(f"{path}: no crt0 gp setup found")
    bss_clear = exeinfo.find_bss_clear(entry_words)

    game_words = []
    for lo, hi in MAIN_GAME_RANGES:
        game_words.extend(_region_words(data, header, lo, hi))
    game_words.sort(key=lambda vi: vi[0])

    lib_ranges = subtract_ranges(MAIN_LIBRARY_ENVELOPE, MAIN_GAME_RANGES)
    lib_words = []
    for lo, hi in lib_ranges:
        lib_words.extend(_region_words(data, header, lo, hi))
    lib_words.sort(key=lambda vi: vi[0])

    # Pass 1: gp accesses only, to establish the window from evidence (find_window needs no window).
    game_gp_accesses, _ = _track(game_words, gp_setup.value)
    bss_end = bss_clear.end if bss_clear else None
    window = find_window(gp_setup.value, game_gp_accesses, bss_end)[:2]
    window_capped = find_window(gp_setup.value, game_gp_accesses, bss_end)[2]

    # Pass 2: full scan (gp + absolute-into-window) now that the window is known.
    game_scan = scan_words(game_words, gp_setup.value, window)
    lib_scan = scan_words(lib_words, gp_setup.value, window)

    game_raw = []
    for lo, hi in MAIN_GAME_RANGES:
        game_raw.extend(_region_words_with_raw(data, header, lo, hi))
    lib_raw = []
    for lo, hi in lib_ranges:
        lib_raw.extend(_region_words_with_raw(data, header, lo, hi))

    game_data_pointers = scan_data_pointers(game_raw, window)
    library_data_pointers = scan_data_pointers(lib_raw, window)

    func_starts = approx_function_starts(game_words)

    return MainExeScan(gp_setup.value, window, window_capped, game_scan, lib_scan,
                        game_data_pointers, library_data_pointers, func_starts)


# --- Reporting -------------------------------------------------------------------------------


def per_address_summary(scan: MainExeScan):
    """dict: window target address -> {'reach': set of kinds, 'widths': set, 'count': int,
    'functions': set of approx function-start vaddrs, 'vaddrs': [access vaddr, ...]}."""
    addrs = {}

    def bucket(target):
        return addrs.setdefault(target, {"reach": set(), "widths": set(), "count": 0,
                                          "functions": set(), "vaddrs": []})

    for label, result in (("game", scan.game), ("library", scan.library)):
        starts = scan.game_func_starts if label == "game" else []
        for a in result.gp_accesses:
            if not (scan.window[0] <= a.target < scan.window[1]):
                continue
            b = bucket(a.target)
            b["reach"].add(f"{label}:gp-address-take" if a.is_address_take else f"{label}:gp")
            if a.width:
                b["widths"].add(a.width)
            b["count"] += 1
            b["vaddrs"].append(a.vaddr)
            if starts:
                b["functions"].add(nearest_function_start(a.vaddr, starts))
        for a in result.abs_accesses:
            b = bucket(a.target)
            kind = f"{label}:absolute-address-take" if a.is_address_take else f"{label}:absolute"
            b["reach"].add(kind)
            if a.width:
                b["widths"].add(a.width)
            b["count"] += 1
            b["vaddrs"].append(a.vaddr)
            if starts:
                b["functions"].add(nearest_function_start(a.vaddr, starts))

    for label, pointers in (("game", scan.game_data_pointers), ("library", scan.library_data_pointers)):
        for dp in pointers:
            b = bucket(dp.target)
            b["reach"].add(f"{label}:data-pointer" + ("" if not dp.decodes_as_valid_instr else "?ambiguous"))

    return dict(sorted(addrs.items()))


def render_text(scan: MainExeScan) -> str:
    lines = []
    lo, hi = scan.window
    lines.append(f"gp = {scan.gp:#x}, window (est.) {lo:#x}..{hi:#x} ({hi - lo:#x} bytes)"
                 + (" [capped at crt0 bss-clear end]" if scan.window_capped else ""))
    lines.append(f"game: {len(scan.game.gp_accesses)} gp accesses,"
                 f" {len(scan.game.abs_accesses)} absolute accesses into the window")
    lines.append(f"library (provisional): {len(scan.library.gp_accesses)} gp accesses,"
                 f" {len(scan.library.abs_accesses)} absolute accesses into the window")
    lines.append(f"data pointers into the window: game {len(scan.game_data_pointers)},"
                 f" library {len(scan.library_data_pointers)}")
    lines.append("")
    summary = per_address_summary(scan)
    for addr, info in summary.items():
        widths = ",".join(str(w) for w in sorted(info["widths"])) or "-"
        reach = ",".join(sorted(info["reach"]))
        funcs = ",".join(f"{f:#x}" for f in sorted(x for x in info["functions"] if x is not None))
        lines.append(f"  {addr:#010x}  count={info['count']:<4} widths={widths:<8} reach={reach}"
                     + (f"  functions~={funcs}" if funcs else ""))
    return "\n".join(lines)


def write_csv(scan: MainExeScan, path: Path):
    summary = per_address_summary(scan)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["address", "count", "widths", "reach", "approx_functions"])
        for addr, info in summary.items():
            funcs = ";".join(f"{x:#x}" for x in sorted(v for v in info["functions"] if v is not None))
            w.writerow([f"{addr:#010x}", info["count"],
                        ";".join(str(x) for x in sorted(info["widths"])),
                        ";".join(sorted(info["reach"])), funcs])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", type=Path, default=ROOT / "extract/us/disc/ROCK_NEO.EXE")
    ap.add_argument("--csv", type=Path, help="also write a per-address CSV under build/ (gitignored)")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()

    if not args.exe.exists():
        print(f"gpscan: {args.exe} not found (run `make extract`)", file=sys.stderr)
        return 1

    scan = scan_main_exe(args.exe)
    if args.json:
        import json
        print(json.dumps({
            "gp": scan.gp, "window": list(scan.window), "window_capped": scan.window_capped,
            "game_gp_accesses": len(scan.game.gp_accesses),
            "game_abs_accesses": len(scan.game.abs_accesses),
            "library_gp_accesses": len(scan.library.gp_accesses),
            "library_abs_accesses": len(scan.library.abs_accesses),
            "game_data_pointers": len(scan.game_data_pointers),
            "library_data_pointers": len(scan.library_data_pointers),
        }, indent=2))
    else:
        print(render_text(scan))
    if args.csv:
        write_csv(scan, args.csv)
        print(f"wrote {args.csv}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())

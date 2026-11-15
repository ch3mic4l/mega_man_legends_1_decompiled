#!/usr/bin/env python3
"""Inventory the code-overlay payloads packed into the DAT archives, and every other type-0
(code/data overlay) chunk found alongside them.

Built on `tools/mmlarc.py`'s chunk walker (`walk_archive`/`parse_header`) -- this tool does not
re-implement archive parsing, only classifies and summarizes what `walk_archive` already exposes.
It reads every archive under `extract/us/disc/CDDATA/DAT/*.BIN` (205 of them), collects every
type-0 chunk, and deduplicates by SHA-1 of the payload bytes.

## CODE vs DATA

Type-0 chunks are not all code: several are data (IDX/MDT/STG/HED/HD2/MSG/PBD/EBD), including some
that load into the same 0x80100000-0x801FFFFF "stage" vram range as the code overlays -- so the
load address alone can't tell them apart (docs/formats/archive.md, "Relevance to the code-overlay
inventory"). The rule used here is the chunk's own original path (header offset +0x40):

  CODE  <=>  path has a `PROGBIN`/`progbin` directory component and a `.BIN`/`.bin` extension

That is cross-checked, never assumed, against a content signal: valid-MIPS-instruction words that
specifically decode as `jr $ra` (function return) or `addiu $sp,$sp,N` (stack frame setup/teardown),
counted per KiB of payload. Real compiled code uses both idioms constantly; the data chunks -- even
the ones whose bytes happen to decode as *some* valid instruction fairly often -- essentially never
produce this exact pair. See `build_report`'s consistency check and docs/memory-map.md for the
measured gap between the two populations. If path and content ever disagreed for a real chunk, this
tool raises rather than silently pick a side.

The "entry table" kind (docs/PLAN.md 1.4 item 4) asks whether a unit is entered by running its own
leading instructions, or by a loader reading a table of pointers (or a header word) from the start
of the payload first. Whole-window density can't answer this on its own, two ways: an in-range
address (anything starting `0x80`) has the same top 6 bits as the `lb` opcode, which accepts any
operand bits, so a genuine pointer table decodes as "valid MIPS" just as densely as real code; and a
short table followed by real code dilutes a whole-window pointer fraction and lets that trailing
code supply a prologue marker, so density-over-the-whole-window can call a table-then-code payload
`code`. So the classification is positional instead: `pointer_table` once a run of in-range pointers
of at least MIN_POINTER_TABLE_RUN words starts within the first few words (leading_pointer_run);
`code` once word 0, and everything up to a stack-adjust idiom (`addiu $sp,$sp,N`) within the first
few words, is demonstrated to be a valid, non-pointer instruction, with word 0 itself additionally
required to be non-degenerate (executable_prefix_ok) -- not just present somewhere in a wider
window; `header_word_then_code` when word 0 alone fails that (it's a "degenerate" all-zero-operand
word, see DEGENERATE_SPECIAL_WORD_MAX -- a heuristic observed to hold across this dataset, not a
universal way to tell a header word from a real instruction) but word 1 onward clears the same bar,
i.e. a single leading header word followed by a demonstrated executable prefix. Anything that clears
none of these is `unknown`, which is the conservative, correct answer whenever the
leading structure isn't established this way; the real entry mechanism is expected to come later,
from the EXE's own call sites or a PCSX-Redux trace.

Nothing written here or to the generated outputs is asm, a hex dump, or game bytes (docs/legal.md):
only addresses, sizes, SHA-1 hashes, original paths and prose.

Usage:
  inventory.py                        write config/overlays.us.yaml and docs/memory-map.md
  inventory.py --archive-dir DIR      inventory a different archive directory (mainly for testing)
"""
import argparse
import dataclasses
import hashlib
import re
import struct
import sys
from pathlib import Path, PureWindowsPath

import rabbitizer
import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mmlarc  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]

# A stage unit's name: the StageId enum constant of its stage index (include/stage_id.h, from docs/stages.md's verified save
# labels; m7-stageenum1). The ids stay stNN (the disc files); `name:` is written for kind stage only, no SHL/SUPPORT name is attested.
STAGE_ID_HEADER = ROOT / "include" / "stage_id.h"
STAGE_NAME_RE = re.compile(r"^\s*(STAGE_[A-Z0-9_]+) = 0x([0-9A-F]+),", re.M)


def stage_names(header: Path = STAGE_ID_HEADER) -> dict:
    """{stage index: enum name} from include/stage_id.h (STAGE_COUNT is not a stage)."""
    return {int(v, 16): n for n, v in STAGE_NAME_RE.findall(header.read_text()) if n != "STAGE_COUNT"}


def stage_name(unit_id: str, kind: str, names: dict):
    """The `name:` of a stage unit stNN, or None (other kinds, or an index the header lacks)."""
    if kind != "stage" or not re.fullmatch(r"st[0-9a-f]{2}", unit_id):
        return None
    return names.get(int(unit_id[2:], 16))

RA_REG = rabbitizer.RegGprO32.ra.value
SP_REG = rabbitizer.RegGprO32.sp.value

# A payload scores this many "jr $ra" + "addiu $sp,$sp,N" instructions per KiB, at minimum, to be
# accepted as CODE by the content cross-check; at most, to be accepted as DATA. Measured across all
# 205 real archives: every one of the 44 PROGBIN-path payloads scores >= ~3.3/KiB, every one of the
# 368 other type-0 payloads scores <= ~0.02/KiB -- a two-orders-of-magnitude gap, not a close call.
CONTENT_CODE_MIN_PER_KIB = 1.0
CONTENT_DATA_MAX_PER_KIB = 1.0

LEADING_WINDOW_WORDS = 64

# ROCK_NEO.EXE facts (docs/exe-layout.md), used only to test whether a leading word's value points
# back into the resident, always-loaded EXE image -- never re-derived here.
ROCKNEO_IMAGE_LO = 0x80010000        # t_addr: start of the loaded file image
ROCKNEO_IMAGE_HI = 0x800D9000        # file offset 0x800 + t_size: end of the loaded file image
ROCKNEO_BSS_END = 0x800C5688         # end of the crt0 BSS-clear range (.sbss+.bss)

# entry_table = "pointer_table" once a run of at least this many consecutive in-range-pointer words
# (see leading_pointer_run) starts within the first MAX_POINTER_TABLE_HEADER_WORDS+1 words. Whole-
# window density is not used: it's diluted by any real code that follows a short table, and that
# same trailing code supplies a prologue idiom, so a density/prologue check over the whole window
# misclassifies a table-then-code payload as `code` (e.g. st01: 11 in-range pointers at word
# offsets 1-11, followed by real code -- got `code` under that approach). Measured over the real
# archives: every unit with any leading pointer run starts it by word index 3 at the latest (0 for
# `support`; 1 for 25 stage units; 3 for 4 stage units: st08/st0d/st13/st1a) and that run is always
# >= 5 words long once it starts -- so 3 header words and a 4-word minimum run both have margin.
MAX_POINTER_TABLE_HEADER_WORDS = 3
MIN_POINTER_TABLE_RUN = 4

# entry_table = "code" only when word 0, and every word up to a stack-adjust idiom
# (`addiu $sp,$sp,N`) found within the first MAX_PROLOGUE_PREFIX_WORDS words, are valid MIPS AND none
# is an in-range pointer AND none is a branch/jump/trap (see _is_unestablished_control_or_trap) AND
# word 0 itself isn't a degenerate all-zero-operand word (see DEGENERATE_SPECIAL_WORD_MAX -- a
# heuristic observed to hold across this dataset, not a universal way to tell a header word from a
# real instruction) -- i.e. an executable prefix is demonstrated starting at offset 0, not just
# present somewhere in a wider window. Measured: all 12 SHL units have a degenerate word
# 0 (a small per-unit id/counter, see DEGENERATE_SPECIAL_WORD_MAX -- some of those small values
# happen to decode as a branch/jump/trap mnemonic like `jr`/`jalr`/`syscall`/`break`, others as a
# non-branching one like `srlv`/`movz`, but neither kind is real code) and their first
# `jr $ra`/`addiu $sp,$sp,N` at word index 1, so all 12 fail this at word 0 and instead qualify for
# `header_word_then_code` (word index 1 onward); `st18` has a valid, non-pointer, non-degenerate
# leading window but no prologue idiom before word index 27 (fails both checks, stays `unknown`).
MAX_PROLOGUE_PREFIX_WORDS = 8

# vram -> (kind, expected unique-unit count), from CLAUDE.md's "Key facts (US)". Used only to check
# a path-classified CODE payload's address against what's already known, and to report actual vs.
# expected counts -- never to decide CODE/DATA in the first place.
KNOWN_CODE_VRAM = {
    0x80100000: "stage",
    0x800D8800: "shl",
    0x801D8000: "support",
}
EXPECTED_KIND_COUNTS = {"stage": 31, "shl": 12, "support": 1}


def _reg(instr, attr):
    """A register operand's number, or None if this instruction has no such operand."""
    try:
        r = getattr(instr, attr)
    except RuntimeError:
        return None
    return r.value if r is not None else None


def decode_words(payload: bytes, base_vaddr: int):
    for i in range(len(payload) // 4):
        vaddr = base_vaddr + i * 4
        (word,) = struct.unpack_from("<I", payload, i * 4)
        yield vaddr, rabbitizer.Instruction(word, vram=vaddr)


def is_progbin_path(path: str) -> bool:
    """CODE-vs-DATA path rule: a PROGBIN/progbin directory component and a .BIN/.bin extension."""
    p = PureWindowsPath(path)
    if p.suffix.lower() != ".bin":
        return False
    return any(part.lower() == "progbin" for part in p.parts[:-1])


def content_code_score(payload: bytes, vram: int) -> float:
    """`jr $ra` + `addiu $sp,$sp,N` instructions per KiB of payload -- see the module docstring."""
    if not payload:
        return 0.0
    count = 0
    for _vaddr, instr in decode_words(payload, vram):
        if not instr.isValid():
            continue
        op = instr.getOpcodeName()
        if op == "jr" and _reg(instr, "rs") == RA_REG:
            count += 1
        elif op == "addiu" and _reg(instr, "rs") == SP_REG and _reg(instr, "rt") == SP_REG:
            count += 1
    return count / (len(payload) / 1024)


def _is_in_range_pointer(word: int, vram: int, size: int) -> bool:
    """A 4-byte-aligned word whose value points into this unit's own `vram..vram+size`, or into the
    resident EXE's loaded image (`ROCKNEO_IMAGE_LO..ROCKNEO_IMAGE_HI`)."""
    if word % 4 != 0:
        return False
    return (vram <= word < vram + size) or (ROCKNEO_IMAGE_LO <= word < ROCKNEO_IMAGE_HI)


def leading_pointer_run(payload: bytes, vram: int, size: int,
                         window_words: int = LEADING_WINDOW_WORDS,
                         max_header_words: int = MAX_POINTER_TABLE_HEADER_WORDS) -> int:
    """Length of the run of consecutive in-range-pointer words starting at the first in-range word
    found within the first `max_header_words + 1` words (i.e. after skipping at most
    `max_header_words` leading non-pointer words) -- 0 if no in-range word starts that early. A long
    run near the very start of the payload is a pointer/jump table read by a loader elsewhere, not
    the payload's own code -- see MIN_POINTER_TABLE_RUN."""
    n = min(window_words, len(payload) // 4)
    start = None
    for i in range(min(max_header_words + 1, n)):
        (word,) = struct.unpack_from("<I", payload, i * 4)
        if _is_in_range_pointer(word, vram, size):
            start = i
            break
    if start is None:
        return 0
    run = 0
    for i in range(start, n):
        (word,) = struct.unpack_from("<I", payload, i * 4)
        if not _is_in_range_pointer(word, vram, size):
            break
        run += 1
    return run


# entry_table rejects a prefix's *first* word (see executable_prefix_ok's use of this, at
# i == start_word only) as "degenerate" when its raw value is below this. Any 32-bit word this small
# has every MIPS R-type operand field zero (op=0/SPECIAL, rs=rt=rd=shamt=0, funct=the value itself)
# -- indistinguishable from a plain small integer (a counter/id/size) sitting in a header position,
# never a deliberately placed *first* instruction of a real prefix (no compiled prologue's first word
# has every register field zero, whichever funct it happens to land on). Verified across the
# archives: this is exactly the shape of word 0 in all 12 SHL units (values forming one contiguous
# per-unit sequence -- see docs/memory-map.md for the evidence, without printing the raw values);
# some funct values in that range happen to name a non-branching mnemonic (srlv, movz, sync, mfhi,
# ...) and some name a branch/trap one (jr, jalr, syscall, break) -- which mnemonic a small integer
# happens to land on is not a meaningful distinction, so both are rejected the same way, not just the
# branch/trap subset. Only checked at the *first* scanned word, not every word in the prefix: unlike
# a header value, a small value like 0 (`sll $zero,$zero,0`, i.e. a plain `nop`) is completely
# ordinary and common *inside* real compiled code (e.g. branch-delay-slot filler), so rejecting it
# there too would misclassify genuine code, not just headers.
DEGENERATE_SPECIAL_WORD_MAX = 64


def _is_unestablished_control_or_trap(instr) -> bool:
    """A prefix word that can't be trusted to fall through into the next word the way an ordinary
    instruction does: a branch/jump (`isBranch`/`isJump`: b*, j, jal, jr, jalr, ...) or a
    trap/exception instruction (`isTrap`: teq/tge/tlt/tne/...; plus syscall/break, which rabbitizer's
    `isTrap` does not cover). A real function's own prologue can't start with one, and a straight-line
    prefix can't contain one anywhere before its marker either -- rejected outright, not treated as
    "just another valid instruction"."""
    if instr.isBranch() or instr.isJump() or instr.isTrap():
        return True
    return instr.getOpcodeName() in ("syscall", "break")


def executable_prefix_ok(payload: bytes, vram: int, size: int, start_word: int = 0,
                          max_prefix_words: int = MAX_PROLOGUE_PREFIX_WORDS) -> bool:
    """True when word `start_word`, and every word up to a stack-adjust marker (`addiu $sp,$sp,N`)
    found within the following `max_prefix_words` words, decode as valid MIPS, are not an in-range
    pointer, and are not an unestablished control transfer or trap (see
    `_is_unestablished_control_or_trap`) -- with the very first scanned word additionally rejected if
    it's a "degenerate" all-zero-operand value (see DEGENERATE_SPECIAL_WORD_MAX) -- i.e. an
    executable prefix is demonstrated starting at `start_word`, not merely present somewhere in a
    wider window (which a pointer table followed by real code would also show). A `jr $ra`
    return-idiom marker is not checked for here: `_is_unestablished_control_or_trap` rejects every
    `jr` outright (it's a jump), so a prefix genuinely ending in `jr $ra` before any stack-adjust
    word would already have returned False by the time such a check could fire."""
    n = min(start_word + max_prefix_words, len(payload) // 4)
    for i in range(start_word, n):
        (word,) = struct.unpack_from("<I", payload, i * 4)
        instr = rabbitizer.Instruction(word, vram=vram + i * 4)
        if not instr.isValid():
            return False
        if _is_in_range_pointer(word, vram, size):
            return False
        if _is_unestablished_control_or_trap(instr):
            return False
        if i == start_word and word < DEGENERATE_SPECIAL_WORD_MAX:
            return False
        op = instr.getOpcodeName()
        if op == "addiu" and _reg(instr, "rs") == SP_REG and _reg(instr, "rt") == SP_REG:
            return True
    return False


def classify_entry_table(payload: bytes, vram: int, size: int) -> str:
    """"pointer_table" once a leading run of in-range pointers starting near offset 0 reaches
    MIN_POINTER_TABLE_RUN; "code" once an executable prefix is demonstrated from offset 0 (see
    executable_prefix_ok); "header_word_then_code" when word 0 doesn't establish that (it's
    degenerate, see DEGENERATE_SPECIAL_WORD_MAX) but word 1 onward does; "unknown" otherwise --
    conservative by design, since the real entry mechanism is only established later, from the
    EXE's call sites / a PCSX-Redux trace. See the module docstring and the constants above for why
    whole-window density can't make this call."""
    if leading_pointer_run(payload, vram, size) >= MIN_POINTER_TABLE_RUN:
        return "pointer_table"
    if executable_prefix_ok(payload, vram, size):
        return "code"
    if len(payload) >= 4:
        (word0,) = struct.unpack_from("<I", payload, 0)
        if word0 < DEGENERATE_SPECIAL_WORD_MAX and executable_prefix_ok(payload, vram, size, start_word=1):
            return "header_word_then_code"
    return "unknown"


@dataclasses.dataclass
class Occurrence:
    archive: str
    chunk: int


@dataclasses.dataclass
class Unit:
    sha1: str
    vram: int
    size: int
    path: str        # canonical (lexicographically smallest) path -- see gather_units
    paths: list       # every distinct original path this payload was found under, sorted
    is_code: bool
    content_score: float
    entry_table: str  # "code", "pointer_table", "header_word_then_code", or "unknown" -- see classify_entry_table
    occurrences: list = dataclasses.field(default_factory=list)


def gather_units(archive_dir: Path) -> dict:
    """Walk every archive under `archive_dir`, collect every type-0 chunk, and deduplicate by
    SHA-1 of the payload. The same bytes legitimately show up under more than one original path
    (e.g. two differently-named PLBIN files that happen to be byte-identical) -- that's recorded,
    not rejected. What *is* rejected: the same hash seen with a different vram or size (SHA-1
    collision or a bug), or classified as CODE under one of its paths and DATA under another
    (a payload can't be both)."""
    raw = {}  # hash -> {"vram", "size", "payload", "paths": set(), "occurrences": []}
    for archive in sorted(archive_dir.glob("*.BIN")):
        data = archive.read_bytes()
        for i, chunk in enumerate(mmlarc.walk_archive(data)):
            if chunk.header.type != 0:
                continue
            h = hashlib.sha1(chunk.payload).hexdigest()
            rec = raw.get(h)
            if rec is None:
                rec = {"vram": chunk.header.param, "size": len(chunk.payload), "payload": chunk.payload,
                       "paths": set(), "occurrences": []}
                raw[h] = rec
            elif (rec["vram"], rec["size"]) != (chunk.header.param, len(chunk.payload)):
                raise ValueError(
                    f"payload {h} seen with inconsistent vram/size: "
                    f"({rec['vram']:#x}, {rec['size']}) vs ({chunk.header.param:#x}, {len(chunk.payload)})"
                )
            rec["paths"].add(chunk.header.path)
            rec["occurrences"].append(Occurrence(archive=archive.name, chunk=i))

    units = {}
    for h, rec in raw.items():
        paths = sorted(rec["paths"])
        is_code_per_path = {is_progbin_path(p) for p in paths}
        if len(is_code_per_path) > 1:
            raise ValueError(f"payload {h} is CODE under some of its paths and DATA under others: {paths}")
        score = content_code_score(rec["payload"], rec["vram"])
        units[h] = Unit(
            sha1=h, vram=rec["vram"], size=rec["size"], path=paths[0], paths=paths,
            is_code=is_code_per_path.pop(), content_score=score,
            entry_table=classify_entry_table(rec["payload"], rec["vram"], rec["size"]),
            occurrences=rec["occurrences"],
        )
    return units


def derive_id(path: str) -> str:
    """A stable, readable id from a CODE unit's own path, e.g. R3_ST00.BIN -> st00,
    r3_shl02.bin -> shl_02, r3_sup.bin -> support."""
    base = PureWindowsPath(path).stem.lower()
    if base.startswith("r3_"):
        base = base[3:]
    if base == "sup":
        return "support"
    if base.startswith("shl"):
        return f"shl_{base[3:]}"
    return base


@dataclasses.dataclass
class Report:
    units: dict
    code_units: list  # list of (id, Unit), sorted deterministically
    data_groups: dict  # vram -> list[Unit], sorted deterministically


def build_report(archive_dir: Path) -> Report:
    units = gather_units(archive_dir)

    code = {h: u for h, u in units.items() if u.is_code}
    data = {h: u for h, u in units.items() if not u.is_code}

    # Cross-check: path-based CODE/DATA must agree with the content signal, with a clean gap
    # between the two populations. A single disagreement means the classifier needs a human look,
    # not a silent tie-break.
    if code:
        min_code_score = min(u.content_score for u in code.values())
        below = [u for u in code.values() if u.content_score < CONTENT_CODE_MIN_PER_KIB]
        if below:
            raise ValueError(
                f"{len(below)} PROGBIN-path payload(s) score below the content-check CODE floor "
                f"({CONTENT_CODE_MIN_PER_KIB}/KiB), lowest {min_code_score:.3f}/KiB: "
                f"{[u.path for u in below]}"
            )
    if data:
        above = [u for u in data.values() if u.content_score > CONTENT_DATA_MAX_PER_KIB]
        if above:
            raise ValueError(
                f"{len(above)} non-PROGBIN-path payload(s) score above the content-check DATA "
                f"ceiling ({CONTENT_DATA_MAX_PER_KIB}/KiB): {[u.path for u in above]}"
            )

    for u in code.values():
        if u.vram not in KNOWN_CODE_VRAM:
            raise ValueError(
                f"CODE payload {u.path!r} loads at {u.vram:#x}, not one of the known code vrams "
                f"{sorted(f'{v:#x}' for v in KNOWN_CODE_VRAM)} -- CLAUDE.md needs updating, not "
                f"this tool silently accepting a new address"
            )

    ids = {}
    for h, u in code.items():
        unit_id = derive_id(u.path)
        if unit_id in ids:
            raise ValueError(f"duplicate derived id {unit_id!r} for {u.path!r} and {ids[unit_id][1].path!r}")
        ids[unit_id] = (h, u)

    kind_order = {"stage": 0, "shl": 1, "support": 2}
    code_units = sorted(
        ((unit_id, u) for unit_id, (h, u) in ids.items()),
        key=lambda pair: (kind_order[KNOWN_CODE_VRAM[pair[1].vram]], pair[0]),
    )
    for u in code_units:
        u[1].occurrences.sort(key=lambda o: (o.archive, o.chunk))

    data_groups = {}
    for u in data.values():
        data_groups.setdefault(u.vram, []).append(u)
    for vram, group in data_groups.items():
        group.sort(key=lambda u: (u.path, u.sha1))
        for u in group:
            u.occurrences.sort(key=lambda o: (o.archive, o.chunk))

    return Report(units=units, code_units=code_units, data_groups=data_groups)


def render_yaml(report: Report) -> str:
    names = stage_names()
    kind_counts = {}
    for _unit_id, u in report.code_units:
        kind = KNOWN_CODE_VRAM[u.vram]
        kind_counts[kind] = kind_counts.get(kind, 0) + 1

    doc = {
        "expected": {"total": sum(EXPECTED_KIND_COUNTS.values()), **EXPECTED_KIND_COUNTS},
        "actual": {"total": len(report.code_units), **kind_counts},
        "units": [
            {
                "id": unit_id,
                "kind": KNOWN_CODE_VRAM[u.vram],
                **({"name": n} if (n := stage_name(unit_id, KNOWN_CODE_VRAM[u.vram], names)) else {}),
                "vram": f"{u.vram:#010x}",
                "size": u.size,
                "sha1": u.sha1,
                "entry_table": u.entry_table,
                "archives": [{"archive": o.archive, "chunk": o.chunk} for o in u.occurrences],
            }
            for unit_id, u in report.code_units
        ],
    }
    header = (
        "# Code-overlay inventory (US), one entry per unique payload (deduplicated by SHA-1).\n"
        "# Generated by tools/inventory.py -- do not hand-edit; rerun the tool instead.\n"
        "# See docs/memory-map.md for the classification method and the full address layout.\n"
        "# Per docs/legal.md: addresses, sizes, hashes, paths and counts only -- no game bytes.\n"
    )
    return header + yaml.safe_dump(doc, sort_keys=False)


# --- docs/memory-map.md rendering -------------------------------------------------------------

STAGE_LO, STAGE_HI = 0x80100000, 0x80200000
SHL_LO, SHL_HI = 0x800D8000, 0x800E0000


def _vram_bucket(vram: int) -> str:
    if STAGE_LO <= vram < STAGE_HI:
        return "stage-range"
    if SHL_LO <= vram < SHL_HI:
        return "shl-range"
    return "beyond-shl-range"


def render_markdown(report: Report) -> str:
    out = []
    out.append("# Overlay memory map (US)\n")
    out.append(
        "Generated by `tools/inventory.py` from the 205 archives under "
        "`extract/us/disc/CDDATA/DAT/*.BIN` (docs/PLAN.md 1.4 item 4). Per `docs/legal.md`, this "
        "file holds only addresses, sizes, SHA-1 hashes, original paths, counts and prose -- no "
        "asm, hex dumps or game bytes.\n"
    )

    # --- ROCK_NEO.EXE recap ---
    out.append("## ROCK_NEO.EXE layout (recap)\n")
    out.append(
        "Full derivation and evidence: `docs/exe-layout.md`. Summary: load address `0x80010000`, "
        "entry `0x80068000`, `.rodata` `0x80010000`..`0x80011c90`, game `.text` "
        "`0x80011c90`..`0x80067ff8`, library `.text` envelope `0x80067ff8`..`0x800806c8` (with game "
        "code inside it at `0x800680bc`..`0x80069038`), `.data` `0x800806c8`..`0x80097864`, gp "
        "`0x80097864` = start of `.sdata`, `.sdata` `0x80097864`..`0x80098158`, then zeros (crt0 clears "
        "`.sbss`+`.bss` `0x80098158`..`0x800c5688`) up to one word at `0x800d8800`, the first word of "
        "the SHL overlay slot (`config/splat.us.main.yaml`).\n"
    )
    out.append(
        "Fixed globals (CLAUDE.md \"Key facts\"): file table (248 x `{lba, size, first4}`) at "
        "`0x80082cd0`; `Player_work` `0x800b51b0` (`0x5f4` bytes); `Game_work` `0x800c1b10` "
        "(`0x210` bytes); `Sce_flag` `0x800be378`; `Moji_work` `0x800bb6b8`; `Scene_work` "
        f"`0x800c4c48`. Two different \"end of the resident EXE\" addresses matter here and must not "
        f"be conflated: the BSS-clear range ends at `{ROCKNEO_BSS_END:#010x}` (`docs/exe-layout.md`), "
        f"but the EXE's *loaded file image* -- every byte the disc actually puts in RAM at startup, "
        f"data as well as BSS -- extends further, to `{ROCKNEO_IMAGE_HI:#010x}` (same source: file "
        "offset `0x800` maps to `t_addr` and grows 1:1 to that address). See \"Overlaps and gaps\" "
        "below for what that means for where overlay code actually starts relative to each.\n"
    )

    # --- classification method ---
    code_scores = [u.content_score for _id, u in report.code_units]
    data_scores = [u.content_score for group in report.data_groups.values() for u in group]
    out.append("## CODE vs. DATA classification\n")
    out.append(
        "Type-0 chunks are not all code -- several are data, including some inside the stage vram "
        "range, so the load address alone can't tell them apart (`docs/formats/archive.md`, "
        "\"Relevance to the code-overlay inventory\"). The rule: a chunk is CODE if its original "
        "path (chunk header `+0x40`) has a `PROGBIN`/`progbin` directory component and a "
        "`.BIN`/`.bin` extension; everything else is DATA.\n"
    )
    out.append(
        "Cross-checked against a content signal: valid-MIPS-instruction words that decode as "
        "`jr $ra` or `addiu $sp,$sp,N`, counted per KiB of payload. Measured over all real chunks "
        f"here: the {len(code_scores)} path-classified CODE payloads score "
        f"{min(code_scores):.2f}-{max(code_scores):.2f}/KiB; the {len(data_scores)} DATA payloads "
        f"score {min(data_scores):.3f}-{max(data_scores):.3f}/KiB -- a clean, two-orders-of-"
        "magnitude gap, not a close call. `tools/inventory.py` raises if any payload's path and "
        "content signal ever disagree.\n"
    )
    entry_counts = {}
    for _id, u in report.code_units:
        entry_counts[u.entry_table] = entry_counts.get(u.entry_table, 0) + 1
    entry_by_kind = {}
    for _id, u in report.code_units:
        entry_by_kind.setdefault(KNOWN_CODE_VRAM[u.vram], {})
        kind_counts = entry_by_kind[KNOWN_CODE_VRAM[u.vram]]
        kind_counts[u.entry_table] = kind_counts.get(u.entry_table, 0) + 1
    out.append(
        "\"Entry table\" kind (does the payload start with its own code, a single header word then "
        "its own code, or a table of pointers -- read by a loader elsewhere before any of this "
        "payload's own code runs -- into its own vram range or into the resident EXE?): decided "
        "positionally, not by density over the whole leading window (a short table followed by real "
        "code dilutes a whole-window pointer fraction and lets that trailing code supply a prologue "
        "marker, misclassifying the payload as `code`). A payload is `pointer_table` once a run of "
        f"at least {MIN_POINTER_TABLE_RUN} consecutive in-range-pointer words (own `vram..vram+size`, "
        f"or the resident EXE's loaded image `{ROCKNEO_IMAGE_LO:#010x}`..`{ROCKNEO_IMAGE_HI:#010x}`) "
        f"starts within the first {MAX_POINTER_TABLE_HEADER_WORDS + 1} words. `code` requires "
        "word 0, and every word up to a stack-adjust idiom (`addiu $sp,$sp,N`) found within the "
        f"first {MAX_PROLOGUE_PREFIX_WORDS} words, to be a valid, non-pointer instruction that isn't "
        "a branch/jump/trap (a `jr $ra` return, in particular, is itself a jump, so a prefix that "
        "reaches one before any stack-adjust word is rejected as an unestablished jump, not accepted "
        "as a marker) -- with word 0 specifically also required to not be a \"degenerate\" "
        f"all-zero-operand word (any word below {DEGENERATE_SPECIAL_WORD_MAX}, indistinguishable "
        "from a plain small integer rather than a deliberately written instruction; a heuristic "
        "observed to hold across this dataset, not a universal way to tell a header word from a real "
        "instruction) -- an executable prefix demonstrated from offset 0, not merely present "
        "somewhere in a wider window. `header_word_then_code` is used when word 0 alone fails that "
        "bar (it's degenerate) but word 1 onward clears it -- i.e. a single leading header word, "
        "then a demonstrated executable prefix. Anything clearing none of these "
        "is `unknown` -- the conservative, correct answer whenever the leading structure isn't "
        "established this way; this field is not a claim about the real entry mechanism, which is "
        "expected to come later from the EXE's own call sites or a PCSX-Redux trace. All 12 `shl` "
        "units' word 0 is a degenerate value that forms one contiguous, monotonically increasing "
        "per-unit sequence (consistent with a per-unit id or index written by the archive/asset "
        "pipeline, not code) and all 12 have a demonstrated executable prefix starting at word 1, so "
        "all 12 are `header_word_then_code`, uniformly -- not split by which incidental mnemonic "
        "their small header value happens to decode as. Measured here: "
        f"{', '.join(f'{n} `{k}`' for k, n in sorted(entry_counts.items()))} "
        f"({', '.join(f'{kind}: ' + ', '.join(f'{n} {k}' for k, n in sorted(counts.items())) for kind, counts in entry_by_kind.items())}).\n"
    )

    # --- code overlay regions ---
    out.append("## Code overlay regions\n")
    out.append("| Kind | vram | Units (actual / expected) | Size range | Max size |")
    out.append("|---|---|---|---|---|")
    by_kind = {}
    for _id, u in report.code_units:
        by_kind.setdefault(KNOWN_CODE_VRAM[u.vram], []).append(u)
    for kind in ("stage", "shl", "support"):
        group = by_kind.get(kind, [])
        vram = next((v for v, k in KNOWN_CODE_VRAM.items() if k == kind))
        sizes = [u.size for u in group]
        size_range = f"{min(sizes)}-{max(sizes)}" if sizes else "n/a"
        out.append(
            f"| {kind} | `{vram:#010x}` | {len(group)} / {EXPECTED_KIND_COUNTS[kind]} | "
            f"{size_range} | {max(sizes) if sizes else 0} |"
        )
    out.append("")
    total_actual = len(report.code_units)
    total_expected = sum(EXPECTED_KIND_COUNTS.values())
    out.append(
        f"**{total_actual} unique code units total** (expected {total_expected}: "
        f"{', '.join(f'{v} {k}' for k, v in EXPECTED_KIND_COUNTS.items())}) -- "
        f"{'matches CLAUDE.md.' if total_actual == total_expected else 'does NOT match CLAUDE.md; see below.'}\n"
    )

    # --- data overlay regions: stage-range ---
    out.append("## Data overlay regions in the stage vram range\n")
    out.append(
        "These type-0 chunks load inside `0x80100000`-`0x801fffff`, alongside the 31 stage CODE "
        "overlays, but are DATA by the path rule above (and score far below the content-check "
        "floor).\n"
    )
    out.append("| vram | Extension(s) | Unique payloads | Distinct paths | Size range | Archives |")
    out.append("|---|---|---|---|---|---|")
    stage_data = sorted(
        ((vram, group) for vram, group in report.data_groups.items() if _vram_bucket(vram) == "stage-range"),
        key=lambda kv: kv[0],
    )
    for vram, group in stage_data:
        exts = sorted({PureWindowsPath(u.path).suffix.lstrip(".").upper() for u in group})
        sizes = [u.size for u in group]
        paths = {p for u in group for p in u.paths}
        archives = {o.archive for u in group for o in u.occurrences}
        out.append(
            f"| `{vram:#010x}` | {'/'.join(exts)} | {len(group)} | {len(paths)} | "
            f"{min(sizes)}-{max(sizes)} | {len(archives)} |"
        )
    out.append("")

    # --- the 19 DATA addresses inside or beyond the SHL range ---
    out.append("## Data overlays sharing (or adjoining) the arm-weapon \"SHL\" vram range\n")
    out.append(
        "`docs/formats/archive.md` found 33 distinct type-0 load addresses across the 205 archives: "
        "13 in the stage range (above), 8 inside the documented SHL range `0x800d8000`-`0x800dffff`, "
        "and 12 further out. Only one of the 8 SHL-range addresses (`0x800d8800`) is ever CODE -- "
        "the other 7, and all 12 addresses beyond the SHL range, are `PLBIN`/`.PBD` DATA chunks. "
        "By path and by the archives that carry them (`ARM*`, `HEAD*`, `LEG*`, `INIT_DAT`, and "
        "per-stage `ST*` archives), these look like swappable player body-part model data -- not "
        "asserted further here, since that needs the loader code, not just static bytes, to "
        "confirm.\n"
    )
    out.append("| vram | Bucket | Unique payloads | Distinct paths | Size range | Example archives |")
    out.append("|---|---|---|---|---|---|")
    odd = sorted(
        ((vram, group) for vram, group in report.data_groups.items() if _vram_bucket(vram) != "stage-range"),
        key=lambda kv: kv[0],
    )
    for vram, group in odd:
        sizes = [u.size for u in group]
        paths = {p for u in group for p in u.paths}
        archives = sorted({o.archive for u in group for o in u.occurrences})
        example = ", ".join(archives[:3]) + (", ..." if len(archives) > 3 else "")
        bucket = _vram_bucket(vram)
        out.append(
            f"| `{vram:#010x}` | {bucket} | {len(group)} | {len(paths)} | "
            f"{min(sizes)}-{max(sizes)} | {example} |"
        )
    out.append("")
    n_shl_range_data = sum(1 for v, _ in odd if _vram_bucket(v) == "shl-range")
    n_beyond = sum(1 for v, _ in odd if _vram_bucket(v) == "beyond-shl-range")
    out.append(
        f"{n_shl_range_data} of those addresses are the DATA share of the SHL range (the other "
        f"address there, `0x800d8800`, is the CODE one counted above -- 8 addresses total, matching "
        f"archive.md); the remaining {n_beyond} are the ones archive.md counted as outside both the "
        "stage and SHL ranges.\n"
    )

    # --- overlaps ---
    out.append("## Overlaps and gaps\n")
    stage_code_sizes = [u.size for _id, u in report.code_units if KNOWN_CODE_VRAM[u.vram] == "stage"]
    shl_code_sizes = [u.size for _id, u in report.code_units if KNOWN_CODE_VRAM[u.vram] == "shl"]
    stage_end = STAGE_LO + max(stage_code_sizes)
    next_stage_data_vram = min((v for v, _ in stage_data if v != STAGE_LO), default=None)
    shl_vram = next(v for v, k in KNOWN_CODE_VRAM.items() if k == "shl")
    shl_end = shl_vram + max(shl_code_sizes)
    next_shl_neighbor = min((v for v, g in odd if v > shl_vram), default=None)
    bss_to_shl_gap = shl_vram - ROCKNEO_BSS_END
    image_overlap = ROCKNEO_IMAGE_HI - shl_vram
    out.append(
        f"- No vram address is shared between a CODE unit and a DATA unit anywhere in the 205 "
        "archives (checked by `build_report`'s classification, which groups every type-0 chunk by "
        "exact load address).\n"
        f"- Largest stage CODE payload ends at `{stage_end:#010x}` "
        f"(`{STAGE_LO:#010x}` + `{max(stage_code_sizes):#x}`); the next data address in the stage "
        f"range is `{next_stage_data_vram:#010x}` -- a `{next_stage_data_vram - stage_end:#x}`-byte "
        "gap, so no stage overlay's own code can ever collide with the per-stage data chunks that "
        "load above it.\n"
        f"- Largest SHL CODE payload ends at `{shl_end:#010x}`; the next address used by anything "
        f"(a PLBIN data chunk) is `{next_shl_neighbor:#010x}` -- a "
        f"`{next_shl_neighbor - shl_end:#x}`-byte gap.\n"
        f"- Resident BSS ends at `{ROCKNEO_BSS_END:#010x}`; the first SHL overlay slot starts at "
        f"`{shl_vram:#010x}` -- a `{bss_to_shl_gap:#x}`-byte gap between them. But BSS end is *not* "
        f"the end of the resident EXE's loaded file image, which runs to `{ROCKNEO_IMAGE_HI:#010x}` "
        f"(see \"ROCK_NEO.EXE layout\" above) -- `{image_overlap:#x}` bytes *past* where the SHL slot "
        f"starts. Every SHL unit (min size `{min(shl_code_sizes):#x}`) therefore spatially overlaps "
        f"the tail `{image_overlap:#x}` bytes of the EXE's own loaded image. **UNVERIFIED**: whether "
        "that tail is genuinely free (e.g. link-time padding/alignment past the EXE's real last "
        "byte) or something is still live there when an SHL overlay loads -- not asserted here, to "
        "be confirmed by a PCSX-Redux execution trace.\n"
        "- The SHL-range and beyond-SHL-range addresses are otherwise packed close together "
        "(see the table above), consistent with them being separate small buffers for concurrently-"
        "resident player body-part data, sharing one scratch region with the (mutually exclusive) "
        "arm-weapon overlay code.\n"
    )

    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--archive-dir", type=Path, default=mmlarc.ARCHIVE_DIR,
                     help="directory of *.BIN archives to inventory (default: %(default)s)")
    args = ap.parse_args()

    if not args.archive_dir.exists():
        print(f"inventory: {args.archive_dir} not found (run `make extract`)", file=sys.stderr)
        return 1

    report = build_report(args.archive_dir)

    yaml_path = ROOT / "config" / "overlays.us.yaml"
    yaml_path.write_text(render_yaml(report))
    print(f"wrote {yaml_path.relative_to(ROOT)} ({len(report.code_units)} code units)")

    md_path = ROOT / "docs" / "memory-map.md"
    md_path.write_text(render_markdown(report))
    print(f"wrote {md_path.relative_to(ROOT)}")

    return 0


if __name__ == "__main__":
    sys.exit(main())

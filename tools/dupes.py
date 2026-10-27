#!/usr/bin/env python3
"""Find functions duplicated across ROCK_NEO.EXE, SLUS_006.03 (LOGO) and the 44 overlay payloads,
by hashing each function's opcodes with every relocation-sensitive field masked (docs/PLAN.md 1.4
item 5). The result seeds the M9 build order ("duplicate-heavy functions from `dupes.md`") and
`docs/PLAN.md` 2.4's `src/ovl/common/*.inc.c` split.

## 1. Which bytes are "game code"

No splat split exists yet (M1), so this only needs bytes that are *not* Psy-Q library object code:

- **ROCK_NEO.EXE**: `[t_addr, pc0)` (game objects are linked before crt0 on this toolchain -- the
  same reasoning `tools/exeinfo.py` uses for its own `game_text` range) plus the one game-code range
  already established *inside* the library envelope by `tools/psyq_detect.py`'s per-function gap
  classification (`docs/psyq.md`, "Game code inside the envelope"; recorded as
  `exeinfo.EXPECTED["ROCK_NEO.EXE"]["embedded_game_code"]`). The rest of the envelope, up to the
  confirmed library `.text` end, is Psy-Q object code and is excluded.
- **SLUS_006.03 (LOGO)**: `[t_addr, pc0)` only -- LOGO has no recorded embedded-game-code range.
- **The 44 overlay payloads** (`config/overlays.us.yaml`, `tools/mmlarc.py`): an overlay only links
  against symbols already resident in the built main EXE (`docs/PLAN.md` 2.2, "Linking"), so a
  payload carries no Psy-Q object code of its own -- all of it is game code, once its own leading
  entry-table structure (`docs/memory-map.md`, "Entry table kind") is skipped: a `pointer_table`
  unit's code starts right after its leading in-range-pointer run (reusing
  `tools/inventory.py`'s own detection primitives, `pointer_table_span`); a `header_word_then_code`
  unit's (every SHL unit) code starts at word 1 (`docs/PLAN.md` 2.4: "SHL starts with a `u32 id`,
  with code from 0x800D8804").

## 2. Function boundaries

Built on `tools/psyq_detect.py`'s `find_calls`/`split_functions`, which already implement the
mechanics for the same reason (no splat split yet), plus two passes of our own on top of them to
decide which call targets are trustworthy enough to *split on* (dupes-r1-review.md finding 1: a
plain `j` inside a function is at least as often an ordinary internal control-flow jump -- a loop
back-edge, a switch-style dispatch, a shared local label -- as it is a genuine tail call to a
different function, and treating every one of them as an unconditional cut was splitting shared
epilogues off as their own spurious "functions").

**There is no soundness proof here, and this module no longer claims one** (dupes-r2-review.md
finding 1 disproved r2's "pass 1 never cuts in the wrong place" / "pass-1 pieces are a superset of
the real boundaries" claim: `split_functions` only tracks *direct* control-flow reach, so an
unresolved indirect dispatch -- a `jr`/`jalr` through a register whose target isn't a statically
known constant, i.e. a jump table or computed switch -- can reach a block placed after an earlier
`jr $ra`, and pass 1 cuts that block apart from the function it actually belongs to; a reviewer
fixture reproduces this with a single function that allocates a stack frame, dispatches indirectly to
either of two blocks, returns early from one, and reaches its own shared epilogue from the other --
pass 1 splits it into two pieces, and pass 2 then promotes the internal epilogue address, which is
wrong in exactly the way finding 1 describes: being outside the *piece* pass 1 happened to draw does
not establish that an address is the start of a real, independent function rather than an internal
block or a shared suffix of some other piece). This module's response is not to try to prove
soundness that does not exist, but to **give every piece an evidence class** and keep the ones with
open questions out of anything reported as a settled fact:

- **Pass 1 -- proven entry points only** (`blob_entry_points`): every `jal` target, every resolved
  `jalr`/`jr` computed-call target (`find_calls`'s `"jalr_indirect"`/`"jr_indirect"` kinds -- these
  are only ever emitted for a register jump whose target was just resolved from a constant; an
  *unresolved* register jump is never treated as a call target here, in either direction -- it may be
  a genuine call, a non-returning computed jump, or a purely local dispatch, and this module does not
  guess which), and (for a `pointer_table` overlay) that table's own function-pointer values -- those
  are call targets no `jal` ever names. A plain `j` target is deliberately **not** included here. This
  set is kept **per unit**, not shared globally: `main` and `logo` load at the same vaddr but are
  never resident together, and every `stage` (same for every `shl`) overlay shares its *own* single
  vram window with every other overlay of the same kind, again never resident together -- an address
  that is a real call target only in some other, never-simultaneous unit at the same numeric vaddr
  must not cut *this* unit's functions. `split_functions` cuts each unit's own region at its own
  start, at every one of these proven entry points that lands inside it, and after every `jr $ra`
  (+ delay slot) that no forward branch/`j` of the same run reaches past (see its docstring) -- this
  first pass is deliberately coarse: it can leave several real functions merged into one piece
  wherever the only thing that would have split them is a plain `j`.
- **Pass 2 -- promoting a candidate tail call** (`refine_entry_points_for_tail_calls`): a plain `j`'s
  target is added as an entry point when it falls outside the pass-1 piece that contains the jumping
  instruction. This is a heuristic signal that the target is probably a separate function, **not a
  proof**: an unresolved indirect dispatch elsewhere in that same pass-1 piece can make the piece's own
  extent wrong (see above), and even a target genuinely outside the piece could be a shared suffix of
  some *other* piece rather than its own independent function. Every piece whose start was added this
  way is therefore marked `promoted_only` -- an open question, not a settled boundary -- rather than
  silently trusted. A `j` whose target lands *inside* the same pass-1 piece is left alone (an ordinary
  internal jump, or a real tail call this coarser first pass hasn't yet separated from its caller --
  see "Known weaknesses"). This is one refinement pass, not a fixed point, and it is not iterated to
  one: repeating it against pieces already built on unproven boundaries would compound the same
  mistake rather than correct it (dupes-r2-review.md finding 1: "iterating promotion cannot repair
  these false cuts and could amplify them").
- `split_functions` is then re-run with the pass-2 entry-point set to produce the final pieces.

**Evidence classing** (`build_functions`, `looks_like_tail_only`, `unresolved_indirect_jumps`): every
final piece is `certain` unless at least one of these holds, in which case it is `uncertain` (and
carries which reason(s) applied):
- `promoted_only` -- its start came only from pass 2, per the caveat above.
- `tail_only` -- it only ever *restores* the stack (a positive `addiu $sp,$sp,+N`) and never
  *allocates* one (a negative `addiu $sp,$sp,-N`): the exact signature the r2 review used to
  reproduce the residual false splits (stack-restore-only tails, not whole functions), independent of
  whether the piece's start happened to be proven or promoted.
- `indirect_dispatch` -- it lies inside a pass-1 piece that itself contains an unresolved indirect
  jump anywhere in it (`unresolved_indirect_jumps`): pass 1's own direct-control-flow-only reach
  analysis cannot rule out that piece's boundaries being wrong for the reason demonstrated above, so
  neither can anything derived from it.

Uncertain pieces are still hashed and still counted (`Analysis.uncertain_funcs`), but they are
excluded from every "whole function" grouping table and savings figure and reported in their own,
clearly separate section instead (`docs/dupes.md`, "Uncertain candidates") -- this is deliberately
conservative reconnaissance, not a claim that they are all bogus (some certainly are real functions;
the point is that this module cannot currently tell which).

This is a control-flow heuristic, not a splat split: boundaries are expected to roughly agree with
what splat will eventually produce, not to match it exactly (see "Known weaknesses" below). A real
splat-based analyzer (`spimdisasm`'s own function-boundary pass) was evaluated as an alternative but,
against this toolchain's binaries, badly under-splits (tens of functions where thousands are expected)
for reasons not fully root-caused here -- likely its own forward-branch-reach bookkeeping treating a
`j` to a far-away shared tail as if it were a very large branch offset. The two-pass scheme above is
implemented directly against `psyq_detect`'s already-reviewed primitives instead.

## 3. Normalization (the core)

`mask_function` zeroes exactly the fields a different link/load address (or a different `-G` value)
can change, word by word, and keeps everything else:

- a `j`/`jal` target (26-bit index) is always relocatable -- masked unconditionally.
- a `lui` immediate is masked only when a lo access (`addiu`, a load/store, not `ori`) consumes its
  register: then it is the relocated hi half of a symbol. A `lui` that no such access consumes, or
  that feeds an `ori` (`li`, a plain 32-bit constant), keeps its immediate: it is a numeric constant
  (a bit mask, a fixed RAM address such as a table base) and two copies that differ in it differ.
- an `addiu`/load/store immediate (never an `ori`: a `lui; ori` pair is a plain constant, both halves kept) is masked only when it *consumes* a still-live `lui` result
  in its base register (a genuine hi/lo pair, tracked per register across the function -- see
  below), **or** when its base register is `$gp` (gp-relative: main is `-G8`, overlays are `-G0`, so
  the same source compiled either way never shares one gp value). An immediate that is neither is
  kept as-is (a stack-frame size, a loop bound, an ordinary struct offset). An index added onto the hi register
  (`lui $at,%hi(T); addu $at,$at,$i; lbu %lo(T)($at)`, the compiler's table access) keeps the hi half pending: the lo access is a relocation.
- branch offsets (PC-relative) are always kept.

Hi/lo pairing is tracked with the same join- and delay-slot-clearing soundness rule
`tools/psyq_detect.py`'s `find_calls`/`find_resolved_loads` already use and document (a linear,
single-pass scan cannot tell which predecessor path actually set a register up, so *every* address
any branch/jump can reach, and the instruction right after any transfer's delay slot, drops all
tracked state): a register becomes "pending hi" only from `lui`, and stops being pending as soon as
anything else defines it (including `addiu`/`ori` consuming it -- the address is then resolved, not
itself a further hi).

A second, looser hash (`loose_hash`) is also computed, by reusing `tools/psyq_detect.py`'s own
`word_shape` (it masks every `lui`/memory-op/`addiu`/`ori` immediate unconditionally, not only
paired ones -- i.e. it also treats an *ordinary*, unpaired immediate such as a stack-frame size or a
struct offset as opaque). Two functions that match under `loose_hash` but not under the strict one
are reported separately as "near-duplicates": same instruction sequence, differing only in one or
more such immediate *values* -- most likely the same source with a different local constant, or a
coincidental collision (see "Known weaknesses" for what this does **not** catch).

## 4. Known weaknesses (state plainly, not just in prose)

- **Boundaries are heuristic control flow, not a splat split.** A jump-table entry that happens to
  land inside what is really one function, or a tail call `psyq_detect.find_calls` did not resolve,
  can produce a spurious extra cut; conversely a real function two compilers judged differently for
  inlining could be split identically by chance and look like one match. Every count and address
  below should be read as "approximately", not "exactly", until a real split exists.
- **A tail call nested inside an already-merged pass-1 piece is not recovered.** Section 2's pass 2
  only promotes a plain `j` target to an entry point when it lies outside the *pass-1* piece
  containing the jump: conservative, since if pass 1 already merged several real functions into one
  piece (because nothing but a plain `j` would have separated them), a tail call from deep inside that
  piece to another point still inside it is left unsplit. Only one refinement pass is run, by design
  (see section 2); a small number of merged functions of this kind are expected to remain, not
  silently claimed as resolved.
- **Pass 2's promotion is a heuristic signal, not proof, and evidence classing does not make every
  uncertain piece wrong or every certain one right.** Section 2 explains why "outside the pass-1
  piece" cannot be trusted unconditionally (an unresolved indirect dispatch can make the piece's own
  extent wrong) and how pieces are marked `uncertain` accordingly. That marking is itself a heuristic:
  a `promoted_only`/`tail_only`/`indirect_dispatch` piece could still be a perfectly real, independent
  function, and a piece with none of those marks could in principle still be wrong for a reason this
  module doesn't check for. "Certain" here means "no specific reason found to doubt it", not "proven".
- **Same source, different addressing mode, never hashes equal -- and `loose_hash` does not help.**
  A main-EXE copy of a function that loads a global through `$gp` (`-G8`, one instruction) and an
  overlay copy of the *same source* that loads the same global through `lui`/`%lo` (`-G0`, two
  instructions) differ in instruction *count*, not just in one field's value -- no per-word hash,
  strict or loose, can equate two different-length instruction streams. This is a real, plainly
  unmeasured blind spot, not something `loose_hash` happens to catch: if this pattern is common, it
  would need a sequence-alignment comparison (`tools/psyq_detect.py`'s own `slide_search`/
  `compare_code` do something similar for library objects), which this tool does not attempt.
- **A real hi half can stay unmasked.** A `lui` is masked only once a paired lo access consumes it in
  the same straight-line run (joins and delay slots drop the pending state, as for the lo halves). A
  symbol's hi half whose lo access lies across a join keeps its immediate, so two copies at other
  link addresses may then hash apart. Not measured separately; it can only split a family, never
  merge two different ones.
- **Padding/alignment words** at a region's start or right after a `jr $ra` are their own
  zero-length-adjacent "function" pieces from `split_functions`; these are all-zero and always
  trivial, so they fall out of every table below on their own without special-casing.
"""
import argparse
import collections
import dataclasses
import hashlib
import struct
import sys
from pathlib import Path

import rabbitizer
import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import exeinfo  # noqa: E402
import inventory  # noqa: E402
import psyq_detect  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]

GP_REG = psyq_detect.GP_REG

# A function of this many words or fewer (a bare `jr ra`+delay-slot pair is 2, a trivial getter is
# usually 3-4) recurs constantly by chance and would swamp every table below -- counted, but kept out
# of grouping. See the module docstring's point 4 and docs/PLAN.md 1.4 item 5 ("Trivial functions").
TRIVIAL_MAX_WORDS = 4

MAIN_EXE = "ROCK_NEO.EXE"

# Every memory op whose 16-bit field is a relocatable offset -- the same 14 ops
# `psyq_detect.word_shape`'s numeric `MEMORY_OPCODES` already covers (by opcode number, there);
# named here (by mnemonic, since `mask_function` works from rabbitizer's decoded opcode name) because
# `psyq_detect.MEMORY_OPS` (8 ops: only the aligned, non-COP2 ones) is missing lwl/lwr/swl/swr/
# lwc2/swc2 (dupes-r1-review.md finding 3) -- kept local rather than widening `psyq_detect.MEMORY_OPS`
# itself, which has its own, narrower, already-reviewed scope for its own callers.
MEMORY_OPS = frozenset({
    "lb", "lh", "lwl", "lw", "lbu", "lhu", "lwr",
    "sb", "sh", "swl", "sw", "swr", "lwc2", "swc2",
})



# --- loading the three kinds of region -----------------------------------------------------------


@dataclasses.dataclass
class Blob:
    unit: str        # "main", "logo", or an overlay id (config/overlays.us.yaml, e.g. "st05")
    kind: str        # "main", "logo", "stage", "shl", "support"
    base: int         # vaddr of data[0]
    data: bytes
    code_ranges: list  # [(start, end)] vaddrs of this blob that are game code (see module docstring)
    extra_entries: set = dataclasses.field(default_factory=set)  # this unit's own entry-table
                                                                  # pointer targets, see gather_blobs


def code_bytes(blob: Blob, lo: int, hi: int) -> bytes:
    return blob.data[lo - blob.base : hi - blob.base]


def pointer_table_span(payload: bytes, vram: int, size: int):
    """(start_word, [pointer, ...]) of the leading in-range-pointer run `tools/inventory.py`'s
    `classify_entry_table` detected for this unit (its own `leading_pointer_run` returns only the run
    length, not where it starts or what it points to -- both are needed here: the run's own values
    are call-target seeds, and where it ends is where this unit's own code begins). Reuses
    `inventory`'s exact detection primitives and thresholds so a mismatch here against the config's
    recorded `entry_table` classification is a real discrepancy, not a second, drifting
    implementation of the same rule. None if the run isn't found (should not happen for a unit
    already classified `pointer_table`; treated as a surprise, not a silent fallback -- see
    `gather_blobs`)."""
    n = min(inventory.LEADING_WINDOW_WORDS, len(payload) // 4)
    start = None
    for i in range(min(inventory.MAX_POINTER_TABLE_HEADER_WORDS + 1, n)):
        (word,) = struct.unpack_from("<I", payload, i * 4)
        if inventory._is_in_range_pointer(word, vram, size):
            start = i
            break
    if start is None:
        return None
    pointers = []
    for i in range(start, n):
        (word,) = struct.unpack_from("<I", payload, i * 4)
        if not inventory._is_in_range_pointer(word, vram, size):
            break
        pointers.append(word)
    if len(pointers) < inventory.MIN_POINTER_TABLE_RUN:
        return None
    return start, pointers


def load_exe(version: str, key: str):
    et = psyq_detect.load_exe_text(version, key)
    header = exeinfo.parse_header(et.path.read_bytes())
    return et, header


def gather_blobs(version: str = "us"):
    """Every Blob to hash, plus any surprises worth reporting (a classification that no longer
    reproduces here). `main` and `logo` load at the *same* vaddr but are never resident together
    (LOGO is a separate program `LoadExec`'d away before ROCK_NEO ever runs), and every `stage` (or
    every `shl`) unit shares its own single vram window with every other unit of the same kind for
    the same reason -- only one is ever resident at a time. Each unit's own entry-point seeds
    (`Blob.extra_entries`, here: an overlay's own entry-table pointer targets) are therefore kept
    per-unit, not merged into one shared set: an address that is a real call target only in some
    *other*, never-simultaneously-resident unit at the same numeric vaddr would otherwise cut this
    unit's own functions in the wrong places (see `blob_entry_points`)."""
    blobs, warnings = [], []

    main_et, main_header = load_exe(version, "main")
    main_ranges = [(main_et.t_addr, main_header.pc0)]
    main_ranges += list(exeinfo.EXPECTED[MAIN_EXE].get("embedded_game_code", []))
    blobs.append(Blob("main", "main", main_et.t_addr, main_et.text, main_ranges))

    logo_et, logo_header = load_exe(version, "logo")
    blobs.append(Blob("logo", "logo", logo_et.t_addr, logo_et.text, [(logo_et.t_addr, logo_header.pc0)]))

    overlays_cfg = yaml.safe_load((ROOT / "config" / f"overlays.{version}.yaml").read_text())
    for unit in overlays_cfg["units"]:
        vram, size = int(unit["vram"], 16), unit["size"]
        payload = psyq_detect.overlay_payload_bytes(unit)
        if len(payload) != size:
            warnings.append(f"{unit['id']}: payload is {len(payload)} bytes, config says {size}")
        entry_table = unit["entry_table"]
        extra_entries = set()
        if entry_table == "pointer_table":
            span = pointer_table_span(payload, vram, size)
            if span is None:
                warnings.append(f"{unit['id']}: classified pointer_table in config, but no leading "
                                 "pointer run reproduces now -- treating the whole payload as code")
                code_start = vram
            else:
                start_word, pointers = span
                extra_entries.update(pointers)
                code_start = vram + (start_word + len(pointers)) * 4
        elif entry_table == "header_word_then_code":
            code_start = vram + 4
        else:
            code_start = vram  # "code" or "unknown": no established header to skip
        blobs.append(Blob(unit["id"], unit["kind"], vram, payload, [(code_start, vram + size)],
                           extra_entries))

    return blobs, warnings


def blob_entry_points(blob: Blob) -> tuple:
    """Pass 1 (module docstring, section 2): (`proven_points`, `calls`) for this unit -- its own
    entry-table pointer targets, plus every `jal` target and every resolved computed-call
    (`jalr_indirect`/`jr_indirect`) target from `find_calls`, scoped to its own code (never another
    unit's, even one sharing the same vram window -- see `gather_blobs`). A plain `j` target is
    deliberately withheld here (dupes-r1-review.md finding 1): `calls` (every `Call`, including the
    withheld `j`s) is returned alongside so `refine_entry_points_for_tail_calls` can decide, in pass
    2, which of them are provably tail calls."""
    points = set(blob.extra_entries)
    calls = []
    for lo, hi in blob.code_ranges:
        calls.extend(psyq_detect.find_calls(code_bytes(blob, lo, hi), lo))
    for call in calls:
        if call.kind != "j":
            points.add(call.target)
    return points, calls


def refine_entry_points_for_tail_calls(blob: Blob, proven_points: set, calls: list) -> tuple:
    """Pass 2 (module docstring, section 2): (`refined_points`, `pass1_pieces`). `split_functions` is
    run once, using only the proven (pass 1) entry points, to get this unit's coarse pieces
    (`pass1_pieces`, also returned so `build_functions` can evidence-class the final pieces against
    them); a plain `j`'s target is promoted to an entry point when it falls outside the pass-1 piece
    that contains the jumping instruction. **This is a heuristic signal, not proof** (dupes-r2-
    review.md finding 1: pass 1's own pieces are not guaranteed to be whole functions -- an unresolved
    indirect dispatch can make one too small, in which case "outside the piece" no longer implies
    "outside the real function" either): every address promoted here is reported back to
    `build_functions` as `promoted_only` and never silently trusted. A `j` whose target lands *inside*
    the same pass-1 piece is left alone. This is one refinement pass, not a fixed point -- see the
    module docstring for why it is not iterated."""
    pieces = []
    for lo, hi in blob.code_ranges:
        pieces.extend(psyq_detect.split_functions(code_bytes(blob, lo, hi), lo, proven_points))
    j_calls = [c for c in calls if c.kind == "j"]
    if not j_calls:
        return set(proven_points), pieces
    refined = set(proven_points)
    for call in j_calls:
        piece = next((p for p in pieces if p[0] <= call.caller < p[1]), None)
        if piece is not None and not (piece[0] <= call.target < piece[1]):
            refined.add(call.target)
    return refined, pieces


def unresolved_indirect_jumps(blob: Blob, calls: list) -> set:
    """vaddrs of every `jr` (other than `jr $ra`, always a return) or `jalr` in this unit's code
    whose target `find_calls` could not resolve to a constant -- an indirect dispatch through a
    jump table or computed switch, whose real targets `split_functions`' direct-control-flow-only
    reach analysis cannot see (dupes-r2-review.md finding 1). Deliberately over-inclusive rather than
    trying to guess whether a given unresolved jump is a non-returning dispatch or an ordinary
    computed call that returns normally -- either way, this module cannot rule out the boundary risk
    the review describes, so both are treated as taint sources."""
    resolved = {c.caller for c in calls if c.kind in ("jr_indirect", "jalr_indirect")}
    hits = set()
    for lo, hi in blob.code_ranges:
        for vaddr, instr in exeinfo.decode_words(code_bytes(blob, lo, hi), lo):
            if not instr.isValid() or vaddr in resolved:
                continue
            op = instr.getOpcodeName()
            if op == "jalr" or (op == "jr" and psyq_detect._reg(instr, "rs") != psyq_detect.RA_REG):
                hits.add(vaddr)
    return hits


SP_REG = rabbitizer.RegGprO32.sp.value


def looks_like_tail_only(entries: list) -> bool:
    """True when this piece only ever *restores* the stack (a positive `addiu $sp,$sp,+N`) and never
    *allocates* one (a negative `addiu $sp,$sp,-N`) -- the signature the r2 review used to reproduce
    the residual false splits: a shared stack-restoring epilogue tail masquerading as a whole
    function, regardless of whether its start happened to be a proven or a promoted entry point
    (dupes-r2-review.md finding 1)."""
    neg_alloc = pos_dealloc = False
    for _, instr, _ in entries:
        if not instr.isValid() or instr.getOpcodeName() != "addiu":
            continue
        if psyq_detect._reg(instr, "rs") == SP_REG and psyq_detect._reg(instr, "rt") == SP_REG:
            imm = instr.getProcessedImmediate()
            if imm < 0:
                neg_alloc = True
            elif imm > 0:
                pos_dealloc = True
    return pos_dealloc and not neg_alloc


# --- normalization --------------------------------------------------------------------------------


def decode_function(code: bytes, base_vaddr: int) -> list:
    """[(vaddr, rabbitizer.Instruction, raw_word), ...] for one function's bytes, in order."""
    n = len(code) // 4
    raw = struct.unpack(f"<{n}I", code[: n * 4]) if n else ()
    return [(base_vaddr + i * 4, rabbitizer.Instruction(raw[i], vram=base_vaddr + i * 4), raw[i])
            for i in range(n)]


def written_gprs(instr) -> set:
    """GPR register numbers this instruction actually *writes*, per rabbitizer's own
    operand-definition metadata (`modifiesRs`/`modifiesRt`/`modifiesRd`) rather than an opcode
    exclusion list (dupes-r2-review.md finding 2: an exclusion list keyed on "store, branch, or
    lwc2/swc2" still wrongly wrote `rt` for an ordinary R-type arithmetic op such as
    `add $rd, $rs, $rt`, where `rt` is a *second source operand*, not a destination). rabbitizer
    already reports the correct register file too: `lwc2`/`swc2`'s `rt` (a COP2 register) and
    `mtc2`'s `rt` (a GPR being *read* to fill a COP2 register) both report `modifiesRt() == False`,
    while `mfc2`'s `rt` (a GPR being *written* from a COP2 register) reports `modifiesRt() == True`
    -- no separate register-file bookkeeping is needed here."""
    written = set()
    for attr, modifies in (("rs", instr.modifiesRs), ("rt", instr.modifiesRt), ("rd", instr.modifiesRd)):
        if modifies():
            r = psyq_detect._reg(instr, attr)
            if r is not None:
                written.add(r)
    return written


def _index_add_keeps_hi(instr, pending_hi: dict) -> bool:
    """`addu rd, rs, rt` where rd is a pending `lui` register and exactly one source is rd itself: an index added onto the hi half (the
    compiler's table access `lui $at,%hi(T); addu $at,$at,$i; lbu $v,%lo(T)($at)`). The register then still carries the relocated hi
    half, so a lo access off it stays a relocation (a different link address changes it), not an ordinary offset."""
    rd = psyq_detect._reg(instr, "rd")
    rs = psyq_detect._reg(instr, "rs")
    rt = psyq_detect._reg(instr, "rt")
    if rd is None or rd not in pending_hi:
        return False
    return (rs == rd) != (rt == rd)


def mask_function(entries: list) -> list:
    """The masked (normalized) word list for one function's `decode_function` entries -- see the
    module docstring's "Normalization" section for what is masked and why."""
    joins = psyq_detect._direct_transfer_targets([(v, i) for v, i, _ in entries])
    masked = [w for _, _, w in entries]
    pending_hi = {}  # reg -> index of the `lui` whose result the register holds, not yet consumed by a paired lo access
    relocated = set()  # indices of the `lui`s that a lo access consumed: their immediate is a relocated hi half
    pending_clear = False
    for idx, (vaddr, instr, word) in enumerate(entries):
        if vaddr in joins:
            pending_hi.clear()
        if not instr.isValid():
            if pending_clear:
                pending_hi.clear()
                pending_clear = False
            continue
        op = instr.getOpcodeName()
        rs = psyq_detect._reg(instr, "rs")
        is_lo_use = op in ("addiu", "ori") or op in MEMORY_OPS

        if op in ("j", "jal"):
            masked[idx] = word & 0xFC000000
        elif rs == GP_REG and (op == "addiu" or op in MEMORY_OPS):
            masked[idx] = word & 0xFFFF0000
        elif is_lo_use and rs is not None and rs in pending_hi and op != "ori":
            # `lui; ori` builds a plain 32-bit constant (`li`), never a symbol: both halves stay ordinary immediates
            masked[idx] = word & 0xFFFF0000
            relocated.add(pending_hi[rs])

        if op == "lui":
            rt = psyq_detect._reg(instr, "rt")
            if rt is not None:
                pending_hi[rt] = idx
        elif op in ("addu", "add") and _index_add_keeps_hi(instr, pending_hi):
            pass  # `lui $at,hi; addu $at,$at,$idx; lbu lo($at)`: the hi half is still pending, the lo access below it is a relocation
        else:
            for reg in written_gprs(instr):
                pending_hi.pop(reg, None)

        if pending_clear:
            pending_hi.clear()
            pending_clear = False
        if instr.hasDelaySlot():
            pending_clear = True
    for idx in relocated:
        masked[idx] = entries[idx][2] & 0xFFFF0000
    return masked


def hash_words(words: list) -> str:
    if not words:
        return hashlib.sha256(b"").hexdigest()
    return hashlib.sha256(struct.pack(f"<{len(words)}I", *words)).hexdigest()


# --- functions, grouping ---------------------------------------------------------------------------


@dataclasses.dataclass
class Func:
    unit: str
    kind: str
    start: int
    end: int
    exact_hash: str
    loose_hash: str
    uncertain_reasons: frozenset = frozenset()  # see the module docstring, "Evidence classing"

    @property
    def size(self) -> int:
        return self.end - self.start

    @property
    def words(self) -> int:
        return self.size // 4

    @property
    def trivial(self) -> bool:
        return self.words <= TRIVIAL_MAX_WORDS

    @property
    def certain(self) -> bool:
        return not self.uncertain_reasons


def build_functions(blobs: list) -> list:
    funcs = []
    for blob in blobs:
        proven_points, calls = blob_entry_points(blob)
        entry_points, pass1_pieces = refine_entry_points_for_tail_calls(blob, proven_points, calls)
        promoted_only = entry_points - proven_points
        unresolved = unresolved_indirect_jumps(blob, calls)
        tainted_pass1 = {p for p in pass1_pieces if any(p[0] <= v < p[1] for v in unresolved)}

        for lo, hi in blob.code_ranges:
            code = code_bytes(blob, lo, hi)
            for start, end in psyq_detect.split_functions(code, lo, entry_points):
                entries = decode_function(code_bytes(blob, start, end), start)
                masked = mask_function(entries)
                loose = [psyq_detect.word_shape(w) for _, _, w in entries]

                reasons = set()
                if start in promoted_only:
                    reasons.add("promoted_only")
                if looks_like_tail_only(entries):
                    reasons.add("tail_only")
                pass1_piece = next((p for p in pass1_pieces if p[0] <= start < p[1]), None)
                if pass1_piece in tainted_pass1:
                    reasons.add("indirect_dispatch")

                funcs.append(Func(blob.unit, blob.kind, start, end,
                                   hash_words(masked), hash_words(loose), frozenset(reasons)))
    return funcs


def group_by(funcs: list, attr: str) -> dict:
    """{hash: [Func, ...]} for every non-trivial function, groups of size >= 2 only."""
    groups = collections.defaultdict(list)
    for f in funcs:
        if not f.trivial:
            groups[getattr(f, attr)].append(f)
    return {h: members for h, members in groups.items() if len(members) >= 2}


@dataclasses.dataclass
class WithinUnitGroup:
    """One (exact_hash, unit) pair with >= 2 non-trivial members inside that single unit --
    independent of whether that same hash *also* has members in other units (dupes-r1-review.md
    finding 4): the two questions ("does this repeat inside this unit" and "does this also appear in
    other units") are answered separately, not as a single either/or partition, so a hash with 2
    copies in unit A and 1 in unit B still reports A's repeat here."""
    exact_hash: str
    unit: str
    members: list
    overlaps_cross_unit: bool  # this hash is *also* an an entry of Analysis.exact_groups -- its bytes
                                # are already counted in that group's savings, not additionally here
                                # (see within_unit_bytes_saved)


@dataclasses.dataclass
class Analysis:
    funcs: list
    exact_groups: dict          # hash -> [Func]; certain-only, spans >= 2 units
    within_unit_groups: list    # [WithinUnitGroup, ...]; certain-only, one per (hash, unit) repeated
                                 # >=2x in that unit
    near_dup_groups: list       # [(loose_hash, [Func], {exact_hash: [Func]})]; certain-only, cross-unit
    pair_counts: "collections.Counter"  # (unit, unit) -> shared cross-unit group count (certain-only)
    per_unit: dict              # unit -> {"kind":.., "total":N, "trivial":N, nontrivial":N} (all pieces)
    uncertain_funcs: list        # every non-trivial Func with uncertain_reasons -- excluded from every
                                 # table above (module docstring, "Evidence classing")
    uncertain_groups: dict       # hash -> [Func]; candidate duplicates among uncertain-only pieces,
                                 # reconnaissance only, never a savings claim
    uncertain_reason_counts: "collections.Counter"  # reason -> how many uncertain pieces carry it
    uncertain_per_unit: "collections.Counter"        # unit -> how many uncertain pieces


def within_unit_subgroups(funcs: list) -> dict:
    """{(exact_hash, unit): [Func, ...]} for every hash+unit combination with >= 2 non-trivial
    members in that one unit -- computed independently of cross-unit grouping (see
    `WithinUnitGroup`)."""
    groups = collections.defaultdict(list)
    for f in funcs:
        if not f.trivial:
            groups[(f.exact_hash, f.unit)].append(f)
    return {k: v for k, v in groups.items() if len(v) >= 2}


def analyze(funcs: list) -> Analysis:
    """Every "whole function" table/figure below (`exact_groups`, `within_unit_groups`,
    `near_dup_groups`, `pair_counts`) is built from `certain` pieces only -- an `uncertain` piece
    (module docstring, "Evidence classing") is excluded from all of them, regardless of how it
    hashes, and reported only in its own, separately labelled `uncertain_*` fields instead
    (dupes-r2-review.md finding 1)."""
    certain = [f for f in funcs if f.certain]
    uncertain = [f for f in funcs if not f.certain]

    exact_all = group_by(certain, "exact_hash")
    exact_groups = {h: members for h, members in exact_all.items()
                    if len({f.unit for f in members}) >= 2}

    within_unit_groups = [
        WithinUnitGroup(h, u, members, overlaps_cross_unit=(h in exact_groups))
        for (h, u), members in within_unit_subgroups(certain).items()
    ]

    loose_all = group_by(certain, "loose_hash")
    near_dup_groups = []
    for h, members in loose_all.items():
        if len({f.unit for f in members}) < 2:
            continue
        by_exact = collections.defaultdict(list)
        for f in members:
            by_exact[f.exact_hash].append(f)
        if len(by_exact) > 1:
            near_dup_groups.append((h, members, dict(by_exact)))

    pair_counts = collections.Counter()
    for members in exact_groups.values():
        units = sorted({f.unit for f in members})
        for i in range(len(units)):
            for j in range(i + 1, len(units)):
                pair_counts[(units[i], units[j])] += 1

    per_unit = {}
    for f in funcs:  # per-unit totals count every piece, certain or not -- they are all real code
        e = per_unit.setdefault(f.unit, {"kind": f.kind, "total": 0, "trivial": 0, "nontrivial": 0})
        e["total"] += 1
        e["trivial" if f.trivial else "nontrivial"] += 1

    # Candidate duplicates among uncertain-only pieces -- reconnaissance, never a savings claim (an
    # uncertain piece's own boundaries may be wrong, so two matching uncertain pieces are not
    # necessarily two copies of the same whole function).
    uncertain_groups = group_by(uncertain, "exact_hash")
    uncertain_reason_counts = collections.Counter()
    uncertain_per_unit = collections.Counter()
    for f in uncertain:
        uncertain_reason_counts.update(f.uncertain_reasons)
        uncertain_per_unit[f.unit] += 1

    return Analysis(funcs, exact_groups, within_unit_groups, near_dup_groups, pair_counts, per_unit,
                     uncertain, uncertain_groups, uncertain_reason_counts, uncertain_per_unit)


def bytes_saved(groups: dict) -> int:
    return sum((len(members) - 1) * members[0].size for members in groups.values())


def within_unit_bytes_saved(groups: list) -> int:
    """Savings from within-unit-only repeats -- excludes any group whose hash also overlaps a
    cross-unit group, since that group's savings (all its copies, in every unit) are already counted
    by `bytes_saved(an.exact_groups)` (dupes-r1-review.md finding 4: these two totals must not be
    added together)."""
    return sum((len(g.members) - 1) * g.members[0].size for g in groups if not g.overlaps_cross_unit)


# --- rendering --------------------------------------------------------------------------------


def _group_rows(groups: dict, limit: int = None):
    """Rows sorted by (member count, total bytes) descending, most severe first."""
    rows = sorted(groups.items(), key=lambda kv: (-len(kv[1]), -kv[1][0].size))
    return rows if limit is None else rows[:limit]


def _within_unit_rows(groups: list, limit: int = None):
    """`WithinUnitGroup`s sorted by (member count, total bytes) descending, most severe first."""
    rows = sorted(groups, key=lambda g: (-len(g.members), -g.members[0].size))
    return rows if limit is None else rows[:limit]


def _addr_list(members: list, limit: int = 6) -> str:
    shown = [f"{f.unit}:`{f.start:#010x}`" for f in members[:limit]]
    more = f", +{len(members) - limit} more" if len(members) > limit else ""
    return ", ".join(shown) + more


def render_summary(an: Analysis) -> str:
    lines = [f"functions found: {len(an.funcs)}"]
    trivial = sum(1 for f in an.funcs if f.trivial)
    lines.append(f"  trivial (<= {TRIVIAL_MAX_WORDS} words): {trivial}")
    lines.append(f"  non-trivial: {len(an.funcs) - trivial}")
    lines.append(f"  of which uncertain (excluded below, see uncertain candidates): {len(an.uncertain_funcs)}")
    lines.append(f"cross-unit exact-match groups (certain only): {len(an.exact_groups)}"
                 f" ({sum(len(m) for m in an.exact_groups.values())} functions,"
                 f" {bytes_saved(an.exact_groups)} bytes saved if decompiled once each)")
    within_overlap = sum(1 for g in an.within_unit_groups if g.overlaps_cross_unit)
    lines.append(f"within-unit repeat groups (certain only): {len(an.within_unit_groups)}"
                 f" ({sum(len(g.members) for g in an.within_unit_groups)} functions;"
                 f" {within_overlap} also counted in a cross-unit group above,"
                 f" {within_unit_bytes_saved(an.within_unit_groups)} additional bytes saved from the rest)")
    lines.append(f"loose-only near-duplicate groups (certain only, differ only under strict hashing): "
                 f"{len(an.near_dup_groups)}")
    lines.append(f"uncertain candidate duplicate groups (not counted above): {len(an.uncertain_groups)}"
                 f" ({sum(len(m) for m in an.uncertain_groups.values())} pieces)")
    return "\n".join(lines)


UNCERTAIN_REASON_LABELS = {
    "promoted_only": "its start address was only inferred from an internal jump elsewhere, "
                      "never from a direct call or a known table entry",
    "tail_only": "it only ever gives stack space back and never claims any -- the shape of a "
                 "shared cleanup tail, not a whole function with its own setup",
    "indirect_dispatch": "it sits in a stretch of code that also contains a computed jump whose "
                          "destination could not be resolved, so this stretch's boundaries "
                          "cannot be fully trusted",
}


def render_markdown(an: Analysis, warnings: list) -> str:
    out = []
    out.append("# Function duplicates (US)\n")
    out.append("Generated by `tools/dupes.py --md`. Per `docs/legal.md`, this file holds only "
                "addresses, sizes, counts and unit ids -- no asm, mnemonics, hex bytes or "
                "per-function hashes. Function boundaries are a control-flow heuristic, not a "
                "splat split (none exists yet, M1). **This is not a sound split**: some pieces "
                "below are marked uncertain and kept out of every whole-function count and byte "
                "figure, but even a piece with no such mark is not *proven* correct -- see "
                "\"Uncertain candidates\" below for what is and isn't checked, and "
                "`tools/dupes.py`'s module docstring for the full method.\n")

    if warnings:
        out.append("### Surprises\n")
        for w in warnings:
            out.append(f"- {w}")
        out.append("")

    out.append("## Per-unit function counts\n")
    out.append("| Unit | Kind | Total | Non-trivial | Trivial (<= "
                f"{TRIVIAL_MAX_WORDS} words) |")
    out.append("|---|---|---|---|---|")
    kind_totals = collections.Counter()
    kind_nontrivial = collections.Counter()
    for unit in sorted(an.per_unit, key=lambda u: (an.per_unit[u]["kind"], u)):
        e = an.per_unit[unit]
        out.append(f"| {unit} | {e['kind']} | {e['total']} | {e['nontrivial']} | {e['trivial']} |")
        kind_totals[e["kind"]] += e["total"]
        kind_nontrivial[e["kind"]] += e["nontrivial"]
    out.append("")

    out.append("### Sanity check against docs/PLAN.md's estimate\n")
    out.append("PLAN.md 1.4 item 5 estimates roughly 1,100 main / 30 LOGO / 7,500 overlay "
                "functions. Found here (total, non-trivial in parens):\n")
    out.append("| Unit(s) | Estimate | Found |")
    out.append("|---|---|---|")
    out.append(f"| main | ~1,100 | {kind_totals['main']} ({kind_nontrivial['main']}) |")
    out.append(f"| logo | ~30 | {kind_totals['logo']} ({kind_nontrivial['logo']}) |")
    overlay_total = kind_totals["stage"] + kind_totals["shl"] + kind_totals["support"]
    overlay_nontrivial = kind_nontrivial["stage"] + kind_nontrivial["shl"] + kind_nontrivial["support"]
    out.append(f"| stage+shl+support (overlays) | ~7,500 | {overlay_total} ({overlay_nontrivial}) |")
    out.append("")

    out.append("## Summary\n")
    trivial = sum(1 for f in an.funcs if f.trivial)
    out.append(f"- {len(an.funcs)} functions found ({trivial} trivial, "
                f"<= {TRIVIAL_MAX_WORDS} words -- a short return/getter shape; counted, excluded "
                f"from every grouping below), of which **{len(an.uncertain_funcs)} are uncertain** "
                "(see \"Uncertain candidates\" below) and excluded from every whole-function count "
                "and byte figure in this file, not only the trivial ones.")
    out.append(f"- **{len(an.exact_groups)} cross-unit exact-match groups**, "
                f"{sum(len(m) for m in an.exact_groups.values())} functions, "
                f"an estimated **{bytes_saved(an.exact_groups)} bytes** saved if each group is "
                "decompiled once into `src/ovl/common/*.inc.c` (docs/PLAN.md 2.4) instead of once "
                "per copy.")
    within_overlap = sum(1 for g in an.within_unit_groups if g.overlaps_cross_unit)
    within_only = len(an.within_unit_groups) - within_overlap
    out.append(f"- {len(an.within_unit_groups)} within-unit repeat groups (the same function "
                f"appearing more than once in one unit), "
                f"{sum(len(g.members) for g in an.within_unit_groups)} functions: {within_overlap} of "
                "these groups are *also* one of the cross-unit groups above (their bytes are already "
                f"counted there, not again here) and {within_only} are within-unit only, an additional "
                f"**{within_unit_bytes_saved(an.within_unit_groups)} bytes** saved.")
    out.append(f"- {len(an.near_dup_groups)} loose-only near-duplicate groups: same instruction "
                "sequence, differing only in one or more ordinary (unpaired) immediate values -- "
                "the module docstring's `loose_hash` masks those unconditionally, the strict hash "
                "does not. Most likely the same source with a different local constant, or a "
                "coincidence; **not** the global-pointer-versus-absolute-addressing case (module "
                "docstring, \"Known weaknesses\" -- that changes instruction count, which no "
                "per-word hash catches).")
    out.append("")

    def render_group_table(rows, title, note):
        out.append(f"## {title}\n")
        out.append(note + "\n")
        out.append("| Rank | Members | Units | Size (bytes) | Bytes saved | Addresses |")
        out.append("|---|---|---|---|---|---|")
        for rank, (_h, members) in enumerate(rows, 1):
            units = sorted({f.unit for f in members})
            saved = (len(members) - 1) * members[0].size
            out.append(f"| {rank} | {len(members)} | {len(units)} | {members[0].size} | {saved} |"
                        f" {_addr_list(members)} |")
        out.append("")

    exact_rows = _group_rows(an.exact_groups, limit=40)
    render_group_table(
        exact_rows,
        "Largest / most-widespread cross-unit groups",
        "Most severe first (member count, then size). "
        + ("Full listing." if len(an.exact_groups) <= 40 else
           f"Top 40 of {len(an.exact_groups)}; rerun with `--list` for the rest (stdout only, not committed)."))

    within_rows = _within_unit_rows(an.within_unit_groups, limit=20)
    out.append("## Within-unit repeats\n")
    out.append("Same function more than once inside one unit's own code -- not the cross-overlay "
                "case docs/PLAN.md 2.4 targets, but still worth a look. \"Also cross-unit\" marks a "
                "group whose bytes are already counted in the cross-unit table above, not again "
                "here (see the Summary). "
                + ("Full listing." if len(an.within_unit_groups) <= 20 else
                   f"Top 20 of {len(an.within_unit_groups)}; rerun with `--list` for the rest.") + "\n")
    out.append("| Rank | Unit | Members | Size (bytes) | Also cross-unit | Addresses |")
    out.append("|---|---|---|---|---|---|")
    for rank, g in enumerate(within_rows, 1):
        out.append(f"| {rank} | {g.unit} | {len(g.members)} | {g.members[0].size} | "
                    f"{'yes' if g.overlaps_cross_unit else 'no'} | {_addr_list(g.members)} |")
    out.append("")

    out.append("## Uncertain candidates\n")
    out.append("Pieces excluded from every table above because this tool found a specific, concrete "
                "reason to doubt their boundaries -- **not** a claim that they are all bogus. Some "
                "are certainly real, independent functions; this tool cannot currently tell which, "
                "so none of them are counted as a proven whole-function match or a savings figure. "
                "A piece can carry more than one reason. This is honest reconnaissance, not a "
                "resolved result: a real splat split will settle these.\n")
    out.append(f"- **{len(an.uncertain_funcs)} uncertain pieces** in total "
                f"({len(an.uncertain_groups)} candidate duplicate groups among them, "
                f"{sum(len(m) for m in an.uncertain_groups.values())} pieces -- reconnaissance only, "
                "never a savings claim, since an uncertain piece's own extent may itself be wrong).\n")
    out.append("| Reason | Pieces | What it means |")
    out.append("|---|---|---|")
    for reason, label in UNCERTAIN_REASON_LABELS.items():
        out.append(f"| {reason} | {an.uncertain_reason_counts.get(reason, 0)} | {label} |")
    out.append("")

    out.append("By unit (top 15):\n")
    out.append("| Unit | Uncertain pieces |")
    out.append("|---|---|")
    for unit, count in an.uncertain_per_unit.most_common(15):
        out.append(f"| {unit} | {count} |")
    out.append("")

    uncertain_rows = _group_rows(an.uncertain_groups, limit=20)
    out.append("Largest candidate duplicate groups among uncertain pieces (unverified -- see "
                "above; " +
                ("full listing." if len(an.uncertain_groups) <= 20 else
                 f"top 20 of {len(an.uncertain_groups)}; rerun with `--list` for the rest.") + ")\n")
    out.append("| Rank | Members | Units | Size (bytes) | Addresses |")
    out.append("|---|---|---|---|---|")
    for rank, (_h, members) in enumerate(uncertain_rows, 1):
        units = sorted({f.unit for f in members})
        out.append(f"| {rank} | {len(members)} | {len(units)} | {members[0].size} |"
                    f" {_addr_list(members)} |")
    out.append("")

    out.append("## Units sharing the most code\n")
    out.append("Pairs of units co-appearing in the most cross-unit exact-match groups.\n")
    out.append("| Units | Shared groups |")
    out.append("|---|---|")
    for (a, b), count in an.pair_counts.most_common(20):
        out.append(f"| {a} / {b} | {count} |")
    out.append("")

    return "\n".join(out) + "\n"


def print_full_listing(an: Analysis):
    print("--- cross-unit exact-match groups (certain only) ---")
    for rank, (_h, members) in enumerate(_group_rows(an.exact_groups), 1):
        units = sorted({f.unit for f in members})
        print(f"{rank}. {len(members)} members, {len(units)} units, {members[0].size} bytes: "
              f"{_addr_list(members, limit=len(members))}")
    print("--- within-unit repeat groups (certain only) ---")
    for rank, g in enumerate(_within_unit_rows(an.within_unit_groups), 1):
        print(f"{rank}. {g.unit}: {len(g.members)} members, {g.members[0].size} bytes, "
              f"also-cross-unit={g.overlaps_cross_unit}: "
              f"{_addr_list(g.members, limit=len(g.members))}")
    print("--- uncertain candidate duplicate groups (unverified) ---")
    for rank, (_h, members) in enumerate(_group_rows(an.uncertain_groups), 1):
        units = sorted({f.unit for f in members})
        print(f"{rank}. {len(members)} members, {len(units)} units, {members[0].size} bytes: "
              f"{_addr_list(members, limit=len(members))}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    ap.add_argument("--md", action="store_true", help="write docs/dupes.md")
    ap.add_argument("--list", action="store_true", help="print the full group listing to stdout")
    args = ap.parse_args()

    blobs, warnings = gather_blobs(args.version)
    funcs = build_functions(blobs)
    an = analyze(funcs)

    if args.md:
        out_path = ROOT / "docs" / "dupes.md"
        out_path.write_text(render_markdown(an, warnings))
        print(f"wrote {out_path.relative_to(ROOT)}")
    else:
        print(render_summary(an))
        for w in warnings:
            print(f"warning: {w}", file=sys.stderr)

    if args.list:
        print_full_listing(an)

    return 0


if __name__ == "__main__":
    sys.exit(main())

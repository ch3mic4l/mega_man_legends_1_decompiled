#!/usr/bin/env python3
"""Re-derive the boot and load flow facts cited in docs/boot-flow.md (docs/PLAN.md 1.4 item 6):
LOGO's handoff to ROCK_NEO, both EXEs' shared crt0 (BSS clear / gp / stack / `InitHeap` / `main`),
the file-table (`0x80082cd0`) reader, the archive chunk-type dispatch table, and the resident EXE's
overlay-entry call sites.

This is static analysis only: no PCSX-Redux trace (that is docs/stages.md, a separate, later task).
Built entirely on tools/exeinfo.py's PS-X EXE parsing, tools/psyq_detect.py's call/xref finders
(`find_calls`, `find_resolved_loads`) and tools/dupes.py's function-boundary segmentation
(`Blob`/`build_functions`) -- nothing here re-implements instruction decoding or duplicates that
boundary-finding logic. Per docs/legal.md, everything this prints or writes is addresses, sizes,
counts and prose -- no asm listings, mnemonic dumps or game bytes.

Usage:
  bootflow.py --check       re-derive every fact docs/boot-flow.md cites (via its own
                             <!-- bootflow:begin/end NAME --> blocks) and diff against it
  bootflow.py --md          rewrite docs/boot-flow.md's generated blocks in place
  bootflow.py --files       print the full file-table <-> disc.xml join (248 entries)
  bootflow.py --json        print every derived fact as JSON
  bootflow.py               human-readable summary

Doc-checking design: docs/boot-flow.md embeds each checkable fact inside a
`<!-- bootflow:begin NAME -->` / `<!-- bootflow:end NAME -->` pair. `--check`
reads the doc, extracts each block's committed text, and diffs it against freshly rendering the same
block from `gather_facts()` -- so deleting or hand-editing a block, or the doc itself going stale
relative to the binary, is a real, detected failure. `--md` performs the inverse: it rewrites each
block's body in place (leaving the surrounding prose untouched) and is how a real drift gets fixed.
"""
import argparse
import collections
import dataclasses
import json
import re
import struct
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import dupes  # noqa: E402
import exeinfo  # noqa: E402
import psyq_detect  # noqa: E402

LOGO_PATH = ROOT / "extract" / "us" / "disc" / "SLUS_006.03"
ROCKNEO_PATH = ROOT / "extract" / "us" / "disc" / "ROCK_NEO.EXE"
OVERLAYS_PATH = ROOT / "config" / "overlays.us.yaml"
LOGO_SYMS_PATH = ROOT / "config" / "symbols.us.logo.psyq.txt"
MAIN_SYMS_PATH = ROOT / "config" / "symbols.us.main.psyq.txt"
LOGO_REQUIRED_SYMBOLS = ("LoadExec",)
MAIN_REQUIRED_SYMBOLS = ("FlushCache", "OpenTh", "CdIntToPos")
DISC_XML_PATH = ROOT / "extract" / "us" / "disc.xml"
DISC_CONFIG_PATH = ROOT / "config" / "disc.us.yaml"
DOC_PATH = ROOT / "docs" / "boot-flow.md"

FILE_TABLE_ADDR = 0x80082CD0  # CLAUDE.md "Key facts": 248 x {lba, size, first4}, 12 bytes/entry
ARCHIVE_DISPATCH_TABLE_ADDR = 0x80010284  # docs/formats/archive.md: 11-entry chunk-type jump table
ROCKNEO_MAIN_ADDR = 0x80011C90  # crt0's `jal main` target -- not in any psyq symbol file (game code)
OVERLAY_RANGES = {
    "stage": (0x80100000, 0x80140000),
    "shl": (0x800D8800, 0x800D9800),
    "support": (0x801D8000, 0x801DC800),
}
LIBRARY_ENVELOPE = (0x80067FF8, 0x800806C8)  # docs/psyq.md's confirmed PsyQ .text envelope, ROCK_NEO
LOADER_REGION = (0x8001B800, 0x8001D900)  # the archive chunk-reader function and its shared tail

REG_A0, REG_A1, REG_A2, REG_A3 = 4, 5, 6, 7
REG_S2 = 18


def _reg(instr, attr):
    try:
        r = getattr(instr, attr)
    except RuntimeError:
        return None
    return r.value if r is not None else None


def _h(v) -> str:
    """Renders an int as hex, or `-` for a fact that could not be resolved -- used by every
    FACT_RENDERERS entry so a missing value shows up as an explicit `-` in the doc, not a Python
    `None` or a silently-omitted line."""
    return "-" if v is None else hex(v)


def load_symbols(path: Path) -> dict:
    """Every `NAME = 0xADDR;` line in a `config/symbols.us.*.psyq.txt` file, keyed by name -- lets
    callers reference a Psy-Q library function (`StopPAD`, `LoadExec`, `CdIntToPos`, ...) by its
    attested name instead of a hand-copied hex constant, so a resignature run that moves one of
    these addresses is picked up automatically rather than silently going stale here."""
    syms = {}
    pattern = re.compile(r"^(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;")
    for line in path.read_text().splitlines():
        m = pattern.match(line.strip())
        if m:
            syms[m.group(1)] = int(m.group(2), 16)
    return syms


def require_symbol(syms: dict, name: str, where: str) -> int:
    if name not in syms:
        raise RuntimeError(f"{where}: missing required symbol {name!r}")
    return syms[name]


def read_word(header: exeinfo.PsxExeHeader, data: bytes, vaddr: int) -> int | None:
    """The raw 32-bit word the EXE image itself puts at `vaddr` -- None if `vaddr` isn't inside the
    loaded file image (e.g. it falls in the zero-initialized BSS the file image doesn't cover)."""
    off = exeinfo.file_offset(header, vaddr)
    if off is None or off + 4 > len(data):
        return None
    (word,) = struct.unpack_from("<I", data, off)
    return word


def read_pointer_table(header: exeinfo.PsxExeHeader, data: bytes, vaddr: int, count: int) -> list[int]:
    """`count` consecutive words starting at `vaddr`, in file order -- a plain table read, reused
    for the archive chunk-type dispatch table (and any other same-shaped table)."""
    words = []
    for i in range(count):
        w = read_word(header, data, vaddr + i * 4)
        if w is None:
            break
        words.append(w)
    return words


@dataclasses.dataclass
class AbsRef:
    site_vaddr: int  # address of the instruction that completes the reference
    resolved_addr: int
    op: str  # the opcode that completed it: a load/store mnemonic, "addiu" or "ori"


def find_absolute_refs(words: list, hi: int, window: int = 10) -> list[AbsRef]:
    """Every place code forms an absolute address whose upper 16 bits are `hi` via `lui $r,hi`
    followed (within `window` instructions) by the first load/store/`addiu`/`ori` that uses that
    same register as its base/source -- the common "lui, then use the same reg as a memory base"
    idiom this toolchain emits for a fixed absolute address (as opposed to gp-relative or stack-
    relative addressing). Deliberately simple (one lui per site, first use only, no join/delay-slot
    handling like psyq_detect.find_calls): this is for locating a handful of known-shape table/
    global references in a short, human-picked window, not a general dataflow pass over a whole
    function. `words` is a `(vaddr, rabbitizer.Instruction)` sequence, e.g. from
    `exeinfo.decode_words`."""
    words = list(words)
    hits = []
    for i, (v, instr) in enumerate(words):
        if not (instr.isValid() and instr.getOpcodeName() == "lui" and instr.getImmediate() == hi):
            continue
        rt = _reg(instr, "rt")
        for vv, instr2 in words[i + 1 : i + 1 + window]:
            if not instr2.isValid():
                continue
            if _reg(instr2, "rs") != rt:
                continue
            op = instr2.getOpcodeName()
            if instr2.doesLoad() or instr2.doesStore():
                addr = ((hi << 16) + instr2.getProcessedImmediate()) & 0xFFFFFFFF
                hits.append(AbsRef(v, addr, op))
                break
            if op in ("addiu", "ori"):
                imm = instr2.getProcessedImmediate() if op == "addiu" else instr2.getImmediate()
                addr = ((hi << 16) + imm if op == "addiu" else (hi << 16) | imm) & 0xFFFFFFFF
                hits.append(AbsRef(v, addr, op))
                break
    return hits


_RTYPE_ALU_OPS = frozenset({"addu", "add", "or", "subu", "sub", "and", "xor", "nor",
                             "sll", "srl", "sra", "sllv", "srlv", "srav"})
_ITYPE_DEST_RT_OPS = frozenset({"addiu", "ori", "andi", "addi", "xori", "slti", "sltiu",
                                 "lw", "lb", "lbu", "lh", "lhu", "lwl", "lwr", "lui"})


def _writes_reg(instr, reg: int) -> bool:
    """Whether `instr` writes `reg` -- R-type ALU ops write `rd`, the I-type ops that can plausibly
    set up a call argument write `rt` (stores and branches read `rt`, they never write it, and are
    deliberately excluded so they are never mistaken for a definition)."""
    op = instr.getOpcodeName()
    if op in _RTYPE_ALU_OPS:
        return _reg(instr, "rd") == reg
    if op in _ITYPE_DEST_RT_OPS:
        return _reg(instr, "rt") == reg
    return False


def find_enclosing_function_start(header: exeinfo.PsxExeHeader, code: bytes, addr: int,
                                   search_limit: int = 4000) -> int | None:
    """The start of the function containing `addr`, found generically (no boundary table needed):
    scans backward from `addr` for the nearest `jr $ra` -- a previous function's return -- and
    returns the instruction right after its delay slot. This is the same "return ends a function"
    signal `tools/psyq_detect.py`'s own boundary logic relies on, applied as a simple one-shot
    backward scan rather than a whole-region pass (see `dupes.build_functions`/`main_function_bounds`
    for the region-wide, entry-point-aware version this module also uses for the reachability BFS)."""
    lo = max(header.t_addr, addr - search_limit)
    words = list(exeinfo.decode_words(code[lo - header.t_addr : addr - header.t_addr], lo))
    for v, instr in reversed(words):
        if instr.isValid() and instr.getOpcodeName() == "jr" and _reg(instr, "rs") == 31:
            return v + 8
    return None


def find_function_end(header: exeinfo.PsxExeHeader, code: bytes, addr: int,
                       search_limit: int = 4000) -> int | None:
    """The end (exclusive) of the function containing `addr`: a forward scan for the nearest `jr
    $ra`, one past its own delay slot -- the forward-direction twin of `find_enclosing_function_start`,
    needed so `resolve_arg_value`'s CFG covers a call's own delay slot too, not just the instructions
    up to the call itself."""
    hi = min(header.t_addr + len(code), addr + search_limit)
    words = list(exeinfo.decode_words(code[addr - header.t_addr : hi - header.t_addr], addr))
    for v, instr in words:
        if instr.isValid() and instr.getOpcodeName() == "jr" and _reg(instr, "rs") == 31:
            return v + 8
    return None


def _build_local_cfg(header: exeinfo.PsxExeHeader, code: bytes, func_start: int, func_end: int):
    """(`words`, `succ`, `pred`) for `[func_start, func_end)`: an approximate CFG built from every
    branch/jump's fallthrough and taken-branch successors (`jal` always falls through, since it
    "returns"; plain `j` never does) -- shared by `calls_reaching` and `resolve_arg_value`, which
    both need the same "which earlier point can reach this one" graph, just for different questions
    (call-site reachability vs. a register's reaching value). Approximate in the same sense
    `calls_reaching` always was (delay-slot timing isn't modeled as a separate CFG step -- a
    transfer's delay slot is just the next instruction in this graph); not a general-purpose CFG."""
    off = func_start - header.t_addr
    length = func_end - func_start
    words = list(exeinfo.decode_words(code[off : off + length], func_start))
    addr_set = {v for v, _ in words}
    succ = {}
    for i, (v, instr) in enumerate(words):
        nxt = words[i + 1][0] if i + 1 < len(words) else None
        s = set()
        if instr.isValid() and instr.isJumpWithAddress() and instr.getOpcodeName() in ("j", "jal"):
            tgt = instr.getInstrIndexAsVram()
            if tgt in addr_set:
                s.add(tgt)
            if instr.getOpcodeName() == "jal" and nxt is not None:
                s.add(nxt)
        elif instr.isValid() and instr.isBranch():
            tgt = instr.getBranchVramGeneric()
            if tgt in addr_set:
                s.add(tgt)
            if nxt is not None:
                s.add(nxt)
        elif nxt is not None:
            s.add(nxt)
        succ[v] = s
    pred = collections.defaultdict(set)
    for v, ss in succ.items():
        for s in ss:
            pred[s].add(v)
    return words, succ, pred


def calls_reaching(header: exeinfo.PsxExeHeader, code: bytes, func_start: int,
                    target_addr: int) -> tuple[list, list]:
    """(`on_path`, `off_path`) -- every `jal` call site in `[func_start, target_addr]`, split by
    whether it can actually execute on a control-flow path that reaches `target_addr` (backward BFS
    over `_build_local_cfg`'s approximate CFG) or not. A flat, address-ordered call list would
    conflate "appears before this address in the file" with "executes before this address at
    runtime" -- two calls guarded by an earlier, different branch arm are appear-before but not
    reach."""
    off = func_start - header.t_addr
    length = target_addr - func_start + 4
    _words, _succ, pred = _build_local_cfg(header, code, func_start, target_addr + 4)
    reach = {target_addr}
    q = collections.deque([target_addr])
    while q:
        cur = q.popleft()
        for p in pred.get(cur, ()):
            if p not in reach:
                reach.add(p)
                q.append(p)
    calls = psyq_detect.find_calls(code[off : off + length], func_start)
    jal_calls = [c for c in calls if c.kind == "jal"]
    return ([c for c in jal_calls if c.caller in reach],
            [c for c in jal_calls if c.caller not in reach])


_UNKNOWN = object()   # resolve_arg_value's internal "not resolved" lattice value -- never returned
                       # to callers directly (they see None instead); distinct from Python None,
                       # which `_instruction_effect` also uses to mean "doesn't write this register
                       # at all" (a different thing: "unchanged", not "clobbered/unrecognized").
_NOT_SEEN = object()   # resolve_arg_value's worklist sentinel: distinguishes "never computed yet"
                       # from "computed and the answer happens to be _UNKNOWN", so the first visit
                       # to every node always propagates to its successors at least once.


def _instruction_effect(instr, reg: int):
    """None if `instr` does not write `reg` at all (the incoming value passes through unchanged);
    otherwise the resolved constant `reg` holds afterward, or `_UNKNOWN` if it writes `reg` via some
    idiom this pass does not resolve on its own (a load, an unrecognized register move, ...). Two of
    the three idioms `resolve_arg_value` has always recognized are purely local to one instruction --
    a plain small constant (`addiu|ori $reg,$zero,N`) and an explicit zero-move (`addu|or
    $reg,$zero,$zero`) -- the third (a `lui`/`addiu`-or-`ori` absolute-address fold) needs the
    *previous* instruction too, so it is resolved by the caller (`resolve_arg_value`'s own
    transfer function), not here."""
    if not _writes_reg(instr, reg):
        return None
    op = instr.getOpcodeName()
    rs = _reg(instr, "rs")
    if op in ("addiu", "ori") and rs == 0:
        return instr.getProcessedImmediate() if op == "addiu" else instr.getImmediate()
    if op in ("addu", "or") and rs == 0 and _reg(instr, "rt") == 0:
        return 0
    return _UNKNOWN


def _fold_absolute_address(words: list, idx: int, reg: int, pred: dict):
    """`_UNKNOWN`, or the resolved address, for the `lui $reg,hi` (at `idx - 1`) immediately
    followed by `addiu|ori $reg,$reg,lo` (at `idx`, the self-referencing fold `find_absolute_refs`
    also matches) idiom -- the one `resolve_arg_value` definition that needs two instructions.
    Physical adjacency in `words` is not enough -- a branch/jump can
    skip over the `lui` at `idx - 1` on some path that still reaches `idx`, in which case folding it
    in would report arithmetic that never actually executed. `_build_local_cfg`'s `succ`/`pred` is
    itself a purely structural, reachability-blind map (every non-branch/jump instruction gets an
    edge to its own physical next entry, whether or not that instruction is itself ever reached), so
    a plain "is `idx - 1` *a* member of `pred[idx]`" test does not actually discriminate the skip: a
    dead, unreachable `lui` sitting immediately before `idx` still contributes that same structural
    edge. `idx - 1` is only folded in when it is `idx`'s *sole* predecessor -- a genuine, unambiguous
    fallthrough, not one of several incoming edges (which is exactly what a skip-jump landing
    directly on `idx` produces: `idx` gains a second predecessor, and that ambiguity alone is enough
    to refuse the fold, without needing to separately determine which predecessor is "really" dead)."""
    v, instr = words[idx]
    op = instr.getOpcodeName()
    if op in ("addiu", "ori") and _reg(instr, "rs") == reg and idx > 0:
        hi_v, hi_instr = words[idx - 1]
        if hi_instr.isValid() and hi_instr.getOpcodeName() == "lui" and _reg(hi_instr, "rt") == reg \
                and pred.get(v, set()) == {hi_v}:
            hi = hi_instr.getImmediate()
            lo = instr.getProcessedImmediate() if op == "addiu" else instr.getImmediate()
            return ((hi << 16) + lo) & 0xFFFFFFFF if op == "addiu" else ((hi << 16) | lo) & 0xFFFFFFFF
    return _UNKNOWN


def resolve_arg_value(header: exeinfo.PsxExeHeader, code: bytes, func_start: int, func_end: int,
                       call_addr: int, reg: int) -> int | None:
    """A bounded, two-level dataflow (one specific constant, or *not resolved*) for whether `reg`
    holds a recognized constant at `call_addr` -- not a general dataflow framework, and limited to the
    three idioms `_instruction_effect`/`_fold_absolute_address` decode: a plain small constant
    (`addiu|ori $reg,$zero,N`), an explicit zero-move (`addu|or $reg,$zero,$zero`), and the
    `lui`/`addiu`-or-`ori` absolute-address fold across a sole CFG predecessor. Any other write to
    `reg`, or a join where predecessors disagree, resolves to `None` rather than a guess -- see the
    four `test_resolve_arg_value_*`/`test_fold_absolute_address_*` regression tests for each guarded
    case. Exercised against
    `find_logo_teardown`'s five real `LoadExec`-path call sites (`$a0`-`$a3` each, §1 of
    docs/boot-flow.md) and `find_initial_enqueue`'s file-index argument (`$a0`) at the real initial-
    task call site (§3). Two parts:

    1. `call_addr`'s own delay slot (checked first, directly on that one instruction: MIPS always
       executes it before the jump lands, so a definition there is this call's own last-argument
       idiom, e.g. `jal f / addu $a0,$zero,$zero` -- this is *not* a graph question, since the delay
       slot always runs regardless of which path reached `call_addr`). If the slot writes `reg` via
       some idiom this pass does not recognize (e.g. a runtime load), the result is `None` straight
       away -- it must never fall through to the pre-call graph value below, since MIPS always
       executes this instruction and its value is sure to be genuinely unknown, not just "we didn't
       check further" (counterexample #1: a memory load in the call's own delay slot must not resolve
       to whatever constant happened to precede the call).
    2. Otherwise, a forward, control-flow-aware dataflow over the function's own CFG
       (`_build_local_cfg`, shared with `calls_reaching`, covering the *whole* enclosing function --
       not just up to `call_addr`, so a call's own delay slot is always inside the graph too) for
       every node strictly before `call_addr`: a recognized idiom defines `reg` to a resolved value;
       any *other* write to `reg` is `_UNKNOWN`; and -- the core fix -- every node that is itself the
       delay slot of some `jal`/`jalr` is *always* `_UNKNOWN` regardless of what it computes, since a
       callee is free to clobber any caller-saved register right after its own delay slot finishes
       (this is where "invalidate a0-a3 across calls" actually happens: not at the `jal` itself,
       which hasn't transferred control yet, but at the point immediately after its delay slot has
       run). Every other node passes its single predecessor's value through unchanged; a join with
       disagreeing incoming values, or no information at all, is `_UNKNOWN`. The `lui`/`addiu`-or-
       `ori` address fold (`_fold_absolute_address`) additionally requires the `lui` to be the
       folding instruction's *sole* CFG predecessor, not just physically adjacent in the word list
       (counterexample #2: a branch that jumps over the `lui` must not let the fold fire on the
       arithmetic that never executed)."""
    words, succ, pred = _build_local_cfg(header, code, func_start, func_end)
    idx_of = {v: i for i, (v, _) in enumerate(words)}
    if call_addr not in idx_of:
        return None
    call_idx = idx_of[call_addr]

    if call_idx + 1 < len(words):
        v, instr = words[call_idx + 1]
        if instr.isValid():
            eff = _instruction_effect(instr, reg)
            if eff not in (None, _UNKNOWN):
                return eff
            if eff is _UNKNOWN:
                folded = _fold_absolute_address(words, call_idx + 1, reg, pred)
                if folded is not _UNKNOWN:
                    return folded
                # the delay slot writes reg via an idiom this pass does not resolve -- MIPS always
                # executes it, so the value after the call is genuinely unknown, never the pre-call
                # value (counterexample #1: a runtime load here must not fall through below).
                return None

    delay_slot_of_call = set()
    for i, (v, instr) in enumerate(words):
        if instr.isValid() and instr.getOpcodeName() in ("jal", "jalr") and i + 1 < len(words):
            delay_slot_of_call.add(words[i + 1][0])

    def transfer(idx: int, in_val):
        v, instr = words[idx]
        if v in delay_slot_of_call:
            return _UNKNOWN
        if not instr.isValid():
            return in_val
        eff = _instruction_effect(instr, reg)
        if eff is None:
            return in_val
        if eff is not _UNKNOWN:
            return eff
        return _fold_absolute_address(words, idx, reg, pred)

    value_out = {}
    q = collections.deque([func_start])
    in_q = {func_start}
    while q:
        addr = q.popleft()
        in_q.discard(addr)
        preds = pred.get(addr, ())
        if addr == func_start or not preds:
            in_val = _UNKNOWN
        else:
            vals = {value_out.get(p, _UNKNOWN) for p in preds}
            in_val = next(iter(vals)) if len(vals) == 1 else _UNKNOWN
        out_val = transfer(idx_of[addr], in_val)
        if value_out.get(addr, _NOT_SEEN) != out_val:
            value_out[addr] = out_val
            for s in succ.get(addr, ()):
                if s not in in_q:
                    q.append(s)
                    in_q.add(s)

    preds = pred.get(call_addr, ())
    if not preds:
        return None
    vals = {value_out.get(p, _UNKNOWN) for p in preds}
    result = next(iter(vals)) if len(vals) == 1 else _UNKNOWN
    return None if result is _UNKNOWN else result


@dataclasses.dataclass
class Crt0Chain:
    entry: int
    init_heap_call: int   # vaddr of the `jal InitHeap`
    init_heap_target: int
    main_call: int        # vaddr of the `jal main` (crt0's last act before `break`)
    main_target: int


def find_crt0_chain(header: exeinfo.PsxExeHeader, code: bytes, window: int = 600) -> Crt0Chain | None:
    """crt0 makes exactly two calls before the `break` that would catch `main` returning: `InitHeap`,
    then `main` itself (docs/exe-layout.md's BSS-clear/gp derivation covers the ALU-only setup before
    this; this picks up the two calls after it). Both EXEs share this crt0's *structure* -- the
    address operands it embeds differ per EXE (see `find_heap_params`)."""
    entry_off = header.pc0 - header.t_addr
    window_code = code[entry_off : entry_off + window]
    calls = [c for c in psyq_detect.find_calls(window_code, header.pc0) if c.kind == "jal"]
    if len(calls) < 2:
        return None
    init_heap, main = calls[0], calls[1]
    return Crt0Chain(header.pc0, init_heap.caller, init_heap.target, main.caller, main.target)


@dataclasses.dataclass
class HeapParams:
    base: int              # InitHeap's first argument
    reserve_addr: int       # where crt0 reads the fixed reserve-size operand from
    reserve_value: int


def find_heap_params(header: exeinfo.PsxExeHeader, data: bytes, code: bytes,
                      bss_clear: exeinfo.BssClear, window: int = 600) -> HeapParams | None:
    """`InitHeap`'s base argument is always `bss_clear.end + 4`. The clear loop's own interval is
    half-open, `[bss_clear.start, bss_clear.end)`: the last word it actually clears is at
    `bss_clear.end - 4`, and the word at `bss_clear.end` itself is never touched by the loop at all.
    `InitHeap` receives `bss_clear.end + 4`, not `bss_clear.end` -- i.e. the heap starts one word
    *past* the untouched word at `bss_clear.end`, leaving that one word ([`bss_clear.end`,
    `bss_clear.end + 4`)) outside both the cleared interval and the heap: a gap word, not "the word
    right after the last cleared one" (that would be `bss_clear.end` itself, which this code does
    not use as the heap base). The size argument is `sp - reserve - bss_clear.end` (see `find_stack_top`
    for `sp`); `reserve` is a fixed word crt0 reads via a self-referencing `lui $r,hi / lw $r,lo($r)`
    -- found generically by `find_absolute_refs` scanning every `hi` this window's `lui`s use,
    keeping the one whose resolved address falls strictly above the game .text this EXE's own code
    occupies (crt0 boilerplate reads a real data word here, not a gp-relative game global --
    `docs/exe-layout.md`'s BSS/game-text ranges rule that out) and whose loaded value is small enough
    to be a size, not another address."""
    entry_off = header.pc0 - header.t_addr
    words = list(exeinfo.decode_words(code[entry_off : entry_off + window], header.pc0))
    for i, (v, instr) in enumerate(words):
        if not (instr.isValid() and instr.getOpcodeName() == "lui"):
            continue
        # slice to just this lui (+1 lookahead instruction): find_absolute_refs's outer loop would
        # otherwise also pick up any later lui in the rest of `words` that happens to share `hi`.
        for h in find_absolute_refs(words[i : i + 2], instr.getImmediate(), window=1):
            if h.op != "lw":
                continue
            val = read_word(header, data, h.resolved_addr)
            if val is not None and val < 0x100000:  # a heap reserve, not another absolute address
                return HeapParams(bss_clear.end + 4, h.resolved_addr, val)
    return None


def find_stack_top(header: exeinfo.PsxExeHeader, data: bytes, code: bytes, window: int = 600) -> int | None:
    """The initial `$sp` value: crt0 builds a table address via `lui`/`addiu`, indexes it (either a
    constant folded straight into the final `lw`'s offset, or a small runtime index added in
    beforehand via `addu`), reads a word from the result, and ORs that word with 0x80000000 into
    `$sp`. Found by locating the `or $rd(=sp),...`, walking back (skipping any unrelated instruction
    in between -- e.g. the `lui` that builds the OR's other operand, 0x80000000) to the nearest `lw`
    that feeds either of its operands, then resolving that `lw`'s own base register back through an
    optional `addu` and the `lui`/`addiu` pair that built the table pointer."""
    entry_off = header.pc0 - header.t_addr
    words = list(exeinfo.decode_words(code[entry_off : entry_off + window], header.pc0))
    for i, (v, instr) in enumerate(words):
        if not (instr.isValid() and instr.getOpcodeName() == "or" and _reg(instr, "rd") == 29):
            continue
        or_regs = {_reg(instr, "rs"), _reg(instr, "rt")}
        lw_idx = lw_instr = None
        for j in range(i - 1, max(-1, i - 12), -1):
            wj, ij = words[j]
            if ij.isValid() and ij.getOpcodeName() == "lw" and _reg(ij, "rt") in or_regs:
                lw_idx, lw_instr = j, ij
                break
        if lw_instr is None:
            continue
        lw_base = _reg(lw_instr, "rs")
        lw_off = lw_instr.getProcessedImmediate()
        # what lw_base holds: either the table pointer directly, or the table pointer plus a small
        # runtime index added in just before via addu(rd=lw_base, rs=table_reg, rt=index_reg)
        table_reg = lw_base
        index_value = 0
        for j in range(lw_idx - 1, max(-1, lw_idx - 12), -1):
            aj_vaddr, aj = words[j]
            if aj.isValid() and aj.getOpcodeName() == "addu" and _reg(aj, "rd") == lw_base:
                table_reg = _reg(aj, "rs")
                index_reg = _reg(aj, "rt")
                for k in range(j - 1, max(-1, j - 12), -1):
                    ik_vaddr, ik = words[k]
                    if ik.isValid() and ik.getOpcodeName() == "addiu" and _reg(ik, "rt") == index_reg \
                            and _reg(ik, "rs") == 0:
                        index_value = ik.getProcessedImmediate()
                        break
                break
        for k in range(lw_idx - 1, max(-1, lw_idx - 12), -1):
            lk_vaddr, lk = words[k]
            if lk.isValid() and lk.getOpcodeName() == "addiu" and _reg(lk, "rt") == table_reg:
                hi_instr = words[k - 1][1] if k > 0 else None
                if hi_instr is not None and hi_instr.isValid() and hi_instr.getOpcodeName() == "lui":
                    table_base = ((hi_instr.getImmediate() << 16)
                                  + lk.getProcessedImmediate()) & 0xFFFFFFFF
                    entry_addr = (table_base + index_value + lw_off) & 0xFFFFFFFF
                    val = read_word(header, data, entry_addr)
                    if val is not None:
                        return (val | 0x80000000) & 0xFFFFFFFF
                break
    return None


def file_table_refs(header: exeinfo.PsxExeHeader, code: bytes) -> list[AbsRef]:
    """Every absolute reference to `FILE_TABLE_ADDR` (or one of its first three fields, `+0`/`+4`/
    `+8` -- `lba`/`size`/`first4`) anywhere in ROCK_NEO's loaded code. The two accessor functions
    reach the table with `lui $at,hi(table) / addu $at,$at,<runtime index*12> / lw $reg,lo(table)($at)`:
    the index is a runtime value (not a constant), so `find_absolute_refs` must look a couple of
    instructions past the `lui` (through the intervening `addu`) rather than only at the next one."""
    hi = FILE_TABLE_ADDR >> 16
    words = list(exeinfo.decode_words(code, header.t_addr))
    return [h for h in find_absolute_refs(words, hi, window=5)
            if FILE_TABLE_ADDR <= h.resolved_addr < FILE_TABLE_ADDR + 0xC]


def overlay_entry_calls(main_data: bytes, main_header: exeinfo.PsxExeHeader,
                         overlays: dict) -> dict:
    """Every direct (`jal`/`j`) call from ROCK_NEO's own resident code, or from any of the 44 overlay
    payloads, into one of `OVERLAY_RANGES` -- reused verbatim from `psyq_detect.find_calls`/
    `overlay_payload_bytes` (docs/PLAN.md 1.4 item 4's own call-graph tooling), just filtered and
    bucketed by target range here. Only ever finds a *resolved constant* call target -- see
    `find_support_table` for the data-held-base trail this pass additionally follows, and §6 in the
    doc for why this alone cannot be read as "static analysis is exhausted"."""
    code = main_data[0x800 : 0x800 + main_header.t_size]
    resident = code[: 0x800806C8 - main_header.t_addr]  # confirmed library envelope end, docs/psyq.md
    calls = psyq_detect.find_calls(resident, main_header.t_addr)
    by_range = {name: [] for name in OVERLAY_RANGES}
    for c in calls:
        for name, (lo, hi) in OVERLAY_RANGES.items():
            if lo <= c.target < hi:
                by_range[name].append((c.caller, c.target, "main"))
    for unit in overlays["units"]:
        vram = int(unit["vram"], 16)
        payload = psyq_detect.overlay_payload_bytes(unit)
        for c in psyq_detect.find_calls(payload, vram):
            for name, (lo, hi) in OVERLAY_RANGES.items():
                if lo <= c.target < hi and not (lo <= c.caller < hi):
                    by_range[name].append((c.caller, c.target, unit["id"]))
    return by_range


def flush_cache_calls(header: exeinfo.PsxExeHeader, code: bytes, flush_cache_addr: int) -> list[int]:
    """Every call site targeting `FlushCache` anywhere in ROCK_NEO's loaded code."""
    calls = psyq_detect.find_calls(code, header.t_addr)
    return sorted(c.caller for c in calls if c.target == flush_cache_addr)


def follow_tail_chain(header: exeinfo.PsxExeHeader, code: bytes, start: int,
                       max_hops: int = 5, window: int = 40) -> list[int]:
    """Follows a chain of unconditional tail jumps (`j`, never `jal`) starting at `start`: at each
    hop, the first plain `j` found within `window` instructions is taken as "falls into"; stops when
    no further `j` is found within the window (a real return, or a branchy body too far past the
    window to be a same-purpose tail-jump) or `max_hops` is reached. Used to trace the archive
    chunk-type dispatch table's type-0 handler through its shared continuation(s) without hardcoding
    either hop address -- only `start` (itself read from the dispatch table, not hardcoded) seeds it."""
    chain = [start]
    cur = start
    for _ in range(max_hops):
        off = cur - header.t_addr
        calls = psyq_detect.find_calls(code[off : off + window], cur)
        j = next((c for c in calls if c.kind == "j"), None)
        if j is None:
            break
        chain.append(j.target)
        cur = j.target
    return chain


# --- LOGO's branch-dependent teardown -------------------------------------------------------------


@dataclasses.dataclass
class LogoTeardownCall:
    caller: int
    target: int
    a0: int | None
    a1: int | None
    a2: int | None
    a3: int | None


@dataclasses.dataclass
class LogoTeardown:
    func_start: int
    loadexec_call: int
    path_calls: list       # calls_reaching's on-path bucket, in caller order, ending with LoadExec
    other_calls: list      # calls in the same function that do NOT reach this LoadExec call --
                            # i.e. they execute only on a *different* (earlier) call to this same
                            # state machine, not "after" it in one linear pass


def find_logo_teardown(header: exeinfo.PsxExeHeader, code: bytes, logo_syms: dict) -> LogoTeardown | None:
    """The enclosing function around LOGO's `LoadExec` call, its branch-dependent path to that call
    (not a flat address-ordered list -- see `calls_reaching`), and every call's resolved `$a0`-`$a3`.
    The enclosing function starts at `0x80012300` (not `0x800124A0`, which is mid-function); both
    `0x80017A34` calls turn up in `other_calls` (they belong to an *earlier* call to this same state
    machine, not the path that reaches `LoadExec`) with `a3` resolved for both."""
    loadexec_target = require_symbol(logo_syms, "LoadExec", str(LOGO_SYMS_PATH))
    game_code = code[: header.pc0 - header.t_addr]
    calls = psyq_detect.find_calls(game_code, header.t_addr)
    loadexec_call = next((c.caller for c in calls if c.target == loadexec_target), None)
    if loadexec_call is None:
        return None
    func_start = find_enclosing_function_start(header, code, loadexec_call)
    if func_start is None:
        return None
    func_end = find_function_end(header, code, func_start)
    if func_end is None:
        return None
    on_path, off_path = calls_reaching(header, code, func_start, loadexec_call)

    def build(c) -> LogoTeardownCall:
        return LogoTeardownCall(
            c.caller, c.target,
            resolve_arg_value(header, code, func_start, func_end, c.caller, REG_A0),
            resolve_arg_value(header, code, func_start, func_end, c.caller, REG_A1),
            resolve_arg_value(header, code, func_start, func_end, c.caller, REG_A2),
            resolve_arg_value(header, code, func_start, func_end, c.caller, REG_A3))

    return LogoTeardown(
        func_start=func_start,
        loadexec_call=loadexec_call,
        path_calls=[build(c) for c in sorted(on_path, key=lambda c: c.caller)],
        other_calls=[build(c) for c in sorted(off_path, key=lambda c: c.caller)],
    )


# --- resolved table-dispatch following --------------------------------------------------------------


@dataclasses.dataclass
class TableDispatch:
    call_site: int      # the jalr/jr instruction that performs the dispatch
    table_addr: int      # the table's own resolved base address
    entries: list        # code-pointer entries read from the table, in slot order


def _looks_like_code_pointer(header: exeinfo.PsxExeHeader, addr: int) -> bool:
    """Whether `addr` plausibly names real code: inside ROCK_NEO's own game-code range
    (`[header.t_addr, header.pc0)`) or the already-confirmed Psy-Q library `.text` envelope
    (`LIBRARY_ENVELOPE`, docs/psyq.md). Used to stop reading a dispatch table at its real length
    instead of reading past it into whatever resident data happens to follow -- verified against
    the real thread-entry table at `0x80080894`: its true length is 4 entries, and the next word,
    `0x800808A0`, decodes to neither range (it falls in the general resident-data region past the
    library envelope, the same region file-table-like structures live in)."""
    return (header.t_addr <= addr < header.pc0) or (LIBRARY_ENVELOPE[0] <= addr < LIBRARY_ENVELOPE[1])


def read_code_pointer_table(header: exeinfo.PsxExeHeader, data: bytes, addr: int,
                             max_entries: int = 64) -> list[int]:
    """Reads consecutive words from `addr` as a table of code pointers, stopping at the first one
    that doesn't pass `_looks_like_code_pointer` -- i.e. at the table's real length, not a fixed
    guess."""
    entries = []
    for i in range(max_entries):
        w = read_word(header, data, addr + i * 4)
        if w is None or not _looks_like_code_pointer(header, w):
            break
        entries.append(w)
    return entries


def find_table_dispatch_calls(header: exeinfo.PsxExeHeader, data: bytes, code: bytes,
                               base_vaddr: int) -> list:
    """Every statically resolved table-dispatch call site (a `jalr`/`jr` through a register loaded
    from a fixed table base) in `code`, covering both idioms this binary actually uses for "load a
    function pointer out of a table, then call it":

    - **Base-in-place**: `lui $r,hi` (optionally followed by an `addu $r,$r,idx` that folds in a
      *runtime* index while leaving the register name unchanged -- transparently skipped, the same
      way `find_absolute_refs` already tolerates it) then `lw $dest,lo($r)`: the completing `lw`'s
      own immediate encodes the table's base (`hi<<16 + lo`), the runtime index having already been
      added into `$r` beforehand. Matches the real request dispatcher at `0x8001CA84`-`0x8001CA8C`
      (table `0x80087680`).
    - **Base-pre-folded**: `lui $r,hi` immediately followed by a *self-referencing* `addiu|ori
      $r,$r,lo` (giving the table's exact base with zero runtime offset baked in), then, separately,
      later: `addu $rd,$idx,$r` (or `$r,$idx`) producing a fresh destination register, then
      `lw $dest,0($rd)` (offset zero -- the whole address was already summed into `$rd`). Matches the
      real thread-entry dispatch table at `0x800131FC` (`lui $s0,0x8008 / addiu $s0,$s0,0x894`, later
      `sll $v0,$v0,2 / addu $v0,$v0,$s0 / lw $v0,0($v0)`).

    Each resolved table is then read with `read_code_pointer_table`, so `TableDispatch.entries` is
    the table's own real length, not a guess. Bounded lookahead windows throughout (this is a
    targeted idiom scanner over a whole code blob, not a general dataflow pass); every window and its
    real-binary match is documented above precisely because this is a heuristic, not a proof that no
    other table shape exists."""
    words = list(exeinfo.decode_words(code, base_vaddr))
    results = []
    seen_sites = set()
    for i, (v, instr) in enumerate(words):
        if not (instr.isValid() and instr.getOpcodeName() == "lui"):
            continue
        hi = instr.getImmediate()
        reg = _reg(instr, "rt")

        # base-in-place: skip past any addu that leaves the register name unchanged, stop at the
        # first lw/other write of `reg`.
        for j in range(i + 1, min(i + 8, len(words))):
            _, instrj = words[j]
            if not instrj.isValid():
                break
            if instrj.getOpcodeName() == "addu" and _reg(instrj, "rd") == reg:
                continue
            if instrj.getOpcodeName() == "lw" and _reg(instrj, "rs") == reg:
                table_addr = ((hi << 16) + instrj.getProcessedImmediate()) & 0xFFFFFFFF
                dest = _reg(instrj, "rt")
                for k in range(j + 1, min(j + 6, len(words))):
                    wk, instrk = words[k]
                    if instrk.isValid() and instrk.getOpcodeName() in ("jalr", "jr") \
                            and _reg(instrk, "rs") == dest:
                        entries = read_code_pointer_table(header, data, table_addr)
                        if entries and wk not in seen_sites:
                            seen_sites.add(wk)
                            results.append(TableDispatch(wk, table_addr, entries))
                        break
                break
            break

        # base-pre-folded: lui immediately followed by a self-referencing addiu/ori.
        if i + 1 < len(words):
            _, instr2 = words[i + 1]
            if instr2.isValid() and instr2.getOpcodeName() in ("addiu", "ori") \
                    and _reg(instr2, "rs") == reg and _reg(instr2, "rt") == reg:
                lo = instr2.getProcessedImmediate() if instr2.getOpcodeName() == "addiu" else instr2.getImmediate()
                table_addr = (((hi << 16) + lo) if instr2.getOpcodeName() == "addiu"
                              else ((hi << 16) | lo)) & 0xFFFFFFFF
                for j in range(i + 2, min(i + 30, len(words))):
                    _, instrj = words[j]
                    if instrj.isValid() and instrj.getOpcodeName() == "addu" \
                            and reg in (_reg(instrj, "rs"), _reg(instrj, "rt")):
                        rd = _reg(instrj, "rd")
                        if j + 1 < len(words):
                            _, instrk = words[j + 1]
                            if instrk.isValid() and instrk.getOpcodeName() == "lw" \
                                    and _reg(instrk, "rs") == rd and instrk.getProcessedImmediate() == 0:
                                dest = _reg(instrk, "rt")
                                for m in range(j + 2, min(j + 6, len(words))):
                                    wm, instrm = words[m]
                                    if instrm.isValid() and instrm.getOpcodeName() in ("jalr", "jr") \
                                            and _reg(instrm, "rs") == dest:
                                        entries = read_code_pointer_table(header, data, table_addr)
                                        if entries and wm not in seen_sites:
                                            seen_sites.add(wm)
                                            results.append(TableDispatch(wm, table_addr, entries))
                                        break
                                break
                        break
    return results


# --- main()-reachability BFS -----------------------------------------------------------------------


# --- the OpenTh thread-registration edge -------------------------------------------------------------
#
# `main` registers a second thread with the kernel/BIOS scheduler (`OpenTh`), handing it a function
# pointer as a plain runtime argument -- a real, verified data-flow edge from `main` to that entry
# point, but one no `jal`/`jalr`/table-dispatch scan can ever see, since the entry point itself is
# never the direct target of any call instruction: the kernel invokes it later, off-graph.

OPENTH_ARG_FORMATION_SITE = 0x80011CC8  # lui $a1,hi(entry) / addiu $a1,$a1,lo(entry)
OPENTH_CALL_SITE = 0x80011CD0            # jal <the function that forwards $a1 into OpenTh> -- an
                                           # ordinary, already-tracked call-graph edge on its own
OPENTH_WRAPPER_ADDR = 0x80012E10         # the validated wrapper OPENTH_CALL_SITE must actually reach
OPENTH_PRESERVE_SITE = 0x80012E20        # addu $s2,$a1,$zero -- preserves the pointer in a callee-
                                           # saved register across an intervening, unrelated call
OPENTH_CALL_TO_OPENTH = 0x80012E58       # jal OpenTh, with $a0 = $s2 in its own delay slot


@dataclasses.dataclass
class OpenThRegistration:
    arg_formation_site: int
    registered_entry: int | None     # the constant decoded at arg_formation_site, or None if that
                                       # site's shape doesn't match
    formation_dest_is_a1: bool       # whether arg_formation_site's own addiu destination is really
                                       # $a1 -- the two arg-formation instructions cohering with
                                       # *each other* is not enough on its own; the result must land
                                       # in the register the callee actually preserves
    call_site: int
    call_target: int | None
    call_target_is_wrapper: bool     # call_target == OPENTH_WRAPPER_ADDR -- the call actually links
                                       # to the validated wrapper the rest of this chain was decoded
                                       # from, not just some resolved jal
    preserve_site: int
    preserves_across_call: bool      # whether preserve_site is really `addu $s2,$a1,$zero`
    openth_call_site: int
    openth_target: int | None
    forwards_into_a0: bool           # whether openth_call_site's own delay slot is `addu $a0,$s2,$zero`
    matches_openth_symbol: bool      # openth_target == MAIN_SYMS["OpenTh"]


def _is_reg_move(instr, dst: int, src: int) -> bool:
    """Whether `instr` is `addu $dst,$src,$zero` or `addu $dst,$zero,$src` -- the plain register-move
    idiom this binary uses to preserve a value across an intervening call."""
    if not (instr.isValid() and instr.getOpcodeName() == "addu" and _reg(instr, "rd") == dst):
        return False
    rs, rt = _reg(instr, "rs"), _reg(instr, "rt")
    return (rs == src and rt == 0) or (rt == src and rs == 0)


def find_openth_registration(header: exeinfo.PsxExeHeader, code: bytes,
                              main_syms: dict) -> OpenThRegistration:
    """Anchored check for the one thread-registration edge a call-graph scan cannot see: decodes the
    four cited sites fresh and confirms each one's shape, rather than asserting the chain holds.
    Two instructions cohering with each other is not enough on its own -- this also requires the
    *actual* destination register of `arg_formation_site` to be `$a1`, and `call_site` to really
    reach the validated wrapper (`OPENTH_WRAPPER_ADDR`) the rest of the chain was decoded from.
    `main` forms a constant into `$a1` at `arg_formation_site` and calls `call_site` with it (an
    ordinary `jal`, already in the plain call graph either way); inside that callee, the argument
    survives an intervening, unrelated call by being moved into `$s2` at `preserve_site` before being
    moved back into `$a0` for `openth_call_site` (also an ordinary `jal`) -- `0x800131FC` itself is
    never the direct target of any call instruction anywhere in this chain; it is only ever handed to
    `OpenTh` as a runtime function-pointer argument, for the kernel thread scheduler to invoke later.
    A mismatch anywhere in the chain reports `None`/`False` for that piece rather than asserting the
    edge; `find_main_reachability` only adds the graph edge when every piece here checks out."""
    def _decode(addr, n=1):
        off = addr - header.t_addr
        return [instr for _v, instr in exeinfo.decode_words(code[off : off + 4 * n], addr)]

    lui_i, addiu_i = _decode(OPENTH_ARG_FORMATION_SITE, 2)
    registered_entry = None
    formation_dest_is_a1 = False
    if (lui_i.isValid() and lui_i.getOpcodeName() == "lui"
            and addiu_i.isValid() and addiu_i.getOpcodeName() == "addiu"
            and _reg(addiu_i, "rs") == _reg(lui_i, "rt")):
        registered_entry = ((lui_i.getImmediate() << 16) + addiu_i.getProcessedImmediate()) & 0xFFFFFFFF
        formation_dest_is_a1 = _reg(addiu_i, "rt") == REG_A1

    (call_instr,) = _decode(OPENTH_CALL_SITE)
    call_target = (call_instr.getInstrIndexAsVram()
                   if call_instr.isValid() and call_instr.getOpcodeName() == "jal" else None)
    call_target_is_wrapper = call_target == OPENTH_WRAPPER_ADDR

    (preserve_instr,) = _decode(OPENTH_PRESERVE_SITE)
    preserves = _is_reg_move(preserve_instr, REG_S2, REG_A1)

    openth_instr, delay_instr = _decode(OPENTH_CALL_TO_OPENTH, 2)
    openth_target = (openth_instr.getInstrIndexAsVram()
                      if openth_instr.isValid() and openth_instr.getOpcodeName() == "jal" else None)
    forwards = _is_reg_move(delay_instr, REG_A0, REG_S2)

    return OpenThRegistration(
        OPENTH_ARG_FORMATION_SITE, registered_entry, formation_dest_is_a1,
        OPENTH_CALL_SITE, call_target, call_target_is_wrapper,
        OPENTH_PRESERVE_SITE, preserves,
        OPENTH_CALL_TO_OPENTH, openth_target, forwards,
        openth_target is not None and openth_target == require_symbol(main_syms, "OpenTh", str(MAIN_SYMS_PATH)))


@dataclasses.dataclass
class MainReachability:
    total_functions: int
    reachable_count: int
    reader_sync_reachable: bool
    reader_async_reachable: bool
    resolved_indirect_calls_in_reachable: int
    table_dispatch_count_total: int      # every table dispatch this scan found, whole binary --
                                           # NOT all main-reachable (see table_dispatch_count_reachable
                                           # for the reachable subset; the two are reported separately)
    table_dispatch_count_reachable: int  # the subset whose call site's enclosing function is
                                           # actually in this BFS's reachable set
    openth_registration: "OpenThRegistration | None"


def main_function_bounds(main_blob) -> list:
    """ROCK_NEO's game-code function boundaries, reusing `dupes.build_functions` verbatim rather
    than re-segmenting the code here -- the one addition is seeding `main`'s own address
    (`ROCKNEO_MAIN_ADDR`) as an extra proven entry point, since its only caller is crt0's `jal main`,
    and crt0 lives *outside* this blob's own code range (`(t_addr, pc0)`, i.e. before the library
    envelope) so `dupes`'s own entry-point scan never sees that call and would otherwise merge
    `main`'s body into whatever function precedes it in address order."""
    seeded = dataclasses.replace(main_blob, extra_entries=main_blob.extra_entries | {ROCKNEO_MAIN_ADDR})
    funcs = dupes.build_functions([seeded])
    return sorted((f.start, f.end) for f in funcs)


def enclosing_function(bounds: list, addr: int) -> int | None:
    lo, hi = 0, len(bounds)
    while lo < hi:
        mid = (lo + hi) // 2
        s, e = bounds[mid]
        if addr < s:
            hi = mid
        elif addr >= e:
            lo = mid + 1
        else:
            return s
    return None


def find_main_reachability(header: exeinfo.PsxExeHeader, main_blob, bounds: list,
                            reader_sync_addr: int, reader_async_addr: int,
                            table_dispatches: list,
                            openth_registration: "OpenThRegistration | None" = None) -> MainReachability:
    """Every ROCK_NEO game-code function reachable from `main` via a *resolved* `jal`/`j` call, a
    resolved table dispatch (`find_table_dispatch_calls`, computed once by the caller and shared with
    the request-dispatch trace and the bounded overlay-entry search), or the single verified `OpenTh`
    thread-registration edge (`find_openth_registration` -- added only when every piece of that chain
    checks out; otherwise this BFS simply does not have it, rather than asserting an edge that wasn't
    actually confirmed), function-boundary-aware (not a flat address-ordered call list, which
    conflates "appears before" with "executes before"): is either file-table reader function
    statically reachable from `main`? Table-dispatch edges matter here specifically because the real
    request dispatcher (`0x8001C95C`, table `0x80087680`) reaches both reader functions only through a
    resolved table entry, not a direct `jal` -- a plain `jal`/`j` BFS misses them entirely. Also counts
    resolved indirect (`jalr_indirect`/`jr_indirect`) calls inside the reachable set that are *not*
    already accounted for by a followed table dispatch: `find_calls` only ever reports an indirect
    call when it resolves the register to a constant, so this count is "none this tool can resolve",
    not "none exist". `table_dispatch_count_total` (every dispatch this scan found, whole binary) and
    `table_dispatch_count_reachable` (the subset whose own call site ends up inside this BFS's
    reachable set) are reported separately, rather than one count that conflates the two and calls
    all of them main-reachable."""
    calls = psyq_detect.find_calls(main_blob.data, main_blob.base)
    graph = collections.defaultdict(set)
    for c in calls:
        if c.kind not in ("jal", "j"):
            continue
        src = enclosing_function(bounds, c.caller)
        dst = enclosing_function(bounds, c.target)
        if src is not None and dst is not None:
            graph[src].add(dst)
    dispatch_sites = set()
    for td in table_dispatches:
        src = enclosing_function(bounds, td.call_site)
        dispatch_sites.add(td.call_site)
        for entry in td.entries:
            dst = enclosing_function(bounds, entry)
            if src is not None and dst is not None:
                graph[src].add(dst)
    if openth_registration is not None and openth_registration.registered_entry is not None \
            and openth_registration.formation_dest_is_a1 and openth_registration.call_target_is_wrapper \
            and openth_registration.preserves_across_call and openth_registration.forwards_into_a0 \
            and openth_registration.matches_openth_symbol:
        src = enclosing_function(bounds, openth_registration.call_site)
        dst = enclosing_function(bounds, openth_registration.registered_entry)
        if src is not None and dst is not None:
            graph[src].add(dst)
    main_fn = enclosing_function(bounds, ROCKNEO_MAIN_ADDR)
    reach = {main_fn}
    q = collections.deque([main_fn])
    while q:
        cur = q.popleft()
        for nxt in graph.get(cur, ()):
            if nxt not in reach:
                reach.add(nxt)
                q.append(nxt)
    indirect_in_reach = sum(
        1 for c in calls
        if c.kind in ("jalr_indirect", "jr_indirect") and c.caller not in dispatch_sites
        and enclosing_function(bounds, c.caller) in reach)
    reachable_dispatch_count = sum(
        1 for td in table_dispatches if enclosing_function(bounds, td.call_site) in reach)
    return MainReachability(
        total_functions=len(bounds),
        reachable_count=len(reach),
        reader_sync_reachable=enclosing_function(bounds, reader_sync_addr) in reach,
        reader_async_reachable=enclosing_function(bounds, reader_async_addr) in reach,
        resolved_indirect_calls_in_reachable=indirect_in_reach,
        table_dispatch_count_total=len(table_dispatches),
        table_dispatch_count_reachable=reachable_dispatch_count,
        openth_registration=openth_registration,
    )


# --- the request dispatcher's file-table selector: how far static analysis reaches ------------------


REQUEST_PTR_ADDR = 0x80098A84  # the persistent "current request" pointer the dispatcher reads its
                                 # selector from
QUEUE_TAIL_ADDR = 0x800989A4    # the persistent "next enqueue writes here" pointer
INITIAL_TASK_ADDR = 0x8001326C  # the first thread-entry table entry #3's OpenTh edge reaches

# The initial task's own first two requests, in program order: a nested enqueue reached through an
# intermediate helper, *before* the task's own direct enqueue.
NESTED_ENQUEUE_CALL_SITE = 0x80013318         # initial task's own jal into the nested-enqueue helper
NESTED_ENQUEUE_HELPER_ADDR = 0x80053788        # confirmed callee -- never itself loads QUEUE_TAIL_ADDR,
                                                 # so find_enqueue_helpers never counts it as a helper
NESTED_ENQUEUE_INNER_CALL_SITE = 0x80053790    # inside that helper: jal -> the selector-6 enqueue
                                                 # helper (0x8001D440); its own delay slot supplies the
                                                 # file index directly (checked here, not resolved via
                                                 # resolve_arg_value -- the immediate is right there)


def _find_adjacent_lui_store(header: exeinfo.PsxExeHeader, code: bytes, region_start: int,
                              region_end: int, target_addr: int):
    """The one `lui $r,hi / sw $x,lo($r)` pair in `[region_start, region_end)` whose resolved address
    is `target_addr`, as `(lui_vaddr, store_vaddr)` -- or `(None, None)`. Unlike `find_absolute_refs`
    (which by design reports only the `lui`'s own site, see its docstring/tests), this reports the
    completing store's own address too, since that is the actual write site (`0x8001B480`, not the
    `lui` at `0x8001B47C`)."""
    words = list(exeinfo.decode_words(code[region_start - header.t_addr : region_end - header.t_addr],
                                       region_start))
    for i in range(len(words) - 1):
        v, instr = words[i]
        v2, instr2 = words[i + 1]
        if not (instr.isValid() and instr.getOpcodeName() == "lui"):
            continue
        if not (instr2.isValid() and instr2.getOpcodeName() == "sw"
                and _reg(instr2, "rs") == _reg(instr, "rt")):
            continue
        resolved = ((instr.getImmediate() << 16) + instr2.getProcessedImmediate()) & 0xFFFFFFFF
        if resolved == target_addr:
            return v, v2
    return None, None


@dataclasses.dataclass
class EnqueueHelper:
    helper_addr: int
    selector: int | None          # the constant confirmed stored to the new node's own +0 field
    tail_load_site: int | None    # where it loads the current tail via QUEUE_TAIL_ADDR
    arg_store_count: int          # confirmed sw <reg>,offset(node_reg) stores, increasing nonzero
                                    # offsets, between the selector store and the tail advance -- 0
                                    # if the chain broke before any (not "no arguments exist")
    tail_store_site: int | None   # where it writes the advanced tail back
    node_size: int | None         # the fixed advance amount, in bytes


def _decode_enqueue_helper(header: exeinfo.PsxExeHeader, code: bytes, helper_addr: int,
                            window: int = 12) -> EnqueueHelper:
    """Anchored, *chained* decode of one enqueue helper's body: every step below must chain to the
    next through the *same* node register, or the chain breaks and every field from that point on is
    `None`/`0` -- so a selector value is only reported once it is actually committed to the node, and
    a node size is only reported once the tail store's own source register is confirmed to be that
    same advanced node (mutating the selector's store into a no-op reports the chain as broken, not
    the prior selector value again).
    1. `lui`/`lw` resolving `QUEUE_TAIL_ADDR` into `node_reg` (`tail_load_site`).
    2. `addiu $selector_reg,$zero,N` -- the selector constant -- immediately followed by
       `sw $selector_reg,0($node_reg)`: the selector actually committed to the node's own `+0` field,
       using the *same* `selector_reg`/`node_reg` from this step and the last, not merely "some `sw`
       somewhere".
    3. One or more `sw $arg,off($node_reg)` at increasing, nonzero offsets (`arg_store_count`) -- the
       argument-field stores this helper's callers rely on.
    4. `addiu $node_reg,$node_reg,SIZE` -- a self-referencing advance (same register in and out).
    5. `lui`/`sw` resolving `QUEUE_TAIL_ADDR` whose own *source* register is that same advanced
       `node_reg` -- not merely a store that happens to target `QUEUE_TAIL_ADDR` from some unrelated
       register."""
    words = list(exeinfo.decode_words(
        code[helper_addr - header.t_addr : helper_addr - header.t_addr + 4 * window], helper_addr))

    tail_load_site = node_reg = None
    start = None
    for i, (v, instr) in enumerate(words):
        if i == 0 or not instr.isValid() or instr.getOpcodeName() != "lw":
            continue
        prev = words[i - 1][1]
        if not (prev.isValid() and prev.getOpcodeName() == "lui"):
            continue
        resolved = ((prev.getImmediate() << 16) + instr.getProcessedImmediate()) & 0xFFFFFFFF
        if resolved == QUEUE_TAIL_ADDR:
            tail_load_site, node_reg, start = v, _reg(instr, "rt"), i + 1
            break
    if start is None:
        return EnqueueHelper(helper_addr, None, None, 0, None, None)

    if start >= len(words) or not words[start][1].isValid() \
            or words[start][1].getOpcodeName() != "addiu" or _reg(words[start][1], "rs") != 0:
        return EnqueueHelper(helper_addr, None, tail_load_site, 0, None, None)
    sel_instr = words[start][1]
    selector, selector_reg = sel_instr.getProcessedImmediate(), _reg(sel_instr, "rt")

    idx = start + 1
    if idx >= len(words):
        return EnqueueHelper(helper_addr, None, tail_load_site, 0, None, None)
    store_instr = words[idx][1]
    if not (store_instr.isValid() and store_instr.getOpcodeName() == "sw"
            and _reg(store_instr, "rt") == selector_reg and _reg(store_instr, "rs") == node_reg
            and store_instr.getProcessedImmediate() == 0):
        return EnqueueHelper(helper_addr, None, tail_load_site, 0, None, None)  # never committed
    idx += 1

    arg_store_count = 0
    last_offset = 0
    while idx < len(words):
        instr = words[idx][1]
        if not (instr.isValid() and instr.getOpcodeName() == "sw" and _reg(instr, "rs") == node_reg
                and instr.getProcessedImmediate() > last_offset):
            break
        last_offset = instr.getProcessedImmediate()
        arg_store_count += 1
        idx += 1
    if arg_store_count == 0:
        return EnqueueHelper(helper_addr, selector, tail_load_site, 0, None, None)

    if idx >= len(words):
        return EnqueueHelper(helper_addr, selector, tail_load_site, arg_store_count, None, None)
    adv_instr = words[idx][1]
    if not (adv_instr.isValid() and adv_instr.getOpcodeName() == "addiu"
            and _reg(adv_instr, "rs") == node_reg and _reg(adv_instr, "rt") == node_reg):
        return EnqueueHelper(helper_addr, selector, tail_load_site, arg_store_count, None, None)
    node_size = adv_instr.getProcessedImmediate()
    idx += 1

    tail_store_site = None
    if idx + 1 < len(words):
        lui_instr, sw_instr = words[idx][1], words[idx + 1][1]
        if lui_instr.isValid() and lui_instr.getOpcodeName() == "lui" and sw_instr.isValid() \
                and sw_instr.getOpcodeName() == "sw" and _reg(sw_instr, "rs") == _reg(lui_instr, "rt") \
                and _reg(sw_instr, "rt") == node_reg:
            resolved = ((lui_instr.getImmediate() << 16) + sw_instr.getProcessedImmediate()) & 0xFFFFFFFF
            if resolved == QUEUE_TAIL_ADDR:
                tail_store_site = words[idx + 1][0]

    return EnqueueHelper(helper_addr, selector, tail_load_site, arg_store_count,
                          tail_store_site, node_size if tail_store_site is not None else None)


def find_enqueue_helpers(header: exeinfo.PsxExeHeader, code: bytes) -> list:
    """Every function anywhere in ROCK_NEO's resident code that loads the current queue-tail pointer
    (`QUEUE_TAIL_ADDR`) and writes a resolved constant selector into the new node's own `+0` field --
    found by scanning for the tail-load idiom itself (`lui`/`lw` resolving to `QUEUE_TAIL_ADDR`), so
    the *set* of helpers is itself derived from the binary, not a hardcoded address list.
    `0x8001D414`/`0x8001D440`/`0x8001D468` are expected to turn up with selectors 4/6/1, but this
    scan does not assume that list, it re-finds it."""
    words = list(exeinfo.decode_words(code, header.t_addr))
    hits = {}
    for i in range(1, len(words)):
        v, instr = words[i]
        v_prev, instr_prev = words[i - 1]
        if not (instr.isValid() and instr.getOpcodeName() == "lw"
                and instr_prev.isValid() and instr_prev.getOpcodeName() == "lui"
                and _reg(instr, "rs") == _reg(instr_prev, "rt")):
            continue
        resolved = ((instr_prev.getImmediate() << 16) + instr.getProcessedImmediate()) & 0xFFFFFFFF
        if resolved != QUEUE_TAIL_ADDR:
            continue
        helper_addr = find_enclosing_function_start(header, code, v_prev)
        if helper_addr is None or helper_addr in hits:
            continue
        eh = _decode_enqueue_helper(header, code, helper_addr)
        # only functions where every field of the straight-line enqueue idiom resolves -- a partial
        # match (e.g. a function that reads the tail pointer for some other reason, or advances it
        # through a shape this simple decoder can't follow) is reported as "not confirmed", not
        # guessed into this list.
        if eh.selector is not None and eh.node_size is not None and eh.tail_store_site is not None:
            hits[helper_addr] = eh
    return sorted(hits.values(), key=lambda eh: eh.helper_addr)


@dataclasses.dataclass
class InitialEnqueue:
    task_addr: int
    call_site: int | None
    helper_addr: int | None
    helper_selector: int | None
    file_index: int | None
    file_table_lba: int | None
    file_table_size: int | None
    file_name: str | None


def find_initial_enqueue(header: exeinfo.PsxExeHeader, code: bytes, task_addr: int,
                          enqueue_helpers: list, file_table_entries: list,
                          offs_to_name: dict) -> InitialEnqueue:
    """The initial task's own first enqueue call: whichever resolved `jal` inside `task_addr`'s
    function targets one of `enqueue_helpers`, with `resolve_arg_value` reading that call's own `$a0`
    (its delay slot -- `0x8001326C`'s call to `0x8001D440` supplies the file index there), joined
    against the file table and `disc.xml` for a name."""
    func_end = find_function_end(header, code, task_addr) or (task_addr + 0x400)
    calls = psyq_detect.find_calls(code[task_addr - header.t_addr : func_end - header.t_addr], task_addr)
    helper_by_addr = {eh.helper_addr: eh for eh in enqueue_helpers}
    call = next((c for c in calls if c.kind == "jal" and c.target in helper_by_addr), None)
    if call is None:
        return InitialEnqueue(task_addr, None, None, None, None, None, None, None)
    helper = helper_by_addr[call.target]
    file_index = resolve_arg_value(header, code, task_addr, func_end, call.caller, REG_A0)
    entry = next((e for e in file_table_entries if e.index == file_index), None) \
        if file_index is not None else None
    name = offs_to_name.get(entry.lba) if entry is not None else None
    return InitialEnqueue(
        task_addr, call.caller, helper.helper_addr, helper.selector, file_index,
        entry.lba if entry is not None else None, entry.size if entry is not None else None, name)


@dataclasses.dataclass
class NestedEnqueueCall:
    call_site: int                  # NESTED_ENQUEUE_CALL_SITE, in the initial task's own body
    call_target: int | None         # resolved jal target -- expected NESTED_ENQUEUE_HELPER_ADDR
    inner_call_site: int            # NESTED_ENQUEUE_INNER_CALL_SITE, inside that callee
    inner_call_target: int | None   # resolved jal target -- expected one of enqueue_helpers
    file_index: int | None          # inner_call_site's own delay-slot addiu immediate


def find_nested_enqueue_call(header: exeinfo.PsxExeHeader, code: bytes) -> NestedEnqueueCall:
    """Anchored decode of the initial task's earlier, nested enqueue call: the task's own body calls
    `NESTED_ENQUEUE_HELPER_ADDR` at `NESTED_ENQUEUE_CALL_SITE`, *before* its later direct enqueue
    (`find_initial_enqueue`'s own call site); that callee itself calls the real selector-6 enqueue
    helper at `NESTED_ENQUEUE_INNER_CALL_SITE`, whose own delay slot supplies the file index directly
    -- decoded fresh from both sites here, not asserted. A mismatch at either site reports `None` for
    that piece rather than guessing; `build_file_requests` only reports this as the first request once
    both resolve and the inner call actually targets a confirmed enqueue helper. The delay-slot `addiu`
    must actually target `$a0` -- the enqueue helper's own file-index argument register -- not merely
    be *some* `addiu $reg,$zero,N`; a destination redirected away from `$a0` reports `file_index` as
    unresolved rather than repeating the value from an unrelated register."""
    def _decode(addr, n=1):
        off = addr - header.t_addr
        return [instr for _v, instr in exeinfo.decode_words(code[off : off + 4 * n], addr)]

    (outer_instr,) = _decode(NESTED_ENQUEUE_CALL_SITE)
    call_target = (outer_instr.getInstrIndexAsVram()
                   if outer_instr.isValid() and outer_instr.getOpcodeName() == "jal" else None)

    inner_instr, delay_instr = _decode(NESTED_ENQUEUE_INNER_CALL_SITE, 2)
    inner_target = (inner_instr.getInstrIndexAsVram()
                    if inner_instr.isValid() and inner_instr.getOpcodeName() == "jal" else None)
    file_index = (delay_instr.getProcessedImmediate()
                  if delay_instr.isValid() and delay_instr.getOpcodeName() == "addiu"
                  and _reg(delay_instr, "rs") == 0 and _reg(delay_instr, "rt") == REG_A0 else None)

    return NestedEnqueueCall(NESTED_ENQUEUE_CALL_SITE, call_target,
                              NESTED_ENQUEUE_INNER_CALL_SITE, inner_target, file_index)


@dataclasses.dataclass
class FileRequestRow:
    order: int
    call_site: int
    index: int | None
    file_table_lba: int | None
    file_name: str | None


def build_file_requests(nested: "NestedEnqueueCall | None", initial: "InitialEnqueue | None",
                         enqueue_helpers: list, file_table_entries: list,
                         offs_to_name: dict) -> list:
    """The initial task's first two file requests, in program order: the nested enqueue at
    `NESTED_ENQUEUE_INNER_CALL_SITE` executes before the task's own direct enqueue
    (`InitialEnqueue.call_site`), even though the direct call's own site address is numerically lower
    in this one intermediate callee's case. The nested row is only reported once every link in
    `find_nested_enqueue_call`'s chain checks out (the outer call really reaches
    `NESTED_ENQUEUE_HELPER_ADDR`, the inner call really targets a confirmed enqueue helper, and the
    file index actually decoded) -- if it doesn't, this reports only the direct request, not a guess.
    Beyond these two, tracing further requests is left open (see docs/boot-flow.md)."""
    rows = []
    helper_addrs = {eh.helper_addr for eh in enqueue_helpers}
    if nested is not None and nested.call_target == NESTED_ENQUEUE_HELPER_ADDR \
            and nested.inner_call_target in helper_addrs and nested.file_index is not None:
        entry = next((e for e in file_table_entries if e.index == nested.file_index), None)
        rows.append(FileRequestRow(
            len(rows) + 1, nested.inner_call_site, nested.file_index,
            entry.lba if entry is not None else None,
            offs_to_name.get(entry.lba) if entry is not None else None))
    if initial is not None and initial.call_site is not None:
        rows.append(FileRequestRow(
            len(rows) + 1, initial.call_site, initial.file_index,
            initial.file_table_lba, initial.file_name))
    return rows


@dataclasses.dataclass
class ArchiveReadReader:
    reader_addr: int
    field_load_site: int | None
    field_offset: int | None
    forward_call_site: int | None
    forward_target: int | None


def find_archive_read_reader(header: exeinfo.PsxExeHeader, code: bytes, reader_addr: int,
                              request_ptr_addr: int, window: int = 96) -> ArchiveReadReader:
    """Anchored decode of the dispatcher's slot-6 reader (`0x8001BB4C`, the archive-read path): it
    reloads the current request pointer (`request_ptr_addr`), reads one
    field out of it, and forwards that value to another function -- every address below is read
    straight off the decoded instructions in `[reader_addr, reader_addr + 4*window)`."""
    words = list(exeinfo.decode_words(
        code[reader_addr - header.t_addr : reader_addr - header.t_addr + 4 * window], reader_addr))
    req_reg = field_load_site = field_offset = None
    for i, (v, instr) in enumerate(words):
        if not instr.isValid():
            continue
        if req_reg is None and instr.getOpcodeName() == "lw" and i > 0:
            _pv, prev = words[i - 1]
            if prev.isValid() and prev.getOpcodeName() == "lui":
                resolved = ((prev.getImmediate() << 16) + instr.getProcessedImmediate()) & 0xFFFFFFFF
                if resolved == request_ptr_addr:
                    req_reg = _reg(instr, "rt")
                    continue
        if req_reg is not None and field_load_site is None and instr.getOpcodeName() == "lw" \
                and _reg(instr, "rs") == req_reg and instr.getProcessedImmediate() != 0:
            field_load_site = v
            field_offset = instr.getProcessedImmediate()
            continue
        if field_load_site is not None and instr.getOpcodeName() == "jal":
            return ArchiveReadReader(reader_addr, field_load_site, field_offset, v,
                                      instr.getInstrIndexAsVram())
    return ArchiveReadReader(reader_addr, field_load_site, field_offset, None, None)


@dataclasses.dataclass
class RequestDispatchTrace:
    dispatcher_call_site: int | None       # main's own direct call to the dispatcher
    dispatcher_addr: int | None            # 0x8001C95C
    dispatch_table_addr: int | None        # 0x80087680, resolved via find_table_dispatch_calls
    reader_slots: dict                     # {slot_index: reader_addr} for the three known readers
    request_ptr_addr: int                  # 0x80098A84
    request_ptr_loaded_value: int | None   # the word actually present in the loaded image
    request_ptr_store_site: int | None     # the completing `sw`'s own address (not the `lui`'s)
    request_ptr_store_enclosing_fn: int | None
    queue_tail_addr: int                   # 0x800989A4
    queue_tail_store_site: int | None      # the completing `sw`'s own address
    thread_entry_table_addr: int | None    # 0x80080894, the second table #1 asked to be followed
    enqueue_helpers: list                  # [EnqueueHelper, ...], address order
    initial_enqueue: "InitialEnqueue | None"
    nested_enqueue: "NestedEnqueueCall | None"
    file_requests: list                    # [FileRequestRow, ...], program order
    archive_read_reader: "ArchiveReadReader | None"


def find_request_dispatch_trace(header: exeinfo.PsxExeHeader, data: bytes, code: bytes,
                                 dispatcher_addr: int, table_dispatches: list, reader_addrs: tuple,
                                 cd_init_helper_addr: int | None, file_table_entries: list,
                                 offs_to_name: dict) -> RequestDispatchTrace:
    """Traces the request queue itself, not just the dispatcher that reads it: CD init clears the
    queue and initializes its own head/tail pointers, but does not itself enqueue anything -- the
    initial task's own calls are what enqueue the first two requests, traced below. `main` calls the
    request dispatcher directly (an ordinary resolved
    `jal`); the dispatcher picks one of its readers through the resolved table dispatch
    `find_table_dispatch_calls` follows (`0x80087680`); `REQUEST_PTR_ADDR`/`QUEUE_TAIL_ADDR` are both
    initialized, in the CD-init helper, to the same freshly-built address (`_find_adjacent_lui_store`
    reports each completing `sw`'s own address, not the address-forming `lui`'s) -- an empty queue,
    head equal to tail, not a built request node; `find_enqueue_helpers` re-derives every function
    that then writes a constant selector through the tail pointer; `find_nested_enqueue_call`/
    `find_initial_enqueue` trace the initial task's own two enqueue calls, in the order they actually
    execute (`build_file_requests`), joined against the file table for names; `find_archive_read_
    reader` decodes the third reader (dispatcher slot 6) this pass had previously not tracked at all,
    which is why considering only two readers missed this whole path. This is a concrete trace, not a
    claim that no other reachable code writes a selector anywhere -- only that this is what this scan
    actually found."""
    dispatcher_call_site = None
    if dispatcher_addr is not None:
        main_calls = psyq_detect.find_calls(
            code[ROCKNEO_MAIN_ADDR - header.t_addr : header.pc0 - header.t_addr], ROCKNEO_MAIN_ADDR)
        dispatcher_call_site = next(
            (c.caller for c in main_calls if c.target == dispatcher_addr), None)

    dispatch_table_addr = None
    reader_slots = {}
    for td in table_dispatches:
        if find_enclosing_function_start(header, code, td.call_site) != dispatcher_addr:
            continue  # a different function's own table dispatch that happens to read the same
                       # underlying array at a different starting offset (verified: 0x8001B884
                       # dispatches through 0x80087670, four slots earlier than this dispatcher's
                       # own 0x80087680, and its entries include the same readers) -- not this
                       # dispatcher's own call.
        if any(e in reader_addrs for e in td.entries):
            dispatch_table_addr = td.table_addr
            reader_slots = {i: e for i, e in enumerate(td.entries) if e in reader_addrs}
            break

    loaded_value = read_word(header, data, REQUEST_PTR_ADDR)

    request_ptr_store_site = queue_tail_store_site = None
    request_ptr_store_fn = None
    if cd_init_helper_addr is not None:
        region_end = find_function_end(header, code, cd_init_helper_addr) or (cd_init_helper_addr + 0x200)
        _lui1, request_ptr_store_site = _find_adjacent_lui_store(
            header, code, cd_init_helper_addr, region_end, REQUEST_PTR_ADDR)
        _lui2, queue_tail_store_site = _find_adjacent_lui_store(
            header, code, cd_init_helper_addr, region_end, QUEUE_TAIL_ADDR)
        if request_ptr_store_site is not None:
            request_ptr_store_fn = find_enclosing_function_start(header, code, request_ptr_store_site)

    thread_entry_table_addr = next(
        (td.table_addr for td in table_dispatches if td.table_addr == 0x80080894), None)

    enqueue_helpers = find_enqueue_helpers(header, code)
    initial_enqueue = find_initial_enqueue(
        header, code, INITIAL_TASK_ADDR, enqueue_helpers, file_table_entries, offs_to_name)
    nested_enqueue = find_nested_enqueue_call(header, code)
    file_requests = build_file_requests(
        nested_enqueue, initial_enqueue, enqueue_helpers, file_table_entries, offs_to_name)

    archive_reader_addr = reader_slots.get(6)
    archive_read_reader = (
        find_archive_read_reader(header, code, archive_reader_addr, REQUEST_PTR_ADDR)
        if archive_reader_addr is not None else None)

    return RequestDispatchTrace(
        dispatcher_call_site, dispatcher_addr, dispatch_table_addr, reader_slots,
        REQUEST_PTR_ADDR, loaded_value, request_ptr_store_site, request_ptr_store_fn,
        QUEUE_TAIL_ADDR, queue_tail_store_site, thread_entry_table_addr,
        enqueue_helpers, initial_enqueue, nested_enqueue, file_requests, archive_read_reader)


# --- the chunk-tail ring, separate from the 11 chunk types -----------------------------------------

CHUNK_RING_INDEX_SITE = 0x8001C740   # lui/lw resolving to the persistent ring-index address
CHUNK_RING_BYTES_FOLD_SITE = 0x8001C748  # lui/addiu self-fold resolving to the ring's byte array
CHUNK_RING_SLOT_CLEAR_SITE = 0x8001C758  # sb $zero, ring_bytes[index] -- the just-processed slot's
                                           # own status is cleared here, before the index advances
CHUNK_RING_WRAP_CHECK_SITE = 0x8001C764   # addiu $v0,$zero,N -- the ring's own wrap-check constant
CHUNK_RING_BOOLEAN_TEST_SITE = 0x8001D0B0  # a second, separate consumer: an `lbu` from the ring
                                             # array immediately tested by a branch -- evidence this
                                             # is a boolean per-slot flag, never a dispatch index

# The resident *producer* of a nonzero ring status. It lives right after CHUNK_RING_BOOLEAN_TEST_SITE,
# in the very same resident routine, not outside the scanned executable.
CHUNK_RING_PRODUCER_BASE_SITE = 0x8001D0B4       # lui/addiu folding the ring base into $s1
CHUNK_RING_PRODUCER_INDEX_LOAD_SITE = 0x8001D138  # lui/lw resolving the producer's own persistent
                                                    # index (separate from the consumer's ring_index_addr)
CHUNK_RING_PRODUCER_STATUS_SITE = 0x8001D140      # addiu $v1,$zero,1 -- the nonzero status constant
CHUNK_RING_PRODUCER_INDEX_ADD_SITE = 0x8001D144   # addu -- ring base ($s1) + producer index
CHUNK_RING_PRODUCER_STORE_SITE = 0x8001D148       # sb -- the nonzero write itself
CHUNK_RING_PRODUCER_WRAP_CHECK_SITE = 0x8001D154  # addiu $v1,$zero,N -- the producer's own wrap-check
                                                    # constant (advances the index modulo this)

CHUNK_S6_INIT_SITE = 0x8001BCC8      # where $s6 is set to its comparison constant
CHUNK_RING_COMPARE_SITE = 0x8001C79C  # the branch comparing the just-read ring byte against $s6
CHUNK_OTHER_PREDECESSOR_CALL_SITE = 0x8001C7BC  # a *different* predecessor of the shared epilogue --
                                                  # not an alternative outcome of the s6 comparison
CHUNK_TRANSFER_STATE_START = 0x8001C2AC   # the payload-transfer state's own start (manual: this pass
                                            # only confirms it decodes as valid code, not its full shape)
CHUNK_TRANSFER_BULK_CALL = 0x8001C2D0
CHUNK_TRANSFER_BYTE_COPY_START = 0x8001C30C  # manual: same as transfer_state_start


@dataclasses.dataclass
class ChunkRingProducer:
    base_site: int
    base_matches_ring: bool       # CHUNK_RING_PRODUCER_BASE_SITE's own fold resolves to the same
                                    # ring_bytes_addr the consumer side uses -- the same ring, not a
                                    # coincidentally similar one
    index_addr: int | None        # CHUNK_RING_PRODUCER_INDEX_LOAD_SITE's own resolved address --
                                    # decoded independently; NOT verified to be the register
                                    # writes_status's own address-add actually uses (manual, not
                                    # checked by --check)
    status_site: int
    status_value: int | None      # the constant CHUNK_RING_PRODUCER_STATUS_SITE writes
    store_site: int
    writes_status: bool           # ring base participates in the address add, and that add's own
                                    # result register is the store's base -- chained through the
                                    # same registers as base_matches_ring/status_value. Does NOT
                                    # check that the add's *other* operand is index_addr's loaded
                                    # register (manual, see index_addr)
    wrap_size: int | None         # CHUNK_RING_PRODUCER_WRAP_CHECK_SITE's own immediate, decoded
                                    # independently -- NOT itself linked into an increment/store/
                                    # wrap-branch chain on the producer index (manual, not checked
                                    # by --check); not the producer's checked modulus


def find_chunk_ring_producer(header: exeinfo.PsxExeHeader, code: bytes,
                              ring_bytes_addr: int | None) -> ChunkRingProducer:
    """Anchored check for the resident nonzero-status producer: it decodes the real write rather than
    asserting one exists. `CHUNK_RING_PRODUCER_BASE_SITE` folds the *same* ring base
    `find_chunk_tail_ring` resolves into `$s1`; `CHUNK_RING_PRODUCER_STATUS_SITE` sets a register to
    `1`; `writes_status` requires the ring base to participate in `CHUNK_RING_PRODUCER_INDEX_ADD_SITE`'s
    own address addition and that add's own result register to be `CHUNK_RING_PRODUCER_STORE_SITE`'s
    own store base -- ring base -> address add -> status store, chained through the same registers.

    This does **not** additionally verify that the add's *other* operand is the register
    `CHUNK_RING_PRODUCER_INDEX_LOAD_SITE` actually loads, so `index_addr` (that site's own resolved
    address) is reported independently, not linked into the `writes_status` chain -- manual, not
    checked. Likewise `CHUNK_RING_PRODUCER_WRAP_CHECK_SITE`'s own immediate (`wrap_size`) is decoded
    fresh, the same idiom as `find_chunk_tail_ring`'s `ring_size`, but is not itself chained through an
    increment/store/wrap-branch on the producer index -- that the index is incremented, stored back,
    and wrapped modulo this immediate is manual, not established by any check here."""
    def _decode(addr, n=1):
        off = addr - header.t_addr
        return [instr for _v, instr in exeinfo.decode_words(code[off : off + 4 * n], addr)]

    base_lui, base_addiu = _decode(CHUNK_RING_PRODUCER_BASE_SITE, 2)
    producer_base = None
    if base_lui.isValid() and base_lui.getOpcodeName() == "lui" and base_addiu.isValid() \
            and base_addiu.getOpcodeName() == "addiu" and _reg(base_addiu, "rs") == _reg(base_lui, "rt"):
        producer_base = ((base_lui.getImmediate() << 16) + base_addiu.getProcessedImmediate()) & 0xFFFFFFFF
    base_matches_ring = (producer_base is not None and ring_bytes_addr is not None
                          and producer_base == ring_bytes_addr)
    base_reg = _reg(base_addiu, "rt") if base_addiu.isValid() else None

    idx_lui, idx_lw = _decode(CHUNK_RING_PRODUCER_INDEX_LOAD_SITE, 2)
    index_addr = None
    if idx_lui.isValid() and idx_lui.getOpcodeName() == "lui" and idx_lw.isValid() \
            and idx_lw.getOpcodeName() == "lw" and _reg(idx_lw, "rs") == _reg(idx_lui, "rt"):
        index_addr = ((idx_lui.getImmediate() << 16) + idx_lw.getProcessedImmediate()) & 0xFFFFFFFF

    (status_instr,) = _decode(CHUNK_RING_PRODUCER_STATUS_SITE)
    status_value = (status_instr.getProcessedImmediate()
                     if status_instr.isValid() and status_instr.getOpcodeName() == "addiu"
                     and _reg(status_instr, "rs") == 0 else None)
    status_reg = _reg(status_instr, "rt") if status_instr.isValid() else None

    (add_instr,) = _decode(CHUNK_RING_PRODUCER_INDEX_ADD_SITE)
    (store_instr,) = _decode(CHUNK_RING_PRODUCER_STORE_SITE)
    writes_status = bool(
        base_matches_ring and status_reg is not None
        and add_instr.isValid() and add_instr.getOpcodeName() == "addu"
        and base_reg in (_reg(add_instr, "rs"), _reg(add_instr, "rt"))
        and store_instr.isValid() and store_instr.getOpcodeName() == "sb"
        and _reg(store_instr, "rt") == status_reg and _reg(store_instr, "rs") == _reg(add_instr, "rd")
        and store_instr.getProcessedImmediate() == 0)

    (wrap_instr,) = _decode(CHUNK_RING_PRODUCER_WRAP_CHECK_SITE)
    wrap_size = (wrap_instr.getProcessedImmediate()
                 if wrap_instr.isValid() and wrap_instr.getOpcodeName() == "addiu"
                 and _reg(wrap_instr, "rs") == 0 else None)

    return ChunkRingProducer(
        CHUNK_RING_PRODUCER_BASE_SITE, base_matches_ring, index_addr,
        CHUNK_RING_PRODUCER_STATUS_SITE, status_value,
        CHUNK_RING_PRODUCER_STORE_SITE, writes_status, wrap_size)


@dataclasses.dataclass
class ChunkTailRing:
    ring_index_addr: int | None
    ring_bytes_addr: int | None
    ring_size: int | None
    slot_cleared_before_advance: bool   # CHUNK_RING_SLOT_CLEAR_SITE really zeroes a ring byte
    slot_tested_as_boolean: bool        # CHUNK_RING_BOOLEAN_TEST_SITE reads a ring byte and directly
                                          # branches on it -- never uses it as a table index
    producer: "ChunkRingProducer"       # the resident nonzero-status writer
    s6_value: int | None
    compare_site: int
    loop_back_target: int | None
    fallthrough_target: int | None
    other_predecessor_call_target: int | None
    transfer_state_start: int
    transfer_bulk_call: int
    transfer_bulk_target: int | None
    transfer_byte_copy_start: int


def find_chunk_tail_ring(header: exeinfo.PsxExeHeader, code: bytes) -> ChunkTailRing:
    """The ring the archive chunk walker clears/advances after each buffered sector -- covering
    payload sectors as well as headers, not only "one slot per chunk header" -- kept explicitly
    separate from the unrelated 11-entry chunk-*type* dispatch table (`ARCHIVE_DISPATCH_TABLE_ADDR`):
    these are two different tables of two different sizes, not one 11-entry-per-type array. Every
    value below is decoded fresh from the cited site, never returned as a bare module constant, so
    that mutating the real wrap-check immediate changes `ring_size` along with it and the check can
    actually detect drift: `ring_index_addr`/`ring_bytes_addr` are the
    resolved addresses the `lui`/`lw` and `lui`/`addiu` folds at `CHUNK_RING_INDEX_SITE`/
    `CHUNK_RING_BYTES_FOLD_SITE` actually compute; `ring_size` is `CHUNK_RING_WRAP_CHECK_SITE`'s own
    `addiu $x,$zero,N` immediate, decoded directly -- change that immediate and this changes with it.

    `slot_cleared_before_advance`/`slot_tested_as_boolean` are the anchored evidence for what a ring
    slot holds: `CHUNK_RING_SLOT_CLEAR_SITE` is a plain `sb $zero,...` (a slot's status zeroed, not a
    chunk-type byte being overwritten), and the one other resident *consumer* this pass finds
    (`CHUNK_RING_BOOLEAN_TEST_SITE`) loads a slot and immediately branches on it as a boolean -- it is
    never used as an index into a dispatch table anywhere this pass can see. `producer`
    (`find_chunk_ring_producer`) is the resident *producer* side, in the very same routine as
    `CHUNK_RING_BOOLEAN_TEST_SITE`; this decodes that write directly rather than asserting its
    existence. Together these are the basis for calling a ring slot a per-slot *status* flag a
    producer/consumer pair hands back and forth, not each next chunk header's own *type* byte (the
    type byte instead comes from the archive header itself and drives the unrelated 11-entry table).

    `s6_value` comes from the constant-init instruction at `CHUNK_S6_INIT_SITE`; `loop_back_target`/
    `fallthrough_target` are the real taken/untaken destinations of the comparison at
    `CHUNK_RING_COMPARE_SITE`. `other_predecessor_call_target` is `CHUNK_OTHER_PREDECESSOR_CALL_SITE`'s
    own resolved call target -- a different, unrelated predecessor reaching the same epilogue, not the
    comparison's other outcome. The payload-transfer state is a separate mechanism, documented here
    only because it lives in the same handler: `transfer_bulk_target` is decoded from
    `CHUNK_TRANSFER_BULK_CALL`'s own `jal`; `transfer_state_start`/`transfer_byte_copy_start` are named
    sites this pass has not independently derived beyond confirming they decode as real instructions
    -- (manual, not further checked by `--check`)."""
    def _decode_one(addr):
        off = addr - header.t_addr
        return list(exeinfo.decode_words(code[off : off + 4], addr))[0][1]

    def _decode_n(addr, n):
        off = addr - header.t_addr
        return [instr for _v, instr in exeinfo.decode_words(code[off : off + 4 * n], addr)]

    idx_lui, idx_lw = _decode_n(CHUNK_RING_INDEX_SITE, 2)
    ring_index_addr = None
    if idx_lui.isValid() and idx_lui.getOpcodeName() == "lui" and idx_lw.isValid() \
            and idx_lw.getOpcodeName() == "lw" and _reg(idx_lw, "rs") == _reg(idx_lui, "rt"):
        ring_index_addr = ((idx_lui.getImmediate() << 16) + idx_lw.getProcessedImmediate()) & 0xFFFFFFFF

    bytes_lui, bytes_addiu = _decode_n(CHUNK_RING_BYTES_FOLD_SITE, 2)
    ring_bytes_addr = None
    if bytes_lui.isValid() and bytes_lui.getOpcodeName() == "lui" and bytes_addiu.isValid() \
            and bytes_addiu.getOpcodeName() == "addiu" and _reg(bytes_addiu, "rs") == _reg(bytes_lui, "rt"):
        ring_bytes_addr = ((bytes_lui.getImmediate() << 16)
                            + bytes_addiu.getProcessedImmediate()) & 0xFFFFFFFF

    clear_instr = _decode_one(CHUNK_RING_SLOT_CLEAR_SITE)
    slot_cleared_before_advance = (clear_instr.isValid() and clear_instr.getOpcodeName() == "sb"
                                    and _reg(clear_instr, "rt") == 0)

    wrap_instr = _decode_one(CHUNK_RING_WRAP_CHECK_SITE)
    ring_size = (wrap_instr.getProcessedImmediate()
                 if wrap_instr.isValid() and wrap_instr.getOpcodeName() == "addiu"
                 and _reg(wrap_instr, "rs") == 0 else None)

    test_window = _decode_n(CHUNK_RING_BOOLEAN_TEST_SITE, 6)
    slot_tested_as_boolean = False
    if test_window and test_window[0].isValid() and test_window[0].getOpcodeName() == "lbu":
        dest = _reg(test_window[0], "rt")
        for instr in test_window[1:]:
            if instr.isValid() and instr.isBranch() \
                    and dest in (_reg(instr, "rs"), _reg(instr, "rt")):
                slot_tested_as_boolean = True
                break

    s6_instr = _decode_one(CHUNK_S6_INIT_SITE)
    s6_value = s6_instr.getProcessedImmediate() if s6_instr.isValid() else None

    cmp_instr = _decode_one(CHUNK_RING_COMPARE_SITE)
    loop_back_target = (cmp_instr.getBranchVramGeneric()
                         if cmp_instr.isValid() and cmp_instr.isBranch() else None)
    fallthrough_target = CHUNK_RING_COMPARE_SITE + 8  # past the branch's own delay slot

    calls = psyq_detect.find_calls(
        code[CHUNK_OTHER_PREDECESSOR_CALL_SITE - header.t_addr : CHUNK_OTHER_PREDECESSOR_CALL_SITE - header.t_addr + 8],
        CHUNK_OTHER_PREDECESSOR_CALL_SITE)
    other_predecessor_call_target = next((c.target for c in calls if c.kind == "jal"), None)

    bulk_instr = _decode_one(CHUNK_TRANSFER_BULK_CALL)
    transfer_bulk_target = (bulk_instr.getInstrIndexAsVram()
                             if bulk_instr.isValid() and bulk_instr.getOpcodeName() == "jal" else None)

    producer = find_chunk_ring_producer(header, code, ring_bytes_addr)

    return ChunkTailRing(
        ring_index_addr, ring_bytes_addr, ring_size,
        slot_cleared_before_advance, slot_tested_as_boolean, producer, s6_value,
        CHUNK_RING_COMPARE_SITE, loop_back_target, fallthrough_target,
        other_predecessor_call_target, CHUNK_TRANSFER_STATE_START, CHUNK_TRANSFER_BULK_CALL,
        transfer_bulk_target, CHUNK_TRANSFER_BYTE_COPY_START)


# --- CdIntToPos call-site chain, sync vs. async -----------------------------------------------------


@dataclasses.dataclass
class CdIntToPosCall:
    caller: int
    classification: str   # "table_lba" (unmodified table lba field), "table_lba_plus_masked_offset"
                            # (an and-masked request field added to the table lba), or "unresolved"
                            # (the argument's producer is not one of the two recognized shapes --
                            # e.g. a request-struct field read through a runtime-loaded pointer,
                            # whose own value this static pass cannot establish)


def _find_reaching_def(header: exeinfo.PsxExeHeader, code: bytes, func_start: int, before_addr: int,
                        reg: int):
    """The single `(vaddr, instr)` that reaches `before_addr` as `reg`'s last definition, CFG-aware
    over `_build_local_cfg`'s approximate graph -- unlike `resolve_arg_value` (which resolves a
    *value*), this returns the defining *instruction itself*, so a caller can inspect its shape. A
    join where different predecessors carry different definitions (or no definition, or none at
    all) returns `None` rather than guessing -- a `CdIntToPos` argument is only called "offset-adjusted"
    when a masked value is actually proven to reach the call, not merely because *any* `and` appears
    somewhere earlier in the enclosing function. Like
    `resolve_arg_value`, every node that is itself the delay slot of a `jal`/`jalr` clobbers any
    definition reaching it -- a callee is free to overwrite any caller-saved register the instant its
    own delay slot finishes -- so a definition from before an intervening call never survives past it
    here either (counterexample #3: without this, a definition made before a call could incorrectly
    still "reach" a read made after it)."""
    words, succ, pred = _build_local_cfg(header, code, func_start, before_addr + 4)
    idx_of = {v: i for i, (v, _) in enumerate(words)}
    if before_addr not in idx_of:
        return None
    NO_DEF, DISAGREE, CLOBBERED = object(), object(), object()
    delay_slot_of_call = set()
    for i, (v, instr) in enumerate(words):
        if instr.isValid() and instr.getOpcodeName() in ("jal", "jalr") and i + 1 < len(words):
            delay_slot_of_call.add(words[i + 1][0])
    def_out = {}
    q = collections.deque([func_start])
    in_q = {func_start}
    while q:
        addr = q.popleft()
        in_q.discard(addr)
        v, instr = words[idx_of[addr]]
        preds = pred.get(addr, ())
        if addr == func_start or not preds:
            in_val = NO_DEF
        else:
            vals = {def_out.get(p, NO_DEF) for p in preds}
            in_val = next(iter(vals)) if len(vals) == 1 else DISAGREE
        if v in delay_slot_of_call:
            out_val = CLOBBERED
        elif instr.isValid() and _writes_reg(instr, reg):
            out_val = (v, instr)
        else:
            out_val = in_val
        if def_out.get(addr, "_SENTINEL") != out_val:
            def_out[addr] = out_val
            for s in succ.get(addr, ()):
                if s not in in_q:
                    q.append(s)
                    in_q.add(s)
    preds = pred.get(before_addr, ())
    if not preds:
        return None
    vals = {def_out.get(p, NO_DEF) for p in preds}
    result = next(iter(vals)) if len(vals) == 1 else DISAGREE
    return None if result in (NO_DEF, DISAGREE, CLOBBERED) else result


def _resolves_table_lba_load(instr) -> bool:
    """Whether `instr`'s own immediate matches an unmodified read of the file table's `lba` field
    (offset 0) -- structurally, the completing `lw`'s immediate equaling the table's low half. This
    alone is *not* enough to classify a load as the real table access: a load from a coincidentally
    matching but unrelated base with the same low offset would pass this check too. Callers must
    additionally confirm the base register's own provenance with `_traces_to_file_table_hi`
    (counterexample #4) before treating a hit here as the genuine table-lba load."""
    return (instr.isValid() and instr.getOpcodeName() == "lw"
            and instr.getProcessedImmediate() == (FILE_TABLE_ADDR & 0xFFFF))


def _traces_to_file_table_hi(header: exeinfo.PsxExeHeader, code: bytes, func_start: int,
                              before_addr: int, reg: int) -> bool:
    """Whether `reg`'s reaching definition at `before_addr` (`_find_reaching_def`) traces back to a
    real `lui $x,hi(FILE_TABLE_ADDR)` -- directly, or through one `addu` combining it with a runtime
    index, the same two-step idiom `file_table_refs`'s own base construction uses. Counterexample #4:
    `_resolves_table_lba_load` alone only checks the completing load's own immediate, never the base
    it was actually computed from; this closes that gap with a nested reaching-definition check on
    the base register itself."""
    hi = FILE_TABLE_ADDR >> 16
    d = _find_reaching_def(header, code, func_start, before_addr, reg)
    if d is None:
        return False
    def_v, def_instr = d
    if def_instr.isValid() and def_instr.getOpcodeName() == "lui" and def_instr.getImmediate() == hi:
        return True
    if def_instr.isValid() and def_instr.getOpcodeName() == "addu":
        for operand in (_reg(def_instr, "rs"), _reg(def_instr, "rt")):
            operand_def = _find_reaching_def(header, code, func_start, def_v, operand)
            if operand_def is not None and operand_def[1].isValid() \
                    and operand_def[1].getOpcodeName() == "lui" and operand_def[1].getImmediate() == hi:
                return True
    return False


def classify_cd_int_to_pos_calls(header: exeinfo.PsxExeHeader, code: bytes, target: int,
                                  bounds: list) -> list:
    """Every call site targeting the symbol-identified `CdIntToPos`, each classified by tracing
    `$a0`'s actual reaching definition (`_find_reaching_def`), not by whether some `and` happens to
    appear anywhere earlier in the enclosing function. A definition that is itself the table-lba
    load is `table_lba`; one that is an `addu` combining that same table-lba load with an
    `and`-masked operand (traced one level further back on both of the `addu`'s own operands) is
    `table_lba_plus_masked_offset`; anything else -- including a join, a missing definition, or (the
    real, verified case) a request-struct field read through the runtime-loaded pointer at
    `0x80098A84`, whose own value this static pass does not establish -- is honestly `unresolved`.
    Verified against all four real call sites: `0x8001CCE8`/`0x8001D020` are `table_lba`;
    `0x8001BA24` is `table_lba_plus_masked_offset`; `0x8001C8CC` is `unresolved` -- its argument is a
    request-struct field read through a runtime-loaded pointer, not an unmodified table lba. A
    `table_lba` classification additionally requires `_traces_to_file_table_hi` to confirm the
    completing load's own base register was actually built from `FILE_TABLE_ADDR`'s `hi` half
    (counterexample #4) -- the immediate-only check in `_resolves_table_lba_load` is not enough by
    itself."""
    calls = sorted(c.caller for c in psyq_detect.find_calls(code, header.t_addr) if c.target == target)
    results = []
    for call in calls:
        func_start = enclosing_function(bounds, call) or max(header.t_addr, call - 400)
        d = _find_reaching_def(header, code, func_start, call, REG_A0)
        classification = "unresolved"
        if d is not None:
            def_v, def_instr = d

            def _is_table(d):
                return (d is not None and _resolves_table_lba_load(d[1])
                        and _traces_to_file_table_hi(header, code, func_start, d[0], _reg(d[1], "rs")))

            if _is_table(d):
                classification = "table_lba"
            elif def_instr.isValid() and def_instr.getOpcodeName() == "addu":
                rs, rt = _reg(def_instr, "rs"), _reg(def_instr, "rt")
                op_rs = _find_reaching_def(header, code, func_start, def_v, rs)
                op_rt = _find_reaching_def(header, code, func_start, def_v, rt)

                def _is_masked(d):
                    return d is not None and d[1].isValid() and d[1].getOpcodeName() == "and"

                if (_is_table(op_rs) and _is_masked(op_rt)) or (_is_table(op_rt) and _is_masked(op_rs)):
                    classification = "table_lba_plus_masked_offset"
        results.append(CdIntToPosCall(call, classification))
    return results


# --- the SUPPORT-shaped resident table: a buffer choice, not an overlay entry ----------------------

SCRATCH_SUPPORT_ADDR = 0x1F800070  # where main() stashes the table's selected entry


@dataclasses.dataclass
class SupportTable:
    consumer_site: int | None    # where main() forms the table's own address (0x80011E40)
    table_addr: int | None       # the table's own address (0x800806EC)
    entries: list                # its plausible-VRAM-pointer run, in order
    support_index: int | None    # which entry (if any) falls inside OVERLAY_RANGES["support"]
    scratch_store_addr: int | None    # where main() stores the selected entry to SCRATCH_SUPPORT_ADDR
    scratch_total_refs: int      # every absolute-reference completion to SCRATCH_SUPPORT_ADDR,
                                   # anywhere in ROCK_NEO's resident code (address formation and
                                   # real loads/stores both counted)
    scratch_loadstore_refs: int  # the subset of those that are an actual lw/sw (not just forming
                                   # the address to pass elsewhere, e.g. as a call argument)
    scratch_example_consumer: int | None  # 0x8001458C: a real read of SCRATCH_SUPPORT_ADDR feeding
                                            # writes into what looks like a graphics-packet struct
                                            # (0x800145B8/0x800145C4) -- reported as one illustrative
                                            # site, not "the" confirmed consumer (see docstring: this
                                            # sits in a different function than main()'s own store,
                                            # with at least one other store to the same slot
                                            # in between, so which write it actually observes at
                                            # runtime is not established here)


def find_support_table(header: exeinfo.PsxExeHeader, data: bytes, main_blob, bounds: list) -> SupportTable:
    """Follows the data-held table at `0x800806EC` (referenced from `0x80011E40`) all the way through
    to its real consumers, rather than stopping at an unconfirmed call that merely happens to follow
    the store. Scoped to `main`'s own already-derived function bounds (not a hardcoded address -- only
    `FILE_TABLE_ADDR`'s `hi` half, itself an established fact, seeds the scan) to avoid the dozens of
    unrelated same-`hi` resident-data references elsewhere. Reads the table as a run of plausible
    VRAM pointers (`0x80000000`-`0x80200000`), stopping at the first word that doesn't look like one
    (6 entries; the next word is an embedded ASCII string, not a 7th pointer).

    The selected entry is stashed at a fixed scratchpad address, `SCRATCH_SUPPORT_ADDR`
    (`0x1F800070`). That address is *not* dedicated to this one selection: `find_absolute_refs`
    finds dozens of completions to it scattered across a huge address range of ROCK_NEO's resident
    code (most forming the address to pass elsewhere, not accessing it directly) -- consistent with
    it being a generic, widely shared scratchpad slot (a staging pointer many unrelated call sites
    reuse), not a table built specifically for this selection. One real, illustrative consumer sits
    close to the table-selection code in address order and does look plausible (a read feeding
    graphics-packet-shaped field writes) -- but it is in a *different* function from main()'s own
    store, with at least one unrelated store to the same slot in between, so this pass reports it as
    one example, not a proven consumer: which write it actually observes at runtime needs the
    dynamic trace, not more static scanning of a heavily-reused fixed address.

    Conclusion this pass *can* support statically: every one of the three table rows shares the
    identical column-0 value (`0x801B8000`), and the one confirmed nearby access (`0x8001458C`)
    treats the loaded pointer purely as a data base for individual field writes (`sb`), never as a
    `jalr`/`jr` target -- i.e. this is used as a *buffer choice*, not a call mechanism. See
    `find_table_dispatch_calls`/the bounded overlay-VRAM search below for the actual overlay-entry
    question."""
    main_fn_bounds = enclosing_function(bounds, ROCKNEO_MAIN_ADDR)
    fn = next((b for b in bounds if b[0] == main_fn_bounds), None)
    if fn is None:
        return SupportTable(None, None, [], None, None, 0, 0, None)
    lo, hi = fn
    words = list(exeinfo.decode_words(main_blob.data[lo - main_blob.base : hi - main_blob.base], lo))
    hi_half = FILE_TABLE_ADDR >> 16
    candidates = [h for h in find_absolute_refs(words, hi_half, window=6)
                  if h.op == "addiu" and not (FILE_TABLE_ADDR <= h.resolved_addr < FILE_TABLE_ADDR + 0xC)]
    if not candidates:
        return SupportTable(None, None, [], None, None, 0, 0, None)
    site = candidates[0]
    entries = []
    for i in range(8):
        w = read_word(header, data, site.resolved_addr + i * 4)
        if w is None or not (0x80000000 <= w < 0x80200000):
            break
        entries.append(w)
    support_lo, support_hi = OVERLAY_RANGES["support"]
    support_index = next((i for i, w in enumerate(entries) if support_lo <= w < support_hi), None)

    scratch_hi = SCRATCH_SUPPORT_ADDR >> 16
    main_refs = find_absolute_refs(words, scratch_hi, window=6)
    scratch_store_addr = next(
        (r.site_vaddr for r in main_refs if r.op == "sw" and r.resolved_addr == SCRATCH_SUPPORT_ADDR), None)

    all_words = list(exeinfo.decode_words(
        code := (data[0x800 : 0x800 + header.t_size]), header.t_addr))
    all_refs = [r for r in find_absolute_refs(all_words, scratch_hi, window=6)
                if r.resolved_addr == SCRATCH_SUPPORT_ADDR]
    loadstore_refs = [r for r in all_refs if r.op not in ("addiu", "ori")]
    example_consumer = next((r.site_vaddr for r in loadstore_refs if r.op == "lw"
                              and r.site_vaddr not in (scratch_store_addr,)), None)

    return SupportTable(site.site_vaddr, site.resolved_addr, entries, support_index,
                         scratch_store_addr, len(all_refs), len(loadstore_refs), example_consumer)


HANDLER_HIT_WINDOW = 16  # bytes after a dispatch-table handler's own entry address still counted
                          # as "this handler's own write", not some unrelated later site


@dataclasses.dataclass
class OverlayEntrySearch:
    resolved_loads_in_range: list          # [(site, resolved_addr, range_name), ...] -- every hit
    near_handler_formations: list          # the subset within HANDLER_HIT_WINDOW bytes of a type-7/
                                             # type-8 chunk-dispatch handler's own entry address
                                             # (`archive_dispatch_table[7|8]`) -- an address-formation
                                             # proximity filter only, not a write/dataflow check
    other_range_hits: list                 # every other hit -- not shown to be related to those two
                                             # handlers, and not otherwise characterized here
    table_dispatch_entries_in_range: list  # [(call_site, entry, range_name), ...]
    resolved_indirect_calls_in_range: int  # resolved jalr_indirect/jr_indirect targets in OVERLAY_RANGES


def find_overlay_entry_search(main_blob, table_dispatches: list, dispatch_table: list) -> OverlayEntrySearch:
    """Bounded search for a real, statically provable stage/SHL/SUPPORT *entry* mechanism (as opposed
    to `find_support_table`'s buffer-choice table): reads of an overlay base or first words through
    data-held pointers (`psyq_detect.find_resolved_loads`, reused verbatim, not reimplemented, the
    same generic base-register resolver `find_calls` itself uses), any table-dispatch entry
    (`find_table_dispatch_calls`, the same following mechanism used elsewhere) that itself falls in
    `OVERLAY_RANGES`, and resolved indirect calls whose target lands there directly.

    Only 2 of the 7 resolved-load hits are actually tied to the type-7/type-8 handlers; the other 5
    are not. The two groups below are labeled by proximity alone, not by an *interpretation* (a
    handler's own "write" vs. "traversal") the underlying filter never actually checks --
    `HANDLER_HIT_WINDOW` is a
    proximity test on a hit's own site, not a check that the hit is a write or that it decodes the
    handler's own use at all; a different read/address-formation in that same 16-byte window would be
    labeled identically. `near_handler_formations`/`other_range_hits` are named for exactly what this
    pass checks -- proximity to a handler's own entry address, nothing more -- and every semantic
    reading below is explicitly manual, not asserted by the split itself.

    Both type-7/type-8 handlers turn out to live inside the same giant, already-merged function body
    as the chunk ring code (`0x8001BB4C`-`0x8001C7F0`, `dupes.build_functions`'s own segmentation --
    `enclosing_function` alone can't separate them), so `near_handler_formations` keeps only the hits
    whose own site sits within `HANDLER_HIT_WINDOW` bytes *after* `dispatch_table[7]` or
    `dispatch_table[8]` (the type-7/type-8 handler entry addresses themselves) -- real over ROCK_NEO:
    2 hits, both resolving to `0x8013B000`, each exactly the handler's own second instruction (site ==
    handler start + 4) -- consistent with the chunk loader computing a write address *into* the stage
    VRAM window right after entry (manual reading, not checked by `--check`: this pass confirms the
    proximity and the resolved address, not that the instruction is a write). `other_range_hits` is
    everything else -- real over ROCK_NEO: 5 hits, all resolving to `0x8013A000`/`0x8013A004` from
    code at/near `0x8003A67C` and `0x8003AC28` -- plausibly reading that address and traversing a
    pointer held there (again manual, not checked here), and this pass proves no producer/consumer
    link between the two groups (they are simply the two clusters `OVERLAY_RANGES` catches).
    `0x8013A000` is `docs/memory-map.md`'s stage-range `HED` data-chunk load address, for whichever
    caller finds that relevant.

    0 of the two real table dispatches this pass follows land in `OVERLAY_RANGES`; 0 resolved
    indirect calls target `OVERLAY_RANGES` directly. This is a scoped negative result, not a proof:
    `find_calls`/`find_resolved_loads` only ever report a *resolved* constant, so an unresolved
    indirect call elsewhere (this reachable set's own unresolved calls, an overlay payload's own
    code, or anything outside `main` entirely) remains genuinely open -- (manual, not ruled out by
    `--check`) -- see docs/boot-flow.md's "Open, for the dynamic trace"."""
    handler_starts = {dispatch_table[i] for i in (7, 8) if i < len(dispatch_table)}
    loads = psyq_detect.find_resolved_loads(main_blob.data, main_blob.base, address_math=True)
    hits = []
    for v, addr in loads:
        for name, (lo, hi) in OVERLAY_RANGES.items():
            if lo <= addr < hi:
                hits.append((v, addr, name))
                break

    def _in_a_handler(site):
        return any(start <= site < start + HANDLER_HIT_WINDOW for start in handler_starts)

    near_handler_formations = [h for h in hits if _in_a_handler(h[0])]
    other_range_hits = [h for h in hits if not _in_a_handler(h[0])]
    dispatch_hits = []
    for td in table_dispatches:
        for entry in td.entries:
            for name, (lo, hi) in OVERLAY_RANGES.items():
                if lo <= entry < hi:
                    dispatch_hits.append((td.call_site, entry, name))
    calls = psyq_detect.find_calls(main_blob.data, main_blob.base)
    indirect_hits = sum(
        1 for c in calls
        if c.kind in ("jalr_indirect", "jr_indirect")
        and any(lo <= c.target < hi for lo, hi in OVERLAY_RANGES.values()))
    return OverlayEntrySearch(sorted(hits), sorted(near_handler_formations), sorted(other_range_hits),
                               sorted(dispatch_hits), indirect_hits)


# --- disc.xml <-> file-table join --------------------------------------------------------------------


@dataclasses.dataclass
class FileTableEntry:
    index: int
    lba: int
    size: int
    first4: int


def read_file_table(header: exeinfo.PsxExeHeader, data: bytes, count: int = 248) -> list:
    entries = []
    for i in range(count):
        off = exeinfo.file_offset(header, FILE_TABLE_ADDR + i * 12)
        if off is None or off + 12 > len(data):
            break
        lba, size, first4 = struct.unpack_from("<III", data, off)
        entries.append(FileTableEntry(i, lba, size, first4))
    return entries


def parse_disc_xml(path: Path) -> dict:
    """`{lba: name}` for every `<file offs=... name=...>` entry in `extract/us/disc.xml`
    (mkpsxiso-project XML, `make extract`'s own output) -- `offs` is the LBA (docs/formats already
    establish this), so this is a plain join key against `FileTableEntry.lba`, nothing exotic."""
    root = ET.parse(path).getroot()
    return {int(el.attrib["offs"]): el.attrib["name"] for el in root.findall(".//file")}


@dataclasses.dataclass
class DiscXmlJoin:
    total: int
    matched: int
    unmatched: list  # [(index, lba, size), ...] -- table entries with no disc.xml file at that LBA


def join_disc_xml(entries: list, offs_to_name: dict) -> DiscXmlJoin:
    unmatched = [(e.index, e.lba, e.size) for e in entries if e.lba not in offs_to_name]
    return DiscXmlJoin(len(entries), len(entries) - len(unmatched), unmatched)


def parse_disc_xml_dummy(path: Path) -> dict | None:
    """`{sectors, offs}` for `extract/us/disc.xml`'s single `<dummy>` element (`make extract`'s own
    padding-track record) -- `None` if the XML has none."""
    root = ET.parse(path).getroot()
    el = root.find(".//dummy")
    if el is None:
        return None
    return {"sectors": int(el.attrib["sectors"]), "offs": int(el.attrib["offs"])}


@dataclasses.dataclass
class ZnullReconciliation:
    sector_size: int          # 2352, raw (not 2048) sector bytes -- config/disc.us.yaml
    pregap_sectors: int        # 150
    entry_lba: int              # the one file-table entry the disc.xml join can't match
    entry_size_bytes: int
    entry_size_sectors: int      # entry_size_bytes // sector_size -- only meaningful once
                                   # entry_size_divides_exactly is True
    entry_size_divides_exactly: bool        # entry_size_bytes % sector_size == 0
    track1_sectors: int
    bin_sectors: int
    dummy_offs: int
    dummy_sectors: int
    track1_plus_trailing_equals_bin: bool     # track1_sectors + entry_size_sectors == bin_sectors --
                                                # track 1 plus the zero-padding exactly accounts for
                                                # the whole BIN, no pregap arithmetic involved
    entry_plus_pregap_equals_dummy_sectors: bool  # entry_size_sectors + pregap == dummy_sectors --
                                                    # the file table's own span is ONE pregap short
                                                    # of disc.xml's <dummy> span, not the same number
    dummy_spans_to_end_of_bin: bool     # dummy_offs + dummy_sectors == bin_sectors
    entry_lba_minus_track1_sectors: int  # raw difference, reported without interpretation -- see
                                           # docstring: this pass does not establish why it holds


def find_znull_reconciliation(disc_config: dict, dummy: dict, unmatched: list) -> ZnullReconciliation | None:
    """The exact arithmetic behind the disc.xml join's one unmatched file-table entry (the ZNULL.DAT
    padding CLAUDE.md's "Key facts" already names). `tools/mkpsxiso/src/dumpsxiso/xmlwriter.cpp`'s
    `WriteXMLGap` writes its `<dummy offs=...>` attribute as the real start sector directly
    (`newelement->SetAttribute(xml::attrib::OFFSET, startSector)`, no pregap subtraction), and its
    file entries use the same raw coordinate (`entry.entryOffs.lsb`) -- there is no deliberate
    coordinate flip anywhere in the extractor. What this checks:
    - The size identity: the entry's own size divides into a whole number of raw sectors
      (`entry_size_sectors`, 15,750 not disc.xml's 15,900), and `track1_sectors + entry_size_sectors
      == bin_sectors` holds exactly (207,145 + 15,750 == 222,895) -- track 1 plus this entry's own
      zero-padding accounts for the entire BIN, with no pregap term needed at all.
    - `entry_plus_pregap_equals_dummy_sectors` (15,750 + 150 == 15,900) is a true, checked equality
      between the file table's size-derived sector count and disc.xml's own declared `dummy_sectors`
      -- kept as a fact, not as evidence of a coordinate convention.
    - `dummy_spans_to_end_of_bin` (`dummy_offs + dummy_sectors == bin_sectors`) likewise holds using
      disc.xml's own reported numbers.
    - `entry_lba_minus_track1_sectors` is reported as a bare number (numerically 150, the pregap
      size) with no interpretation attached: this pass does not establish why the file table's own
      `lba` sits exactly one pregap past `track1_sectors` -- (manual, not resolved by --check) unless
      disc metadata proves an actual semantics for that address."""
    if not unmatched or dummy is None:
        return None
    index, lba, size = unmatched[0]
    sector_size = disc_config["sector_size"]
    pregap = 150
    track1 = disc_config["track1_sectors"]
    bin_sectors = disc_config["bin_sectors"]
    dummy_offs, dummy_sectors = dummy["offs"], dummy["sectors"]
    divides_exactly = (size % sector_size == 0)
    size_sectors = size // sector_size
    return ZnullReconciliation(
        sector_size=sector_size,
        pregap_sectors=pregap,
        entry_lba=lba,
        entry_size_bytes=size,
        entry_size_sectors=size_sectors,
        entry_size_divides_exactly=divides_exactly,
        track1_sectors=track1,
        bin_sectors=bin_sectors,
        dummy_offs=dummy_offs,
        dummy_sectors=dummy_sectors,
        track1_plus_trailing_equals_bin=(divides_exactly and track1 + size_sectors == bin_sectors),
        entry_plus_pregap_equals_dummy_sectors=(divides_exactly and size_sectors + pregap == dummy_sectors),
        dummy_spans_to_end_of_bin=(dummy_offs + dummy_sectors == bin_sectors),
        entry_lba_minus_track1_sectors=lba - track1,
    )


# --- facts this module re-derives ----------------------------------------------------------------


@dataclasses.dataclass
class Facts:
    logo_main: int | None
    logo_init_heap_target: int | None
    logo_heap: HeapParams | None
    logo_sp: int | None
    logo_load_exec_call: int | None
    logo_load_exec_target: int | None
    rockneo_main: int | None
    rockneo_init_heap_target: int | None
    rockneo_heap: HeapParams | None
    rockneo_sp: int | None
    rockneo_cd_init_helper: int | None
    rockneo_cd_init_target: int | None
    file_table_ref_sites: list
    archive_dispatch_table: list
    flush_cache_in_loader: list
    flush_cache_dev_link: list
    flush_cache_library_internal: list
    overlay_entry: dict
    logo_teardown: LogoTeardown | None
    main_reachability: MainReachability | None
    cd_int_to_pos_calls: list
    type0_handler_chain: list
    support_table: SupportTable | None
    overlay_entry_search: OverlayEntrySearch | None
    chunk_tail_ring: ChunkTailRing | None
    request_dispatch_trace: RequestDispatchTrace | None
    file_table_entries: list
    disc_xml_join: DiscXmlJoin | None
    znull_reconciliation: ZnullReconciliation | None


LOGO_SYMS = None
MAIN_SYMS = None


def gather_facts() -> Facts:
    global LOGO_SYMS, MAIN_SYMS
    LOGO_SYMS = load_symbols(LOGO_SYMS_PATH)
    MAIN_SYMS = load_symbols(MAIN_SYMS_PATH)

    logo_data = LOGO_PATH.read_bytes()
    logo_h = exeinfo.parse_header(logo_data)
    logo_code = logo_data[0x800 : 0x800 + logo_h.t_size]
    entry_off = logo_h.pc0 - logo_h.t_addr
    logo_entry_words = list(exeinfo.decode_words(logo_code[entry_off : entry_off + 2400], logo_h.pc0))
    logo_bss = exeinfo.find_bss_clear(logo_entry_words)
    logo_crt0 = find_crt0_chain(logo_h, logo_code)
    logo_heap = find_heap_params(logo_h, logo_data, logo_code, logo_bss) if logo_bss else None
    logo_sp = find_stack_top(logo_h, logo_data, logo_code)

    logo_game_code = logo_code[: logo_h.pc0 - logo_h.t_addr]
    logo_calls = psyq_detect.find_calls(logo_game_code, logo_h.t_addr)
    load_exec_target = require_symbol(LOGO_SYMS, "LoadExec", str(LOGO_SYMS_PATH))
    load_exec_call = next((c.caller for c in logo_calls if c.target == load_exec_target), None)
    logo_teardown = find_logo_teardown(logo_h, logo_code, LOGO_SYMS)

    rockneo_data = ROCKNEO_PATH.read_bytes()
    rockneo_h = exeinfo.parse_header(rockneo_data)
    rockneo_code = rockneo_data[0x800 : 0x800 + rockneo_h.t_size]
    entry_off = rockneo_h.pc0 - rockneo_h.t_addr
    rockneo_entry_words = list(exeinfo.decode_words(rockneo_code[entry_off : entry_off + 2400], rockneo_h.pc0))
    rockneo_bss = exeinfo.find_bss_clear(rockneo_entry_words)
    rockneo_crt0 = find_crt0_chain(rockneo_h, rockneo_code)
    rockneo_heap = find_heap_params(rockneo_h, rockneo_data, rockneo_code, rockneo_bss) if rockneo_bss else None
    rockneo_sp = find_stack_top(rockneo_h, rockneo_data, rockneo_code)

    rockneo_game_code = rockneo_code[: rockneo_h.pc0 - rockneo_h.t_addr]
    rockneo_calls = psyq_detect.find_calls(rockneo_game_code, rockneo_h.t_addr)
    cd_init_helper_addr = 0x8001B3E4
    cd_init_helper = next((c.target for c in rockneo_calls if c.target == cd_init_helper_addr), None)
    cd_init_target = None
    if cd_init_helper is not None:
        helper_off = cd_init_helper - rockneo_h.t_addr
        helper_calls = psyq_detect.find_calls(rockneo_code[helper_off : helper_off + 0x40], cd_init_helper)
        cd_init_target = next((c.target for c in helper_calls), None)

    ft_refs = sorted(h.site_vaddr for h in file_table_refs(rockneo_h, rockneo_code))
    dispatch_table = read_pointer_table(rockneo_h, rockneo_data, ARCHIVE_DISPATCH_TABLE_ADDR, 11)

    flush_cache_target = require_symbol(MAIN_SYMS, "FlushCache", str(MAIN_SYMS_PATH))
    all_flush_calls = flush_cache_calls(rockneo_h, rockneo_code, flush_cache_target)
    in_loader = sorted(c for c in all_flush_calls if LOADER_REGION[0] <= c < LOADER_REGION[1])
    in_library = sorted(c for c in all_flush_calls if LIBRARY_ENVELOPE[0] <= c < LIBRARY_ENVELOPE[1])
    dev_link = sorted(c for c in all_flush_calls
                       if not (LOADER_REGION[0] <= c < LOADER_REGION[1])
                       and not (LIBRARY_ENVELOPE[0] <= c < LIBRARY_ENVELOPE[1]))

    overlays = yaml.safe_load(OVERLAYS_PATH.read_text())
    overlay_entry = overlay_entry_calls(rockneo_data, rockneo_h, overlays)

    file_table_entries = read_file_table(rockneo_h, rockneo_data)
    offs_to_name = parse_disc_xml(DISC_XML_PATH) if DISC_XML_PATH.exists() else {}

    blobs, _warnings = dupes.gather_blobs("us")
    main_blob = next(b for b in blobs if b.unit == "main")
    bounds = main_function_bounds(main_blob)
    table_dispatches = find_table_dispatch_calls(rockneo_h, rockneo_data, main_blob.data, main_blob.base)
    openth_registration = find_openth_registration(rockneo_h, rockneo_code, MAIN_SYMS)
    main_reach = find_main_reachability(
        rockneo_h, main_blob, bounds, 0x8001B89C, 0x8001CC7C, table_dispatches, openth_registration)

    cd_int_to_pos_target = require_symbol(MAIN_SYMS, "CdIntToPos", str(MAIN_SYMS_PATH))
    cd_int_to_pos = classify_cd_int_to_pos_calls(rockneo_h, rockneo_code, cd_int_to_pos_target, bounds)

    type0_target = dispatch_table[0] if dispatch_table else None
    type0_chain = follow_tail_chain(rockneo_h, rockneo_code, type0_target) if type0_target else []

    support_table = find_support_table(rockneo_h, rockneo_data, main_blob, bounds)
    overlay_entry_search = find_overlay_entry_search(main_blob, table_dispatches, dispatch_table)
    chunk_tail_ring = find_chunk_tail_ring(rockneo_h, rockneo_code)
    request_dispatch_trace = find_request_dispatch_trace(
        rockneo_h, rockneo_data, rockneo_code, 0x8001C95C, table_dispatches,
        (0x8001B4CC, 0x8001B89C, 0x8001BB4C), cd_init_helper, file_table_entries, offs_to_name)

    xml_join = join_disc_xml(file_table_entries, offs_to_name) if offs_to_name else None
    znull = None
    if xml_join is not None and DISC_CONFIG_PATH.exists():
        disc_config = yaml.safe_load(DISC_CONFIG_PATH.read_text())
        dummy = parse_disc_xml_dummy(DISC_XML_PATH)
        znull = find_znull_reconciliation(disc_config, dummy, xml_join.unmatched)

    return Facts(
        logo_main=logo_crt0.main_target if logo_crt0 else None,
        logo_init_heap_target=logo_crt0.init_heap_target if logo_crt0 else None,
        logo_heap=logo_heap,
        logo_sp=logo_sp,
        logo_load_exec_call=load_exec_call,
        logo_load_exec_target=load_exec_target if load_exec_call else None,
        rockneo_main=rockneo_crt0.main_target if rockneo_crt0 else None,
        rockneo_init_heap_target=rockneo_crt0.init_heap_target if rockneo_crt0 else None,
        rockneo_heap=rockneo_heap,
        rockneo_sp=rockneo_sp,
        rockneo_cd_init_helper=cd_init_helper,
        rockneo_cd_init_target=cd_init_target,
        file_table_ref_sites=ft_refs,
        archive_dispatch_table=dispatch_table,
        flush_cache_in_loader=in_loader,
        flush_cache_dev_link=dev_link,
        flush_cache_library_internal=in_library,
        overlay_entry={k: sorted(v) for k, v in overlay_entry.items()},
        logo_teardown=logo_teardown,
        main_reachability=main_reach,
        cd_int_to_pos_calls=cd_int_to_pos,
        type0_handler_chain=type0_chain,
        support_table=support_table,
        overlay_entry_search=overlay_entry_search,
        chunk_tail_ring=chunk_tail_ring,
        request_dispatch_trace=request_dispatch_trace,
        file_table_entries=file_table_entries,
        disc_xml_join=xml_join,
        znull_reconciliation=znull,
    )


def to_jsonable(facts: Facts) -> dict:
    """Every derived fact as a plain JSON-able dict -- except `FileTableEntry.first4`, an opaque
    file-prefix word that falls outside this tool's promised addresses/names/sizes/counts-only
    output (per docs/legal.md). It stays on `FileTableEntry` itself (the
    disc.xml join and `--files` still use it internally / print it as a raw word if ever needed),
    but is dropped here, from the *exported* representation only."""
    d = dataclasses.asdict(facts)
    for entry in d.get("file_table_entries", ()):
        entry.pop("first4", None)
    return json.loads(json.dumps(d, default=str))


# --- generated-fact-block mechanism ------------------------------------------------------------------
#
# docs/boot-flow.md embeds each checkable fact inside a `<!-- bootflow:begin NAME -->` /
# `<!-- bootflow:end NAME -->` pair; `--check` reads the doc, extracts each block's committed text,
# and diffs it against a fresh render from `gather_facts()`. This makes the doc itself the thing
# --check validates -- not a second, hidden EXPECTED table the doc could silently drift out of sync
# with.

BLOCK_RE = re.compile(
    r"<!-- bootflow:begin (?P<name>[\w.-]+) -->\n(?P<body>.*?)\n<!-- bootflow:end (?P=name) -->",
    re.S,
)


def extract_blocks(text: str) -> dict:
    return {m.group("name"): m.group("body") for m in BLOCK_RE.finditer(text)}


def apply_blocks(text: str, rendered: dict) -> str:
    def _sub(m):
        name = m.group("name")
        body = rendered.get(name, m.group("body"))
        return f"<!-- bootflow:begin {name} -->\n{body}\n<!-- bootflow:end {name} -->"
    return BLOCK_RE.sub(_sub, text)


def _render_crt0(f: Facts) -> str:
    rows = [
        ("logo_main", f.logo_main), ("logo_init_heap_target", f.logo_init_heap_target),
        ("logo_load_exec_call", f.logo_load_exec_call), ("logo_load_exec_target", f.logo_load_exec_target),
        ("rockneo_main", f.rockneo_main), ("rockneo_init_heap_target", f.rockneo_init_heap_target),
    ]
    lines = ["| fact | address |", "|---|---|"]
    lines += [f"| {name} | {_h(v)} |" for name, v in rows]
    return "\n".join(lines)


def _render_heap_stack(f: Facts) -> str:
    rows = [
        ("logo_heap_base", f.logo_heap.base if f.logo_heap else None),
        ("logo_heap_reserve_value", f.logo_heap.reserve_value if f.logo_heap else None),
        ("rockneo_heap_base", f.rockneo_heap.base if f.rockneo_heap else None),
        ("rockneo_heap_reserve_value", f.rockneo_heap.reserve_value if f.rockneo_heap else None),
        ("logo_stack_top", f.logo_sp), ("rockneo_stack_top", f.rockneo_sp),
    ]
    lines = ["| fact | value |", "|---|---|"]
    lines += [f"| {name} | {_h(v)} |" for name, v in rows]
    return "\n".join(lines)


def _render_logo_teardown(f: Facts) -> str:
    t = f.logo_teardown
    if t is None:
        return "not found"
    lines = [f"- enclosing_function = {_h(t.func_start)}", f"- loadexec_call = {_h(t.loadexec_call)}", ""]

    def _table(title, calls):
        out = [f"**{title}**", "", "| caller | target | a0 | a1 | a2 | a3 |", "|---|---|---|---|---|---|"]
        for c in calls:
            out.append(f"| {_h(c.caller)} | {_h(c.target)} | {_h(c.a0)} | {_h(c.a1)} | {_h(c.a2)} | {_h(c.a3)} |")
        return out

    lines += _table("path_to_loadexec", t.path_calls)
    lines.append("")
    lines += _table("other_calls_same_function_not_on_that_path", t.other_calls)
    return "\n".join(lines)


def _render_cd_init(f: Facts) -> str:
    lines = ["| fact | address |", "|---|---|",
             f"| rockneo_cd_init_helper | {_h(f.rockneo_cd_init_helper)} |",
             f"| rockneo_cd_init_target | {_h(f.rockneo_cd_init_target)} |"]
    return "\n".join(lines)


def _render_file_table_refs(f: Facts) -> str:
    return "\n".join(f"- {_h(a)}" for a in f.file_table_ref_sites)


def _render_archive_dispatch(f: Facts) -> str:
    lines = ["| slot | handler |", "|---|---|"]
    lines += [f"| {i} | {_h(a)} |" for i, a in enumerate(f.archive_dispatch_table)]
    return "\n".join(lines)


def _render_type0_handler(f: Facts) -> str:
    return " -> ".join(_h(a) for a in f.type0_handler_chain)


def _render_cd_int_to_pos(f: Facts) -> str:
    lines = ["| call site | classification |", "|---|---|"]
    lines += [f"| {_h(c.caller)} | {c.classification} |" for c in f.cd_int_to_pos_calls]
    return "\n".join(lines)


def _render_flush_cache(f: Facts) -> str:
    lines = []
    for title, addrs in (("in_loader", f.flush_cache_in_loader), ("dev_link", f.flush_cache_dev_link),
                          ("library_internal", f.flush_cache_library_internal)):
        lines.append(f"- {title}: " + (", ".join(_h(a) for a in addrs) if addrs else "(none)"))
    return "\n".join(lines)


def _render_overlay_entry(f: Facts) -> str:
    lines = ["| range | caller | target | unit |", "|---|---|---|---|"]
    for kind in ("stage", "shl", "support"):
        entries = f.overlay_entry.get(kind, [])
        if not entries:
            lines.append(f"| {kind} | (none) | | |")
            continue
        for caller, target, unit in entries:
            lines.append(f"| {kind} | {_h(caller)} | {_h(target)} | {unit} |")
    return "\n".join(lines)


def _render_support_table(f: Facts) -> str:
    t = f.support_table
    if t is None or t.table_addr is None:
        return "not found"
    lines = [
        f"- consumer_site = {_h(t.consumer_site)}",
        f"- table_addr = {_h(t.table_addr)}",
        "- entries: " + ", ".join(_h(e) for e in t.entries),
        f"- support_index = {t.support_index if t.support_index is not None else '-'}",
        "",
        "Buffer choice, not an overlay entry: every row shares the same column-0 value; the",
        "selected pointer is stashed at a widely shared scratchpad slot, not a table dedicated to",
        "this one selection.",
        "",
        "| fact | value |", "|---|---|",
        f"| scratch_addr | {_h(SCRATCH_SUPPORT_ADDR)} |",
        f"| scratch_store_addr | {_h(t.scratch_store_addr)} |",
        f"| scratch_total_refs (whole binary) | {t.scratch_total_refs} |",
        f"| scratch_loadstore_refs (subset, real accesses) | {t.scratch_loadstore_refs} |",
        f"| scratch_example_consumer (illustrative, not proven) | {_h(t.scratch_example_consumer)} |",
    ]
    return "\n".join(lines)


def _render_overlay_entry_search(f: Facts) -> str:
    s = f.overlay_entry_search
    if s is None:
        return "not found"
    lines = ["Bounded search for a real stage/SHL/SUPPORT entry (see docs/boot-flow.md): resolved",
             "loads/address-formations into OVERLAY_RANGES, table-dispatch entries into",
             "OVERLAY_RANGES, and resolved indirect calls targeting OVERLAY_RANGES directly. The",
             "resolved-load hits split into two groups by one checked fact only -- proximity to a",
             "handler's own entry address -- not by a write/dataflow check (manual reading below):",
             ""]
    lines.append(f"**Address formations near handler entries** (within {HANDLER_HIT_WINDOW} bytes of "
                 "a type-7/type-8 chunk-dispatch handler's own entry address):")
    lines += ["", "| site | resolved address | range |", "|---|---|---|"]
    if s.near_handler_formations:
        for site, addr, name in s.near_handler_formations:
            lines.append(f"| {_h(site)} | {_h(addr)} | {name} |")
    else:
        lines.append("| (none) | | |")
    lines.append("")
    lines.append("**Other range hits** (not shown to be related to those two handlers):")
    lines += ["", "| site | resolved address | range |", "|---|---|---|"]
    if s.other_range_hits:
        for site, addr, name in s.other_range_hits:
            lines.append(f"| {_h(site)} | {_h(addr)} | {name} |")
    else:
        lines.append("| (none) | | |")
    lines.append("")
    lines.append(f"- table_dispatch_entries_in_range: {len(s.table_dispatch_entries_in_range)}")
    lines.append(f"- resolved_indirect_calls_in_range: {s.resolved_indirect_calls_in_range}")
    return "\n".join(lines)


def _render_chunk_tail_ring(f: Facts) -> str:
    r = f.chunk_tail_ring
    if r is None:
        return "not found"
    p = r.producer
    lines = [
        "Separate from the 11-entry chunk-*type* dispatch table (`archive_dispatch` above): a ring",
        "of per-slot **status flags** (payload sectors included, not only chunk headers) -- never a",
        "next header's own chunk-type byte (that comes from the archive header itself and drives the",
        "unrelated 11-entry table). Evidence: a resident consumer zeroes a slot after consuming it",
        "(`slot_cleared_before_advance`) and another resident consumer reads a slot and branches on",
        "it as a plain boolean (`slot_tested_as_boolean`); a separate resident producer writes a",
        "nonzero status back (`producer.writes_status`: ring base -> address add -> status store,",
        "chained through the same registers) -- neither side ever uses a ring byte as a",
        "dispatch/table index. That the clear/set each happen once per buffered sector, and that the",
        "producer shares a function boundary with the boolean consumer, are both manual, not checked",
        "by `--check`.", "",
        "| fact | value |", "|---|---|",
        f"| ring_index_addr | {_h(r.ring_index_addr)} |",
        f"| ring_bytes_addr | {_h(r.ring_bytes_addr)} |",
        f"| ring_size | {r.ring_size} |",
        f"| slot_cleared_before_advance | {r.slot_cleared_before_advance} |",
        f"| slot_tested_as_boolean | {r.slot_tested_as_boolean} |",
        f"| producer.base_matches_ring | {p.base_matches_ring} |",
        f"| producer.index_addr (decoded independently -- not verified to be the address-add's other operand, manual) | {_h(p.index_addr)} |",
        f"| producer.status_value | {p.status_value} |",
        f"| producer.writes_status (ring base -> address add -> status store only, see index_addr) | {p.writes_status} |",
        f"| producer.wrap_check_immediate (decoded independently; that the index is incremented, stored and wrapped by it is manual) | {p.wrap_size} |",
        f"| s6_value | {r.s6_value} |",
        f"| compare_site | {_h(r.compare_site)} |",
        f"| loop_back_target (equal) | {_h(r.loop_back_target)} |",
        f"| fallthrough_target (not equal) | {_h(r.fallthrough_target)} |",
        f"| other_predecessor_call_target (unrelated path, not this comparison's other outcome) | {_h(r.other_predecessor_call_target)} |",
        f"| transfer_state_start (manual, see coverage key) | {_h(r.transfer_state_start)} |",
        f"| transfer_bulk_call | {_h(r.transfer_bulk_call)} |",
        f"| transfer_bulk_target | {_h(r.transfer_bulk_target)} |",
        f"| transfer_byte_copy_start (manual, see coverage key) | {_h(r.transfer_byte_copy_start)} |",
    ]
    return "\n".join(lines)


def _render_request_dispatch_trace(f: Facts) -> str:
    t = f.request_dispatch_trace
    if t is None:
        return "not found"
    lines = [
        "The dispatcher and its readers:", "",
        "| fact | value |", "|---|---|",
        f"| dispatcher_call_site (in main) | {_h(t.dispatcher_call_site)} |",
        f"| dispatcher_addr | {_h(t.dispatcher_addr)} |",
        f"| dispatch_table_addr | {_h(t.dispatch_table_addr)} |",
        "| reader_slots | " + (", ".join(f"[{i}]={_h(a)}" for i, a in sorted(t.reader_slots.items()))
                                or "(none)") + " |",
        f"| thread_entry_table_addr | {_h(t.thread_entry_table_addr)} |",
        "",
        "The request queue itself -- CD init clears it and sets its own head/tail pointers; it does",
        "not itself enqueue anything (see the file-requests table below for what does):", "",
        "| fact | value |", "|---|---|",
        f"| request_ptr_addr | {_h(t.request_ptr_addr)} |",
        f"| request_ptr_loaded_value (in the loaded image) | {_h(t.request_ptr_loaded_value)} |",
        f"| request_ptr_store_site (the completing sw, not the address-forming lui) | {_h(t.request_ptr_store_site)} |",
        f"| request_ptr_store_enclosing_fn | {_h(t.request_ptr_store_enclosing_fn)} |",
        f"| queue_tail_addr | {_h(t.queue_tail_addr)} |",
        f"| queue_tail_store_site (the completing sw) | {_h(t.queue_tail_store_site)} |",
        "",
        "Enqueue helpers -- every function this scan found (not a hardcoded list) that loads the",
        "current queue tail and writes a resolved constant selector into the new node, an argument",
        "field or more (arg_stores), then advances and writes the tail back -- every column chained",
        "through the same node register, not independently scanned:", "",
        "| helper_addr | selector | tail_load_site | arg_stores | tail_store_site | node_size |",
        "|---|---|---|---|---|---|",
    ]
    if t.enqueue_helpers:
        for eh in t.enqueue_helpers:
            lines.append(f"| {_h(eh.helper_addr)} | {eh.selector} | {_h(eh.tail_load_site)} | "
                         f"{eh.arg_store_count} | {_h(eh.tail_store_site)} | {eh.node_size} |")
    else:
        lines.append("| (none) | | | | | |")
    lines.append("")
    nested = t.nested_enqueue
    if nested is not None:
        lines += [
            "Anchored check for the initial task's earlier, nested enqueue call -- an intermediate",
            "callee the task calls before its own direct enqueue:", "",
            "| fact | value |", "|---|---|",
            f"| call_site | {_h(nested.call_site)} |",
            f"| call_target | {_h(nested.call_target)} |",
            f"| inner_call_site | {_h(nested.inner_call_site)} |",
            f"| inner_call_target | {_h(nested.inner_call_target)} |",
            f"| file_index (inner call's own delay slot) | {nested.file_index} |",
            "",
        ]
    lines += [
        "File requests, in program-execution order -- as far as constants allow this pass to",
        "anchor them (the nested call above executes first, before the task's own direct enqueue):",
        "",
        "| order | call site | index | file table lba | file name |",
        "|---|---|---|---|---|",
    ]
    if t.file_requests:
        for row in t.file_requests:
            lines.append(f"| {row.order} | {_h(row.call_site)} | {row.index} | "
                         f"{row.file_table_lba} | {row.file_name} |")
    else:
        lines.append("| (none) | | | | |")
    lines.append("")
    ar = t.archive_read_reader
    if ar is not None:
        lines += [
            "The archive-read path (dispatcher slot 6):", "",
            "| fact | value |", "|---|---|",
            f"| reader_addr | {_h(ar.reader_addr)} |",
            f"| field_load_site | {_h(ar.field_load_site)} |",
            f"| field_offset | {ar.field_offset} |",
            f"| forward_call_site | {_h(ar.forward_call_site)} |",
            f"| forward_target | {_h(ar.forward_target)} |",
        ]
    return "\n".join(lines)


def _render_main_reachability(f: Facts) -> str:
    r = f.main_reachability
    if r is None:
        return "not found"
    lines = [
        "| fact | value |", "|---|---|",
        f"| total_functions | {r.total_functions} |",
        f"| reachable_from_main | {r.reachable_count} |",
        f"| reader_sync_reachable | {r.reader_sync_reachable} |",
        f"| reader_async_reachable | {r.reader_async_reachable} |",
        f"| resolved_indirect_calls_in_reachable (not already a followed table dispatch) | {r.resolved_indirect_calls_in_reachable} |",
        f"| table_dispatch_count_total (whole-scan, not filtered by reachability) | {r.table_dispatch_count_total} |",
        f"| table_dispatch_count_reachable (subset whose call site is in this BFS's reachable set) | {r.table_dispatch_count_reachable} |",
    ]
    o = r.openth_registration
    if o is not None:
        lines += [
            "",
            "`OpenTh` thread-registration edge (the function pointer `main` passes to `OpenTh` is",
            "never itself the direct target of a call instruction, so it's invisible to call-graph/",
            "table-dispatch scans alone; this edge is added to the reachability graph only once every",
            "step below checks out):",
            "",
            "| fact | value |", "|---|---|",
            f"| arg_formation_site | {_h(o.arg_formation_site)} |",
            f"| registered_entry | {_h(o.registered_entry)} |",
            f"| formation_dest_is_a1 | {o.formation_dest_is_a1} |",
            f"| call_site | {_h(o.call_site)} |",
            f"| call_target | {_h(o.call_target)} |",
            f"| call_target_is_wrapper | {o.call_target_is_wrapper} |",
            f"| preserve_site | {_h(o.preserve_site)} |",
            f"| preserves_across_call | {o.preserves_across_call} |",
            f"| openth_call_site | {_h(o.openth_call_site)} |",
            f"| openth_target | {_h(o.openth_target)} |",
            f"| forwards_into_a0 | {o.forwards_into_a0} |",
            f"| matches_openth_symbol | {o.matches_openth_symbol} |",
        ]
    return "\n".join(lines)


def _render_znull_reconciliation(f: Facts) -> str:
    z = f.znull_reconciliation
    if z is None:
        return "not found"
    lines = [
        "No coordinate-convention story: `dumpsxiso`'s `WriteXMLGap` writes its `<dummy offs=...>`",
        "attribute as the real start sector directly, the same raw coordinate its file entries use",
        "(`tools/mkpsxiso/src/dumpsxiso/xmlwriter.cpp`) -- there is no deliberate pregap subtraction",
        "to explain. What's checked below is the size identity and the raw numbers only; the file",
        "table entry's own `lba` (207295) is not explained by anything this pass establishes.", "",
        "| fact | value | checked |", "|---|---|---|",
        f"| sector_size | {z.sector_size} | |",
        f"| pregap_sectors | {z.pregap_sectors} | |",
        f"| entry_lba | {z.entry_lba} | |",
        f"| entry_size_bytes | {z.entry_size_bytes} | |",
        f"| entry_size_sectors (bytes // sector_size) | {z.entry_size_sectors} | |",
        f"| track1_sectors | {z.track1_sectors} | |",
        f"| bin_sectors | {z.bin_sectors} | |",
        f"| dummy_offs | {z.dummy_offs} | |",
        f"| dummy_sectors | {z.dummy_sectors} | |",
        f"| entry_size_bytes % sector_size == 0 | | {z.entry_size_divides_exactly} |",
        f"| track1_sectors + entry_size_sectors == bin_sectors | | {z.track1_plus_trailing_equals_bin} |",
        f"| entry_size_sectors + pregap_sectors == dummy_sectors | | {z.entry_plus_pregap_equals_dummy_sectors} |",
        f"| dummy_offs + dummy_sectors == bin_sectors | | {z.dummy_spans_to_end_of_bin} |",
        f"| entry_lba_minus_track1_sectors (unresolved -- see prose) | {z.entry_lba_minus_track1_sectors} | |",
    ]
    return "\n".join(lines)


def _render_disc_xml_join(f: Facts) -> str:
    j = f.disc_xml_join
    if j is None:
        return "not found"
    lines = [f"- total = {j.total}", f"- matched = {j.matched}", "",
              "| index | lba | size |", "|---|---|---|"]
    for index, lba, size in j.unmatched:
        lines.append(f"| {index} | {lba} | {size} |")
    return "\n".join(lines)


FACT_RENDERERS = {
    "crt0": _render_crt0,
    "heap_stack": _render_heap_stack,
    "logo_teardown": _render_logo_teardown,
    "cd_init": _render_cd_init,
    "file_table_refs": _render_file_table_refs,
    "archive_dispatch": _render_archive_dispatch,
    "type0_handler": _render_type0_handler,
    "chunk_tail_ring": _render_chunk_tail_ring,
    "cd_int_to_pos": _render_cd_int_to_pos,
    "flush_cache": _render_flush_cache,
    "overlay_entry": _render_overlay_entry,
    "support_table": _render_support_table,
    "overlay_entry_search": _render_overlay_entry_search,
    "request_dispatch_trace": _render_request_dispatch_trace,
    "main_reachability": _render_main_reachability,
    "disc_xml_join": _render_disc_xml_join,
    "znull_reconciliation": _render_znull_reconciliation,
}


def run_doc_check(facts: Facts, doc_text: str) -> list:
    """[(name, ok, rendered, current), ...] -- one entry per FACT_RENDERERS block. A block missing
    from the doc entirely is a failure (current=None), same as one whose rendered text disagrees."""
    rendered = {name: renderer(facts) for name, renderer in FACT_RENDERERS.items()}
    current = extract_blocks(doc_text)
    results = []
    for name, text in rendered.items():
        cur = current.get(name)
        results.append((name, cur == text, text, cur))
    return results


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="diff derived facts against docs/boot-flow.md")
    ap.add_argument("--md", action="store_true", help="rewrite docs/boot-flow.md's generated blocks in place")
    ap.add_argument("--files", action="store_true", help="print the full file-table <-> disc.xml join")
    ap.add_argument("--json", action="store_true", help="print every derived fact as JSON")
    args = ap.parse_args()

    if not LOGO_PATH.exists() or not ROCKNEO_PATH.exists():
        print("bootflow: extracted EXEs not found (run `make extract`)", file=sys.stderr)
        return 1

    facts = gather_facts()

    if args.json:
        print(json.dumps(to_jsonable(facts), indent=2))
        return 0

    if args.files:
        offs_to_name = parse_disc_xml(DISC_XML_PATH) if DISC_XML_PATH.exists() else {}
        for e in facts.file_table_entries:
            name = offs_to_name.get(e.lba, "(no disc.xml match)")
            print(f"{e.index}\t{e.lba}\t{e.size}\t{name}")
        return 0

    if args.md:
        if not DOC_PATH.exists():
            print(f"bootflow: {DOC_PATH} not found", file=sys.stderr)
            return 1
        text = DOC_PATH.read_text()
        rendered = {name: renderer(facts) for name, renderer in FACT_RENDERERS.items()}
        DOC_PATH.write_text(apply_blocks(text, rendered))
        print(f"rewrote {len(rendered)} block(s) in {DOC_PATH}")
        return 0

    if args.check:
        if not DOC_PATH.exists():
            print(f"bootflow: {DOC_PATH} not found", file=sys.stderr)
            return 1
        results = run_doc_check(facts, DOC_PATH.read_text())
        failed = [r for r in results if not r[1]]
        for name, ok, rendered, current in results:
            print(f"{'ok  ' if ok else 'FAIL'} {name}")
            if not ok:
                print(f"  rendered:\n{rendered}")
                print(f"  doc has:\n{current}")
        if failed:
            print(f"\n{len(failed)}/{len(results)} blocks failed", file=sys.stderr)
            return 1
        print(f"\nall {len(results)} blocks match docs/boot-flow.md")
        return 0

    print(f"LOGO main: {facts.logo_main:#x}" if facts.logo_main else "LOGO main: not found")
    print(f"ROCK_NEO main: {facts.rockneo_main:#x}" if facts.rockneo_main else "ROCK_NEO main: not found")
    print(f"file table ref sites: {[hex(a) for a in facts.file_table_ref_sites]}")
    print(f"archive dispatch table: {[hex(a) for a in facts.archive_dispatch_table]}")
    print(f"type0 handler chain: {[hex(a) for a in facts.type0_handler_chain]}")
    if facts.main_reachability:
        r = facts.main_reachability
        print(f"main-reachable functions: {r.reachable_count}/{r.total_functions}; "
              f"sync reader reachable={r.reader_sync_reachable}, async reader reachable={r.reader_async_reachable}")
    if facts.disc_xml_join:
        j = facts.disc_xml_join
        print(f"disc.xml join: {j.matched}/{j.total} matched")
    return 0


if __name__ == "__main__":
    sys.exit(main())

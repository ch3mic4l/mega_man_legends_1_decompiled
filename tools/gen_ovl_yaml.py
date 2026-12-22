#!/usr/bin/env python3
"""Generate the splat configs of the 44 overlay code payloads (docs/PLAN.md sections 2.3 and 2.4).

For each unit of config/overlays.us.yaml this writes config/splat.us.ovl.<id>.yaml and, if it is
missing, an empty (comment-only) config/symbols.us.ovl.<id>.txt. The payload itself is
extract/us/ovl/<id>.bin (tools/extract_ovl.py).

Every overlay payload is split into three parts, from the addresses the game itself uses:

  head  data   vram .. entry           id word (stage, SHL) and the pointer/parameter tables
  text  code   entry .. code_end       compiled code; `c` segment, functions spliced with INCLUDE_ASM
  data  data   code_end .. size        tables, jump tables, script data, zero padding to the file size

Entry conventions (docs/PLAN.md 2.4; evidence in docs/boot-flow.md section 6 and docs/stages.md):

  stage    word 0 is a per-stage id, then tables; code starts at the entry address in the resident
           table at 0x80089714 in ROCK_NEO.EXE (indexed by the unit's hex number, so st18 -> slot
           0x18). st18 has no head table: its entry is 0x80100004, straight after the id word. That is
           why the inventory calls it `unknown`; it is code at word 1, like the SHL units.
  shl      word 0 is a `u32 id`, code from 0x800d8804
  support  a pointer table, code from 0x801d8130 (observed first execution, docs/stages.md)

`code_end` is just past the last `jr $ra` and its delay slot: the compiler's text is contiguous and
the data sections follow it. `analyze` refuses a payload where a function prologue still appears
after that point.

Jump tables (docs/rodata.md, "Overlays"). cc1 puts a `switch` table in the `.rodata` of the C file, so for a function with a
table to match, that `.rodata` has to sit where the original table is and the head must not keep a second copy. The head is
therefore cut at the first jump table: `head` keeps only what precedes it (the id word), and the rest up to the entry is the
`.rodata` of the text segment's C files, one `.rodata` + `c` pair per translation unit. cc1 aligns a table to 8 relative to the
start of its object, so a table that sits at the other parity (address mod 8) is in another object: the generator starts a new
file `text_<vram>` at the function that owns the first table of each parity run, as main's `game_<vram>` files do.
`CODE_BOUNDARY_OVERRIDES` records measured code starts before that owner, keeping the rodata split fixed. A unit whose
head holds code, or whose tables cannot be given to functions in order or to one function each, keeps the three-part layout
above (`plan_rodata`; the reason is printed on stderr). A table is a jump table when a `jr` (not `$ra`) is reached through it
(`table_dispatches`, a dataflow from the table's address to the indexed load and the jump).

The generated files start with a marker line. Once a unit is split further by hand (more C files,
named data), delete the marker; the generator and tests then leave that file alone, and the file is
the source of truth for that unit.

Descriptive segment names (docs/naming.md, "File names"). The generator names each translation unit `text` (the first) or
`text_<vram>`; a unit whose C file was given a descriptive name keeps it through config/ovl_segment_names.yaml, a versioned
table {unit id: {generated name: descriptive name}} that `render` applies to the `.rodata` and the `c` row of that unit (the
layout, offsets and order stay the generator's). tools/rename.py writes the row when it renames a generated unit's file. A
generated name with no row keeps its default. The table fails closed (`SegmentNamesError`, exit 2): an entry whose generated name
the unit no longer has (stale), an unknown unit id, a name that is not a lower-case stem or that is itself a generated name, two
entries giving one name, a name YAML 1.1 would read as a non-string if written plain (`YAML11_NON_STRING`: null and the booleans in
every spelling, y/n included; `rename.py` and the writers emit names plain, so such a name could not survive a dump), and any YAML
form outside the accepted ones are refused. Accepted (YAML 1.1 names): block and flow mappings whose scalars are plain, single-quoted
or double-quoted (flow scalar styles); an explicit scalar key (`? a`); comments; explicit document start/end markers; a byte order mark
at the start. Refused: directives (`%YAML`, `%TAG`, any other); literal (`|`) and folded (`>`) block
scalars, duplicate keys, sequence or mapping keys, the merge key (a plain `<<`), anchors, aliases, explicit tags, non-string scalars,
sequences, several documents, an empty or missing file.

Usage: gen_ovl_yaml.py [--version us] [--unit ID ...] [--check]
  --check   exit 1 if a generated (marked) file differs from what the generator would write
Exit 0 done / equal, 1 stale (--check), 2 the segment-name table is refused.
"""
import argparse
import re
import struct
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]

MARKER = "# GENERATED by tools/gen_ovl_yaml.py; delete this line to take the file over by hand."
STAGE_ENTRY_TABLE = 0x80089714        # ROCK_NEO.EXE: u32 entry pc per stage number
MAIN_LOAD_ADDR = 0x80010000           # ROCK_NEO.EXE: file offset 0x800 <-> this address
MAIN_HEADER = 0x800
SHL_CODE_OFFSET = 4
SUPPORT_CODE_OFFSET = 0x130
JR_RA = 0x03E00008
# Stage units whose code starts before the entry in the resident table: the entry is a later function, the functions before it
# follow the last jump table directly (st1b: eight functions at 0x21c..0x7a8, the entry 0x7a8 is the ninth; st0c: functions from 0x12c, the entry 0xbb0 is later). {unit id: code start}.
CODE_BEFORE_ENTRY = {"st1b": 0x21C, "st0c": 0x12C}
# st06's initializer belongs with the adjacent unit's first switch, keeping both 0x14-byte
# rodata inputs at 0x3D0 and 0x3E4 (docs/hard/hard-m7-structural1.md).
CODE_BOUNDARY_OVERRIDES = {("st06", 0x13EA0): 0x13DE4}
PROLOGUE_MASK, PROLOGUE = 0xFFFF8000, 0x27BD8000   # addiu $sp,$sp,-N


def splat_yaml_path(version, uid):
    return ROOT / "config" / f"splat.{version}.ovl.{uid}.yaml"


def symbols_path(version, uid):
    return ROOT / "config" / f"symbols.{version}.ovl.{uid}.txt"


def load_units(version="us"):
    return yaml.safe_load((ROOT / "config" / f"overlays.{version}.yaml").read_text())["units"]


SEGMENT_NAMES = ROOT / "config" / "ovl_segment_names.yaml"
DEFAULT_NAME = re.compile(r"text(_[0-9A-F]{8})?")      # the names plan_rodata and render give a translation unit
STEM = re.compile(r"[a-z][a-z0-9_]*")                 # a descriptive file stem (docs/naming.md, "File names")
# Scalars YAML 1.1 resolves as null or bool when plain (spec types null and bool; y/n too, which PyYAML reads as strings). A stem
# starts with a letter, so no int/float form fits STEM; `descriptive_stem` also asks PyYAML's resolver, so a form left out here fails closed.
YAML11_NON_STRING = frozenset(
    "~ null Null NULL y Y yes Yes YES n N no No NO true True TRUE false False FALSE on On ON off Off OFF".split())
# The scalar styles the table accepts (PyYAML ScalarEvent.style): plain, single-quoted, double-quoted; `|` and `>` are refused.
SCALAR_STYLES = {None: "plain", "'": "single-quoted", '"': "double-quoted"}


def descriptive_stem(name):
    """True for a name the table can hold: a lower-case stem, not a generated name, read back as the same string when written plain."""
    return (isinstance(name, str) and bool(STEM.fullmatch(name)) and not DEFAULT_NAME.fullmatch(name)
            and name not in YAML11_NON_STRING
            and yaml.SafeLoader.resolve(yaml.SafeLoader, yaml.ScalarNode, name, (True, False)) == "tag:yaml.org,2002:str")
SEGMENT_NAMES_HEADER = """# Descriptive names of the translation units of the generated overlay splat configs (tools/gen_ovl_yaml.py docstring).
# unit id -> {generated segment name (`text`, `text_<vram>`) -> descriptive name}; render() applies each to the unit's `.rodata`
# and `c` rows. tools/rename.py writes a row when it renames a generated unit's file; keep the canonical form it writes.
"""


class SegmentNamesError(ValueError):
    """The segment-name table cannot be used (gen_ovl_yaml.py exit 2)."""


def _check_yaml_events(text, where):
    """Refuse the YAML forms the table does not use: directives, several documents, anchors, aliases, explicit tags, block scalars."""
    docs = 0
    try:
        for tok in yaml.scan(text, Loader=yaml.SafeLoader):       # tokens: the parser drops a directive it does not know without an event
            if isinstance(tok, yaml.DirectiveToken):
                raise SegmentNamesError(f"{where}: line {tok.start_mark.line + 1}: a directive (%{tok.name}) is not allowed")
        for ev in yaml.parse(text, Loader=yaml.SafeLoader):
            if isinstance(ev, yaml.DocumentStartEvent):
                docs += 1
            elif isinstance(ev, yaml.AliasEvent):
                raise SegmentNamesError(f"{where}: an alias (*{ev.anchor}) is not allowed")
            if getattr(ev, "anchor", None) is not None and not isinstance(ev, yaml.AliasEvent):
                raise SegmentNamesError(f"{where}: an anchor (&{ev.anchor}) is not allowed")
            if getattr(ev, "tag", None) is not None:
                raise SegmentNamesError(f"{where}: an explicit tag ({ev.tag}) is not allowed")
            if isinstance(ev, yaml.ScalarEvent) and ev.style not in SCALAR_STYLES:
                kind = {"|": "literal", ">": "folded"}.get(ev.style, f"`{ev.style}`")
                raise SegmentNamesError(f"{where}: line {ev.start_mark.line + 1}: a {kind} block scalar is not allowed "
                                        f"(plain, single- or double-quoted only)")
    except SegmentNamesError:
        raise
    except (yaml.YAMLError, ValueError, OverflowError) as e:      # Value/OverflowError: PyYAML's chr() of a `\U` escape out of range
        raise SegmentNamesError(f"{where}: not valid YAML: {e}") from None
    if docs != 1:
        raise SegmentNamesError(f"{where}: {docs} YAML documents, expected exactly 1")


class _UniqueKeyLoader(yaml.BaseLoader):
    """Every scalar as its text (no int or date constructor to fail); the name rules of parse_segment_names refuse the non-strings. The key
    rules hold for every mapping of the document, whatever its depth: a scalar key, not the merge key (a plain `<<`; quoted it is the string
    `<<`, YAML 1.1 merge type), no key twice."""

    def construct_mapping(self, node, deep=False):
        seen = set()
        for k, _ in node.value:
            if not isinstance(k, yaml.ScalarNode):
                raise SegmentNamesError(f"a {k.id} as a key is not allowed (line {k.start_mark.line + 1})")
            if k.value == "<<" and k.style is None:
                raise SegmentNamesError(f"the merge key `<<` is not allowed (line {k.start_mark.line + 1})")
            key = self.construct_object(k, deep=deep)
            if key in seen:
                raise SegmentNamesError(f"duplicate key `{key}` (line {k.start_mark.line + 1})")
            seen.add(key)
        return super().construct_mapping(node, deep=deep)


def parse_segment_names(text, unit_ids, where="config/ovl_segment_names.yaml"):
    """{unit id: {generated name: descriptive name}} from the table's text, every rule of the docstring checked."""
    _check_yaml_events(text, where)
    try:
        data = yaml.load(text, Loader=_UniqueKeyLoader)
    except SegmentNamesError as e:
        raise SegmentNamesError(f"{where}: {e}") from None
    except (yaml.YAMLError, RecursionError) as e:                 # RecursionError: PyYAML composes nested collections recursively
        raise SegmentNamesError(f"{where}: cannot be loaded: {e}") from None
    if not isinstance(data, dict):        # no rows is `{}`; an empty or comment-only file is refused above (0 documents)
        raise SegmentNamesError(f"{where}: the document is a {type(data).__name__}, expected a mapping of unit ids")
    table = {}
    for uid, rows in data.items():
        if not isinstance(uid, str) or uid not in unit_ids:
            raise SegmentNamesError(f"{where}: `{uid}` is not a unit of the overlay inventory")
        if not isinstance(rows, dict) or not rows:
            raise SegmentNamesError(f"{where}: {uid}: expected a non-empty mapping of generated name -> descriptive name")
        given = {}
        for gen_name, name in rows.items():
            if not isinstance(gen_name, str) or not DEFAULT_NAME.fullmatch(gen_name):
                raise SegmentNamesError(f"{where}: {uid}: `{gen_name}` is not a generated segment name (text, text_<VRAM>)")
            if not descriptive_stem(name):
                why = " (YAML 1.1 reads it plain as a non-string)" if isinstance(name, str) and name in YAML11_NON_STRING else ""
                raise SegmentNamesError(f"{where}: {uid}: `{name}` (for {gen_name}) is not a descriptive lower-case file stem{why}")
            if name in given:
                raise SegmentNamesError(f"{where}: {uid}: `{name}` names both {given[name]} and {gen_name}")
            given[name] = gen_name
        table[uid] = dict(rows)
    return table


def load_segment_names(unit_ids, path=None):
    path = SEGMENT_NAMES if path is None else Path(path)
    try:
        text = path.read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError) as e:
        raise SegmentNamesError(f"{path}: cannot be read: {e}") from None
    return parse_segment_names(text, unit_ids, where=str(path.relative_to(ROOT) if path.is_relative_to(ROOT) else path))


def _gen_order(name):
    return (0, "") if name == "text" else (1, name)


def dump_segment_names(table, unit_ids):
    """The canonical text of the table: units in inventory order, rows in segment order (`text`, then by vram)."""
    out = [SEGMENT_NAMES_HEADER.rstrip("\n")]
    for uid in unit_ids:
        rows = table.get(uid)
        if not rows:
            continue
        out.append(f"{uid}:")
        out += [f"  {g}: {rows[g]}" for g in sorted(rows, key=_gen_order)]
    if len(out) == 1:
        out.append("{}")
    unknown = sorted(set(table) - set(unit_ids))
    if unknown:
        raise SegmentNamesError(f"unknown unit id(s): {', '.join(unknown)}")
    return "\n".join(out) + "\n"


def segment_names(table, uid, generated):
    """The unit's {generated name: descriptive name}; an entry for a name the generator no longer gives is refused (stale)."""
    rows = table.get(uid, {})
    stale = sorted(set(rows) - set(generated), key=_gen_order)
    if stale:
        raise SegmentNamesError(f"{uid}: stale row(s) in config/ovl_segment_names.yaml: the generator gives no segment "
                                f"{', '.join(stale)} (it gives {', '.join(generated)})")
    return dict(rows)


def generated_names(plan):
    """The default translation-unit names of a unit: plan_rodata's files, or the three-part layout's single `text`."""
    return ["text"] if plan is None else [n for n, _, _ in plan["files"]]


def stage_entries(main_exe, units):
    """{unit id: entry offset} read from the resident stage-entry table of ROCK_NEO.EXE."""
    out = {}
    for u in units:
        if u["kind"] != "stage":
            continue
        slot = STAGE_ENTRY_TABLE + 4 * int(u["id"][2:], 16)
        off = slot - MAIN_LOAD_ADDR + MAIN_HEADER
        pc = struct.unpack_from("<I", main_exe, off)[0]
        out[u["id"]] = pc - int(u["vram"], 16)
    return out


def analyze(unit, payload, entry_offset=None):
    """(code_start, code_end) file offsets for one unit; raises ValueError on a doubtful payload."""
    size = len(payload)
    if size != unit["size"] or size % 4:
        raise ValueError(f"{unit['id']}: payload is {size:#x} bytes, inventory says {unit['size']:#x}")
    words = struct.unpack(f"<{size // 4}I", payload)
    kind = unit["kind"]
    if kind == "stage":
        start = CODE_BEFORE_ENTRY.get(unit["id"], entry_offset)
    elif kind == "shl":
        start = SHL_CODE_OFFSET
    elif kind == "support":
        start = SUPPORT_CODE_OFFSET
    else:
        raise ValueError(f"{unit['id']}: unknown kind {kind}")
    if start is None or start % 4 or not 4 <= start < size:
        raise ValueError(f"{unit['id']}: bad code start {start}")
    returns = [i for i, w in enumerate(words) if w == JR_RA and i * 4 >= start]
    if not returns:
        raise ValueError(f"{unit['id']}: no `jr $ra` after the code start")
    end = (returns[-1] + 2) * 4
    if end > size:
        raise ValueError(f"{unit['id']}: last return has no delay slot inside the payload")
    late = [i * 4 for i in range(end // 4, len(words)) if words[i] & PROLOGUE_MASK == PROLOGUE]
    if late:
        raise ValueError(f"{unit['id']}: function prologue at {late[0]:#x} after code end {end:#x}")
    return start, end


def sign16(v):
    return v - 0x10000 if v & 0x8000 else v


def function_starts(words, vram, start, end):
    """Byte offsets of the functions in [start, end): the word after each `jr $ra` delay slot, unless a branch or `j`
    already seen in the function lands beyond it (multiple returns, epilogue shared by several blocks)."""
    first, last, base = start // 4, end // 4, (vram // 4) & 0x3FFFFFF
    out, limit, i = [first], 0, first
    while i < last:
        w = words[i]
        op = w >> 26
        target = None
        if op in (1, 4, 5, 6, 7):
            target = i + 1 + sign16(w & 0xFFFF)
        elif op == 2:
            target = (w & 0x3FFFFFF) - base
        if target is not None and i < target < last:
            limit = max(limit, target)
        if w == JR_RA:
            if limit <= i + 1 and i + 2 < last:
                out.append(i + 2)
            i += 2
            continue
        i += 1
    return [x * 4 for x in out]


CALL_CLOBBERS = (*range(1, 16), 24, 25, 31)             # at, v0-v1, a0-a3, t0-t7, t8-t9, ra: a callee may change them


def written_reg(w):
    """The register an instruction writes, or None (the GPR file only: hi/lo and the coprocessors' own registers are not tracked)."""
    op, rs, rt, rd = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
    if op == 0:
        return None if w & 0x3F in (0x08, 0x0C, 0x0D, 0x11, 0x13, 0x18, 0x19, 0x1A, 0x1B) else rd
    if op in (1, 2, 4, 5, 6, 7, 0x11, 0x13) or 0x28 <= op <= 0x2F or op >= 0x30:
        return None
    if op == 3:
        return 31
    if op in (0x10, 0x12):                              # mfc0 / mfc2, cfc2
        return rt if rs in (0, 2) else None
    return rt                                           # addi.. lui, loads


def table_dispatches(words, vram, start, end):
    """{table offset in [0, start): sorted indices of the `jr` (not `$ra`) that dispatch through it}, found by following the table's
    address through the code to the indirect jump.

    A forward dataflow over [start, end), joined at every branch target (so a base that is formed before a loop and used
    dozens of instructions later is found), keeps for each register what it holds: the high part of a head address (`lui`), a
    head address (`+ addiu`), either of those with an index added (`addu`), and the word loaded from an indexed head address
    (`lw`). A `jr` of a register holding such a word dispatches through that table, and the table's entries are successors of the
    `jr` (with the state after its delay slot), so a switch inside a case sees what was formed before the outer one; a `jalr` of it
    (a table of callbacks) does not dispatch, nor does a table that no `jr` uses. A call clobbers the caller-saved registers. Which function the entries point into
    is not looked at here (`plan_rodata` does)."""
    first, last = start // 4, end // 4
    starts = [s // 4 for s in function_starts(words, vram, start, end)] + [last]   # the function boundaries `plan_rodata` uses
    state = {}                                          # instruction index -> {reg: frozenset of facts}, the state before it
    work, found = list(range(first, last)), {}
    queued = set(work)

    def head_off(v):
        off = v - vram
        return off if 0 <= off < start and off % 4 == 0 else None

    def step(i, st):
        """the state after instruction i."""
        w = words[i]
        op, rs, rt, rd = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
        if not st and op != 0x0F:
            return st
        out = dict(st)
        facts = st.get(rs, ())
        if op == 0x0F:
            out[rt] = frozenset({("hi", (w & 0xFFFF) << 16, False)})
        elif op in (0x08, 0x09, 0x0D):                  # addi, addiu, ori: a high part plus a low part is a head address
            imm = w & 0xFFFF if op == 0x0D else sign16(w & 0xFFFF)
            new = set()
            for kind, v, ix in facts:
                if kind == "hi" and (off := head_off((v | imm) if op == 0x0D else v + imm)) is not None:
                    new.add(("base", off, ix))
                elif kind == "base" and (off := head_off(vram + v + imm)) is not None:
                    new.add(("base", off, ix))
            out[rt] = frozenset(new)
        elif op == 0x23:                                # lw: from an indexed head address, a table entry
            new = set()
            for kind, v, ix in facts:
                if ix:
                    off = head_off(v + sign16(w & 0xFFFF)) if kind == "hi" else head_off(vram + v + sign16(w & 0xFFFF))
                    if off is not None:
                        new.add(("entry", off, False))
            out[rt] = frozenset(new)
        elif op == 0 and w & 0x3F in (0x20, 0x21, 0x25):  # add, addu, or: a move, or an index added to an address
            if rt == 0 or rs == 0:
                out[rd] = st.get(rs if rt == 0 else rt, frozenset())
            elif w & 0x3F != 0x25:
                new = {(k, v, True) for r in (rs, rt) for k, v, ix in st.get(r, ()) if k in ("hi", "base")}
                out[rd] = frozenset(new)
            else:
                out[rd] = frozenset()
        elif op == 0 and w & 0x3F == 0x08 and rs != 31:  # jr: dispatches through whatever table entry the register holds
            for kind, off, _ in facts:
                if kind == "entry":
                    found.setdefault(off, set()).add(i)
        elif (reg := written_reg(w)) is not None:
            out[reg] = frozenset()
        return {r: f for r, f in out.items() if f}

    def call_state(st):
        return {r: f for r, f in st.items() if r not in CALL_CLOBBERS}

    def case_targets(i, jr_state):
        """the instruction indices a recognised table dispatch (the `jr` at index i, entered with jr_state) can go to: the table's
        entries, read from its first word while they are word-aligned addresses inside the function that holds the `jr`. The table's
        end is not known (the next table follows it directly), so the scan stops at the first word that is not such an address: a
        run into a table of another function adds nothing there (it would join states into a function that does not dispatch through
        this table), a run into a later table of the same function only joins more states into its code."""
        rs = (words[i] >> 21) & 31
        if rs == 31:
            return []
        lo = max(s for s in starts[:-1] if s <= i)
        hi = starts[starts.index(lo) + 1]
        targets = []
        for kind, off, _ in jr_state.get(rs, ()):
            if kind != "entry":
                continue
            for k in range(off // 4, start // 4):
                v = words[k]
                if v % 4 or not lo <= (v - vram) // 4 < hi:
                    break
                targets.append((v - vram) // 4)
        return targets

    while work:
        i = work.pop()
        queued.discard(i)
        out = step(i, state.get(i, {}))
        w = words[i - 1] if i > first else 0            # the instruction before: i is its delay slot when that one branches or jumps
        pop, pfun = w >> 26, w & 0x3F
        branch = pop in (1, 2, 3, 4, 5, 6, 7) or (pop == 0 and pfun in (0x08, 0x09))
        succ = []
        if not branch:
            succ.append((i + 1, out))
        else:
            link = pop == 3 or (pop == 1 and (w >> 16) & 31 in (0x10, 0x11)) or (pop == 0 and pfun == 0x09)
            after = call_state(out) if link else out
            if pop in (1, 4, 5, 6, 7):
                target = i - 1 + 1 + sign16(w & 0xFFFF)
                succ.append((target, out))
            elif pop in (2, 3):
                target = (w & 0x3FFFFFF) - ((vram // 4) & 0x3FFFFFF)
                succ.append((target, out))
            elif pop == 0 and pfun == 0x08:             # a table dispatch: every case entry follows the delay slot with its state
                succ.extend((t, out) for t in case_targets(i - 1, state.get(i - 1, {})))
            unconditional = pop == 2 or (pop == 4 and (w >> 21) & 31 == (w >> 16) & 31) or (pop == 0 and pfun == 0x08)
            if link or not unconditional:
                succ.append((i + 1, after))
            if pop in (3,) or (pop == 0 and pfun == 0x09):
                succ = [(i + 1, after)]                 # a call returns to the next instruction; the callee's code is not followed
        for j, st in succ:
            if not first <= j < last:
                continue
            old = state.get(j)
            if old is None:
                merged = st
            else:
                merged = dict(old)
                for r, f in st.items():
                    merged[r] = merged.get(r, frozenset()) | f
            if merged != old:
                state[j] = merged
                if j not in queued:
                    queued.add(j)
                    work.append(j)
    return {off: sorted(jrs) for off, jrs in sorted(found.items())}


def jump_table_refs(words, vram, start, end):
    """The `switch` tables of the head: {table offset: sorted indices of the `jr`s that dispatch through it} (`table_dispatches`).
    The result equals splat's `jtbl_` labels (checked in all 44 units)."""
    return table_dispatches(words, vram, start, end)


def plan_rodata(unit, payload, start, end):
    """(plan, why): plan is None where the unit keeps the three-part layout, and why says so. Otherwise
    {"rodata": offset of the first jump table, "files": [(name, rodata offset, code offset), ...]}: one entry per translation
    unit, the first `text` (the unit's code start), the next ones `text_<vram>` from the function that owns the first table of
    a parity run (a table's address mod 8 is its object's, as cc1 aligns it to 8 within the object), subject to known code
    boundary overrides.

    A table's owner is the function that holds the `jr` dispatching through it. The unit keeps the three-part layout, with the reason,
    where a table cannot be given to one function with its layout preserved: a `jr` of it in a second function (a table shared by
    functions would be emitted once per function by cc1), or a first entry that is not inside its owner (the function boundaries
    found here are doubtful, or the table is not a switch table)."""
    vram = int(unit["vram"], 16)
    words = struct.unpack(f"<{len(payload) // 4}I", payload)
    if any(w == JR_RA for w in words[: start // 4]):
        return None, "code in the head"
    refs = jump_table_refs(words, vram, start, end)
    if not refs:
        return None, "no jump table in the head"
    starts = function_starts(words, vram, start, end)
    bounds = starts + [end]

    def function_of(i):
        return max(s for s in starts if s <= i * 4)

    tables = sorted(refs)
    owner = {}
    for t in tables:
        owners = {function_of(j) for j in refs[t]}
        if len(owners) > 1:
            return None, f"the table at {t:#x} is dispatched from {len(owners)} functions ({', '.join(f'{vram + o:#010x}' for o in sorted(owners))})"
        owner[t] = owners.pop()
        lo, hi = owner[t], bounds[bounds.index(owner[t]) + 1]
        first = words[t // 4] - vram
        if not (lo <= first < hi and first % 4 == 0):
            return None, f"the first entry of the table at {t:#x} lies outside {vram + lo:#010x}, the function that dispatches it"
    if [owner[t] for t in tables] != sorted(owner[t] for t in tables):
        return None, "the tables are not in the order of their functions"
    runs = []                                  # [(first table, owner of the first table, owner of the last)]
    for t in tables:
        if runs and (runs[-1][0] - t) % 8 == 0:
            runs[-1][2] = owner[t]
        else:
            runs.append([t, owner[t], owner[t]])
    files = [("text", tables[0], start)]
    for prev, run in zip(runs, runs[1:]):
        first_table, first_owner, _ = run
        if first_owner <= prev[2]:
            return None, "a function owns tables of both parities"
        code_start = CODE_BOUNDARY_OVERRIDES.get((unit["id"], first_owner), first_owner)
        if code_start not in starts or not prev[2] < code_start <= first_owner:
            raise ValueError(f"{unit['id']}: invalid code boundary {code_start:#x} for rodata at {first_table:#x}")
        files.append((f"text_{vram + code_start:08X}", first_table, code_start))
    return {"rodata": tables[0], "files": files}, "ok"


def render(unit, version, start, end, plan=None, names=None):
    """The splat yaml text for one unit. Written from a template (not yaml.dump) to keep hex. `plan` is plan_rodata's, `names` the
    unit's descriptive segment names (`segment_names`), applied to the `.rodata` and `c` rows."""
    uid, vram, size = unit["id"], int(unit["vram"], 16), unit["size"]
    names = names or {}
    seg = """  - name: {name}
    type: code
    align: 4                # the default 16 would pad the file order (ld __romPos)
    start: {start:#x}
    vram: {vram:#010x}
    subsegments:
{subs}
"""
    if plan is None:
        layout = (f"Three top-level segments, one linker\n# section each, because the file order is data (id word + tables), code, then data:\n"
                  f"#   head  {vram:#010x}..{vram + start:#010x}   text  ..{vram + end:#010x}   data  ..{vram + size:#010x}")
        head = seg.format(name=f"{uid}_head", start=0, vram=vram, subs="      - [0x0, data, head]")
        text = seg.format(name=f"{uid}_text", start=start, vram=vram + start, subs=f"      - [{start:#x}, c, {names.get('text', 'text')}]")
        migrate = "False"
    else:
        ro, files = plan["rodata"], plan["files"]
        layout = (f"Three top-level segments, one linker\n# section each: head (what precedes the first jump table), text (the jump tables as the `.rodata` of the\n"
                  f"# C files, then their code; {len(files)} translation unit{'s' if len(files) > 1 else ''}, docs/rodata.md \"Overlays\"), data:\n"
                  f"#   head  {vram:#010x}..{vram + ro:#010x}   text  ..{vram + end:#010x}   data  ..{vram + size:#010x}")
        head = seg.format(name=f"{uid}_head", start=0, vram=vram, subs="      - [0x0, data, head]") if ro else ""
        subs = ([f"      - [{r:#x}, .rodata, {names.get(n, n)}]" for n, r, _ in files]
                + [f"      - [{c:#x}, c, {names.get(n, n)}]" for n, _, c in files])
        text = seg.format(name=f"{uid}_text", start=ro, vram=vram + ro, subs="\n".join(subs))
        migrate = "True"
    return f"""{MARKER}
# Overlay {uid} ({unit["kind"]}): {size:#x} bytes at {vram:#010x}. {layout}
# The GENERATED marker above says tools/gen_ovl_yaml.py owns this file; see its docstring.
sha1: {unit["sha1"]}
options:
  basename: {uid}
  target_path: extract/{version}/ovl/{uid}.bin
  base_path: ..
  platform: psx
  compiler: GCC
  global_vram_start: 0x80010000     # names main's functions/data, so calls into ROCK_NEO.EXE are symbolic
  global_vram_end: 0x80200000
  asm_path: asm/{version}/ovl/{uid}
  src_path: src/ovl/{uid}
  build_path: build/{version}/ovl/{uid}
  ld_script_path: build/{version}/ovl/{uid}.ld
  undefined_funcs_auto_path: build/{version}/ovl/{uid}.undefined_funcs_auto.txt
  undefined_syms_auto_path: build/{version}/ovl/{uid}.undefined_syms_auto.txt
  symbol_addrs_path:
    - config/symbols.{version}.main.psyq.txt
    - config/symbols.{version}.main.txt
    - config/symbols.{version}.ovl.{uid}.txt
  section_order: [.rodata, .text, .data, .sdata, .sbss, .bss]
  generate_asm_macros_files: False
  subalign: 4
  ld_align_section_vram_end: False
  ld_align_segment_vram_end: False
  asm_inc_header: ""
  auto_decompile_empty_functions: False
  create_asm_dependencies: True
  find_file_boundaries: False
  migrate_rodata_to_functions: {migrate}
  asm_jtbl_label_macro: jlabel
  use_legacy_include_asm: False
segments:
{head}{text}""" + seg.format(name=f"{uid}_data", start=end, vram=vram + end, subs=f"      - [{end:#x}, data, data]") + f"  - [{size:#x}]\n"


def is_generated(path):
    return path.exists() and path.read_text().startswith(MARKER)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    ap.add_argument("--unit", action="append", help="unit id(s) (default: all)")
    ap.add_argument("--check", action="store_true", help="compare only; exit 1 on a difference")
    args = ap.parse_args(argv)
    version = args.version
    units = load_units(version)
    try:
        table = load_segment_names([u["id"] for u in units])
    except SegmentNamesError as e:
        print(f"gen_ovl_yaml: error: {e}", file=sys.stderr)
        return 2
    if args.unit:
        units = [u for u in units if u["id"] in args.unit]
    main_exe = (ROOT / "extract" / version / "disc" / "ROCK_NEO.EXE").read_bytes()
    entries = stage_entries(main_exe, units)
    stale, rendered = [], []
    for u in units:
        payload = (ROOT / "extract" / version / "ovl" / f"{u['id']}.bin").read_bytes()
        start, end = analyze(u, payload, entries.get(u["id"]))
        plan, why = plan_rodata(u, payload, start, end)
        if plan is None:
            print(f"{u['id']}: three-part layout ({why})", file=sys.stderr)
        try:
            names = segment_names(table, u["id"], generated_names(plan))
        except SegmentNamesError as e:
            print(f"gen_ovl_yaml: error: {e}", file=sys.stderr)
            return 2                            # before any file is written
        rendered.append((u, render(u, version, start, end, plan, names)))
    for u, text in rendered:
        path = splat_yaml_path(version, u["id"])
        if path.exists() and not is_generated(path):
            continue
        if args.check:
            if not path.exists() or path.read_text() != text:
                stale.append(path.name)
            continue
        path.write_text(text)
        sym = symbols_path(version, u["id"])
        if not sym.exists():
            sym.write_text(f"// Game symbols for overlay {u['id']}. Format: name = 0x8XXXXXXX; // type:func size:0x..\n")
    if stale:
        print("stale: " + ", ".join(stale), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

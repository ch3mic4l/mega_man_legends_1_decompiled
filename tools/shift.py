#!/usr/bin/env python3
"""Shifted builds of main (M5; docs/shift.md): subcommands, one per step of the mechanism.

  shift.py ld --script build/us/main.ld --bss-source asm/us/main/data/88958.bss.s --out DIR/main.shift.ld
              --trim-source DIR/main/shift/88958.bss.trim.s --trim-object build/us/main/shift/88958.bss.trim.s.o
              (--pads RO,TEXT,DATA,SDATA,BSS | --seed N) [--manifest DIR/main.shift.json]
  shift.py syms --manifest DIR/main.shift.json --splat config/splat.us.main.yaml --out DIR/main.undefined_syms_auto.txt LIST...

`ld` derives the link script of a shifted main from splat's (`build/us/main.ld`) and the source of its last bss object:

  * a pad (`. += N;`) immediately before each of `main_RODATA_START`, `main_TEXT_START`, `main_DATA_START`,
    `main_SDATA_START` and `main_BSS_START`, so a section moves by the sum of the pads up to and including its own;
    the pad bytes are the section's fill (zero);
  * splat's literal `_gp = 0x...;` becomes `_gp = main_SDATA_START;` (gp is the start of `.sdata`);
  * size-preserving tail (gate D7, "option 3"): the last bss object of `.main` ends in a zero fill that reaches the next
    output section (the SHL slot). That object is replaced by a copy cut before the fill (`--trim-source`, written for
    the assembler) plus the fill's label, now defined by ld right after the real bss, and a section-relative
    `. = <size of .main>;` (the absolute form makes a huge section: ld reads the number as an offset in the output
    section). `.main` thus keeps its size and the EXE its size; the pads are paid for out of the fill. A shifted
    link fails (ld) when the real bss, moved by the pads, no longer fits before the slot.

Nothing is guessed: an anchor line that is missing or appears twice, a tail that is not all zero words, is not the last
thing in the last bss object, or does not end at the next section's address is an error naming what was expected. So is
anything in `.main` that is not a marker, `FILL(...)`, an assignment (not to `.`) or an input statement (`file(...)`,
`*(...)`), and any input statement that is not between one of the five supported `main_<SECTION>_START` ... `_END` pairs
(an input between `main_SBSS_START`/`_END`, or between no pair, is refused naming the line; empty extra pairs are fine);
pairs may not nest or overlap. The number of input statements per supported section goes into the manifest
(`input_counts`) for `syms`'s cross-check.

Pads are multiples of 0x10, at least 0, and their sum must not exceed the fill (0x13178 bytes for the US build): a bigger
total is refused before anything is written. `--pads` gives them explicitly (hex or decimal); `--seed N` derives them:

    pad(section) = 0x10 * (int.from_bytes(sha256(f"mml-shift-v1:{N}:{SECTION}".encode()).digest()[:4], "big") % 0x81)

for SECTION in RODATA TEXT DATA SDATA BSS, so each is 0..0x800 in steps of 0x10 (at most 0xA000 in all), the same for the
same seed on every machine. A manifest (JSON, `--manifest`, default: `--out` with `.json` instead of `.ld`) records seed,
pads, the sections' cumulative moves, the tail symbol, address and size, `.main`'s size and the input statements per
section, for the later steps.

`syms` rebases the absolute-symbol lists (`name = 0xADDR;`: splat's `*.undefined_syms_auto.txt` / `*.undefined_funcs_auto.txt`
and the filtered `<id>.undefined.ld` of an overlay) so the symbols follow the shift: an address inside main's image
moves by the delta of the section that holds it (the manifest's cumulative `section_deltas`), an address outside the
image (overlay windows, the SHL slot, hardware, scratchpad, KSEG1, ...) stays. The section that holds an address is
decided on the ORIGINAL layout, derived from the splat yaml that links main (`--splat config/splat.us.main.yaml`: each
section starts where its first subsegment does, `.rodata`/`rodata` -> rodata, `c`/`asm`/`hasm` -> text, `data` -> data,
`sdata` -> sdata, `bss` -> bss, any other type (`sbss` too) refused; a subsegment's `linker_section_order` or `linker_section`
other than its type's own section, `linker_entry: false`, an `auto_link_sections` entry that is not one of the five
sections and a noload bss refused too (`read_main` lists them); bss ends where `.main` does, the manifest's size, which
must agree with the segment after main), never on a build output: no ELF is read, the shifted tree needs no default
build. Sections out of order or in two runs are refused, and so is a tail outside bss. As a backstop the number of inputs per
section that the yaml makes splat write (one per subsegment, plus the inputs splat adds itself for every text file:
`yaml_input_counts`) must equal the manifest's `input_counts`, the number `ld` counted in splat's script. The addresses of the zero tail
(the manifest's tail symbol to the end of `.main`) move with bss, and an address there that would move past the end of
`.main` is an error. Nothing is guessed: an address in a gap between two sections, or on a boundary (the first byte of
a section that is also the end of the one before) where the two deltas differ, is an error naming the symbol and both
candidates, and so is every line that is not an assignment of a `0x` number to a name, a comment (`/* ... */` over
several lines, `//` or `#` to the end of the line) or blank: after the `;` of an assignment only whitespace and a
comment may follow (a second assignment, a decimal number, any other statement is an error naming the line; an
assignment-looking line inside a block comment is a comment). Comments and blanks are kept unchanged, in order, with their
own line ends (CRLF, CR, LF are bytes, never translated); several lists are concatenated into `--out`. Zero deltas
give a byte-identical file.
`syms` prints one line with the counts (symbols rebased per section, in the tail, outside main).

Only main moves, and only its own link. What is left for the overlays and the disc of a shifted tree to work with
non-zero pads are the references that are not symbols (`shift.py fixup`, later): numeric words, `lui` pairs, `j`, literal
low halves, and absolute symbols whose use crosses sections (`tools/absrefs.py`; docs/shift.md). Zero pads give a link
byte-identical to the normal one.
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

import yaml

SECTIONS = ("RODATA", "TEXT", "DATA", "SDATA", "BSS")
PAD_STEP = 0x10
SEED_STEPS = 0x81  # 0..0x80 steps of PAD_STEP: pads of 0..0x800
SEED_TAG = "mml-shift-v1"
MANIFEST_VERSION = 2

OBJ_RE = re.compile(r"^(?P<indent>\s*)(?P<obj>\S+\.o)\((?P<sec>[^)]*)\);\s*$")
GP_RE = re.compile(r"^\s*_gp\s*=\s*0[xX][0-9A-Fa-f]+\s*;\s*$")
MARKER_RE = re.compile(r"^(?P<indent>\s*)main_(?P<sec>[A-Z]+)_START\s*=\s*\.\s*;\s*$")
# any `main_<NAME>_START = .;` / `_END` marker splat may emit in `.main` (the five supported ones, `main_SBSS_*`, ...)
MARKER_ANY_RE = re.compile(r"^\s*main_(?P<name>\w+?)_(?P<kind>START|END)\s*=\s*\.\s*;\s*$")
FILL_RE = re.compile(r"^FILL\s*\([^()]*\)\s*;$")
# `sym = expr;`, `. = expr;`, `. += expr;` (comments already blanked out)
ASSIGN_STMT_RE = re.compile(r"^(?P<lhs>[A-Za-z_.$][\w.$]*)\s*[-+*/&|]?=[^;]*;$")
# an input statement as splat writes it: `<file>(<sections>);` or `*(<sections>);`; the file has a `.` or `/` in it, so
# that `BYTE(0);`, `ASSERT(...)` and the like are not taken for one
INPUT_RE = re.compile(r"^(?P<file>\*|[^\s=;()]*[./][^\s=;()]*)\s*\((?P<secs>[^()]*)\)\s*;$")
SECTION_RE = re.compile(r"^\s*(?P<name>\.[A-Za-z_]\w*)\s+(?P<addr>0[xX][0-9A-Fa-f]+)\s*:")
# a data line of a spimdisasm .s: /* ROM VRAM WORD */ .word 0x...
WORD_RE = re.compile(r"^\s*/\*\s*[0-9A-Fa-f]+\s+(?P<vram>[0-9A-Fa-f]{8})\s+[0-9A-Fa-f]{8}\s*\*/\s+\.word\s+(?P<val>0[xX][0-9A-Fa-f]+)\s*$")
DLABEL_RE = re.compile(r"^dlabel\s+(?P<name>\S+)\s*$")
ENDDLABEL_RE = re.compile(r"^enddlabel\s+(?P<name>\S+)\s*$")
NONMATCHING_RE = re.compile(r"^nonmatching\s+(?P<name>\S+)\s*$")


class ShiftError(ValueError):
    """A shape the tool does not know how to shift, or pads it refuses."""


# --- pads ---------------------------------------------------------------------------------------------------------

def check_pads(pads):
    """`pads` ({SECTION: bytes}) after checking each is a multiple of PAD_STEP and not negative."""
    if set(pads) != set(SECTIONS):
        raise ShiftError(f"pads must name exactly {', '.join(SECTIONS)}")
    for sec, v in pads.items():
        if v < 0 or v % PAD_STEP:
            raise ShiftError(f"pad {sec} = {v:#x}: must be a multiple of {PAD_STEP:#x} and not negative")
    return dict(pads)


def parse_pads(text):
    """`RO,TEXT,DATA,SDATA,BSS` (hex or decimal numbers, in the order of SECTIONS) as {SECTION: bytes}."""
    parts = [p.strip() for p in text.split(",")]
    if len(parts) != len(SECTIONS):
        raise ShiftError(f"--pads: expected {len(SECTIONS)} comma-separated numbers ({','.join(SECTIONS)}), "
                         f"got {len(parts)}: {text!r}")
    out = {}
    for sec, p in zip(SECTIONS, parts):
        try:
            out[sec] = int(p, 0)
        except ValueError:
            raise ShiftError(f"--pads: {sec}: not a number: {p!r}") from None
    return check_pads(out)


def seed_pads(seed):
    """The pads of `--seed`: see the module docstring for the formula."""
    if seed < 0:
        raise ShiftError(f"--seed {seed}: must not be negative")
    out = {}
    for sec in SECTIONS:
        digest = hashlib.sha256(f"{SEED_TAG}:{seed}:{sec}".encode()).digest()
        out[sec] = PAD_STEP * (int.from_bytes(digest[:4], "big") % SEED_STEPS)
    return out


def cumulative(pads):
    """{SECTION: how far the section moves}: the sum of the pads up to and including its own."""
    out, total = {}, 0
    for sec in SECTIONS:
        total += pads[sec]
        out[sec] = total
    return out


# --- the splat link script ----------------------------------------------------------------------------------------

def _hex(text):
    return int(text, 16)


def main_block(lines):
    """(first line index after the `.main` header, index of the next output section's header, `.main` address,
    next section's address). ShiftError unless exactly one `.main <addr> :` header is followed by another section."""
    heads = [(i, m) for i, l in enumerate(lines) if (m := SECTION_RE.match(l))]
    mains = [k for k, (_, m) in enumerate(heads) if m["name"] == ".main"]
    if len(mains) != 1:
        raise ShiftError(f"expected exactly one `.main <address> :` output section in the link script, found {len(mains)}")
    k = mains[0]
    if k + 1 >= len(heads):
        raise ShiftError("expected an output section after `.main` (the SHL slot), found none")
    (i, m), (j, nxt) = heads[k], heads[k + 1]
    return i + 1, j, _hex(m["addr"]), _hex(nxt["addr"])


class MainScan:
    """What the structure of splat's `.main` is, line by line, comments blanked out (`scan_main`).

    `lo`, `hi`, `main_addr`, `next_addr`: as `main_block`; `masked`: the lines of the script with comments blanked out;
    `starts`, `ends`: {SECTION: line index} of the five supported markers; `inputs`: [(line index, pair name, object,
    sections)] for every input statement of `.main`, the pair being the one it lies in (`RODATA`, ...); `counts`:
    {section (lower case): number of input statements in its pair}."""

    def __init__(self, lines):
        self.lo, self.hi, self.main_addr, self.next_addr = main_block(lines)
        try:
            self.masked = [m for _, m in mask_comments(lines)]
        except ShiftError as e:
            raise ShiftError(f"link script:{e}") from None
        self.starts, self.ends, self.inputs = {}, {}, []
        self._scan(lines)
        self.counts = {sec.lower(): sum(1 for _, pair, _, _ in self.inputs if pair == sec) for sec in SECTIONS}

    def _scan(self, lines):
        masked = self.masked
        # the body: between the `{` that follows the `.main` header and the first `}`; nothing else in it may be a brace
        lo = next((i for i in range(self.lo, self.hi) if masked[i].strip()), None)
        if lo is None or masked[lo].strip() != "{":
            raise ShiftError("expected `{` right after the `.main` header in the link script")
        hi = next((i for i in range(lo + 1, self.hi) if masked[i].strip() == "}"), None)
        if hi is None:
            raise ShiftError("expected a `}` closing the `.main` section in the link script")
        lo += 1
        events = [(i, m) for i in range(lo, hi) if (m := MARKER_ANY_RE.match(masked[i]))]
        for sec in SECTIONS:
            for kind, into in (("START", self.starts), ("END", self.ends)):
                hits = [i for i, m in events if m["name"] == sec and m["kind"] == kind]
                if len(hits) != 1:
                    raise ShiftError(f"expected exactly one `main_{sec}_{kind} = .;` in the link script's `.main` section, "
                                     f"found {len(hits)}")
                into[sec] = hits[0]
        # the pairs: START ... END, one at a time (splat never nests or overlaps them)
        by_line = dict(events)
        open_pair, open_at = None, None
        pair_of = {}
        for i in range(lo, hi):
            m = by_line.get(i)
            if m:
                name = m["name"]
                if m["kind"] == "START":
                    if open_pair is not None:
                        raise ShiftError(f"line {i + 1}: `main_{name}_START` opens a marker pair while the pair "
                                         f"`main_{open_pair}_START` (line {open_at + 1}) is still open")
                    open_pair, open_at = name, i
                else:
                    if open_pair != name:
                        raise ShiftError(f"line {i + 1}: `main_{name}_END` closes "
                                         + (f"the pair `main_{open_pair}_START` (line {open_at + 1}), not its own"
                                            if open_pair else "no open pair"))
                    open_pair = None
                continue
            text = masked[i].strip()
            if not text or FILL_RE.match(text):
                continue
            a = ASSIGN_STMT_RE.match(text)
            if a:
                if a["lhs"] == ".":
                    raise ShiftError(f"line {i + 1}: `{text}` moves the location counter inside `.main`: the sections' "
                                     f"ranges are the markers' and the pads are the shift's alone")
                continue
            inp = INPUT_RE.match(text)
            if not inp:
                raise ShiftError(f"line {i + 1}: unrecognized statement in `.main`: {text!r} (expected a marker, "
                                 f"FILL, an assignment or an input statement)")
            if open_pair is None:
                raise ShiftError(f"line {i + 1}: input statement `{text}` lies outside every `main_<SECTION>_START` ... "
                                 f"`_END` pair (the five supported: {', '.join(SECTIONS)})")
            if open_pair not in SECTIONS:
                raise ShiftError(f"line {i + 1}: input statement `{text}` lies between `main_{open_pair}_START` and "
                                 f"`main_{open_pair}_END`: this shift supports five sections ({', '.join(SECTIONS)}); "
                                 f"{open_pair} would need its own pad")
            self.inputs.append((i, open_pair, inp["file"], inp["secs"].strip()))
        if open_pair is not None:
            raise ShiftError(f"the marker pair `main_{open_pair}_START` (line {open_at + 1}) is never closed")


def scan_main(lines):
    """MainScan of the script `lines` (a list of lines). ShiftError on a `.main` that is not a sequence of the five
    supported marker pairs holding only input statements, with nothing else that places bytes."""
    return MainScan(lines)


def last_bss_object(ld_text):
    """(object path, line index) of the last statement of `.main`'s bss: the `<obj>(.bss);` line directly before
    `main_BSS_END = .;`. ShiftError when `.main` has no such shape."""
    lines = ld_text.splitlines()
    scan = scan_main(lines)
    lo = scan.lo
    i = scan.ends["BSS"] - 1
    while i >= lo and not scan.masked[i].strip():
        i -= 1
    m = OBJ_RE.match(lines[i]) if i >= lo else None
    if not m or m["sec"].strip() != ".bss":
        raise ShiftError("expected the last statement before `main_BSS_END = .;` to be `<object>.o(.bss);`, "
                         f"found {lines[i].strip()!r}" if i >= lo else "expected an object before `main_BSS_END = .;`")
    return m["obj"], i


def analyze_tail(blob_text, tail_end):
    """The zero tail of the bss blob source: (label, first address, size in bytes, line index of its `nonmatching` line).

    The tail is the blob's last data label. ShiftError unless it is made of `.word 0x0` lines only, at consecutive
    addresses, preceded by `nonmatching <label>`, closed by `enddlabel <label>`, and its last byte is the one before
    `tail_end`."""
    lines = blob_text.splitlines()
    labels = [i for i, l in enumerate(lines) if DLABEL_RE.match(l)]
    if not labels:
        raise ShiftError("expected a `dlabel` in the bss source, found none")
    d = labels[-1]
    name = DLABEL_RE.match(lines[d])["name"]
    nm = [i for i, l in enumerate(lines) if (m := NONMATCHING_RE.match(l)) and m["name"] == name]
    if len(nm) != 1 or nm[0] > d or any(l.strip() for l in lines[nm[0] + 1:d]):
        raise ShiftError(f"expected exactly one `nonmatching {name}` line directly before the last `dlabel {name}`")
    words, i = [], d + 1
    while i < len(lines) and not ENDDLABEL_RE.match(lines[i]):
        if lines[i].strip():
            m = WORD_RE.match(lines[i])
            if not m:
                raise ShiftError(f"the tail `{name}` must hold only `.word` lines; line {i + 1} is {lines[i].strip()!r}")
            words.append((_hex(m["vram"]), int(m["val"], 16)))
        i += 1
    if i >= len(lines) or ENDDLABEL_RE.match(lines[i])["name"] != name or any(l.strip() for l in lines[i + 1:]):
        raise ShiftError(f"expected `enddlabel {name}` as the last line of the bss source (the tail must be its last label)")
    if not words:
        raise ShiftError(f"the tail `{name}` is empty")
    if any(v for _, v in words):
        raise ShiftError(f"the tail `{name}` must be all zero; it has a non-zero word at {next(a for a, v in words if v):#x}")
    start = words[0][0]
    if any(a != start + 4 * k for k, (a, _) in enumerate(words)):
        raise ShiftError(f"the tail `{name}` must be consecutive words")
    size = 4 * len(words)
    if start + size != tail_end:
        raise ShiftError(f"the tail `{name}` must end at {tail_end:#x} (the next output section); it ends at {start + size:#x}")
    return name, start, size, nm[0]


def shift_script(ld_text, blob_text, pads, trim_object):
    """(shifted script, trimmed blob source, manifest dict) for splat's `ld_text`, the source of its last bss object
    `blob_text` and `pads` ({SECTION: bytes}). `trim_object` is the object path the script names instead of the blob's.
    ShiftError on any shape it cannot shift and when the pads' sum is more than the tail."""
    pads = check_pads(pads)
    lines = ld_text.splitlines()
    scan = scan_main(lines)
    lo, hi, main_addr, next_addr = scan.lo, scan.hi, scan.main_addr, scan.next_addr
    markers = scan.starts
    at = [markers[sec] for sec in SECTIONS]
    if at != sorted(at):
        order = ", ".join(sec for _, sec in sorted(zip(at, SECTIONS)))
        raise ShiftError(f"the link script places main's sections in the order {order}; the cumulative deltas of the "
                         f"manifest assume {', '.join(SECTIONS)}")
    obj, obj_line = last_bss_object(ld_text)
    if sum(1 for l in lines[lo:hi] if (m := OBJ_RE.match(l)) and m["obj"] == obj) != 1:
        raise ShiftError(f"expected the bss blob object {obj} exactly once in `.main`")
    tail, tail_addr, tail_size, cut = analyze_tail(blob_text, next_addr)
    total = sum(pads.values())
    if total > tail_size:
        raise ShiftError(f"the pads add up to {total:#x} bytes, more than the {tail_size:#x} bytes of zero fill "
                         f"({tail} to {next_addr:#x}) they are taken from")
    gp = [i for i in range(len(lines)) if GP_RE.match(lines[i])]
    if len(gp) != 1:
        raise ShiftError(f"expected exactly one `_gp = 0x...;` line in the link script, found {len(gp)}")
    out = list(lines)
    out[gp[0]] = re.sub(r"_gp\s*=.*$", "_gp = main_SDATA_START;", lines[gp[0]])
    ind = OBJ_RE.match(lines[obj_line])["indent"]
    # bottom-up, so the indices of what is still to do stay valid
    out[obj_line:obj_line + 1] = [f"{ind}{trim_object}(.bss);", f"{ind}{tail} = .;", f"{ind}. = {next_addr - main_addr:#x};"]
    for sec, i in sorted(markers.items(), key=lambda kv: -kv[1]):
        out.insert(i, f"{MARKER_RE.match(lines[i])['indent']}. += {pads[sec]:#x};")
    script = "\n".join(out) + ("\n" if ld_text.endswith("\n") else "")
    blob = blob_text.splitlines()
    trimmed = "\n".join(blob[:cut]) + "\n"
    manifest = {
        "version": MANIFEST_VERSION,
        "pads": {sec.lower(): pads[sec] for sec in SECTIONS},
        "section_deltas": {sec.lower(): d for sec, d in cumulative(pads).items()},
        "total_pad": total,
        "tail_symbol": tail,
        "tail_address": tail_addr,
        "tail_size": tail_size,
        "tail_symbol_delta": total,
        "main_size": next_addr - main_addr,
        "input_counts": scan.counts,
    }
    return script, trimmed, manifest


# --- absolute-symbol lists ----------------------------------------------------------------------------------------

# a statement that assigns a number to a name, as splat writes it, with the comments of the line already blanked
# out (`mask_comments`): nothing may follow the `;`
ASSIGN_RE = re.compile(r"^(?P<pre>\s*(?P<name>[A-Za-z_.$][\w.$]*)\s*=\s*)(?P<num>0[xX][0-9A-Fa-f]+)(?P<post>\s*;\s*)$")
# the recognized comments: `/* ... */` (several lines), and to the end of the line from `//` or `#`
LINE_COMMENTS = ("//", "#")
MAX_ERRORS_SHOWN = 25
# splat segment subsegment type -> the main section it is linked into (a type not listed is refused)
SECTION_OF_TYPE = {"c": "TEXT", "asm": "TEXT", "hasm": "TEXT", "rodata": "RODATA", ".rodata": "RODATA",
                   "data": "DATA", ".data": "DATA", "sdata": "SDATA", ".sdata": "SDATA",
                   "bss": "BSS", ".bss": "BSS"}
# subsegment types that would put code or data in `.sbss`, which this implementation does not place (it has no pad of its
# own: splat emits `main_SBSS_START` apart from `main_BSS_START`, and the five-section shift inserts only the latter)
SBSS_TYPES = ("sbss", ".sbss")


def split_lines(text):
    """`text` as lines with their own line ends (`\\r\\n`, `\\r` or `\\n`, whichever each has; nothing else ends a line)."""
    return re.findall(r"[^\r\n]*(?:\r\n|\r|\n)|[^\r\n]+", text)


# the link order of main's sections that this implementation supports: `Layout`'s ranges and the manifest's cumulative
# deltas assume RODATA, TEXT, DATA, SDATA, then BSS (a `.sbss` name in the order is accepted while nothing is linked into it: `yaml_markers`, `shift_script`)
SUPPORTED_ORDER = (".rodata", ".text", ".data", ".sdata")
BSS_KINDS = (".sbss", ".bss")


def effective_section_order(cfg, seg):
    """The `section_order` splat links the segment `seg` of the yaml `cfg` in, by splat's own rule: splat/segtypes/
    segment.py `parse_segment_section_order` takes the segment's own `section_order` (a dict segment only) else
    `options.opts.section_order` (the yaml's `options.section_order`, default `.text .data .rodata .bss`), and
    splat/segtypes/linker_entry.py `LinkerWriter.add` keeps, in that order, only the names that the GLOBAL list also
    has. With `ld_legacy_generation` splat does not impose `section_order` at all (the entries' own order, which
    `yaml_markers` checks, is the link order), so nothing is derived from it (None)."""
    opts = cfg["options"]
    if opts.get("ld_legacy_generation", False):
        return None
    given = opts.get("section_order", [".text", ".data", ".rodata", ".bss"])
    own = seg.get("section_order", given)
    if not isinstance(given, list) or not isinstance(own, list):
        raise ValueError("section_order is not a list")
    return [name for name in own if name in given]


def check_section_order(order, where):
    """ShiftError unless `order` (from `effective_section_order`; None = legacy generation) is the supported one."""
    if order is None:
        return
    rest = order[4:]
    if tuple(order[:4]) != SUPPORTED_ORDER or not rest or len(set(rest)) != len(rest) or any(k not in BSS_KINDS for k in rest):
        raise ShiftError(f"{where}: splat links main's sections in the order {', '.join(order) or '(none)'}; this "
                         f"implementation supports {', '.join(SUPPORTED_ORDER)}, then {' / '.join(BSS_KINDS)} "
                         f"(`options.section_order`, or the main segment's own)")


# the linker section a type's subsegment is linked into (splat's `get_linker_section`): also the only value of the
# subsegment's `linker_section_order` / `linker_section` that this implementation accepts
NATURAL_SECTION = {"TEXT": ".text", "RODATA": ".rodata", "DATA": ".data", "SDATA": ".sdata", "BSS": ".bss"}
SECTION_OF_NATURAL = {v: k for k, v in NATURAL_SECTION.items()}
DEFAULT_AUTO_LINK = [".data", ".rodata", ".bss"]  # splat's `options.auto_link_sections` default


def read_main(splat_yaml):
    """(where, cfg, segment index, segment dict, segments, entries) of the main segment of the splat yaml; `entries`:
    [(name, kind, section, vram)] in yaml order, one per subsegment. ShiftError on whatever makes the section of an input
    differ from the one its type says (the options audited in docs/shift.md, "Which section holds an address"):

      * the segment's effective `section_order` (`check_section_order`) and a `ld_bss_is_noload` bss (a second output
        section, `.main_bss`);
      * a subsegment's `linker_section_order` (splat/segtypes/segment.py `get_linker_section_order`: the marker pair
        the input lands in) or `linker_section` (`get_linker_section_linksection`: the input section it names) other
        than its type's own, and `linker_entry: false` (no input at all);
      * an `auto_link_sections` entry other than the five sections (splat/segtypes/common/code.py
        `_insert_all_auto_sections` adds an input to that section for every text file);
      * a subsegment type that is not in `SECTION_OF_TYPE` (`sbss`, `pad`, `linker_offset`, `bin`, ...)."""
    try:
        cfg = yaml.safe_load(Path(splat_yaml).read_text())
        base = cfg["options"]["basename"]
        segments = cfg["segments"]
    except (OSError, yaml.YAMLError, KeyError, TypeError) as e:
        raise ShiftError(f"--splat {splat_yaml}: not a splat yaml ({type(e).__name__}: {e})") from None
    where = f"--splat {splat_yaml}"
    heads = [(i, g) for i, g in enumerate(segments) if isinstance(g, dict) and g.get("name") == base]
    if len(heads) != 1:
        raise ShiftError(f"{where}: expected exactly one segment named {base!r}, found {len(heads)}")
    index, seg = heads[0]
    try:
        seg_start, seg_vram, subs = int(seg["start"]), int(seg["vram"]), seg["subsegments"]
    except (KeyError, TypeError, ValueError) as e:
        raise ShiftError(f"{where}: segment {base!r} lacks start/vram/subsegments ({type(e).__name__}: {e})") from None
    try:
        order = effective_section_order(cfg, seg)
    except (KeyError, TypeError, ValueError, AttributeError) as e:
        raise ShiftError(f"{where}: cannot read the section order ({type(e).__name__}: {e})") from None
    check_section_order(order, where)
    opts = cfg["options"]
    if opts.get("ld_bss_is_noload", opts.get("platform", "psx") != "psx"):
        raise ShiftError(f"{where}: `ld_bss_is_noload` puts bss in a second output section, not between "
                         f"main_BSS_START and main_BSS_END of `.main`")
    auto = opts.get("auto_link_sections", DEFAULT_AUTO_LINK)
    if not isinstance(auto, list) or any(a not in SECTION_OF_NATURAL for a in auto):
        raise ShiftError(f"{where}: `auto_link_sections` {auto!r}: only {', '.join(SECTION_OF_NATURAL)} are supported "
                         f"(splat adds an input in each listed section for every text file)")
    entries = []
    for sub in subs:
        try:
            if isinstance(sub, dict):
                start, kind = int(sub["start"]), sub["type"]
                vram = int(sub["vram"]) if "vram" in sub else seg_vram + start - seg_start
                name = str(sub["name"]) if "name" in sub else f"{start:X}"
            else:
                start, kind = int(sub[0]), sub[1]
                vram = seg_vram + start - seg_start
                name = str(sub[2]) if len(sub) > 2 else f"{start:X}"
        except (KeyError, IndexError, TypeError, ValueError) as e:
            raise ShiftError(f"{where}: cannot read subsegment {sub!r} ({type(e).__name__}: {e})") from None
        if kind in SBSS_TYPES:
            raise ShiftError(f"{where}: subsegment {sub!r}: type {kind!r}: this shift supports five sections; an sbss "
                             f"subsegment would need its own pad")
        if kind not in SECTION_OF_TYPE:
            raise ShiftError(f"{where}: subsegment {sub!r}: type {kind!r} has no known section "
                             f"(known: {', '.join(sorted(SECTION_OF_TYPE))})")
        sec = SECTION_OF_TYPE[kind]
        if isinstance(sub, dict):
            natural = NATURAL_SECTION[sec]
            for key in ("linker_section_order", "linker_section"):
                value = str(sub[key]) if key in sub else natural
                if value != natural:
                    raise ShiftError(f"{where}: subsegment {sub!r}: `{key}: {value}` links a {kind} subsegment other "
                                     f"than into {natural}; the sections' ranges are derived from the types, so only "
                                     f"{natural} (or nothing) is accepted")
            if not sub.get("linker_entry", True):
                raise ShiftError(f"{where}: subsegment {sub!r}: `linker_entry: false` leaves out its input; the "
                                 f"sections' counts and ranges are derived from every subsegment")
        entries.append((name, kind, sec, vram))
    return where, cfg, index, seg, segments, entries


def yaml_markers(splat_yaml, main_size):
    """{marker: address} of the ten `main_<SECTION>_START` / `_END` markers of the ORIGINAL layout, derived from the
    splat yaml that links main (`config/splat.us.main.yaml`) and `main_size` (the manifest's `.main` size, from splat's
    link script): each section starts where its first subsegment does (a list subsegment at segment vram + (its start -
    the segment's start), a dict one at its own `vram`) and ends where the next one starts; bss ends at
    `main_RODATA_START + main_size`. ShiftError on a yaml that is not that shape: whatever `read_main` refuses (a
    section_order other than the supported one, a placement option that moves an input, a subsegment type that is not in
    `SECTION_OF_TYPE`), a section missing or in two places, sections out of order, a bss that does not start before the
    end of `.main`, or a following segment that does not start where `.main` ends."""
    where, cfg, index, seg, segments, entries = read_main(splat_yaml)
    base = cfg["options"]["basename"]
    runs = []  # [(section, first vram)] in yaml order, one entry per run of subsegments of the same section
    for _, _, sec, vram in entries:
        if not runs or runs[-1][0] != sec:
            runs.append((sec, vram))
    names = [sec for sec, _ in runs]
    if names != list(SECTIONS):
        raise ShiftError(f"{where}: the subsegments of {base!r} must make one run per section in the order "
                         f"{', '.join(SECTIONS)}; they make {', '.join(names)}")
    starts = [v for _, v in runs]
    lo, hi = starts[0], starts[0] + main_size
    if any(b <= a for a, b in zip(starts, starts[1:])) or starts[-1] >= hi:
        raise ShiftError(f"{where}: the sections start at {', '.join(f'{v:#x}' for v in starts)}: not ascending inside "
                         f".main ({lo:#x} to {hi:#x}, the manifest's size {main_size:#x})")
    nxt = segments[index + 1] if index + 1 < len(segments) else None
    if isinstance(nxt, dict) and "vram" in nxt and int(nxt["vram"]) != hi:
        raise ShiftError(f"{where}: the segment after {base!r} starts at {int(nxt['vram']):#x} but the manifest's .main "
                         f"ends at {hi:#x}: the manifest and the yaml come from different builds")
    markers = {}
    for k, sec in enumerate(SECTIONS):
        markers[f"main_{sec}_START"] = starts[k]
        markers[f"main_{sec}_END"] = starts[k + 1] if k + 1 < len(starts) else hi
    return markers


def yaml_input_counts(splat_yaml):
    """{section (lower case): number of input statements splat writes into its marker pair} for the splat yaml, as
    `MainScan.counts` counts them in the link script: one per subsegment of the section's types, plus the inputs splat
    adds on its own (splat/segtypes/common/code.py `parse_subsegments` and `_insert_all_auto_sections`): every text file
    (and, as the rodata comes before the text, every rodata file) is a base; the last subsegment of a name that is a base
    wins; for each section of `auto_link_sections` that is not its own and that no other subsegment of its name holds,
    one input is added. The backstop of `shift.py syms` against the manifest's counts of the real script."""
    where, cfg, _, seg, _, entries = read_main(splat_yaml)
    opts = cfg["options"]
    own = seg.get("section_order", opts.get("section_order", [".text", ".data", ".rodata", ".bss"]))
    at = lambda *names: next((own.index(n) for n in names if n in own), None)
    text, rodata = at(".text"), at(".rodata", ".rdata")
    readonly_first = text is not None and rodata is not None and rodata < text
    counts = dict.fromkeys(SECTIONS, 0)
    base = {}
    for i, (name, _, sec, _) in enumerate(entries):
        counts[sec] += 1
        if sec == "TEXT" or (sec == "RODATA" and readonly_first):
            base[name] = i
    for name, b in base.items():
        held = {entries[j][2] for j in range(len(entries)) if entries[j][0] == name and j != b}
        for sect in opts.get("auto_link_sections", DEFAULT_AUTO_LINK):
            sec = SECTION_OF_NATURAL[sect]
            if sec != entries[b][2] and sec not in held:
                counts[sec] += 1
    return {sec.lower(): n for sec, n in counts.items()}


def check_input_counts(manifest, predicted, source):
    """ShiftError unless the manifest's `input_counts` (what `shift.py ld` counted in splat's script) are `predicted` (what
    `yaml_input_counts` says the yaml makes splat write): the two would then place inputs in different sections."""
    try:
        got = {sec.lower(): int(manifest["input_counts"][sec.lower()]) for sec in SECTIONS}
    except (KeyError, TypeError, ValueError) as e:
        raise ShiftError(f"{source}: not a shift manifest ({type(e).__name__}: {e})") from None
    if got != predicted:
        diff = ", ".join(f"{sec} {got[sec]} in the script, {predicted[sec]} from the yaml"
                         for sec in map(str.lower, SECTIONS) if got[sec] != predicted[sec])
        raise ShiftError(f"{source}: the input statements per section differ between splat's link script and the yaml "
                         f"({diff}): the yaml's sections are not the script's")


class Layout:
    """The ORIGINAL layout of main's image and how far each section moves.

    `sections`: [(name, lo, hi)] in address order (`name` lower case: rodata, text, data, sdata, bss); `deltas`:
    {name: bytes}; `tail`: (symbol, address) of the zero tail, which lies inside bss and runs to the image's end."""

    def __init__(self, markers, manifest, source="manifest"):
        try:
            self.deltas = {sec.lower(): int(manifest["section_deltas"][sec.lower()]) for sec in SECTIONS}
            self.tail = (manifest["tail_symbol"], int(manifest["tail_address"]))
            main_size = int(manifest["main_size"])
        except (KeyError, TypeError, ValueError) as e:
            raise ShiftError(f"{source}: not a shift manifest ({type(e).__name__}: {e})") from None
        self.sections = [(sec.lower(), markers[f"main_{sec}_START"], markers[f"main_{sec}_END"]) for sec in SECTIONS]
        for name, lo, hi in self.sections:
            if hi < lo:
                raise ShiftError(f"original layout: main_{name.upper()}_END {hi:#x} is before its START {lo:#x}")
        for (a, _, a_hi), (b, b_lo, _) in zip(self.sections, self.sections[1:]):
            if b_lo < a_hi:
                raise ShiftError(f"original layout: {b} starts at {b_lo:#x}, before the end of {a} ({a_hi:#x})")
        self.lo, self.hi = self.sections[0][1], self.sections[-1][2]
        if self.hi - self.lo != main_size:
            raise ShiftError(f"{source} says .main is {main_size:#x} bytes; the layout (main_RODATA_START to main_BSS_END) "
                             f"is {self.hi - self.lo:#x}: the manifest and the layout come from different builds")
        bss_lo = self.sections[-1][1]
        if not bss_lo <= self.tail[1] < self.hi:
            raise ShiftError(f"{source}: the tail {self.tail[0]} at {self.tail[1]:#x} is not inside bss "
                             f"({bss_lo:#x} to {self.hi:#x})")


def find_container(layout, addr):
    """The name of the section of the original layout that holds `addr`, None when it is outside main's image.
    ShiftError for an address that cannot be assigned: in a gap between two sections, or the first byte of a section
    that is also the end of the one before when the two move by different amounts."""
    if not layout.lo <= addr < layout.hi:
        return None
    held = [s for s in layout.sections if s[1] <= addr < s[2]]
    if not held:
        before = [s for s in layout.sections if s[2] <= addr]
        after = [s for s in layout.sections if s[1] > addr]
        near = f"{before[-1][0]} (ends {before[-1][2]:#x}) and {after[0][0]} (starts {after[0][1]:#x})"
        raise ShiftError(f"in the gap between {near}")
    name, lo, _ = held[0]
    if addr == lo:
        ends_here = [s for s in layout.sections if s[2] == addr and s[0] != name]
        if ends_here and layout.deltas[ends_here[0][0]] != layout.deltas[name]:
            prev = ends_here[0][0]
            raise ShiftError(f"on the boundary between {prev} (ends here, moves by {layout.deltas[prev]:#x}) and {name} "
                             f"(starts here, moves by {layout.deltas[name]:#x}): the first byte of {name} or one past the "
                             f"end of {prev}")
    return name


def container_delta(layout, container, addr):
    """How far `addr`, held by `container` (a name from find_container), moves. A per-section shift: the section's
    delta. (The seam for per-object pads: the delta of the object that holds `addr`.)"""
    return layout.deltas[container]


def rebase_address(layout, addr):
    """(new address, container, in the tail) of one address. ShiftError for what find_container refuses and for a
    tail address that would move past the end of the image."""
    container = find_container(layout, addr)
    if container is None:
        return addr, None, False
    new = addr + container_delta(layout, container, addr)
    in_tail = container == "bss" and addr >= layout.tail[1]
    if new >= layout.hi:
        raise ShiftError(f"in the zero tail (from {layout.tail[0]} at {layout.tail[1]:#x}); moved to {new:#x} it would be "
                         f"past the end of .main ({layout.hi:#x})")
    return new, container, in_tail


def format_like(number_text, value):
    """`value` spelled like `number_text` (`0x` prefix and its case, at least as many digits)."""
    digits = number_text[2:]
    spec = "x" if any(c in "abcdef" for c in digits) else "X"
    return f"{number_text[:2]}{value:0{len(digits)}{spec}}"


def mask_comments(lines):
    """[(line, line with every comment blanked out, same length)] for `lines` (with their line ends), tracking a
    `/* ... */` comment across lines. ShiftError for one that is never closed."""
    out, opened = [], None
    for lineno, line in enumerate(lines, 1):
        body = line.rstrip("\r\n")
        masked, i = [], 0
        while i < len(body):
            if opened is not None:
                end = body.find("*/", i)
                stop = len(body) if end < 0 else end + 2
                masked.append(" " * (stop - i))
                if end >= 0:
                    opened = None
                i = stop
            elif body.startswith("/*", i):
                opened, i = lineno, i + 2
                masked.append("  ")
            elif body.startswith(LINE_COMMENTS, i):
                masked.append(" " * (len(body) - i))
                i = len(body)
            else:
                masked.append(body[i])
                i += 1
        out.append((line, "".join(masked)))
    if opened is not None:
        raise ShiftError(f"{opened}: a /* comment is never closed")
    return out


def rebase_list(text, layout, source="list"):
    """(rebased text, counts) of a `name = 0xADDR;` list. Only the number of a line whose address moves changes; every
    other line is kept as it is, in order, with its own line end. A line is an assignment, or blank, or only comments
    (`/* ... */` over several lines, `//` and `#` to the end of the line); after the `;` of an assignment only whitespace
    and a comment may follow. `counts`: {"assignments", "outside", "tail", "moved", <section>: n}, the sections counting
    the symbols they hold. ShiftError (all problems at once) for an address that cannot be rebased and for any other
    line: a second assignment, an assignment of something other than a `0x` number, any other statement."""
    counts = {"assignments": 0, "outside": 0, "tail": 0, "moved": 0, **{sec.lower(): 0 for sec in SECTIONS}}
    out, errors = [], []
    try:
        lines = mask_comments(split_lines(text))
    except ShiftError as e:
        raise ShiftError(f"{source}:{e}") from None
    for lineno, (line, masked) in enumerate(lines, 1):
        if not masked.strip():
            out.append(line)
            continue
        m = ASSIGN_RE.match(masked)
        if not m:
            errors.append(f"{source}:{lineno}: not a `name = 0xADDR;` line, a comment or a blank line: "
                          f"{line.strip()!r}")
            out.append(line)
            continue
        counts["assignments"] += 1
        addr = int(m["num"], 16)
        try:
            new, container, in_tail = rebase_address(layout, addr)
        except ShiftError as e:
            errors.append(f"{source}:{lineno}: {m['name']} = {addr:#x}: {e}")
            out.append(line)
            continue
        if container is None:
            counts["outside"] += 1
        else:
            counts[container] += 1
            counts["tail"] += in_tail
        if new != addr:
            counts["moved"] += 1
            lo, hi = m.span("num")
            line = line[:lo] + format_like(m["num"], new) + line[hi:]
        out.append(line)
    if errors:
        shown = errors[:MAX_ERRORS_SHOWN]
        if len(errors) > len(shown):
            shown.append(f"... and {len(errors) - len(shown)} more")
        raise ShiftError("\n".join(shown))
    return "".join(out), counts


def count_line(counts):
    """The one line `shift.py syms` prints."""
    secs = ", ".join(f"{sec.lower()} {counts[sec.lower()]}" for sec in SECTIONS)
    return (f"{counts['assignments']} symbols: in main {secs} (bss includes {counts['tail']} in the zero tail), "
            f"outside main {counts['outside']}; {counts['moved']} addresses changed")


# --- command line -------------------------------------------------------------------------------------------------

def cmd_ld(args):
    script_path, blob_path = Path(args.script), Path(args.bss_source)
    ld_text, blob_text = script_path.read_text(), blob_path.read_text()
    obj, _ = last_bss_object(ld_text)
    if not obj.endswith(f"/{blob_path.as_posix()}.o"):
        raise ShiftError(f"--bss-source {blob_path}: the link script's last bss object is {obj}, which is not built from it")
    pads = parse_pads(args.pads) if args.pads is not None else seed_pads(args.seed)
    script, trimmed, manifest = shift_script(ld_text, blob_text, pads, args.trim_object)
    manifest = {"version": manifest.pop("version"), "seed": args.seed, **manifest,
                "bss_object": obj, "trim_object": args.trim_object}
    out = Path(args.out)
    manifest_path = Path(args.manifest) if args.manifest else out.with_suffix(".json")
    for path, text in ((out, script), (Path(args.trim_source), trimmed),
                       (manifest_path, json.dumps(manifest, indent=2) + "\n")):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
    return 0


def cmd_syms(args):
    manifest_path = Path(args.manifest)
    try:
        manifest = json.loads(manifest_path.read_text())
    except json.JSONDecodeError as e:
        raise ShiftError(f"--manifest {manifest_path}: not JSON ({e})") from None
    try:
        main_size = int(manifest["main_size"])
    except (KeyError, TypeError, ValueError) as e:
        raise ShiftError(f"{manifest_path}: not a shift manifest ({type(e).__name__}: {e})") from None
    layout = Layout(yaml_markers(args.splat, main_size), manifest, source=str(manifest_path))
    check_input_counts(manifest, yaml_input_counts(args.splat), str(manifest_path))
    texts, total = [], None
    for path in map(Path, args.lists):
        # bytes in, bytes out: line ends and every byte of an unchanged line stay as they are (latin-1 maps 1:1)
        text, counts = rebase_list(path.read_bytes().decode("latin-1"), layout, source=str(path))
        texts.append(text)
        total = counts if total is None else {k: total[k] + v for k, v in counts.items()}
    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes("".join(texts).encode("latin-1"))
    print(f"shift syms: {out.name}: {count_line(total)}")
    return 0


def number(text):
    return int(text, 0)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    ld = sub.add_parser("ld", help="the shifted link script of main, the trimmed bss source and a manifest")
    ld.add_argument("--script", required=True, help="splat's main link script (build/us/main.ld)")
    ld.add_argument("--bss-source", required=True, help="source of the script's last bss object (the blob with the zero tail)")
    ld.add_argument("--out", required=True, help="the shifted script to write")
    ld.add_argument("--trim-source", required=True, help="where to write the blob cut before its zero tail (an assembler source)")
    ld.add_argument("--trim-object", required=True, help="the object path the shifted script names for that source")
    ld.add_argument("--manifest", help="JSON manifest to write (default: --out with .json)")
    group = ld.add_mutually_exclusive_group(required=True)
    group.add_argument("--pads", help=f"explicit pads, {','.join(SECTIONS)} (hex or decimal, multiples of {PAD_STEP:#x})")
    group.add_argument("--seed", type=number, help="derive the pads from this seed (see the module docstring)")
    syms = sub.add_parser("syms", help="rebase absolute-symbol lists (`name = 0xADDR;`) into the shifted layout")
    syms.add_argument("--manifest", required=True, help="the manifest `shift.py ld` wrote (DIR/main.shift.json)")
    syms.add_argument("--splat", required=True,
                      help="the splat yaml that links main (config/splat.us.main.yaml): the sections' original addresses "
                           "are derived from its subsegments; no build output is read")
    syms.add_argument("--out", required=True, help="the rebased list to write (the lists given, rebased and concatenated)")
    syms.add_argument("lists", nargs="+", metavar="LIST", help="a list of `name = 0xADDR;` lines")
    args = ap.parse_args(argv)
    try:
        if args.cmd == "ld":
            return cmd_ld(args)
        if args.cmd == "syms":
            return cmd_syms(args)
    except (ShiftError, OSError) as e:
        print(f"shift {args.cmd}: {e}", file=sys.stderr)
        return 1
    return 2


if __name__ == "__main__":
    sys.exit(main())

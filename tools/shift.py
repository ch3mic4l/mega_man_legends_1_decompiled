#!/usr/bin/env python3
"""Shifted builds of main (M5; docs/shift.md): subcommands, one per step of the mechanism.

  shift.py ld --script build/us/main.ld --bss-source asm/us/main/data/88958.bss.s --out DIR/main.shift.ld
              --trim-source DIR/main/shift/88958.bss.trim.s --trim-object build/us/main/shift/88958.bss.trim.s.o
              (--pads RO,TEXT,DATA,SDATA,BSS | --seed N) [--manifest DIR/main.shift.json]
              [--per-object --splat config/splat.us.main.yaml
               [--nonmatching --from-dir build/us --to-dir DIR --orig-dir DIR/orig]]
  shift.py syms --manifest DIR/main.shift.json --splat config/splat.us.main.yaml --out DIR/main.undefined_syms_auto.txt LIST...
  shift.py fixup --census DIR/absrefs.json --manifest DIR/main.shift.json --splat config/splat.us.main.yaml
                 --unit main|<id> [--load-address ADDR] [--stats FILE] --in PAYLOAD --out PATCHED [--root DIR]
  shift.py place --manifest DIR/main.shift.json --splat config/splat.us.main.yaml --map DIR/main.map --elf DIR/main.elf
                 --from-dir build/us --to-dir DIR --out DIR/main.placed
  shift.py boundaries --manifest DIR/main.shift.json --splat config/splat.us.main.yaml [--census DIR/absrefs.json] [--any] LIST...
  shift.py check --build-dir DIR [--version us] [--root DIR] [--ack FILE]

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

`ld --per-object` (docs/shift.md, "Per-object mode") shifts finer: a pad before every input statement of `.main`, so objects
move relative to each other inside a section. `--splat` gives each input its ORIGINAL address range (the yaml's subsegments
hold the inputs named after them; every other input of splat's script is empty). A pad goes right before its statement, except
that the pads of a section's leading inputs (up to and including its first one with bytes) are summed before the section's
marker and those of its trailing empty inputs go before the next marker, so no marker points at padding. `--pads` then gives the
five section pads (each on its section's first input: the script of section mode), `--seed N` one pad per input:

    k   = int.from_bytes(sha256(f"mml-shift-obj-v1:{N}:{SECTION}:{object}:{index}".encode()).digest()[:4], "big") % 48
    pad = 0 if k < 16 else 0x10 * (k - 15)

(`index`: the earlier inputs of the same object in the same section), 0..0x200, a third of them zero, at most 0x8C00 in all.
The manifest (version 4) adds `mode`, `input_pads` and `inputs` (a record per input: pad, cumulative delta). The rule for an
address is per input: strictly inside one, that input's delta; at the first byte of an input B that another input A ends
at, B's (counted, listed by `boundaries`); on a section boundary the two sections move differently across, an error; a
reference whose symbol and target are in different inputs (an `abs-sym` addend) is an error in `fixup`. `place` asserts from the
shifted tree's own map and ELF that every input, marker, `_gp` and the tail landed at original + predicted delta.

`syms` rebases the absolute-symbol lists (`name = 0xADDR;`: splat's `*.undefined_syms_auto.txt` / `*.undefined_funcs_auto.txt`
and the filtered `<id>.undefined.ld` of an overlay) so the symbols follow the shift: an address inside main's image
moves by the delta of the section that holds it (the manifest's cumulative `section_deltas`), an address outside the
image (overlay windows, the SHL slot, hardware, scratchpad, KSEG1, ...) stays. The section that holds an address is
decided on the ORIGINAL layout, derived from the splat yaml that links main (`--splat config/splat.us.main.yaml`: each
section starts where its first subsegment does, `.rodata`/`rodata` -> rodata, `c`/`asm`/`hasm` -> text, `data` -> data,
`sdata` -> sdata, `bss` -> bss, any other type (`sbss` too) refused; a subsegment's `linker_section_order` or `linker_section`
other than its type's own section (one exception: `linker_section: .sbss` on a `bss`/`.bss` subsegment, an input that
stays between the BSS markers and is counted as bss: a C file's `.sbss` statics at their place in bss), `linker_entry: false`, an `auto_link_sections` entry that is not one of the five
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

`fixup` patches what is left: the references of the census (`tools/absrefs.py --build-dir DIR --shift-manifest ...`, `DIR/absrefs.json`)
that are not symbols and so did not follow the shifted link. It reads one payload (main's `main.bin`, or an overlay's `<id>.bin`,
as objcopy wrote it) and writes a patched copy (`--out`, never the input itself); `--unit` names the census unit whose sites
apply (`main` or an overlay id) and `--load-address` the address the payload is loaded at (the overlay's `vram`; for `main`
the original `.main` address, `main_RODATA_START`, when omitted). Per kind, with `rebase_address` of `syms` (the one address
rule: the section of the ORIGINAL layout, derived from the splat yaml and the manifest, never from a build output; a gap, a
boundary the two sections move differently across, or a tail address past the end of `.main` is an error naming the site):

  * `word`: the word becomes `rebase_address(old)`;
  * `lui` (a group: the `lui` and its unrelocated partners, one class): every partner's target is rebased, then the one
    shared high half is recomputed for each (sign-extended low half for `addiu` and loads/stores: carry when bit 15 is set;
    zero-extended for `ori`); every partner must need the SAME high half or the site is an error. The `lui` and each
    partner's low half are patched;
  * `jump`: the 26-bit index of the `j`/`jal` becomes the rebased target's (`rebase_code_address`: the target is code, so it
    must lie in `.text` and moves by text's delta, even at `main_TEXT_START`), which must stay in the same 256 MB region;
  * a site whose target is outside main's image (a window, hardware: `main` false), an `abs-sym` site (its symbol list is
    rebased by `syms`) and a `not_address` site (`excluded`) are left alone.

Refused, as an error naming unit, object, section, offset and kind (the tripwire keeps them at zero): `abs-sym-cross`,
`lui-conflict`, `lui-only`, `lui-mixed`, `lo-literal`, `gp-literal`, a target or partner that is `unresolved` or not in one
main section, and any kind not listed here. **Every patched site is located first**, also at zero delta: the bytes at the
site's place in the payload (its linked address in the tree's own link minus the load address) must be the bytes of the
object at the site (the `word`, the `lui`, every partner, the `j`; none carries a relocation, so the link leaves them
alone) and must form the census's target; a mismatch means the site was located wrong. Two patches may not touch the same
bytes. Zero deltas leave the output byte-identical to the input. One line is printed: sites patched per kind, sites
located, bytes changed. Nothing is written on an error.

`--stats FILE` also writes what the fixup did as JSON (counts only: unit, the manifest's pads, sites patched per kind, `lui`
partner references, sites located, what was left alone, bytes changed). `configure.py` has every `shift_fixup` edge write
`<payload>.fixup.json` (an implicit output); a failed run removes the stale file.

`check` is the count assertion of `make shift-check` (docs/shift.md, "Running a shifted build"): over every
`DIR/**/*.fixup.json` and the tree's census (`DIR/absrefs.json`) and manifest (`DIR/main.shift.json`) it fails, one line per
difference, when (1) a unit of the census has no sidecar, a sidecar is of another unit, twice there or of other pads than the
manifest's (a stale one); (2) per unit, what the fixup patched (`word`, `jump` sites; `lui` sites and partner references) is
not exactly what the census holds of that kind in main; a census kind the fixup neither patches nor leaves to the lists
(`abs-sym`) is not zero; (3) the census's main-range sites per unit, object and category are not exactly those of the
acknowledged list (`config/shift_acknowledged.<version>.yaml`, or `--ack FILE`, for tests): higher or lower, since a shifted
tree sees exactly the default tree's sites. One summary line on a pass, exit 0; 1 on any difference.

`ld --nonmatching` (docs/shift.md, "Non-matching build"; per-object only; `make nonmatching`) lays main out by what the code
sizes make of it instead of only by chosen pads. configure.py builds every C file of main twice: into the tree with
`-DNON_MATCHING` (each FUNCTIONAL function is C) and into `--orig-dir` without (the original side: the matching build's
objects). Before the link, `ld` reads both sets (`read_object_info`, `measure_objects`): an assembled input must keep its size,
a C input is measured against the yaml's original size and, when it changed (its size, the offset of a symbol both objects define,
or an old symbol with no counterpart), split at the symbols both objects define (`symbol_points`); `replay_records` then places every input as ld will (in script
order, a pad before it, each input with bytes at the next multiple of 4: SUBALIGN) and writes each input's `delta`, `size`,
`points` and `lost` into the manifest (version 4, plus a `nonmatching` record: the FUNCTIONAL names, the code's growth, the
fill left). The sum of the pads and the growth is checked against the zero fill here, before any link. Inside a changed input an
address follows the finer rule of `container_delta` / `boundary_at` (one interval's delta where the interval kept its length, a
point's delta at a symbol's start, a refusal strictly inside an interval that did not, and first of all a refusal of an address
that needs a lost symbol: one the new build lacks or whose aliases diverged), which `syms`, `fixup`, `boundaries` and
`check` share. `place` also checks each point's symbol against the linked image; `check` takes a census below the list as a
note and asserts that every overlay payload and the EXE kept their sizes. With no FUNCTIONAL function everything is the
matching build's bytes.

Only main moves, and only its own link (overlays are relinked against the shifted main, not shifted themselves).
Zero pads give a link byte-identical to the normal one.
"""
import argparse
import collections
import hashlib
import json
import re
import struct
import sys
from pathlib import Path

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import absrefs  # noqa: E402  (instruction helpers and the object reader; absrefs imports this module only inside functions)

SECTIONS = ("RODATA", "TEXT", "DATA", "SDATA", "BSS")
PAD_STEP = 0x10
SEED_STEPS = 0x81  # 0..0x80 steps of PAD_STEP: pads of 0..0x800
SEED_TAG = "mml-shift-v1"
# per-object mode (item 9): the pad of each input statement; 0 for a third of them, else 0x10..0x200 (`object_seed_pads`)
OBJECT_SEED_TAG = "mml-shift-obj-v1"
OBJECT_SEED_STEPS = 48
OBJECT_SEED_ZEROS = 16
MANIFEST_VERSION = 4
MODES = ("section", "object")
# the non-matching build (docs/shift.md, "Non-matching build"): ld places every input at the next multiple of this (SUBALIGN)
INPUT_ALIGN = 4


def fills_span(size, span):
    """Whether an input of `size` linked bytes fills a yaml span of `span` bytes: the same size, or up to INPUT_ALIGN - 1
    bytes less when the span ends on that alignment (the span then holds the pad ld puts before the next input: a C file's
    `.sdata` whose last string literal is 7 bytes, m7-swfix25)."""
    return size == span or (size < span and span % INPUT_ALIGN == 0 and span - size < INPUT_ALIGN)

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


def object_seed_pads(seed, identities):
    """The per-input pads of `--per-object --seed`, one per `(SECTION, object path, index)` of `identities` (the input
    statements of splat's script in order; `index` counts the earlier inputs of the same object in the same section):

        k   = int.from_bytes(sha256(f"mml-shift-obj-v1:{seed}:{SECTION}:{object}:{index}".encode()).digest()[:4], "big") % 48
        pad = 0 if k < 16 else 0x10 * (k - 15)

    so a third of the pads are zero and the others are 0x10..0x200 in steps of 0x10 (at most 0x8C00 for the 70 inputs of
    the real script). Stable across machines; the tag differs from the section seeds' so those keep their values."""
    if seed < 0:
        raise ShiftError(f"--seed {seed}: must not be negative")
    out = []
    for sec, obj, index in identities:
        digest = hashlib.sha256(f"{OBJECT_SEED_TAG}:{seed}:{sec}:{obj}:{index}".encode()).digest()
        k = int.from_bytes(digest[:4], "big") % OBJECT_SEED_STEPS
        out.append(0 if k < OBJECT_SEED_ZEROS else PAD_STEP * (k - OBJECT_SEED_ZEROS + 1))
    return out


def check_input_pads(pads, count):
    """`pads` (a list: one per input statement, `count` of them) after checking each is a multiple of PAD_STEP, not negative."""
    if len(pads) != count:
        raise ShiftError(f"expected {count} per-input pads (one per input statement of the script), got {len(pads)}")
    for i, v in enumerate(pads):
        if type(v) is not int or v < 0 or v % PAD_STEP:
            raise ShiftError(f"pad of input {i} = {v!r}: must be a multiple of {PAD_STEP:#x} and not negative")
    return list(pads)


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


def input_identities(scan):
    """[(SECTION, object, index)] of the input statements of a MainScan in script order: `index` counts the earlier
    inputs of the same object in the same section (0 for the first, which is every input of the real script)."""
    seen, out = collections.Counter(), []
    for _, pair, obj, _ in scan.inputs:
        out.append((pair, obj, seen[pair, obj]))
        seen[pair, obj] += 1
    return out


def section_input_pads(scan, pads):
    """The per-input pads (script order) of a per-section shift: a section's pad is its first input's. ShiftError for a
    section with no input statement (its pad would have no input to hold it)."""
    out, first = [0] * len(scan.inputs), {}
    for i, (_, pair, _, _) in enumerate(scan.inputs):
        first.setdefault(pair, i)
    for sec in SECTIONS:
        if sec not in first:
            raise ShiftError(f"the link script's `main_{sec}_START` ... `_END` pair has no input statement: its pad has "
                             f"nothing to be taken before")
        out[first[sec]] = pads[sec]
    return out


def leading_inputs(scan, objects):
    """{SECTION: number of the section's first inputs that come before its first byte of content}: the empty inputs
    of `objects` (the original per-input layout, `original_inputs`, in script order) up to the first non-empty one,
    and that one too. Their pads go before the section's marker, so the marker is the first byte of the section's first
    non-empty input and no marker points at padding. ShiftError for a section with no non-empty input."""
    out, seen = {}, collections.Counter()
    for (_, pair, _, _), inp in zip(scan.inputs, objects):
        seen[pair] += 1
        if pair not in out and inp.hi > inp.lo:
            out[pair] = seen[pair]
    for sec in SECTIONS:
        if sec not in out:
            raise ShiftError(f"every input of the {sec} section is empty in the original layout: nothing to place its "
                             f"marker at")
    return out


def last_content_inputs(scan, objects):
    """{SECTION: number of the section's inputs up to and including its last non-empty one}: what follows are the empty
    inputs at the end of the section, whose pads go after the section's END marker (merged into the next section's
    pad before its marker), so that END stays one past the last byte of the section's last object."""
    out, seen = {}, collections.Counter()
    for (_, pair, _, _), inp in zip(scan.inputs, objects):
        seen[pair] += 1
        if inp.hi > inp.lo:
            out[pair] = seen[pair]
    return out


def shift_script(ld_text, blob_text, pads, trim_object, objects=None, measure=None):
    """(shifted script, trimmed blob source, manifest dict) for splat's `ld_text`, the source of its last bss object
    `blob_text` and the pads. `trim_object` is the object path the script names instead of the blob's.

    `pads` is a dict {SECTION: bytes} (a per-section shift: the section's pad goes before its marker) or a list, one pad
    per input statement of the script in order (a per-object shift: needs `objects`, the original per-input layout of
    `original_inputs`, one entry per statement). In a per-object shift the pad of an input goes immediately before its
    statement, except the pads of a section's first inputs up to and including the first non-empty one (`leading_inputs`),
    which go before the marker, summed (`. += N;`, written even when 0, as a per-section shift does); the pads of the
    empty inputs at the END of a section (`last_content_inputs`) go before the NEXT section's marker, merged into its pad,
    so no END marker points past padding either. ShiftError on any shape it cannot shift, on a pad of an empty trailing
    input of the last section (nothing follows it) and when the pads' sum is more than the tail.

    `measure` (a non-matching build, per-object pads and `objects` only; `measure_objects` makes one): a function of the
    size of the blob's part before its zero tail that returns ([Measure] one per input statement, [FUNCTIONAL function
    names]). The layout is then REPLAYED from the sizes the objects have (`place_inputs`: the pads, then each non-empty input
    at the next multiple of 4, what `.main`'s SUBALIGN makes ld do): an input's delta is where the replay puts it minus its
    original address, the pads are in it, and the sum of pads and size changes is checked against the tail instead of the
    pads alone. An input that is empty in the original layout stays empty, and so does a section end that is not a multiple of
    4 (an error: the next marker would point at padding)."""
    lines = ld_text.splitlines()
    scan = scan_main(lines)
    lo, hi, main_addr, next_addr = scan.lo, scan.hi, scan.main_addr, scan.next_addr
    if isinstance(pads, dict):
        mode, section_pads = "section", check_pads(pads)
        input_pads, lead = section_input_pads(scan, section_pads), {sec: 1 for sec in SECTIONS}
        content = None
    else:
        if objects is None or len(objects) != len(scan.inputs):
            raise ShiftError("a per-object shift needs the original per-input layout, one entry per input statement")
        mode = "object"
        input_pads = check_input_pads(pads, len(scan.inputs))
        lead = leading_inputs(scan, objects)
        content = last_content_inputs(scan, objects)
        section_pads = None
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
    total = sum(input_pads)
    if measure is None and total > tail_size:
        raise ShiftError(f"the pads add up to {total:#x} bytes, more than the {tail_size:#x} bytes of zero fill "
                         f"({tail} to {next_addr:#x}) they are taken from")
    if measure is not None and mode != "object":
        raise ShiftError("a non-matching shift needs per-object pads (the layout is per input)")
    gp = [i for i in range(len(lines)) if GP_RE.match(lines[i])]
    if len(gp) != 1:
        raise ShiftError(f"expected exactly one `_gp = 0x...;` line in the link script, found {len(gp)}")
    out = list(lines)
    out[gp[0]] = re.sub(r"_gp\s*=.*$", "_gp = main_SDATA_START;", lines[gp[0]])
    ind = OBJ_RE.match(lines[obj_line])["indent"]
    # the pads: one `. += N;` before each marker (the section's leading inputs' pads, summed) and one before each later input
    # that has a pad; inserted bottom-up so the indices of what is still to do stay valid
    rank, seen = [], collections.Counter()
    for _, pair, _, _ in scan.inputs:
        seen[pair] += 1
        rank.append(seen[pair])
    inserts = []
    trailing = dict.fromkeys(SECTIONS, 0)     # the pads of the empty inputs at the end of each section
    for i, (line, pair, _, _) in enumerate(scan.inputs):
        if content is not None and rank[i] > content[pair]:
            trailing[pair] += input_pads[i]
        elif rank[i] > lead[pair] and input_pads[i]:
            indent = lines[line][:len(lines[line]) - len(lines[line].lstrip())]
            inserts.append((line, f"{indent}. += {input_pads[i]:#x};"))
    if trailing[SECTIONS[-1]]:
        raise ShiftError(f"the {SECTIONS[-1]} section ends with empty inputs that have a pad ({trailing[SECTIONS[-1]]:#x}): "
                         f"no section follows to take it")
    for k, sec in enumerate(SECTIONS):
        lead_pad = sum(input_pads[i] for i, (_, pair, _, _) in enumerate(scan.inputs) if pair == sec and rank[i] <= lead[sec])
        lead_pad += trailing[SECTIONS[k - 1]] if k else 0
        inserts.append((markers[sec], f"{MARKER_RE.match(lines[markers[sec]])['indent']}. += {lead_pad:#x};"))
    out[obj_line:obj_line + 1] = [f"{ind}{trim_object}(.bss);", f"{ind}{tail} = .;", f"{ind}. = {next_addr - main_addr:#x};"]
    for line, text in sorted(inserts, key=lambda t: -t[0]):
        out.insert(line, text)
    script = "\n".join(out) + ("\n" if ld_text.endswith("\n") else "")
    blob = blob_text.splitlines()
    trimmed = "\n".join(blob[:cut]) + "\n"
    records, delta, index = [], 0, collections.Counter()
    for (_, pair, o, secs), pad in zip(scan.inputs, input_pads):
        delta += pad
        records.append({"section": pair.lower(), "object": o, "input": secs, "index": index[pair], "pad": pad,
                        "delta": delta})
        index[pair] += 1
    tail_delta, nonmatching = total, None
    if measure is not None:
        tail_delta, nonmatching = replay_records(records, scan, objects, input_pads, measure, main_addr, tail_addr,
                                                 tail_size, tail, next_addr, lead, content)
    marker_delta = {}
    for sec in SECTIONS:
        recs = [r for r in records if r["section"] == sec.lower()]
        marker_delta[sec.lower()] = recs[lead[sec] - 1]["delta"]
    manifest = {
        "version": MANIFEST_VERSION,
        "mode": mode,
        "pads": {sec.lower(): sum(r["pad"] for r in records if r["section"] == sec.lower()) for sec in SECTIONS},
        "section_deltas": marker_delta,
        "total_pad": total,
        "tail_symbol": tail,
        "tail_address": tail_addr,
        "tail_size": tail_size,
        "tail_symbol_delta": tail_delta,
        "main_size": next_addr - main_addr,
        "input_counts": scan.counts,
        "input_pads": input_pads,
        "inputs": records,
    }
    if nonmatching is not None:
        manifest["nonmatching"] = nonmatching
    return script, trimmed, manifest


# --- the non-matching build: what the objects say ---------------------------------------------------------------------

SHT_PROGBITS, SHT_SYMTAB, SHT_NOBITS = 1, 2, 8
SHF_ALLOC = 2
SHN_COMMON = 0xFFF2
STT_SECTION, STT_FILE = 3, 4
MARKER_SUFFIX = ".NON_MATCHING"
# symbols of an object that are not code or data of the program: the assembler's line labels (`LM12`), gcc's markers, local
# labels (`.L...`, `$...`) and the macro file's include guard
SKIPPED_SYMBOL_RE = re.compile(r"^(?:LM\d+|gcc2_compiled\.|__gnu_compiled_c|_MACRO_INC_GUARD|\$.*|\.L.*)$")


class ObjectInfo:
    """What a relocatable MIPS object says about its layout: `sections` {name: (index, size, type, flags)} of the allocated
    PROGBITS / NOBITS sections (empty ones too) and `symbols` [(name, value, type, section index)]."""

    def __init__(self, path, sections, symbols):
        self.path, self.sections, self.symbols = path, sections, symbols

    def size(self, name):
        return self.sections[name][1] if name in self.sections else 0

    def section_symbols(self, name):
        """{symbol name: offset in section `name`} of the program's own symbols defined there (`SKIPPED_SYMBOL_RE`, the
        `.NON_MATCHING` markers, section and file symbols left out)."""
        if name not in self.sections:
            return {}
        idx = self.sections[name][0]
        return {n: v for n, v, t, sh in self.symbols
                if sh == idx and t not in (STT_SECTION, STT_FILE) and n and not n.endswith(MARKER_SUFFIX)
                and not SKIPPED_SYMBOL_RE.match(n)}

    def markers(self):
        """The names of the functions still `INCLUDE_ASM`'d in this object: those with a `<name>.NON_MATCHING` symbol in
        `.text` (include/macro.inc, `nonmatching`)."""
        if ".text" not in self.sections:
            return set()
        idx = self.sections[".text"][0]
        return {n[:-len(MARKER_SUFFIX)] for n, _, _, sh in self.symbols if sh == idx and n.endswith(MARKER_SUFFIX)}

    def commons(self):
        return {n for n, _, _, sh in self.symbols if sh == SHN_COMMON}


def read_object_info(path, symbols=True):
    """ObjectInfo of the ELF32 little-endian object `path` (the symbol table only with `symbols`). The records are unpacked
    directly, as `absrefs.read_object` does. ShiftError on a file that is not such an object."""
    try:
        data = Path(path).read_bytes()
    except OSError as e:
        raise ShiftError(f"object {path}: {e.strerror or e}") from None
    if len(data) < 0x34 or data[:4] != b"\x7fELF" or data[4] != 1 or data[5] != 1:
        raise ShiftError(f"object {path}: not an ELF32 little-endian object")
    try:
        shoff, = struct.unpack_from("<I", data, 0x20)
        entsize, count, strndx = struct.unpack_from("<HHH", data, 0x2E)
        heads = [struct.unpack_from("<10I", data, shoff + k * entsize) for k in range(count)]

        def name_at(table, off):
            return data[table + off:data.index(b"\0", table + off)].decode("ascii", "replace")

        sections, symtab = {}, None
        for idx, (nm, typ, flags, _, off, size, link, _, _, sh_entsize) in enumerate(heads):
            name = name_at(heads[strndx][4], nm)
            if typ == SHT_SYMTAB:
                symtab = (off, size, link, sh_entsize)
            if flags & SHF_ALLOC and typ in (SHT_PROGBITS, SHT_NOBITS):
                if name in sections:
                    raise ShiftError(f"object {path}: two allocated sections named {name}")
                sections[name] = (idx, size, typ, flags)
        syms = []
        if symbols and symtab:
            off, size, link, sh_entsize = symtab
            if sh_entsize != 16:
                raise ShiftError(f"object {path}: invalid .symtab entsize {sh_entsize} (expected 16)")
            if off + size > len(data):
                raise ShiftError(f"object {path}: truncated .symtab")
            if size % 16 != 0:
                raise ShiftError(f"object {path}: partial .symtab record (size {size} is not a multiple of 16)")
            table = heads[link][4]
            for k in range(size // 16):
                name_off, value, _, info, _, shndx = struct.unpack_from("<IIIBBH", data, off + 16 * k)
                syms.append((name_at(table, name_off), value, info & 0xF, shndx))
    except ShiftError:
        raise
    except (struct.error, ValueError, IndexError):
        raise ShiftError(f"object {path}: truncated or malformed ELF object") from None
    return ObjectInfo(str(path), sections, syms)


class Measure:
    """What the objects say about one input statement: `size` (bytes in the new build); `points` [(name, old offset, new
    offset)], the symbols both objects define, kept when the input CHANGED (its size or the offset of a symbol differs; None
    when it did not), the offsets from the input's start and the anchors (offset 0, the end) left out; `lost` [(name, old
    offset)] the symbols the new object does not define."""

    def __init__(self, size, points=None, lost=()):
        self.size, self.points, self.lost = size, points, list(lost)


def symbol_points(old, new, old_size, new_size, label):
    """(changed, points, lost) of one input section: `old` / `new` are {symbol: offset} (`ObjectInfo.section_symbols`) of the
    matching build's object and of the new one, with the sizes of the section in each.

    A point is an old offset at which every symbol the new object also defines moved to the same new offset. An old offset
    that no point (and no anchor at an end of the input) covers is `lost`, with every symbol the old object had there: all of
    them missing from the new object, or the survivors disagreeing about where they went (diverging aliases: the offset is
    ambiguous, and stays listed so that no address at it is mapped); a missing alias at an offset a point covers is not lost
    (the survivor says where the address went). A symbol at old offset 0 (or the old end) must stay at the new start (end): a
    symbol that moved there would need a point before the input's own start. The points must keep their order (a reordered
    object is refused). `changed`: the size differs, any symbol both objects define moved (before the aliases are grouped),
    or an offset is lost: the input then maps through its intervals (`Input.pieces`), which refuse what a lost offset
    would need."""
    by_offset = collections.defaultdict(list)
    missing = collections.defaultdict(list)
    for name, off in sorted(old.items(), key=lambda kv: (kv[1], kv[0])):
        (by_offset if name in new else missing)[off].append(name)
    moved = any(new[n] != off for off, names in by_offset.items() for n in names)
    points, lost = [], []
    for off in sorted(set(by_offset) | set(missing)):
        names = by_offset.get(off, [])
        targets = {new[n] for n in names}
        if len(targets) != 1:
            lost += [(n, off) for n in sorted(names + missing.get(off, []))]
            continue
        target = targets.pop()
        if off in (0, old_size) or target in (0, new_size):
            if (off, target) not in ((0, 0), (old_size, new_size)):
                raise ShiftError(f"{label}: {names[0]} is at offset {off:#x} of {old_size:#x} bytes in the matching build and "
                                 f"at {target:#x} of {new_size:#x} now: a symbol at an end of an input must stay there")
            continue
        if off > old_size or target > new_size:
            raise ShiftError(f"{label}: {names[0]} is outside its section ({off:#x} of {old_size:#x}, {target:#x} of {new_size:#x})")
        points.append((names[0], off, target))
    for (a, _, ta), (b, _, tb) in zip(points, points[1:]):
        if tb < ta:
            raise ShiftError(f"{label}: {a} and {b} changed places ({a} at {ta:#x}, {b} at {tb:#x} now): a reordered input "
                             f"cannot be mapped")
    changed = new_size != old_size or moved or bool(lost)
    return changed, points, sorted(lost, key=lambda t: (t[1], t[0]))


def check_unplaced(new, old, placed):
    """ShiftError for what the link script would drop (`/DISCARD/ { *(*); }`) from the new object of a C file though the
    matching build's did not: an allocated section of the object that no input statement names (`placed`: the section names of
    its statements), with bytes, other than the old object's; a COMMON symbol the old object did not have."""
    for name, (_, size, _, _) in new.sections.items():
        if size and name not in placed and old.size(name) != size:
            raise ShiftError(f"{new.path}: section {name} ({size:#x} bytes) is not placed by splat's link script (`/DISCARD/` "
                             f"would drop it) and the matching build's object does not have it: a new variable in a section the "
                             f"script has no input for")
    extra = sorted(new.commons() - old.commons())
    if extra:
        raise ShiftError(f"{new.path}: COMMON symbol {extra[0]} (-fcommon) is not placed by splat's link script and the matching "
                         f"build's object does not have it: define it in a section the script places")


def measure_objects(scripted, objects, blob_object, new_path, orig_path):
    """The `measure` function of `shift_script` for the objects of a tree: `scripted` [(SECTION, object, input section)] and
    `objects` (`original_inputs`) in script order; `new_path(object)` / `orig_path(object)` give the path of the object built
    for this tree (with `-DNON_MATCHING`) and of the one built without (the matching build's: the original side's symbols and
    sizes). The blob (`blob_object`) is not read: it is the trimmed copy, the size of its part before the zero tail.

    An input of an assembled object keeps its size (an error otherwise); an input of a C object is measured against the
    original layout (the matching object must have the yaml's size: it is the original) and, when it changed, split at its symbols
    (`symbol_points`). An input that is empty in the original layout stays empty (an error naming it). The result is
    ([Measure per input], [the FUNCTIONAL functions: INCLUDE_ASM'd in the matching object, not in this tree's])."""
    placed = collections.defaultdict(set)
    for _, obj, secname in scripted:
        placed[obj].add(secname)

    def measure(blob_core):
        infos, functional, checked, out = {}, set(), set(), []

        def info(path, symbols):
            if path not in infos:
                infos[path] = read_object_info(path, symbols)
            return infos[path]

        for (_, obj, secname), orig in zip(scripted, objects):
            core = orig.hi - orig.lo
            if obj == blob_object and secname == ".bss":
                out.append(Measure(blob_core))
                continue
            is_c = obj.endswith(".c.o")
            new = info(new_path(obj), is_c)
            size = new.size(secname)
            if not is_c:
                if size != core:
                    raise ShiftError(f"{orig.name}: {new_path(obj)} has {size:#x} bytes, the original layout {core:#x}: an "
                                     f"assembled input does not change in a non-matching build")
                out.append(Measure(core))
                continue
            old = info(orig_path(obj), True)
            if fills_span(old.size(secname), core):
                core = old.size(secname)        # the matching object's own size: the rest of the span is the next input's alignment
            else:
                raise ShiftError(f"{orig.name}: the matching build's object {orig_path(obj)} has {old.size(secname):#x} bytes, the "
                                 f"original layout {core:#x}: it is not the matching build's")
            if not core and size:
                raise ShiftError(f"{orig.name}: empty in the original layout but {size:#x} bytes in {new_path(obj)}: new "
                                 f"{secname} content in an object that has none cannot be placed (the section's other inputs "
                                 f"and its marker have no original address to follow)")
            if obj not in checked:
                checked.add(obj)
                check_unplaced(new, old, placed[obj])
                functional |= old.markers() - new.markers()
            changed, points, lost = symbol_points(old.section_symbols(secname), new.section_symbols(secname), core, size,
                                                  orig.name)
            out.append(Measure(size, points, lost) if changed else Measure(size))
        return out, sorted(functional)
    return measure


def place_inputs(sizes, pads, main_addr):
    """([address of each input], the cursor after the last) of the layout ld makes of `.main`: the inputs in script order,
    `pads[i]` bytes of pad before input i, each input with bytes at the next multiple of INPUT_ALIGN (SUBALIGN), an empty one
    at the cursor."""
    cursor, at = main_addr, []
    for size, pad in zip(sizes, pads):
        cursor += pad
        if size:
            cursor = -(-cursor // INPUT_ALIGN) * INPUT_ALIGN
        at.append(cursor)
        cursor += size
    return at, cursor


def replay_records(records, scan, objects, pads, measure, main_addr, tail_addr, tail_size, tail_name, next_addr, lead, content):
    """Rewrite the `records` (the manifest's `inputs`, with the pads' cumulative deltas) for the layout the measured objects
    make (`shift_script`, `measure`): each input's `delta` is its replayed address minus its original one, `size` is set where
    it differs from the original, `points` / `lost` where the input changed. Returns (the tail symbol's move, the manifest's
    `nonmatching` record). ShiftError when pads and size changes together move the tail past the end of `.main`, or a section would
    end at an address that is not a multiple of INPUT_ALIGN."""
    last = len(objects) - 1
    blob_core = tail_addr - objects[last].lo
    measured, functional = measure(blob_core)
    if len(measured) != len(objects):
        raise ShiftError(f"the measure gave {len(measured)} inputs for {len(objects)} input statements")
    sizes = [m.size for m in measured]
    at, end = place_inputs(sizes, pads, main_addr)
    tail_delta, pad_total = end - tail_addr, sum(pads)
    if tail_delta > tail_size:
        raise ShiftError(f"the pads ({pad_total:#x} bytes) and the size change of the code ({tail_delta - pad_total:+#x}) move "
                         f"{tail_name} by {tail_delta:#x} bytes, more than the {tail_size:#x} bytes of zero fill ({tail_name} "
                         f"to {next_addr:#x}) they are taken from")
    for i, (rec, orig, m) in enumerate(zip(records, objects, measured)):
        rec["delta"] = at[i] - orig.lo
        if m.size != (blob_core if i == last else orig.hi - orig.lo):
            rec["size"] = m.size
        if m.points is not None:
            rec["points"] = [list(p) for p in m.points]
            rec["lost"] = [list(p) for p in m.lost]
    firsts = {}
    for i, (_, pair, _, _) in enumerate(scan.inputs):
        firsts.setdefault(pair, []).append(i)
    for sec in SECTIONS[:-1]:
        i = firsts[sec][content[sec] - 1]
        if (at[i] + sizes[i]) % INPUT_ALIGN:
            raise ShiftError(f"the {sec.lower()} section would end at {at[i] + sizes[i]:#x}, not a multiple of {INPUT_ALIGN}: the "
                             f"next section's marker would point at the padding before its first input")
    return tail_delta, {"functional": functional, "growth": tail_delta - pad_total, "tail_left": tail_size - tail_delta}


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
# the one override `read_main` accepts, as (key, section of the type, value): a bss subsegment's input named `file.o(.sbss)`;
# its marker pair (`linker_section_order`) stays `.bss`, so it is linked between main_BSS_START and main_BSS_END
SBSS_INPUT_ON_BSS = ("linker_section", "BSS", ".sbss")
DEFAULT_AUTO_LINK = [".data", ".rodata", ".bss"]  # splat's `options.auto_link_sections` default


def read_main(splat_yaml):
    """(where, cfg, segment index, segment dict, segments, entries) of the main segment of the splat yaml; `entries`:
    [(name, kind, section, vram, input section)] in yaml order, one per subsegment (`input section`: the one named in
    its `file(...)` line, the type's own unless `SBSS_INPUT_ON_BSS` makes it `.sbss`). ShiftError on whatever makes the section of an input
    differ from the one its type says (the options audited in docs/shift.md, "Which section holds an address"):

      * the segment's effective `section_order` (`check_section_order`) and a `ld_bss_is_noload` bss (a second output
        section, `.main_bss`);
      * a subsegment's `linker_section_order` (splat/segtypes/segment.py `get_linker_section_order`: the marker pair
        the input lands in) or `linker_section` (`get_linker_section_linksection`: the input section it names) other
        than its type's own, and `linker_entry: false` (no input at all). The one accepted override is `linker_section:
        .sbss` on a `bss`/`.bss` subsegment (`SBSS_INPUT_ON_BSS`): splat writes `file.o(.sbss);` between the BSS markers
        (the marker pair comes from `linker_section_order`, still `.bss`), so the input is bss in every count and range;
        it lets a C file own its `.sbss` statics at their place in main's bss (F056, docs/hard/hard-m7-sbss857c.md);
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
            link = None
        except (KeyError, IndexError, TypeError, ValueError) as e:
            raise ShiftError(f"{where}: cannot read subsegment {sub!r} ({type(e).__name__}: {e})") from None
        if kind in SBSS_TYPES:
            raise ShiftError(f"{where}: subsegment {sub!r}: type {kind!r}: this shift supports five sections; an sbss "
                             f"subsegment would need its own pad")
        if kind not in SECTION_OF_TYPE:
            raise ShiftError(f"{where}: subsegment {sub!r}: type {kind!r} has no known section "
                             f"(known: {', '.join(sorted(SECTION_OF_TYPE))})")
        sec = SECTION_OF_TYPE[kind]
        link = NATURAL_SECTION[sec]
        if isinstance(sub, dict):
            natural = NATURAL_SECTION[sec]
            for key in ("linker_section_order", "linker_section"):
                value = str(sub[key]) if key in sub else natural
                if value != natural and (key, sec, value) != SBSS_INPUT_ON_BSS:
                    raise ShiftError(f"{where}: subsegment {sub!r}: `{key}: {value}` links a {kind} subsegment other "
                                     f"than into {natural}; the sections' ranges are derived from the types, so only "
                                     f"{natural} (or nothing) is accepted")
            link = str(sub.get("linker_section", natural))
            if not sub.get("linker_entry", True):
                raise ShiftError(f"{where}: subsegment {sub!r}: `linker_entry: false` leaves out its input; the "
                                 f"sections' counts and ranges are derived from every subsegment")
        entries.append((name, kind, sec, vram, link))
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
    for _, _, sec, vram, _ in entries:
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
    one input is added. "Holds" is by input section, as splat keys its siblings (code.py, `siblings[...
    get_linker_section_linksection()]`): a bss subsegment named like a text file whose input is `.sbss`
    (`SBSS_INPUT_ON_BSS`) holds `.sbss`, so splat still adds that file's own `.bss` input. The backstop of `shift.py syms` against the manifest's counts of the real script."""
    where, cfg, _, seg, _, entries = read_main(splat_yaml)
    opts = cfg["options"]
    own = seg.get("section_order", opts.get("section_order", [".text", ".data", ".rodata", ".bss"]))
    at = lambda *names: next((own.index(n) for n in names if n in own), None)
    text, rodata = at(".text"), at(".rodata", ".rdata")
    readonly_first = text is not None and rodata is not None and rodata < text
    counts = dict.fromkeys(SECTIONS, 0)
    base = {}
    for i, (name, _, sec, _, _) in enumerate(entries):
        counts[sec] += 1
        if sec == "TEXT" or (sec == "RODATA" and readonly_first):
            base[name] = i
    for name, b in base.items():
        held = {entries[j][4] for j in range(len(entries)) if entries[j][0] == name and j != b}
        for sect in opts.get("auto_link_sections", DEFAULT_AUTO_LINK):
            if sect != entries[b][4] and sect not in held:
                counts[SECTION_OF_NATURAL[sect]] += 1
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


class OrigInput:
    """One input statement of splat's `.main` in the ORIGINAL layout: `section` (SECTION name, upper case), `index` (its
    position in the section, from 0), `object` (the path in the script), `secname` (the input section, `.rodata`, ...), the
    address range `lo` .. `hi` (empty: `lo == hi`) and `held` (a yaml subsegment holds it; else splat added it on its own
    and it is empty)."""

    def __init__(self, section, index, obj, secname, lo, hi, held):
        self.section, self.index, self.object, self.secname = section, index, obj, secname
        self.lo, self.hi, self.held = lo, hi, held

    @property
    def name(self):
        return f"{self.section.lower()} #{self.index} {Path(self.object).name}({self.secname})"


def input_stem(obj):
    """The name of the splat subsegment an object is built from: its file name up to the first dot (`game.c.o` ->
    `game`, `psyq_rodata.rodata.s.o` -> `psyq_rodata`, `88958.bss.s.o` -> `88958`)."""
    return Path(obj).name.split(".", 1)[0]


def original_inputs(splat_yaml, main_size, scripted):
    """[OrigInput] for `scripted`, [(SECTION, object, input section)] in the order of splat's script, derived from the
    splat yaml that links main and `main_size`, never from a build output. The yaml says where each subsegment starts
    (`read_main`): a subsegment holds the input whose object is built from the subsegment's name in its section, from its
    start to the start of the next subsegment of that section (the last: the end of the section, `yaml_markers`). Every
    other input is one splat added itself (`yaml_input_counts`): it is empty, at the end of the input before it. A
    subsegment holds only the input of its own input section (`.sbss` for `SBSS_INPUT_ON_BSS`), so a text file's own
    `.bss` input is not taken for the `.sbss` subsegment of the same name. The
    inputs that subsegments hold must come in the yaml's order, each subsegment holds exactly one input and the ranges
    must be contiguous from the section's start to its end; every other shape is a ShiftError naming the input (the
    placement check, `check_placement`, compares what the link made of it)."""
    where, _, _, _, _, entries = read_main(splat_yaml)
    markers = yaml_markers(splat_yaml, main_size)
    held = {sec: [] for sec in SECTIONS}
    for name, _, sec, vram, link in entries:
        if "." in name:
            raise ShiftError(f"{where}: subsegment name {name!r} has a dot: the input of an object is matched to its "
                             f"subsegment by the object's name up to the first dot")
        if any(n == name for n, _, _ in held[sec]):
            raise ShiftError(f"{where}: two subsegments named {name!r} in the {sec.lower()} section")
        held[sec].append((name, vram, link))
    natural = {sec: NATURAL_SECTION[sec] for sec in SECTIONS}
    out, errors = [None] * len(scripted), []
    for sec in SECTIONS:
        start, end = markers[f"main_{sec}_START"], markers[f"main_{sec}_END"]
        cursor, k, index = start, 0, 0
        mine = [(i, o, secname) for i, (pair, o, secname) in enumerate(scripted) if pair == sec]
        subs = held[sec]
        for i, o, secname in mine:
            stem = input_stem(o)
            label = f"{sec.lower()} #{index} {Path(o).name}({secname})"
            ours = k < len(subs) and subs[k][0] == stem and subs[k][2] == secname
            expected = subs[k][2] if ours else natural[sec]
            if secname != expected:
                errors.append(f"{label}: the input section is {secname}, expected {expected}")
            if ours:
                lo = subs[k][1]
                hi = subs[k + 1][1] if k + 1 < len(subs) else end
                if lo != cursor:
                    errors.append(f"{label}: the yaml puts subsegment {stem!r} at {lo:#x} but the inputs before it end at "
                                  f"{cursor:#x}")
                k += 1
                cursor, held_flag = hi, True
            elif any(n == stem and s == secname for n, _, s in subs):
                errors.append(f"{label}: subsegment {stem!r} is held by this input, which is out of the yaml's order or a "
                              f"second input of it")
                lo = hi = cursor
                held_flag = False
            else:
                lo = hi = cursor
                held_flag = False
            out[i] = OrigInput(sec, index, o, secname, lo, hi, held_flag)
            index += 1
        if k != len(subs):
            errors.append(f"the {sec.lower()} section: subsegment {subs[k][0]!r} (yaml, {subs[k][1]:#x}) is not held by "
                          f"any input of the script")
        elif cursor != end:
            errors.append(f"the {sec.lower()} section: its inputs end at {cursor:#x}, the section at {end:#x}")
    if errors:
        shown = errors[:MAX_ERRORS_SHOWN]
        if len(errors) > len(shown):
            shown.append(f"... and {len(errors) - len(shown)} more")
        raise ShiftError(f"{where}: the script's inputs do not fit the yaml's subsegments:\n" + "\n".join(shown))
    return out


class Piece:
    """One interval of a changed input between two of its points (`Input.pieces`): the original addresses `lo` .. `hi`, the
    `delta` of its first byte (the point at `lo`), the `end_delta` of its end, and the names of the symbols at its two ends
    (`first`, `last`; `<start>` / `<end>` for the input's own ends). It is `kept` when it has the length it had, so one delta
    holds all through it; `lost`: [(name, original address)] the symbols of the old object that have no counterpart in the new
    build (or whose counterparts disagree: `symbol_points`) from `lo` up to, not including, `hi`. `lost_from`: the first such
    address; from there to `hi` the original content is a symbol the new build lacks, and no address in it is mapped."""

    def __init__(self, inp, lo, hi, delta, end_delta, first, last, lost):
        self.input, self.lo, self.hi, self.delta, self.end_delta = inp, lo, hi, delta, end_delta
        self.first, self.last, self.lost = first, last, lost
        self.kept = delta == end_delta
        self.lost_from = min((a for _, a in lost), default=None)

    @property
    def name(self):
        return f"{self.input.name} {self.first}..{self.last}"


class Input:
    """An `OrigInput` with how far it moves (`delta`: how far its first byte moves: the pads, the size changes and the alignment
    of the inputs before it, up to and including its own pad), its `new_size` (the bytes it has in this build; the original size
    unless a non-matching build changed it) and, when it changed inside, its `pieces` (None: it moves as one). `grow` is the
    size change; `end_delta` how far its end moves."""

    def __init__(self, orig, delta, new_size=None, pieces=None, core=None):
        self.orig, self.delta = orig, delta
        self.section, self.object, self.lo, self.hi = orig.section.lower(), orig.object, orig.lo, orig.hi
        self.core = orig.hi - orig.lo if core is None else core      # the original size of what is linked (the blob: before its tail)
        self.new_size = self.core if new_size is None else new_size
        self.grow = self.new_size - self.core
        self.end_delta = delta + self.grow
        self.pieces = pieces
        self.end_lost = []      # [name] the symbols of the old object at the input's end (one past its last byte) with no counterpart

    @property
    def name(self):
        return self.orig.name


class Layout:
    """The ORIGINAL layout of main's image and how far each section and each input moves.

    `sections`: [(name, lo, hi)] in address order (`name` lower case: rodata, text, data, sdata, bss); `deltas`:
    {name: bytes} how far the section's marker moves; `tail`: (symbol, address) of the zero tail, which lies inside bss and
    runs to the image's end; `inputs`: [Input] in script order, one per input statement (empty ones too) with its original
    range and its own delta; `by_section`: {name: [the non-empty Inputs in address order]}; `start_delta` / `end_delta`:
    {name: delta of the section's first non-empty input / how far the end of its last one moves}; `mode`: `section` or `object`
    (the manifest's); `per_input`: whether inputs of a section may move differently (a per-object shift, or a non-matching
    build: `manifest["nonmatching"]`).

    `orig_inputs` (`original_inputs`) and the manifest's `inputs` records give the per-input layout; without them (a
    hand-written manifest) each section is one input that moves by the section's delta."""

    def __init__(self, markers, manifest, source="manifest", orig_inputs=None):
        try:
            self.deltas = {sec.lower(): int(manifest["section_deltas"][sec.lower()]) for sec in SECTIONS}
            self.tail = (manifest["tail_symbol"], int(manifest["tail_address"]))
            main_size = int(manifest["main_size"])
        except (KeyError, TypeError, ValueError) as e:
            raise ShiftError(f"{source}: not a shift manifest ({type(e).__name__}: {e})") from None
        self.mode = manifest.get("mode", "section")
        self.per_input = self.mode == "object" or manifest.get("nonmatching") is not None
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
        self.inputs = self._inputs(manifest, orig_inputs, source)
        self.by_section = {name: sorted((i for i in self.inputs if i.section == name and i.hi > i.lo), key=lambda i: i.lo)
                           for name, _, _ in self.sections}
        self.start_delta = {n: (v[0].delta if v else self.deltas[n]) for n, v in self.by_section.items()}
        self.end_delta = {n: (v[-1].end_delta if v else self.deltas[n]) for n, v in self.by_section.items()}
        for name, _, _ in self.sections:
            if self.start_delta[name] != self.deltas[name]:
                raise ShiftError(f"{source}: the {name} marker moves by {self.deltas[name]:#x} but the section's first input "
                                 f"by {self.start_delta[name]:#x}: the manifest and the layout do not fit")

    def _inputs(self, manifest, orig_inputs, source):
        if orig_inputs is None:
            return [Input(OrigInput(name.upper(), 0, f"<{name}>", f".{name}", lo, hi, True), self.deltas[name])
                    for name, lo, hi in self.sections]
        try:
            records = manifest["inputs"]
            pads = [int(r["pad"]) for r in records]
            deltas = [int(r["delta"]) for r in records]
            where = [(r["section"], r["object"], r["input"]) for r in records]
        except (KeyError, TypeError, ValueError) as e:
            raise ShiftError(f"{source}: not a shift manifest: its `inputs` ({type(e).__name__}: {e})") from None
        if where != [(o.section.lower(), o.object, o.secname) for o in orig_inputs] or len(records) != len(orig_inputs):
            raise ShiftError(f"{source}: its `inputs` are not the script's inputs of the layout")
        nonmatching = manifest.get("nonmatching") is not None
        blob, trim = manifest.get("bss_object"), manifest.get("trim_object")
        out, prev_end = [], 0
        for o, r, pad, delta in zip(orig_inputs, records, pads, deltas):
            label = f"input {r['section']} #{r['index']} {Path(r['object']).name}"
            core = o.hi - o.lo
            if o.object == blob and o.secname == ".bss" and trim:
                core = self.tail[1] - o.lo
            try:
                size = int(r["size"]) if "size" in r else core
                points = [(str(n), int(a), int(b)) for n, a, b in r["points"]] if "points" in r else None
                lost = [(str(n), int(a)) for n, a in r.get("lost", [])]
            except (TypeError, ValueError) as e:
                raise ShiftError(f"{source}: {label}: `size` / `points` / `lost` are not numbers ({e})") from None
            if size < 0 or (size and not nonmatching and size != core):
                raise ShiftError(f"{source}: {label}: size {size:#x} is not the original's {core:#x}")
            gap = delta - (prev_end + pad)
            if gap < 0 or gap >= INPUT_ALIGN or (gap and (not nonmatching or not size)):
                raise ShiftError(f"{source}: {label}: its delta {delta:#x} is not the sum of the pads "
                                 f"{'and size changes ' if nonmatching else ''}up to it ({prev_end + pad:#x})")
            if size and nonmatching and (o.lo + delta) % INPUT_ALIGN:
                raise ShiftError(f"{source}: {label}: it would be at {o.lo + delta:#x}, not a multiple of {INPUT_ALIGN}")
            inp = Input(o, delta, size, None, core)
            inp.pieces = self._pieces(inp, points, lost, source, label) if points is not None else None
            inp.end_lost = [n for n, off in lost if off == core] if points is not None else []
            prev_end = inp.end_delta
            out.append(inp)
        if manifest.get("input_pads", pads) != pads:
            raise ShiftError(f"{source}: `input_pads` differs from the pads of `inputs`")
        return out

    @staticmethod
    def _pieces(inp, points, lost, source, label):
        """The pieces of a changed input: its points (`[(name, old offset, new offset)]`, from the manifest) between the anchors
        at its start and its end. `lost` ([(name, old offset)], from the manifest) goes to the piece that holds the offset (one
        at the input's end is `Input.end_lost`: no piece holds it); an offset outside the input is an error."""
        for n, off in lost:
            if not 0 <= off <= inp.core:
                raise ShiftError(f"{source}: {label}: the lost symbol {n} is at offset {off:#x}, outside the input "
                                 f"({inp.core:#x} bytes)")
        anchors = [("<start>", 0, 0), *points, ("<end>", inp.core, inp.new_size)]
        for (a, ao, an), (b, bo, bn) in zip(anchors, anchors[1:]):
            if not (ao < bo and an <= bn and an >= 0 and bn <= inp.new_size):
                raise ShiftError(f"{source}: {label}: its points are not ascending and inside the input ({a} {ao:#x}->{an:#x}, "
                                 f"{b} {bo:#x}->{bn:#x})")
        pieces = []
        for (a, ao, an), (b, bo, bn) in zip(anchors, anchors[1:]):
            pieces.append(Piece(inp, inp.lo + ao, inp.lo + bo, inp.delta + an - ao, inp.delta + bn - bo, a, b,
                                [(n, inp.lo + off) for n, off in lost if ao <= off < bo]))
        return pieces


def find_container(layout, addr):
    """The name of the section of the original layout that holds `addr`, None when it is outside main's image.
    ShiftError for an address that cannot be assigned: in a gap between two sections, or the first byte of a section
    that is also the end of the one before when the last input of the one and the first input of the other move by
    different amounts (with per-section pads: when the two sections do)."""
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
        if ends_here and layout.end_delta[ends_here[0][0]] != layout.start_delta[name]:
            prev = ends_here[0][0]
            raise ShiftError(f"on the boundary between {prev} (ends here, moves by {layout.end_delta[prev]:#x}) and {name} "
                             f"(starts here, moves by {layout.start_delta[name]:#x}): the first byte of {name} or one past "
                             f"the end of {prev}")
    return name


def input_at(layout, container, addr):
    """The non-empty input of section `container` (a name from find_container) whose range holds `addr`: strictly inside
    one it, and at the first byte of an input B that another input A ends at (empty inputs may lie between), B, the input
    that starts there. ShiftError when no input holds it (the layout's ranges leave no such address)."""
    for inp in layout.by_section[container]:
        if inp.lo <= addr < inp.hi:
            return inp
    raise ShiftError(f"no input of {container} holds it")


def last_delta(inp):
    """The delta of the last interval of an input: its own when it moves as one, the last piece's when it changed inside."""
    return inp.pieces[-1].delta if inp.pieces else inp.delta


def boundary_at(layout, container, addr, any_delta=False):
    """(A, B) when `addr` is the first byte of input B of section `container` and the input A before it in the same section
    ends there and its last interval (`last_delta`) moves by another amount than B (the reading `input_at` takes, B, is a guess a pointer one past the end
    of A would contradict); None otherwise. Inside a changed input the same rule one level finer: `addr` is the first byte
    of one of its pieces B (a symbol's start) and the piece A before it has another delta (the piece's own, at its start:
    only a changed piece has an end that moves differently). `any_delta`: whether or not the two move differently (the
    candidates of any seed). A section's first byte is not such a boundary (`find_container`'s refusal)."""
    inputs = layout.by_section[container]
    for k, inp in enumerate(inputs):
        if inp.lo <= addr < inp.hi:
            if addr == inp.lo and k and inputs[k - 1].hi == addr and (any_delta or last_delta(inputs[k - 1]) != inp.delta):
                return inputs[k - 1], inp
            for a, b in zip(inp.pieces or (), (inp.pieces or ())[1:]):
                if b.lo == addr and (any_delta or a.delta != b.delta):
                    return a, b
            return None
    return None


def container_delta(layout, container, addr):
    """How far `addr`, held by `container` (a name from find_container), moves: the delta of the input that holds it
    (`input_at`; the section's delta with per-section pads, where every input of a section moves alike). In an input that
    changed inside (a non-matching build) the piece decides: at a piece's first byte (a symbol's start) that point's delta,
    strictly inside a piece that kept its length that piece's, strictly inside one that did not an error naming the
    interval, never a guess.

    One rule comes first, whatever the intervals do: an address that needs a symbol the new build lacks is an error. That is
    an address from the first lost symbol of a piece (`Piece.lost_from`: a symbol of the old object with no counterpart, or
    whose aliases diverged) to the piece's end, however the piece moves, and the start of an input whose predecessor's end
    symbol is lost (`Input.end_lost`)."""
    inp = input_at(layout, container, addr)
    if addr == inp.lo:
        for before in layout.inputs:
            if before.end_lost and before.hi == addr and before.hi > before.lo:
                raise ShiftError(f"it is the end of {before.name}, where the matching build has {', '.join(before.end_lost)} "
                                 f"and the new build has no counterpart: the address needs a symbol that is not there")
    if inp.pieces is None:
        return inp.delta
    piece = next(p for p in inp.pieces if p.lo <= addr < p.hi)
    if piece.lost_from is not None and addr >= piece.lost_from:
        names = ", ".join(f"{n} at {a:#x}" for n, a in piece.lost)
        raise ShiftError(f"it is in the interval {piece.name} ({piece.lo:#x} to {piece.hi:#x}) at or after {names}, which the new "
                         f"build has no counterpart for (no such symbol, or its aliases do not agree where they went): the "
                         f"address needs a symbol that is not there")
    if piece.kept or addr == piece.lo:
        return piece.delta
    raise ShiftError(f"strictly inside the interval {piece.name} ({piece.lo:#x} to {piece.hi:#x}, {piece.hi - piece.lo:#x} bytes "
                     f"in the original layout) whose length changed (its end moves by {piece.end_delta:#x}, its start by "
                     f"{piece.delta:#x}): no one delta holds inside it")


def rebase_code_address(layout, addr, notes=None):
    """The new address of `addr`, the target of a `j`/`jal`. ShiftError unless it lies in `.text` of the original layout.

    The container choice for code: a jump target is fetched as an instruction, so it is code, and `.text` is the only
    section that holds any. The test is `[main_TEXT_START, main_TEXT_END)`: `main_TEXT_START` is text even when it is
    also one past the end of `.rodata` (the boundary refusal of `find_container` does not apply), and `main_TEXT_END`
    itself is not. A target in any other section, a gap or the bss tail is an error: it is data, or nothing, and the
    jump is wrong or the layout is not understood. `word` and `lui` sites keep `find_container`'s rule. At a boundary
    between two text inputs that move differently the target is the input that starts there, never the one that ends
    there (`input_at`); `notes` (a list) gets `(addr, A, B)` for such a boundary."""
    for name, lo, hi in layout.sections:
        if name == "text":
            if lo <= addr < hi:
                if notes is not None and (b := boundary_at(layout, "text", addr)):
                    notes.append((addr, *b))
                return addr + container_delta(layout, "text", addr)
            break
    raise ShiftError(f"a jump target must lie in .text ({lo:#x} to {hi:#x}): "
                     f"{describe_address(layout, addr)}")


def describe_address(layout, addr):
    """Where `addr` is in the original layout, for a message."""
    for name, lo, hi in layout.sections:
        if lo <= addr < hi:
            return f"it is in {name}"
    if not layout.lo <= addr < layout.hi:
        return "it is outside main's image"
    return "it is in a gap between sections (or one past the end of a section)"


def rebase_address(layout, addr, notes=None):
    """(new address, container, in the tail) of one address. ShiftError for what find_container refuses and for a
    tail address that would move past the end of the image. `notes` (a list) gets `(addr, A, B)` when `addr` is the first
    byte of an input B that the input A before it in the section ends at and the two move differently (`boundary_at`)."""
    container = find_container(layout, addr)
    if container is None:
        return addr, None, False
    if notes is not None and (b := boundary_at(layout, container, addr)):
        notes.append((addr, *b))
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
    counts = {"assignments": 0, "outside": 0, "tail": 0, "moved": 0, "boundary": 0, **{sec.lower(): 0 for sec in SECTIONS}}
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
        notes = []
        try:
            new, container, in_tail = rebase_address(layout, addr, notes)
        except ShiftError as e:
            errors.append(f"{source}:{lineno}: {m['name']} = {addr:#x}: {e}")
            out.append(line)
            continue
        counts["boundary"] += len(notes)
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
    line = (f"{counts['assignments']} symbols: in main {secs} (bss includes {counts['tail']} in the zero tail), "
            f"outside main {counts['outside']}; {counts['moved']} addresses changed")
    if counts.get("boundary"):
        line += f"; {counts['boundary']} on an object boundary (taken as the object that starts there)"
    return line


# --- the fixup: patching the census sites of a payload -----------------------------------------------------------

# kinds the fixup patches, and the ones it refuses (the census and its tripwire keep the refused at zero)
PATCHED_KINDS = ("word", "lui", "jump")
REFUSED_KINDS = ("abs-sym-cross", "lui-conflict", "lui-only", "lui-mixed", "lo-literal", "gp-literal")
LEFT_ALONE = "abs-sym"       # a relocation against a fixed-address symbol: the rebased list moves it, not a patch


def hexed(v):
    return f"{v:#x}" if isinstance(v, int) else repr(v)


def site_text(s):
    return f"{s.get('unit')} {s.get('object')} {s.get('section')} +{s.get('offset', 0):#x} ({s.get('kind')})"


def split_high_low(op, target):
    """(high half, low half) a `lui` + partner `op` pair needs to form `target`: the low half is the target's own and the
    high half is carried up by one when `op` sign-extends it (everything but `ori`) and bit 15 is set."""
    high = (target >> 16) if op == "ori" else ((target + 0x8000) >> 16)
    return high & 0xFFFF, target & 0xFFFF


class ObjectSections:
    """The bytes of an object's sections, by (repo-relative path, section name), read from `root` and cached. A name that
    two allocated sections share is ambiguous (the map keys by name) and refused."""

    def __init__(self, root="."):
        self.root, self._cache = Path(root), {}

    def __call__(self, path, section):
        key = (path, section)
        if key not in self._cache:
            try:
                sections = absrefs.read_object(self.root / path)[0]
            except (OSError, absrefs.AbsrefsError) as e:
                raise ShiftError(f"object {path}: {e}") from None
            hits = [data for _, name, _, data in sections if name == section]
            if len(hits) != 1:
                raise ShiftError(f"object {path}: {len(hits)} allocated sections named {section}, expected one")
            self._cache[key] = hits[0]
        return self._cache[key]


def apply_fixup(payload, sites, layout, load_address, object_bytes, unit="main"):
    """(patched payload bytes, stats) for `payload`, the unit's census `sites` (dicts as `absrefs.py --json` gives them)
    and the ORIGINAL `layout`; `object_bytes(path, section)` gives an object's section bytes (`ObjectSections`).
    ShiftError, listing every problem (up to MAX_ERRORS_SHOWN) and patching nothing, for a refused kind, a site that is not
    where the census says (locator check), an address `rebase_address` refuses, a `lui` group whose partners need
    different high halves, a site outside the payload or two patches on the same bytes. `stats`: {"patched": {kind: n},
    "refs": lui partner references, "checked": sites located, "left_alone": {why: n}, "bytes_changed"}."""
    out = bytearray(payload)
    errors = []
    patched = collections.Counter()
    left = collections.Counter()
    touched = {}     # byte offset -> the site that patches it
    notes = []       # (address, A, B): a target on the boundary of two inputs that move differently, taken as B's
    checked = refs = 0

    def fail(s, what):
        errors.append(f"{site_text(s)}: {what}")

    def place(s, addr, n=4):
        """Offset in the payload of the `n` bytes at linked address `addr`, None (and an error) when outside it."""
        pos = addr - load_address
        if pos < 0 or pos + n > len(payload):
            fail(s, f"linked at {addr:#x}, outside the payload ({load_address:#x} + {len(payload):#x} bytes)")
            return None
        return pos

    def located(s, pos, section_offset):
        """The word at `pos` of the payload, after checking it is the object's word at `section_offset` (the link leaves
        an unrelocated word as it is). None, and an error, when it is not."""
        try:
            data = object_bytes(s["path"], s["section"])
        except (ShiftError, KeyError) as e:
            fail(s, f"cannot read the object: {e}")
            return None
        if section_offset < 0 or section_offset + 4 > len(data):
            fail(s, f"offset {section_offset:#x} is outside the object's {s['section']} ({len(data):#x} bytes)")
            return None
        got = struct.unpack_from("<I", payload, pos)[0]
        want = struct.unpack_from("<I", data, section_offset)[0]
        if got != want:
            fail(s, f"the payload at {load_address + pos:#x} is not the object's word at {s['section']} "
                    f"+{section_offset:#x}: the site was located wrong")
            return None
        return got

    def rebase(s, addr):
        try:
            return rebase_address(layout, addr, notes)[0]
        except ShiftError as e:
            fail(s, f"{addr:#x}: {e}")
            return None

    def write(s, pos, word):
        for b in range(pos, pos + 4):
            if b in touched and touched[b] is not s:
                fail(s, f"patches bytes that {site_text(touched[b])} patches too")
                return
        for b in range(pos, pos + 4):
            touched[b] = s
        struct.pack_into("<I", out, pos, word)

    def cross_input(s, fail):
        """In a per-input shift (per-object pads, a non-matching build) a relocation against a fixed-address symbol must stay
        inside the symbol's input and, in an input that changed inside, in a piece that moves as the symbol does: the rebased
        list moves the symbol by its own delta, and `symbol + addend` follows it only when the addend does not take it
        into an input or an interval that moves differently (an error, never a guess; docs/shift.md, "Interior addresses")."""
        sym = s.get("target")
        addend = s.get("addend")
        if sym is None or addend is None:
            fail(s, "a per-input shift needs the symbol's address and the relocation's addend in the census "
                    "(`absrefs.py --json`): rerun the census")
            return
        eff = (sym + addend) & 0xFFFFFFFF
        try:
            a_sec = find_container(layout, sym)
            a_in = input_at(layout, a_sec, sym)
            b_sec = find_container(layout, eff)
            if b_sec is None:
                fail(s, f"{s.get('symbol')} = {sym:#x} + {addend:#x} = {eff:#x} leaves main's image")
                return
            b_in = input_at(layout, b_sec, eff)
            if a_in is b_in:
                # the shared rule for both addresses, pieces or not: it also refuses a target that needs a lost symbol
                # (the first byte past a predecessor whose end symbol is lost), and the two deltas must agree
                moved = container_delta(layout, a_sec, sym), container_delta(layout, b_sec, eff)
        except (ShiftError, TypeError) as e:
            fail(s, f"{s.get('symbol')} = {sym:#x} + {addend:#x} = {eff:#x}: {e}")
            return
        if a_in is not b_in:
            fail(s, f"{s.get('symbol')} = {sym:#x} + {addend:#x} = {eff:#x}: the symbol is in {a_in.name} and the "
                    f"target in {b_in.name}: an interior address across two inputs that move differently cannot be "
                    f"rebased by either delta (symbolize it, or acknowledge it as one input)")
        elif moved[0] != moved[1]:
            fail(s, f"{s.get('symbol')} = {sym:#x} + {addend:#x} = {eff:#x}: the symbol moves by {moved[0]:#x} and the target "
                    f"(in the same input, {a_in.name}) by {moved[1]:#x}: an interior address across two intervals that move "
                    f"differently cannot be rebased by either delta (symbolize it)")
        elif b := boundary_at(layout, b_sec, eff):
            notes.append((eff, *b))     # the symbol (+ addend) is the first byte of its input: the list moves it as B's

    for s in sites:
        kind = s.get("kind")
        if s.get("excluded") is not None:
            left["not_address"] += 1
            continue
        if not s.get("main"):
            left["outside main"] += 1
            continue
        if kind == LEFT_ALONE:
            left["abs-sym (rebased lists)"] += 1
            if layout.per_input:
                cross_input(s, fail)
            continue
        if kind in REFUSED_KINDS:
            fail(s, "the fixup does not repair this kind (the census tripwire keeps it at zero): symbolize it or write the "
                    "repair")
            continue
        if kind not in PATCHED_KINDS:
            fail(s, f"unknown kind {kind!r}: refused")
            continue
        if s.get("class") not in layout_names(layout):
            fail(s, f"class {s.get('class')!r} is not one section of main: refused")
            continue
        if s.get("vaddr") is None:
            fail(s, "no linked address (the tree's map does not place its object)")
            continue
        base = s["vaddr"]
        pos = place(s, base)
        if pos is None:
            continue
        if kind == "word":
            old = located(s, pos, s["offset"])
            if old is None:
                continue
            checked += 1
            if old != s.get("target"):
                fail(s, f"the word is {old:#x} but the census says its target is {hexed(s.get('target'))}")
                continue
            new = rebase(s, old)
            if new is not None:
                write(s, pos, new)
                patched["word"] += 1
        elif kind == "jump":
            w = located(s, pos, s["offset"])
            if w is None:
                continue
            checked += 1
            if w >> 26 not in (absrefs.OP_J, absrefs.OP_JAL):
                fail(s, "the instruction is not a j/jal")
                continue
            old = (((base + 4) & 0xF0000000) | ((w & 0x3FFFFFF) << 2))
            if old != s.get("target"):
                fail(s, f"the jump goes to {old:#x} but the census says {hexed(s.get('target'))}")
                continue
            try:
                new = rebase_code_address(layout, old, notes)
            except ShiftError as e:
                fail(s, f"{old:#x}: {e}")
                continue
            if (new ^ old) & 0xF0000000 or new & 3:
                fail(s, f"{old:#x} moved to {new:#x} leaves the 256 MB region of the jump or is not word-aligned")
                continue
            write(s, pos, (w & 0xFC000000) | ((new >> 2) & 0x3FFFFFF))
            patched["jump"] += 1
        else:
            partners = s.get("partners") or []
            lui = located(s, pos, s["offset"])
            if lui is None:
                continue
            checked += 1
            if lui >> 26 != absrefs.OP_LUI:
                fail(s, "the instruction is not a lui")
                continue
            if not partners:
                fail(s, "a lui group without partners")
                continue
            imm = lui & 0xFFFF
            plan = []     # (payload position, instruction word, op, new target)
            for p in partners:
                if p.get("reloc") is not False or p.get("target") is None or p.get("class") != s["class"] \
                        or not p.get("main"):
                    fail(s, f"partner at +{p.get('offset', 0):#x} ({p.get('op')}) is relocated, unresolved or not in the "
                            f"group's section: refused")
                    plan = None
                    break
                ppos = place(s, base + p["offset"] - s["offset"])
                if ppos is None:
                    plan = None
                    break
                pw = located(s, ppos, p["offset"])
                if pw is None:
                    plan = None
                    break
                if absrefs.MNEMONICS.get(pw >> 26) != p.get("op"):
                    fail(s, f"partner at +{p['offset']:#x} is not a {p.get('op')}")
                    plan = None
                    break
                if absrefs.partner_target(imm, pw) != p["target"]:
                    fail(s, f"partner at +{p['offset']:#x} forms {absrefs.partner_target(imm, pw):#x} with its lui but the "
                            f"census says {p['target']:#x}")
                    plan = None
                    break
                new = rebase(s, p["target"])
                if new is None:
                    plan = None
                    break
                plan.append((ppos, pw, p["op"], new))
            if plan is None:
                continue
            highs = {split_high_low(op, new)[0] for _, _, op, new in plan}
            if len(highs) != 1:
                fail(s, "the partners share one lui but need different high halves after the shift ("
                        + ", ".join(f"{op} -> {new:#x}" for _, _, op, new in plan) + ")")
                continue
            write(s, pos, (lui & 0xFFFF0000) | highs.pop())
            for ppos, pw, op, new in plan:
                write(s, ppos, (pw & 0xFFFF0000) | split_high_low(op, new)[1])
            patched["lui"] += 1
            refs += len(plan)
    if errors:
        shown = errors[:MAX_ERRORS_SHOWN]
        if len(errors) > len(shown):
            shown.append(f"... and {len(errors) - len(shown)} more")
        raise ShiftError("\n".join(shown))
    changed = sum(1 for a, b in zip(payload, out) if a != b)
    return bytes(out), {"patched": dict(patched), "refs": refs, "checked": checked, "left_alone": dict(left),
                        "bytes_changed": changed, "boundary": len(notes)}


def layout_names(layout):
    return {name for name, _, _ in layout.sections}


def fixup_line(unit, stats):
    done = ", ".join(f"{stats['patched'].get(k, 0)} {k}" for k in PATCHED_KINDS)
    left = ", ".join(f"{n} {why}" for why, n in sorted(stats["left_alone"].items())) or "none"
    boundary = f"; {stats['boundary']} targets on an object boundary" if stats.get("boundary") else ""
    return (f"shift fixup: {unit}: patched {done} ({stats['refs']} lui partner references); {stats['checked']} sites "
            f"located; left alone: {left}; {stats['bytes_changed']} bytes changed{boundary}")


# --- the placement check ------------------------------------------------------------------------------------------

def tree_object(path, from_dir, to_dir):
    """`path` (an object of splat's script, in `from_dir`) as the shifted tree's link names it (in `to_dir`)."""
    prefix = from_dir.rstrip("/") + "/"
    return to_dir.rstrip("/") + "/" + path[len(prefix):] if path.startswith(prefix) else path


def check_placement(layout, manifest, entries, symbols, from_dir, to_dir, ambiguous=()):
    """[problems] of the shifted link against the manifest's prediction: every input statement of the script must have
    landed where the original layout and the manifest's pad say (`entries`: `absrefs.parse_map_entries` of the tree's
    own map; `symbols`: `absrefs.read_symbols` of its ELF):

      * a non-empty input at its original address + its delta, with its size in this build (the original's unless a
        non-matching build changed it; the bss blob: the trimmed copy, cut before the zero tail, `manifest["trim_object"]`),
        or up to INPUT_ALIGN - 1 bytes less when its span ends on that alignment (`fills_span`);
      * an input that is empty in the original layout empty (absent from the map, or of size 0);
      * the ten `main_<SECTION>_START` / `_END` markers: START at the section's first non-empty input, END after its last
        (bss: at the end of the image), `_gp` = `main_SDATA_START`, the tail symbol at its original address + the blob's
        delta;
      * in an input that changed inside (a non-matching build; `Input.pieces`) each symbol of its points at the address the
        manifest gives it (names in `ambiguous`, which more than one symbol of the image has, are skipped: the image cannot
        say which is meant). An input of size 0 in this build may be absent from the map; the sizes are `Input.new_size`.

    A mismatch (ld added alignment, an input moved in a way the manifest does not predict, an input that the yaml says is
    empty and is not) is one line naming the input."""
    problems = []
    blob, trim = manifest.get("bss_object"), manifest.get("trim_object")
    tail_address = layout.tail[1]
    for inp in layout.inputs:
        obj, size = inp.object, inp.new_size
        if obj == blob and inp.orig.secname == ".bss" and trim:
            obj, size = trim, tail_address - inp.lo
        got = entries.get((tree_object(obj, from_dir, to_dir), inp.orig.secname))
        label = inp.name
        if inp.hi == inp.lo:
            if got and got[1]:
                problems.append(f"input {label} is empty in the original layout, but the link placed {got[1]:#x} bytes "
                                f"of it at {got[0]:#x}")
            continue
        want = inp.lo + inp.delta
        if got is None and not size:
            continue
        if got is None:
            problems.append(f"input {label} is not in the link map (predicted {want:#x}, {size:#x} bytes)")
            continue
        if not fills_span(got[1], size):
            problems.append(f"input {label} has {got[1]:#x} bytes in the link, predicted {size:#x}")
        if size and got[0] != want:
            problems.append(f"input {label} was linked at {got[0]:#x}, predicted {want:#x} (original {inp.lo:#x} + "
                            f"delta {inp.delta:#x})")
    for sec in SECTIONS:
        name = sec.lower()
        inputs = layout.by_section[name]
        start = inputs[0].lo + inputs[0].delta
        end = layout.hi if sec == "BSS" else inputs[-1].hi + inputs[-1].end_delta
        for marker, want in ((f"main_{sec}_START", start), (f"main_{sec}_END", end)):
            if symbols.get(marker) != want:
                got = symbols.get(marker)
                problems.append(f"{marker} is {'missing' if got is None else f'{got:#x}'}, predicted {want:#x}")
    sdata = layout.by_section["sdata"][0]
    if symbols.get("_gp") != sdata.lo + sdata.delta:
        problems.append(f"_gp is {symbols.get('_gp')!r}, predicted the first byte of the sdata input "
                        f"({sdata.lo + sdata.delta:#x})")
    tail, want_tail = layout.tail[0], tail_address + int(manifest.get("tail_symbol_delta", 0))
    if symbols.get(tail) != want_tail:
        problems.append(f"{tail} is {symbols.get(tail)!r}, predicted {want_tail:#x}")
    # the symbols of a changed input: where the replay put them (an input's start moved by its delta, a point by its own)
    for inp in layout.inputs:
        for piece in inp.pieces or ():
            if piece.first.startswith("<") or piece.first in ambiguous:
                continue
            want = piece.lo + piece.delta
            got = symbols.get(piece.first)
            if got != want:
                problems.append(f"symbol {piece.first} of input {inp.name} is {'missing' if got is None else f'{got:#x}'} in the "
                                f"linked image, predicted {want:#x}")
    return problems


def duplicated_symbols(elf_path):
    """The names that two symbols of the linked image `elf_path` share (statics of different objects): the image cannot say
    which one a name means."""
    counts = collections.Counter(name for name, _, _, _ in read_object_info(elf_path).symbols)
    return {name for name, n in counts.items() if n > 1}


def cmd_place(args):
    layout, manifest = original_layout(args.manifest, args.splat)
    if not manifest.get("inputs"):
        raise ShiftError(f"--manifest {args.manifest}: no per-input layout (`inputs`) to check the link against")
    entries = absrefs.parse_map_entries(args.map)
    symbols = absrefs.read_symbols(args.elf)
    changed = [i for i in layout.inputs if i.pieces]
    ambiguous = duplicated_symbols(args.elf) if changed else ()
    problems = check_placement(layout, manifest, entries, symbols, args.from_dir, args.to_dir, ambiguous)
    if problems:
        shown = problems[:MAX_ERRORS_SHOWN]
        for line in shown:
            print(f"shift place: {line}", file=sys.stderr)
        if len(problems) > len(shown):
            print(f"shift place: ... and {len(problems) - len(shown)} more", file=sys.stderr)
        print(f"shift place: {len(problems)} input(s) not where the manifest says in {args.map}", file=sys.stderr)
        Path(args.out).unlink(missing_ok=True)
        return 1
    n = sum(1 for i in layout.inputs if i.hi > i.lo)
    line = (f"shift place: {len(layout.inputs)} inputs ({n} non-empty) at their original address + their delta, "
            f"{len(SECTIONS) * 2} markers, _gp and {layout.tail[0]} where predicted")
    if changed:
        points = sum(len(i.pieces) - 1 for i in changed)
        line += f"; {points} symbols of {len(changed)} changed inputs at their predicted addresses"
    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(line + "\n")
    print(line)
    return 0


# --- boundaries -----------------------------------------------------------------------------------------------------

def list_boundaries(text, layout, source, any_delta=False):
    """[(source:line, name, address, A, B)] for the symbols of a `name = 0xADDR;` list that lie on a boundary between two
    inputs of a section (`boundary_at`); lines that cannot be rebased are not its business (`rebase_list` reports them)."""
    out = []
    for lineno, (_, masked) in enumerate(mask_comments(split_lines(text)), 1):
        m = ASSIGN_RE.match(masked)
        if not m:
            continue
        addr = int(m["num"], 16)
        try:
            container = find_container(layout, addr)
        except ShiftError:
            continue
        if container is not None and (b := boundary_at(layout, container, addr, any_delta)):
            out.append((f"{source}:{lineno}", m["name"], addr, *b))
    return out


def census_boundaries(sites, layout, any_delta=False):
    """[(site text, address, A, B)] for the census sites of main whose target lies on a boundary between two inputs of a
    section: the target of a `word`, of a `j`/`jal` (text), of each partner of a `lui` group, and the effective target
    of an `abs-sym` (symbol + addend, the addend 0 included; a census without the addend is skipped)."""
    out = []

    def at(s, addr, code=False):
        try:
            container = "text" if code else find_container(layout, addr)
        except ShiftError:
            return
        if container is not None and (b := boundary_at(layout, container, addr, any_delta)):
            out.append((site_text(s), addr, *b))

    for s in sites:
        if not s.get("main") or s.get("excluded") is not None:
            continue
        kind = s.get("kind")
        if kind == "word" and s.get("target") is not None:
            at(s, s["target"])
        elif kind == "jump" and s.get("target") is not None:
            at(s, s["target"], code=True)
        elif kind in ("lui", "lui-only", "lui-mixed", "lui-conflict"):
            for p in s.get("partners") or []:
                if p.get("target") is not None:
                    at(s, p["target"])
        elif kind == LEFT_ALONE and s.get("addend") is not None and s.get("target") is not None:
            at(s, (s["target"] + s["addend"]) & 0xFFFFFFFF)       # an addend of 0 is a known addend: the symbol itself
    return out


def cmd_boundaries(args):
    layout, _ = original_layout(args.manifest, args.splat)
    rows = []
    for path in map(Path, args.lists):
        for where, name, addr, a, b in list_boundaries(path.read_bytes().decode("latin-1"), layout, str(path), args.any):
            rows.append(f"list {where}: {name} = {addr:#x}: one past the end of {a.name}, the start of {b.name}")
    n_list = len(rows)
    if args.census:
        try:
            census = json.loads(Path(args.census).read_text())
            sites = census["sites"]
        except (OSError, json.JSONDecodeError, KeyError, TypeError) as e:
            raise ShiftError(f"--census {args.census}: not a census (`absrefs.py --json`): {type(e).__name__}: {e}") from None
        for where, addr, a, b in census_boundaries(sites, layout, args.any):
            rows.append(f"site {where}: target {addr:#x}: one past the end of {a.name}, the start of {b.name}")
    for row in rows:
        print(row)
    print(f"shift boundaries: {n_list} list symbols, {len(rows) - n_list} census sites on a boundary "
          f"({'whether or not the two inputs move differently' if args.any else 'where the two inputs move differently'})")
    return 0


# --- command line -------------------------------------------------------------------------------------------------

def cmd_ld(args):
    script_path, blob_path = Path(args.script), Path(args.bss_source)
    ld_text, blob_text = script_path.read_text(), blob_path.read_text()
    obj, _ = last_bss_object(ld_text)
    if not obj.endswith(f"/{blob_path.as_posix()}.o"):
        raise ShiftError(f"--bss-source {blob_path}: the link script's last bss object is {obj}, which is not built from it")
    if args.nonmatching and not args.per_object:
        raise ShiftError("--nonmatching needs --per-object (a non-matching build lays main out per input)")
    if args.nonmatching and not (args.from_dir and args.to_dir and args.orig_dir):
        raise ShiftError("--nonmatching needs --from-dir, --to-dir and --orig-dir (the object trees to measure)")
    if args.per_object:
        if not args.splat:
            raise ShiftError("--per-object needs --splat (the yaml that gives each input its original address range)")
        scan = scan_main(ld_text.splitlines())
        objects = original_inputs(args.splat, scan.next_addr - scan.main_addr,
                                  [(pair, o, secs) for _, pair, o, secs in scan.inputs])
        pads = (section_input_pads(scan, parse_pads(args.pads)) if args.pads is not None
                else object_seed_pads(args.seed, input_identities(scan)))
        measure = None
        if args.nonmatching:
            measure = measure_objects([(pair, o, secs) for _, pair, o, secs in scan.inputs], objects, obj,
                                      lambda o: tree_object(o, args.from_dir, args.to_dir),
                                      lambda o: tree_object(o, args.from_dir, args.orig_dir))
        script, trimmed, manifest = shift_script(ld_text, blob_text, pads, args.trim_object, objects, measure)
    else:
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
    if args.nonmatching:
        nm = manifest["nonmatching"]
        names = nm["functional"]
        shown = ", ".join(names[:MAX_FUNCTIONAL_SHOWN]) + (f", ... and {len(names) - MAX_FUNCTIONAL_SHOWN} more"
                                                          if len(names) > MAX_FUNCTIONAL_SHOWN else "")
        changed = sum(1 for r in manifest["inputs"] if "points" in r or "size" in r)
        print(f"shift ld: non-matching: {len(names)} FUNCTIONAL functions compiled as C{': ' + shown if names else ''}; "
              f"{changed} inputs changed; the code moves {manifest['tail_symbol']} by {nm['growth']:+#x} bytes beyond the pads "
              f"({manifest['total_pad']:#x}), {nm['tail_left']:#x} bytes of zero fill left")
    return 0


def read_manifest(path):
    """The manifest `shift.py ld` wrote (JSON). ShiftError when it is not."""
    try:
        return json.loads(Path(path).read_text())
    except json.JSONDecodeError as e:
        raise ShiftError(f"--manifest {path}: not JSON ({e})") from None


def original_layout(manifest_path, splat_yaml):
    """(Layout of the ORIGINAL image, manifest) for the manifest file and the splat yaml that links main: the markers come
    from the yaml, the deltas from the manifest, and the number of inputs per section of splat's script (the manifest)
    must be the yaml's (the backstop of `syms`). ShiftError on anything that does not fit together."""
    manifest = read_manifest(manifest_path)
    if manifest.get("version") != MANIFEST_VERSION:
        raise ShiftError(f"{manifest_path}: not a shift manifest of this tool (version {manifest.get('version')!r}, it reads "
                         f"{MANIFEST_VERSION}): rerun `shift.py ld`")
    if manifest.get("mode", "section") not in MODES:
        raise ShiftError(f"{manifest_path}: mode {manifest.get('mode')!r} is neither of {', '.join(MODES)}")
    try:
        main_size = int(manifest["main_size"])
    except (KeyError, TypeError, ValueError) as e:
        raise ShiftError(f"{manifest_path}: not a shift manifest ({type(e).__name__}: {e})") from None
    inputs = None
    if manifest.get("mode") == "object" and "inputs" not in manifest:
        raise ShiftError(f"{manifest_path}: a per-object manifest without its `inputs`")
    if "inputs" in manifest:
        try:
            scripted = [(r["section"].upper(), r["object"], r["input"]) for r in manifest["inputs"]]
        except (KeyError, TypeError, AttributeError) as e:
            raise ShiftError(f"{manifest_path}: not a shift manifest: its `inputs` ({type(e).__name__}: {e})") from None
        inputs = original_inputs(splat_yaml, main_size, scripted)
    layout = Layout(yaml_markers(splat_yaml, main_size), manifest, source=str(manifest_path), orig_inputs=inputs)
    check_input_counts(manifest, yaml_input_counts(splat_yaml), str(manifest_path))
    return layout, manifest


def cmd_syms(args):
    layout, _ = original_layout(args.manifest, args.splat)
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


def cmd_fixup(args):
    layout, manifest = original_layout(args.manifest, args.splat)
    src, dst = Path(args.in_), Path(args.out)
    if src.resolve() == dst.resolve():
        raise ShiftError(f"--out {dst} is the input: the patched copy must be a new file")
    try:
        census = json.loads(Path(args.census).read_text())
        units = census["abs_symbols"]
        ranges = [(r["section"], r["lo"], r["hi"]) for r in census["main"]["ranges"]]
        sites = census["sites"]
    except (json.JSONDecodeError, KeyError, TypeError) as e:
        raise ShiftError(f"--census {args.census}: not a census (`absrefs.py --json`): {type(e).__name__}: {e}") from None
    if args.unit not in units:
        raise ShiftError(f"--census {args.census}: no unit {args.unit!r} (it has {', '.join(sorted(units))})")
    if ranges != layout.sections:
        raise ShiftError(f"--census {args.census}: its main ranges are not the original layout of {args.splat} and the "
                         f"manifest: the census was taken on another build")
    if args.load_address is not None:
        load = args.load_address
    elif args.unit == "main":
        load = layout.lo
    else:
        raise ShiftError(f"--load-address is needed for unit {args.unit!r} (only main's is the layout's)")
    if args.stats:      # a stale sidecar must not outlive a failed run
        Path(args.stats).unlink(missing_ok=True)
    patched, stats = apply_fixup(src.read_bytes(), [s for s in sites if s.get("unit") == args.unit], layout, load,
                                 ObjectSections(args.root), args.unit)
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes(patched)
    if args.stats:
        Path(args.stats).write_text(json.dumps(stats_sidecar(args.unit, manifest, stats), indent=2) + "\n")
    print(fixup_line(args.unit, stats))
    return 0


SIDECAR_VERSION = 1
MAX_FUNCTIONAL_SHOWN = 12
SIZE_UNIT = "main"      # the EXE whose size a non-matching tree keeps (`check_sizes`)


def stats_sidecar(unit, manifest, stats):
    """The JSON of `fixup --stats`: counts only (never a value of the payload)."""
    return {"version": SIDECAR_VERSION, "unit": unit, "pads": manifest.get("pads"),
            "input_pads": manifest.get("input_pads"), "boundary": stats.get("boundary", 0),
            "patched": {k: stats["patched"].get(k, 0) for k in PATCHED_KINDS}, "refs": stats["refs"],
            "checked": stats["checked"], "left_alone": stats["left_alone"], "bytes_changed": stats["bytes_changed"]}


def read_sidecars(build_dir):
    """({unit: (path, sidecar)}, problems) for every `*.fixup.json` under `build_dir`."""
    found, problems = {}, []
    for path in sorted(Path(build_dir).rglob("*.fixup.json")):
        try:
            data = json.loads(path.read_text())
            unit = data["unit"]
            counts = [data["patched"][k] for k in PATCHED_KINDS] + [data["refs"]]
            if data["version"] != SIDECAR_VERSION or not isinstance(unit, str) \
                    or not all(type(c) is int and c >= 0 for c in counts):
                raise ValueError("fields of the wrong kind or version")
        except (OSError, ValueError, KeyError, TypeError) as e:
            problems.append(f"{path}: not a fixup sidecar ({type(e).__name__}: {e})")
            continue
        if unit in found:
            problems.append(f"unit {unit}: two sidecars ({found[unit][0]} and {path})")
            continue
        found[unit] = (path, data)
    return found, problems


def read_ack(root, version, path=None):
    """The acknowledged counts {(unit, object, category): n}: the committed list, or the file `path`."""
    if path is None:
        return absrefs.load_ack(root, version)[0]
    try:
        return absrefs.parse_ack(yaml.safe_load(Path(path).read_text()), Path(path).name)[0]
    except (yaml.YAMLError, UnicodeDecodeError) as e:
        raise ShiftError(f"--ack {path}: not valid YAML: {' '.join(str(e).split())}") from None


def check_tree(manifest, census, sidecars, acked, notes=None):
    """([problems], summary line) of the count assertion: `sidecars` {unit: (path, data)} against the census dict
    (`absrefs.py --json`) and the acknowledged counts, as the module docstring says. In a non-matching tree
    (`manifest["nonmatching"]`) a category with FEWER sites than the list is no problem (asm replaced by C has fewer
    unrelocated references): it is a line in `notes` (a list, when given); more sites, or a category the list does not have, still fail."""
    problems = []
    nonmatching = manifest.get("nonmatching") is not None
    lower = 0
    sites = [s for s in census["sites"] if s.get("main") and "excluded" not in s]
    units = set(census["abs_symbols"])
    for unit in sorted(units - set(sidecars)):
        problems.append(f"unit {unit}: no fixup sidecar (the fixup did not run for it, or its sidecar was deleted)")
    for unit in sorted(set(sidecars) - units):
        problems.append(f"unit {unit}: {sidecars[unit][0]} is a sidecar of a unit the census does not have")
    for unit, (path, data) in sorted(sidecars.items()):
        if data.get("pads") != manifest.get("pads") or data.get("input_pads") != manifest.get("input_pads"):
            problems.append(f"unit {unit}: {path} was written for other pads than the manifest's: stale sidecar")
    per = collections.defaultdict(collections.Counter)    # unit -> census count per measure
    for s in sites:
        u, k = s["unit"], s["kind"]
        per[u][k] += 1
        if k == "lui":
            per[u]["lui refs"] += absrefs.refs(s)
    totals = collections.Counter()
    for unit in sorted(units & set(sidecars)):
        data = sidecars[unit][1]
        want = {"word": data["patched"]["word"], "jump": data["patched"]["jump"], "lui": data["patched"]["lui"],
                "lui refs": data["refs"]}
        for measure, patched in want.items():
            have = per[unit][measure]
            totals[measure] += patched
            if have != patched:
                what = "partner references" if measure == "lui refs" else "sites"
                problems.append(f"unit {unit}: the census has {have} {measure.split()[0]} {what}, the fixup patched {patched}")
        for kind in sorted(set(per[unit]) - set(PATCHED_KINDS) - {"lui refs", LEFT_ALONE}):
            problems.append(f"unit {unit}: the census has {per[unit][kind]} {kind} site(s), a kind the fixup does not repair")
    counts = absrefs.tally(sites)
    for key in sorted(set(counts) | set(acked)):
        have, listed = counts.get(key, 0), acked.get(key, 0)
        if have < listed and nonmatching:
            lower += 1
            if notes is not None:
                notes.append(f"census {key[0]} {key[1]}: {key[2]} has {have} site(s), acknowledged {listed} (lower: code that was "
                             f"assembly is C in this tree)")
        elif have != listed:
            problems.append(f"census {key[0]} {key[1]}: {key[2]} has {have} site(s), acknowledged {listed} "
                            f"({'higher' if have > listed else 'lower'}: a shifted tree must see exactly the default tree's "
                            f"sites{'; a non-matching tree may see fewer, never more' if nonmatching else ''})")
    pads = manifest.get("pads") or {}
    abs_syms = sum(n for (_, _, cat), n in counts.items() if cat.startswith("abs-sym."))
    objects = len({(u, o) for u, o, _ in counts})
    seed = f"seed {manifest['seed']}, " if manifest.get("seed") is not None else ""
    if nonmatching:
        ip = manifest.get("input_pads") or []
        nm = manifest["nonmatching"]
        shape = (f"non-matching: {len(nm.get('functional', []))} FUNCTIONAL functions compiled as C, tail moved by "
                 f"{manifest.get('tail_symbol_delta', 0):+#x} (pads {sum(ip):#x}, code {nm.get('growth', 0):+#x}, "
                 f"{nm.get('tail_left', 0):#x} bytes of fill left)")
        tail = f"; {sum(d.get('boundary', 0) for _, d in sidecars.values())} fixup targets on a boundary"
    elif manifest.get("mode") == "object":
        ip = manifest.get("input_pads") or []
        shape = (f"per-object pads {sum(1 for p in ip if p)} of {len(ip)} non-zero, total {sum(ip):#x}")
        tail = f"; {sum(d.get('boundary', 0) for _, d in sidecars.values())} fixup targets on an object boundary"
    else:
        shape = f"pads {','.join(f'{pads[sec.lower()]:#x}' for sec in SECTIONS if sec.lower() in pads)}"
        tail = ""
    summary = (f"shift check: {seed}{shape}: "
               f"fixups patched {totals['word']} word, {totals['lui']} lui ({totals['lui refs']} partner references), "
               f"{totals['jump']} jump in {len(sidecars)} payloads, all as the census says; the census's "
               f"{sum(counts.values()):,} sites in {objects} objects ({abs_syms:,} abs-sym, left to the rebased lists) are "
               f"{'at most those of' if nonmatching else 'those of'} the acknowledged list"
               f"{f' ({lower} categories lower)' if lower else ''}{tail}")
    return problems, summary


def check_sizes(tree, root, version):
    """([problems], number of files) of the sizes a non-matching tree must keep (gate D7): every overlay payload
    `DIR/ovl/<id>.bin` the size the inventory (`config/overlays.<version>.yaml`) gives it, and the main EXE the size of the
    original's (the extracted disc's), each problem one line naming the file."""
    problems, n = [], 0
    root = Path(root)
    try:
        inventory = yaml.safe_load((root / f"config/overlays.{version}.yaml").read_text())["units"]
        units = yaml.safe_load((root / f"config/units.{version}.yaml").read_text())["units"]
        disc = yaml.safe_load((root / f"config/disc.{version}.yaml").read_text())
        exe = units[SIZE_UNIT]["exe"]
        want_exe = (root / disc["extract_dir"] / exe).stat().st_size
    except (OSError, yaml.YAMLError, KeyError, TypeError) as e:
        raise ShiftError(f"cannot read the original sizes of the files ({type(e).__name__}: {e})") from None
    for u in inventory:
        path = tree / "ovl" / f"{u['id']}.bin"
        n += 1
        if not path.is_file():
            problems.append(f"overlay payload {u['id']}: {path} is missing")
        elif path.stat().st_size != int(u["size"]):
            problems.append(f"overlay payload {u['id']} is {path.stat().st_size:#x} bytes, the original {int(u['size']):#x} ({path})")
    path = tree / exe
    n += 1
    if not path.is_file():
        problems.append(f"{exe}: {path} is missing")
    elif path.stat().st_size != want_exe:
        problems.append(f"{exe} is {path.stat().st_size:#x} bytes, the original {want_exe:#x} ({path})")
    return problems, n


def cmd_check(args):
    root = Path(args.root)
    tree = Path(args.build_dir)
    tree = tree if tree.is_absolute() else root / tree
    manifest = read_manifest(tree / "main.shift.json")
    census_path = tree / "absrefs.json"
    try:
        census = json.loads(census_path.read_text())
        census["abs_symbols"], census["sites"]
    except (json.JSONDecodeError, KeyError, TypeError) as e:
        raise ShiftError(f"{census_path}: not a census (`absrefs.py --json`): {type(e).__name__}: {e}") from None
    sidecars, problems = read_sidecars(tree)
    notes = []
    more, summary = check_tree(manifest, census, sidecars, read_ack(root, args.version, args.ack), notes)
    problems += more
    if manifest.get("nonmatching") is not None:
        sized, n_files = check_sizes(tree, root, args.version)
        problems += sized
        summary += f"; {n_files} payloads and EXEs keep their original sizes"
    for line in notes[:MAX_ERRORS_SHOWN]:
        print(f"shift check: note: {line}")
    if len(notes) > MAX_ERRORS_SHOWN:
        print(f"shift check: note: ... and {len(notes) - MAX_ERRORS_SHOWN} more")
    if problems:
        shown = problems[:MAX_ERRORS_SHOWN]
        for line in shown:
            print(f"shift check: {line}", file=sys.stderr)
        if len(problems) > len(shown):
            print(f"shift check: ... and {len(problems) - len(shown)} more", file=sys.stderr)
        print(f"shift check: {len(problems)} difference(s) in {args.build_dir}", file=sys.stderr)
        return 1
    print(summary)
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
    ld.add_argument("--per-object", action="store_true",
                    help="a pad before every input statement (per-object mode): --seed derives one per input, --pads puts the "
                         "five section pads before each section's first input; needs --splat")
    ld.add_argument("--splat", help="with --per-object: the splat yaml that links main (config/splat.us.main.yaml)")
    ld.add_argument("--nonmatching", action="store_true",
                    help="a non-matching build (needs --per-object, --splat, --from-dir, --to-dir, --orig-dir): lay the inputs out "
                         "as the objects built with -DNON_MATCHING have them (sizes, symbols), on top of the pads")
    ld.add_argument("--from-dir", help="with --nonmatching: the build directory of splat's script (build/us)")
    ld.add_argument("--to-dir", help="with --nonmatching: this tree (DIR): its objects are the ones built with -DNON_MATCHING")
    ld.add_argument("--orig-dir", help="with --nonmatching: the objects of the same sources built without it (DIR/orig): the original side")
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
    fix = sub.add_parser("fixup", help="patch the census sites (numeric words, lui pairs, j) of one payload of a shifted tree")
    fix.add_argument("--census", required=True, help="the census of the tree: `absrefs.py --build-dir DIR --shift-manifest ... --json`")
    fix.add_argument("--manifest", required=True, help="the manifest `shift.py ld` wrote (DIR/main.shift.json)")
    fix.add_argument("--splat", required=True, help="the splat yaml that links main (config/splat.us.main.yaml): the original layout")
    fix.add_argument("--unit", required=True, help="the census unit this payload is: main, or an overlay id")
    fix.add_argument("--load-address", type=number, help="the address the payload is loaded at (needed for an overlay; main: the "
                                                         "original `.main` address)")
    fix.add_argument("--root", default=".", help="the directory the census's object paths are relative to (default: .)")
    fix.add_argument("--stats", help="also write the counts of what the fixup did here (JSON; `check` reads them)")
    fix.add_argument("--in", dest="in_", required=True, help="the payload as objcopy wrote it")
    fix.add_argument("--out", required=True, help="the patched copy to write (a new file, never the input)")
    place = sub.add_parser("place", help="assert the shifted link placed every input where the manifest predicts")
    place.add_argument("--manifest", required=True, help="the manifest `shift.py ld` wrote (DIR/main.shift.json)")
    place.add_argument("--splat", required=True, help="the splat yaml that links main (config/splat.us.main.yaml)")
    place.add_argument("--map", required=True, help="the tree's own link map (DIR/main.map)")
    place.add_argument("--elf", required=True, help="the tree's own linked image (DIR/main.elf), for the markers, _gp and the tail")
    place.add_argument("--from-dir", required=True, help="the build directory of splat's script (build/us): the objects' paths in the manifest")
    place.add_argument("--to-dir", required=True, help="the shifted tree (DIR): the objects' paths in the map")
    place.add_argument("--out", required=True, help="the stamp to write when every input is where predicted")
    bnd = sub.add_parser("boundaries", help="list the list symbols and census sites that lie on a boundary between two inputs")
    bnd.add_argument("--manifest", required=True, help="the manifest `shift.py ld` wrote (DIR/main.shift.json)")
    bnd.add_argument("--splat", required=True, help="the splat yaml that links main (config/splat.us.main.yaml)")
    bnd.add_argument("--census", help="the census of the tree (`absrefs.py --json`): its sites are listed too")
    bnd.add_argument("--any", action="store_true", help="every boundary between two inputs, whether or not they move differently (any seed)")
    bnd.add_argument("lists", nargs="*", metavar="LIST", help="lists of `name = 0xADDR;` lines (splat's, unrebased)")
    chk = sub.add_parser("check", help="the count assertion of a shifted tree: fixup sidecars = census = acknowledged list")
    chk.add_argument("--build-dir", required=True, help="the shifted tree (DIR of `configure.py --build-dir DIR --shift-...`)")
    chk.add_argument("--version", default="us")
    chk.add_argument("--root", default=".", help="the repository (default: .)")
    chk.add_argument("--ack", help="for tests: this acknowledged list instead of config/shift_acknowledged.<version>.yaml")
    args = ap.parse_args(argv)
    try:
        if args.cmd == "check":
            return cmd_check(args)
        if args.cmd == "ld":
            return cmd_ld(args)
        if args.cmd == "syms":
            return cmd_syms(args)
        if args.cmd == "fixup":
            return cmd_fixup(args)
        if args.cmd == "place":
            return cmd_place(args)
        if args.cmd == "boundaries":
            return cmd_boundaries(args)
    except (ShiftError, OSError, absrefs.AbsrefsError) as e:
        print(f"shift {args.cmd}: {e}", file=sys.stderr)
        return 1
    return 2


if __name__ == "__main__":
    sys.exit(main())

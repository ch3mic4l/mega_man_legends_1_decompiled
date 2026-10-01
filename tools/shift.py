#!/usr/bin/env python3
"""Shifted builds of main (M5; docs/shift.md): subcommands, one per step of the mechanism.

  shift.py ld --script build/us/main.ld --bss-source asm/us/main/data/88958.bss.s --out DIR/main.shift.ld
              --trim-source DIR/main/shift/88958.bss.trim.s --trim-object build/us/main/shift/88958.bss.trim.s.o
              (--pads RO,TEXT,DATA,SDATA,BSS | --seed N) [--manifest DIR/main.shift.json]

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
thing in the last bss object, or does not end at the next section's address is an error naming what was expected.

Pads are multiples of 0x10, at least 0, and their sum must not exceed the fill (0x13178 bytes for the US build): a bigger
total is refused before anything is written. `--pads` gives them explicitly (hex or decimal); `--seed N` derives them:

    pad(section) = 0x10 * (int.from_bytes(sha256(f"mml-shift-v1:{N}:{SECTION}".encode()).digest()[:4], "big") % 0x81)

for SECTION in RODATA TEXT DATA SDATA BSS, so each is 0..0x800 in steps of 0x10 (at most 0xA000 in all), the same for the
same seed on every machine. A manifest (JSON, `--manifest`, default: `--out` with `.json` instead of `.ld`) records seed,
pads, the sections' cumulative moves, the tail symbol, address and size, and `.main`'s size, for the later steps.

Only main moves, and only its own link: the overlays of a shifted tree still link against its `main.symbols.ld`, whose
absolute-address lists are not rebased yet (`shift.py syms`, later), so with non-zero pads the overlays and the disc of
that tree are not expected to work. Zero pads give a link byte-identical to the normal one.
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

SECTIONS = ("RODATA", "TEXT", "DATA", "SDATA", "BSS")
PAD_STEP = 0x10
SEED_STEPS = 0x81  # 0..0x80 steps of PAD_STEP: pads of 0..0x800
SEED_TAG = "mml-shift-v1"
MANIFEST_VERSION = 1

OBJ_RE = re.compile(r"^(?P<indent>\s*)(?P<obj>\S+\.o)\((?P<sec>[^)]*)\);\s*$")
GP_RE = re.compile(r"^\s*_gp\s*=\s*0[xX][0-9A-Fa-f]+\s*;\s*$")
MARKER_RE = re.compile(r"^(?P<indent>\s*)main_(?P<sec>[A-Z]+)_START\s*=\s*\.\s*;\s*$")
BSS_END_RE = re.compile(r"^\s*main_BSS_END\s*=\s*\.\s*;\s*$")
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


def find_once(lines, lo, hi, pattern, what):
    """The only index in lines[lo:hi] whose line matches `pattern` (a compiled regex); ShiftError otherwise."""
    hits = [i for i in range(lo, hi) if pattern.match(lines[i])]
    if len(hits) != 1:
        raise ShiftError(f"expected exactly one {what} in the link script's `.main` section, found {len(hits)}")
    return hits[0]


def last_bss_object(ld_text):
    """(object path, line index) of the last statement of `.main`'s bss: the `<obj>(.bss);` line directly before
    `main_BSS_END = .;`. ShiftError when `.main` has no such shape."""
    lines = ld_text.splitlines()
    lo, hi, _, _ = main_block(lines)
    end = find_once(lines, lo, hi, BSS_END_RE, "`main_BSS_END = .;`")
    i = end - 1
    while i >= lo and not lines[i].strip():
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
    lo, hi, main_addr, next_addr = main_block(lines)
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
    markers = {}
    for sec in SECTIONS:
        pat = re.compile(rf"^(?P<indent>\s*)main_{sec}_START\s*=\s*\.\s*;\s*$")
        markers[sec] = find_once(lines, lo, hi, pat, f"`main_{sec}_START = .;`")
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
    }
    return script, trimmed, manifest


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
    args = ap.parse_args(argv)
    try:
        if args.cmd == "ld":
            return cmd_ld(args)
    except (ShiftError, OSError) as e:
        print(f"shift {args.cmd}: {e}", file=sys.stderr)
        return 1
    return 2


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""Load and match lab313ru/psx_psyq_signatures data (docs/PLAN.md 1.4 item 2).

## Signature format (as published, inspected directly -- not assumed)

`bin/psyq-sigs/<version>/<LIBFILE>.json` (`<version>` a squashed SDK version, e.g. `400` = 4.0.0,
`3610` = 3.6.10 -- see `version_label`) holds a JSON list of entries, one per linked object module,
shaped like this **fictional, hand-made example** (no byte in it comes from any real signature file
or game binary -- see `docs/legal.md`):

    {"name": "SOMEOBJ.OBJ", "sig": "11 22 33 44 ?? ?? 77 88", "labels": [
        {"name": "SomeExportedFunc", "offset": 0}, {"name": "loc_4", "offset": 4}, ...]}

`sig` is the module's whole `.text`, one space-separated hex byte per token, `??` where the original
disassembler (`bin/psyq-sigs/generator/`, MipsDis) could not statically resolve a byte because it is
relocated (call targets, absolute addresses, `%hi`/`%lo` immediates). `labels` marks every offset
MipsDis put a label at: real, exported module symbols (`SomeExportedFunc`) as well as its own
auto-generated internal jump-target/literal labels, which -- confirmed against `generator/psyq_sig.py`
and measured over every non-BSS-only entry in several version directories -- are named `loc_<hex>` or
`text_<hex>` where `<hex>` is exactly that label's own offset in hex, including offset 0 (see
`_is_generated_label`); no other prefix occurs. A `{"name": ..., "xbss": N}` entry (no `sig`/`labels`)
is a BSS-only object (common data, no code) and is skipped here -- this tool only matches `.text`.

## Matching

Each module's pattern is masked-matched by anchoring on its *longest run of concrete
(non-wildcard) bytes* (`_longest_concrete_run`) -- not simply its first bytes, since about 11% of
real entries (measured over the "400" version directory) start with a wildcard inside their first 4
bytes (e.g. an opening `lui`/`j` with an immediate relocation). An index keyed by
`(anchor_length, anchor_bytes)` lets `scan` check every haystack offset in roughly O(1) amortized
lookups instead of comparing every pattern at every offset; a hit is only accepted after verifying
every concrete "run" in the pattern against the haystack, not just the anchor.

Nothing here holds Sony SDK files, leaked material or game bytes (docs/legal.md): signature JSON
lives in `bin/psyq-sigs/` (gitignored, sha256-pinned via `tools/tools.lock`/`tools/fetch.py`), and
this module only ever returns addresses, names, sizes and version labels.
"""
import dataclasses
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SIGS_DIR = ROOT / "bin" / "psyq-sigs"

GENERATED_LABEL_PREFIXES = ("loc", "text")
ANCHOR_MAX = 8


def version_label(dirname: str) -> str:
    """`260` -> `2.6.0`, `3610` -> `3.6.10`: major/minor are always one digit, the patch is
    whatever digits remain (one or two, observed across every directory in the pinned snapshot)."""
    if not dirname.isdigit() or len(dirname) < 3:
        raise ValueError(f"not a squashed version directory name: {dirname!r}")
    major, minor, patch = dirname[0], dirname[1], dirname[2:]
    return f"{major}.{minor}.{patch}"


def _is_generated_label(name: str, offset: int) -> bool:
    """True for MipsDis's own auto-generated internal labels (`loc_50`, `text_84`, ..., including
    `loc_0`/`text_0` at a module's very first byte -- an object's start is not itself evidence of an
    exported function), whose hex suffix always equals their own offset -- see the module docstring.
    Real exported symbols that happen to look similarly shaped (e.g. `GsU_00000000`) never use the
    `loc`/`text` prefixes this game's signature snapshot reserves for auto-generated labels, so they
    are never caught by this filter regardless of their offset."""
    for prefix in GENERATED_LABEL_PREFIXES:
        if name.startswith(prefix + "_"):
            hexpart = name[len(prefix) + 1 :]
            try:
                if int(hexpart, 16) == offset:
                    return True
            except ValueError:
                pass
    return False


def parse_sig_string(sig: str) -> tuple:
    """A `sig` string -> (pattern bytes, mask bytes; mask[i]=1 means pattern[i] must match)."""
    toks = sig.split()
    pattern = bytearray(len(toks))
    mask = bytearray(len(toks))
    for i, t in enumerate(toks):
        if t != "??":
            pattern[i] = int(t, 16)
            mask[i] = 1
    return bytes(pattern), bytes(mask)


def _concrete_runs(pattern: bytes, mask: bytes) -> list:
    """[(offset, bytes), ...] for every maximal run of consecutive mask=1 bytes."""
    runs = []
    start = None
    for i, m in enumerate(mask):
        if m:
            if start is None:
                start = i
        elif start is not None:
            runs.append((start, pattern[start:i]))
            start = None
    if start is not None:
        runs.append((start, pattern[start:]))
    return runs


def _longest_concrete_run(runs: list) -> tuple:
    """(offset, bytes) of the longest run, capped to ANCHOR_MAX bytes (a longer anchor buys no
    extra selectivity worth the wider index) -- (0, b"") if there are no concrete bytes at all."""
    if not runs:
        return 0, b""
    offset, run = max(runs, key=lambda r: len(r[1]))
    return offset, run[:ANCHOR_MAX]


@dataclasses.dataclass
class Label:
    name: str
    offset: int
    size: int  # bytes up to the next real label, or to the end of the module


@dataclasses.dataclass
class SigEntry:
    version: str  # squashed directory name, e.g. "400"
    library: str  # signature filename stem, e.g. "LIBETC.LIB" or "CARD.OBJ"
    module: str  # the module's own name from the JSON, e.g. "PAD.OBJ"
    pattern: bytes
    runs: list  # concrete (offset, bytes) runs, for fast verification
    length: int
    labels: list  # real (non-generated) Labels only, sorted by offset
    anchor_offset: int
    anchor: bytes


def _build_labels(raw_labels: list, length: int) -> list:
    reals = sorted(
        ((l["name"], l["offset"]) for l in raw_labels if not _is_generated_label(l["name"], l["offset"])),
        key=lambda t: t[1],
    )
    out = []
    for i, (name, offset) in enumerate(reals):
        end = reals[i + 1][1] if i + 1 < len(reals) else length
        out.append(Label(name=name, offset=offset, size=end - offset))
    return out


def load_entries(sigs_dir: Path = SIGS_DIR, versions=None, libraries=None) -> list:
    """Load every module signature under `sigs_dir` into a flat list of SigEntry. `versions`/
    `libraries`, if given, restrict to those squashed-version directory names / library filename
    stems (e.g. `{"400"}`, `{"LIBETC.LIB"}`) -- default: everything in the pinned snapshot."""
    import json

    if not sigs_dir.is_dir():
        raise SystemExit(f"psyq_sigs: {sigs_dir} not found (run `make tools-census`)")

    entries = []
    version_dirs = sorted(
        d for d in sigs_dir.iterdir() if d.is_dir() and d.name.isdigit() and (versions is None or d.name in versions)
    )
    for vdir in version_dirs:
        for path in sorted(vdir.glob("*.json")):
            library = path.name[: -len(".json")]
            if libraries is not None and library not in libraries:
                continue
            data = json.loads(path.read_text())
            for obj in data:
                sig = obj.get("sig")
                if not sig:
                    continue  # a BSS-only ("xbss") entry, no code to match
                pattern, mask = parse_sig_string(sig)
                if not pattern:
                    continue
                runs = _concrete_runs(pattern, mask)
                anchor_offset, anchor = _longest_concrete_run(runs)
                if not anchor:
                    continue  # fully-wildcarded module: nothing usable to anchor or verify on
                labels = _build_labels(obj.get("labels", []), len(pattern))
                entries.append(SigEntry(
                    version=vdir.name, library=library, module=obj["name"], pattern=pattern,
                    runs=runs, length=len(pattern), labels=labels, anchor_offset=anchor_offset, anchor=anchor,
                ))
    return entries


@dataclasses.dataclass
class AnchorIndex:
    by_length: dict  # anchor length -> {anchor bytes: [entry indices]}
    entries: list


def build_index(entries: list) -> AnchorIndex:
    by_length = {}
    for i, e in enumerate(entries):
        by_length.setdefault(len(e.anchor), {}).setdefault(e.anchor, []).append(i)
    return AnchorIndex(by_length=by_length, entries=entries)


def _verify(haystack: bytes, start: int, entry: SigEntry) -> bool:
    if start < 0 or start + entry.length > len(haystack):
        return False
    for off, run in entry.runs:
        if haystack[start + off : start + off + len(run)] != run:
            return False
    return True


@dataclasses.dataclass
class Match:
    start: int  # offset into the haystack
    entry: SigEntry


def scan(haystack: bytes, index: AnchorIndex) -> list:
    """Every (start, entry) where `entry`'s full pattern verifies against `haystack` at `start`.
    May return more than one Match at the same `start` (the same code linked from different SDK
    versions, or two genuinely different modules); callers resolve that -- see psyq_detect.py."""
    hits = []
    n = len(haystack)
    for length, table in index.by_length.items():
        if length > n:
            continue
        for offset in range(n - length + 1):
            candidates = table.get(haystack[offset : offset + length])
            if not candidates:
                continue
            for ci in candidates:
                entry = index.entries[ci]
                start = offset - entry.anchor_offset
                if _verify(haystack, start, entry):
                    hits.append(Match(start=start, entry=entry))
    return hits

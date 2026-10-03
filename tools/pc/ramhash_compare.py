#!/usr/bin/env python3
"""Compare two boot-rung RAM page-hash files (docs/pc-port.md, "Boot-rung RAM comparison"; M7 study task 2).

    .venv/bin/python tools/pc/ramhash_compare.py REDUX.json PC.json [--excluded config/pc_ram_excluded.yaml] [--common]

Both files have the schema `tools/pc/redux_ramhash.py` writes (`build_json`): per checkpoint n / kind / frame / state / window / stage /
512 page hashes of the 2 MiB (4 KiB pages, FNV-1a over 32-bit words). REDUX.json is `build/pc/ramhash/redux.json`; PC.json is what the PC
binary's checkpoint hook will write (`pc_game --ramhash`, M7 task 8; side "pc"). Until then the tests feed synthetic files.

Before any hash is compared, pages are excluded: (1) the address ranges of `config/pc_ram_excluded.yaml` (each with a reason and the
class of the study's H.2 list it belongs to), and (2) by a rule in code, the window rule (H.2 item 4): the stage overlay window
`STAGE_WINDOW` is not compared while neither side has a chunk in it, i.e. at a checkpoint whose window word (0x80100000) is in
`LOADED_WINDOW_WORDS` on neither side; there Redux still holds LOGO.EXE's stale bytes and the PC holds zero, so the two words may
differ too (residue versus zero). As soon as either side's word is a loaded chunk's id, both must hold that same id, and then **every**
window page is compared: the pages the chunk does not cover keep Redux's LOGO leftovers and show as differences until the PC side
reproduces them or the 64-byte/known-range step excludes them on independent evidence (never on "Redux's hash did not change", which
a chunk that restores the same bytes defeats).

Per checkpoint (matched by n; its kind and stage must agree, and so must the window word unless both sides are unloaded: they say the
two sides are at the same moment; the frame is not compared: the PC's is the virtual clock's) one line:
    checkpoint 3 cd_finish: MATCH (505 pages compared, 7 excluded: kernel 16, ...)
    checkpoint 3 cd_finish: DIFF 0x8009A000-0x8009AFFF, 0x800B5000-0x800B5FFF (2 pages) ...
TODO(line narrowing): a differing page is later narrowed to its differing 64-byte lines (the PC dumps the lines of a differing page
under build/, Redux runs again in a "dump lines of page P" mode); until then the finest unit reported is the page.
Last line `ramhash-compare: N checkpoints, M match, K differ`. Only addresses, counts and hashes are printed.

Each file must start at checkpoint 0 (kind `main`) and continue with contiguous `cd_finish` checkpoints 1, 2, ...; anything else is a
setup error.

`--common` compares only the checkpoint numbers both files reached (a PC run that stopped early at a closure stub is not a difference
at the checkpoints it never took): the first file is cut to the second's last number, or the other way round, and the last line then
says `ramhash-compare: N checkpoints, M match, K differ (common 0..C; first file has A, second B)`. A file that reached no checkpoint
at all is still a setup error. Without it a checkpoint in one file only is a difference ("missing in the second file").

Exit status: 0 every checkpoint matches, 1 a difference, 2 setup error (an unreadable or malformed file or exclusion list: one
`ramhash-compare: setup error: ...` line).
"""
import argparse
import json
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import redux_ramhash as rr  # noqa: E402

EXCLUDED_FILE = ROOT / "config" / "pc_ram_excluded.yaml"

RAM_BASE, PAGE_SIZE, PAGES = rr.RAM_BASE, rr.PAGE_SIZE, rr.PAGES
# H.2's classes. `window-leftover` is the rule in code (never a range in the file); the others are the file's `class` values.
CLASSES = ("kernel", "stack", "pointer-extern", "sound-staging", "host-value")
RULE_CLASS = "window-leftover"
# The window rule's data. The stage overlay window starts at 0x80100000 (the word the checkpoints record) and the primitive buffers
# begin at 0x801B8000 (docs/pc-port.md, "Game ordering tables and primitive buffers"): the span below is what a stage chunk loads
# into. The two chunk ids the boot smoke knows (redux/boot_smoke.lua TITLE_WORD, STAGE_WORD); extend as more stages are compared.
STAGE_WINDOW = (0x80100000, 0x801B8000)
LOADED_WINDOW_WORDS = frozenset({0x14, 0x13})


class SetupError(Exception):
    pass


def page_of(addr):
    return (addr - RAM_BASE) // PAGE_SIZE


# --- the exclusion list -------------------------------------------------------------------------------------------------

def load_excluded(path):
    """[(first page, last page, class, reason)] from the YAML list. Malformed anything is a SetupError naming the entry."""
    try:
        doc = yaml.safe_load(Path(path).read_text())
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"{path}: {e}") from e
    if not isinstance(doc, dict) or set(doc) != {"version", "ranges"}:
        raise SetupError(f"{path}: expected a mapping with exactly `version` and `ranges`")
    if doc["version"] != 1:
        raise SetupError(f"{path}: version {doc['version']!r} is not 1")
    ranges = doc["ranges"]
    if not isinstance(ranges, list):
        raise SetupError(f"{path}: `ranges` is not a list")
    out = []
    for i, e in enumerate(ranges, 1):
        where = f"{path}: ranges[{i}]"
        if not isinstance(e, dict) or set(e) != {"lo", "hi", "class", "reason"}:
            raise SetupError(f"{where}: expected exactly the keys lo, hi, class, reason")
        lo, hi, cls, reason = e["lo"], e["hi"], e["class"], e["reason"]
        for what, v in (("lo", lo), ("hi", hi)):
            if not isinstance(v, int) or isinstance(v, bool):
                raise SetupError(f"{where}: `{what}` is not an integer")
        if not RAM_BASE <= lo <= hi < RAM_BASE + rr.RAM_SIZE:
            raise SetupError(f"{where}: 0x{lo:08X}-0x{hi:08X} is not inside the 2 MiB of RAM, lo <= hi")
        if lo % PAGE_SIZE or (hi + 1) % PAGE_SIZE:
            raise SetupError(f"{where}: 0x{lo:08X}-0x{hi:08X} is not page-aligned (lo a multiple of 0x1000, hi the last byte of a page); "
                             f"finer ranges come with the line-narrowing step")
        if cls not in CLASSES:
            raise SetupError(f"{where}: class {cls!r} is not one of {', '.join(CLASSES)}")
        if not isinstance(reason, str) or not reason.strip() or "\n" in reason.strip():
            raise SetupError(f"{where}: `reason` must be a non-empty one-line string")
        out.append((page_of(lo), page_of(hi), cls, reason.strip()))
    spans = sorted(out)
    for a, b in zip(spans, spans[1:]):
        if b[0] <= a[1]:
            raise SetupError(f"{path}: two ranges overlap around 0x{RAM_BASE + b[0] * PAGE_SIZE:08X} ({a[2]} and {b[2]})")
    return out


def excluded_pages(ranges):
    """{page index: class} for the file's ranges."""
    out = {}
    for first, last, cls, _ in ranges:
        for p in range(first, last + 1):
            out[p] = cls
    return out


def window_loaded(word):
    return word in LOADED_WINDOW_WORDS


def window_pages(window_word_a, window_word_b):
    """{page index: RULE_CLASS} the window rule excludes at a checkpoint with these two window words: the whole stage window while
    neither side has a chunk in it. Once either has, the window is compared in full (the caller requires the same loaded id)."""
    if window_loaded(window_word_a) or window_loaded(window_word_b):
        return {}
    return {p: RULE_CLASS for p in range(page_of(STAGE_WINDOW[0]), page_of(STAGE_WINDOW[1]))}


# --- the input files ----------------------------------------------------------------------------------------------------

def load_hashes(path):
    """The parsed JSON of a hash file, validated: {checkpoints: {n: {...}}, side}. A SetupError names the problem."""
    try:
        doc = json.loads(Path(path).read_text())
    except (OSError, ValueError) as e:
        raise SetupError(f"{path}: {e}") from e
    where = str(path)
    if not isinstance(doc, dict) or doc.get("schema") != rr.SCHEMA:
        raise SetupError(f"{where}: not a ramhash file of schema {rr.SCHEMA}")
    h = doc.get("hash")
    if not isinstance(h, dict) or h.get("definition") != rr.HASH_DEFINITION or h.get("pages") != PAGES or h.get("page_size") != PAGE_SIZE:
        raise SetupError(f"{where}: its hash definition is not this tool's ({rr.HASH_DEFINITION})")
    cps = doc.get("checkpoints")
    if not isinstance(cps, list) or not cps:
        raise SetupError(f"{where}: no checkpoints")
    out = {}
    for i, c in enumerate(cps):
        cw = f"{where}: checkpoints[{i}]"
        if not isinstance(c, dict) or not {"n", "kind", "window", "pages"} <= set(c):
            raise SetupError(f"{cw}: missing n/kind/window/pages")
        if not isinstance(c["n"], int) or isinstance(c["n"], bool) or c["n"] in out:
            raise SetupError(f"{cw}: n is not a new integer")
        if c["kind"] not in ("main", "cd_finish"):
            raise SetupError(f"{cw}: kind {c['kind']!r}")
        try:
            window = int(c["window"], 16) if isinstance(c["window"], str) else None
        except ValueError:
            window = None
        if window is None:
            raise SetupError(f"{cw}: window is not a hex string")
        pages = c["pages"]
        if (not isinstance(pages, list) or len(pages) != PAGES
                or not all(isinstance(x, str) and len(x) == 8 and all(ch in "0123456789abcdef" for ch in x) for x in pages)):
            raise SetupError(f"{cw}: pages must be {PAGES} strings of 8 lowercase hex digits")
        out[c["n"]] = {"n": c["n"], "kind": c["kind"], "window": window, "stage": c.get("stage"), "pages": pages}
    if sorted(out) != list(range(len(out))):
        raise SetupError(f"{where}: checkpoint numbers must be 0, 1, 2, ... without a gap (a truncated or misnumbered file), "
                         f"got {sorted(out)}")
    if out[0]["kind"] != "main" or any(c["kind"] != "cd_finish" for n, c in out.items() if n):
        raise SetupError(f"{where}: checkpoint 0 must be kind main and every later one kind cd_finish")
    return {"side": doc.get("side"), "checkpoints": out}


# --- the comparison -----------------------------------------------------------------------------------------------------

def compare(a, b, ranges):
    """[(n, kind, ok, text)] for every checkpoint number in either file, in order. `a`/`b` come from `load_hashes`."""
    fixed = excluded_pages(ranges)
    results = []
    for n in sorted(set(a["checkpoints"]) | set(b["checkpoints"])):
        x, y = a["checkpoints"].get(n), b["checkpoints"].get(n)
        if x is None or y is None:
            kind = (x or y)["kind"]
            results.append((n, kind, False, f"missing in the {'first' if x is None else 'second'} file"))
            continue
        problems = []
        if x["kind"] != y["kind"]:
            problems.append(f"kind {x['kind']} vs {y['kind']}")
        if (window_loaded(x["window"]) or window_loaded(y["window"])) and x["window"] != y["window"]:
            problems.append(f"window word 0x{x['window']:08x} vs 0x{y['window']:08x}")
        if x["stage"] != y["stage"]:
            problems.append(f"Game_stage {x['stage']} vs {y['stage']}")
        if problems:
            results.append((n, x["kind"], False, "DIFF the two sides are not at the same moment: " + "; ".join(problems)))
            continue
        skip = dict(window_pages(x["window"], y["window"]))
        skip.update(fixed)                         # a page in both keeps the file's class
        diff = [p for p in range(PAGES) if p not in skip and x["pages"][p] != y["pages"][p]]
        counts = {}
        for cls in skip.values():
            counts[cls] = counts.get(cls, 0) + 1
        excl = ", ".join(f"{c} {k}" for c, k in sorted(counts.items())) or "none"
        compared = PAGES - len(skip)
        if diff:
            results.append((n, x["kind"], False,
                            f"DIFF {rr.page_ranges(diff)} ({len(diff)} page{'s' if len(diff) != 1 else ''} of {compared} compared; "
                            f"excluded: {excl})"))
        else:
            results.append((n, x["kind"], True, f"MATCH ({compared} pages compared, {len(skip)} excluded: {excl})"))
    return results


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("redux", help="build/pc/ramhash/redux.json")
    ap.add_argument("pc", help="the PC side's file (same schema)")
    ap.add_argument("--excluded", default=str(EXCLUDED_FILE), help="config/pc_ram_excluded.yaml")
    ap.add_argument("--common", action="store_true", help="compare only the checkpoint numbers both files reached")
    args = ap.parse_args(argv)
    try:
        ranges = load_excluded(args.excluded)
        a, b = load_hashes(args.redux), load_hashes(args.pc)
    except SetupError as e:
        print(f"ramhash-compare: setup error: {e}", file=sys.stderr)
        return 2
    have = (len(a["checkpoints"]), len(b["checkpoints"]))
    if args.common:
        last = min(have) - 1
        a = {**a, "checkpoints": {n: c for n, c in a["checkpoints"].items() if n <= last}}
        b = {**b, "checkpoints": {n: c for n, c in b["checkpoints"].items() if n <= last}}
    results = compare(a, b, ranges)
    for n, kind, ok, text in results:
        print(f"checkpoint {n} {kind}: {text}")
    match = sum(1 for r in results if r[2])
    tail = f" (common 0..{min(have) - 1}; first file has {have[0]}, second {have[1]})" if args.common else ""
    print(f"ramhash-compare: {len(results)} checkpoints, {match} match, {len(results) - match} differ{tail}")
    return 0 if match == len(results) else 1


if __name__ == "__main__":
    sys.exit(main())

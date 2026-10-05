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
Line narrowing (`--lines-redux FILE --lines-pc FILE`, the line files `redux_ramhash.py` and `pc_game --ramlines` write: the same hash over
every 64-byte line of the 2 MiB at every checkpoint): under each DIFF line, the differing pages are narrowed to their differing lines,
joined into ranges (`0x80098700-0x8009873F (1 line)`), and each range names the symbols of `--elf` (default build/us/main.elf; sized
symbols only, `name+0xOFF`, with the loaded overlay's from `--ovl-dir` (default build/us/ovl): st01 for window word 0x14, st00 for 0x13,
support above its base) that it overlaps. Names, addresses and counts only; the page decision stays the page hash's (a page whose hash
differs but whose lines all match is reported as inconsistent: the two files do not belong together). The terminal gets at most
`--max-ranges` ranges per checkpoint (default 24); `--report FILE` (under build/) gets all of them. Without the two line files the output
is as before.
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


def load_lines(path):
    """{n: [512 strings of 512 hex digits]} of a line file, validated; a SetupError names the problem."""
    try:
        doc = json.loads(Path(path).read_text())
    except (OSError, ValueError) as e:
        raise SetupError(f"{path}: {e}") from e
    where = str(path)
    if not isinstance(doc, dict) or doc.get("schema") != rr.SCHEMA or doc.get("kind") != "lines":
        raise SetupError(f"{where}: not a ramhash lines file of schema {rr.SCHEMA}")
    h = doc.get("hash")
    if (not isinstance(h, dict) or h.get("definition") != rr.LINES_DEFINITION or h.get("pages") != PAGES
            or h.get("line_size") != rr.LINE_SIZE or h.get("lines_per_page") != rr.LINES_PER_PAGE):
        raise SetupError(f"{where}: its hash definition is not this tool's ({rr.LINES_DEFINITION})")
    cps = doc.get("checkpoints")
    if not isinstance(cps, list) or not cps:
        raise SetupError(f"{where}: no checkpoints")
    out = {}
    for i, c in enumerate(cps):
        cw = f"{where}: checkpoints[{i}]"
        if not isinstance(c, dict) or not isinstance(c.get("n"), int) or isinstance(c.get("n"), bool) or c["n"] in out:
            raise SetupError(f"{cw}: n is not a new integer")
        pg = c.get("pages")
        if (not isinstance(pg, list) or len(pg) != PAGES
                or not all(isinstance(x, str) and len(x) == 8 * rr.LINES_PER_PAGE and all(ch in "0123456789abcdef" for ch in x) for x in pg)):
            raise SetupError(f"{cw}: pages must be {PAGES} strings of {rr.LINES_PER_PAGE} x 8 lowercase hex digits")
        out[c["n"]] = pg
    if sorted(out) != list(range(len(out))):
        raise SetupError(f"{where}: checkpoint numbers must be 0, 1, 2, ... without a gap, got {sorted(out)}")
    return out


def check_line_coverage(hashes, lines, what):
    """A line file must hold exactly the checkpoints of the page file it goes with: a missing one would leave a DIFF without its
    lines (or a MATCH nobody checked), an extra one means the files come from different runs. A SetupError names the difference."""
    have, want = set(lines), set(hashes["checkpoints"])
    if have != want:
        missing, extra = sorted(want - have), sorted(have - want)
        detail = "; ".join(x for x in (f"no line hashes for checkpoint(s) {missing}" if missing else "",
                                       f"line hashes for checkpoint(s) {extra} the page file does not have" if extra else "") if x)
        raise SetupError(f"{what}: its line file does not cover the page file's checkpoints: {detail} "
                         f"(the two files are not from the same run)")


def differing_lines(x_page, y_page):
    """The line indexes (0..63) of one page whose hashes differ, from the two 512-digit strings."""
    step = 8
    return [i for i in range(rr.LINES_PER_PAGE) if x_page[i * step:(i + 1) * step] != y_page[i * step:(i + 1) * step]]


def line_ranges(lines):
    """[(first address, last address, line count)] for sorted global line numbers ((page * 64 + line); adjacent lines joined)."""
    runs = []
    for g in lines:
        if runs and g == runs[-1][1] + 1:
            runs[-1][1] = g
        else:
            runs.append([g, g])
    return [(RAM_BASE + lo * rr.LINE_SIZE, RAM_BASE + (hi + 1) * rr.LINE_SIZE - 1, hi - lo + 1) for lo, hi in runs]


WINDOW_OVERLAY = {0x14: "st01", 0x13: "st00"}


class Symbols:
    """Sized symbols of main's ELF and of the overlays' (names and addresses only): `names(lo, hi, window)` is the symbols a byte range
    overlaps: `name` when the symbol starts inside the range, `name+0xOFF` (the range's first byte lies OFF into it) when it starts before it."""

    def __init__(self, elf, ovl_dir):
        import smoke
        self.main = self._load(smoke, elf)
        self.ovl = {}
        for name in ("st01", "st00", "support"):
            path = Path(ovl_dir) / f"{name}.elf"
            if path.is_file():
                self.ovl[name] = self._load(smoke, path)

    @staticmethod
    def _load(smoke, elf):
        seen, out = set(), []
        for name, addr, size, _ in smoke.elf_symbols(elf):
            if size > 0 and RAM_BASE <= addr < RAM_BASE + rr.RAM_SIZE and not name.endswith(".NON_MATCHING") and (name, addr) not in seen:
                seen.add((name, addr))
                out.append((addr, addr + size, name))
        out.sort()
        return out

    def names(self, lo, hi, window):
        tables = [self.main]
        if WINDOW_OVERLAY.get(window) in self.ovl:
            tables.append(self.ovl[WINDOW_OVERLAY[window]])
        if "support" in self.ovl:
            tables.append(self.ovl["support"])
        hits = []
        for t in tables:
            for a, b, name in t:
                if a > hi:
                    break
                if b > lo:
                    hits.append((a, name))
        hits.sort()
        # a symbol that starts inside the range is its name (the D_ names carry their address); one that starts before it, name+0xOFF
        return [name if a >= lo else f"{name}+0x{lo - a:X}" for a, name in hits]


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
    redux = doc.get("redux")
    return {"side": doc.get("side"), "checkpoints": out, "bios": redux.get("bios") if isinstance(redux, dict) else None}


def recorded_bios(h):
    """`BIOS <identity>` for a Redux hash file of `load_hashes`, or why there is none (a file from before the field existed, or a Redux
    that printed no start-up line)."""
    b = h.get("bios")
    if b is None:
        return "BIOS unknown (not recorded in the file)"
    return f"BIOS {b}" if isinstance(b, str) and b != "?" else "BIOS unknown (Redux printed no start-up line)"


# --- the comparison -----------------------------------------------------------------------------------------------------

def compare(a, b, ranges, narrow=None):
    """[(n, kind, ok, text)] for every checkpoint number in either file, in order. `a`/`b` come from `load_hashes`. `narrow`, when
    given, is called as narrow(n, window word, differing pages) and returns the text lines to put under a DIFF."""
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
            text = (f"DIFF {rr.page_ranges(diff)} ({len(diff)} page{'s' if len(diff) != 1 else ''} of {compared} compared; "
                    f"excluded: {excl})")
            if narrow is not None:
                text += "".join("\n" + t for t in narrow(n, x["window"], diff))
            results.append((n, x["kind"], False, text))
        else:
            results.append((n, x["kind"], True, f"MATCH ({compared} pages compared, {len(skip)} excluded: {excl})"))
    return results


def make_narrower(lines_a, lines_b, symbols, max_ranges, full=None):
    """The `narrow` callback of `compare` for two line files ({n: pages}) and a Symbols (or None). `full`, a list, receives the
    unabridged lines of every checkpoint (for --report)."""
    def narrow(n, window, pages):
        la, lb = lines_a.get(n), lines_b.get(n)
        if la is None or lb is None:
            return [f"  (no line hashes for checkpoint {n} in the {'first' if la is None else 'second'} line file)"]
        glines, inconsistent = [], []
        for p in pages:
            d = differing_lines(la[p], lb[p])
            if d:
                glines.extend(p * rr.LINES_PER_PAGE + i for i in d)
            else:
                inconsistent.append(p)
        runs = line_ranges(glines)
        out = [f"  {len(glines)} differing line{'s' if len(glines) != 1 else ''} in {len(runs)} range{'s' if len(runs) != 1 else ''} "
               f"of {len(pages)} differing page{'s' if len(pages) != 1 else ''}"]
        if inconsistent:
            out.append(f"  INCONSISTENT: the page hashes of {rr.page_ranges(inconsistent)} differ but every line hash matches "
                       f"(the line files do not belong to the page files)")
        rows, full_rows = [], []
        for lo, hi, count in runs:
            names = symbols.names(lo, hi, window) if symbols is not None else []
            head = f"  0x{lo:08X}-0x{hi:08X} ({count} line{'s' if count != 1 else ''})"
            shown = ", ".join(names[:3]) + (f", ... ({len(names)} symbols)" if len(names) > 3 else "")
            rows.append(head + (f": {shown}" if names else ": (no symbol)"))
            # the report keeps every overlapping name (only the terminal's rows are capped)
            full_rows.append(head + (f": {', '.join(names)} ({len(names)} symbol{'s' if len(names) != 1 else ''})" if names else ": (no symbol)"))
        if full is not None:
            full.append(f"checkpoint {n}\n" + "\n".join(out + full_rows))
        if len(rows) > max_ranges:
            rows = rows[:max_ranges] + [f"  ... {len(runs) - max_ranges} more ranges (--report FILE has all of them)"]
        return out + rows
    return narrow


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("redux", help="build/pc/ramhash/redux.json")
    ap.add_argument("pc", help="the PC side's file (same schema)")
    ap.add_argument("--excluded", default=str(EXCLUDED_FILE), help="config/pc_ram_excluded.yaml")
    ap.add_argument("--common", action="store_true", help="compare only the checkpoint numbers both files reached")
    ap.add_argument("--lines-redux", help="Redux's line file (redux.lines.json): narrow the differing pages to lines")
    ap.add_argument("--lines-pc", help="the PC's line file (pc_game --ramlines)")
    ap.add_argument("--elf", default=str(ROOT / "build/us/main.elf"), help="main's ELF for the symbol names")
    ap.add_argument("--ovl-dir", default=str(ROOT / "build/us/ovl"), help="the overlay ELFs (st01.elf, st00.elf, support.elf)")
    ap.add_argument("--max-ranges", type=int, default=24, help="line ranges printed per checkpoint (default 24)")
    ap.add_argument("--report", metavar="FILE", help="write the unabridged line ranges of every checkpoint here (under build/)")
    args = ap.parse_args(argv)
    if bool(args.lines_redux) != bool(args.lines_pc):
        print("ramhash-compare: setup error: --lines-redux and --lines-pc go together", file=sys.stderr)
        return 2
    try:
        ranges = load_excluded(args.excluded)
        a, b = load_hashes(args.redux), load_hashes(args.pc)
        narrow, full, report = None, [], None
        if args.report:
            if not args.lines_redux:
                raise SetupError("--report needs the line files")
            try:
                report = rr.checked_destination(args.report, "--report")
            except rr.SetupError as e:
                raise SetupError(str(e)) from e
        if args.lines_redux:
            try:
                symbols = Symbols(args.elf, args.ovl_dir) if Path(args.elf).is_file() else None
            except Exception as e:      # an unreadable ELF only costs the names
                print(f"ramhash-compare: note: no symbol names: {e}", file=sys.stderr)
                symbols = None
            if symbols is None:
                print(f"ramhash-compare: note: no symbol names ({args.elf} missing)", file=sys.stderr)
            la, lb = load_lines(args.lines_redux), load_lines(args.lines_pc)
            check_line_coverage(a, la, args.redux)
            check_line_coverage(b, lb, args.pc)
            narrow = make_narrower(la, lb, symbols, args.max_ranges, full)
    except SetupError as e:
        print(f"ramhash-compare: setup error: {e}", file=sys.stderr)
        return 2
    have = (len(a["checkpoints"]), len(b["checkpoints"]))
    if args.common:
        last = min(have) - 1
        a = {**a, "checkpoints": {n: c for n, c in a["checkpoints"].items() if n <= last}}
        b = {**b, "checkpoints": {n: c for n, c in b["checkpoints"].items() if n <= last}}
    results = compare(a, b, ranges, narrow)
    if report is not None:
        try:
            report.parent.mkdir(parents=True, exist_ok=True)
            rr.publish(report, "\n".join(full) + "\n", "--report")
        except rr.SetupError as e:
            print(f"ramhash-compare: setup error: {e}", file=sys.stderr)
            return 2
        except OSError as e:
            print(f"ramhash-compare: setup error: {report}: {e.strerror or e}", file=sys.stderr)
            return 2
    for h in (a, b):
        if h.get("side") == "redux":
            print(f"ramhash-compare: Redux's file was recorded on {recorded_bios(h)}")
    for n, kind, ok, text in results:
        print(f"checkpoint {n} {kind}: {text}")
    match = sum(1 for r in results if r[2])
    tail = f" (common 0..{min(have) - 1}; first file has {have[0]}, second {have[1]})" if args.common else ""
    print(f"ramhash-compare: {len(results)} checkpoints, {match} match, {len(results) - match} differ{tail}")
    return 0 if match == len(results) else 1


if __name__ == "__main__":
    sys.exit(main())

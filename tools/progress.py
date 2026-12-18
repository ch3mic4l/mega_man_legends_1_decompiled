#!/usr/bin/env python3
"""Decompilation progress: every game function in exactly one tier, per category (docs/PLAN.md section 2.5).

Tiers, from how the function appears in the unit's C source:
  ASM         `INCLUDE_ASM(..., name);`
  FUNCTIONAL  `#ifdef NON_MATCHING` C body `#else` `INCLUDE_ASM(..., name);` `#endif`: the C only
              compiles in the PC/test build, the matching build still splices the asm
  FAKEMATCH   plain C with a `/* FAKEMATCH(<class>): ... */` marker directly above it (tools/fakematch.py): byte-identical
              through a marked style device (user ruling 2026-11-16); credited in the % like MATCHING, counted apart
  MATCHING    plain C: the matching build compiles it (whether it is byte-identical is `make check`'s job)
  PS1EXACT    the FUNCTIONAL `#ifdef NON_MATCHING` C kept, the refused exact C in the `#else` arm (no INCLUDE_ASM) under a
              `/* PS1EXACT(<rule>): ... */` marker (docs/lane-rules-promotion.md [P21], user TAIL-Q1 (a) 2026-12-15;
              rolled out by ZERODIFF-Q1 (a), TAILPLAN-Q2b and ZERODIFF-Q1 (b) (a), 2026-12-16/17):
              byte-identical on the PS1 only; credited in the % like MATCHING, counted apart (column `ps1exact`)
  HANDASM     hand-written assembly (FM8-R R4; TAIL-Q2 (a) and TAIL-Q2b, user 2026-12-15): a FUNCTIONAL-form function of the
              fixed list in tools/handasm.py (the nine of the game_80017618 block, and game_800155A4's scratchpad pair since
              TAILPLAN-Q2c, user 2026-12-17); the PS1 keeps the original instructions, the
              PC C and functest stay; not credited in the %, counted on its own line (column `handasm`), never as FUNCTIONAL

The function set is not read from the C: it is every function symbol of the unit's expected object
(`make expected`, tools/expected.py), so a function that is neither in the C nor an `INCLUDE_ASM` is an
error, not a silent gap. Sizes come from the same symbols. Units and categories are the ones of
`objdiff.json` (configure.py): main, logo, ovl-stage, ovl-shl, ovl-sup. The SDK has no C object, so it
is not counted.

A C file is not parsed for conditions: it is run through the build's cpp (`configure.CPP`) with the unit's
build flags (`cpp_flags` in configure.py: config/compilers.yaml, plus `-DMASPSX_INCLUDE_ASM_HACK` for main),
once as the matching build sees it and once with `-DNON_MATCHING` (the PC build). Function definitions are
found by a top-level scan of the output, limited to the text that comes from `.c` files (the `# line "file"`
markers), so `#include "x.inc.c"` bodies count and headers do not. A still-spliced function is recognised by
the `# mml-include-asm NAME` comment that INCLUDE_ASM (include/include_asm.h) puts in its expansion.

A dual entry declared with `PS1_ENTRY_ALIAS(alias, owner, offset, size, STOP | FORWARD(target))` (include/entryalias.h, rule [M42]) is
a second symbol over its owner's bytes, with no code and no tier of its own: the alias counts in the tier of its owner (STOP) or of
its target (FORWARD), with its own symbol's size.

Usage: progress.py [--version us] [--units] [--write] [--objdiff-report FILE]
  --write   append one dated row to docs/progress.csv (skipped if nothing changed since the last row)
  --objdiff-report FILE   also check the counts against `objdiff-cli report generate` output
"""
import argparse
import csv
import datetime
import json
import re
import subprocess
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402  (puts tools/ on the path)
import fakematch  # noqa: E402
import handasm  # noqa: E402
CSV_PATH = ROOT / "docs" / "progress.csv"
TIERS = ("asm", "functional", "matching", "fakematch", "ps1exact", "handasm")
OLD_TIERS = ("asm", "functional", "matching")      # the CSV's first columns; the fakematch columns follow them all (2026-11-16)
DONE_TIERS = ("matching", "fakematch", "ps1exact")  # byte-identical C on the PS1: what the % credits and objdiff counts as matched
LATER_TIERS = ("fakematch", "ps1exact", "handasm")  # columns added after the old ones, in this order (2026-11-16, 2026-12-15 x2)
CATEGORIES = ("main", "logo", "ovl-stage", "ovl-shl", "ovl-sup")
LINEMARKER_RE = re.compile(r'# \d+ "([^"]*)"')
ADJACENT_STRINGS_RE = re.compile(r'"\s+"')
STATIC_RE = re.compile(r"\bstatic\b")
INLINE_RE = re.compile(r"\b(?:inline|__inline|__inline__)\b")
ASM_STMT_RE = re.compile(r"\s*__asm__\s*\(.*# mml-include-asm (\w+)")
# PS1_ENTRY_ALIAS's expansion (include/entryalias.h, [M42]): `# mml-entry-alias ALIAS OWNER OFFSET SIZE STOP|FORWARD(TARGET)`
ALIAS_STMT_RE = re.compile(r"\s*__asm__\s*\(.*# mml-entry-alias (\w+) (\w+) \w+ \w+ (?:STOP|FORWARD\((\w+)\))")
HACK_PREFIX = "__maspsx_include_asm_hack_"
# An old-style (K&R) definition header: `type name(a, b, c)` followed by the parameter declarations. Seen at the
# first `;` of a statement: the identifier list must be followed by something that starts a declaration (a
# prototype ends right after its `)`; `__attribute__`/`__asm__`/`asm` after the `)` is a prototype's trailer,
# in either GNU spelling: `__attribute`/`__asm` too).
KR_HEADER_RE = re.compile(r"^(?!\s*typedef\b)[^;{}=()]*?\b(\w+)\s*\(\s*\w+(?:\s*,\s*\w+)*\s*\)\s*"
                          r"(?!__(?:attribute|asm)(?:__)?\b|asm\b)([A-Za-z_]\w*[^;{}=]*)$")


class ScanError(ValueError):
    pass


class MissingFunctionsError(ScanError):
    """The unit's expected object names functions its C file has neither defined nor INCLUDE_ASM'd. `target` is that object; when ninja would rebuild
    it this is the leftover of a rename, and otherwise a function went missing from the source."""

    def __init__(self, message, target):
        super().__init__(message)
        self.target = target


STRING_RE = re.compile(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'')
GNU_TRAILER_RE = re.compile(r"\b__(?:attribute|asm)(?:__)?\s*\(")


def specifiers(header, name_pos):
    """The declaration specifiers of a function header: the text before its name, without strings and
    `__attribute__((...))`/`__asm__(...)` groups (a `static` there or in a parameter declaration is not the
    function's storage class: `inline int f(int a[static 1])`)."""
    text = STRING_RE.sub(" ", header[:name_pos])
    while True:
        m = GNU_TRAILER_RE.search(text)
        if not m:
            return text
        depth, j = 1, m.end()
        while j < len(text) and depth:
            depth += {"(": 1, ")": -1}.get(text[j], 0)
            j += 1
        text = text[:m.start()] + " " + text[j:]


# --- reading a C file ----------------------------------------------------------------------------

def preprocess(path, flags, cwd, defines=()):
    """The output of the build's cpp (`configure.CPP`) for `path` with the unit's build flags (cpp_flags in
    configure.py) plus `defines` (e.g. `-DNON_MATCHING`), run from the project root like the build."""
    cmd = [configure.CPP, *flags, *defines, str(path)]
    try:
        r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    except FileNotFoundError:
        raise ScanError(f"{cmd[0]} not found (apt: cpp-mipsel-linux-gnu, or cpp-12 on Ubuntu 26.04; MML_CPP overrides)") from None
    if r.returncode:
        raise ScanError(f"{path}: the preprocessor failed: {r.stderr.strip()}")
    return r.stdout


def c_source_text(cpp_output):
    """The part of preprocessed output that comes from `.c` files (the unit's own source and its `.inc.c`
    fragments), found by the `# <line> "<file>"` markers; headers (macro.inc's `__asm__`, inline helpers)
    are left out. Other `#` lines (pragmas) are dropped."""
    out, keep = [], True
    for line in cpp_output.split("\n"):
        if line.startswith("#"):
            m = LINEMARKER_RE.match(line)
            if m:
                keep = m.group(1).endswith(".c")
            continue
        if keep:
            out.append(line)
    return "\n".join(out)


def is_helper(header, name_pos):
    """Is this a `static inline` definition (any specifier order)?"""
    spec = specifiers(header, name_pos)
    return STATIC_RE.search(spec) is not None and INLINE_RE.search(spec) is not None


def top_level(text, bodies=None, aliases=None):
    """(c_functions, asm_functions) of preprocessed C: names defined in C at file scope, and names spliced
    by INCLUDE_ASM (whose expansion carries the `# mml-include-asm NAME` marker, include/include_asm.h:
    a file-scope `__asm__(...)`, or a `__maspsx_include_asm_hack_NAME` wrapper function). The wrapper form of
    `INCLUDE_RODATA` (`# mml-include-rodata NAME`) is rodata only and counts as no function. A `static inline` definition (any specifier order) is a helper
    of the C, not a function of the original: it is left out.

    `bodies`, if a dict, receives every C definition, helpers included: {name: (header, body)} (the text
    before the opening brace and the text between the braces). `aliases`, if a dict, receives the PS1_ENTRY_ALIAS lines
    (include/entryalias.h): {alias: the function it counts with} (its target for FORWARD, else its owner); an alias is in
    neither list."""
    c_funcs, asm_funcs = [], []
    stmt, depth, paren, i, n = [], 0, 0, 0, len(text)
    is_func, body_start, kr_name, kr_pos, helper = False, 0, None, 0, False
    while i < n:
        ch = text[i]
        if ch in "\"'":
            j = i + 1
            while j < n and text[j] != ch and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            if depth == 0:
                stmt.append(text[i:j + 1])
            i = j + 1
            continue
        if ch == "(":
            paren += 1
        elif ch == ")":
            paren -= 1
        if depth == 0:
            if ch == ";" and paren == 0 and kr_name is None:
                kr = KR_HEADER_RE.match("".join(stmt))
                if kr:
                    kr_name, kr_pos = kr.group(1), kr.start(1)   # an old-style header: its parameter declarations follow
            if ch == ";" and paren == 0 and kr_name is not None:
                stmt.append(ch)                  # the header's first or a later parameter declaration
                i += 1
                continue
            if ch == ";" and paren == 0:
                joined = ADJACENT_STRINGS_RE.sub("", "".join(stmt))
                m = ASM_STMT_RE.match(joined)
                if m:
                    asm_funcs.append(m.group(1))
                elif aliases is not None:
                    m = ALIAS_STMT_RE.match(joined)
                    if m:
                        if m.group(1) in aliases:
                            raise ScanError(f"PS1_ENTRY_ALIAS({m.group(1)}, ...) appears twice")
                        aliases[m.group(1)] = m.group(3) or m.group(2)
                stmt, is_func = [], False
                i += 1
                continue
            if ch == "{" and paren == 0:
                header = "".join(stmt)
                func_header = header
                is_func = "(" in header and "=" not in re.sub(r"\([^()]*\)", "", header)
                helper = False
                if is_func and kr_name is not None:
                    stmt = [kr_name]
                    helper = is_helper(header, kr_pos)
                elif is_func:
                    m = re.search(r"(\w+)\s*\([^{};]*\)\s*$", header)
                    if not m:
                        raise ScanError(f"cannot read the function header {header.strip()!r}")
                    stmt = [m.group(1)]
                    helper = is_helper(header, m.start(1))
                body_start = i
                depth = 1
                i += 1
                continue
            stmt.append(ch)
        else:
            if ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0 and is_func:
                    name = "".join(stmt)
                    if name.startswith(HACK_PREFIX):
                        body = ADJACENT_STRINGS_RE.sub("", text[body_start:i])
                        base = name[len(HACK_PREFIX):]
                        if f"# mml-include-rodata {base}" in body:
                            pass                # an INCLUDE_RODATA wrapper: rodata only, not a function
                        elif f"# mml-include-asm {base}" not in body:
                            raise ScanError(f"{name} has no include-asm marker (include/include_asm.h changed?)")
                        else:
                            asm_funcs.append(base)
                    else:
                        if not helper:
                            c_funcs.append(name)    # (a `static inline` helper is no function of the original)
                        if bodies is not None:
                            bodies[name] = (func_header, text[body_start + 1:i])
                    stmt, is_func, kr_name, helper = [], False, None, False
        i += 1
    return c_funcs, asm_funcs


def classify_source(path, cpp_flags, cwd=".", aliases=None):
    """{function: tier} for one C file, from the real preprocessor's output for the matching build
    (the unit's flags) and for the PC build (`-DNON_MATCHING` added). A PS1_ENTRY_ALIAS name ([M42]) gets the tier of the function
    it counts with (its owner, or its FORWARD target); `aliases`, if a dict, receives {alias: that function}."""
    plain_aliases, pc_aliases = {}, {}
    plain = top_level(c_source_text(preprocess(path, cpp_flags, cwd)), aliases=plain_aliases)
    pc = top_level(c_source_text(preprocess(path, cpp_flags, cwd, ["-DNON_MATCHING"])), aliases=pc_aliases)
    if plain_aliases != pc_aliases:
        name = sorted(set(plain_aliases.items()) ^ set(pc_aliases.items()))[0][0]
        raise ScanError(f"{path}: PS1_ENTRY_ALIAS({name}, ...) differs between the matching and the NON_MATCHING build")
    for name in plain_aliases:
        if name in plain[0] + plain[1] or name in pc[0] + pc[1]:
            raise ScanError(f"{path}: {name} is a PS1_ENTRY_ALIAS and also defined in C or INCLUDE_ASM'd")
    tiers = {}
    for label, (c_funcs, asm_funcs) in (("matching build", plain), ("NON_MATCHING build", pc)):
        both = set(c_funcs) & set(asm_funcs)
        dup = {f for f in c_funcs + asm_funcs if (c_funcs + asm_funcs).count(f) > 1}
        if both or dup:
            raise ScanError(f"{path}: {sorted(both or dup)[0]} is defined twice in the {label}")
    c_a, asm_a, c_b = set(plain[0]), set(plain[1]), set(pc[0])
    for name in c_a | asm_a:
        if name in c_a:
            if name not in c_b:
                raise ScanError(f"{path}: {name} is C in the matching build but not in the NON_MATCHING build")
            tiers[name] = "matching"
        else:
            tiers[name] = "functional" if name in c_b else "asm"
    for name, counts_with in plain_aliases.items():
        if counts_with not in tiers or counts_with in plain_aliases:
            raise ScanError(f"{path}: PS1_ENTRY_ALIAS({name}, ...) names {counts_with}, which this file does not define")
        tiers[name] = tiers[counts_with]
    if aliases is not None:
        aliases.update(plain_aliases)
    return tiers


def source_tiers(source, cpp_flags, cwd=".", fakematch_tier=False):
    """{function: tier} for one unit's C file `source` (relative to `cwd`, the tree it is read from): `classify_source`, and with
    `fakematch_tier` a MATCHING function with a FAKEMATCH marker (tools/fakematch.py) in that file's text is `fakematch`, and one
    with a PS1EXACT marker in its place ([P21], `fakematch.ps1exact_marked`: C in both arms of `#ifdef NON_MATCHING`, or the
    single-body form) is `ps1exact`, and a FUNCTIONAL function of tools/handasm.py's list (the hand-written assembly tier) is
    `handasm`.
    Shared by `measure_unit` and tools/demotecheck.py (which reads two revisions' trees)."""
    aliases = {}
    tiers = classify_source(source, cpp_flags, cwd, aliases)
    if fakematch_tier:
        text = (Path(cwd) / source).read_text(errors="replace")
        for name in fakematch.marked(text):
            if tiers.get(name) == "matching" and name not in aliases:
                tiers[name] = "fakematch"
        for name in fakematch.ps1exact_marked(text) if fakematch.PS1EXACT in text else ():
            if tiers.get(name) == "matching" and name not in aliases:
                tiers[name] = "ps1exact"
        if handasm.is_source(source):
            for name in handasm.names_in(source):
                if tiers.get(name) == "functional" and name not in aliases:
                    tiers[name] = "handasm"
        for name, counts_with in aliases.items():        # an alias has no marker of its own: its owner's (or target's) tier
            tiers[name] = tiers[counts_with]
    return tiers


def unit_cpp_flags(unit_name, source, version="us"):
    """The build's cpp flags for an objdiff unit (`<link unit>/<file>`) and its C file `source` (a per-file -G
    override decides the INCLUDE_ASM hack define), from config/ like configure.py."""
    link = unit_name.split("/")[0]
    units = configure.load_units(version)
    if link not in units:
        raise ScanError(f"{unit_name}: no link unit '{link}' in config/units.{version}.yaml")
    comp = configure.unit_compiler(configure.load_yaml("config/compilers.yaml"), units[link]["compiler"], source, version)
    return configure.cpp_flags(comp, comp["g"])


# --- the function universe -----------------------------------------------------------------------

def object_functions(path):
    """{name: size} of the function symbols of an object (the expected target of a C file)."""
    with open(path, "rb") as f:
        symtab = ELFFile(f).get_section_by_name(".symtab")
        return {s.name: s["st_size"] for s in symtab.iter_symbols()
                if s["st_info"]["type"] == "STT_FUNC" and s["st_size"] > 0}


def load_units(project):
    """[{name, category, source, target}] from objdiff.json."""
    cfg_path = Path(project) / "objdiff.json"
    if not cfg_path.exists():
        raise SystemExit(f"{cfg_path} is missing (run `make`)")
    out = []
    for u in json.loads(cfg_path.read_text())["units"]:
        cats = u["metadata"]["progress_categories"]
        if len(cats) != 1 or cats[0] not in CATEGORIES:
            raise SystemExit(f"{u['name']}: unknown progress category {cats}")
        out.append({"name": u["name"], "category": cats[0], "source": u["metadata"]["source_path"],
                    "target": u["target_path"]})
    return out


def measure_unit(project, unit, warn=None, cpp_flags=None, fakematch_tier=False):
    """{name: (tier, size)} for a unit; raises if an original function is missing from the C source.

    C functions that are not among the original's (an inlined `static` helper, say) are passed to `warn`.
    `cpp_flags` default to the unit's build flags. With `fakematch_tier`, a MATCHING function with a FAKEMATCH marker
    (tools/fakematch.py) is `fakematch`; other callers keep seeing it as `matching` (it is plain C either way)."""
    project = Path(project)
    funcs = object_functions(project / unit["target"])
    if cpp_flags is None:
        cpp_flags = unit_cpp_flags(unit["name"], unit["source"])
    tiers = source_tiers(unit["source"], cpp_flags, project, fakematch_tier)
    missing = sorted(set(funcs) - set(tiers))
    if missing:
        raise MissingFunctionsError(f"{unit['source']}: {len(missing)} function(s) neither defined in C nor INCLUDE_ASM'd, "
                                    f"e.g. {missing[0]}", unit["target"])
    extra = sorted(set(tiers) - set(funcs))
    if extra and warn:
        warn(f"{unit['source']}: {len(extra)} function(s) not among the original's, e.g. {extra[0]}")
    return {name: (tiers[name], size) for name, size in funcs.items()}


def totals(per_unit):
    """{category: {tier: [functions, bytes]}} plus 'total', from [(unit, {name: (tier, size)})]."""
    t = {c: {tier: [0, 0] for tier in TIERS} for c in (*CATEGORIES, "total")}
    for unit, funcs in per_unit:
        for tier, size in funcs.values():
            for key in (unit["category"], "total"):
                t[key][tier][0] += 1
                t[key][tier][1] += size
    return t


# --- output ---------------------------------------------------------------------------------------

def pct(part, whole):
    return 100.0 * part / whole if whole else 0.0


def format_table(t):
    """The table: functions and bytes per tier; the % credits MATCHING, FAKEMATCH and PS1EXACT (all byte-identical on the PS1)."""
    head = f"{'':10} {'asm':>7} {'functional':>10} {'matching':>8} {'fakematch':>9} {'ps1exact':>8} {'handasm':>7} {'total':>7}" \
           f" {'%':>6}  | {'asm B':>9} {'functional B':>12} {'matching B':>10} {'fakematch B':>11} {'ps1exact B':>10}" \
           f" {'handasm B':>9} {'total B':>9} {'%':>6}"
    lines = [head]
    for cat in (*CATEGORIES, "total"):
        f = [t[cat][k][0] for k in TIERS]
        b = [t[cat][k][1] for k in TIERS]
        df = sum(t[cat][k][0] for k in DONE_TIERS)
        db = sum(t[cat][k][1] for k in DONE_TIERS)
        lines.append(f"{cat:10} {f[0]:7d} {f[1]:10d} {f[2]:8d} {f[3]:9d} {f[4]:8d} {f[5]:7d} {sum(f):7d} {pct(df, sum(f)):6.2f}  |"
                     f" {b[0]:9d} {b[1]:12d} {b[2]:10d} {b[3]:11d} {b[4]:10d} {b[5]:9d} {sum(b):9d} {pct(db, sum(b)):6.2f}")
    return "\n".join(lines)


def csv_header():
    """The columns: date, commit, then per category funcs/bytes of the three old tiers, then (added 2026-11-16, at the end so
    that the old rows stay as they are) per category `<cat>_funcs_fakematch`, `<cat>_bytes_fakematch`, then (added 2026-12-15, the
    same way) `<cat>_funcs_ps1exact`, `<cat>_bytes_ps1exact`, then (added 2026-12-16, m7-hasmtier1) `<cat>_funcs_handasm`,
    `<cat>_bytes_handasm`."""
    cols = ["date", "commit"]
    for cat in ("total", *CATEGORIES):
        cols += [f"{cat}_{unit}_{tier}" for unit in ("funcs", "bytes") for tier in OLD_TIERS]
    for tier in LATER_TIERS:
        for cat in ("total", *CATEGORIES):
            cols += [f"{cat}_{unit}_{tier}" for unit in ("funcs", "bytes")]
    return cols


def old_csv_header():
    """The header before the fakematch columns (rows written under it read those columns as 0)."""
    return [c for c in csv_header() if not c.endswith(tuple(f"_{t}" for t in LATER_TIERS))]


def old_csv_headers():
    """Every earlier header: before the fakematch, the ps1exact and the handasm columns (each a prefix of the current one)."""
    return [old_csv_header(), [c for c in csv_header() if not c.endswith(("_ps1exact", "_handasm"))],
            [c for c in csv_header() if not c.endswith("_handasm")]]


def read_rows(path):
    """(header, rows) of a progress CSV; a row shorter than the header (written before the fakematch columns) reads them as "0"."""
    with open(path, newline="") as f:
        reader = csv.DictReader(f, restval="0")
        return reader.fieldnames, list(reader)


def csv_row(t, date, commit):
    row = {"date": date, "commit": commit}
    for col in csv_header()[2:]:
        cat, unit, tier = col.rsplit("_", 2)
        row[col] = t[cat][tier][0 if unit == "funcs" else 1]
    return row


def append_row(path, row):
    """Append `row` to the CSV at `path` (created with a header); returns False if the numbers are those of the last row.
    A file with an old header (no fakematch, ps1exact or handasm columns) gets the new header line; its old rows are not rewritten."""
    path = Path(path)
    header = csv_header()
    rows = []
    if path.exists() and path.read_text().strip():
        fields, rows = read_rows(path)
        if fields in old_csv_headers():
            text = path.read_text()
            path.write_text(",".join(header) + text[text.index("\n"):])
        elif fields != header:
            raise SystemExit(f"{path}: header differs from this script's columns; migrate the file first")
    same = rows and all(str(row[c]) == rows[-1].get(c, "0") for c in header if c not in ("date", "commit"))
    if same:
        return False
    with open(path, "a" if rows else "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=header, lineterminator="\n")
        if not rows:
            w.writeheader()
        w.writerow(row)
    return True


def git_commit(project):
    def git(*a):
        return subprocess.run(["git", "-C", str(project), *a], capture_output=True, text=True)
    head = git("rev-parse", "--short", "HEAD")
    if head.returncode:
        return "unknown"
    dirty = git("status", "--porcelain", "--untracked-files=no").stdout.strip()
    return head.stdout.strip() + ("+dirty" if dirty else "")


def check_objdiff(per_unit, report):
    """Problems (strings) where the objdiff report's per-unit function counts differ from ours."""
    ours = {u["name"]: funcs for u, funcs in per_unit}
    problems = []
    seen = set()
    for ru in report["units"]:
        name = ru["name"]
        seen.add(name)
        if name not in ours:
            problems.append(f"{name}: in the report, not in objdiff.json")
            continue
        m = ru["measures"]
        total = int(m.get("total_functions", 0))
        matched = int(m.get("matched_functions", 0))
        mine = sum(1 for tier, _ in ours[name].values() if tier in DONE_TIERS)
        if total != len(ours[name]):
            problems.append(f"{name}: objdiff counts {total} functions, we count {len(ours[name])}")
        if matched != mine:
            problems.append(f"{name}: objdiff matched {matched} functions, we count {mine} MATCHING + FAKEMATCH + PS1EXACT")
    problems += [f"{n}: missing from the report" for n in ours if n not in seen]
    return problems


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    ap.add_argument("--project", default=str(ROOT), help=argparse.SUPPRESS)
    ap.add_argument("--units", action="store_true", help="also print every unit's counts")
    ap.add_argument("--write", action="store_true", help="append a dated row to docs/progress.csv")
    ap.add_argument("--csv", default=str(CSV_PATH), help=argparse.SUPPRESS)
    ap.add_argument("--date", help=argparse.SUPPRESS)
    ap.add_argument("--objdiff-report", help="objdiff-cli report JSON to cross-check the counts against")
    args = ap.parse_args(argv)

    per_unit = []
    for unit in load_units(args.project):
        try:
            per_unit.append((unit, measure_unit(args.project, unit, lambda m: print(f"progress: warning: {m}", file=sys.stderr),
                                                  fakematch_tier=True)))
        except FileNotFoundError as e:
            print(f"progress: {e.filename} is missing (run `make expected`)", file=sys.stderr)
            return 1
        except ScanError as e:
            print(f"progress: {e}", file=sys.stderr)
            return 1
    t = totals(per_unit)
    print(format_table(t))
    if args.units:
        print()
        for unit, funcs in per_unit:
            counts = [sum(1 for tier, _ in funcs.values() if tier == k) for k in TIERS]
            print(f"{unit['name']:24} {unit['category']:10} asm {counts[0]:5d}  functional {counts[1]:4d}  "
                  f"matching {counts[2]:4d}  fakematch {counts[3]:3d}  ps1exact {counts[4]:3d}  handasm {counts[5]:3d}")
    rc = 0
    if args.objdiff_report:
        problems = check_objdiff(per_unit, json.loads(Path(args.objdiff_report).read_text()))
        for p in problems:
            print(f"progress: {p}", file=sys.stderr)
        print(f"objdiff cross-check: {'FAILED' if problems else 'counts agree'}")
        rc = 1 if problems else 0
    if args.write:
        date = args.date or datetime.date.today().isoformat()
        if append_row(args.csv, csv_row(t, date, git_commit(args.project))):
            print(f"appended a row to {Path(args.csv).relative_to(ROOT) if Path(args.csv).is_relative_to(ROOT) else args.csv}")
        else:
            print("unchanged since the last row; nothing appended")
    return rc


if __name__ == "__main__":
    sys.exit(main())

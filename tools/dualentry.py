#!/usr/bin/env python3
"""Dual entries: the lint of rule [M42] (docs/lane-rules-promotion.md; the survey is docs/dualentry-survey.md).

A dual entry is code reached at a second address inside, or at the edge of, another function's extent. This tool finds them in
the built ELFs (`build/<version>/main.elf`, `logo.elf`, `ovl/*.elf`: the build is byte-identical, so their bytes are the original's),
compares them with the allowlist `config/dualentry.<version>.yaml`, and checks every `PS1_ENTRY_ALIAS` line (include/entryalias.h)
against [M42]'s bounds. `make check` runs it.

The two sweeps (game code only: a function counts as game code when a C file's object defines it, as C or through INCLUDE_ASM;
everything else in an ELF is Psy-Q library code, which stays asm and is counted but never a finding):

1. Calls and pointers to a non-start address.
   * `jal` whose target lies inside a function's extent but is no function symbol's start;
   * a data word (a 4-aligned word outside every function) whose value lies inside a game function, is 4-aligned and is no
     function symbol's start, when it sits in a handler table: a run of consecutive words that all point into game code, in which
     function starts are at least two and outnumber the words that are not starts (a run also ends where the next data symbol
     starts). Any other interior word is counted as
     "coincidental" and is not a finding: packed data, jump tables and tables copied from another overlay fall in the window by
     the thousand, and nothing in the bytes tells a pointer from a number (the survey read the 97 it found by hand; 96 were not
     pointers). This is a heuristic, stated as one.
2. Split boundaries crossed by control flow.
   * a branch or `j` from one function into another's extent, not at its start (a `j` to a start is a tail jump: counted, fine);
   * a function that runs past its end: its last two words are not an unconditional jump (`jr`, `j`, `b`) and its delay slot.

With a `PS1_ENTRY_ALIAS` line the alias is a second function symbol over bytes of its owner (and of its target, form (ii)). The
sweeps then read each address as part of the symbol that really holds it (the alias's own symbol is not an extent), a call or
pointer to the alias's address is a call to a symbol start, and what is left to check is the line itself.

Every finding must belong to an allowlist site (its functions are the site's `entry`, `owner` or `target`): anything else is a new
dual entry and fails. A site is **live** when its C file has the `PS1_ENTRY_ALIAS` line, else **pending** (the split still has the
entry as its own symbol; the promotion that adds the line is a later task). Failures:

  unparsed-alias     a use of the word PS1_ENTRY_ALIAS (comments apart) that is not the one spelling this lint reads: a C file of
                     the matching build, five arguments, name/owner/offset/size each a single word, then STOP or FORWARD(word).
                     An expression (`(0)`, `4 + 4`), a line continuation, a wrapper macro, the word in a header or in a file the
                     matching build does not compile: all fail here, none is skipped
  unlisted-alias     a PS1_ENTRY_ALIAS line whose (unit, alias) is on no allowlist row
  alias-mismatch     the line's owner, offset, size or PC arm differs from its row
  bounds             [M42]: owner/target not plain C of that file, offset out of the owner or not a multiple of 4, form (i) past the
                     owner's end, form (ii) without FORWARD(target) at the owner's end / with a wrong total / with a non-`nop` prefix,
                     STOP outside form (i), FORWARD outside form (ii)
  split-mismatch     the alias's (pending: the entry symbol's) address or size differs from the split's symbol
  new-dual-entry     a sweep finding no site covers
  stale-site         a pending row whose entry symbol the ELF does not have, or a pending row no sweep finding belongs to

Usage: dualentry.py [--version us] [--list] [--quiet]
  --list   print every sweep finding (covered ones too) and the counts per ELF
Exit 0: no failure. Exit 1: failures (one line each). Exit 2: a missing input (build first).
"""
import argparse
import bisect
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "tools"))

# The source scan accounts for every use of the word PS1_ENTRY_ALIAS (TOKEN_RE): the text after it is either the one spelling the
# lint reads (ARGS_RE: five arguments, the first four single words, the fifth STOP or FORWARD(word)) or an `unparsed-alias` failure.
# The macro itself takes any tokens, so a spelling the lint skipped would still be a real alias in the build.
TOKEN_RE = re.compile(r"\bPS1_ENTRY_ALIAS\b")
ARGS_RE = re.compile(r"\s*\(\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*,\s*(STOP|FORWARD\s*\(\s*(\w+)\s*\))\s*\)")
ALIAS_HEADER = "include/entryalias.h"                    # the macro's own definition: the one file outside the scan
SCAN_DIRS = ("src", "include")
MARKER_RE = re.compile(r'"mml-entry-alias (\w+) (\w+) (\w+) (\w+) (STOP|FORWARD\((\w+)\))"')
# a string or character literal (kept: a comment opener inside one hides nothing), or a comment (blanked)
LEX_RE = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|/\*.*?\*/|//[^\n]*', re.S)
NOP = 0
SITE_KEYS = {"id", "unit", "file", "entry", "owner", "offset", "size", "pc", "target", "note"}


class InputError(Exception):
    """A missing or unreadable input: exit 2."""


# --- data model ------------------------------------------------------------------------------------------------------------------

class Func:
    __slots__ = ("name", "addr", "size", "game")

    def __init__(self, name, addr, size, game=True):
        self.name, self.addr, self.size, self.game = name, addr, size, game

    @property
    def end(self):
        return self.addr + self.size


class Unit:
    """One linked ELF as the sweeps need it. `funcs`: every function symbol (aliases included); `words`: {address: word} of every
    loaded word; `extern`: the functions of another ELF its calls may reach (an overlay's: main's), same shape as `funcs`;
    `objects`: the start addresses of the data symbols (a table ends where the next object starts)."""

    def __init__(self, name, funcs, words, extern=(), objects=()):
        self.name, self.funcs, self.words, self.extern = name, list(funcs), dict(words), list(extern)
        self.objects = frozenset(objects)


class Alias:
    """A PS1_ENTRY_ALIAS line. `pc` is "STOP" or "FORWARD"; `target` is FORWARD's function or None."""

    def __init__(self, unit, file, alias, owner, offset, size, pc, target=None):
        self.unit, self.file, self.alias, self.owner, self.pc, self.target = unit, file, alias, owner, pc, target
        self.offset, self.size = offset, size

    def key(self):
        return (self.unit, self.alias)


class Finding:
    """A sweep finding. `kind`: interior-jal, interior-word, branch-into, runs-past-end. `src`/`dst` name the functions at each end
    (`src` is None for a data word); `text` is the report line."""

    def __init__(self, kind, unit, src, dst, text, game=True):
        self.kind, self.unit, self.src, self.dst, self.text, self.game = kind, unit, src, dst, text, game


# --- MIPS --------------------------------------------------------------------------------------------------------------------------

def branch_target(pc, w):
    """The target of a PC-relative branch at `pc`, or None."""
    op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
    is_branch = (op in (4, 5, 6, 7, 20, 21, 22, 23) or (op == 1 and rt in (0, 1, 2, 3, 16, 17, 18, 19))
                 or (op in (16, 17, 18, 19) and rs == 8))
    if not is_branch:
        return None
    off = w & 0xFFFF
    return (pc + 4 + ((off - 0x10000 if off & 0x8000 else off) << 2)) & 0xFFFFFFFF


def jump_target(pc, w):
    """The target of `j`/`jal` at `pc`, or None."""
    if w >> 26 not in (2, 3):
        return None
    return ((pc + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)


def is_unconditional(w):
    """`jr`, `j`, or a branch that is always taken (`b`: beq with equal registers, bgez $zero)."""
    op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
    if op == 2:
        return True
    if op == 0 and (w & 0x3F) == 8:                      # jr
        return True
    if op == 4 and rs == rt:                             # beq r, r
        return True
    return op == 1 and rt == 1 and rs == 0               # bgez $zero


# --- the sweeps --------------------------------------------------------------------------------------------------------------------

class Extents:
    """Address -> the function that holds it. An alias symbol (a name in `alias_names`) is no extent of its own: its bytes belong
    to its owner or target. Symbols that overlap without being declared aliases are kept (the first by address wins) and reported
    by `overlaps`."""

    def __init__(self, funcs, alias_names=()):
        self.starts = {}
        for f in funcs:
            self.starts.setdefault(f.addr, f)            # every symbol start, aliases too
        own = sorted((f for f in funcs if f.name not in alias_names), key=lambda f: (f.addr, -f.size))
        self.list, self.overlaps = [], []
        for f in own:
            if self.list and f.addr < self.list[-1].end:
                if (f.addr, f.size) != (self.list[-1].addr, self.list[-1].size):
                    self.overlaps.append((self.list[-1], f))
                continue                                 # same extent under two names, or an overlap: one extent
            self.list.append(f)
        self.addrs = [f.addr for f in self.list]

    def at(self, addr):
        i = bisect.bisect_right(self.addrs, addr) - 1
        if i >= 0 and addr < self.list[i].end:
            return self.list[i]
        return None

    def is_start(self, addr):
        return addr in self.starts


def where(f, addr):
    return f.name if addr == f.addr else f"{f.name} + {addr - f.addr}"


def sweep(unit, alias_names=()):
    """(findings, counts) of one unit. Findings whose ends are both library code have game=False."""
    ext = Extents(unit.funcs, alias_names)
    far = Extents(unit.extern)
    findings = []
    counts = {"functions": len(ext.list), "game functions": sum(f.game for f in ext.list), "tail jumps": 0,
              "coincidental words": 0}

    def lookup(addr):
        f = ext.at(addr)
        if f is not None:
            return f, ext
        f = far.at(addr)
        return f, far

    for a, b in ext.overlaps:
        findings.append(Finding("overlap", unit.name, a.name, b.name,
                                f"{b.name} (0x{b.addr:08X}, {b.size} B) overlaps {a.name} (0x{a.addr:08X}, {a.size} B) "
                                f"without a PS1_ENTRY_ALIAS line", a.game or b.game))
    covered = set()
    for f in ext.list:
        n = f.size // 4
        ws = [unit.words.get(f.addr + 4 * i) for i in range(n)]
        if None in ws:
            continue                                     # not loaded (a symbol outside the image): nothing to decode
        covered.update(range(f.addr, f.end, 4))
        for i, w in enumerate(ws):
            pc = f.addr + 4 * i
            if w >> 26 == 3:                             # jal
                t = jump_target(pc, w)
                g, where_ext = lookup(t)
                if g is not None and not where_ext.is_start(t):
                    findings.append(Finding("interior-jal", unit.name, f.name, g.name,
                                            f"jal at 0x{pc:08X} ({where(f, pc)}) enters {where(g, t)} (0x{t:08X})",
                                            f.game or g.game))
                continue
            t = jump_target(pc, w) if w >> 26 == 2 else branch_target(pc, w)
            if t is None or f.addr <= t < f.end:
                continue
            g, where_ext = lookup(t)
            if g is None:
                continue
            if where_ext.is_start(t):
                counts["tail jumps"] += 1
                continue
            findings.append(Finding("branch-into", unit.name, f.name, g.name,
                                    f"{'j' if w >> 26 == 2 else 'branch'} at 0x{pc:08X} ({where(f, pc)}) enters {where(g, t)} "
                                    f"(0x{t:08X})", f.game or g.game))
        body = list(ws)
        while len(body) > 2 and body[-1] == NOP and not is_unconditional(body[-2]):
            body.pop()                                   # alignment `nop`s inside the symbol, after the closing pair
        if len(body) < 2 or not is_unconditional(body[-2]):
            nxt = ext.at(f.end) or ext.at(f.end + 4)
            findings.append(Finding("runs-past-end", unit.name, f.name, nxt.name if nxt else None,
                                    f"{f.name} (0x{f.addr:08X}, {f.size} B) does not end in jr/j/b and its delay slot: it runs on"
                                    + (f" into {nxt.name}" if nxt else ""), f.game))
    # data words: runs of consecutive words that each point into game code. A run where function starts outnumber the interior
    # words (and there are at least two starts) is read as a handler table, and its interior words are findings.
    run = []

    def close_run():
        starts = sum(1 for _, _, g, start in run if start)
        inner = [(addr, w, g) for addr, w, g, start in run if not start]
        if starts >= 2 and starts > len(inner):
            for addr, w, g in inner:
                findings.append(Finding("interior-word", unit.name, None, g.name,
                                        f"word at 0x{addr:08X} holds 0x{w:08X} = {where(g, w)}, in a table of {starts} "
                                        f"function-start word(s)", True))
        else:
            counts["coincidental words"] += len(inner)
        run.clear()

    lo = min((f.addr for f in ext.list), default=0)
    hi = max((f.end for f in ext.list), default=0)
    for addr in sorted(unit.words):
        w = unit.words[addr]
        g = None
        if addr not in covered and not addr & 3 and not w & 3 and lo <= w < hi:
            g = ext.at(w)
        if g is None or not g.game:
            if run:
                close_run()
            continue
        if run and (run[-1][0] != addr - 4 or addr in unit.objects):
            close_run()
        run.append((addr, w, g, ext.is_start(w)))
    if run:
        close_run()
    return findings, counts


# --- the allowlist and the alias lines ---------------------------------------------------------------------------------------------

def load_sites(path):
    import yaml
    try:
        doc = yaml.safe_load(Path(path).read_text())
    except OSError as e:
        raise InputError(f"{path}: {e.strerror}") from None
    sites = (doc or {}).get("sites")
    if not isinstance(sites, list):
        raise InputError(f"{path}: no `sites:` list")
    seen = set()
    for s in sites:
        if not isinstance(s, dict) or set(s) - SITE_KEYS:
            raise InputError(f"{path}: a site has unknown keys {sorted(set(s) - SITE_KEYS) if isinstance(s, dict) else s!r}")
        for k in ("id", "unit", "file", "entry", "owner", "offset", "size", "pc"):
            if k not in s:
                raise InputError(f"{path}: site {s.get('id', '?')} lacks `{k}`")
        if s["pc"] not in ("STOP", "FORWARD") or (s["pc"] == "FORWARD") != ("target" in s):
            raise InputError(f"{path}: site {s['id']}: `pc` is STOP, or FORWARD with a `target`")
        if (s["unit"], s["entry"]) in seen:
            raise InputError(f"{path}: site {s['id']}: {s['unit']} {s['entry']} is listed twice")
        seen.add((s["unit"], s["entry"]))
    return sites


def number(text):
    try:
        return int(text, 0)
    except ValueError:
        return None


def strip_comments(text):
    """`text` with every comment blanked (same length, same lines); string and character literals are kept."""
    return LEX_RE.sub(lambda m: m.group(0) if m.group(0)[0] in "\"'" else re.sub(r"[^\n]", " ", m.group(0)), text)


def invocation_text(text, pos, limit=120):
    """The source text of the use that starts at `pos`, for a message: up to its closing parenthesis or the end of its line."""
    m = re.compile(r"\s*\(").match(text, pos + len("PS1_ENTRY_ALIAS"))
    end = text.find("\n", pos) if not m else m.end()
    depth = 1 if m else 0
    while depth and end < len(text):
        depth += {"(": 1, ")": -1}.get(text[end], 0)
        end += 1
    snippet = " ".join(text[pos:end if end >= 0 else len(text)].split())
    return snippet if len(snippet) <= limit else snippet[:limit] + " ..."


def scan_aliases(unit, file, text):
    """Every use of the word PS1_ENTRY_ALIAS in a C file's text (comments removed): (aliases [Alias], failures [(kind, text)]).
    A use in the one spelling ARGS_RE reads is an Alias (an offset or size word that is not a number is None there: a bounds
    failure); any other use is an `unparsed-alias` failure, never skipped."""
    aliases, failures = [], []
    code = strip_comments(text)
    for t in TOKEN_RE.finditer(code):
        m = ARGS_RE.match(code, t.end())
        if m:
            aliases.append(Alias(unit, file, m.group(1), m.group(2), number(m.group(3)), number(m.group(4)),
                                 "STOP" if m.group(5) == "STOP" else "FORWARD", m.group(6)))
        else:
            failures.append(("unparsed-alias", f"{unit} {file}:{code.count(chr(10), 0, t.start()) + 1}: "
                             f"`{invocation_text(code, t.start())}` is not PS1_ENTRY_ALIAS(name, owner, offset, size, STOP | "
                             f"FORWARD(target)) with single-word arguments (offset and size plain numbers): the lint cannot "
                             f"check it ([M42]); write the numbers out"))
    return aliases, failures


def source_aliases(unit, file, text):
    """The PS1_ENTRY_ALIAS lines of a C file's text that `scan_aliases` reads (its failures are `run`'s to report)."""
    return scan_aliases(unit, file, text)[0]


def stray_alias_uses(project, scanned):
    """`unparsed-alias` failures for the word PS1_ENTRY_ALIAS (comments apart) in a file under src/ or include/ that the source scan
    does not read: any file but the C files of the matching build (`scanned`, repo-relative) and the macro's own header. A wrapper
    macro in a header, or a line in a file the matching build does not compile, would otherwise go unchecked."""
    project, scanned, out = Path(project), set(scanned) | {ALIAS_HEADER}, []
    for top in SCAN_DIRS:
        for path in sorted((project / top).rglob("*")):
            rel = path.relative_to(project).as_posix()
            if rel in scanned or not path.is_file() or b"PS1_ENTRY_ALIAS" not in path.read_bytes():
                continue
            code = strip_comments(path.read_text(errors="replace"))
            for t in TOKEN_RE.finditer(code):
                out.append(("unparsed-alias", f"{rel}:{code.count(chr(10), 0, t.start()) + 1}: `{invocation_text(code, t.start())}`"
                            f": PS1_ENTRY_ALIAS outside a C file of the matching build (the lint reads the line only there; "
                            f"{ALIAS_HEADER} alone defines it)"))
    return out


def split_symbol(entry, symbols_text):
    """The split's address of a symbol: its line in the unit's symbols file, else the address in a default `func_<hex>` name."""
    m = re.search(rf"^{re.escape(entry)}\s*=\s*(0x[0-9A-Fa-f]+)\s*;", symbols_text or "", re.M)
    if m:
        return int(m.group(1), 16)
    m = re.fullmatch(r"func_([0-9A-Fa-f]{8})", entry)
    return int(m.group(1), 16) if m else None


def check_alias(alias, site, unit, c_funcs, split_addr):
    """The [M42] failures of one alias line against its allowlist row and the built ELF: [(kind, text)]. `c_funcs`: the names the
    alias's C file defines as plain C in the matching build (None: not checked); `split_addr`: the split's address of the entry."""
    out = []
    tag = f"{alias.unit} {alias.file}: PS1_ENTRY_ALIAS({alias.alias}, ...)"
    want = (site["owner"], site["offset"], site["size"], site["pc"], site.get("target"))
    got = (alias.owner, alias.offset, alias.size, alias.pc, alias.target)
    if got != want:
        out.append(("alias-mismatch", f"{tag}: the line says owner {got[0]}, offset {got[1]}, size {got[2]}, {got[3]}"
                    + (f"({got[4]})" if got[4] else "") + f"; site {site['id']} says owner {want[0]}, offset {want[1]}, size "
                    f"{want[2]}, {want[3]}" + (f"({want[4]})" if want[4] else "")))
    if alias.file != site["file"]:
        out.append(("alias-mismatch", f"{tag}: the line is in {alias.file}; site {site['id']} says {site['file']}"))
    if alias.offset is None or alias.size is None:
        out.append(("bounds", f"{tag}: offset and size must be plain numbers"))
        return out
    by_name = {}
    for f in unit.funcs:
        by_name.setdefault(f.name, f)
    owner, sym = by_name.get(alias.owner), by_name.get(alias.alias)
    target = by_name.get(alias.target) if alias.target else None
    if owner is None:
        out.append(("bounds", f"{tag}: the owner {alias.owner} is no function symbol of {unit.name}.elf"))
        return out
    if sym is None:
        out.append(("bounds", f"{tag}: {unit.name}.elf has no function symbol {alias.alias}"))
        return out
    for role, name in (("owner", alias.owner), ("target", alias.target)):
        if name and c_funcs is not None and name not in c_funcs:
            out.append(("bounds", f"{tag}: the {role} {name} is not plain C in {alias.file} (matching build)"))
    if not (0 <= alias.offset < owner.size):
        out.append(("bounds", f"{tag}: offset {alias.offset} is outside the owner ({alias.owner}, {owner.size} B)"))
    if alias.offset % 4:
        out.append(("bounds", f"{tag}: offset {alias.offset} is not a multiple of 4"))
    if alias.pc == "STOP":
        if alias.offset + alias.size > owner.size:
            out.append(("bounds", f"{tag}: form (i) needs offset + size <= sizeof(owner): {alias.offset} + {alias.size} > "
                        f"{owner.size} ({alias.owner})"))
    else:
        if target is None:
            out.append(("bounds", f"{tag}: the target {alias.target} is no function symbol of {unit.name}.elf"))
        else:
            if alias.offset + alias.size <= owner.size:
                out.append(("bounds", f"{tag}: FORWARD is form (ii) only, but the alias lies inside its owner ({alias.offset} + "
                            f"{alias.size} <= {owner.size}): form (i) takes STOP"))
            if target.addr != owner.end:
                out.append(("bounds", f"{tag}: the target {alias.target} (0x{target.addr:08X}) does not start at the owner's "
                            f"end (0x{owner.end:08X})"))
            if alias.offset + alias.size != owner.size + target.size:
                out.append(("bounds", f"{tag}: form (ii) needs offset + size == sizeof(owner) + sizeof(target): {alias.offset} "
                            f"+ {alias.size} != {owner.size} + {target.size}"))
            bad = [a for a in range(owner.addr + alias.offset, owner.end, 4) if unit.words.get(a) != NOP]
            if 0 <= alias.offset < owner.size and bad:
                out.append(("bounds", f"{tag}: the owner's word at 0x{bad[0]:08X} ({alias.owner} + {bad[0] - owner.addr}) is "
                            f"not a nop: form (ii) needs a nop-only prefix"))
    if sym.addr != owner.addr + alias.offset:
        out.append(("bounds", f"{tag}: the symbol is at 0x{sym.addr:08X}, not owner + offset (0x{owner.addr + alias.offset:08X})"))
    if split_addr is None:
        out.append(("split-mismatch", f"{tag}: the split has no symbol {alias.alias} (no line in the symbols file, no func_ "
                    f"address name)"))
    elif sym.addr != split_addr or sym.size != site["size"]:
        out.append(("split-mismatch", f"{tag}: the alias is 0x{sym.addr:08X} / {sym.size} B; the split's symbol is "
                    f"0x{split_addr:08X} / {site['size']} B"))
    return out


def check(units, sites, aliases, c_funcs=None, split_addrs=None, unparsed=()):
    """The whole check on plain data. `units`: {name: Unit}; `sites`: the allowlist rows; `aliases`: [Alias] (every line found);
    `c_funcs`: {(unit, file): set of plain-C names} (missing key: not checked); `split_addrs`: {(unit, entry): address};
    `unparsed`: the source scan's own failures (`scan_aliases`, `stray_alias_uses`), reported first.
    Returns (failures [(kind, text)], site states {id: (state, detail)}, findings [Finding], counts {unit: counts})."""
    failures, states, all_findings, all_counts = list(unparsed), {}, [], {}
    c_funcs, split_addrs = c_funcs or {}, split_addrs or {}
    site_of = {(s["unit"], s["entry"]): s for s in sites}
    alias_of = {}
    for a in aliases:
        if a.key() in alias_of:
            failures.append(("alias-mismatch", f"{a.unit} {a.file}: PS1_ENTRY_ALIAS({a.alias}, ...) appears twice"))
        alias_of[a.key()] = a
        if a.key() not in site_of:
            failures.append(("unlisted-alias", f"{a.unit} {a.file}: PS1_ENTRY_ALIAS({a.alias}, {a.owner}, {a.offset}, {a.size}, "
                             f"...) is on no row of the allowlist ([M42]: listed sites only)"))
    used = {s["id"]: 0 for s in sites}
    for name in sorted(units):
        unit = units[name]
        declared = {a.alias for a in aliases if a.unit == name and a.key() in site_of}
        findings, counts = sweep(unit, declared)
        all_counts[name] = counts
        for f in findings:
            all_findings.append(f)
            if not f.game:
                continue
            owner_site = None
            for s in sites:
                names = {s["entry"], s["owner"], s.get("target")}
                if s["unit"] == name and f.dst in names and (f.src is None or f.src in names):
                    owner_site = s
                    break
            if owner_site is None:
                failures.append(("new-dual-entry", f"{name}: {f.kind}: {f.text} (on no allowlist row)"))
            else:
                used[owner_site["id"]] += 1
                f.text += f" [{owner_site['id']}]"
    for s in sites:
        key = (s["unit"], s["entry"])
        unit = units.get(s["unit"])
        if unit is None:
            failures.append(("stale-site", f"site {s['id']}: no ELF for unit {s['unit']}"))
            continue
        split_addr = split_addrs.get(key)
        if key in alias_of:
            a = alias_of[key]
            errs = check_alias(a, s, unit, c_funcs.get((a.unit, a.file)), split_addr)
            failures.extend(errs)
            form = "(i) inside" if a.pc == "STOP" else "(ii) shared prefix"
            states[s["id"]] = ("live", f"PS1_ENTRY_ALIAS({a.alias}, {a.owner}, {a.offset}, {a.size}, {a.pc}"
                               + (f"({a.target})" if a.target else "") + f"), form {form}"
                               + (f", {len(errs)} failure(s)" if errs else ", bounds hold"))
            continue
        sym = next((f for f in unit.funcs if f.name == s["entry"]), None)
        if sym is None:
            failures.append(("stale-site", f"site {s['id']}: pending, but {s['unit']}.elf has no function symbol {s['entry']}"))
            continue
        if split_addr is not None and (sym.addr, sym.size) != (split_addr, s["size"]):
            failures.append(("split-mismatch", f"site {s['id']}: {s['entry']} is 0x{sym.addr:08X} / {sym.size} B in the ELF; "
                             f"the row and the split say 0x{split_addr:08X} / {s['size']} B"))
        if not used[s["id"]]:
            failures.append(("stale-site", f"site {s['id']}: pending, but no sweep finding belongs to it (fix or remove the row)"))
        states[s["id"]] = ("pending", f"no PS1_ENTRY_ALIAS line yet; split symbol {s['entry']} 0x{sym.addr:08X} / {sym.size} B; "
                           f"{used[s['id']]} sweep finding(s)")
    return failures, states, all_findings, all_counts


def pending_forward_entries(unit, sites, aliases):
    """{address: entry name} for the pending FORWARD sites of `unit` (a Unit): the address right after the entry's leading `nop`s,
    where the function the entry forwards to really starts. Until the promotion gives that address a symbol of its own (the
    target), a stored code pointer to it means the entry's function; tools/pc/closure.py adds these to the overlay's R4 table.
    A live site (its PS1_ENTRY_ALIAS line is in `aliases`) needs none: the target is a function symbol."""
    live = {a.key() for a in aliases}
    out = {}
    for s in sites:
        if s["unit"] != unit.name or s["pc"] != "FORWARD" or (s["unit"], s["entry"]) in live:
            continue
        sym = next((f for f in unit.funcs if f.name == s["entry"]), None)
        if sym is None:
            continue
        addr = sym.addr
        while addr < sym.end and unit.words.get(addr) == NOP:
            addr += 4
        if sym.addr < addr < sym.end:
            out[addr] = s["entry"]
    return out


def r4_entries(root, version, link, elf):
    """`pending_forward_entries` of one link unit of the tree `root`, read from its allowlist, sources and ELF `elf`; {} when the
    tree has no allowlist or the unit no FORWARD site."""
    root = Path(root)
    path = root / "config" / f"dualentry.{version}.yaml"
    if not path.is_file():
        return {}
    sites = [s for s in load_sites(path) if s["unit"] == link and s["pc"] == "FORWARD"]
    if not sites:
        return {}
    aliases = []
    for src in sorted({s["file"] for s in sites}):
        if (root / src).is_file():
            aliases.extend(source_aliases(link, src, (root / src).read_text(errors="replace")))
    funcs, words, objects = read_elf(elf, ())
    return pending_forward_entries(Unit(link, funcs, words, (), objects), sites, aliases)


# --- reading the build -------------------------------------------------------------------------------------------------------------

def elf_tables(data):
    """(sections [(type, flags, addr, offset, size, link)], function symbols [(name, value, size, shndx)], data symbols' start
    addresses) of an ELF32 little-endian file's bytes. Read by hand: pyelftools takes a minute over the 275 files of a build, this a second."""
    if len(data) < 0x34 or data[:6] != b"\x7fELF\x01\x01":
        raise InputError("not an ELF32 little-endian file")
    shoff, = struct.unpack_from("<I", data, 0x20)
    shentsize, shnum, _ = struct.unpack_from("<HHH", data, 0x2E)
    if shentsize < 40 or shoff + shnum * shentsize > len(data):
        raise InputError("truncated ELF section header table")
    secs = []
    entsizes = []
    for i in range(shnum):
        _, typ, flags, addr, off, size, link, _, _, entsize = struct.unpack_from("<10I", data, shoff + i * shentsize)
        secs.append((typ, flags, addr, off, size, link))
        entsizes.append(entsize)
    syms, objects = [], set()
    for (typ, _, _, off, size, link), entsize in zip(secs, entsizes):
        if typ != 2:                                     # SHT_SYMTAB
            continue
        if entsize != 16:
            raise InputError(f"invalid .symtab entsize {entsize} (expected 16)")
        if off + size > len(data):
            raise InputError("truncated .symtab")
        if size % 16 != 0:
            raise InputError(f"partial .symtab record (size {size} is not a multiple of 16)")
        if link >= len(secs):
            raise InputError(f"invalid .symtab sh_link {link}")
        stroff = secs[link][3]
        for name, value, ssize, info, _, shndx in struct.iter_unpack("<IIIBBH", data[off:off + size]):
            if info & 15 == 2 and ssize:                 # STT_FUNC with a size
                end = data.index(b"\0", stroff + name)
                syms.append((data[stroff + name:end].decode(), value, ssize, shndx))
            elif info & 15 == 1 and shndx not in (0, 0xFFF1):    # STT_OBJECT in a section: a data symbol's start
                objects.add(value)
    return secs, syms, objects


def read_elf(path, game_names):
    """(funcs, words, objects) of a linked ELF: every sized function symbol (game=True when its name is in `game_names`), every
    word of the loaded sections, and the data symbols' start addresses."""
    data = Path(path).read_bytes()
    secs, syms, objects = elf_tables(data)
    words = {}
    for typ, flags, addr, off, size, _ in secs:
        if typ != 1 or not flags & 2 or addr & 3:        # SHT_PROGBITS, SHF_ALLOC
            continue
        n = size // 4
        words.update(zip(range(addr, addr + 4 * n, 4), struct.unpack_from(f"<{n}I", data, off)))
    funcs, seen = [], set()
    for name, value, size, shndx in syms:
        if shndx in (0, 0xFFF1) or (name, value) in seen:    # undefined, absolute (another ELF's symbol)
            continue
        seen.add((name, value))
        funcs.append(Func(name, value, size, name in game_names))
    return funcs, words, objects


def object_function_names(path):
    return {name for name, _, _, _ in elf_tables(Path(path).read_bytes())[1]}


def elf_path(build, link):
    return build / f"{link}.elf" if link in ("main", "logo") else build / "ovl" / f"{link}.elf"


def symbols_file(version, link):
    return ROOT / "config" / (f"symbols.{version}.{link}.txt" if link in ("main", "logo") else f"symbols.{version}.ovl.{link}.txt")


def load_build(version, project=ROOT):
    """(units {name: Unit}, sources {link: [C file]}) of the built tree, from objdiff.json's unit list (configure.py)."""
    import progress
    project = Path(project)
    build = project / "build" / version
    per_link = {}
    for u in progress.load_units(project):
        per_link.setdefault(u["name"].split("/")[0], []).append(u)
    units, sources = {}, {}
    main_funcs = None
    for link in sorted(per_link, key=lambda n: (n != "main", n)):
        path = elf_path(build, link)
        if not path.is_file():
            raise InputError(f"{path} is missing (run `make`)")
        names = set()
        for u in per_link[link]:
            obj = build_object(project, build, link, u["source"])
            if not obj.is_file():
                raise InputError(f"{obj} is missing (run `make`)")
            names |= object_function_names(obj)
        funcs, words, objects = read_elf(path, names)
        if link == "main":
            main_funcs = funcs
        units[link] = Unit(link, funcs, words, () if link in ("main", "logo") else (main_funcs or ()), objects)
        sources[link] = [u["source"] for u in per_link[link]]
    return units, sources


def build_object(project, build, link, source):
    sub = build / link if link in ("main", "logo") else build / "ovl" / link
    return sub / f"{source}.o"


def plain_c_functions(source, link, version):
    """The names `source` defines as plain C in the matching build (tools/progress.py's scan of the real cpp output)."""
    import progress
    tiers = progress.classify_source(source, progress.unit_cpp_flags(f"{link}/x", source, version), ROOT)
    return {n for n, t in tiers.items() if t == "matching"}


def run(version="us", list_all=False, quiet=False, out=sys.stdout):
    sites = load_sites(ROOT / "config" / f"dualentry.{version}.yaml")
    units, sources = load_build(version)
    aliases, c_funcs, split_addrs, unparsed = [], {}, {}, []
    for link, files in sources.items():
        for src in files:
            text = (ROOT / src).read_text(errors="replace")
            if "PS1_ENTRY_ALIAS" not in text:
                continue
            found, bad = scan_aliases(link, src, text)
            unparsed.extend(bad)
            if found:
                aliases.extend(found)
                c_funcs[(link, src)] = plain_c_functions(src, link, version)
    for s in sites:
        sf = symbols_file(version, s["unit"])
        split_addrs[(s["unit"], s["entry"])] = split_symbol(s["entry"], sf.read_text() if sf.is_file() else "")
    unparsed.extend(stray_alias_uses(ROOT, {src for files in sources.values() for src in files}))
    failures, states, findings, counts = check(units, sites, aliases, c_funcs, split_addrs, unparsed)
    game = [f for f in findings if f.game]
    lib = len(findings) - len(game)
    if list_all:
        for f in findings:
            print(f"dualentry: {'game' if f.game else 'library'} {f.unit}: {f.kind}: {f.text}", file=out)
    if not quiet:
        total = {k: sum(c[k] for c in counts.values()) for k in ("functions", "game functions", "tail jumps", "coincidental words")}
        print(f"dualentry: {len(units)} ELFs, {total['game functions']} game functions of {total['functions']}; sweep findings: "
              f"{len(game)} in game code, {lib} in library code (not counted); {total['tail jumps']} jump(s) to a function start, "
              f"{total['coincidental words']} interior word(s) outside a handler table (not counted)", file=out)
        for s in sites:
            if s["id"] in states:
                state, detail = states[s["id"]]
                print(f"dualentry: {s['id']} {s['unit']} {s['entry']}: {state}: {detail}", file=out)
    for kind, text in failures:
        print(f"dualentry: FAIL {kind}: {text}", file=out)
    live = sum(1 for st, _ in states.values() if st == "live")
    print(f"dualentry: {len(sites)} site(s) ({live} live, {len(states) - live} pending), {len(aliases)} PS1_ENTRY_ALIAS line(s), "
          f"{len(failures)} failure(s)", file=out)
    return 1 if failures else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--version", default="us")
    ap.add_argument("--list", action="store_true", help="print every sweep finding")
    ap.add_argument("--quiet", action="store_true", help="print the failures and the last line only")
    args = ap.parse_args(argv)
    try:
        return run(args.version, args.list, args.quiet)
    except InputError as e:
        print(f"dualentry: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())

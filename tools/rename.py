#!/usr/bin/env python3
"""Rename a function, a global or a C file through every consumer the repository has (docs/naming.md).

    tools/rename.py func OLD NEW --unit main [--dry-run]
    tools/rename.py func OLD NEW --unit st0a:func_80110A0C --unit st0b:func_801101EC   (a family: one NEW, an OLD per unit)
    tools/rename.py data OLD NEW --unit main [--dry-run]
    tools/rename.py file OLD_STEM NEW_STEM --unit main [--dry-run]
    tools/rename.py batch FILE [--dry-run]        (one `func|data|file ...` command per line, `#` comments)

`func` / `data` ("Renaming a symbol" in docs/naming.md): the unit's symbols file gets the line (a `func_XXXXXXXX` / `D_XXXXXXXX` name
gets its line added at the address in the name; a name that already has one is renamed in place, attributes kept), and the name
is replaced in every consumer: C (`INCLUDE_ASM` lines, `__wrap_` / `__real_` / `ft_*_` derived identifiers: a name is replaced
wherever no letter or digit touches it), `include/`, `src/pc/` (a test file named after the function moves with it),
`tools/pc/`, `tests/`, `config/*.yaml` (`pc_native_data.yaml`, `pc_lint_acknowledged.yaml`, `wrapper_sigs.yaml`), the docs.
A MAIN name is global (main's symbols are visible to every overlay): every file is searched. A LOGO or overlay name is local to its
unit: its own source directory is rewritten in full, and everywhere else only the forms that carry the unit (`st05:func_X`,
`st05__func_X`, `st05_func_X`, `st05 func_X`, a `src/pc` file named `st05_...`); any other mention of a local name is listed for
review (it may be another overlay's function of the same address). A function still `INCLUDE_ASM` is refused (it keeps `func_`
until it is C, docs/naming.md) unless `--allow-asm`. `NEW` must not exist in the unit's scope yet (rerun after a merge is fine:
a symbols line that already says NEW is accepted and the consumers are swept again).

`file` ("File names" in docs/naming.md): `git mv src/<dir>/OLD.c NEW.c`, the splat `c` and `.rodata` rows of the unit's yaml, the
`INCLUDE_ASM` / `INCLUDE_RODATA` folder strings, `config/compilers.yaml`, the two acknowledgement files (the key is renamed and
the unit's block stays sorted, as their generators write it), `tools/pc/configure_pc.py` and every other file that names the path,
the object, the unit (`main/OLD`) or, for a stem with a digit or an underscore, the bare stem; the docs. `docs/naming.md` rows
are written by hand.

`--dry-run` prints every edit and writes nothing. A real run ends with a search for the old name / stem over the tracked files
(history excluded: `handoffs/`, `.team/`, `HANDOFF.md`, `docs/progress.csv`; a line that holds `rename:keep`, a doc row recording an old
name, is never rewritten and never counted); a live consumer left is an error.
Exit 0 done (or dry run), 1 a consumer was left, 2 refused (nothing written), 3 done but lines of a local name need review.
After a real run: `make`, `make check`, `make expected`, `make pc-check`, `make pc-test`.
"""
import argparse
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VERSION = "us"

KEEP = "rename:keep"        # a line holding this marker (a doc table row that records an old name) is never rewritten and never a leftover
HISTORY = ("handoffs/", ".team/", "HANDOFF.md", "docs/progress.csv")
TEXT_SUFFIXES = {".c", ".h", ".py", ".yaml", ".yml", ".md", ".txt", ".lua", ".sh", ".s", ".ld", ".json", ".cfg", ".toml", ".ini", ".in"}
SKIP_DIRS = {".git", "asm", "build", "expected", "extract", "assets", "disks", "bin", ".venv", "__pycache__", ".pytest_cache", "asm-differ",
             "decomp-permuter", "maspsx", "mkpsxiso", "psyq", "node_modules"}
OVERLAY_ID = re.compile(r"^(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)$")
SYMLINE = re.compile(r"^(?P<lead>\s*)(?P<name>\w+)(?P<mid>\s*=\s*)(?P<addr>0[xX][0-9A-Fa-f]+)(?P<rest>\s*;.*)$")
AUTONAME = re.compile(r"^(?:func|D)_([0-9A-F]{8})$")
GENERIC_STEM = re.compile(r"^[A-Za-z]+$")        # `text`, `main`, `game`: never replaced as a bare token


class RenameError(Exception):
    """A precondition failed: nothing has been written."""


class Unit:
    def __init__(self, uid):
        self.id = uid
        if uid == "main":
            self.kind, self.src_dir = "main", "src/main"
            self.symbols = f"config/symbols.{VERSION}.main.txt"
            self.psyq = f"config/symbols.{VERSION}.main.psyq.txt"
            self.splat = f"config/splat.{VERSION}.main.yaml"
        elif uid == "logo":
            self.kind, self.src_dir = "logo", "src/logo"
            self.symbols = f"config/symbols.{VERSION}.logo.txt"
            self.psyq = f"config/symbols.{VERSION}.logo.psyq.txt"
            self.splat = f"config/splat.{VERSION}.logo.yaml"
        elif OVERLAY_ID.match(uid):
            self.kind, self.src_dir = "ovl", f"src/ovl/{uid}"
            self.symbols = f"config/symbols.{VERSION}.ovl.{uid}.txt"
            self.psyq = None
            self.splat = f"config/splat.{VERSION}.ovl.{uid}.yaml"
        else:
            raise RenameError(f"unknown unit `{uid}` (main, logo, st00..st1e, shl_02..shl_0d, support)")

    @property
    def is_global(self):
        return self.kind == "main"

    def visible_symbol_files(self):
        """The symbol files the unit's splat yaml lists (an overlay sees main's too)."""
        files = []
        if self.kind == "ovl":
            files += [f"config/symbols.{VERSION}.main.psyq.txt", f"config/symbols.{VERSION}.main.txt"]
        elif self.psyq:
            files.append(self.psyq)
        files.append(self.symbols)
        return files


# ---------------------------------------------------------------------------------------------------- the file system

class Tree:
    """The repository under `root`: tracked text files (git when there is a repository, else a walk) and the pending edits."""

    def __init__(self, root):
        self.root = Path(root)
        self.edits = {}         # rel path -> new text
        self.moves = []         # (old rel, new rel)
        self._files = None
        self._text = {}

    def files(self):
        if self._files is None:
            out = None
            if (self.root / ".git").exists():
                r = subprocess.run(["git", "-C", str(self.root), "ls-files", "-z"], capture_output=True)
                if r.returncode == 0:
                    out = [p for p in r.stdout.decode().split("\0") if p]
            if out is None:
                out = []
                for p in sorted(self.root.rglob("*")):
                    rel = p.relative_to(self.root)
                    if p.is_file() and not (set(rel.parts[:-1]) & SKIP_DIRS):
                        out.append(rel.as_posix())
            self._files = [p for p in out if (self.root / p).is_file() and not (set(Path(p).parts[:-1]) & SKIP_DIRS)]
        return self._files

    def read(self, rel):
        """The text of `rel` (the pending edit if any), or None for a binary / unreadable / large file."""
        if rel in self.edits:
            return self.edits[rel]
        if rel not in self._text:
            p = self.root / rel
            text = None
            if (p.suffix in TEXT_SUFFIXES or p.name in ("Makefile", "pytest.ini")) and p.stat().st_size < 4_000_000:
                try:
                    text = p.read_text()
                except (UnicodeDecodeError, OSError):
                    text = None
            self._text[rel] = text
        return self._text[rel]

    def set(self, rel, text):
        self.edits[rel] = text

    def is_history(self, rel):
        return rel.startswith(HISTORY) or rel in HISTORY

    def apply(self):
        for old, new in self.moves:
            dst = self.root / new
            dst.parent.mkdir(parents=True, exist_ok=True)
            tracked = (self.root / ".git").exists() and subprocess.run(
                ["git", "-C", str(self.root), "ls-files", "--error-unmatch", old], capture_output=True).returncode == 0
            if tracked:
                subprocess.run(["git", "-C", str(self.root), "mv", old, new], check=True)
            else:
                shutil.move(str(self.root / old), str(dst))
        moved = dict(self.moves)
        for rel, text in self.edits.items():
            (self.root / moved.get(rel, rel)).write_text(text)


def replace_in_lines(text, pattern, repl):
    """(new text, [(line number, new line)]) of `pattern.sub(repl, line)` per line."""
    out, changed = [], []
    for n, line in enumerate(text.split("\n"), 1):
        new = line if KEEP in line else pattern.sub(repl, line)
        if new != line:
            changed.append((n, new))
        out.append(new)
    return "\n".join(out), changed


class Report:
    def __init__(self):
        self.lines = []
        self.review = []

    def note(self, s):
        self.lines.append(s)

    def edit(self, rel, changed):
        for n, line in changed:
            self.lines.append(f"  {rel}:{n}: {line.strip()[:170]}")

    def flush(self, out):
        for s in self.lines:
            print(s, file=out)


# ------------------------------------------------------------------------------------------------------ symbol names

def name_re(name):
    """`name` wherever no letter or digit touches it (an underscore may: `__wrap_func_X`, `ft_hook_func_X`, `func_X_dbl`)."""
    return re.compile(r"(?<![A-Za-z0-9])" + re.escape(name) + r"(?![A-Za-z0-9])")


def qualified_re(uid, name):
    """`name` after a unit id: `st05:func_X`, `st05__func_X`, `st05_func_X`, `st05 func_X`, `st05's func_X`; group 1 is the prefix."""
    return re.compile(r"(?<![A-Za-z0-9])(" + re.escape(uid) + r"(?:'s |[:_ ]{1,2}))" + re.escape(name) + r"(?![A-Za-z0-9])")


def parse_symbols(text):
    """{name: (address int, line text)} of a symbols file's text."""
    out = {}
    for line in text.split("\n"):
        m = SYMLINE.match(line)
        if m:
            out[m["name"]] = (int(m["addr"], 16), line)
    return out


def symbol_edit(tree, unit, kind, old, new, address, report):
    """Edit the unit's symbols file; returns (address, was_already_new)."""
    path = unit.symbols
    text = tree.read(path)
    if text is None:
        raise RenameError(f"{path} is missing")
    mine = parse_symbols(text)
    visible = {}
    for f in unit.visible_symbol_files():
        t = tree.read(f)
        if t:
            for n, (a, _) in parse_symbols(t).items():
                visible[n] = a
    if old in mine:
        address = mine[old][0] if address is None else address
    else:
        m = AUTONAME.match(old)
        if address is None:
            if not m:
                raise RenameError(f"`{old}` has no line in {path} and no address in its name: give --address")
            address = int(m.group(1), 16)
        if old in visible and old not in mine:
            raise RenameError(f"`{old}` is defined in another symbols file the unit sees, not in {path}: rename it for that unit")
    if new in visible and visible[new] != address:
        raise RenameError(f"`{new}` already names address 0x{visible[new]:08X} in the unit's symbols; `{old}` is 0x{address:08X}")
    for n, a in visible.items():
        if a == address and n not in (old, new) and not AUTONAME.match(n):
            raise RenameError(f"address 0x{address:08X} already has the name `{n}` in the unit's symbols")
    already = new in mine and mine[new][0] == address and old not in mine
    lines = text.split("\n")
    if old in mine:
        for i, line in enumerate(lines):
            m = SYMLINE.match(line)
            if m and m["name"] == old:
                lines[i] = m["lead"] + new + m["mid"] + m["addr"] + m["rest"]
                report.note(f"  {path}: `{old}` -> `{new}`")
                break
        tree.set(path, "\n".join(lines))
    elif not already:
        add = f"{new} = 0x{address:08X};" + (" // type:func" if kind == "func" else "")
        if lines and lines[-1] == "":
            lines.insert(len(lines) - 1, add)
        else:
            lines.append(add)
        tree.set(path, "\n".join(lines))
        report.note(f"  {path}: add `{add}`")
    else:
        report.note(f"  {path}: already has `{new}`")
    return address, already


def functest_moves(tree, unit, old, new, report):
    """src/pc/functest files named after the symbol move with it (for a local name only those prefixed with the unit id)."""
    rx = name_re(old)
    for rel in tree.files():
        if not rel.startswith("src/pc/") or "/" in rel[len("src/pc/"):].rsplit("/", 1)[-1]:
            continue
        base = rel.rsplit("/", 1)[-1]
        if not rx.search(base):
            continue
        if not unit.is_global and not re.match(re.escape(unit.id) + r"_", base):
            continue
        dst = rx.sub(new, rel)
        if (tree.root / dst).exists():
            raise RenameError(f"{dst} exists already (the test file of `{old}` would move onto it)")
        tree.moves.append((rel, dst))
        report.note(f"  git mv {rel} {dst}")


def rename_symbol(tree, kind, old, new, unit, address, allow_asm, report):
    if not re.fullmatch(r"[A-Za-z_]\w*", new):
        raise RenameError(f"`{new}` is not a C identifier")
    if old == new:
        raise RenameError("old and new names are the same")
    src_prefix = unit.src_dir + "/"
    # the C of the unit: the definition and the INCLUDE_ASM check
    unit_c = [f for f in tree.files() if f.startswith(src_prefix) and f.endswith((".c", ".h"))]
    inc = re.compile(r"INCLUDE_ASM\(\s*\"[^\"]*\"\s*,\s*" + re.escape(old) + r"\s*\)")
    asm_in = [f for f in unit_c if (tree.read(f) and inc.search(tree.read(f)))]
    if kind == "func" and asm_in and not allow_asm:
        raise RenameError(f"`{old}` is still INCLUDE_ASM in {asm_in[0]}: it keeps its func_ name until it is C (docs/naming.md); --allow-asm to override")
    newrx = name_re(new)
    scope_files = unit_c if not unit.is_global else [f for f in tree.files() if f.startswith(("src/", "include/")) and not f.startswith("src/logo/")]
    clash = [f for f in scope_files if tree.read(f) and newrx.search(tree.read(f))]
    sym_text = tree.read(unit.symbols) or ""
    if clash and not (new in parse_symbols(sym_text)):
        raise RenameError(f"`{new}` is already used in {clash[0]}" + (f" (+{len(clash) - 1} more)" if len(clash) > 1 else ""))
    present = [f for f in unit_c if tree.read(f) and name_re(old).search(tree.read(f))]
    if not present:
        report.note(f"  note: `{old}` does not occur in the C of {unit.id}: only the symbols file changes")
    address, already = symbol_edit(tree, unit, kind, old, new, address, report)
    if kind == "func":
        vis = parse_symbols(sym_text)
        # a `data` rename of a function symbol (or the reverse) is almost certainly a mistake
        if old in vis and ("type:func" in vis[old][1]) is False and not AUTONAME.match(old) and kind == "func":
            report.note(f"  note: `{old}` has no type:func in {unit.symbols}")
    functest_moves(tree, unit, old, new, report)
    rx = name_re(old)
    for rel in tree.files():
        if rel == unit.symbols or tree.is_history(rel):
            continue
        if rel == "docs/naming.md":
            continue
        text = tree.read(rel)
        if text is None:
            continue
        in_unit = rel.startswith(src_prefix)
        if unit.is_global:
            in_scope = not rel.startswith("src/logo/")        # LOGO is its own link unit with its own symbols
        else:
            in_scope = in_unit or (rel.startswith("src/pc/") and rel.rsplit("/", 1)[-1].startswith(unit.id + "_"))
        if rel in (unit.psyq,):
            continue
        if in_scope:
            if not rx.search(text):
                continue
            new_text, changed = replace_in_lines(text, rx, new)
        else:
            q = qualified_re(unit.id, old)
            if not q.search(text):
                if not unit.is_global and rx.search(text) and rel.startswith(("src/", "include/", "tools/", "tests/", "config/", "docs/")) \
                        and not rel.startswith(("src/ovl/", "config/symbols")):
                    report.review.append(rel)
                continue
            new_text, changed = replace_in_lines(text, q, lambda m: m.group(1) + new)
            if not unit.is_global and rx.search(new_text) and not rel.startswith("src/ovl/"):
                report.review.append(rel)
        tree.set(rel, new_text)
        report.edit(rel, changed)
    return address


def leftovers_symbol(tree, old, unit):
    """Files / lines that still hold the old name after the edits (the live consumers)."""
    rx = name_re(old)
    found = []
    for rel in tree.files():
        if tree.is_history(rel) or rel == "docs/naming.md" or rel == unit.psyq:
            continue
        in_scope = (unit.is_global and not rel.startswith("src/logo/")) or rel.startswith(unit.src_dir + "/") or (
            rel.startswith("src/pc/") and rel.rsplit("/", 1)[-1].startswith(unit.id + "_"))
        text = tree.read(rel)
        if text is None:
            continue
        if in_scope:
            hits = [n for n, line in enumerate(text.split("\n"), 1) if rx.search(line) and KEEP not in line]
        else:
            q = qualified_re(unit.id, old)
            hits = [n for n, line in enumerate(text.split("\n"), 1) if q.search(line) and KEEP not in line]
        found += [f"{rel}:{n}" for n in hits]
    return found


# ---------------------------------------------------------------------------------------------------------- file stems

def stem_patterns(unit, stem):
    """[(regex, replacement-builder)] of the forms that name the C file `stem` (see the module docstring)."""
    q = re.escape(stem)
    pats = [
        (re.compile(r"(?<![A-Za-z0-9_])" + q + r"\.(?:c|o|s|rodata)(?![A-Za-z0-9_])"), "{new}.{ext}"),
        (re.compile(r"(?<=nonmatchings/)" + q + r"(?![A-Za-z0-9_])"), "{new}"),
        (re.compile(r"(?<![A-Za-z0-9_])((?:main|logo|st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)/)" + q + r"(?![A-Za-z0-9_])"), "{pre}{new}"),
        (re.compile(r"(?<=\.rodata )" + q + r"(?![A-Za-z0-9_])"), "{new}"),
    ]
    if not GENERIC_STEM.match(stem):
        pats.append((re.compile(r"(?<![A-Za-z0-9_])" + q + r"(?![A-Za-z0-9_])"), "{new}"))
    return pats


def sub_stem(line, unit, old, new):
    if KEEP in line:
        return line
    pats = stem_patterns(unit, old)

    def go(m):
        s = m.group(0)
        if m.re is pats[0][0]:
            return new + s[len(old):]
        if m.re is pats[2][0]:
            return m.group(1) + new
        return new
    for rx, _ in pats:
        line = rx.sub(go, line)
    return line


def splat_rows(text, old, new):
    """Rename the stem in the segment rows of a splat yaml (`[0x4, .rodata, text]`, `{ ..., name: text, ... }`), before any comment."""
    out, changed = [], []
    rl = re.compile(r"^(\s*-\s*\[[^\]#]*?,\s*)" + re.escape(old) + r"(\s*\])")
    rd = re.compile(r"^(\s*-\s*\{[^}#]*?\bname:\s*)" + re.escape(old) + r"(\s*[,}])")
    for n, line in enumerate(text.split("\n"), 1):
        new_line = rl.sub(lambda m: m.group(1) + new + m.group(2), line)
        new_line = rd.sub(lambda m: m.group(1) + new + m.group(2), new_line)
        if new_line != line:
            changed.append((n, new_line))
        out.append(new_line)
    return "\n".join(out), changed


def ack_rename(text, unit, old_path, new_path, shift):
    """Rename a key of an acknowledgement list and keep the unit's block sorted (as the generators write it)."""
    lines = text.split("\n")
    key = re.compile(r"^(\s+)" + re.escape(old_path) + r"(:.*)$")
    idx = [i for i, l in enumerate(lines) if key.match(l)]
    if not idx:
        return text, []
    if shift:
        # `units:` -> `<unit>:` block -> `    <object>: {...}` lines; find the block that holds the line and sort its entries
        unit_hdr = re.compile(r"^  " + re.escape(unit.id) + r":\s*$")
        start = next((i for i, l in enumerate(lines) if unit_hdr.match(l)), None)
        if start is None:
            return text, []
        end = start + 1
        while end < len(lines) and (lines[end].startswith("    ") or not lines[end].strip()):
            end += 1
        block = lines[start + 1:end]
        block = [key.sub(lambda m: m.group(1) + new_path + m.group(2), l) for l in block]
        entries = [l for l in block if l.strip()]
        blanks = [l for l in block if not l.strip()]
        entries.sort(key=lambda l: l.strip().split(":", 1)[0])
        lines[start + 1:end] = entries + blanks
        return "\n".join(lines), [(start + 1, f"{new_path} (block sorted)")]
    i = idx[0]
    lines[i] = key.sub(lambda m: m.group(1) + new_path + m.group(2), lines[i])
    # rules: block lines `    <file>: {...}`; keep the run of entries of the same rule sorted by file
    j = i
    while j > 0 and re.match(r"^    \S", lines[j - 1]):
        j -= 1
    k = i
    while k + 1 < len(lines) and re.match(r"^    \S", lines[k + 1]):
        k += 1
    run = sorted(lines[j:k + 1], key=lambda l: l.strip().split(":", 1)[0])
    lines[j:k + 1] = run
    return "\n".join(lines), [(i + 1, f"{new_path} (entries sorted)")]


def rename_file(tree, unit, old, new, report):
    if not re.fullmatch(r"[A-Za-z][\w]*", new):
        raise RenameError(f"`{new}` is not a file stem")
    src_old, src_new = f"{unit.src_dir}/{old}.c", f"{unit.src_dir}/{new}.c"
    if not (tree.root / src_old).is_file():
        raise RenameError(f"{src_old} does not exist")
    if (tree.root / src_new).exists():
        raise RenameError(f"{src_new} exists already")
    others = [f for f in tree.files() if f.startswith(unit.src_dir + "/") and f.endswith(".c") and f != src_old]
    # the splat rows of the unit must name the stem
    splat = tree.read(unit.splat)
    if splat is None:
        raise RenameError(f"{unit.splat} is missing")
    new_splat, changed = splat_rows(splat, old, new)
    if not changed:
        raise RenameError(f"{unit.splat} has no segment row for `{old}`")
    tree.set(unit.splat, new_splat)
    report.note(f"  git mv {src_old} {src_new}")
    tree.moves.append((src_old, src_new))
    report.edit(unit.splat, changed)
    for rel in tree.files():
        if rel == unit.splat or tree.is_history(rel):
            continue
        text = tree.read(rel)
        if text is None:
            continue
        if rel == f"config/shift_acknowledged.{VERSION}.yaml":
            new_text, changed = ack_rename(text, unit, f"{unit.src_dir}/{old}.c.o", f"{unit.src_dir}/{new}.c.o", True)
        elif rel == "config/pc_lint_acknowledged.yaml":
            new_text, changed = ack_rename(text, unit, src_old, src_new, False)
        else:
            new_text, changed = text, []
            outl, ch = [], []
            for n, line in enumerate(text.split("\n"), 1):
                nl = sub_stem(line, unit, old, new)
                if nl != line:
                    ch.append((n, nl))
                outl.append(nl)
            new_text, changed = "\n".join(outl), ch
        if changed:
            tree.set(rel, new_text)
            report.edit(rel, changed)
    return src_new


def leftovers_stem(tree, unit, old):
    found = []
    pats = [rx for rx, _ in stem_patterns(unit, old)]
    for rel in tree.files():
        if tree.is_history(rel) or rel == unit.splat:
            continue
        text = tree.read(rel)
        if text is None:
            continue
        for n, line in enumerate(text.split("\n"), 1):
            if KEEP not in line and any(rx.search(line) for rx in pats):
                found.append(f"{rel}:{n}")
    return found


# ------------------------------------------------------------------------------------------------------------ driver

def parse_units(specs, default_old):
    out = []
    for s in specs:
        if ":" in s:
            uid, old = s.split(":", 1)
        else:
            uid, old = s, default_old
        out.append((Unit(uid), old))
    if not out:
        raise RenameError("--unit is required")
    return out


def run(root, argv, out=sys.stdout):
    ap = argparse.ArgumentParser(prog="rename.py", description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    for cmd in ("func", "data"):
        p = sub.add_parser(cmd)
        p.add_argument("old")
        p.add_argument("new")
        p.add_argument("--unit", action="append", default=[], help="main, logo, an overlay id, or ID:OLD for a family with an OLD per unit")
        p.add_argument("--address", type=lambda s: int(s, 0), help="the address, when the name does not carry it and the symbols file has no line")
        p.add_argument("--allow-asm", action="store_true", help="rename a function that is still INCLUDE_ASM")
        p.add_argument("--dry-run", action="store_true")
    p = sub.add_parser("file")
    p.add_argument("old")
    p.add_argument("new")
    p.add_argument("--unit", action="append", default=[])
    p.add_argument("--dry-run", action="store_true")
    p = sub.add_parser("batch")
    p.add_argument("file")
    p.add_argument("--dry-run", action="store_true")
    a = ap.parse_args(argv)
    if a.cmd == "batch":
        rc = 0
        for line in Path(a.file).read_text().splitlines():
            line = line.split("#", 1)[0].strip()
            if line:
                rc = max(rc, run(root, shlex.split(line) + (["--dry-run"] if a.dry_run else []), out))
        return rc
    tree = Tree(root)
    report = Report()
    try:
        units = parse_units(a.unit, a.old)
        if a.cmd == "file" and len(units) != 1:
            raise RenameError("file takes exactly one --unit")
        done = []
        for unit, old in units:
            report.note(f"{a.cmd} {old} -> {a.new} ({unit.id})")
            if a.cmd == "file":
                rename_file(tree, unit, old, a.new, report)
            else:
                rename_symbol(tree, a.cmd, old, a.new, unit, a.address, a.allow_asm, report)
            done.append((unit, old))
    except RenameError as e:
        print(f"rename.py: {e}", file=out)
        return 2
    report.flush(out)
    if a.dry_run:
        print(f"dry run: {len(tree.edits)} file(s) would change, {len(tree.moves)} move(s); nothing written", file=out)
        if report.review:
            print("review (mention the name without the unit):", ", ".join(sorted(set(report.review))), file=out)
        return 0
    tree.apply()
    # the search for what is left runs on the files as written
    check = Tree(root)
    left = []
    for unit, old in done:
        left += leftovers_stem(check, unit, old) if a.cmd == "file" else leftovers_symbol(check, old, unit)
    print(f"wrote {len(tree.edits)} file(s), {len(tree.moves)} move(s)", file=out)
    if left:
        print("rename.py: the old name is still named by live files:", file=out)
        for s in left[:60]:
            print("  " + s, file=out)
        return 1
    if report.review:
        print("review: these files mention the old local name without the unit; check by hand (another overlay's function of the same "
              "address, or this one):", file=out)
        for s in sorted(set(report.review)):
            print("  " + s, file=out)
        return 3
    print("next: make; make check; make expected; make pc-check; make pc-test", file=out)
    return 0


def main(argv=None):
    return run(ROOT, sys.argv[1:] if argv is None else argv)


if __name__ == "__main__":
    sys.exit(main())

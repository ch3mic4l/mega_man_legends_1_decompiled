#!/usr/bin/env python3
"""Rename a field, function, global or C file through every consumer the repository has (docs/naming.md).

    tools/rename.py field TYPE OLD NEW [--dry-run] [--force-unresolved]
    tools/rename.py func OLD NEW --unit main [--dry-run]
    tools/rename.py func OLD NEW --unit st0a:func_80110A0C --unit st0b:func_801101EC   (a family: one NEW, an OLD per unit)
    tools/rename.py data OLD NEW --unit main [--dry-run]
    tools/rename.py file OLD_STEM NEW_STEM --unit main [--dry-run]
    tools/rename.py batch FILE [--dry-run]        (one `func|data|file ...` command per line, `#` comments)
    tools/rename.py clean [--unit main] [--dry-run]   (the git-ignored outputs of a file stem no source or splat segment names: what a merged file rename leaves)

`func` / `data` ("Renaming a symbol" in docs/naming.md): the unit's symbols file gets the line (a `func_XXXXXXXX` / `D_XXXXXXXX` name
gets its line added at the address in the name; a name that already has one is renamed in place, attributes kept), and the name
is replaced in every consumer: C (`INCLUDE_ASM` lines, `__wrap_` / `__real_` / `ft_*_` derived identifiers: a name is replaced
wherever no letter or digit touches it), `include/`, `src/pc/` (a test file named after the function moves with it),
`tools/pc/` (an overlay name also in the `("st05", [...])` name lists of `configure_pc.py`), `tests/`, `config/*.yaml` (`pc_native_data.yaml`, `pc_lint_acknowledged.yaml`, `wrapper_sigs.yaml`), the docs.
A MAIN name is global (main's symbols are visible to every overlay): every file is searched. A LOGO or overlay name is local to its
unit: its own source directory and its own headers (`include/ovl/<unit>*.h`, `include/<unit>.h`, `include/<unit>_*.h`) are rewritten in
full, and everywhere else only the forms that carry the unit (`st05:func_X`,
`st05__func_X`, `st05_func_X`, `st05 func_X`, a `src/pc` file named `st05_...`); any other mention of a local name is listed for
review (it may be another overlay's function of the same address). Fail closed (m7-renamedecl1): a header the unit's C includes
(`#include "..."`, transitively) that would still declare the old name outside a comment, and a rewritten header that another unit's C
includes while that unit's C still uses the old name (a family rename covers both), refuse the rename (exit 1, nothing written). A function still `INCLUDE_ASM` is refused (it keeps `func_`
until it is C, docs/naming.md) unless `--allow-asm`. `NEW` must not exist in the unit's scope yet (rerun after a merge is fine:
a symbols line that already says NEW is accepted and the consumers are swept again).

`file` ("File names" in docs/naming.md): `git mv src/<dir>/OLD.c NEW.c`, the splat `c` and `.rodata` rows of the unit's yaml, the
`INCLUDE_ASM` / `INCLUDE_RODATA` folder strings, for an overlay whose splat yaml tools/gen_ovl_yaml.py generates (its marker line) the
unit's row of `config/ovl_segment_names.yaml` (generated name -> NEW, in the canonical form gen_ovl_yaml writes; renaming back to the
generated name drops the row; a stem that is neither a generated name nor a row of the table refuses), `config/compilers.yaml`, the two acknowledgement files (the key is renamed and
the unit's block stays sorted, as their generators write it), `tools/pc/configure_pc.py` and every other file that names the path,
the object, the unit (`main/OLD`) or, for a stem with a digit or an underscore, the bare stem; the docs. `docs/naming.md` rows
are written by hand.

A file rename rewrites only what is the unit's own: a path that names the unit (`src/ovl/st05/OLD.c`, `asm/us/ovl/st05/nonmatchings/OLD`,
`st05/OLD`, `expected/split/st05/asm/OLD.s`), and the bare `OLD.c` / `OLD` only inside the unit's own source directory or, for a stem that no
other unit has (`game_80010400`, never `text`), anywhere. A bare mention of a stem several units share, outside the unit, is listed for review.
The inventory is every file git knows (tracked, and untracked but not ignored) outside the generated directories and the tool submodules,
`include/psyq` and the extensionless scripts included; a file that cannot be read as UTF-8 text, is too large, or holds a NUL byte (GCC ignores one, so a header or script with a NUL can hold a live
consumer; only established binary artifacts, `BINARY_EXT`, are skipped silently) makes the command refuse.

Nothing is written before the whole result is validated: the pending files are searched for the old name / stem (history excluded:
`handoffs/`, `.team/`, `HANDOFF.md`, `docs/progress.csv`, `docs/claims.md`, `docs/claims-archive.md`: claim rows record what a task claimed and are never
rewritten; a claim row for the running rename is written by hand), and a live consumer left refuses the rename. `rename:keep` is honoured in exactly
one form, a markdown table row of a `docs/` file that ends with `<!-- rename:keep -->` (a doc row recording an old name); on any other
line (C, headers, configuration, a prose line) it means nothing. A main name is not rewritten in LOGO's files (`src/logo/`, any file whose name
carries a `logo` word, such as `config/symbols.us.logo.txt`): LOGO is its own link unit with its own symbols; nor where another unit's id
explicitly owns the mention in a shared file (`logo:func_X`, `LOGO's func_X`, `st05__func_X`), in the rewrite and in the leftover search alike.
A file rename follows the C file only: a same-stem header or script (`OLD.h`, `OLD.py`) and the mentions of it stay.
A real `file` rename then removes the old name's generated leftovers (`build/`, `expected/`, `asm/` outputs; only paths git ignores).
Exit 0 done (or dry run), 1 refused: the result would leave a live consumer (nothing written), 2 refused (nothing written), 3 done but
lines of a local name or a shared stem need review.
After a real run: `make`, `make check`, `make expected`, `make pc-check` (its `tools/pc/functest_names.py` fails on a name the
functest link lists or sources still hold), `make pc-test`.
"""
import argparse
import ast
import os
import posixpath
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import gen_ovl_yaml  # noqa: E402
VERSION = "us"
# the descriptive names of the generated overlay yamls' translation units (tools/gen_ovl_yaml.py): edited by `segment_table_edit`,
# never by the stem sweep (its keys are the generated names, which a sweep of a `text_<vram>` stem would rewrite)
SEGMENT_NAMES = "config/ovl_segment_names.yaml"

KEEP = "rename:keep"
# the one place the marker means anything: a markdown table row of a docs/ file that records an old name (docs/naming.md's file table)
KEEP_ROW = re.compile(r"^\s*\|.*\|\s*<!--\s*rename:keep\s*-->\s*$")
# docs/claims.md is history too: each row records what a task claimed when it ran (m7-harden5 r1; the stgapply2/5 and fnname reviews
# found renames rewriting old names inside historical rows); a claim row for the running task is written by hand
# (and its archive, docs/claims-archive.md, where the rows that are over move: m7-claimsarch1)
HISTORY = ("handoffs/", ".team/", "HANDOFF.md", "docs/progress.csv", "docs/claims.md", "docs/claims-archive.md")
# the naming docs record old names on purpose: never rewritten, never a leftover (the hubs and, since m7-namesplit1, their parts)
NAMING_DOCS = ("docs/naming.md", "docs/naming-log.md")
NAMING_DIRS = ("docs/naming/", "docs/naming-log/")


def is_naming_doc(rel):
    return rel in NAMING_DOCS or rel.startswith(NAMING_DIRS)
OWN = ("tools/rename.py", "tests/test_rename.py")        # the tool and its tests hold invented names as fixtures: a real rename never touches them
SKIP_TOP = {".git", "asm", "build", "expected", "extract", "assets", "disks", "bin", ".venv"}     # generated or private, at the top level only
SKIP_ANY = {"__pycache__", ".pytest_cache", "node_modules"}
SUBMODULES = ("tools/maspsx", "tools/asm-differ", "tools/decomp-permuter", "tools/mkpsxiso")        # pinned third-party trees (.gitmodules)
MAX_BYTES = 8_000_000
# established non-consumer artifacts: a file with these extensions that holds a NUL is skipped silently; any other NUL-bearing file (a header, a
# source, a script, an extensionless script, ...) may hold a live consumer (GCC ignores a NUL) and is refused as uninspectable
BINARY_EXT = frozenset("bin dat tim png jpg jpeg gif bmp ico pdf wav vag xa mcd mcr mcs sav state iso chd cue o a so elf exe pyc zip gz xz 7z ttf ram dump".split())
OVERLAY_ID = re.compile(r"^(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)$")
SYMLINE = re.compile(r"^(?P<lead>\s*)(?P<name>\w+)(?P<mid>\s*=\s*)(?P<addr>0[xX][0-9A-Fa-f]+)(?P<rest>\s*;.*)$")
AUTONAME = re.compile(r"^(?:func|D)_([0-9A-F]{8})$")
GENERIC_STEM = re.compile(r"^[A-Za-z]+$")        # `text`, `main`, `game`: never replaced as a bare token
LOGO_PATH = re.compile(r"(?:^|[/_.-])logo(?:[/_.-]|$)")
C_NOISE = re.compile(r"""//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'""", re.S)


class RenameError(Exception):
    """A precondition failed: nothing has been written."""


class Leftover(RenameError):
    """The pending result would still name the old name in a live file: nothing has been written (exit 1)."""


def kept(rel, line):
    """True for a line the rename must leave alone: a docs table row that records an old name (`KEEP_ROW`); never C, headers or configuration."""
    return rel.startswith("docs/") and rel.endswith(".md") and KEEP_ROW.match(line) is not None


def strip_c(text):
    """C/header text with comments, string and character literals blanked (newlines kept): what the compiler sees as identifiers."""
    return C_NOISE.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), text)


def is_logo_path(rel):
    """A file of LOGO's own link unit (its sources, its symbols and splat files, anything named after it)."""
    return rel.startswith("src/logo/") or LOGO_PATH.search(rel) is not None


class Unit:
    def __init__(self, uid):
        self.id = uid
        if uid == "main":
            self.kind, self.src_dir, self.path = "main", "src/main", "main"
            self.symbols = f"config/symbols.{VERSION}.main.txt"
            self.psyq = f"config/symbols.{VERSION}.main.psyq.txt"
            self.splat = f"config/splat.{VERSION}.main.yaml"
        elif uid == "logo":
            self.kind, self.src_dir, self.path = "logo", "src/logo", "logo"
            self.symbols = f"config/symbols.{VERSION}.logo.txt"
            self.psyq = f"config/symbols.{VERSION}.logo.psyq.txt"
            self.splat = f"config/splat.{VERSION}.logo.yaml"
        elif OVERLAY_ID.match(uid):
            self.kind, self.src_dir, self.path = "ovl", f"src/ovl/{uid}", f"ovl/{uid}"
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

    def owns_header(self, rel):
        """Is `rel` one of the overlay's own headers, `include/ovl/<unit>*.h` (`st0c_decls.h`, `st05obj.h`, `st19ent.h`) or
        `include/<unit>.h` / `include/<unit>_*.h` (`support.h`)? (m7-renamedecl1:
        before it, `st0c_decls.h` was only listed for review and its `extern` kept the old name)? The ids have a fixed length, so the prefix
        names one unit; a shared header (`stgrec.h`) is not one."""
        if self.kind != "ovl" or not rel.endswith(".h"):
            return False
        base = rel.rsplit("/", 1)[-1]
        return (rel.startswith("include/ovl/") and base.startswith(self.id)) \
            or ("/" not in rel[len("include/"):] and rel.startswith("include/") and re.fullmatch(re.escape(self.id) + r"(_\w+)?\.h", base) is not None)

    def owns_symbol_file(self, rel):
        """Is `rel` a file whose names are this unit's (so a rename of the unit's symbol rewrites it)?"""
        if self.is_global:
            return not is_logo_path(rel)
        return rel.startswith(self.src_dir + "/") or self.owns_header(rel) \
            or (rel.startswith("src/pc/") and rel.rsplit("/", 1)[-1].startswith(self.id + "_"))


# ---------------------------------------------------------------------------------------------------- the file system

class Tree:
    """The repository under `root`: every file git knows (tracked, and untracked but not ignored; else a walk) outside the generated
    directories and the tool submodules, and the pending edits. A file that cannot be read as text is recorded in `uninspected`."""

    def __init__(self, root):
        self.root = Path(root)
        self.edits = {}         # rel path -> new text
        self.moves = []         # (old rel, new rel)
        self.uninspected = []   # "rel (why)": a file the tool could not read as UTF-8 text
        self.binary = 0
        self._files = None
        self._text = {}
        self.skip_docs = False                          # `file --no-docs`: docs/ waits for tools/renamedocs.py

    def submodules(self):
        gm = self.root / ".gitmodules"
        if gm.is_file():
            return tuple(m.group(1) for m in re.finditer(r"^\s*path\s*=\s*(\S+)", gm.read_text(), re.M))
        return ()

    def excluded(self, rel):
        parts = rel.split("/")
        return parts[0] in SKIP_TOP or bool(set(parts[:-1]) & SKIP_ANY) or any(rel.startswith(m + "/") for m in self.submodules())

    def files(self):
        if self._files is None:
            out = None
            if (self.root / ".git").exists():
                r = subprocess.run(["git", "-C", str(self.root), "ls-files", "-z", "--cached", "--others", "--exclude-standard"], capture_output=True)
                if r.returncode == 0:
                    out = sorted({p for p in r.stdout.decode().split("\0") if p})
            if out is None:
                out = [p.relative_to(self.root).as_posix() for p in sorted(self.root.rglob("*")) if p.is_file()]
            self._files = [p for p in out if (self.root / p).is_file() and not self.excluded(p)]
        return self._files

    def read(self, rel):
        """The text of `rel` (the pending edit if any); None for an established binary artifact (`BINARY_EXT`), or for one that cannot be read
        as UTF-8 text, holds a NUL outside those, or is too large (those are listed in `uninspected`)."""
        if rel in self.edits:
            return self.edits[rel]
        if rel not in self._text:
            p = self.root / rel
            text = None
            try:
                if p.stat().st_size > MAX_BYTES:
                    self.uninspected.append(f"{rel} (larger than {MAX_BYTES // 1_000_000} MB)")
                else:
                    data = p.read_bytes()
                    if b"\0" in data[:8192]:
                        if rel.rsplit(".", 1)[-1].lower() in BINARY_EXT and "." in rel.rsplit("/", 1)[-1]:
                            self.binary += 1
                        else:
                            self.uninspected.append(f"{rel} (contains NUL bytes)")
                    else:
                        try:
                            text = data.decode()
                        except UnicodeDecodeError:
                            self.uninspected.append(f"{rel} (not UTF-8 text)")
            except OSError as e:
                self.uninspected.append(f"{rel} ({e.strerror or e})")
            self._text[rel] = text
        return self._text[rel]

    def inspect(self):
        """Read every non-history file; refuse when one cannot be read as text (a consumer there would go unseen)."""
        for rel in self.files():
            if not self.is_history(rel):
                self.read(rel)
        bad = [u for u in self.uninspected if not self.is_history(u.split(" (")[0])]
        if bad:
            raise RenameError("cannot inspect these files as text, so a consumer in them would go unseen: " + "; ".join(bad[:10])
                              + (f" (+{len(bad) - 10} more)" if len(bad) > 10 else ""))

    def set(self, rel, text):
        self.edits[rel] = text

    def is_history(self, rel):
        """History (never rewritten, never a leftover) and the tool's own files."""
        return rel.startswith(HISTORY) or rel in HISTORY or rel in OWN or self.skip_docs and rel.startswith("docs/")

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


def replace_in_lines(rel, text, pattern, repl):
    """(new text, [(line number, new line)]) of `pattern.sub(repl, line)` per line, but the lines `kept(rel, line)` marks."""
    out, changed = [], []
    for n, line in enumerate(text.split("\n"), 1):
        new = line if kept(rel, line) else pattern.sub(repl, line)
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


UNIT_ID = r"(?:logo|st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)"
# the one form that names a foreign unit unambiguously: `logo:func_X`, `st05__func_X` (a prefix, then the name)
FOREIGN_QUALIFIED = re.compile(r"(?<![A-Za-z0-9])" + UNIT_ID + r"(?::|__)$", re.I)
# the prose forms that probably do, but may be a sentence about this unit: `st05's func_X`, `logo func_X`, `st05_func_X`, `LOGO: func_X`
FOREIGN_PROSE = re.compile(r"(?<![A-Za-z0-9])(?:logo|st[0-9a-f]{2}|shl_[0-9a-f]{2})(?:'s |[:_ ]{1,2})$|(?<![A-Za-z0-9])support(?:'s |[:_]{1,2})$", re.I)
CODE_EXT = (".c", ".h", ".s", ".S", ".inc", ".cc", ".cpp", ".hpp")


def is_code(rel):
    """C, headers, asm: a file whose identifiers are the compiler's or assembler's, so a unit-id-looking prefix there is never a qualifier
    (`st05:` is a C label, `st05` may be a typedef)."""
    return rel.endswith(CODE_EXT) or rel.startswith(("src/", "include/", "asm/"))


class Mentions:
    """`name_re(old)` for the unit's own files, minus the mentions another unit's id explicitly owns. A MAIN rename leaves the unambiguous
    qualified forms `logo:func_X`, `st05__func_X` as they are (LOGO and the overlays have their own symbols of that spelling), but only in
    docs and other shared files: in C, headers and asm every mention is main's. A prose form (`st05's func_X`, `logo func_X`, `st05_func_X`)
    is left alone and listed for review (`review`), never passed silently. A LOGO / overlay rename is not narrowed (its own files are the
    unit's). The same object decides the rewrite, the leftover search and the review list."""

    def __init__(self, unit, rx):
        self.unit, self.rx = unit, rx

    def at(self, rel):
        return FileMentions(self, rel)


class FileMentions:
    """`Mentions` for one file: `search` / `sub` are what `re.Pattern` has, narrowed by the file's kind."""

    def __init__(self, m, rel):
        self.rx, self.narrow = m.rx, m.unit.is_global and not is_code(rel)

    def _kind(self, text, m):
        """'mine', 'foreign' (qualified by another unit's id) or 'prose' (a prose form of one: for review)."""
        if not self.narrow:
            return "mine"
        before = text[max(0, m.start() - 12):m.start()]
        if FOREIGN_QUALIFIED.search(before):
            return "foreign"
        return "prose" if FOREIGN_PROSE.search(before) else "mine"

    def search(self, text):
        return any(self._kind(text, m) == "mine" for m in self.rx.finditer(text))

    def review(self, text):
        return any(self._kind(text, m) == "prose" for m in self.rx.finditer(text))

    def sub(self, repl, line):
        return self.rx.sub(lambda m: repl if self._kind(line, m) == "mine" else m.group(0), line)


def qualified_re(uid, name):
    """`name` after a unit id: `st05:func_X`, `st05/text:func_X`, `st05__func_X`, `st05_func_X`, `st05 func_X`, `st05's func_X`; group 1 is the prefix."""
    return re.compile(r"(?<![A-Za-z0-9])(" + re.escape(uid) + r"(?:/[A-Za-z0-9_]+:|'s |[:_ ]{1,2}))" + re.escape(name) + r"(?![A-Za-z0-9])")


class UnitKeyed:
    """A quoted name in the value of the quoted unit id used as a **key** in a Python script (`tools/`, `tests/`): the Redux probes' hook table
    `"logo": (EXE, ELF, "func_X")`. That value is the unit's own mention of its own symbol, so a LOGO / overlay rename rewrites it (the other
    qualified forms, `st05:func_X`, are `qualified_re`). The script is parsed (`ast`, with source positions), so a key is a real dict key and a
    string is a real string constant: an escaped quote, a quoted `"logo":` inside another value, a comment or a line break cannot mislead it.
    Only the plain literal `"func_X"` / `'func_X'` among the string constants of the key's value is rewritten, and not what sits in a nested
    dict or set (it has keys of its own: another unit's entry, or the unit's own key, is looked at on its own). A line where the id is a value
    (`"main": ("logo", "func_X")`), a script that does not parse, a file that is not Python and a literal that is not plain (a prefix, an
    implicit concatenation, an f-string) stay as they are: the caller lists a file that still holds the old name for review. A constant that
    evaluates to the old name but cannot be rewritten (it spans lines, or its spelling is not the plain literal: `"func_" "X"`, `"\\x66unc_X"`)
    sets `unresolved`, which lists the file for review whether or not the raw text still matches the name.
    The second form is the pair `(id, [names])` (`tools/pc/configure_pc.py`'s FUNCTEST_OVL_DOUBLES, `("st05", ["func_X", ...])`; m7-renamelint1:
    m7-shlname1's overlay renames left their old names there): the plain literals directly in its list / tuple / set are the unit's names."""

    NESTED = (ast.Dict, ast.Set, ast.DictComp, ast.SetComp)

    def __init__(self, unit, old, new):
        self.id, self.old, self.new = unit.id, old, new
        self.unresolved = False

    def _constants(self, node):
        """The `ast.Constant` strings under `node`, not entering a nested dict / set (`node` itself is the value of a key)."""
        if isinstance(node, ast.Constant):
            if isinstance(node.value, str):
                yield node
            return
        if isinstance(node, self.NESTED):
            return
        for child in ast.iter_child_nodes(node):
            yield from self._constants(child)

    def _unit_list(self, node):
        """True for `(id, [names])`: a pair of the unit id and a list / tuple / set of names (configure_pc.py's FUNCTEST_OVL_DOUBLES,
        `("st05", ["func_X", ...])`). Only the string literals directly in the collection are the unit's names; a pair whose second item is a
        string (`("logo", "func_X")`: the id may be a value there) or anything else is not this form."""
        return (isinstance(node, ast.Tuple) and len(node.elts) == 2 and isinstance(node.elts[0], ast.Constant) and node.elts[0].value == self.id
                and isinstance(node.elts[1], (ast.List, ast.Tuple, ast.Set)))

    def rewrite(self, rel, text):
        """(new text, [(line number, new line)]) with the plain `"old"` literals in the values of the key `id`, and in the name list of an
        `(id, [names])` pair, renamed; (text, []) when none."""
        if not rel.endswith(".py"):
            return text, []
        try:
            tree = ast.parse(text)
        except (SyntaxError, ValueError, RecursionError):
            return text, []
        lines = re.findall(r"[^\r\n]*(?:\r\n|\r|\n)|[^\r\n]+", text)
        spots = set()
        owned = []
        for d in ast.walk(tree):
            if isinstance(d, ast.Dict):
                owned += [v for k, v in zip(d.keys, d.values) if isinstance(k, ast.Constant) and k.value == self.id]
            elif self._unit_list(d):
                owned += [e for e in d.elts[1].elts if isinstance(e, ast.Constant)]
        for v in owned:
            for c in self._constants(v):
                if c.value != self.old:
                    continue
                if c.lineno == c.end_lineno:
                    spots.add((c.lineno, c.col_offset, c.end_col_offset))
                else:
                    self.unresolved = True
        changed = {}
        for n, a, b in sorted(spots, reverse=True):
            raw = lines[n - 1].encode()
            lit = raw[a:b].decode()
            if lit not in ('"' + self.old + '"', "'" + self.old + "'"):
                self.unresolved = True
                continue
            lines[n - 1] = (raw[:a] + (lit[0] + self.new + lit[0]).encode() + raw[b:]).decode()
            changed[n] = lines[n - 1].rstrip("\r\n")
        return "".join(lines), sorted(changed.items())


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
    unit_c = [f for f in tree.files() if (f.startswith(src_prefix) and f.endswith((".c", ".h"))) or unit.owns_header(f)]
    inc = re.compile(r"INCLUDE_ASM\(\s*\"[^\"]*\"\s*,\s*" + re.escape(old) + r"\s*\)")
    asm_in = [f for f in unit_c if (tree.read(f) and inc.search(strip_c_keep_strings(tree.read(f))))]
    if kind == "func" and asm_in and not allow_asm:
        raise RenameError(f"`{old}` is still INCLUDE_ASM in {asm_in[0]}: it keeps its func_ name until it is C (docs/naming.md); --allow-asm to override")
    newrx = name_re(new)
    scope_files = unit_c if not unit.is_global else [f for f in tree.files() if f.startswith(("src/", "include/")) and not is_logo_path(f)
                                                     and f.endswith((".c", ".h"))]
    # a name used in a comment or a string (a proposed name, docs/naming.md) is no identifier: only the code collides
    # (an identifier that merely begins with NEW, `Logo_scene_step` for `Logo_scene`, is another name: an underscore is part of one here)
    strict = re.compile(r"(?<![A-Za-z0-9_])" + re.escape(new) + r"(?![A-Za-z0-9_])")
    clash = [f for f in scope_files if tree.read(f) and strict.search(strip_c(tree.read(f)))]
    sym_text = tree.read(unit.symbols) or ""
    if clash and not (new in parse_symbols(sym_text)):
        raise RenameError(f"`{new}` is already used in {clash[0]}" + (f" (+{len(clash) - 1} more)" if len(clash) > 1 else ""))
    # the identifiers the rewrite derives from the old name (`__wrap_OLD`, `__real_OLD`, `ft_x_OLD`, `OLD_dbl`) become `__wrap_NEW`, ...: none may exist
    code = {f: strip_c(tree.read(f)) for f in scope_files if tree.read(f)}
    old_rx, ident = name_re(old), re.compile(r"[A-Za-z_]\w*")
    derived = {old_rx.sub(new, i): i for text in code.values() for i in set(ident.findall(text)) if i != old and old_rx.search(i)}
    for f, text in code.items():
        taken = [d for d in set(ident.findall(text)) & derived.keys() if d != new]
        if taken:
            raise RenameError(f"`{derived[taken[0]]}` would become `{taken[0]}`, which is already used in {f}")
    present = [f for f in unit_c if tree.read(f) and name_re(old).search(tree.read(f))]
    if not present:
        report.note(f"  note: `{old}` does not occur in the C of {unit.id}: only the symbols file changes")
    address, already = symbol_edit(tree, unit, kind, old, new, address, report)
    # Main's external overlay aliases are not definitions in main or visible to
    # other overlays. Follow only the exact name/address of this overlay rename.
    external = f"config/symbols.{VERSION}.main.extern.txt"
    if unit.kind == "ovl":
        external_text = tree.read(external)
        entries = parse_symbols(external_text or "")
        if old in entries and entries[old][0] == address:
            rewritten, changed = replace_in_lines(external, external_text, name_re(old), new)
            tree.set(external, rewritten)
            report.edit(external, changed)
    if kind == "func":
        vis = parse_symbols(sym_text)
        # a `data` rename of a function symbol (or the reverse) is almost certainly a mistake
        if old in vis and ("type:func" in vis[old][1]) is False and not AUTONAME.match(old) and kind == "func":
            report.note(f"  note: `{old}` has no type:func in {unit.symbols}")
    functest_moves(tree, unit, old, new, report)
    rx = Mentions(unit, name_re(old))
    for rel in tree.files():
        if rel == unit.symbols or tree.is_history(rel):
            continue
        if is_naming_doc(rel):
            continue
        if rel == unit.psyq:
            continue
        text = tree.read(rel)
        if text is None:
            continue
        if unit.owns_symbol_file(rel):
            mine = rx.at(rel)
            if mine.review(text):
                report.review.append(rel)
            if not mine.search(text):
                continue
            new_text, changed = replace_in_lines(rel, text, mine, new)
        else:
            q = qualified_re(unit.id, old)
            new_text, changed = replace_in_lines(rel, text, q, lambda m: m.group(1) + new)
            if not unit.is_global and rel.startswith(("tools/", "tests/")):
                keyed = UnitKeyed(unit, old, new)
                new_text, more = keyed.rewrite(rel, new_text)
                changed += more
                if keyed.unresolved:
                    report.review.append(rel)
            if not changed:
                if not unit.is_global and rx.rx.search(text) and rel.startswith(("src/", "include/", "tools/", "tests/", "config/", "docs/")) \
                        and not rel.startswith(("src/ovl/", "config/symbols")) and not other_units_header(rel, unit):
                    report.review.append(rel)
                continue
            if not unit.is_global and rx.rx.search(new_text) and not rel.startswith("src/ovl/"):
                report.review.append(rel)
        tree.set(rel, new_text)
        report.edit(rel, changed)
    return address


def strip_c_keep_strings(text):
    """C text with the comments blanked (strings kept: an `INCLUDE_ASM` line has its folder in one)."""
    return re.sub(r"//[^\n]*|/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)


INCLUDE_LINE = re.compile(r'^[ \t]*#[ \t]*include\b[ \t]*(.*)$', re.M)
INCLUDE_FORM = re.compile(r'"([^"]+)"|<([^>]+)>')
# The C library headers a `VERSION_PC` arm includes (`<stddef.h>` in libgte.h, `<string.h>` in libc.h, `<stdarg.h>` in vararg.h): the
# host compiler's own, outside the repository, so they hold none of the game's names. Any other `<...>` the build's `-Iinclude` cannot
# resolve is unknown code, and the rename is refused.
SYSTEM_HEADERS = frozenset(
    "assert.h complex.h ctype.h errno.h fenv.h float.h inttypes.h iso646.h limits.h locale.h math.h setjmp.h signal.h stdalign.h "
    "stdarg.h stdatomic.h stdbool.h stddef.h stdint.h stdio.h stdlib.h stdnoreturn.h string.h tgmath.h threads.h time.h uchar.h "
    "wchar.h wctype.h".split())


def resolve_includes(tree, start):
    """The headers that the files `start` reach through `#include` (transitively), as the build resolves them: `"x.h"` beside the
    including file, then in `include/` (the build's `-Iinclude`); `<x.h>` in `include/` only. Returns (headers outside `start`,
    unresolved): an include that names no file of the tree and is not a C library header (`SYSTEM_HEADERS`), or an include of a form
    the tool cannot read (`#include MACRO`), is unresolved: its declarations cannot be checked (m7-renamedecl1fix1)."""
    files = set(tree.files())
    todo = list(start)
    seen, out, unresolved = set(todo), [], []
    while todo:
        rel = todo.pop()
        text = tree.read(rel)
        if not text:
            continue
        here = rel.rsplit("/", 1)[0] if "/" in rel else ""
        for m in INCLUDE_LINE.finditer(strip_c_keep_strings(text)):
            form = INCLUDE_FORM.match(m.group(1).strip())
            line = text.count("\n", 0, m.start()) + 1
            if not form:
                unresolved.append(f"{rel}:{line} (`#include {m.group(1).strip()}`: a form the tool cannot resolve)")
                continue
            quoted, name = form.group(1) is not None, form.group(1) or form.group(2)
            cands = ([posixpath.normpath(posixpath.join(here, name))] if quoted else []) + [posixpath.normpath("include/" + name)]
            hit = next((c for c in cands if c in files), None)
            if hit is None:
                if not (not quoted and name in SYSTEM_HEADERS):
                    shown = f'"{name}"' if quoted else f"<{name}>"
                    unresolved.append(f"{rel}:{line} (`#include {shown}` names no file under {' or '.join(cands)}: its declarations "
                                      "cannot be checked)")
                continue
            if hit not in seen:
                seen.add(hit)
                todo.append(hit)
                out.append(hit)
    return sorted(out), unresolved


def unit_start_files(tree, unit):
    return sorted(f for f in tree.files() if f.startswith(unit.src_dir + "/") and f.endswith((".c", ".h")))


def included_headers(tree, unit):
    """The headers the unit's own C reaches through `#include` (see `resolve_includes`), outside the unit's own files."""
    return resolve_includes(tree, unit_start_files(tree, unit))[0]


def stale_declarations(tree, old, unit):
    """Fail closed (m7-renamedecl1): a header the unit's C includes that still has the old name as a C identifier (outside comments)
    after the edits would declare it for the unit's own translation units, so the rename would leave a stale declaration that breaks
    the build. Each is a leftover, and so is an include the tool cannot resolve (`resolve_includes`: it cannot prove that header safe).
    MAIN's renames search every file already."""
    if unit.is_global:
        return []
    rx = re.compile(r"(?<![A-Za-z0-9_])" + re.escape(old) + r"(?![A-Za-z0-9_])")
    headers, unresolved = resolve_includes(tree, unit_start_files(tree, unit))
    found = list(unresolved)
    for rel in headers:
        text = tree.read(rel)
        if not text:
            continue
        code = strip_c(text).split("\n")
        found += [f"{rel}:{n} (a header {unit.id}'s C includes still declares `{old}`)" for n, line in enumerate(code, 1) if rx.search(line)]
    return found


def other_units_header(rel, unit):
    """Another overlay's own header (`include/ovl/st05_decls.h` for an st06 rename): its names are that unit's, like `src/ovl/st05/`."""
    return any(Unit(uid).owns_header(rel) for uid in ALL_UNITS if uid != unit.id)


ALL_UNITS = ["main", "logo"] + [f"st{i:02x}" for i in range(0x1f)] + [f"shl_{i:02x}" for i in range(2, 0xe)] + ["support"]


def shared_header_users(tree, done):
    """Fail closed (m7-renamedecl1): a header the rename rewrites that another unit's C also includes (`st14` includes `st0e_decls.h`),
    while that unit still uses the old name, would leave that unit without a declaration. Each such header is a leftover; a family
    rename that covers both units (`--unit st0e --unit st14:D_X`) passes. The other unit's uses are searched in its own C and in every
    header its C reaches (m7-renamedecl1fix1: an inline helper in `st05obj.h`, which includes `st06_decls.h`), except the headers of a
    unit whose own name of `old` this run renames (link scope: those are rewritten, their names are that unit's). A reach the tool
    cannot resolve (`resolve_includes`) is refused too: the other unit may include the rewritten header through it."""
    edited = [rel for rel in tree.edits if rel.startswith("include/") and rel.endswith(".h")]
    if not edited:
        return []
    renamed = {(unit.id, old) for unit, old, _ in done}
    olds = {old for _, old, _ in done}
    files = tree.files()
    found = []
    for uid in ALL_UNITS:
        unit = Unit(uid)
        own = unit_start_files(tree, unit)
        if not own:
            continue
        reach, unresolved = resolve_includes(tree, own)
        if all((uid, old) in renamed for old in olds):
            continue
        if unresolved:
            found += [f"{u}; {uid}'s C reaches it, so the tool cannot prove {uid} does not include a rewritten header"
                      for u in unresolved]
        hdrs = set(reach) & set(edited)
        if not hdrs:
            continue
        for old in sorted(olds):
            if (uid, old) in renamed:
                continue
            owners = {u.id for u, o, _ in done if o == old}
            rx = re.compile(r"(?<![A-Za-z0-9_])" + re.escape(old) + r"(?![A-Za-z0-9_])")
            search = own + [h for h in reach if not any(Unit(o).owns_header(h) for o in owners)]
            users = [f for f in search if tree.read(f) and rx.search(strip_c(tree.read(f)))]
            if users:
                found += [f"{h} (rewritten, but {uid} also includes it and its C still uses `{old}`: {users[0]}"
                          + (f" +{len(users) - 1} more" if len(users) > 1 else "") + f"; add --unit {uid}:{old} for a family rename)"
                          for h in sorted(hdrs)]
    return found


def leftovers_symbol(tree, old, unit):
    """Files / lines that still hold the old name after the edits (the live consumers), and the headers the unit's C includes that still
    declare it (`stale_declarations`)."""
    rx = Mentions(unit, name_re(old))
    q = qualified_re(unit.id, old)
    found = []
    for rel in tree.files():
        if tree.is_history(rel) or is_naming_doc(rel) or rel == unit.psyq:
            continue
        text = tree.read(rel)
        if text is None:
            continue
        pat = rx.at(rel) if unit.owns_symbol_file(rel) else q
        found += [f"{rel}:{n}" for n, line in enumerate(text.split("\n"), 1) if pat.search(line) and not kept(rel, line)]
    seen = set(found)
    found += [x for x in stale_declarations(tree, old, unit) if x.split(" ", 1)[0] not in seen]
    return found


# ---------------------------------------------------------------------------------------------------------- file stems

class StemRules:
    """Where the stem `old` of the unit's C file is named (see the module docstring). `qualified` forms carry the unit in the path and are
    rewritten in every file; the `bare` form is rewritten in the unit's own source directory, and elsewhere only when no other unit has
    a file or a splat row of that stem (`unique`). A bare mention elsewhere of a shared stem is for review."""

    # after the stem: no word character, and no extension of another file (`OLD.h`, `OLD.py`, `OLD.c.inc`): only the C file and its complete
    # known forms (`.c`, `.c.o`, `.o`, `.s`, `.d`, `.rodata`, `.rodata.s`, `.asmproc.d`, `.dbl.o`, ...) are the moved file's, and nothing
    # may follow such a form but a non-filename character
    SUFFIX = r"(?:c(?:\.(?:o|d))?|o|s|d|rodata(?:\.(?:s|o|d))?|asmproc(?:\.d)?|dbl(?:\.(?:o|d|c(?:\.o)?))?)"
    END = r"(?![A-Za-z0-9_]|\.[A-Za-z0-9_])"
    NB = r"(?![A-Za-z0-9_])(?!\.(?!" + SUFFIX + END + r")[A-Za-z0-9_])"

    def __init__(self, tree, unit, old, new):
        self.unit, self.old, self.new = unit, old, new
        q, uid, nb = re.escape(old), re.escape(unit.id), self.NB
        unit_path = r"(?:ovl/)?" + uid if unit.kind == "ovl" else uid
        self.qualified = [
            re.compile(r"(?<![A-Za-z0-9_])(" + re.escape(unit.src_dir) + r"/)" + q + nb),             # src/ovl/st05/OLD.c, build/.../src/main/OLD.c.o
            re.compile(r"(?<![A-Za-z0-9_])(" + unit_path + r"/nonmatchings/)" + q + nb),                # asm/us/ovl/st05/nonmatchings/OLD
            re.compile(r"(?<![A-Za-z0-9_])(" + uid + r"/asm/)" + q + nb),                                # expected/split/st05/asm/OLD.s
            re.compile(r"(?<![A-Za-z0-9_/])(" + uid + r"/)" + q + nb),                                   # st05/OLD, main/OLD (unit/stem)
        ]
        lead = r"(?<![A-Za-z0-9_/.])"
        if GENERIC_STEM.match(old):                      # `text`, `main`: only as the stem of a file name
            self.bare = re.compile(lead + q + r"(?=\.(?:c(?:\.(?:o|d))?|o|s|rodata(?:\.(?:s|o|d))?)" + self.END + ")")
        else:
            self.bare = re.compile(lead + q + nb)
        src_old = f"{unit.src_dir}/{old}.c"
        others = [f for f in tree.files() if f.startswith("src/") and f.endswith(f"/{old}.c") and f != src_old]
        for rel in tree.files():
            if rel.startswith("config/splat.") and rel.endswith(".yaml") and rel != unit.splat and (tree.read(rel) or ""):
                if splat_rows(tree.read(rel), old, old + "\0")[1]:
                    others.append(rel)
        self.unique = not others

    def bare_owned(self, rel):
        return rel.startswith(self.unit.src_dir + "/") or self.unique

    def rewrite(self, rel, line):
        if kept(rel, line):
            return line
        for rx in self.qualified:
            line = rx.sub(lambda m: m.group(1) + self.new, line)
        if self.bare_owned(rel):
            line = self.bare.sub(self.new, line)
        return line

    def left_in(self, rel, line):
        """Does `line` still name the old file as this unit's?"""
        if kept(rel, line):
            return False
        return any(rx.search(line) for rx in self.qualified) or (self.bare_owned(rel) and self.bare.search(line) is not None)

    def ambiguous(self, rel, text):
        """A bare mention of a stem several units share, in a file outside the unit: it may be another unit's file."""
        return not self.bare_owned(rel) and any(self.bare.search(l) and not kept(rel, l) for l in text.split("\n"))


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
    """Rename a key of an acknowledgement list and keep the unit's block sorted (as the generators write it). Every entry with the key moves
    (a lint file lists a path once per rule); the number of keys must be the same after, else the rename is refused."""
    lines = text.split("\n")
    key = re.compile(r"^(\s+)" + re.escape(old_path) + r"(:.*)$")
    idx = [i for i, l in enumerate(lines) if key.match(l)]
    if not idx:
        return text, []
    new_key = re.compile(r"^\s+" + re.escape(new_path) + r":")
    if shift:
        # `units:` -> `<unit>:` block -> `    <object>: {...}` lines; find the block that holds the line and sort its entries
        unit_hdr = re.compile(r"^  " + re.escape(unit.id) + r":\s*$")
        start = next((i for i, l in enumerate(lines) if unit_hdr.match(l)), None)
        if start is None:
            raise RenameError(f"the acknowledgement list has `{old_path}` but no block for `{unit.id}`")
        end = start + 1
        while end < len(lines) and (lines[end].startswith("    ") or not lines[end].strip()):
            end += 1
        block = lines[start + 1:end]
        block = [key.sub(lambda m: m.group(1) + new_path + m.group(2), l) for l in block]
        entries = [l for l in block if l.strip()]
        blanks = [l for l in block if not l.strip()]
        entries.sort(key=lambda l: l.strip().split(":", 1)[0])
        lines[start + 1:end] = entries + blanks
        changed = [(start + 1, f"{new_path} (block sorted)")]
    else:
        for i in idx:
            lines[i] = key.sub(lambda m: m.group(1) + new_path + m.group(2), lines[i])
        # rules: block lines `    <file>: {...}`; keep each run of entries of the same rule sorted by file
        runs = set()
        for i in idx:
            j = i
            while j > 0 and re.match(r"^    \S", lines[j - 1]):
                j -= 1
            k = i
            while k + 1 < len(lines) and re.match(r"^    \S", lines[k + 1]):
                k += 1
            runs.add((j, k))
        for j, k in sorted(runs):
            lines[j:k + 1] = sorted(lines[j:k + 1], key=lambda l: l.strip().split(":", 1)[0])
        changed = [(i + 1, f"{new_path} (entries sorted)") for i in idx]
    after_new = sum(1 for l in lines if new_key.match(l))
    after_old = sum(1 for l in lines if key.match(l))
    if after_new != len(idx) or after_old:
        raise RenameError(f"the acknowledgement list for `{old_path}` is not preserved by the rename ({len(idx)} entries before, {after_new} after, "
                          f"{after_old} still on the old key): regenerate it with its own tool instead")
    return "\n".join(lines), changed


def segment_table_edit(tree, unit, old, new, report):
    """The row of config/ovl_segment_names.yaml for a file rename in an overlay whose splat yaml gen_ovl_yaml generates; nothing for
    any other unit. Refused (RenameError): the table or the inventory missing or refused by gen_ovl_yaml's parser, an OLD stem that is
    neither a generated name nor a name of the table, a table row for OLD as a generated name (the file should carry its name),
    a NEW stem that is a generated name other than OLD's own, or that is not a lower-case stem, or that YAML 1.1 reads as null or a
    boolean (gen_ovl_yaml.descriptive_stem), or that another row gives."""
    splat = tree.read(unit.splat)
    if unit.kind != "ovl" or splat is None or not splat.startswith(gen_ovl_yaml.MARKER):
        return
    text, inv = tree.read(SEGMENT_NAMES), tree.read(f"config/overlays.{VERSION}.yaml")
    if text is None:
        raise RenameError(f"{unit.splat} is generated, but {SEGMENT_NAMES} (its segment names) is missing")
    try:
        ids = [u["id"] for u in yaml.safe_load(inv or "")["units"]]
    except (yaml.YAMLError, TypeError, KeyError) as e:
        raise RenameError(f"config/overlays.{VERSION}.yaml cannot give the unit ids: {e!r}") from None
    try:
        table = gen_ovl_yaml.parse_segment_names(text, ids, where=SEGMENT_NAMES)
    except gen_ovl_yaml.SegmentNamesError as e:
        raise RenameError(str(e)) from None
    rows = table.setdefault(unit.id, {})
    by_name = {v: k for k, v in rows.items()}
    if old in by_name:
        key = by_name[old]
    elif gen_ovl_yaml.DEFAULT_NAME.fullmatch(old):
        if old in rows:
            raise RenameError(f"{SEGMENT_NAMES}: {unit.id}: `{old}` has the row `{rows[old]}`, but the file is still `{old}`")
        key = old
    else:
        raise RenameError(f"{unit.splat} is generated and `{old}` is neither a generated segment name nor a name in {SEGMENT_NAMES}")
    if new == key:
        rows.pop(key, None)
    elif not gen_ovl_yaml.descriptive_stem(new):
        raise RenameError(f"`{new}` cannot name a generated segment ({key}): a lower-case stem other than a generated name"
                          f" and other than a word YAML 1.1 reads as null or a boolean")
    elif new in by_name and by_name[new] != key:
        raise RenameError(f"{SEGMENT_NAMES}: {unit.id}: `{new}` already names {by_name[new]}")
    else:
        rows[key] = new
    if not rows:
        del table[unit.id]
    out = gen_ovl_yaml.dump_segment_names(table, ids)
    if out != text:
        tree.set(SEGMENT_NAMES, out)
        report.edit(SEGMENT_NAMES, [(0, f"{unit.id}: {key}: {new}" if new != key else f"{unit.id}: {key}: (row dropped)")])


def rename_file(tree, unit, old, new, report):
    """Rename the C file; returns the StemRules, which also say what a leftover is."""
    if not re.fullmatch(r"[A-Za-z][\w]*", new):
        raise RenameError(f"`{new}` is not a file stem")
    src_old, src_new = f"{unit.src_dir}/{old}.c", f"{unit.src_dir}/{new}.c"
    if not (tree.root / src_old).is_file():
        raise RenameError(f"{src_old} does not exist")
    if (tree.root / src_new).exists():
        raise RenameError(f"{src_new} exists already")
    # the splat rows of the unit must name the stem
    splat = tree.read(unit.splat)
    if splat is None:
        raise RenameError(f"{unit.splat} is missing")
    new_splat, changed = splat_rows(splat, old, new)
    if not changed:
        raise RenameError(f"{unit.splat} has no segment row for `{old}`")
    rules = StemRules(tree, unit, old, new)
    segment_table_edit(tree, unit, old, new, report)
    tree.set(unit.splat, new_splat)
    report.note(f"  git mv {src_old} {src_new}")
    tree.moves.append((src_old, src_new))
    report.edit(unit.splat, changed)
    for rel in tree.files():
        if rel in (unit.splat, SEGMENT_NAMES) or tree.is_history(rel):
            continue
        text = tree.read(rel)
        if text is None:
            continue
        if rel == f"config/shift_acknowledged.{VERSION}.yaml":
            new_text, changed = ack_rename(text, unit, f"{unit.src_dir}/{old}.c.o", f"{unit.src_dir}/{new}.c.o", True)
        elif rel == "config/pc_lint_acknowledged.yaml":
            new_text, changed = ack_rename(text, unit, src_old, src_new, False)
        else:
            outl, changed = [], []
            for n, line in enumerate(text.split("\n"), 1):
                nl = rules.rewrite(rel, line)
                if nl != line:
                    changed.append((n, nl))
                outl.append(nl)
            new_text = "\n".join(outl)
            if rules.ambiguous(rel, new_text):
                report.review.append(rel)
        if changed:
            tree.set(rel, new_text)
            report.edit(rel, changed)
    return rules


def leftovers_stem(tree, unit, rules):
    found = []
    for rel in tree.files():
        if tree.is_history(rel) or rel in (unit.splat, SEGMENT_NAMES):
            continue
        text = tree.read(rel)
        if text is None:
            continue
        found += [f"{rel}:{n}" for n, line in enumerate(text.split("\n"), 1) if rules.left_in(rel, line)]
    return found


def stale_outputs(root, unit, old):
    """The generated leftovers of the old file name that git ignores (an `expected/` object, a `build/` object, an `asm/` folder): [Path].
    A path git does not ignore is never listed."""
    root = Path(root)
    src_mid = f"/{unit.src_dir}/"
    out = []
    for top in ("build", "expected"):
        base = root / top
        if not base.is_dir():
            continue
        for dirpath, dirs, names in os.walk(base):
            rel_dir = "/" + Path(dirpath).relative_to(root).as_posix() + "/"
            if rel_dir.startswith("/build/pc/sdl3/"):    # a third-party build tree has a src/main of its own
                dirs[:] = []
                continue
            for n in names:
                if src_mid in rel_dir and (n == old or n.startswith(old + ".")):
                    out.append(Path(dirpath) / n)
                elif rel_dir == f"/expected/split/{unit.id}/asm/" and n == f"{old}.s":
                    out.append(Path(dirpath) / n)
                elif unit.is_global and rel_dir.endswith("/functest/") and (n.startswith(old + ".") and n.endswith(".o")):
                    out.append(Path(dirpath) / n)
    nm = root / "asm" / VERSION / unit.path / "nonmatchings" / old
    if nm.is_dir():
        out.append(nm)
    if (root / ".git").exists() and out:
        ignored = subprocess.run(["git", "-C", str(root), "check-ignore", "--stdin", "-z"], input="\0".join(p.relative_to(root).as_posix() for p in out) + "\0",
                                 capture_output=True, text=True).stdout.split("\0")
        out = [p for p in out if p.relative_to(root).as_posix() in ignored]
    return sorted(out)


def orphan_stems(root, unit):
    """The file stems that generated outputs of this unit still carry but that no source file or splat segment names any more: what a
    merge leaves behind when it brings in a file rename made in another tree (a rename run in this tree removes its own: stale_outputs)."""
    root = Path(root)
    src_mid = f"/{unit.src_dir}/"
    stems = set()
    for top in ("build", "expected"):
        base = root / top
        if not base.is_dir():
            continue
        for dirpath, dirs, names in os.walk(base):
            rel_dir = "/" + Path(dirpath).relative_to(root).as_posix() + "/"
            if rel_dir.startswith("/build/pc/sdl3/"):    # a third-party build tree has a src/main of its own
                dirs[:] = []
                continue
            if src_mid in rel_dir:
                stems.update(n.split(".", 1)[0] for n in names)
            elif rel_dir == f"/expected/split/{unit.id}/asm/":
                stems.update(n[:-2] for n in names if n.endswith(".s"))
    nm = root / "asm" / VERSION / unit.path / "nonmatchings"
    if nm.is_dir():
        stems.update(d.name for d in nm.iterdir() if d.is_dir())
    splat = root / unit.splat
    yaml_text = re.sub(r"#[^\n]*", "", splat.read_text()) if splat.is_file() else ""     # a comment naming a stem does not keep it
    return sorted(st for st in stems if st and not (root / unit.src_dir / f"{st}.c").exists() and not re.search(rf"\b{re.escape(st)}\b", yaml_text))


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
    ap = argparse.ArgumentParser(prog="rename.py", description=__doc__.split("\n\n")[0],
                                 epilog="Never rewritten: docs/naming.md, docs/naming-log.md, docs/naming/, docs/naming-log/ and history (handoffs/, .team/, HANDOFF.md, "
                                        "docs/progress.csv, docs/claims.md, docs/claims-archive.md: claim rows record what a task claimed; add the running "
                                        "rename's own row by hand).")
    sub = ap.add_subparsers(dest="cmd", required=True)
    for cmd in ("func", "data"):
        p = sub.add_parser(cmd)
        p.add_argument("old")
        p.add_argument("new")
        p.add_argument("--unit", action="append", default=[], help="main, logo, an overlay id, or ID:OLD for a family with an OLD per unit")
        p.add_argument("--address", type=lambda s: int(s, 0), help="the address, when the name does not carry it and the symbols file has no line")
        p.add_argument("--allow-asm", action="store_true", help="rename a function that is still INCLUDE_ASM")
        p.add_argument("--dry-run", action="store_true")
    p = sub.add_parser("field", help="rename one struct member by its declaring type")
    p.add_argument("type")
    p.add_argument("old")
    p.add_argument("new")
    p.add_argument("--force-unresolved", action="store_true", help="leave listed uncertain sites unchanged")
    p.add_argument("--dry-run", action="store_true")
    p = sub.add_parser("file")
    p.add_argument("old")
    p.add_argument("new")
    p.add_argument("--unit", action="append", default=[])
    p.add_argument("--no-docs", action="store_true", help="leave docs/ alone: tools/renamedocs.py rewrites it once, after the last rename set")
    p.add_argument("--dry-run", action="store_true")
    p = sub.add_parser("clean", help="remove the git-ignored generated outputs of file stems that no source or splat segment names (left by a merged file rename)")
    p.add_argument("--unit", action="append", default=[], help="main, logo or an overlay id (default: main and logo)")
    p.add_argument("--dry-run", action="store_true")
    p = sub.add_parser("batch")
    p.add_argument("file")
    p.add_argument("--dry-run", action="store_true")
    a = ap.parse_args(argv)
    if a.cmd == "clean":
        try:
            units = [Unit(u) for u in (a.unit or ["main", "logo"])]
        except RenameError as e:
            print(f"rename.py: {e}", file=out)
            return 2
        gone = [p for unit in units for st in orphan_stems(root, unit) for p in stale_outputs(root, unit, st)]
        for p in gone:
            print(("  would remove: " if a.dry_run else "  removed: ") + Path(p).relative_to(root).as_posix(), file=out)
            if not a.dry_run:
                shutil.rmtree(p) if p.is_dir() else p.unlink()
        print(f"{len(gone)} stale generated output(s)" + ("" if not a.dry_run else " (dry run: nothing removed)"), file=out)
        return 0
    if a.cmd == "batch":
        rc = 0
        for line in Path(a.file).read_text().splitlines():
            line = line.split("#", 1)[0].strip()
            if line:
                rc = max(rc, run(root, shlex.split(line) + (["--dry-run"] if a.dry_run else []), out))
        return rc
    tree = Tree(root)
    tree.skip_docs = getattr(a, "no_docs", False)
    report = Report()
    try:
        tree.inspect()
        if a.cmd == "field":
            from rename_field import rename_field
            return rename_field(tree, a, out)
        units = parse_units(a.unit, a.old)
        if a.cmd == "file" and len(units) != 1:
            raise RenameError("file takes exactly one --unit")
        done = []
        for unit, old in units:
            report.note(f"{a.cmd} {old} -> {a.new} ({unit.id})")
            if a.cmd == "file":
                rules = rename_file(tree, unit, old, a.new, report)
                done.append((unit, old, rules))
            else:
                rename_symbol(tree, a.cmd, old, a.new, unit, a.address, a.allow_asm, report)
                done.append((unit, old, None))
        # the pending result is searched before anything is written: a live consumer of the old name refuses the rename
        left = []
        for unit, old, rules in done:
            left += leftovers_stem(tree, unit, rules) if a.cmd == "file" else leftovers_symbol(tree, old, unit)
        if a.cmd != "file":
            left += shared_header_users(tree, done)
        if left:
            raise Leftover("the rename would leave the old name in live files (nothing written):\n" + "\n".join("  " + x for x in left[:60]))
    except Leftover as e:
        print(f"rename.py: {e}", file=out)
        return 1
    except RenameError as e:
        print(f"rename.py: {e}", file=out)
        return 2
    report.flush(out)
    stale = [p for unit, old, _ in done for p in stale_outputs(root, unit, old)] if a.cmd == "file" else []
    if a.dry_run:
        print(f"dry run: {len(tree.edits)} file(s) would change, {len(tree.moves)} move(s); nothing written", file=out)
        for p in stale:
            print(f"  stale output that a real run removes: {Path(p).relative_to(root).as_posix()}", file=out)
        if report.review:
            print("review (mention the name without the unit):", ", ".join(sorted(set(report.review))), file=out)
        return 0
    tree.apply()
    for p in stale:
        shutil.rmtree(p) if p.is_dir() else p.unlink()
    # the same search on the files as written
    check = Tree(root)
    check.skip_docs = tree.skip_docs
    left = []
    for unit, old, rules in done:
        left += leftovers_stem(check, unit, rules) if a.cmd == "file" else leftovers_symbol(check, old, unit)
    print(f"wrote {len(tree.edits)} file(s), {len(tree.moves)} move(s)" + (f", removed {len(stale)} stale generated output(s)" if stale else ""), file=out)
    if left:
        print("rename.py: the old name is still named by live files:", file=out)
        for s in left[:60]:
            print("  " + s, file=out)
        return 1
    if report.review:
        print("review: these files mention the old name without the unit; check by hand (another unit's file or function of the same "
              "name or address, or this one):", file=out)
        for s in sorted(set(report.review))[:40]:
            print("  " + s, file=out)
        if len(set(report.review)) > 40:
            print(f"  ... and {len(set(report.review)) - 40} more", file=out)
        return 3
    print("next: make; make check; make expected; make pc-check; make pc-test", file=out)
    return 0


def main(argv=None):
    return run(ROOT, sys.argv[1:] if argv is None else argv)


if __name__ == "__main__":
    sys.exit(main())

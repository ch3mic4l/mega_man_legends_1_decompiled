#!/usr/bin/env python3
"""m2c for one function of the M4 loop (docs/PLAN.md section 2.6).

    .venv/bin/python tools/decompile.py func_X            # print m2c's C
    .venv/bin/python tools/decompile.py func_X --write    # ... and put it where the INCLUDE_ASM was
    ninja && .venv/bin/python tools/diff.py func_X

The unit comes from tools/diff.py's lookup (the expected objects of `make expected`; `--unit` if several units
have the name). The function's `INCLUDE_ASM("<folder>", func_X);` line names its splat `.s`
(`<folder>/func_X.s`) and, through `<folder>`, the unit's data directory (`asm/us/<unit>/data/`).

m2c runs as `--target mipsel-gcc-c` (little-endian MIPS, gcc idioms) with `--context` the unit's context
(tools/m2ctx.py: the C file's headers, typedefs, declarations, as the build sees them). It reads, besides the
function's `.s`, every other `.s` that defines a rodata symbol (`jtbl_*`, `D_*`) the function uses: the
`INCLUDE_RODATA` files next to it (`<folder>/D_*.s`, rodata that splat could not move into one function) and the
unit's `*.rodata.s`, plus, for a `jtbl_*`, any data `.s` that defines it (overlays keep their jump tables in
`data`). Splat wrote those tables as raw words (`.word 0x801016DC`), which m2c cannot read (it dies on "jtbl list
must not be empty"): `relabel_jump_tables` gives m2c scratch copies in which the words of a table the function uses
that point into the function are `.word .L<ADDR>` and the case targets carry their `.L<ADDR>:` label; a table that was named
since (docs/naming.md) is taken only with switch evidence (its word feeds the function's `jr`, or the symbols files list it as
`type:jtbl`) and gets the m2c-readable alias `jtbl_<ADDR>` in the copies; the files on disk are not changed. LOGO and main migrate rodata into the function files (`migrate_rodata_to_functions: True`), so their
`switch` tables and single-use strings are already in the function's own `.s`; a symbol several functions share is
an `INCLUDE_RODATA` file. `%gp_rel(sym)($gp)` accesses in main need nothing extra: m2c reads them as accesses to `sym`.

`--write` replaces exactly that function's `INCLUDE_ASM(...)` line with m2c's output. m2c's list of undeclared
functions and globals goes above the function, made C that the compiler takes: an unknown return type is
`void` (also inside a pointer type), a prototype with an unknown parameter type is `()`, a data symbol of
unknown type is `extern s32`, an unknown-type symbol named `func_*` or marked `type:func` in the unit's symbol files
(tools/symfile.py) is a function (`void f();`). A declaration the file already has is not
repeated: m2c leaves out what the context declares, and a one-declarator declaration whose identifier the context
declares, or that an earlier one declares, is dropped (an inferred struct definition stays whole). In a unit with a small-data
limit (main, -G32) a data symbol the function's asm reaches with %hi/%lo, not `%gp_rel`, gets a comment: as a
scalar `extern` it would be addressed through $gp, so it must be declared larger than -G or unsized. Warnings
on stderr: `M2C_*` macros or a `?` (unknown type) in the output, and jump tables (see below). Nothing else in the file is
touched. It refuses if the function's line is not there (already C), appears more than once, or sits inside
a conditional group that mentions NON_MATCHING (any branch; a FUNCTIONAL function already has its C; edit that).
INCLUDE_ASM text inside comments and string literals is ignored; the file's line endings are kept.

A function with a jump table decompiles to a `switch`. In LOGO and main the table is in the function's own `.s`
and leaves with it once the function is C (cc1 emits its own), but see docs/rodata.md for which functions can
match in `game.c`. In an overlay the table stays in the unit's `data` `.s`, whose `.L<addr>` targets no longer
exist once the function is C, so the link fails until that table is removed by hand; `--write` warns. The C is raw
m2c output: `void *arg0` with `arg0->unk4` does not compile until it has a struct; that is the hand-fixing work of
the loop, not something this tool guesses at.

Usage: decompile.py FUNC [--unit NAME] [--write] [m2c options...]
  anything else on the command line goes to m2c (e.g. `-P 4`, `--no-switches`, `--reg-vars s0,s1`)
Exit status: 0 done, 2 error or refusal.
"""
import argparse
import bisect
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import diff  # noqa: E402  (unit lookup)
import m2ctx  # noqa: E402
import symfile  # noqa: E402  (which names are functions)

M2C_TARGET = "mipsel-gcc-c"
DIRECTIVE = re.compile(r"\s*#\s*(ifdef|ifndef|if|elifdef|elifndef|elif|else|endif)\b")
ENCODING = ("utf-8", "surrogateescape")                 # lossless for any bytes, so untouched text stays identical


class DecompError(Exception):
    """A refusal or an environment problem: exit status 2."""


# --- the INCLUDE_ASM line ----------------------------------------------------------------------------

def scan_source(text):
    """(code, literal_free, open_comment_lines) for a C file's text; both strings keep every offset and newline.
    `code` has the comments blanked; `literal_free` also has the insides of string and character literals blanked
    (quotes stay). `open_comment_lines`: the lines (indices) on which a comment starts and runs on past the
    line's end."""
    n = len(text)
    code, lit = list(text), list(text)
    starts = [0] + [i + 1 for i, c in enumerate(text) if c == "\n"]
    open_lines = set()

    def blank(chars, a, b):
        for k in range(a, min(b, n)):
            if text[k] not in "\r\n":
                chars[k] = " "

    i = 0
    while i < n:
        c = text[i]
        if c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            blank(lit, i + 1, j)
            i = j + 1
        elif text.startswith("/*", i):
            end = text.find("*/", i + 2)
            end = n if end < 0 else end + 2
            blank(code, i, end)
            blank(lit, i, end)
            if "\n" in text[i:end] or end == n:
                open_lines.add(bisect.bisect_right(starts, i) - 1)
            i = end
        elif text.startswith("//", i):
            end = i
            while True:                                 # a backslash before the newline continues the comment
                end = text.find("\n", end)
                if end < 0:
                    end = n
                    break
                if text[:end].rstrip("\r").endswith("\\"):
                    end += 1
                    continue
                break
            blank(code, i, end)
            blank(lit, i, end)
            if "\n" in text[i:end]:
                open_lines.add(bisect.bisect_right(starts, i) - 1)
            i = end
        else:
            i += 1
    return "".join(code), "".join(lit), open_lines


def find_include_asm(text, func):
    """[(line index, folder, in_non_matching)] of the `INCLUDE_ASM("folder", func);` lines of a C file, real
    ones only: text inside comments and string literals does not count. `in_non_matching` is true if a
    conditional group enclosing the line (any of its `#if`/`#elif`/`#else` directives, also those after the line,
    continuation lines joined) mentions NON_MATCHING."""
    code, lit, open_lines = scan_source(text)
    lines, lit_lines, raw_lines = code.split("\n"), lit.split("\n"), text.split("\n")
    pat = re.compile(r'\s*INCLUDE_ASM\(\s*"([^"]+)"\s*,\s*' + re.escape(func) + r'\s*\)\s*;\s*$')
    stack, found, i = [], [], 0                          # stack: groups, each [mentions NON_MATCHING]
    while i < len(lines):
        m = DIRECTIVE.match(lit_lines[i])
        if m:
            logical = lit_lines[i]
            while logical.rstrip("\r").endswith("\\") and i + 1 < len(lines):
                i += 1
                logical = logical.rstrip("\r")[:-1] + " " + lit_lines[i]
            kind = m.group(1)
            if kind in ("if", "ifdef", "ifndef"):
                stack.append([False])
            if stack and kind != "endif" and "NON_MATCHING" in logical:
                stack[-1][0] = True
            if kind == "endif" and stack:
                stack.pop()
            i += 1
            continue
        m = pat.match(lines[i])
        if m and lit_lines[i].lstrip().startswith("INCLUDE_ASM"):
            if not raw_lines[i].lstrip().startswith("INCLUDE_ASM"):
                raise DecompError(f"line {i + 1}: something (a comment's end, or a closed comment) precedes "
                                  f"INCLUDE_ASM({func}) on its line: move it by hand first")
            if i in open_lines:
                raise DecompError(f"line {i + 1}: a comment starts on the INCLUDE_ASM({func}) line and runs onto "
                                  "the next: move it by hand first")
            found.append((i, m.group(1), list(stack)))
        i += 1
    return [(i, folder, any(g[0] for g in groups)) for i, folder, groups in found]


def locate(text, func, source):
    """(line index, folder) of the one replaceable INCLUDE_ASM line of `func`, or a DecompError."""
    found = find_include_asm(text, func)
    if not found:
        raise DecompError(f'{source} has no `INCLUDE_ASM("...", {func});` line: is {func} already C?')
    if len(found) > 1:
        lines = ", ".join(str(i + 1) for i, _, _ in found)
        raise DecompError(f"{func} is INCLUDE_ASM'd {len(found)} times in {source} (lines {lines}): fix that by hand first")
    idx, folder, in_nm = found[0]
    if in_nm:
        raise DecompError(f"{func} is inside a NON_MATCHING block in {source} (line {idx + 1}): it is FUNCTIONAL "
                          "already, edit its C")
    return idx, folder


def replace_line(text, idx, new_lines):
    """`text` with line `idx` replaced by `new_lines`; no other line changes. The new lines end like the replaced
    one (`\\r\\n` if it did; the last line of a file with no final newline is followed by none)."""
    lines = text.split("\n")
    eol = "\r" if lines[idx].endswith("\r") else ""
    last = idx == len(lines) - 1
    if last and not eol and idx > 0 and lines[idx - 1].endswith("\r"):
        eol = "\r"
        new = [l + eol for l in new_lines[:-1]] + new_lines[-1:]
    else:
        new = [l + eol for l in new_lines]
    lines[idx:idx + 1] = new
    return "\n".join(lines)


# --- m2c's inputs and output ---------------------------------------------------------------------------

def link_of(folder):
    """The link unit of a splat nonmatchings folder: `asm/us/main/nonmatchings/game` -> `main`, `asm/us/ovl/st03/nonmatchings/x` -> `st03`."""
    parts = Path(folder).parts[2:]
    return parts[1] if parts[:1] == ("ovl",) and len(parts) > 1 else (parts[0] if parts else "")


def data_dir(folder):
    """The unit's splat data directory: `asm/us/main/nonmatchings/game` -> `asm/us/main/data`."""
    head, sep, _ = folder.partition("/nonmatchings/")
    if not sep:
        raise DecompError(f"{folder}: not a splat nonmatchings folder (…/nonmatchings/<file>)")
    return Path(head) / "data"


RODATA_SYM = re.compile(r"\b(?:jtbl|D)_[0-9A-Fa-f]+\b")
OPERAND_SYM = re.compile(r"%(?:hi|lo|gp_rel|got)\((\w+)")


def defined_labels(text):
    return set(re.findall(r"^\s*(?:dlabel|glabel|jlabel)\s+(\w+)", text, re.M))


def referenced_data(root, text):
    """The data symbols `text` (a function's `.s`) refers to: `jtbl_<ADDR>` / `D_<ADDR>`, and a global that was named (docs/naming.md) is
    found by its symbols-file entry (a `%hi/%lo` operand that the unit's symbol files list without `type:func`)."""
    import symfile
    named = symfile.data_names(root)
    return set(RODATA_SYM.findall(text)) | {n for n in OPERAND_SYM.findall(text) if n in named}


def is_function_s(path):
    """A function's `.s` in a nonmatchings folder: `func_<ADDR>.s`, or (a function with a name, docs/naming.md) the file that defines `glabel <its stem>`.
    The folder's other files are `INCLUDE_RODATA` blobs."""
    path = Path(path)
    return path.name.startswith("func_") or f"glabel {path.stem}\n" in path.read_text() + "\n"


def asm_inputs(root, folder, func):
    """The `.s` files for m2c: the function's, plus every file that defines a rodata symbol (`jtbl_*`, `D_*`) the
    function's own `.s` uses but does not define: `INCLUDE_RODATA` files in `folder`, the unit's `*.rodata.s`, and,
    for a `jtbl_*` only, any other data `.s` (an overlay keeps its jump tables in `data`)."""
    root = Path(root)
    fn_s = root / folder / f"{func}.s"
    if not fn_s.is_file():
        raise DecompError(f"{fn_s.relative_to(root)} is missing: run `make` (splat writes it)")
    text = fn_s.read_text()
    need = referenced_data(root, text) - defined_labels(text)
    files = [fn_s]
    if not need:
        return files
    ddir = root / data_dir(folder)
    rodata = sorted(p for p in (root / folder).glob("*.s") if not is_function_s(p))
    if ddir.is_dir():
        rodata += sorted(ddir.glob("*.rodata.s"))
    # an overlay keeps its jump tables in `data`: a data `.s` that defines a still-missing symbol is taken when that symbol is a jump table
    # of the function (a `jtbl_*` name, or, once the table was named, a block of case-target words: `table_names`)
    for f in rodata:
        if need & defined_labels(f.read_text()):
            files.append(f)
    missing = need - set().union(*(defined_labels(f.read_text()) for f in files))
    if missing and ddir.is_dir():
        for f in sorted(ddir.glob("*.s")):
            if f in rodata:
                continue
            ftext = f.read_text()
            here = missing & defined_labels(ftext)
            if here and (here & table_names(text, [ftext], symfile.jump_tables(root, link_of(folder)))):
                files.append(f)
    return files


def foreign_jtbls(root, folder, func):
    """The jump tables the function uses that its own `.s` does not define (an overlay's data `.s` holds them): `jtbl_*` names, and
    the tables that were named since, found by the structure of their block (`table_names`)."""
    text = (Path(root) / folder / f"{func}.s").read_text()
    others = [f.read_text() for f in asm_inputs(root, folder, func)[1:]]
    return sorted(table_names(text, others, symfile.jump_tables(root, link_of(folder))) - defined_labels(text))


INSN_ADDR = re.compile(r"^\s*/\*\s*\S+\s+([0-9A-Fa-f]{8})\s+[0-9A-Fa-f]{8}\s*\*/")
RAW_WORD = re.compile(r"^(?P<head>\s*(?:/\*.*?\*/\s*)?)\.word\s+0x(?P<val>[0-9A-Fa-f]{8})\s*$")
BLOCK_LABEL = re.compile(r"^\s*(dlabel|glabel|jlabel|enddlabel|endlabel|nonmatching)\s+(\w+)")
LOCAL_LABEL = re.compile(r"^\s*(\.L\w+):", re.M)


CASE_WORD = re.compile(r"^\s*(?:/\*.*?\*/\s*)?\.word\s+(?:\.L(?P<lab>[0-9A-Fa-f]+)|0x(?P<raw>[0-9A-Fa-f]{8}))\s*$")
PAD_WORD = re.compile(r"^\s*(?:/\*.*?\*/\s*)?\.word\s+(?:0[xX]0+|0)\s*$")
SECTION_DIRECTIVE = re.compile(r"^\s*(?:\.section\b|\.text\b|\.data\b|\.rdata\b|\.rodata\b)")


INSN_LINE = re.compile(r"^\s*(?:/\*.*?\*/\s*)?(?P<op>[a-z][a-z0-9.]*)\b\s*(?P<args>[^#/\n]*?)\s*$")
NOT_INSN = frozenset("glabel dlabel jlabel endlabel enddlabel nonmatching".split())
TABLE_LOAD = re.compile(r"^(\$\w+)\s*,\s*%(?:lo|gp_rel)\((\w+)\)\((\$\w+)\)$")
NO_RESULT = frozenset("sw sh sb swl swr beq bne beqz bnez bgez bgtz blez bltz j jr jal jalr".split())


def switch_tables(fn_text):
    """The symbols the function's `.s` loads a word of that then feeds a `jr`: the usual switch, `sll` / `addu` of the index onto the table's
    base, `lw $r, %lo(SYM)($base)`, `jr $r` within a few instructions (a `nop` or a delay slot between). Ordinary data a function loads
    and returns, even a word that happens to be an address of the function, is not one."""
    ins = []
    for l in fn_text.split("\n"):
        m = INSN_LINE.match(l)
        if m and m["op"] not in NOT_INSN:
            ins.append((m["op"], [a.strip() for a in m["args"].split(",")]))
    found = set()
    for i, (op, args) in enumerate(ins):
        m = TABLE_LOAD.match(", ".join(args)) if op == "lw" else None
        if not m or m[1] == "$ra":
            continue
        rt, sym, base = m.groups()
        # the base register was built from the scaled index
        built = any(o == "addu" and a[0] == base for o, a in ins[max(0, i - 6):i])
        scaled = any(o == "sll" for o, a in ins[max(0, i - 10):i])
        for o, a in ins[i + 1:i + 5]:
            if o == "jr" and a == [rt]:
                if built and scaled:
                    found.add(sym)
                break
            if a and a[0] == rt and o not in NO_RESULT:      # overwritten before the jump
                break
    return found


def table_names(fn_text, other_texts=(), listed=frozenset()):
    """The jump tables the function (`fn_text`, one function's `.s`) uses, among the texts (its own and `other_texts`): a symbol the function
    takes the address of (`%hi/%lo/%gp_rel` operand, or a `jtbl_*` / `D_*` token) that is a `jtbl_*`, or, once the table was named
    (docs/naming.md), whose block (from its `dlabel` to the next label or section) is made only of case-target words (`.word .L<ADDR>`, or a
    raw `.word 0x<ADDR>` that is the address of an instruction of this function, then, after at least one of them, any zero alignment
    padding words: splat emits them at the end of a table's block) AND that is shown to be a table: the loaded word feeds a
    `jr` (`switch_tables`), or the symbols files list it as a jump table (`listed`, `type:jtbl`). Case-target contents alone are not
    enough: ordinary data may hold such an address."""
    insn = {int(m.group(1), 16) for l in fn_text.split("\n") if (m := INSN_ADDR.match(l))}
    used = set(OPERAND_SYM.findall(fn_text)) | set(RODATA_SYM.findall(fn_text))
    found = {n for n in used if n.startswith("jtbl_")}
    evidence = switch_tables(fn_text) | (set(listed) & used)
    for text in [fn_text, *other_texts]:
        cur, words, ok, padded = None, 0, True, False

        def close():
            if cur in used and cur in evidence and words and ok:
                found.add(cur)
        for l in text.split("\n"):
            m = BLOCK_LABEL.match(l)
            if m or SECTION_DIRECTIVE.match(l):
                close()
                cur, words, ok, padded = (m[2] if m and m[1] in ("dlabel", "glabel", "jlabel") else None), 0, True, False
                continue
            if cur is None or not l.strip() or l.lstrip().startswith(("/*", "//", "#")) and ".word" not in l:
                continue
            w = CASE_WORD.match(l)
            if w and not padded and (w["lab"] or int(w["raw"], 16) in insn):
                words += 1
            elif words and PAD_WORD.match(l):               # trailing zero padding, after the case entries only
                padded = True
            else:
                ok = False
        close()
    return found


M2C_TABLE_PREFIX = re.compile(r"^(?:jtbl|jpt_|lbl_|jumptable_)")


def relabel_jump_tables(fn_text, other_texts=(), listed=frozenset()):
    """(fn_text, other_texts) with the jump tables the function uses made readable for m2c. Splat's overlay
    `data` files hold a table as raw words (`.word 0x801016DC`) when the table was not recognised before the data
    was written, and the function's `.s` has no `.L` label at such a case target (only at branch targets): m2c reads
    a jump table only as `.word .L<addr>` entries and dies on an empty one ("jtbl list must not be empty"). Every
    word of a table block the function uses whose value is the address of an instruction of the function becomes
    `.word .L<ADDR>` (the form splat writes), and the function gets the `.L<ADDR>:` label that is missing. m2c also
    finds a table only under a `jtbl` / `jpt_` / `lbl_` / `jumptable_` name: a table that was named (docs/naming.md) gets the alias
    `jtbl_<ADDR>` (its definition and every operand, consistently). Nothing else changes; the files on disk are not touched.
    `other_texts`: the data files' texts, returned in the same order. `listed`: see `table_names`."""
    insn = {}
    lines = fn_text.split("\n")
    for i, l in enumerate(lines):
        m = INSN_ADDR.match(l)
        if m:
            insn[int(m.group(1), 16)] = i
    used = table_names(fn_text, other_texts, listed)
    targets, address = set(), {}
    new_others = []
    for text in [fn_text, *other_texts]:
        out, cur = [], None
        for l in text.split("\n"):
            m = BLOCK_LABEL.match(l)
            if m:                                           # a table runs from its `dlabel` to the next label
                cur = m[2] if m[1] in ("dlabel", "glabel", "jlabel") and m[2] in used else None
            elif l.lstrip().startswith(".section"):
                cur = None
            elif cur and cur not in address and (a := INSN_ADDR.match(l)):
                address[cur] = a.group(1).upper()
            w = RAW_WORD.match(l) if cur else None
            if w and (v := int(w["val"], 16)) in insn:
                targets.add(v)
                l = f"{w['head']}.word .L{v:08X}"
            out.append(l)
        new_others.append("\n".join(out))
    fn_new = new_others[0]
    if targets:
        have = {m[1] for m in LOCAL_LABEL.finditer(fn_new)}
        lines = fn_new.split("\n")
        # one label before each target instruction (iterate from the bottom so indices stay valid)
        for v in sorted(targets, reverse=True):
            if f".L{v:08X}" not in have:
                lines.insert(insn[v], f".L{v:08X}:")
        fn_new = "\n".join(lines)
    texts = [fn_new, *new_others[1:]]
    taken = set().union(*(set(re.findall(r"\bjtbl_\w+", t)) for t in texts))
    for name in sorted(used):
        if not M2C_TABLE_PREFIX.match(name):
            alias = f"jtbl_{address[name]}" if name in address and f"jtbl_{address[name]}" not in taken else f"jtbl_{name}"
            taken.add(alias)
            rx = re.compile(r"(?<![\w.])" + re.escape(name) + r"(?!\w)")
            texts = [rx.sub(alias, t) for t in texts]
    return texts[0], texts[1:]


def patched_inputs(files, tmpdir, listed=frozenset()):
    """`files` (`asm_inputs`' list: the function's `.s` first) as the files m2c should read: the same, with the
    jump tables relabelled and aliased (`relabel_jump_tables`) in copies under `tmpdir` when any needs it."""
    texts = [Path(f).read_text() for f in files]
    fn_new, others = relabel_jump_tables(texts[0], texts[1:], listed)
    if [fn_new, *others] == texts:
        return list(files)
    out = []
    for i, (f, t) in enumerate(zip(files, [fn_new, *others])):
        p = Path(tmpdir) / f"{i}_{Path(f).name}"
        p.write_text(t)
        out.append(p)
    return out


def m2c_command():
    exe = Path(sys.executable).parent / "m2c"
    if not exe.is_file():
        found = shutil.which("m2c")
        if not found:
            raise DecompError("m2c not found in .venv: run `make setup`")
        exe = Path(found)
    return [str(exe)]


def run_m2c(root, func, files, ctx, extra):
    cmd = [*m2c_command(), "--target", M2C_TARGET, "--context", str(ctx), "--function", func, *extra,
           *[str(f) for f in files]]
    r = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    if r.returncode or not r.stdout.strip():
        raise DecompError(f"m2c failed (exit {r.returncode}):\n{(r.stderr or r.stdout).strip()}")
    if r.stderr.strip():
        print(r.stderr.strip(), file=sys.stderr)
    return r.stdout


FUNC_EXTERN = re.compile(r"^(?P<ret>[^()=]+?)\s+(?P<name>\w+)\((?P<params>.*)\);\s*/\* extern \*/\s*$")
DATA_EXTERN = re.compile(r"^extern\s+(?P<type>\?|[^;=()]+?)\s*(?P<name>\w+)(?P<arr>\[[^\]]*\])?;\s*$")
FUNC_HEAD = re.compile(r"^[^\s/#].*\)\s*\{\s*$")


def split_declarations(lines):
    """`lines` (m2c's preamble, or a context file) as complete top-level declarations: [[line, ...], ...].
    A declaration runs to the `;` outside braces, so a struct definition stays whole; a comment-only line is
    its own item; blank lines between items are dropped."""
    groups, cur, depth = [], [], 0
    for l in lines:
        code = re.sub(r"/\*.*?\*/", "", l)
        if not cur and not l.strip():
            continue
        cur.append(l)
        depth = max(0, depth + code.count("{") - code.count("}"))
        if depth == 0 and (code.rstrip().endswith(";") or not code.strip()):
            groups.append(cur)
            cur = []
    if cur:
        groups.append(cur)
    return groups


def split_output(out):
    """(declarations, function lines) of m2c output: m2c lists the globals, functions and inferred structs the
    context does not declare, then a blank line, then the function. The declarations are
    `split_declarations`' lists."""
    lines = out.rstrip("\n").split("\n")
    for i, l in enumerate(lines):
        if FUNC_HEAD.match(l) and not FUNC_EXTERN.match(l):
            return split_declarations(lines[:i]), lines[i:]
    raise DecompError("could not find the function in m2c's output:\n" + out)


def fix_declaration(line, funcs=frozenset()):
    """One of m2c's declaration lines as C the compiler takes (see the module docstring). `funcs`: the names the
    unit's symbol files mark `type:func`; an unknown-type symbol of that name, like one named `func_*`, is a function."""
    m = FUNC_EXTERN.match(line)
    if m:
        ret, name, params = m["ret"].strip(), m["name"], m["params"].strip()
        return f"{ret.replace('?', 'void')} {name}({'' if '?' in params else params});"
    m = DATA_EXTERN.match(line)
    if m:
        typ, name, arr = m["type"].strip(), m["name"], m["arr"] or ""
        if typ == "?":
            return f"void {name}();" if name.startswith("func_") or name in funcs else f"extern s32 {name}{arr};"
        return f"extern {typ.replace('?', 'void')} {name}{arr};"
    return line


def declared_identifier(decl):
    """The identifier a simple declaration (one declarator: `extern T x;`, `T x[4];`, `T f(args);`) declares, or
    None for anything else (struct/typedef definitions, several declarators, function-pointer declarators,
    forward declarations of a tag)."""
    s = re.sub(r"/\*.*?\*/", "", decl, flags=re.S).strip()
    head = s[:-1].split("=")[0]                           # an initialiser may hold braces
    if not s.endswith(";") or "{" in head or "}" in head or re.match(r"typedef\b", s) or "(*" in head.replace(" ", ""):
        return None
    depth = 0
    for ch in head:
        depth += (ch in "([") - (ch in ")]")
        if ch == "," and depth == 0:
            return None
    if re.fullmatch(r"\s*(struct|union|enum)\s+\w+\s*", head):
        return None
    if "(" in head:
        m = re.match(r"[^(]*\b(\w+)\s*\(", head)
    else:
        m = re.search(r"(\w+)\s*$", re.sub(r"\[[^\]]*\]", "", head))
    return m.group(1) if m else None


def context_identifiers(ctx_text):
    """The identifiers the context (m2ctx output: only active file-scope declarations) declares."""
    ids = set()
    for g in split_declarations(ctx_text.split("\n")):
        name = declared_identifier(" ".join(g))
        if name:
            ids.add(name)
    return ids


def new_declarations(groups, declared, funcs=frozenset()):
    """m2c's declarations (`split_output`), fixed up (`fix_declaration`, with `funcs`), as lines: a one-declarator
    declaration whose identifier is in `declared` (the context's, `context_identifiers`) or came earlier is left out;
    anything else (a struct definition) is kept whole."""
    seen, out = set(declared), []
    for g in groups:
        g = [fix_declaration(g[0], funcs)] if len(g) == 1 else g
        name = declared_identifier(" ".join(g)) if len(g) == 1 else None
        if name:
            if name in seen:
                continue
            seen.add(name)
        if out and len(g) > 1 and out[-1]:
            out.append("")
        out.extend(g)
        if len(g) > 1:
            out.append("")
    while out and not out[-1]:
        out.pop()
    return out


def gp_symbols(asm_text):
    """The symbols a function's asm reaches through $gp (`%gp_rel(sym)($gp)`)."""
    return set(re.findall(r"%gp_rel\((\w+)", asm_text))


SMALL_DATA_HINT = "/* not $gp in the asm: size over {g} or unsized */"


def mark_absolute_data(decls, gp_syms, g):
    """In a unit with a small-data limit (-G, main), a scalar `extern` is addressed through $gp (our maspsx
    patch, docs/compiler.md), and the linker fails ("small-data section too large") on one that is not near
    $gp. So an `extern` data symbol the asm reaches with %hi/%lo is flagged: it must be declared
    larger than -G or unsized (a struct member or an array element in the original), not as a scalar."""
    if not g:
        return decls
    out = []
    for d in decls:
        m = DATA_EXTERN.match(d)
        out.append(f"{d} {SMALL_DATA_HINT.format(g=g)}" if m and m["name"] not in gp_syms else d)
    return out


def m2c_macros(body):
    """The `M2C_*` macros in m2c's output (m2c_macros.h: no C form; `break`, unaligned accesses...)."""
    return sorted(set(re.findall(r"\bM2C_\w+", "\n".join(body))))


def unknown_types(body):
    """True if m2c left a `?` (unknown type) inside the function, in a cast or a declaration."""
    return any(re.search(r"(\(|^\s*)\?[\s*)]", l) for l in body)


def block_for(decls, body):
    """The lines that replace the INCLUDE_ASM line."""
    return [*decls, *([""] if decls else []), *body]


# --- main ----------------------------------------------------------------------------------------------

def decompile(root, func, unit_name=None, write=False, extra=(), version="us"):
    """m2c's C for `func` (printed form); with `write` the INCLUDE_ASM line is replaced too."""
    root = Path(root)
    try:
        unit = diff.resolve(root, func, unit_name)
    except diff.DiffError as e:
        raise DecompError(str(e)) from e
    source = root / unit["source"]
    text = source.read_bytes().decode(*ENCODING)           # no newline translation: CRLF stays CRLF
    idx, folder = locate(text, func, unit["source"])         # refusals come before any work
    files = asm_inputs(root, folder, func)
    try:
        ctx, _ = m2ctx.build_context(root, source, version)
    except (m2ctx.CtxError, ValueError) as e:
        raise DecompError(str(e)) from e
    with tempfile.TemporaryDirectory() as tmp:
        out = run_m2c(root, func, patched_inputs(files, tmp, symfile.jump_tables(root, link_of(folder))), ctx, extra)
    decls, body = split_output(out)
    funcs = set(symfile.functions(symfile.for_unit(unit["name"].partition("/")[0], version)))
    decls = new_declarations(decls, context_identifiers(ctx.read_text()), funcs)
    try:
        g = m2ctx.unit_compiler(unit["name"], version, unit["source"])["g"]
    except m2ctx.CtxError as e:
        raise DecompError(str(e)) from e
    decls = mark_absolute_data(decls, gp_symbols(files[0].read_text()), g)
    if write and (jt := foreign_jtbls(root, folder, func)):
        print(f"decompile: warning: {func} uses {', '.join(jt)} from a data .s (an overlay keeps its jump tables "
              "in `data`): with the function in C that table's .L labels dangle and the link fails until it is "
              "removed", file=sys.stderr)
    if macros := m2c_macros(body):
        print(f"decompile: warning: m2c emitted {', '.join(macros)}: no C form, replace by hand", file=sys.stderr)
    if unknown_types(body):
        print("decompile: warning: m2c left `?` (unknown type) in the function: give it a type by hand",
              file=sys.stderr)
    block = block_for(decls, body)
    if write:
        source.write_bytes(replace_line(text, idx, block).encode(*ENCODING))
    return "\n".join(block) + "\n", unit


def main(argv=None, root=ROOT):
    ap = argparse.ArgumentParser(description="m2c for one function; --write replaces its INCLUDE_ASM.",
                                 epilog="Any other option goes to m2c.")
    ap.add_argument("func")
    ap.add_argument("--unit", help="unit name from objdiff.json (needed if several units have FUNC)")
    ap.add_argument("--write", action="store_true", help="replace the function's INCLUDE_ASM line with the C")
    args, extra = ap.parse_known_args(argv)
    try:
        code, unit = decompile(root, args.func, args.unit, args.write, extra)
    except DecompError as e:
        print(f"decompile: error: {e}", file=sys.stderr)
        return 2
    print(code, end="")
    if args.write:
        print(f"decompile: {args.func}: wrote {unit['source']}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())

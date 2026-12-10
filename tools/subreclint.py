#!/usr/bin/env python3
"""subreclint.py --range BASE..TIP [--root DIR] [--build-dir DIR] [--selftest]

The sub-record typing lint (m7-retrotool26, retro 2026-12-07 #1). The subrec tasks replace byte-offset views (`/* PS1-layout */` sites) with
typed fields, and their reviews kept sending them back for the same two rules. This lint checks both against the BUILT OBJECT, not a report:

  sign / width   Every typed access the range introduced (an access on an added line of a changed function that BASE's text of that function
                 does not already hold) is mapped to the load/store opcodes at its offset in the function's object code (the TIP ELF). A load must
                 agree with the field's declared type: `lb` -> s8, `lbu` -> u8, `lh` -> s16, `lhu` -> u16, `lw`/`lwl`/`lwr`/`lwc2` -> 32-bit;
                 stores are width-only. An explicit cast of the same width on the access (`(u16)r->f56`) is the access's type.
  cast-sign      A typed access that replaced a raw view at the same offset and width in the same function (`*(s32 *)((u8 *)r + 0x48)` ->
                 `r->f48`; `u8 *w = (u8 *)r + 0x14; w[8] = v` -> `area->key = v`) keeps the view's signedness, for loads AND stores of
                 every width, with no waiver (retrotool28, subrec79 #1): a load of the field elsewhere proves the FIELD's type, not that
                 this site may change its access type; the fix is to keep the access raw and tagged, never a cast to the field's type on
                 the new access. Only a replaced view whose own signedness is undecidable (plain `char`) keeps the old store waiver: a
                 load of the same field elsewhere in the file that shows the declared signedness (subrec33's `frames`). A BASE field
                 retyped to the other signedness is `cast-sign` for a word or a store (`retyped`).
  M33            Every NEW scalar or aggregate field (a member of a record type defined in a changed file that BASE's type of that name, or the
                 same-size type the range removed, lacks at that offset, width and signedness) needs LOADS in at least two DISTINCT functions
                 that name the field: a load at its offset with its width and signedness (any load inside an aggregate), or keep a raw view
                 of it with an explicit cast of that width and signedness (`*(u16 *)((u8 *)r + 0xC0)`, `u16 *p = (u16 *)((u8 *)r + 0xBC); p[2]`).
                 Stores, init clears and repeated reads in one function do not count. Padding (`pad*`, `unk*`, `_*`) is not a field. An
                 aggregate with fewer than two readers whose address is taken (`&r->mat` to a call) is `unproven`, not M33. A reader counts
                 only when its load's base is the access's ABI parameter register ($a0-$a3); a typed reader whose matching load uses another
                 base (a local, a parameter moved to $s0) is an unproven reader: when proven + unproven readers reach two but proven ones
                 alone do not, the field is `unproven`, not M33. Only a `*_SET_*` macro's destination arguments are stores (`SET_DESTS`);
                 its value arguments are reads; a SET macro the table lacks is `unproven`.
  unproven       An access the lint cannot map to an opcode (no load or store at its offset in the function, a base whose type it cannot
                 read, a non-constant index, a pointer member followed by `->`) is a finding, never a pass (retro 2026-12-07 #3).

Accepted forms (everything else is `unproven`; the self-test holds one negative control per form, `ACCEPTED` below):
  `v->a.b[K]` / `((T *)v)->a` with `v` a parameter or local of a record pointer type, K a literal; a view local initialised once from
  `(T *)((u8 *)x + 0xN)` (its accesses may also sit at N + offset from `x`); raw views (BASE side): `*(T *)((u8 *)x + N)`, and a scalar
  pointer local (`u8`/`s8`/`u16`/`s16`/... `*`) initialised from `(T *)((u8 *)x + N)`, `(T *)x + K` (element arithmetic: offset K *
  width) or `(T *)x`, never reassigned (`p++`, `p += 4`, `&p`; a store through it, `*p = v` / `p[I] = v`, is no reassignment), indexed by a literal: `p[I]` is a raw view at offset + I * width; an argument of a `PS1_/STG_ SET_/GET_` field-pair macro
  (the pair's combined width is also accepted at the first field's offset, unsigned); an aggregate member (any load/store inside it).
  An op is "explained" for another access of the same function at the same offset and width (a kept raw view or another field), so a
  load another access needs is not charged to this one.

Reads TIP's and BASE's text from git (any checkout holding both commits; the working tree is not read), and the object code from
`--build-dir` (default `build/us`: `main.elf`, `ovl/<unit>.elf`), which must be built from TIP: the lint refuses (exit 2) when the
checkout's HEAD is not TIP. The BASE object is not read: `make check` proves both builds byte-identical to the original, so BASE's
opcodes at a site are TIP's.
Layouts: extentlint's TypeDB over the PS1 branch of the headers, with field-list regions expanded (also a region made only of other regions,
and through comment lines inside a region) and constant-expression dimensions evaluated; a partial record (StgRec) is trusted when its
computed size is not larger than the asserted one and every `STATIC_ASSERT(STG_OFF(T, m) == N)` agrees. `--explain-type REV PATH TYPE`
prints a type's layout or why it has none.
Output: one line per finding `file:line field +0xOFF opcode rule: detail`, then `subreclint: N finding(s)`. Exit 0 clean, 1 findings,
2 tool error (usage, git, a missing ELF or symbol). Stdlib only; reuses extentlint's TypeDB/decl reader and tablecheck's ELF reader.
"""
import argparse
import difflib
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import extentlint  # noqa: E402
import fieldmacros  # noqa: E402

# --- scalar types -----------------------------------------------------------------------------------------------
SCALAR = {"u8": (1, False), "s8": (1, True), "char": (1, True), "uint8": (1, False), "sint8": (1, True),
          "u16": (2, False), "s16": (2, True), "short": (2, True), "uint16": (2, False), "sint16": (2, True),
          "u32": (4, False), "s32": (4, True), "int": (4, True), "long": (4, True), "uint32": (4, False), "sint32": (4, True),
          "ptr": (4, None)}
SIGNED_NAME = {(1, True): "s8", (1, False): "u8", (2, True): "s16", (2, False): "u16", (4, True): "s32", (4, False): "u32", (4, None): "ptr"}

# --- MIPS loads and stores ----------------------------------------------------------------------------------------
LOADS = {0x20: ("lb", 1, True), 0x21: ("lh", 2, True), 0x22: ("lwl", 4, None), 0x23: ("lw", 4, None), 0x24: ("lbu", 1, False),
         0x25: ("lhu", 2, False), 0x26: ("lwr", 4, None), 0x32: ("lwc2", 4, None)}
STORES = {0x28: ("sb", 1), 0x29: ("sh", 2), 0x2A: ("swl", 4), 0x2B: ("sw", 4), 0x2E: ("swr", 4), 0x3A: ("swc2", 4)}
SP, GP = 29, 28

ACCEPTED = [  # (form, the self-test case that proves it passes, the negative control that proves a wrong one fails)
    ("signed halfword field read by lh", "accept_lh", "neg_lhu_s16"),
    ("unsigned halfword field read by lhu", "accept_lhu", "neg_lh_u16"),
    ("byte field read by lb/lbu", "accept_lbu", "neg_lb_u8"),
    ("word field read by lw, same signedness as the replaced view", "accept_lw", "neg_cast_sign"),
    ("store width only", "accept_store", "neg_store_width"),
    ("explicit same-width cast on the access", "accept_cast", "neg_cast_other_width"),
    ("view local from (T *)((u8 *)x + 0xN)", "accept_view", "neg_view_none"),
    ("field-pair macro argument", "accept_macro", "neg_macro_width"),
    ("scalar view local by element arithmetic `u8 *w = (u8 *)r + K;` (w[N] = a raw view, strict sign)", "accept_view_elem",
     "neg_view_elem_sign"),
    ("scalar view local by a plain cast `u16 *p = (u16 *)r;` (p[N] = a raw view at N * 2, strict sign)", "accept_view_cast0",
     "neg_view_cast0_sign"),
    ("a reassigned (walking) scalar pointer is no view", "accept_view_walking", "neg_view_elem_sign"),
    ("a store THROUGH a view local (`*w = 0;`) leaves it a fixed view (retrotool28fix1)", "accept_view_deref", "neg_view_deref_sign"),
    ("a store over a view of stated signedness: no waiver by a proving load", "accept_view_elem", "neg_store_proven_strict"),
    ("a store over a plain-char view (undecidable): waived by a proving load", "accept_char_view_waived", "neg_char_view_unproven"),
    ("aggregate member", "accept_aggregate", "neg_aggregate_none"),
    ("new field with two distinct reading functions", "accept_m33", "neg_m33_store"),
]


class ToolError(Exception):
    pass


class Op:
    __slots__ = ("addr", "name", "width", "signed", "load", "base", "off")

    def __init__(self, addr, name, width, signed, load, base, off):
        self.addr, self.name, self.width, self.signed, self.load, self.base, self.off = addr, name, width, signed, load, base, off


def decode_ops(code, addr):
    """The record loads and stores of a function's code (not $sp/$gp based); `lwl` normalised to the word's first byte."""
    out = []
    for i in range(0, len(code) - 3, 4):
        w = struct.unpack_from("<I", code, i)[0]
        opc, rs = w >> 26, (w >> 21) & 31
        imm = w & 0xFFFF
        imm = imm - 0x10000 if imm & 0x8000 else imm
        if rs in (SP, GP):
            continue
        if opc in LOADS:
            nm, wd, sg = LOADS[opc]
            out.append(Op(addr + i, nm, wd, sg, True, rs, imm - 3 if nm == "lwl" else imm))
        elif opc in STORES:
            nm, wd = STORES[opc]
            out.append(Op(addr + i, nm, wd, None, False, rs, imm - 3 if nm == "swl" else imm))
    return out


class Objects:
    """Function name -> its ops, per ELF (tablecheck's reader)."""

    def __init__(self, build_dir):
        self.build_dir, self.cache = build_dir, {}

    def elf_path(self, path):
        parts = path.split("/")
        if parts[:2] == ["src", "main"]:
            return os.path.join(self.build_dir, "main.elf")
        if parts[:2] == ["src", "ovl"] and len(parts) > 3:
            return os.path.join(self.build_dir, "ovl", parts[2] + ".elf")
        return None

    def funcs(self, path):
        elf = self.elf_path(path)
        if elf is None:
            return None
        if elf not in self.cache:
            if not os.path.isfile(elf):
                raise ToolError(f"{elf}: missing (build TIP first)")
            import tablecheck
            e = tablecheck.Elf(elf)
            syms = sorted((v, s, n) for n, v, s, t, b, sh in e.symbols if t == tablecheck.STT_FUNC and v)
            table = {}
            for k, (v, s, n) in enumerate(syms):
                sec = next((x for x in e.sections if x[4] is not None and x[1] <= v < x[1] + x[2] and x[3] & 4), None)
                if sec is None:
                    continue
                end = v + s if s else (syms[k + 1][0] if k + 1 < len(syms) else sec[1] + sec[2])
                end = min(end, sec[1] + sec[2])
                table[n] = decode_ops(sec[4][v - sec[1]: end - sec[1]], v)
            self.cache[elf] = table
        return self.cache[elf]


# --- git ------------------------------------------------------------------------------------------------------------
class Git:
    def __init__(self, root):
        self.root = root

    def run(self, *args, ok=False):
        r = subprocess.run(["git", "-C", self.root, *args], capture_output=True, text=True, errors="replace")
        if r.returncode and not ok:
            raise ToolError(f"git {' '.join(args)}: {r.stderr.strip()}")
        return r.stdout if r.returncode == 0 else None

    def show(self, rev, path):
        return self.run("show", f"{rev}:{path}", ok=True)

    def ls(self, rev, *paths):
        return [p for p in self.run("ls-tree", "-r", "--name-only", rev, "--", *paths).split("\n") if p]


# --- C text ---------------------------------------------------------------------------------------------------------
def strip(text):
    return extentlint.strip_comments(text)


def ps1_branch(text):
    """`text` with the VERSION_PC side of each `#if(n)def VERSION_PC` / `#if defined(VERSION_PC) ...` block blanked (newlines kept): the PS1 layout."""
    out, stack = [], []                                   # stack: (mentions VERSION_PC, keep the current branch)
    for ln in text.split("\n"):
        d = re.match(r"\s*#\s*(ifn?def|if|elif|else|endif)\b(.*)", ln)
        if d:
            kw, rest = d.group(1), d.group(2)
            if kw in ("ifdef", "ifndef", "if"):
                pc = "VERSION_PC" in rest
                keep = not pc or kw == "ifndef" or (kw == "if" and re.match(r"\s*!\s*defined", rest) is not None)
                stack.append((pc, keep))
            elif kw in ("else", "elif") and stack and stack[-1][0]:
                stack[-1] = (True, not stack[-1][1])
            elif kw == "endif" and stack:
                stack.pop()
            out.append("")
            continue
        out.append(ln if all(k for _, k in stack) else "")
    return "\n".join(out)


def expand_fields(text):
    """Comments gone, the PS1 branch kept, and every field-list macro use replaced by its body (`fieldmacros`' rule, plus a region made only of
    other regions, `#define STG_REC_HEAD_TAIL STG_REC_010 ...`, which `fieldmacros.expand` leaves alone), array dimensions that are a constant
    expression (`[0x40 - 0x2C]`) evaluated."""
    # comments blanked, but a `\` that ends a line inside a comment stays: a multi-line macro body continues through its comment lines
    s = re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: re.sub(r"\\\n|[^\n]", lambda c: c.group(0) if c.group(0) == "\\\n" else " ", m.group(0)),
               text, flags=re.S)
    s = ps1_branch(s)
    defs = {m.group(1): m.group(2).replace("\\\n", "\n") for m in fieldmacros.DEF.finditer(s)}
    fields = {k for k, b in defs.items() if ";" in b}
    grew = True
    while grew:
        grew = False
        for k, b in defs.items():
            if k not in fields and b.split() and all(t in fields for t in b.split()):
                fields.add(k)
                grew = True
    if fields:
        s = fieldmacros.DEF.sub(lambda m: "\n" * m.group(0).count("\n") if m.group(1) in fields else m.group(0), s)
        use = re.compile(r"^[ \t]*(%s)[ \t]*$" % "|".join(map(re.escape, sorted(fields, key=len, reverse=True))), re.M)
        for _ in range(12):
            new = use.sub(lambda m: defs[m.group(1)], s)
            if new == s:
                break
            s = new

    def dim(m):
        e = m.group(1)
        if not re.search(r"[-+*/]", e):
            return m.group(0)
        try:
            return "[%d]" % eval(re.sub(r"(?<![/])/(?!/)", "//", re.sub(r"[uUlL]+\b", "", e)), {"__builtins__": {}}, {})
        except Exception:
            return m.group(0)
    return re.sub(r"\[([0-9a-fA-FxX\s+\-*/()uUlL]+)\]", dim, s)


OFF_ASSERT = re.compile(r"\bSTATIC_ASSERT\s*\(\s*(?:STG_OFF|offsetof|__builtin_offsetof)\s*\(\s*(\w+)\s*,\s*([\w.]+)\s*\)\s*==\s*("
                        r"0[xX][0-9A-Fa-f]+|\d+)")


def typedb(header_texts, file_text):
    """extentlint's TypeDB over the PS1 layout. A type whose computed size disagrees with its asserted size (`bad`) is trusted again when the
    computed size is not larger and every `STATIC_ASSERT(STG_OFF(T, m) == N)` of it agrees (a partial record such as StgRec lays out its known
    prefix); `checked` counts those offset asserts. The object check still has to find an opcode at every offset it uses."""
    db = extentlint.TypeDB()
    texts = [expand_fields(t) for t in header_texts] + [expand_fields(file_text)]
    for _ in range(2):                                   # a second pass lays out the types that use a later header's type
        for t in texts[:-1]:
            db.add_text(t)
    db.add_text(texts[-1])
    asserts = {}
    for t in texts:
        for m in OFF_ASSERT.finditer(t):
            asserts.setdefault(m.group(1), []).append((m.group(2), int(m.group(3), 0)))
    for name, rec in db.t.items():
        if not rec.get("bad"):
            continue
        computed = next((c for n, c, a in reversed(db.mismatch) if n == name), None)
        if computed is None or computed > rec["size"]:
            continue
        disagree = []
        for member, off in asserts.get(name, []):
            if "." in member:
                continue                                 # a nested path: not checked here
            mem = rec["members"].get(member)
            if mem is None or mem[2] != off:
                disagree.append(f"{member} asserted {off:#x}, computed {'none' if mem is None else hex(mem[2])}")
        rec["disagree"] = disagree
        if not disagree:
            rec["bad"] = False
            rec["checked"] = len(asserts.get(name, []))
    return db


def type_blocks(text):
    """{type name: (first line, body text)} of the `typedef struct/union {...} Name;` blocks of a file (line numbers 1-based)."""
    out = {}
    s = expand_fields(text)
    for m in re.finditer(r"\btypedef\s+(struct|union)(?:\s+\w+)?\s*\{", s):
        close = extentlint._bclose(s, m.end() - 1)
        if close < 0:
            continue
        nm = re.match(r"\s*(\w+)\s*;", s[close + 1:])
        if nm:
            out[nm.group(1)] = (s.count("\n", 0, m.start()) + 1, s[m.end():close], s.count("\n", 0, m.end()))
    return out


def member_line(text, tname, member):
    blk = type_blocks(text).get(tname)
    if not blk:
        return 0
    first, body, body_start = blk
    m = re.search(r"\b" + re.escape(member) + r"\b", body)
    return body_start + 1 + body.count("\n", 0, m.start()) if m else first


NUM = r"(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*"
MACRO = re.compile(r"\b(?:PS1|STG)_(SET|GET)_(\w+)\s*\(")
# The destination arguments (0-based) of each `PS1_SET_*`/`STG_SET_*` macro (include/ps1ops.h, include/ovl/stgrec.h,
# include/psyq/libgpu.h): only those are stores; every other argument is a value, read. A SET macro missing here is `unproven`.
SET_DESTS = {
    "HALF_PAIR": (0, 1), "BYTE_PAIR": (0, 1), "BYTE_PAIR_HALF": (0, 1), "HALF_PAIR_WORD": (0, 1),
    "BYTE_QUAD": (0, 1, 2, 3), "BYTE_QUAD_WORD": (0, 1, 2, 3),
    "BYTE_BYTE_HALF": (0, 1, 2), "BYTE_BYTE_HALF_WORD": (0, 1, 2), "HALF_BYTE_BYTE": (0, 1, 2), "HALF_BYTE_BYTE_WORD": (0, 1, 2),
    "CAMERA_PROBE": (0, 1, 2), "HALF_VIA": (2,), "SCALEZ_COLOUR": (0,), "WORD_SCALAR": (0,), "WORD_HALF": (0,), "WORD_BYTE": (0,),
    "TAG_WORD": (0,), "MATRIX_PAD_WORD": (0,), "MATRIX_ROT_WORDS": (0,), "BYTES_HALF": (0,), "BYTES_MATRIX": (0,), "SCRATCH_WORD": (),
}


def macro_args(line, open_):
    """[(start, end)] of the top-level arguments of the call whose `(` is at `open_` (nested parentheses skipped with
    extentlint.match_close); an unclosed call's last span runs to the line end (a later line of the call is outside every span)."""
    close = extentlint.match_close(line, open_)
    end = close if close >= 0 else len(line)
    spans, start, i = [], open_ + 1, open_ + 1
    while i < end:
        c = line[i]
        if c == "(":
            j = extentlint.match_close(line, i)
            if j < 0 or j > end:
                break
            i = j + 1
            continue
        if c == ",":
            spans.append((start, i))
            start = i + 1
        i += 1
    spans.append((start, end))
    return spans


CAST_BASE = re.compile(r"\(\s*\(\s*(\w+)\s*\*\s*\)\s*([A-Za-z_]\w*)\s*\)")
CHAIN = r"((?:\s*(?:->|\.)\s*[A-Za-z_]\w*(?:\s*\[[^\[\]]*\])*)+)"
TYPED = re.compile(r"(?:" + CAST_BASE.pattern + r"|(?<![\w.>])([A-Za-z_]\w*))" + CHAIN)
STEP = re.compile(r"\s*(->|\.)\s*([A-Za-z_]\w*)((?:\s*\[[^\[\]]*\])*)")
RAW = [  # (pattern, groups: type, var, offset) of the byte-offset views
    re.compile(r"\*\s*\(\s*(\w+)\s*\*\s*\)\s*\(\s*\(\s*[us]8\s*\*\s*\)\s*([A-Za-z_]\w*)\s*\+\s*(" + NUM + r")\s*\)"),
    re.compile(r"\*\s*\(\s*(\w+)\s*\*\s*\)\s*\(\s*([A-Za-z_]\w*)\s*\+\s*(" + NUM + r")\s*\)"),
    re.compile(r"\*\s*\(\s*(\w+)\s*\*\s*\)\s*&\s*\(\s*\(\s*[us]8\s*\*\s*\)\s*([A-Za-z_]\w*)\s*\)\s*\[\s*(" + NUM + r")\s*\]"),
]
RAW_INDEX = re.compile(r"(?<![\w.>\]])(?:\(\s*\(\s*([us]8)\s*\*\s*\)\s*([A-Za-z_]\w*)\s*\)|([A-Za-z_]\w*))\s*\[\s*(" + NUM + r")\s*\]")
VIEW_INIT = re.compile(r"^\(\s*(\w+)\s*\*\s*\)\s*\(\s*\(\s*[us]8\s*\*\s*\)\s*([A-Za-z_]\w*)\s*\+\s*(" + NUM + r")\s*\)$")
# A scalar pointer local cut from a record by element arithmetic (`u8 *w = (u8 *)rec + 0x14;`, `u16 *p = (u16 *)rec + 2;`) or by a plain
# cast (`s8 *b = (s8 *)rec;`): its literal-indexed elements are raw views of that width and signedness (retrotool28, subrec79 #1).
SCALAR_VIEW_INIT = re.compile(r"^\(\s*(\w+)\s*\*\s*\)\s*([A-Za-z_]\w*)\s*(?:\+\s*(" + NUM + r"))?$")


DEREF_KEYWORDS = {"return", "else", "case", "do", "sizeof", "goto"}
DECL_LIST = re.compile(r"\s*(?:(?:const|volatile|static|register|unsigned|signed|struct|union|enum)\s+)*(?!return\b|else\b|case\b|do\b|goto\b)"
                       r"[A-Za-z_]\w*[\s*]+[A-Za-z_]\w*")    # `u8 *a` / `struct S *a`: the statement opens a declaration


def deref_operand(body, at):
    """The name at `at` is the operand of a unary `*` (`*w = 0;`, `*w += 1;`, `**w = 0;`, `return *w = 0;`): a write THROUGH the
    pointer, not to it. A declarator's `*` (`u8 *w = ...`, `u8 **w = ...`) follows a type word instead."""
    i = at - 1
    while i >= 0 and body[i].isspace():
        i -= 1
    if i < 0 or body[i] != "*":
        return False
    while i >= 0 and (body[i] == "*" or body[i].isspace()):
        i -= 1
    if i >= 0 and body[i] == ",":                                 # `u8 *a, *w = ...;` is a declarator; `x = 1, *w = 0;` a deref
        start = max(body.rfind(c, 0, i) for c in ";{}") + 1
        return not DECL_LIST.match(body[start:i])
    if i < 0 or not (body[i].isalnum() or body[i] == "_"):
        return True                                               # after `;`, `{`, `(`, `=`, ...: a unary `*`
    j = i
    while j >= 0 and (body[j].isalnum() or body[j] == "_"):
        j -= 1
    return body[j + 1:i + 1] in DEREF_KEYWORDS


def reassigned(text, v):
    """`v` itself is written after its declaration (`v = ...`, `v += N`, `v++`, `--v`) or its address is taken. A write THROUGH it
    (`*v = ...`, `*v += 1`, `v[i] = ...`, `*(v + i) = ...`, `v->f = ...`) leaves the pointer fixed (retrotool28fix1)."""
    body = strip(text)
    pat = (r"(?<![\w.>])(" + re.escape(v) + r")\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)|(?:\+\+|--)\s*" + re.escape(v) + r"\b|(?<![\w.>])"
           + re.escape(v) + r"\s*(?:\+\+|--)|&\s*" + re.escape(v) + r"\b(?!\s*\[)")
    writes = [m for m in re.finditer(pat, body) if not (m.group(1) and deref_operand(body, m.start(1)))]
    return len(writes) > 1


def raw_sign(ty):
    """The signedness a raw view's cast type states: plain `char` leaves it to the ABI, so the view's is undecidable (None)."""
    return None if ty == "char" else SCALAR[ty][1]


def view_init(init):
    """(cast type, record variable, byte offset) of a view local's initialiser, else None."""
    init = re.sub(r"\s+", " ", init.strip())
    m = VIEW_INIT.match(init)
    if m:
        return m.group(1), m.group(2), num(m.group(3))
    m = SCALAR_VIEW_INIT.match(init)
    if m and m.group(1) in SCALAR and m.group(1) != "ptr":
        return m.group(1), m.group(2), num(m.group(3) or "0") * SCALAR[m.group(1)][0]
    return None


def num(s):
    return int(re.sub(r"[uUlL]+$", "", s), 0)


class Access:
    __slots__ = ("key", "path", "tname", "member", "off", "width", "signed", "aggregate", "size", "cast", "macro", "view", "line", "why",
                 "raw", "owner", "store", "base", "offs", "rmw", "register")

    def __init__(self, **kw):
        for k in self.__slots__:
            setattr(self, k, kw.get(k))


class Func:
    """One function's text with its declarations, for resolving accesses."""

    def __init__(self, name, text, first_line, db, globals_text=""):
        self.name, self.text, self.first, self.db = name, text, first_line, db
        self.types = global_types(globals_text)
        local_types, inits = extentlint.decl_info(text)
        self.types.update(local_types)
        # Only a direct ABI parameter has a register identity we can establish
        # without data-flow analysis. Other bases make an unproven reader in M33 (typed) or none (raw).
        signature = text[:text.find("{")]
        params = signature[signature.find("(") + 1:signature.rfind(")")].split(",")
        self.registers = {}
        for i, param in enumerate(params[:4]):
            m = re.search(r"\b(\w+)\s*(?:\[[^]]*\])?\s*$", param)
            if m:
                self.registers[m.group(1)] = 4 + i
        self.views, self.scalar_views = {}, {}
        for v, init in inits.items():
            m = view_init(init)
            if m and m[0] == self.types.get(v):
                if m[0] in SCALAR and m[0] != "ptr":
                    if reassigned(text, v):
                        continue                                  # a walking pointer (`p++`, `p += 4`): its p[K] is no fixed view
                    self.scalar_views[v] = (m[0], m[2])      # `u16 *p = (u16 *)((u8 *)rec + 0xBC);`, `u8 *w = (u8 *)rec + 0x14;`: p[K] is a raw view
                else:
                    self.views[v] = m[2]
        self.lines = strip(text).split("\n")

    def raw_base(self, v):
        """The record a view local was cut from (`s = (T *)((u8 *)x + N)` -> x), else the variable itself."""
        m = view_init(extentlint.decl_info(self.text)[1].get(v, ""))
        return m[1] if m else v

    def chain(self, tname, chain_text, first_is_ptr):
        """(member type, count, offset, size, member name, path, owner type) of a member chain from record type `tname`, or a reason string."""
        off, ty, cnt, size, path, last, owner = 0, tname, None, None, tname, None, tname
        steps = list(STEP.finditer(chain_text))
        for k, st in enumerate(steps):
            op, name, idx = st.group(1), st.group(2), st.group(3)
            if k == 0 and (op == "->") != first_is_ptr:
                return "not a record pointer access"
            if k > 0 and op == "->":
                return f"pointer member followed by -> ({path})"
            rec = self.db.t.get(ty)
            if rec is None or rec.get("bad"):
                return f"type {ty} has no layout"
            mem = rec["members"].get(name)
            if mem is None:
                return f"{ty} has no member {name}"
            owner = ty
            ty, cnt, moff, size = mem
            off += moff
            path += "." + name
            last = name
            idxs = re.findall(r"\[([^\[\]]*)\]", idx)
            for i in idxs:
                i = i.strip()
                if not re.fullmatch(NUM, i):
                    return f"non-constant index [{i}]"
                if not cnt:
                    return f"index on a non-array member {name}"
                esz = size // cnt
                off += num(i) * esz
                size, cnt = esz, None
                path += f"[{i}]"
        return ty, cnt, off, size, last, path, owner

    def accesses(self, line_no, line, with_raw=True):
        """The typed (and raw) accesses of one stripped line."""
        out = []
        macro_spans = []                                         # (start, end, role spans): role "get" (a GET argument), "dest"
        for m in MACRO.finditer(line):                           # (a SET destination), "value" (a SET value, read) or a reason
            args = macro_args(line, m.end() - 1)
            roles = []
            if m.group(1) == "GET":
                roles = [(a, b, "get") for a, b in args]
            elif m.group(2) not in SET_DESTS:
                roles = [(a, b, f"argument roles of the SET macro {m.group(0)[:-1].strip()} unknown") for a, b in args]
            else:
                dests = SET_DESTS[m.group(2)]
                roles = [(a, b, "dest" if k in dests else "value") for k, (a, b) in enumerate(args)]
            macro_spans.append((m.end(), args[-1][1], roles))
        for m in TYPED.finditer(line):
            ctype, cvar, var, chain = m.group(1), m.group(2), m.group(3), m.group(4)
            start = m.start()
            before = line[:start].rstrip()
            if before.endswith("&") and not before.endswith("&&"):
                continue                                         # an address, not an access
            if var and (var in extentlint.KEYWORDS or var in SCALAR):
                continue
            tname = ctype or self.types.get(var)
            base = cvar or var
            cm = re.search(r"\(\s*(\w+)\s*\)\s*$", before)
            cast = cm.group(1) if cm and cm.group(1) in SCALAR else None
            role = None                                          # the innermost macro argument holding the access decides
            for a, b, roles in macro_spans:
                for ra, rb, r in roles:
                    if ra <= start < rb:
                        role = r
            in_macro = role in ("get", "dest")
            macro_why = role if role not in (None, "get", "dest", "value") else None
            if not ctype and tname in SCALAR:
                continue
            r = self.chain(tname, chain, True)
            if macro_why and not isinstance(r, str):
                r = macro_why
            if isinstance(r, str):
                if r == "not a record pointer access":
                    continue                                     # `local.member`: a stack aggregate, not a record view
                out.append(Access(key=f"{tname}:{chain.replace(' ', '')}", path=f"{base}{chain.strip()}", why=r, line=line_no, cast=cast,
                                  macro=in_macro))
                continue
            ty, cnt, off, size, member, path, owner = r
            if cnt or ty not in SCALAR:
                agg, w, sg = True, size, None
            else:
                agg, (w, sg) = False, SCALAR[ty]
            view = self.views.get(base) if not ctype else None
            after, pre = line[m.end():], before
            rmw = bool(re.match(r"\s*(?:\+\+|--|(?:<<|>>|[+*/%&|^\-])=)", after)
                       or re.search(r"(?:\+\+|--)\s*$", pre))
            store = re.match(r"\s*=(?!=)", after) is not None and not re.search(r"(\+\+|--)\s*$", pre)
            if in_macro:
                store = role == "dest"                           # a SET macro's destination argument; a GET argument is a read
            vbase = base if view is None else f"{self.raw_base(base)}"
            voff = off if view is None else view + off
            out.append(Access(key=f"{vbase}:{voff:#x}:{w}:{sg}:{cast}:{'rw' if rmw else 's' if store else 'l'}", store=store, base=base, path=path, tname=tname, member=member, off=off, width=w, signed=sg,
                              aggregate=agg, size=size, cast=cast, macro=in_macro, view=view, line=line_no, raw=False, owner=owner,
                              rmw=rmw, register=self.registers.get(base)))
        if with_raw:
            for pat in RAW:
                for m in pat.finditer(line):
                    if m.group(1) in SCALAR:
                        w, sg = SCALAR[m.group(1)][0], raw_sign(m.group(1))
                        store = re.match(r"\s*=(?!=)", line[m.end():]) is not None
                        out.append(Access(key=f"raw:{m.group(1)}:{m.group(2)}+{num(m.group(3)):#x}", path=m.group(0), off=num(m.group(3)),
                                          width=w, signed=sg, line=line_no, raw=True, aggregate=False, store=store,
                                          base=m.group(2), owner=self.types.get(m.group(2)), register=self.registers.get(m.group(2))))
            for v, (ty, base_off) in self.scalar_views.items():
                for m in re.finditer(r"(?<![\w.>])" + re.escape(v) + r"\s*\[\s*(" + NUM + r")\s*\]", line):
                    w, sg = SCALAR[ty][0], raw_sign(ty)
                    k = num(m.group(1)) * w
                    store = re.match(r"\s*=(?!=)", line[m.end():]) is not None
                    out.append(Access(key=f"raw:{ty}:{v}[{k:#x}]", path=m.group(0), off=base_off + k, offs=(k, base_off + k), width=w, signed=sg,
                                      line=line_no, raw=True, aggregate=False, store=store, base=self.raw_base(v),
                                      owner=self.types.get(self.raw_base(v)), register=self.registers.get(self.raw_base(v))))
            for m in RAW_INDEX.finditer(line):
                if m.group(3) in self.scalar_views:
                    continue
                ty = m.group(1) or self.types.get(m.group(3))
                if ty in ("u8", "s8"):
                    w, sg = SCALAR[ty]
                    out.append(Access(key=f"raw:{ty}:{m.group(2) or m.group(3)}[{num(m.group(4)):#x}]", path=m.group(0), off=num(m.group(4)),
                                      width=w, signed=sg, line=line_no, raw=True, aggregate=False, why="byte index"))
        return out

    def all_accesses(self):
        out = []
        for i, ln in enumerate(self.lines):
            out += self.accesses(self.first + i, ln)
        return out


def functions(text, db):
    import tablecheck
    lines = text.split("\n")
    out = {}
    spans = list(tablecheck._function_spans(lines))
    global_lines = list(lines)
    for _, i, k in spans:
        global_lines[i:k + 1] = [""] * (k + 1 - i)
    globals_text = "\n".join(global_lines)
    for name, i, k in spans:
        out.setdefault(name, Func(name, "\n".join(lines[i:k + 1]) + "\n", i + 1, db, globals_text))
    return out


# --- the checks -----------------------------------------------------------------------------------------------------
def global_types(text):
    """Read top-level declarations, excluding record members and function bodies."""
    text = re.sub(r"^\s*#.*$", "", strip(ps1_branch(text)), flags=re.M)
    depth, chunk, types = 0, "", {}
    for char in text:
        if char == "{":
            depth += 1
            chunk = ""
        elif char == "}":
            depth -= 1
            chunk = ""
        elif depth == 0:
            if char == ";":
                declaration = extentlint.read_decl(chunk.strip())
                if declaration:
                    ty, variables = declaration
                    types.update((name, ty) for name, stars, _, _ in variables if stars)
                chunk = ""
            else:
                chunk += char
    return types


def functions_with_headers(text, db, headers):
    """Resolve file-scope and shared-header declarations before local shadowing."""
    fs = functions(text, db)
    declarations = "\n".join(headers.values())
    header_types = global_types(declarations)
    for f in fs.values():
        f.types = {**header_types, **f.types}
    return fs


def candidates(a):
    if a.offs:
        return set(a.offs)
    offs = {a.off}
    if a.view is not None:
        offs.add(a.view + a.off)
    return offs


def explains(acc, op):
    """Another access `acc` of the function accounts for `op` (same offset already checked by the caller)."""
    if acc.aggregate or acc.width is None:
        return False
    w, sg = acc.width, acc.signed
    if acc.cast in SCALAR and SCALAR[acc.cast][0] == w:
        sg = SCALAR[acc.cast][1]
    if op.width != w:
        return False
    return not op.load or op.signed is None or sg is None or op.signed == sg


def check_access(a, ops, others):
    """None when the opcodes at the access's offset prove it, else (opcode, rule, detail)."""
    if a.why:
        return ("-", "unproven", a.why)
    offs = candidates(a)
    if a.aggregate:
        hit = [o for o in ops if any(c <= o.off < c + (a.size or 0) for c in offs)]
        return None if hit else ("-", "unproven", f"no load or store inside the {a.size:#x}-byte member")
    at = [o for o in ops if o.off in offs]
    if a.macro:                                                    # a pair macro's combined access may start at an earlier field
        at += [o for o in ops if o not in at and any(o.off < c and c + (a.width or 1) <= o.off + o.width for c in offs)]
    if not at:
        return ("-", "unproven", "no load or store at this offset in the function's object code")
    w, sg = a.width, a.signed
    if a.cast in SCALAR and SCALAR[a.cast][0] == w:
        sg = SCALAR[a.cast][1]
    if a.macro:
        same = [o for o in at if o.width >= w]                     # the field's own access or the pair's combined one (width only)
    else:
        same = [o for o in at if o.width == w]
    if not same:
        return (",".join(sorted({o.name for o in at})), "width", f"declared {SIGNED_NAME.get((w, sg), w)}, no {w}-byte access at the offset")
    required = (True, False) if a.rmw else (not a.store,)
    for load in required:
        if not any(o.load == load for o in same):
            return (",".join(sorted({o.name for o in same})), "unproven",
                    "no matching " + ("load" if load else "store") + " for the source access")
    for o in same:
        if a.store or not o.load or o.signed is None or sg is None:
            continue
        if o.width != w or o.off not in offs:
            continue                                               # a macro's combined access: width only
        if o.signed != sg and not any(explains(x, o) for x in others):
            return (o.name, "sign", f"declared {SIGNED_NAME.get((w, sg))}, the object loads it with {o.name}")
    return None


def replaced_view_sign(x, base_raw, proven):
    """(opcode, detail) of a `cast-sign` finding for the typed access `x` over the BASE raw views `base_raw` of its function, else None.
    `proven()` says whether a load of x's field elsewhere in the file shows its declared signedness."""
    paired = [y for y in base_raw if y.off in candidates(x) and y.width == x.width and not y.why]
    decided = [y for y in paired if y.signed is not None]
    name = SIGNED_NAME[(x.width, x.signed)]
    if decided and not any(y.signed == x.signed for y in decided):
        # strict (retrotool28, subrec79 #1): the replaced view states a signedness and the field declares the other one; for loads and
        # stores alike, no waiver (a load of the field elsewhere proves the FIELD's type, not that this site may change its access)
        op = "lw" if x.width == 4 else ("sb" if x.width == 1 else "sh") if x.store else "-"
        return (op, f"declared {name}, replaced {decided[0].path} (BASE {SIGNED_NAME[(decided[0].width, decided[0].signed)]}): keep the "
                    f"access raw and /* PS1-layout */-tagged (a cast to the field's type on the new access is no fix)")
    if paired and not decided and x.store and x.width < 4 and not proven():
        # the replaced view's own signedness is undecidable (plain `char`): a pure store needs a load of the same field elsewhere in
        # the file that shows the declared signedness (the subrec33 waiver, kept for this case only)
        return ("sb" if x.width == 1 else "sh", f"declared {name}, replaced {paired[0].path} (signedness undecidable) and no load of "
                                                 f"the field elsewhere in the file shows {name}")
    return None


def removed_added(base_text, tip_text):
    a, b = base_text.split("\n"), tip_text.split("\n")
    rem, add = set(), set()
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag in ("replace", "delete"):
            rem.update(range(i1, i2))
        if tag in ("replace", "insert"):
            add.update(range(j1, j2))
    return rem, add


def range_findings(git, base, tip, objects, out):
    changed = [p for p in git.run("diff", "--name-only", base, tip, "--").split("\n") if p]
    headers = {}
    for rev in (base, tip):
        hs = git.ls(rev, "include")
        headers[rev] = {p: git.show(rev, p) or "" for p in hs if p.endswith(".h")}
    cfiles = [p for p in changed if p.startswith("src/") and p.endswith(".c") and not p.startswith("src/pc/")]
    hdrs = [p for p in changed if p.startswith("include/") and p.endswith(".h")]
    if hdrs:
        cfiles = [p for p in git.ls(tip, "src") if p.endswith(".c") and not p.startswith("src/pc/")]
    findings = []

    def emit(path, line, field, off, opcode, rule, detail):
        findings.append(f"{path}:{line} {field} {('+%#x' % off) if off is not None else '+?'} {opcode} {rule}: {detail}")

    dbs = {}
    proven = {}

    def proven_sign(path, x):
        """A typed load of x's field (same owner and member) somewhere in the file whose opcode shows x's declared signedness."""
        key = (path, x.owner, x.member)
        if key not in proven:
            proven[key] = False
            fobj = objects.funcs(path) or {}
            for name, f in tip_funcs.get(path, {}).items():
                for y in f.all_accesses():
                    if y.raw or y.why or y.store or y.owner != x.owner or y.member != x.member or name not in fobj:
                        continue
                    if any(o.load and o.off in candidates(y) and o.width == x.width and o.signed == x.signed for o in fobj[name]):
                        proven[key] = True
            proven[key] = proven[key]
        return proven[key]
    tip_funcs = {}

    def db_for(rev, path, text):
        k = (rev, path)
        if k not in dbs:
            dbs[k] = typedb(list(headers[rev].values()), text or "")
        return dbs[k]

    # 1. sites: every typed access a changed function gained
    for path in cfiles:
        tip_text = git.show(tip, path)
        base_text = git.show(base, path) or ""
        if tip_text is None:
            continue
        tdb, bdb = db_for(tip, path, tip_text), db_for(base, path, base_text)
        tf = functions_with_headers(tip_text, tdb, headers[tip])
        bf = functions_with_headers(base_text, bdb, headers[base])
        tip_funcs[path] = tf
        fobj = objects.funcs(path)
        for name, f in tf.items():
            b = bf.get(name)
            rem, add = removed_added(strip(b.text) if b else "", strip(f.text))
            base_keys = {}
            if b:
                for x in b.all_accesses():
                    base_keys[x.key] = base_keys.get(x.key, 0) + 1
            base_raw = [x for i, ln in enumerate(b.lines) if i in rem for x in b.accesses(i, ln) if x.raw] if b else []
            tip_all = f.all_accesses()
            base_all = b.all_accesses() if b else []
            def prior_access(x):
                return next((y for y in base_all if not y.raw and not y.why and not x.why
                             and y.base == x.base and y.path == x.path), None)
            def retyped(x):
                y = prior_access(x)
                return y is not None and (y.off, y.width, y.signed, y.size) != (x.off, x.width, x.signed, x.size)
            seen = {}
            new = []
            for x in tip_all:
                seen[x.key] = seen.get(x.key, 0) + 1
                if x.raw:
                    continue
                if not retyped(x) and ((x.line - f.first) not in add or seen[x.key] <= base_keys.get(x.key, 0)):
                    continue
                new.append(x)
            if not new:
                continue
            if fobj is None:
                for x in new:
                    emit(path, x.line, x.path, x.off, "-", "unproven", "no object for this file")
                continue
            ops = fobj.get(name)
            if ops is None:
                for x in new:
                    emit(path, x.line, x.path, x.off, "-", "unproven", f"no symbol {name} in the object")
                continue
            for x in new:
                others = [y for y in tip_all if y is not x and (y.raw or not y.why) and y.off is not None
                          and candidates(y) & candidates(x) and y.key != x.key]
                r = check_access(x, ops, others)
                if r:
                    emit(path, x.line, x.path, x.off, r[0], r[1], r[2])
                    continue
                if x.aggregate or x.signed is None:
                    continue
                prior = prior_access(x)
                if retyped(x) and prior.width == x.width and prior.signed != x.signed and (x.width == 4 or x.store):
                    emit(path, x.line, x.path, x.off, "lw" if x.width == 4 else "-", "cast-sign",
                         f"declared {SIGNED_NAME[(x.width, x.signed)]}, BASE field was {SIGNED_NAME.get((prior.width, prior.signed))}")
                r = replaced_view_sign(x, base_raw, lambda: x.owner and proven_sign(path, x))
                if r:
                    emit(path, x.line, x.path, x.off, r[0], "cast-sign", r[1])

    # 2. [M33]: new fields need two distinct reading functions
    for path in cfiles + hdrs:
        tip_text, base_text = git.show(tip, path), git.show(base, path) or ""
        if tip_text is None:
            continue
        tdb = db_for(tip, path, tip_text if path.endswith(".c") else "")
        bdb = db_for(base, path, base_text if path.endswith(".c") else "")
        tblocks, bblocks = type_blocks(tip_text), type_blocks(base_text)
        removed = [t for t in bblocks if t not in tblocks]
        for tname in tblocks:
            rec = tdb.t.get(tname)
            if rec is None or rec.get("bad"):
                if tname not in bblocks or strip(bblocks[tname][1]) != strip(tblocks[tname][1]):
                    emit(path, tblocks[tname][0], tname, None, "-", "unproven", "the type has no layout the lint can read")
                continue
            if tname in bblocks and strip(bblocks[tname][1]) == strip(tblocks[tname][1]):
                continue
            old = bdb.t.get(tname)
            if old is None:
                old = next((bdb.t[r] for r in removed if r in bdb.t and bdb.t[r]["size"] == rec["size"]), None)
            old_slots = set()
            if old:
                for mty, mcnt, moff, msz in old["members"].values():
                    old_slots.add((moff, msz, None if mcnt or mty not in SCALAR else SCALAR[mty][1]))
            for mname, (mty, mcnt, moff, msz) in rec["members"].items():
                if re.match(r"_|pad|unk|unused|reserved", mname, re.I):
                    continue
                sg = None if mcnt or mty not in SCALAR else SCALAR[mty][1]
                if (moff, msz, sg) in old_slots:
                    continue                                       # the slot existed (a rename or an unchanged member): not new
                readers, addressed, unproven = m33_readers(git, tip, tname, mname, moff, msz, sg, mcnt or mty not in SCALAR, path, objects,
                                                           headers[tip])
                if len(readers) < 2 and len(readers) + len(unproven) >= 2:
                    emit(path, member_line(tip_text, tname, mname), f"{tname}.{mname}", moff, "-", "unproven",
                         f"{len(readers)} proven reading function(s) ({', '.join(sorted(readers)) or 'none'}); {len(unproven)} reader(s) whose "
                         f"object loads cannot be tied to the record: {', '.join(sorted(unproven))}")
                elif len(readers) < 2 and addressed:
                    emit(path, member_line(tip_text, tname, mname), f"{tname}.{mname}", moff, "-", "unproven",
                         f"{len(readers)} reading function(s) ({', '.join(sorted(readers)) or 'none'}); its address is taken in "
                         f"{', '.join(sorted(addressed))}: reads through the address are not visible")
                elif len(readers) < 2:
                    op = {1: "lb/lbu", 2: "lh/lhu", 4: "lw"}.get(msz, "load")
                    if sg is not None and msz < 4:
                        op = LOADS[[k for k, v in LOADS.items() if v[1] == msz and v[2] == sg][0]][0]
                    emit(path, member_line(tip_text, tname, mname), f"{tname}.{mname}", moff, op, "M33",
                         f"{len(readers)} reading function(s) ({', '.join(sorted(readers)) or 'none'}); two distinct readers needed")
    out.extend(dict.fromkeys(findings))


def m33_readers(git, tip, tname, mname, moff, msz, sg, aggregate, path, objects, tip_headers):
    """(readers, addressed, unproven): the distinct functions that read `tname.mname` (a typed access that is not a pure store, or a kept raw
    view with an explicit cast at the same offset, width and signedness) and whose object code holds that load through the access's ABI
    parameter register; the functions that take its address; the functions with a typed read and a matching load whose base register
    cannot be tied to the record (a local or a parameter moved to a saved register: not proven, not absent)."""
    files = [path] if path.endswith(".c") else [p for p in git.ls(tip, "src") if p.endswith(".c") and not p.startswith("src/pc/")]
    readers, addressed, unproven = set(), set(), set()
    addr = re.compile(r"&\s*\(?\s*(?:\(\s*\w+\s*\*\s*\)\s*)?\w+\s*\)?\s*(?:(?:->|\.)\s*\w+\s*)*(?:->|\.)\s*" + re.escape(mname) + r"\b(?!\s*[\[.])")
    for p in files:
        text = git.show(tip, p)
        if text is None or (p != path and (tname not in text or not re.search(r"\b" + re.escape(mname) + r"\b", text))):
            continue
        db = typedb(list(tip_headers.values()), text)
        fobj = objects.funcs(p)
        for name, f in functions_with_headers(text, db, tip_headers).items():
            named = re.search(r"\b" + re.escape(mname) + r"\b", f.text) is not None
            if named and addr.search(strip(f.text)) and tname in f.text:
                addressed.add(name)
            hits = [x for x in f.all_accesses() if not x.why and not x.store and (
                (named and not x.raw and x.owner == tname and x.member == mname)
                or (x.raw and x.owner == tname and not aggregate and moff in candidates(x) and x.width == msz and x.signed == sg))]
            if not hits or fobj is None or name not in fobj:
                continue
            for x in hits:
                offs = candidates(x)
                for o in fobj[name]:
                    if not o.load:
                        continue
                    if aggregate:
                        ok = any(c <= o.off < c + msz for c in offs)
                    else:
                        ok = o.off in offs and o.width == msz and (o.signed is None or sg is None or o.signed == sg)
                    if not ok:
                        continue
                    if x.register is not None and o.base == x.register:
                        readers.add(name)
                        break
                    if not x.raw:
                        # a typed reader whose matching load's base is not its ABI register (a local, a parameter moved to
                        # $s0 in a non-leaf function): neither a proven reader nor proven absent
                        unproven.add(name)
                if name in readers:
                    break
    return readers, addressed, unproven - readers


# --- self-test (synthetic snippets only: no game bytes) ---------------------------------------------------------------
def _enc(name, rt, base, off):
    opc = {v[0]: k for k, v in LOADS.items()}
    opc.update({v[0]: k for k, v in STORES.items()})
    return struct.pack("<I", (opc[name] << 26) | (base << 21) | (rt << 16) | (off & 0xFFFF))


def selftest():
    hdr = ("typedef struct { u8 kind; u8 f1; s16 cnt; u16 ucnt; u8 b6; s8 b7; s32 w8; u32 wC; s16 pos[3]; s16 f16; } Rec;\n"
           "PS1_LAYOUT(Rec, 0x18);\n"
           "typedef struct { s16 a; s16 b; } Sub;\n")
    db = typedb([hdr], "")
    cases = {
        # name: (function text, ops [(name, off)], expected rules)
        "accept_lh": ("void f(Rec *r) {\n    r->cnt--;\n}", [("lh", 2), ("sh", 2)], []),
        "neg_lhu_s16": ("void f(Rec *r) {\n    r->cnt--;\n}", [("lhu", 2), ("sh", 2)], ["sign"]),
        "accept_lhu": ("void f(Rec *r) {\n    g(r->ucnt);\n}", [("lhu", 4)], []),
        "neg_lh_u16": ("void f(Rec *r) {\n    g(r->ucnt);\n}", [("lh", 4)], ["sign"]),
        "accept_lbu": ("void f(Rec *r) {\n    g(r->b6, r->b7);\n}", [("lbu", 6), ("lb", 7)], []),
        "neg_lb_u8": ("void f(Rec *r) {\n    g(r->b6);\n}", [("lb", 6)], ["sign"]),
        "accept_lw": ("void f(Rec *r) {\n    g(r->w8);\n}", [("lw", 8)], []),
        "neg_cast_sign": ("void f(Rec *r) {\n    g(r->wC);\n}", [("lw", 0xC)], ["cast-sign"]),
        "accept_store": ("void f(Rec *r) {\n    r->cnt = 0;\n}", [("sh", 2)], []),
        "neg_store_width": ("void f(Rec *r) {\n    r->cnt = 0;\n}", [("sw", 2)], ["width"]),
        "accept_cast": ("void f(Rec *r) {\n    g((u16)r->cnt);\n}", [("lhu", 2)], []),
        "neg_cast_other_width": ("void f(Rec *r) {\n    g((u32)r->cnt);\n}", [("lhu", 2)], ["sign"]),
        "accept_view": ("void f(u8 *o) {\n    Sub *s = (Sub *)((u8 *)o + 0x40);\n    g(s->b);\n}", [("lh", 0x42)], []),
        "neg_view_none": ("void f(u8 *o) {\n    Sub *s = (Sub *)((u8 *)o + 0x40);\n    g(s->b);\n}", [("lh", 0x50)], ["unproven"]),
        "accept_macro": ("void f(Rec *r) {\n    STG_SET_HALF_PAIR_WORD(r->cnt, r->ucnt, 1);\n}", [("sw", 2)], []),
        "neg_macro_width": ("void f(Rec *r) {\n    STG_SET_HALF_PAIR_WORD(r->cnt, r->ucnt, 1);\n}", [("sb", 2), ("sb", 4)], ["width", "width"]),
        "accept_aggregate": ("void f(Rec *r) {\n    h(r->pos);\n}", [("lh", 0x12)], []),
        "neg_aggregate_none": ("void f(Rec *r) {\n    h(r->pos);\n}", [("lh", 0x30)], ["unproven"]),
        "neg_index_var": ("void f(Rec *r, int i) {\n    g(r->pos[i]);\n}", [("lh", 0x10)], ["unproven"]),
        # retrotool28: scalar view locals by element arithmetic or a plain cast, replaced by fields (BASE text in `base_text` below)
        "accept_view_elem": ("void f(Rec *r) {\n    r->b6 = 1;\n}", [("sb", 6)], []),
        "neg_view_elem_sign": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], ["cast-sign"]),
        "accept_view_cast0": ("void f(Rec *r) {\n    g(r->ucnt);\n}", [("lhu", 4)], []),
        "neg_view_cast0_sign": ("void f(Rec *r) {\n    g(r->cnt);\n}", [("lh", 2)], ["cast-sign"]),
        "accept_view_walking": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], []),
        "accept_view_deref": ("void f(Rec *r) {\n    r->b6 = 1;\n}", [("sb", 6)], []),
        "neg_view_deref_sign": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], ["cast-sign"]),
        "neg_store_proven_strict": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], ["cast-sign"]),
        "accept_char_view_waived": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], []),
        "neg_char_view_unproven": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], ["cast-sign"]),
    }
    base_raw = {"neg_cast_sign": [Access(off=0xC, width=4, signed=True, raw=True, path="*(s32 *)((u8 *)r + 0xC)")]}
    base_text = {
        "accept_view_elem": "void f(Rec *r) {\n    u8 *w = (u8 *)r + 4;\n    w[2] = 1;\n}",
        "neg_view_elem_sign": "void f(Rec *r) {\n    u8 *w = (u8 *)r + 4;\n    w[3] = 1;\n}",
        "accept_view_cast0": "void f(Rec *r) {\n    u16 *p = (u16 *)r;\n    g(p[2]);\n}",
        "neg_view_cast0_sign": "void f(Rec *r) {\n    u16 *p = (u16 *)r;\n    g(p[1]);\n}",
        "accept_view_walking": "void f(Rec *r) {\n    u8 *w = (u8 *)r;\n    w++;\n    w[7] = 1;\n}",
        "accept_view_deref": "void f(Rec *r) {\n    u8 *w = (u8 *)r + 4;\n    *w = 0;\n    w[2] = 1;\n}",
        "neg_view_deref_sign": "void f(Rec *r) {\n    u8 *w = (u8 *)r + 4;\n    *w = 0;\n    w[3] = 1;\n}",
        "neg_store_proven_strict": "void f(Rec *r) {\n    *(u8 *)((u8 *)r + 7) = 1;\n}",
        "accept_char_view_waived": "void f(Rec *r) {\n    *(char *)((u8 *)r + 7) = 1;\n}",
        "neg_char_view_unproven": "void f(Rec *r) {\n    *(char *)((u8 *)r + 7) = 1;\n}",
    }
    proven = {"neg_store_proven_strict": True, "accept_char_view_waived": True}
    for name, text in base_text.items():
        base_raw[name] = [x for x in Func("f", text, 1, db).all_accesses() if x.raw]
    bad = []
    for name, (text, ops, want) in cases.items():
        f = Func("f", text, 1, db)
        code = b"".join(_enc(n, 2, 4, o) for n, o in ops)
        objs = decode_ops(code, 0)
        acc = [x for x in f.all_accesses() if not x.raw]
        got = []
        for x in acc:
            others = [y for y in acc if y is not x and y.key != x.key and y.off is not None and candidates(y) & candidates(x)]
            r = check_access(x, objs, others)
            if r:
                got.append(r[1])
                continue
            if x.signed is not None and replaced_view_sign(x, base_raw.get(name, []), lambda: proven.get(name, False)):
                got.append("cast-sign")
        if sorted(got) != sorted(want):
            bad.append(f"{name}: want {want}, got {got}")
    # [M33]: two functions with loads count, a store and a repeat in one function do not
    m33_text = ("void r1(Rec *r) {\n    g(r->f16);\n}\nvoid r2(Rec *r) {\n    g(r->f16 + r->f16);\n}\nvoid s1(Rec *r) {\n    r->f16 = 0;\n}\n")
    fs = functions(m33_text, db)
    obj = {"r1": decode_ops(_enc("lh", 2, 4, 0x16), 0), "r2": decode_ops(_enc("lh", 2, 4, 0x16) + _enc("lh", 3, 4, 0x16), 0),
           "s1": decode_ops(_enc("sh", 0, 4, 0x16), 0)}

    def readers(names):
        n = set()
        for k in names:
            for x in fs[k].all_accesses():
                if x.member == "f16" and any(o.load and o.off == 0x16 and o.width == 2 and o.signed for o in obj[k]):
                    n.add(k)
        return n
    if len(readers(["r1", "r2", "s1"])) != 2:
        bad.append("accept_m33: want 2 readers")
    if len(readers(["r2", "s1"])) != 1:
        bad.append("neg_m33_store: want 1 reader (store and repeat do not count)")
    names = {c for _, a, b in ACCEPTED for c in (a, b)}
    missing = [n for n in names if n not in cases and n not in ("accept_m33", "neg_m33_store")]
    if missing:
        bad.append(f"ACCEPTED cases without a test: {missing}")
    for b in bad:
        print("selftest FAIL " + b)
    print(f"subreclint selftest: {len(cases) + 2 - len(bad)} pass, {len(bad)} fail")
    return 1 if bad else 0


def explain_type(git, rev, path, tname):
    """Why `tname` (as `path` at `rev` sees it) has no layout: the first member statement TypeDB cannot lay out, or the size mismatch."""
    headers = [git.show(rev, p) or "" for p in git.ls(rev, "include") if p.endswith(".h")]
    text = git.show(rev, path) or "" if path else ""
    db = typedb(headers, text)
    rec = db.t.get(tname)
    if rec is not None:
        print(f"{tname}: size {rec['size']:#x}" + (" BAD (computed size disagrees with its assert)" if rec.get("bad") else "")
              + f", {len(rec['members'])} member(s)" + (" partial" if tname in db.partial else ""))
        for name, mismatch_c, mismatch_a in dict.fromkeys(db.mismatch):
            if name == tname:
                print(f"  computed {mismatch_c:#x}, asserted {mismatch_a:#x}; {rec.get('checked', 0)} offset assert(s) agree"
                      + (f"; disagree: {'; '.join(rec.get('disagree', [])[:3])}" if rec.get("disagree") else ""))
        for k, (ty, cnt, off, size) in sorted(rec["members"].items(), key=lambda kv: kv[1][2]):
            print(f"  +{off:#05x} {size:#x} {ty}{'[%d]' % cnt if cnt else ''} {k}")
        return 0
    for t in headers + [text]:
        blk = type_blocks(t).get(tname)
        if not blk:
            continue
        stmts = [x for x in extentlint.split_top(blk[1], ";") if x.strip()]
        for k in range(1, len(stmts) + 1):
            if db.layout(";".join(stmts[:k]) + ";", False) is None:
                print(f"{tname}: no layout: member statement {k} `{' '.join(stmts[k - 1].split())}` (an unknown type size or a declarator form)")
                return 1
        print(f"{tname}: every member lays out alone; the type is missing for another reason")
        return 1
    print(f"{tname}: no typedef found")
    return 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--range", dest="rng")
    ap.add_argument("--root", default=os.getcwd(), help="the checkout (git and build), default the current directory")
    ap.add_argument("--build-dir", default=None, help="default ROOT/build/us")
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("--explain-type", nargs=3, metavar=("REV", "PATH", "TYPE"), help="print TYPE's layout as PATH at REV sees it, or why it has none")
    a = ap.parse_args(argv)
    if a.selftest:
        return selftest()
    if a.explain_type:
        try:
            return explain_type(Git(a.root), *a.explain_type)
        except ToolError as e:
            print(f"subreclint: error: {e}", file=sys.stderr)
            return 2
    if not a.rng or ".." not in a.rng:
        print("subreclint: error: --range BASE..TIP is required", file=sys.stderr)
        return 2
    try:
        git = Git(a.root)
        base, tip = (git.run("rev-parse", "--verify", x + "^{commit}").strip() for x in a.rng.split("..", 1))
        head = git.run("rev-parse", "HEAD").strip()
        if head != tip:
            raise ToolError(f"the checkout's HEAD {head[:10]} is not TIP {tip[:10]}: build TIP and run there (the object must be TIP's)")
        objects = Objects(a.build_dir or os.path.join(a.root, "build", "us"))
        out = []
        range_findings(git, base, tip, objects, out)
    except ToolError as e:
        print(f"subreclint: error: {e}", file=sys.stderr)
        return 2
    for line in out:
        print(line)
    print(f"subreclint: {len(out)} finding(s)")
    return 1 if out else 0


if __name__ == "__main__":
    sys.exit(main())

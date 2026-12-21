#!/usr/bin/env python3
"""The plain-form check of a MATCHING function's C (docs/PLAN.md section 2.6, the review rules of docs/team.md).

    .venv/bin/python tools/formlint.py FUNC [--unit NAME] [--json] [-j N] [--elf ELF]
    .venv/bin/python tools/formlint.py --range BASE [HEAD] [--json] [-j N]

Reviewers keep asking the same thing of a function that matches: use the plain form where it still matches (`s32` for a
narrow local, no `& 0xFF`/`& 0xFFFF` and no `(u8)`/`(s16)` cast on an assignment or return, a cached local for a field read
twice), and where the narrow form is needed, say so in a comment (what the plain form does instead). This tool measures
it: it makes one-change variants of the function's C, compiles each with the unit's real pipeline, and compares the
function with the expected object as `tools/diff.py` does (asm-differ on the unlinked objects, relocations by the place they
point at, jump tables entry by entry).

Variants (one change each, never combined):
  local   each narrow local (`s8 u8 s16 u16`, `sint8..uint16`, `char`, `short`, `unsigned char/short`, with `register`/`const`/
          `volatile`) widened to `s32` (an unsigned one also to `u32`); `u8 a, b;` is split so that only the one name changes
  mask    each `& 0xFF` / `& 0xFFFF` (or `0xFF & x`; also `255`, `65535`) removed
  cast    each `(u8)`/`(s8)`/`(u16)`/`(s16)`/`(char)`/`(short)`... cast removed
  reread  each field chain `a->b`, `a->b->c`, `a.b` read twice or more (a chain that is also a base counts as read: the
          `c->obj` of `c->obj->x`) is cached: `__typeof__(E) _flN = E;` goes before the statement of the first read (in the
          innermost block that holds every read) and every read becomes `_flN`; a store to the chain stays. Not
          generated where the statement cannot take a declaration before it (an unbraced `else` body); a chain whose type
          is an array does not compile (`NOT TESTED`). The lvalue arguments of the named store macros (`LVALUE_MACROS`:
          `PS1_SET_HALF_PAIR(a, b, ...)`, `PS1_SET_BYTE_PAIR`, the four-field `PS1_SET_BYTE_QUAD(a, b, c, d, ...)`,
          `PS1_SET_HALF_BYTE_BYTE(a, b, c, ...)`, `PS1_SET_BYTE_BYTE_HALF`, the computed pairs
          `PS1_SET_HALF_PAIR_WORD(a, b, value)`, `PS1_SET_BYTE_PAIR_HALF`, the three-field computed word
          `PS1_SET_HALF_BYTE_BYTE_WORD(a, b, c, value)`, their stage aliases `STG_SET_...`, and
          `STG_SET_SCALEZ_COLOUR(rec, ...)`) are not reads: their PS1 expansion evaluates only the first field's
          address and the PC one assigns every field, so caching one would break the PC build. Their value arguments are reads.
          The two fields of the byte-pair read `PS1_GET_BYTE_PAIR_HALF(a, b)` / `STG_GET_...` are not cached either (the
          PS1 form loads through the first one's address).
  A site inside a conditional (`#if`) group of the function is skipped (the build may not compile it), a narrow parameter
  is not a local (its type is the prototype's) and a local whose address is taken (`&x`) is skipped.

Verdict per variant: the variants that match alone are combined into one set (a clash keeps the earlier variant; the rest are
added in order, each kept only if the whole set so far still compiles and matches); that final set, compiled as a whole, is
what `PLAIN MATCHES` claims ("apply these together"):
  PLAIN MATCHES  the variant matches: apply it (the plain form is the rule); `PLAIN MATCHES (expression)`, for a cast or
                 mask inside a larger expression, is only shown (it counts with `--all-contexts`)
  NEEDED         it does not: `N differing lines`, `size A -> B B` (the expected function's size, then the variant's, when
                 they differ), and whether a comment (not a `PS1-layout` tag) sits within 2 lines of the site
  ALONE ONLY     it matches alone, but changes the code once added to the set below (not a claim)
  ALTERNATIVE    it matches alone, but edits the same text as an earlier matching variant (not a claim)
  NOT TESTED     the variant does not compile (the message is shown)
A NEEDED site needs a comment when it narrows on an assignment, an initialiser or a return (a mask or cast that is the
whole right-hand side), or is applied to a call's result (`f(x) & 0xFF`, `(u8)f(x)`: the return byte); a narrow local and a
reread always: `comment: NO` is a finding. A cast or mask inside a larger
expression (`(x & 0xFF) << 8`, `if ((a & 0xFF) == 3)`) is shown as `NEEDED (expression)` and needs none unless
`--all-contexts` is given. Not covered: reordered stores, word-wise initialisation, a narrow parameter or return type, a
narrowing that is not spelled as one of the forms above.

A function that is `INCLUDE_ASM` or FUNCTIONAL (`#ifdef NON_MATCHING`) is skipped with a note. Everything is compiled in
a scratch directory (the file's text with the one change, `-iquote` the real directory); `src/` and `build/` are never
written and `ninja`/`make` never run, only `ninja -n` (the up-to-date question `tools/diff.py` asks). The parser is
line- and token-based on the text with comments and string literals blanked (`decompile.scan_source`): no pycparser (it
would not keep the source text the edits are made on; macros are not expanded, so a narrow cast hidden in a macro is not
seen). The baseline (the file as it is) is compiled first and must MATCH, or the function is an error.

Relocations are compared by the address they point at, which needs the unit's linked ELF; `tools/diff.py` takes the build tree's
only when `ninja` has nothing to do for it, and otherwise compares symbols by name (a function that reaches a global through an
alias symbol, `D_800B51B8` for `D_800B51B0+8`, then differs although its bytes are identical). A worker tree of the swarm is
never current for the overlay its worker edits, so its `check` relinks privately; `--elf ELF` hands formlint that same link.

`--range BASE [HEAD]`: every function of the C files `git diff BASE [HEAD]` touches that is MATCHING now and is new or has
a different definition text than at BASE. Without HEAD the working tree is meant (what a coder has not yet committed);
with HEAD the working tree must be that commit for the files (a worktree at HEAD). The units come from objdiff.json.

`-j N` parallel compiles under `nice` (default 4, at most 16: tools/pc/jobs.py). `--json` prints the findings as JSON.
`make expected` and an up-to-date `objdiff.json` (`make`) must have run. Exit status: 0 nothing to do, 1 a PLAIN MATCHES
variant or a NEEDED site without its comment, 2 an error (setup, a baseline that does not match).
"""
import argparse
import concurrent.futures
import json
import multiprocessing
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))            # configure.py
sys.path.insert(0, str(ROOT / "tools"))
sys.path.append(str(ROOT / "tools" / "pc"))   # jobs.py only
import configure  # noqa: E402
import decompile  # noqa: E402  (scan_source: the text without comments and string literals)
import devicelint  # noqa: E402  (F1/F2 forms)
import diff  # noqa: E402  (unit lookup, diff_function)
import gprobe  # noqa: E402  (compile_c: the unit's pipeline into a scratch object)
import jobs  # noqa: E402
import m2ctx  # noqa: E402
import progress  # noqa: E402  (the tiers)
import fakematch  # noqa: E402  (the FAKEMATCH marker, user 2026-11-16)
import filecut  # noqa: E402

DEFAULT_JOBS = 4
NICE = 10
NEAR = 2                    # a comment within this many lines of the site counts

SIGNED_TYPES = ["s8", "sint8", "s16", "sint16", "signed char", "short", "short int", "signed short", "signed short int"]
UNSIGNED_TYPES = ["u8", "uint8", "u16", "uint16", "unsigned char", "unsigned short", "unsigned short int"]
NARROW_TYPES = SIGNED_TYPES + UNSIGNED_TYPES + ["char"]
WIDE_SIGNED, WIDE_UNSIGNED = "s32", "u32"
QUALIFIERS = r"(?:(?:register|const|volatile|auto)\s+)*"


def _type_pattern(names):
    return "|".join(r"\s+".join(map(re.escape, n.split())) for n in sorted(names, key=len, reverse=True))


TYPE_RE = _type_pattern(NARROW_TYPES)
DECL_RE = re.compile(r"^(?P<q>" + QUALIFIERS + r")(?P<t>" + TYPE_RE + r")(?P<sep>\s+)(?P<rest>[A-Za-z_].*)$", re.S)
CAST_RE = re.compile(r"\(\s*(?:" + TYPE_RE + r")\s*\)")
_MASKS = r"(?:0[xX](?:[fF]{2}|[fF]{4})|255|65535)[uUlL]*"
MASK_RIGHT_RE = re.compile(r"(?<!&)&(?![&=])\s*" + _MASKS + r"(?![\w.])")
MASK_LEFT_RE = re.compile(r"(?<![\w.])" + _MASKS + r"\s*&(?![&=])")
CHAIN_RE = re.compile(r"(?<![\w.>])[A-Za-z_]\w*(?:\s*(?:->|\.)\s*[A-Za-z_]\w*)+")
IDENT_RE = re.compile(r"[A-Za-z_]\w*")
DIRECTIVE_RE = re.compile(r"^[ \t]*#[ \t]*(\w+)", re.M)
CAST_AFTER_WORDS = {"return", "case"}
HOIST_PREFIX = "_fl"


class LintError(Exception):
    """A refusal or an environment problem: exit status 2."""


# --- finding the function in the text ---------------------------------------------------------------

def blank_directives(lit):
    """`lit` with every preprocessor line blanked, offsets and newlines kept, and the (start, end) spans of the
    conditional groups (`#if`..`#endif`, outermost) it contains."""
    out = list(lit)
    spans, stack = [], []
    for m in DIRECTIVE_RE.finditer(lit):
        end = lit.find("\n", m.start())
        end = len(lit) if end < 0 else end
        while end < len(lit) and lit[end - 1] == "\\":                    # a continued directive line
            nxt = lit.find("\n", end + 1)
            end = len(lit) if nxt < 0 else nxt
        for k in range(m.start(), end):
            out[k] = " "
        word = m.group(1)
        if word in ("if", "ifdef", "ifndef"):
            stack.append(m.start())
        elif word == "endif" and stack:
            start = stack.pop()
            if not stack:
                spans.append((start, end))
    return "".join(out), spans


def find_definition(lit, func):
    """(index of the `{`, index of its `}`) of the one definition of `func` in the literal-free text `lit`; None if
    there is none, an error if there are several (a conditional alternative)."""
    found = []
    for m in re.finditer(r"(?<![\w.>])" + re.escape(func) + r"\s*\(", lit):
        depth, i = 1, m.end()
        while i < len(lit) and depth:
            depth += {"(": 1, ")": -1}.get(lit[i], 0)
            i += 1
        j = i
        while j < len(lit) and lit[j].isspace():
            j += 1
        if j < len(lit) and lit[j] == "{":
            depth, k = 1, j + 1
            while k < len(lit) and depth:
                depth += {"{": 1, "}": -1}.get(lit[k], 0)
                k += 1
            if depth:
                raise LintError(f"{func}: unbalanced braces")
            found.append((m.start(), j, k - 1))
    if not found:
        return None
    if len(found) > 1:
        raise LintError(f"{func} is defined {len(found)} times in the file (conditional alternatives?): not analysed")
    return found[0]


def split_statements(code, lo, hi):
    """[(start, end, terminator)] of the statements between `lo` and `hi` of `code` (comments, strings and directives
    blanked), in order: a statement ends at a `;` outside parentheses (`end` just past it), or is the header before a `{` or
    the text before a `}` (`end` is the index of that brace). `start` is the first non-blank character; a lone brace is
    no statement."""
    out, i, start, paren = [], lo, None, 0
    while i < hi:
        c = code[i]
        if c.isspace():
            i += 1
            continue
        if c in "{}" and paren <= 0:
            if start is not None:
                out.append((start, i, c))
            start, paren = None, 0
        elif start is None:
            start = i
        if c in "([":
            paren += 1
        elif c in ")]":
            paren -= 1
        elif c == ";" and paren <= 0:
            out.append((start, i + 1, ";"))
            start, paren = None, 0
        i += 1
    return out


def split_top(text, sep=","):
    """`text` cut at `sep` outside any parentheses, brackets and braces: [(offset, piece)]."""
    out, depth, start = [], 0, 0
    for i, c in enumerate(text):
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
        elif c == sep and depth == 0:
            out.append((start, text[start:i]))
            start = i + 1
    out.append((start, text[start:]))
    return out


def in_spans(pos, spans):
    return any(a <= pos < b for a, b in spans)


class Source:
    """One C file's text and its derived views, for one function."""

    def __init__(self, text, func):
        self.text, self.func = text, func
        code, lit, _ = decompile.scan_source(text)
        self.code = code                                     # comments blanked
        lit_nodir, self.cond = blank_directives(lit)
        self.lit = lit_nodir                                  # comments, strings, directives blanked
        d = find_definition(self.lit, func)
        if d is None:
            raise LintError(f"no definition of {func} in the file (defined by an included fragment?)")
        self.head, self.open, self.close = d
        self.cond = [(a, b) for a, b in self.cond if self.open < a < self.close]
        self.line_starts = [0] + [i + 1 for i, c in enumerate(text) if c == "\n"]
        self.stmts = split_statements(self.lit, self.open + 1, self.close)

    def line_of(self, pos):
        import bisect
        return bisect.bisect_right(self.line_starts, pos)       # 1-based

    def line_text(self, line):
        a = self.line_starts[line - 1]
        b = self.line_starts[line] - 1 if line < len(self.line_starts) else len(self.text)
        return a, b

    def comment_near(self, lines):
        """True if a comment (anything but a `PS1-layout` tag) is on a line within NEAR lines of one of `lines`."""
        for line in lines:
            for ln in range(max(1, line - NEAR), min(len(self.line_starts), line + NEAR) + 1):
                a, b = self.line_text(ln)
                raw, code = self.text[a:b], self.code[a:b]
                note = "".join(r for r, c in zip(raw, code) if r != c and not r.isspace())
                if note and "PS1-layout" not in raw:
                    return True
        return False

    def statement_at(self, pos):
        for s, e, t in self.stmts:
            if s <= pos < e:
                return s, e, t
        return None

    def function_text(self):
        return self.text[self.head:self.close + 1]


# --- the variants ------------------------------------------------------------------------------------

class Variant:
    """One change: `edits` are [(start, end, replacement)] on the file text; `gate`: a NEEDED result needs a comment."""

    def __init__(self, kind, desc, pos, edits, gate, lines=None):
        self.kind, self.desc, self.pos, self.edits, self.gate = kind, desc, pos, edits, gate
        self.lines = lines


def apply_edits(text, edits):
    for s, e, r in sorted(edits, key=lambda x: x[0], reverse=True):
        text = text[:s] + r + text[e:]
    return text


def narrow_locals(src, char_unsigned):
    """[Variant] for each narrow local declaration of the function."""
    out = []
    for s, e, term in src.stmts:
        if term != ";" or in_spans(s, src.cond):
            continue
        stmt = src.lit[s:e - 1]
        m = DECL_RE.match(stmt)
        if not m:
            continue
        tname = " ".join(m.group("t").split())
        unsigned = tname in UNSIGNED_TYPES or (tname == "char" and char_unsigned)
        rest = m.group("rest")
        pieces = split_top(rest)
        names = []
        for off, piece in pieces:
            dm = re.match(r"\s*([A-Za-z_]\w*)\s*(?:=(?!=)|$)", piece)
            names.append(dm.group(1) if dm else None)
        for idx, name in enumerate(names):
            if name is None or address_taken(src, name):
                continue
            widened = [WIDE_UNSIGNED, WIDE_SIGNED] if unsigned else [WIDE_SIGNED]
            for wide in widened:
                if len(pieces) == 1:
                    tstart = s + m.start("t")
                    edits = [(tstart, s + m.end("t"), wide)]
                else:
                    q = m.group("q")
                    parts = []
                    for j, (off, piece) in enumerate(pieces):
                        parts.append(f"{q}{wide if j == idx else m.group('t')} {piece.strip()}")
                    edits = [(s + m.start("q"), e - 1, "; ".join(parts))]
                out.append(Variant("local", f"local `{name}`: {tname} -> {wide}", s + m.start("rest") + pieces[idx][0],
                                   edits, True))
    return out


def address_taken(src, name):
    """True if `&name` is a unary address-of somewhere in the function (what precedes the `&` is not an operand)."""
    body = src.lit[src.open:src.close]
    for m in re.finditer(r"&\s*" + re.escape(name) + r"\b", body):
        before = body[:m.start()].rstrip()
        if before.endswith("&"):
            continue                                              # `&&`
        if before and (before[-1].isalnum() or before[-1] in "_)]") and not re.search(r"\breturn$", before):
            continue                                              # a binary `&`
        return True
    return False


_HEADER_RE = re.compile(r"\s*(?:(?P<kw>if|while|for|switch)\s*\(|(?P<else>else\b|do\b)|(?P<dflt>default\s*:)|(?P<case>case\b)|"
                        r"(?P<label>[A-Za-z_]\w*)\s*:(?!:))")


def _body_start(lit, s, e):
    """Where the statement proper starts in the slice [s, e): after any unbraced control-flow headers (`if (..)`, `else`,
    `while (..)`, `for (..)`, `switch (..)`, `do`) and `case ..:` / `default:` / `label:` prefixes that `split_statements` leaves in it."""
    i = s
    while i < e:
        m = _HEADER_RE.match(lit, i, e)
        if not m:
            break
        if m.group("kw"):
            j = _match_paren(lit, m.end() - 1)
            if j < 0:
                break
            i = j + 1
        elif m.group("case"):
            depth, cond, j = 0, 0, m.end()                         # cond: `?`s still waiting for their `:`
            while j < e and not (lit[j] == ":" and depth <= 0 and cond <= 0):
                c = lit[j]
                depth += {"(": 1, "[": 1, ")": -1, "]": -1}.get(c, 0)
                if depth <= 0:
                    cond += {"?": 1, ":": -1}.get(c, 0)
                j += 1
            i = j + 1
        else:
            i = m.end()
    return i


def top_level_rhs(src, s, e, site_s, site_e, kind):
    """Does the cast or mask at [site_s, site_e) make up the whole right-hand side of its statement (an assignment,
    an initialiser, a return)? The statement is [s, e)."""
    s = _body_start(src.lit, s, e)                                # past `if (..)`, `else`, `case ..:`, labels
    stmt = src.lit[s:e]
    m = re.match(r"\s*return\b", stmt)
    if m:
        rhs0 = s + m.end()
    else:
        rhs0 = None
        depth = 0
        for i, c in enumerate(stmt):
            if c in "([{":
                depth += 1
            elif c in ")]}":
                depth -= 1
            elif c == "=" and depth == 0:
                prev, nxt = stmt[i - 1] if i else "", stmt[i + 1:i + 2]
                if nxt == "=" or prev in "=!":
                    continue
                if prev in "<>" and not (i > 1 and stmt[i - 2] == prev):
                    continue
                rhs0 = s + i + 1
                break
        if rhs0 is None:
            return False
    if site_s < rhs0:
        return False
    rhs_end = e
    while rhs_end > rhs0 and (src.lit[rhs_end - 1].isspace() or src.lit[rhs_end - 1] == ";"):
        rhs_end -= 1
    a = rhs0
    while a < rhs_end and src.lit[a].isspace():
        a += 1
    wraps = 0
    while a < rhs_end and src.lit[a] == "(" and _match_paren(src.lit, a) == rhs_end - 1:
        wraps += 1
        a += 1
        rhs_end -= 1
        while a < rhs_end and src.lit[a].isspace():
            a += 1
    depth = 0
    for i in range(a, site_s):
        depth += {"(": 1, "[": 1, ")": -1, "]": -1}.get(src.lit[i], 0)
    if depth:
        return False
    before, after = src.lit[a:site_s], src.lit[site_e:rhs_end]
    if kind == "cast":
        return not before.strip() and not _binary_op(after)
    if kind == "mask-right":
        return not re.search(r"[|^?:,]", _top_only(before)) and not _binary_op(after) and not after.strip()
    return not _binary_op(before) and not _binary_op(after)       # mask-left: `0xFF & x`


def _match_paren(text, i):
    depth = 0
    for j in range(i, len(text)):
        depth += {"(": 1, ")": -1}.get(text[j], 0)
        if depth == 0:
            return j
    return -1


def _top_only(text):
    """`text` without what is inside parentheses or brackets."""
    out, depth = [], 0
    for c in text:
        if c in "([":
            depth += 1
        elif c in ")]":
            depth -= 1
        elif depth == 0:
            out.append(c)
    return "".join(out)


def _binary_op(text):
    """True if `text` has a binary operator outside parentheses (a leading unary sign or `*`/`&` is not one)."""
    top = _top_only(text).replace("->", "  ").replace("++", "  ").replace("--", "  ").lstrip()
    return bool(re.search(r"[A-Za-z0-9_)]\s*[-+*/%&|^<>?:,=!]", top)) or bool(re.search(r"[-+*/%&|^<>?:,=!]\s*[-+*/%&|^<>]*\s*[A-Za-z0-9_(]", top[1:]))


def _on_call_result(lit, a, b, kind):
    """Is the mask or cast at [a, b) applied to the result of a function call (`f(x) & 0xFF`, `(u8)f(x)`: a narrowed
    return byte)? A macro (ALL-CAPS name) is no call."""
    if kind == "cast":
        m = re.match(r"\s*([A-Za-z_]\w*)\s*\(", lit[b:b + 120])
    elif kind == "mask-right":
        before = lit[max(0, a - 400):a].rstrip()
        if not before.endswith(")"):
            return False
        depth, i = 0, len(before) - 1
        while i >= 0:
            depth += {")": 1, "(": -1}.get(before[i], 0)
            if depth == 0:
                break
            i -= 1
        m = re.search(r"([A-Za-z_]\w*)\s*$", before[:i]) if i > 0 else None
        return bool(m) and not re.fullmatch(r"[A-Z][A-Z0-9_]*|if|while|for|switch|return|sizeof", m.group(1))
    else:
        return False
    return bool(m) and not re.fullmatch(r"[A-Z][A-Z0-9_]*|if|while|for|switch|return|sizeof", m.group(1))


def narrow_masks_and_casts(src):
    """[Variant] for each narrow mask and each narrow cast of the function."""
    out = []
    body_lo, body_hi = src.open + 1, src.close
    spans = []
    for m in MASK_RIGHT_RE.finditer(src.lit, body_lo, body_hi):
        spans.append((m.start(), m.end(), "mask-right", m.group(0)))
    right = [(a, b) for a, b, _, _ in spans]
    for m in MASK_LEFT_RE.finditer(src.lit, body_lo, body_hi):
        if not any(a < m.end() and m.start() < b for a, b in right):
            spans.append((m.start(), m.end(), "mask-left", m.group(0)))
    for m in CAST_RE.finditer(src.lit, body_lo, body_hi):
        before = src.lit[body_lo:m.start()].rstrip()
        word = re.search(r"([A-Za-z_]\w*)$", before)
        if word and word.group(1) not in CAST_AFTER_WORDS:
            continue
        if before and before[-1] in ")]" and not (word and word.group(1) in CAST_AFTER_WORDS):
            continue
        after = src.lit[m.end():body_hi].lstrip()
        if not after or not (after[0].isalnum() or after[0] in "_(-+~!*&"):
            continue
        spans.append((m.start(), m.end(), "cast", m.group(0)))
    for a, b, kind, text in sorted(spans):
        if in_spans(a, src.cond):
            continue
        st = src.statement_at(a)
        gate = (bool(st) and top_level_rhs(src, st[0], st[1], a, b, kind)) or _on_call_result(src.lit, a, b, kind)
        what = "mask `" + " ".join(text.split()) + "`" if kind.startswith("mask") else f"cast `{' '.join(text.split())}`"
        out.append(Variant("cast" if kind == "cast" else "mask", f"{what} removed" + ("" if gate else " (expression)"),
                           a, [(a, b, " ")], gate))
    return out


# name: (how many leading arguments are lvalues, whether those arguments are the fields the macro stores, the fields it stores that no argument names)
LVALUE_MACROS = {f"{prefix}_{name}": (count, True, ()) for prefix in ("PS1", "STG")
                 for name, count in (("SET_HALF_PAIR", 2), ("SET_BYTE_PAIR", 2), ("SET_BYTE_QUAD", 4), ("SET_HALF_BYTE_BYTE", 3),
                                     ("SET_BYTE_BYTE_HALF", 3), ("SET_HALF_PAIR_WORD", 2), ("SET_BYTE_PAIR_HALF", 2),
                                     ("SET_HALF_BYTE_BYTE_WORD", 3))}
LVALUE_MACROS["STG_SET_SCALEZ_COLOUR"] = (1, False, ("f15C", "f15E"))
# The byte-pair read (ruling 2026-11-10, question 31): its two fields are read, but the PS1 form takes the first one's address (`*(u16 *)&lo`), so a cached
# copy would break the load: neither argument is a cacheable read, and nothing is stored.
LVALUE_MACROS.update({f"{prefix}_GET_BYTE_PAIR_HALF": (2, False, ()) for prefix in ("PS1", "STG")})
# The ps1-split macros (user 2026-11-19, R1/R2; include/ps1ops.h, PS1_RESIDUE in include/ps1ptr.h): the PS1 branch takes the first argument's address
# (`*(u32 *)&(lo)`, `((s16 *)&(w))[1]`) or leaves the store out, so no argument is a cacheable read; the OR/AND/RESIDUE forms store theirs.
LVALUE_MACROS.update({"PS1_GET_HALF_PAIR_WORD": (2, False, ()), "PS1_GET_BYTE_QUAD_WORD": (4, False, ()),
                      "PS1_GET_WORD_HI_S16": (1, False, ()), "PS1_GET_WORD_HI_U16": (1, False, ()),
                      "PS1_OR_HALF_PAIR_WORD": (2, True, ()), "PS1_AND_WORD_LO_U16": (1, True, ()), "PS1_RESIDUE": (1, True, ())})
# The word macros over byte/half fields registered later (include/ps1ops.h; m7-mainpromo6, m7-mainpromo6fix r1): the same terms, the PS1 branch
# reads or stores the word at the first argument's address, so a field argument is never a cacheable read (main Hud_draw_sprite's spr->v).
LVALUE_MACROS.update({"PS1_GET_HALF_BYTE_BYTE_WORD": (3, False, ()), "PS1_GET_BYTE_BYTE_HALF_WORD": (3, False, ()),
                      "PS1_SET_BYTE_QUAD_WORD": (4, True, ()), "PS1_SET_BYTE_BYTE_HALF_WORD": (3, True, ())})
# FM8-R R2: the first three names are destinations, never cacheable input reads.
LVALUE_MACROS["PS1_SET_CAMERA_PROBE"] = (3, True, ())
LVALUE_MACRO_RE = re.compile(r"\b(" + "|".join(LVALUE_MACROS) + r")\s*\(")


def lvalue_arguments(src):
    """[(start, end, stored)] of the lvalue arguments of the `LVALUE_MACROS` calls in the function, without their grouping parentheses."""
    out = []
    lit = src.lit
    for m in LVALUE_MACRO_RE.finditer(lit, src.open + 1, src.close):
        count, stored, _ = LVALUE_MACROS[m.group(1)]
        close = _match_paren(lit, m.end() - 1)
        if close < 0:
            continue
        start, depth, spans = m.end(), 0, []
        for i in range(m.end(), close):
            c = lit[i]
            depth += (c in "([{") - (c in ")]}")
            if c == "," and depth == 0:
                spans.append((start, i))
                start = i + 1
        spans.append((start, close))
        for a, b in spans[:count]:
            a, b = _strip_argument(lit, a, b)
            while a < b and lit[a] == "(" and _match_paren(lit, a) == b - 1:
                a, b = _strip_argument(lit, a + 1, b - 1)
            out.append((a, b, stored))
    return out


def _strip_argument(lit, a, b):
    while a < b and lit[a].isspace():
        a += 1
    while b > a and lit[b - 1].isspace():
        b -= 1
    return a, b


def field_chains(src):
    """{chain: [(start, end, is_write)]} of the field-chain reads of the function: `a->b->c` and, for each maximal chain,
    its proper prefixes (`a->b`), always reads; a maximal chain that is stored to (`=`, `op=`, `++`, `--`), has its address
    taken or sits under `sizeof` is a write and not counted as a read. Nothing inside an lvalue argument of a store macro
    is a read; a chain that is the whole argument of one that stores its fields is a write, and a macro's own fields
    (`STG_SET_SCALEZ_COLOUR`: f15C, f15E) are written, whatever the base, for every chain that ends in one."""
    found = {}
    lit = src.lit
    lvalues = lvalue_arguments(src)
    for m in CHAIN_RE.finditer(lit, src.open + 1, src.close):
        if in_spans(m.start(), src.cond):
            continue
        arg = next((a for a in lvalues if a[0] <= m.start() < a[1]), None)
        if arg is not None:
            if arg[2] and (arg[0], arg[1]) == m.span():
                found.setdefault(re.sub(r"\s+", "", m.group(0)), []).append((m.start(), m.end(), True))
            continue
        parts = list(re.finditer(r"[A-Za-z_]\w*", m.group(0)))
        base = m.start()
        ends = [base + p.end() for p in parts]
        after = lit[m.end():m.end() + 3].lstrip()
        before = lit[max(0, m.start() - 8):m.start()].rstrip()
        write = (bool(re.match(r"(?:[-+*/%&|^]|<<|>>)?=(?!=)", after)) or after.startswith(("++", "--"))
                 or before.endswith(("++", "--")) or re.search(r"\bsizeof$", before) is not None
                 or (before.endswith("&") and not before.endswith("&&") and
                     not re.search(r"[\w)\]]\s*&$", lit[max(0, m.start() - 12):m.start()])))
        for k in range(1, len(parts)):
            is_full = k == len(parts) - 1
            if not is_full and not lit[ends[k]:base + parts[k + 1].start()].lstrip().startswith("-"):
                continue                       # `a->b.c`: `a->b` is a member, its address is computed, not read
            name = re.sub(r"\s+", "", lit[m.start():ends[k]])
            found.setdefault(name, []).append((m.start(), ends[k], is_full and write))
    for m in LVALUE_MACRO_RE.finditer(lit, src.open + 1, src.close):
        fields = LVALUE_MACROS[m.group(1)][2]
        for name, occ in found.items():
            if re.search(r"(?:->|\.)(\w+)$", name).group(1) in fields:
                occ.append((m.start(), m.end(), True))
    return found


def rereads(src):
    """[Variant] caching each field chain read at least twice."""
    out = []
    chains = field_chains(src)
    blocks = _blocks(src)
    for n, (name, occ) in enumerate(sorted(chains.items(), key=lambda kv: min(o[0] for o in kv[1]))):
        reads = sorted((s, e) for s, e, w in occ if not w)
        if len(reads) < 2:
            continue
        lo, hi = reads[0][0], reads[-1][1]
        if any(lo < s < hi for s, e, w in occ if w) or has_call(src, lo, hi):
            continue                           # a store to it or a call between the reads: caching would change what is read
        lines = [src.line_of(s) for s, _ in reads]
        block = min((b for b in blocks if all(b[0] < s and e < b[1] for s, e in reads)), key=lambda b: b[1] - b[0])
        at = _insertion_point(src, blocks, block, reads[0][0])
        if at is not None and at < _declarations_end(src):
            at = None                          # the first read is in a declaration's initialiser
        if at is None:
            out.append(Variant("reread", f"reread `{name}` x{len(reads)}", reads[0][0], None, True, lines))
            continue
        var, top = f"{HOIST_PREFIX}{n}", _declarations_end(src)
        # the assignment goes first in the list: at one index the later insertion lands in front (see `apply_edits`)
        edits = [(at, at, f"{var} = {name}; "), (top, top, f" __typeof__({name}) {var};")] + [(s, e, var) for s, e in reads]
        out.append(Variant("reread", f"reread `{name}` x{len(reads)} cached in a new local of the field's own type", reads[0][0], edits, True, lines))
    return out


CALL_RE = re.compile(r"(?<![\w.>])(?!(?:if|while|for|switch|return|sizeof)\b)([A-Za-z_]\w*)\s*\(")


def has_call(src, lo, hi):
    """True if the text between `lo` and `hi` has a function call: an identifier followed by `(` that is no keyword and
    no ALL-CAPS macro (`PS1_P(T, v)`, `SCRATCHPAD(off)`: a macro of the repo's conventions is no call)."""
    return any(not re.fullmatch(r"[A-Z][A-Z0-9_]*", m.group(1)) for m in CALL_RE.finditer(src.lit, lo, hi))


DECL_STMT_RE = re.compile(r"(?:(?:register|static|const|volatile|auto|struct|union|enum|unsigned|signed)\s+)*"
                          r"[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)*[\s*]+\(?\**[A-Za-z_]\w*\s*(?:=(?!=)|;|\[|,|\))")
NOT_DECL = {"return", "goto", "case", "else", "do", "sizeof", "default", "break", "continue", "typedef"}


def _declarations_end(src):
    """The index just past the last declaration of the function's leading declaration section (just past its `{` if
    there is none): where a declaration of a new local may go."""
    end = src.open + 1
    for s, e, t in src.stmts:
        if s <= src.open or t != ";":
            if s > src.open and t != ";":
                break
            continue
        text = src.lit[s:e]
        first = IDENT_RE.match(text)
        if first and first.group(0) not in NOT_DECL and DECL_STMT_RE.match(text):
            end = e
        else:
            break
    return end


def _blocks(src):
    """[(open, close)] of every brace block inside the function (the function's own included)."""
    stack, out = [], []
    for i in range(src.open, src.close + 1):
        c = src.lit[i]
        if c == "{":
            stack.append(i)
        elif c == "}" and stack:
            out.append((stack.pop(), i))
    return out


def _insertion_point(src, blocks, block, pos):
    """The index in front of the statement of `block` (its own level) that holds `pos`, where a declaration can go; None for
    an `else` body or when the statement cannot be found. A statement nested in `block` stands for its outermost header
    (`if (...) {` ...). A `case`/`default`/label prefix is skipped."""
    def enclosing(p):
        inside = [b for b in blocks if b[0] < p < b[1]]
        return min(inside, key=lambda b: b[1] - b[0])

    def header_start(b):
        """Start of the statement whose `{` opens block `b`, or the `{` itself for a bare block."""
        return next((s for s, e, t in src.stmts if t == "{" and e == b[0]), b[0])

    st = src.statement_at(pos)
    if st is None:
        return None
    cur, start = enclosing(st[0]), st[0]
    while cur != block:
        start = header_start(cur)
        cur = enclosing(start)
    text = src.lit
    while True:
        m = re.match(r"\s*(?:case\b[^:;{}]*|default|[A-Za-z_]\w*)\s*:(?!:)", text[start:start + 200])
        if not m:
            break
        start += m.end()
    start += len(text[start:]) - len(text[start:].lstrip())
    if re.match(r"else\b", text[start:start + 5]):
        return None
    return start


def variants_for(src, char_unsigned):
    return narrow_locals(src, char_unsigned) + narrow_masks_and_casts(src) + rereads(src)


# --- compiling and comparing --------------------------------------------------------------------------

def compile_variant(root, unit, comp, text, work, name):
    """Compile `text` as the unit's file into `work/name.o`; returns the path. The real directory is `-iquote`d. A
    supplied compilation context (`prepare_job(comp=...)`, tools/namepreflight.py's BASE context) may carry
    `comp["_redefine"]` ({name in the text: name in this checkout's expected objects}): the object's symbols are then
    renamed with objcopy after the compile, the only adaptation made to that context's code."""
    src_dir = (Path(root) / unit["source"]).parent
    c_file = Path(work) / (name + ".c")
    c_file.write_text(text, **decompile_text_kw())
    out = Path(work) / (name + ".o")
    try:
        gprobe.compile_c(root, c_file, comp, comp["g"], out, ("-iquote", str(src_dir)))
    except gprobe.ProbeError as e:
        raise LintError(str(e)) from e
    ren = comp.get("_redefine")
    if ren:
        table = Path(work) / (name + ".redefine")
        table.write_text("".join(f"{a} {b}\n" for a, b in sorted(ren.items()) if a != b))
        r = subprocess.run([f"{configure.TOOLS}objcopy", f"--redefine-syms={table}", str(out)], capture_output=True, text=True)
        if r.returncode:
            raise LintError(f"objcopy --redefine-syms on {out.name} failed: {(r.stderr or r.stdout).strip()}")
    return out


def decompile_text_kw():
    return {"encoding": decompile.ENCODING[0], "errors": decompile.ENCODING[1]}


def compare(root, func, obj, target, elf, original):
    """(score, differing lines, size) of `func` in `obj` against the expected object."""
    score, n, _, size = diff.diff_function(root, func, obj, target, None, None, False, elf, original)
    return score, n, size


def function_size(obj, func):
    return diff.function_table(obj)[func][1]


# --- driving it ---------------------------------------------------------------------------------------

def unit_for(root, func, unit_name):
    return diff.resolve(root, func, unit_name)


def check_tier(root, unit, func, comp):
    """The function's tier in its file: 'matching', 'functional' or 'asm' (tools/progress.py)."""
    tiers = progress.classify_source(unit["source"], configure.cpp_flags(comp, comp["g"]), root)
    return tiers.get(func)


class Job:
    """One function to lint: its unit, source text and the variants found."""

    whole_error = None                                # the message of a compile error in the first, whole-set probe
    fakematch = None                                  # the FAKEMATCH marker's classes, when the function has one

    def __init__(self, root, unit, func):
        self.root, self.unit, self.func = root, unit, func
        self.obj_func = func                          # the function's name in the compiled object (prepare_job(obj_func=))
        self.comp = m2ctx.unit_compiler(unit["name"], source=unit["source"])
        self.note = None
        self.src = None
        self.variants = []
        self.results = []
        self.error = False

    def fail(self, message):
        self.note, self.error = f"error: {message}", True


def prepare_job(root, unit, func, text=None, comp=None, obj_func=None):
    """TEXT (m7-retrotool1, tools/namepreflight.py --manifest --formlint): lint this text as the unit's file in place of the
    file on disk; its tier is then read from the text, not from the build. COMP (m7-retrotool1fix, review P2 #3): compile in
    these settings instead of this checkout's (another revision's compilers.yaml, include tree and `-iquote` directory;
    `_redefine` renames the object's symbols, `compile_variant`); OBJ_FUNC: FUNC's name in that object (and in the expected
    one) when the text spells it otherwise."""
    job = Job(root, unit, func)
    if comp is not None:
        job.comp = comp
    if obj_func:
        job.obj_func = obj_func
    try:
        return _prepare_job(job, root, unit, func, text)
    except LintError as e:
        job.fail(str(e))
        return job


def text_tier(text, func):
    """'matching', 'functional', 'asm' or None for FUNC in TEXT, read without the build (devicelint's matching-build text: a body
    under `#ifdef NON_MATCHING` is blanked there, so a C body it still sees is MATCHING)."""
    if func in devicelint.Src(text).funcs:
        return "matching"
    if re.search(rf"^[ \t]*(?:[A-Za-z_]\w*[ \t*]+)+{re.escape(func)}\s*\([^;{{}}]*\)\s*\{{", text, re.M):
        return "functional"
    if re.search(rf"\bINCLUDE_ASM\s*\([^)]*\b{re.escape(func)}\s*\)", text):
        return "asm"
    return None


def _prepare_job(job, root, unit, func, text=None):
    tier = check_tier(root, unit, func, job.comp) if text is None else text_tier(text, func)
    if tier != "matching":
        what = {"functional": "FUNCTIONAL (`#ifdef NON_MATCHING`)", "asm": "still INCLUDE_ASM", None: "not found in the file"}[tier]
        job.note = f"{func} is {what}: skipped"
        return job
    if text is None:
        text = (Path(root) / unit["source"]).read_text(**decompile_text_kw())
    classes = fakematch.marked(text).get(func)
    if classes is not None:
        # FAKEMATCH: plain C with a marked style device; the plain-form checks still apply, an invalid marker is an error.
        bad = [c for c in classes if c not in fakematch.ALLOWED] or (["(none)"] if not classes else [])
        if bad:
            job.fail(f"FAKEMATCH marker with an excluded or unknown class {', '.join(bad)} (tools/fakematch.py): the function stays FUNCTIONAL")
            return job
        job.fakematch = classes
    findings = devicelint.ruled_form_findings(text, func, classes or [])
    if findings:
        job.fail("; ".join(f"line {line}: [{rule}] {message}" for line, _, rule, message in findings))
        return job
    job.src = Source(text, func)
    job.variants = variants_for(job.src, job.comp.get("char") == "unsigned")
    return job


def _compile_only(args):
    root, unit, comp, text, work, name = args
    try:
        return str(compile_variant(root, unit, comp, text, work, name))
    except LintError as e:
        return LintError(str(e))


def _judge(args):
    """A pool worker: the function in object `obj` against the expected object. Returns a dict."""
    root, func, obj, target, elf, original, base_bytes, base_obj = args
    try:
        return _judge_object(root, func, Path(obj), target, elf, original, base_bytes, base_obj)
    except Exception as e:  # noqa: BLE001  (one variant's failure must not end the run)
        return {"status": "error", "message": f"{type(e).__name__}: {e}"[:300]}


def outside_changes(base_obj, obj, func):
    """What the variant object `obj` changes outside `func` against the baseline `base_obj`: the other functions, the data
    symbols, the allocated data sections and their relocations (gprobe's reading). A short text, "" if nothing."""
    others = [f for f in diff.function_table(base_obj) if f != func]
    found = gprobe.compare(base_obj, obj, others, "baseline", "variant")
    if not found:
        return ""
    names = ", ".join(f"{f.kind} {f.name}" for f in found[:3]) + (f" (+{len(found) - 3} more)" if len(found) > 3 else "")
    return names


def _judge_object(root, func, obj, target, elf, original, base_bytes, base_obj=None):
    if base_bytes is not None and obj.read_bytes() == base_bytes:
        return {"status": "match", "lines": 0, "size": None}
    try:
        score, n, size = compare(root, func, obj, target, elf, original)
    except diff.DiffError as e:
        return {"status": "error", "message": f"the object cannot be compared: {e}"}
    if not score and not n and not size:
        # The function compares equal, but `diff_function` looks at that function only: a variant that changes a static
        # initialiser, a string or a table changes the program all the same (review r1 P1)
        if base_obj is not None:
            try:
                changed = outside_changes(base_obj, obj, func)
            except (gprobe.ProbeError, diff.DiffError, OSError, KeyError) as e:
                return {"status": "error", "message": f"the data of the variant cannot be compared: {e}"}
            if changed:
                return {"status": "needed", "lines": 0, "score": 0, "size": None, "data": changed}
        return {"status": "match", "lines": 0, "size": None}
    expected = diff.alias_extents(diff.function_table(obj), diff.function_table(target))[func][1]   # ([M42]: a host with its alias)
    return {"status": "needed", "lines": n, "score": score,
            "size": [expected, function_size(obj, func)] if size else None}


def _work(args):
    """A pool worker: compile one variant of a file, then `_judge` it. A compile failure is an `error` result."""
    root, unit, comp, func, text, work, name, target, elf, original, base_bytes, base_obj = args
    try:
        obj = _compile_only((root, unit, comp, text, work, name))
    except Exception as e:  # noqa: BLE001
        return {"status": "error", "message": f"{type(e).__name__}: {e}"[:300]}
    if isinstance(obj, LintError):
        lines = [l for l in str(obj).strip().splitlines() if l.strip()]
        first = next((l for l in lines if "error" in l.lower()), lines[-1] if lines else "compile failed")
        return {"status": "error", "message": first.split("formlint-", 1)[-1][:300]}
    return _judge((root, func, obj, target, elf, original, base_bytes, base_obj))


def edits_clash(a, b):
    """True if two variants' edit lists touch the same text (overlapping ranges, or an insertion inside a replaced range)."""
    return any(s1 < e2 and s2 < e1 for s1, e1, _ in a for s2, e2, _ in b)


def _combine(args):
    """A pool worker: which of a function's individually matching variants can be applied together. `cands` are
    [(index, edits)] in priority order. One set is built: the candidates that clash with an earlier one are left out (an
    alternative to it), the rest are added greedily, each kept only if the whole set so far still compiles and matches; the
    final set was compiled as a whole by its last addition, and it is the only thing claimed. Returns {index: True if it is
    in that set, False if it matches alone only (it changes the code together with the set), "alternative" if it clashes with
    a variant that came first, or the `error` result of a combined compile or comparison that failed}. A compile or
    comparison error of the first, whole-set probe is kept under the key `None` whatever the greedy pass finds after it: the
    greedy probes are other sets, and an earlier candidate dropped for changing the code may hide the error from them."""
    root, unit, comp, func, text, work, name, cands, target, elf, original, base_bytes, base_obj = args
    verdict, count = {}, 0

    def probe(edit_lists):
        nonlocal count
        count += 1
        return _work((root, unit, comp, func, apply_edits(text, [e for el in edit_lists for e in el]), work,
                      f"{name}_{count}", target, elf, original, base_bytes, base_obj))
    chosen = []
    for i, edits in cands:
        if any(edits_clash(edits, m) for _, m in chosen):
            verdict[i] = "alternative"
        else:
            chosen.append((i, edits))
    res = probe([e for _, e in chosen]) if len(chosen) > 1 else {"status": "match"}
    if res["status"] == "match":
        verdict.update({i: True for i, _ in chosen})
        return verdict
    if res["status"] == "error":
        verdict[None] = res
    members = []
    for i, edits in chosen:
        res = probe([e for _, e in members] + [edits])
        if res["status"] == "match":
            members.append((i, edits))
            verdict[i] = True
        else:
            verdict[i] = res if res["status"] == "error" else False
    return verdict


def no_elf_hint(root, path):
    """The baseline error's hint for a unit that has no linked ELF (`path`: where it is built, None if unknown): the comparison
    was by symbol name, so C that reaches a global by its literal address (or through another symbol) cannot match the
    original's relocation, although the real build is byte-identical (m7-formview1: three st00 functions in a job that ran
    `make expected` without `ninja`)."""
    if path is not None:
        path = Path(path)
        rel = path.relative_to(root).as_posix() if path.is_absolute() and path.is_relative_to(root) else path.as_posix()
    what = f"`{rel}` is not built" if path is not None else "there is none in the build tree"
    build = f"`ninja {rel}`" if path is not None else "`ninja`"
    return (f"; the unit has no linked ELF ({what}), so relocations were compared by symbol name, not by address: a literal "
            f"address or another symbol's offset cannot match the original's symbol that way ({build} before formlint, or pass "
            f"--elf with a current link)")


def run_jobs(root, jobs_list, nproc, elf_override=None):
    """Compile and compare every variant of every job in a pool of `nproc` processes (fork: no module is re-imported);
    fills `job.results`. The file's own text is compiled first and the function in it must match. `elf_override` is a
    linked ELF the caller vouches for as current (tools/diff.py's `current_linked_elf` would give None for a stale one): it
    resolves the relocations to addresses exactly as `swarm.sh check` does with its private relink."""
    todo = [j for j in jobs_list if not j.note]
    if not todo:
        return jobs_list
    ctx = multiprocessing.get_context("fork")
    units = {j.unit["name"]: j.unit for j in todo}

    stale = set()                                                              # units whose shared ELF is out of date
    unlinked = {}                                                              # units with no linked ELF at all: {name: its path}

    def unit_context(u):
        target = diff.check_objects(root, u, False, built=False)[1]          # these ask `ninja -n`: slow, so in threads
        elf = elf_override or diff.current_linked_elf(root, u)
        if not elf and diff.linked_elf(root, u):
            stale.add(u["name"])
        elif not elf:                                                          # e.g. a job that ran `make expected` and no `ninja`
            unlinked[u["name"]] = diff.linked_elf_path(root, u)
        return target, elf, diff.original_symbols(root, u) if elf else None
    with concurrent.futures.ThreadPoolExecutor(max_workers=min(nproc, len(units))) as threads:
        ctxs = dict(zip(units, threads.map(unit_context, units.values())))
    with tempfile.TemporaryDirectory(prefix="formlint-") as work, \
            concurrent.futures.ProcessPoolExecutor(max_workers=nproc, mp_context=ctx) as pool:
        base = {}
        for job in todo:
            key = job.unit["source"]
            if key not in base:
                base[key] = pool.submit(_compile_only, (root, job.unit, job.comp, job.src.text, work, f"base{len(base)}"))
        base_bytes = {}
        for key, fut in base.items():
            obj = fut.result()
            base_bytes[key] = None if isinstance(obj, LintError) else Path(obj).read_bytes()
            base[key] = obj
        pending = []
        for n, job in enumerate(todo):
            target, elf, original = ctxs[job.unit["name"]]
            obj = base[job.unit["source"]]
            if isinstance(obj, LintError):
                job.fail(f"the file does not compile: {str(obj).strip().splitlines()[-1] if str(obj).strip() else ''}")
                continue
            pending.append((job, None, pool.submit(_judge, (root, job.obj_func, obj, target, elf, original, None, None))))
            for k, v in enumerate(job.variants):
                if v.edits is None:
                    continue
                args = (root, job.unit, job.comp, job.obj_func, apply_edits(job.src.text, v.edits), work, f"v{n}_{k}", target,
                        elf, original, base_bytes[job.unit["source"]], obj)
                pending.append((job, v, pool.submit(_work, args)))
        for job, v, fut in pending:
            res = fut.result()
            if v is None:
                if res["status"] != "match":
                    why = res.get("message") or f"{res.get('lines')} differing lines"
                    hint = (f"; the unit's linked ELF is out of date, so relocations were compared by symbol name, not by address "
                            f"(`ninja` it, or pass --elf with a current link: a worker tree's build is stale by design)"
                            if job.unit["name"] in stale else no_elf_hint(root, unlinked[job.unit["name"]])
                            if job.unit["name"] in unlinked else "")
                    job.fail(f"the baseline does not match in the scratch compile ({why}): `ninja` and "
                             f"`tools/diff.py {job.func}` first{hint}")
            else:
                job.results.append((v, res))
        # every variant that matches alone is also tried together with the others of its function: a few that each
        # match change the register allocation or the frame once applied together (review: lane4's st1a func_80126914)
        combos = []
        for n, job in enumerate(todo):
            if job.error:
                continue
            target, elf, original = ctxs[job.unit["name"]]
            cands = [(k, v.edits) for k, (v, res) in enumerate(job.results) if res["status"] == "match" and v.edits]
            cands.sort(key=lambda c: (not job.results[c[0]][0].gate, job.results[c[0]][0].pos))
            if len(cands) > 1:
                args = (root, job.unit, job.comp, job.obj_func, job.src.text, work, f"c{n}", cands, target, elf, original,
                        base_bytes[job.unit["source"]], base[job.unit["source"]])
                combos.append((job, pool.submit(_combine, args)))
        for job, fut in combos:
            try:
                verdict = fut.result()
            except Exception as e:  # noqa: BLE001
                verdict = {}
                job.error = True
                job.results = [(v, res) if res["status"] != "match" else
                               (v, {"status": "error", "message": f"the combined compile failed: {type(e).__name__}: {e}"[:200]})
                               for v, res in job.results]
            whole = verdict.pop(None, None)
            if whole:                                                  # the whole set did not compile: exit 2 whatever follows
                job.error, job.whole_error = True, whole["message"]
            for k, ok in verdict.items():
                if ok is True:
                    continue
                if isinstance(ok, dict):                               # a combined compile or comparison failed: not a verdict
                    job.results[k] = (job.results[k][0], ok)
                    job.error = job.error or ok["status"] == "error"
                elif ok == "alternative":
                    job.results[k] = (job.results[k][0], {"status": "alternative"})
                else:
                    job.results[k] = (job.results[k][0], {"status": "alone"})
    return jobs_list


def render(job, all_contexts, baseline=None, head=None):
    """(lines, findings count) for a job's report. `baseline` (a range, user 2026-11-26 "Baseline them"): a finding of master's census
    (`config/lint_baseline/`) on a body that is unchanged or a proven rename (`head`: the checked revision; tools/lint_accepted.py)
    is printed with `BASELINE (<id>)` and not counted."""
    out = []

    def taken(rule, text):
        if baseline is None:
            return None
        return baseline.match("formlint", rule, job.unit["source"], job.func, text, job.src.text, head)
    uname = job.unit["name"]
    if job.note:
        return [f"formlint: {job.func} ({uname}): {job.note}"], 0
    plain = needed_nocomment = 0
    rows = []
    for v in job.variants:
        if v.edits is None:
            rows.append((v, {"status": "skip", "message": "no place for a cached local before its first read"}))
    rows += job.results
    rows.sort(key=lambda r: r[0].pos)
    for v, res in rows:
        line = job.src.line_of(v.pos)
        where = f"{job.unit['source']}:{line}"
        lines = v.lines or [line]
        st = res["status"]
        if st == "match":
            need = v.gate or all_contexts
            bid = taken("PLAIN MATCHES", f"{v.desc}: apply it") if need else None
            plain += need and not bid
            tag = "PLAIN MATCHES" + ("" if need else " (expression)")
            out.append(f"  {'BASELINE (' + bid + '): ' if bid else ''}{tag:<14} {where}  {v.desc}: " + ("apply it" if need else "optional")
                       + (" (check that nothing stores to it between the reads; the local must be NEW and have exactly the field's type: "
                          "a u8 or s32 local for an s8 field, or reusing a local, can change the code)" if v.kind == "reread" else ""))
        elif st == "needed":
            commented = job.src.comment_near(lines)
            detail = f"{res['lines']} differing line{'s' if res['lines'] != 1 else ''}"
            if res.get("data"):
                detail = f"changes data outside the function ({res['data']})"
            if res["size"]:
                detail += f", size {res['size'][0]} -> {res['size'][1]} B"
            need = v.gate or all_contexts
            bid = taken("NEEDED without a comment", f"{v.desc}: {detail}") if need and not commented else None
            if need and not commented and not bid:
                needed_nocomment += 1
            tag = "NEEDED" + ("" if need else " (expression)")
            out.append(f"  {'BASELINE (' + bid + '): ' if bid else ''}{tag:<14} {where}  {v.desc}: {detail}; comment: "
                       + ("yes" if commented else ("NO" if need else "no, none required")))
        elif st == "alone":
            out.append(f"  ALONE ONLY     {where}  {v.desc}: matches on its own, not together with the other matching "
                       f"variants of the function (register allocation or frame changes): not a PLAIN claim")
        elif st == "alternative":
            out.append(f"  ALTERNATIVE    {where}  {v.desc}: matches on its own, but changes the same text as another matching "
                       f"variant of the function that comes first: not a PLAIN claim")
        elif st == "skip":
            out.append(f"  NOT GENERATED  {where}  {v.desc}: {res['message']}")
        else:
            out.append(f"  NOT TESTED     {where}  {v.desc}: {res['message']}")
    if job.whole_error:
        out.append(f"  NOT TESTED     (all the matching variants together): {job.whole_error}")
    head = (f"formlint: {job.func} ({uname}){' FAKEMATCH(' + ', '.join(job.fakematch) + ')' if job.fakematch else ''}: "
            f"{len(job.variants)} variants, {plain} PLAIN MATCHES, {needed_nocomment} NEEDED without a comment")
    return [head] + out, plain + needed_nocomment


def json_job(job, all_contexts):
    out = {"function": job.func, "unit": job.unit["name"], "note": job.note, "variants": []}
    if job.whole_error:
        out["whole_set_error"] = job.whole_error
    if job.src:
        for v, res in sorted(job.results, key=lambda r: r[0].pos):
            line = job.src.line_of(v.pos)
            item = {"kind": v.kind, "what": v.desc, "line": line, "file": job.unit["source"], "result": res["status"]}
            item["gate"] = bool(v.gate or all_contexts)
            if res["status"] == "needed":
                item.update(lines=res["lines"], size=res["size"], comment=job.src.comment_near(v.lines or [line]))
                if res.get("data"):
                    item["data"] = res["data"]
            elif res["status"] == "error":
                item["message"] = res["message"]
            out["variants"].append(item)
    return out


# --- --range ------------------------------------------------------------------------------------------

def git(root, *args):
    r = subprocess.run(["git", *args], cwd=root, capture_output=True, text=True)
    if r.returncode:
        raise LintError(f"git {' '.join(args)}: {r.stderr.strip()}")
    return r.stdout


def functions_changed(root, base, head):
    """[(source path, function)] of the MATCHING functions of the C files changed between `base` and `head` (None: the
    working tree) whose definition is new or differs from the one at `base`, or whose `INCLUDE_ASM` at `base` is gone (a promotion
    with the body unchanged)."""
    from rangebase import comparison_base
    base = comparison_base(root, base, head or "HEAD")
    names = git(root, "diff", "--name-only", base, *( [head] if head else [] ), "--", "src").split()
    units = {u["source"]: u for u in diff.load_units(root) if u["source"]}
    found = []
    cuts = filecut.cut_texts(lambda *c: git(root, *c), base, head,
                             None if head else lambda p: (Path(root) / p).read_text(**decompile_text_kw()))
    for path in names:
        if path not in units or not (Path(root) / path).is_file():
            continue
        if head:
            now = git(root, "show", f"{head}:{path}")
            if (Path(root) / path).read_text(**decompile_text_kw()) != now:
                raise LintError(f"{path} in the working tree is not the one at {head}: use a worktree at {head}")
        else:
            now = (Path(root) / path).read_text(**decompile_text_kw())
        try:
            before = git(root, "show", f"{base}:{path}")
        except LintError:
            before = cuts.get(path, (None, ""))[1]       # a file cut out of another: its moved functions are not new
        comp = m2ctx.unit_compiler(units[path]["name"], source=path)
        tiers = progress.classify_source(path, configure.cpp_flags(comp, comp["g"]), root)
        old_lit = decompile.scan_source(before)[1] if before else ""
        now_lit = decompile.scan_source(now)[1]
        old_marks, new_marks = fakematch.marked(before), fakematch.marked(now)
        for func, tier in tiers.items():
            if tier != "matching":
                continue
            try:
                new_def = find_definition(blank_directives(now_lit)[0], func)
                old_def = find_definition(blank_directives(old_lit)[0], func) if before else None
            except LintError:
                continue
            if new_def is None:
                continue
            # a function whose INCLUDE_ASM went away is promoted even with its body unchanged (a FAKEMATCH, user 2026-11-16)
            promoted = re.search(r"INCLUDE_ASM\([^;]*,\s*%s\s*\)" % re.escape(func), before) is not None
            if (old_def is None or promoted or old_marks.get(func) != new_marks.get(func)
                    or before[old_def[0]:old_def[2] + 1] != now[new_def[0]:new_def[2] + 1]):
                found.append((path, func))
    return found, units


def working_head(root, paths):
    """`HEAD` when every one of `paths` in the working tree is the file at HEAD (a committed range: a rename can be proved against
    it), else None (only an unchanged body then matches the baseline)."""
    for p in set(paths):
        try:
            if (Path(root) / p).read_text(**decompile_text_kw()) != git(root, "show", f"HEAD:{p}"):
                return None
        except (LintError, OSError):
            return None
    return "HEAD"


# --- the command line ---------------------------------------------------------------------------------

def main(argv=None, root=ROOT):
    ap = argparse.ArgumentParser(description="Plain-form check of MATCHING functions (narrow locals, masks, casts, rereads).")
    ap.add_argument("func", nargs="?")
    ap.add_argument("--unit", help="unit name from objdiff.json (needed if several units have FUNC)")
    ap.add_argument("--range", nargs="+", metavar=("BASE", "HEAD"), help="every function BASE..HEAD (HEAD: the working tree) "
                    "converts or changes")
    ap.add_argument("--json", action="store_true", help="print the findings as JSON")
    ap.add_argument("-j", "--jobs", type=int, default=DEFAULT_JOBS, help=f"parallel compiles (default {DEFAULT_JOBS}, "
                    f"at most {jobs.PC_JOBS})")
    ap.add_argument("--root", help="the project root to lint (a worktree: its src/, include/, expected/ and objdiff.json; "
                    "the tools run are this checkout's)")
    ap.add_argument("--elf", help="a current linked ELF of the function's unit, for the addresses of the symbols the objects only name "
                    "(what tools/diff.py takes from the build tree when `ninja` has nothing to do for it; a worker tree's is stale, "
                    "so `swarm.sh check` relinks privately: pass that link here). Only with a function, not --range")
    ap.add_argument("--list", action="store_true", help="only list the variants (nothing is compiled or compared)")
    ap.add_argument("--all-contexts", action="store_true",
                    help="a NEEDED mask or cast inside a larger expression needs a comment too")
    args = ap.parse_args(argv)
    if args.root:
        root = Path(args.root).resolve()
    try:
        if bool(args.range) == bool(args.func):
            raise LintError("give a function name or --range BASE [HEAD]")
        if args.range and len(args.range) > 2:
            raise LintError("--range takes BASE and an optional HEAD")
        if args.elf and (args.range or not Path(args.elf).is_file()):
            raise LintError("--elf takes an existing linked ELF and goes with a function name, not --range" if args.range
                            else f"--elf {args.elf}: no such file")
        if not 1 <= args.jobs <= jobs.PC_JOBS:
            raise LintError(f"-j {args.jobs}: 1 to {jobs.PC_JOBS}")
        jlist = []
        if args.range:
            pairs, units = functions_changed(root, args.range[0], args.range[1] if len(args.range) > 1 else None)
            for path, func in pairs:
                jlist.append(prepare_job(root, units[path], func))
        else:
            unit = unit_for(root, args.func, args.unit)
            jlist.append(prepare_job(root, unit, args.func))
        if args.list:
            for job in jlist:
                print(job.note or f"formlint: {job.func} ({job.unit['name']}): {len(job.variants)} variants")
                for v in job.variants:
                    print(f"  {v.kind:<7} {job.unit['source']}:{job.src.line_of(v.pos)}  {v.desc}"
                          + ("" if v.edits is not None else "  (no insertion point)"))
            return 0
        run_jobs(root, jlist, args.jobs, args.elf)
    except (LintError, diff.DiffError, decompile.DecompError, m2ctx.CtxError, progress.ScanError) as e:
        print(f"formlint: error: {e}", file=sys.stderr)
        return 2
    status = 0
    reports = []
    baseline, head = None, None
    if args.range:
        import lint_accepted
        baseline = lint_accepted.Baseline(root=str(root))
        head = args.range[1] if len(args.range) > 1 else working_head(root, [j.unit["source"] for j in jlist])
    for job in jlist:
        try:
            lines, bad = render(job, args.all_contexts, baseline, head)
        except Exception as e:  # noqa: BLE001  (a baseline list it cannot load: lint_accepted.LoadError)
            if type(e).__name__ != "LoadError":
                raise
            print(f"formlint: error: {e}", file=sys.stderr)
            return 2
        reports.append((job, lines))
        if job.error:
            status = max(status, 2)
        elif bad:
            status = max(status, 1)
    if args.json:
        print(json.dumps({"status": status, "functions": [json_job(j, args.all_contexts) for j in jlist]}, indent=1))
    else:
        for job, lines in reports:
            print("\n".join(lines))
        if args.range:
            print(f"formlint: {len(jlist)} function{'s' if len(jlist) != 1 else ''} in the range: "
                  + ("clean" if not status else "findings" if status == 1 else "error")
                  + (lint_accepted.skipped_note(baseline.skipped) if baseline is not None else ""))
    return status


if __name__ == "__main__":
    os.nice(NICE)
    sys.exit(main())

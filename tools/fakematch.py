#!/usr/bin/env python3
"""The FAKEMATCH tier: byte-identical C that keeps one marked style device (user ruling 2026-11-16).

    .venv/bin/python tools/fakematch.py [--list] [PATH...]
    .venv/bin/python tools/fakematch.py --check [--range BASE [--head HEAD] [--all-bodies]] [PATH...]

Tiers: ASM -> FUNCTIONAL -> FAKEMATCH -> MATCHING. A FUNCTIONAL body that already builds byte-identical through a refused
device that is only a matter of style may become plain C on the PS1 side, with a marker directly above the definition:

    /* FAKEMATCH(<class>[, <class>...]): <one line: what the device is, and the ruling date that refused it> */

The unchanged-body path removes the `#ifdef NON_MATCHING` / `INCLUDE_ASM` wrapper. Under the 2026-11-18 ruling an edited
FUNCTIONAL body may also be promoted with `/* FAKEMATCH(<class>, edited body): ... */` if its only devices are the named
allowed classes. Record a byte-identical linked comparison in the report and keep the registered functest in either case.
The ruling also admits F1 one-statement `do { S; } while (0);` and F2 D12 identical arms as marked devices.
`tools/progress.py` counts it as FAKEMATCH (apart from MATCHING); `tools/devicelint.py` accepts the
findings of the named classes in it and still flags everything else; an excluded (UB) class is never accepted.

PS1-exact (docs/lane-rules-promotion.md [P21], user TAIL-Q1 (a) 2026-12-15, pilot): a FUNCTIONAL function keeps its clean C under
`#ifdef NON_MATCHING` and holds the refused exact C (an excluded UB form or another refused rule) in that group's `#else` arm, with
`/* PS1EXACT(<rule>): <text> */` directly above it (`ps1exact_problems`: anywhere else the marker is a finding; the function keeps
its functest). Single-body form (user TAIL-Q1b (a) 2026-12-15): where both arms were the same C text, one unconditional
definition with the marker above it. `tools/progress.py` counts it as PS1EXACT; `tools/devicelint.py` does not lint the marked arm as MATCHING.

`--list` prints one line per marker (file:line, function, classes). `--check` checks every marker of the files (default
src/main, src/ovl, src/logo): a known class, no excluded class, a definition right below it, and a one-line text. It also checks
that the marked function's body holds no excluded UB-class form (a cast word read or store over narrower fields: D14's +0x15C casts, D16's
cast stores and the `cast-read` reads, found by tools/devicelint.py's own walk, `source_ub_sites`; the record layouts come from the working
tree's include/, with --range from the --head revision's include/). It checks the body in range mode only (m7-retrolint1,
fixed by m7-retrolint1fix), and there only for the marked functions the range adds or changes (definition, wrapper or marker
differs from BASE's same file, or the file is new; m7-fmrange1: no finding on a body the range leaves alone; `--all-bodies` judges
every marked function; a range that changes a rule file prints a note, not a finding): without the edited-body modifier, the marked definition must be the FUNCTIONAL one the
promotion replaced (normally the `#ifdef NON_MATCHING` one), token for token
with comments removed (a lexer that keeps string/character literals and directive literals as written). The history of the file is
walked back commit by commit (git's simplified history, so a lane's own commits) to the promotion; in each parent the function is
found by name, else by its place among the file's definitions (a rename in the same commit as a body change is still seen), and a
move to another file is followed. The edited-body modifier must be present at promotion and retained. Later revisions are
checked against the promoted body in either path. A later `[sym]` commit's consistent one-to-one rename of default names (`func_`/`D_`/`var_`/`temp_`/`spNN`/
`argN`/`unkNN`/`fNN`) into names that are neither default names nor symbols the file already has is applied before the comparison.
Ruling 18 (user 2026-11-21 02:20, #18; rulings 8/9 extended): such a rename may also re-rename an already-named global or function
when config/symbols shows the same address under both names (the old name before the commit, the new name after it, the old row
gone); PS1 bytes are unchanged and the function stays FAKEMATCH. A non-default name without that symbol proof stays a change.
FMLOC-Q1 (a) (user 2026-12-07 23:2x): such a [sym] commit may also give the function's own NON-default locals and parameters new
names (local_renamable): the old name a parameter or block-scope local the function declares, the new one declared at exactly the same
token positions in the new body (in both revisions), consistent one-to-one over the whole function (two locals may swap names), the
new name no C keyword or base type, no default name, no file-scope symbol, macro or type the unit's scope declares (declared_at,
parent and commit) and no symbol row; a member, tag or typedef role inside the function's own preprocessed definition still refuses
it (sym_shared_names), and so does a preprocessed definition (PS1 or PC view, old or new) that cannot be obtained or does not follow
the map at every token, macro-expanded references included (m7-fmloc1fix1). A declaration the reader cannot attribute to the
function (a function-pointer declarator, a block `extern`) keeps the old rules (fail closed); globals, callees, fields and types are
never admitted by this path. The FAKEMATCH marker text is not compared: a marker that names the new local passes (edited in its own
commit: a commit that edits marker and body together stays a marker-body finding), and a stale old name in it is left to review
(not reported).
Every name and address lookup is keyed by the unit's scope (m7-fmscope1: src/ovl/<overlay>/, src/main, src/logo; an overlay
also sees main): its own symbol file and main's, declarations in its own sources and the headers it sees, file moves within the
scope (an include/ovl/ header counts for main and LOGO too only when they include it); stage overlays share addresses, so another
overlay's function never proves or breaks a rename. A [sym] callee or global rename needs positive evidence in that scope: the
old and new names' addresses (a symbol row, or the address a default name spells) both known and equal. The function's own [sym]
renames pass the same checks at the commit that made them; it may return to a default spelling only when that spelling's address
is its old name's own symbol row there (m7-fmscope1fix).
A changed declaration or statement, a promotion straight from INCLUDE_ASM and a lineage
that cannot be traced through a parent are findings. A post-promotion swap of PC-side macros is allowed when the PS1
preprocessor emits identical function tokens before and after the swap (user 2026-11-19). Standalone PS1_RESIDUE statements
may be inserted when the normally linked PS1 function bytes are identical to those of the editing commit's parent
(user 2026-11-28 H-Q1). A shared-header or unit-local member rename may also account
for a post-promotion edit, proven rename-only (user 2026-11-19 21:05; m7-renamefm1fix6): the changed headers are the old text with
identifiers replaced (the map M), and the old unit's whole PS1-preprocessed token list with M applied to every token is the new one;
M's new names are fresh in the old unit, its old names gone from the new one, and each is a member, tag or typedef name (a
one-element pad `x[1]` may become the scalar `y`, its `->x[0]` uses `y`).
A `symbol-view` marker (user ruling 2026-12-02, FP7-Q1) is held to its conditions in both modes (`symbol_view_problems`): its text
names the word's own symbol and the neighbour's typed access (`D_800C1C30 reached as D_800C1C24[0].round`), both symbols have a
known address in the unit's scope and no asm label, the access lands on the word with the word's own declared type (size and
sign read from the declarations and their typedef chains; what is not resolved is refused), a comment at the view's declaration
cites a function that attests its layout, and the function's body uses the view and never the word's own symbol (one named
exception, `SYMBOL_VIEW_BESIDE`: main Map_draw_tiles, whose marker says `beside its own symbol`).
It also checks the functest rule:
every marked function needs a row in `src/pc/functest/main.c`'s registry (`name`, `<unit>_name` or `main_name`);
without a range, the working tree's markers against the working tree's registry. With `--range BASE [--head HEAD]` (HEAD by
default), every marked function of the HEAD tree against HEAD's registry (a row lost since BASE is named as lost). Exit 0
clean, 1 findings, 2 usage error.
"""
import argparse
import collections
import difflib
import functools
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tempfile
from contextlib import contextmanager
from pathlib import Path

SPLIT = "ps1-split"
SYMBOL_VIEW = "symbol-view"
# The R1/R2 forms a split macro may carry (EXCLUDED names that point to ps1-split in the marker diagnostic).
SPLIT_FORMS = {"D14", "D16", "cast-read", "f15C-union", "unset-local", "wide-store", "incompatible-view", "matrix-padding",
               "partial-field-store"}
# A header registers its split macros in one comment: `/* ps1-split macros: NAME, NAME (user 2026-11-19, R1) */`.
SPLIT_TAG_RE = re.compile(r"ps1-split macros:\s*([A-Z][A-Z0-9_]*(?:\s*,\s*[A-Z][A-Z0-9_]*)*)")

# class: (what it is, the devicelint rule ids a marker of this class accepts)
ALLOWED = {
    "D7": ("a one-use pointer, or a pointer held across calls (D7, refused 2026-10-26 / 11-02; R2 scope 11-11)", {"D7"}),
    "countdown-row": ("the countdown row pointer formed before rand() and read after it (refused 2026-11-07)", {"D7"}),
    "frame-pad": ("a frame-sibling pad local (refused 2026-11-01 / 11-07 outside one same-file sibling)", {"D5", "D6"}),
    "reload-block": ("a `do { } while (0)` reload boundary (refused 2026-11-03)", {"D1"}),
    "F1": ("a one-statement `do { S; } while (0)` boundary (ruling 2026-11-18)", {"F1"}),
    "D12": ("duplicate identical if/else arms (F2, ruling 2026-11-18)", {"D12"}),
    "carry-temp": ("a carry temp across an unrelated store (refused 2026-11-02)", {"D15"}),
    "narrow-latch": ("a register-only s8/u8 0/1 latch (RB1), or a register-only narrow local copy whose value provably fits (P-Q1, 2026-11-29 09:4x); no narrow memory access to the local; test latch transitions or source extremes, including both signs for signed copies", {"D20"}),
    "parked-const": ("a constant parked in a local (refused 2026-11-01)", {"D4"}),
    "param-copy": ("full-width parameter copies, declared first, whose only codegen effect is the prologue's parameter save order "
                   "(user 2026-12-03 OF5-Q1 (b))", set()),
    "F354": ("the F354 early table pointer (refused 2026-11-03)", {"D13"}),
    "addr-across-call": ("a global's or record's address held across a call (refused 2026-11-02 / 11-09)", {"D7"}),
    "volatile": ("a forcing `volatile` (refused 2026-11-03)", {"D3"}),
    "ps1-varargs": ("the PS1-only variadic start in Debug_text_append (user ruling 2026-11-19)", set()),
    # User 2026-11-19 ~21:25 (R1/R2): an access-width UB form (cast-read, wide-store with the PL_WORK +0xC word, the +0x15C
    # f15C cast or union, incompatible-view, matrix-padding, partial-field-store) or an unset local, written through a named
    # macro of the record's header or include/ps1ops.h: the exact access (or the left-out store) on the PS1, defined field
    # accesses (or the value the functest proves) on the PC. The PC never compiles the UB; `make check` proves the PS1 bytes.
    # devicelint's split_sites holds the body to it: no hand cast, unset local or view outside such a macro.
    SPLIT: ("a named ps1-split macro (PS1: the exact access or the left-out store; PC: defined field accesses or the defined "
            "value) for an access-width UB form or an unset local (user ruling 2026-11-19, R1/R2)", set()),
    # User 2026-12-02 FP7-Q1 (b): one word that has its own symbol, reached through the typed real-layout view of the real symbol
    # whose object holds it; the marker names both symbols (symbol_view_problems holds it to the ruling's conditions). No
    # devicelint rule to accept: the overlapping-view rule D8 passes the admitted form by construction (a scalar or `[]` extern
    # inside a neighbour's record is the project's extern form), so a D8 hit in a marked function is another device (a byte
    # pointer from a member, a record extern that begins mid-record) and stays a finding.
    SYMBOL_VIEW: ("a word with its own symbol reached through the typed view of the neighbouring real symbol that holds it; the "
                  "marker names both symbols (user ruling 2026-12-02, FP7-Q1)", set()),
    # User 2026-12-04 MC-Q2: R3's incompatible-call, opened for ONE call: main Map_trigger_lookup's box test, made with the box alone
    # on the PS1 (a1 keeps the address the probe copy left) through the split macro PS1_CALL_STALE_ARG, the address passed on PC.
    # SCOPED holds the class to that function, SCOPED_SPLIT the macro, ONE_CALL the body to one use of it.
    # User 2026-12-12 PROMO-F138-Q1 (a): the mirror, opened for ONE call too: st02 Stg_init_sequence_actor_cd's call of Table_lookup_entry_stage,
    # made on the PS1 with a2 = 0 the callee never reads, through PS1_CALL_EXTRA_ARG (PC: the compatible two-argument call).
    "incompatible-call": ("the one-argument box-test call of main Map_trigger_lookup through PS1_CALL_STALE_ARG (PS1: a0 alone, "
                          "a1 left as the copy set it; PC: the address passed) (user ruling 2026-12-04, MC-Q2; this one call), and "
                          "st02 Stg_init_sequence_actor_cd's call of Table_lookup_entry_stage through PS1_CALL_EXTRA_ARG (PS1: a2 = 0 added; PC: "
                          "the compatible two-argument call) (user ruling 2026-12-12, PROMO-F138-Q1 (a); this one call)", set()),
    # User 2026-12-08 F091-Q1 (b): row views of one table at the original's own relocation targets, for main Moji_build_window_prims
    # alone (SCOPED): gradient columns 1 and 2 through Moji_window_gradients_col1 / Moji_window_gradients_col2 declared u8 [][4] inside Moji_window_gradients.
    "column-view": ("row views (`u8 [][4]` externs) that start inside one table at the original's own relocation targets, read "
                    "for that table's columns (user ruling 2026-12-08, F091-Q1 (b); main Moji_build_window_prims only)", set()),
    "split-sign-extend": ("two shift statements per 16-bit sign extension on s32 locals and the in-loop s16 copy of player->pos2.x "
                          "(user ruling 2026-12-14, HARDHAND1-Q1 (a), st05 St05_test_gate_crossed only)", set()),
    # User 2026-12-13 RULES-Q1 (a): the Stg_launch_from_third_point family (F176 st0a, F188 st0c, F196 st10, F198 st11) copies the
    # rotation onto itself after its last call; the copy emits no code and only keeps the record in s0 for the tail. SCOPED holds
    # the class to that one name (the four overlays' copies); a self-assignment anywhere else stays refused ([M32], devicelint D2).
    "self-assign": ("the rotation copied onto itself after the last call, which keeps the record in s0 (user ruling 2026-12-13, "
                    "RULES-Q1 (a); the four Stg_launch_from_third_point copies only)", {"D2"}),
}
# Classes a ruling grants to named functions only: the class on any other function is a finding.
SCOPED = {"ps1-varargs": {"Debug_text_append"},  # user ruling 2026-11-19 covers the debug formatter alone
          # user ruling 2026-12-04 MC-Q2 and 2026-12-12 PROMO-F138-Q1 (a): one call site each
          "incompatible-call": {"Map_trigger_lookup", "Stg_init_sequence_actor_cd"},
          "column-view": {"Moji_build_window_prims"},  # user ruling 2026-12-08 F091-Q1 (b): this one function
          "split-sign-extend": {"St05_test_gate_crossed"},
          "self-assign": {"Stg_launch_from_third_point"}}  # user ruling 2026-12-13 RULES-Q1 (a): st0a, st0c, st10, st11
# A class a ruling grants to named (source file, function) pairs only (m7-selfassign1fix1): the same function name in any other
# file (another overlay, main), or a check that names no file, is a finding. Paths are repository-relative.
SCOPED_SITES = {"split-sign-extend": {("src/ovl/st05/trial_opening.c", "St05_test_gate_crossed")},
                "self-assign": {(f"src/ovl/{f}", "Stg_launch_from_third_point")  # user ruling 2026-12-13 RULES-Q1 (a)
                                for f in ("st0a/woods_boss.c", "st0c/turning_and_leashed_actors.c", "st10/npcs_and_shooters.c",
                                          "st11/npcs_and_shooters.c")}}
_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# A class a ruling grants for a set number of uses of one macro: {class: {function: (macro, uses)}}; the marked body must hold exactly
# that many.
ONE_CALL = {"incompatible-call": {"Map_trigger_lookup": ("PS1_CALL_STALE_ARG", 1),          # MC-Q2: one call
                                  "Stg_init_sequence_actor_cd": ("PS1_CALL_EXTRA_ARG", 1)}}  # PROMO-F138-Q1 (a): one call


def repo_path(path):
    """PATH as a repository-relative path (`src/ovl/st0a/woods_boss.c`), or None for no path."""
    if not path:
        return None
    p = os.path.normpath(str(path))
    if os.path.isabs(p):
        for root in (_ROOT, os.getcwd()):
            rel = os.path.relpath(p, root)
            if not rel.startswith(".."):
                return rel.replace(os.sep, "/")
        return p.replace(os.sep, "/")
    return p.replace(os.sep, "/")


def scope_problem(cls, func, path=None):
    """A message when an allowed class stands over a function its ruling does not cover, else None. A class of SCOPED_SITES
    needs PATH (the source file, repository-relative or absolute) to be one of its ruling's files."""
    if cls in SCOPED and func is not None and func not in SCOPED[cls]:
        return f"FAKEMATCH({cls}): the class covers only {', '.join(sorted(SCOPED[cls]))}, not {func}"
    if cls in SCOPED_SITES and func is not None:
        where = repo_path(path)
        if (where, func) not in SCOPED_SITES[cls]:
            files = ", ".join(sorted(f for f, n in SCOPED_SITES[cls] if n == func))
            return (f"FAKEMATCH({cls}): the class covers {func} only in {files}, not in "
                    f"{where or 'a file the check does not name'}")
    return None


# Never a FAKEMATCH class: forms a ruling calls UB. Written by hand they stay FUNCTIONAL; the access-width ones and unset-local
# (R1/R2, user 2026-11-19) may go FAKEMATCH(ps1-split) only through a named split macro, never under their own class name.
# The R3 forms (scalar-extern, bound-overrun, overlap, narrow-param, unprototyped-args, incompatible-call) stay refused; the one
# exceptions are incompatible-call for main Map_trigger_lookup's one box-test call (ALLOWED, SCOPED, ONE_CALL; user 2026-12-04 MC-Q2)
# and for st02 Stg_init_sequence_actor_cd's one Table_lookup_entry_stage call (the same three; user 2026-12-12 PROMO-F138-Q1 (a)).
EXCLUDED = {
    "D14": "a cast word store or read at StgRec +0x15C",
    "D16": "a cast word store over narrower fields",
    "cast-read": "a cast word read over halfwords",
    "f15C-union": "the StgRec +0x15C union",
    "scalar-extern": "a scalar extern for an array object",
    "unset-local": "a read of a never-assigned local",
    "bound-overrun": "an index past an array bound",
    "unprototyped-args": "extra arguments through an unprototyped declaration",
    "narrow-param": "a parameter narrower than the callers pass",
    "overlap": "an overlapping object view",
}
# The devicelint rules an excluded class stands for: a marker never accepts these.
EXCLUDED_RULES = {"D14", "D16"}

MARKER_RE = re.compile(r"^[ \t]*/\*[ \t]*FAKEMATCH\(([^)\n]*)\)[ \t]*:(.*?)\*/[ \t]*$", re.M)
# Malformed historical markers still anchor the promoted body; current markers remain one-line only.
HISTORY_MARKER_RE = re.compile(MARKER_RE.pattern, re.M | re.S)
LOOSE_RE = re.compile(r"\bFAKEMATCH\b")
HEADER_NAME_RE = re.compile(r"(\w+)\s*\([^{};]*\)\s*$")
SOURCE_DIRS = ("src/main", "src/ovl", "src/logo")
EDITED_BODY = "edited body"


def parse_classes(text):
    return [c.strip() for c in text.split(",") if c.strip()]


def _markers(text, *, history=False):
    out = []
    pattern = HISTORY_MARKER_RE if history else MARKER_RE
    for m in pattern.finditer(text):
        line = text.count("\n", 0, m.start()) + 1
        rest = text[m.end():]
        stripped = rest.lstrip()
        brace = stripped.find("{")
        semi = stripped.find(";")
        name = None
        if brace >= 0 and (semi < 0 or brace < semi) and not stripped.startswith(("/*", "#")):
            h = HEADER_NAME_RE.search(stripped[:brace])
            if h:
                name = h.group(1)
        out.append((line, name, parse_classes(m.group(1)), m.group(2).strip()))
    return out


def markers(text):
    """[(line, function or None, [device classes], note)] for markers directly above definitions."""
    return [(line, name, [c for c in args if c != EDITED_BODY], note) for line, name, args, note in _markers(text)]


def edited_marker(text, func, *, history=False):
    """Whether the function's marker declares an edited body and names only allowed devices."""
    return any(name == func and len(args) > 1 and args.count(EDITED_BODY) == 1
               and all(c == EDITED_BODY or c in ALLOWED for c in args)
               for _, name, args, _ in _markers(text, history=history))


def marked(text):
    """{function: [classes]} of the markers of a C file's text that stand above a definition."""
    return {name: classes for _, name, classes, _ in markers(text) if name}


# PS1-exact (docs/lane-rules-promotion.md [P21], user TAIL-Q1 (a) 2026-12-15, pilot m7-ps1exact1): a FUNCTIONAL function keeps its
# clean C under `#ifdef NON_MATCHING` and gets the refused exact C in that group's `#else` arm (no INCLUDE_ASM), with one line
# `/* PS1EXACT(<rule>): <note> */` directly above the exact definition. The arm is compiled for the PS1 only.
# Single-body form (user TAIL-Q1b (a) 2026-12-15 23:39): where the two arms were the same C text (the PC build already compiled the
# exact text), the function is one body outside any preprocessor conditional with the marker directly above it, defined once.
PS1EXACT = "PS1EXACT"
PS1EXACT_RE = re.compile(r"^[ \t]*/\*[ \t]*PS1EXACT\(([^)\n]*)\)[ \t]*:(.*?)\*/[ \t]*$", re.M)
PS1EXACT_LOOSE_RE = re.compile(r"\bPS1EXACT\b")
# The whole directive line, not a prefix (m7-ps1exact1fix1, ps1exact1 review P2): `#if defined(NON_MATCHING) && !defined(VERSION_PC)`
# is false in the PC build, which then compiles the refused exact arm. The only form the tree uses is `#ifdef NON_MATCHING` (an
# optional trailing comment allowed); any other condition is no NON_MATCHING group here.
_NM_IFDEF_RE = re.compile(r"#\s*ifdef\s+NON_MATCHING\s*(?:/\*.*?\*/\s*|//.*)?$")


def _nm_groups(text):
    """[(ifdef line, else line or None, endif line)] of the `#ifdef NON_MATCHING` groups of a C file's text (1-based lines).
    A group with an `#elif` is none: the exact arm must be the plain `#else` of the clean arm (ps1exact1 review P2)."""
    out, stack = [], []
    for i, raw in enumerate(text.split("\n"), 1):
        s = raw.strip()
        if not s.startswith("#"):
            continue
        word = re.match(r"#\s*(\w*)", s).group(1)
        if word in ("if", "ifdef", "ifndef"):
            stack.append([i, None, bool(_NM_IFDEF_RE.match(s))])
        elif word == "elif" and stack:
            stack[-1][2] = False
        elif word == "else" and stack and stack[-1][1] is None:
            stack[-1][1] = i
        elif word == "endif" and stack:
            start, els, nm = stack.pop()
            if nm:
                out.append((start, els, i))
    return out


def _cond_spans(text):
    """[(if line, endif line)] of every preprocessor conditional group of a C file's text (1-based lines)."""
    out, stack = [], []
    for i, raw in enumerate(text.split("\n"), 1):
        s = raw.strip()
        if not s.startswith("#"):
            continue
        word = re.match(r"#\s*(\w*)", s).group(1)
        if word in ("if", "ifdef", "ifndef"):
            stack.append(i)
        elif word == "endif" and stack:
            out.append((stack.pop(), i))
    return out


def ps1exact_markers(text):
    """[(line, function or None, rule, note, group)] of the PS1EXACT markers of a C file's text: the function defined directly
    below the marker, and the innermost `#ifdef NON_MATCHING` group (ifdef, else, endif lines) whose `#else` arm holds it."""
    out = []
    groups = _nm_groups(text)
    for m in PS1EXACT_RE.finditer(text):
        line = text.count("\n", 0, m.start()) + 1
        stripped = text[m.end():].lstrip()
        brace, semi = stripped.find("{"), stripped.find(";")
        name = None
        if brace >= 0 and (semi < 0 or brace < semi) and not stripped.startswith(("/*", "#")):
            h = HEADER_NAME_RE.search(stripped[:brace])
            if h:
                name = h.group(1)
        inner = [g for g in groups if g[1] is not None and g[1] < line < g[2]]
        group = max(inner, key=lambda g: g[0]) if inner else None
        out.append((line, name, m.group(1).strip(), m.group(2).strip(), group))
    return out


def ps1exact_problems(text):
    """[(line, message)] for the PS1EXACT markers of a file's text: a marker needs a rule and a note, a definition directly below
    it inside the `#else` arm of an `#ifdef NON_MATCHING` group whose first arm defines the same function (the clean FUNCTIONAL C),
    no INCLUDE_ASM of it in that arm, and no FAKEMATCH marker on the same function. A PS1EXACT comment not in the marker form is a
    finding too (the marker is refused everywhere else)."""
    out, spans = [], set()
    defs = definitions(text) if PS1EXACT_LOOSE_RE.search(text) else {}
    fm = marked(text)
    lines = text.split("\n")
    for line, name, rule, note, group in ps1exact_markers(text):
        spans.add(line)
        if not rule:
            out.append((line, "PS1EXACT marker names no refused rule"))
        if not note:
            out.append((line, "PS1EXACT marker has no text (say what the exact form does)"))
        if name is None:
            out.append((line, "PS1EXACT marker with no function definition directly below it"))
            continue
        if group is None:
            # The single-body form (TAIL-Q1b (a)): outside every conditional, the function's only definition in the file.
            if any(s < line < e for s, e in _cond_spans(text)) or len(defs.get(name, [])) != 1:
                out.append((line, f"{name}: PS1EXACT marker outside the `#else` arm of an `#ifdef NON_MATCHING` group: the exact C "
                                  "is compiled for the PS1 only, beside the clean FUNCTIONAL C (or, single-body form, one "
                                  "unconditional definition; the group opens with exactly `#ifdef NON_MATCHING` and splits "
                                  "with `#else`, never `#elif`)"))
            elif name in fm:
                out.append((line, f"{name}: PS1EXACT and FAKEMATCH markers on one function"))
            continue
        start, els, end = group
        if not any(start < row[1] < els for row in defs.get(name, [])):
            out.append((line, f"{name}: PS1EXACT marker but the `#ifdef NON_MATCHING` arm defines no {name} (the clean FUNCTIONAL "
                              "C stays beside the exact arm)"))
        if any(re.search(rf"\bINCLUDE_ASM\s*\([^;]*\b{re.escape(name)}\s*\)", lines[k]) for k in range(els, end - 1)):
            out.append((line, f"{name}: PS1EXACT arm also holds INCLUDE_ASM of {name}"))
        if name in fm:
            out.append((line, f"{name}: PS1EXACT and FAKEMATCH markers on one function"))
    for m in PS1EXACT_LOOSE_RE.finditer(text):
        line = text.count("\n", 0, m.start()) + 1
        if line not in spans:
            out.append((line, "PS1EXACT comment not in the marker form `/* PS1EXACT(<rule>): <text> */` directly above the exact "
                              "definition"))
    return out


def ps1exact_marked(text):
    """{function: rule} of the PS1EXACT markers that stand where [P21] puts them (no ps1exact_problems finding on their line):
    the `#else` arm form and the single-body form."""
    bad = {line for line, _ in ps1exact_problems(text)}
    return {name: rule for line, name, rule, _, group in ps1exact_markers(text) if name and line not in bad}


def accepted_rules(classes):
    """The devicelint rule ids a marker with these classes accepts (excluded rules never)."""
    ids = set()
    for c in classes:
        if c in ALLOWED:
            ids |= ALLOWED[c][1]
    return ids - EXCLUDED_RULES


def marker_problems(text, path=None):
    """[(line, message)] for the markers of a file's text: unknown or excluded classes, no definition below, an empty text,
    and a FAKEMATCH comment not in the marker form. PATH (the file's repository-relative path) scopes the SCOPED_SITES classes."""
    out = []
    spans = set()
    for line, name, args, note in _markers(text):
        classes = [c for c in args if c != EDITED_BODY]
        spans.add(line)
        if args.count(EDITED_BODY) > 1:
            out.append((line, "FAKEMATCH marker repeats the edited body modifier"))
        if not classes:
            out.append((line, "FAKEMATCH marker names no device class"))
        for c in classes:
            if c in EXCLUDED:
                hint = f"; through a named split macro it is FAKEMATCH({SPLIT})" if c in SPLIT_FORMS else ""
                out.append((line, f"FAKEMATCH({c}): an excluded class ({EXCLUDED[c]}, UB): the function stays FUNCTIONAL{hint}"))
            elif c not in ALLOWED:
                out.append((line, f"FAKEMATCH({c}): unknown device class (allowed: {', '.join(ALLOWED)})"))
            elif scope_problem(c, name, path):
                out.append((line, scope_problem(c, name, path)))
            elif c in ONE_CALL and name in ONE_CALL[c]:
                macro, want = ONE_CALL[c][name]
                rows = [r for r in definitions(text).get(name, []) if not r[2]]
                got = sum(1 for k, t in rows[0][0] if k == "id" and t == macro) if rows else 0
                if got != want:
                    out.append((line, f"FAKEMATCH({c}): the ruling covers {want} use of {macro} in {name}, the body has {got}"))
        if name is None:
            out.append((line, "FAKEMATCH marker is not directly above a function definition"))
        if not note:
            out.append((line, "FAKEMATCH marker has no text (what the device is, and the ruling date)"))
    for m in re.finditer(r"/\*.*?\*/", text, re.S):
        if LOOSE_RE.search(m.group(0)):
            line = text.count("\n", 0, m.start()) + 1
            if line not in spans and not re.search(r"`[^`]*FAKEMATCH[^`]*`", m.group(0)):
                out.append((line, "a FAKEMATCH comment not in the marker form `/* FAKEMATCH(<class>): <text> */` on its own line"))
    return out


@functools.lru_cache(maxsize=None)
def split_macros(include_dir):
    """{macro: header} of the ps1-split macros the headers under `include_dir` register (`ps1-split macros: A, B` in a comment).
    A registered name must be a function-like macro whose PS1 and PC expansions differ and call no registered macro (no aliases);
    otherwise it is not a split macro (and `split_macro_problems` names it)."""
    return {name: h for name, (h, why) in _split_registry(include_dir).items() if not why}   # (cached: callers must not mutate)


def _split_registry(include_dir):
    """{name: (header, problem or None)} of every registered split macro. A header registers names in a comment (a wrapped
    comment's ` * ` continuations are read through). The header that defines the name is its home. The rules refuse whatever
    they cannot prove (fix3: refuse, don't extend): a registered name must be a function-like macro with its own PS1 and PC
    definitions of one arity; a probe call `NAME(__fm_arg0__, ...)` is fully preprocessed in each mode (PS1: configure.CPP with the
    units' flags; PC: gcc -DVERSION_PC) with every other registered name #undef'd, and the two outputs are compared as token
    streams (parameters positional by construction, literals verbatim, a prefixed literal one token). Refused: identical streams
    (no split), and an output that still holds a registered name (an alias, a chain through another registered macro, or a
    cycle, an object-like bridge included). Aliases are not accepted at all."""
    reg, defs = {}, {}
    if not include_dir or not os.path.isdir(include_dir):
        return {}
    for dp, _, fns in sorted(os.walk(include_dir)):
        for fn in sorted(fns):
            if not fn.endswith(".h"):
                continue
            path = os.path.join(dp, fn)
            text = open(path, encoding="utf-8", errors="replace").read()
            flat = re.sub(r"\n[ \t]*\*(?!/)[ \t]?", " ", text)      # a wrapped comment reads as one line
            for m in SPLIT_TAG_RE.finditer(flat):
                for name in re.split(r"\s*,\s*", m.group(1).strip()):
                    reg.setdefault(name, []).append(path)
            for m in re.finditer(r"^[ \t]*#[ \t]*define[ \t]+(\w+)\(", text, re.M):
                defs.setdefault(m.group(1), []).append(path)
    home = {}
    for name, paths in reg.items():
        own = [p for p in dict.fromkeys(paths) if p in defs.get(name, [])]
        home[name] = own[0] if own else paths[0]
    rel = lambda p: os.path.relpath(p, os.path.dirname(include_dir.rstrip("/")))
    names = tuple(sorted(reg))

    def resolve(name):
        path = home[name]
        if path not in defs.get(name, []):
            return f"no function-like definition in its registering header {rel(path)} (aliases are refused)"
        arms = {}
        for mode in ("ps1", "pc"):
            label = "PS1" if mode == "ps1" else "PC"
            d = _mode_defs(path, include_dir, mode)
            if d is None:
                return f"its header does not preprocess on {label}"
            if name not in d:
                return f"no {label} definition when preprocessed (a function-like macro with its own two arms is required)"
            arms[mode] = d[name]
        shape = {m: (len([q for q in a.split(",") if q]), a.endswith("...")) for m, a in arms.items()}
        if shape["ps1"] != shape["pc"]:         # parameters compare by position: arity and a variadic tail, not their names
            return f"a different parameter list on PS1 ({arms['ps1']}) and PC ({arms['pc']})"
        out = {}
        for mode in ("ps1", "pc"):
            label = "PS1" if mode == "ps1" else "PC"
            toks = _probe(path, include_dir, mode, name, arms[mode], tuple(n for n in names if n != name))
            if toks is None:
                return f"the probe call does not preprocess on {label}"
            left = [t for t in toks if t in reg]
            if left:
                return (f"its {label} arm expands to the registered macro {left[0]} (an alias, a chain or a cycle: "
                        "a split macro must have its own two arms and call no registered macro)")
            out[mode] = toks
        if out["ps1"] == out["pc"]:
            return "the same expansion on PS1 and PC (identical arms, no split)"
        sites = {m: _mode_sites(path, include_dir, m) for m in ("ps1", "pc")}
        own = {m: sites[m].get(name) for m in sites}
        if any(o is None or o[0] != os.path.abspath(path) for o in own.values()):
            return f"its active PS1 or PC definition is not in its registering header {rel(path)} (a forwarded split is refused)"
        if own["ps1"][1] == own["pc"][1]:
            return ("one definition serves PS1 and PC (a single-definition wrapper: the split must be the registered macro's own "
                    "two definitions in its header; m7-checkhard1, fix3 review 5)")
        if _positional(own["ps1"][2], own["ps1"][3]) == _positional(own["pc"][2], own["pc"][3]):
            return ("its own PS1 and PC replacement lists are identical (the difference comes from a helper: a forwarded split is "
                    "refused; m7-checkhard1, fix3 review 5)")
        for mode in ("ps1", "pc"):
            label = "PS1" if mode == "ps1" else "PC"
            pasted = _pasting(sites[mode], name)
            if pasted:
                return (f"its {label} arm reaches token pasting (`##` in {pasted}): the name it forms cannot be proven, so a call "
                        "through it is refused (m7-checkhard1, fix3 review 6)")
        return None

    return {name: (rel(home[name]), resolve(name)) for name in reg}


PP_TOKEN_RE = re.compile(r"""
    (?:u8|[uUL])?"(?:[^"\\\n]|\\.)*"
  | (?:u8|[uUL])?'(?:[^'\\\n]|\\.)*'
  | \.?\d(?:[eEpP][+-]|[\w.])*
  | [A-Za-z_]\w*
  | %:%:|\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||\#\#|[-+*/%&|^]=|<:|:>|<%|%>|%:
  | \S
""", re.X)


def pp_tokens(text):
    """Preprocessed C text as preprocessing tokens (whitespace dropped; a literal kept verbatim, its prefix included:
    `L"abc"` is one token, `L "abc"` two)."""
    return [m.group(0) for m in PP_TOKEN_RE.finditer(text)]


def _cpp_cmd(include_dir, mode):
    inc = "-I" + include_dir
    if mode == "ps1":
        # configure.CPP's choice, without importing configure (make hygiene runs this tool under the system python3)
        cpp = os.environ.get("MML_CPP") or next((c for c in ("mipsel-linux-gnu-cpp", "cpp-12") if shutil.which(c)), "mipsel-linux-gnu-cpp")
        return [cpp, "-undef", "-nostdinc", inc, "-DVERSION_US"]
    return ["gcc", inc, "-DVERSION_PC", "-DNON_MATCHING"]


@functools.lru_cache(maxsize=None)
def _mode_defs(path, include_dir, mode):
    """{macro: parameter list} of the function-like macros active after preprocessing header `path` on PS1 or PC (None when it
    does not preprocess)."""
    r = subprocess.run([*_cpp_cmd(include_dir, mode), "-dM", "-E", path], capture_output=True, text=True, stdin=subprocess.DEVNULL)
    if r.returncode != 0:
        return None
    return {m[1]: re.sub(r"\s+", "", m[2]) for m in re.finditer(r"^#define (\w+)\(([^)]*)\)", r.stdout, re.M)}


@functools.lru_cache(maxsize=None)
def _mode_sites(path, include_dir, mode):
    """{macro: (file, line, parameter list or None, replacement text)} of the macros active after preprocessing header `path` on
    PS1 or PC, each with the place of its active `#define` (cpp -dD with line markers; an `#undef` drops it). {} when it does not
    preprocess."""
    r = subprocess.run([*_cpp_cmd(include_dir, mode), "-dD", "-E", path], capture_output=True, text=True, stdin=subprocess.DEVNULL)
    if r.returncode != 0:
        return {}
    out, cur, line = {}, path, 1
    for raw in r.stdout.split("\n"):
        mk = re.match(r'# (\d+) "((?:[^"\\]|\\.)*)"', raw)
        if mk:
            line, cur = int(mk.group(1)), mk.group(2)
            continue
        m = re.match(r"#define (\w+)(?:\(([^)]*)\))? ?(.*)$", raw)
        if m:
            out[m.group(1)] = (os.path.abspath(cur) if not cur.startswith("<") else cur, line,
                               None if m.group(2) is None else re.sub(r"\s+", "", m.group(2)), m.group(3))
        else:
            u = re.match(r"#undef (\w+)", raw)
            if u:
                out.pop(u.group(1), None)
        line += 1
    return out


def _positional(params, body):
    """A replacement list's tokens with each parameter named by its position (`__p0__`, ...)."""
    names = [q for q in (params or "").split(",") if q]
    if names and names[-1].endswith("..."):
        names[-1] = names[-1][:-3] or "__VA_ARGS__"         # `...` names __VA_ARGS__, `args...` names args
    pos = {n: f"__p{i}__" for i, n in enumerate(names)}
    return tuple(pos.get(t, t) for t in pp_tokens(body))


def _pasting(sites, name, seen=None):
    """The first macro, `name` or one its replacement list reaches through other active macros, whose replacement list pastes
    tokens (`##`), or None."""
    seen = set() if seen is None else seen
    if name in seen or name not in sites:
        return None
    seen.add(name)
    toks = pp_tokens(sites[name][3])
    if "##" in toks or "%:%:" in toks:
        return name
    for t in toks:
        if re.fullmatch(r"[A-Za-z_]\w*", t):
            hit = _pasting(sites, t, seen)
            if hit:
                return hit
    return None


def _probe_args(params):
    """The probe call's arguments for a parameter list: one positional name per parameter, two for a variadic tail."""
    ps = [p for p in params.split(",") if p]
    args = [f"__fm_arg{i}__" for i in range(len(ps))]
    if ps and ps[-1].endswith("..."):
        args[-1:] = ["__fm_va0__", "__fm_va1__"]
    return args


@functools.lru_cache(maxsize=None)
def _probe(path, include_dir, mode, name, params, others):
    """The tokens of `NAME(__fm_arg0__, ...)` fully preprocessed on PS1 or PC after header `path`, with each name in `others`
    #undef'd (so a call of another registered macro stays visible), or None when the probe does not preprocess."""
    src = (f'#include "{os.path.abspath(path)}"\n' + "".join(f"#undef {o}\n" for o in others)
           + f"__fm_begin__ {name}({', '.join(_probe_args(params))}) __fm_end__\n")
    r = subprocess.run([*_cpp_cmd(include_dir, mode), "-P", "-E", "-"], input=src, capture_output=True, text=True)
    m = re.search(r"\b__fm_begin__\b(.*)\b__fm_end__\b", r.stdout, re.S)
    if r.returncode != 0 or not m:
        return None
    return tuple(pp_tokens(m.group(1)))


def _bytes8_view_initializer(path, include_dir, expansion):
    """Recognize the shared byte-copy contract, rather than treating an arbitrary helper call as a store.

    Pin both the fully expanded call (including both width guards) and the preprocessed helper definition.
    A shortened copy, a read of the destination, or a changed helper must fail closed.
    """
    expected = pp_tokens("(ps1_copy_bytes8_(&(__fm_arg0__), &(__fm_arg1__)), "
                         "(void)sizeof(char[1 - 2 * (sizeof(__fm_arg0__) != 8 || sizeof(__fm_arg1__) != 8)]))")
    if list(expansion) != expected:
        return False
    result = subprocess.run([*_cpp_cmd(include_dir, "pc"), "-P", "-E", path],
                            capture_output=True, text=True, stdin=subprocess.DEVNULL)
    if result.returncode:
        return False
    helper = unit_function(tokens(result.stdout), "ps1_copy_bytes8_")
    expected_helper = pp_tokens("static inline void ps1_copy_bytes8_(void *dst, const void *src) { "
                                "u32 i_; for (i_ = 0; i_ < 8; i_++) { "
                                "((u8 *)dst)[i_] = ((const u8 *)src)[i_]; } }")
    return helper is not None and [t[1] for t in helper] == expected_helper


@functools.lru_cache(maxsize=None)
def split_initializers(include_dir):
    """frozenset of the valid split macros that initialize their first argument: the PC probe expansion is a plain `=` store
    to it (`((lv) = 0)`: opening parentheses, the first argument, closing parentheses, `=`). devicelint counts only these as
    setting a local (r2 review 3); aliases are refused by the registry, so there is no chain to follow. The expansion names the
    first argument once (the store reads nothing of its destination: fix3 review 4, m7-checkhard1).
    The shared eight-byte VIEW copy is also accepted after its call, guards and helper are verified."""
    reg = _split_registry(include_dir)
    root = os.path.dirname(include_dir.rstrip("/"))
    names = tuple(sorted(reg))
    out = set()
    for name, (h, why) in reg.items():
        if why:
            continue
        path = os.path.join(root, h)
        params = (_mode_defs(path, include_dir, "pc") or {}).get(name)
        if not params:
            continue
        toks = list(_probe(path, include_dir, "pc", name, params, tuple(n for n in names if n != name)) or ())
        if name == "PS1_COPY_BYTES8_VIEW" and h == "include/ps1ops.h" and _bytes8_view_initializer(path, include_dir, toks):
            out.add(name)
        i = 0
        while i < len(toks) and toks[i] == "(":
            i += 1
        if i < len(toks) and toks[i] == "__fm_arg0__":
            i += 1
            while i < len(toks) and toks[i] == ")":
                i += 1
            # the store must not read its destination: no other use of the first argument anywhere in the expansion
            # (`((v) = ((v) + 1))`, `((v) = 0, (v) += (v))` are not initializers; m7-checkhard1, fix3 review 4)
            if i < len(toks) and toks[i] == "=" and toks.count("__fm_arg0__") == 1:
                out.add(name)
    return frozenset(out)


# A ps1-split macro the user allowed for named functions only: {macro: ({(path, function)}, ruling)}. A use anywhere else in
# src/ is a finding (the ruling covers that function alone; any other case comes back as a question).
SCOPED_SPLIT = {
    "PL_BASE_FROM_F09": ({("src/ovl/st05/title_intro_raid_scenes.c", "St05_finish_title_player_handoff")},
                         "user 2026-11-20 09:35 (m7-ps1split2fix Q3): the interior f09 pointer back to the PL_WORK base, this function only"),
    "PS1_COPY_OVERLAP": ({("src/main/collide_moji_hud.c", f) for f in ("Map_probe_move_blocked", "Map_probe_floor", "Map_probe_ceiling",
                                                                     "Map_wall_probe", "Map_probe_trigger_part",
                                                                     # F069-Q1 (a), user 2026-12-07 11:5x (m7-f069fm1)
                                                                     "Map_ground_height")}
                         # F066-Q1 (a), user 2026-12-05 20:4x: Effect_scale_start's two child-position copies (m7-swfixhyg1)
                         | {("src/main/effect_scale_radial.c", "Effect_scale_start")},
                         "user FP8-Q1 2026-12-02 (Map_probe_move_blocked), MC-Q1 2026-12-04 (the four probes), F066-Q1 (a) 2026-12-05 "
                         "(Effect_scale_start's two child-position copies) and F069-Q1 (a) 2026-12-07 (Map_ground_height): "
                         "the overlap-safe point copy"),
    "PS1_CALL_STALE_ARG": ({("src/main/collide_moji_hud.c", "Map_trigger_lookup")},
                           "user 2026-12-04 MC-Q2: the one-argument box-test call of this function only"),
    "PS1_CALL_EXTRA_ARG": ({("src/ovl/st02/opening_flight_scene.c", "Stg_init_sequence_actor_cd")},
                           "user 2026-12-12 PROMO-F138-Q1 (a): the Table_lookup_entry_stage call with a2 = 0 of this function only"),
}


def _phase3(text):
    """C translation phases 2 and 3 over `text`: (chars, lines): each backslash-newline removed with no space put in (a name split
    by a splice is one name), then each comment replaced by one space, string and character literals kept whole (a `//` inside
    "https://..." is no comment; a block comment across lines leaves its directive going on; a `//` comment ending in a backslash
    takes the next line with it). `lines[i]` is the original line of `chars[i]` (m7-checkhard1, ps1split2fix2 review 1).
    A literal that its line does not close runs to the end of that line, as GCC's preprocessor lexes it (one token, with a
    warning): a `/*` after a lone apostrophe opens no comment (m7-fp7symview1fix3)."""
    chars, lines = [], []
    t, sl = _splice(text)                          # phase 2
    i, n = 0, len(t)
    while i < n:                                    # phase 3
        if t.startswith("/*", i):
            j = t.find("*/", i + 2)
            j = n if j < 0 else j + 2
            chars.append(" ")
            lines.append(sl[i])
            i = j
            continue
        if t.startswith("//", i):
            j = t.find("\n", i)
            j = n if j < 0 else j
            chars.append(" ")
            lines.append(sl[i])
            i = j
            continue
        m = re.compile(r"""(?:u8|[uUL])?(?:"(?:[^"\\\n]|\\.)*"?|'(?:[^'\\\n]|\\.)*'?)""").match(t, i)
        # (the pattern stops only at the closing quote or at the line's end, so a match with no closing quote is the line's rest)
        if m and (m.start() == 0 or not re.match(r"\w", t[m.start() - 1]) or t[i] in "\"'"):
            for k in range(i, m.end()):
                chars.append(t[k])
                lines.append(sl[k])
            i = m.end()
            continue
        chars.append(t[i])
        lines.append(sl[i])
        i += 1
    return "".join(chars), lines


def define_directives(text):
    """[(line, name, replacement tokens)] of each `#define` directive in C text, read by C's preprocessing rules (_phase3: splices
    joined with no space, comments one space, literals whole; `#  define`, `# define\t` spacing); `line` is the directive's first
    original line; the parameter list of a function-like macro is left out of the replacement tokens."""
    return [(line, name, toks) for line, kind, name, toks in macro_directives(text) if kind == "define"]


# a directive's introducer: `#` or its digraph `%:`, after horizontal white space (a form feed or vertical tab too; m7-checkhard3,
# checkhard1 r1 review 4: both configured preprocessors take `%:define` and a form feed before `#`). A NUL counts too: GCC's
# preprocessor skips it as white space, with a warning (m7-fp7symview1fix3).
_HSPACE = r"[ \t\f\v\0]"
_DIRECTIVE = re.compile(_HSPACE + r"*(?:#|%:)" + _HSPACE + r"*(define|undef)" + _HSPACE + r"+(\w+)(\([^)]*\))?(.*)$")


def _pp_lines(text):
    """C text with its lines as the project's preprocessors (GCC) first read a file (the cpp manual, "Initial processing";
    m7-fp7symview1fix3): a UTF-8 byte order mark at the start is skipped, CR LF and a lone CR end a line as LF does, and a
    backslash still splices its line when white space stands between it and the line's end. The lines keep their numbers.
    Trigraphs stay as written: both builds preprocess in a GNU mode (`cpp -undef`, `gcc -std=gnu17`), which does not read them."""
    text = re.sub(r"\r\n?", "\n", text.removeprefix("\ufeff").removeprefix("\xef\xbb\xbf"))
    return re.sub(r"\\" + _HSPACE + r"+\n", "\\\\\n", text)


def macro_directives(text):
    """[(line, "define" | "undef", name, replacement tokens)] of each `#define` and `#undef` directive in C text, in order (read as
    define_directives reads them; an `#undef` has no tokens). The one directive reader of this file: the text's lines are the
    preprocessor's (`_pp_lines`), and every white space it takes stands at a directive's boundaries (`_HSPACE`)."""
    out = []
    t, lines = _phase3(_pp_lines(text))
    pos = 0
    for logical in t.split("\n"):
        m = _DIRECTIVE.match(logical)
        if m:
            kind = m.group(1)
            out.append((lines[pos] if pos < len(lines) else 1, kind, m.group(2), pp_tokens(m.group(4)) if kind == "define" else []))
        pos += len(logical) + 1
    return out


def scoped_split_problems(head=None, texts=None, include_dir="include/"):
    """[message] for each use of a SCOPED_SPLIT macro outside the functions its ruling names (HEAD's tree with `head`, else the
    working tree; `texts` {path: C text} in place of the tree, for tests). A use is the name in a function definition, or in
    any macro's replacement list (a wrapper `#define OTHER(p, q) NAME(p, q)` would carry it into any function, review
    m7-ps1split2fix r1 finding 3); the name's own defining directives are allowed in its registered header only. The registered
    header is read from `include_dir`: with `head`, the include/ tree of that revision (ps1split2fix2 review 2). Files are picked
    by the name or by a backslash-newline (a splice may split the name; ps1split2fix2 review 1)."""
    out = []
    homes = _split_registry(include_dir) if include_dir else {}
    for macro, (allowed, ruling) in sorted(SCOPED_SPLIT.items()):
        home = homes.get(macro, (None, None))[0]
        if texts is not None:
            hits = [(p, t) for p, t in sorted(texts.items()) if re.search(r"\b" + macro + r"\b", _phase3(t)[0])]
        else:
            found = set()
            for pat in (["-w", "-F", macro], ["-E", "\\\\\r?$"]):
                cmd = ["git", "grep", "-l", *pat] + ([head] if head else []) + ["--", *SOURCE_DIRS, "include"]
                found |= {h.split(":", 1)[1] if head else h for h in subprocess.run(cmd, capture_output=True, text=True).stdout.split()}
            hits = [(h, None) for h in sorted(found) if h.endswith((".c", ".h"))]
        where = ", ".join(f"{a}:{b}" for a, b in sorted(allowed))
        for path, text in hits:
            if text is None:
                text = (git_show(head, path) if head else open(path, encoding="utf-8", errors="replace").read()) or ""
                if not re.search(r"\b" + macro + r"\b", _phase3(text)[0]):
                    continue
            for name, defs in sorted(definitions(text).items()):
                for toks, line, _ in defs:
                    if any(k == "id" and t == macro for k, t in toks) and (path, name) not in allowed:
                        out.append(f"{path}:{line}: {name}: uses {macro}, which the ruling allows only in {where} ({ruling})")
            for line, name, toks in define_directives(text):
                if name == macro and path != home:
                    out.append(f"{path}:{line}: defines {macro} outside its registered header {home} ({ruling})")
                elif name != macro and macro in toks:
                    out.append(f"{path}:{line}: macro {name}'s replacement list uses {macro}, which the ruling allows only "
                               f"in {where} ({ruling})")
    return out


def split_macro_problems(include_dir):
    """[message] for each registered split macro that has no valid PS1/PC split of its own."""
    return [f"{h}: {name}: registered as a ps1-split macro but not defined twice (a PS1 and a PC branch of its own): {why}"
            for name, (h, why) in sorted(_split_registry(include_dir).items()) if why]


def registry_names(text):
    """The names of the functest registry rows (`{"name", fn}` in src/pc/functest/main.c's tests[])."""
    return set(re.findall(r'^\s*\{\s*"([^"]+)"\s*,', text, re.M))


def unit_of(path):
    """The functest unit prefix of a source path: the overlay directory (`st05`), or None for main and logo."""
    m = re.match(r"(?:\./)?src/ovl/([^/]+)/", path)
    return m.group(1) if m else None


def has_row(names, path, func):
    u = "logo" if scope_of(path) == "logo" else unit_of(path)
    return func in names or (u is not None and f"{u}_{func}" in names) or (u is None and f"main_{func}" in names)


def ps1exact_has_row(names, path, func):
    """Some registered fixtures exercise multiple entry points in one test."""
    shared = {
        # stg_spawn_pass.c dispatches case 2 to the class 21 variant.
        ("st09", "Stg_spawn_pass_class21"): "stg_spawn_pass",
        # The colour fade fixture runs each case against both handlers.
        ("st1a", "Stg_colour_fade_step_alt"): "st1a_Stg_colour_fade_step",
    }
    return has_row(names, path, func) or shared.get((unit_of(path), func)) in names


def cache_committed(maxsize):
    """Cache a repository lookup only when its first argument pins the commit."""
    def decorate(read):
        cached = functools.lru_cache(maxsize=maxsize)(read)

        @functools.wraps(read)
        def lookup(rev, path):
            if re.fullmatch(r"[0-9a-f]{40}", rev):
                return cached(rev, path)
            return read(rev, path)
        return lookup
    return decorate


@cache_committed(4096)
def git_show(rev, path):
    r = subprocess.run(["git", "show", f"{rev}:{path}"], capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else None


def c_files(paths):
    for p in paths:
        if os.path.isfile(p):
            yield p
            continue
        for dp, _, names in sorted(os.walk(p)):
            for n in sorted(names):
                if n.endswith(".c"):
                    yield os.path.join(dp, n)


# --- The body check (m7-retrolint1): compare with the FUNCTIONAL body and allow edits declared at promotion (2026-11-18).
# Cases: m7-fakematch1 r1 review #2 (st13 Stg_near_mode2_pick, `u8 sel` -> `s32 sel`), m7-fakematch6 r1 review #1 (st0c Stg_hopper_chase_player
# family, `s32 entry, rec;` -> `s32 rec;`).
# One lexer for comments, literals and directives together (m7-retrolint1fix, review #4): a comment delimiter inside a string or
# character literal is literal text, and a directive keeps its literals as written (only the whitespace outside them is folded).
LEX_RE = re.compile(r"""
    (?P<ws>\s+)
  | (?P<com>/\*.*?(?:\*/|\Z)|//[^\n]*)
  | (?P<str>"(?:[^"\\\n]|\\.)*"|'(?:[^'\\\n]|\\.)*')
  | (?P<id>[A-Za-z_]\w*)
  | (?P<num>\.?\d(?:[\w.]|[eEpP][+-])*)
  | (?P<cont>\\\n)
  | (?P<op>->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\.\.\.|.)
""", re.S | re.X)
# Identifiers a rename never touches: C keywords and the base types (a `u8` -> `s32` change is a declaration change, not a name).
FIXED_IDS = set("""auto break case char const continue default do double else enum extern float for goto if inline int long register
    return short signed sizeof static struct switch typedef union unsigned void volatile while
    s8 s16 s32 s64 u8 u16 u32 u64 sint8 sint16 sint32 uint8 uint16 uint32 NULL""".split())
# Decompiler and default names, which the naming pass (a `[sym]` commit) may replace: a consistent rename of these is no finding.
HEX = r"(?=[0-9A-F]*\d)[0-9A-F]+"
DEFAULT_NAME_RE = re.compile(rf"^(?:func_[0-9A-Fa-f]{{8}}|D_[0-9A-Fa-f]{{8}}\w*|jtbl_\w+|(?:var|temp|phi|saved_reg)_\w+|sp{HEX}(?:_\w+)?"
                             rf"|arg\d+|(?:unk|f|pad|field_){HEX})$")


def _splice(text):
    """(text, lines): `text` with each backslash-newline removed (C phase 2, no space put in) and the original line of each of its
    characters (one more entry for the end)."""
    out, lines = [], []
    start, line = 0, 1
    for newline in re.finditer(r"\\\r?\n|\n", text):
        end = newline.end() if newline[0] == "\n" else newline.start()
        out.append(text[start:end])
        lines.extend([line] * (end - start))
        start = newline.end()
        line += 1
    out.append(text[start:])
    lines.extend([line] * (len(text) - start))
    lines.append(line)
    return "".join(out), lines


def tokens(text):
    """[(kind, text, line)] of C text with its comments removed. A preprocessor line (`#` first on its line, with its
    continuations and the comments inside it) is one `pp` token: its literals as written, every run of whitespace and comments
    between its parts one space, a backslash-newline splice removed (it adds no space). Lines are the source lines."""
    out = []
    text, lmap = _splice(text)      # phase 2 first: a splice inside a name joins it (m7-checkhard1, ps1split2fix2 review 1)
    pos, bol = 0, True
    pp = None           # (parts, line) of the directive being read
    while pos < len(text):
        m = LEX_RE.match(text, pos)
        kind, tok = m.lastgroup, m.group(0)
        line = lmap[pos]
        pos = m.end()
        nl = tok.count("\n")
        if pp is not None:
            if kind == "ws" and nl:
                out.append(("pp", _pp_text(pp[0]), pp[1]))
                pp = None
            elif kind == "cont":
                pass            # a splice joins its lines and means nothing else (review #3: `M\` + `(x)` is `M(x)`)
            elif kind in ("ws", "com"):
                pp[0].append(" ")
            else:
                pp[0].append(tok)
        elif kind == "op" and tok == "#" and bol:
            pp = (["#"], line)
        elif kind not in ("ws", "com", "cont"):
            out.append((kind, tok, line))
        if kind == "ws":
            bol = bol or bool(nl)
        elif kind != "com":
            bol = False
    if pp is not None:
        out.append(("pp", _pp_text(pp[0]), pp[1]))
    return out


def _pp_text(parts):
    """A directive's text: the parts as written, each run of separators one space, `# define` read as `#define`."""
    out = []
    for p in parts:
        if p != " " or (out and out[-1] != " "):
            out.append(p)
    text = "".join(out).strip()
    return "#" + text[1:].lstrip()


@functools.lru_cache(maxsize=64)
def definitions(text):
    """{name: [(header+body tokens, line, under_non_matching)]} of the function definitions of a C file's text. A definition is
    `name ( ... ) {` at brace depth 0; its header runs back to the previous `;`, `}` or preprocessor line. under_non_matching:
    one enclosing condition names NON_MATCHING (the FUNCTIONAL wrapper)."""
    out = {}
    start, offset, conditions = 0, 0, ()
    # Most revisions change one function in an otherwise identical unit. Keep
    # the parsed bodies of its unchanged siblings across whole-file cache misses.
    for end in re.finditer(r"^}\n", text, re.M):
        chunk = text[start:end.end()]
        defs, enclosing, complete = _definition_chunk(chunk, conditions)
        if not complete:
            break
        for name, rows in defs.items():
            out.setdefault(name, []).extend((body, line + offset, nm) for body, line, nm in rows)
        start, conditions = end.end(), enclosing
        offset += chunk.count("\n")
    if start < len(text):
        defs, _, _ = _definition_chunk(text[start:], conditions)
        for name, rows in defs.items():
            out.setdefault(name, []).extend((body, line + offset, nm) for body, line, nm in rows)
    return out


@functools.lru_cache(maxsize=2048)
def _definition_chunk(text, conditions):
    toks = tokens(text)
    out = {}
    depth = 0
    stack = list(conditions)
    # The physical delimiter must survive splicing, comments and directives as
    # an actual closing brace. Lookahead must also finish within this chunk.
    complete = bool(toks and toks[-1] == ("op", "}", text.count("\n")))
    i = 0
    n = len(toks)
    while i < n:
        kind, tok, line = toks[i]
        if kind == "pp":
            d = tok[1:].strip().split(None, 1)
            word = d[0] if d else ""
            if word in ("if", "ifdef", "ifndef"):
                stack.append(tok)
            elif word == "endif" and stack:
                stack.pop()
            i += 1
            continue
        if tok == "{":
            depth += 1
        elif tok == "}":
            depth = max(0, depth - 1)
        elif depth == 0 and kind == "id" and i + 1 < n and toks[i + 1][1] == "(" and tok not in FIXED_IDS:
            j, par = i + 1, 0
            while j < n:
                if toks[j][1] == "(":
                    par += 1
                elif toks[j][1] == ")":
                    par -= 1
                    if par == 0:
                        break
                j += 1
            if j == n:
                complete = False
            if j + 1 < n and toks[j + 1][1] == "{":
                k, b = j + 1, 0
                while k < n:
                    if toks[k][0] != "pp" and toks[k][1] == "{":
                        b += 1
                    elif toks[k][0] != "pp" and toks[k][1] == "}":
                        b -= 1
                        if b == 0:
                            break
                    k += 1
                if k == n:
                    complete = False
                h = i
                while h > 0 and toks[h - 1][0] != "pp" and toks[h - 1][1] not in (";", "}"):
                    h -= 1
                body = [(kd, t) for kd, t, _ in toks[h:k + 1]]
                out.setdefault(tok, []).append((body, toks[h][2], any("NON_MATCHING" in s for s in stack)))
                i = k + 1
                continue
        i += 1
    return out, tuple(stack), complete and depth == 0


def pick_definition(defs, name):
    """The definition of `name` to compare: the one under a NON_MATCHING condition when there are several."""
    cands = defs.get(name) or []
    for c in cands:
        if c[2]:
            return c
    return cands[0] if cands else None


def rename_map(old, new, renamable=None):
    """{old id: new id} when the two token lists differ only by a consistent one-to-one rename of default names (the naming pass),
    else None. Equal lists give {}. `renamable(old, new)`, when given, may also admit a pair whose old name is no default name
    (ruling 18: a re-rename of an already-named global or function that config/symbols proves, see `symbol_rename`)."""
    if len(old) != len(new):
        return None
    fwd, back = {}, {}
    for (ko, to), (kn, tn) in zip(old, new):
        if to == tn:
            if fwd.get(to, to) != to or back.get(tn, tn) != tn:
                return None
            fwd[to] = back[tn] = to
            continue
        if ko != "id" or kn != "id" or to in FIXED_IDS or tn in FIXED_IDS:
            return None
        if not DEFAULT_NAME_RE.match(to) and not (renamable and renamable(to, tn)):
            return None
        if fwd.setdefault(to, tn) != tn or back.setdefault(tn, to) != to:
            return None
    return {a: b for a, b in fwd.items() if a != b}


# FMLOC-Q1 (a), user 2026-12-07 23:2x: a [sym] naming pass may also give a FAKEMATCH body's own locals and parameters new names. The
# declarations are read from the definition's tokens alone: the parameter list's plain declarators and the declarations at the start of
# each block (C89), `[quals] type [*...] name [array] [= init], ...;` with a struct/union/enum type (its body skipped) or a type word. A
# declarator the reader does not understand (a function pointer `(*f)(...)`, a K&R list) declares nothing here, so its name keeps the
# default-name rule alone (fail closed). An `extern` declaration in a block names a global, never a local.
DECL_QUALS = frozenset("auto register static const volatile".split())
DECL_BASE = frozenset("void char short int long float double signed unsigned".split()) | (FIXED_IDS - frozenset(
    """auto break case const continue default do else enum extern for goto if inline register return sizeof static struct switch
    typedef union volatile while NULL""".split()))


def _skip_balanced(defn, i, n):
    """The index just after the bracket group opening at defn[i] (`(`, `[` or `{`), or n when it does not close."""
    depth = 0
    while i < n:
        t = defn[i][1]
        if t in "([{":
            depth += 1
        elif t in ")]}":
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return n


def _local_declaration(defn, i, n):
    """(end, [(name, index)]) of the block declaration starting at defn[i], or None when none starts there. Names of an `extern`
    declaration are not returned (they name globals)."""
    j, typed, extern = i, False, False
    while j < n and defn[j][0] == "id" and (defn[j][1] in DECL_QUALS or defn[j][1] in DECL_BASE or defn[j][1] == "extern"):
        extern = extern or defn[j][1] == "extern"
        typed = typed or defn[j][1] in DECL_BASE
        j += 1
    if j < n and defn[j][1] in ("struct", "union", "enum"):
        j += 1
        if j < n and defn[j][0] == "id":
            j += 1
        if j < n and defn[j][1] == "{":
            j = _skip_balanced(defn, j, n)
        typed = True
        while j < n and defn[j][1] in DECL_QUALS:
            j += 1
    elif not typed:
        # one type name (a typedef): it must be followed by a declarator (`*` or a name), so `x = 1;`, `f(x);` and `*p = 1;` are no
        # declarations
        if not (j + 1 < n and defn[j][0] == "id" and defn[j][1] not in FIXED_IDS and defn[j + 1][1] in ("*",)
                or j + 1 < n and defn[j][0] == "id" and defn[j][1] not in FIXED_IDS and defn[j + 1][0] == "id"
                and defn[j + 1][1] not in FIXED_IDS):
            return None
        j += 1
        while j < n and defn[j][1] in DECL_QUALS:
            j += 1
    names = []
    while True:
        while j < n and (defn[j][1] == "*" or defn[j][1] in ("const", "volatile")):
            j += 1
        if not (j < n and defn[j][0] == "id" and defn[j][1] not in FIXED_IDS):
            return None         # a parenthesized declarator or something else: no declaration this reader attributes
        names.append((defn[j][1], j))
        j += 1
        while j < n and defn[j][1] == "[":
            j = _skip_balanced(defn, j, n)
        if j < n and defn[j][1] == "=":
            j += 1
            while j < n and defn[j][1] not in (",", ";"):
                j = _skip_balanced(defn, j, n) if defn[j][1] in "([{" else j + 1
        if j < n and defn[j][1] == ",":
            j += 1
            continue
        if j < n and defn[j][1] == ";":
            return j + 1, ([] if extern else names)
        return None


def local_declarations(defn):
    """{name: (token index, ...)} of the parameters and block-scope locals a function definition's tokens (definitions() rows,
    [(kind, text)]) declare, read as described above; names this reader cannot attribute are absent."""
    n = len(defn)
    out = {}
    p0 = next((k for k, t in enumerate(defn) if t[1] == "("), None)
    if p0 is None:
        return out
    p1 = _skip_balanced(defn, p0, n) - 1
    if p1 >= n or p1 + 1 >= n or defn[p1 + 1][1] != "{":
        return out
    start, depth = p0 + 1, 0
    for k in range(p0 + 1, p1 + 1):
        depth += {"(": 1, "[": 1, ")": -1, "]": -1}.get(defn[k][1], 0) if k < p1 else 0
        if k == p1 or defn[k][1] == "," and depth == 0:
            part = defn[start:k]
            start = k + 1
            if any(t[1] in ("(", ")") for t in part):
                continue        # a function-pointer parameter: not attributed
            cut = next((m for m, t in enumerate(part) if t[1] == "["), len(part))
            if cut >= 2 and part[cut - 1][0] == "id" and part[cut - 1][1] not in FIXED_IDS:
                out.setdefault(part[cut - 1][1], []).append(k - len(part) + cut - 1)
    i = p1 + 1
    while i < n:
        if defn[i][1] == "{":
            j = i + 1
            while True:
                got = _local_declaration(defn, j, n)
                if not got:
                    break
                j, names = got
                for name, at in names:
                    out.setdefault(name, []).append(at)
            i = j
            continue
        i += 1
    return {k: tuple(v) for k, v in out.items()}


def local_renamable(old_def, new_def):
    """`renamable(old, new)` for rename_map (FMLOC-Q1 (a), user 2026-12-07): `old` is a parameter or local the old definition declares
    and `new` the name the new definition declares at exactly the same token positions, `new` neither a C keyword or base type nor a
    default name. Whether `new` shadows a file-scope symbol, macro or type of the unit's scope is sym_renames' check (declared_at)."""
    before, after = local_declarations(old_def), local_declarations(new_def)

    def renamable(old, new):
        return old in before and before[old] == after.get(new) and new not in FIXED_IDS and not DEFAULT_NAME_RE.match(new)
    return renamable


def first_difference(old, new):
    """(index, old snippet, new snippet) of the first token where two token lists part."""
    i = 0
    while i < min(len(old), len(new)) and old[i] == new[i]:
        i += 1
    snip = lambda t: " ".join(x for _, x in t[max(0, i - 3):i + 4]) or "(end)"
    return i, snip(old), snip(new)


def git_lines(*args):
    r = subprocess.run(["git", *args], capture_output=True, text=True)
    return r.stdout.splitlines() if r.returncode == 0 else []


def holds_asm(text, name):
    """The file's text keeps `name` as assembly (an INCLUDE_ASM line naming it)."""
    return re.search(rf"^[ \t]*INCLUDE_ASM\([^\n]*\b{re.escape(name)}\b", text, re.M) is not None


def asm_names(text):
    """[(line, name)] of the INCLUDE_ASM lines of a file's text."""
    return [(text.count("\n", 0, m.start()) + 1, m.group(1))
            for m in re.finditer(r"^[ \t]*INCLUDE_ASM\([^\n]*?,\s*(\w+)\s*\)", text, re.M)]


def entries(text):
    """The function names of a file's text in source order (definitions and INCLUDE_ASM lines, each name once)."""
    seen, out = set(), []
    items = [(d[1], name) for name, lst in definitions(text).items() for d in lst] + asm_names(text)
    for _, name in sorted(items):
        if name not in seen:
            seen.add(name)
            out.append(name)
    return out


@functools.lru_cache(maxsize=256)
def _history_marker_names(text):
    return frozenset(name for _, name, _, _ in _markers(text, history=True))


@functools.lru_cache(maxsize=256)
def predecessor(name, new_text, old_text):
    """(old name, old definition tokens or None when it is INCLUDE_ASM only, marked) of the function `name` of new_text in an
    older version of the file, or None. Found by name, else by its place (m7-retrolint1fix, review #3): the definitions of the two
    versions aligned in source order, a name of the new version that stands where a name of the old one stood (and that old name
    gone) is that function renamed. This is independent of the bodies, so a rename and a body change in one commit are seen."""
    if old_text is None:
        return None
    defs = definitions(old_text)
    old = name if (name in defs or holds_asm(old_text, name)) else None
    if old is None:
        new_seq, old_seq = entries(new_text), entries(old_text)
        sm = difflib.SequenceMatcher(None, old_seq, new_seq, autojunk=False)
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op == "replace" and i2 - i1 == j2 - j1 and name in new_seq[j1:j2]:
                cand = old_seq[i1 + new_seq[j1:j2].index(name)]
                if cand not in new_seq:
                    old = cand
        if old is None:
            return None
    d = pick_definition(defs, old)
    return (old, d[0] if d else None, old in _history_marker_names(old_text))


@cache_committed(256)
def file_graph(rev, path):
    """{commit: ([parent, ...], subject)} of the commits that changed `path` up to `rev`, newest first (git's simplified history:
    a merge that took the file from one side is followed down that side; parents are rewritten to the earlier changes)."""
    out = {}
    for ln in git_lines("log", "--parents", "--format=%H%x00%P%x00%s", rev, "--", path):
        if ln.count("\x00") == 2:
            h, ps, subj = ln.split("\x00")
            out[h] = (ps.split(), subj)
    return out


@functools.lru_cache(maxsize=1024)
def file_scope_names(text):
    """The names a C file's text declares at file scope: identifiers at brace and paren depth 0 (definitions, externs, typedefs,
    globals), the INCLUDE_ASM names and the `#define`d names."""
    out, brace, par = set(), 0, 0
    for kind, tok, _ in tokens(text or ""):
        if kind == "pp":
            m = re.match(r"#define\s+(\w+)", tok)
            if m:
                out.add(m.group(1))
        elif tok in "{}":
            brace = max(0, brace + (1 if tok == "{" else -1))
        elif tok in "()":
            par = max(0, par + (1 if tok == "(" else -1))
        elif kind == "id" and brace == 0 and par == 0 and tok not in FIXED_IDS:
            out.add(tok)
    return out | {n for _, n in asm_names(text or "")}


def scope_of(path):
    """The link scope of a source path (m7-fmscope1): `ovl/<overlay>` for src/ovl/<overlay>/..., `main` for src/main, `logo` for
    src/logo, else None. Stage overlays share load addresses, so a name or an address means one symbol only within its scope."""
    p = os.path.normpath(path or "")
    m = re.match(r"src/ovl/([^/]+)/", p)
    if m:
        return f"ovl/{m.group(1)}"
    m = re.match(r"src/(main|logo)/", p)
    return m.group(1) if m else None


def _visible_scopes(scope):
    """The scopes whose symbols a unit of `scope` links against: its own, plus main for an overlay or logo; None (no scope known)
    sees every scope."""
    if scope is None:
        return None
    return {scope, "main"}


def _sees_source(scope, path):
    """A source file `path` belongs to a scope `scope` links against."""
    vis = _visible_scopes(scope)
    return vis is None or scope_of(path) in vis


def _scope_includes(rev, scope, header):
    """`header` (a path under include/ovl/) is #included by a source file of `scope` at `rev` (directly, or through one more
    include/ovl/ header): an overlay's own header declares that overlay's symbols, which another overlay never sees."""
    base = os.path.basename(header)
    pat = r"^[ \t]*#[ \t]*include[ \t]*[\"<][^\">]*\b" + re.escape(base) + r"[\">]"
    hits = git_lines("grep", "-l", "-E", "-e", pat, rev, "--", f"src/{scope}", "include/ovl")
    for h in hits:
        q = h.split(":", 1)[1]
        if scope_of(q) == scope:
            return True
        if q.startswith("include/ovl/") and q != header and _scope_includes(rev, scope, q):
            return True
    return False


@functools.lru_cache(maxsize=4096)
def _declaration_files(commit, scope, name):
    sources = tuple(f"src/{s}" for s in sorted(_visible_scopes(scope))) if scope else SOURCE_DIRS
    return git_lines("grep", "-l", "-w", "-e", name, commit, "--", *sources, "include")


def declared_at(rev, path, text, name):
    """`name` is a file-scope symbol at `rev` in `path`'s link scope (m7-fmscope1): in `path` (whose text is `text`), in another
    source file of its scope or of main (for an overlay or logo), or in a header that scope sees (include/, but an include/ovl/
    header only when the scope includes it). A same-name or same-address symbol of another overlay is a different symbol."""
    if name in file_scope_names(text):
        return True
    scope = scope_of(path)
    # Historical proof uses immutable commit IDs. A caller may also pass a moving ref.
    search = _declaration_files if re.fullmatch(r"[0-9a-f]{40}", rev) else _declaration_files.__wrapped__
    for h in search(rev, scope, name):
        q = h.split(":", 1)[1]
        if q == path:
            continue
        if q.startswith("include/"):
            if not q.endswith(".h"):
                continue    # m7-fmloc1: an assembler include (include/gte_macros.inc's `.macro mvmva sf, mx, v, ...`) is no C scope
            # m7-fmscope1fix #3: main and LOGO see an include/ovl/ header only when they include it, as an overlay does
            if scope and q.startswith("include/ovl/") and not _scope_includes(rev, scope, q):
                continue
        elif not _sees_source(scope, q):
            continue
        if name in file_scope_names(git_show(rev, q)):
            return True
    return False


SYMBOL_LINE_RE = re.compile(r"^\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;", re.M)
SYMBOL_FILE_RE = re.compile(r"config/symbols\.us\.(?:ovl\.(\w+)|(main|logo))\.txt")


@functools.lru_cache(maxsize=256)
def symbol_addresses(rev, scope=None):
    """{name: {address, ...}} of the game symbol files (config/symbols.us.*.txt, not the psyq ones) at `rev`: with `scope`, only the
    files that scope links against (its overlay's own file and main's, m7-fmscope1), else every file."""
    vis = _visible_scopes(scope)
    out = {}
    for path in git_lines("ls-tree", "--name-only", rev, "config/"):
        m = SYMBOL_FILE_RE.fullmatch(path)
        if not m:
            continue
        if vis is not None and (f"ovl/{m.group(1)}" if m.group(1) else m.group(2)) not in vis:
            continue
        for name, addr in SYMBOL_LINE_RE.findall(git_show(rev, path) or ""):
            out.setdefault(name, set()).add(int(addr, 16))
    return out


ADDRESS_NAME_RE = re.compile(r"^(?:func|D)_([0-9A-Fa-f]{8})$")


def symbol_address(name, symbols):
    """The address set of `name`: its symbol rows, else the address a default `func_XXXXXXXX` / `D_XXXXXXXX` name spells, else None."""
    if symbols.get(name):
        return symbols[name]
    m = ADDRESS_NAME_RE.match(name)
    return {int(m.group(1), 16)} if m else None


def symbol_rename(parent, commit, scope=None):
    """The ruling 18 test (user 2026-11-21 02:20, #18; extends rulings 8/9): `renamable(old, new)` for an identifier-only re-rename
    of an already-named global or function. config/symbols must show the same address under both names: `old` at `parent` (the
    revision the walk compares from, the promoted body or a later one) and `new` at `commit`, `old` gone from `commit`'s symbols
    and `new` absent from `parent`'s. Anything else (a name without a symbol row, a moved address, a name kept) stays a change.
    The symbols are those of the unit's scope (m7-fmscope1): another overlay's row at the same address or under the same name
    neither proves nor breaks it."""
    def renamable(old, new):
        before, after = symbol_addresses(parent, scope), symbol_addresses(commit, scope)
        a, b = before.get(old), after.get(new)
        return bool(a) and a == b and old not in after and new not in before
    return renamable


def spelled_address(name):
    """The address a default `func_XXXXXXXX` / `D_XXXXXXXX` spelling names, else None."""
    m = ADDRESS_NAME_RE.match(name)
    return {int(m.group(1), 16)} if m else None


# symbol-view (iv): the marker text names both symbols, `<the word's own symbol> read as <neighbour symbol><typed access>` (`reached as` when
# the function also stores through the view): `D_800C1C30 reached as D_800C1C24[0].round`.
SYMBOL_VIEW_NOTE_RE = re.compile(r"(?<![\w.\]>])([A-Za-z_]\w*)\s+(?:read|reached)\s+as\s+([A-Za-z_]\w*)((?:\[\w+\]|\.[A-Za-z_]\w*)+)")
# (iii)'s one exception: the ruling's question names main Map_draw_tiles, whose original forms the yaw's address twice in one
# block (two expressions for one halfword are the only C that gives it), so it also reads the word by its own symbol. Its
# marker says so; the mix on any other function is a finding.
SYMBOL_VIEW_BESIDE = {"Map_draw_tiles"}
SYMBOL_VIEW_BESIDE_NOTE = "beside its own symbol"
ASM_LABEL = r"(?:__asm__|__asm|asm)\s*\("


# The scalar type names the layout walk sizes, in bytes (devicelint's own PRIM_SIZE names). Sizes only: devicelint's tables keep the
# last word of a declared type (`unsigned int` and the headers' `typedef unsigned int uint32;` both read `int` there), so the
# sign of the word and of the view's access is never taken from these names: `_sv_declared` and `_sv_access_type` read it from
# the declarations themselves (review m7-fp7symview1 r1 #1).
SYMBOL_VIEW_SCALAR = {"s8": 1, "sint8": 1, "char": 1, "u8": 1, "uint8": 1, "s16": 2, "sint16": 2, "short": 2, "u16": 2, "uint16": 2,
                      "s32": 4, "sint32": 4, "int": 4, "long": 4, "u32": 4, "uint32": 4}


def _symbol_view_shape(shape, aliases):
    """`shape` (type, pointers, dims) with typedefs followed down to a SYMBOL_VIEW_SCALAR name or a record name; None when the
    type is an unnamed record or a pointer to an array typedef."""
    ty, npt, nd = shape
    for _ in range(16):
        if not isinstance(ty, str):
            return None
        if ty in SYMBOL_VIEW_SCALAR or ty not in aliases:
            return ty, npt, nd
        bty, bnp, bnd = aliases[ty]
        if npt and bnd:
            return None
        ty, npt, nd = bty, npt + bnp, nd + bnd
    return None


def _symbol_view_access(view, access, tables, bodies):
    """(byte offset from `view`'s address, the size in bytes of the scalar read there) of the typed access `view` + `access`: an
    optional constant index of the extern array, then an optional member path, then an optional constant index of a scalar array
    member. None when the lint cannot read a step (a view is resolved, never assumed): an unknown type, a pointer, a pad or union
    member. The layout walk gives where the access lands; what type it has there is `_sv_access_type`'s, from the declarations."""
    import devicelint
    _, aliases, objs = tables
    shape = _symbol_view_shape(objs[view], aliases) if view in objs else None
    m = re.fullmatch(r"(?:\[(\w+)\])?((?:\.[A-Za-z_]\w*)*)(?:\[(\w+)\])?", access)
    if shape is None or not m or shape[1]:
        return None
    (ty, _, dims), (first, path, last), off = shape, m.groups(), 0
    layout = devicelint._type_layout(ty, bodies, aliases)
    if first is not None:
        k = devicelint.c_int(first)
        if dims != 1 or k is None or not layout or layout[0] is None:
            return None
        off, dims = k * layout[0], 0
    if dims:
        return None
    if not path:
        return (off, SYMBOL_VIEW_SCALAR[ty]) if last is None and ty in SYMBOL_VIEW_SCALAR else None
    for f in (layout[2] or ()) if layout else ():
        # a plain member of a scalar type, by its own name or through a typedef (the layout sizes it; a record member is not one)
        scalar = devicelint._type_layout(f.type, bodies, aliases) if f.plain and isinstance(f.type, str) else None
        if not scalar or scalar[0] is None or scalar[2] is not None:
            continue
        if last is None and f.path == path[1:]:
            return off + f.off, scalar[0]
        if last is not None and f.path is None and f.name == path[1:]:
            k = devicelint.c_int(last)
            if k is not None and (k + 1) * scalar[0] <= f.size:
                return off + f.off + k * scalar[0], scalar[0]
    return None


# symbol-view (ii), "with the word's own declared type" (review m7-fp7symview1 r1 #1): the size and the sign of the word and of the
# view's access are read from their declarations as written and followed down their typedef chains to the C integer keywords.
# Nothing is taken from a type's name: a name with no typedef in reach, a typedef that two headers define differently (the file's
# own definition wins), a macro name and plain `char` are not resolved, and the marker is refused. A macro name is one that the C
# file or any file under include/ defines (`_sv_macro_names`; review m7-fp7symview1fix1 r1): the compiler reads its replacement,
# not the typedef of the same name, wherever the `#define` stands. The same holds for the marker's own names: a macro named like
# the word's symbol, the view's symbol or a member of the access refuses the marker (`symbol_view_problems`).
SV_STORAGE = {"extern", "static", "register", "auto", "const", "volatile"}
SV_INT_WORDS = {"signed", "unsigned", "char", "short", "int", "long"}
# The words of a declaration that the readers below take as written or skip: with one of them a macro, no declaration is what it says.
SV_DECL_WORDS = SV_STORAGE | SV_INT_WORDS | {"typedef", "struct", "union"}
_SV_WORD = re.compile(r"\s*([A-Za-z_]\w*)\b")
_SV_INCLUDE = {}


def _sv_macro_names(text):
    """The names a C text `#define`s, read by the file's one directive reader (`macro_directives`: the preprocessor's lines,
    splices and comments, `%:` for `#`, each white space it takes before `#`, after it and after `define`; review
    m7-fp7symview1fix2 r1), object-like and function-like alike. Every conditional group counts and an `#undef` takes nothing
    away: a name that may be a macro is one. Of a name that goes on with a character C's own names do not have (a byte above
    ASCII, read here as a letter), the part before it counts as well."""
    names = {name for _, kind, name, _ in macro_directives(text) if kind == "define"}
    return names | {m.group() for m in map(re.compile(r"[A-Za-z_][A-Za-z0-9_]*").match, names) if m}


def _sv_c_integer(words):
    """(bytes, unsigned) of a C integer type written with its keywords, as the PS1 has it (short 2, int and long 4). None for
    `long long` (8 bytes: no symbol-view word), for a spelling C does not have, and for plain `char`: its sign is the compiler's
    flag (`-funsigned-char` in the PS1 build, config/compilers.yaml), not the declaration's."""
    n = collections.Counter(words)
    if n["signed"] + n["unsigned"] > 1 or max(n["char"], n["short"], n["int"], n["long"]) > 1:
        return None
    if n["char"]:
        return (1, bool(n["unsigned"])) if n["signed"] + n["unsigned"] and not n["short"] + n["int"] + n["long"] else None
    if n["short"]:
        return None if n["long"] else (2, bool(n["unsigned"]))
    return 4, bool(n["unsigned"])


def _sv_specifier(decl):
    """(specifier, declarators text) of a declaration without its `;`. The specifier is the tuple of its C integer keywords as
    written (`("unsigned", "short")`), or its one type name (`("s32",)`), or `("struct", tag)`; storage words and qualifiers are
    left out. None when the declaration starts with anything else."""
    import devicelint
    words, pos, m = [], 0, None
    while True:
        m = _SV_WORD.match(decl, pos)
        if not m or m.group(1) not in SV_STORAGE | SV_INT_WORDS:
            break
        if m.group(1) in SV_INT_WORDS:
            words.append(m.group(1))
        pos = m.end()
    if words:
        return tuple(words), decl[pos:]
    if not m:
        return None
    if m.group(1) in ("struct", "union"):
        tag = _SV_WORD.match(decl, m.end())
        return ((m.group(1), tag.group(1)), decl[tag.end():]) if tag else None
    if m.group(1) in devicelint.KEYWORDS:
        return None
    pos = m.end()
    while True:
        q = _SV_WORD.match(decl, pos)
        if not q or q.group(1) not in ("const", "volatile"):
            return (m.group(1),), decl[pos:]
        pos = q.end()


def _sv_declarators(rest):
    """[(name, pointers, dims)] of a declaration's declarators; None when one is not a plain object declarator (a function, a
    bit-field, an asm label or attribute)."""
    import devicelint
    out = []
    for d in devicelint.split_top(rest):
        dm = devicelint.DECLARATOR.match(d)
        if not dm or ":" in d.split("=")[0]:
            return None
        if dm.group("fname"):
            out.append((dm.group("fname"), len(dm.group("fstars")), dm.group("fdims").count("[")))
        else:
            out.append((dm.group("name"), dm.group("stars").count("*"), dm.group("dims").count("[")))
    return out


def _sv_declarations(text):
    """The file-level declarations of a C text, as written: ({typedef name: [(specifier, pointers, dims)]},
    {object: [(specifier, pointers, dims, offset of its declaration)]}, {record tag or typedef name: [offset of its definition]}).
    Function bodies are skipped; a declaration `_sv_specifier` or `_sv_declarators` cannot read declares nothing here, so its
    names stay unresolved."""
    import devicelint
    t = devicelint.scan(devicelint.matching_text(text))[1]
    typedefs, objs, records = {}, {}, {}
    i = start = 0
    while i < len(t):
        if t[i] == "{":
            function = re.search(r"\)\s*$", t[start:i])
            i = devicelint.match_close(t, i) + 1
            if function:
                start = i
            continue
        if t[i] == ";":
            raw = t[start:i]
            at, chunk, start = start + len(raw) - len(raw.lstrip()), raw.strip(), i + 1
            rec = re.match(r"(typedef\s+)?(?:(?:const|volatile|static|extern)\s+)*(struct|union)\s*(\w+)?\s*\{", chunk)
            if rec:
                tail = chunk[devicelint.match_close(chunk, rec.end() - 1) + 1:]
                named = _sv_declarators(tail) if rec.group(1) and tail.strip() else None
                for name in ([rec.group(3)] if rec.group(3) else []) + [n for n, npt, nd in named or () if not npt and not nd]:
                    records.setdefault(name, []).append(at)
            elif not re.match(r"enum\b", chunk):
                typedef = re.match(r"typedef\b", chunk)
                parsed = _sv_specifier(chunk[typedef.end():] if typedef else chunk)
                for name, npt, nd in (_sv_declarators(parsed[1]) if parsed else None) or ():
                    if typedef:
                        typedefs.setdefault(name, []).append((parsed[0], npt, nd))
                    else:
                        objs.setdefault(name, []).append((parsed[0], npt, nd, at))
        i += 1
    return typedefs, objs, records


def _sv_include_declarations(include_dir):
    """The typedefs and objects of include/**/*.h, every header's definitions of a name kept, and the macro names of every file
    under include/ (cached per directory). The lint does not follow a file's includes, so each header's macros count for every
    C file; they are read from the file as it is on disk (`read_text` expands a header's field-list macros away), whatever its
    suffix (a C file may include any of them)."""
    import devicelint
    if include_dir not in _SV_INCLUDE:
        typedefs, objs, macros = {}, {}, set()
        if include_dir and os.path.isdir(include_dir):
            for dp, _, fns in sorted(os.walk(include_dir)):
                for fn in sorted(fns):
                    path = os.path.join(dp, fn)
                    with open(path, "rb") as f:
                        macros |= _sv_macro_names(f.read().decode("latin-1"))
                    if fn.endswith(".h"):
                        found = _sv_declarations(devicelint.read_text(path))
                        for into, frm in zip((typedefs, objs), found):
                            for name, rows in frm.items():
                                into.setdefault(name, []).extend(rows)
        _SV_INCLUDE[include_dir] = typedefs, objs, macros
    return _SV_INCLUDE[include_dir]


def _sv_base(spec, npt, nd, env, depth=0):
    """A declared type followed down its typedef chain: ((`"int"`, bytes, unsigned) or (`"record"`, name), pointers, dims). `env`
    is (typedefs, record bodies, the macro names of the file and of include/). None when a step is not resolved: a name that is
    no typedef or record in reach, definitions of one name that do not agree, a macro name at any step (the declared type, a
    typedef on the way, the keywords at the end) or a macro named like a word of a declaration (SV_DECL_WORDS), a pointer to an
    array typedef, `_sv_c_integer`'s cases."""
    typedefs, bodies, macros = env
    if depth > 16 or any(w in macros for w in spec) or not macros.isdisjoint(SV_DECL_WORDS):
        return None
    if spec[0] in ("struct", "union"):
        return (("record", spec[1]), npt, nd) if spec[1] in bodies else None
    if all(w in SV_INT_WORDS for w in spec):
        scalar = _sv_c_integer(spec)
        return (("int",) + scalar, npt, nd) if scalar else None
    if spec[0] not in typedefs:
        return (("record", spec[0]), npt, nd) if spec[0] in bodies else None
    seen = {None if npt and dnd else _sv_base(dspec, npt + dnp, nd + dnd, env, depth + 1) for dspec, dnp, dnd in typedefs[spec[0]]}
    return seen.pop() if len(seen) == 1 else None


def _sv_declared(name, objs, env):
    """The one `_sv_base` every declaration of the object `name` gives, with the specifier as first written; else (None, None)."""
    seen = {_sv_base(spec, npt, nd, env) for spec, npt, nd, *_ in objs.get(name, ())}
    return (seen.pop(), " ".join(objs[name][0][0])) if len(seen) == 1 else (None, None)


def _sv_member(record, names, env, depth=0):
    """(specifier, pointers, dims) of the member path `names` of the struct `record` (kind, body), as declared. None when a step
    is not a plain struct member: a union's member, a bit-field, an array or pointer on the way, a member declaration before it
    that the reader cannot split."""
    import devicelint
    kind, body = record
    if kind != "struct" or depth > 8:
        return None
    for chunk in devicelint._body_chunks(body):
        brace = chunk.find("{")
        if brace >= 0:
            head = devicelint.RECORD_HEAD.match(chunk)
            if not head or head.group(1):
                return None
            close = devicelint.match_close(chunk, brace)
            inner, tail = (head.group(2), chunk[brace + 1:close]), chunk[close + 1:].strip()
            if not tail:                    # an anonymous struct's members are its parent's (a union's are not followed)
                got = _sv_member(inner, names, env, depth + 1)
                if got:
                    return got
                continue
            decls = _sv_declarators(tail)
            if decls is None:
                return None
            for name, npt, nd in decls:
                if name == names[0]:
                    return None if len(names) == 1 or npt or nd else _sv_member(inner, names[1:], env, depth + 1)
            continue
        parsed = _sv_specifier(chunk)
        decls = _sv_declarators(parsed[1]) if parsed else None
        if decls is None:
            return None
        for name, npt, nd in decls:
            if name != names[0]:
                continue
            if len(names) == 1:
                return parsed[0], npt, nd
            base = _sv_base(parsed[0], npt, nd, env)
            if not base or base[0][0] != "record" or base[1] or base[2]:
                return None
            return _sv_member(env[1][base[0][1]], names[1:], env, depth + 1)
    return None


def _sv_access_type(view, access, objs, env):
    """((bytes, unsigned), the specifier as written) of the typed access `view` + `access`, read from the declarations: the view's
    own element type for an index alone, else the member the path names in the view's record. None when a step is not resolved."""
    base, spelled = _sv_declared(view, objs, env)
    m = re.fullmatch(r"(?:\[(\w+)\])?((?:\.[A-Za-z_]\w*)*)(?:\[(\w+)\])?", access)
    if base is None or not m or base[1] or base[2] != (m.group(1) is not None):
        return None
    _, path, last = m.groups()
    if not path:
        return (base[0][1:], spelled) if base[0][0] == "int" and last is None else None
    if base[0][0] != "record":
        return None
    member = _sv_member(env[1][base[0][1]], path[1:].split("."), env)
    got = _sv_base(*member, env) if member else None
    if got is None or got[0][0] != "int" or got[1] or got[2] != (last is not None):
        return None
    return got[0][1:], " ".join(member[0])


def _sv_comment_above(src, at):
    """The text of the comments directly above offset `at` of the file: comments on lines of their own, nothing but blank space
    between them and it (the comment that ends the line of the declaration before is that declaration's)."""
    out = []
    for start, end, body in reversed(src.comments):
        if end > at:
            continue
        if src.text[end:at].strip() or src.text[src.text.rfind("\n", 0, start) + 1:start].strip():
            break
        out.append(body)
        at = start
    return " ".join(reversed(out))


SYMBOL_FUNC_RE = re.compile(r"^\s*(\w+)\s*=\s*0x[0-9A-Fa-f]+\s*;[ \t]*//[^\n]*\btype:func\b", re.M)


def scope_functions(rev, scope):
    """`name -> bool`: `name` has a `type:func` row in the game symbol files a unit of `scope` links against (`scope_symbols`'
    files: at `rev`, or with `rev` None the working tree's)."""
    vis = _visible_scopes(scope)
    if rev is not None:
        paths = git_lines("ls-tree", "--name-only", rev, "config/")
    else:
        paths = [f"config/{fn}" for fn in sorted(os.listdir("config"))] if os.path.isdir("config") else []
    names = set()
    for path in paths:
        m = SYMBOL_FILE_RE.fullmatch(path)
        if not m or (vis is not None and (f"ovl/{m.group(1)}" if m.group(1) else m.group(2)) not in vis):
            continue
        if rev is not None:
            body = git_show(rev, path) or ""
        else:
            with open(path, encoding="utf-8") as f:
                body = f.read()
        names.update(SYMBOL_FUNC_RE.findall(body))
    return lambda name: name in names


def symbol_view_problems(text, addresses, include_dir=None, functions=None):
    """[(line, function, message)] for the FAKEMATCH(symbol-view) markers of a C file's text (user ruling FP7-Q1, 2026-12-02): one
    word that has its own symbol, reached through the typed view of the real symbol whose object holds it. `addresses(name)` is the
    address set of a symbol of the unit's scope (`scope_symbols`), or None.
    (iv) the marker names both symbols (SYMBOL_VIEW_NOTE_RE), and none of its own names (the two symbols, the members of the
    access) is a macro name of the file or of a file under include/ (`_sv_macro_names`);
    (i) both have one known address, the view's below the word's (the
    same address is an alias), and no declaration of the file binds either by an asm label (FM8-R R1 stays refused); (ii) the view
    is a typed access of its declared record or array, no cast, that lands on the word's address with the word's own declared
    type: the size and the sign of both are read from their declarations and typedef chains (`_sv_declared`, `_sv_access_type`),
    and what is not resolved is refused; and the view's layout is attested: a comment directly above the view's declaration in
    this file, or above the definition of its record type when this file has it, names a function other than the marked one,
    one this file defines or `functions(name)` knows (`scope_functions`: a `type:func` symbol row of the unit's scope) or a
    default `func_XXXXXXXX` name. The tool refuses a missing citation; whether the cited function does attest the layout is the
    reviewer's to judge; (iii) the function's body uses the view and never names the word's own symbol (SYMBOL_VIEW_BESIDE's
    exception)."""
    import devicelint
    marks = [(line, name, note) for line, name, classes, note in markers(text) if name and SYMBOL_VIEW in classes]
    if not marks:
        return []
    out = []
    src = devicelint.Src(text)
    src.include_dir = include_dir
    tables, bodies = devicelint.file_tables(src), devicelint.file_bodies(src)
    own_types, own_objs, own_records = _sv_declarations(text)
    inc_types, inc_objs, inc_macros = _sv_include_declarations(include_dir)
    # The file's own declarations win over include/'s, as in devicelint's tables; a name this file defines as a record is not a
    # header's typedef of the same name.
    typedefs = {k: v for k, v in {**inc_types, **own_types}.items() if k in own_types or k not in own_records}
    objs = {**inc_objs, **own_objs}
    # The macro names of the file and of every file under include/: `_sv_base` resolves no chain that holds one.
    env = (typedefs, bodies, set(src.macros) | _sv_macro_names(text) | inc_macros)
    functions = functions or (lambda name: False)
    bits = lambda scalar: f"{'unsigned' if scalar[1] else 'signed'} {scalar[0] * 8}-bit"
    for line, func, note in marks:
        def say(msg):
            out.append((line, func, f"FAKEMATCH({SYMBOL_VIEW}): {msg}"))
        named = SYMBOL_VIEW_NOTE_RE.findall(note)
        if len(named) != 1 or named[0][0] == named[0][1]:
            say("the marker must name both symbols, once: `<the word's own symbol> read as <neighbour symbol><typed access>` "
                "(`reached as` when the function also stores through the view)")
            continue
        word, view, access = named[0]
        # A macro named like one of the marker's own names: the compiler reads its replacement where the checks below read the
        # plain spelling (a cast or another object behind `view[0].member`), so they would not be about the code that is compiled.
        shadowed = [n for n in dict.fromkeys([word, view] + re.findall(r"(?<!\w)[A-Za-z_]\w*", access)) if n in env[2]]
        if shadowed:
            say(f"the file or a file under include/ defines a macro named `{'`, `'.join(shadowed)}`: the compiler reads the macro's "
                "replacement, not the symbol or member that the marker names (a name that may be a macro is one)")
            continue
        labelled = [n for n in (word, view)
                    if re.search(r"\b" + n + r"\b\s*(?:\[[^\]]*\]\s*)*" + ASM_LABEL + "|" + ASM_LABEL + r'\s*"' + n + '"', src.code)]
        if labelled:
            say(f"`{'`, `'.join(labelled)}` is bound by an asm label: a second declaration of one symbol is an alias, not a "
                "neighbouring symbol (FM8-R R1, refused)")
            continue
        addr = {n: addresses(n) or set() for n in (word, view)}
        unknown = [n for n in (word, view) if len(addr[n]) != 1]
        if unknown:
            say(f"`{'`, `'.join(unknown)}` has no single known address in this unit's scope (a symbol row, or a `D_XXXXXXXX` name): "
                "both must be real symbols")
            continue
        at = {n: next(iter(a)) for n, a in addr.items()}
        if at[view] >= at[word]:
            say(f"`{view}` ({at[view]:#x}) does not start before `{word}` ({at[word]:#x}): the view is a neighbouring object that "
                "holds the word, never a second name of its address")
            continue
        seen = _symbol_view_access(view, access, tables, bodies)
        if seen is None:
            say(f"the lint cannot read `{view}{access}` as a typed scalar of `{view}`'s declared record or array (a view is "
                "resolved, never assumed; no cast, pad or union member)")
            continue
        # The declared types, sign included, from the declarations themselves; the layout walk above gives the offset, and the
        # two readings must agree on the size.
        own, own_spelled = _sv_declared(word, objs, env)
        got = _sv_access_type(view, access, objs, env)
        if own is None or own[0][0] != "int" or own[1] or own[2] > 1 or got is None or got[0][0] != seen[1]:
            say(f"the lint cannot resolve the integer type of `{word}` or of `{view}{access}` from their declarations and typedef "
                "chains: each is a declared integer scalar (the word may be a one-dimension array of it) whose size and sign are "
                "read down to the C keywords, never taken from a name (not resolved: a name with no one typedef in reach, a "
                "name or keyword that the file or a file under include/ defines as a macro, plain `char`, whose sign is a "
                "compiler flag)")
            continue
        if at[view] + seen[0] != at[word] or got[0] != own[0][1:]:
            differ = "" if got[0] == own[0][1:] else f" ({bits(got[0])} against {bits(own[0][1:])}, by their declarations)"
            say(f"`{view}{access}` is a {got[1]} at {at[view] + seen[0]:#x}, not the {own_spelled} `{word}` at {at[word]:#x}: the "
                f"view must land on the word with the word's own type{differ}")
            continue
        # (ii)'s attestation: the comment at the view's declaration (or at its record type's definition in this file) cites a
        # function that uses the layout. Its absence is refused; the evidence itself is the reviewer's to read.
        held = _sv_declared(view, objs, env)[0]
        record = held[0][1] if held and held[0][0] == "record" else None
        cited = set()
        for spot in [d[3] for d in own_objs.get(view, ())] + own_records.get(record, []):
            cited |= {n for n in re.findall(r"[A-Za-z_]\w*", _sv_comment_above(src, spot))
                      if n not in (word, view, func) and (n in src.funcs or functions(n) or re.fullmatch(r"func_[0-9A-Fa-f]{8}", n))}
        if not cited:
            say(f"`{view}`'s layout is not attested: a comment directly above `{view}`'s declaration in this file"
                + (f", or above the definition of `{record}` when this file has it," if record else "")
                + f" must cite where the layout is attested, by naming a function of the unit other than {func} (one that uses "
                "the view's other members; condition (ii))")
            continue
        _, _, lo, hi, _ = src.funcs[func] if func in src.funcs else (0, 0, 0, 0, 0)
        body = src.lit[lo:hi]
        spelled = r"\b" + r"\s*".join(re.escape(t) for t in re.findall(r"\w+|[^\w\s]", view + access)) + r"(?![\w\[.])"
        if not re.search(spelled, body):
            say(f"the function never uses `{view}{access}`")
            continue
        beside = SYMBOL_VIEW_BESIDE_NOTE in " ".join(note.split())
        mixed = bool(re.search(rf"\b{word}\b", body))
        if beside and func not in SYMBOL_VIEW_BESIDE:
            say(f"`{SYMBOL_VIEW_BESIDE_NOTE}` is ruled for {', '.join(sorted(SYMBOL_VIEW_BESIDE))} only: here the word is reached "
                "only through the view")
        elif mixed and not beside:
            say(f"the function also names `{word}`: the word is reached only through the view"
                + (f" (or the marker says `{SYMBOL_VIEW_BESIDE_NOTE}`)" if func in SYMBOL_VIEW_BESIDE else ""))
        elif beside and not mixed:
            say(f"the marker says `{SYMBOL_VIEW_BESIDE_NOTE}` but the function never names `{word}`")
    return out


def scope_symbols(rev, scope):
    """`name -> address set or None` for the symbols a unit of `scope` links against: at `rev`, or with `rev` None from the working
    tree's symbol files; a name without a row has the address its default `D_XXXXXXXX` / `func_XXXXXXXX` spelling gives."""
    if rev is not None:
        table = symbol_addresses(rev, scope)
    else:
        table, vis = {}, _visible_scopes(scope)
        for fn in sorted(os.listdir("config")) if os.path.isdir("config") else ():
            m = SYMBOL_FILE_RE.fullmatch(f"config/{fn}")
            if m and (vis is None or (f"ovl/{m.group(1)}" if m.group(1) else m.group(2)) in vis):
                with open(f"config/{fn}", encoding="utf-8") as f:
                    for name, addr in SYMBOL_LINE_RE.findall(f.read()):
                        table.setdefault(name, set()).add(int(addr, 16))
    return lambda name: symbol_address(name, table)


def own_renamable(old, new, before, after, proved):
    """The marked function's own rename `old` -> `new` in a [sym] commit (m7-fmscope1fix2 #1), from the scoped symbol rows `before`
    (the parent) and `after` (the commit): a named-to-named change passes ruling 18's `proved` (symbol_rename); a default name
    given a name needs the new name's row at the address the old spelling names, absent before; a name given back to a default
    spelling needs the old name's row at the address that spelling names, gone after. A row that contradicts a default spelling
    (a destination row at another address, or a row kept for the old default name at another one) refuses it."""
    was_spelled, now_spelled = spelled_address(old), spelled_address(new)
    if DEFAULT_NAME_RE.match(new) and now_spelled is None:
        return False            # a default name that spells no address (jtbl_...) is no name of a function
    for name, spelled in ((old, was_spelled), (new, now_spelled)):
        for rows in (before, after):
            if spelled and rows.get(name) and rows[name] != spelled:
                return False    # a row that names another address than the spelling: a conflict, not a rename
    if was_spelled is None and now_spelled is None:
        return proved(old, new)
    if was_spelled is not None and now_spelled is not None:
        return False            # default to default: another address, never a rename
    if was_spelled is not None:
        return after.get(new) == was_spelled and new not in before
    return before.get(old) == now_spelled and old not in after


def sym_renames(subject, old_def, new_def, old_text, new_text, old_path, new_path, parent, commit, own=None):
    """The renames a later commit made in a marked function: {old: new} when the commit is a `[sym]` commit and the change is a
    consistent one-to-one rename of default names into names that are no default names, each the rename that commit recorded
    (review #2 of m7-retrolint1fix: the new name declared nowhere before it, and a file-scope old name declared nowhere after
    it, so a call moved to another existing symbol is no rename); else {} (whatever else changed shows in the final
    comparison).

    `own` (m7-fmscope1fix #1): the (old, new) names of the marked function itself in this commit, when the commit renamed it (found
    by its place). That pair must pass own_renamable (m7-fmscope1fix2 #1: scoped (overlay, address) rows, ruling 18 for
    named-to-named, a default spelling's own address for a return, no conflicting row); st17 func_80108040, named and given back,
    is two such transitions. Every other file-scope name (a
    callee or a global, m7-fmscope1fix #2) needs positive scoped evidence: its new name's symbol row, or the address a default new
    spelling names, equal to the old name's address in that scope. A renamed local keeps the default-name rule alone."""
    if old_def == new_def or not subject.startswith("[sym]"):
        return {}
    scope = scope_of(new_path)
    proved = symbol_rename(parent, commit, scope)
    before, after = symbol_addresses(parent, scope), symbol_addresses(commit, scope)
    # the own pair is checked below; a name given back to the default spelling of its own scoped row (m7-checkhard4 #2) too
    local = local_renamable(old_def, new_def)
    m = rename_map(old_def, new_def, lambda a, b: (a, b) == own or proved(a, b)
                   or bool(DEFAULT_NAME_RE.match(b)) and own_renamable(a, b, before, after, proved) or local(a, b))
    if m is None:
        return {}
    own = own if (own and m.get(own[0]) == own[1]) else None
    if own is not None and not own_renamable(*own, before, after, proved):
        return {}
    for a, b in m.items():
        is_own = own is not None and a == own[0]
        was, now = symbol_address(a, before), symbol_address(b, after)
        if DEFAULT_NAME_RE.match(b) and not is_own and not own_renamable(a, b, before, after, proved):
            # only a return to the default spelling of the old name's own scoped row is a rename (m7-checkhard4 #2); a callee's
            # is accepted by promotion_finding only as the second half of a pair that gave the name (give_backs)
            return {}
        if was and now and was != now:
            return {}           # m7-fmscope1: the new name is another address of the unit's scope: a call moved, not a rename
        if (not is_own and (ADDRESS_NAME_RE.match(a) or declared_at(parent, old_path, old_text, a))
                and not (was and now and was == now)):
            return {}           # m7-fmscope1fix #2: a file-scope rename with no scoped address row for one side proves nothing
        if declared_at(parent, old_path, old_text, b):
            return {}           # the new name stood for a symbol already: a swap, not a rename
        if declared_at(parent, old_path, old_text, a) and declared_at(commit, new_path, new_text, a):
            return {}           # a global whose old name is still declared: the call moved, the symbol was not renamed
        if not DEFAULT_NAME_RE.match(a) and local(a, b) and (declared_at(commit, new_path, new_text, b) or was or now):
            return {}           # FMLOC-Q1 (a): a local's new name shadows a file-scope symbol, macro or type of the unit's scope
    return m


@functools.lru_cache(maxsize=16)
def _compiler_yaml(text):
    import yaml
    return yaml.safe_load(text)


# The extracted source trees cpp_tree hands out, one per (commit, source directory) for the life of this process (m7-fmspeed1:
# extracting and deleting a fresh tree for each of ~1,100 calls was ~2,100 s of a 2,400 s profile of a rename range). Only a
# full 40-hex commit id is reused, like cache_committed: any other revision name is extracted afresh each call. The trees live
# under one private directory removed at exit; a caller that writes into the tree (writable=True) gets its own full copy, so a
# cached tree is never changed. At most TREE_CACHE_MAX trees are kept; one in use is never evicted.
TREE_CACHE_MAX = 32
_tree_cache = collections.OrderedDict()   # (commit sha, source dir) -> Path of the extracted tree
_tree_pins = collections.Counter()
_tree_home = []


def _tree_dir():
    if not _tree_home:
        import atexit
        home = tempfile.mkdtemp(prefix="fakematch-trees-")
        atexit.register(shutil.rmtree, home, True)
        _tree_home.append(home)
    return _tree_home[0]


def tree_key(rev, path):
    """The reuse key of cpp_tree's tree for `path` at `rev`, or None when `rev` is not a full commit id (never reused)."""
    if not re.fullmatch(r"[0-9a-f]{40}", rev):
        return None
    return rev, str(Path(path).parent)


def _extract_tree(rev, path, dest):
    """Write the files cpp_tree needs at `rev` into `dest`; a failed git archive or tar raises (CalledProcessError)."""
    archive = subprocess.check_output(["git", "archive", rev, "include", str(Path(path).parent),
                                       "config/compilers.yaml", "config/units.us.yaml"])
    subprocess.run(["tar", "-x", "-C", str(dest)], input=archive, check=True, capture_output=True)


def _cached_tree(key, rev, path):
    """The cached tree of `key`, extracted on first use; a failed extraction leaves nothing cached."""
    if key in _tree_cache:
        _tree_cache.move_to_end(key)
        return _tree_cache[key]
    staging = Path(tempfile.mkdtemp(dir=_tree_dir()))
    try:
        _extract_tree(rev, path, staging)
    except BaseException:
        shutil.rmtree(staging, ignore_errors=True)
        raise
    _tree_cache[key] = staging
    for old in [k for k in _tree_cache if not _tree_pins[k]][:max(0, len(_tree_cache) - TREE_CACHE_MAX)]:
        shutil.rmtree(_tree_cache.pop(old), ignore_errors=True)
    return staging


@contextmanager
def _source_tree(rev, path, writable):
    key = tree_key(rev, path)
    if key is None or writable:
        with tempfile.TemporaryDirectory(prefix="fakematch-cpp-") as tmp:
            if key is None:
                _extract_tree(rev, path, tmp)
            else:
                _tree_pins[key] += 1
                try:
                    shutil.copytree(_cached_tree(key, rev, path), tmp, dirs_exist_ok=True)
                finally:
                    _tree_pins[key] -= 1
            yield Path(tmp)
        return
    _tree_pins[key] += 1
    try:
        yield _cached_tree(key, rev, path)
    finally:
        _tree_pins[key] -= 1


@contextmanager
def cpp_tree(rev, path, writable=False):
    """The source, headers and PS1 preprocessor command from the selected revision. `writable`: the caller writes into the tree
    (it gets a private copy); otherwise the tree may be shared and must not be changed."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    import configure

    with _source_tree(rev, path, writable) as root:
        units = _compiler_yaml((root / "config/units.us.yaml").read_text())
        unit = units["overlays"] if unit_of(path) else units["units"][Path(path).parts[1]]
        compilers = _compiler_yaml((root / "config/compilers.yaml").read_text())
        compiler = configure.unit_compiler(compilers, unit["compiler"], path)
        flags = configure.cpp_flags(compiler, compiler["g"])
        ps1 = [os.path.abspath(configure.CPP) if "/" in configure.CPP else configure.CPP, *flags]
        yield root, (ps1, pc_game_command(compiler["cpp"]["flags"]))


def pc_game_command(cpp_flags):
    """The PC build's gcc command for a game unit with these compilers.yaml cpp flags: tools/pc/configure_pc.py's own construction
    (game_cpp_command: PC_FLAGS, GAME_WARN, the unit's flags in the host form), never a copied list (m7-checkhard2 r1 P5)."""
    sys.path.insert(0, str(Path(__file__).resolve().parent / "pc"))
    import configure_pc

    return configure_pc.game_cpp_command(list(cpp_flags))


def pp_command(commands, mode):
    """The preprocessor command of `mode` from cpp_tree's (PS1, PC) pair: "ps1" the PS1 build's cpp and flags, "pc" the PC build's gcc
    command for the same unit (pc_game_command)."""
    return commands[0] if mode == "ps1" else commands[1]


PP_MODES = ("ps1", "pc")


def _mode_note(mode):
    """The suffix a refusal found only by the PC build's preprocessor carries."""
    return " (PC preprocessor)" if mode == "pc" else ""


@functools.lru_cache(maxsize=32)
def macro_context(rev, path, name, pc_syntax=False):
    """The PS1 body, active PS1 and PC macros, and PC body from this revision."""
    with cpp_tree(rev, path) as (root, pair):
        commands = (pp_command(pair, "ps1"), pp_command(pair, "pc"))
        if pc_syntax:
            subprocess.run([*commands[1], "-fsyntax-only", path], cwd=root, check=True, capture_output=True)
        bodies, macros = [], []
        for command in commands:
            pp = subprocess.run([*command, "-E", "-P", "-dD", path], cwd=root, check=True,
                                capture_output=True, text=True).stdout
            candidates = definitions(pp).get(name, [])
            if len(candidates) != 1:
                return None
            body, line, _ = candidates[0]
            if any(kind == "pp" for kind, _ in body):
                return None
            active = {}
            for row in pp.splitlines()[:line - 1]:
                if m := re.match(r"#define (\w+)(.*)", row):
                    active[m[1]] = m[2] if m[2].startswith("(") else None
                elif m := re.match(r"#undef (\w+)", row):
                    active.pop(m[1], None)
            bodies.append(body)
            macros.append(active)
        return bodies[0], *macros, bodies[1]


def inline_pc_macro_swap(old_def, new_def, old_path, path, parent, commit, name):
    """One complete #ifdef VERSION_PC / #else block replaced by one split macro statement.
    Surrounding raw tokens must stay identical. Both PS1 and PC definitions must expand identically;
    this does not admit other conditional rewrites or arbitrary edits hidden by preprocessing.
    """
    if old_def is None:
        return ()
    directives = [i for i, (kind, _) in enumerate(old_def) if kind == "pp"]
    for i, start in enumerate(directives):
        if old_def[start] != ("pp", "#ifdef VERSION_PC"):
            continue
        if i + 2 >= len(directives):
            continue
        middle, finish = directives[i + 1:i + 3]
        if old_def[middle] != ("pp", "#else") or old_def[finish] != ("pp", "#endif"):
            continue              # nested directives, #elif and other conditions need their own proof
        prefix, suffix = old_def[:start], old_def[finish + 1:]
        if (len(new_def) <= len(prefix) + len(suffix) or new_def[:len(prefix)] != prefix
                or (suffix and new_def[-len(suffix):] != suffix)):
            continue
        call = new_def[len(prefix):len(new_def) - len(suffix)]
        if (len(call) < 5 or call[0][0] != "id" or call[1] != ("op", "(")
                or call[-2:] != [("op", ")"), ("op", ";")]):
            continue
        depth = 0
        for k, tok in enumerate(call[1:-1], 1):
            depth += 1 if tok == ("op", "(") else -1 if tok == ("op", ")") else 0
            if depth <= 0 and k != len(call) - 2:
                break
        else:
            if depth != 0 or any(k == "pp" for k, _ in call):
                continue
            try:
                before = macro_context(parent, old_path, name)
                after = macro_context(commit, path, name)
            except (KeyError, OSError, subprocess.CalledProcessError, SystemExit):
                continue
            macro = call[0][1]
            if (before and after and before[0] == after[0] and before[3] == after[3] and after[1].get(macro)
                    and after[2].get(macro) and after[1][macro] != after[2][macro]):
                return [("inline VERSION_PC", macro)]
    return ()


RESIDUE_WRITE_OPERATORS = {"++", "--", "=", "+=", "-=", "*=", "/=", "%=", "<<=", ">>=", "&=", "^=", "|="}


def residue_pointer_cast(group):
    """Recognize a flat type name ending in pointer stars, which cannot be a callee expression."""
    end = len(group)
    while end and group[end - 1] == ("op", "*"):
        end -= 1
    return 0 < end < len(group) and all(kind == "id" for kind, _ in group[:end])


def residue_statement_end(definition, start):
    """Find the end of a PS1_RESIDUE call followed by a semicolon."""
    if definition[start:start + 2] != [("id", "PS1_RESIDUE"), ("op", "(")]:
        return None
    openings = [start + 1]
    closed_group = start + 1
    for i in range(start + 2, len(definition)):
        kind, token = definition[i]
        if kind == "pp" or (kind == "op" and (token == ";" or token in RESIDUE_WRITE_OPERATORS)):
            return None
        if (kind, token) == ("op", "("):
            prior = definition[i - 1]
            if (prior[0] == "id" or prior == ("op", "]")
                    or (prior == ("op", ")") and not residue_pointer_cast(definition[closed_group + 1:i - 1]))):
                return None
            openings.append(i)
        elif (kind, token) == ("op", ")"):
            closed_group = openings.pop()
            if not openings:
                if i > start + 2 and definition[i + 1:i + 2] == [("op", ";")]:
                    return i + 2
                return None
    return None


def residue_insertions(old_def, new_def):
    """Count standalone inserted calls while retaining every old token in order."""
    if old_def is None or len(new_def) <= len(old_def):
        return 0
    old_index = new_index = nesting = inserted = 0
    while new_index < len(new_def):
        prior = old_def[old_index - 1] if old_index else None
        if not nesting and prior in {("op", "{"), ("op", ";"), ("op", "}")}:
            end = residue_statement_end(new_def, new_index)
            if end is not None and old_def[old_index:old_index + end - new_index] != new_def[new_index:end]:
                inserted += 1
                new_index = end
                continue
        token = new_def[new_index]
        if old_def[old_index:old_index + 1] != [token]:
            return 0
        if token in {("op", "("), ("op", "[")}:
            nesting += 1
        elif token in {("op", ")"), ("op", "]")}:
            nesting -= 1
        old_index += 1
        new_index += 1
    return inserted if old_index == len(old_def) else 0


def elf_function_bytes(path, name):
    """Read the complete, nonempty function extent from a linked PS1 ELF."""
    from elftools.elf.elffile import ELFFile

    with path.open("rb") as f:
        elf = ELFFile(f)
        if elf["e_type"] != "ET_EXEC" or elf["e_machine"] != "EM_MIPS" or elf.elfclass != 32 or not elf.little_endian:
            return None
        symtab = elf.get_section_by_name(".symtab")
        symbols = [s for s in (symtab.get_symbol_by_name(name) or []) if s["st_info"]["type"] == "STT_FUNC"
                   and isinstance(s["st_shndx"], int)] if symtab is not None else []
        if len(symbols) != 1:
            return None
        symbol = symbols[0]
        section = elf.get_section(symbol["st_shndx"])
        offset = symbol["st_value"] - section["sh_addr"]
        size = symbol["st_size"]
        if section["sh_flags"] & 4 and size > 0 and 0 <= offset <= section["sh_size"] - size:
            return section.data()[offset:offset + size]
    return None


@functools.lru_cache(maxsize=16)
def linked_function_bytes(rev, scope, name):
    """Build the normal link in private scratch from the named Git revision."""
    from elftools.common.exceptions import ELFError

    source = Path.cwd()
    target = f"build/us/{scope}.elf"
    scratch = Path.home() / ".cache/mml-tmp/fakematch"
    try:
        scratch.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="fakematch-link-", dir=scratch) as tmp:
            root = Path(tmp)
            archive = subprocess.check_output(["git", "archive", rev], timeout=60)
            subprocess.run(["tar", "-x", "-C", tmp], input=archive, check=True, capture_output=True, timeout=60)
            # split_asm asks Git which asm files are tracked. The archive is
            # isolated, and all its generated output belongs to this build.
            subprocess.run(["git", "init", "-q"], cwd=root, check=True, capture_output=True, timeout=30)
            maspsx = subprocess.check_output(["git", "rev-parse", f"{rev}:tools/maspsx"], text=True, timeout=30).strip()
            archive = subprocess.check_output(["git", "-C", "tools/maspsx", "archive", maspsx], timeout=60)
            subprocess.run(["tar", "-x", "-C", str(root / "tools/maspsx")], input=archive, check=True,
                           capture_output=True, timeout=60)
            for directory in (".venv", "bin", "extract/us/disc"):
                link = root / directory
                link.parent.mkdir(parents=True, exist_ok=True)
                link.symlink_to(source / directory, target_is_directory=True)
            subprocess.run([".venv/bin/python", "configure.py", "--unit", scope.rsplit("/", 1)[-1]], cwd=root,
                           check=True, capture_output=True, timeout=240)
            subprocess.run(["nice", "ninja", "-j4", target], cwd=root, check=True, capture_output=True, timeout=300)
            return elf_function_bytes(root / target, name)
    except (OSError, subprocess.SubprocessError, ELFError):
        return None


def pc_residue_insertion(old_def, new_def, old_path, path, parent, commit, name):
    """Prove H-Q1's insertion shape, active macro semantics, and linked PS1 identity."""
    scope = scope_of(path)
    count = residue_insertions(old_def, new_def)
    # Without inner directives, macro_context's definitions at the start of the
    # function apply to each inserted call.
    if not count or scope is None or old_path != path or any(kind == "pp" for kind, _ in new_def):
        return 0
    try:
        after = macro_context(commit, path, name, pc_syntax=True)
    except (KeyError, OSError, subprocess.CalledProcessError, SystemExit):
        return 0
    if not after or after[1].get("PS1_RESIDUE") != "(lv) ((void)0)" or after[2].get("PS1_RESIDUE") != "(lv) ((lv) = 0)":
        return 0
    before_bytes = linked_function_bytes(parent, scope, name)
    return count if before_bytes and before_bytes == linked_function_bytes(commit, scope, name) else 0


def macro_swap(old_def, new_def, old_path, path, parent, commit, name):
    """Prove a change consists of function-like macro name substitutions with identical PS1 expansion."""
    inline = inline_pc_macro_swap(old_def, new_def, old_path, path, parent, commit, name)
    if inline:
        return inline
    if old_def is None or len(old_def) != len(new_def):
        return ()
    swaps = set()
    for i, (before, after) in enumerate(zip(old_def, new_def)):
        if before == after:
            continue
        if before[0] != "id" or after[0] != "id" or new_def[i + 1:i + 2] != [("op", "(")]:
            return ()
        swaps.add((before[1], after[1]))
    if not swaps:
        return ()
    try:
        before = macro_context(parent, old_path, name)
        after = macro_context(commit, path, name)
    except (KeyError, OSError, subprocess.CalledProcessError, SystemExit):
        return ()
    if not before or not after or before[0] != after[0]:
        return ()
    _, old_ps1, old_pc, _ = before
    _, new_ps1, new_pc, _ = after
    for old, new in swaps:
        definitions_at_swap = (old_ps1.get(old), old_pc.get(old), new_ps1.get(new), new_pc.get(new))
        if not all(definitions_at_swap) or old_ps1[old] == old_pc[old] or new_ps1[new] == new_pc[new]:
            return ()
    return sorted(swaps)


# DE2ACC-Q1 (a), user 2026-12-07 (m7-macroproof1): an expression replaced by a macro call whose PS1 and PC preprocessed expansions
# give the same tokens (one outer parenthesis pair allowed where it cannot change the parse; docs/hard/hard-m7-macroproof1.md).
EXPANSION_SENTINEL = "__fakematch_expansion_swap_{}_{}"


def _macro_calls(toks, macros):
    """[(start, end)] of the outermost invocations in `toks` (raw (kind, text) tokens) of the macros in `macros` ({name: params or
    None}): a function-like one with its balanced argument list, an object-like one alone; None when an argument list is unbalanced."""
    out, k = [], 0
    while k < len(toks):
        kind, tok = toks[k]
        if kind != "id" or tok not in macros:
            k += 1
            continue
        if macros[tok] is None:
            out.append((k, k + 1))
            k += 1
            continue
        if toks[k + 1:k + 2] != [("op", "(")]:
            k += 1                  # a function-like name without arguments is no invocation
            continue
        depth, j = 0, k + 1
        while j < len(toks):
            depth += 1 if toks[j] == ("op", "(") else -1 if toks[j] == ("op", ")") else 0
            if depth == 0:
                break
            j += 1
        if j == len(toks):
            return None
        out.append((k, j + 1))
        k = j + 1
    return out


def _expansion_sites(old_def, new_def, macros):
    """[(old start, old end, new start, new end)] of the token runs of `old_def` that `new_def` replaces by one outermost call of a
    macro in `macros` each, when every other token is unchanged; None for any other change (or none)."""
    calls = _macro_calls(new_def, macros)
    if calls is None:
        return None
    matcher = difflib.SequenceMatcher(None, old_def, new_def, autojunk=False)
    matched = {}
    for a, b, size in matcher.get_matching_blocks():
        for t in range(size):
            matched[b + t] = a + t
    sites = []
    for s, e in calls:
        if s == 0 or e >= len(new_def) or s - 1 not in matched or e not in matched:
            continue                # the body's first and last tokens are no macro call; refused below when it changed
        lo, hi = matched[s - 1] + 1, matched[e]
        if lo < hi and old_def[lo:hi] != new_def[s:e]:
            sites.append((lo, hi, s, e))
    if not sites:
        return None
    rebuilt, at = [], 0
    for lo, hi, s, e in sites:
        rebuilt += new_def[at:s] + old_def[lo:hi]
        at = e
    rebuilt += new_def[at:]
    return sites if rebuilt == old_def else None


def _sentinel_text(definition, ranges, side):
    """The definition's tokens joined by spaces, each range (start, end) between its open and close sentinel identifiers."""
    opens = {start: k for k, (start, _) in enumerate(ranges)}
    closes = {end: k for k, (_, end) in enumerate(ranges)}
    out = []
    for i, (_, tok) in enumerate(definition + [("", "")]):
        if i in closes:
            out.append(EXPANSION_SENTINEL.format(side, f"close{closes[i]}"))
        if i in opens:
            out.append(EXPANSION_SENTINEL.format(side, f"open{opens[i]}"))
        out.append(tok)
    return " ".join(out).rstrip() + "\n"


def _sentinel_expansion(rev, path, text, name, definition, ranges, side):
    """{mode: preprocessed definition tokens} of `name` for the PS1 and the PC preprocessor, from `path` at `rev` whose text is cut
    before the definition's first line and followed by the definition with sentinels around `ranges`. None when the file's
    definition is not `definition`, the cut changes the preprocessed definition (its sentinels removed: compared with
    macro_context's), or anything fails."""
    found = definitions(text).get(name) or []
    if len(found) != 1 or found[0][0] != definition or any(kind == "pp" for kind, _ in definition):
        return None
    line = found[0][1]
    synthetic = "".join(text.splitlines(keepends=True)[:line - 1]) + "\n" + _sentinel_text(definition, ranges, side)
    context = macro_context(rev, path, name)
    if not context:
        return None
    out = {}
    with cpp_tree(rev, path, writable=True) as (root, pair):
        (root / path).write_text(synthetic)
        for mode, real in (("ps1", context[0]), ("pc", context[3])):
            pp = subprocess.run([*pp_command(pair, mode), "-E", "-P", str(path)], cwd=root, check=True,
                                capture_output=True, text=True).stdout
            got = definitions(pp).get(name) or []
            if len(got) != 1 or any(kind == "pp" for kind, _ in got[0][0]):
                return None
            body = list(got[0][0])
            if [t for t in body if not t[1].startswith(EXPANSION_SENTINEL.format(side, ""))] != list(real):
                return None
            out[mode] = body
    return out


def _sentinel_pieces(body, count, side):
    """(outside runs, inside runs) of a preprocessed body between its sentinels: count + 1 outside, count inside; None unless each
    sentinel appears once, in order."""
    marks = [(i, t[1]) for i, t in enumerate(body) if t[1].startswith(EXPANSION_SENTINEL.format(side, ""))]
    want = [EXPANSION_SENTINEL.format(side, f"{w}{k}") for k in range(count) for w in ("open", "close")]
    if [t for _, t in marks] != want:
        return None
    outside, inside, at = [], [], 0
    for k in range(count):
        o, c = marks[2 * k][0], marks[2 * k + 1][0]
        outside.append(body[at:o])
        inside.append(body[o + 1:c])
        at = c + 1
    outside.append(body[at:])
    return outside, inside


ASSIGN_OPS = {"=", "+=", "-=", "*=", "/=", "%=", "<<=", ">>=", "&=", "^=", "|="}


def _whole_expression(run):
    """True when `run` (preprocessed tokens) is non-empty, balanced in (), [] and {}, and holds no comma outside them: a whole
    expression that one more pair of parentheses around it cannot split (no `;` either)."""
    depth = 0
    for _, tok in run:
        if tok in ("(", "[", "{"):
            depth += 1
        elif tok in (")", "]", "}"):
            depth -= 1
            if depth < 0:
                return False
        elif tok in (",", ";") and depth == 0:
            return False
    return bool(run) and depth == 0


def _paren_place(before, after):
    """True when a parenthesized expression between the tokens `before` and `after` stands where the extra pair cannot change the
    parse: a whole call argument (`f(`/`,` on the left, `,`/`)` on the right; `(` only after a callee: a name that is no keyword,
    `)` or `]`), a whole brace initializer element (`{`/`,` .. `,`/`}`) or the whole right side of an assignment or initializer
    (`=` and the assignment operators .. `;`/`,`/`}`)."""
    if len(before) < 2 or not after:
        return False
    left, right, callee = before[-1], after[0], before[-2]
    if left == ("op", "("):
        call = (callee[0] == "id" and callee[1] not in FIXED_IDS) or callee in (("op", ")"), ("op", "]"))
        return call and right[1] in (",", ")")
    if left == ("op", ","):
        return right[1] in (",", ")", "}")
    if left == ("op", "{"):
        return right[1] in (",", "}")
    if left[0] == "op" and left[1] in ASSIGN_OPS:
        return right[1] in (";", ",", "}")
    return False


def macro_expansion_swap(old_def, new_def, old_path, path, parent, commit, name):
    """[(macro, count)] when the change replaces token runs by macro calls whose preprocessed expansions equal them, for the PS1
    and the PC preprocessor alike (an extra outer parenthesis pair allowed only at a call argument, initializer or assignment right
    side: `_paren_place`), and changes nothing else; () otherwise (any doubt, error or missing context: fail closed)."""
    if old_def is None or old_def == new_def or old_path != path:
        return ()
    try:
        after = macro_context(commit, path, name)
        if not after:
            return ()
        # a macro both preprocessors define at the definition, function-like in both or object-like in both
        macros = {m: v for m, v in after[1].items() if m in after[2] and (v is None) == (after[2][m] is None)}
        sites = _expansion_sites(list(old_def), list(new_def), macros)
        if not sites:
            return ()
        old_text, new_text = git_show(parent, old_path), git_show(commit, path)
        if old_text is None or new_text is None:
            return ()
        old_pp = _sentinel_expansion(parent, old_path, old_text, name, list(old_def), [(lo, hi) for lo, hi, _, _ in sites], "old")
        new_pp = _sentinel_expansion(commit, path, new_text, name, list(new_def), [(s, e) for _, _, s, e in sites], "new")
    # fail closed: any tool error leaves the old refusal standing; SystemExit too (configure.unit_compiler and its override
    # validator raise it on a missing or invalid compiler configuration), never KeyboardInterrupt (m7-macroproof1fix1)
    except (Exception, SystemExit):  # noqa: BLE001
        return ()
    if not old_pp or not new_pp:
        return ()
    for mode in PP_MODES:
        olds = _sentinel_pieces(old_pp[mode], len(sites), "old")
        news = _sentinel_pieces(new_pp[mode], len(sites), "new")
        if not olds or not news or olds[0] != news[0]:
            return ()
        outside = olds[0]
        for k, (was, now) in enumerate(zip(olds[1], news[1])):
            if now == was and was:
                continue
            if not (len(now) == len(was) + 2 and now[0] == ("op", "(") and now[-1] == ("op", ")") and now[1:-1] == was
                    and _whole_expression(was) and _paren_place(outside[k], outside[k + 1])):
                return ()
    counts = collections.Counter(new_def[s][1] + ("()" if macros[new_def[s][1]] is not None else "") for _, _, s, _ in sites)
    return sorted(counts.items())


def body_rename_edits(old_def, new_def):
    """Yield the identifier substitutions, including the optional removal of a member's zero index."""
    from devicelint import c_int

    i = j = 0
    edits = []
    while i < len(old_def) and j < len(new_def):
        before, after = old_def[i], new_def[j]
        if before == after:
            i, j = i + 1, j + 1
            continue
        if before[0] != "id" or after[0] != "id" or {before[1], after[1]} & FIXED_IDS:
            return ()
        member = i > 0 and old_def[i - 1][1] in (".", "->")
        suffix = old_def[i + 1:i + 4]
        collapse = (member and len(suffix) == 3 and suffix[0] == ("op", "[") and suffix[1][0] == "num"
                    and c_int(suffix[1][1]) == 0 and suffix[2] == ("op", "]")
                    and new_def[j + 1:j + 2] != [("op", "[")])
        edits.append((i, j, before[1], after[1], member, collapse))
        i, j = i + (4 if collapse else 1), j + 1
    return edits if i == len(old_def) and j == len(new_def) else ()


@functools.lru_cache(maxsize=64)
def preprocessed_unit(rev, path, mode="ps1", edits=()):
    """(headers, tokens, macros) of `path`'s translation unit at `rev`, preprocessed with the PS1 build's cpp and flags (`mode` "ps1") or
    the PC build's view (`mode` "pc", pp_command): the headers the preprocessor read (repo paths), the C tokens of its output
    [(kind, text, file, line)], line markers dropped (they place a token only; a string or character literal is one token), and every
    macro definition it saw ({name: ((params or None, replacement tokens), ...)}, all definitions of a name: m7-checkhard2). `edits`:
    ((header, ((start, end, text), ...)), ...) replacements made in the headers at `rev` before preprocessing (_changes_land's markers)."""
    with cpp_tree(rev, path, writable=bool(edits)) as (root, pair):
        for header, spans in edits:
            text = (root / header).read_text()
            for start, end, repl in sorted(spans, reverse=True):
                text = text[:start] + repl + text[end:]
            (root / header).write_text(text)
        pp = subprocess.run([*pp_command(pair, mode), "-E", "-dD", path], cwd=root, text=True, capture_output=True, check=True).stdout
    headers, toks, where, line, macros = set(), [], path, 1, {}
    for row in pp.split("\n"):
        m = re.match(r'#\s*(?:line\s+)?(\d+)\s+"([^"]*)"', row)
        if m:
            line, where = int(m[1]), os.path.normpath(m[2])
            if where.endswith(".h") and not os.path.isabs(where):      # the repo's headers (the PC view also reads the host's own)
                headers.add(where)
            continue
        if row:
            located, macro = _preprocessed_row(row, where, line)
            toks.extend(located)
            if macro is not None:
                macros.setdefault(macro[0], []).append(macro[1])
        line += 1
    return frozenset(headers), tuple(toks), {k: tuple(v) for k, v in macros.items()}


@functools.lru_cache(maxsize=16384)
def _preprocessed_row(row, where, line):
    """Immutable tokens or a macro from one non-marker row in cpp output."""
    m = re.match(r"#define (\w+)(\([^)]*\))?(.*)$", row)
    if m:
        params = tuple(p.strip() for p in m[2][1:-1].split(",") if p.strip()) if m[2] else None
        body = tuple(t for k, t in flat_tokens(m[3]) if k != "eol")
        return (), (m[1], (params, body))
    if re.match(r"#undef \w+", row):
        return (), None
    return tuple((k, t, where, line) for k, t in flat_tokens(row) if k != "eol"), None


def flat_tokens(text, spans=None):
    """[(kind, text)] of C text with comments, whitespace and line splices dropped. A preprocessor directive is not one token here:
    its `#` (kind "pp") and its tokens are listed like the rest, closed by an ("eol", "") token, so a member declared in a macro is compared
    token by token too. `spans`, a list, gets each token's (start, end) offset in `text` (None for an "eol")."""
    out, bol, in_pp = [], True, False
    for m in LEX_RE.finditer(text):
        kind, t = m.lastgroup, m[0]
        if kind == "ws":
            if "\n" in t:
                if in_pp:
                    out.append(("eol", ""))
                    if spans is not None:
                        spans.append(None)
                in_pp, bol = False, True
            continue
        if kind in ("com", "cont"):
            continue
        if bol and t == "#":
            in_pp, kind = True, "pp"
        bol = False
        out.append((kind, t))
        if spans is not None:
            spans.append(m.span())
    if in_pp:
        out.append(("eol", ""))
        if spans is not None:
            spans.append(None)
    return out


def _index_is(toks, i, value):
    """True when toks[i:i + 3] is `[ value ]` (any spelling of the integer)."""
    from devicelint import c_int

    return (len(toks) >= i + 3 and toks[i][1] == "[" and toks[i + 1][0] == "num" and c_int(toks[i + 1][1]) == value
            and toks[i + 2][1] == "]")


MEMBER_ROLES = {"member", "access"}


def token_roles(toks, *, file_scope=False):
    """{token index: role} of every identifier (no keyword or base type) in a list of C tokens (kind, text, ...) without directives:
    "member" a struct or union member declarator (in a record body, outside every parenthesis the body opened, before `;`, `,`,
    `[` or `:`), "access" a member after `.` or `->`, "tag" after struct/union/enum, "typedef" any other identifier of a
    file-scope typedef declaration outside a record body (conservative: a function type's parameter names count too), and
    "parenthesized" any identifier inside parentheses of a record body (a parenthesized declarator like `int (*cb)(int);` or
    `int (f);`, and its parameter names), and "ordinary" everything else (functions, objects, parameters, enumerators, a type
    name where it is used)."""
    out, stack, paren, in_typedef, opens = {}, [], 0, False, []
    for k, tok in enumerate(toks):
        kind, text = tok[0], tok[1]
        if text == "{":
            head = [t[1] for t in toks[max(0, k - 2):k]]
            stack.append(("record" if {"struct", "union"} & set(head) else "enum" if "enum" in head else "block", paren))
        elif text == "}":
            if stack:
                stack.pop()
        elif text == "(":
            paren += 1
            opens.append(k)
        elif text == ")":
            paren -= 1
            if opens:
                opens.pop()
        elif text == "typedef" and not stack:
            in_typedef = True
        elif text == ";" and not stack:
            in_typedef = False
        elif kind == "id" and text not in FIXED_IDS:
            prev = toks[k - 1][1] if k else ""
            nxt = toks[k + 1][1] if k + 1 < len(toks) else ""
            if prev in (".", "->") or _offsetof_designator(toks, k, opens):
                out[k] = "access"
            elif (stack and stack[-1][0] == "record" and paren == stack[-1][1] and prev not in ("struct", "union", "enum")
                  and nxt in (";", ",", "[", ":")):
                out[k] = ("member" if not file_scope or (paren == 0 and all(frame[0] == "record" for frame in stack))
                          else "block member")
            elif stack and stack[-1][0] == "record" and paren > stack[-1][1]:
                out[k] = "parenthesized"
            elif prev in ("struct", "union", "enum"):
                out[k] = "tag"
            elif in_typedef and not stack:
                out[k] = "typedef"
            else:
                out[k] = "ordinary"
    return out


def _offsetof_designator(toks, k, opens):
    """True when toks[k] is the member designator of `__builtin_offsetof(T, k)`: the last argument, a lone identifier, of the
    builtin's call (the PC build's STG_OFF). The PS1 build's spelling `&((T *)0)->k` is an access already."""
    return (bool(opens) and toks[k - 1][1] == "," and k + 1 < len(toks) and toks[k + 1][1] == ")" and opens[-1] >= 1
            and toks[opens[-1] - 1][1] == "__builtin_offsetof" and opens[-1] + 2 < k)


def _header_designator(toks, i, spans):
    """True when toks[i] of a header (flat_tokens) is the member argument of an offset macro call outside every directive:
    `NAME ( Type , i )`, as in `STATIC_ASSERT(STG_OFF(StgRec, f44) == 0x44, ...)`. Only the shape is read here: _changes_land
    proves where it lands (a member access `->i` under the PS1 preprocessor, a `__builtin_offsetof` designator under the PC one)."""
    if any(start < i < end for start, end in spans):
        return False
    return (i >= 4 and i + 1 < len(toks) and toks[i - 1] == ("op", ",") and toks[i + 1] == ("op", ")")
            and toks[i - 2][0] == "id" and toks[i - 3] == ("op", "(") and toks[i - 4][0] == "id")


def _call_open(toks, close):
    """The index of the `(` that the `)` at toks[close] closes, or None."""
    depth = 0
    for k in range(close, -1, -1):
        if toks[k][1] == ")":
            depth += 1
        elif toks[k][1] == "(":
            depth -= 1
            if not depth:
                return k
    return None


def _assert_label(old, new, i, j, designators, spans):
    """The role `label NAME ARG` when old[i] -> new[j] of a header is the label of a file-scope assertion call whose offset designator
    the same commit renamed, else None: the last argument of an outermost `NAME ( ... , label )` outside every directive, both sides,
    and the label changes exactly as the designator inside the same call: `STATIC_ASSERT(STG_OFF(StgRec, f44) == 0x44, stgrec_off_f44)`
    -> `(..., vel_x) ..., stgrec_off_vel_x)` (the old label ends with the designator's old name, the new one is that stem + its new name).
    _assert_labels then requires every definition of NAME to use that argument only through `#` or `##` (a string or a pasted name)."""
    if any(start < i < end for start, end in spans):
        return None
    if not (old[i - 1] == new[j - 1] == ("op", ",") and old[i + 1:i + 2] == new[j + 1:j + 2] == [("op", ")")]):
        return None
    o, n = _call_open(old, i + 1), _call_open(new, j + 1)
    if o is None or n is None or o < 1 or old[o - 1][0] != "id" or old[o - 1] != new[n - 1]:
        return None
    depth = 0
    for k in range(o):
        depth += {"(": 1, ")": -1}.get(old[k][1], 0)
    if depth:
        return None
    args = 0
    nest = 0
    for k in range(o + 1, i):
        nest += {"(": 1, ")": -1}.get(old[k][1], 0)
        args += old[k][1] == "," and not nest
    la, lb = old[i][1], new[j][1]
    for di, dj in designators:
        if o < di < i and n < dj < j:
            da, db = old[di][1], new[dj][1]
            if la.endswith(da) and lb == la[:len(la) - len(da)] + db:
                return f"label {old[o - 1][1]} {args}"
    return None


def _pair_places(pairs, places):
    """The (i, j) place of each changed pair of header_map, in pair order (None for an unchanged one)."""
    it = iter(places)
    return [next(it) if sp else None for _, _, _, sp, _ in pairs]


def name_roles(toks):
    """{identifier: {role: first token}} of a preprocessed unit (token_roles by name)."""
    out = {}
    for k, role in token_roles(toks).items():
        out.setdefault(toks[k][1], {}).setdefault(role, toks[k])
    return out


def _directive_spans(toks):
    """[(start, end)] of the directives of flat_tokens output: the `#` token up to and including its ("eol", "") token."""
    out, start = [], None
    for k, (kind, _) in enumerate(toks):
        if kind == "pp":
            start = k
        elif kind == "eol" and start is not None:
            out.append((start, k))
            start = None
    return out


def _header_place(toks, i, roles, spans):
    """Why the identifier at toks[i] of a header (flat_tokens) is no member declarator a rename may change, or None. Outside a
    directive it must be a member declarator (token_roles on the header without its directives). Inside one it must stand in the
    replacement text of a `#define`: never the macro's name, a parameter, or a conditional, #include or #undef (where it lands
    in the unit is checked on the preprocessed tokens)."""
    for start, end in spans:
        if start < i < end:
            word = toks[start + 1][1] if start + 1 < end else ""
            if word != "define":
                return f"a #{word} directive"
            if i == start + 2:
                return "a macro name"
            if toks[start + 3:start + 4] == [("op", "(")]:
                k = start + 4
                while k < end and toks[k][1] != ")":
                    k += 1
                if i <= k:
                    return "a macro parameter"
            return None
    role = roles.get(i)
    if role != "member":
        return f"a{'n' if role in ('ordinary', 'access') else ''} {role} name, not a struct or union member declarator"
    return None


def _header_roles(toks, spans, *, file_scope=False):
    """token_roles of a header's flat tokens with its directives left out, keyed by the index in the full list."""
    inside = {k for start, end in spans for k in range(start, end + 1)}
    keep = [k for k in range(len(toks)) if k not in inside]
    return {keep[k]: role for k, role in token_roles([toks[k] for k in keep], file_scope=file_scope).items()}


@functools.lru_cache(maxsize=256)
def header_map(before, commit, path, *, unit_source=False):
    """The identifier pairs of one header or source diff: [(old, new, pad, spans, role)] at every place where the new text has another identifier
    (pad: the one-element array declarator `x[1]` became the scalar `y`, ruling 8's pad386[0] -> f386), [] for an unchanged
    file, or a reason string when any other token changed, was added or was removed, or when a changed identifier is no
    struct or union member declarator (m7-renamefm1fix8: an extern, typedef, macro name or parameter, function, enum
    constant, tag, conditional or parenthesized declarator is refused). spans: the changed token's (start, end) offsets in the old and
    the new text, None for an unchanged one. In a unit source the raw tokens must be file-scope member declarations or accesses.
    Only declarations supply the map. Each changed token is checked where it lands (_changes_land)."""
    old, new = git_show(before, path), git_show(commit, path)
    if old is None or new is None:
        return f"{path} added or removed"
    if old == new:
        return []
    old_at, new_at = [], []
    old, new = flat_tokens(old, old_at), flat_tokens(new, new_at)
    old_spans, new_spans = _directive_spans(old), _directive_spans(new)
    old_roles = _header_roles(old, old_spans, file_scope=unit_source)
    new_roles = _header_roles(new, new_spans, file_scope=unit_source)
    pairs, places, designators, i, j = [], [], set(), 0, 0
    while i < len(old) and j < len(new):
        a, b = old[i], new[j]
        if a[0] == "id" and b[0] == "id" and not ({a[1], b[1]} & FIXED_IDS):
            access = unit_source and old_roles.get(i) == new_roles.get(j) == "access"
            collapse = a != b and _index_is(old, i + 1, 0 if access else 1) and new[j + 1:j + 2] != [("op", "[")]
            pad = collapse and not access
            if a != b and not unit_source and _header_designator(old, i, old_spans) and _header_designator(new, j, new_spans):
                access, designators = True, designators | {(i, j)}
            pairs.append((a[1], b[1], pad, (old_at[i], new_at[j]) if a != b else None, "access" if access else "member"))
            if a != b:
                places.append((i, j))
            i, j = i + (4 if collapse else 1), j + 1
            continue
        if a != b:
            return f"`{a[1]}` -> `{b[1]}` in {path} (not an identifier replacement)"
        i, j = i + 1, j + 1
    if i < len(old) or j < len(new):
        return f"tokens {'removed from' if i < len(old) else 'added to'} {path}"
    labels = {}
    for i, j in places:
        got = None if unit_source or (i, j) in designators else _assert_label(old, new, i, j, designators, old_spans)
        if got:
            labels[(i, j)] = got
    if labels:
        pairs = [(a, b, pad, sp, labels.get(place, role)) for (a, b, pad, sp, role), place in zip(pairs, _pair_places(pairs, places))]
    for i, j in places:
        if unit_source:
            if old_roles.get(i) == new_roles.get(j) and old_roles.get(i) in MEMBER_ROLES:
                continue
            return f"`{old[i][1]}` -> `{new[j][1]}` in {path} is outside a file-scope member declaration or access"
        if (i, j) in designators:
            continue            # an offset macro's member argument: a renamed member's use, proved where it lands
        if (i, j) in labels:
            continue
        why = _header_place(old, i, old_roles, old_spans) or _header_place(new, j, new_roles, new_spans)
        if why:
            return (f"`{old[i][1]}` -> `{new[j][1]}` in {path}: {why} (the rename-only proof takes struct or union member "
                    "renames only)")
    return pairs


def _declarator(piece):
    """(stars-and-name start, name index) when `piece` (tokens) is `*`* NAME (`[` ... `]`)* (`:` NUM)?, else None."""
    end = len(piece)
    if end >= 2 and piece[end - 2][1] == ":" and piece[end - 1][0] == "num":
        end -= 2
    while end and piece[end - 1][1] == "]":
        depth, k = 0, end - 1
        while k >= 0:
            depth += {"]": 1, "[": -1}.get(piece[k][1], 0)
            if not depth:
                break
            k -= 1
        if k < 0 or any(t[1] in ("(", ")", "{", "}", "=", ",", ";") or t[0] in ("pp", "eol", "str") for t in piece[k:end]):
            return None
        end = k
    if not end or piece[end - 1][0] != "id" or piece[end - 1][1] in FIXED_IDS - BASE_TYPES:
        return None
    name, start = end - 1, end - 1
    while start and piece[start - 1][1] == "*":
        start -= 1
    return start, name


def one_declarator_each(toks):
    """flat_tokens with every declaration list `SPEC d1, d2, ...;` written as `SPEC d1; SPEC d2; ...` (m7-renameproof1 item 4b): the
    same members of the same types in the same order, so the layout is unchanged. Only plain declarators are split (`*`s, a name,
    array bounds, a bit-field width) after a specifier of identifiers; a list with an initializer, a parenthesis or a brace inside,
    or anything else, is left as it is."""
    out, seg = [], []

    def flush(seg):
        body = seg[:-1]
        depth, cuts = 0, []
        for k, t in enumerate(body):
            depth += {"[": 1, "]": -1}.get(t[1], 0)
            if t[1] == "," and not depth:
                cuts.append(k)
        if not cuts or any(t[1] in ("(", ")", "{", "}", "=") or t[0] in ("pp", "eol", "str") for t in body):
            return seg
        pieces = [body[a + 1:b] for a, b in zip([-1] + cuts, cuts + [len(body)])]
        first = _declarator(pieces[0])
        if first is None or not first[0] or not all(t[0] == "id" for t in pieces[0][:first[0]]):
            return seg
        spec = pieces[0][:first[0]]
        decls = [pieces[0][first[0]:]]
        for piece in pieces[1:]:
            got = _declarator(piece)
            if got is None or got[0]:
                return seg
            decls.append(piece)
        return [t for d in decls for t in spec + d + [("op", ";")]]

    head = 0
    for t in toks:
        if head:
            out.append(t)               # a directive's `define NAME`: never a specifier
            head -= 1
        elif t[1] in ("{", "}") or t[0] in ("pp", "eol"):
            out += seg + [t]
            seg = []
            head = 2 if t[0] == "pp" else 0
        elif t[1] == ";":
            out += flush(seg + [t])
            seg = []
        else:
            seg.append(t)
    return out + seg


def _records_holding(toks, names):
    """The normalized token texts (one_declarator_each) of every whole file-scope declaration (or definition) in a preprocessed unit
    holding a record (struct or union body) that declares one of `names` (m7-renameproof1fix1, r2 review P2): each text keeps the
    record's kind, tag, typedef and declarator names and every enclosing aggregate, so a struct turned union, a renamed tag or
    layouts exchanged between two named records all differ; only declaration lists split one declarator each compare equal."""
    roles, out, stack = token_roles(toks), set(), []
    start, depth = 0, 0          # the current file-scope declaration's first token
    hit = False                  # it holds a record that declares one of `names`
    for k, t in enumerate(toks):
        if t[1] == "{":
            head = [x[1] for x in toks[max(0, k - 2):k]]
            stack.append(bool({"struct", "union"} & set(head)))
            depth += 1
            body = not stack[-1] and depth == 1 and k and toks[k - 1][1] == ")"
            if body:
                stack[-1] = "function"
        elif t[1] == "}" and stack:
            kind = stack.pop()
            depth -= 1
            if not depth and kind == "function":        # a function definition ends at its closing brace
                if hit:
                    out.add(tuple(one_declarator_each([x[:2] for x in toks[start:k + 1]])))
                start, hit = k + 1, False
        elif t[1] == ";" and not depth:
            if hit:
                out.add(tuple(one_declarator_each([x[:2] for x in toks[start:k + 1]])))
            start, hit = k + 1, False
        elif t[0] == "id" and t[1] in names and roles.get(k) == "member" and stack and stack[-1] is True:
            hit = True
    return sorted(out)


def header_steps(before, commit, old_path, old_text, names):
    """The real parents X of `commit` from which its rename proof may start instead of `before` (m7-renameproof1 item 4b): X holds
    `old_path` as `old_text` (the body did not change in between: the commits between are header-only steps of their own, and the
    simplified path history folds them into this one), and every record that declares one of `names` (the body's renamed old
    names) is the same at `before` and at X under both preprocessors, but for declaration lists split into one declarator each
    (`u8 a, b;` -> `u8 a; u8 b;`): a type, an order (offset) or a member added or dropped in those records still fails, and so
    does a change of kind (struct/union), tag, typedef name or enclosing aggregate (_records_holding compares whole file-scope
    declarations, not bare bodies; m7-renameproof1fix1)."""
    out = []
    for x in git_lines("rev-parse", f"{commit}^@"):
        if x == before or git_show(x, old_path) != old_text or not is_ancestor(before, x):
            continue
        try:
            same = all(_records_holding(preprocessed_unit(before, old_path, mode)[1], names)
                       == _records_holding(preprocessed_unit(x, old_path, mode)[1], names) for mode in PP_MODES)
        except (KeyError, OSError, subprocess.CalledProcessError, SystemExit):
            same = False
        if same and _records_holding(preprocessed_unit(x, old_path, "ps1")[1], names):
            out.append(x)
    return out


def header_rename_map(before, commit, headers, source=None):
    """({old: (new, pad, header)}, [(header, old span, new span, old, new, role)], None) from the supplied declaration files, or ({}, [], reason).
    One old name has one new name and one new name one old name across every changed header; an old name also kept as itself in a changed
    header is no rename. The list holds every changed token's place (_changes_land)."""
    forward, backward, kept, changes = {}, {}, set(), []
    for header in sorted(headers):
        got = header_map(before, commit, header, unit_source=header == source)
        if isinstance(got, str):
            return {}, [], got
        for a, b, pad, spans, role in got:
            if spans:
                changes.append((header, *spans, a, b, role))
                if role == "access" or role.startswith("label "):
                    continue
            if a == b:
                kept.add(a)
            elif forward.setdefault(a, (b, pad, header))[:2] != (b, pad):
                return {}, [], f"{a} -> {b} and {a} -> {forward[a][0]} (an inconsistent rename)"
            elif backward.setdefault(b, a) != a:
                return {}, [], f"{a} -> {b} and {backward[b]} -> {b} (an inconsistent rename)"
    for a in sorted(kept & forward.keys()):
        return {}, [], f"{a} -> {forward[a][0]}, but {a} is kept in a header (a partial rename)"
    for header, _, _, a, b, role in changes:
        if role == "access" and (a not in forward or forward[a][0] != b):
            return {}, [], f"{a} -> {b} in {header} has no matching member declaration"
    return forward, changes, None


SENTINEL = "__fakematch_changed{}_{}"     # (probe tag, change index): the tag is fresh per probe (_sentinel_prefix)


def _unit_names(rev, upath):
    """Every identifier of `upath`'s translation unit at `rev` without markers, under both preprocessors: the output's tokens and every
    macro definition the preprocessor saw (its name, parameters and replacement text), so source and headers are covered."""
    names = set()
    for mode in PP_MODES:
        _, toks, macros = preprocessed_unit(rev, upath, mode)
        names.update(t[1] for t in toks if t[0] == "id")
        for name, defs in macros.items():
            names.add(name)
            for params, body in defs:
                names.update(params or ())
                names.update(body)
    return names


def _sentinel_prefix(names):
    """A marker prefix no identifier in `names` starts with (m7-checkhard2fix r1 P2: an existing identifier of the marker's shape must
    never supply a landing, nor be read as a change index)."""
    tag = 0
    while any(n.startswith(SENTINEL.format(tag, "")) for n in names):
        tag += 1
    return SENTINEL.format(tag, "")


def _changes_land(before, commit, old_path, path, changes):
    """Why a changed header token is not shown to be a member declarator where it lands, or None (m7-checkhard2 r1 P4: one declaration's
    evidence never covers another token of the same spelling, such as an unused `#define UNUSED left` or a declarator under `#if 0`). Each
    changed token, in the old headers and in the new alike, is replaced by a marker of its own and the unit preprocessed again under the PS1
    and the PC build's preprocessor: every place a marker lands must be a struct or union member declarator, and each must land at least once. A changed unit-source access has its own marker and must land as an access exactly once
    in each view that includes it."""
    try:
        names = _unit_names(before, old_path) | _unit_names(commit, path)
    except (KeyError, OSError, subprocess.CalledProcessError, SystemExit):
        return "the old or the new unit does not preprocess"
    prefix = _sentinel_prefix(names)
    marker_re = re.compile(re.escape(prefix) + r"(\d+)")
    for side, rev, upath, k in (("old", before, old_path, 1), ("new", commit, path, 2)):
        by_header = {}
        for n, change in enumerate(changes):
            if change[5].startswith("label "):
                continue        # an assertion label is pasted or stringized, never a token of its own (_assert_labels)
            start, end = change[k]
            by_header.setdefault(change[0], []).append((start, end, f"{prefix}{n}"))
        edits = tuple((h, tuple(v)) for h, v in sorted(by_header.items()))
        landed = set()
        for mode in PP_MODES:
            note = _mode_note(mode)
            try:
                _, toks, _ = preprocessed_unit(rev, upath, mode, edits)
            except (KeyError, OSError, subprocess.CalledProcessError, SystemExit):
                return f"the {side} unit does not preprocess with its changed header tokens marked{note}"
            if upath in by_header:
                # Each occurrence in the whole unit must come from one of the marked source tokens.
                # A macro producing an additional access would leave its original spelling in the output.
                spellings = {old if side == "old" else new for _, _, _, old, new, _ in changes}
                unmarked = next((t for t in toks if t[0] == "id" and t[1] in spellings), None)
                if unmarked:
                    return f"{unmarked[1]} has no source marker at {unmarked[2]}:{unmarked[3]}{note}"
            roles = token_roles(toks, file_scope=upath in by_header)
            accesses = set()
            for i, t in enumerate(toks):
                m = marker_re.fullmatch(t[1]) if t[0] == "id" else None
                if not m:
                    continue
                n = int(m[1])
                if n >= len(changes):
                    return f"a marker `{t[1]}` the probe did not place lands in the {side} unit at {t[2]}:{t[3]}{note}"
                header, _, _, a, b, role = changes[n]
                if role == "access":
                    if roles.get(i) != role or n in accesses:
                        return f"{a} -> {b}: the {side} source access does not land as its own single access{note}"
                    accesses.add(n)
                elif roles.get(i) != "member":
                    return (f"`{a}` -> `{b}` in {header}: the {side} token lands as a{'n' if roles.get(i) in ('ordinary', 'access') else ''} "
                            f"{roles.get(i)} name at {t[2]}:{t[3]}, not a struct or union member declarator (each changed token must "
                            f"declare a member; m7-checkhard2 r1 P4){note}")
                landed.add(n)
        for n, (header, _, _, a, b, role) in enumerate(changes):
            if n not in landed and not role.startswith("label "):
                if role == "access":
                    return f"{a} -> {b}: the {side} source access never reaches either preprocessor view"
                return (f"`{a}` -> `{b}` in {header}: the {side} token does not land as a struct or union member declarator in the "
                        "preprocessed unit (an unused macro text, or a declaration the preprocessor drops: another declaration of the "
                        "same name proves nothing for it; m7-checkhard2 r1 P4)")
    return None


def unit_function(toks, name):
    """The tokens of the one definition of `name` in a preprocessed unit, from the start of its declaration (after the previous
    `;` or `}` at file scope) to its closing brace, or None when the unit has no such definition or more than one."""
    found, depth, k, n = [], 0, 0, len(toks)
    while k < n:
        text = toks[k][1]
        if text == "{":
            depth += 1
        elif text == "}":
            depth = max(0, depth - 1)
        elif depth == 0 and text == name and toks[k][0] == "id" and k + 1 < n and toks[k + 1][1] == "(":
            j, par = k + 1, 0
            while j < n:
                par += {"(": 1, ")": -1}.get(toks[j][1], 0)
                if par == 0:
                    break
                j += 1
            if j + 1 < n and toks[j + 1][1] == "{":
                e, b = j + 1, 0
                while e < n:
                    b += {"{": 1, "}": -1}.get(toks[e][1], 0)
                    if b == 0:
                        break
                    e += 1
                h = k
                while h > 0 and toks[h - 1][1] not in (";", "}"):
                    h -= 1
                found.append(toks[h:e + 1])
                k = e + 1
                continue
        k += 1
    return found[0] if len(found) == 1 else None


def _member_uses(names, source, unit, side):
    """Why the renamed names are not used in a body only as source-level member accesses, or None. In the source body (`source`)
    every use must follow `.` or `->`; in the PS1-preprocessed body (`unit`) too, and as many times, so no use of a renamed name
    is produced, moved into or dropped from a macro expansion (m7-renamefm1fix7 review P2)."""
    for x in sorted(names):
        raw = [k for k, t in enumerate(source) if t[0] == "id" and t[1] == x]
        for k in raw:
            if not k or source[k - 1][1] not in (".", "->"):
                was = " ".join(t[1] for t in source[max(0, k - 3):k + 3])
                return f"the {side} body uses {x} other than as a member access `.{x}`/`->{x}` (at `{was}`)"
        pp = [k for k, t in enumerate(unit) if t[0] == "id" and t[1] == x]
        bad = [unit[k] for k in pp if not k or unit[k - 1][1] not in (".", "->")]
        if bad:
            return f"the {side} preprocessed body uses {x} other than as a member access at {bad[0][2]}:{bad[0][3]}"
        if len(pp) != len(raw):
            return (f"the {side} body has {len(raw)} use(s) of {x} and its preprocessed body {len(pp)} (a member name produced or "
                    "dropped by macro expansion)")
    return None


def _invocations(toks, macros):
    """[(name, [argument token lists])] of every macro name followed by `(` in `toks` (texts), nested ones included: a function-like
    macro's invocation, or an object-like macro's name before a parenthesis (an alias such as `#define A DROP` turns `A(x)` into an
    invocation of DROP: m7-checkhard2 r1 P3; _macro_targets resolves it)."""
    out = []
    for i, t in enumerate(toks):
        if t not in macros or i + 1 >= len(toks) or toks[i + 1] != "(":
            continue
        args, cur, depth, j = [], [], 0, i + 1
        while j < len(toks):
            x = toks[j]
            if x == "(":
                depth += 1
                if depth == 1:
                    j += 1
                    continue
            elif x == ")":
                depth -= 1
                if depth == 0:
                    break
            elif x == "," and depth == 1:
                args.append(cur)
                cur = []
                j += 1
                continue
            cur.append(x)
            j += 1
        args.append(cur)
        out.append((t, args))
    return out


def _group_end(toks, j):
    """The index of the `)` closing the parenthesized group that opens at toks[j], or None when it is not closed."""
    depth = 0
    for k in range(j, len(toks)):
        if toks[k] == "(":
            depth += 1
        elif toks[k] == ")":
            depth -= 1
            if depth == 0:
                return k
    return None


def _may_end_in_callee(name, macros):
    """Whether an invocation `name(...)` may expand to text ending in a function-like macro's name, which would then take a following
    parenthesized group as its arguments (m7-checkhard2fix r1 P2). False only when every definition it reaches ends provably in no
    macro name: an identifier that is no macro and no parameter and is not the right operand of `##` (a pasted name may form a macro's
    name), a call `f(...)` of such an identifier, a parenthesized group, or a token that is no identifier."""
    for target in _macro_targets(name, macros):
        if isinstance(target, str):
            return True
        params, body = target
        if not body:
            continue
        last, at = body[-1], len(body) - 1
        if last == ")":
            k, depth = len(body) - 1, 0
            while k >= 0:
                depth += body[k] == ")"
                depth -= body[k] == "("
                if depth == 0:
                    break
                k -= 1
            if k < 0:
                return True
            if k == 0 or not re.fullmatch(r"[A-Za-z_]\w*", body[k - 1]):
                continue
            last, at = body[k - 1], k - 1
        if (at > 0 and body[at - 1] == "##") or (at > 1 and body[at - 2:at] == ("#", "#")):   # `##` (pp_tokens) or `#` `#` (flat_tokens)
            return True                 # a pasted name (`DR ## OP`): the token it forms is unknown here (m7-lintharden1, checkhard3 r1 P3)
        if re.fullmatch(r"[A-Za-z_]\w*", last) and (last in macros or last in params or last == "__VA_ARGS__"):
            return True
    return False


def _trailing_args(toks, macros):
    """[argument tokens] of every parenthesized group that directly follows a macro invocation's closing parenthesis, or another such
    group, in `toks` (texts): `A()(x)`, `A()()(x)`. The invocation's expansion may end in a function-like macro's name (`#define A
    PICK_DROP`, `#define PICK_DROP() DROP`), which then takes the trailing group as its arguments after rescanning, a callee this check
    cannot resolve (m7-checkhard2fix r1 P2)."""
    out = []
    for i, t in enumerate(toks):
        if t not in macros or i + 1 >= len(toks) or toks[i + 1] != "(" or not _may_end_in_callee(t, macros):
            continue
        j = _group_end(toks, i + 1)
        while j is not None and j + 1 < len(toks) and toks[j + 1] == "(":
            k = _group_end(toks, j + 1)
            out.append(list(toks[j + 2:k if k is not None else len(toks)]))
            j = k
    return out


def _param_of(params, k):
    """The parameter name argument k binds (`__VA_ARGS__` or a GNU `name...` for the variadic tail), or None (more arguments than names)."""
    names = [p[:-3] if p.endswith("...") and p != "..." else "__VA_ARGS__" if p == "..." else p for p in params]
    if k < len(names):
        return names[k]
    return names[-1] if params and params[-1].endswith("...") else None


def _macro_targets(name, macros, seen=()):
    """[(params, body) | why] of the definitions an invocation `name(...)` reaches (m7-checkhard2 r1 P3): a function-like definition itself; an
    object-like alias whose replacement is one identifier: that macro's definitions in turn (a plain identifier, no macro: a function call,
    nothing); any other object-like definition: a reason (the arguments would land after a replacement this check cannot follow)."""
    out = []
    for params, body in macros[name]:
        if params is not None:
            out.append((params, body))
        elif len(body) == 1 and body[0] in macros and body[0] not in seen and body[0] != name:
            out += _macro_targets(body[0], macros, (*seen, name))
        elif len(body) == 1 and re.fullmatch(r"[A-Za-z_]\w*", body[0]) and body[0] not in macros:
            continue
        else:
            out.append(f"it has an object-like definition `{' '.join(body)}` that is not a plain alias of a macro or a function")
    return out


def _macro_provenance(names, source, macros, side, mode):
    """Why a renamed name in the body may come from a macro expansion rather than its own source access, or None (m7-checkhard2, the
    renamefm1fix8 review P2): every renamed token of the expanded body must be one direct source access. Refused, conservatively: a macro the
    body expands (directly or through another macro) whose definition holds the name; a renamed name in a macro argument whose parameter
    the definition does not use exactly once, uses next to `#`/`##`, or passes to another function-like macro; any object-like definition of a
    name the body invokes with arguments."""
    text = [t[1] for t in source if t[0] != "pp"]
    seen, work = set(), [t for t in text if t in macros]
    while work:
        name = work.pop()
        if name in seen:
            continue
        seen.add(name)
        for _, body in macros[name]:
            work.extend(t for t in body if t in macros and t not in seen)
    note = _mode_note(mode)
    for name in sorted(seen):
        for _, body in macros[name]:
            hit = sorted(set(body) & names)
            if hit:
                return (f"the {side} body expands the macro {name}, whose definition holds {hit[0]} (a member name a macro produces is no "
                        f"source access){note}")
    for group in _trailing_args(text, macros):
        hit = sorted(set(group) & names)
        if hit:
            return (f"the {side} body passes {hit[0]} in a trailing argument list after a macro invocation (a callee a macro produces "
                    f"takes it after rescanning, which this check cannot follow: m7-checkhard2fix r1 P2){note}")
    for name, args in _invocations(text, macros):
        for k, arg in enumerate(args):
            hit = sorted(set(arg) & names)
            if not hit:
                continue
            for target in _macro_targets(name, macros):
                if isinstance(target, str):
                    return (f"the {side} body passes {hit[0]} to the macro {name}, and {target} (the expanded uses of a renamed name must "
                            f"be its source accesses){note}")
                params, body = target
                why = None
                pname = _param_of(params, k)
                if pname is None:
                    why = "it has no parameter for that argument"
                else:
                    uses = [i for i, t in enumerate(body) if t == pname]
                    inner = any(pname in a for _, iargs in _invocations(list(body), macros) for a in iargs)
                    trailing = any(pname in g for g in _trailing_args(list(body), macros))
                    if len(uses) != 1:
                        why = f"its definition uses that parameter {len(uses)} times"
                    elif (uses[0] and body[uses[0] - 1] in ("#", "##")) or body[uses[0] + 1:uses[0] + 2] == ("##",):
                        why = "its definition stringizes or pastes that parameter"
                    elif inner:
                        why = "its definition passes that parameter to another macro"
                    elif trailing:
                        why = ("its definition passes that parameter in a trailing argument list after a macro invocation (a callee a "
                               "macro produces: m7-checkhard2fix r1 P2)")
                if why:
                    return (f"the {side} body passes {hit[0]} to the macro {name}, and {why} (the expanded uses of a renamed name must be its "
                            f"source accesses){note}")
    return None


def apply_header_map(m, old_def):
    """OLD's body tokens with the header map M applied to every identifier (a pad entry's use `x[0]` collapsed to `y`)."""
    out, i = [], 0
    while i < len(old_def):
        kind, text = old_def[i]
        if kind == "id" and text in m:
            new, pad, _ = m[text]
            out.append(("id", new))
            i += 4 if pad and _index_is(old_def, i + 1, 0) else 1
            continue
        out.append(old_def[i])
        i += 1
    return out


def _assert_labels(changes, units):
    """Why an assertion label change (header_map role `label NAME ARG`) is not shown to be a pure label, or None: under each
    preprocessor, in the old unit and the new, every definition of NAME seen uses its parameter ARG only after `#` or next to `##`
    (STATIC_ASSERT: a pasted typedef name `static_assert_##name` on PS1, a string `#name` on PC). Returns the label pairs too."""
    labels = []
    for header, _, _, a, b, role in changes:
        if not role.startswith("label "):
            continue
        _, name, arg = role.split()
        for mode, ((_, _, old_macros), (_, _, new_macros)) in units.items():
            for macros in (old_macros, new_macros):
                defs = macros.get(name)
                if not defs:
                    return f"`{a}` -> `{b}` in {header}: {name} is no macro the unit sees{_mode_note(mode)}", []
                for params, body in defs:
                    if params is None or int(arg) >= len(params):
                        return f"`{a}` -> `{b}` in {header}: {name} has no parameter {int(arg) + 1}{_mode_note(mode)}", []
                    p = params[int(arg)]
                    for k, t in enumerate(body):
                        if t == p and not ((k and body[k - 1] in ("#", "##")) or body[k + 1:k + 2] == ("##",)):
                            return (f"`{a}` -> `{b}` in {header}: {name} uses its argument `{p}` as a token, not only through # or ## "
                                    f"(an assertion label must stay a label){_mode_note(mode)}"), []
        labels.append((a, b))
    return None, labels


def _label_pair(a, b, labels):
    """True when the preprocessed tokens a -> b are an assertion label's pasted name or string (_assert_labels)."""
    if a[0] != b[0]:
        return False
    for la, lb in labels:
        if a[0] == "id" and a[1].endswith(la) and b[1] == a[1][:len(a[1]) - len(la)] + lb:
            return True
        if a[0] == "str" and (a[1], b[1]) == (f'"{la}"', f'"{lb}"'):
            return True
    return False


def shared_header_renames(old_def, new_def, old_path, path, before, commit, old_name, new_name, local_refusals):
    """_global_header_renames, and when it refuses, the per-record proof (scoped_member_renames): its result when that proves the
    edit, else the global proof's reason (the finding key) with the scoped proof's reason added to `local_refusals` (a notice)."""
    shared, why = _global_header_renames(old_def, new_def, old_path, path, before, commit, old_name, new_name, local_refusals)
    if shared or not why or not body_rename_edits(old_def, new_def):
        return shared, why
    scoped, reason = scoped_member_renames(old_def, new_def, old_path, path, before, commit, old_name, new_name)
    if scoped:
        return scoped, None
    local_refusals.append(f"{new_name}: per-record rename proof refused at {commit[:12]}: {reason}")
    return shared, why


def _global_header_renames(old_def, new_def, old_path, path, before, commit, old_name, new_name, local_refusals):
    """The rename-only proof (user rulings 8/9, 2026-11-19), member renames only since m7-renamefm1fix8: ([(old, new, header)],
    None) when
    - the header diffs only rename struct or union member declarators (header_map), into a consistent one-to-one map M;
      alternatively the unit source supplies M from its own file-scope member declarations and updates only their accesses;
    and, under both the PS1 build's preprocessor and the PC build's (m7-checkhard2: a macro arm only one of them sees is checked too):
    - every new name is absent from OLD's preprocessed unit and every old name from NEW's (a bijection on the unit: no collision,
      no shadowing, no partial rename), and every place of an old name in OLD's unit and of a new name in NEW's is a member
      declarator or a member access (never an extern, typedef, macro, function, enum constant, tag or variable);
    - each pair of M is a member declarator in OLD's unit (its old name) and in NEW's (its new name) alike, and in at least one of the
      two: a changed macro text that no unit expands into a member declarator proves no member rename (renamefm1fix8 review P3);
    - every changed header token, old and new, lands in the preprocessed unit at least once and only as a member declarator: one
      declaration's evidence never covers another token of the same spelling (m7-checkhard2 r1 P4; _changes_land);
    - the body is OLD's with M applied, and every use of a renamed name in either body is a `.x`/`->x` member access in the
      source and in the preprocessed body alike, as many times, each from its own source access: no macro the body expands holds a
      renamed name, and a macro argument holding one is used exactly once, as is (renamefm1fix8 review P2; _macro_provenance);
    - OLD's whole preprocessed unit with M applied is NEW's token for token.
    The only other edit allowed is ruling 8's pad collapse of an M pad entry: the declarator `x[1]` -> `y` and the use
    `.x[0]`/`->x[0]` -> `y`. Else ((), reason) for a body edit that is an identifier substitution, ((), None) for any other edit."""
    if old_def is None or not body_rename_edits(old_def, new_def):
        return (), None
    units = {}
    for mode in PP_MODES:
        try:
            units[mode] = preprocessed_unit(before, old_path, mode), preprocessed_unit(commit, path, mode)
        except (KeyError, OSError, subprocess.CalledProcessError, SystemExit):
            return (), f"the unit does not preprocess{_mode_note(mode)}"
    headers = frozenset().union(*(o[0] | n[0] for o, n in units.values()))
    m, changes, why = header_rename_map(before, commit, headers)
    if why:
        return (), why
    if not m:
        if old_path == path:
            m, changes, reason = header_rename_map(before, commit, [path], source=path)
            if reason:
                local_refusals.append(f"{new_name}: unit-local rename refused at {commit[:12]}: {reason}")
        if not m:
            # Historical accepted findings key on this diagnostic for edits without a declaration map.
            return (), "no identifier is renamed in a header the unit includes"
    why, labels = _assert_labels(changes, units)
    if why:
        return (), why
    declared = {a: False for a in m}
    why = _unit_roles(m, units["ps1"][0][1], units["ps1"][1][1], "ps1", declared)
    if why:
        return (), why
    mapped = apply_header_map(m, old_def)
    if mapped != list(new_def):
        _, was, now = first_difference(mapped, list(new_def))
        return (), (f"the body is not the header rename applied: `{was}` -> `{now}` (a body edit outside the header map; "
                    "m7-renamefm1fix6 review P1)")
    why = _unit_roles(m, units["pc"][0][1], units["pc"][1][1], "pc", declared)
    if why:
        return (), why
    for mode in PP_MODES:
        (_, old_toks, old_macros), (_, new_toks, new_macros) = units[mode]
        why = _unit_rename_proof(m, old_def, new_def, old_toks, new_toks, old_macros, new_macros, old_name, new_name, mode, labels)
        if why:
            return (), why
    for a in sorted(declared):
        if not declared[a]:
            return (), (f"`{a}` -> `{m[a][0]}` in {m[a][2]}: neither name is a struct or union member declarator in the preprocessed unit "
                        "(a changed macro text no unit expands into a member proves no member rename; renamefm1fix8 review P3)")
    why = _changes_land(before, commit, old_path, path, changes)
    if why:
        return (), why
    explained = {(a + ("[0]" if m[a][1] else ""), b, m[a][2]) for _, _, a, b, _, _ in body_rename_edits(old_def, new_def)}
    return sorted(explained), None


# ---- per-aggregate (scoped) member-rename proof, m7-renameproof1 item 4a ----

BASE_TYPES = {"char", "short", "int", "long", "float", "double", "void", "signed", "unsigned", "s8", "s16", "s32", "s64", "u8", "u16",
              "u32", "u64", "sint8", "sint16", "sint32", "uint8", "uint16", "uint32"}
QUALIFIERS = {"const", "volatile", "register", "static", "extern", "signed", "unsigned"}


def _blocks(toks):
    """(block, paren): for each token the index of the innermost `{` open at it (-1 at file scope) and the parenthesis depth there,
    plus {`{` index: enclosing `{` index or -1}."""
    block, paren, parent, stack, depth = [], [], {}, [], 0
    for k, t in enumerate(toks):
        if t[1] == "{":
            parent[k] = stack[-1] if stack else -1
            stack.append(k)
        elif t[1] == "}" and stack:
            stack.pop()
        elif t[1] == "(":
            depth += 1
        elif t[1] == ")":
            depth -= 1
        block.append(stack[-1] if stack else -1)
        paren.append(depth)
    return block, paren, parent


def _spec_before(toks, k):
    """(kind, value, stars) of the type that declares the declarator name at toks[k]: ("name", T) a type name, ("tag", T) after
    struct/union, ("frame", brace) an anonymous record body closed just before, or None. A later declarator of a list (`T a, *b`)
    takes the first one's specifier."""
    p, stars = k - 1, 0
    while p >= 0 and (toks[p][1] == "*" or toks[p][1] in QUALIFIERS):
        stars += toks[p][1] == "*"
        p -= 1
    if p < 0:
        return None
    if toks[p][1] == ",":
        q = p
        while q >= 0 and toks[q][1] not in (";", "{", "}", "("):
            if toks[q][1] in ("[", "]", "=", ")"):
                return None
            q -= 1
        if q < 0 or toks[q][1] == "(":
            return None
        r = q + 1
        while r < p and toks[r][1] in QUALIFIERS:
            r += 1
        if r + 1 < len(toks) and toks[r][1] in ("struct", "union") and toks[r + 1][0] == "id":
            return ("tag", toks[r + 1][1], stars)
        return ("name", toks[r][1], stars) if toks[r][0] == "id" else None
    if toks[p][1] == "}":
        return ("frame", p, stars)
    if toks[p][0] == "id" and toks[p][1] not in ("struct", "union", "enum", "return", "sizeof", "case", "goto", "else", "do"):
        if p and toks[p - 1][1] in ("struct", "union"):
            return ("tag", toks[p][1], stars)
        return ("name", toks[p][1], stars)
    return None


def _arrays_after(toks, k):
    """The number of `[...]` suffixes after the declarator name at toks[k]."""
    n, p = 0, k + 1
    while p < len(toks) and toks[p][1] == "[":
        depth = 0
        while p < len(toks):
            depth += {"[": 1, "]": -1}.get(toks[p][1], 0)
            p += 1
            if not depth:
                break
        n += 1
    return n


def record_frames(toks):
    """The record bodies of a preprocessed unit: {`{` index: {member name: (spec, arrays)}}, {`}` index: `{` index}, the
    typedef names {name: spec} and the tags {tag: `{` index}. A member's spec is _spec_before's (kind, value, stars)."""
    roles = token_roles(toks)
    frames, closes, typedefs, tags, stack = {}, {}, {}, {}, []
    in_typedef = False
    for k, t in enumerate(toks):
        text = t[1]
        if text == "{":
            head = [x[1] for x in toks[max(0, k - 2):k]]
            rec = bool({"struct", "union"} & set(head))
            stack.append((k, rec))
            if rec:
                frames[k] = {}
                if k >= 2 and toks[k - 2][1] in ("struct", "union") and toks[k - 1][0] == "id":
                    tags[toks[k - 1][1]] = k
        elif text == "}":
            if stack:
                start, rec = stack.pop()
                if rec:
                    closes[k] = start
        elif text == "typedef" and not stack:
            in_typedef = True
        elif text == ";" and not stack:
            in_typedef = False
        elif t[0] == "id" and roles.get(k) == "member" and stack and stack[-1][1]:
            spec = _spec_before(toks, k)
            frames[stack[-1][0]][text] = (spec, _arrays_after(toks, k))
        elif t[0] == "id" and in_typedef and not stack and roles.get(k) == "typedef":
            nxt = toks[k + 1][1] if k + 1 < len(toks) else ""
            if nxt in (";", ","):
                spec = _spec_before(toks, k)
                if spec and spec != ("name", text, 0):
                    typedefs[text] = spec
    return frames, closes, typedefs, tags


class _Types:
    """Member-access typing on one preprocessed unit, as far as the proof can tell (None where it cannot)."""

    def __init__(self, toks):
        self.toks = toks
        self.frames, self.closes, self.typedefs, self.tags = record_frames(toks)
        self.block, self.paren, self.parent = _blocks(toks)
        self.roles = token_roles(toks)
        self.decls = {}
        for d, t in enumerate(toks):
            if t[0] == "id" and self.roles.get(d) == "ordinary" and d + 1 < len(toks) and toks[d + 1][1] in (";", ",", "=", ")", "["):
                self.decls.setdefault(t[1], []).append(d)

    def frame_of(self, spec, seen=()):
        """(`{` index, stars) of a spec, following typedef names, or None."""
        if spec is None:
            return None
        kind, value, stars = spec
        if kind == "frame":
            start = self.closes.get(value)
            return (start, stars) if start is not None else None
        if kind == "tag":
            start = self.tags.get(value)
            return (start, stars) if start is not None else None
        if value in seen or value not in self.typedefs:
            return None
        got = self.frame_of(self.typedefs[value], seen + (value,))
        return (got[0], got[1] + stars) if got else None

    def _chain(self, k):
        out, b = set(), self.block[k]
        while b != -1:
            out.add(b)
            b = self.parent.get(b, -1)
        return out

    def variable(self, k):
        """(frame, stars, arrays) of the identifier toks[k] used as a variable, from its nearest visible declaration, or None."""
        toks, name, chain = self.toks, self.toks[k][1], self._chain(k)
        best = None
        for d in reversed(self.decls.get(name, ())):
            if d >= k:
                continue
            b = self.block[d]
            visible = (b in chain or b == -1) if self.paren[d] == 0 else False
            if not visible and b == -1 and self.paren[d] == 1:
                close = d + 1
                while close < len(toks) and self.paren[close] >= 1:
                    close += 1
                visible = close + 1 < len(toks) and toks[close + 1][1] == "{" and close + 1 in chain
            if not visible:
                continue
            spec = _spec_before(toks, d)
            if (spec is None or (spec[0] == "name" and spec[1] not in self.typedefs and spec[1] not in BASE_TYPES)
                    or (spec[0] == "frame" and spec[1] not in self.closes)):
                continue        # not a declaration of the name (an assignment, a return, an argument, a statement after a block)
            got = self.frame_of(spec)
            best = (got[0], got[1], _arrays_after(toks, d)) if got else ("scalar", spec[2], _arrays_after(toks, d))
            break
        return best if best and best[0] != "scalar" else None

    def expression(self, end):
        """(frame, stars, arrays) of the postfix expression ending at toks[end], or None."""
        toks = self.toks
        if end < 0:
            return None
        t = toks[end]
        if t[0] == "id":
            if end and toks[end - 1][1] in (".", "->"):
                base = self.access_frame(end)
                if base is None or t[1] not in self.frames.get(base, {}):
                    return None
                spec, arrays = self.frames[base][t[1]]
                got = self.frame_of(spec)
                return (got[0], got[1], arrays) if got else None
            return self.variable(end)
        if t[1] == "]":
            depth, o = 0, end
            while o >= 0:
                depth += {"]": 1, "[": -1}.get(toks[o][1], 0)
                if not depth:
                    break
                o -= 1
            base = self.expression(o - 1)
            if base is None:
                return None
            frame, stars, arrays = base
            if arrays:
                return frame, stars, arrays - 1
            return (frame, stars - 1, 0) if stars else None
        if t[1] == ")":
            o = _call_open(toks, end)
            if o is None or (o and (toks[o - 1][0] == "id" or toks[o - 1][1] in (")", "]"))):
                return None     # a call's arguments
            inner = toks[o + 1:end]
            depth = 0
            for x in inner:
                depth += {"(": 1, ")": -1, "[": 1, "]": -1}.get(x[1], 0)
                if not depth and x[1] in (",", "?", "=", "+=", "-="):
                    return None
            if inner and inner[0][1] == "(":
                spec_end = o + 2
                while spec_end < end and toks[spec_end][1] not in (")", "("):
                    spec_end += 1
                if toks[spec_end][1] != ")":
                    return None
                cast = toks[o + 2:spec_end]
                if (cast and all(x[1] == "*" or x[1] in QUALIFIERS or x[0] == "id" for x in cast)
                        and spec_end + 1 < end):
                    names = [x for x in cast if x[0] == "id" and x[1] not in QUALIFIERS]
                    stars = sum(x[1] == "*" for x in cast)
                    if len(names) == 2 and names[0][1] in ("struct", "union"):
                        spec = ("tag", names[1][1], stars)
                    elif len(names) == 1:
                        spec = ("name", names[0][1], stars)
                    else:
                        return None
                    got = self.frame_of(spec)
                    return (got[0], got[1], 0) if got else None
                return None
            return self.expression(end - 1) if len(inner) == 1 else None
        return None

    def access_frame(self, k):
        """The record (`{` index) whose member toks[k] names (after `.`/`->`, or a `__builtin_offsetof(T, k)` designator), or None."""
        toks = self.toks
        op = toks[k - 1][1]
        if op == ",":
            if k >= 3 and toks[k - 3][1] == "(":
                got = self.frame_of(("name", toks[k - 2][1], 0))
                return got[0] if got and got[1] == 0 else None
            return None
        base = self.expression(k - 2)
        if base is None:
            return None
        frame, stars, arrays = base
        if op == "." and stars == 0 and arrays == 0:
            return frame
        if op == "->" and stars + (arrays > 0) == 1 and arrays <= 1:
            return frame
        return None


@functools.lru_cache(maxsize=64)
def _scoped_units(before, commit, old_path, path):
    """The unit-wide half of scoped_member_renames for one commit and unit, cached: (reason, None) or (None, (renamed old names,
    renamed new names, units))."""
    units = {}
    for mode in PP_MODES:
        try:
            units[mode] = preprocessed_unit(before, old_path, mode), preprocessed_unit(commit, path, mode)
        except (KeyError, OSError, subprocess.CalledProcessError, SystemExit):
            return f"the unit does not preprocess{_mode_note(mode)}", None
    headers = frozenset().union(*(o[0] | n[0] for o, n in units.values()))
    changes = []
    for header in sorted(headers):
        got = header_map(before, commit, header)
        if isinstance(got, str):
            return got, None
        for a, b, pad, spans, role in got:
            if pad:
                return f"{a} -> {b}: a pad collapse (the scoped proof takes plain renames only)", None
            if spans:
                changes.append((header, *spans, a, b, role))
    if not changes:
        return "no identifier is renamed in a header the unit includes", None
    why, labels = _assert_labels(changes, units)
    if why:
        return why, None
    renamed_old, renamed_new = set(), set()
    for mode, ((_, old_toks, _), (_, new_toks, _)) in units.items():
        note = _mode_note(mode)
        if len(old_toks) != len(new_toks):
            return f"the units differ in length after the rename{note}", None
        old_roles, new_roles = token_roles(old_toks), token_roles(new_toks)
        maps, accesses, pasted, stack = {}, [], [], []
        for k, (a, b) in enumerate(zip(old_toks, new_toks)):
            if a[1] == "{":
                head = [x[1] for x in old_toks[max(0, k - 2):k]]
                stack.append(k if {"struct", "union"} & set(head) else None)
            elif a[1] == "}" and stack:
                stack.pop()
            if a[:2] == b[:2]:
                if a[0] == "id" and old_roles.get(k) == "member" and stack and stack[-1] is not None:
                    maps.setdefault(stack[-1], {})[a[1]] = a[1]
                elif a[0] == "id" and old_roles.get(k) == "access":
                    accesses.append(k)
                continue
            if _label_pair(a, b, labels):
                pasted.append((a[1], b[1]))
                continue
            if a[0] != "id" or b[0] != "id" or {a[1], b[1]} & FIXED_IDS:
                return f"`{a[1]}` -> `{b[1]}` at {b[2]}:{b[3]} (the units differ after the rename){note}", None
            ra, rb = old_roles.get(k), new_roles.get(k)
            if ra != rb or ra not in MEMBER_ROLES:
                return (f"`{a[1]}` -> `{b[1]}` at {b[2]}:{b[3]}: a{'n' if ra in ('ordinary', 'access') else ''} {ra} name, not a "
                        f"member declarator or access on both sides{note}"), None
            if ra == "member":
                if not stack or stack[-1] is None:
                    return f"`{a[1]}` -> `{b[1]}` at {b[2]}:{b[3]}: a member outside a record body{note}", None
                maps.setdefault(stack[-1], {})[a[1]] = b[1]
                renamed_old.add(a[1])
                renamed_new.add(b[1])
            else:
                accesses.append(k)
        olds, news = {t[1] for t in old_toks}, {t[1] for t in new_toks}
        for a, b in pasted:
            if b in olds or a in news:
                return f"`{a}` -> `{b}`: an assertion label's name is already in the {'old' if b in olds else 'new'} unit{note}", None
        # Name hygiene at file scope (lint_baseline's PC-only `extern char state;` control): a new name is no file-scope ordinary,
        # typedef or tag name of the old unit, an old one none of the new unit. A block-scope local of the spelling (`s32 fix_x;` in
        # another function) or a prototype's parameter (`flag` in libgte.h) has a scope of its own and names no member; the proved
        # body's own uses are checked by _member_uses.
        for names, roles, toks, side in ((renamed_new - renamed_old, old_roles, old_toks, "old"),
                                         (renamed_old - renamed_new, new_roles, new_toks, "new")):
            block, paren, _ = _blocks(toks)
            for k, role in roles.items():
                if toks[k][1] in names and role not in MEMBER_ROLES and not (role == "ordinary" and (block[k] != -1 or paren[k] > 0)):
                    t = toks[k]
                    return (f"{t[1]} is a{'n' if role == 'ordinary' else ''} {role} name in the {side} unit at {t[2]}:{t[3]}, "
                            f"not only a struct or union member (the per-record rename proof){note}"), None
        involved = renamed_old | renamed_new
        old_types, new_types = _Types(old_toks), _Types(new_toks)
        for k in accesses:
            a, b = old_toks[k][1], new_toks[k][1]
            if a not in involved and b not in involved:
                continue
            fo, fn = old_types.access_frame(k), new_types.access_frame(k)
            if fo is not None and fo == fn:
                if maps.get(fo, {}).get(a) != b:
                    return (f"`{a}` -> `{b}` at {new_toks[k][2]}:{new_toks[k][3]}: the access's record maps {a} to "
                            f"{maps.get(fo, {}).get(a)} (the scoped rename proof){note}"), None
                continue
            cands = [f for f, mp in maps.items() if a in mp and b in mp.values()]
            if not cands or any(maps[f][a] != b for f in cands):
                return (f"`{a}` -> `{b}` at {new_toks[k][2]}:{new_toks[k][3]}: the access's record is not resolved and "
                        f"{'no record has both names' if not cands else 'another record with both names maps them otherwise'} "
                        f"(the scoped rename proof){note}"), None
    why = _changes_land(before, commit, old_path, path, changes)
    if why:
        return why, None
    headers_of = {}
    for header, _, _, a, b, _ in changes:
        headers_of.setdefault((a, b), header)
    return None, (frozenset(renamed_old), frozenset(renamed_new), units, headers_of)


def scoped_member_renames(old_def, new_def, old_path, path, before, commit, old_name, new_name):
    """The per-aggregate rename-only proof (m7-renameproof1 item 4a; orchestrator 2026-12-01, NP17F-Q1 option 1): ([(old, new,
    header)], None) or ((), reason). The global proof needs one name map for every header; here each struct or union has its own
    (`f02` -> `obj_kind` in one record and `f02` -> `kind` in another, or `f0C` kept in one and renamed in another). Under both
    preprocessors, the old and the new unit must be the same tokens but for identifiers that are
    - a member declarator in the same record on both sides (that record's map: old -> new), or
    - a member access (`.x`, `->x`, an offset designator) whose record the proof resolves on both sides to the same record, where
      that record's map sends the old name to the new one (a declared variable or parameter, a cast `((T *)e)`, an index, a chain
      of members); an access it cannot resolve is accepted only when EVERY record that has the old name before and the new name
      after maps the one to the other, so no reading of the access changes which member it names;
    - an assertion label's pasted name or string (_assert_labels);
    and every access to a renamed or a new name is checked that way, the kept ones too. A renamed old name is in the new unit, and a
    new name in the old unit, never as a file-scope ordinary, typedef or tag name (a block-scope local or a prototype's parameter
    of that spelling has its own scope). The header
    diffs must be identifier replacements at member declarators or offset designators that land as such (header_map,
    _changes_land); a pad collapse is not taken here. The bodies differ only at source-level member accesses, each kept by the
    preprocessor (_member_uses, _macro_provenance)."""
    edits = body_rename_edits(old_def, new_def)
    if not edits:
        return (), "the body is not an identifier substitution"
    if any(not member or collapse for *_, member, collapse in edits):
        return (), "a body edit is not a member access (the scoped proof takes accesses only)"
    why, got = _scoped_units(before, commit, old_path, path)
    if why:
        return (), why
    renamed_old, renamed_new, units, headers_of = got
    for *_, a, b, _, _ in edits:
        if a not in renamed_old or b not in renamed_new:
            return (), f"`{a}` -> `{b}`: the body renames an access the headers do not rename"
    changed_old, changed_new = {e[2] for e in edits} & renamed_old, {e[3] for e in edits} & renamed_new
    for mode, ((_, old_toks, old_macros), (_, new_toks, new_macros)) in units.items():
        note = _mode_note(mode)
        old_body, new_body = unit_function(old_toks, old_name), unit_function(new_toks, new_name)
        if old_body is None or new_body is None:
            return (), f"{old_name if old_body is None else new_name} has no single definition in the preprocessed unit{note}"
        why = (_member_uses(changed_old, old_def, old_body, "old")
               or _member_uses(changed_new, new_def, new_body, "new")
               or _macro_provenance(changed_old, old_def, old_macros, "old", mode)
               or _macro_provenance(changed_new, new_def, new_macros, "new", mode))
        if why:
            return (), why + (note if note and not why.endswith(note) else "")
    return sorted({(a, b, headers_of.get((a, b), "per-record")) for *_, a, b, _, _ in edits}), None

def _unit_roles(m, old_toks, new_toks, mode, declared):
    """shared_header_renames' name checks on one preprocessor's units: the reason the rename is not proven there, or None. Marks in
    `declared` each old name of M found as a member declarator on both sides."""
    note = _mode_note(mode)
    old_roles, new_roles = name_roles(old_toks), name_roles(new_toks)
    for a, (b, _, header) in sorted(m.items()):
        if b in old_roles:
            t = next(iter(old_roles[b].values()))
            return f"{a} -> {b}: {b} is already a name in the old unit ({t[2]}:{t[3]}){note}"
        if a in new_roles:
            t = next(iter(new_roles[a].values()))
            return f"{a} -> {b}: {a} is still a name in the new unit ({t[2]}:{t[3]}){note}"
        for x, roles, side in ((a, old_roles, "old"), (b, new_roles, "new")):
            other = {r: t for r, t in roles.get(x, {}).items() if r not in MEMBER_ROLES}
            if other:
                role, t = sorted(other.items())[0]
                return (f"{a} -> {b}: {x} is not only a struct or union member in the {side} unit (a{'n' if role == 'ordinary' else ''}"
                        f" {role} name at {t[2]}:{t[3]}); the rename-only proof takes member renames only{note}")
        was, now = "member" in old_roles.get(a, {}), "member" in new_roles.get(b, {})
        if was != now:
            return (f"`{a}` -> `{b}`: {'only the old' if was else 'only the new'} unit declares it as a struct or union member (a macro "
                    f"text that declares a member on one side only){note}")
        declared[a] = declared[a] or was
    return None


def _unit_rename_proof(m, old_def, new_def, old_toks, new_toks, old_macros, new_macros, old_name, new_name, mode, labels=()):
    """shared_header_renames' body and whole-unit checks on one preprocessor's units: the reason the rename is not proven there, or None."""
    note = _mode_note(mode)
    old_body, new_body = unit_function(old_toks, old_name), unit_function(new_toks, new_name)
    if old_body is None or new_body is None:
        return f"{old_name if old_body is None else new_name} has no single definition in the preprocessed unit{note}"
    why = (_member_uses(set(m), old_def, old_body, "old")
           or _member_uses({b for b, _, _ in m.values()}, new_def, new_body, "new")
           or _macro_provenance(set(m), old_def, old_macros, "old", mode)
           or _macro_provenance({b for b, _, _ in m.values()}, new_def, new_macros, "new", mode))
    if why:
        return why + (note if note and not why.endswith(note) else "")
    i = j = 0
    pasted = []
    while i < len(old_toks) and j < len(new_toks):
        a, b = old_toks[i], new_toks[j]
        if a[0] == "id" and a[1] in m:
            name, pad, _ = m[a[1]]
            step = 1
            if pad:
                prev, after = old_toks[i - 1][1] if i else "", old_toks[i + 4][1] if i + 4 < len(old_toks) else ""
                if _index_is(old_toks, i + 1, 1) and prev not in (".", "->") and after in (";", ","):
                    step = 4            # the declarator x[1] -> y
                elif _index_is(old_toks, i + 1, 0) and prev in (".", "->"):
                    step = 4            # the use ->x[0] -> y
                else:
                    return f"{a[1]} is a renamed pad but not `x[1]` declared or `x[0]` used at {a[2]}:{a[3]}{note}"
            if b[:2] != ("id", name) or (step == 4 and new_toks[j + 1:j + 2] and new_toks[j + 1][1] == "["):
                return f"`{a[1]}` -> `{b[1]}` at {b[2]}:{b[3]} (expected {name}; the units differ after the rename){note}"
            i, j = i + step, j + 1
            continue
        if a[:2] != b[:2] and not _label_pair(a, b, labels):
            return f"`{a[1]}` -> `{b[1]}` at {b[2]}:{b[3]} (the units differ after the rename){note}"
        if a[:2] != b[:2]:
            pasted.append((a[1], b[1]))
        i, j = i + 1, j + 1
    if i < len(old_toks) or j < len(new_toks):
        return "the units differ after the rename (tokens " + ("removed" if i < len(old_toks) else "added") + ")" + note
    olds, news = {t[1] for t in old_toks}, {t[1] for t in new_toks}
    for a, b in pasted:
        if b in olds or a in news:
            return f"`{a}` -> `{b}`: an assertion label's name is already in the {'old' if b in olds else 'new'} unit{note}"
    return None


def sym_shared_names(renames, old_def, new_def, old_path, path, before, commit, funcs=None):
    """The old names of a [sym] rename map {old: new} whose rename touches a member, tag or typedef name: the old name after `.`/`->` in
    OLD's body or in any such role anywhere in OLD's preprocessed unit, or (m7-checkhard2, renamefm1fix8 review P1) the new name after
    `.`/`->` in NEW's body or in any such role in NEW's preprocessed unit (a macro that turns the renamed local into a member access at the
    new revision); both under the PS1 and the PC build's preprocessor, even when the same spelling is also an ordinary identifier elsewhere
    (m7-renamefm1fix7 review P2). Such a rename gets no [sym] default-name exception: only the member-rename proof can accept it. A unit
    that does not preprocess is judged by the bodies alone.

    A non-default local or parameter name (FMLOC-Q1 (a), user 2026-12-07; local_renamable) is judged by the roles inside the function's
    own preprocessed definition only (`funcs`: its (old, new) names; unit_function): another record's member of the same spelling
    elsewhere in the unit is another namespace. A unit whose definition is not found once refuses it (fail closed). It is admitted
    only when, under both preprocessors, the old and new preprocessed definitions obey the whole map at every token, references a
    macro expansion brings in included (preprocessed_map_kept; m7-fmloc1fix1, review P2); a unit that does not preprocess, or whose
    definition cannot be attributed, refuses it: the raw bodies alone never admit a local rename. A default-named local or parameter
    that the whole-unit roles refuse gets this proof as a second chance (m7-lintrename1)."""
    if not renames:
        return []
    local = local_renamable(old_def, new_def)

    def accessed(body):
        return {body[k + 1][1] for k in range(len(body) - 1) if body[k][1] in (".", "->") and body[k + 1][0] == "id"}

    in_body = {a for a in renames if a in accessed(old_def)} | {a for a, b in renames.items() if b in accessed(new_def)}

    def judge(own_scope):
        found = set(in_body)
        for mode in PP_MODES:
            bodies = []
            for rev, upath, names, fname in ((before, old_path, {a: a for a in renames}, funcs and funcs[0]),
                                             (commit, path, renames, funcs and funcs[1])):
                try:
                    _, toks, _ = preprocessed_unit(rev, upath, mode)
                except (KeyError, OSError, subprocess.CalledProcessError, SystemExit):
                    found |= own_scope      # m7-fmloc1fix1 (review P2): no preprocessed definition, no local-rename admission
                    bodies.append(None)
                    continue
                roles = name_roles(toks)
                found |= {a for a, x in names.items() if a not in own_scope and set(roles.get(x, {})) - {"ordinary"}}
                if own_scope:
                    body = unit_function(toks, fname)
                    bodies.append(body)
                    if body is None:
                        found |= own_scope
                    else:
                        roles = name_roles(body)
                        found |= {a for a, x in names.items() if a in own_scope and set(roles.get(x, {})) - {"ordinary"}}
            if own_scope and not preprocessed_map_kept(renames, *bodies):
                found |= own_scope
        return found

    own = {a for a, b in renames.items() if not DEFAULT_NAME_RE.match(a) and local(a, b)} if funcs else set()
    found = judge(own)
    # m7-lintrename1 (class (b), st0b Stg_turn_z_variant_update `arg0` -> `h` at 58539e3f9028): a default-named parameter or local
    # (`arg0`, `sp10`) renamed to a local name that is a member elsewhere in the unit (libgpu's RECT `h`) gets the non-default
    # local's proof as a second chance: its own preprocessed definition's roles and the token-for-token map under both
    # preprocessors (judge). Only the names the whole-unit roles alone refused; a member access in the body still refuses.
    retry = {a for a in found - in_body if funcs and DEFAULT_NAME_RE.match(a) and local(a, renames[a])}
    if retry:
        # the other names keep their first verdict; a retried name is admitted only when the scoped judging admits it
        found = (found - retry) | (judge(own | retry) & retry)
    return sorted(a for a in renames if a in found)


def preprocessed_map_kept(renames, old_body, new_body):
    """Whether a [sym] rename map {old: new} carries the old preprocessed definition token for token onto the new one (m7-fmloc1fix1,
    review P2 of m7-fmloc1): same length, every non-identifier token equal, and at every position the new identifier is the map's
    image of the old one and the old one the map's preimage of the new one. So a reference a macro expansion brings in (`#define
    READ_N() n`) must follow the map as a written one does: after a swap of `n` and `k` the unchanged macro still reads `n`, which
    the map sends to `k`, so the swap is refused. A missing definition (None) keeps nothing (fail closed)."""
    if old_body is None or new_body is None or len(old_body) != len(new_body):
        return False
    back = {b: a for a, b in renames.items()}
    for x, y in zip(old_body, new_body):
        if x[0] != y[0]:
            return False
        if x[0] == "id":
            if y[1] != renames.get(x[1], x[1]) or x[1] != back.get(y[1], y[1]):
                return False
        elif x[1] != y[1]:
            return False
    return True


def body_change(subject, old_def, new_def, old_text, text, old_path, path, parent, commit, old, name, base):
    """(sym renames, rewrite, hint, refused, own, commit) of one post-promotion commit: the [sym] renames to apply, a proven rewrite
    (old, new, note) or None, the reason a rename-shaped edit got no shared-header proof (None otherwise), and, when the commit
    renamed the function itself (`old` -> `name`) and that pair fails own_renamable (or the commit is no [sym] commit), that refusal's
    message (m7-fmscope1fix2 #2: carried to the verdict, so a later return to the first spelling cannot hide it), else None; then
    the function's own (old, new) pair or None, and the commit (m7-checkhard4 #2: promotion_finding pairs a give-back)."""
    change = _body_change(subject, old_def, new_def, old_text, text, old_path, path, parent, commit, old, name, base)
    refused = None
    if old != name and change[0].get(old) != name and change[1] is None:
        # Only the own-name proof's refusal (and, below, a callee or global rename's) is carried; a commit refused for its other
        # edits is judged by the final comparison
        # (an edit given back later leaves the promoted body, as st19 func_801141F4's local renames, 2026-11-21).
        scope = scope_of(path)
        after = symbol_addresses(commit, scope)
        # m7-checkhard4 #1: the rows before the commit are its actual parent's (every one on the selected lineage), never the
        # simplified path history's, which skips a symbol-table-only commit between the promotion and the rename
        reals = lineage_parents(parent, commit, old_path, old_text)
        if not (subject.startswith("[sym]") and reals and all(
                own_renamable(old, name, symbol_addresses(q, scope), after, symbol_rename(q, commit, scope)) for q in reals)):
            refused = (f"FAKEMATCH own rename {old} -> {name} at {commit[:12]} has no scoped symbol proof (a [sym] commit with "
                       "the unit's own config/symbols rows at one address; docs/lane-rules.md)")
    if change[1] is None:
        # m7-checkhard4fix #2: a rename-shaped step of a callee or global that sym_renames refused is carried too, so a later
        # step that gives the old spelling back (refused or proved) cannot hide it; a local's refused rename is still judged
        # by the final comparison (st19 func_801141F4's locals, given back)
        lost = refused_global_renames(old_def, new_def, change[0], old_text, text, old_path, path, parent, commit, old, name)
        if lost:
            pairs = ", ".join(f"{a} -> {b}" for a, b in lost)
            refused = "; ".join(filter(None, [refused, (
                f"FAKEMATCH callee or global rename {pairs} at {commit[:12]} is refused: no proved [sym] rename (a [sym] commit, "
                "scoped config/symbols rows putting both spellings at one address, the old name declared nowhere after it; "
                "docs/lane-rules.md)")]))
    return (*change, refused, (old, name) if old != name else None, commit)


def refused_global_renames(old_def, new_def, renames, old_text, text, old_path, path, parent, commit, old, name):
    """[(a, b)] of a step whose definitions differ only by a one-to-one identifier rename: each pair other than the function's own
    that `renames` (the accepted [sym] map) does not hold and that names a file-scope symbol (an address-spelled name, or one
    declared at file scope in the step's link scope before or after it: a callee or a global); [] for any other step."""
    m = rename_map(old_def, new_def, lambda a, b: True)
    if not m:
        return []
    # Refuse first: positive global evidence wins. Token adjacency cannot prove that an address-spelled or file-scope
    # symbol is a local (block externs and for conditions defeated that guess). An ambiguous shadow gets no exception;
    # local-only names without global evidence still follow the final body comparison. Do not grow a C parser here.
    return [(a, b) for a, b in m.items() if (a, b) != (old, name) and renames.get(a) != b
            and (ADDRESS_NAME_RE.match(a) or ADDRESS_NAME_RE.match(b) or declared_at(parent, old_path, old_text, a)
                 or declared_at(commit, path, text, b))]


def _body_change(subject, old_def, new_def, old_text, text, old_path, path, parent, commit, old, name, base):
    """body_change's (sym renames, rewrite, hint)."""
    if old_def == new_def:
        return {}, None, None
    # The simplified path history spans any header-only commits between source edits.
    # For an edit in the reviewed range, start no earlier than its base.
    before = parent
    if (base and git_show(base, old_path) == old_text
            and is_ancestor(parent, base) and is_ancestor(base, commit) and base != commit):
        before = base
    local_refusals = []
    shared, why = shared_header_renames(old_def, new_def, old_path, path, before, commit, old, name, local_refusals)
    step = None
    if not shared and why and body_rename_edits(old_def, new_def):
        # m7-renameproof1 item 4b: a header-only commit that only split declaration lists is a step of its own
        for x in header_steps(before, commit, old_path, old_text, frozenset(e[2] for e in body_rename_edits(old_def, new_def))):
            got, _ = shared_header_renames(old_def, new_def, old_path, path, x, commit, old, name, [])
            if got:
                shared, step = got, x
                break
    if shared:
        names = ", ".join(f"{a} -> {b} ({header})" for a, b, header in shared)
        origin = "unit-local" if any(header == path for _, _, header in shared) else "shared-header"
        after = f" (proved from its parent {step[:12]}: the renamed records unchanged since {before[:12]} but for split lists)" if step else ""
        return {}, (old_def, new_def, f"{origin} rename at {commit[:12]}: {names}{after}"), None
    # m7-checkhard4 #1: the renames are proved against the commit's actual parent(s) on the selected lineage (each must give the
    # same map), not the simplified path history's parent, which skips symbol-table-only commits
    reals = lineage_parents(parent, commit, old_path, old_text)
    maps = [sym_renames(subject, old_def, new_def, old_text, text, old_path, path, q, commit,
                        (old, name) if old != name else None) for q in reals]
    renames = maps[0] if maps and all(m == maps[0] for m in maps) else {}
    shared_names = sym_shared_names(renames, old_def, new_def, old_path, path, before, commit, (old, name))
    if shared_names:
        # m7-renamefm1fix6 review P3: a member, tag or typedef name is declared in a shared header, so its rename needs the
        # whole-unit proof above; the [sym] default-name exception never covers it.
        renames = {}
        why = (f"{why or 'none'}; the [sym] default-name exception does not cover the member, tag or typedef name(s) "
               f"{', '.join(shared_names)}")
    # Only the historical hint participates in the exact finding key.
    hint = None
    if why:
        key = f"no shared-header rename proof at {commit[:12]}: {why}; split the rename into its own commit"
        hint = key, local_refusals
    if shared_names or renames or old != name:
        return renames, None, hint
    # The path history skips commits that only changed headers. Use the real parent on the selected lineage.
    candidates = lineage_parents(parent, commit, old_path, old_text)
    if len(candidates) != 1:
        return {}, None, hint
    swaps = macro_swap(old_def, new_def, old_path, path, candidates[0], commit, name)
    names = ", ".join(f"{a} -> {b}" for a, b in swaps)
    if swaps:
        return {}, (old_def, new_def, f"PC macro swap at {commit[:12]}: {names} (identical PS1 preprocessed tokens)"), None
    expansion = macro_expansion_swap(old_def, new_def, old_path, path, candidates[0], commit, name)
    if expansion:
        names = ", ".join(f"{m} x{n}" for m, n in expansion)
        note = f"macro expansion swap at {commit[:12]}: {names} (identical PS1 and PC preprocessed tokens)"
        return {}, (old_def, new_def, note), None
    residue = pc_residue_insertion(old_def, new_def, old_path, path, candidates[0], commit, name)
    if residue:
        note = f"PS1_RESIDUE insertion at {commit[:12]}: {residue} statement(s) (identical linked PS1 bytes)"
        return {}, (old_def, new_def, note), None
    return {}, None, hint


def lineage_parents(parent, commit, old_path, old_text):
    """The actual parents of `commit` on the lineage the walk selected: those that hold `old_path` as `old_text` and descend from (or
    are) `parent`, the simplified path history's parent. That history skips commits that left the file alone, such as a
    symbol-table-only commit, so a check of the rows before `commit` reads them here (m7-checkhard4 #1)."""
    return [p for p in git_lines("rev-parse", f"{commit}^@") if git_show(p, old_path) == old_text and is_ancestor(parent, p)]


@functools.lru_cache(maxsize=1024)
def is_ancestor(before, after):
    return subprocess.run(["git", "merge-base", "--is-ancestor", before, after]).returncode == 0


def promotion_finding(func, final, c, opath, old, old_def, changes, name, promoted, edited, notices):
    """Compare the FUNCTIONAL definition at c's parent with the promotion at c.
    An edited marker permits changes in c. After c, the promoted definition must remain identical
    with the later [sym] renames applied oldest first. The function's own renames are among them only where sym_renames proved
    them at the commit that made them (m7-fmscope1fix #1: a name given and later given back, as st17 func_80108040's, is two
    proved transitions; a refused one is a change)."""
    where = f"{opath} at {c[:12]}^" + (f", then named {old}" if old != func else "")
    if old_def is None:
        return [f"{func}: FAKEMATCH promoted from INCLUDE_ASM ({where}; promoted in {c[:12]}): a FAKEMATCH requires a FUNCTIONAL body"]
    want = [(k, name if (k == "id" and t == old) else t) for k, t in old_def]     # the promotion may name the function
    if want != promoted and not edited:
        i, was, now = first_difference(want, promoted)
        return [f"{func}: FAKEMATCH body differs from the FUNCTIONAL body it replaced ({where}; promoted in {c[:12]}): `{was}` "
                f"-> `{now}`; only the wrapper, the marker and comments may change"]
    want = promoted
    accepted = []
    refused = [f"{func}: {r} ({where}; promoted in {c[:12]})" for _, _, _, r, _, _ in reversed(changes) if r]
    given = {}          # a name an applied [sym] rename gave (other than the function's own) -> the spelling it replaced
    for renames, rewrite, _, _, own, commit in reversed(changes):
        if renames:
            # m7-checkhard4 #2: a callee or global given back to a default spelling is a rename only as the second half of a pair:
            # an earlier applied step gave that name in place of this very spelling (A -> B, then B -> A, each at the same scoped
            # address, as st05 func_80115E98 in 133c2ea758 / d811d2acea). A give-back with no such step is a finding.
            backs = {a: b for a, b in renames.items() if DEFAULT_NAME_RE.match(b) and (a, b) != own}
            refused += [f"{func}: FAKEMATCH give-back {a} -> {b} at {commit[:12]} returns a name no earlier proved [sym] rename "
                        f"gave in place of {b} ({where}; promoted in {c[:12]})" for a, b in backs.items() if given.get(a) != b]
            for a, b in renames.items():
                if a in backs:
                    given.pop(a, None)
                elif (a, b) != own:
                    given[b] = a
            want = [(k, renames.get(t, t) if k == "id" else t) for k, t in want]
        if rewrite and want == rewrite[0]:
            _, want, note = rewrite
            accepted.append(f"{func}: {note}")
    if want == final:
        if notices is not None and not refused:
            notices.extend(accepted)
        return refused
    i, was, now = first_difference(want, final)
    hints = [hint for _, _, hint, *_ in changes if hint]
    if notices is not None:
        for _, details in hints:
            notices.extend(details)
    # Keep this hint stable for exact finding keys (ef6fbbb454). H-Q1 also allows proved PS1_RESIDUE insertions.
    return refused + [f"{func}: FAKEMATCH body differs from the body promoted in {c[:12]} ({where}): `{was}` -> `{now}`; after the "
            "promotion only comments, verified PC macro swaps, shared-header renames and [sym] default-name renames may change"
            + "".join(f"; {key}" for key, _ in hints)]


def compared_sha256(defn):
    """SHA-256 (hex) of a definition's token list, the exact body the history check compares (comments removed; one `kind<TAB>text`
    line per token). The accepted-findings list keys a history finding on it (m7-linttool1fix3 #1)."""
    return hashlib.sha256("".join(f"{k}\t{t}\n" for k, t in defn).encode("utf-8")).hexdigest()


def body_findings(path, func, text, rev, hops=8, notices=None, base=None, trace=None):
    """[message] for a marked function whose definition is not the FUNCTIONAL one it replaced. Walks the history of `path` back
    from `rev` commit by commit down to the promotion, finding the function in each parent by name or by its place (predecessor),
    and keeping the renames of [sym] commits (sym_renames); a function that moved files (a unit split) is followed to the file of
    the commit's parent that held it. `text` is `path` at `rev`. `trace`, a dict, receives when the walk reaches the promotion
    `body` (compared_sha256 of the compared body at `rev`) and `commits` (the full shas of the promotion and of every later commit
    on the walk that changed the definition's tokens: the finding's causal commits; m7-linttool1fix3 #1)."""
    cur = pick_definition(definitions(text), func)
    if cur is None:
        return []
    final, name, changes, causal = cur[0], func, [], []

    def at_promotion(c, *a):
        if trace is not None:
            trace.update(body=compared_sha256(final), commits=tuple([c] + causal))
        return promotion_finding(func, final, c, *a)
    edited = edited_marker(text, func)
    for _ in range(hops):
        graph = file_graph(rev, path)
        c = next(iter(graph), None)
        while c is not None:
            parents, subject = graph[c]
            text_c = git_show(c, path)
            d = pick_definition(definitions(text_c or ""), name)
            if d is None:
                return [f"{func}: FAKEMATCH lineage unresolved: {name} not in {path} at {c[:12]}"]
            # A mode-only change can survive git's simplified file history.
            if len(parents) == 1 and git_show(parents[0], path) == text_c and name in _history_marker_names(text_c):
                c = parents[0]
                continue
            chosen = None
            for p in parents:
                old_text = git_show(p, path)
                pred = predecessor(name, text_c, old_text)
                if pred is None:
                    continue
                if pred[0] == name and pred[1] == d[0] and pred[2]:
                    chosen = (p, pred, old_text)
                    break
                chosen = chosen or (p, pred, old_text)
            if chosen is None:
                break           # not in this file before c: created here, or moved in from another file
            p, (old, old_def, old_marked), old_text = chosen
            if not old_marked:
                return at_promotion(c, path, old, old_def, changes, name, d[0], edited and edited_marker(text_c, name, history=True), notices)
            changed = old_def != d[0]
            if changed:
                causal.append(c)
            if changed or old != name:
                changes.append(body_change(subject, old_def, d[0], old_text, text_c, path, path, p, c, old, name, base))
            name, c = old, p
        if c is None:
            return []
        # c brought the function into `path`: find it in c's parent (git's rename/copy source of the file, then any file that names it)
        parent = git_lines("rev-parse", "--verify", "-q", f"{c}^")
        if not parent:
            return []           # a history that starts marked (the root commit): no earlier version to compare with
        cands = [ln.split("\t")[1] for ln in git_lines("diff", "--name-status", "-M", "-C", parent[0], c, "--", *SOURCE_DIRS)
                 if ln[:1] in "RC" and ln.split("\t")[-1] == path]
        cands += [h.split(":", 1)[1] for h in git_lines("grep", "-l", "-w", "-e", name, parent[0], "--", *SOURCE_DIRS)]
        # m7-fmscope1: a function moves only within its scope; another overlay's same-name function (same address) is no source
        cands = [q for q in cands if scope_of(q) == scope_of(path)]
        found = None
        for q in cands:
            if q.endswith(".c") and q != path:
                pred = predecessor(name, text_c, git_show(parent[0], q))
                if pred is not None:
                    found = (q, pred)
                    break
        if found is None:
            return [f"{func}: FAKEMATCH lineage unresolved: {name} appears in {path} at {c[:12]} and no file of its parent "
                    "holds it"]
        q, (old, old_def, old_marked) = found
        if not old_marked:
            return at_promotion(c, q, old, old_def, changes, name, d[0], edited and edited_marker(text_c, name, history=True), notices)
        if old_def != d[0]:
            causal.append(c)
        changes.append(body_change(graph[c][1], old_def, d[0], git_show(parent[0], q), text_c, q, path,
                                   parent[0], c, old, name, base))
        rev, path, name = parent[0], q, old
    return [f"{func}: FAKEMATCH lineage unresolved: more than {hops} file moves"]


def marker_body_edits(before, after):
    """Already-promoted functions whose marker and body both change in one commit.

    Removing a FUNCTIONAL wrapper with a new marker is the normal promotion. Compare
    matching-build definitions to distinguish that from an edit of an existing promotion.
    Marker whitespace and body comments are not edits of their content.
    """
    import devicelint
    old_defs = new_defs = None
    old_marks = {name: (args, " ".join(note.split())) for _, name, args, note in _markers(before, history=True) if name}
    for _, name, args, note in _markers(after, history=True):
        if not name:
            continue
        pred = predecessor(name, after, before)
        if pred is None:
            continue
        old = pred[0]
        if old not in old_marks or old_marks[old] == (args, " ".join(note.split())):
            continue
        if old_defs is None:
            old_defs = definitions(devicelint.matching_text(before))
            new_defs = definitions(devicelint.matching_text(after))
        prior, current = pick_definition(old_defs, old), pick_definition(new_defs, name)
        if prior is not None and current is not None and prior[0] != current[0]:
            yield name


# The files whose edit changes what the range checks themselves say (m7-fmrange1): a range that changes one of them gets a note.
RULE_FILES = ("tools/fakematch.py", "tools/devicelint.py", "tools/lint_accepted.py", "config/lint_accepted.yaml",
              "config/lint_baseline/")


def body_changed(func, text, base_text):
    """True when the range BASE..HEAD adds or changes the marked function `func` of one file (m7-fmrange1): `text` is the file
    at HEAD, `base_text` at BASE (None: the file is new or moved in). Changed: no definition of that name in the BASE file, a
    different definition (header and body tokens, the NON_MATCHING wrapper), or a different marker (classes or text)."""
    if base_text is None:
        return True
    cur, old = pick_definition(definitions(text), func), pick_definition(definitions(base_text), func)
    if cur is None or old is None or cur[0] != old[0] or cur[2] != old[2]:
        return True
    mark = lambda t: [(m[2], m[3]) for m in _markers(t) if m[1] == func]     # the `edited body` modifier included
    return mark(text) != mark(base_text)


def marker_body_events(base, head):
    """Only commits in this range; inherited marker/body edits do not become new findings.

    Follow the lane's first-parent history. A merge contributes only edits of
    both marker and body relative to every parent, never an imported side event.
    """
    for commit in git_lines("rev-list", "--first-parent", "--reverse", f"{base}..{head}"):
        parents = git_lines("rev-parse", f"{commit}^@")
        # An inherited path is equal to at least one parent, so none of its
        # functions can have changed against every parent.
        paths = None
        for parent in parents:
            modified = {p for p in git_lines("diff", "--name-only", "--diff-filter=M", parent, commit, "--", *SOURCE_DIRS)
                        if p.endswith(".c")}
            paths = modified if paths is None else paths & modified
            if not paths:
                break
        for path in sorted(paths or ()):
            after = git_show(commit, path) or ""
            if "FAKEMATCH" not in after:
                continue
            names = None
            befores = []
            for parent in parents:
                before = git_show(parent, path) or ""
                befores.append(before)
                edits = set(marker_body_edits(before, after)) if "FAKEMATCH" in before else set()
                names = edits if names is None else names & edits
                if not names:
                    break
            # a failed git log reads as no [sym] commit (the event is kept)
            if names and (git_lines("log", "-1", "--format=%s", commit) or [""])[0].startswith("[sym]"):
                # m7-lintrename1: a [sym] commit that renames a name in the body and in the marker's note alike is no edit of the
                # marker; the body check judges the rename itself (its proof, or a finding)
                # (m7-lintrename1fix1: only under the rename the body path itself proves at each parent, never under any
                # substitution-shaped edit)
                names = {n for n in names if not all(
                    marker_note_renamed(n, b, after, functools.partial(proved_renames, path, q, commit))
                    for q, b in zip(parents, befores))}
            for name in sorted(names):
                yield path, name, commit


def proved_renames(path, parent, commit, old, name, before, after, old_def, new_def):
    """{old id: new id} of the rename the body path proves for one function between `parent` and `commit` (m7-lintrename1fix1,
    review P2 of m7-lintrename1): the shared-header or per-record proof (shared_header_renames: the record declaration renamed
    with its accesses), else the [sym] proof (body_change: config/symbols rows, the default-name and local rules, no refused
    own, callee or global pair). None when neither proves it: an edit that is merely substitution-shaped, as f04 -> f05 in an
    access and a note with no declaration change, keeps its marker/body event."""
    if old_def is None or new_def is None:
        return None
    shared, _ = shared_header_renames(old_def, new_def, path, path, parent, commit, old, name, [])
    if shared:
        return {a: b for a, b, _ in shared}
    subject = (git_lines("log", "-1", "--format=%s", commit) or [""])[0]     # a failed git log: no [sym] commit, no proof
    renames, rewrite, _, refused, _, _ = body_change(subject, old_def, new_def, before, after, path, path, parent, commit, old,
                                                     name, None)
    if refused or rewrite is not None or not renames:
        return None
    return dict(renames)


def marker_note_renamed(name, before, after, proved):
    """True when `name`'s definition in `after` is its predecessor's in `before` under a one-to-one identifier rename M that the
    rename proof accepts, and its markers are the predecessor's, classes the same and each note the old note with M applied
    (whitespace collapsed). `proved(old, name, before, after, old_def, new_def)` returns the proved map {old: new} or None
    (proved_renames in a walk; a fixed table in a unit test); every pair of M must be in it (m7-lintrename1fix1). Anything
    else: False (the marker/body event is kept)."""
    import devicelint
    import lint_accepted
    pred = predecessor(name, after, before)
    if pred is None:
        return False
    prior = pick_definition(definitions(devicelint.matching_text(before)), pred[0])
    current = pick_definition(definitions(devicelint.matching_text(after)), name)
    if prior is None or current is None:
        return False
    m = rename_map(prior[0], current[0], lambda a, b: True)
    if not m:
        return False
    raw = pick_definition(definitions(after), name)
    proof = proved(pred[0], name, before, after, pred[1], raw[0] if raw else None)
    if not proof or any(proof.get(a) != b for a, b in m.items()):
        return False
    marks = lambda t, f: [(list(args), " ".join(note.split())) for _, n, args, note in _markers(t, history=True) if n == f]
    old, new = marks(before, pred[0]), marks(after, name)
    return bool(old) and new == [(args, lint_accepted.renamed_text(note, m)) for args, note in old]


def marker_body_text(name, commit):
    return f"{name}: FAKEMATCH marker and body edited together after promotion in {commit[:12]}"


def marker_body_history(base, head):
    """The rendered event findings, retaining the history helper's public interface."""
    for path, name, commit in marker_body_events(base, head):
        yield f"{path}: {marker_body_text(name, commit)}"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--range", metavar="BASE")
    ap.add_argument("--head", default="HEAD")
    ap.add_argument("--all-bodies", action="store_true",
                    help="range mode: run the body (history) check on every marked function, not only those the range changes")
    ap.add_argument("paths", nargs="*")
    args = ap.parse_args(argv)
    if args.range and not args.check:
        print("usage: fakematch.py --check --range BASE [--head HEAD] [--all-bodies]", file=sys.stderr)
        return 2
    if args.all_bodies and not args.range:
        print("usage: --all-bodies needs --check --range BASE", file=sys.stderr)
        return 2
    paths = args.paths or [d for d in SOURCE_DIRS if os.path.isdir(d)]
    if not args.check:
        n = 0
        for p in c_files(paths):
            for line, name, classes, _ in markers(open(p, encoding="utf-8", errors="replace").read()):
                print(f"{p}:{line}: {name or '?'}: {', '.join(classes)}")
                n += 1
        print(f"fakematch: {n} marker(s)", file=sys.stderr)
        return 0
    total = 0
    reg = "src/pc/functest/main.c"
    head = base = None
    if args.range:
        # Every FAKEMATCH function of the HEAD tree (not only the files the range changed) must have a registry row at HEAD: a
        # later commit that drops only the row, and a promotion of a function that never had one, are both findings.
        bases = git_lines("rev-parse", "--verify", f"{args.range}^{{commit}}")
        if not bases:
            print(f"fakematch: invalid range base: {args.range}", file=sys.stderr)
            return 2
        base = bases[0]
        heads = git_lines("rev-parse", "--verify", f"{args.head}^{{commit}}")
        if not heads:
            print(f"fakematch: invalid range head: {args.head}", file=sys.stderr)
            return 2
        head = heads[0]
        from rangebase import comparison_base
        diff_base = comparison_base(".", base, head)
        old, new = registry_names(git_show(diff_base, reg) or ""), registry_names(git_show(head, reg) or "")
        names = subprocess.run(["git", "grep", "-l", "-e", "FAKEMATCH", "-e", PS1EXACT, head, "--", *SOURCE_DIRS],
                               capture_output=True, text=True).stdout.split()
        changed = git_lines("diff", "--no-renames", "--name-only", "--diff-filter=AM", diff_base, head, "--", *SOURCE_DIRS)
        files = sorted({n.split(":", 1)[1] for n in names if n.endswith(".c")} | {p for p in changed if p.endswith(".c")})
        read = lambda p: git_show(head, p) or ""
    else:
        # The no-range run (make hygiene): the working tree's markers against the working tree's registry.
        old = None
        new = registry_names(open(reg, encoding="utf-8").read()) if os.path.isfile(reg) else set()
        files = list(c_files(paths))
        read = lambda p: open(p, encoding="utf-8", errors="replace").read()
    if not args.range:
        print("body check: range mode only; docs/lane-rules.md", file=sys.stderr)
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import devicelint   # imported here: devicelint imports this module for the marker classes
    import lint_accepted
    accepted, baseline = lint_accepted.Accepted(), lint_accepted.Baseline()
    tmp = None
    if args.range:
        print(f"range acceptance config (working tree): {os.path.abspath(accepted.path)}", file=sys.stderr)
        try:
            # m7-lintrename1: a finding the comparison base already had on the same body, or on one the range only renamed (the
            # shared rename proof), is inherited: lint_accepted.RangeBase (its base tree is removed at exit). Not with
            # --all-bodies, which re-judges every body under the current rules on purpose.
            # The comparison base may be a tree (integration replayed onto BASE): the RangeBase is the range's own base commit.
            if not args.all_bodies:
                baseline.range_base = lint_accepted.RangeBase(".", base)
        except lint_accepted.LoadError as e:
            print(f"fakematch: {e}", file=sys.stderr)
            return 2
        # The layouts of the reviewed revision, not of the working tree: a later header edit must not change an old commit's verdict.
        tmp = tempfile.TemporaryDirectory(prefix="fakematch-")
        tar = subprocess.run(["git", "archive", head, "include"], capture_output=True)
        if tar.returncode == 0:
            subprocess.run(["tar", "-x", "-C", tmp.name], input=tar.stdout, check=True)
        inc = os.path.join(tmp.name, "include")
        inc = inc if os.path.isdir(inc) else None
    else:
        inc = "include" if os.path.isdir("include") else None
    for msg in split_macro_problems(inc):
        print(msg)
        total += 1
    for msg in scoped_split_problems(head, include_dir=inc):
        print(msg)
        total += 1
    counts = [0, 0]
    if args.range:
        # m7-fmrange1: the body check judges only the marked functions the range adds or changes (body_changed); a range that
        # changes a rule file says so in one line (not a finding: --all-bodies re-judges every body under the new rules).
        rules = [p for p in git_lines("diff", "--no-renames", "--name-only", diff_base, head, "--", *RULE_FILES)]
        if rules and not args.all_bodies:
            print(f"fakematch: note: the range changes rule file(s) {', '.join(rules)}; unchanged FAKEMATCH bodies are not "
                  f"re-judged in range mode (`--all-bodies` runs the body check on every marked function under the new rules)")
        for path, func, commit in marker_body_events(base, head):
            msg = marker_body_text(func, commit)
            try:
                hit = accepted.marker_body(path, func, msg, commit)
            except lint_accepted.LoadError as e:
                print(f"fakematch: {e}", file=sys.stderr)
                return 2
            print(f"ACCEPTED ({hit}): {path}: {msg}" if hit else f"{path}: {msg}")
            if not hit:
                total += 1
    try:
        total = _check_files(args, files, read, diff_base if args.range else None, inc, head, base, old, new, accepted, baseline,
                             devicelint, lint_accepted, total, counts)
    except lint_accepted.LoadError as e:
        # m7-lintrename1: the baseline or the range base could not be read (a failed git command, a lint that raised on the base
        # text): no verdict, never a clean one
        print(f"fakematch: {e}", file=sys.stderr)
        return 2
    in_scope, judged = counts
    if tmp is not None:
        tmp.cleanup()
    if args.range:
        how = "every marked function (--all-bodies)" if args.all_bodies else "the ones the range adds or changes"
        print(f"body check: {judged} of {in_scope} FAKEMATCH function(s) judged ({how})", file=sys.stderr)
    print(f"fakematch --check: {total} finding(s){lint_accepted.skipped_note(baseline.skipped)}"
          f"{lint_accepted.inherited_note(baseline)}", file=sys.stderr)
    return 1 if total else 0


def _check_files(args, files, read, diff_base, inc, head, base, old, new, accepted, baseline, devicelint, lint_accepted, total,
                 counts):
    """The per-file part of `--check` (split out by m7-lintrename1 so one handler turns a LoadError into exit 2); returns the new
    total and leaves [in_scope, judged] in `counts`."""
    in_scope = judged = 0
    for p in files:
        p = os.path.normpath(p)
        text = read(p)
        # Inspect markers in the requested revision, including malformed
        # markers that the normal tier parser cannot attach to a definition.
        previous = git_show(diff_base, p) if args.range and ("FAKEMATCH" in text or devicelint.SCALAR_WALK.search(text)) else None
        forms = devicelint.promotion_forms(previous, text, inc or devicelint.DEFAULT_INCLUDE)
        split_lines = {line for line, _, _, msg in forms if msg == "FAKEMATCH marker must be on one line"}
        for line, msg in marker_problems(text, p):
            if line not in split_lines:
                print(f"{p}:{line}: {msg}")
                total += 1
        for finding in forms:
            if not devicelint.report(p, finding, text, accepted, baseline, head):
                total += 1
        # PS1-exact ([P21], TAIL-Q1 (a) 2026-12-15): the marker only above the exact C in an `#ifdef NON_MATCHING` group's `#else`
        # arm beside the clean FUNCTIONAL C, and the function keeps its functest.
        for line, msg in ps1exact_problems(text):
            print(f"{p}:{line}: {msg}")
            total += 1
        for func in sorted(ps1exact_marked(text)):
            if not ps1exact_has_row(new, p, func):
                print(f"{p}: {func}: PS1-exact function has no functest registry row (it must keep its functest)")
                total += 1
        funcs = marked(text)
        split = {f for f, cls in funcs.items() if SPLIT in cls}
        for func, sites in sorted(devicelint.split_sites(text, split, inc or devicelint.DEFAULT_INCLUDE).items()):
            # ps1-split (user 2026-11-19, R1/R2): no hand cast, unset local or UB-class form outside a named split macro.
            for line, site, msg in sites:
                if "UB-class form" in msg:
                    continue            # the excluded-form walk below names these
                if msg.startswith("pointer cast over a byte offset"):
                    message = f"FAKEMATCH({SPLIT}) {msg}: `{site}`"
                    bid = baseline.match("fakematch", "ps1-split", p, func, message, text, head)
                    if bid:
                        print(f"BASELINE ({bid}): {p}:{line}: {func}: {message}")
                    else:
                        print(f"{p}:{line}: {func}: {message}")
                        total += 1
                    continue
                if not msg.startswith("uses unregistered alias"):
                    print(f"{p}:{line}: {func}: FAKEMATCH({SPLIT}) {msg}: `{site}`")
                    total += 1
                    continue
                finding = (line, func, "D17", f"FAKEMATCH({SPLIT}) {msg}: `{site}`")
                if not devicelint.report(p, finding, text, accepted, baseline, head):
                    total += 1
        if any(SYMBOL_VIEW in cls for cls in funcs.values()):
            # symbol-view (user 2026-12-02, FP7-Q1): two real symbols, a typed view that lands on the word, the view alone in the body.
            for line, func, msg in symbol_view_problems(text, scope_symbols(head, scope_of(p)), inc,
                                                        scope_functions(head, scope_of(p))):
                print(f"{p}:{line}: {func}: {msg}")
                total += 1
        if funcs:
            # A marker never stands over a UB-class form (EXCLUDED), whatever classes it names: devicelint's own D14/D16 walk finds them.
            for func, sites in sorted(devicelint.source_ub_sites(text, set(funcs), inc).items()):
                for line, cls, site, msg in sites:
                    print(f"{p}:{line}: {func}: FAKEMATCH function holds an excluded UB-class form ({cls}: {EXCLUDED[cls]}): "
                          f"`{site}`: {msg}; it stays FUNCTIONAL")
                    total += 1
        for func in sorted(funcs) if args.range else ():
            # The promoted body is the FUNCTIONAL body it replaced (the history of HEAD; range mode only, orchestrator 2026-11-17).
            # Only a body the range adds or changes, unless --all-bodies (m7-fmrange1: no findings on bodies a range left alone).
            in_scope += 1
            if not args.all_bodies and not body_changed(func, text, previous if previous is not None else git_show(diff_base, p)):
                continue
            judged += 1
            notices, trace = [], {}
            for msg in body_findings(p, func, text, head, notices=notices, base=base, trace=trace):
                # The accepted-findings list (config/lint_accepted.yaml, m7-linttool1fix2): only an exact listed history finding.
                hit = accepted.history(p, func, msg, trace)        # a LoadError: exit 2 (main's handler)
                if hit:
                    print(f"ACCEPTED ({hit}): {p}: {msg}")
                    continue
                # the baseline (config/lint_baseline/, user 2026-11-26 "Baseline them"): master's finding on a body that is unchanged
                # or a proven rename, its causal commits kept (tools/lint_accepted.py)
                bid = baseline.match("fakematch", "fakematch history", p, func, msg, text, head, commits=trace.get("commits"))
                if bid:
                    print(f"BASELINE ({bid}): {p}: {msg}")
                    continue
                print(f"{p}: {msg}")
                total += 1
            for msg in notices:
                print(f"{p}: {msg}")
        for func in funcs:
            if has_row(new, p, func):
                continue
            if old is not None and has_row(old, p, func):
                print(f"{p}: {func}: FAKEMATCH function lost its functest registry row (it must keep its functest)")
            else:
                print(f"{p}: {func}: FAKEMATCH function has no functest registry row (it must keep its functest)")
            total += 1
    counts[:] = [in_scope, judged]
    return total


if __name__ == "__main__":
    sys.exit(main())

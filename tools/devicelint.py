#!/usr/bin/env python3
"""devicelint.py --range BASE [HEAD] : the scheduling devices in the C of every function that the commits BASE..HEAD make MATCHING or change while MATCHING.
   devicelint.py --tree DIR...     : the same over every MATCHING function of every .c file under the directories (the master census).
   devicelint.py --all             : alias for --tree src/main src/ovl src/logo.
   devicelint.py --split-includes [DIR...] : reject unexpanded ps1ops.h macro names in either preprocessed build view.
   devicelint.py --rules           : the rule table (id, name, what it flags, the ruling, the allowed reason).
   devicelint.py --classify [--class C] [--files PATH...] [--tsv] [--summary] : the D16 census by class, with the macro call that replaces each
     class A, C-wide / C-prim (constant) and E store (`by hand: why` where none can be written).
Run it as `.venv/bin/python tools/devicelint.py ...` (stdlib only; `--range` reads both commits from git, so any checkout that has them will do, the
working tree is not looked at). Exit 0 clean, 1 findings, 2 usage or setup error. One line per finding: `file:line: FUNC: [rule-id name] what and why -- to clear: what to change` (`FIX`).

Why: a function is MATCHING only in plain C (`docs/compiler.md` section 7, "Matching-form rulings"): a form that is in the C only to steer what cc1 emits (a
saved register, the frame, the order of two instructions) keeps the function FUNCTIONAL. Reviews send these back one at a time; this reads the same things off
the text before the report (`docs/lane-rules-promotion.md`, "Before the report" [P19]).

What it reads. The text of each .c file is first reduced to the build the MATCHING tier is judged on (`#ifdef NON_MATCHING` / `VERSION_PC` groups blanked,
`#else` branches kept), then comments and string literals are blanked with offsets kept. A function is MATCHING if it has a definition in that text (an
`INCLUDE_ASM` line is not one); it is checked if it is new in the range or its definition text (header to closing brace) differs from BASE's. A function is read
as a list of statements (`{`, `}` and `;` end one; a `= { ... }` initialiser stays inside its statement). It is a lexical lint, not a C parser: no macro is
expanded, a local is a name declared as `TYPE name`, and its reads and writes are counted by name in the statements of the function (a member `.x` / `->x` of
the same spelling is not the local). The comments that justify a site are looked up in the lines around it (`NEAR`) and in the comment block above the function.

The rules live in one table (`RULES`, below), each with its ruling. A site that a ruling allows with a reason passes when the comment says the reason (the
words are in `ALLOW_*`): the comment must be real text, not a tag. Rulings not checked here (a statement order that nothing in the logic explains) stay a
reviewer's call: a lexical tool cannot read intent. Known limits: a pointer-typed local assigned in two branches counts once per textual write; a function
pointer declarator is not read; a local declared in a for-header is not a local here; macros that hide a declaration are not seen.

D11 (always-true test) resolves types without a second parser: the struct/union/typedef declarations and extern objects of the file itself and of every
`include/` header (`type_table`) give each name its shape (pointer level and array dimensions), and a chain `a.b->c[i]` is followed member by member
(`chain_shape`). A name or member whose type is not found gives no finding; a parameter written `T a[]` is a pointer and `T a[][N]` a pointer to an
array (`Pointee`: testing `a` is a null check, testing `a[i]` tests an array). A cast to a type narrower than a PS1 address (`(u8)buf`) can make the value
zero, so a condition under one is not read. D12 (identical arms) compares the code tokens of the two arms with whitespace and comments dropped (a string
or character literal is one token, its contents kept); a condition holding a call (`f()`, `(*f)()`, `f[i]()`), `++`/`--` or an assignment passes
(`SIDE_EFFECT`).
"""
import argparse
import bisect
import collections
import functools
import glob
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lint_accepted  # noqa: E402  (the accepted-findings list, m7-linttool1fix2)
import fieldmacros  # noqa: E402  (a header's field-list macros: StgRec's regions, m7-rectype1)
import fakematch  # noqa: E402  (the FAKEMATCH marker classes, user ruling 2026-11-16)
DEFAULT_INCLUDE = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "include")

NEAR = 2                    # a justifying comment within this many lines of the site counts

KEYWORDS = {"if", "else", "while", "for", "do", "switch", "case", "default", "return", "break", "continue", "goto", "sizeof", "typedef", "extern",
            "static", "struct", "union", "enum", "const", "volatile", "register", "unsigned", "signed", "void", "asm", "__asm__"}
NARROW = {"s8", "u8", "s16", "u16", "sint8", "uint8", "sint16", "uint16", "char", "short"}
PRIM_SIZE = {"s8": 1, "u8": 1, "char": 1, "sint8": 1, "uint8": 1, "s16": 2, "u16": 2, "short": 2, "sint16": 2, "uint16": 2, "s32": 4, "u32": 4,
             "int": 4, "sint32": 4, "uint32": 4, "long": 4}

# id, name, what it flags, the ruling (where it comes from), the allowed reason (None: no reason makes it MATCHING)
RULES = [
    ("D1", "empty-separator",
     "an empty `do { } while (0)` / `do ; while (0)`, a bare `;` or `{ }` statement, an empty `asm(\"\")` / `asm volatile(\"\" ::: \"memory\")`",
     "scheduling device (compiler.md s7, 2026-10-23): nothing in the logic needs it, it only separates two statements for the scheduler", None),
    ("F1", "single-statement-loop",
     "one statement wrapped in `do { S; } while (0)`",
     "scheduling boundary allowed with an F1 FAKEMATCH marker (user 2026-11-18)", None),
    ("D2", "cancelling-ops",
     "`x++; x--;`, `x += n; x -= n;`, `x = x;` (two neighbouring statements that undo each other), and inside one expression a factor of literal 0 "
     "(`x += (f() * 0) >> 12`) or a term added and subtracted again (`x + n - n`; a term with a call or a side effect is not compared)",
     "scheduling device (compiler.md s7, 2026-10-23)", None),
    ("D3", "volatile-local",
     "`volatile` on a local variable (not a pointer to volatile data): it only keeps a value out of the optimiser's hands",
     "scheduling device (compiler.md s7, 2026-10-23: `volatile` added only to steer the scheduler)",
     "a comment naming the hardware register or the device the object is (`/* hardware ... */`, `/* MMIO */`)"),
    ("D4", "const-local",
     "a local that is assigned one numeric constant (its initialiser or one assignment), never modified or address-taken, and read once or in several statements (a `const` local is a named constant and passes)",
     "scheduling device (compiler.md s7: a constant parked in a local); the constant goes where it is used",
     "read once only: a descriptive name (not `var_v0`, `temp_*`, `k`, `one`, `zero`) or a comment near the declaration that says what the constant is (`NEEDED`, `is the`, `means`); read in several statements there is none (walkstops1 review P2: `s16 turn = 0` added and tested)"),
    ("D5", "unused-local",
     "a local (also an array: a pad array) that is declared and never mentioned again",
     "unused pad local = scheduling device (compiler.md s7); lane4jk review P2 (`s32 unused0[10]`, `SVECTOR unused1`)",
     "an unused frame slot that sibling functions share (compiler.md s7, user 2026-10-25): the comment names the siblings (`func_XXXXXXXX` or a Capcom-style name such as `Logo_scene_wait`) and says `sibling`; "
     "at least one named sibling is defined in the same source file (C or INCLUDE_ASM; user 2026-11-04 and 2026-11-07, m7-harden8 r1)"),
    ("D6", "write-only-local",
     "a local that is written (an initialiser, an assignment) and never read, never address-taken: a dead store",
     "a local only to shape the frame or the allocation (compiler.md s7); a defined but unused memory read is allowed with its reason (2026-10-23)",
     "a comment at the declaration or the write that says what the dead read or copy is (`unused read`, `dead`, `the original ...`, `discarded`)"),
    ("D7", "early-address",
     "a pointer local set to an address (`&x->f`, `D_x + k`, `(u8 *)p + k`) and first used only after a call that does not take it: the address is computed "
     "early only to land in a saved register; not a typed struct-pointer local with 2+ field accesses (a named sub-record, user 2026-10-26)",
     "scheduling device (compiler.md s7: an address taken early only to get a saved register)",
     "2026-11-11 D7 R1: a typed field/sub-area address used once without an intervening call; R2: initialized once to a real member's own declared "
     "type, used once after at most one call on each path (m7-devr2 brief); no casts or views across calls. The asm evidence remains a review check"),
    ("D8", "field-offset-view",
     "`(u8 *)&p->a + k` (or `)[k]`) with k > 0: a byte pointer from one member reaching a different one; and an `extern` of a RECORD type whose address is "
     "inside the record of another `extern` of the same file (`D_80099ADA` over `D_80099AD8`; a scalar or byte array at an absolute address inside a record is "
     "the project's `[]` extern form and passes)",
     "an overlapping or fake record view used only for its address (lane4i review P2); the real layout is expressed with the real field",
     None),
    ("D9", "narrow-counter",
     "a loop counter (`s8`/`s16`/`u8`/`u16`) whose comment does not cite the asm evidence (the sign-extension pair `sll`/`sra`, the `andi`, the halfword "
     "load of the counter); a comment on the size, formlint, or nothing at all, is not evidence",
     "a narrow counter is MATCHING when the asm shows the original width (user 2026-10-24, compiler.md s7); sweep78 / sweep79 review P2 (`s16 slot` "
     "justified by a 56 B size difference)",
     "a comment within 2 lines of the declaration or of the loop that cites the asm's sign-extension (`sll`/`sra`, `sign-extend`, `andi`) of the counter"),
    ("D10", "scheduler-comment",
     "a comment that justifies a statement, a declaration or a local by the register allocator, the scheduler or the frame (`saved register`, "
     "`register order`, `keeps its frame`, `the scheduler places`), with no reason in the logic; formlint's own figures on a narrow local, cast or mask "
     "(`N B larger`) and a `NEEDED` comment are not flagged here",
     "the reason must be in the logic (sweep79 review P2: `a pointer local set before the call: gcc keeps it in a saved register`); sizes are formlint's "
     "figures, they go in the report, not in the code",
     None),
    ("D11", "always-true-test",
     "a condition (`if`, `while`, `for`, `?:`, an `&&` / `||` operand, `!x`) whose operand is an array object used as a value (an array member `p->arr` / "
     "`s.arr`, an array local, an array extern `T D_x[]`), or the address `&x` / `&p->f` of an object: its value is an address, never null",
     "always true: a test the asm cannot have (cc1 folds it away); St19 `if (arg0->f180)` over an `SVECTOR f180[11]` member (singlerule1 review, "
     "finding 1)",
     None),
    ("D12", "identical-arms",
     "`if (c) A else B` where A and B are the same after whitespace and comments are dropped; not flagged when the condition has a side effect that must run "
     "(a call, `++` / `--`, an assignment)",
     "wholly identical arms require a D12 FAKEMATCH marker (F2, user 2026-11-18); the plain form is A alone",
     None),
    ("D13", "early-table-pointer",
     "a pointer local assigned once, from an entry of a global table indexed by a global (`&D_x[D_y[0]]`, `D_x + D_y[0]`, `&Tab[Cur]`), whose one use (a "
     "dereference: `*p`, `p[k]`, `p->f`) follows, in the same block, one or more plain memory stores that do not touch it, its table or its index, with no "
     "call, no branch and no other statement between: the entry's address is taken before an unrelated store only to land the load in the store's shadow "
     "(D7 needs a call between and a constant index)",
     "scheduling device (st17 Stg_entry_setup review, 2026-11-03: the F354 early pointer, refused; st0a and st17 Stg_entry_setup are FUNCTIONAL)", None),
    ("D14", "cast-word-15c",
     "a 32-bit cast store or read at record offset 0x15C: `*(u32 *)((u8 *)X + 0x15C)` or `*(u32 *)&X->f15C` (also `s32`/`int`), over the u16 pair "
     "f15C/f15E; a halfword `X->f15C` access, other offsets and the STG_SET_SCALEZ_COLOUR macro (include/ovl/stgrec.h) are not flagged; a "
     "macro call is flagged unless it has three arguments and its record argument has no side effect (the PC form evaluates it twice)",
     "cast word store/read over the u16 pair f15C/f15E, refused 2026-11-04 (retry10d, retry13c); the named macro allowed 2026-11-07", None),
    ("D15", "carry-temp",
     "a scalar local assigned once from memory, read only as the whole value of a later plain memory store, with one or more unrelated plain memory "
     "stores between in the same block; independent side-effect-free scalar local assignments/initializers may intervene; no call, branch, loop head "
     "or label, and no change to the source object or its address dependencies; pointer locals set from the source object carry its dependency",
     "carry temp across an unrelated store, refused 2026-11-02 (st03 func_80113DB8 / st13 func_8011465C; retry15b func_8011CF8C)", None),
    ("D16", "cast-wide-store",
     "a store through a cast to a wider integer type: `*(u32 *)&X->f = ...` or `*(u16 *)&X->f = ...` whose field the file's and include/'s declarations show "
     "to be narrower than the cast, and `*(u32 *)((u8 *)X + N) = ...` whose bytes cover two or more typed fields of X's record; reads, the named macros "
     "(PS1_SET_HALF_PAIR, PS1_SET_BYTE_PAIR, PS1_SET_BYTE_QUAD, PS1_SET_HALF_BYTE_BYTE, PS1_SET_BYTE_BYTE_HALF, PS1_SET_HALF_PAIR_WORD, "
     "PS1_SET_BYTE_PAIR_HALF, PS1_SET_HALF_BYTE_BYTE_WORD: include/ps1ops.h; their stage aliases STG_SET_... and STG_SET_SCALEZ_COLOUR: include/ovl/stgrec.h; their casts live in "
     "the headers) and every site whose widths the lint cannot tell (an unknown record, a union member, a pad field, an unsized array) are not flagged; "
     "+0x15C word casts are D14's. A named macro call is flagged when it breaks the macros' limits: argument count, fields not on one base or named "
     "twice, a base with a side effect, a non-constant value for a four-field macro, fields not adjacent, aligned and of the macro's widths "
     "(a pad-named member is padding, except SVECTOR's `pad`). The read twin PS1_GET_BYTE_PAIR_HALF / STG_GET_BYTE_PAIR_HALF gets the same limits; "
     "over two global byte objects (`X[0]`, `Y[0]`) their addresses must be adjacent, the first aligned. "
     "PS1_SET_BYTE_PAIR may also name two adjacent, aligned global objects declared u8 (2026-11-20, question 17)",
     "hand-written cast store over two typed fields, refused 2026-11-08 (retry18 / pairstudy1 / retry20c rulings; named macros allowed; "
     "four-field constant and computed-pair macros allowed 2026-11-10; the three-field computed word PS1_SET_HALF_BYTE_BYTE_WORD 2026-11-10, question 21; "
     "the byte-pair read PS1_GET_BYTE_PAIR_HALF and SVECTOR.pad as a pair field 2026-11-10, questions 31 and 33)", None),
    ("D17", "fakematch-marker",
     "a `/* FAKEMATCH(<class>): ... */` marker (tools/fakematch.py) that names an excluded class (UB: D14, D16, cast-read, f15C-union, "
     "scalar-extern, unset-local, bound-overrun, unprototyped-args, narrow-param), an unknown class or none; a marker with allowed classes "
     "accepts its classes' own rules in that function (D7 for D7/countdown-row/addr-across-call, D5/D6 frame-pad, D1 reload-block, "
     "D15 carry-temp, D4 parked-const, D13 F354, D3 volatile) and nothing else; a ps1-split marker (user 2026-11-19, R1/R2) also needs "
     "its body to call a registered split macro (fakematch.split_macros) and to hold no hand cast of an address, of a byte-offset view "
     "or a constant-stepped byte pointer, and no local read but never set (a split macro's first argument counts as set)",
     "the FAKEMATCH tier (user 2026-11-16): byte-identical C through a marked style device; never a form a ruling calls UB", None),
    ("D18", "unruled-memory-call",
     "a call to `__builtin_memcpy` or `__builtin_memset` in MATCHING game C",
     "m7-formfix2 r1: these forms need a ruling before use in MATCHING code", None),
    ("D19", "scalar-extern-walk",
     "a promoted body indexes a scalar extern by PS1_A(&x) + i * sizeof(x) inside a dereferenced PS1_P",
     "P5 scalar-extern, fnlstage3 review", None),
    ("D20", "narrow-copy",
     "an 8/16-bit local copied from a still-live 32-bit local, or from a still-live 16-bit one (not a load or a loop counter); and a narrowing cast inside "
     "arithmetic, which widens the value again: of a still-live wider local (`(s16)wide + 1`), or of a shifted value that already fits (`(s8)(half >> 9) - x`)",
     "P3/P-Q1 register-only narrow copy: FAKEMATCH(narrow-latch), 2026-11-29; the class covers local copies, not the cast inside an expression "
     "(m7-opusform3 review 1)",
     "a cast of a live wider local only: a comment within 2 lines that cites the asm's conversion (`sll`/`sra`, `sign-extend`, `andi`), as D9: a real truncation"),
    ("D21", "array-address-roundtrip",
     "PS1_P(T, PS1_A(array) + index * sizeof(...)) on a declared array",
     "P13 integer round trip on a typed array, fnlstage10 review; not C1", None),
    ("D22", "byte-offset-read",
     "a dereferenced pointer cast over byte-offset arithmetic on a typed object, including same-width reads; and the same cast kept in a pointer local "
     "that is indexed or dereferenced later (`s16 *p = (s16 *)((u8 *)rec + 0x44); p[0]`; a record view read only through `->` is M12/M32's)",
     "M39 byte-offset cast read, fablepass3 review; M4 raw cursor, m7-fablepass7 review 1; use typed indexing or a registered split accessor", None),
    ("D23", "before-array-start",
     "a pointer formed before the first element of a declared array: `&D_x[0] - N`, `D_x - N`, `&D_x[-N]`, `D_x[-N]` with a literal N > 0 (through "
     "`PS1_RAM_REF` too); `&D_x[K] - N` with K >= N is inside the array",
     "undefined in C (P5 bound-overrun, m7-fablepass8 review 1); no reason and no marker class makes it MATCHING", None),
]
RULE = {r[0]: r for r in RULES}

ALLOW_D3 = re.compile(r"hardware|mmio|memory[- ]mapped|device", re.I)
ALLOW_D4 = re.compile(r"NEEDED|\bis the\b|\bmeans\b|\bnames?\b", re.I)
TEMP_NAME = re.compile(r"^(?:var_|temp_|tmp|local_|sp[0-9A-Fa-f]+$|[a-z]\d?$|[a-z]{2}$|(?:zero|one|two|three|four|five|eight|ten)$)")     # a decompiler temp or a number word: the name says nothing
ALLOW_D5 = re.compile(r"sibling", re.I)
ALLOW_D6 = re.compile(r"unused|dead|discard|original|reason", re.I)
ALLOW_D9 = re.compile(r"sign[- ]?ext|\bsll\b|\bsra\b|shift pair|\bandi\b|\bseb\b|\bseh\b|halfword (?:load|counter|variable)", re.I)
SCHED = re.compile(r"saved[- ]register|register (?:allocation|allocator|order|number|assignment)|\bregalloc\b|(?<!thread )scheduler|scheduling|(?:cc1|original|order|they|it|loads?|stores?) schedules?\b|\bschedules? (?:differently|like|ahead|earlier)\b|(?:load|prologue|store) schedule\b|\bstack frame\b|"
                   r"(?:keeps?|shapes?|preserves?|fixes?|pads?) (?:its|the) (?:frame|register)|(?<![-\w])frame (?:slot|size)|to get an? [st]\d\b|"
                   r"(?:in|into) an? [st]\d\b register|fills? the delay slot|instruction order|reorders? the", re.I)
FORMLINT_SITE = re.compile(r"\b(?:s8|u8|s16|u16|char|short|sint8|uint8|sint16|uint16)\s+\w|\(\s*(?:s8|u8|s16|u16|char|short)\s*\)|&\s*0x(?:FF|FFFF)\b")


def read_text(path):
    text = open(path, "rb").read().decode("latin-1")
    return fieldmacros.expand(text) if path.endswith(".h") else text   # a header's field-list macros (StgRec's regions)


def git_out(*args):
    r = subprocess.run(["git", *args], capture_output=True)
    if r.returncode:
        raise RuntimeError(f"git {' '.join(args)}: {r.stderr.decode(errors='replace').strip() or 'exit ' + str(r.returncode)}")
    return r.stdout.decode("latin-1")


# --- the text -------------------------------------------------------------------------------------------

def matching_text(text):
    """`text` as the PS1 matching build sees it: the lines of an inactive conditional group (and every directive line) blanked, offsets and newlines kept.
    No macro is defined (`NON_MATCHING`, `VERSION_PC` are not); a condition it cannot read is taken as true."""
    out, stack = [], []          # stack of [parent_active, taken, active]
    cont = False
    for line in text.split("\n"):
        stripped = line.strip()
        active = all(s[2] for s in stack)
        if cont or stripped.startswith("#"):
            was_cont = cont
            cont = stripped.endswith("\\")
            m = re.match(r"#\s*(\w+)\s*(.*)", stripped)
            if m and not was_cont:
                word, arg = m.group(1), re.sub(r"/\*.*?\*/|//.*", "", m.group(2)).strip()
                if word in ("if", "ifdef", "ifndef"):
                    cond = _condition(word, arg) and active
                    stack.append([active, cond, cond])
                elif word == "elif" and stack:
                    s = stack[-1]
                    cond = _condition("if", arg) and not s[1] and s[0]
                    s[2] = cond
                    s[1] = s[1] or cond
                elif word == "else" and stack:
                    s = stack[-1]
                    s[2] = (not s[1]) and s[0]
                    s[1] = s[1] or s[2]
                elif word == "endif" and stack:
                    stack.pop()
            out.append(" " * len(line))
        elif active:
            out.append(line)
        else:
            out.append(" " * len(line))
    return "\n".join(out)


def _condition(word, arg):
    if word == "ifdef":
        return False
    if word == "ifndef":
        return True
    if arg in ("0", "false"):
        return False
    if arg == "1":
        return True
    m = re.fullmatch(r"(!?)\s*defined\s*\(?\s*\w+\s*\)?", arg)
    if m:
        return bool(m.group(1))
    return True


def scan(text):
    """(code, lit, comments): `code` has the comments blanked, `lit` also the insides of string and character literals; offsets and newlines kept.
    `comments` is [(start, end, body)]."""
    n = len(text)
    code, lit, comments = list(text), list(text), []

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
            comments.append((i, end, text[i + 2:end - 2]))
            blank(code, i, end)
            blank(lit, i, end)
            i = end
        elif text.startswith("//", i):
            end = text.find("\n", i)
            end = n if end < 0 else end
            comments.append((i, end, text[i + 2:end]))
            blank(code, i, end)
            blank(lit, i, end)
            i = end
        else:
            i += 1
    return "".join(code), "".join(lit), comments


def functions(lit):
    """[(name, header_start, open_brace, close_brace, gap_start)] of the function definitions of the literal-free text `lit`; `gap_start` is the end of the
    previous top-level item (the comment block between it and the header belongs to the function)."""
    out, head_start, prev_end, i, n = [], 0, 0, 0, len(lit)
    while i < n:
        c = lit[i]
        if c == "{":
            head = lit[head_start:i]
            m = re.search(r"([A-Za-z_]\w*)\s*\(([^;{}]*)\)\s*$", head, re.S)
            j, d = i + 1, 1
            while j < n and d:
                d += {"{": 1, "}": -1}.get(lit[j], 0)
                j += 1
            is_def = bool(m) and "=" not in head.split("(")[0] and m.group(1) not in KEYWORDS
            if is_def:
                out.append((m.group(1), head_start + len(head) - len(head.lstrip()), i, j - 1, prev_end))
            i = j
            head_start = prev_end = i if is_def else head_start
            if not is_def:
                prev_end = i
            continue
        if c == ";":
            head_start = prev_end = i + 1
        i += 1
    return out


def macro_bodies(text):
    """{name: body} of the `#define`s of `text` (continuation lines joined, comments gone): the locals a macro reads or writes (`GW_U8(o)` over `gw`) count as used."""
    out = {}
    for m in re.finditer(r"^[ \t]*#[ \t]*define[ \t]+(\w+)(?:\([^)]*\))?((?:[^\n]*\\\n)*[^\n]*)", text, re.M):
        body = re.sub(r"\\\n", " ", m.group(2))
        out[m.group(1)] = re.sub(r"/\*.*?\*/|//.*", "", body, flags=re.S)
    return out


class Src:
    """One file's matching-build text: code, lit, comments, line lookup."""

    def __init__(self, text):
        self.raw = text
        self.text = matching_text(text)
        self.code, self.lit, self.comments = scan(self.text)
        self.nl = [i for i, ch in enumerate(self.text) if ch == "\n"]
        self.funcs = {f[0]: f for f in functions(self.lit)}
        self.macros = macro_bodies(text)

    def line(self, pos):
        return bisect.bisect_left(self.nl, pos) + 1

    def comment_lines(self):
        """{line: text} of the comments, a block comment on each line it spans."""
        out = {}
        for s, e, body in self.comments:
            for ln in range(self.line(s), self.line(max(e - 1, s)) + 1):
                out[ln] = out.get(ln, "") + " " + body
        return out

    def definition(self, name):
        f = self.funcs.get(name)
        return self.text[f[1]:f[3] + 1] if f else None


# --- statements -----------------------------------------------------------------------------------------

def statements(lit, lo, hi):
    """[(start, end, text)] between `lo` and `hi` of `lit`: `text` of a header ends before its `{`; a lone `{` and `}` are statements of their own; a `;`
    inside parentheses does not end one; `= { ... }` stays in its statement."""
    out, i, start, depth = [], lo, lo, 0
    while i < hi:
        c = lit[i]
        if c in "([":
            depth += 1
        elif c in ")]":
            depth -= 1
        elif depth <= 0 and c == ";":
            out.append((start, i + 1, lit[start:i + 1]))
            start = i + 1
        elif depth <= 0 and c == "{":
            if re.search(r"=\s*$|\b(?:struct|union|enum)\s*\w*\s*$", lit[start:i]):      # an initialiser, or the body of a local `struct { ... } t;`
                d, j = 1, i + 1
                while j < hi and d:
                    d += {"{": 1, "}": -1}.get(lit[j], 0)
                    j += 1
                i = j
                continue
            if lit[start:i].strip():
                out.append((start, i, lit[start:i]))
            out.append((i, i + 1, "{"))
            start = i + 1
        elif depth <= 0 and c == "}":
            if lit[start:i].strip():
                out.append((start, i, lit[start:i]))
            out.append((i, i + 1, "}"))
            start = i + 1
        i += 1
    return out


DECL = re.compile(r"^\s*(?P<q>(?:(?:register|const|volatile|static|auto|unsigned|signed|struct|union|enum)\s+)*)(?P<type>[A-Za-z_]\w*)"
                  r"(?P<rest>(?:\s+|\s*\*)[^;]*);\s*$", re.S)


def split_top(text, sep=","):
    parts, depth, cur = [], 0, []
    for ch in text:
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        if ch == sep and depth == 0:
            parts.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    parts.append("".join(cur))
    return parts


class Local:
    def __init__(self, name, type_, quals, is_ptr, dims, stmt_idx, init, volatile_obj):
        self.name, self.type, self.quals, self.is_ptr = name, type_, quals, is_ptr
        self.dims, self.is_arr = dims, bool(dims)
        self.stmt_idx, self.init, self.volatile_obj = stmt_idx, init, volatile_obj
        self.reads, self.writes, self.modifies, self.addr = [], [], [], False   # statement indices (the initialiser is a write at stmt_idx)


def parse_decl(stmt_text):
    """[(type, quals, name, is_ptr, array dimensions, init, volatile_obj)] of a declaration statement, else None."""
    m = DECL.match(stmt_text)
    if not m or m.group("type") in KEYWORDS:
        return None
    rest = m.group("rest")
    if rest.lstrip().startswith(("=", "(", "[", "-", "+", ".", "<", ">", "&&", "||")):
        return None
    out = []
    for d in split_top(rest):
        d = d.strip()
        dm = re.match(r"^(?P<stars>(?:\*\s*(?:(?:const|volatile)\s+)*)*)\s*(?P<name>[A-Za-z_]\w*)\s*(?P<dims>(?:\[[^\]]*\]\s*)*)\s*(?:=\s*(?P<init>.*))?$", d, re.S)
        if not dm:
            return None
        out.append((m.group("type"), m.group("q") + " ", dm.group("name"), "*" in dm.group("stars"), dm.group("dims"), (dm.group("init") or "").strip(),
                    "volatile" in dm.group("stars")))
    return out


def classify_use(text, name, is_ptr=False):
    """[(kind, pos)] of the occurrences of `name` in `text`: kind 'read', 'write' (a plain assignment target), 'modify' (`++`, `--`, compound assignment) or 'addr'.
    A store through a pointer local (`*p = x`, `p[i] = x`, `p->f = x`) reads the pointer; for an array or record local an element or member store is a write.
    A write or modify that is not the statement itself (`while (--n >= 0)`, `a = b = 0`, `(p = q) + 1`) also reads: its value is used."""
    out = []
    for m in re.finditer(r"(?<![\w.])(?<!->)" + re.escape(name) + r"\b", text):
        before = text[:m.start()].rstrip()
        after = text[m.end():]
        if before.endswith("&") and not before.endswith("&&") and not re.search(r"[\w\)\]]\s*&$", before):
            out.append(("addr", m.start()))
            continue
        if before.endswith("*") and not re.search(r"[\w\)\]]\s*\*$", before):          # a unary `*`: the pointer is read
            out.append(("read", m.start()))
            continue
        member = re.match(r"\s*(?:\[[^\]]*\]|\.\w+|->\w+)", after)
        if member and is_ptr:
            out.append(("read", m.start()))
            continue
        prefix = before.endswith(("++", "--"))
        head = before[:-2].rstrip() if prefix else before
        tail = re.match(r"\s*(?:\[[^\]]*\]|\.\w+|->\w+)*\s*(\+\+|--|[-+*/%&|^]=|<<=|>>=|=(?!=))", after)
        if not prefix and not tail:
            out.append(("read", m.start()))
            continue
        kind = "modify" if prefix or tail.group(1) != "=" else "write"
        out.append((kind, m.start()))
        at_start = (not head or head.endswith((";", "{", "}")) or re.search(r"(?:^|[;{}])\s*(?:else|do)$", head)
                    or re.fullmatch(r".*\bfor\s*\(", head, re.S))
        if not at_start:
            out.append(("read", m.start()))
    return out


SIBLING_NAME = re.compile(r"\b(?:func_[0-9A-Fa-f]{8}|[A-Z][A-Za-z0-9]*(?:_[A-Za-z0-9]+){2,})\b")


def raw_scan(src):
    """(code, lit, {name: function tuple}) of SRC's whole text, every conditional group kept (a FUNCTIONAL body under `#ifdef
    NON_MATCHING` too), comments blanked (m7-harden8fix r1, harden8 review P2 #6: a commented-out definition is none)."""
    if getattr(src, "_raw", None) is None:
        code, lit, _c = scan(src.raw)
        funcs = {}
        for f in functions(lit):
            funcs.setdefault(f[0], f)
        src._raw = (code, lit, funcs)
    return src._raw


def asm_include(src, name):
    """The asm path of SRC's `INCLUDE_ASM("DIR", NAME)` line outside comments (`DIR/NAME.s`), else None."""
    code, _lit, _f = raw_scan(src)
    m = re.search(rf'\bINCLUDE_ASM\s*\(\s*"([^"]*)"\s*,\s*{re.escape(name)}\s*\)', code)
    return f"{m.group(1)}/{name}.s" if m else None


def defined_in(src, name):
    """True when SRC's file defines NAME outside comments: a C body (MATCHING, or a FUNCTIONAL one under `#ifdef NON_MATCHING`)
    or an `INCLUDE_ASM(..., NAME)` line."""
    return name in src.funcs or name in raw_scan(src)[2] or asm_include(src, name) is not None


FRAME_CITE = re.compile(r"(?:frame|\$sp)\b[^.;\n]*?-?0x([0-9A-Fa-f]+)", re.I)


ASM_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))  # INCLUDE_ASM paths are relative to the repo root


def sibling_device(fn, lc, name, txt):
    """None when sibling NAME carries LC's frame device (m7-harden8fix r1, harden8 review P2 #6), else why not. A C sibling
    (MATCHING, analysed as devicelint analyses FN; FUNCTIONAL, from its declarations) declares a local its body never uses:
    an unused frame slot of its own (a FUNCTIONAL one without it may pass on the asm evidence). An ASM sibling needs assembly
    evidence: the comment cites its frame (`frame 0x48`,
    `$sp -0x48`) and its asm file's `addiu $sp, $sp, -0xNN` has that size."""
    src = fn.src
    if name in src.funcs:
        sib = Fn(src, name, src.comment_lines())
        if any(not (x.reads or x.writes or x.modifies or x.addr) for x in sib.locals):
            return None
        return f"its sibling {name} has no unused local slot: not the same frame device"
    _code, lit, funcs = raw_scan(src)
    if name in funcs:
        f = funcs[name]
        body = lit[f[2] + 1:f[3]]
        for m in re.finditer(r"^[ \t]*(?:(?:const|volatile|static|signed|unsigned|struct)\s+)*[A-Za-z_]\w*[\s*]+(\w+)\s*"
                             r"(?:\[[^\]]*\]\s*)*;", body, re.M):
            if m.group(1) not in KEYWORDS and len(re.findall(rf"(?<![\w.>]){re.escape(m.group(1))}\b", body)) == 1:
                return None
        if asm_include(src, name) is None or not FRAME_CITE.search(txt):  # its PS1 build is asm: the asm evidence may decide
            return f"its sibling {name} (FUNCTIONAL) has no unused local slot: not the same frame device"
    path = asm_include(fn.src, name)
    if path is None:
        return f"{name} is not defined in this file"
    cite = FRAME_CITE.search(txt)
    if not cite:
        return (f"its sibling {name} is assembly: the comment must cite the sibling's frame (`frame 0xNN`) for the asm to "
                "confirm")
    try:
        with open(os.path.join(ASM_ROOT, path), encoding="utf-8", errors="replace") as fh:
            asm = fh.read()
    except OSError:
        return f"its sibling {name} is assembly and {path} cannot be read to confirm the cited frame"
    m = re.search(r"\baddiu\s+\$sp,\s*\$sp,\s*-0x([0-9A-Fa-f]+)\b", asm)
    if not m or int(m.group(1), 16) != int(cite.group(1), 16):
        return (f"its sibling {name}'s asm frame ({'-0x' + m.group(1) if m else 'none'}) is not the cited "
                f"0x{cite.group(1)}")
    return None


def sibling_check(fn, txt, lc=None):
    """m7-harden8 r1 (stgapply18 review P2 #1): None when TXT names a sibling that FN's own source file defines, else why not.
    The frame slot may cite only a sibling in the same source file (user 2026-11-04: never another overlay; 2026-11-07: the
    same source file), so a sibling named in another file or overlay (`st1e func_80103B84`, `st00:Stg_anim_palette_step`)
    is not accepted on the name alone; nor is a name no function of this file has. m7-harden8fix r1: with LC, the sibling
    must also carry the same frame device (sibling_device)."""
    names = [n for n in dict.fromkeys(SIBLING_NAME.findall(txt)) if n != fn.name]
    here = [n for n in names if defined_in(fn.src, n)]
    if not here:
        return ("names no sibling this source file defines (" + (", ".join(names[:4]) + ("..." if len(names) > 4 else "") if names
                else "only this function's own name, in other files") + "): a frame slot may cite only a sibling in the same file "
                "(user 2026-11-04, 2026-11-07)")
    if lc is None:
        return None
    whys = [sibling_device(fn, lc, n, txt) for n in here]
    return None if any(w is None for w in whys) else "names a sibling of this file without the same frame slot: " + "; ".join(whys)


def sibling_comment(txt):
    return bool(ALLOW_D5.search(txt)) and bool(re.search(r"func_[0-9A-Fa-f]{8}|\b[A-Z][A-Za-z0-9]*(?:_[A-Za-z0-9]+){2,}\b", txt))   # a sibling named func_XXXXXXXX or by its Capcom-style name (Logo_scene_wait)


LOOP_HEAD = re.compile(r"\s*(?:\}\s*)?(?:while|for)\b")


class Fn:
    """The analysis of one function: its statements, locals and comments."""

    def __init__(self, src, name, comments_by_line):
        f = src.funcs[name]
        self.src, self.name = src, name
        self.hs, self.lo, self.hi, self.gap = f[1], f[2], f[3], f[4]
        self.cbl = comments_by_line
        self.stmts = statements(src.lit, self.lo + 1, self.hi)
        words = set(re.findall(r"[A-Za-z_]\w*", src.lit[self.lo:self.hi]))
        for mname in sorted(words & set(src.macros)):          # a macro's body is part of the function (naive expansion, once per use site)
            for m in re.finditer(r"(?<![\w.])" + mname + r"\b", src.lit[self.lo:self.hi]):
                pos = self.lo + m.start()
                body = src.macros[mname] + ";"
                for _, _, t in statements(body, 0, len(body)):
                    if t.strip() not in ("{", "}", ";"):
                        self.stmts.append((pos, pos + 1, t))
        self.doc = " ".join(body for s, e, body in src.comments if self.gap <= s and e <= self.hs)    # the comment block above the signature
        plist = src.lit[self.hs:self.lo].rsplit("(", 1)[-1].rsplit(")", 1)[0]
        self.params = set(re.findall(r"([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*(?:,|$)", plist))
        self.locals, self.decl_stmt = [], set()
        for i, (s, e, t) in enumerate(self.stmts):
            if t.strip().startswith(("return", "goto", "case", "else", "do")):
                continue
            ds = parse_decl(t)
            if ds is None or any(d[2] in KEYWORDS for d in ds):
                continue
            self.decl_stmt.add(i)
            for ty, q, nm, ptr, dims, init, vol in ds:
                self.locals.append(Local(nm, ty, q, ptr, dims, i, init, vol))
        for lc in self.locals:
            for i, (s, e, t) in enumerate(self.stmts):
                if i == lc.stmt_idx:
                    if lc.init:
                        lc.writes.append(i)
                    for ty, q, nm, ptr, arr, init, vol in parse_decl(t) or []:      # `s32 x = a->f00, y = x + 1;`: another declarator's initialiser reads x
                        if nm != lc.name:
                            for kind, _ in classify_use(init, lc.name, lc.is_ptr):
                                self._note(lc, kind, i)
                    continue
                if i in self.decl_stmt:                     # a later declarator's initialiser may read this local
                    for ty, q, nm, ptr, arr, init, vol in parse_decl(t) or []:
                        for kind, _ in classify_use(init, lc.name, lc.is_ptr):
                            self._note(lc, kind, i)
                    continue
                for kind, _ in classify_use(t, lc.name, lc.is_ptr):
                    self._note(lc, kind, i)

    @staticmethod
    def _note(lc, kind, i):
        if kind == "read":
            lc.reads.append(i)
        elif kind == "write":
            lc.writes.append(i)
        elif kind == "modify":
            lc.modifies.append(i)
        else:
            lc.addr = True

    def line_of(self, stmt_idx):
        s, _, t = self.stmts[stmt_idx]
        return self.src.line(s + len(t) - len(t.lstrip()))

    def near_comment(self, line, span=NEAR):
        return " ".join(self.cbl.get(l, "") for l in range(line - span, line + span + 1))

    def body_comments(self):
        return [(self.src.line(s), body) for s, e, body in self.src.comments if self.lo <= s <= self.hi]


# --- the rules ------------------------------------------------------------------------------------------

def rule_d1(fn, out):
    body = fn.src.lit[fn.lo + 1:fn.hi]
    for m in re.finditer(r"\bdo\s*(?:\{\s*\}|;)\s*while\s*\(\s*(?:0|false)\s*\)\s*;", body):
        out.append((fn.src.line(fn.lo + 1 + m.start()), fn.name, "D1", "empty `do { } while (0)`: nothing to loop, it only separates two statements"))
    st = fn.stmts
    for i, (s, e, t) in enumerate(st):
        prev = st[i - 1][2].strip() if i else ""
        owned = re.search(r"(\)|\belse|\bdo|=)\s*$", prev)          # the body of an if / loop, or an initialiser: not a separator
        if t.strip() == ";" and not owned:
            out.append((fn.src.line(s), fn.name, "D1", "an empty statement `;` used as a separator"))
        if t == "{" and i + 1 < len(st) and st[i + 1][2] == "}" and not owned:
            out.append((fn.src.line(s), fn.name, "D1", "an empty block `{ }` used as a separator"))
    for m in re.finditer(r"\b(?:__asm__|asm)\s*(?:volatile\s*)?\(\s*\"\"\s*(?::[^)]*)?\)", fn.src.code[fn.lo:fn.hi]):
        out.append((fn.src.line(fn.lo + m.start()), fn.name, "D1", "an empty asm statement: a scheduling barrier"))


def _norm(t):
    return re.sub(r"\s+", "", t)


LV = r"(\w[\w.\->\[\]]*)"


def rule_d2(fn, out):
    st = [(i, t) for i, (s, e, t) in enumerate(fn.stmts) if t not in ("{", "}")]
    for k, (i, t) in enumerate(st):
        n = _norm(t)
        m = re.fullmatch(LV + r"=\1;", n)
        if m:
            out.append((fn.line_of(i), fn.name, "D2", f"`{m.group(1)} = {m.group(1)};` assigns a value to itself"))
            continue
        if k + 1 >= len(st):
            continue
        n2 = _norm(st[k + 1][1])
        inc = re.fullmatch(r"(?:\+\+" + LV + "|" + LV + r"\+\+);", n)
        dec = re.fullmatch(r"(?:--" + LV + "|" + LV + r"--);", n2)
        if inc and dec and (inc.group(1) or inc.group(2)) == (dec.group(1) or dec.group(2)):
            out.append((fn.line_of(i), fn.name, "D2", f"`{inc.group(1) or inc.group(2)}++` followed by `--`: the two cancel"))
            continue
        a = re.fullmatch(LV + r"([-+])=(.+);", n)
        b = re.fullmatch(LV + r"([-+])=(.+);", n2)
        if a and b and a.group(1) == b.group(1) and a.group(3) == b.group(3) and a.group(2) != b.group(2):
            out.append((fn.line_of(i), fn.name, "D2", f"`{a.group(1)} {a.group(2)}= {a.group(3)}` followed by the inverse: the two cancel"))


EXPR_TOKEN = re.compile(r"0[xX][0-9A-Fa-f]+[uUlL]*|\d+[uUlL]*|[A-Za-z_]\w*|->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\S")
ZERO = re.compile(r"(?:0[xX])?0+[uUlL]*")
SUM_ENDS = {",", ";", "?", ":", "=", "<", ">", "<=", ">=", "==", "!=", "|", "^", "&&", "||", "<<", ">>", "{", "}", "return", "case",
            "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}        # looser than `+`, or no operator: another sum starts after it


def _cast_close(toks, i):
    """Whether the `)` at toks[i] closes a cast: a pointer type or a primitive type alone in its parentheses."""
    j = i - 1
    while j >= 0 and re.fullmatch(r"[A-Za-z_]\w*|\*", toks[j]):
        j -= 1
    inner = toks[j + 1:i]
    return bool(j >= 0 and toks[j] == "(" and inner and inner[0] != "*" and (inner[-1] == "*" or inner[-1] in SCALAR_TYPES))


def _binary_at(toks, i):
    """Whether the operator at toks[i] has a left operand."""
    if not i:
        return False
    p = toks[i - 1]
    if p == ")":
        return not _cast_close(toks, i - 1)
    return p in ("]", "++", "--") or bool(re.fullmatch(r"\w+", p) and p not in ("return", "case", "else", "do", "sizeof"))


def _zero_factor(toks, i, step):
    """Whether the factor that starts at toks[i] and runs in direction `step` (1 or -1) is a literal 0, in any number of parentheses."""
    near, far = ("(", ")") if step > 0 else (")", "(")
    depth = 0
    while 0 <= i < len(toks) and toks[i] == near:
        i, depth = i + step, depth + 1
    if not (0 <= i < len(toks) and ZERO.fullmatch(toks[i])):
        return False
    beyond = toks[i + 1:] if step > 0 else toks[:i][::-1]
    if not depth:
        return beyond[:1] != ["."]               # half of a float
    if beyond[:depth] != [far] * depth:
        return False
    first = i - depth                            # leftwards, the outermost `(`: `f(0) * x` and `sizeof(0) * x` are no zero factors
    return step > 0 or not (_binary_at(toks, first) or toks[first - 1:first] == ["sizeof"])


def cancelled_terms(text):
    """Why the terms of the expressions of `text` that contribute nothing do so: a factor of literal 0, a term both added and subtracted in one sum."""
    toks, out = EXPR_TOKEN.findall(text), []
    for i, t in enumerate(toks):
        if t == "*" and _binary_at(toks, i) and (
                _zero_factor(toks, i - 1, -1) or _zero_factor(toks, i + 1, 1)):
            out.append("a term is multiplied by literal 0")

    def end_sum(terms, stop):
        signs = collections.defaultdict(set)
        for k, (sign, start) in enumerate(terms):
            end = terms[k + 1][1] - 1 if k + 1 < len(terms) else stop
            key = " ".join(toks[start:end])
            if key and not re.search(r"[\w)\]] \(|\+\+|--|['\"]|(?:^| )[-+*/%&|^<>]*= ", key):
                signs[key].add(sign)
        out.extend(f"`{key}` is added and subtracted in one expression" for key, both in signs.items() if len(both) == 2)

    open_sums = [[(1, 0)]]                       # per open bracket: the (sign, first token) of the current sum's terms
    for i, t in enumerate(toks):
        if t in ("(", "["):
            open_sums.append([(1, i + 1)])
        elif t in (")", "]"):
            if len(open_sums) > 1:
                end_sum(open_sums.pop(), i)
        elif t in ("+", "-") and _binary_at(toks, i):
            open_sums[-1].append((1 if t == "+" else -1, i + 1))
        elif t in SUM_ENDS or (t == "&" and _binary_at(toks, i)):
            end_sum(open_sums[-1], i)
            open_sums[-1] = [(1, i + 1)]
    end_sum(open_sums[0], len(toks))
    return out


def rule_d2_terms(fn, out):
    for i, (s, e, t) in enumerate(fn.stmts):
        for why in cancelled_terms(t):
            out.append((fn.line_of(i), fn.name, "D2", why + ": it cancels"))


def rule_d3(fn, out):
    for lc in fn.locals:
        if ("volatile" in lc.quals.split() and not lc.is_ptr) or lc.volatile_obj:
            line = fn.line_of(lc.stmt_idx)
            if not ALLOW_D3.search(fn.near_comment(line)):
                out.append((line, fn.name, "D3", f"local `{lc.name}` is `volatile`: only the optimiser sees it"))


NUM = re.compile(r"^\(?-?\s*(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*\)?$")


def rule_locals(fn, out):
    """D4, D5 and D6: what the reads and writes of each local say."""
    for lc in fn.locals:
        if lc.addr:
            continue
        line = fn.line_of(lc.stmt_idx)
        near = fn.near_comment(line)
        if not (lc.reads or lc.writes or lc.modifies):
            kind = "pad array" if lc.is_arr else "unused local"
            cited = [t for t in (near, fn.doc) if sibling_comment(t)]
            if not cited:
                out.append((line, fn.name, "D5", f"{kind} `{lc.name}` is declared and never used: it only shapes the frame"))
            elif all(why := sibling_check(fn, t, lc) for t in cited):
                out.append((line, fn.name, "D5", f"{kind} `{lc.name}` is a frame slot whose sibling comment {why}"))
            continue
        if not lc.reads:
            around = near
            for i in lc.writes + lc.modifies:
                around += " " + fn.near_comment(fn.line_of(i), 1)
            if not ALLOW_D6.search(around):
                out.append((line, fn.name, "D6", f"local `{lc.name}` is written and never read: a dead store with no comment saying what it is"))
            continue
        if lc.reads and len(lc.writes) == 1 and not lc.modifies and not lc.is_arr:
            if lc.stmt_idx in lc.writes:
                val = lc.init
            else:
                m = re.search(r"(?<![\w.])" + re.escape(lc.name) + r"\s*=\s*([^;]*);", fn.stmts[lc.writes[0]][2])
                val = m.group(1).strip() if m else None
            if not (val and NUM.match(val)):
                continue
            nread = len(set(lc.reads))
            if nread == 1:
                if not ALLOW_D4.search(near) and TEMP_NAME.match(lc.name):
                    out.append((line, fn.name, "D4", f"local `{lc.name}` is assigned the constant {val} and read once: put the constant where it is used"))
            elif "const" not in lc.quals.split():       # read twice or more: a name or a comment does not make a parked constant a value (walkstops1 review P2, `s16 turn = 0`)
                out.append((line, fn.name, "D4", f"local `{lc.name}` is assigned the constant {val} and never changes, but is read in {nread} statements: put the constant where it is used"))


CALL = re.compile(r"(?<![\w.>])([A-Za-z_]\w*)\s*\(")
NOT_CALL = KEYWORDS | {"rsin", "rcos", "SCRATCHPAD", "getaddr", "setaddr", "nextPrim", "termPrim", "addPrim", "abs"}


def has_call(text):
    for m in CALL.finditer(text):
        w = m.group(1)
        if w in NOT_CALL or w.startswith(("PS1_", "gte_")) or w.isupper():
            continue
        return True
    return False


def addr_rhs(rhs, known):
    """True if the right-hand side computes an ADDRESS (not a loaded value): `&x`, an array name plus an offset, a byte-pointer cast plus an offset."""
    r = re.sub(r"\(\s*(?:const\s+|volatile\s+)*[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?\s*\*+\s*\)", "", rhs)
    r = r.strip("() \t\n")
    if r.startswith("&"):
        return True
    m = re.match(r"^([A-Za-z_]\w*)\s*[-+]\s*(?:0[xX][0-9A-Fa-f]+|\d+)", r)
    return bool(m and (m.group(1).startswith("D_") or m.group(1) in known))


def stable_addr(rhs):
    """True if the address expression cannot change under a call: no variable subscript (`&a->items[a->index]` is a snapshot of an index a callee
    may move), no dereference, no call and no pointer loaded from memory on the way (a second `->`)."""
    r = rhs.strip()
    without_casts = re.sub(r"\(\s*(?:const\s+|volatile\s+)*[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?\s*\*+\s*\)", "", r)
    if re.search(r"\[(?!\s*(?:0[xX][0-9A-Fa-f]+|\d+)\s*\])", r) or "*" in without_casts or r.count("->") > 1:
        return False
    return not has_call(r)


def base_changed(text, name):
    """True if `text` writes, modifies or takes the address of the variable `name` itself (`&p->f` and `&p[1]` take a member's address and leave `p` as it was)."""
    for kind, pos in classify_use(text, name, True):
        if kind in ("write", "modify") or (kind == "addr" and not re.match(r"\w+\s*(?:->|\.|\[)", text[pos:])):
            return True
    return False


def block_of(fn, j):
    """(open, close) statement indexes of the innermost `{ }` block holding statement `j`, or None at the function's top level. Macro statements appended
    after the body (they have no braces) are ignored."""
    stack, found = [], None
    for k, (s, e, t) in enumerate(fn.stmts):
        if t == "{":
            stack.append(k)
        elif t == "}" and stack:
            o = stack.pop()
            if o < j < k and (found is None or o > found[0]):
                found = (o, k)
    return found


def ends_the_path(fn, blk):
    """True if the block's last statement is `return`: control leaves the function there and never reaches the use. `goto` and `break` are not counted
    (devicelint2-r3 review P2): their target may be the use or lie before it, so a write before them can still reach it."""
    k = blk[1] - 1
    while k > blk[0] and fn.stmts[k][2].strip() in ("", ";"):
        k -= 1
    return k > blk[0] and bool(re.match(r"\s*return\b", fn.stmts[k][2]))


def base_changes_before_use(fn, i0, j, use, name):
    """True if statement `j` (between the held address at `i0` and its use at `use`) changes the variable `name` in a way that reaches the use. Not counted
    (devicelint2-r3 review P2s): a write in an inner block that declares its own `name`, and a write in a block that ends in `return` while the use lies
    outside it (no path from that write reaches the use). A block ending in `goto` or `break` still counts as a change: the target may reach the use."""
    if not base_changed(fn.stmts[j][2], name):
        return False
    for d in fn.decl_stmt:
        # a declaration of `name` after the held address is an inner variable of the same name (C declares before use): its scope runs to the end of its block
        if i0 < d <= j and any(nm == name for _, _, nm, _, _, _, _ in parse_decl(fn.stmts[d][2]) or []):
            blk = block_of(fn, d)
            if blk and j < blk[1]:
                return False
    blk = block_of(fn, j)
    if blk and not (blk[0] < use < blk[1]) and ends_the_path(fn, blk):
        return False
    return True


SCALAR_TYPES = NARROW | {"s32", "u32", "sint32", "uint32", "s64", "u64", "int", "long", "unsigned", "void", "float", "double", "size_t"}


def typed_subrecord(lc):
    """True if the pointer local points at a struct (not a byte or scalar): `StgSub *sub`, never `u8 *sub` or `s32 *p`."""
    base = re.sub(r"\b(?:const|volatile|struct)\b", "", lc.type).strip()
    return bool(re.match(r"^[A-Za-z_]\w*$", base)) and base not in SCALAR_TYPES


def d7_call_count(text):
    """Conservative call count for the narrow R2 exception, including calls in initializers and indirect calls.
    Known field/PS1 intrinsics are expressions; an unknown macro might call and cannot establish the exception."""
    text = without_casts(text)
    pure = {"MEMMAP_PTR", "PS1_KUSEG_P", "SCRATCHPAD"} | {"STG_" + name for name in FIELD_MACROS}
    return sum(m.group(1) not in KEYWORDS | pure
               and not m.group(1).startswith(("PS1_", "gte_")) for m in CALL.finditer(text)) + len(re.findall(r"[)\]]\s*\(", text))


def d7_path_calls(text):
    """Upper bound on calls along one path through a structured sequence. Exclusive if/else arms take their maximum.
    Loops containing calls and jumps cannot prove a one-call bound and deliberately refuse the new exception.
    A switch uses the sum of its arms (conservative in the presence of fallthrough)."""
    def statement(i):
        while i < len(text) and text[i].isspace():
            i += 1
        if i == len(text):
            return i, 0
        if text[i] == "{":
            end = match_close(text, i)
            return end + 1, d7_path_calls(text[i + 1:end])
        cond = re.match(r"if\s*\(", text[i:])
        if cond:
            start = i + cond.end() - 1
            end = match_close(text, start)
            after, yes = statement(end + 1)
            alt = re.match(r"\s*else\b", text[after:])
            no = 0
            if alt:
                after, no = statement(after + alt.end())
            return after, d7_call_count(text[start + 1:end]) + max(yes, no)
        control = re.match(r"(for|while|switch)\s*\(", text[i:])
        if control:
            start = i + control.end() - 1
            end = match_close(text, start)
            body = end + 1
            while body < len(text) and text[body].isspace():
                body += 1
            if body < len(text) and text[body] == "{":
                after = min(len(text), match_close(text, body) + 1)
            else:
                arm = _arm(text, body, len(text))
                if arm is None:
                    return len(text), 2
                after = arm[1]
            chunk = text[start + 1:after]
            count = d7_call_count(chunk)
            if re.search(r"\bgoto\b", chunk) or (count and (control.group(1) != "switch" or re.search(r"\b(?:for|while|do)\b", chunk))):
                count = 2
            return after, count
        if re.match(r"(?:do|goto)\b|\w+\s*:", text[i:]):
            return len(text), 2
        arm = _arm(text, i, len(text))
        if arm is None:
            return len(text), 2
        return arm[1], d7_call_count(text[i:arm[1]])

    i, total = 0, 0
    while i < len(text):
        i, count = statement(i)
        total += count
    return total


def d7_real_member(fn, lc, i0, i1, rhs):
    """R2's type and single-use proof; a cast/view, unknown member type, or later assignment cannot qualify.
    R1 needs no exception here: without a call the original D7 rule already leaves typed field/sub-area addresses alone."""
    if i0 != lc.stmt_idx or not lc.init or lc.writes != [i0] or lc.modifies or lc.addr or len(lc.reads) != 1:
        return False
    member = re.fullmatch(r"\s*&\s*(\w+\s*->\s*\w+(?:\s*\.\s*\w+)*)\s*", rhs)
    if member is None:
        return False
    tables, scope = file_tables(fn.src), fn_scope(fn)
    members = []
    actual = chain_shape(re.sub(r"\s+", "", member.group(1)), scope, tables, members)
    # Compare the declared types before alias expansion: the older type table intentionally discards scalar signedness.
    actual = members[-1][0][members[-1][1]] if actual is not None and members else None
    pointer = scope.get(lc.name)
    if actual is None or pointer is None or actual[2] or pointer[2]:
        return False
    fields, name = members[-1]
    declared = getattr(fields, "declared_types", {}).get(name)
    local_type = " ".join((lc.quals + lc.type).split())
    if pointer != (actual[0], actual[1] + 1, 0) or declared is None or local_type != declared:
        return False
    between = fn.src.lit[fn.stmts[i0][1]:fn.stmts[i1][0]]
    return d7_path_calls(between) <= 1


def rule_d7(fn, out):
    bases = fn.params | {l.name for l in fn.locals if l.is_ptr and not l.is_arr}      # `(u8 *)arg0 + 0x308` where `arg0` is a pointer local assigned from the parameter (families16 review P2: st09 Stg_interactive_object_talk)
    for lc in fn.locals:
        if not lc.is_ptr or lc.is_arr or not lc.reads:
            continue
        first = None
        if lc.init and addr_rhs(lc.init, bases) and stable_addr(lc.init):
            first = (lc.stmt_idx, lc.init)
        else:
            for i in lc.writes:
                if i == lc.stmt_idx:
                    continue
                m = re.search(r"(?<![\w.])" + re.escape(lc.name) + r"\s*=\s*([^;]*);", fn.stmts[i][2])
                if m and addr_rhs(m.group(1), bases) and stable_addr(m.group(1)):
                    first = (i, m.group(1))
                break                       # only the first assignment decides
        if not first:
            continue
        i0 = first[0]
        uses = [j for j in lc.reads + lc.modifies if j > i0]
        if len(set(uses)) != 1:
            continue                        # D7 is an address held for one use, not a base used throughout the function
        i1 = min(uses)
        if typed_subrecord(lc) and len({m.group(1) for st in fn.stmts[i0:] for m in re.finditer(r"(?<![\w.])" + re.escape(lc.name) + r"\s*->\s*(\w+)", st[2])}) >= 2:
            continue                        # a typed sub-record pointer reaching 2+ distinct fields is a named sub-record, MATCHING (user ruling 2026-10-26, docs/d7-study.md); `sub->f04 = sub->f04 + 1` is one field
        mids = [j for j in range(i0 + 1, i1) if fn.stmts[j][2] not in ("{", "}") and j not in fn.decl_stmt]
        held = {w for w in re.findall(r"[A-Za-z_]\w*", first[1]) if w != lc.name and (w in fn.params or any(o.name == w for o in fn.locals))}
        if any(base_changes_before_use(fn, i0, j, i1, b) for j in range(i0 + 1, i1) for b in held):
            continue                        # a variable of the address expression is reassigned, modified or has its address taken before the use: the held address is a real snapshot of its old value
        calls = [j for j in mids if has_call(fn.stmts[j][2])]
        # The new allowance must also see a call in another local's initializer or through a callback.
        calls += [j for j in range(i0 + 1, i1) if d7_call_count(fn.stmts[j][2])]
        if calls and not any(re.search(r"\b" + re.escape(lc.name) + r"\b", fn.stmts[j][2]) for j in mids):
            if d7_real_member(fn, lc, i0, i1, first[1]):
                continue
            line = fn.line_of(i0)
            out.append((line, fn.name, "D7", f"pointer `{lc.name}` takes the address `{first[1].strip()[:40]}` and is first used at line {fn.line_of(i1)}, "
                                             "after a call: an early address"))


BYTE_PTR = r"\(\s*(?:u8|s8|char|uint8|sint8|unsigned\s+char)\s*\*\s*\)"
MEMBER = r"\w+(?:\[[^\]]*\])*(?:(?:->|\.)\w+(?:\[[^\]]*\])*)+"          # `p->a`, `p.a.b`, `p->a[i].b`: the address of a member, not of a whole record or variable
OFF = r"(0[xX][0-9A-Fa-f]*[1-9A-Fa-f]\w*|[1-9]\d*)"


def rule_d8(fn, out):
    body = fn.src.lit[fn.lo:fn.hi]
    pats = [re.compile(BYTE_PTR + r"\s*&\s*" + MEMBER + r"\s*\)?\s*\+\s*" + OFF + r"\b"),
            re.compile(r"\(\s*" + BYTE_PTR + r"\s*&\s*" + MEMBER + r"\s*\)\s*\[\s*" + OFF + r"\s*\]")]
    seen = set()
    for p in pats:
        for m in p.finditer(body):
            if body[:m.start()].rstrip().endswith("*"):
                continue                # `*(u8 *)&p->f0C + 1` dereferences the cast first: the value plus one, not a pointer reaching into the record
            ln = fn.src.line(fn.lo + m.start())
            if ln not in seen:
                seen.add(ln)
                text = re.sub(r"\s+", " ", m.group(0))
                out.append((ln, fn.name, "D8", f"`{text}`: a byte pointer from one field reaching {m.group(m.lastindex)} bytes further"))


def loop_counter(fn, lc):
    """True if the local `lc` is a loop counter: stepped by `++`, `--`, `+= k` or `x = x + k`, and compared in a `while` / `for` header."""
    stepped = bool(lc.modifies) or any(re.search(r"(?<![\w.])" + re.escape(lc.name) + r"\s*=\s*" + re.escape(lc.name) + r"\s*[-+]", fn.stmts[i][2])
                                       for i in lc.writes if i != lc.stmt_idx)
    if not stepped:
        return False
    return any(LOOP_HEAD.match(t) and re.search(r"(?<![\w.])" + re.escape(lc.name) + r"\b", t) and re.search(r"[<>]|!=", t) for s, e, t in fn.stmts)


def rule_d9(fn, out):
    for lc in fn.locals:
        if lc.type not in NARROW or lc.is_ptr or lc.is_arr or lc.addr or not loop_counter(fn, lc):
            continue
        line = fn.line_of(lc.stmt_idx)
        ctx = fn.near_comment(line)
        for i, (s, e, t) in enumerate(fn.stmts):
            if i in lc.modifies or (i in lc.writes and i != lc.stmt_idx) or (LOOP_HEAD.match(t) and re.search(r"\b" + lc.name + r"\b", t)):
                ctx += " " + fn.near_comment(fn.line_of(i))
        if not ALLOW_D9.search(ctx):
            why = "its comment cites a size or formlint, not the asm" if re.search(r"\bB\b|bytes|smaller|formlint|plain", ctx) else "no comment cites the asm's sign-extension"
            out.append((line, fn.name, "D9", f"`{lc.type} {lc.name}` counts a loop: {why}"))


def rule_d10(fn, out):
    seen = set()
    lines = fn.src.text.split("\n")
    for ln, body in fn.body_comments() + [(fn.src.line(fn.hs) - 1, fn.doc)]:
        m = SCHED.search(body)
        if m and sibling_comment(body):
            continue                    # the allowed unused frame slot that sibling functions share (D5 accepts it): it names the slot and the siblings
        if m and "NEEDED" in body:
            continue                    # the allowed-reason marker of a reused dead variable / a narrow counter with its evidence
        if m and fn.hs < fn.lo and ln <= len(lines) and ln > fn.src.line(fn.lo) and FORMLINT_SITE.search(lines[ln - 1]):
            continue                    # formlint asks a narrow local, cast or mask for a comment on what the plain form does: its figures are not a device
        if m and (ln, m.group(0)) not in seen:
            seen.add((ln, m.group(0)))
            out.append((ln, fn.name, "D10", f"a comment justifies the code by the compiler's output (`{m.group(0)}`): the reason must be in the logic"))


# --- D11 (array or address as a condition) and D12 (identical arms) ------------------------------------

TYPE_HEAD = re.compile(r"^\s*(?:(?:const|volatile|unsigned|signed|register|static|extern|auto|struct|union|enum)\s+)*([A-Za-z_]\w*)(.*)$", re.S)
DECLARATOR = re.compile(r"^\s*(?:(?P<stars>(?:\*\s*(?:(?:const|volatile)\s+)*)*)\s*(?P<name>[A-Za-z_]\w*)"
                        r"|\(\s*(?P<fstars>\*+)\s*(?P<fname>[A-Za-z_]\w*)\s*(?P<fdims>(?:\[[^\]]*\]\s*)*)\)\s*\(.*\))"
                        r"\s*(?P<dims>(?:\[[^\]]*\]\s*)*)(?::\s*\w+\s*)?(?:=.*)?$", re.S)


def declarators(text):
    """[(type, name, pointer depth, array dims)] of a declaration `TYPE d1, d2 = x` (no `;`; a function pointer `(*f)(...)` is a pointer), else []."""
    m = TYPE_HEAD.match(text)
    if not m or m.group(1) in KEYWORDS:
        return []
    out = []
    for d in split_top(m.group(2)):
        if not d.strip():
            continue
        dm = DECLARATOR.match(d)
        if not dm:
            return []
        if dm.group("fname"):
            out.append((m.group(1), dm.group("fname"), len(dm.group("fstars")), dm.group("fdims").count("[")))
        else:
            out.append((m.group(1), dm.group("name"), dm.group("stars").count("*"), dm.group("dims").count("[")))
    return out


def match_close(t, i):
    """The index of the bracket that closes the one at `t[i]` (len(t) if none)."""
    o = t[i]
    c = {"(": ")", "[": "]", "{": "}"}[o]
    d, j = 0, i
    while j < len(t):
        if t[j] == o:
            d += 1
        elif t[j] == c:
            d -= 1
            if not d:
                return j
        j += 1
    return len(t)


class RecordFields(dict):
    """`record_fields`' result. `is_union`: the body is a union's; `union_members`: the names an anonymous union nested in this body flattened into it."""

    def __init__(self, is_union=False):
        super().__init__()
        self.is_union = is_union
        self.union_members = set()
        self.declared_types = {}             # D7 R2 needs the exact type, including scalar signedness and qualifiers


def record_fields(body, is_union=False):
    """{field: (type, pointer depth, array dims)} of a struct/union body; a nested named record's type is its own field dict, an anonymous one's fields
    are the parent's."""
    fields, i, start = RecordFields(is_union), 0, 0
    while i <= len(body):
        if i < len(body) and body[i] == "{":
            i = match_close(body, i) + 1
            continue
        if i == len(body) or body[i] == ";":
            mt = body[start:i].strip()
            start = i + 1
            b = mt.find("{")
            if b >= 0:
                e = match_close(mt, b)
                inner, rest = record_fields(mt[b + 1:e], bool(RECORD_KIND_UNION.match(mt))), mt[e + 1:]
                if not rest.strip():
                    fields.update(inner)
                    fields.declared_types.update(inner.declared_types)
                    fields.union_members |= set(inner) if inner.is_union else inner.union_members
                for _, nm, npt, nd in declarators("T " + rest) if rest.strip() else []:
                    fields[nm] = (inner, npt, nd)
            elif mt:
                for ty, nm, npt, nd in declarators(mt):
                    fields[nm] = (ty, npt, nd)
                    head = TYPE_HEAD.match(mt)
                    fields.declared_types[nm] = " ".join(re.sub(r"\b(?:register|static|extern|auto)\b", "", mt[:head.start(2)]).split())
        i += 1
    return fields


def type_table(text):
    """(records, aliases, globals) of one file's top level: {record name: fields}, {typedef name: (type, pointers, dims)}, {object: (type, pointers, dims)}."""
    t = scan(matching_text(text))[1]
    records, aliases, objs = {}, {}, {}
    i, start, n = 0, 0, len(t)
    while i < n:
        c = t[i]
        if c == "{":
            if re.search(r"\)\s*$", t[start:i]):        # a function body
                i = match_close(t, i) + 1
                start = i
                continue
            i = match_close(t, i) + 1
            continue
        if c == ";":
            chunk = t[start:i].strip()
            start = i + 1
            rec = re.match(r"(typedef\s+)?(?:(?:const|volatile|static|extern)\s+)*(struct|union)\s*(\w+)?\s*\{", chunk)
            if rec:
                b = rec.end() - 1
                e = match_close(chunk, b)
                fields = record_fields(chunk[b + 1:e], rec.group(2) == "union")
                if rec.group(3):
                    records.setdefault(rec.group(3), fields)
                for _, nm, npt, nd in declarators("T " + chunk[e + 1:]) if chunk[e + 1:].strip() else []:
                    if rec.group(1) and not npt and not nd:
                        records[nm] = fields
                    elif rec.group(1):
                        aliases[nm] = (fields, npt, nd)
                    else:
                        objs[nm] = (fields, npt, nd)
            elif chunk.startswith("typedef"):
                for ty, nm, npt, nd in declarators(chunk[len("typedef"):]):
                    if ty != nm:
                        aliases[nm] = (ty, npt, nd)
            elif not chunk.startswith("enum"):
                for ty, nm, npt, nd in declarators(chunk):
                    objs[nm] = (ty, npt, nd)
        i += 1
    return records, aliases, objs


_INCLUDE_TABLES = {}


def include_tables(include_dir):
    """The merged `type_table` of include/**/*.h (cached per directory)."""
    if include_dir not in _INCLUDE_TABLES:
        merged = ({}, {}, {})
        if include_dir and os.path.isdir(include_dir):
            for dp, _, fns in sorted(os.walk(include_dir)):
                for fn in sorted(fns):
                    if fn.endswith(".h"):
                        for into, frm in zip(merged, type_table(read_text(os.path.join(dp, fn)))):
                            for k, v in frm.items():
                                into.setdefault(k, v)
        _INCLUDE_TABLES[include_dir] = merged
    return _INCLUDE_TABLES[include_dir]


def file_tables(src):
    """The file's own types and objects over those of include/ (the file's win)."""
    if getattr(src, "_tables", None) is None:
        own = type_table(src.raw)
        inc = include_tables(getattr(src, "include_dir", None))
        src._tables = tuple({**b, **a} for a, b in zip(own, inc))
    return src._tables


def expand(shape, aliases):
    """`shape` (type, pointers, dims) with typedef aliases followed; None when a pointer to an array typedef makes it unreadable."""
    ty, npt, nd = shape
    for _ in range(16):
        if not isinstance(ty, str) or ty not in aliases:
            break
        bty, bnp, bnd = aliases[ty]
        if npt and bnd:
            return None
        ty, npt, nd = bty, npt + bnp, nd + bnd
    return ty, npt, nd


RECORD_KIND_UNION = re.compile(r"(?:(?:const|volatile)\s+)*union\b")
CHAIN = re.compile(r"([A-Za-z_]\w*)((?:\s*(?:\.|->)\s*[A-Za-z_]\w*|\s*\[[^\]]*\])*)", re.S)


def chain_shape(atom, scope, tables, members=None):
    """(type, pointers, dims) of `name(.f|->f|[i])*`, else None. `members`, a list, receives (record fields, name) of each member step since the last pointer
    dereference: the records whose storage holds the addressed object."""
    records, aliases, objs = tables
    m = CHAIN.fullmatch(atom)
    if not m:
        return None
    shape = scope.get(m.group(1)) or objs.get(m.group(1))
    if shape is None:
        return None
    shape = expand(shape, aliases)
    for step in re.findall(r"\.\s*\w+|->\s*\w+|\[[^\]]*\]", m.group(2)):
        if shape is None:
            return None
        ty, npt, nd = shape
        if step.startswith("["):
            if nd:
                shape = (ty, npt, nd - 1)
            elif npt:
                shape = (ty, npt - 1, nd)
                if members is not None:
                    members.clear()
            else:
                return None
            if isinstance(ty, Pointee) and shape[1:] == (0, 0):
                shape = expand(tuple(ty), aliases)
            continue
        if isinstance(ty, Pointee):
            return None
        arrow = step.startswith("->")
        if (arrow and (npt, nd) not in ((1, 0), (0, 1))) or (not arrow and (npt or nd)):
            return None
        fields = ty if isinstance(ty, dict) else records.get(ty)
        name = step.lstrip(".->").strip()
        if not fields or name not in fields:
            return None
        if members is not None:
            if arrow and npt:
                members.clear()
            members.append((fields, name))
        shape = expand(fields[name], aliases)
    return shape


class Pointee(tuple):
    """The type of a shape whose outer level is a pointer to `self` (a shape): the adjusted `T a[][N]` parameter, a pointer to `T [N]`. Its shape is
    `(Pointee(inner), 1, 0)`; a subscript takes the pointer and leaves `inner`."""


def fn_scope(fn):
    """{name: (type, pointers, dims)} of the parameters and the locals of `fn` (a `T a[]` parameter is a pointer, `T a[][N]` a pointer to an array)."""
    scope = {}
    head = fn.src.lit[fn.hs:fn.lo].rstrip()
    if head.endswith(")"):
        end = len(head) - 1
        d, j = 0, end
        while j >= 0:
            d += {")": 1, "(": -1}.get(head[j], 0)
            if not d:
                break
            j -= 1
        for p in split_top(head[j + 1:end]):
            for ty, nm, npt, nd in declarators(p):
                if nd > 1:
                    scope[nm] = (Pointee((ty, npt, nd - 1)), 1, 0)
                else:
                    scope[nm] = (ty, npt + 1, nd - 1) if nd else (ty, npt, nd)
    for i in sorted(fn.decl_stmt):
        for ty, nm, npt, nd in declarators(fn.stmts[i][2].strip().rstrip(";")):
            scope[nm] = (ty, npt, nd)
    return scope


def _assign_at(t, j):
    """True when `t[j]` is the `=` of an assignment (plain or compound), not part of `==` / `!=` / `<=` / `>=`."""
    if t[j] != "=" or t[j + 1:j + 2] == "=":
        return False
    prev = t[j - 1] if j else ""
    if prev in "=!":
        return False
    if prev in "<>":
        return t[j - 2:j] in ("<<", ">>")
    return True


def _operand_start(t, j, lo):
    """The start of the operand that ends at `t[j]` (before a `&&` / `||` / `?`): back to a lower-precedence operator at the same depth."""
    d = 0
    while j >= lo:
        c = t[j]
        if c in ")]":
            d += 1
        elif c in "([":
            if not d:
                return j + 1
            d -= 1
        elif not d:
            if c in ";,{}?:" or t[j - 1:j + 1] in ("&&", "||") or _assign_at(t, j):
                return j + 1
            if t[j - 5:j + 1] == "return" and not re.match(r"\w", t[j - 6:j - 5]):
                return j + 1
        j -= 1
    return lo


def _operand_end(t, j, hi):
    """The end (exclusive) of the operand that starts at `t[j]` (after a `&&` / `||`)."""
    d = 0
    while j < hi:
        c = t[j]
        if c in "([":
            d += 1
        elif c in ")]":
            if not d:
                return j
            d -= 1
        elif not d and (c in ";,{}?:" or t[j:j + 2] in ("&&", "||") or _assign_at(t, j)):
            return j
        j += 1
    return hi


def conditions(fn):
    """[(pos, text)] of the expressions of `fn` whose value is tested: `if` / `while` / `for` conditions, a `?:` condition, the operands of `&&` / `||`,
    the operand of a unary `!`."""
    t, lo, hi = fn.src.lit, fn.lo + 1, fn.hi
    out = []
    for m in re.finditer(r"\b(if|while|for)\s*\(", t[lo:hi]):
        p = lo + m.end() - 1
        q = match_close(t[:hi], p)
        cond, at = t[p + 1:q], p + 1
        if m.group(1) == "for":
            parts = split_top(cond, ";")
            if len(parts) != 3:
                continue
            at += len(parts[0]) + 1
            cond = parts[1]
        out.append((at, cond))
    for m in re.finditer(r"\?", t[lo:hi]):
        q = lo + m.start()
        s = _operand_start(t, q - 1, lo)
        out.append((s, t[s:q]))
    for m in re.finditer(r"&&|\|\|", t[lo:hi]):
        a = lo + m.start()
        s = _operand_start(t, a - 1, lo)
        out.append((s, t[s:a]))
        out.append((a + 2, t[a + 2:_operand_end(t, a + 2, hi)]))
    for m in re.finditer(r"!(?!=)\s*(\((?:[^()]|\([^()]*\))*\)|&?\s*[A-Za-z_]\w*(?:\s*(?:\.|->)\s*\w+|\s*\[[^\]]*\])*)", t[lo:hi]):
        out.append((lo + m.start(1), m.group(1)))
    return out


CAST = re.compile(r"\(\s*(?:(?:const|volatile|unsigned|signed|struct|union)\s+)*([A-Za-z_]\w*)\s*(\**)\s*\)")


def narrowing(name, npt, aliases):
    """True when a cast to `name` with `npt` stars is an integer narrower than a PS1 address (the value can become zero)."""
    if npt:
        return False
    shape = expand((name, 0, 0), aliases)
    if shape is None or shape[1] or shape[2]:
        return False
    return isinstance(shape[0], str) and PRIM_SIZE.get(shape[0], 4) < 4


def tested_atom(text, tables):
    """`text` without its outer parentheses, `!` and casts to a known type; a narrowing cast (`narrowing`) is kept, so the atom is no chain."""
    records, aliases, _ = tables
    a = text.strip()
    while True:
        if a.startswith("!") and not a.startswith("!="):
            a = a[1:].strip()
        elif a.startswith("(") and match_close(a, 0) == len(a) - 1:
            a = a[1:-1].strip()
        elif (c := CAST.match(a)) and c.end() < len(a) and (c.group(2) or c.group(1) in PRIM_SIZE or c.group(1) in records or c.group(1) in aliases
                                                             or c.group(1) in ("int", "void", "long", "short", "char")):
            if narrowing(c.group(1), len(c.group(2)), aliases):
                return a
            a = a[c.end():].strip()
        else:
            return a


def rule_d11(fn, out):
    tables = file_tables(fn.src)
    scope = fn_scope(fn)
    seen = set()
    for pos, cond in conditions(fn):
        atom = tested_atom(cond, tables)
        why = None
        if re.fullmatch(r"&\s*" + CHAIN.pattern, atom, re.S):
            why = "is the address of an object"
        else:
            shape = chain_shape(atom, scope, tables)
            if shape and shape[2] > 0:
                why = "is an array object (its value is its address)"
        if not why:
            continue
        ln = fn.src.line(pos + len(cond) - len(cond.lstrip()))
        if (ln, atom) in seen:
            continue
        seen.add((ln, atom))
        out.append((ln, fn.name, "D11", f"the condition tests `{re.sub(r'\\s+', ' ', atom)}`, which {why}: never null, so the test is always true "
                                        "and the asm cannot have it"))


# a call: `f(`, or `(...)(` / `[...](` (through a function pointer: `(*cb)()`, `cb[i]()`; a cast `(T)(x)` also passes, which only skips a finding)
SIDE_EFFECT = re.compile(r"\+\+|--|(?<![=!<>])=(?!=)|<<=|>>=|\b(?!(?:" + "|".join(sorted(KEYWORDS)) + r")\b)[A-Za-z_]\w*\s*\(|[)\]]\s*\(")


def _arm(t, i, hi):
    """(start, end) of the statement at `t[i]` (a `{ ... }` block or a simple statement to its `;`), else None (a compound statement other than a block)."""
    while i < hi and t[i].isspace():
        i += 1
    if i >= hi:
        return None
    if t[i] == "{":
        return i, match_close(t[:hi], i) + 1
    if re.match(r"(?:if|for|while|do|switch|else)\b", t[i:i + 7]):
        return None
    d, j = 0, i
    while j < hi:
        if t[j] in "([{":
            d += 1
        elif t[j] in ")]}":
            d -= 1
        elif t[j] == ";" and not d:
            return i, j + 1
        j += 1
    return None


TOKEN = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|\w+|\S')


def _tokens(code):
    """The tokens of `code` (comments already blanked): a string or character literal is one token with its contents and escapes."""
    code = code.strip()
    if code.startswith("{") and code.endswith("}"):
        code = code[1:-1]
    return TOKEN.findall(code)


def rule_f1(fn, out):
    t, lo, hi = fn.src.lit, fn.lo + 1, fn.hi
    for m in re.finditer(r"\bdo\s*\{", t[lo:hi]):
        brace = lo + m.end() - 1
        end = match_close(t[:hi], brace)
        if not re.match(r"\s*while\s*\(\s*0\s*\)\s*;", t[end + 1:hi]):
            continue
        arm = _arm(t, brace + 1, end)
        if arm and not t[arm[1]:end].strip() and t[arm[0]:arm[1]].strip() != ";":
            out.append((fn.src.line(lo + m.start()), fn.name, "F1",
                        "one statement in `do { S; } while (0)`: the plain form is S alone"))


def rule_d12(fn, out):
    t, code, lo, hi = fn.src.lit, fn.src.code, fn.lo + 1, fn.hi
    for m in re.finditer(r"\bif\s*\(", t[lo:hi]):
        p = lo + m.end() - 1
        q = match_close(t[:hi], p)
        a = _arm(t, q + 1, hi)
        if not a:
            continue
        e = re.match(r"\s*else\b", t[a[1]:hi])
        if not e:
            continue
        b = _arm(t, a[1] + e.end(), hi)
        if not b:
            continue
        ta, tb = _tokens(code[a[0]:a[1]]), _tokens(code[b[0]:b[1]])
        if not ta or ta != tb or SIDE_EFFECT.search(t[p + 1:q]):
            continue
        out.append((fn.src.line(lo + m.start()), fn.name, "D12", "the `if` and the `else` arm are the same statements: the test decides nothing, "
                                                               "the plain form is the arm alone"))


def ruled_form_findings(text, func, classes):
    """The F1/F2 findings shared with formlint."""
    src = Src(text)
    if func not in src.funcs:
        return []
    fn = Fn(src, func, src.comment_lines())
    hits = []
    rule_f1(fn, hits)
    rule_d12(fn, hits)
    ok = fakematch.accepted_rules(classes)
    return [hit for hit in hits if hit[2] not in ok]


# --- D13 (early table pointer) -------------------------------------------------------------------------

GLOBAL_INDEX = r"(?:[A-Za-z_]\w*\s*\[\s*(?:0[xX][0-9A-Fa-f]+|\d+)\s*\]|\*\s*[A-Za-z_]\w*|[A-Za-z_]\w*(?:(?:\.|->)\w+)*)"
TABLE_ENTRY = re.compile(r"^\s*(?:\(\s*[\w\s]+\*\s*\)\s*)?(?:&\s*(?P<t1>[A-Za-z_]\w*)\s*\[\s*(?P<i1>" + GLOBAL_INDEX + r")\s*\]"
                         r"|(?P<t2>[A-Za-z_]\w*)\s*\+\s*(?P<i2>" + GLOBAL_INDEX + r"))\s*$")
MEM_STORE = re.compile(r"^\s*(?P<lhs>[^=;]*?(?:\*|\[|->|\.)[^=;]*?)\s*=(?!=)\s*(?P<rhs>[^;]*);\s*$")


def rule_d13(fn, out):
    names = fn.params | {l.name for l in fn.locals}
    for lc in fn.locals:
        if not lc.is_ptr or lc.is_arr or lc.modifies or lc.addr or len(set(lc.writes)) != 1:
            continue
        i0 = lc.writes[0]
        if i0 == lc.stmt_idx:
            rhs = lc.init
        else:
            m = re.fullmatch(r"\s*" + re.escape(lc.name) + r"\s*=\s*([^;]*);\s*", fn.stmts[i0][2])
            if not m:
                continue
            rhs = m.group(1)
        m = TABLE_ENTRY.match(rhs or "")
        if not m:
            continue
        table, index = m.group("t1") or m.group("t2"), m.group("i1") or m.group("i2")
        words = set(re.findall(r"\b[A-Za-z_]\w*", index)) | {table}
        if words & names or has_call(rhs):
            continue                        # a table indexed by a local or a parameter, or a local table: not a global entry
        uses = sorted(set(j for j in lc.reads if j > i0))
        if len(uses) != 1 or any(j < i0 for j in lc.reads):
            continue                        # a pointer used twice or more is a value, not a one-use hoist
        i1 = uses[0]
        use = fn.stmts[i1][2]
        if len(re.findall(r"(?<![\w.])(?<!->)" + re.escape(lc.name) + r"\b", use)) != 1 or lc.reads.count(i1) != 1:
            continue                        # two accesses in the use statement (`e[0] + e[1]`): a value read twice, not a one-use hoist
        if not re.search(r"(?:(?<![\w)\]])\*\s*" + re.escape(lc.name) + r"\b|(?<![\w.])(?<!->)" + re.escape(lc.name) + r"\s*(?:\[|->))", use):
            continue                        # the use passes the pointer on (a call argument, a copy): no load to hoist
        if block_of(fn, i0) != block_of(fn, i1) or i1 - i0 < 2:
            continue
        mids = [fn.stmts[j][2] for j in range(i0 + 1, i1)]
        ok = True
        for t in mids:
            sm = MEM_STORE.match(t)
            if not sm or has_call(t) or re.search(r"\b(?:if|else|while|for|do|switch|return|goto|case)\b", t) \
                    or re.search(r"(?<![\w.])" + re.escape(lc.name) + r"\b", t) or set(re.findall(r"\b[A-Za-z_]\w*", t)) & words:
                ok = False                  # the whole store, both sides: `a->f48 = Cur++;` moves the index, so the early entry is a real snapshot
                break
        if not ok:
            continue
        out.append((fn.line_of(i0), fn.name, "D13", f"pointer `{lc.name}` takes the table entry `{rhs.strip()[:40]}` before the unrelated store at line "
                                                    f"{fn.line_of(i0 + 1)} and is dereferenced only at line {fn.line_of(i1)}: an early table pointer"))


WORD_CAST = re.compile(r"\*\s*\(\s*(?:u32|s32|uint32|sint32|int|long|unsigned(?:\s+int)?)\s*\*\s*\)\s*")
_IDENT_OR_NUM = re.compile(r"[A-Za-z_]\w*|0[xX][0-9a-fA-F]+[uUlL]*|\d+[uUlL]*")
_MEMBER = re.compile(r"(->|\.)\s*([A-Za-z_]\w*)")
_INT_LIT = re.compile(r"(0[xX][0-9a-fA-F]+|\d+)[uUlL]*(?![\w.])")
_PREFIX_CAST = re.compile(r"\(\s*[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)*\s*\*+\s*\)\s*")


def _group_end(s, i):
    """Index just past the bracket group that opens at s[i] ('(' or '['), or -1 (unbalanced, or a ';' / brace inside)."""
    close = {"(": ")", "[": "]"}
    stack = []
    for j in range(i, len(s)):
        c = s[j]
        if c in "([":
            stack.append(close[c])
        elif c in ")]":
            if not stack or stack.pop() != c:
                return -1
            if not stack:
                return j + 1
        elif c in ";{}":
            return -1
    return -1


def _postfix_end(s, i):
    """(end, last member) of the C postfix expression at s[i]: an identifier, number or bracket group, then any `->m`, `.m`,
    `[..]` or `(..)`. The last member is None when the expression does not end in a member access. end -1: no expression."""
    while i < len(s) and s[i].isspace():
        i += 1
    m = _IDENT_OR_NUM.match(s, i)
    if m:
        j = m.end()
    elif i < len(s) and s[i] == "(":
        j = _group_end(s, i)
        if j < 0:
            return -1, None
    else:
        return -1, None
    last = None
    while True:
        k = j
        while k < len(s) and s[k].isspace():
            k += 1
        mm = _MEMBER.match(s, k)
        if mm:
            j, last = mm.end(), mm.group(2)
            continue
        if k < len(s) and s[k] in "[(":
            e = _group_end(s, k)
            if e < 0:
                return -1, None
            j, last = e, None
            continue
        return j, last


def _unwrap(t):
    """t without whitespace and without parentheses that enclose all of it."""
    t = t.strip()
    while t.startswith("(") and _group_end(t, 0) == len(t):
        t = t[1:-1].strip()
    return t


def _is_member_15c(t):
    """True when t (the operand of `&`) is exactly one postfix expression whose last member is f15C: `a->f15C`, `(a->f15C)`,
    `p[i].f15C`, `((StgRec *)p)->f15C`."""
    t = _unwrap(t)
    end, last = _postfix_end(t, 0)
    return end == len(t) and last == "f15C"


def _byte_offset(t):
    """The constant offset of `(u8 *)BASE + K1 + K2 - K3 ...` (t is the inside of the word cast's parentheses), or None when t is
    not that form: no byte-pointer cast on the first term, a variable term, or anything else after the terms."""
    parts = _byte_offset_parts(t)
    return parts[1] if parts else None


def _byte_offset_parts(t):
    """(BASE text, constant offset) of `(u8 *)BASE + K1 + K2 - K3 ...`, or None when t is not that form."""
    t = t.strip()
    m = re.compile(BYTE_PTR + r"\s*").match(t)
    if not m:
        return None
    i = m.end()
    base_start = i
    while True:                                  # the base: further prefix casts and unary & / *, then a postfix expression
        c = _PREFIX_CAST.match(t, i)
        if c:
            i = c.end()
            continue
        if i < len(t) and t[i] in "&*":
            i += 1
            continue
        break
    i, _ = _postfix_end(t, i)
    if i < 0:
        return None
    base = t[base_start:i]
    off = 0
    while True:
        while i < len(t) and t[i].isspace():
            i += 1
        if i == len(t):
            return base, off
        if t[i] not in "+-" or t.startswith(("->", "++", "--"), i):
            return None                          # `*`, `<<`, `?`, `=`...: not a plain constant sum
        sign = 1 if t[i] == "+" else -1
        i += 1
        while i < len(t) and t[i].isspace():
            i += 1
        lit = _INT_LIT.match(t, i)
        if not lit:
            return None                          # a variable term: the offset is not a constant
        v = lit.group(1)
        off += sign * int(v, 16 if v[:2] in ("0x", "0X") else 8 if len(v) > 1 and v[0] == "0" else 10)
        i = lit.end()


def cast_15c_sites(body):
    """(start, end) of every word dereference `*(u32 *)OPERAND` whose operand is the member address `&X->f15C` (also inside
    parentheses) or the byte offset `(u8 *)X + K` with constants summing to 0x15C. The operand is bounded by the C grammar, so a
    later field reference in the same statement (`*(u32 *)&a->f160 = a->f15C;`) is never attached to it."""
    for m in WORD_CAST.finditer(body):
        p = m.end()
        if p >= len(body):
            continue
        if body[p] == "&":
            end, _ = _postfix_end(body, p + 1)
            if end > 0 and _is_member_15c(body[p + 1:end]):
                yield m.start(), end
        elif body[p] == "(":
            end = _group_end(body, p)
            if end < 0:
                continue
            inner = _unwrap(body[p + 1:end - 1])
            if inner.startswith("&"):
                if _is_member_15c(inner[1:]):
                    yield m.start(), end
            elif _byte_offset(inner) == 0x15C:
                yield m.start(), end


def rule_d14(fn, out):
    body = fn.src.lit[fn.lo:fn.hi]
    seen = set()
    for start, end in cast_15c_sites(body):
        ln = fn.src.line(fn.lo + start)
        if ln in seen:
            continue
        seen.add(ln)
        rest = body[end:end + 40]
        kind = "store" if re.match(r"\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)", rest) else "read"
        text = re.sub(r"\s+", " ", body[start:end])
        out.append((ln, fn.name, "D14", f"`{text}`: a cast word {kind} over the u16 pair f15C/f15E (refused 2026-11-04)"))
    for m in SCALEZ_CALL.finditer(body):
        end = _group_end(body, m.end() - 1)
        if end < 0:
            continue
        args = _top_level_args(body[m.end():end - 1])
        why = None
        if len(args) != 3 or not all(args):
            why = f"{len(args)} argument(s), the macro takes (rec, z, colour)"
        elif SIDE_EFFECT.search(args[0]):
            why = "its record argument has a side effect (evaluated twice by the PC form)"
        if why:
            text = re.sub(r"\s+", " ", body[m.start():end])
            out.append((fn.src.line(fn.lo + m.start()), fn.name, "D14", f"`{text}`: STG_SET_SCALEZ_COLOUR with {why}"))


SCALEZ_CALL = re.compile(r"\bSTG_SET_SCALEZ_COLOUR\s*\(")


def _top_level_args(s):
    """The comma-separated arguments of a call's inner text, split at depth 0 only (stripped)."""
    args, depth, cur = [], 0, []
    for ch in s:
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        if ch == "," and depth == 0:
            args.append("".join(cur).strip())
            cur = []
        else:
            cur.append(ch)
    args.append("".join(cur).strip())
    return args


# --- D15 (scalar read carried across an unrelated store) ------------------------------------------------

def without_casts(text):
    # A parenthesised variable `(step)` is not a cast. Pointer casts are recognisable lexically; scalar casts use the known primitive spellings.
    return re.sub(r"\(\s*(?:(?:const|volatile|unsigned|signed|struct)\s+)*(?:[A-Za-z_]\w*(?:\s*\*)+|"
                  + "|".join(sorted(SCALAR_TYPES)) + r")\s*\)", "", text)


def object_words(text):
    """Bare identifiers, excluding cast types and member names. Keep index/base dependencies as well as the object itself: a store to any of these
    may change a reload. Distinct pointer names are assumed unrelated (lexical lint, no alias analysis); members of one root are conservatively related."""
    text = without_casts(text)
    return set(re.findall(r"(?<![\w.])(?<!->)\b[A-Za-z_]\w*\b", re.sub(r"(?:->|\.)\s*[A-Za-z_]\w*", "", text))) - KEYWORDS


def plain_assignment(text):
    """A single plain assignment, not a declaration/control statement or an expression with further side effects. Unknown macros/calls and
    pointer/table calls are barriers too, even when has_call treats an uppercase helper or a cast as harmless."""
    if parse_decl(text) or re.search(r"\b(?:if|else|while|for|do|switch|return|goto|case|default|break|continue)\b|[{}:]|\+\+|--|,", text):
        return None
    m = re.fullmatch(r"\s*([^=;]+?)\s*=(?!=)\s*([^;]*);\s*", text, re.S)
    if not m or has_call(text):
        return None
    lhs, rhs = m.groups()
    if re.search(r"(?:[-+*/%&|^]|<<|>>)=$", lhs + "=") or any(
            re.search(r"(?<![=!<>])=(?!=)|\)\s*\(|\]\s*\(|\b[A-Za-z_]\w*\s*\(", without_casts(part)) for part in (lhs, rhs)):
        return None
    return lhs.strip(), rhs.strip()


def plain_memory_store(text, names, globals_):
    store = plain_assignment(text)
    if not store:
        return None
    lhs, rhs = store
    if MEM_STORE.match(text) or (lhs in globals_ and lhs not in names):
        return lhs, rhs.strip()
    return None


def plain_local_set(text, scalar_locals):
    """An assignment or single initializer of a scalar local (including a pointer), with the same side-effect barriers as a plain store."""
    decl = parse_decl(text)
    if decl:
        if len(decl) != 1 or not decl[0][5]:
            return None
        text = f"{decl[0][2]} = {decl[0][5]};"
    assignment = plain_assignment(text)
    if assignment and assignment[0] in scalar_locals:
        return assignment
    return None


def rule_d15(fn, out):
    _, aliases, globals_ = file_tables(fn.src)
    names = fn.params | {l.name for l in fn.locals}
    scalar_locals = set()
    ptr_locals = set()
    body = fn.src.lit[fn.lo:fn.hi]
    for local in fn.locals:
        shape = expand((local.type, int(local.is_ptr), int(local.is_arr)), aliases)
        # As in base_changed, &p[i] / &p->f take a pointee's address, not the scalar pointer's own address.
        address_taken = local.addr and any(kind == "addr" and not re.match(r"\w+\s*(?:->|\.|\[)", body[pos:])
                                          for kind, pos in classify_use(body, local.name, True))
        if shape and not shape[2] and (shape[1] or shape[0] in SCALAR_TYPES) \
                and not ({"static", "volatile"} & set(local.quals.split())) and not local.volatile_obj and not address_taken:
            scalar_locals.add(local.name)
            if shape[1]:
                ptr_locals.add(local.name)
    for lc in fn.locals:
        shape = expand((lc.type, int(lc.is_ptr), int(lc.is_arr)), aliases)
        if not shape or shape[1] or shape[2] or shape[0] not in SCALAR_TYPES or "static" in lc.quals.split() \
                or lc.modifies or lc.addr or len(lc.writes) != 1 or len(lc.reads) != 1:
            continue
        i0, i1 = lc.writes[0], lc.reads[0]
        if i1 - i0 < 2 or block_of(fn, i0) != block_of(fn, i1):
            continue
        if i0 == lc.stmt_idx:
            # Multiple initialisers have an order of their own; do not infer one here.
            if len(parse_decl(fn.stmts[i0][2]) or []) != 1:
                continue
            rhs = lc.init
        else:
            m = re.fullmatch(r"\s*" + re.escape(lc.name) + r"\s*=\s*([^;]*);\s*", fn.stmts[i0][2])
            if not m:
                continue
            rhs = m.group(1)
        deps = object_words(rhs)
        # No address-only expressions, calls, assignments or side effects in the read.
        expr = without_casts(rhs).strip()
        if has_call(rhs) or expr.startswith("&") or re.search(r"\bsizeof\b|\+\+|--|(?<![=!<>])=(?!=)|,|\b[A-Za-z_]\w*\s*\(|\)\s*\(|\]\s*\(", expr):
            continue
        if not (re.search(r"->|\.\s*[A-Za-z_]|\[|(?:^|[([!~?:,+/%&|^<>=-])\s*\*", expr) or (deps - names) & globals_.keys()):
            continue
        use = plain_memory_store(fn.stmts[i1][2], names, globals_)
        if not use or use[1] != lc.name:
            continue
        first_store = None
        for j in range(i0 + 1, i1):
            text = fn.stmts[j][2]
            store = plain_memory_store(text, names, globals_)
            assignment = store or plain_local_set(text, scalar_locals)
            if not assignment or object_words(assignment[0]) & deps:
                break
            if not store and assignment[0] in ptr_locals and object_words(assignment[1]) & deps:
                deps = deps | {assignment[0]}
            if store and first_store is None:
                first_store = j
        else:
            if first_store is not None:
                out.append((fn.line_of(i0), fn.name, "D15", f"local `{lc.name}` reads `{rhs.strip()[:60]}` before the unrelated store at line "
                            f"{fn.line_of(first_store)} and is read only as the store value at line {fn.line_of(i1)}: a carry temp across a store"))


# --- D16 hand-written cast store wider than its field ----------------------------------------------------------------------------

WIDE_CAST = re.compile(r"\*\s*\(\s*(?:volatile\s+)?(u16|s16|uint16|sint16|short|u32|s32|uint32|sint32|int|long)\s*\*\s*\)\s*")
STORE_AFTER = re.compile(r"\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)")
CAST_BASE = re.compile(r"\(\s*\(\s*([A-Za-z_]\w*)\s*\*\s*\)\s*[A-Za-z_]\w*\s*\)")
PAD_FIELD = re.compile(r"_?(?:pad|unk|reserved|filler|dummy)", re.I)
RECORD_HEAD = re.compile(r"(typedef\s+)?(struct|union)\s*(\w+)?\s*\{")
FIELD_DECL = re.compile(r"(?:(?:const|volatile)\s+)*(?:(?:unsigned|signed)\s+)?([A-Za-z_]\w*)\s+(.*)", re.S)
FIELD_NAME = re.compile(r"(\**)\s*([A-Za-z_]\w*)\s*((?:\[[^\]]*\])*)\Z")
FN_PTR_FIELD = re.compile(r"\(\s*\*\s*([A-Za-z_]\w*)\s*\)")


def record_bodies(text, coverage=False):
    """Map record tags and typedef names to (kind, body), using the matching view by default.

    With coverage=True, scan the raw text of all preprocessor arms and key tags
    by (kind, tag). Skip records inside functions. None marks a duplicate key,
    file-level packing, a conditional record body, or an unsupported declarator tail.
    """
    t = scan(text if coverage else matching_text(text))[1]
    if coverage:
        # Look at every preprocessor arm. D17 needs a single known definition and
        # distinguishes typedef names from tags.
        packed = re.search(r"(?m)^\s*#\s*pragma\s+pack\b|\b_Pragma\s*\(", t)
        functions_ = iter(functions(t))
        fn = next(functions_, None)
    out, pos = {}, 0
    while True:
        m = RECORD_HEAD.search(t, pos)
        if not m:
            return out
        if coverage:
            while fn and fn[3] < m.start():
                fn = next(functions_, None)
            if fn and fn[2] < m.start() < fn[3]:
                pos = fn[3] + 1
                continue
        b = m.end() - 1
        e = match_close(t, b)
        rec = (m.group(2), t[b + 1:e])
        tail = re.match(r"\s*(\w+)\s*;", t[e + 1:])
        if coverage:
            if (packed or re.search(r"(?m)^\s*#", t[b + 1:e])
                    or not (tail or re.match(r"\s*;", t[e + 1:]))):
                rec = None
        keys = []
        if m.group(3):
            keys.append((m.group(2), m.group(3)) if coverage else m.group(3))
        if m.group(1) and tail:
            keys.append(tail.group(1))
        for key in keys:
            out[key] = None if coverage and key in out else out.get(key, rec)
        pos = e + 1


_INCLUDE_BODIES = {}


def file_bodies(src, coverage=False):
    """The record bodies of the file over those of include/ (the file's win), cached per Src. A name that two headers define differently (st08's and st0c's
    StgSubHit) depends on the file's includes, which the lint does not follow, so it is left out unless the file defines it itself: `src._ambiguous`."""
    attr = "_coverage_bodies" if coverage else "_bodies"
    if getattr(src, attr, None) is None:
        d = getattr(src, "include_dir", None)
        if coverage and d is None:
            d = DEFAULT_INCLUDE
        cache_key = (d, coverage)
        if cache_key not in _INCLUDE_BODIES:
            merged, ambiguous = {}, set()
            if d and os.path.isdir(d):
                for dp, _, fns in sorted(os.walk(d)):
                    for fn in sorted(fns):
                        if fn.endswith(".h"):
                            for k, v in record_bodies(read_text(os.path.join(dp, fn)), coverage).items():
                                if merged.setdefault(k, v) != v:
                                    ambiguous.add(k)
            _INCLUDE_BODIES[cache_key] = ({k: v for k, v in merged.items() if k not in ambiguous}, ambiguous)
        merged, ambiguous = _INCLUDE_BODIES[cache_key]
        own = record_bodies(src.raw, coverage)
        setattr(src, attr, {**merged, **own})
        if not coverage:
            src._ambiguous = ambiguous - set(own)
    return getattr(src, attr)


def _body_chunks(body):
    """The `;`-separated member declarations of a record body, nested braces kept whole."""
    out, i, start = [], 0, 0
    while i < len(body):
        if body[i] == "{":
            i = match_close(body, i) + 1
            continue
        if body[i] == ";":
            out.append(body[start:i].strip())
            start = i + 1
        i += 1
    return [c for c in out if c]


def _align_up(off, align):
    return (off + align - 1) // align * align


def _type_layout(ty, bodies, aliases, depth=0):
    """(size, alignment, flattened fields) of a named type, or None when it cannot be told; the fields are (offset, size, name, plain)."""
    if depth > 8:
        return None
    if ty in PRIM_SIZE:
        return PRIM_SIZE[ty], PRIM_SIZE[ty], None
    if ty in bodies:
        return _record_layout(*bodies[ty], bodies, aliases, depth + 1, name=ty)
    if ty in aliases and isinstance(aliases[ty][0], str) and not aliases[ty][2]:
        if aliases[ty][1]:
            return 4, 4, None
        return _type_layout(aliases[ty][0], bodies, aliases, depth + 1)
    return None


# One C integer constant: decimal, `0x` hex or leading-zero octal, with an optional `u` / `l` / `ll` suffix in either order.
C_INT = re.compile(r"(?:0[xX]([0-9a-fA-F]+)|0([0-7]*)|([1-9][0-9]*))(?:[uU](?:ll|LL|[lL])?|(?:ll|LL|[lL])[uU]?)?")


def c_int(tok):
    """The value of one C integer constant token by C's rules (`010` is 8, `0x1F`, `3u`), or None when the token is not one (`08`, `0x`, a name, an
    expression). Never raises: Python's `int(v, 0)` rejects C octal (`01`) and stopped the whole lint run (review m7-d16macros1 r2 P2)."""
    m = C_INT.fullmatch(tok.strip())
    if not m:
        return None
    if m.group(1) is not None:
        return int(m.group(1), 16)
    if m.group(2) is not None:
        return int(m.group(2) or "0", 8)
    return int(m.group(3))


def int_macros(raw):
    """{name: value} of the `#define NAME <integer>` lines of a source text whose value is a C integer constant."""
    vals = {m.group(1): c_int(m.group(2)) for m in INT_MACRO.finditer(raw)}
    return {k: v for k, v in vals.items() if v is not None}


def _dims_product(dims):
    n = 1
    for d in re.findall(r"\[([^\]]*)\]", dims):
        v = c_int(d)
        if v is None:
            return None
        n *= v
    return n


LayoutField = collections.namedtuple("LayoutField", "off size name plain path type")

# Members whose name looks like padding but which hold data, by record type (user ruling 2026-11-10, question 33): SVECTOR's fourth halfword `pad` (the
# SDK's name; StgRec.f320.pad is read as a y offset in st19). Only a scalar member of that exact record: a `pad[]` array, MATRIX padding and every other
# pad-named member stay padding.
REAL_PAD_MEMBERS = {"SVECTOR": ("pad",)}


def _record_layout(kind, body, bodies, aliases, depth=0, name=None):
    """(size, alignment, fields) of a struct or union body; the walk stops at the first member it cannot size (the fields before it keep their offsets,
    the size is then None). A union is one opaque field. Fields are `LayoutField`s: `plain` False for a pad or opaque member, `path` the member expression
    from this record (`pos.x`; None for an array, which has no single lvalue), `type` the declared type (None for a nested or opaque member). `name` is
    the record's own type name, when known: an `SVECTOR`'s scalar member `pad` is a real field (REAL_PAD_MEMBERS)."""
    rec_name = name
    fields, off, align = [], 0, 1
    sizes = []
    for chunk in _body_chunks(body):
        nested = chunk.find("{")
        if nested >= 0:
            head = RECORD_HEAD.match(chunk)
            if not head:
                return None if kind == "union" else (None, align, fields)
            e = match_close(chunk, nested)
            inner = _record_layout(head.group(2), chunk[nested + 1:e], bodies, aliases, depth + 1)
            tail = chunk[e + 1:].strip()
            m = FIELD_NAME.match(tail) if tail else None
            if inner is None or inner[0] is None or (tail and (not m or m.group(1))):
                return None if kind == "union" else (None, align, fields)
            size, al, flat = inner
            count = _dims_product(m.group(3)) if m else 1
            if count is None:
                return None if kind == "union" else (None, align, fields)
            name = m.group(2) if m else "(anonymous)"
            off2 = _align_up(off, al)
            if kind == "struct" and count == 1 and head.group(2) == "struct":
                fields += [f._replace(off=off2 + f.off, path=f"{name}.{f.path}" if m and f.path else f.path) for f in flat]
            elif kind == "struct":
                fields.append(LayoutField(off2, size * count, name, False, None, None))
            sizes.append(size * count)
            off, align = off2 + size * count, max(align, al)
            continue
        m = FIELD_DECL.fullmatch(chunk)
        if not m or ":" in chunk:
            return None if kind == "union" else (None, align, fields)
        declared = None
        for d in split_top(m.group(2)):
            fp = FN_PTR_FIELD.match(d.strip())
            dm = FIELD_NAME.match(d.strip())
            if fp:
                size, al, flat, count, name, array = 4, 4, None, 1, fp.group(1), False
            elif dm:
                count = _dims_product(dm.group(3))
                name, array = dm.group(2), bool(dm.group(3))
                if dm.group(1):
                    size, al, flat = 4, 4, None
                else:
                    known = _type_layout(m.group(1), bodies, aliases, depth + 1)
                    if known is None or known[0] is None or count is None:
                        return None if kind == "union" else (None, align, fields)
                    size, al, flat = known
                if count is None:
                    return None if kind == "union" else (None, align, fields)
            else:
                return None if kind == "union" else (None, align, fields)
            declared = True
            off2 = _align_up(off, al)
            if kind == "struct":
                if flat and count == 1 and not array:
                    fields += [f._replace(off=off2 + f.off, path=f"{name}.{f.path}" if f.path else None) for f in flat]
                else:
                    ty = None if flat is not None else "*" if dm and dm.group(1) or fp else m.group(1)
                    real = not PAD_FIELD.match(name) or (not array and name in REAL_PAD_MEMBERS.get(rec_name, ()))
                    fields.append(LayoutField(off2, size * count, name, real and flat is None, None if array or flat is not None else name, ty))
            sizes.append(size * count)
            off, align = off2 + size * count, max(align, al)
        if not declared:
            return None if kind == "union" else (None, align, fields)
    if kind == "union":
        return (max(sizes), align, [LayoutField(0, max(sizes), "(union)", False, None, None)]) if sizes else None
    return _align_up(off, align), align, fields


def _in_union(members):
    """Whether the object a member chain addresses lies in a union, by the `chain_shape` steps of that chain: a union's own member, or one an anonymous union
    flattened into its record. A pointer inside a union leads out of it (the walk restarts at the dereference)."""
    return any(fields.is_union or name in fields.union_members for fields, name in members)


def _shape_of_base(base, scope, tables):
    """(record name, True) when the byte-offset base is a pointer to, or the address of, a record the tables know; else None."""
    base = _unwrap(base)
    records, aliases, _ = tables
    addr = base.startswith("&")
    if addr:
        base = _unwrap(base[1:])
    cast = _PREFIX_CAST.match(base)
    if cast:
        m = re.match(r"\(\s*([A-Za-z_]\w*)\s*\*\s*\)", base)
        return m.group(1) if m and not addr else None
    shape = chain_shape(base, scope, tables)
    if shape is None or not isinstance(shape[0], str) or shape[2]:
        return None
    return shape[0] if shape[1] == (0 if addr else 1) else None


def _member_shape(target, scope, tables, members=None):
    """The (type, pointers, dims) of the member expression `target`, the operand of `&`; a parenthesised cast base `((T *)p)->f` is read as T."""
    target = _unwrap(target)
    m = CAST_BASE.match(target)
    if m:
        scope = dict(scope, _cast_base=(m.group(1), 1, 0))
        target = "_cast_base" + target[m.end():]
    return chain_shape(re.sub(r"\s+", "", target), scope, tables, members)


D16Site = collections.namedtuple("D16Site", "line text msg width member offset_form end scope tables")


def rule_d16(fn, out):
    for s in d16_sites(fn):
        out.append((s.line, fn.name, "D16", f"`{s.text}`: {s.msg} (refused 2026-11-08; the named macros are the allowed form)"))
    for ln, text, why in field_macro_misuses(fn):
        out.append((ln, fn.name, "D16", f"`{text}`: {why} (the named macros' limits, include/ps1ops.h)"))


# The named field-store macros (include/ps1ops.h, the STG_ names in include/ovl/stgrec.h): name without the prefix -> (the widths of the fields it names,
# in address order; how many value arguments follow; whether the values must be constants (the 2026-11-10 four-field ruling)).
FIELD_MACROS = {"SET_HALF_PAIR": ((2, 2), 2, False), "SET_BYTE_PAIR": ((1, 1), 2, False),
                "SET_BYTE_QUAD": ((1, 1, 1, 1), 4, True), "SET_HALF_BYTE_BYTE": ((2, 1, 1), 3, True), "SET_BYTE_BYTE_HALF": ((1, 1, 2), 3, True),
                "SET_HALF_PAIR_WORD": ((2, 2), 1, False), "SET_BYTE_PAIR_HALF": ((1, 1), 1, False),
                "SET_HALF_BYTE_BYTE_WORD": ((2, 1, 1), 1, False),
                "GET_BYTE_PAIR_HALF": ((1, 1), 0, False)}   # the read twin of SET_BYTE_PAIR_HALF (ruling 2026-11-10, question 31): no value argument
FIELD_MACRO_CALL = re.compile(r"\b(?:PS1|STG)_(" + "|".join(sorted(FIELD_MACROS, key=len, reverse=True)) + r")\s*\(")


def field_macro_misuses(fn):
    """[(line, call text, why)] of the named field-store macro calls in one MATCHING function that break the macros' limits: the argument count, field
    arguments that are not members of one base (`X->f` / `X.f`, the same X), a field named twice, a base with a side effect (the PC form evaluates it once per
    field), a value that is not a constant where the macro takes constants only, and, where the declarations tell, fields that are not the adjacent, aligned,
    unpadded fields of the macro's widths. A layout the lint cannot read is not checked (as for D16 itself), except in a call that names an array element:
    each element is resolved to its own offset and width, and a call the lint cannot resolve is refused (`_field_macro_elements`). The byte-pair read
    and PS1_SET_BYTE_PAIR also support two globals, whose types and addresses must resolve."""
    body = fn.src.lit[fn.lo:fn.hi]
    if not FIELD_MACRO_CALL.search(body):
        return []
    macros = int_macros(fn.src.raw)
    scope, tables, out = None, None, []
    for m in FIELD_MACRO_CALL.finditer(body):
        end = _group_end(body, m.end() - 1)
        if end < 0:
            continue
        widths, nvalues, constant = FIELD_MACROS[m.group(1)]
        args = _top_level_args(body[m.end():end - 1])
        text = re.sub(r"\s+", " ", body[m.start():end])
        name = text.split("(", 1)[0].strip()
        ln = fn.src.line(fn.lo + m.start())
        if len(args) != len(widths) + nvalues or not all(args):
            out.append((ln, text, f"{name} takes {len(widths)} fields and {nvalues} value(s), not {len(args)} argument(s)"))
            continue
        fields = [re.sub(r"\s+", " ", _unwrap(a)).strip() for a in args[:len(widths)]]
        parts = [LAST_MEMBER.match(f) for f in fields]
        global_store = name == "PS1_SET_BYTE_PAIR"
        if (m.group(1) == "GET_BYTE_PAIR_HALF" or global_store) and not any(parts):
            if scope is None:
                scope, tables = fn_scope(fn), file_tables(fn.src)
            why = _global_byte_pair(fields, scope, tables, store=global_store)
            if why:
                out.append((ln, text, why))
            continue
        if not all(parts):
            out.append((ln, text, "a field argument is not a member of a record"))
            continue
        if len({re.sub(r"\s", "", p.group(1)) for p in parts}) != 1:
            out.append((ln, text, "the fields are not on the same base"))
            continue
        if len({re.sub(r"\s", "", f) for f in fields}) != len(fields):
            out.append((ln, text, "a field is named twice"))
            continue
        if SIDE_EFFECT.search(parts[0].group(1)):
            out.append((ln, text, "the base has a side effect (the PC form evaluates it once per field)"))
            continue
        if constant:
            bad = [a for a in args[len(widths):] if _const_value(a, macros) is None]
            if bad:
                out.append((ln, text, f"`{bad[0]}` is not a constant (the four-field macros take constants only, ruling 2026-11-10)"))
                continue
        if scope is None:
            scope, tables = fn_scope(fn), file_tables(fn.src)
            file_bodies(fn.src)
            tables = ({k: v for k, v in tables[0].items() if k not in fn.src._ambiguous}, tables[1], tables[2])
        if any(p.group(4) for p in parts):
            why = _field_macro_elements(parts, widths, scope, tables, fn)
            if why:
                out.append((ln, text, why))
            continue
        site = D16Site(ln, text, "", sum(widths), fields[0], None, 0, scope, tables)
        target = _d16_target(site, fn)
        if target["covered"] is None or target["off"] is None:
            continue
        why = _field_macro_layout(target, widths, [p.group(3) for p in parts])
        if why:
            out.append((ln, text, why))
    return out


GLOBAL_BYTE = re.compile(r"([A-Za-z_]\w*)\s*(\[\s*0\s*\])?\Z")
SYMBOL_LINE = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;", re.M)
_SYMBOLS = None


def global_address(name):
    """The address of a global: from a `D_XXXXXXXX` name, else from config/symbols.us.*.txt (`name = 0x...;`); None when unknown."""
    global _SYMBOLS
    m = re.fullmatch(r"D_([0-9A-Fa-f]{8})", name)
    if m:
        return int(m.group(1), 16)
    if _SYMBOLS is None:
        _SYMBOLS = {}
        cfg = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "config")
        for path in sorted(glob.glob(os.path.join(cfg, "symbols.us.*.txt"))):
            with open(path, encoding="utf-8") as f:
                for sm in SYMBOL_LINE.finditer(f.read()):
                    _SYMBOLS.setdefault(sm.group(1), int(sm.group(2), 16))
    return _SYMBOLS.get(name)


def _global_byte_pair(fields, scope, tables, *, store=False):
    """Check a global byte pair. Q31 permits reading two byte objects. Ruling 2026-11-20 #17 permits storing into two u8 objects,
    spelled as scalars or as `X[0]` with the absolute-address array declaration. Both addresses must resolve and form an aligned pair."""
    units = []
    for f in fields:
        g = GLOBAL_BYTE.match(f)
        if not g:
            return f"`{f}` is neither a member of a record nor a global byte object (`X` or `X[0]`)"
        name = g.group(1)
        if name in scope:
            return f"`{name}` is a local or a parameter, not a global byte object"
        shape = chain_shape(re.sub(r"\s+", "", f), scope, tables)
        if shape is None:
            return f"the lint cannot read the type of `{f}` (a global pair is resolved, never assumed)"
        if shape[1:] != (0, 0) or PRIM_SIZE.get(shape[0]) != 1:
            return f"`{f}` is not a byte object"
        if store and tables[2].get(name) != ("u8", 0, int(g.group(2) is not None)):
            return f"`{f}` is not a global object declared u8"
        addr = global_address(name)
        if addr is None:
            return f"the address of `{name}` is unknown (no D_ name, no symbol file entry)"
        units.append((f, addr))
    if units[0][0] == units[1][0] or units[0][1] == units[1][1]:
        return "a field is named twice"
    if store and units[1][1] < units[0][1]:
        return "the global byte objects are in reverse address order"
    if units[0][1] % 2:
        operation = "store" if store else "load"
        return f"`{units[0][0]}` is at {units[0][1]:#x}, not aligned to the 2-byte {operation}"
    if units[1][1] != units[0][1] + 1:
        return f"`{units[1][0]}` is at {units[1][1]:#x}, not right after `{units[0][0]}` (at {units[0][1] + 1:#x}): not adjacent"
    return None


# A pad member by name anywhere in it (`gpad`, `spare_pad`), not only as a prefix (PAD_FIELD): in a call that names an array element, a false positive
# can only refuse a call, never pass one.
PAD_NAME_ANYWHERE = re.compile(r"pad|unk|reserved|filler|dummy", re.I)


def _field_macro_elements(parts, widths, scope, tables, fn):
    """Why a field-macro call that names an array element is outside the limits, or None. Each argument, element or scalar field, is resolved on its own to
    (offset, width): an element by its constant indices, each within its own bound, from the array's declared dimensions. Then the checks of the scalar
    fields: no pad member, the macro's widths, adjacent in address order with no gap, the first aligned to the store. Array elements are allowed in a MATRIX
    only (an element of any other array is D16 class B, docs/hard/hard-m7-d16study1.md); a store into padding is refused (ruling 2026-11-10). Unlike a scalar
    call, a call the lint cannot resolve (unknown record, variable index, unknown bounds) is refused, never passed (review m7-d16macros1 r1 P1)."""
    bodies = file_bodies(fn.src)
    parent = parts[0].group(1)
    cast = BARE_CAST_BASE.match(_unwrap(parent))
    shape = None if cast else _member_shape(parent, scope, tables)
    rec = cast.group(1) if cast else shape[0] if shape and isinstance(shape[0], str) and not shape[2] else None
    layout = _record_layout(*bodies[rec], bodies, tables[1], name=rec) if rec in bodies else None
    if layout is None:
        return "an array element on a base whose record layout the lint cannot read (array elements are resolved, never assumed)"
    units = []
    for p in parts:
        name, idx = p.group(3), p.group(4)
        indices = [v.strip() for v in re.findall(r"\[([^\]]*)\]", idx or "")]
        label = name + "".join(f"[{v}]" for v in indices)
        hits = [f for f in layout[2] if f.name == name]
        if len(hits) != 1:
            return f"`{label}` is not one member of {rec} the lint can place"
        hit = hits[0]
        if not hit.plain or PAD_NAME_ANYWHERE.search(name):
            return f"`{label}` is padding or an opaque member of {rec} (a store into padding is refused, ruling 2026-11-10)"
        if not indices:
            if hit.path is None:
                return f"`{name}` names a whole array, not one field"
            units.append((label, hit.off, hit.size))
            continue
        if rec != "MATRIX":
            return f"`{label}` is an element of a {rec} array (D16 class B: only MATRIX elements may be named, docs/hard/hard-m7-d16study1.md)"
        elem = PRIM_SIZE.get(hit.type) if hit.path is None else None
        dm = re.search(r"\b" + re.escape(name) + r"\s*((?:\[[^\]]*\])+)", bodies[rec][1])
        dims = [c_int(x) for x in re.findall(r"\[([^\]]*)\]", dm.group(1))] if dm else []
        if not elem or not dims or None in dims or len(dims) != len(indices):
            return f"`{label}`: the lint cannot read {name}'s element type or bounds"
        values = [c_int(v) for v in indices]
        for v, x in zip(indices, values):
            if x is None and v[:1].isdigit():
                return f"`{label}`: `{v}` is not a C integer constant, so the element's offset is unknown"
            if x is None:
                return f"`{label}`: a variable index, so the element's offset is unknown"
        flat = 0
        for x, d in zip(values, dims):
            if x >= d:
                return f"`{label}` is out of bounds ({name} is {name}" + "".join(f"[{d}]" for d in dims) + ")"
            flat = flat * d + x
        units.append((label, hit.off + elem * flat, elem))
    width = sum(widths)
    if units[0][1] % width:
        return f"`{units[0][0]}` is at {units[0][1]:#x}, not aligned to the {width}-byte store"
    if [u[2] for u in units] != list(widths):
        return "the fields' widths are not the macro's: " + ", ".join(f"`{u[0]}` {u[2]}" for u in units)
    for a, b in zip(units, units[1:]):
        if b[1] != a[1] + a[2]:
            return f"`{b[0]}` is at {b[1]:#x}, not right after `{a[0]}` (at {a[1] + a[2]:#x}): not adjacent in address order"
    return None


def _field_macro_layout(target, widths, names):
    """Why a macro's fields (their names, in argument order) are not the adjacent, aligned, unpadded fields of `widths` at the target, or None."""
    covered, off, width = target["covered"], target["off"], sum(widths)
    if off % width:
        return f"the first field is at {off:#x}, not aligned to the {width}-byte store"
    if [f.name for f in covered] != names:
        return f"the {width} bytes at {off:#x} hold {', '.join(f.name for f in covered) or 'no field'}, not {', '.join(names)} in that order"
    if [f.size for f in covered] != list(widths) or not all(f.plain for f in covered):
        return "the fields' widths are not the macro's (or one is a pad)"
    return None


def d16_sites(fn, reads=False):
    """The stores D16 flags in one function, in text order: one walk for the rule and the classifier (`--classify`), so the two cannot disagree on the census.
    With `reads`, the same walk yields the cast reads instead (a wide cast not followed by an assignment, over the same narrower fields): D16 itself does
    not flag them, but they are the excluded `cast-read` class of a FAKEMATCH marker (`ub_sites`, tools/fakematch.py)."""
    body = fn.src.lit[fn.lo:fn.hi]
    if not WIDE_CAST.search(body):
        if TEMP_CAST.search(body):
            yield from _d16_temp_sites(fn, body, reads)
        return
    d14 = {s for s, _ in cast_15c_sites(body)}
    scope, tables, seen = None, None, set()
    for m in WIDE_CAST.finditer(body):
        p = m.end()
        if p >= len(body) or m.start() in d14:
            continue
        width = PRIM_SIZE[m.group(1)]
        member, offset_form = None, None
        if body[p] == "&":
            end, _ = _postfix_end(body, p + 1)
            if end > 0:
                member = body[p + 1:end]
        elif body[p] == "(":
            end = _group_end(body, p)
            if end > 0:
                inner = _unwrap(body[p + 1:end - 1])
                if inner.startswith("&"):
                    member = inner[1:]
                else:
                    offset_form = _byte_offset_parts(inner)
        else:
            if reads:                            # m7-retrolint3 (bytepair2 item 4): `*(u16 *)Game_stage`, a bare global array read
                site = _bare_global_read(fn, body, m, p, width)
                if site and (site.line, site.text) not in seen:
                    seen.add((site.line, site.text))
                    yield site
            continue
        if end <= 0 or (member is None and offset_form is None) or bool(STORE_AFTER.match(body, end)) == reads:
            continue
        if reads and re.match(r"\s*(?:\+\+|--)", body[end:]):
            continue                             # an increment is a store
        if scope is None:
            scope, tables = fn_scope(fn), file_tables(fn.src)
            file_bodies(fn.src)
            tables = ({k: v for k, v in tables[0].items() if k not in fn.src._ambiguous}, tables[1], tables[2])
        ln = fn.src.line(fn.lo + m.start())
        text = re.sub(r"\s+", " ", body[m.start():end])
        verb = "read" if reads else "store"
        if member is not None:
            msg = _wide_member_store(member, width, scope, tables, verb)
        else:
            msg = _wide_offset_store(offset_form, width, scope, tables, file_bodies(fn.src), verb)
        if msg and (ln, text) not in seen:
            seen.add((ln, text))
            yield D16Site(ln, text, msg, width, member, offset_form, end, scope, tables)
    yield from _d16_temp_sites(fn, body, reads)


def _bare_global_read(fn, body, m, p, width):
    """The cast read `*(T *)NAME` of a file-level or include/ array object NAME whose elements are narrower than T (`*(u16 *)Game_stage` over
    `s8 Game_stage[]`: one halfword over the stage byte and the next object's area byte; bytepair2 item 4). A local of that name, a pointer
    object, or a name followed by `[`, `.`, `->` or `(` is no bare array read and is left alone."""
    nm = re.match(r"([A-Za-z_]\w*)\b(?!\s*(?:\[|\.|->|\())", body[p:])
    if not nm or STORE_AFTER.match(body, p + nm.end()) or re.match(r"\s*(?:\+\+|--)", body[p + nm.end():]):
        return None
    name = nm.group(1)
    if name in fn.params or _decl_visible(fn, body, name, m.start()) is not None:
        return None                              # a parameter, or a local declared in a block that holds this read (C block scope)
    tables = file_tables(fn.src)
    shape = tables[2].get(name)
    if not shape:
        return None
    shape = expand(shape, tables[1])
    if shape is None or shape[1] or not shape[2] or not isinstance(shape[0], str):
        return None                              # a pointer object, or no array: not one object's elements
    size = PRIM_SIZE.get(shape[0])
    if size is None or size >= width:
        return None
    end = p + nm.end()
    return D16Site(fn.src.line(fn.lo + m.start()), re.sub(r"\s+", " ", body[m.start():end]),
                   f"a {width}-byte read through a cast over the {size}-byte elements of the array `{name}` ({shape[0]}[])",
                   width, name, None, end, None, tables)


def _brace_blocks(body):
    """[(open, close)] of the brace pairs of `body` (the literal-blanked function text), innermost first for any position."""
    out, st = [], []
    for i, c in enumerate(body):
        if c == "{":
            st.append(i)
        elif c == "}" and st:
            out.append((st.pop(), i))
    return sorted(out, key=lambda b: b[1] - b[0])


def _block_of(blocks, pos, n):
    return next(((o, c) for o, c in blocks if o < pos < c), (-1, n))


def _decl_visible(fn, body, name, pos):
    """The body offset of the declaration of the local `name` that C's block scope makes visible at `pos`, or None (a parameter or a
    global). Review m7-retrolint3 P2: the D16 walks followed a spelling, not a declaration."""
    blocks, best = _brace_blocks(body), None
    for lc in fn.locals:
        if lc.name != name:
            continue
        d = fn.stmts[lc.stmt_idx][0] - fn.lo
        o, c = _block_of(blocks, d, len(body))
        if d < pos and o < pos < c and (best is None or d > best):
            best = d
    return best


def _stmt_end(body, j, blocks):
    """The offset just past the statement that starts at or after `j` (a block, an if with its else chain, a loop, or up to its `;`)."""
    m = re.compile(r"\s*").match(body, j)
    j = m.end()
    if body.startswith("{", j):
        return next((c + 1 for o, c in blocks if o == j), len(body))
    k = re.match(r"(if|while|for|switch)\b\s*\(", body[j:])
    if k:
        d, i = 0, j + k.end() - 1
        while i < len(body):
            d += {"(": 1, ")": -1}.get(body[i], 0)
            if not d:
                break
            i += 1
        e = _stmt_end(body, i + 1, blocks)
        if k.group(1) == "if":
            el = re.match(r"\s*else\b", body[e:])
            if el:
                e = _stmt_end(body, e + el.end(), blocks)
        return e
    d, i = 0, j
    while i < len(body):
        c = body[i]
        d += {"(": 1, ")": -1}.get(c, 0)
        if c == ";" and d <= 0:
            return i + 1
        if c == "}" and d <= 0:
            return i
        i += 1
    return len(body)


_IF = re.compile(r"(?<![\w.>])if\s*\(")


def _exclusive(body, blocks, p, u):
    """True when `p` lies in the then part of some if (however deeply nested, with or without braces) whose else part holds `u`: the two
    never run on one path (review m7-retrolint3 P2, generalised in m7-retrolint3fix2 P2 to every enclosing then part, not only the
    statement or brace block right around `p`)."""
    for m in _IF.finditer(body, 0, p):
        d, i = 0, m.end() - 1
        while i < len(body):
            d += {"(": 1, ")": -1}.get(body[i], 0)
            if not d:
                break
            i += 1
        then_end = _stmt_end(body, i + 1, blocks)
        if not i < p < then_end:
            continue
        el = re.match(r"\s*else\b", body[then_end:])
        if el and then_end + el.end() <= u < _stmt_end(body, then_end + el.end(), blocks):
            return True
    return False


# m7-retrolint3 (retry33a Q1): the same wide cast kept in a pointer local and stored through it. `s32 *w = (s32 *)obj;` then `w[6] = 0x1000;`
# is `*(s32 *)((u8 *)obj + 24) = 0x1000;`, and `u32 *w = (u32 *)&a->lo;` then `*w = 0;` is `*(u32 *)&a->lo = 0;`. The cast sits in a
# declaration's initialiser (or a plain assignment to the local); each later store `*w`, `w[K]` or `*(w + K)` with a constant K is one site,
# checked against the record like the direct form.
# Which binding reaches an access (m7-retrolint3fix2, review P2: one stated rule, no dataflow): an access is a site when (1) the declaration C's
# block scope makes visible at the access is the one the cast stored to, (2) the access is not in an else part exclusive with the cast (any
# enclosing if), and (3) no assignment to that same binding (`w = ...`, `w += ...`, `w++`) lies textually between the cast and the access,
# unless that assignment is itself exclusive with the access. When an assignment between them may or may not run (one branch of an if, a
# loop), the access is NOT flagged: the walk treats any reaching reassignment as ending what it knows. Assignments to another binding of
# the same name (an inner local) never end the walk. Loops, switch cases and gotos are not path-analysed beyond that.
_WIDE_T = r"(u16|s16|uint16|sint16|short|u32|s32|uint32|sint32|int|long)"
TEMP_CAST = re.compile(r"(?:\b" + _WIDE_T + r"\s*\*\s*(?:const\s+)?|(?<![\w.>*\]]))\s*([A-Za-z_]\w*)\s*=(?!=)\s*\(\s*(?:volatile\s+)?(?:const\s+)?"
                       + _WIDE_T + r"\s*\*\s*\)\s*")


def _d16_temp_sites(fn, body, reads):
    scope = tables = None
    for m in TEMP_CAST.finditer(body):
        if m.group(1) and PRIM_SIZE[m.group(1)] != PRIM_SIZE[m.group(3)]:
            continue                             # a declaration of another width: not this pointer
        name, width, p = m.group(2), PRIM_SIZE[m.group(3)], m.end()
        semi = body.find(";", p)
        if semi < 0:
            continue
        expr = _unwrap(body[p:semi].strip())
        member = base = None
        if expr.startswith("&"):
            member = expr[1:]
        else:
            parts = _byte_offset_parts(expr)
            if parts is not None:
                base, off0 = parts
            elif re.fullmatch(r"[A-Za-z_]\w*(?:(?:->|\.)\w+)*", expr):
                base, off0 = expr, 0             # the record pointer itself
            else:
                continue
        stop = re.compile(r"(?<![\w*.>&])" + re.escape(name) + r"\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)|(?<![\w.>])" + re.escape(name) + r"\s*(?:\+\+|--)"
                          r"|(?:\+\+|--)\s*" + re.escape(name) + r"\b")
        blocks = _brace_blocks(body)
        # the declaration the cast stores to: its own (`u32 *w = (u32 *)...`), or the one visible at the assignment (m7-retrolint3fix)
        target = _decl_visible(fn, body, name, m.end())
        # the reassignments of that same binding after the cast (m7-retrolint3fix2: an inner local's assignment no longer ends the walk)
        kills = [o.start() for o in stop.finditer(body, semi) if _decl_visible(fn, body, name, o.start()) == target]
        use = re.compile(r"(?<![\w&.>])(?:\*\s*" + re.escape(name) + r"\b(?!\s*\[)|" + re.escape(name) + r"\s*\[\s*" + _INT_LIT.pattern
                         + r"\s*\]|\*\s*\(\s*" + re.escape(name) + r"\s*\+\s*" + _INT_LIT.pattern + r"\s*\))")
        for u in use.finditer(body, semi):
            if re.search(r"&\s*$", body[max(0, u.start() - 3):u.start()]):
                continue                         # `&w[6]`: an address, no access
            if _decl_visible(fn, body, name, u.start()) != target or _exclusive(body, blocks, m.start(), u.start()):
                continue                         # another `w` in scope there, or an exclusive branch (review m7-retrolint3 P2)
            if any(o < u.start() and not _exclusive(body, blocks, o, u.start()) for o in kills):
                continue                         # this binding was assigned again on a path to here: no longer known (the rule above)
            k = u.group(1) or u.group(2)
            k = int(k, 16 if k[:2] in ("0x", "0X") else 8 if len(k) > 1 and k[0] == "0" else 10) if k else 0
            end = u.end()
            if bool(STORE_AFTER.match(body, end)) == reads:
                continue
            if reads and re.match(r"\s*(?:\+\+|--)", body[end:]):
                continue
            if member is not None and k:
                continue                         # past a member's address: not one known field
            if scope is None:
                scope, tables = fn_scope(fn), file_tables(fn.src)
                file_bodies(fn.src)
                tables = ({kk: v for kk, v in tables[0].items() if kk not in fn.src._ambiguous}, tables[1], tables[2])
            verb = "read" if reads else "store"
            if member is not None:
                msg, offset_form = _wide_member_store(member, width, scope, tables, verb), None
            else:
                offset_form = (base, off0 + k * width)
                msg = _wide_offset_store(offset_form, width, scope, tables, file_bodies(fn.src), verb)
            if msg:
                text = re.sub(r"\s+", " ", f"{body[u.start():end]} (through `{body[m.start():semi].strip()}`)")
                yield D16Site(fn.src.line(fn.lo + u.start()), text, msg + f" (through the pointer `{name}`)", width, member, offset_form, end, scope, tables)


def _wide_member_store(member, width, scope, tables, verb="store"):
    t = _unwrap(member)
    if "->" not in t and "." not in t:
        return None                              # a whole object or local, not a field
    names = re.findall(r"(?:->|\.)\s*([A-Za-z_]\w*)", t)
    if not names or PAD_FIELD.match(names[-1]):
        return None
    members = []
    shape = _member_shape(t, scope, tables, members)
    if shape is None or shape[2] or not isinstance(shape[0], str) or _in_union(members):
        return None                              # unknown, a whole array (a single field), or a union member (it may be the union's own word view)
    size = 4 if shape[1] else PRIM_SIZE.get(shape[0])
    if size is None or size >= width:
        return None
    return f"a {width}-byte {verb} through a cast over the {size}-byte field `{names[-1]}`"


def _wide_offset_store(parts, width, scope, tables, bodies, verb="store"):
    base, off = parts
    name = _shape_of_base(base, scope, tables)
    if name is None or name not in bodies:
        return None
    layout = _record_layout(*bodies[name], bodies, tables[1], name=name)
    if layout is None:
        return None
    covered = [f for f in layout[2] if f[0] < off + width and off < f[0] + f[1]]
    if len(covered) < 2 or not all(f[3] for f in covered) or off + width > max(f[0] + f[1] for f in layout[2]):
        return None
    return f"a {width}-byte {verb} through a cast at +{off:#x} covers the typed fields " + ", ".join(f"`{f[2]}`" for f in covered) + f" of {name}"


def ub_sites(fn):
    """[(line, class, text, message)] of the UB-class forms in one function that a FAKEMATCH marker can never stand over (tools/fakematch.py
    EXCLUDED): D14's cast word reads and stores at StgRec +0x15C, D16's cast stores over narrower fields, and the cast reads over narrower
    fields (`cast-read`) that the same D16 walk finds with `reads`. One detector: the same parser as the rules, never a second one."""
    body = fn.src.lit[fn.lo:fn.hi]
    out = []
    for start, end in cast_15c_sites(body):
        kind = "store" if STORE_AFTER.match(body, end) else "read"
        out.append((fn.src.line(fn.lo + start), "D14", re.sub(r"\s+", " ", body[start:end]),
                    f"a cast word {kind} over the u16 pair f15C/f15E"))
    for site in d16_sites(fn):
        out.append((site.line, "D16", site.text, site.msg))
    for site in d16_sites(fn, reads=True):
        out.append((site.line, "cast-read", site.text, site.msg))
    return sorted(set(out))


def source_ub_sites(text, names=None, include_dir=None):
    """{function: ub_sites(fn)} of the functions of a C file's text (only `names` when given) that hold a UB-class form."""
    src = Src(text)
    src.include_dir = include_dir
    cbl = src.comment_lines()
    out = {}
    for name in src.funcs:
        if names is not None and name not in names:
            continue
        sites = ub_sites(Fn(src, name, cbl))
        if sites:
            out[name] = sites
    return out


# ps1-split (user 2026-11-19, R1/R2): the hand casts a split body may not hold: an access through a pointer cast (`*(T *)&x`,
# `*(T *)((u8 *)x + K)`, `*(T *)(p + K)`; T not a character type or void: byte access is defined C) and a scalar pointer cast of
# an address (`(u32 *)&x`, a width view of a field). A struct view passed on (`(SVECTOR *)&rec->pos`) is the view rulings' business. The ruling moves these into a named macro of the record's header
# (the cast lives only in the macro's PS1 branch). Member-only sub-record locals are judged by the view rulings [M12]/[M32]. P-Q2 requires a typed member when
# passing the matrix output at a byte offset.
_CHARLIKE = r"(?!(?:const\s+|volatile\s+)*(?:(?:unsigned|signed)\s+)?(?:u8|s8|char|void)\s*\*\s*\))"
_PTR_CAST = (r"\(\s*" + _CHARLIKE + r"(?:const\s+|volatile\s+)*(?:(?:unsigned|signed)\s+)?(?:struct\s+)?[A-Za-z_]\w*"
             r"(?:\s+(?:const|volatile))?\s*\*+\s*\)")
_SCALAR_CAST = (r"\(\s*(?:const\s+|volatile\s+)*(?:(?:unsigned|signed)\s+)?(?:u16|s16|u32|s32|u64|s64|int|short|long|unsigned|signed|"
                r"float|double)(?:\s+(?:int|long))?(?:\s+(?:const|volatile))?\s*\*+\s*\)")
# P-Q2: check newly promoted or changed split bodies for a view reconstructed from a byte offset.
_BYTE_TYPE = r"(?:[us]8|(?:(?:unsigned|signed)\s+)?char)"
_BYTE_CAST = r"\(\s*(?:const\s+|volatile\s+)*" + _BYTE_TYPE + r"\s*\*\s*\)"
BYTE_OFFSET_VIEW = re.compile(
    _PTR_CAST + r"\s*\(\s*(?:" + _BYTE_CAST
    + r"\s*[A-Za-z_]\w*(?:\s*(?:->|\.)\s*[A-Za-z_]\w*)*\s*[+-]"
    + r"|(?:0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]*\s*\+\s*" + _BYTE_CAST + r")"
)


def byte_offset_views(fn):
    """Explicit byte casts, and offsets from byte-pointer locals or parameters of this function."""
    yield from BYTE_OFFSET_VIEW.finditer(fn.src.lit, fn.lo, fn.hi)
    names = {lc.name for lc in fn.locals if lc.is_ptr and re.fullmatch(_BYTE_TYPE, lc.type)}
    signature = fn.src.lit[fn.hs:fn.lo]
    names.update(re.findall(r"\b" + _BYTE_TYPE + r"\s*(?:const\s+|volatile\s+)*\*\s*"
                            r"(?:const\s+|volatile\s+)*([A-Za-z_]\w*)", signature))
    if names:
        rx = re.compile(_PTR_CAST + r"\s*\(\s*(?:" + "|".join(map(re.escape, sorted(names))) + r")\s*[+-]")
        yield from rx.finditer(fn.src.lit, fn.lo, fn.hi)


def byte_offset_hits(fn):
    """C7 / P-Q2 casts; member-only sub-record views retain their M12/M32 checks."""
    for match in byte_offset_views(fn):
        end = _unary_operand_end(fn.src.lit, match.start()) or match.end()
        expr = fn.src.lit[match.start():end]
        if not member_only_view(fn, match.start(), expr):
            yield (fn.src.line(match.start()), " ".join(fakematch.pp_tokens(expr)),
                   "pointer cast over a byte offset (C7 / P-Q2); use the typed member")

SPLIT_CASTS = [
    # the operand may be an address (`&x`), an expression (`(p + K)`) or a named pointer local (`u8 *p = &rec->f74; *(u32 *)p`, r2 review 2)
    (re.compile(r"(?<![\w)\]])\*\s*" + _PTR_CAST + r"\s*(?:[&(]|[A-Za-z_]\w*)"),
     "an access through a pointer cast (`*(T *)&x`, `*(T *)(p + K)`, `*(T *)p`)"),
    (re.compile(r"(?:^|[=(,?:])\s*" + _SCALAR_CAST + r"\s*&", re.M), "a scalar pointer cast of an address (`(u32 *)&x`, a width view)"),
]


def member_only_view(fn, offset, expr):
    """[M12]/[M32] govern a local view used exclusively for member access."""
    for local in fn.locals:
        start, end = fn.stmts[local.stmt_idx][:2]
        if local.is_ptr and local.init == expr and start <= offset < end:
            uses = classify_use(fn.src.lit[end:fn.hi], local.name, is_ptr=True)
            return bool(uses) and all(fn.src.lit[end + pos + len(local.name):fn.hi].lstrip().startswith("->")
                                      for _, pos in uses)
    return False


def _macro_args(text, pos):
    """The top-level arguments (stripped text) of the call whose `(` is at text[pos]."""
    depth, args, cur = 0, [], pos + 1
    for i in range(pos, len(text)):
        c = text[i]
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
            if depth == 0:
                args.append(text[cur:i])
                break
        elif c == "," and depth == 1:
            args.append(text[cur:i])
            cur = i + 1
    return [re.sub(r"\s+", "", a) for a in args]


_PART = r"(?:\.\s*\w+|\[\s*(?:0[xX][0-9A-Fa-f]+|\d+)\s*\])"


def _norm_parts(text):
    """An lvalue's constant subscripts as C values (`w[03]`, `w[0x3]` and `w[3]` are one element): the one normalizer of member
    tracking and macro arguments (c_int, C's octal; a token that is no C integer, `08`, stays as written; fix2 review 4)."""
    def one(d):
        v = c_int(d.group(1))
        return "[%d]" % v if v is not None else "[" + d.group(1) + "]"
    return re.sub(r"\[\s*(0[xX][0-9A-Fa-f]+|\d+)\s*\]", one, re.sub(r"\s+", "", text))


_RMW = r"(?:\+\+|--|<<=|>>=|[-+*/%&|^]=)"


def _unary_amp(before):
    """Whether an `&` whose preceding text is `before` is the unary address-of operator (m7-checkhard1, fix3 review 2): True after
    an operator, an opening bracket, a comma, a statement boundary, `return` or a pointer-type cast `(T *)`; False after an operand
    (a name, a number, `]`, a postfix `++`/`--`): a binary AND, a read; None after any other `)`: a cast to a non-pointer type or a
    parenthesised operand, which the scan cannot tell apart."""
    b = before.rstrip()
    if not b or re.search(r"(?:[-+*/%<>=!~^|&?:,;{(\[]|\breturn)$", b) and not b.endswith(("++", "--")):
        return True
    if b.endswith(")"):
        return True if re.search(r"\*\s*\)$", b) else None
    return False


def _split_stmt_end(body, pos):
    """The end of the statement (or `for` clause) holding body[pos]: the next `;`, else the body's end."""
    end = body.find(";", pos)
    return len(body) if end < 0 else end


_CTRL_KW = ("if", "for", "while", "switch", "do", "else")


def _match_close(text, i):
    """The position just past the bracket that closes the one at text[i] (the text's end when unclosed)."""
    return _macro_call_end(text, i)


class _Flow:
    """What a ps1-split body's text proves about the order of execution (m7-checkhard1, fix3 review 3: refuse, don't model). A set
    at `s` is proven to run before a use at `r` only when s < r and:
    - every conditional region holding s also holds r: the body of an `if` / `else`, a loop or a `switch` (braced or not), the
      second and third clauses of a `for` header, a `do` tail, and a `do { } while (0)` whose body holds a `break` or `continue`
      (a plain `do { } while (0)` and a bare `{ }` block are not conditional);
    - no jump lands between s and r past the set: every label between them is a `case` / `default` whose switch the set
      provably precedes, or a `goto` target whose every `goto` the set provably precedes;
    - the full expression holding s has no `&&`, `||` or `?` before s (a short-circuit or `?:` operand may not run).
    proven_any adds one shape (m7-mainpromo6, carried from m7-mainpromo5 r1): an if/else whose every arm provably sets, by these same
    rules within the arm or by a nested if/else of its own (an `else if` chain ending in `else`), and which holds no `goto`, sets for a
    use after the whole if/else when its `if` keyword is proven to run before the use. Anything else (an arm that returns, a loop that
    always runs) is not proven: the read counts as unset."""

    def __init__(self, body):
        self.body = body
        self.regions = []
        self.labels = []                            # (position, goto label name, or None for `case` / `default`)
        # a label starts a statement: after `;`, a brace, another label's `:` (`first: read:`), a condition's `)` or `else` / `do`
        # (m7-checkhard3, checkhard1 r1 review 1); a `?:` operand taken for one is harmless (a name no `goto` uses is never a target)
        for m in re.finditer(r"(?:^|(?<=[;{}:)])|(?<=\belse)|(?<=\bdo))\s*(?:(case\b[^;:]*|default\s*)|(?!(?:case|default)\b)"
                             r"([A-Za-z_]\w*)\s*):(?!:)", body):
            self.labels.append((m.start(), m.group(2)))
        self.gotos = [(m.start(), m.group(1)) for m in re.finditer(r"\bgoto\s+([A-Za-z_]\w*)", body)]
        # a jump the scan cannot place (a `goto` to a label it does not find, a computed `goto *p`): nothing is proven
        known = {n for _, n in self.labels if n}
        self.unplaced = any(n not in known for _, n in self.gotos) or bool(re.search(r"\bgoto\s*\*", body))
        self.switches = []                          # (position of `switch`, body start, body end)
        self.ifelses = []                           # (position of `if`, then start, then end, else start, else end)
        i = 0
        while i < len(body):
            m = re.compile(r"\b(if|for|while|switch|do|else)\b").search(body, i)
            if not m:
                break
            kw, j = m.group(1), m.end()
            if kw in ("if", "for", "while", "switch"):
                k = re.compile(r"\s*\(").match(body, j)
                if not k:
                    i = j
                    continue
                hdr_open = k.end() - 1
                hdr_end = _match_close(body, hdr_open)
                if kw == "while" and re.compile(r"\s*;").match(body, hdr_end) and self._do_tail(m.start()):
                    self.regions.append((hdr_open, hdr_end))          # a do tail: skipped by a break in the body
                    i = hdr_end
                    continue
                if kw == "for":
                    semi = body.find(";", hdr_open)
                    if 0 <= semi < hdr_end:
                        self.regions.append((semi, hdr_end))          # the condition and step clauses
                st = hdr_end
            else:
                st = j
            end = self._stmt_end(st)
            if kw == "switch":
                self.switches.append((m.start(), st, end))
            if kw == "if":
                el = re.compile(r"\s*else\b").match(body, end)
                if el:
                    self.ifelses.append((m.start(), st, end, el.end(), self._stmt_end(el.end())))
            if kw == "do":
                tail = re.compile(r"\s*while\s*\(\s*0\s*\)\s*;").match(body, end)
                inner = body[st:end]
                if tail and not re.search(r"\b(?:break|continue)\b", inner):
                    i = j
                    continue                                          # a plain do { } while (0): runs once
            self.regions.append((st, end))
            i = j

    def _do_tail(self, pos):
        """Whether the `while` at pos closes a `do` statement."""
        before = self.body[:pos].rstrip()
        if not before.endswith("}") and not before.endswith(";"):
            return False
        for m in re.finditer(r"\bdo\b", self.body[:pos]):
            if self._stmt_end(m.end()) <= pos and re.compile(r"\s*$").match(self.body[self._stmt_end(m.end()):pos]):
                return True
        return False

    def _stmt_end(self, i):
        """The end of the statement that starts at body[i] (after blanks)."""
        b = self.body
        k = re.compile(r"\s*").match(b, i).end()
        if k >= len(b):
            return len(b)
        if b[k] == "{":
            return _match_close(b, k)
        m = re.compile(r"(if|for|while|switch)\b\s*\(").match(b, k)
        if m:
            e = self._stmt_end(_match_close(b, m.end() - 1))
            if m.group(1) == "if":
                el = re.compile(r"\s*else\b").match(b, e)
                if el:
                    e = self._stmt_end(el.end())
            return e
        m = re.compile(r"do\b").match(b, k)
        if m:
            e = self._stmt_end(m.end())
            t = re.compile(r"\s*while\s*\(").match(b, e)
            if t:
                e = _match_close(b, t.end() - 1)
                semi = re.compile(r"\s*;").match(b, e)
                return semi.end() if semi else e
            return e
        m = re.compile(r"(?:case\b[^;:]*|default\s*|[A-Za-z_]\w*\s*):(?!:)").match(b, k)
        if m:
            return self._stmt_end(m.end())
        depth = 0
        for p in range(k, len(b)):
            c = b[p]
            if c in "([{":
                depth += 1
            elif c in ")]}":
                if depth == 0:
                    return p
                depth -= 1
            elif c == ";" and depth == 0:
                return p + 1
        return len(b)

    def proven(self, s, r, seen=frozenset()):
        if s >= r or self.unplaced:
            return False
        if any(a <= s < b and not a <= r < b for a, b in self.regions):
            return False
        for p, name in self.labels:
            if not s < p < r:
                continue
            if name is None:
                # a `case` / `default`: entered from its switch's header, harmless when the set runs before that header
                sw = [w for w in self.switches if w[1] <= p < w[2]]
                if not sw or not self.proven(s, max(sw)[0], seen):
                    return False
            elif name in seen or not all(self.proven(s, g, seen | {name}) for g, n in self.gotos if n == name):
                return False                        # a goto that may run without the set lands between it and the use
        start = max(self.body.rfind(c, 0, s) for c in ";{}")
        # A control header is a separate full expression, including for an unbraced arm.
        # Its &&/||/? cannot make the arm's assignment conditional within that arm.
        start = max([start] + [a - 1 for a, b in self.regions if a <= s < b])
        return not re.search(r"&&|\|\||\?", self.body[start + 1:s])

    def proven_any(self, sets, r):
        """Whether one of `sets` [(where the set is, where it takes effect)] provably runs before a use at r: a set proven on its own,
        or an if/else that provably runs before r and ends before it, whose every arm provably sets (_arm_sets)."""
        return (any(eff < r and self.proven(at, r) for at, eff in sets)
                or any(e2 <= r and self.proven(p, r) and self._arm_sets(sets, s1, e1) and self._arm_sets(sets, s2, e2)
                       for p, s1, e1, s2, e2 in self.ifelses))

    def _arm_sets(self, sets, lo, hi):
        """Whether the arm body[lo:hi] provably sets before its end: a set in it proven to run before the arm's last character, or an
        if/else nested in it that does so with every arm setting. An arm holding a `goto` is never credited (a jump out of it may
        skip the set and land before the use)."""
        if re.search(r"\bgoto\b", self.body[lo:hi]):
            return False
        return (any(lo <= at and eff <= hi and self._settles(at, lo, hi) for at, eff in sets)
                or any(lo <= p and e2 <= hi and self._settles(p, lo, hi) and self._arm_sets(sets, s1, e1) and self._arm_sets(sets, s2, e2)
                       for p, s1, e1, s2, e2 in self.ifelses))

    def _settles(self, s, lo, hi):
        """Whether position s in the arm body[lo:hi] provably runs whenever the arm runs to its end: proven before the arm's last
        character, and in no conditional region nested in the arm (an unbraced arm ends where its nested statement ends:
        `else if (c) { w = 2; }` ends at the inner `}`, so the last character alone would sit inside the inner arm)."""
        if any(lo <= a and (a, b) != (lo, hi) and a <= s < b for a, b in self.regions):
            return False
        return self.proven(s, hi - 1)


_UNEVALUATED = re.compile(r"\b(?:sizeof|_Alignof|__alignof__|__alignof|typeof|__typeof__|__typeof)\b")


_PREFIX_OP = re.compile(r"\s*(?:\+\+|--|[*&+\-!~])")
_OPERAND_ATOM = re.compile(r"\s*(?:[A-Za-z_]\w*|\d[\w.]*|L?\"(?:\\.|[^\"\\])*\"|L?'(?:\\.|[^'\\])*')")
_POSTFIX_MEMBER = re.compile(r"\s*(?:\.|->)\s*[A-Za-z_]\w*")
_POSTFIX_STEP = re.compile(r"\s*(?:\+\+|--)")


def _unary_operand_end(body, k):
    """The end of the unary expression an unparenthesized `sizeof` takes at body[k] (C99 6.5.3: prefix operators, nested
    `sizeof`/`_Alignof`, then a primary expression with its postfix operators `[...]`, `(...)`, `.m`, `->m`, `++`, `--`), or None
    when the text there is not one the scan can bound (m7-lintharden1, checkhard3 r1 review 2: `sizeof lo + X(v)` ends at `lo`)."""
    i = k
    while True:
        m = _UNEVALUATED.match(body, i + len(body[i:]) - len(body[i:].lstrip()))
        if m:
            i = m.end()
            continue
        m = _PREFIX_OP.match(body, i)
        if m:
            i = m.end()
            continue
        break
    j = i + len(body[i:]) - len(body[i:].lstrip())
    if j < len(body) and body[j] == "(":
        i = _match_close(body, j)
    else:
        m = _OPERAND_ATOM.match(body, i)
        if not m or _UNEVALUATED.fullmatch(m.group(0).strip()):
            return None
        i = m.end()
    while True:
        j = i + len(body[i:]) - len(body[i:].lstrip())
        if j < len(body) and body[j] in "[(":
            i = _match_close(body, j)
            continue
        m = _POSTFIX_MEMBER.match(body, i) or _POSTFIX_STEP.match(body, i)
        if m:
            i = m.end()
            continue
        return i


def _unevaluated_spans(body, uncertain=None):
    """[(start, end)] of the operands of `sizeof`, `_Alignof` and `typeof` in `body`: they are never evaluated, so a store, an address
    taken or an initializer macro there sets nothing (m7-checkhard3, checkhard1 r1 review 2) and a use there reads nothing. A
    parenthesized operand ends at its `)`; an operand without parentheses is the unary expression after the keyword (m7-lintharden1,
    checkhard3 r1 review 2: never the rest of the statement, whose reads are evaluated). Where the scan cannot bound that operand, the
    span to the statement's end goes to the list `uncertain` instead (when given): it withholds credit for sets, but reads there are
    still checked."""
    out = []
    for m in _UNEVALUATED.finditer(body):
        k = re.compile(r"\s*").match(body, m.end()).end()
        if k < len(body) and body[k] == "(" and m.group(0) != "sizeof":
            out.append((m.start(), _match_close(body, k)))
            continue
        end = _unary_operand_end(body, k)       # `sizeof (a)[i]` takes the postfix operators too
        if end is not None:
            out.append((m.start(), end))
        elif uncertain is not None:
            uncertain.append((m.start(), _split_stmt_end(body, k)))
    return out


def _in_spans(pos, spans):
    return any(a <= pos < b for a, b in spans)


_CoverageLayout = collections.namedtuple("_CoverageLayout", "size align members complete")


def _coverage_array(layout, dims):
    """Wrap a layout in constant-size arrays, retaining counts without expanding the elements."""
    for dim in reversed(re.findall(r"\[([^\]]*)\]", dims)):
        count = c_int(dim)
        if count is None or count <= 0:
            return None
        layout = _CoverageLayout(layout.size * count, layout.align, (count, layout), layout.complete)
    return layout


def _coverage_type(ty, quals, bodies, active=frozenset()):
    """Layout of fixed-width scalars and plain records. Unknown types or unsupported declarations have no layout."""
    kind = next((q for q in quals.split() if q in ("struct", "union", "enum")), None)
    if kind is None and ty in PRIM_SIZE and ty != "long":
        size = PRIM_SIZE[ty]
        return _CoverageLayout(size, size, None, True)
    key = (kind, ty) if kind else ty
    rec = bodies.get(key)
    if not rec or rec[0] != "struct" or key in active:
        return None
    return _coverage_record(rec[1], bodies, active | {key})


def _coverage_record(body, bodies, active):
    """Keep direct members so a part read can be proved even when its enclosing record has padding."""
    members, offset, align = {}, 0, 1
    if not body.rstrip().endswith(";"):
        return None
    for chunk in _body_chunks(body):
        inline = RECORD_HEAD.match(chunk)
        if inline:
            end = match_close(chunk, inline.end() - 1)
            if inline.group(2) != "struct":
                return None
            layout = _coverage_record(chunk[inline.end():end], bodies, active)
            decls = chunk[end + 1:]
        else:
            head = TYPE_HEAD.fullmatch(chunk)
            if not head or not head.group(2) or not head.group(2)[0].isspace():
                return None
            layout = _coverage_type(head.group(1), chunk[:head.start(1)], bodies, active)
            decls = head.group(2)
        if layout is None:
            return None
        for decl in split_top(decls):
            member = FIELD_NAME.fullmatch(decl.strip())
            if not member or member.group(1) or member.group(2) in members:
                return None                      # bitfield, pointer, attribute or unsupported declarator
            field = _coverage_array(layout, member.group(3))
            if field is None:
                return None
            members[member.group(2)] = field
            offset = _align_up(offset, field.align) + field.size
            align = max(align, field.align)
    size = _align_up(offset, align)
    complete = size == sum(field.size for field in members.values()) and all(field.complete for field in members.values())
    return _CoverageLayout(size, align, members, complete) if members else None


def _covered_parts(layout, part, proven):
    """Prove all children of the read part, using the existing flow test for each store."""
    def covered(node, path):
        if proven(path):
            return True
        if node.members is None:
            return False
        if isinstance(node.members, dict):
            return all(covered(child, path + "." + name) for name, child in node.members.items())
        count, element = node.members
        return all(covered(element, f"{path}[{i}]") for i in range(count))

    for step in re.findall(_PART, part):
        members = layout.members
        if step.startswith(".") and isinstance(members, dict):
            layout = members.get(step[1:])
        elif step.startswith("[") and isinstance(members, tuple) and step[1:-1].isdecimal():
            index = int(step[1:-1])
            layout = members[1] if index < members[0] else None
        else:
            return False
        if layout is None:
            return False
    return layout.complete and layout.members is not None and covered(layout, part)


def _decl_scope(body, start):
    """(start, end) in `body` of the scope of a local declared by the statement at `start`: from the declaration to the brace that
    closes its enclosing block (C scope; the end of `body` when no block closes). A same-spelled name before the declaration
    (a member of a typedef above it) or after its block is not the local (m7-promo1hits1fix1)."""
    depth = 0
    for k in range(start, len(body)):
        c = body[k]
        if c == "{":
            depth += 1
        elif c == "}":
            if depth == 0:
                return start, k
            depth -= 1
    return start, len(body)


def _unset_uses(body, lc, init_sets, decl=None, local_layout=None, owns=None):
    """[(pos, text, why)] of the uses of local `lc` in a FAKEMATCH(ps1-split) body that the split rule refuses (fix3: refuse,
    don't extend). Each textual use of the local, in order, is one of:
    - a set: a plain `=` store of the whole local or of a whole member / constant-index element (it takes effect at the end of
      its statement, so `p.vy = p.vy + 1` reads first), the declaration's initializer (or a `static` local), an initializer split
      macro's first argument or a field store macro's field arguments (`init_sets`: (pos, effect, lvalue): the argument at `pos` is
      the destination, never a read, and the set takes effect at `effect`, the end of the macro call, so a value argument of the same
      call that reads the destination still reads it unset; m7-ps1split2fix r1, review finding 4), or an address taken (`&p`, `&p.vx`, an array name passed bare: the
      callee may store through it);
    - a read: any other use; a compound assignment or an increment (`+=`, `|=`, `++`, ...) is a read (then a set);
    - unclassified: a member or element through a variable index (`w[i]`), anything else the scan cannot name: a finding.
    A read with no earlier covering set is a finding unless all its children are provably set in a padding-free layout.
    Pointer locals are tracked whole only.
    `decl` is the declaration statement's (start, end) in `body`: its first use of the name is the declarator.
    `owns(pos)` says whether the use of the name at `pos` reaches this declaration (C block scope: `_decl_visible`); reads and
    sets alike count only where it does, so an outer local's split-macro initializer never sets a shadowing inner local of the
    same spelling, nor an inner one's set the outer local (m7-promo1hits1fix2, review finding 1). Without `owns`, a `decl`
    bounds both to the declaration's scope (`_decl_scope`)."""
    name = re.escape(lc.name)
    parts_ok = lc.is_arr or not lc.is_ptr
    whole_sets = []                                 # (where the set is, where it takes effect) of each whole-local set
    part_sets = {}                                  # part -> [(where, effect)]
    out = []
    if lc.init or "static" in (lc.quals or "").split():
        return []
    flow = _Flow(body)
    uncertain = []
    unevaluated = _unevaluated_spans(body, uncertain)
    init_sets = [x for x in init_sets if not _in_spans(x[0], unevaluated + uncertain)]
    scope = _decl_scope(body, decl[0]) if decl is not None else None

    def mine(pos):
        """Whether the name at `pos` is this local (its declaration's scope, and no shadowing declaration in between)."""
        if owns is not None:
            return owns(pos)
        return scope is None or scope[0] <= pos < scope[1]
    for at, eff, lv in init_sets:
        if not mine(at):
            continue                                # another declaration's destination (an outer or inner local of this spelling)
        if lv == lc.name:
            whole_sets.append((at, eff))
        elif lv.startswith(lc.name) and re.fullmatch(_PART + "+", lv[len(lc.name):]):
            part_sets.setdefault(lv[len(lc.name):], []).append((at, eff))
    skip = {pos for pos, _, _ in init_sets}         # the macro's destination argument is its set, not a read

    def covers(k, part):
        """Whether a set of part `k` sets `part`: the same part or one below it, by whole components (`.v` never covers `.vy`;
        m7-checkhard1, fix3 review 1)."""
        return part == k or (part.startswith(k) and part[len(k)] in ".[")

    def proven(part, pos):
        """A set that takes effect before pos and provably runs before it (_Flow; fix3 review 3)."""
        sets = list(whole_sets)
        if part is not None:
            sets += [x for k, xs in part_sets.items() if covers(k, part) for x in xs]
        return flow.proven_any(sets, pos)

    def is_set(part, pos):
        if proven(part, pos):
            return True
        prefix = part or ""
        if not local_layout or not any(key != part and covers(prefix, key) for key in part_sets):
            return False
        layout = local_layout()
        return layout is not None and _covered_parts(layout, prefix, lambda path: proven(path, pos))

    uses, declared = [], False
    for m in re.finditer(r"(?<![\w.>])" + name + r"\b", body):
        before, after = body[:m.start()].rstrip(), body[m.end():]
        if decl is not None:
            if not declared and decl[0] <= m.start() < decl[1]:
                declared = True
                continue                            # the declarator (`s32 w[4];`, `StgFx *e;`)
            if not mine(m.start()):
                continue                            # another name of the same spelling (a member in an earlier typedef, a
                                                    # sibling block's or a shadowing inner local; m7-promo1hits1fix1, fix2)
        else:
            last = re.search(r"([A-Za-z_]\w*)$", before)
            if last and last.group(1) not in ("return", "sizeof", "case", "else", "do"):
                continue                            # the declaration (`s32 w[4];`, `StgPos p`)
        if re.search(r"\bsizeof\s*\(?\s*$", before) or _in_spans(m.start(), unevaluated):
            continue                                # an unevaluated operand reads and sets nothing
        uses.append(m)
    for m in uses:
        before, after = body[:m.start()].rstrip(), body[m.end():]
        chain = re.match(r"(?:\s*" + _PART + r")*", after).group(0) if parts_ok else ""
        rest = after[len(chain):]
        if parts_ok and re.match(r"\s*\[", rest):
            out.append((m.start(), lc.name + re.sub(r"\s+", "", chain + rest[:rest.find("]") + 1]),
                        "uses a member or element through a variable index, which the split rule cannot classify"))
            continue
        part = _norm_parts(chain) or None
        text = lc.name + (part or "")
        if m.start() in skip:
            continue
        amp = before.endswith("&") and not before.endswith("&&")
        addr = amp and _unary_amp(before[:-1])
        if amp and addr is None:
            out.append((m.start(), text, "follows an `&` after a parenthesis (a cast or a binary AND), which the split rule cannot classify"))
            continue
        unbounded = _in_spans(m.start(), uncertain)    # maybe unevaluated (an operand the scan cannot bound): no set credited
        if addr or (lc.is_arr and not part and not amp and not re.match(r"\s*(?:=(?!=)|" + _RMW + ")", rest)):
            if not unbounded:
                (part_sets.setdefault(part, []) if part else whole_sets).append((m.start(), m.start()))
            continue
        rmw = re.match(r"\s*" + _RMW, rest) or before.endswith(("++", "--"))
        store = not rmw and re.match(r"\s*=(?!=)", rest)
        if store and unbounded:
            continue
        if store:
            end = _split_stmt_end(body, m.end())
            (part_sets.setdefault(part, []) if part else whole_sets).append((m.start(), end))
            continue
        if not is_set(part, m.start()):
            out.append((m.start(), text, "a read-modify-write reads it before any set" if rmw else "reads it before any set"))
    return out


# The field store macros of the pair rulings (FIELD_MACROS' SET_ names, PS1_ and STG_ prefixed; user 2026-11-08, 11-10): each stores
# every one of its field arguments on both arms (PS1: one wide store; PC: a plain store of each named field) and reads only its
# value arguments. In a ps1-split body their field arguments are sets, never reads (m7-ps1split2). The read twin GET_BYTE_PAIR_HALF
# is not one.
def _field_setter_count(name):
    """How many leading field arguments the named store macro sets, or 0 (not a field store macro)."""
    for prefix in ("PS1_", "STG_"):
        if name.startswith(prefix) and name[len(prefix):].startswith("SET_") and name[len(prefix):] in FIELD_MACROS:
            return len(FIELD_MACROS[name[len(prefix):]][0])
    return 0


# A split macro whose first argument is a whole object and which sets only the named parts of it (m7-ps1split2fix r1):
# PS1_SET_MATRIX_PAD_WORD(mat, w) sets mat.m[2][2] (and the padding after it, which no C names); PS1_SET_MATRIX_ROT_WORDS(mat,
# w0, .., w4) sets the nine rotation halfwords m[0][0]..m[2][2] (and the padding), never t (m7-promo4 r1).
PART_SETTERS = {"PS1_SET_MATRIX_PAD_WORD": (".m[2][2]",),
                "PS1_SET_MATRIX_ROT_WORDS": tuple(f".m[{r}][{c}]" for r in range(3) for c in range(3))}


def _macro_call_end(text, pos):
    """The position just past the `)` that closes the call whose `(` is at text[pos] (the text's end when unclosed)."""
    depth = 0
    for i in range(pos, len(text)):
        if text[i] in "([{":
            depth += 1
        elif text[i] in ")]}":
            depth -= 1
            if depth == 0:
                return i + 1
    return len(text)


def _macro_arg_starts(text, pos):
    """The start position (first non-space character) of each top-level argument of the call whose `(` is at text[pos]."""
    depth, starts, cur = 0, [], pos + 1
    for i in range(pos, len(text)):
        c = text[i]
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
            if depth == 0:
                starts.append(cur)
                break
        elif c == "," and depth == 1:
            starts.append(cur)
            cur = i + 1
    return [st + re.match(r"\s*", text[st:]).end() for st in starts]


# The named macros whose casts the pair rulings put in the headers (D16's list: user 2026-11-07, 2026-11-08, 2026-11-10): the field store
# macros and their read twin, PS1_ and STG_ prefixed, and STG_SET_SCALEZ_COLOUR. The header macro scan of a ps1-split body does not
# count them as hand casts (D14/D16 hold their calls to the macros' limits).
RULED_CAST_MACROS = frozenset({p + n for p in ("PS1_", "STG_") for n in FIELD_MACROS} | {"STG_SET_SCALEZ_COLOUR"})


@functools.lru_cache(maxsize=64)
@functools.lru_cache(maxsize=64)
def _macro_timeline(raw, include_dir, mode):
    """{name: [(line, origin, replacement)]} of every `#define` and `#undef` the PS1 or the PC preprocessor (fakematch's command,
    `mode`) takes in the C file `raw`, in order (m7-lintharden1, checkhard3 r1 review 1 and 4: the preprocessor evaluates the
    conditionals, so each view holds only the definitions its branches take). `line` is the line of the C file from which the
    directive is in force (a header's directives: the line of its `#include`); `origin` is the header's path (`include/split.h`)
    for a header under `include_dir`, `<stdin>` for the file's own and "" for any other (system, built-in); `replacement` is the
    replacement text, None for an `#undef`. None when the file does not preprocess."""
    r = subprocess.run([*fakematch._cpp_cmd(include_dir, mode), "-dD", "-E", "-"], input=raw, capture_output=True, text=True)
    if r.returncode != 0:
        return None
    root = os.path.abspath(include_dir)
    out, cur, line, at = {}, "<stdin>", 1, 0
    for row in r.stdout.split("\n"):
        mk = re.match(r'# (\d+) "((?:[^"\\]|\\.)*)"', row)
        if mk:
            line, cur = int(mk.group(1)), mk.group(2)
            continue
        if cur == "<stdin>":
            at = line
        m = re.match(r"#define (\w+)(?:\([^)]*\))? ?(.*)$", row)
        u = None if m else re.match(r"#undef (\w+)", row)
        if m or u:
            here = os.path.abspath(cur)
            origin = ("<stdin>" if cur == "<stdin>" else
                      os.path.relpath(here, os.path.dirname(root)) if here.startswith(root + os.sep) else "")
            out.setdefault((m or u).group(1), []).append((at, origin, m.group(2) if m else None))
        line += 1
    return out


def _active(timeline, name, line):
    """(origin, replacement) of the definition of `name` in force at `line` of the C file, or None (never defined, or #undef'd)."""
    last = None
    for at, origin, repl in timeline.get(name, ()):
        if at >= line:
            break
        last = (origin, repl) if repl is not None else None
    return last


def split_hits(fn, macros, with_ub=True, inits=frozenset()):
    """[(line, text, message)] of the forms a FAKEMATCH(ps1-split) body may not hold outside a named split macro (fakematch.split_macros):
    the UB-class sites of ub_sites, the hand casts of SPLIT_CASTS, a local (or a member / constant-index element of a local record or
    array) read but never set, and a body that calls no split macro at all. Only an initializer macro (`inits`, fakematch.split_initializers:
    its PC branch assigns its first argument) sets the exact lvalue it names; a read macro's arguments are reads (r2 review 3).
    Uses are taken in text order (_unset_uses): a set must come before the read; a read-modify-write is a read; a use the scan
    cannot classify is a finding (fix3: refuse, don't extend)."""
    body = fn.src.lit[fn.lo:fn.hi]
    out = [(line, site, f"holds the UB-class form {cls} ({msg}) outside a split macro")
           for line, cls, site, msg in (ub_sites(fn) if with_ub else ())]
    out.extend(byte_offset_hits(fn))
    for rx, what in SPLIT_CASTS:
        for m in rx.finditer(body):
            out.append((fn.src.line(fn.lo + m.start()), re.sub(r"\s+", " ", m.group(0)),
                        f"holds a hand cast, {what}: the cast belongs in a split macro's PS1 branch"))
    # A macro the body uses is read as the preprocessor sees it at that use, in each view (m7-lintharden1, checkhard3 r1 review 1
    # and 4; it was the file's textual directives before the function start, m7-checkhard1/3): the definition in force at the use's
    # line, the conditionals evaluated by the PS1 and the PC preprocessor, a `#define` / `#undef` inside the body included. The
    # names in its replacement list are followed in the same way at the same line (a rescan happens at the call), across the file
    # and its headers. A registered split name is a split macro at a use only when the definition in force there is its registered
    # header's in both views (a view with no directive of the name at all, a text without its header, keeps the name rule); a
    # file's own definition or `#undef` of it, or another header's, refuses the exemption (and it is no split call). Another
    # macro whose expansion holds a hand cast of SPLIT_CASTS is a finding, unless it is a ruled named macro (RULED_CAST_MACROS).
    include_dir = getattr(fn.src, "include_dir", None) or DEFAULT_INCLUDE
    idents = [(m.start(), m.group(0), fn.src.line(fn.lo + m.start())) for m in re.finditer(r"(?<![\w.])[A-Za-z_]\w*", body)]
    not_split, cast_seen = set(), set()
    for mode in ("ps1", "pc"):
        tl = _macro_timeline(fn.src.raw, include_dir, mode)
        if tl is None:
            out.append((fn.src.line(fn.lo), fn.name, f"the file does not preprocess for the macro scan ({mode})"))
            not_split |= {pos for pos, name, _ in idents if name in macros}
            continue

        def registered(name, line):
            if name not in tl:
                return True     # no directive of the name in this view (a snippet without its header): the name rule stands
            d = _active(tl, name, line)
            home = macros.get(name) if isinstance(macros, dict) else None
            return d is not None and d[0] not in ("", "<stdin>") and (home is None or d[0] == home)

        def cast_of(name, line, trail):
            """(origin of the macro whose replacement holds the cast, its name, what) or None."""
            if name in trail or name in RULED_CAST_MACROS or (name in macros and registered(name, line)):
                return None
            d = _active(tl, name, line)
            if d is None or not d[0]:
                return None
            for rx, what in SPLIT_CASTS:
                if rx.search(d[1]):
                    return d[0], name, what
            for ident in dict.fromkeys(re.findall(r"[A-Za-z_]\w*", d[1])):
                hit = cast_of(ident, line, trail | {name})
                if hit:
                    return hit
            return None

        for pos, name, line in idents:
            if name in macros and not registered(name, line) and pos not in not_split:
                not_split.add(pos)
                out.append((line, name, f"the file redefines the registered split macro {name} (or #undefs it) before this use: the "
                            "definition active here is not the registered one, so it is no split macro"))
            # A stage forwarding macro can be valid for D16 yet unregistered
            # for ps1-split. Diagnose the invocation even beside a valid call.
            if name not in macros and (pos, name) not in cast_seen and body[pos + len(name):].lstrip().startswith("("):
                active = _active(tl, name, line)
                target = re.fullmatch(r"\s*(\w+)\s*\([^()]*\)\s*", active[1]) if active else None
                if target and (target[1] in macros or target[1] in RULED_CAST_MACROS):
                    cast_seen.add((pos, name))
                    out.append((line, name, f"uses unregistered alias {name} for {target[1]}"))
            hit = cast_of(name, line, frozenset())
            if not hit or (pos, name) in cast_seen:
                continue
            cast_seen.add((pos, name))
            origin, inner, what = hit
            side = "" if mode == "ps1" else " (PC side)"
            top = _active(tl, name, line)[0]
            via = "" if inner == name else f" (through `{inner}`" + ("" if origin == "<stdin>" else f", {origin}") + ")"
            if top == "<stdin>":
                out.append((line, name, f"uses the file's own macro `{name}`, whose replacement list holds a hand cast{via}, {what}{side}: "
                            "the cast belongs in a split macro's PS1 branch"))
            else:
                out.append((line, name, f"uses the header macro `{name}` ({top}), whose replacement list holds a hand cast{via}, {what}{side}: "
                            "the cast belongs in a registered split macro's PS1 branch"))
    calls = [m for m in re.finditer(r"(?<![\w.])([A-Z][A-Z0-9_]*)\s*\(", body) if m.group(1) in macros and m.start() not in not_split]
    init_sets = []                                  # (pos of a destination argument, end of the call, lvalue) of each setting macro call
    for m in calls:
        if m.group(1) in inits:
            args = _macro_args(body, m.end() - 1)
            if args and args[0]:
                arg0 = re.match(r"\s*", body[m.end():]).end() + m.end()
                init_sets.append((arg0, _macro_call_end(body, m.end() - 1), _norm_parts(args[0])))
    for m in re.finditer(r"(?<![\w.])([A-Z][A-Z0-9_]*)\s*\(", body):
        n = _field_setter_count(m.group(1))
        if n:                                       # a pair/quad store: its field arguments are sets
            args, starts = _macro_args(body, m.end() - 1), _macro_arg_starts(body, m.end() - 1)
            end = _macro_call_end(body, m.end() - 1)
            for a, st in list(zip(args, starts))[:n]:
                if a:
                    init_sets.append((st, end, _norm_parts(a)))
        elif m.group(1) in PART_SETTERS and m.group(1) in macros and m.start() not in not_split and m.group(1) not in inits:
            args = _macro_args(body, m.end() - 1)
            if args and args[0]:
                st = _macro_arg_starts(body, m.end() - 1)[0]
                for part in PART_SETTERS[m.group(1)]:
                    init_sets.append((st, _macro_call_end(body, m.end() - 1), _norm_parts(args[0]) + part))
    msg = "an unset local goes through a split macro that initializes it (PS1 leaves the store out, PC sets the value)"
    local_names = collections.Counter(lc.name for lc in fn.locals)
    local_types = re.search(r"\btypedef\b|\b(?:struct|union|enum)\s+(?:\w+\s*)?[{;]", body)
    for lc in fn.locals:
        s0, _, t0 = fn.stmts[lc.stmt_idx]
        decl = (s0 - fn.lo, s0 - fn.lo + len(t0))

        @functools.lru_cache(maxsize=1)
        def local_layout():
            layout = _coverage_type(lc.type, lc.quals, file_bodies(fn.src, coverage=True))
            return _coverage_array(layout, lc.dims) if layout is not None else None

        can_infer = not lc.is_ptr and not local_types and local_names[lc.name] == 1
        def owns(pos, lc=lc, d0=decl[0]):
            return _decl_visible(fn, body, lc.name, pos) == d0

        for pos, text, why in _unset_uses(body, lc, init_sets, decl, local_layout if can_infer else None, owns):
            if "cannot classify" in why:
                out.append((fn.src.line(fn.lo + pos), text, f"`{text}` {why}: set each part by a plain `=` store or {msg}"))
            elif text == lc.name:
                out.append((fn.src.line(fn.lo + pos), text, f"reads the local `{text}`, which is never set ({why}): {msg}"))
            else:
                out.append((fn.src.line(fn.lo + pos), text, f"reads `{text}`, which is never set ({why}): {msg}"))
    if not calls:
        out.append((fn.src.line(fn.lo), fn.name, "calls no ps1-split macro (the class names a macro of the record's header or include/ps1ops.h)"))
    return sorted(set(out))


def split_sites(text, names, include_dir=None):
    """{function: split_hits(fn)} of the named FAKEMATCH(ps1-split) functions of a C file's text that hold a finding."""
    src = Src(text)
    src.include_dir = include_dir
    macros = fakematch.split_macros(include_dir or DEFAULT_INCLUDE)
    cbl = src.comment_lines()
    out = {}
    for name in src.funcs:
        if name in names:
            hits = split_hits(Fn(src, name, cbl), macros, inits=fakematch.split_initializers(include_dir or DEFAULT_INCLUDE))
            if hits:
                out[name] = hits
    return out


UNRULED_MEMORY_CALL = re.compile(r"\b(__builtin_memcpy|__builtin_memset)\s*\(")


def rule_d18(fn, out):
    for call in UNRULED_MEMORY_CALL.finditer(fn.src.lit, fn.lo, fn.hi):
        out.append((fn.src.line(call.start()), fn.name, "D18", f"`{call[1]}` is an unruled form in MATCHING game C"))


def rule_d20(fn, out):
    tables = file_tables(fn.src)
    locals_ = {lc.name: lc for lc in fn.locals}
    for lc in fn.locals:
        shape = expand((lc.type, int(lc.is_ptr), int(lc.is_arr)), tables[1])
        if not shape or shape[1:] != (0, 0) or shape[0] not in NARROW or lc.addr or lc.modifies or loop_counter(fn, lc):
            continue
        for i in lc.writes:
            assignment = plain_local_set(fn.stmts[i][2], {lc.name})
            if not assignment:
                continue
            source = _unwrap(without_casts(assignment[1]).strip())
            src = locals_.get(source)
            if src is None or src.addr or src is lc:        # `step = (s8)step;` truncates in place: no copy
                continue
            wide = expand((src.type, int(src.is_ptr), int(src.is_arr)), tables[1])
            bits = 8 * PRIM_SIZE.get(wide[0], 0) if wide and wide[1:] == (0, 0) else 0
            if bits not in (16, 32) or (bits == 8 * PRIM_SIZE[shape[0]] and len(set(lc.writes)) > 1):
                continue                         # a same-width local with several writes selects a value (a minimum), it is no second copy
            # Both values remain live. A later assignment of the source is a new value,
            # and a later assignment of the destination ends this copy's lifetime.
            stop_src = min([j for j in src.writes + src.modifies if j > i] or [len(fn.stmts)])
            stop_dst = min([j for j in lc.writes if j > i] or [len(fn.stmts)])
            if any(i < j < stop_src for j in src.reads) and any(i < j < stop_dst for j in lc.reads):
                out.append((fn.line_of(i), fn.name, "D20", f"narrow local `{lc.name}` copies still-live {bits}-bit local `{source}`"))


NARROW_CAST = re.compile(r"\(\s*(s8|u8|s16|u16|sint8|uint8|sint16|uint16|char|short)\s*\)\s*")
CAST_MSG = "narrowing cast "                     # the messages of rule_d20_cast: no marker class covers them (lint_source)
ARITH_BEFORE = re.compile(r"(?:[-+*/%^]|(?<!&)&|(?<!\|)\||<<|>>)\s*$")
ARITH_AFTER = re.compile(r"\s*(?:[-+*/%^](?![=+-])|&(?![&=])|\|(?![|=])|(?:<<|>>)(?!=))")


def rule_d20_cast(fn, out):
    body, tables, scope = fn.src.lit, file_tables(fn.src), fn_scope(fn)
    locals_ = {lc.name: lc for lc in fn.locals}

    def scalar(text):
        """(bits, signed) of a scalar integer lvalue, else None."""
        shape = chain_shape(text, scope, tables)
        shape = shape and expand(shape, tables[1])
        if not shape or shape[1:] != (0, 0) or shape[0] not in PRIM_SIZE:
            return None
        return 8 * PRIM_SIZE[shape[0]], not shape[0].startswith("u")

    for m in NARROW_CAST.finditer(body, fn.lo, fn.hi):
        end = _unary_operand_end(body, m.end())
        if not end:
            continue
        lo, hi = m.start(), end
        while re.search(r"(?<!\w)\(\s*$", body[fn.lo:lo]) and re.match(r"\s*\)", body[hi:]):
            lo, hi = body.rindex("(", 0, lo), body.index(")", hi) + 1
        if not (ARITH_BEFORE.search(body[fn.lo:lo]) or ARITH_AFTER.match(body, hi)):
            continue                             # the value is stored, passed on or tested at its narrow width
        to_bits, to_signed = 8 * PRIM_SIZE[m[1]], not m[1].startswith("u")
        operand = _unwrap(body[m.end():end])
        shift = re.fullmatch(r"(.+?)\s*>>\s*(\w+)", operand, re.S)
        if shift:
            have, by = scalar(shift[1].strip()), c_int(shift[2])
            counter = locals_.get(_unwrap(shift[1].strip()))
            if have and by is not None and not (counter and loop_counter(fn, counter)):
                left = have[0] - by              # the bits the shifted value needs
                if left <= to_bits - (to_signed and not have[1]) and (to_signed or not have[1]):
                    out.append((fn.src.line(m.start()), fn.name, "D20", CAST_MSG + f"`({m[1]})({operand})` of a value that already fits, widened again"))
            continue
        src, have = locals_.get(operand), scalar(operand)
        if src is None or src.addr or not have or have[0] <= to_bits or loop_counter(fn, src):
            continue
        at = next((i for i, (s, e, t) in enumerate(fn.stmts) if s <= m.start() < e and e - s > 1), None)
        if at is None:
            continue
        stop = min([j for j in src.writes + src.modifies if j > at] or [len(fn.stmts)])
        if any(at < j < stop for j in src.reads) and not ALLOW_D9.search(fn.near_comment(fn.src.line(m.start()))):
            out.append((fn.src.line(m.start()), fn.name, "D20", CAST_MSG + f"`({m[1]}){operand}` of a still-live {have[0]}-bit local, widened again"))


def rule_d21(fn, out):
    body = fn.src.lit
    tables, scope = file_tables(fn.src), fn_scope(fn)
    for m in re.finditer(r"\bPS1_P\s*\(", body[fn.lo:fn.hi]):
        pos = fn.lo + m.end() - 1
        args = _macro_args(body, pos)
        if len(args) != 2:
            continue
        address = re.fullmatch(r"PS1_A\((\w+)\)\+(.+)", args[1])
        if not address or not re.search(r"\*sizeof\(", address[2]):
            continue
        shape = chain_shape(address[1], scope, tables)
        if shape and shape[2]:
            out.append((fn.src.line(fn.lo + m.start()), fn.name, "D21",
                        f"PS1_P/PS1_A round trip on typed array `{address[1]}`; index the array"))


def typed_byte_offset(expr, scope, tables):
    """Whether `expr`, a pointer cast with its operand, is byte-offset arithmetic (`+ k`, `k +`, `[k]`) on an object that is not itself bytes."""
    base = re.search(_BYTE_CAST + r"\s*(&?)\s*(\w+(?:\s*(?:->|\.)\s*\w+)*)", expr)
    if not base:
        return False
    # Require offset arithmetic or a byte subscript, not merely a cast of a
    # byte pointer back to its original type.
    rest = expr[base.end():]
    if not (re.match(r"\s*[+\-\[]", rest) or re.match(r"\s*\)\s*\[", rest) or re.search(r"[+]\s*$", expr[:base.start()])):
        return False
    shape = chain_shape(base[2], scope, tables)
    return bool(shape and (base[1] or shape[1] or shape[2]) and shape[0] not in {"u8", "s8", "char", "uint8", "sint8", "void"})


def rule_d22(fn, out):
    tables, scope = file_tables(fn.src), fn_scope(fn)
    body = fn.src.lit
    # Bound the full cast operand rather than just the `+ constant` spelling:
    # M39 also covers a variable offset, reversed addition and byte subscripting.
    for m in re.finditer(_PTR_CAST + r"\s*(?:&\s*)?\(", body[fn.lo:fn.hi]):
        start = fn.lo + m.start()
        before = body[:start].rstrip()
        groups = 0
        while before.endswith("("):
            before = before[:-1].rstrip()
            groups += 1
        if not before.endswith("*") or not _unary_amp(before[:-1]):
            continue
        end = _unary_operand_end(body, fn.lo + m.end() - 1) or fn.lo + m.end()
        for _ in range(groups):
            closing = re.match(r"\s*\)", body[end:])
            if closing:
                end += closing.end()
        # A store is D16's business; M39 also refuses reads at the object's own width.
        if STORE_AFTER.match(body, end):
            continue
        expr = body[start:end]
        if typed_byte_offset(expr, scope, tables):
            out.append((fn.src.line(start), fn.name, "D22", "M39 byte-offset cast read on typed object: "
                        + " ".join(fakematch.pp_tokens(expr))))


def rule_d22_cursor(fn, out):
    tables, scope = file_tables(fn.src), fn_scope(fn)
    for lc in fn.locals:
        if not lc.is_ptr or lc.is_arr:
            continue
        name = r"(?<![\w.])(?<!->)" + re.escape(lc.name) + r"\b"
        for i in sorted(set(lc.writes)):
            rhs = lc.init if i == lc.stmt_idx else (re.fullmatch(r"\s*" + re.escape(lc.name) + r"\s*=(?!=)\s*([^;]*);\s*", fn.stmts[i][2], re.S) or ["", ""])[1]
            expr = _unwrap(rhs or "")
            if not re.match(_PTR_CAST, expr) or not typed_byte_offset(expr, scope, tables):
                continue
            if any(re.search(name + r"\s*\[", fn.stmts[j][2])
                   or any(_unary_amp(fn.stmts[j][2][:m.start()]) for m in re.finditer(r"\*\s*(?:\+\+|--)?\s*" + name, fn.stmts[j][2]))
                   for j in lc.reads if j > i):
                out.append((fn.line_of(i), fn.name, "D22", f"M39 byte-offset cast kept in the cursor `{lc.name}` and accessed through it: "
                            + " ".join(fakematch.pp_tokens(expr))))


RAM_REF = re.compile(r"\bPS1_RAM_REF\s*\([^,()]*,")
CAST_BEFORE = re.compile(r"\(\s*[A-Za-z_][\w ]*\*+\s*\)\s*$")
BACK_STEP = re.compile(r"\s*-\s*(0[xX][0-9a-fA-F]+[uUlL]*|\d+[uUlL]*)(?!\s*(?:[\w.*/%]))")


def rule_d23(fn, out):
    # PS1_RAM_REF(T, lv) is the lvalue on the PS1: read it as a plain parenthesis, offsets kept
    body = RAM_REF.sub(lambda m: "(".rjust(len(m[0])), fn.src.lit[fn.lo:fn.hi])
    tables, scope = file_tables(fn.src), fn_scope(fn)
    for m in re.finditer(r"(?<![\w.])(?<!->)[A-Za-z_]\w*(?:\s*(?:->|\.)\s*[A-Za-z_]\w*)*(?=\s*[\[)-])", body):
        shape = chain_shape(m[0], scope, tables)
        if not shape or not shape[2]:
            continue                             # not an array object (a pointer or an array parameter may point anywhere inside one)
        lo, hi, first, addr = m.start(), m.end(), 0, False
        index = re.match(r"\s*\[([^\[\]]*)\]", body[hi:])
        if index:
            text = index[1].strip()
            if text.startswith("-") and c_int(text[1:]):
                out.append((fn.src.line(fn.lo + lo), fn.name, "D23", f"`{m[0]}[{text}]` is before the first element of the array `{m[0]}`"))
                continue
            first, hi = c_int(text), hi + index.end()
            if first is None:
                continue                         # a computed index: it may be large enough
        while True:
            before = body[:lo].rstrip()
            if not addr and before.endswith("&") and not before.endswith("&&") and _unary_amp(before[:-1]):
                lo, addr = len(before) - 1, True
            elif re.search(r"(?<!\w)\($", before) and re.match(r"\s*\)", body[hi:]):
                lo, hi = len(before) - 1, body.index(")", hi) + 1
            else:
                break
        step = BACK_STEP.match(body, hi)
        cast = CAST_BEFORE.search(before)
        if not step or (index and not addr) or (cast and first):
            continue                             # no step back, an element's value, or a step in another unit than the index
        before = before[:cast.start()].rstrip() if cast else before
        if not re.search(r"(?:[(\[{},;:?=<>]|&&|\|\||\breturn)$", before):
            continue                             # part of a larger term (`i + D_x - 1`, `p - D_x - 1`, `*D_x - 1`, `(u32)D_x - 1`)
        if c_int(step[1].rstrip("uUlL")) > first:
            out.append((fn.src.line(fn.lo + lo), fn.name, "D23", f"`{' '.join(fn.src.lit[fn.lo + lo:fn.lo + step.end()].split())}` points before the first element of the array `{m[0]}`"))


FUNC_RULES = [rule_d1, rule_d2, rule_d2_terms, rule_d3, rule_locals, rule_d7, rule_d8, rule_d9, rule_d10, rule_d11, rule_f1, rule_d12, rule_d13, rule_d14, rule_d15, rule_d16, rule_d18,
              rule_d20, rule_d20_cast, rule_d21, rule_d22, rule_d22_cursor, rule_d23]


# --- the file-level half of D8 (overlapping extern views) ---------------------------------------------

def type_sizes(src_text, include_dir=None):
    """{type: size}: the primitives, `PS1_LAYOUT(T, N)` asserts and plain `typedef struct` records of the file and of include/**/*.h."""
    sizes = dict(PRIM_SIZE)
    texts = [src_text]
    if include_dir and os.path.isdir(include_dir):
        for dp, _, fns in os.walk(include_dir):
            texts += [read_text(os.path.join(dp, fn)) for fn in fns if fn.endswith(".h")]
    for t in texts:
        for m in re.finditer(r"PS1_LAYOUT\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)", t):
            if c_int(m.group(2)) is not None:
                sizes[m.group(1)] = c_int(m.group(2))
    for t in texts:
        t = re.sub(r"/\*.*?\*/", "", t, flags=re.S)
        for m in re.finditer(r"typedef\s+struct(?:\s+\w+)?\s*\{([^{}]*)\}\s*(\w+)\s*;", t):
            if m.group(2) in sizes:
                continue
            total, ok = 0, True
            for f in re.finditer(r"^\s*(?:unsigned\s+)?([A-Za-z_]\w*)\s+(\**)(\w+)(?:\[(\w+)\])?\s*;", m.group(1), re.M):
                sz = 4 if f.group(2) else sizes.get(f.group(1))
                if sz is None or (f.group(4) and c_int(f.group(4)) is None):
                    ok = False
                    break
                total = (total + sz - 1) // sz * sz + sz * (c_int(f.group(4)) if f.group(4) else 1)
            if ok and total:
                sizes[m.group(2)] = total
    return sizes


def extern_views(src, sizes, new_lines):
    """[(line, name, message)] for each `extern` record/array of the file whose address lies inside an element of another `extern` record/array, when one of
    the two declarations is on a new line."""
    ext = []
    for m in re.finditer(r"^extern\s+(?:const\s+)?([A-Za-z_]\w*)\s+(\w+)\s*(\[[^\]]*\])?\s*;", src.lit, re.M):
        a = re.fullmatch(r"D_([0-9A-F]{8})", m.group(2))
        if a:
            ext.append((int(a.group(1), 16), m.group(2), m.group(1), bool(m.group(3)), src.line(m.start())))
    out = []
    for addr, name, ty, arr, ln in ext:
        for a2, n2, t2, arr2, ln2 in ext:
            sz = sizes.get(t2)
            if n2 == name or not sz or not (a2 < addr < a2 + sz) or (t2 in PRIM_SIZE and not arr2) or ty in PRIM_SIZE:
                continue
            if ln in new_lines or ln2 in new_lines:
                out.append((ln, name, f"extern `{name}` ({ty}) starts {addr - a2} byte(s) into the {sz}-byte {t2} element of `{n2}` (line {ln2}): "
                                      "a record view that begins mid-record; use the real field of the first"))
    return out


# --- drivers --------------------------------------------------------------------------------------------

# Review forms that need the promotion tier or a comparison with BASE.
PROMOTION_CAST = re.compile(
    r"\(\s*(?P<type>(?:(?:const|volatile|struct|union|unsigned|signed)\s+)*[A-Za-z_]\w*"
    r"(?:\s+(?:const|volatile|int|long))*\s*\*+(?:\s*(?:const|volatile))?)\s*\)"
    r"(?=\s*(?P<operand>\(*\s*)(?P<addr>&\s*)?(?P<base>0[xX][\da-fA-F]+[uUlL]*|\d+[uUlL]*|[A-Za-z_]\w*)"
    r"(?P<members>(?:\s*(?:->|\.)\s*[A-Za-z_]\w*)*))")
SCALAR_WALK = re.compile(
    r"\*\s*PS1_P\s*\(\s*\w+\s*,\s*PS1_A\s*\(\s*&\s*(?P<base>\w+)\s*\)\s*\+\s*"
    r"[A-Za-z_]\w*\s*\*\s*sizeof\s*\(\s*(?P=base)\s*\)\s*\)")


def promotion_casts(fn, macros):
    body = fn.src.lit[fn.lo:fn.hi]
    locals_ = fn_scope(fn)
    globals_ = file_tables(fn.src)[2]
    spans = [(m.start(), _macro_call_end(body, m.end() - 1))
             for m in re.finditer(r"\b(\w+)\s*\(", body) if m[1] in macros]
    for m in PROMOTION_CAST.finditer(body):
        if _in_spans(m.start(), spans):
            continue
        name = m["base"]
        ty, ptr, dims = locals_.get(name, ("", 0, 0))
        # Besides globals and integer addresses, cover the cited byte-buffer
        # record view and the byte read through the address of a wider member.
        before = body[:m.start()].rstrip()
        byte_member = (m["addr"] and m["members"] and before.endswith("*") and _unary_amp(before[:-1])
                       and re.search(r"\b(?:u8|s8|uint8|sint8|char)\b", m["type"]))
        if (byte_member or name[0].isdigit() or (name not in locals_ and (name in globals_ or re.fullmatch(r"D_[\dA-Fa-f]{8}", name)))
                or (ty in PRIM_SIZE and not dims and not ptr)
                or (name in fn.params and ptr == 1 and ty in ("u8", "s8", "char", "uint8", "sint8"))):
            end = _unary_operand_end(body, m.start("operand")) or m.end("members")
            site = " ".join(fakematch.pp_tokens(body[m.start():max(end, m.end())]))
            yield fn.src.line(fn.lo + m.start()), "hand pointer cast outside a registered split accessor: " + site


def multiline_marker(src, name):
    """Location and intended classes for a split-line comment attached to this function."""
    _, hs, _, _, gap = src.funcs[name]
    match = re.search(r"/\*\s*FAKEMATCH\(([^)*]*)\)(?:(?!\*/).)*\*/\s*\Z", src.text[gap:hs], re.S)
    if match and "\n" in match[0].rstrip():
        return src.line(gap + match.start()), {c.strip() for c in match[1].split(",")}
    return None, set()


def promotion_forms(old, new, include_dir, only=None):
    """The promotion checks shared by both range commands and the working-tree sweep."""
    if "FAKEMATCH" not in new and not SCALAR_WALK.search(new):
        return []
    src = Src(new)
    src.include_dir = include_dir
    marks = fakematch.marked(new)
    prev = Src(old) if old else None
    if prev:
        prev.include_dir = include_dir
    old_marks = fakematch.marked(old) if prev else {}
    exact = fakematch.ps1exact_marked(new) if fakematch.PS1EXACT in new else {}
    out = []
    for name, (_, _, lo, hi, _) in src.funcs.items():
        if only is not None and name not in only:
            continue
        if name in exact:
            continue    # a PS1-exact arm ([P21]): the refused exact C, PS1 only; not a promotion to MATCHING
        marker_line, classes = (None, marks[name]) if name in marks else multiline_marker(src, name)
        if marker_line:
            out.append((marker_line, name, "D17", "FAKEMATCH marker must be on one line"))
        if fakematch.SPLIT in classes:
            macros = fakematch.split_macros(include_dir)
            fn = Fn(src, name, {})
            prior = collections.Counter()
            if prev and name in prev.funcs:
                old_classes = old_marks[name] if name in old_marks else multiline_marker(prev, name)[1]
                if fakematch.SPLIT in old_classes:
                    prior.update(msg for _, msg in promotion_casts(Fn(prev, name, {}), macros))
            for line, msg in promotion_casts(fn, macros):
                if prior[msg]:
                    prior[msg] -= 1
                else:
                    out.append((line, name, "D17", msg))
        if prev and name in prev.funcs and (name in marks) == (name in old_marks):
            continue
        for m in SCALAR_WALK.finditer(src.lit, lo, hi):
            # Require an actual extern scalar in this translation unit. Arrays,
            # records and local shadows are outside this narrowly defined rule.
            symbol = m["base"]
            fn = Fn(src, name, {})
            if symbol in fn_scope(fn):
                continue
            cpp = subprocess.run([*fakematch._cpp_cmd(include_dir, "ps1"), "-E", "-P", "-"],
                                 input=new, text=True, capture_output=True)
            scalar = r"\bextern\s+(?:(?:const|volatile|signed|unsigned)\s+)*(?:" + "|".join(PRIM_SIZE) + r")\s+"
            if not cpp.returncode and re.search(scalar + re.escape(symbol) + r"\s*;", cpp.stdout):
                out.append((src.line(m.start()), name, "D19", f"indexes scalar extern {symbol} by its own size"))
    return out


INHERITED_RULES = {"D20", "D21", "D22", "D23"}


def inherited_device_hits(old_src, fn, hits):
    """D20-D23 sites already present in a matching-build predecessor.

    Match complete statements and diagnostic content, with a consistent identifier
    map only when the entire definition is a rename. Counters keep additional
    copies of an inherited statement visible. New promotions have no predecessor.
    """
    if not any(h[2] in INHERITED_RULES for h in hits):
        return hits
    pred = fakematch.predecessor(fn.name, fn.src.text, old_src.text)
    if pred is None or pred[0] not in old_src.funcs:
        return hits
    before = Fn(old_src, pred[0], old_src.comment_lines())
    renames = fakematch.rename_map(
        fakematch.pick_definition(fakematch.definitions(old_src.text), before.name)[0],
        fakematch.pick_definition(fakematch.definitions(fn.src.text), fn.name)[0],
        renamable=lambda a, b: True) or {}
    old_ids = {t for kind, t, _ in fakematch.tokens(old_src.text) if kind == "id"}
    new_ids = {t for kind, t, _ in fakematch.tokens(fn.src.text) if kind == "id"}
    # Switching to another existing object/member is not a rename. Require the
    # old spelling to disappear and the new spelling to be new to the file.
    if any(a in new_ids or b in old_ids for a, b in renames.items()):
        renames = {}

    def key(f, hit, mapping):
        line, _, rid, msg = hit
        # A diagnostic stores a line, not a column. Include all statements on
        # that line conservatively, including the rest of a multiline statement.
        site = " ".join(f.src.code[s:e] for s, e, text in f.stmts
                        if f.src.line(s + len(text) - len(text.lstrip())) <= line <= f.src.line(e - 1))
        if not site:
            return None
        replace = lambda text: tuple(mapping.get(t, t) for t in fakematch.pp_tokens(text))
        return rid, replace(msg), replace(site)

    prior = []
    for rule in (rule_d20, rule_d20_cast, rule_d21, rule_d22, rule_d22_cursor, rule_d23):
        rule(before, prior)
    counts = collections.Counter(key(before, h, renames) for h in prior)
    out = []
    for h in hits:
        k = key(fn, h, {}) if h[2] in INHERITED_RULES else None
        if k is not None and counts[k]:
            counts[k] -= 1
        else:
            out.append(h)
    return out


def lint_source(old, new, include_dir=None, only=None, *, range_mode=False, path=None):
    """[(line, func, rule id, message)] of the functions of `new` that are MATCHING and new or changed against `old` (None: every function counts as new).
    PATH (the file's repository-relative path) scopes the FAKEMATCH classes a ruling grants to named files (fakematch.SCOPED_SITES):
    without it, or in another file, such a class is a D17 finding and accepts no rule."""
    src = Src(new)
    src.include_dir = include_dir
    old_src = Src(old) if old else None
    if old_src:
        old_src.include_dir = include_dir
    cbl = src.comment_lines()
    out, checked = promotion_forms(old, new, include_dir or DEFAULT_INCLUDE, only), []
    by_func = {name: (ln, classes) for ln, name, classes, _ in fakematch.markers(new) if name}
    old_marks = fakematch.marked(old) if old else {}
    # PS1-exact ([P21], user TAIL-Q1 (a) 2026-12-15): the `#else` arm of a marked `#ifdef NON_MATCHING` group is the refused exact C,
    # compiled for the PS1 only; its UB form is the point of the tier, so it is not linted as MATCHING (nor is a marked single body,
    # TAIL-Q1b (a): the text the PC build already compiled as FUNCTIONAL). A marker anywhere else is D17.
    exact = fakematch.ps1exact_marked(new) if fakematch.PS1EXACT in new else {}
    if fakematch.PS1EXACT in new:
        old_problems = collections.Counter(msg for _, msg in fakematch.ps1exact_problems(old)) if old else collections.Counter()
        for ln, msg in fakematch.ps1exact_problems(new):
            if old_problems[msg]:
                old_problems[msg] -= 1
                continue
            name = next((n for l, n, _, _, _ in fakematch.ps1exact_markers(new) if l == ln and n), "(file)")
            if only is None or name in only or name == "(file)":
                out.append((ln, name, "D17", msg))
    for name in src.funcs:
        if only is not None and name not in only:
            continue
        if name in exact:
            continue
        if (old_src is not None and old_src.definition(name) == src.definition(name)
                and old_marks.get(name) == (by_func[name][1] if name in by_func else None)):
            continue
        checked.append(name)
        fn = Fn(src, name, cbl)
        hits = []
        for rule in FUNC_RULES:
            rule(fn, hits)
        if range_mode and old_src is not None:
            hits = inherited_device_hits(old_src, fn, hits)
        if name in by_func:
            # FAKEMATCH (user 2026-11-16): the marker's classes accept their own devices; an excluded (UB) class or an
            # unknown one is a finding, and every other device stays flagged.
            ln, classes = by_func[name]
            # A class its ruling does not cover here (scope_problem: another function, or another file) accepts nothing.
            ok = fakematch.accepted_rules([c for c in classes if not fakematch.scope_problem(c, name, path)])
            hits = [h for h in hits if h[2] not in ok or h[3].startswith(CAST_MSG)]
            for c in classes:
                if c in fakematch.EXCLUDED:
                    hits.append((ln, name, "D17", f"FAKEMATCH({c}) names an excluded class ({fakematch.EXCLUDED[c]}: UB): "
                                                  "the function stays FUNCTIONAL"))
                elif c not in fakematch.ALLOWED:
                    hits.append((ln, name, "D17", f"FAKEMATCH({c}): unknown device class"))
                elif fakematch.scope_problem(c, name, path):
                    hits.append((ln, name, "D17", fakematch.scope_problem(c, name, path)))
            if not classes:
                hits.append((ln, name, "D17", "FAKEMATCH marker names no device class"))
            if fakematch.SPLIT in classes:
                # ps1-split (user 2026-11-19, R1/R2): every access-width form and unset local goes through a named split macro.
                for line, site, msg in split_hits(fn, fakematch.split_macros(include_dir or DEFAULT_INCLUDE), with_ub=False,
                                                  inits=fakematch.split_initializers(include_dir or DEFAULT_INCLUDE)):
                    hits.append((line, name, "D17", f"FAKEMATCH({fakematch.SPLIT}) {msg}: `{site}`"))
        out += hits
    if checked and re.search(r"^extern\b", src.lit, re.M):
        old_lines = {l.strip() for l in (old or "").split("\n")}
        new_lines = {i + 1 for i, l in enumerate(new.split("\n")) if l.strip() and l.strip() not in old_lines}
        used = set()
        for name in checked:
            f = src.funcs[name]
            used.update(re.findall(r"\bD_[0-9A-F]{8}\b", src.lit[f[1]:f[3]]))
        for ln, name, msg in extern_views(src, type_sizes(new, include_dir), new_lines):
            if name in used:
                out.append((ln, "(file)", "D8", msg))
    seen, uniq = set(), []
    for h in sorted(out, key=lambda h: (h[0], h[2], h[3])):
        if h not in seen:
            seen.add(h)
            uniq.append(h)
    return uniq


# What to change to clear each rule's finding (m7-reportfill1, user 2026-11-26 item 9.5: coders read this file's source to learn it). Printed
# after the message as ` -- to clear: ...`; the message alone stays the key of config/lint_accepted.yaml and config/lint_baseline/ entries.
# A FAKEMATCH marker (`/* FAKEMATCH(<class>): why */` above the function) needs byte-identical C: docs/lane-rules-promotion.md, "FAKEMATCH".
FIX = {
    "D1": "delete the separator; if the match needs it, mark the function `FAKEMATCH(reload-block)`, else keep it FUNCTIONAL",
    "F1": "write S alone, without the `do { } while (0)`; if the match needs the boundary, mark the function `FAKEMATCH(F1)`",
    "D2": "delete the cancelling statements or term (a call whose result is unused stands alone); if the match needs them, keep the function FUNCTIONAL",
    "D3": "drop `volatile`; a hardware register gets a comment naming it (`/* MMIO */`, `/* hardware ... */`); or mark `FAKEMATCH(volatile)`",
    "D4": "write the constant where it is used, or declare the local `const`; read once, a descriptive name or a comment saying what the constant "
          "is (`is the`, `means`) also clears it; or mark `FAKEMATCH(parked-const)`",
    "D5": "delete the local; a frame slot that siblings share gets a comment that says `sibling` and names a sibling function defined in this "
          "file; or mark `FAKEMATCH(frame-pad)`",
    "D6": "delete the dead store, or comment at the declaration or the write what it is (`unused read`, `dead`, `discarded`, `the original ...`); "
          "or mark `FAKEMATCH(frame-pad)`",
    "D7": "compute the address where it is used (after the call), or make the local a typed struct pointer used for 2+ fields; or mark "
          "`FAKEMATCH(D7)` (`addr-across-call`, `countdown-row`)",
    "D8": "name the real field (`&p->field`), or declare the extern with its own record type at its own address (an inner scalar: the `[]` form)",
    "D9": "add a comment within 2 lines of the declaration or the loop that cites the asm's sign-extension of the counter (`sll`/`sra`, `andi`), "
          "or make the counter `s32`",
    "D10": "give the reason in the logic, or delete the compiler wording from the comment (sizes and formlint figures go in the report)",
    "D11": "test the value meant (an element, a field, the pointer itself), or drop the test: an address is never null",
    "D12": "write the arm alone, without the `if`/`else`; if the match needs both, mark the function `FAKEMATCH(D12)`",
    "D13": "take the entry's address where it is used, after the store; if the match needs it early, mark the function `FAKEMATCH(F354)`",
    "D14": "write the two u16 halves (`X->f15C`, `X->f15E`) or `STG_SET_SCALEZ_COLOUR(rec, ...)` with three arguments and a side-effect-free "
           "record (include/ovl/stgrec.h); a cast word is never MATCHING",
    "D15": "read the value in the store itself (drop the temp); if the match needs it, mark the function `FAKEMATCH(carry-temp)`",
    "D16": "store each field, or use the named macro (include/ps1ops.h `PS1_SET_*`, include/ovl/stgrec.h `STG_SET_*`) within its limits "
           "(`tools/devicelint.py --rules` D16); a hand cast store is never MATCHING",
    "D17": "name an allowed class in the marker (`tools/devicelint.py --rules` D17; docs/lane-rules-promotion.md, \"FAKEMATCH\"); a UB class "
           "keeps the function FUNCTIONAL; a ps1-split body calls only its split macros",
    "D19": "declare the indexed object as an array or a record and access it through its declared type",
    "D20": "drop the narrowing cast (no marker class covers it; a live local's real truncation gets a comment citing the asm's `sll`/`sra` or `andi`); for a copy keep a 32-bit local, or declare the admitted register-only device with FAKEMATCH(narrow-latch) and retain its extreme-value tests",
    "D21": "index the typed array directly; no FAKEMATCH class admits this round trip",
    "D22": "use the typed field/index, or move an admitted access into a registered ps1-split accessor; a marker alone never accepts a hand cast",
    "D23": "declare the array at its real start and index it from there; no FAKEMATCH class admits a pointer before an array (P5), so else keep the "
           "function FUNCTIONAL",
    "D18": "copy or clear field by field, or keep the function FUNCTIONAL until a ruling allows the builtin",
}


def fmt(path, h):
    line, func, rid, msg = h
    return f"{path}:{line}: {func}: [{rid} {RULE[rid][1]}] {msg} -- to clear: {FIX[rid]}"


def ps1_source(path):
    """A C file of the PS1 build (`src/main`, `src/ovl`, `src/logo`): the PC platform layer and the functests are not MATCHING code."""
    return not re.match(r"(?:\./)?src/pc/", path)


def lint_range(args):
    if len(args) == 3 and args[1] == "--head":
        args = [args[0], args[2]]
    if not 1 <= len(args) <= 2:
        print("usage: devicelint.py --range BASE [HEAD]", file=sys.stderr)
        return 2
    base, head = args[0], args[1] if len(args) == 2 else "HEAD"
    import shutil
    import tempfile
    tmp, baseline = tempfile.mkdtemp(prefix="devicelint-"), None
    try:
        for c in (base, head):
            git_out("rev-parse", "--verify", "--quiet", c + "^{commit}")
        from rangebase import comparison_base
        range_base, base = base, comparison_base(".", base, head)
        names = git_out("diff", "--no-renames", "--name-only", "--diff-filter=AM", base, head, "--", "src").split("\n")
        tar = subprocess.run(["git", "archive", head, "include"], capture_output=True)
        if tar.returncode == 0:
            subprocess.run(["tar", "-x", "-C", tmp], input=tar.stdout, check=True)
        total, accepted, baseline = 0, lint_accepted.Accepted(), lint_accepted.Baseline()
        # m7-lintrename1: a finding the comparison base already had on the same body, or on one the range only renamed (the
        # shared rename proof), is inherited: lint_accepted.RangeBase
        # The comparison base may be a tree (rangebase.comparison_base: integration replayed onto BASE); the walk needs a commit,
        # so the range's own base commit is the RangeBase: a finding is carried only through proved steps from that commit.
        baseline.range_base = lint_accepted.RangeBase(".", range_base)
        head_sha = git_out("rev-parse", "--verify", head + "^{commit}").strip()
        for p in sorted(n for n in names if n.endswith(".c") and ps1_source(n)):
            try:
                new = git_out("show", f"{head}:{p}")
            except RuntimeError:
                continue
            try:
                old = git_out("show", f"{base}:{p}")
            except RuntimeError:
                old = ""
            for h in lint_source(old or None, new, os.path.join(tmp, "include"), range_mode=True, path=p):
                if not report(p, h, new, accepted, baseline, head_sha):
                    total += 1
        print(f"devicelint --range: {total} finding(s){lint_accepted.skipped_note(baseline.skipped)}"
              f"{lint_accepted.inherited_note(baseline)}", file=sys.stderr)
        return 1 if total else 0
    except (RuntimeError, OSError, subprocess.CalledProcessError, lint_accepted.LoadError) as e:
        print(f"devicelint --range: {e}", file=sys.stderr)
        return 2
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
        if baseline is not None and baseline.range_base is not None:
            baseline.range_base.close()


def report(path, h, source_text, accepted, baseline=None, head=None):
    """Print one finding; True when an entry of the accepted-findings list (`config/lint_accepted.yaml`, m7-linttool1fix2) takes it:
    then it is printed as `ACCEPTED (<id>): ...` and not counted. In a range (`baseline`, `head`: the checked commit), an entry of
    the baseline (`config/lint_baseline/`, user 2026-11-26 "Baseline them") takes a finding on a function whose body is the baseline's
    or a proven rename of it: `BASELINE (<id>): ...`, not counted."""
    line, func, rid, msg = h
    hit = accepted.device(path, func, f"{rid} {RULE[rid][1]}", msg, source_text)
    if hit:
        print(f"ACCEPTED ({hit}): {fmt(path, h)}")
        return True
    base = baseline.match("devicelint", f"{rid} {RULE[rid][1]}", path, func, msg, source_text, head) if baseline else None
    print(f"BASELINE ({base}): {fmt(path, h)}" if base else fmt(path, h))
    return base is not None


def lint_tree(dirs):
    total, by_rule, accepted = 0, {}, lint_accepted.Accepted()
    inc = os.path.join(os.getcwd(), "include")
    try:
        for d in dirs:
            for dp, _, fns in sorted(os.walk(d)):
                for fn in sorted(fns):
                    p = os.path.join(dp, fn)
                    if not fn.endswith(".c") or not ps1_source(p):
                        continue
                    text = read_text(p)
                    for h in lint_source(None, text, inc, path=p):
                        if not report(p, h, text, accepted):
                            total += 1
                            by_rule[h[2]] = by_rule.get(h[2], 0) + 1
    except lint_accepted.LoadError as e:
        print(f"devicelint --tree: {e}", file=sys.stderr)
        return 2
    summary = ", ".join(f"{k} {v}" for k, v in sorted(by_rule.items(), key=lambda kv: int(kv[0][1:])))
    print(f"devicelint --tree: {total} finding(s) ({summary})", file=sys.stderr)
    return 1 if total else 0


# --- the D16 census by class (--classify) -------------------------------------------------------------------------------------------

# The classes of docs/hard/hard-m7-d16study1.md, "Step 1". The tests run in this order: C-prim, B, C-wide / C-wide-computed, E, A-neg, A1 / A2.
D16_CLASSES = ("A1", "A2", "A-neg", "B", "C-wide", "C-wide-computed", "C-prim", "E")
PRIM_RECORD = re.compile(r"POLY|SPRT|TILE|LINE|Prim", re.I)
INT_MACRO = re.compile(r"^\s*#\s*define\s+([A-Za-z_]\w*)\s+(0[xX][0-9a-fA-F]+|\d+)\s*$", re.M)   # converted by c_int (int_macros): `08` is dropped
LAST_MEMBER = re.compile(r"(.*?)\s*(->|\.)\s*([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)\Z", re.S)
BARE_CAST_BASE = re.compile(r"\(\s*([A-Za-z_]\w*)\s*\*\s*\)\s*[A-Za-z_]\w*\Z")
UNSIGNED = ("u8", "u16", "uint8", "uint16")
# The integer types a constant store's right-hand side may be cast to: (bits, signed), as on the PS1.
CONST_CASTS = {"u8": (8, False), "uint8": (8, False), "s8": (8, True), "sint8": (8, True), "u16": (16, False), "uint16": (16, False), "s16": (16, True),
               "sint16": (16, True), "short": (16, True), "u32": (32, False), "uint32": (32, False), "unsigned int": (32, False), "s32": (32, True),
               "sint32": (32, True), "int": (32, True)}
CONST_TOKEN = re.compile(r"\s*(?:(0[xX][0-9a-fA-F]+|\d+)([uUlL]*)(?![\w.])|([A-Za-z_]\w*)|(<<|>>|[-+*/|&^~()]))")
CONST_BINARY = (("|",), ("^",), ("&",), ("<<", ">>"), ("+", "-"), ("*", "/"))    # loosest first

D16Row = collections.namedtuple("D16Row", "file line function cls fields value macro rec off width op")


def _wrap(value, bits, signed):
    value &= (1 << bits) - 1
    return value - (1 << bits) if signed and value >> (bits - 1) else value


class _ConstExpr:
    """A C integer constant expression, with the PS1 compiler's semantics: 32-bit `int`, the usual arithmetic conversions, truncating division, an arithmetic
    `>>` of a negative int and casts that convert. A value is (number, is_unsigned). Anything else raises ValueError, and so does what C leaves undefined: signed
    overflow, a shift count outside 0..31, a division by zero."""

    def __init__(self, text, macros):
        self.tokens, self.macros, self.pos, at = [], macros, 0, 0
        text = text.rstrip()
        while at < len(text):
            m = CONST_TOKEN.match(text, at)
            if not m:
                raise ValueError("not a constant")
            self.tokens.append(m.group(4) or m.group(3) or (m.group(1), m.group(2).lower()))
            at = m.end()

    def peek(self):
        return self.tokens[self.pos] if self.pos < len(self.tokens) else None

    def take(self):
        self.pos += 1
        return self.tokens[self.pos - 1]

    def value(self):
        result = self.binary(0)
        if self.pos != len(self.tokens):
            raise ValueError("not a constant")
        return result[0]

    def binary(self, level):
        if level == len(CONST_BINARY):
            return self.unary()
        left = self.binary(level + 1)
        while isinstance(self.peek(), str) and self.peek() in CONST_BINARY[level]:
            op = self.take()
            left = self.apply(op, left, self.binary(level + 1))
        return left

    def unary(self):
        tok = self.peek()
        if tok in ("-", "+", "~"):
            self.take()
            v, uns = self.unary()
            if tok == "~":
                return _wrap(~v, 32, not uns), uns
            return self.result(-v if tok == "-" else v, uns)
        if tok == "(":
            cast = self.cast_type()
            if cast:
                bits, signed = cast
                v = _wrap(self.unary()[0], bits, signed)
                return v, bits == 32 and not signed        # a narrower type promotes to int
            self.take()
            inner = self.binary(0)
            if self.peek() != ")":
                raise ValueError("not a constant")
            self.take()
            return inner
        return self.primary()

    def cast_type(self):
        """(bits, signed) and past the `)`, when a cast starts here; else None and nothing is consumed."""
        i, words = self.pos + 1, []
        while i < len(self.tokens) and isinstance(self.tokens[i], str) and re.fullmatch(r"[A-Za-z_]\w*", self.tokens[i]):
            words.append(self.tokens[i])
            i += 1
        cast = CONST_CASTS.get(" ".join(words))
        if cast is None or i >= len(self.tokens) or self.tokens[i] != ")":
            return None
        self.pos = i + 1
        return cast

    def primary(self):
        if self.peek() is None:
            raise ValueError("not a constant")
        tok = self.take()
        if isinstance(tok, str):
            if tok not in self.macros:
                raise ValueError("not a constant")
            return self.literal(self.macros[tok], "")
        digits, suffix = tok
        if len(digits) > 1 and digits[0] == "0" and digits[1] not in "xX":
            return self.literal(int(digits, 8), suffix)
        return self.literal(int(digits, 0), suffix)

    @staticmethod
    def literal(v, suffix):
        if v >> 32 or "ll" in suffix:
            raise ValueError("wider than 32 bits")
        return v, "u" in suffix or bool(v >> 31)

    @staticmethod
    def result(v, uns):
        if uns:
            return v & 0xFFFFFFFF, True
        if not -0x80000000 <= v <= 0x7FFFFFFF:
            raise ValueError("signed overflow")
        return v, False

    def apply(self, op, left, right):
        (a, a_uns), (b, b_uns) = left, right
        if op in ("<<", ">>"):
            if not 0 <= b <= 31:
                raise ValueError("shift count")
            return (a >> b if op == ">>" else _wrap(a << b, 32, not a_uns)), a_uns
        uns = a_uns or b_uns
        if uns:
            a, b = a & 0xFFFFFFFF, b & 0xFFFFFFFF
        if op == "/":
            if b == 0:
                raise ZeroDivisionError
            q = abs(a) // abs(b)
            return self.result(-q if (a < 0) != (b < 0) else q, uns)
        if op in "|&^":
            v = a | b if op == "|" else a & b if op == "&" else a ^ b
            return _wrap(v, 32, not uns), uns
        return self.result(a + b if op == "+" else a - b if op == "-" else a * b, uns)


def _const_value(rhs, macros):
    """The integer a store's right-hand side folds to in C (see `_ConstExpr`), using the file's own `#define NAME number`s, or None when it is not a constant
    that can be told exactly."""
    try:
        return _ConstExpr(rhs, macros).value()
    except (ValueError, ZeroDivisionError, RecursionError):
        return None


def _rhs_end(body, i):
    """The end of the expression that starts at `i` of a statement: its `;`, or the bracket that closes the enclosing group."""
    depth = 0
    while i < len(body):
        c = body[i]
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
            if depth < 0:
                break
        elif c == ";" and depth == 0:
            break
        i += 1
    return i


def _literal(v):
    return "0" if v == 0 else f"{v:#x}"


def _offset_accessor(base):
    """The text that a member name is appended to, to reach a field of the record the byte-offset base points to."""
    base = re.sub(r"\s+", " ", _unwrap(base)).strip()
    if base.startswith("&"):
        return _unwrap(base[1:]).strip() + "."
    return f"({base})->" if base.startswith(("(", "*")) else base + "->"


def _array_pair(rec, name, indices, width, bodies, tables):
    """(offset, the two adjacent elements as `name[..]` text, or why there is no such pair) of an array member stored through a wide cast; the offset is None
    for a variable index."""
    dm = re.search(r"\b" + re.escape(name) + r"\s*((?:\[[^\]]*\])+)", bodies[rec][1])
    dims = [c_int(x) for x in re.findall(r"\[([^\]]*)\]", dm.group(1))] if dm else None
    layout = _record_layout(*bodies[rec], bodies, tables[1], name=rec)
    hit = next((f for f in layout[2] if f.name == name), None) if layout else None
    elem = PRIM_SIZE.get(hit.type) if hit else None
    values = [c_int(v) for v in indices]
    if not dims or None in dims or not elem or len(dims) != len(values) or None in values:
        return None, "variable array index"
    flat = 0
    for x, d in zip(values, dims):
        flat = flat * d + x
    total, count = 1, width // elem
    for d in dims:
        total *= d
    if count != 2 or flat + 1 >= total:
        return hit.off + elem * flat, "no second array element for the high half"
    def text(n):
        out = []
        for d in reversed(dims):
            n, rem = divmod(n, d)
            out.append(rem)
        return name + "".join(f"[{i}]" for i in reversed(out))
    return hit.off + elem * flat, (text(flat), text(flat + 1))


def _d16_target(site, fn):
    """{rec, off, covered, name, array, elements, element, accessor} of a D16 site: what its store covers. `covered` is None when the layout cannot tell."""
    bodies = file_bodies(fn.src)
    tables = site.tables
    if site.offset_form is not None:
        base, off = site.offset_form
        rec = _shape_of_base(base, site.scope, tables)
        layout = _record_layout(*bodies[rec], bodies, tables[1], name=rec)
        covered = [f for f in layout[2] if f.off < off + site.width and off < f.off + f.size]
        return {"rec": rec, "off": off, "covered": covered, "name": None, "array": False, "elements": None, "accessor": _offset_accessor(base)}
    m = LAST_MEMBER.match(re.sub(r"\s+", " ", _unwrap(site.member)).strip())
    unknown = {"rec": None, "off": None, "covered": None, "name": m.group(3) if m else None, "array": False, "elements": None, "accessor": None}
    if not m:
        return unknown
    parent, sep, name, idx = m.groups()
    cast = BARE_CAST_BASE.match(_unwrap(parent))
    shape = None if cast else _member_shape(parent, site.scope, tables)
    rec = cast.group(1) if cast else shape[0] if shape and isinstance(shape[0], str) and not shape[2] else None
    if rec is None or rec not in bodies:
        return unknown
    layout = _record_layout(*bodies[rec], bodies, tables[1], name=rec)
    hit = next((f for f in layout[2] if f.name == name), None) if layout else None
    if hit is None:
        return dict(unknown, rec=rec)
    accessor = parent + sep
    indices = re.findall(r"\[([^\]]*)\]", idx)
    if indices:
        off, elements = _array_pair(rec, name, indices, site.width, bodies, tables)
        return {"rec": rec, "off": off, "covered": None, "name": name, "array": True, "elements": elements, "element": hit, "accessor": accessor}
    covered = [f for f in layout[2] if f.off < hit.off + site.width and hit.off < f.off + f.size]
    return {"rec": rec, "off": hit.off, "covered": covered, "name": name, "array": False, "elements": None, "accessor": accessor}


def _d16_class(target, width, value, op):
    """The class of one site, the word evidence aside (`A` is split into A1 and A2 once the whole tree is read)."""
    rec, covered = target["rec"] or "", target["covered"]
    names = [f.name for f in covered or []]
    if PRIM_RECORD.search(rec) or target["name"] in ("r0", "r1", "r2", "r3", "u0") or names[:1] in (["r0"], ["u0"]):
        return "C-prim"
    off = target["off"]
    if target["array"]:
        if rec != "MATRIX":
            return "B"
        if off is None:                # a variable index: nothing proves the word is aligned, so no class that takes a macro
            return "E" if value is None or op != "=" else "B"
        low_type = target["element"].type
    else:
        if covered is None or not all(f.plain for f in covered):
            return "B"
        if sum(min(f.off + f.size, off + width) - max(f.off, off) for f in covered) != width:
            return "B"
        if [f.size for f in covered] != ([2, 2] if width == 4 else [1, 1] if width == 2 else None):
            return "C-wide" if value is not None else "C-wide-computed"
        low_type = covered[0].type
    if off % width:
        return "C-wide"
    if value is None or op != "=":
        return "E"
    low = value & (0xFFFF if width == 4 else 0xFF)
    if low >= (0x8000 if width == 4 else 0x80) and low_type not in UNSIGNED:
        return "A-neg"
    return "A"


def _pair_prefix(path):
    """The pair macros' prefix for a file: stage overlays (`src/ovl/st..`) keep the stage names STG_SET_HALF_PAIR / STG_SET_BYTE_PAIR
    (include/ovl/stgrec.h, aliases), every other file gets PS1_SET_HALF_PAIR / PS1_SET_BYTE_PAIR (include/ps1ops.h)."""
    return "STG" if re.search(r"(^|/)src/ovl/st[0-9a-f]{2}/", path.replace("\\", "/")) else "PS1"


def _d16_macro(target, width, value, prefix="STG"):
    """The macro call that replaces a class A store, or `by hand: why` when no call can be written from the text."""
    if value is None or width not in (2, 4):
        return ""
    if target["array"] and isinstance(target["elements"], str):
        return f"by hand: {target['elements']}"
    accessor = target["accessor"]
    if accessor is None:
        return "by hand: no record"
    if SIDE_EFFECT.search(accessor):
        return "by hand: the base has a side effect (the PC expansion evaluates it twice)"
    if target["array"]:
        lo, hi = (accessor + e for e in target["elements"])
    else:
        if len(target["covered"]) != 2 or not all(f.path for f in target["covered"]):
            return "by hand: a field is an array"
        lo, hi = (accessor + f.path for f in target["covered"])
    shift = width * 4
    mask = (1 << shift) - 1
    macro = f"{prefix}_SET_HALF_PAIR" if width == 4 else f"{prefix}_SET_BYTE_PAIR"
    return f"{macro}({lo}, {hi}, {_literal(value & mask)}, {_literal(value >> shift)})"


CONST_ONLY = re.compile(r"(?:\s|0[xX][0-9a-fA-F]+[uUlL]*|\d+[uUlL]*|<<|>>|[-+*/%|&^~()])+")
FOUR_FIELD_SHAPES = {(1, 1, 1, 1): "SET_BYTE_QUAD", (2, 1, 1): "SET_HALF_BYTE_BYTE", (1, 1, 2): "SET_BYTE_BYTE_HALF"}


def _d16_field_texts(target):
    """(the field expressions a macro names for the target's covered fields, or `by hand: why`)."""
    accessor = target["accessor"]
    if accessor is None:
        return "by hand: no record"
    if SIDE_EFFECT.search(accessor):
        return "by hand: the base has a side effect (the PC expansion evaluates it once per field)"
    if target["array"]:
        if not isinstance(target["elements"], tuple):
            return f"by hand: {target['elements']}"
        return [accessor + e for e in target["elements"]]
    if not target["covered"] or not all(f.path for f in target["covered"]):
        return "by hand: a field is an array"
    return [accessor + f.path for f in target["covered"]]


def _d16_quad_macro(target, width, value, op, prefix):
    """The four-field (or three-field) macro call that replaces a class C-wide / C-prim constant word store, or `by hand: why`."""
    if value is None or op != "=":
        return "by hand: a compound store reads the word (the four-field macros set constants)" if value is not None else ""
    if width != 4:
        return "by hand: not a word store"
    if target["off"] is None:
        return "by hand: the layout is not known"
    if target["off"] % 4:
        return "by hand: not aligned to the word"
    if target["covered"] is None:
        return "by hand: array elements" if target["array"] else "by hand: the layout is not known"
    shape = tuple(f.size for f in target["covered"])
    if shape not in FOUR_FIELD_SHAPES or not all(f.plain for f in target["covered"]):
        return f"by hand: fields of {'+'.join(map(str, shape)) or 'no'} bytes have no four-field macro"
    fields = _d16_field_texts(target)
    if isinstance(fields, str):
        return fields
    values, at = [], 0
    for size in shape:
        values.append(_literal((value >> (8 * at)) & ((1 << (8 * size)) - 1)))
        at += size
    return f"{prefix}_{FOUR_FIELD_SHAPES[shape]}({', '.join(fields + values)})"


def _d16_word_macro(target, width, rhs, op, prefix, value=None):
    """The computed-pair macro call that replaces a class E (or C-wide-computed) store, or `by hand: why`. A computed word over a halfword and
    two bytes takes the three-field macro (user ruling 2026-11-10, question 21); no other three- or four-field shape has one. A halfword
    `+= K` / `-= K` (K a constant) over two adjacent real byte fields takes the computed-pair store of the pair read (user 2026-11-24:
    `SET_BYTE_PAIR_HALF(lo, hi, GET_BYTE_PAIR_HALF(lo, hi) +- K)`); every other compound store stays by hand."""
    if op in ("+=", "-=") and value is not None and width == 2 and not target["array"]:
        return _d16_pair_compound_macro(target, rhs, op, prefix)
    if op != "=":
        return "by hand: a compound store reads the word (no allowed form)"
    if CONST_ONLY.fullmatch(rhs):
        return "by hand: the value is a constant expression C leaves undefined"     # a defined one is class A; this one would keep the UB
    if target["array"]:
        pair = isinstance(target["elements"], tuple)
    else:
        pair = target["covered"] is not None and [f.size for f in target["covered"]] == ([2, 2] if width == 4 else [1, 1])
    triple = not target["array"] and width == 4 and target["covered"] is not None and [f.size for f in target["covered"]] == [2, 1, 1]
    if not pair and not triple:
        return "by hand: a computed value over three or four fields (no allowed form)" if target["covered"] else "by hand: the layout is not known"
    if target["off"] is None or target["off"] % width:
        return "by hand: not aligned"
    fields = _d16_field_texts(target)
    if isinstance(fields, str):
        return fields
    if triple:
        return f"{prefix}_SET_HALF_BYTE_BYTE_WORD({fields[0]}, {fields[1]}, {fields[2]}, {rhs})"
    macro = "SET_HALF_PAIR_WORD" if width == 4 else "SET_BYTE_PAIR_HALF"
    return f"{prefix}_{macro}({fields[0]}, {fields[1]}, {rhs})"


def _d16_pair_compound_macro(target, rhs, op, prefix):
    """The user 2026-11-24 form of a halfword `+= K` / `-= K` over two byte fields, or `by hand: why` (the D16 / byte-pair rulings in
    docs/lane-rules-promotion.md [M36]): the 11-10 computed-pair store with the question-31 pair read as its value. Both covered fields must be
    real adjacent byte fields of one record (class E: plain, no gap), the pair aligned and the base free of side effects; any other
    compound store keeps the by-hand text."""
    hand = "by hand: a compound store reads the word (no allowed form)"
    if target["covered"] is None or [f.size for f in target["covered"]] != [1, 1] or not all(f.plain for f in target["covered"]):
        return hand
    if target["off"] is None or target["off"] % 2:
        return hand
    fields = _d16_field_texts(target)
    if isinstance(fields, str):
        return hand
    k = rhs if re.fullmatch(r"\w+", rhs) else f"({rhs})"
    pair = f"{fields[0]}, {fields[1]}"
    return f"{prefix}_SET_BYTE_PAIR_HALF({pair}, {prefix}_GET_BYTE_PAIR_HALF({pair}) {op[0]} {k})"


def _d16_rows(path, fn):
    """[D16Row] of one function, classes A1 and A2 still `A`."""
    rows, body = [], fn.src.lit[fn.lo:fn.hi]
    macros = int_macros(fn.src.raw)
    for site in d16_sites(fn):
        after = STORE_AFTER.match(body, site.end)
        op = re.sub(r"\s", "", body[site.end:after.end()])
        rhs = re.sub(r"\s+", " ", body[after.end():_rhs_end(body, after.end())]).strip()
        value = _const_value(rhs, macros)
        if value is not None:
            value &= (1 << (8 * site.width)) - 1
        target = _d16_target(site, fn)
        cls = _d16_class(target, site.width, value, op)
        prefix = _pair_prefix(path)
        if cls in ("A", "A1", "A-neg"):
            macro = _d16_macro(target, site.width, value, prefix)
        elif cls in ("C-wide", "C-prim"):
            macro = _d16_quad_macro(target, site.width, value, op, prefix) if value is not None else "by hand: a computed value over three or four fields (no allowed form)"
        elif cls in ("E", "C-wide-computed"):
            macro = _d16_word_macro(target, site.width, rhs, op, prefix, value)
        else:
            macro = ""
        if target["array"] and isinstance(target["elements"], tuple):
            fields = ",".join(target["elements"])
        elif target["covered"]:
            fields = ",".join(f.path or f.name for f in target["covered"])
        else:
            fields = target["name"] or "?"
        rows.append(D16Row(path, site.line, fn.name, cls, fields, rhs if op == "=" else f"{op} {rhs}", macro, target["rec"], target["off"], site.width, op))
    return rows


def _count_wide_reads(fn, counts):
    """Add to `counts` {(record, offset, width): n} each read of a record's offset through a wide cast (`*(u32 *)((u8 *)rec + K)` not followed by a store)."""
    body = fn.src.lit[fn.lo:fn.hi]
    if not WIDE_CAST.search(body):
        return
    scope, tables = None, None
    for m in WIDE_CAST.finditer(body):
        p = m.end()
        if p >= len(body) or body[p] != "(":
            continue
        end = _group_end(body, p)
        if end <= 0:
            continue
        inner = _unwrap(body[p + 1:end - 1])
        parts = None if inner.startswith("&") else _byte_offset_parts(inner)
        if not parts or STORE_AFTER.match(body, end):
            continue
        if scope is None:
            scope, tables = fn_scope(fn), file_tables(fn.src)
            file_bodies(fn.src)
            tables = ({k: v for k, v in tables[0].items() if k not in fn.src._ambiguous}, tables[1], tables[2])
        rec = _shape_of_base(parts[0], scope, tables)
        if rec:
            counts[(rec, parts[1], PRIM_SIZE[m.group(1)])] += 1


def classify_tree(dirs, include_dir):
    """[D16Row] of every D16 site under the directories. A1 against A2 is a property of the whole tree: a pair is A2 when the same (record, offset, width) is
    read through a cast in MATCHING code, or has an E store."""
    rows, reads = [], collections.Counter()
    for d in dirs:
        for dp, _, names in sorted(os.walk(d)):
            for name in sorted(names):
                path = os.path.join(dp, name)
                if not name.endswith(".c") or not ps1_source(path):
                    continue
                text = read_text(path)
                src = Src(text)
                src.include_dir = include_dir
                comments = src.comment_lines()
                # A PS1-exact arm ([P21]) is the refused exact C, PS1 only: lint_source does not lint it, so it is no D16 site and
                # no MATCHING read either.
                exact = fakematch.ps1exact_marked(text) if fakematch.PS1EXACT in text else {}
                for func in src.funcs:
                    if func in exact:
                        continue
                    fn = Fn(src, func, comments)
                    rows += _d16_rows(path, fn)
                    _count_wide_reads(fn, reads)
    stored = collections.Counter((r.rec, r.off, r.width) for r in rows if r.cls == "E")
    def settled(r):
        return r._replace(cls="A1" if reads[(r.rec, r.off, r.width)] + stored[(r.rec, r.off, r.width)] == 0 else "A2") if r.cls == "A" else r
    return [settled(r) for r in rows]


def _d16_summary(rows, sep):
    print(f"D16 sites: {len(rows)} in {len({(r.file, r.function) for r in rows})} functions, {len({r.file for r in rows})} files")
    by_class = collections.Counter(r.cls for r in rows)
    for cls in D16_CLASSES:
        print(f"{cls}{sep}{by_class[cls]}")
    by_file = collections.defaultdict(collections.Counter)
    for r in rows:
        by_file[r.file][r.cls] += 1
    print(sep.join(("file", "sites") + D16_CLASSES))
    for path, counts in sorted(by_file.items(), key=lambda kv: (-sum(kv[1].values()), kv[0])):
        print(sep.join([path, str(sum(counts.values()))] + [str(counts[c]) for c in D16_CLASSES]))


def classify_main(argv):
    ap = argparse.ArgumentParser(prog="devicelint.py --classify", description="The D16 census by class (docs/hard/hard-m7-d16study1.md).")
    ap.add_argument("--class", dest="cls", choices=D16_CLASSES, help="only the sites of this class")
    ap.add_argument("--files", nargs="+", metavar="PATH", help="only the sites in these files or directories; the A1/A2 evidence is still read from the whole tree")
    ap.add_argument("--tsv", action="store_true", help="tab-separated: file, line, function, class, fields, value, macro")
    ap.add_argument("--summary", action="store_true", help="counts per class and per file instead of one row per site")
    args = ap.parse_args(argv)
    wanted = None
    if args.files:
        missing = [p for p in args.files if not os.path.exists(p)]
        if missing:
            print(f"devicelint --classify: no such path: {missing[0]}", file=sys.stderr)
            return 2
        wanted = [os.path.normpath(p) for p in args.files]
    rows = classify_tree(["src/main", "src/ovl", "src/logo"], os.path.join(os.getcwd(), "include"))
    if args.cls:
        rows = [r for r in rows if r.cls == args.cls]
    if wanted is not None:
        rows = [r for r in rows if any(os.path.normpath(r.file) == w or os.path.normpath(r.file).startswith(w + os.sep) for w in wanted)]
    if args.summary:
        _d16_summary(rows, "\t" if args.tsv else "  ")
        return 0
    if args.tsv:
        print("file\tline\tfunction\tclass\tfields\tvalue\tmacro")
    for r in rows:
        if args.tsv:
            print("\t".join(map(str, r[:7])))
        else:
            print(f"{r.file}:{r.line}: {r.function}: [{r.cls}] {r.fields} = {r.value}" + (f" -> {r.macro}" if r.macro else ""))
    return 0


def show_rules():
    for rid, name, what, ruling, allowed in RULES:
        print(f"{rid} {name}\n    flags:   {what}\n    ruling:  {ruling}\n    allowed: {allowed or 'no reason (always a device)'}"
              f"\n    clear:   {FIX[rid]}")
    return 0


def split_includes(dirs):
    """Fail on ps1ops.h function-like macro names left unexpanded in either build view.

    Preprocessing follows transitive headers, active branches, aliases and #undef at each use;
    this also checks FUNCTIONAL C in the PC view, without changing compiler flags or game code.
    """
    inc = os.path.abspath("include")
    header = os.path.join(inc, "ps1ops.h")
    try:
        names = set(re.findall(r"^\s*#\s*define\s+(PS1_\w+)\(", read_text(header), re.M))
    except OSError as e:
        print(f"split-includes: {e}", file=sys.stderr)
        return 2
    if not names:
        print("split-includes: no function-like macros in include/ps1ops.h", file=sys.stderr)
        return 2
    rx = re.compile(r"\b(?:" + "|".join(sorted(map(re.escape, names))) + r")\b")
    hits, count = set(), 0
    for directory in dirs:
        for path in sorted(glob.glob(os.path.join(directory, "**", "*.c"), recursive=True)):
            count += 1
            for mode in ("ps1", "pc"):
                result = subprocess.run([*fakematch._cpp_cmd(inc, mode), "-E", path],
                                        capture_output=True, text=True, stdin=subprocess.DEVNULL)
                if result.returncode:
                    print(f"split-includes: {path}: {mode} preprocessing failed: {result.stderr.strip()}", file=sys.stderr)
                    return 2
                literal_free = scan(result.stdout)[1].splitlines()
                origin, line = path, 1
                for raw, text in zip(result.stdout.splitlines(), literal_free):
                    marker = re.match(r'#\s+(\d+)\s+"([^"\n]+)"', raw)
                    if marker:
                        line, origin = int(marker[1]), marker[2]
                        continue
                    for match in rx.finditer(text):
                        hits.add((origin, line, match[0], mode))
                    line += 1
    for path, line, name, mode in sorted(hits):
        print(f"{path}:{line}: {name} remains unexpanded ({mode}); include ps1ops.h directly or through a header")
    print(f"split-includes: {len(hits)} finding(s) in {count} unit(s)", file=sys.stderr)
    return 1 if hits else 0


def main(argv):
    if argv and argv[0] == "--split-includes":
        return split_includes(argv[1:] or ["src/main", "src/ovl", "src/logo"])
    if argv == ["--all"]:
        return lint_tree(["src/main", "src/ovl", "src/logo"])
    if argv and argv[0] == "--range":
        return lint_range(argv[1:])
    if argv and argv[0] == "--tree" and len(argv) > 1:
        return lint_tree(argv[1:])
    if argv and argv[0] == "--rules":
        return show_rules()
    if argv and argv[0] == "--classify":
        return classify_main(argv[1:])
    print(__doc__.split("\n\n")[0], file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

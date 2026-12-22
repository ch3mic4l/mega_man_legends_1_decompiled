"""The ps1-split checker regression matrix (m7-checkhard1, retro 2026-11-20 proposal 1).

Every bad input the ps1-split review rounds cited (m7-ps1split1 r2, fix, fix2, fix3; m7-ps1split2 r1, fix r1, fix2 r1) is one case
here, beside a valid twin, so that a later fix cannot quietly reopen an old one. Each case is a small repository (a test header
under include/, one marked function under src/ovl/st05/, a functest registry row) run through the real entry points:
`tools/fakematch.py --check src` and `tools/devicelint.py --tree src` (D17), as subprocesses in that repository. The header and
the C file of every case are also preprocessed with both preprocessors (PS1: configure.CPP's choice with the units' flags; PC:
gcc -DVERSION_PC) and the C file is syntax-checked by the PC compiler, so that a case passes or fails for the reason it names
and not through a typo. A case's `pp` entry names what one mode's full preprocessing must show (the ground truth of the case).

Kinds: `body` (the marked function's checks: both tools), `registry` (the split macro registry: fakematch names the macro, and
devicelint finds no split call in a body that calls only it), `scoped` (a use of a scoped split macro: fakematch only,
devicelint has no scope rule) and `range` (fakematch --check --range against a committed revision).
"""
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
FAKEMATCH = ROOT / "tools" / "fakematch.py"
DEVICELINT = ROOT / "tools" / "devicelint.py"
sys.path.insert(0, str(ROOT / "tools"))
import fakematch  # noqa: E402

FUNC = "func_8010F9F4"
MARK = "/* FAKEMATCH(ps1-split, edited body): the word read through T_GET_WORD (R1, user 2026-11-19) */\n"

# The C file around each body: the types and the callees the bodies use (PC syntax-checked, so they must be declared).
PROLOGUE = """#include "split.h"
typedef signed char s8;
typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 v; s16 vy; } TPair;
typedef struct { TPair in; s16 w; } TOuter;
typedef struct StgRec {
    u8 unk0[0x40];
    s32 f40;
    s16 f44;
    s16 f46;
    s32 f48;
    u8 f4C;
    u8 f4D;
    u16 f4E;
} StgRec;
void g(void *p);
SVECTOR h(void);
TPair hp(void);
s32 k(void);
"""

# The shared test header: registered splits T_GET_WORD (a read), T_UNSET (an initializer), PS1_SET_HALF_PAIR_WORD (a field store
# macro: its field arguments are sets).
HDR = """/* ps1-split macros: T_GET_WORD, T_UNSET, PS1_SET_HALF_PAIR_WORD (test) */
#ifdef VERSION_PC
#define T_GET_WORD(lo, hi) ((u32)(lo) | (u32)(hi) << 16)
#define T_UNSET(v, x) ((v) = (x))
#define PS1_SET_HALF_PAIR_WORD(lo, hi, w) ((lo) = (s16)(w), (hi) = (s16)((u32)(w) >> 16))
#else
#define T_GET_WORD(lo, hi) (*(u32 *)&(lo))
#define T_UNSET(v, x) ((void)0)
#define PS1_SET_HALF_PAIR_WORD(lo, hi, w) (*(u32 *)&(lo) = (w))
#endif
"""

# A stand-in for include/plwork.h, the registered home of the scoped PL_BASE_FROM_F09 (fakematch.SCOPED_SPLIT).
PLWORK = """/* ps1-split macros: PL_BASE_FROM_F09 (user 2026-11-20, st05 func_80101420 only) */
#ifdef VERSION_PC
#define PL_BASE_FROM_F09(pl, f09_ptr) ((void)(f09_ptr), (u8 *)(pl))
#else
#define PL_BASE_FROM_F09(pl, f09_ptr) ((f09_ptr) - 9)
#endif
"""


def case(id, kind, valid, src, shows=None, gap=None, extra=None, pp=None, header=HDR, func=FUNC, path="src/ovl/st05/title_intro_raid_scenes.c",
         cc=True, broken=()):
    """One matrix row. `src`: the body (kind body/registry), else the whole file text; `shows`: the substring an invalid case's
    findings hold; `gap`: the carried review gap the case reproduces (expected to fail until its fix lands); `extra`: more files
    {path: text}; `pp`: {mode: substring} the case's full preprocessing must show; `cc`: the PC compiler takes the C file (False
    where the case leaves a macro call unexpanded by design); `broken`: the modes whose C file does not preprocess by design (the
    header alone is checked there)."""
    return pytest.param(dict(kind=kind, valid=valid, src=src, shows=shows, extra=extra or {}, pp=pp or {}, header=header,
                             func=func, path=path, cc=cc, broken=broken, gap=gap), id=id)


# --- the body cases ---------------------------------------------------------------------------------------------------------------
G = "    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n"      # a legitimate split call, beside the form under test
BODY = [
    case("cast/typed-matrix-member", "body", True, "    g(&rec->f40);\n" + G),
    case("cast/raw-matrix-argument", "body", False,
         "    g((MATRIX *)((u8 *)rec + 0x18));\n" + G, "pointer cast over a byte offset",
         extra={"PREPEND": "typedef struct { s16 m[3][3]; } MATRIX;\n"}),
    case("cast/raw-matrix-local-passed", "body", False,
         "    MATRIX *mat = (MATRIX *)((u8 *)rec + 0x18);\n    mat->m[0][0] = 0;\n    g(mat);\n" + G,
         "pointer cast over a byte offset", extra={"PREPEND": "typedef struct { s16 m[3][3]; } MATRIX;\n"}),
    case("cast/byte-pointer-local-matrix", "body", False,
         "    u8 *b = (u8 *)rec;\n    g((MATRIX *)(b + 0x18));\n" + G,
         "pointer cast over a byte offset", extra={"PREPEND": "typedef struct { s16 m[3][3]; } MATRIX;\n"}),
    case("cast/byte-pointer-local-subtract", "body", False,
         "    char *b = (char *)rec;\n    g((MATRIX *)(b - 0x18));\n" + G,
         "pointer cast over a byte offset", extra={"PREPEND": "typedef struct { s16 m[3][3]; } MATRIX;\n"}),
    case("cast/byte-pointer-parameter", "body", False,
         "    g((MATRIX *)(b + 0x18));\n" + G, "pointer cast over a byte offset",
         extra={"PREPEND": "typedef struct { s16 m[3][3]; } MATRIX;\n", "PARAMS": "StgRec *rec, const u8 *b"}),
    case("cast/typed-pointer-offset", "body", True,
         "    MATRIX *b = 0;\n    g((MATRIX *)(b + 1));\n" + G,
         extra={"PREPEND": "typedef struct { s16 m[3][3]; } MATRIX;\n"}),
    case("cast/commuted-matrix", "body", False,
         "    g((MATRIX *)(0x18 + (u8 *)rec));\n" + G,
         "pointer cast over a byte offset", extra={"PREPEND": "typedef struct { s16 m[3][3]; } MATRIX;\n"}),
    # hand casts (r2 review 2, the acceptance case of retro proposal 2)
    case("cast/macro-form", "body", True, G),
    case("cast/address", "body", False, "    rec->f40 = *(s32 *)&rec->f44 + T_GET_WORD(rec->f44, rec->f46);\n",
         "an access through a pointer cast"),
    case("cast/offset", "body", False, "    rec->f40 = *(u32 *)((u8 *)rec + 0x48) + T_GET_WORD(rec->f44, rec->f46);\n",
         "an access through a pointer cast"),
    case("cast/named-byte-pointer", "body", False, "    u8 *p = &rec->f4C;\n" + G + "    rec->f48 = *(u32 *)p;\n",
         "an access through a pointer cast"),                                          # r2 review 2
    case("cast/scalar-view", "body", False, "    g((s32 *)&rec->f44);\n" + G, "a scalar pointer cast of an address"),
    case("cast/byte-and-typed-views", "body", True,
         "    StgRec *v = (StgRec *)((u8 *)rec + 0x40);\n    u8 *b = (u8 *)&rec->f44;\n"
         "    rec->f40 = T_GET_WORD(rec->f44, rec->f46) + *(u8 *)(b + 1) + v->f40;\n    g((SVECTOR *)&rec->f44);\n"),
    case("cast/no-split-call", "body", False, "    rec->f40 = rec->f44;\n", "calls no ps1-split macro"),

    # macro-expanded member access: a macro's arguments are reads; an initializer or a field store sets the exact lvalue it names
    case("macro/read-arg-unset-whole", "body", False, "    s16 v;\n    rec->f40 = T_GET_WORD(v, rec->f46);\n",
         "reads the local `v`, which is never set"),                                   # r2 review 3
    case("macro/read-arg-unset-member", "body", False, "    SVECTOR p;\n\n    p.vx = 1;\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n",
         "reads `p.vy`, which is never set"),                                          # r2 review 3
    case("macro/initializer-on-member", "body", True,
         "    SVECTOR p;\n\n    p.vx = 1;\n    T_UNSET(p.vy, 0);\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n"),
    case("macro/initializer-other-member", "body", False,
         "    SVECTOR p;\n\n    p.vx = 1;\n    T_UNSET(p.vz, 0);\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n", "reads `p.vy`"),
    case("macro/initializer-whole", "body", True,
         "    s32 v;\n\n    T_UNSET(v, 0);\n    if (v) {\n        rec->f48 = 1;\n    }\n" + G),
    case("macro/initializer-reads-its-destination", "body", False,
         "    TPair p;\n\n    T_UNSET(p.vy, p.vy + 1);\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "reads `p.vy`",
         pp={"pc": "((p.vy) = (p.vy + 1))"}),                                         # fix3 review 4, form 1 (fixed in ps1split2fix)
    # m7-checkhard3 (checkhard1 r1 review 2): a set in an unevaluated operand never runs
    case("macro/initializer-in-sizeof", "body", False,
         "    TPair p;\n\n    (void)sizeof(T_UNSET(p.vy, 0));\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`",
         pp={"pc": "sizeof(((p.vy) = (0)))"}),
    case("macro/store-in-sizeof", "body", False,
         "    TPair p;\n\n    (void)sizeof(rec->f48, p.vy = 1);\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`"),
    case("macro/pair-store-in-typeof", "body", False,
         "    SVECTOR p;\n    __typeof__(PS1_SET_HALF_PAIR_WORD(p.vx, p.vy, 1)) *q = 0;\n\n    (void)q;\n"
         "    rec->f40 = T_GET_WORD(p.vx, p.vy);\n", "`p.vx`"),
    # m7-lintharden1 (checkhard3 r1 review 2): a bare `sizeof` operand is its unary expression, never the rest of the statement
    case("macro/read-after-bare-sizeof", "body", False,
         "    s16 v;\n\n    rec->f40 = sizeof rec->f44 + T_GET_WORD(v, rec->f46);\n", "reads the local `v`, which is never set"),
    case("macro/read-after-parenthesized-sizeof", "body", False,
         "    s16 v;\n\n    rec->f40 = sizeof(rec->f44) + T_GET_WORD(v, rec->f46);\n", "reads the local `v`, which is never set"),
    case("macro/read-in-bare-sizeof", "body", True,
         "    s16 v;\n\n    v = 1;\n    rec->f40 = sizeof v + T_GET_WORD(v, rec->f46);\n"),
    case("macro/store-in-bare-sizeof-subscript", "body", False,
         "    s16 v;\n    s32 a[2];\n\n    rec->f48 = sizeof (a)[v = 1];\n    rec->f40 = T_GET_WORD(v, rec->f46);\n", "`v`"),
    case("macro/initializer-beside-sizeof", "body", True,
         "    TPair p;\n\n    T_UNSET(p.vy, sizeof(p));\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n"),
    # fixed in m7-checkhard1, was: fix3 review 4 (devicelint 2639, fakematch 336): a PC arm `((v) = ((v) + 1))` counts as an initializer
    case("macro/initializer-arm-reads-its-destination", "body", False,
         "    TPair p;\n\n    T_INC(p.vy);\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`",
         header=HDR + "/* ps1-split macros: T_INC (test) */\n#ifdef VERSION_PC\n#define T_INC(v) ((v) = ((v) + 1))\n#else\n"
         "#define T_INC(v) ((void)0)\n#endif\n", pp={"pc": "((p.vy) = ((p.vy) + 1))"}),
    # fixed in m7-checkhard1, was: fix3 review 4 (devicelint 2639, fakematch 336): a PC arm that reads its destination after the store
    case("macro/initializer-arm-comma-reads-its-destination", "body", False,
         "    TPair p;\n\n    T_INC2(p.vy);\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`",
         header=HDR + "/* ps1-split macros: T_INC2 (test) */\n#ifdef VERSION_PC\n#define T_INC2(v) ((v) = 0, (v) += (v))\n#else\n"
         "#define T_INC2(v) ((void)0)\n#endif\n"),
    case("macro/initializer-value-other-member", "body", True,
         "    TPair p;\n\n    p.v = 1;\n    T_UNSET(p.vy, p.v + 1);\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n"),
    case("macro/pair-store-value-reads-destination", "body", False,
         "    SVECTOR p;\n\n    PS1_SET_HALF_PAIR_WORD(p.vx, p.vy, p.vx);\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n",
         "reads `p.vx`"),                                                              # ps1split2 r1 review 4
    case("macro/pair-store-value-other", "body", True,
         "    SVECTOR p;\n\n    PS1_SET_HALF_PAIR_WORD(p.vx, p.vy, 0x10);\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n"),
    case("macro/pair-store-then-read-before", "body", False,
         "    SVECTOR p;\n\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n    PS1_SET_HALF_PAIR_WORD(p.vx, p.vy, 1);\n", "reads `p.vx`"),
    case("macro/local-accessor-unset", "body", False,
         "    SVECTOR p;\n\n    p.vx = 1;\n    rec->f40 = T_GET_WORD(VY(p), rec->f46);\n", "`p`",
         extra={"PREPEND": "#define VY(s) ((s).vy)\n"}),
    case("macro/local-accessor-set", "body", True,
         "    SVECTOR p;\n\n    p = h();\n    rec->f40 = T_GET_WORD(VY(p), rec->f46);\n", extra={"PREPEND": "#define VY(s) ((s).vy)\n"}),
    # fixed in m7-checkhard1, was: new in m7-checkhard1: a hand cast inside a file-local macro the body calls escapes the cast scan
    case("macro/local-cast-wrapper", "body", False, "    rec->f40 = W32(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         "the file's own macro `W32`", extra={"PREPEND": "#define W32(x) (*(u32 *)&(x))\n"}, pp={"ps1": "(*(u32 *)&(rec->f44))"}),
    # m7-checkhard3 (the checkhard1 question): a hand cast in a non-registered header macro the body uses
    case("macro/header-cast-macro", "body", False, "    rec->f40 = HW(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         "the header macro `HW` (include/split.h)", header=HDR + "#define HW(x) (*(u32 *)&(x))\n", pp={"ps1": "(*(u32 *)&(rec->f44))"}),
    case("macro/header-cast-macro-nested", "body", False, "    rec->f40 = HW2(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         "the header macro `HW2`", header=HDR + "#define HW(x) (*(u32 *)&(x))\n#define HW2(x) HW(x)\n"),
    case("macro/header-cast-macro-pc-side", "body", False, "    rec->f40 = HW(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         "(PC side)", header=HDR + "#ifdef VERSION_PC\n#define HW(x) (*(u32 *)&(x))\n#else\n#define HW(x) (x)\n#endif\n"),
    case("macro/header-macro-no-cast", "body", True, "    rec->f40 = HPLUS(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         header=HDR + "#define HPLUS(x) ((x) + 1)\n#define HW(x) (*(u32 *)&(x))\n"),
    case("macro/local-macro-no-cast", "body", True, "    rec->f40 = PLUS1(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         extra={"PREPEND": "#define PLUS1(x) ((x) + 1)\n"}),

    # m7-checkhard3 (checkhard1 r1 review 3): the definition active at the call is the one the scan reads
    case("def/registered-name-redefined", "body", False, "    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n",
         "redefines the registered split macro T_GET_WORD",
         extra={"PREPEND": "#undef T_GET_WORD\n#define T_GET_WORD(lo, hi) (*(u32 *)&(lo))\n"}, pp={"pc": "(*(u32 *)&(rec->f44))"}),
    case("def/cast-macro-defined-after-the-call", "body", True, "    rec->f48 = W(rec) + T_GET_WORD(rec->f44, rec->f46);\n",
         extra={"PREPEND": "s32 W(StgRec *r);\n", "APPEND": "#define W(r) (*(u32 *)&(r)->f44)\n"}),
    case("def/cast-macro-undefined-before-the-call", "body", True, "    rec->f48 = W(rec) + T_GET_WORD(rec->f44, rec->f46);\n",
         extra={"PREPEND": "#define W(r) (*(u32 *)&(r)->f44)\n#undef W\ns32 W(StgRec *r);\n"}),
    case("def/cast-macro-redefined-before-the-call", "body", False, "    rec->f48 = W(rec) + T_GET_WORD(rec->f44, rec->f46);\n",
         "the file's own macro `W`",
         extra={"PREPEND": "#define W(r) ((r)->f48)\n#undef W\n#define W(r) (*(u32 *)&(r)->f44)\n"}),
    # m7-lintharden1 (checkhard3 r1 review 1): the definition in force at the use, in each preprocessor's view
    case("def/registered-name-replaced-in-the-body", "body", False,
         "#undef T_GET_WORD\n#define T_GET_WORD(lo, hi) (*(u32 *)&(lo))\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n",
         "redefines the registered split macro T_GET_WORD", pp={"pc": "(*(u32 *)&(rec->f44))"}),
    case("def/cast-macro-pc-view-only", "body", False, "    rec->f40 = W(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         "`*(T *)p`) (PC side): the cast belongs",
         extra={"PREPEND": "#ifdef VERSION_PC\n#define W(x) (*(u32 *)&(x))\n#else\n#define W(x) (x)\n#endif\n"},
         pp={"pc": "(*(u32 *)&(rec->f44))"}),
    case("def/cast-macro-ps1-view-only", "body", False, "    rec->f40 = W(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         "`*(T *)p`): the cast belongs",
         extra={"PREPEND": "#ifndef VERSION_PC\n#define W(x) (*(u32 *)&(x))\n#else\n#define W(x) (x)\n#endif\n"},
         pp={"ps1": "(*(u32 *)&(rec->f44))"}),
    case("def/plain-macro-both-views", "body", True, "    rec->f40 = W(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         extra={"PREPEND": "#ifdef VERSION_PC\n#define W(x) ((x) + 0)\n#else\n#define W(x) (x)\n#endif\n"}),
    # m7-lintharden1 (checkhard3 r1 review 4): the walk crosses the file/header boundary both ways
    case("def/local-wrapper-of-header-cast-macro", "body", False, "    rec->f40 = W(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         "the file's own macro `W`, whose replacement list holds a hand cast (through `HW`, include/split.h)",
         header=HDR + "#define HW(x) (*(u32 *)&(x))\n", extra={"PREPEND": "#define W(o) HW(o)\n"}, pp={"ps1": "(*(u32 *)&(rec->f44))"}),
    case("def/header-wrapper-of-local-cast-macro", "body", False, "    rec->f40 = HWRAP(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         "the header macro `HWRAP` (include/split.h), whose replacement list holds a hand cast (through `LC`)",
         header=HDR + "#define HWRAP(x) LC(x)\n", extra={"PREPEND": "#define LC(x) (*(u32 *)&(x))\n"}, pp={"ps1": "(*(u32 *)&(rec->f44))"}),
    case("def/local-wrapper-of-plain-header-macro", "body", True, "    rec->f40 = W(rec->f44) + T_GET_WORD(rec->f44, rec->f46);\n",
         header=HDR + "#define HPLUS(x) ((x) + 1)\n", extra={"PREPEND": "#define W(o) HPLUS(o)\n"}),

    # conditional and read-modify-write initialisation: a set counts only where it provably runs before the read
    # fixed in m7-checkhard1, was: fix3 review 3 (devicelint 2605): a conditional store authorises a later unconditional read
    case("cond/if-store", "body", False,
         "    TPair p;\n\n    if (rec->f44) {\n        p.vy = 1;\n    }\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`"),
    # fixed in m7-checkhard1, was: fix3 review 3 (devicelint 2605): a conditional store authorises a later unconditional read
    case("cond/if-store-unbraced", "body", False,
         "    TPair p;\n\n    if (rec->f44)\n        p.vy = 1;\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`"),
    # m7-mainpromo6 r1 (carried from m7-mainpromo5 r1): a set in every arm of an if/else is proven (_Flow.proven_any); it was
    # refused from fix3 review 3 (devicelint 2605) until then ("refuse, don't model": both arms set it, the scan did not prove it)
    case("cond/else-store", "body", True,
         "    TPair p;\n\n    if (rec->f44) {\n        p.vy = 1;\n    } else {\n        p.vy = 2;\n    }\n"
         "    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n"),
    # its refused twin: one arm leaves the member unset
    case("cond/else-store-one-arm", "body", False,
         "    TPair p;\n\n    if (rec->f44) {\n        p.vy = 1;\n    } else {\n        rec->f48 = 2;\n    }\n"
         "    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`"),
    # fixed in m7-checkhard1, was: fix3 review 3 (devicelint 2605): a store in a loop body may never run
    case("cond/loop-store", "body", False,
         "    TPair p;\n    s32 i;\n\n    for (i = 0; i < rec->f44; i++) {\n        p.vy = i;\n    }\n"
         "    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`"),
    # fixed in m7-checkhard1, was: fix3 review 3 (devicelint 2605): a store behind && may never run
    case("cond/short-circuit-store", "body", False,
         "    s32 v;\n\n    if (rec->f44 && (v = k())) {\n        rec->f48 = 1;\n    }\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46) + v;\n",
         "`v`"),
    # fixed in m7-checkhard1, was: fix3 review 3 (devicelint 2605): a store in a ?: arm may never run
    case("cond/ternary-store", "body", False,
         "    s32 v;\n\n    rec->f48 = rec->f44 ? (v = 1) : 0;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46) + v;\n", "`v`"),
    # fixed in m7-checkhard1, was: fix3 review 3 (devicelint 2605): a conditional initializer macro authorises a later read
    case("cond/initializer-in-if", "body", False,
         "    TPair p;\n\n    if (rec->f44) {\n        T_UNSET(p.vy, 0);\n    }\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`"),
    # fixed in m7-checkhard1, was: fix3 review 3 (devicelint 2605): an address taken under a condition authorises a later read
    case("cond/address-in-if", "body", False,
         "    TPair p;\n\n    if (rec->f44) {\n        g(&p);\n    }\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`"),
    # fixed in m7-checkhard1, was: fix3 review 3 (devicelint 2605): a jump to a label between the store and the read bypasses the store
    case("cond/label-between", "body", False,
         "    TPair p;\n\n    if (rec->f44) {\n        goto out;\n    }\n    p.vy = 1;\nout:\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n",
         "`p.vy`"),
    # m7-checkhard3 (checkhard1 r1 review 1): a label after another label (or after a `)`) is still a jump target
    case("cond/consecutive-labels", "body", False,
         "    TPair p;\n\n    if (rec->f44) {\n        goto read;\n    }\n    p.vy = 1;\nfirst:\nread:;\n"
         "    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`"),
    case("cond/label-after-a-condition", "body", False,
         "    TPair p;\n\n    if (rec->f44) {\n        goto read;\n    }\n    p.vy = 1;\n    if (rec->f48) read: rec->f4C = 1;\n"
         "    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`"),
    case("cond/consecutive-labels-after-set", "body", True,
         "    TPair p;\n\n    p.vy = 1;\n    if (rec->f44) {\n        goto read;\n    }\n    rec->f48 = 2;\nfirst:\nread:;\n"
         "    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n"),
    case("cond/case-fallthrough", "body", False,
         "    TPair p;\n\n    switch (rec->f44) {\n    case 0:\n        p.vy = 1;\n    case 1:\n        rec->f40 = T_GET_WORD(p.vy, rec->f46);\n"
         "        break;\n    }\n", "`p.vy`"),
    case("cond/switch-after-set", "body", True,
         "    TPair p;\n\n    p.vy = 1;\n    switch (rec->f44) {\n    case 0:\n        rec->f40 = T_GET_WORD(p.vy, rec->f46);\n"
         "        break;\n    }\n"),
    case("cond/goto-after-set", "body", True,
         "    TPair p;\n\n    p.vy = 1;\n    if (rec->f44) {\n        goto out;\n    }\n    rec->f48 = 2;\nout:\n"
         "    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n"),
    case("cond/same-block", "body", True,
         "    TPair p;\n\n    if (rec->f44) {\n        p.vy = 1;\n        rec->f40 = T_GET_WORD(p.vy, rec->f46);\n    }\n" + G),
    case("cond/unconditional-before-if", "body", True,
         "    TPair p;\n\n    p.vy = 1;\n    if (rec->f44) {\n        rec->f40 = T_GET_WORD(p.vy, rec->f46);\n    }\n"),
    case("cond/for-init", "body", True,
         "    s32 i;\n\n    for (i = 0; i < 4; i++) {\n        rec->f48 += i;\n    }\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46) + i;\n"),
    case("cond/do-while-zero", "body", True,
         "    s32 v;\n\n    do {\n        v = k();\n    } while (0);\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46) + v;\n"),
    case("cond/if-condition-store", "body", True,
         "    s32 v;\n\n    if ((v = k()) != 0) {\n        rec->f48 = 1;\n    }\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46) + v;\n"),
    case("cond/bare-block", "body", True,
         "    s32 v;\n\n    {\n        v = k();\n    }\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46) + v;\n"),
    case("rmw/compound-then-read", "body", False,
         "    SVECTOR p;\n\n    p.vx = 1;\n    p.vy += 1;\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n", "reads `p.vy`"),   # fix review 3
    case("rmw/increment-then-read", "body", False,
         "    SVECTOR p;\n\n    p.vx = 1;\n    p.vy++;\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n", "reads `p.vy`"),
    case("rmw/set-first", "body", True,
         "    SVECTOR p;\n\n    p.vx = 1;\n    p.vy = 0;\n    p.vy += 1;\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n"),
    case("rmw/postfix-only-read", "body", False, "    SVECTOR p;\n\n    p.vy++;\n" + G, "reads `p.vy`"),   # fix2 review 1
    case("rmw/prefix-only-read", "body", False, "    SVECTOR p;\n\n    ++p.vy;\n" + G, "reads `p.vy`"),
    case("rmw/compound-only-read", "body", False, "    SVECTOR p;\n\n    p.vy += 1;\n" + G, "reads `p.vy`"),
    case("rmw/only-read-set-first", "body", True, "    SVECTOR p;\n\n    p.vy = 0;\n    ++p.vy;\n    p.vy += 1;\n" + G),
    case("rmw/scalar-or", "body", False, "    s32 v;\n\n    v |= 1;\n" + G, "reads the local `v`"),
    case("rmw/scalar-decrement", "body", False, "    s32 v;\n\n    v--;\n" + G, "reads the local `v`"),
    case("rmw/scalar-set-then-increment", "body", True,
         "    s32 v;\n\n    v = 0;\n    v++;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46) + v;\n"),
    case("rmw/self-assign", "body", False, "    s32 v;\n\n    v = v + 1;\n" + G, "reads the local `v`"),
    case("rmw/member-self-assign", "body", False,
         "    SVECTOR p;\n\n    p.vx = p.vx + 1;\n    rec->f40 = T_GET_WORD(p.vx, rec->f46);\n", "reads `p.vx`"),
    case("rmw/store-after-read", "body", False,
         "    SVECTOR p;\n\n    rec->f40 = T_GET_WORD(p.vx, rec->f46);\n    p.vx = 1;\n", "reads `p.vx`"),

    # member aliasing: a store covers exactly its own part and the parts below it
    # fixed in m7-checkhard1, was: fix3 review 1 (devicelint 2569): a store to `.v` marks the sibling `.vy` set
    case("alias/sibling-prefix", "body", False,
         "    TPair p;\n\n    p.v = 1;\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "reads `p.vy`"),
    # fixed in m7-checkhard1, was: fix3 review 1 (devicelint 2569): an initializer of `.v` marks the sibling `.vy` set
    case("alias/sibling-prefix-initializer", "body", False,
         "    TPair p;\n\n    T_UNSET(p.v, 0);\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "reads `p.vy`"),
    case("alias/parent-covers-child", "body", True,
         "    TOuter o;\n\n    o.in = hp();\n    rec->f40 = T_GET_WORD(o.in.vy, rec->f46);\n"),
    case("alias/child-does-not-cover-parent", "body", False,
         "    TOuter o;\n\n    o.in.vy = 1;\n    g(0);\n    rec->f40 = T_GET_WORD(o.in.v, rec->f46);\n", "reads `o.in.v`"),
    case("alias/element-1-vs-10", "body", False,
         "    s16 w[12];\n\n    w[1] = 1;\n    rec->f40 = T_GET_WORD(w[10], rec->f46);\n", "reads `w[10]`"),
    case("alias/octal-unset", "body", False,
         "    s16 w[4];\n\n    w[3] = 1;\n    rec->f40 = T_GET_WORD(w[3], w[02]);\n", "reads `w[2]`"),          # fix review 4
    case("alias/octal-unset-2", "body", False,
         "    s16 w[4];\n\n    w[2] = 1;\n    rec->f40 = T_GET_WORD(w[2], w[03]);\n", "reads `w[3]`"),
    case("alias/octal-set", "body", True, "    s16 w[4];\n\n    w[03] = 1;\n    w[2] = 1;\n    rec->f40 = T_GET_WORD(w[3], w[2]);\n"),
    case("alias/octal-initializer", "body", True,
         "    s16 w[4];\n\n    w[3] = 1;\n    T_UNSET(w[02], 0);\n    rec->f40 = T_GET_WORD(w[03], w[2]);\n"),
    case("alias/variable-index", "body", False,
         "    s16 w[4];\n    s32 i = 2;\n\n    w[i] = 1;\n    rec->f40 = T_GET_WORD(w[2], rec->f46);\n", "cannot classify"),
    case("alias/whole-store-covers-members", "body", True, "    SVECTOR p;\n\n    p = h();\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n"),

    # address-taking vs bitwise operators: only a provably unary `&` takes an address
    case("addr/unary-call-argument", "body", True, "    SVECTOR p;\n\n    g(&p);\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n"),
    case("addr/unary-member", "body", True, "    TPair p;\n\n    g(&p.vy);\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n"),
    case("addr/unary-assignment", "body", True,
         "    TPair p;\n    s16 *q;\n\n    q = &p.vy;\n    g(q);\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n"),
    # fixed in m7-checkhard1, was: fix3 review 2 (devicelint 2597): a binary AND reads as an address taken
    case("addr/binary-and", "body", False,
         "    TPair p;\n\n    rec->f48 = rec->f44 & p.vy;\n    rec->f40 = T_GET_WORD(p.vy, rec->f46);\n", "`p.vy`"),
    # fixed in m7-checkhard1, was: fix3 review 2 (devicelint 2597): a binary AND reads as an address taken
    case("addr/binary-and-literal", "body", False,
         "    s32 v;\n\n    rec->f48 = 0xFF & v;\n" + G, "`v`"),
    # fixed in m7-checkhard1, was: fix3 review 2 (devicelint 2597): `(x) & v` is ambiguous (a cast or a binary AND): reported, not granted
    case("addr/binary-and-paren", "body", False,
         "    s32 v;\n\n    rec->f48 = (rec->f44) & v;\n" + G, "`v`"),
    case("addr/logical-and", "body", False,
         "    s32 v;\n\n    rec->f48 = rec->f44 && v;\n" + G, "`v`"),

    # macro edits beside the registered ones must not change the verdict
    case("edit/unrelated-macro-between-arms", "body", True, G,
         header=HDR.replace("#else\n", "#define UNRELATED(x) ((x) + 1)\n#else\n#define UNRELATED(x) ((x) + 2)\n")),
]


# --- the registry cases: the header adds the macro under test; the body calls only it ---------------------------------------------
def reg(id, valid, add, name, shows=None, gap=None, pp=None, call=None, cc=True, broken=()):
    return case(id, "registry", valid, f"    rec->f40 = {call or name + '(rec->f44)'};\n", shows, gap=gap, pp=pp,
                header=HDR + add, extra={"NAME": name}, cc=cc, broken=broken)


REGISTRY = [
    reg("reg/valid-two-arms", True,
        "/* ps1-split macros: T_OK (test) */\n#ifdef VERSION_PC\n#define T_OK(x) ((u32)(x))\n#else\n#define T_OK(x) (*(u32 *)&(x))\n#endif\n",
        "T_OK"),
    reg("edit/later-redefinition-undoes-the-split", False,
        "#undef T_GET_WORD\n#define T_GET_WORD(lo, hi) (*(u32 *)&(lo))\n", "T_GET_WORD", "identical arms",
        call="T_GET_WORD(rec->f44, rec->f46)"),
    reg("reg/wrapped-comment", True,
        "/* intro\n * ps1-split macros: T_WRAPPED,\n * T_GET_WORD (test) */\n#ifdef VERSION_PC\n#define T_WRAPPED(x) ((u32)(x))\n#else\n"
        "#define T_WRAPPED(x) (*(u32 *)&(x))\n#endif\n", "T_WRAPPED"),                              # r2 review 5
    reg("reg/identical-under-unrelated-ifdef", False,
        "/* ps1-split macros: T_SAME (test) */\n#ifdef OTHER\n#define T_SAME(x) (*(u32 *)&(x))\n#else\n#define T_SAME(x) (*(u32 *)&(x))\n#endif\n",
        "T_SAME", "identical arms"),                                                              # r2 review 4
    reg("reg/alias-of-identical", False,
        "/* ps1-split macros: T_SAME2, T_TO_SAME (test) */\n#ifdef OTHER\n#define T_SAME2(x) (*(u32 *)&(x))\n#else\n"
        "#define T_SAME2(x) (*(u32 *)&(x))\n#endif\n#define T_TO_SAME(x) T_SAME2(x)\n", "T_TO_SAME", "expands to the registered macro"),
    reg("reg/mutual-aliases", False, "/* ps1-split macros: T_A, T_B (test) */\n#define T_A(x) T_B(x)\n#define T_B(x) T_A(x)\n",
        "T_A", "expands to the registered macro T_B", cc=False),
    reg("reg/pc-only", False, "/* ps1-split macros: T_PC (test) */\n#ifdef VERSION_PC\n#define T_PC(x) (x)\n#endif\n", "T_PC",
        "no PS1 definition"),
    reg("reg/formatting-only", False,
        "/* ps1-split macros: T_FMT (test) */\n#ifdef VERSION_PC\n#define T_FMT(x) ( *(u32 *)&(x) )\n#else\n#define T_FMT(x) (*(u32 *)&(x))\n#endif\n",
        "T_FMT", "identical arms"),                                                               # fix review 1
    reg("reg/renamed-parameter", False,
        "/* ps1-split macros: T_CAST (test) */\n#ifdef VERSION_PC\n#define T_CAST(v) (*(u32 *)&(v))\n#else\n#define T_CAST(x) (*(u32 *)&(x))\n#endif\n",
        "T_CAST", "identical arms"),                                                              # fix2 review 3
    reg("reg/self-call", False, "/* ps1-split macros: T_SELF (test) */\n#define T_SELF(x) (T_SELF(x) + T_GET_WORD(x, x))\n", "T_SELF",
        "expands to the registered macro T_SELF", cc=False),                                                # fix review 2
    reg("reg/pc-only-cycle", False,
        "/* ps1-split macros: T_P, T_Q (test) */\n#ifdef VERSION_PC\n#define T_P(x) (T_Q(x) + 1)\n#define T_Q(x) (T_P(x) + 2)\n#else\n"
        "#define T_P(x) (*(u32 *)&(x))\n#define T_Q(x) (*(u16 *)&(x))\n#endif\n", "T_P", "PC arm expands to the registered macro T_Q", cc=False),
    reg("reg/object-like-bridge-cycle", False,
        "/* ps1-split macros: T_A, T_B (test) */\n#ifdef VERSION_PC\n#define BRIDGE T_B\n#define T_A(x) (BRIDGE(x) + 1)\n"
        "#define T_B(x) (T_A(x) + 2)\n#else\n#define T_A(x) (x)\n#define T_B(x) (x)\n#endif\n", "T_A",
        "PC arm expands to the registered macro T_B", pp={"pc": "T_A(rec->f44)"}, cc=False),                 # fix2 review 2
    reg("reg/alias-of-valid", False, "/* ps1-split macros: T_ALIAS (test) */\n#define T_ALIAS(lo) T_GET_WORD(lo, lo)\n", "T_ALIAS",
        "expands to the registered macro T_GET_WORD"),
    reg("reg/chain", False,
        "/* ps1-split macros: T_CHAIN (test) */\n#ifdef VERSION_PC\n#define T_CHAIN(x) (T_GET_WORD(x, x) + 1)\n#else\n"
        "#define T_CHAIN(x) (*(u32 *)&(x))\n#endif\n", "T_CHAIN", "PC arm expands to the registered macro T_GET_WORD"),
    reg("reg/object-like", False,
        "/* ps1-split macros: T_OBJ (test) */\n#ifdef VERSION_PC\n#define T_OBJ 1\n#else\n#define T_OBJ 2\n#endif\n", "T_OBJ",
        "no function-like definition", call="T_OBJ"),
    reg("reg/arity", False,
        "/* ps1-split macros: T_ARITY (test) */\n#ifdef VERSION_PC\n#define T_ARITY(x, y) (x)\n#else\n#define T_ARITY(x) (*(u32 *)&(x))\n#endif\n",
        "T_ARITY", "a different parameter list", cc=False, broken=("pc",)),
    reg("reg/literal-spaces", True,
        '/* ps1-split macros: T_LIT (test) */\n#ifdef VERSION_PC\n#define T_LIT(x) ((x) + sizeof("a b"))\n#else\n'
        '#define T_LIT(x) ((x) + sizeof("a  b"))\n#endif\n', "T_LIT"),                              # fix2 review 4
    reg("reg/literal-prefix", True,
        '/* ps1-split macros: T_LIT (test) */\n#define L\n#ifdef VERSION_PC\n#define T_LIT(x) ((x) + sizeof(L"abc"))\n#else\n'
        '#define T_LIT(x) ((x) + sizeof(L "abc"))\n#endif\n', "T_LIT"),
    # single-definition wrappers: the registered name must have its own two active definitions in its header (fix3 review 5)
    # fixed in m7-checkhard1, was: fix3 review 5 (fakematch 234): a single-definition wrapper around an unregistered split helper registers
    reg("wrap/single-definition", False,
        "#ifdef VERSION_PC\n#define HELPER(x) ((x) + 1)\n#else\n#define HELPER(x) ((x) + 2)\n#endif\n"
        "/* ps1-split macros: T_WRAP (test) */\n#define T_WRAP(x) HELPER(x)\n", "T_WRAP", "single-definition wrapper"),
    # fixed in m7-checkhard1, was: fix3 review 5 (fakematch 234): two identical own arms forward the split to a helper
    reg("wrap/forwarded-two-arms", False,
        "#ifdef VERSION_PC\n#define HELPER(x) ((x) + 1)\n#else\n#define HELPER(x) ((x) + 2)\n#endif\n"
        "/* ps1-split macros: T_FWD (test) */\n#ifdef VERSION_PC\n#define T_FWD(x) HELPER(x)\n#else\n#define T_FWD(x) HELPER(x)\n#endif\n",
        "T_FWD", "a forwarded split is refused"),
    reg("wrap/definition-in-another-header", False,
        "/* ps1-split macros: T_ELSEWHERE (test) */\n#include \"other.h\"\n", "T_ELSEWHERE", "T_ELSEWHERE"),
    reg("wrap/own-arms-call-helper", True,
        "#define HELPER(x) ((x) + 1)\n/* ps1-split macros: T_OWN (test) */\n#ifdef VERSION_PC\n#define T_OWN(x) HELPER(x)\n#else\n"
        "#define T_OWN(x) (*(u32 *)&(x))\n#endif\n", "T_OWN"),
    # token pasting (fix3 review 6): a registered arm, or a helper it reaches, that pastes an argument into a name
    # fixed in m7-checkhard1, was: fix3 review 6 (fakematch 244): a pasted name escapes the probe
    reg("paste/registered-arm", False,
        "/* ps1-split macros: T_PA (test) */\n#ifdef VERSION_PC\n#define T_PA(x) T_ ## x(0, 0)\n#else\n#define T_PA(x) (0)\n#endif\n",
        "T_PA", "token pasting (`##` in T_PA)", call="T_PA(GET_WORD)",
        pp={"pc": "((u32)(0) |"}),
    # fixed in m7-checkhard1, was: fix3 review 6 (fakematch 244): a pasted name through a helper escapes the probe
    reg("paste/helper", False,
        "#define PASTE(a, b) a ## b\n/* ps1-split macros: T_PH (test) */\n#ifdef VERSION_PC\n#define T_PH(x) PASTE(T_, x)(0, 0)\n#else\n"
        "#define T_PH(x) (0)\n#endif\n", "T_PH", "token pasting (`##` in PASTE)", call="T_PH(GET_WORD)"),
    reg("paste/stringify-only", True,
        "/* ps1-split macros: T_STR (test) */\n#ifdef VERSION_PC\n#define T_STR(x) ((x) + sizeof(#x))\n#else\n"
        "#define T_STR(x) (*(u32 *)&(x))\n#endif\n", "T_STR"),
]
REGISTRY_EXTRA = {"wrap/definition-in-another-header": {"include/other.h": "#ifdef VERSION_PC\n#define T_ELSEWHERE(x) (x)\n#else\n"
                                                                            "#define T_ELSEWHERE(x) (*(u32 *)&(x))\n#endif\n"}}


# --- the scoped cases: PL_BASE_FROM_F09 is ruled for st05 St05_finish_title_player_handoff alone ----------------------------------------------------------
def scoped(id, valid, text, shows=None, gap=None, path="src/ovl/st06/area_spawns_and_city_hall_scenes.c", pp=None):
    return case(id, "scoped", valid, text, shows, gap=gap, path=path, pp=pp)


RULED = "void St05_finish_title_player_handoff(u8 *pl, u8 *b) {\n    g(PL_BASE_FROM_F09(pl, b));\n}\n"
SCOPED = [
    scoped("scope/ruled-function", True, RULED, path="src/ovl/st05/title_intro_raid_scenes.c"),
    scoped("scope/ruled-name-wrong-overlay", False, RULED, "St05_finish_title_player_handoff: uses PL_BASE_FROM_F09", path="src/ovl/st02/opening_flight_scene.c"),
    scoped("scope/retired-name", False, RULED.replace("St05_finish_title_player_handoff", "func_80101420"), "func_80101420: uses PL_BASE_FROM_F09", path="src/ovl/st05/title_intro_raid_scenes.c"),
    scoped("scope/other-function", False, "void other(u8 *pl, u8 *b) {\n    g(PL_BASE_FROM_F09(pl, b));\n}\n", "other: uses PL_BASE_FROM_F09"),
    scoped("scope/wrapper", False, "#define OTHER(p, q) PL_BASE_FROM_F09(p, q)\nvoid other(void) {\n    g(OTHER(0, 0));\n}\n",
           "macro OTHER's replacement list uses PL_BASE_FROM_F09"),                                 # ps1split2fix review 3
    scoped("scope/wrapper-continued", False, "#define OTHER \\\n    PL_BASE_FROM_F09\n", "macro OTHER's replacement list"),
    scoped("scope/comment-mention", True, "/* #define W PL_BASE_FROM_F09(1, 2) */\n// PL_BASE_FROM_F09\n"),
    scoped("scope/definition-elsewhere", False, "#define PL_BASE_FROM_F09(a, b) (a)\n",
           "defines PL_BASE_FROM_F09 outside its registered header include/plwork.h"),
    # C preprocessing rules for the wrapper scan (ps1split2fix2 review 1, t173)
    # fixed in m7-checkhard1, was: ps1split2fix2 review 1 (fakematch 354): `//` inside a string literal starts a comment
    scoped("scope/string-with-slashes", False,
           '#define OTHER(p, q) ((void)"https://example.invalid", PL_BASE_FROM_F09(p, q))\n', "macro OTHER's replacement list"),
    # fixed in m7-checkhard1, was: ps1split2fix2 review 1 (fakematch 354): a block comment across lines ends the directive early
    scoped("scope/block-comment-across-lines", False,
           "#define OTHER(p, q) /* a\n   b */ PL_BASE_FROM_F09(p, q)\nvoid use(void) {\n    g(OTHER(1, 0));\n}\n",
           "macro OTHER's replacement list",
           pp={"pc": "g(((void)(0), (u8 *)(1)))"}),
    # fixed in m7-checkhard1, was: ps1split2fix2 review 1 (fakematch 354): a `//` comment ending in a backslash swallows the next line
    scoped("scope/line-comment-continued", True, "// a note \\\n#define W PL_BASE_FROM_F09(1, 2)\n#ifdef W\n#error W\n#endif\nint z;\n"),
    # fixed in m7-checkhard1, was: ps1split2fix2 review 1 (fakematch 354, 380): a name split by a backslash-newline escapes the scan
    scoped("scope/name-split-by-splice", False,
           "#define OTHER(p, q) PL_BASE_\\\nFROM_F09(p, q)\nvoid use(void) {\n    g(OTHER(1, 0));\n}\n", "macro OTHER's replacement list",
           pp={"pc": "g(((void)(0), (u8 *)(1)))"}),
    # m7-checkhard3 (checkhard1 r1 review 4): the other directive introducers
    scoped("scope/digraph-define", False, "%:define OTHER(p, q) PL_BASE_FROM_F09(p, q)\nvoid use(void) {\n    g(OTHER(1, 0));\n}\n",
           "text.c:25: macro OTHER's replacement list", pp={"pc": "g(((void)(0), (u8 *)(1)))"}),
    scoped("scope/form-feed-define", False, "\f#define OTHER(p, q) PL_BASE_FROM_F09(p, q)\nvoid use(void) {\n    g(OTHER(1, 0));\n}\n",
           "text.c:25: macro OTHER's replacement list", pp={"pc": "g(((void)(0), (u8 *)(1)))"}),
    scoped("scope/define-spacing", False, "  #  define\tOTHER(p, q) PL_BASE_FROM_F09(p, q)\n", "macro OTHER's replacement list"),
    # fixed in m7-checkhard1, was: ps1split2fix2 review 1 (fakematch 380): the whole-word prefilter misses a name split by a backslash-newline
    scoped("scope/function-split-by-splice", False, "void other(u8 *pl, u8 *b) {\n    g(PL_BASE_\\\nFROM_F09(pl, b));\n}\n",
           "other: uses PL_BASE_FROM_F09"),
]


ALL = BODY + REGISTRY + SCOPED


def _git(cwd, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=cwd, check=True, capture_output=True,
                          text=True).stdout


def _files(c, request_id):
    """{path: text} of a case's repository."""
    files = {"include/split.h": c["header"], "include/plwork.h": PLWORK,
             "src/pc/functest/main.c": "} tests[] = {\n" + f'    {{"st05_{c["func"]}", functest_st05_{c["func"]}}},\n'}
    for p, t in REGISTRY_EXTRA.get(request_id, {}).items():
        files[p] = t
    if c["kind"] in ("body", "registry"):
        files[c["path"]] = (PROLOGUE + c["extra"].get("PREPEND", "") + MARK + f"void {c['func']}({c['extra'].get('PARAMS', 'StgRec *rec')}) {{\n" + c["src"] + "}\n"
                            + c["extra"].get("APPEND", ""))
    else:
        files[c["path"]] = PROLOGUE.replace('#include "split.h"', '#include "plwork.h"') + c["src"]
    return files


def _write(root, files):
    for p, t in files.items():
        (root / p).parent.mkdir(parents=True, exist_ok=True)
        (root / p).write_text(t)


def _cpp(root, mode, path, flags=("-E",)):
    cmd = fakematch._cpp_cmd(str(root / "include"), mode)
    if mode == "ps1" and "-fsyntax-only" in flags:
        return None
    return subprocess.run([*cmd, *flags, str(root / path)], capture_output=True, text=True, stdin=subprocess.DEVNULL)


def _run(tool, root, *args):
    return subprocess.run([sys.executable, str(tool), *args], cwd=root, capture_output=True, text=True, stdin=subprocess.DEVNULL)


@pytest.mark.parametrize("c", ALL)
def test_split_matrix(c, tmp_path, request):
    rid = request.node.callspec.id
    files = _files(c, rid)
    _write(tmp_path, files)
    src = c["path"]
    # both preprocessors take the case (header and C file), and the PC compiler takes its C
    for mode in ("ps1", "pc"):
        r = _cpp(tmp_path, mode, "include/split.h")
        assert r.returncode == 0, (mode, r.stderr)
        if mode in c["broken"]:
            continue
        r = _cpp(tmp_path, mode, src)
        assert r.returncode == 0, (mode, r.stderr)
        if mode in c["pp"]:
            flat = " ".join(r.stdout.split())
            assert c["pp"][mode] in flat, (mode, flat[-400:])
    r = c["cc"] and subprocess.run(["gcc", "-fsyntax-only", "-w", "-I", str(tmp_path / "include"), "-DVERSION_PC", "-DNON_MATCHING",
                        str(tmp_path / src)], capture_output=True, text=True)
    assert not r or r.returncode == 0, r.stderr
    _git(tmp_path, "init", "-q")
    _git(tmp_path, "add", ".")
    _git(tmp_path, "commit", "-qm", "case")
    if not c["gap"]:
        return _verdict(c, tmp_path)
    # a carried gap: strict expected failure of the tools' verdict only (the fixture checks above must pass)
    try:
        _verdict(c, tmp_path)
    except AssertionError:
        pytest.xfail(c["gap"])
    pytest.fail(f"[XPASS(strict)] {c['gap']}: the gap is fixed, drop its `gap=`")


def _verdict(c, tmp_path):
    fm = _run(FAKEMATCH, tmp_path, "--check", "src")
    found = fm.stdout
    if c["valid"]:
        assert fm.returncode == 0, found + fm.stderr
    else:
        assert fm.returncode == 1 and c["shows"] in found, found + fm.stderr
    if c["kind"] == "scoped":
        return                                  # devicelint has no scope rule
    dl = _run(DEVICELINT, tmp_path, "--tree", "src")
    d17 = [l for l in dl.stdout.splitlines() if "D17" in l]
    # the process result too (m7-checkhard3, checkhard1 r1 review 5): a crash before any finding is printed is no clean result.
    # devicelint ends with its count line and exits 0 with no finding, 1 with findings (a valid case may hold other rules' findings,
    # never a D17 one); a case expected to show a D17 finding must exit 1
    done = re.search(r"^devicelint --tree: (\d+) finding\(s\)", dl.stderr, re.M)
    expect = 1 if not c["valid"] or (done and int(done[1])) else 0
    assert done and dl.returncode == expect, f"devicelint exit {dl.returncode} (expected {expect})\n{dl.stdout}{dl.stderr}"
    if c["kind"] == "registry":
        # an invalid registered macro is no split macro: a body that calls only it calls none
        if c["valid"]:
            assert d17 == [], dl.stdout
        else:
            assert any("calls no ps1-split macro" in l for l in d17), dl.stdout
        return
    if c["valid"]:
        assert d17 == [], dl.stdout
    else:
        assert any(c["shows"] in l for l in d17), dl.stdout


# --- the range cases (t173, ps1split2fix2 review 2): the scoped macro's home comes from the reviewed revision -----------------------
def _range_repo(tmp_path, committed, worktree):
    _write(tmp_path, {"include/split.h": HDR, "src/pc/functest/main.c": "} tests[] = {\n", "src/ovl/st05/title_intro_raid_scenes.c": RULED})
    _write(tmp_path, committed)
    _git(tmp_path, "init", "-q")
    _git(tmp_path, "add", ".")
    _git(tmp_path, "commit", "-qm", "base", "--allow-empty")
    _git(tmp_path, "commit", "-qm", "head", "--allow-empty")
    _write(tmp_path, worktree)
    return _run(FAKEMATCH, tmp_path, "--check", "--range", "HEAD~1", "src")


# fixed in m7-checkhard1, was: ps1split2fix2 review 2 (fakematch 376): the home is read from the working tree
def test_split_matrix_range_home_from_the_reviewed_revision_moved_in_worktree(tmp_path):
    # committed: registered and defined in include/plwork.h; working tree: the registration moved to include/new.h
    r = _range_repo(tmp_path, {"include/plwork.h": PLWORK},
                    {"include/plwork.h": PLWORK.replace("ps1-split macros: PL_BASE_FROM_F09", "moved"),
                     "include/new.h": PLWORK})
    assert r.returncode == 0, r.stdout + r.stderr


# fixed in m7-checkhard1, was: ps1split2fix2 review 2 (fakematch 376): the home is read from the working tree
def test_split_matrix_range_home_from_the_reviewed_revision_registered_only_in_worktree(tmp_path):
    # committed: plwork.h registers it, other.h defines it again (a finding); the working tree registers it in other.h instead
    other = "#define PL_BASE_FROM_F09(a, b) (a)\n"
    r = _range_repo(tmp_path, {"include/plwork.h": PLWORK, "include/other.h": other},
                    {"include/plwork.h": "/* gone */\n", "include/other.h": PLWORK})
    assert r.returncode == 1 and "include/other.h:1: defines PL_BASE_FROM_F09 outside its registered header include/plwork.h" \
        in r.stdout, r.stdout + r.stderr


def test_split_matrix_range_home_control(tmp_path):
    r = _range_repo(tmp_path, {"include/plwork.h": PLWORK}, {})
    assert r.returncode == 0, r.stdout + r.stderr


def test_split_matrix_verdict_fails_on_a_devicelint_crash(tmp_path, monkeypatch):
    """m7-checkhard3 (checkhard1 r1 review 5): a devicelint that crashes before printing anything fails a valid case's verdict."""
    crash = tmp_path / "crash.py"
    crash.write_text("import sys\nsys.stderr.write('Traceback: boom\\n')\nsys.exit(2)\n")
    c = next(p.values[0] for p in BODY if p.id == "cast/macro-form")
    repo = tmp_path / "repo"
    _write(repo, _files(c, "cast/macro-form"))
    _git(repo, "init", "-q")
    _git(repo, "add", ".")
    _git(repo, "commit", "-qm", "case")
    _verdict(c, repo)                                   # the real devicelint: clean
    monkeypatch.setattr(sys.modules[__name__], "DEVICELINT", crash)
    with pytest.raises(AssertionError, match="devicelint exit 2"):
        _verdict(c, repo)


def test_split_matrix_has_paired_cases():
    # every category holds at least one valid and one invalid case
    cats = {}
    for p in ALL:
        cats.setdefault(p.id.split("/")[0], set()).add(p.values[0]["valid"])
    assert all(v == {True, False} for v in cats.values()), cats
    assert shutil.which("gcc")

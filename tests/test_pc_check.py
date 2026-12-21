"""tools/pc/pc_check.py, the extern-ptr / addr / otmask lint of `make pc-check`, on scratch trees written here
(`--lint-only`: no compile, no build, no game data): the extern-ptr rule on the preprocessed unit (tags and typedef
names apart, scope per translation unit, inline aggregates, function declarations and function typedefs versus
function-pointer objects, one pointer status per typedef declarator), its neighbours (arrays of pointers,
qualifiers, unions, several declarators, nested structs through typedefs, block-scope externs, headers, `#if 0`),
the literal rules, and the acknowledged-list semantics (a new site fails, a removed one is a note, `--update`)."""
import shutil
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import pc_check  # noqa: E402

pytestmark = pytest.mark.skipif(shutil.which("gcc") is None, reason="needs the host gcc")

EMPTY_ACK = "rules: {}\n"


def make_tree(tmp_path, files, ack=EMPTY_ACK, native="externs: {}\n"):
    """A scratch tree: `files` maps a repo-relative path to its text (a bare name is src/main/<name>)."""
    for name, text in files.items():
        path = tmp_path / (name if "/" in name else f"src/main/{name}")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
    (tmp_path / "config").mkdir(exist_ok=True)
    (tmp_path / "config" / "pc_lint_acknowledged.yaml").write_text(ack)
    (tmp_path / "config" / "pc_native_data.yaml").write_text(native)
    (tmp_path / "include").mkdir(exist_ok=True)
    return tmp_path


def run(tmp_path, capsys, *args):
    code = pc_check.main(["--root", str(tmp_path), "--lint-only", *args])
    cap = capsys.readouterr()
    return code, cap.out, cap.err


def extern_names(out):
    """The names reported by extern-ptr findings in `out`, in order."""
    return [line.split("'")[1] for line in out.splitlines() if "[extern-ptr" in line]


def bounds_keys(out):
    """The keys reported by extern-bounds findings in `out`, in order."""
    return [line.split("'")[1] for line in out.splitlines() if "[extern-bounds" in line]


def check_bounds(tmp_path, capsys, text, **kw):
    """(exit code, extern-bounds keys reported) for one file `a.c` holding `text`."""
    make_tree(tmp_path, {"a.c": text}, **kw)
    code, out, err = run(tmp_path, capsys)
    assert code in (0, 1), err + out
    return code, bounds_keys(out)


def check(tmp_path, capsys, text, **kw):
    """(exit code, extern-ptr names reported) for one file `a.c` holding `text`."""
    make_tree(tmp_path, {"a.c": text}, **kw)
    code, out, err = run(tmp_path, capsys)
    assert code in (0, 1), err + out
    return code, extern_names(out)


# --- review finding 1: tag and typedef namespaces ---------------------------------------------------------

@pytest.mark.parametrize("text", [
    "typedef struct Node Node;\nstruct Node { int *p; };\nextern Node nodes[4];\n",
    "struct Node { int *p; };\ntypedef struct Node Node;\nextern Node nodes[4];\n",
    "typedef struct Node Node;\nstruct Node { int *p; };\nstruct Outer { int n; Node link; };\nextern struct Outer o;\n",
    "typedef struct Node Node;\nstruct Node { int *p; };\ntypedef struct { Node a; } Wrap;\ntypedef Wrap Wrap2;\n"
    "extern Wrap2 w;\n",
])
def test_same_named_typedef_keeps_the_struct_pointer(tmp_path, capsys, text):
    code, names = check(tmp_path, capsys, text)
    assert code == 1 and len(names) == 1


def test_same_named_typedef_without_pointer_is_clean(tmp_path, capsys):
    code, names = check(tmp_path, capsys, "typedef struct Node Node;\nstruct Node { int v; };\nextern Node n;\n")
    assert (code, names) == (0, [])


# --- review finding 2: types are per translation unit -----------------------------------------------------

@pytest.mark.parametrize("with_ptr, without_ptr", [("a.c", "b.c"), ("b.c", "a.c")])
def test_same_tag_in_two_units_does_not_cross(tmp_path, capsys, with_ptr, without_ptr):
    make_tree(tmp_path, {
        with_ptr: "struct State { int *p; };\nextern struct State x;\n",
        without_ptr: "struct State { int value; };\nextern struct State y;\n",
    })
    code, out, _ = run(tmp_path, capsys)
    assert code == 1
    assert extern_names(out) == ["x"]
    assert out.count(f"src/main/{with_ptr}:") == 1 and f"src/main/{without_ptr}:" not in out


def test_typedef_in_two_units_does_not_cross(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "typedef int *T;\nextern T x;\n", "b.c": "typedef int T;\nextern T y;\n"})
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and extern_names(out) == ["x"]


# --- review finding 3: inline aggregates ------------------------------------------------------------------

@pytest.mark.parametrize("text", [
    "extern struct { int *p; } x;\n",
    "extern struct Tagged { int *p; } x;\n",
    "extern union { int v; char *s; } x;\n",
    "extern struct { struct { int *p; } in; int v; } x;\n",
    "extern struct { int n; } a, b;\nextern struct { int *p; } x;\n",
])
def test_inline_aggregate_is_examined(tmp_path, capsys, text):
    code, names = check(tmp_path, capsys, text)
    assert code == 1 and names == ["x"]


def test_inline_aggregate_without_pointer_is_clean(tmp_path, capsys):
    code, names = check(tmp_path, capsys, "extern struct { int a; unsigned char b[4]; } x;\n")
    assert (code, names) == (0, [])


# --- review finding 4: function declarations versus function-pointer objects ------------------------------

@pytest.mark.parametrize("text", [
    "extern void visit(void (*cb)(int));\n",
    "extern int run(int *p, char **argv);\n",
    "typedef void Cb(int *p);\nextern Cb visit;\n",
    "typedef int *Make(void);\nextern Make make;\n",
    "extern int *getp(void);\n",
    "extern void (*get(void))(int);\n",
])
def test_function_declarations_are_not_data(tmp_path, capsys, text):
    code, names = check(tmp_path, capsys, text)
    assert (code, names) == (0, [])


@pytest.mark.parametrize("text, name", [
    ("extern void (*cb)(int);\n", "cb"),
    ("extern void (*cbs[4])(void);\n", "cbs"),
    ("typedef void Cb(int);\nextern Cb *cb;\n", "cb"),
    ("typedef void (*Fn)(void);\nextern Fn table[8];\n", "table"),
    ("struct Ops { void (*go)(void); };\nextern struct Ops ops;\n", "ops"),
])
def test_function_pointer_objects_are_data(tmp_path, capsys, text, name):
    code, names = check(tmp_path, capsys, text)
    assert code == 1 and names == [name]


# --- review finding 5: a typedef's declarators are independent --------------------------------------------

def test_typedef_declarators_have_their_own_pointer_status(tmp_path, capsys):
    code, names = check(tmp_path, capsys,
                        "typedef int *Ptr, Scalar;\nextern Ptr p;\nextern Scalar count;\nextern Scalar counts[4];\n")
    assert code == 1 and names == ["p"]


def test_typedef_declarators_of_a_struct(tmp_path, capsys):
    code, names = check(tmp_path, capsys,
                        "typedef struct { int v; } Plain, PlainArr[2];\ntypedef struct { int *p; } Holder, *HolderP;\n"
                        "extern Plain a;\nextern PlainArr b;\nextern Holder c;\nextern HolderP d;\n")
    assert code == 1 and names == ["c", "d"]


def test_typedef_chain_through_alias(tmp_path, capsys):
    code, names = check(tmp_path, capsys,
                        "typedef int *Ptr, Scalar;\ntypedef Ptr Ptr2;\ntypedef Scalar Scalar2;\n"
                        "extern Ptr2 p;\nextern Scalar2 s;\n")
    assert code == 1 and names == ["p"]


# --- review r2 finding 1: block-scope externs resolve in their own lexical scope ----------------------------

@pytest.mark.parametrize("text, expected", [
    # a local typedef / tag that carries a pointer
    ("void f(void) { typedef int *P; extern P x; }\n", ["x"]),
    ("void f(void) { struct S { int *p; }; extern struct S x; }\n", ["x"]),
    ("void f(void) { typedef struct { int *p; } H; extern H x[2]; }\n", ["x"]),
    ("void f(void) { { typedef int *P; { extern P x; } } }\n", ["x"]),
    ("void f(int n) { typedef int *P; extern P x; }\nvoid g(void) { extern int y; }\n", ["x"]),
    # a local typedef / tag without one
    ("void f(void) { typedef int N; extern N x; }\n", []),
    ("void f(void) { struct S { int v; }; extern struct S x; }\n", []),
    # shadowing, typedef names: both directions
    ("typedef int *T;\nvoid f(void) { typedef int T; extern T x; }\n", []),
    ("typedef int T;\nvoid f(void) { typedef int *T; extern T x; }\n", ["x"]),
    ("typedef int *T;\nextern T before;\nvoid f(void) { typedef int T; extern T x; }\nextern T after;\n",
     ["before", "after"]),
    ("typedef int *T;\nvoid f(void) { int T; extern int y; }\nextern T z;\n", ["z"]),
    ("typedef int *T;\nvoid f(void) { extern T x; typedef int T; extern T y; }\n", ["x"]),
    ("typedef int *T;\nvoid f(int T) { extern int y; }\n", []),
    # shadowing, tags: both directions
    ("struct S { int *p; };\nvoid f(void) { struct S { int v; }; extern struct S x; }\nextern struct S y;\n", ["y"]),
    ("struct S { int v; };\nvoid f(void) { struct S { int *p; }; extern struct S x; }\nextern struct S y;\n", ["x"]),
    # review r3: a redundant forward declaration keeps the completed tag of its own scope, but an inner one shadows
    ("struct S { int *p; };\nstruct S;\nextern struct S x;\n", ["x"]),
    ("union U { int *p; };\nunion U;\nextern union U x;\n", ["x"]),
    ("struct S;\nstruct S { int *p; };\nstruct S;\nextern struct S x;\n", ["x"]),
    ("void f(void) { struct S { int *p; }; struct S; extern struct S x; }\n", ["x"]),
    ("struct S { int *p; };\nvoid f(void) { struct S; extern struct S x; }\nextern struct S y;\n", ["y"]),
    ("struct S { int v; };\nvoid f(void) { struct S { int *p; }; struct S; extern struct S x; }\n", ["x"]),
    # a local type refers to the scope where it was declared, not where it is used
    ("typedef int *T;\nvoid f(void) { typedef T U; { typedef int T; extern U x; extern T y; } }\n", ["x"]),
    ("typedef int T;\nvoid f(void) { typedef T U; { typedef int *T; extern U x; extern T y; } }\n", ["y"]),
    ("struct S { int *p; };\nvoid f(void) { typedef struct S A; { struct S { int v; }; extern A x; } }\n", ["x"]),
    ("struct S { int v; };\nvoid f(void) { typedef struct S A; { struct S { int *p; }; extern A x; } }\n", []),
    # a local function typedef is not data, a local pointer to one is
    ("void f(void) { typedef void Cb(int *p); extern Cb visit; }\n", []),
    ("void f(void) { typedef void Cb(int *p); extern Cb *visit; }\n", ["visit"]),
    ("typedef int *Cb;\nvoid f(void) { typedef void Cb(int); extern Cb visit; }\n", []),
    ("typedef void Cb(int);\nvoid f(void) { typedef int *Cb; extern Cb visit; }\n", ["visit"]),
    # a block's types end with the block
    ("void f(void) { typedef int *P; }\ntypedef int P;\nextern P x;\n", []),
    ("void f(void) { struct S { int *p; }; }\nstruct S { int v; };\nextern struct S x;\n", []),
    # a tag declared in a function's parameters, and a type declared in a for body
    ("void f(struct Q { int *p; } *q) { extern int ok; }\nextern int z;\n", []),
    ("void f(void) { for (;;) { typedef int *P; extern P x; } }\n", ["x"]),
])
def test_block_scope_externs_resolve_in_their_scope(tmp_path, capsys, text, expected):
    code, names = check(tmp_path, capsys, text)
    assert names == expected
    assert code == (1 if expected else 0)


# --- review r2 finding 2: va_list ----------------------------------------------------------------------------

def test_va_list_object_is_a_pointer_holder(tmp_path, capsys):
    code, names = check(tmp_path, capsys, "#include <stdarg.h>\nextern va_list args;\n")
    assert code == 1 and names == ["args"]


@pytest.mark.parametrize("text, expected", [
    ("#include <stdarg.h>\nextern va_list args[2];\n", ["args"]),
    ("#include <stdarg.h>\nstruct L { int n; va_list ap; };\nextern struct L l;\n", ["l"]),
    ("#include <stdarg.h>\nextern struct { va_list ap; } inline_l;\n", ["inline_l"]),
    ("#include <stdarg.h>\ntypedef va_list Args;\nextern Args a;\n", ["a"]),
    ("extern __builtin_va_list raw;\n", ["raw"]),
    ("#include <stdarg.h>\nextern void vlog(const char *fmt, va_list ap);\nextern int count(va_list);\n", []),
    ("#include <stdarg.h>\ntypedef void Sink(va_list ap);\nextern Sink sink;\n", []),
    ("#include <stdarg.h>\nvoid f(va_list ap) { extern int fine; }\n", []),
    ("#include <stdarg.h>\nvoid f(void) { extern va_list local; }\n", ["local"]),
])
def test_va_list_neighbours(tmp_path, capsys, text, expected):
    code, names = check(tmp_path, capsys, text)
    assert names == expected
    assert code == (1 if expected else 0)


# --- review r2 finding 3: a site is a declaration, not a line ------------------------------------------------

ACK_P1 = "rules:\n  extern-ptr:\n    src/main/a.c: {\"p\": 1}\n"
ACK_P2 = "rules:\n  extern-ptr:\n    src/main/a.c: {\"p\": 2}\n"


def test_two_declarations_on_one_line_count_twice(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "extern int *p; extern int *p;\n"}, ack=ACK_P1)
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and extern_names(out) == ["p"] and "2 sites, 1 acknowledged" in out
    assert out.count("src/main/a.c:1:") == 1


@pytest.mark.parametrize("text", [
    "extern int *p; extern int *p;\n",
    "extern int *p;\nextern int *p;\n",
    "\n\nextern int *p;\n\nextern int *p;\n",
])
def test_moving_declarations_keeps_the_count(tmp_path, capsys, text):
    make_tree(tmp_path, {"a.c": text}, ack=ACK_P2)
    code, out, _ = run(tmp_path, capsys)
    assert code == 0 and "2 sites acknowledged" in out


def test_same_line_declaration_in_a_header_counts_each_once_across_units(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": '#include "h.h"\n', "b.c": '#include "h.h"\n', "c.c": '#include "h.h"\n',
                         "include/h.h": "extern int *p; extern int *p;\nextern int *q;\n"})
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and extern_names(out) == ["p", "p", "q"]
    assert "3 new lint sites" in out


def test_header_declarations_acknowledged_once_pass_in_many_units(tmp_path, capsys):
    ack = "rules:\n  extern-ptr:\n    include/h.h: {\"p\": 2}\n"
    make_tree(tmp_path, {"a.c": '#include "h.h"\n', "b.c": '#include "h.h"\n',
                         "include/h.h": "extern int *p;\nextern int *p;\n"}, ack=ack)
    code, out, _ = run(tmp_path, capsys)
    assert code == 0 and "2 sites acknowledged" in out


def test_macro_that_differs_per_unit_does_not_double_count(tmp_path, capsys):
    """Columns of a macro-expanded line differ between units; a declaration's identity must not."""
    make_tree(tmp_path, {"a.c": '#define PAD\n#include "h.h"\n', "b.c": '#define PAD /* long long */ unsigned long long x;\n'
                         '#include "h.h"\n', "include/h.h": "PAD extern int *p;\n"})
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and extern_names(out) == ["p"] and out.count("[extern-ptr") == 1


# --- neighbours ---------------------------------------------------------------------------------------------

@pytest.mark.parametrize("text, expected", [
    ("extern int *tbl[4];\n", ["tbl"]),
    ("extern const char *names[];\n", ["names"]),
    ("extern int *const cp;\n", ["cp"]),
    ("extern volatile int *vp;\n", ["vp"]),
    ("extern const volatile int cv;\nextern const int table[4];\n", []),
    ("extern char **argv2;\n", ["argv2"]),
    ("union U { int v; int *p; };\nextern union U u;\n", ["u"]),
    ("union U { int v; short s; };\nextern union U u;\n", []),
    ("extern int a, *b, c[2], d;\n", ["b"]),
    ("extern int *a, b, *c;\n", ["a", "c"]),
    ("struct In { int *p; };\nstruct Out { int n; struct In in[2]; };\nextern struct Out o;\n", ["o"]),
    ("struct In { int n; };\nstruct Out { struct In in; int v; };\nextern struct Out o[3];\n", []),
    ("struct S;\nextern struct S *ps;\n", ["ps"]),
    ("struct S;\nextern struct S s;\n", []),
    ("enum E { A, B };\nextern enum E e;\n", []),
    ("typedef unsigned char u8;\ntypedef unsigned int u32;\nextern u8 buf[16];\nextern u32 word;\n", []),
    ("void f(void) { extern int *loc; }\n", ["loc"]),
    ("void f(void) { extern int fine; }\n", []),
    ("struct L { struct L *next; int v; };\nextern struct L head;\n", ["head"]),
    ("#if 0\nextern int *dead;\n#endif\nextern int live;\n", []),
    ("/* extern int *c; */\nextern int ok; /* extern char *d; */\n", []),
    ("extern int ok;\nint *definition;\nstatic int *local;\n", []),
])
def test_neighbours(tmp_path, capsys, text, expected):
    code, names = check(tmp_path, capsys, text)
    assert names == expected
    assert code == (1 if expected else 0)


def test_finding_is_reported_at_the_source_line(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": '#include "h.h"\n\nint x;\nextern int *late;\n',
                         "include/h.h": "/* one */\n\nextern char *from_header;\n"})
    code, out, _ = run(tmp_path, capsys)
    assert code == 1
    lines = [l for l in out.splitlines() if "[extern-ptr" in l]
    assert any(l.startswith("include/h.h:3: ") and "'from_header'" in l for l in lines)
    assert any(l.startswith("src/main/a.c:4: ") and "'late'" in l for l in lines)


def test_header_is_counted_once_however_many_units_include_it(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": '#include "h.h"\n', "b.c": '#include "h.h"\n', "include/h.h": "extern int *p;\n"})
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and extern_names(out) == ["p"]
    assert out.count("[extern-ptr") == 1 and "1 new lint sites" in out


def test_forward_declaration_in_a_later_header_keeps_the_definition(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": '#include "a.h"\n#include "b.h"\nextern struct S x;\n',
                         "include/a.h": "struct S { int *p; };\n", "include/b.h": "struct S;\n"})
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and extern_names(out) == ["x"]


def test_header_no_unit_includes_is_still_checked(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "int x;\n", "include/lonely.h": "extern char *lonely;\n"})
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and extern_names(out) == ["lonely"]
    assert out.startswith("include/lonely.h:1: ")


def test_lonely_header_uses_common_h_when_there_is_one(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "int x;\n", "include/common.h": "typedef unsigned int u32;\n",
                         "include/lonely.h": "extern u32 *lonely;\n"})
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and extern_names(out) == ["lonely"]


def test_native_list_exempts_a_name(tmp_path, capsys):
    code, names = check(tmp_path, capsys, "extern int *p;\nextern int *q;\n", native="externs:\n  p: defined in src/pc/\n")
    assert code == 1 and names == ["q"]


def test_unparsable_unit_is_an_error_not_a_pass(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "this is not C at all {{{\n"})
    code, _, err = run(tmp_path, capsys)
    assert code == 2 and "a.c" in err



def test_unparsable_unit_in_the_process_pool_is_an_error(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "this is not C at all {{{\n", "b.c": "int x;\n", "c.c": "int y;\n"})
    code, _, err = run(tmp_path, capsys, "-j", "2")
    assert code == 2 and "a.c" in err


# --- m7-xdeclall3: the parse cache (build/pc_check_cache.json, keyed by the preprocessed text) --------------

def _cached_tree(tmp_path):
    make_tree(tmp_path, {"a.c": '#include "h.h"\n', "b.c": '#include "h.h"\nextern int *own;\n',
                         "include/h.h": "extern int *p;\n"})
    (tmp_path / "build").mkdir()
    return tmp_path / pc_check.CACHE_FILE


def test_cache_warm_run_matches_and_a_header_edit_misses(tmp_path, capsys):
    cache = _cached_tree(tmp_path)
    cold = run(tmp_path, capsys)
    assert cold[0] == 1 and extern_names(cold[1]) == ["p", "own"] and cache.is_file()
    assert run(tmp_path, capsys) == cold                             # warm: every unit from the cache
    (tmp_path / "include/h.h").write_text("extern int *q;\n")      # both units' text changes: both miss
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and extern_names(out) == ["q", "own"]


def test_cache_hit_is_what_the_run_reports(tmp_path, capsys):
    import json
    cache = _cached_tree(tmp_path)
    run(tmp_path, capsys)
    data = json.loads(cache.read_text())
    cache.write_text(json.dumps({k: [["src/main/a.c", "planted", 1, 0]] for k in data}))
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and extern_names(out) == ["planted"]             # the hit was used, not parsed again


def test_no_build_directory_no_cache(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "extern int *p;\n", "b.c": "int x;\n"})
    assert run(tmp_path, capsys)[0] == 1 and not (tmp_path / "build").exists()


def test_cache_key_covers_the_text_the_root_and_the_tool():
    root = Path("/r")
    assert pc_check.cache_key(root, "int x;") == pc_check.cache_key(root, "int x;")
    assert pc_check.cache_key(root, "int x;") != pc_check.cache_key(root, "int y;")
    assert pc_check.cache_key(root, "int x;") != pc_check.cache_key(Path("/s"), "int x;")
    assert len(pc_check.cache_salt()) == 64                          # this file and the parser's version

# --- the literal rules --------------------------------------------------------------------------------------

def test_literal_rules(tmp_path, capsys):
    make_tree(tmp_path, {
        "a.c": "int a = 0x800B51B0;\nint b = 0x1F800010;\nint c = x & 0xFFFFFF;\nint d = x | 0xFF000000;\n"
               "/* 0x800B51B0 */ char *s = \"0x800B51B0\"; // 0xFFFFFF\nint e = 0x80;\nint f = 0xFFFFFFFF;\n",
        "include/memmap.h": "#define A 0x800B51B0\n",
        "include/psyq/libgpu.h": "#define M 0xFFFFFF\n",
    })
    code, out, _ = run(tmp_path, capsys)
    assert code == 1
    flagged = [l.split(": ")[0] for l in out.splitlines() if "[addr" in l or "[otmask" in l]
    assert flagged == ["src/main/a.c:1", "src/main/a.c:2", "src/main/a.c:3", "src/main/a.c:4"]


# --- the acknowledged list -------------------------------------------------------------------------------------

ACK_ONE = "rules:\n  extern-ptr:\n    src/main/a.c: {\"p\": 1}\n"


def test_acknowledged_site_passes_and_moves_freely(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "\n\n\nextern int *p;\n"}, ack=ACK_ONE)
    code, out, _ = run(tmp_path, capsys)
    assert code == 0 and "1 sites acknowledged" in out


def test_new_site_fails(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "extern int *p;\nextern int *q;\n"}, ack=ACK_ONE)
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and extern_names(out) == ["q"]


def test_higher_count_fails(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "extern int *p;\nvoid f(void) { extern int *p; }\n"}, ack=ACK_ONE)
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and "2 sites, 1 acknowledged" in out


def test_site_in_an_unlisted_file_fails(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "extern int *p;\n", "b.c": "extern int *p;\n"}, ack=ACK_ONE)
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and out.count("[extern-ptr, new]") == 1 and "src/main/b.c:1:" in out


def test_removed_site_is_a_note(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "extern int ok;\n"}, ack=ACK_ONE)
    code, out, _ = run(tmp_path, capsys)
    assert code == 0 and "note: src/main/a.c: extern-ptr p: 1 acknowledged, 0 left" in out


def test_update_rewrites_the_list(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "extern int *p;\nint x = 0x800B51B0;\n", "b.c": "extern struct { char *s; } s;\n"})
    assert run(tmp_path, capsys)[0] == 1
    code, out, _ = run(tmp_path, capsys, "--update")
    assert code == 0 and "wrote" in out
    ack = pc_check.load_acknowledged(tmp_path)
    assert ack == {("extern-ptr", "src/main/a.c"): {"p": 1}, ("extern-ptr", "src/main/b.c"): {"s": 1},
                   ("addr", "src/main/a.c"): {"0x800B51B0": 1}}
    code, out, _ = run(tmp_path, capsys)
    assert code == 0 and "3 sites acknowledged" in out


def test_update_leaves_out_native_names(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "extern int *p;\nextern int *q;\n"}, native="externs:\n  p: native\n")
    assert run(tmp_path, capsys, "--update")[0] == 0
    assert pc_check.load_acknowledged(tmp_path) == {("extern-ptr", "src/main/a.c"): {"q": 1}}


def test_bad_acknowledged_list_is_a_setup_error(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "int x;\n"}, ack="rules:\n  nonsense: {}\n")
    code, _, err = run(tmp_path, capsys)
    assert code == 2 and "pc_lint_acknowledged.yaml" in err


def test_subset_run_checks_only_the_named_file(tmp_path, capsys):
    make_tree(tmp_path, {"a.c": "extern int *p;\n", "b.c": "extern int *q;\n"}, ack=ACK_ONE)
    code, out, _ = run(tmp_path, capsys, str(tmp_path / "src/main/a.c"))
    assert code == 0 and "1 sites acknowledged" in out


def test_the_native_runtime_is_linted_but_not_compiled_by_pc_check(tmp_path, capsys):
    """src/pc/ is built (with -Werror) by tools/pc/configure_pc.py: pc-check does not take it as a game unit, but the
    literal rules (no PS1 address outside memmap.h) read it."""
    make_tree(tmp_path, {"src/pc/runtime/r.c": "int f(void) { return 0x80123456; }\n", "a.c": "int x;\n"})
    code, out, _ = run(tmp_path, capsys)
    assert code == 1 and "src/pc/runtime/r.c" in out and "[addr" in out
    assert not [l for l in out.splitlines() if "[extern-ptr" in l]
    code, _, err = run(tmp_path, capsys, str(tmp_path / "src/pc/runtime/r.c"))
    assert code == 2 and "not a PC-built game source" in err


def test_compile_flags_include_type_limits_and_it_fires(tmp_path):
    """-Wtype-limits is in the compile line: an unsigned value tested `>= 0` is a finding (a FUNCTIONAL port of `s32 >= 0`
    whose operand ended up unsigned would otherwise be always true on the PC only)."""
    assert "-Wtype-limits" in pc_check.GCC_FLAGS
    (tmp_path / "bad.c").write_text("unsigned f(unsigned x) { return x >= 0; }\n")
    (tmp_path / "ok.c").write_text("unsigned f(unsigned x) { return (int)x >= 0; }\n")
    diags = pc_check.compile_one(tmp_path, "bad.c", [])
    assert [(f, l) for f, l, _ in diags] == [("bad.c", 1)] and "type-limits" in diags[0][2]
    assert pc_check.compile_one(tmp_path, "ok.c", []) == []


# --- m7-pcbounds2: extern-bounds (complete-type OOB, incomplete[] negative offset, decl-vs-decl overlap) --------

@pytest.mark.parametrize("text, expected", [
    # Pass 1: past-bounds indexing, wider cast, memcpy past size, scalar address to untyped callee
    ("extern int D_80090000[4];\nvoid f(void) { D_80090000[4] = 1; }\n", ["D_80090000"]),
    ("extern int D_80090000[4];\nint f(void) { return D_80090000[5]; }\n", ["D_80090000"]),
    ("struct Big { int a[4]; };\nextern short D_80090000;\n"
     "int f(void) { return ((struct Big *)&D_80090000)->a[0]; }\n", ["D_80090000"]),
    ("void *memcpy(void *, const void *, unsigned long);\nextern int D_80090000;\n"
     "void f(void *src) { memcpy(&D_80090000, src, 8); }\n", ["D_80090000"]),
    ("void take(unsigned char *p);\nextern int D_80090000;\n"
     "void f(void) { take((unsigned char *)&D_80090000); }\n", ["D_80090000"]),
    # Pass 2: negative offset or decrement-from-0 on incomplete array extern T G[]
    ("extern int D_8009A598[];\nvoid f(void) { (D_8009A598 - 15)[0] = 0; }\n", ["D_8009A598"]),
    ("extern int D_800BE1B4[];\nvoid f(int n) { int *p = D_800BE1B4; while (n--) *p-- = 0; }\n", ["D_800BE1B4"]),
])
def test_extern_bounds_new_hazards_fail(tmp_path, capsys, text, expected):
    code, keys = check_bounds(tmp_path, capsys, text)
    assert code == 1 and keys == expected


def test_extern_bounds_in_bounds_array_passes(tmp_path, capsys):
    code, keys = check_bounds(tmp_path, capsys,
                              "extern int D_80090000[4];\nint f(void) { D_80090000[3] = 1; return D_80090000[0]; }\n")
    assert (code, keys) == (0, [])


def test_extern_bounds_exclusions_pass(tmp_path, capsys):
    (tmp_path / "include").mkdir()
    shutil.copyfile(ROOT / "include/ps1ops.h", tmp_path / "include/ps1ops.h")
    # 1. PS1_SET_BYTE_PAIR on adjacent u8 externs at offset 0 (expands on VERSION_PC to two plain byte stores)
    # 2. 1-byte CdControl* mode argument (&Cd_mode)
    # 3. ps1_from_host / ps1_to_host (PS1_A)
    text = (
        'typedef unsigned char u8;\ntypedef unsigned short u16;\ntypedef unsigned int u32;\n'
        '#include "ps1ops.h"\n'
        "extern unsigned char D_80098198;\n"
        "extern unsigned char D_80098199;\n"
        "extern unsigned char Cd_mode;\n"
        "int CdControlB(unsigned char com, unsigned char *param, unsigned char *result);\n"
        "unsigned int ps1_from_host(const void *p);\n"
        "unsigned int f(void) {\n"
        "    PS1_SET_BYTE_PAIR(D_80098198, D_80098199, 1, 2);\n"
        "    CdControlB(0x0E, &Cd_mode, (unsigned char *)0);\n"
        "    return ps1_from_host(&D_80098198);\n"
        "}\n"
    )
    code, keys = check_bounds(tmp_path, capsys, text)
    assert (code, keys) == (0, [])


def test_extern_bounds_acknowledged_site_passes(tmp_path, capsys):
    ack = "rules:\n  extern-bounds:\n    src/main/a.c: {\"D_80090000\": 1}\n"
    code, keys = check_bounds(tmp_path, capsys,
                              "extern int D_80090000[4];\nvoid f(void) { D_80090000[4] = 1; }\n", ack=ack)
    assert (code, keys) == (0, [])


def test_extern_bounds_two_adjacent_externs_read_as_one_block_fails(tmp_path, capsys):
    # Mechanism 1 + 2: two adjacent s16 externs written separately, then read as an 8-byte block by Map_probe_move_blocked
    text = (
        "extern short D_80098660;\n"
        "extern short D_80098662;\n"
        "int Map_probe_move_blocked(unsigned char *a, unsigned char *b);\n"
        "int f(void) {\n"
        "    D_80098660 = 1;\n"
        "    D_80098662 = 2;\n"
        "    return Map_probe_move_blocked((unsigned char *)&D_80098660, (unsigned char *)&D_80098660);\n"
        "}\n"
    )
    code, keys = check_bounds(tmp_path, capsys, text)
    assert code == 1 and sorted(keys) == ["D_80098660", "D_80098660+D_80098662"]


def test_extern_bounds_decl_vs_decl_unsized_arrays_overlap_fails(tmp_path, capsys):
    # Pure mechanism 2 (decl-vs-decl): two distinct unsized externs overlapping at 0x800B5260
    text = (
        "extern unsigned char D_800B51B0[];\n"
        "extern unsigned char D_800B5260[];\n"
        "int f(void) {\n"
        "    D_800B51B0[0xB0] = 1;\n"
        "    return D_800B5260[0];\n"
        "}\n"
    )
    code, keys = check_bounds(tmp_path, capsys, text)
    assert code == 1 and keys == ["D_800B51B0+D_800B5260"]


def test_extern_bounds_disjoint_adjacent_externs_pass(tmp_path, capsys):
    # Synthetic D_ names on purpose: the scratch tree has no symbols file, so only a D_<addr> name resolves (a game name
    # here would be dropped by resolve_sym_addr and the control would test nothing).
    text = (
        "extern short D_80098660;\n"
        "extern short D_80098662;\n"
        "int f(void) { D_80098660 = 1; D_80098662 = 2; return D_80098660 + D_80098662; }\n"
    )
    code, keys = check_bounds(tmp_path, capsys, text)
    assert (code, keys) == (0, [])


# --- the real tree ------------------------------------------------------------------------------------------------

def test_real_tree_lint_matches_its_acknowledged_list(capsys):
    """Every real source and header goes through the pycparser pass (no build, no game data needed)."""
    code = pc_check.main(["--lint-only"])
    out = capsys.readouterr().out
    assert code == 0, out
    assert out.splitlines()[-1].startswith("pc-check: lint only (no compile), lint: ")


@pytest.mark.parametrize("callee", sorted(pc_check.ONE_BYTE_CALLEES))
@pytest.mark.parametrize("decl, command, arg", [
    ("unsigned int", "0x0E", "(unsigned char *)&D_80090000"),
    ("unsigned char", "2", "&D_80090000"),  # Setloc reads three bytes
    ("unsigned char", "cmd", "&D_80090000"),
])
def test_extern_bounds_cd_exclusion_is_only_one_byte_setmode(tmp_path, capsys, callee, decl, command, arg):
    code, keys = check_bounds(tmp_path, capsys,
        f"extern {decl} D_80090000;\n"
        f"int {callee}(unsigned char, unsigned char *, unsigned char *);\n"
        f"void f(unsigned char cmd) {{ {callee}({command}, {arg}, (unsigned char *)0); }}\n")
    assert code == 1 and keys == ["D_80090000"]


def test_ram_ref_uses_lvalue_type(tmp_path):
    """The real header must preserve signed loads even with a mismatched T."""
    import subprocess

    source = tmp_path / "ram_ref.c"
    source.write_text(r'''#include "ps1ptr.h"
static s8 byte = -1;
static s16 half = -32768;
static u32 word = 0xFEDCBA98u;
u32 ps1_from_host(const void *p) {
    return p == &byte ? 1 : p == &half ? 2 : 3;
}
void *ps1_to_host(u32 a) {
    return a == 1 ? (void *)&byte : a == 2 ? (void *)&half : (void *)&word;
}
int main(void) {
    if (PS1_RAM_REF(u8, byte) != -1 || PS1_RAM_REF(u16, half) != -32768)
        return 1;
    if (sizeof(PS1_RAM_REF(u8, word)) != 4 ||
        PS1_RAM_REF(s32, word) != 0xFEDCBA98u)
        return 2;
    PS1_RAM_REF(u32, byte) = -7;
    return byte != -7 || half != -32768 || word != 0xFEDCBA98u;
}
''')
    binary = tmp_path / "ram_ref"
    subprocess.run(["gcc", "-std=gnu17", "-O2", "-Werror", "-DVERSION_PC",
                    "-I", str(ROOT / "include"), str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)

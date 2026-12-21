"""m7-fieldtool3: `tools/rename.py field` decides each site of OLD by its C type or its text class: renamed (TYPE's member),
skipped (another struct's member of the same name, or an ordinary identifier), kept (fixture text, a config or test comment,
a test string that never names TYPE) or unresolved (fail closed). Real-shaped fixtures in tmp dirs, no game data."""
import io
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import rename  # noqa: E402

HEADER = """typedef unsigned char u8;
typedef struct Part { u8 f10, used; } A;
typedef struct Other { u8 f10; } B;
"""
ARGS = ("field", "Part", "f10", "count")


USE = '#include "part.h"\nint use(A *a) { return a->f10; }\n'


def build(tmp_path, files):
    """The header (TYPE's definition and B's same-named member) and one user of TYPE, so every tree has the definition's
    unit: a tree's baseline is 2 renamed (definition + use) and 1 other struct (B's declaration)."""
    files = {"include/part.h": HEADER, "src/pc/use.c": USE, **files}
    for name, body in files.items():
        path = tmp_path / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(body)
    return tmp_path


def go(root, *argv):
    out = io.StringIO()
    rc = rename.run(root, list(argv), out)
    return rc, out.getvalue()


def sites(log):
    """{verdict: count} from the summary line."""
    m = re.search(r"field: sites: (\d+) renamed, (\d+) skipped \(other struct\), (\d+) skipped \(identifier\), "
                  r"(\d+) kept \(not code\), (\d+) unresolved", log)
    assert m, log
    return dict(zip(("renamed", "other", "identifier", "kept", "unresolved"), map(int, m.groups())))


FT = '#include "part.h"\n'

# The contract matrix (a): one input per class, the totals it must give (with the baseline of `build`).
MATRIX = {
    "member of TYPE": (
        {"src/pc/functest/ft.c": FT + "int g(A *a) { return a->f10; }\n"},
        {"renamed": 3, "other": 1}, "a->count"),
    "other struct member access": (
        {"src/pc/functest/ft.c": FT + "int g(B *b) { return b->f10; }\n"},
        {"renamed": 2, "other": 2}, "b->f10"),
    "functest's own struct, designated initialiser": (
        {"src/pc/functest/ft.c": FT + "typedef struct { int rec; u8 f10; } Case;\n"
                                      "static const Case cases[] = {{.rec = 1, .f10 = 3}};\n"
                                      "int g(void) { return cases[0].f10; }\n"},
        {"renamed": 2, "other": 4}, ".f10 = 3"),
    "designator nested in a positional member": (
        {"src/pc/functest/ft.c": FT + "typedef struct { int rec; u8 f10; } Case;\n"
                                      "static const struct { const char *name; Case c; int n; Case two[2]; } t[] = {\n"
                                      "    {\"nothing\", {.rec = 1, .f10 = 3}, 0, {{.f10 = 4}, {0}}},\n};\n"},
        {"renamed": 2, "other": 4}, '{"nothing", {.rec = 1, .f10 = 3}, 0, {{.f10 = 4}, {0}}}'),
    "TYPE nested in a positional member": (
        {"src/pc/functest/ft.c": FT + 'static const struct { const char *name; A a; } t = {"x", {.f10 = 1}};\n'},
        {"renamed": 3, "other": 1}, '{"x", {.count = 1}}'),
    "parameter and local named OLD (call argument)": (
        {"src/pc/functest/ft.c": FT + "static int run(int n, unsigned f10) { return n + (int)f10; }\n"
                                      "int g(void) { unsigned f10 = 3; return run(1, f10); }\n"},
        {"renamed": 2, "other": 1, "identifier": 4}, "run(1, f10)"),
    "functest macro passing a local": (
        {"src/pc/functest/ft.c": FT + "static void put(int o, int v) { (void)o; (void)v; }\n"
                                      "#define W(o, v) put((o), (v))\n"
                                      "void g(void) { int f10 = 2; W(9, f10); }\n"},
        {"renamed": 2, "other": 1, "identifier": 2}, "W(9, f10)"),
    "functest macro on another struct": (
        {"src/pc/functest/ft.c": FT + "#define SET(p, f, v) ((p)->f = (v))\nvoid g(B *b) { SET(b, f10, 1); }\n"},
        {"renamed": 2, "other": 2}, "SET(b, f10, 1)"),
    "functest macro on TYPE": (
        {"src/pc/functest/ft.c": FT + "#define SET(p, f, v) ((p)->f = (v))\nvoid g(A *a) { SET(a, f10, 1); }\n"},
        {"renamed": 3, "other": 1}, "SET(a, count, 1)"),
    "functest including <math.h>": (
        {"src/pc/functest/ft.c": "#include <math.h>\n" + FT + "double g(A *a) { return fabs((double)a->f10); }\n"},
        {"renamed": 3, "other": 1}, "a->count"),
    "fixture file": (
        {"tests/fixtures/fakematch/old.c": "void f(Rec *rec) { if ((u8)rec->f10 & 8) { } }\n"},
        {"renamed": 2, "other": 1, "kept": 1}, "rec->f10"),
    "config comment (.press, .txt)": (
        {"config/seg.press": "# the chest (f10 99, f0E 0x37) sets flag 0x537\nwait 10\n",
         "config/list.txt": "name_one          # Player_work and f10 put back\n"},
        {"renamed": 2, "other": 1, "kept": 2}, None),
    "test comment and TYPE-free strings in a test naming TYPE": (
        {"tests/test_x.py": 'SRC = "typedef struct { int f10; } Row;"  # f10 in Row\n'
                            'OLD = BODY % ("f10", "f10")\nUSE = "Part"\n'},
        {"renamed": 2, "other": 1, "kept": 4}, None),
    # m7-fieldtool3fix1: the literal parts of an f-string stay text (only its replacement fields are code).
    "f-string literal part in a test naming TYPE": (
        {"tests/test_x.py": 'MSG = f"f10 at {x}"\nUSE = "Part"\n'},
        {"renamed": 2, "other": 1, "kept": 1}, None),
    # m7-fieldtool3fix1/fix2: genuine YAML comments on plain lines (whole line, trailing after a plain value or list item,
    # after a block scalar has ended).
    "config comment (.yaml)": (
        {"config/fields.yaml": '# f10 here\nmember: x  # f10\nlist:\n  - item  # f10\n'
                               'note: |\n  text\nnext: y  # f10\n'},
        {"renamed": 2, "other": 1, "kept": 4}, None),
}


@pytest.mark.parametrize("name", MATRIX)
def test_matrix(tmp_path, name):
    files, want, text = MATRIX[name]
    tree = build(tmp_path, files)
    rc, log = go(tree, *ARGS)
    got = sites(log)
    assert rc == 0, log
    assert {k: got[k] for k in want} == want and got["unresolved"] == 0, log
    assert all(got[k] == 0 for k in got if k not in want and k != "unresolved"), log
    assert "u8 count, used;" in (tree / "include/part.h").read_text() and "u8 f10; } B;" in (tree / "include/part.h").read_text()
    if text:
        assert any(text in (tree / rel).read_text() for rel in files), (text, log)


# (b) sites that cannot be typed stay unresolved and stop the run before any write.
UNTYPABLE = {
    "undeclared base": {"src/pc/functest/ft.c": FT + "void g(void) { mystery->f10 = 1; }\n"},
    "inactive arm": {"src/pc/functest/ft.c": FT + "#if 0\nvoid g(A *a) { a->f10 = 1; }\n#endif\n"},
    "designator after brace elision": {
        "src/pc/functest/ft.c": FT + "typedef struct { int xy[2]; B b; } Row;\n"
                                     "static const Row r = {1, 2, {.f10 = 3}};\n"},
    "unparsable functest": {"src/pc/functest/ft.c": FT + "int g(A *a) { return a->f10 + ; }\n"},
    "test string naming TYPE": {"tests/test_x.py": 'SRC = "Part *p; p->f10"\n'},
    "python code token in a test naming TYPE": {"tests/test_x.py": 'f10 = 1\nUSE = "Part"\n'},
    "config text outside a comment": {"config/seg.press": "set f10 3\n"},
    "a # inside a word is no comment": {"config/seg.press": "x#f10\n"},
    # m7-fieldtool3fix1 (review of m7-fieldtool3 r1, findings 1 and 2).
    "f-string replacement field in a test naming TYPE": {"tests/test_x.py": 'result = f"{obj.f10}"\nUSE = "Part"\n'},
    "string inside an f-string replacement field": {"tests/test_x.py": "result = f\"{d['f10']}\"\nUSE = 'Part'\n"},
    "quoted # in a YAML value": {"config/fields.yaml": 'member: "Part # f10"\n'},
    "single-quoted # in a YAML value": {"config/fields.yaml": "member: 'it''s # f10'\n"},
    "YAML quoted value over two lines": {"config/fields.yaml": 'member: "Part\n  # f10"\n'},
    "# in a YAML block scalar": {"config/fields.yaml": "note: |\n  text # f10\n"},
    "quote before # on a .press line": {"config/seg.press": 'say "x # f10"\n'},
    "config file of unknown syntax": {"config/notes.md": "# f10\n"},
    # m7-fieldtool3fix2 (review of m7-fieldtool3fix1 r1): a '#' after a quote, tag, anchor, alias or flow collection on its
    # line is never called a comment, and YAML the scanner cannot read has none.
    "tagged quoted # in a YAML value": {"config/fields.yaml": 'member: !!str "Part # f10"\n'},
    "anchored quoted # in a YAML value": {"config/fields.yaml": 'member: &value "Part # f10"\n'},
    "YAML alias before a #": {"config/fields.yaml": "base: &b 1\nmember: *b # f10\n"},
    "flow mapping with a quoted # in YAML": {"config/fields.yaml": 'member: {a: "Part # f10"}\n'},
    "flow sequence before a # in YAML": {"config/fields.yaml": "member: [a, b] # f10\n"},
    "YAML quoted value before a trailing #": {"config/fields.yaml": 'note: "a # b"  # and f10\n'},
    "YAML plain quote, then a quoted value over two lines": {"config/fields.yaml": "a: x 'y\nb: 'z\n  # f10'\n"},
    "YAML the scanner cannot read": {"config/fields.yaml": 'a: "open\n# f10\n'},
    "flow bracket before # on a .press line": {"config/seg.press": "set [1] # f10\n"},
}


@pytest.mark.parametrize("name", UNTYPABLE)
def test_untypable_stays_unresolved(tmp_path, name):
    tree = build(tmp_path, UNTYPABLE[name])
    before = {p: p.read_bytes() for p in tree.rglob("*") if p.is_file()}
    rc, log = go(tree, *ARGS)
    assert rc == 1 and sites(log)["unresolved"] == 1, log
    assert all(p.read_bytes() == data for p, data in before.items())


def test_skip_lines_name_the_other_declaration(tmp_path):
    tree = build(tmp_path, {"src/pc/functest/ft.c": FT + "int g(B *b, unsigned f10) { return b->f10 + f10; }\n"})
    rc, log = go(tree, *ARGS, "--dry-run")
    assert rc == 0, log
    assert re.search(r"^skip src/pc/functest/ft\.c:2:\d+: other struct \(member declared at include/part\.h:3:\d+\)", log, re.M), log
    assert len(re.findall(r"^skip src/pc/functest/ft\.c:2:\d+: identifier, not a member:", log, re.M)) == 2, log
    assert "skip include/part.h:3:" in log and "other struct (declaration)" in log, log
    assert sites(log) == {"renamed": 2, "other": 2, "identifier": 2, "kept": 0, "unresolved": 0}, log


def test_fixture_and_comment_files_are_never_edited(tmp_path):
    files = {"tests/fixtures/fakematch/old.c": "pl->f10 = 1;\n", "config/seg.press": "# f10 chest\n",
             "tests/test_x.py": "# f10\nUSE = 'Part'\n"}
    tree = build(tmp_path, files)
    rc, log = go(tree, *ARGS)
    assert rc == 0 and sites(log)["kept"] == 3, log
    assert all((tree / rel).read_text() == body for rel, body in files.items())

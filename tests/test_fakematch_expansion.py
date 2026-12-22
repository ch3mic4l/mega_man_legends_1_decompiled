"""tools/fakematch.py: the macro expansion swap proof (DE2ACC-Q1 (a), user 2026-12-07; m7-macroproof1).

After a promotion an expression may be replaced by a macro call when the PS1 and the PC preprocessor both give the promoted body's
tokens (one extra outer parenthesis pair allowed at a call argument, initializer or assignment right side). Synthetic C and headers
only."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fakematch  # noqa: E402

TOOL = ROOT / "tools" / "fakematch.py"
MARK = "/* FAKEMATCH(D7, edited body): a pointer held across a call (refused 2026-11-02) */\n"
WRAP = '#ifdef NON_MATCHING\n/* FUNCTIONAL: a held pointer. */\n{body}#else\nINCLUDE_ASM("x", {name});\n#endif\n'
UNIT = "src/ovl/st05/title_intro_raid_scenes.c"
REFUSED = "differs from the body promoted"
HEADER = """typedef struct SVECTOR { short vx, vy, vz, pad; } SVECTOR;
extern short D_800B51C4[], D_800B51C6[];
void use(SVECTOR *a, SVECTOR *b);
#define POS_SV() ((SVECTOR *)D_800B51C4)
#define POS_SV_OBJ ((SVECTOR *)D_800B51C4)
#define AS_SV(p) ((SVECTOR *)p)
#define POS_NESTED() AS_SV(D_800B51C4)
#define POS_BARE() (SVECTOR *)D_800B51C4
#define POS_OFF() ((SVECTOR *)D_800B51C6)
#define POS0() (D_800B51C4[0])
#ifdef VERSION_PC
#define POS_PS1ONLY() ((SVECTOR *)pc_pos)
#define POS_PCONLY() ((SVECTOR *)D_800B51C4)
#else
#define POS_PS1ONLY() ((SVECTOR *)D_800B51C4)
#define POS_PCONLY() ((SVECTOR *)ps1_pos)
#endif
"""
INCLUDE = '#include "pos.h"\n'
CAST = "(SVECTOR *)D_800B51C4"
BODY = ("int func_A(int x) {\n    SVECTOR *p = (SVECTOR *)D_800B51C4;\n    use((SVECTOR *)D_800B51C4, p);\n"
        "    use(p, (SVECTOR *)D_800B51C4);\n    return x + D_800B51C4[0];\n}\n")


def git(cwd, *args):
    return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True, text=True)


def _commit(repo, msg):
    git(repo, "add", ".")
    git(repo, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", msg)


def _promoted(repo, include=INCLUDE):
    """A repo whose st05 unit holds func_A as FUNCTIONAL, then promoted (FAKEMATCH, edited body), with the overlay cpp config."""
    (repo / "config").mkdir()
    (repo / "config/units.us.yaml").write_text("overlays: {compiler: overlays}\n")
    (repo / "config/compilers.yaml").write_text(
        "default: {g: 0, cpp: {flags: [-undef, -nostdinc, -Iinclude]}}\n"
        "units: {overlays: {cpp: {flags: [-undef, -nostdinc, -Iinclude, -DVERSION_US]}}}\n")
    (repo / "include").mkdir()
    (repo / "include/pos.h").write_text(HEADER)
    (repo / "src/pc/functest").mkdir(parents=True)
    (repo / "src/pc/functest/main.c").write_text('} tests[] = {\n    {"st05_func_A", t},\n')
    src = repo / UNIT
    src.parent.mkdir(parents=True)
    src.write_text(include + WRAP.format(body=BODY, name="func_A"))
    git(repo, "init", "-q")
    _commit(repo, "functional")
    src.write_text(include + MARK + BODY)
    _commit(repo, "promote")
    return src


def _range(repo):
    return subprocess.run([sys.executable, str(TOOL), "--check", "--range", "HEAD~1", "src"], cwd=repo, capture_output=True,
                          text=True)


def _swap(body, old, new, count=1):
    """`body` (func_A) with the first `count` occurrences of `old` replaced by `new`."""
    return body.replace(old, new, count)


@pytest.mark.parametrize("edit, include, proof", [
    pytest.param(lambda b: _swap(b, "use((SVECTOR *)D_800B51C4", "use(POS_SV()"), INCLUDE, "POS_SV() x1", id="call-argument"),
    pytest.param(lambda b: _swap(_swap(b, "use((SVECTOR *)D_800B51C4", "use(POS_SV()"), "p, (SVECTOR *)D_800B51C4)",
                                 "p, POS_SV())"), INCLUDE, "POS_SV() x2", id="two-swaps"),
    pytest.param(lambda b: _swap(b, "= (SVECTOR *)D_800B51C4;", "= POS_SV();"), INCLUDE, "POS_SV() x1", id="initializer"),
    pytest.param(lambda b: _swap(b, "use((SVECTOR *)D_800B51C4", "use(POS_NESTED()"), INCLUDE, "POS_NESTED() x1", id="nested"),
    pytest.param(lambda b: _swap(b, "use((SVECTOR *)D_800B51C4", "use(POS_SV_OBJ"), INCLUDE, "POS_SV_OBJ x1", id="object-like"),
])
def test_an_expansion_swap_is_proved(tmp_path, edit, include, proof):
    src = _promoted(tmp_path, include)
    src.write_text(include + MARK + edit(BODY))
    _commit(tmp_path, "swap")
    r = _range(tmp_path)
    assert r.returncode == 0, r.stdout + r.stderr
    assert f": {proof} (identical PS1 and PC preprocessed tokens)" in r.stdout and "macro expansion swap at " in r.stdout, r.stdout


def test_a_new_include_line_at_file_level_does_not_refuse(tmp_path):
    """The swap's commit adds the #include the macro needs: a line outside the body, which is no body token."""
    src = _promoted(tmp_path, include='#include "types.h"\n')
    (tmp_path / "include/types.h").write_text(HEADER.split("#define")[0])
    _commit(tmp_path, "types")
    src.write_text('#include "types.h"\n' + INCLUDE.replace("pos.h", "pos_only.h") + MARK
                   + _swap(BODY, "use((SVECTOR *)D_800B51C4", "use(POS_SV()"))
    (tmp_path / "include/pos_only.h").write_text("#define POS_SV() ((SVECTOR *)D_800B51C4)\n")
    _commit(tmp_path, "swap with its include")
    r = _range(tmp_path)
    assert r.returncode == 0 and "macro expansion swap at " in r.stdout and "POS_SV() x1" in r.stdout, r.stdout + r.stderr


@pytest.mark.parametrize("edit, include", [
    pytest.param(lambda b: _swap(b, "x + D_800B51C4[0]", "x + POS0()"), INCLUDE, id="operand-position"),
    pytest.param(lambda b: _swap(b, "use((SVECTOR *)D_800B51C4", "use(POS_PCONLY()"), INCLUDE, id="pc-only-equal"),
    pytest.param(lambda b: _swap(b, "use((SVECTOR *)D_800B51C4", "use(POS_PS1ONLY()"), INCLUDE, id="ps1-only-equal"),
    pytest.param(lambda b: _swap(b, "use((SVECTOR *)D_800B51C4", "use(POS_SV()").replace("x + D_800B51C4", "x + 1 + D_800B51C4"),
                 INCLUDE, id="swap-plus-unrelated-change"),
    pytest.param(lambda b: _swap(b, "use((SVECTOR *)D_800B51C4", "use(POS_OFF()"), INCLUDE, id="one-token-differs"),
    pytest.param(lambda b: _swap(b, "use((SVECTOR *)D_800B51C4", "use(POS_SV()"), "", id="missing-include-context"),
    pytest.param(lambda b: _swap(b, "= (SVECTOR *)D_800B51C4;", "= POS_SV() + 0;"), INCLUDE, id="swap-plus-operator"),
    pytest.param(lambda b: _swap(b, "use((SVECTOR *)D_800B51C4", "use(((SVECTOR *)D_800B51C4)"), INCLUDE, id="parens-without-macro"),
])
def test_an_unproved_swap_is_refused_with_the_old_message(tmp_path, edit, include):
    src = _promoted(tmp_path, include)
    src.write_text(include + MARK + edit(BODY))
    _commit(tmp_path, "swap")
    r = _range(tmp_path)
    assert r.returncode == 1 and "func_A: FAKEMATCH body" in r.stdout and REFUSED in r.stdout, r.stdout + r.stderr
    assert "macro expansion swap" not in r.stdout


def test_a_bare_expansion_without_the_extra_pair_is_proved_at_an_operand(tmp_path):
    """No extra parentheses: identical tokens prove the swap at any position (here a cast operand inside a call argument)."""
    src = _promoted(tmp_path)
    src.write_text(INCLUDE + MARK + _swap(BODY, "use((SVECTOR *)D_800B51C4", "use(POS_BARE()"))
    _commit(tmp_path, "swap")
    r = _range(tmp_path)
    assert r.returncode == 0 and "POS_BARE() x1" in r.stdout, r.stdout + r.stderr


@pytest.mark.parametrize("before, after, ok", [
    ([("op", "("), ("id", "use"), ("op", "(")], [("op", ","), ("id", "p")], True),
    ([("id", "use"), ("op", "(")], [("op", ")"), ("op", ";")], True),
    ([("id", "a"), ("op", ",")], [("op", ")")], True),
    ([("id", "p"), ("op", "=")], [("op", ";")], True),
    ([("op", "="), ("op", "{")], [("op", "}")], True),
    ([("id", "x"), ("op", "+")], [("op", ";")], False),           # an operand
    ([("id", "if"), ("op", "(")], [("op", ")")], False),          # a keyword's parentheses, no call
    ([("id", "sizeof"), ("op", "(")], [("op", ")")], False),
    ([("id", "p"), ("op", "->")], [("op", ";")], False),          # a member access
    ([("op", ")"), ("op", "(")], [("op", "+")], False),           # inside parentheses, not a whole argument
    ([("id", "p"), ("op", "=")], [("op", "+")], False),
])
def test_the_paren_places(before, after, ok):
    assert fakematch._paren_place(before, after) is ok


def test_a_split_expression_is_no_whole_expression():
    assert fakematch._whole_expression([("id", "a")])
    assert not fakematch._whole_expression([])
    assert not fakematch._whole_expression([("id", "a"), ("op", ","), ("id", "b")])       # f(a, b) -> f((a, b))
    assert fakematch._whole_expression([("id", "f"), ("op", "("), ("id", "a"), ("op", ","), ("id", "b"), ("op", ")")])
    assert not fakematch._whole_expression([("op", ")"), ("id", "a"), ("op", "(")])


def test_a_tool_error_fails_closed(monkeypatch):
    def boom(*args, **kwargs):
        raise RuntimeError("cpp failed")
    monkeypatch.setattr(fakematch, "macro_context", boom)
    old = fakematch.tokens("int f(void) { return g((S *)D); }")
    new = fakematch.tokens("int f(void) { return g(M()); }")
    strip = lambda t: [(k, s) for k, s, _ in t]
    assert fakematch.macro_expansion_swap(strip(old), strip(new), UNIT, UNIT, "HEAD", "HEAD", "f") == ()


def test_a_compiler_context_systemexit_fails_closed(monkeypatch):
    """configure.unit_compiler and its override validator raise SystemExit on a missing or invalid compiler configuration: the proof
    returns () (m7-macroproof1fix1, macroproof1 review P2 #2)."""
    def boom(*args, **kwargs):
        raise SystemExit("config/compilers.yaml has no unit 'overlays'")
    monkeypatch.setattr(fakematch, "macro_context", boom)
    old = fakematch.tokens("int f(void) { return g((S *)D); }")
    new = fakematch.tokens("int f(void) { return g(M()); }")
    strip = lambda t: [(k, s) for k, s, _ in t]
    assert fakematch.macro_expansion_swap(strip(old), strip(new), UNIT, UNIT, "HEAD", "HEAD", "f") == ()


def test_a_compiler_context_systemexit_keeps_the_old_refusal(tmp_path, monkeypatch, capsys):
    """A proved-shape swap whose compiler context raises SystemExit (a patched configure.unit_compiler) gets the ordinary refusal with
    the old diagnostic and no proof note, and the range check ends normally (m7-macroproof1fix1, macroproof1 review P2 #2)."""
    sys.path.insert(0, str(ROOT))
    import configure

    src = _promoted(tmp_path)
    src.write_text(INCLUDE + MARK + _swap(BODY, "use((SVECTOR *)D_800B51C4", "use(POS_SV()"))
    _commit(tmp_path, "swap")

    def no_unit(*args, **kwargs):
        raise SystemExit("config/compilers.yaml has no unit 'overlays'")
    monkeypatch.setattr(configure, "unit_compiler", no_unit)
    for f in vars(fakematch).values():
        if hasattr(f, "cache_clear"):
            f.cache_clear()
    monkeypatch.chdir(tmp_path)
    rc = fakematch.main(["--check", "--range", "HEAD~1", "src"])
    out = capsys.readouterr().out
    assert rc == 1 and "func_A: FAKEMATCH body" in out and REFUSED in out, out
    assert "macro expansion swap" not in out, out

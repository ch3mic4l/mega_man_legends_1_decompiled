"""The PS1-exact tier (docs/lane-rules-promotion.md [P21], user TAIL-Q1 (a) 2026-12-15, pilot m7-ps1exact1): the marker's place
(tools/fakematch.py), devicelint's PS1-only reading of the marked arm, and the tier in tools/progress.py and its readers."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import demotecheck  # noqa: E402
import devicelint  # noqa: E402
import fakematch  # noqa: E402
import progress  # noqa: E402

MARK = "/* PS1EXACT(P5 bound-overrun): reads table[4] of a 4-entry table, as the original */\n"
CLEAN = "void f(int *p) {\n    p[0] = 1;\n}\n"
# The exact arm holds a device devicelint flags in MATCHING code (D3: `volatile` to steer the scheduler).
EXACT = "void f(int *p) {\n    volatile int k = 1;\n    p[0] = k;\n}\n"


def exact_file(mark=MARK, clean=CLEAN, exact=EXACT, tail=""):
    return f"#ifdef NON_MATCHING\n{clean}#else\n{mark}{exact}{tail}#endif\n"


# --- tools/fakematch.py: where the marker may stand ------------------------------------------------------------------

def test_the_marker_in_the_else_arm_beside_the_clean_c_is_accepted():
    text = exact_file()
    assert fakematch.ps1exact_problems(text) == []
    assert fakematch.ps1exact_marked(text) == {"f": "P5 bound-overrun"}
    (line, name, rule, note, group), = fakematch.ps1exact_markers(text)
    assert (line, name, rule, group) == (6, "f", "P5 bound-overrun", (1, 5, 11)) and note


# The marker in the clean (first) arm: refused, and the exact `#else` arm below it is unmarked.
MISPLACED = f"#ifdef NON_MATCHING\n{MARK}{CLEAN}#else\n{EXACT}#endif\n"


def test_the_single_body_form_is_accepted():
    # TAIL-Q1b (a) user 2026-12-15 23:39: where both arms were the same text, one unconditional marked definition.
    text = MARK + EXACT
    assert fakematch.ps1exact_problems(text) == []
    assert fakematch.ps1exact_marked(text) == {"f": "P5 bound-overrun"}
    (line, name, rule, note, group), = fakematch.ps1exact_markers(text)
    assert (line, name, group) == (1, "f", None)


def test_the_marker_is_refused_outside_a_non_matching_else_arm():
    first_arm = f"#ifdef NON_MATCHING\n{MARK}{CLEAN}#else\nINCLUDE_ASM(\"d\", f);\n#endif\n"
    other = f"#ifdef VERSION_PC\n{CLEAN}#else\n{MARK}{EXACT}#endif\n"
    in_cond = f"#ifndef VERSION_PC\n{MARK}{EXACT}#endif\n"           # a single body, but conditional
    twice = MARK + EXACT + f"#ifdef NON_MATCHING\n{CLEAN}#endif\n"    # a single body, but a second definition
    for text in (first_arm, other, MISPLACED, in_cond, twice):
        probs = fakematch.ps1exact_problems(text)
        assert any("outside the `#else` arm" in m for _, m in probs), (text, probs)
        assert fakematch.ps1exact_marked(text) == {}


# ps1exact1 review P2 (m7-ps1exact1fix1): the whole NON_MATCHING condition, not a prefix, and a plain `#else`. The PC build
# defines NON_MATCHING and VERSION_PC, so `&& !defined(VERSION_PC)` would compile the refused exact arm there.
PC_EXCLUDED = exact_file().replace("#ifdef NON_MATCHING", "#if defined(NON_MATCHING) && !defined(VERSION_PC)")
ELIF = exact_file().replace("#else", "#elif !defined(VERSION_PC)")
ELIF_ELSE = exact_file(tail="#else\nvoid z(void) {}\n").replace("#else\n" + MARK, "#elif 1\n" + MARK, 1)
NOT_WHOLE = (PC_EXCLUDED, ELIF, ELIF_ELSE,
             exact_file().replace("#ifdef NON_MATCHING", "#if defined(NON_MATCHING) || 1"),
             exact_file().replace("#ifdef NON_MATCHING", "#ifdef NON_MATCHING_X"))


def test_only_the_complete_ifdef_non_matching_condition_and_a_plain_else_are_accepted():
    for text in NOT_WHOLE:
        probs = fakematch.ps1exact_problems(text)
        assert any("outside the `#else` arm" in m and "never `#elif`" in m for _, m in probs), (text, probs)
        assert fakematch.ps1exact_marked(text) == {}, text
        assert fakematch.ps1exact_markers(text)[0][4] is None, text
    commented = exact_file().replace("#ifdef NON_MATCHING", "#ifdef NON_MATCHING /* PC build */")
    assert fakematch.ps1exact_problems(commented) == []
    assert fakematch.ps1exact_marked(commented) == {"f": "P5 bound-overrun"}


def test_devicelint_still_reports_the_device_under_an_incomplete_condition_or_an_elif():
    # Every such marker is D17 and exempts nothing. The device itself is reported where devicelint's PS1 reading compiles the
    # exact arm (an `#elif` arm, a misspelt macro); it takes a condition it cannot read (`&&`, `||`) as true, the clean arm.
    for text in NOT_WHOLE:
        hits = [h for h in devicelint.lint_source(None, text) if h[1] == "f"]
        assert any(h[2] == "D17" and "outside the `#else` arm" in h[3] for h in hits), (text, hits)
    for text in (ELIF, ELIF_ELSE, NOT_WHOLE[4]):
        assert any(h[2] == "D3" for h in devicelint.lint_source(None, text) if h[1] == "f"), text


def test_the_marker_needs_the_clean_c_no_include_asm_a_rule_a_text_and_a_definition():
    no_clean = "#ifdef NON_MATCHING\nvoid g(void) {}\n#else\n" + MARK + EXACT + "#endif\n"
    assert any("defines no f" in m for _, m in fakematch.ps1exact_problems(no_clean))
    with_asm = exact_file(tail='INCLUDE_ASM("d", f);\n')
    assert any("also holds INCLUDE_ASM" in m for _, m in fakematch.ps1exact_problems(with_asm))
    assert any("names no refused rule" in m for _, m in fakematch.ps1exact_problems(exact_file("/* PS1EXACT(): x */\n")))
    assert any("has no text" in m for _, m in fakematch.ps1exact_problems(exact_file("/* PS1EXACT(P5):  */\n")))
    assert any("no function definition" in m for _, m in fakematch.ps1exact_problems(exact_file(MARK + "void f(int *p);\n")))
    for text in (no_clean, with_asm):
        assert fakematch.ps1exact_marked(text) == {}


def test_a_loose_ps1exact_comment_and_a_second_fakematch_marker_are_problems():
    loose = exact_file(mark="/* PS1EXACT P5 bound-overrun */\n")
    assert any("not in the marker form" in m for _, m in fakematch.ps1exact_problems(loose))
    both = exact_file(mark=MARK + "/* FAKEMATCH(D7): x (refused 2026-11-04) */\n")
    # the FAKEMATCH marker stands between: the PS1EXACT line is no longer directly above the definition
    assert fakematch.ps1exact_problems(both)


def _git(cwd, *args):
    return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True, text=True)


def _check(tmp_path):
    return subprocess.run([sys.executable, str(ROOT / "tools" / "fakematch.py"), "--check", "src"], cwd=tmp_path,
                          capture_output=True, text=True)


def test_check_finds_a_misplaced_marker_and_a_missing_functest(tmp_path):
    (tmp_path / "src/main").mkdir(parents=True)
    (tmp_path / "src/pc/functest").mkdir(parents=True)
    reg = tmp_path / "src/pc/functest/main.c"
    reg.write_text("} tests[] = {\n")
    (tmp_path / "src/main/game.c").write_text(exact_file())
    (tmp_path / "src/main/other.c").write_text(MISPLACED.replace("void f", "void h"))
    (tmp_path / "src/main/single.c").write_text(MARK + EXACT.replace("void f", "void k"))
    _git(tmp_path, "init", "-q")
    _git(tmp_path, "add", ".")
    _git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "base")
    r = _check(tmp_path)
    assert r.returncode == 1, r.stdout + r.stderr
    assert "game.c: f: PS1-exact function has no functest registry row" in r.stdout, r.stdout
    assert "other.c:2: h: PS1EXACT marker outside the `#else` arm" in r.stdout, r.stdout
    assert "single.c: k: PS1-exact function has no functest registry row" in r.stdout, r.stdout
    reg.write_text('} tests[] = {\n    {"main_f", functest_main_f},\n    {"main_k", functest_main_k},\n')
    (tmp_path / "src/main/other.c").write_text(CLEAN.replace("void f", "void h"))
    r = _check(tmp_path)
    assert r.returncode == 0 and "PS1" not in r.stdout, r.stdout + r.stderr


# --- tools/devicelint.py: the marked arm is PS1-only -------------------------------------------------------------------

def test_devicelint_flags_the_device_in_an_unmarked_else_arm_but_not_in_a_marked_one():
    unmarked = exact_file(mark="")
    assert any(h[2] == "D3" for h in devicelint.lint_source(None, unmarked))
    assert [h for h in devicelint.lint_source(None, exact_file()) if h[1] == "f"] == []


def test_devicelint_refuses_a_misplaced_marker_and_lets_the_device_through():
    hits = devicelint.lint_source(None, MISPLACED)
    assert any(h[2] == "D17" and "outside the `#else` arm" in h[3] for h in hits)
    assert any(h[2] == "D3" for h in hits)
    # an unchanged misplaced marker is no new finding
    assert not [h for h in devicelint.lint_source(MISPLACED, MISPLACED) if h[2] == "D17"]


def test_devicelint_skips_a_marked_single_body_and_flags_an_unmarked_one():
    assert any(h[2] == "D3" for h in devicelint.lint_source(None, EXACT))
    assert [h for h in devicelint.lint_source(None, MARK + EXACT) if h[1] == "f"] == []


def test_classify_tree_skips_a_marked_arm_as_lint_source_does(tmp_path):
    # The D16 census (--classify) and the lint agree on the real tree (test_devicelint); a marked arm is in neither.
    rec = "typedef struct { u16 lo; u16 hi; } Rec;\n"
    wide = "void f(Rec *a) {\n    *(u32 *)&a->lo = 0;\n}\n"
    clean = "void f(Rec *a) {\n    a->lo = 0;\n    a->hi = 0;\n}\n"
    d = tmp_path / "src/ovl/st00"
    d.mkdir(parents=True)
    for mark, want in (("", 1), (MARK, 0)):
        text = rec + exact_file(mark=mark, clean=clean, exact=wide)
        (d / "text.c").write_text(text)
        lint = [h for h in devicelint.lint_source(None, text, str(tmp_path)) if h[2] == "D16"]
        assert len(lint) == want, (mark, lint)
        assert len(devicelint.classify_tree([str(tmp_path / "src")], str(tmp_path))) == want, mark


# --- tools/progress.py and its readers ------------------------------------------------------------------------------

needs_cpp = pytest.mark.skipif(shutil.which(progress.configure.CPP) is None, reason="needs the build cpp (configure.CPP)")
FLAGS = ["-undef", "-nostdinc", f"-I{ROOT / 'include'}", "-DVERSION_US"]


@needs_cpp
def test_progress_counts_a_marked_function_as_ps1exact_and_an_unmarked_one_as_matching(tmp_path):
    body = '#include "include_asm.h"\n' + exact_file() + "void g(void) {}\n"
    (tmp_path / "game.c").write_text(body)
    tiers = progress.source_tiers("game.c", [*FLAGS, f"-I{tmp_path}"], tmp_path, fakematch_tier=True)
    assert tiers == {"f": "ps1exact", "g": "matching"}
    assert progress.source_tiers("game.c", [*FLAGS, f"-I{tmp_path}"], tmp_path) == {"f": "matching", "g": "matching"}
    (tmp_path / "game.c").write_text('#include "include_asm.h"\n' + exact_file(mark=""))
    assert progress.source_tiers("game.c", [*FLAGS, f"-I{tmp_path}"], tmp_path, fakematch_tier=True) == {"f": "matching"}
    (tmp_path / "game.c").write_text('#include "include_asm.h"\n' + MARK + EXACT)          # the single-body form
    assert progress.source_tiers("game.c", [*FLAGS, f"-I{tmp_path}"], tmp_path, fakematch_tier=True) == {"f": "ps1exact"}


def test_ps1exact_is_credited_counted_apart_and_appended_to_the_csv(tmp_path):
    units = [({"category": "main"}, {"a": ("asm", 8), "b": ("ps1exact", 4), "c": ("fakematch", 4), "d": ("functional", 4)})]
    t = progress.totals(units)
    assert t["main"]["ps1exact"] == [1, 4] and "ps1exact" in progress.DONE_TIERS
    line = [ln for ln in progress.format_table(t).splitlines() if ln.startswith("main")][0]
    assert " 50.00" in line and "40.00" in line                    # (ps1exact + fakematch) of 4 functions, 8 of 20 bytes
    header = progress.csv_header()
    assert header[-24:-12] == [f"{c}_{u}_ps1exact" for c in ("total", *progress.CATEGORIES) for u in ("funcs", "bytes")]
    # a file written before the ps1exact columns (so before the later handasm ones) gets the new header; its rows read them as 0
    before = [c for c in header if not c.endswith(("_ps1exact", "_handasm"))]
    path = tmp_path / "progress.csv"
    old_row = ",".join(["2026-12-14", "a"] + ["0"] * (len(before) - 2))
    path.write_text(",".join(before) + "\n" + old_row + "\n")
    zero = {c: {k: [0, 0] for k in progress.TIERS} for c in (*progress.CATEGORIES, "total")}
    assert progress.append_row(path, progress.csv_row(zero, "2026-12-15", "b")) is False
    assert path.read_text().splitlines()[0].split(",") == header
    zero["total"]["ps1exact"] = [5, 40]
    assert progress.append_row(path, progress.csv_row(zero, "2026-12-16", "c")) is True
    _, rows = progress.read_rows(path)
    assert rows[0]["total_funcs_ps1exact"] == "0" and rows[1]["total_funcs_ps1exact"] == "5"


def test_demotecheck_ranks_ps1exact_between_functional_and_fakematch():
    pairs = [("main", "f", "f", "functional", "ps1exact"), ("main", "g", "g", "ps1exact", "functional"),
             ("main", "h", "h", "fakematch", "ps1exact")]
    dem, promo = demotecheck.judge(pairs, named=set())
    assert promo == 1 and sorted(d[1] for d in dem) == ["g", "h"]

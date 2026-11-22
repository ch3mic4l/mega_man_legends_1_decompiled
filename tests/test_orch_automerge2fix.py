"""m7-automerge2fix: the three wrong merges the m7-automerge2 review found, each as a refusal fixture, with the twin that still
merges. tools/orch/tokenmerge.py checks a default name only in its own unit's symbols file (the prefix's longest known unit
name, else the conflicted file's unit; never every file) and never normalises line endings; tools/orch/regmerge.py exempts
only structural lines (and repeated lines neither side touched) from its repeated-entry refusal. Synthetic fixtures only."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import regmerge  # noqa: E402
import tokenmerge as tm  # noqa: E402

# st05 and st03 both name `Other`, at each other's address; shl_03 names `Other` at shl_02's default address
SYMS = {
    "config/symbols.us.ovl.st05.txt": "Other = 0x80102000; // type:func\nSt05_fn = 0x80101000; // type:func\n",
    "config/symbols.us.ovl.st03.txt": "Other = 0x80101000; // type:func\n",
    "config/symbols.us.ovl.shl_02.txt": "Shl02_fn = 0x80104000; // type:func\n",
    "config/symbols.us.ovl.shl_03.txt": "Other = 0x80104000; // type:func\n",
    "config/symbols.us.main.txt": "Main_fn = 0x80012000; // type:func\n",
}


@pytest.fixture
def syms(tmp_path):
    for p, s in SYMS.items():
        (tmp_path / p).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / p).write_text(s)
    return tm.symbols(tmp_path)


M_D, M_R = "main_func_80012000", "main_Main_fn"   # a second pair, valid anywhere: main's prefix names main


def row(a, b):
    return f"# t\n\nkeep this line\n| {a} | {b} |\nend\n"


def run(syms, d, r, path):
    """Merge a row whose default name D OURS renamed to R while THEIRS renamed the row's main name (one conflict hunk)."""
    return tm.merge(row(d, M_D), row(r, M_D), row(d, M_R), syms, path)


# 1: tokenmerge, the unit of a name


def test_tokenmerge_bare_name_of_the_wrong_overlay_refuses(syms):
    # st05 row: func_80101000 -> Other; st05 names Other at 0x80102000, st03 at 0x80101000 (the review's probe)
    with pytest.raises(tm.Refused, match="'Other' is not defined at 0x80101000 in st05's"):
        run(syms, "func_80101000", "Other", "src/ovl/st05/st05_80101000.c")
    with pytest.raises(tm.Refused, match="'Other' is not defined at 0x80101000 in st05's"):
        run(syms, "st05_func_80101000", "st05_Other", "docs/playthrough/1-forest-cardon.md")
    # a bare name in a file of no unit is never looked up in every symbols file
    with pytest.raises(tm.Refused, match="names no known unit"):
        run(syms, "func_80101000", "Other", "docs/playthrough/1-forest-cardon.md")
    with pytest.raises(tm.Refused, match="names no known unit"):
        run(syms, "func_80101000", "Other", None)


def test_tokenmerge_prefix_takes_the_longest_unit_name(syms):
    # functest_shl_02_Other: shl_02 is the unit (not `02`); only shl_03 names Other at 0x80104000 (the review's probe)
    with pytest.raises(tm.Refused, match="'Other' is not defined at 0x80104000 in shl_02's"):
        run(syms, "functest_shl_02_func_80104000", "functest_shl_02_Other", "src/pc/functest/main.c")
    text, _ = run(syms, "functest_shl_02_func_80104000", "functest_shl_02_Shl02_fn", "src/pc/functest/main.c")
    assert "| functest_shl_02_Shl02_fn | main_Main_fn |" in text


def test_tokenmerge_prefix_naming_no_unit_or_two_refuses(syms):
    with pytest.raises(tm.Refused, match="prefix 'functest_' names no known unit"):
        run(syms, "functest_func_80101000", "functest_St05_fn", "src/ovl/st05/x.c")
    with pytest.raises(tm.Refused, match="names units st03, st05"):
        run(syms, "st05_st03_func_80101000", "st05_st03_Other", "src/ovl/st05/x.c")
    # a path naming two units gives bare names no unit
    with pytest.raises(tm.Refused, match="names units st03, st05"):
        run(syms, "func_80101000", "St05_fn", "docs/st05-vs-st03.md")


def test_tokenmerge_correct_st05_cases_resolve(syms):
    text, n = run(syms, "func_80101000", "St05_fn", "src/ovl/st05/st05_80101000.c")
    assert n == 1 and "| St05_fn | main_Main_fn |" in text
    text, _ = run(syms, "functest_st05_func_80102000", "functest_st05_Other", "src/pc/functest/main.c")
    assert "| functest_st05_Other | main_Main_fn |" in text
    text, _ = run(syms, "st03_func_80101000", "st03_Other", "docs/playthrough/2-lake.md")
    assert "| st03_Other | main_Main_fn |" in text
    text, _ = run(syms, "func_80012000", "Main_fn", "src/main/game_80012000.c")
    assert "| Main_fn | main_Main_fn |" in text


# 3: tokenmerge, line endings and bytes


def test_tokenmerge_refuses_a_carriage_return_in_any_stage(syms):
    # the review's probe: an unchanged CRLF line, then a CRLF default-name line against an LF real-name line
    base = b"keep\r\n| func_80101000 | main_func_80012000 |\r\nend\n"
    ours = b"keep\r\n| St05_fn | main_func_80012000 |\nend\n"
    theirs = b"keep\r\n| func_80101000 | main_Main_fn |\r\nend\n"
    with pytest.raises(tm.Refused, match="carriage return"):
        tm.merge(base, ours, theirs, syms, "src/ovl/st05/x.c")
    lf = [x.replace(b"\r", b"") for x in (base, ours, theirs)]
    assert tm.merge(*lf, syms, "src/ovl/st05/x.c")[0] == "keep\n| St05_fn | main_Main_fn |\nend\n"   # the LF twin merges
    for stage in range(3):     # one CR in any one stage is enough
        texts = list(lf)
        texts[stage] = texts[stage].replace(b"end\n", b"end\r\n")
        with pytest.raises(tm.Refused, match="carriage return"):
            tm.merge(*texts, syms, "src/ovl/st05/x.c")
    with pytest.raises(tm.Refused, match="not UTF-8"):
        tm.merge(b"keep \xff\n| func_80101000 |\n", b"keep \xff\n| St05_fn |\n", b"keep \xff\n| func_80101000 |\nz\n",
                 syms, "src/ovl/st05/x.c")


def test_tokenmerge_cli_keeps_every_unchanged_line_byte_identical(tmp_path):
    for p, s in SYMS.items():
        (tmp_path / p).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / p).write_text(s)
    # non-ASCII text, a form feed, trailing spaces and no final newline: all kept as they are
    head = "keep é ü — 1  \n\x0cpage two\t\n".encode()
    stages = {"base": head + b"| func_80101000 | main_func_80012000 |\nend\nlast",
              "ours": head + b"| St05_fn | main_func_80012000 |\nend\nlast",
              "theirs": head + b"| func_80101000 | main_Main_fn |\nend\nlast"}
    for k, v in stages.items():
        (tmp_path / k).write_bytes(v)
    out = tmp_path / "out"
    rc = tm.main(["--root", str(tmp_path), "--path", "src/ovl/st05/x.c",
                  *(str(tmp_path / k) for k in ("base", "ours", "theirs")), str(out)])
    assert rc == 0
    assert out.read_bytes() == head + b"| St05_fn | main_Main_fn |\nend\nlast"


# 2: regmerge, a row repeated in two sections


def test_regmerge_two_section_replacement_refuses():
    # the review's probe: one row under two sections, indented differently in BASE; OURS replaces the second, THEIRS the first
    old, new1, new2 = '{"a", fa},', '{"a", fa1},', '{"a", fa2},'
    base = ["static const T one[] = {", "    " + old, "};", "static const T two[] = {", "\t" + old, "};"]
    ours = ["static const T one[] = {", "    " + old, "};", "static const T two[] = {", "\t" + new2, "};"]
    theirs = ["static const T one[] = {", "    " + new1, "};", "static const T two[] = {", "\t" + old, "};"]
    result, why = regmerge.merge(base, ours, theirs)
    assert result is None and "entry repeated in BASE" in why and old in why


def test_regmerge_structural_and_untouched_repeated_lines_still_merge():
    # braces, blank lines, `#endif` and a code line repeated the same number of times in all three never refuse
    common = ["#ifdef X", "int f(void) {", "    return 0;", "}", "#endif", "", "#ifdef Y", "int g(void) {", "    return 0;", "}",
              "#endif", ""]
    base = common + ["static const T tab[] = {", '    {"a", fa},', "};"]
    ours = common + ["static const T tab[] = {", '    {"a", fa},', '    {"b", fb},', "};"]
    theirs = common + ["static const T tab[] = {", '    {"a", fa},', '    {"c", fc},', "};"]
    result, why = regmerge.merge(base, ours, theirs)
    assert why is None
    assert result == common + ["static const T tab[] = {", '    {"a", fa},', '    {"c", fc},', '    {"b", fb},', "};"]
    # the same code line removed on one side changes its count: refused
    result, why = regmerge.merge(base, ours, theirs[:2] + theirs[3:])
    assert result is None and "'return 0;'" in why

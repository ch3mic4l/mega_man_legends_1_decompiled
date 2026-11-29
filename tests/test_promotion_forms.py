"""Synthetic reductions of the fnlstage2, fnlstage3 and fnlstage7 review findings."""
from pathlib import Path
import subprocess
import sys

import pytest

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))
import devicelint as lint

MARK = "/* FAKEMATCH(ps1-split): registered word read */\n"
TYPES = "typedef struct { u32 field; } Entry;\nextern u8 bytes[];\nextern Entry entry;\n"
SIGNATURE = "void check(Entry *tab, u8 *base, u32 address) {\n"
CALL = "    PS1_GET_WORD_HI_U16(entry.field);\n"


def source(line, marker=MARK):
    return TYPES + marker + SIGNATURE + CALL + "    " + line + "\n}\n"


@pytest.mark.parametrize("line", [
    "use(*(const u8 *)&tab->field);",       # fnlstage2
    "Entry *src = (Entry *)base;",         # fnlstage3
    "Entry *request = (Entry *)bytes;",    # fnlstage7
    "use((Entry *)&entry);",
    "use((Entry *)0x1000);",
    "use((Entry *)address);",
])
def test_hand_cast(line):
    text = source(line)
    [(at, name, rule, msg)] = lint.promotion_forms(None, text, lint.DEFAULT_INCLUDE)
    assert (text.splitlines()[at - 1].strip(), name, rule) == (line, "check", "D17")
    assert "hand pointer cast" in msg


def test_typed_access_and_registered_accessor():
    text = source("use(&entry, tab->field, (u8 *)&tab->field, PS1_GET_WORD_HI_U16(((Entry *)bytes)->field));")
    assert lint.promotion_forms(None, text, lint.DEFAULT_INCLUDE) == []


def test_multiline_split_marker_still_checks_hand_cast():
    text = source("use((Entry *)bytes);", MARK.replace("word read", "word\n read"))
    findings = lint.promotion_forms(None, text, lint.DEFAULT_INCLUDE)
    assert [(line, name, rule) for line, name, rule, _ in findings] == [(4, "check", "D17"), (8, "check", "D17")]
    assert "one line" in findings[0][3] and "hand pointer cast" in findings[1][3]
    assert lint.promotion_forms(text, source("use((Entry *)bytes);"), lint.DEFAULT_INCLUDE) == []


def test_range_counts_only_added_casts():
    line = "use((Entry *)bytes);"
    before = source(line)
    assert lint.promotion_forms(before, source("use(&entry);\n    " + line), lint.DEFAULT_INCLUDE) == []
    [(at, _, _, _)] = lint.promotion_forms(before, source(line + "\n    " + line), lint.DEFAULT_INCLUDE)
    assert at == len(before.splitlines())


def test_promoted_scalar_extern_walk(tmp_path):
    (tmp_path / "slots.h").write_text("extern u32 slot;\nextern u32 next_slot;\n")
    text = ('#include "slots.h"\nvoid walk(int i) {\n'
            '    *PS1_P(u32, PS1_A(&slot) + i * sizeof(slot)) = 7;\n}\n')
    old = "#ifdef NON_MATCHING\n" + text + "#endif\n"
    [(line, name, rule, _)] = lint.promotion_forms(old, text, str(tmp_path))
    assert (line, name, rule) == (3, "walk", "D19")
    assert lint.promotion_forms(text, text.replace("7;", "9;"), str(tmp_path)) == []
    (tmp_path / "slots.h").write_text("extern u32 slot[2];\n")
    assert lint.promotion_forms(old, text, str(tmp_path)) == []
    assert lint.promotion_forms(old, text.replace("*PS1_P(u32, PS1_A(&slot) + i * sizeof(slot))", "slot[i]"), str(tmp_path)) == []


@pytest.mark.parametrize("alias, target", [("STG_SET_HALF_PAIR", "PS1_SET_HALF_PAIR"),
                                          ("STG_SET_HALF_BYTE_BYTE_WORD", "PS1_SET_HALF_BYTE_BYTE_WORD")])
def test_range_reads_named_revision_and_locates_marker_and_alias(tmp_path, alias, target):
    def git(*args):
        return subprocess.check_output(["git", *args], cwd=tmp_path, text=True).strip()

    git("init", "-q")
    git("config", "user.name", "Fixture")
    git("config", "user.email", "fixture@example.invalid")
    git("commit", "-qm", "base", "--allow-empty")
    base = git("rev-parse", "HEAD")
    path = tmp_path / "src/ovl/st00/test.c"
    path.parent.mkdir(parents=True)
    inc = tmp_path / "include"
    inc.mkdir()
    (inc / "test.h").write_text("/* ps1-split macros: REG_PAIR */\n"
                                "#ifdef VERSION_PC\n#define REG_PAIR(x) ((x) + 1)\n"
                                "#else\n#define REG_PAIR(x) (x)\n#endif\n"
                                f"#define {target}(x) (x)\n#define {alias}(x) {target}(x)\n")
    good = '#include "test.h"\n' + MARK + "int pair(int x) { return REG_PAIR(x); }\n"
    bad = good.replace("return REG_PAIR(x)", f"return {alias}(x) + REG_PAIR(x)")
    bad += MARK.replace("word read", "word\n read") + "int camera(void) { return 1; }\n"
    path.write_text(bad)
    git("add", ".")
    git("commit", "-qm", "review reductions")
    tip = git("rev-parse", "HEAD")
    path.write_text(good)
    for script, opts in (("devicelint.py", []), ("fakematch.py", ["--check"])):
        r = subprocess.run([sys.executable, str(TOOLS / script), *opts, "--range", base, "--head", tip],
                           cwd=tmp_path, text=True, capture_output=True)
        assert r.returncode == 1, r.stderr
        assert "test.c:3: pair:" in r.stdout and f"unregistered alias {alias}" in r.stdout
        assert "test.c:4: camera:" in r.stdout and "marker must be on one line" in r.stdout
    assert not lint.lint_source(None, good, str(inc))

"""The lint baseline and fakematch's macro expansion swap proof (DE2ACC-Q1 (a), user 2026-12-07; m7-macroproof1).

A body changed only by a proved swap (an expression replaced by a macro call with identical PS1 and PC preprocessed tokens) keeps its
`config/lint_baseline/` entries ([P20]); an unproven edit counts them again. Synthetic C and headers only."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import lint_accepted  # noqa: E402

TOOLS = ROOT / "tools"
UNIT = "src/ovl/st05/title_intro_raid_scenes.c"
# The D7 shape of tests/test_lint_baseline.py (an address held across a call for one later read), plus one call argument that the
# swap replaces by the accessor macro.
SRC = ('#include "pos.h"\nvoid Table_lookup_entry_stage(StgRec *a);\nvoid use(SVECTOR *v);\n\nvoid func_80101000(StgRec *a) {\n'
       "    u8 *g = (u8 *)a + 0x348;\n    use((SVECTOR *)D_800B51C4);\n    if (a->f03 == 2) {\n        Table_lookup_entry_stage(a);\n"
       "        return;\n    }\n    a->f56 = g[0];\n    Table_lookup_entry_stage(a);\n}\n")
POS_H = ("typedef struct SVECTOR { short vx, vy, vz, pad; } SVECTOR;\nextern short D_800B51C4[];\n"
         "#define POS_SV() ((SVECTOR *)D_800B51C4)\n#define POS_OFF() ((SVECTOR *)(D_800B51C4 + 1))\n")


def run(cwd, *args, ok=(0,)):
    r = subprocess.run(list(args), cwd=cwd, capture_output=True, text=True)
    assert r.returncode in ok, r.stdout + r.stderr
    return r


def commit(repo, files, msg):
    for path, text in files.items():
        p = repo / path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
    run(repo, "git", "add", "-A")
    run(repo, "git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", msg)
    return run(repo, "git", "rev-parse", "HEAD").stdout.strip()


def py(repo, tool, *args, ok=(0, 1)):
    return run(repo, sys.executable, str(TOOLS / tool), *args, ok=ok)


@pytest.fixture
def repo(tmp_path):
    run(tmp_path, "git", "init", "-q")
    base = commit(tmp_path, {
        UNIT: SRC, "include/pos.h": POS_H, "config/symbols.us.ovl.st05.txt": "Table_lookup_entry_stage = 0x8002F9C4;\n",
        "config/units.us.yaml": "overlays: {compiler: overlays}\n",
        "config/compilers.yaml": ("default: {g: 0, cpp: {flags: [-undef, -nostdinc, -Iinclude]}}\n"
                                  "units: {overlays: {cpp: {flags: [-undef, -nostdinc, -Iinclude, -DVERSION_US]}}}\n")}, "base")
    py(tmp_path, "lint_accepted.py", "--baseline", base, "--tool", "devicelint", "--write", ok=(0,))
    entries = lint_accepted.Baseline(root=str(tmp_path)).entries()
    assert any(e["rule"] == "D7 early-address" for e in entries), entries
    return tmp_path, base


def test_a_proved_expansion_swap_keeps_the_baseline_finding(repo):
    repo, base = repo
    head = commit(repo, {UNIT: SRC.replace("use((SVECTOR *)D_800B51C4)", "use(POS_SV())")}, "accessor")
    r = py(repo, "devicelint.py", "--range", base, head)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "BASELINE (bl-devicelint-ovl.st05-func_80101000-" in r.stdout and "[D7 early-address]" in r.stdout, r.stdout
    assert "devicelint --range: 0 finding(s)," in r.stderr, r.stderr


@pytest.mark.parametrize("new", [
    pytest.param("use(POS_OFF())", id="expansion-differs"),
    pytest.param("use(((SVECTOR *)D_800B51C4))", id="parens-without-macro"),
])
def test_an_unproved_edit_counts_the_baseline_finding_again(repo, new):
    repo, base = repo
    head = commit(repo, {UNIT: SRC.replace("use((SVECTOR *)D_800B51C4)", new)}, "edit")
    r = py(repo, "devicelint.py", "--range", base, head)
    assert r.returncode == 1 and "[D7 early-address]" in r.stdout, r.stdout + r.stderr
    assert "BASELINE (bl-devicelint-ovl.st05-func_80101000-" not in r.stdout, r.stdout


# Stale-entry reporting (m7-macroproof1fix1, macroproof1 review P2 #1): a second call argument whose D2 finding (a term multiplied by
# literal 0) a proved swap can remove, beside the D7 shape the swap keeps.
SRC_D2 = (SRC.replace("void use(SVECTOR *v);\n", "void use(SVECTOR *v);\nvoid put(int v);\n")
          .replace("    use((SVECTOR *)D_800B51C4);\n", "    use((SVECTOR *)D_800B51C4);\n    put(D_800B51C8 * 0);\n"))
POS_H_D2 = POS_H + "extern int D_800B51C8;\n#define ZERO_TERM() (D_800B51C8 * 0)\n"
STALE_ID = "BASELINE STALE (bl-devicelint-ovl.st05-func_80101000-"


@pytest.fixture
def repo_d2(tmp_path):
    run(tmp_path, "git", "init", "-q")
    base = commit(tmp_path, {
        UNIT: SRC_D2, "include/pos.h": POS_H_D2, "config/symbols.us.ovl.st05.txt": "Table_lookup_entry_stage = 0x8002F9C4;\n",
        "config/units.us.yaml": "overlays: {compiler: overlays}\n",
        "config/compilers.yaml": ("default: {g: 0, cpp: {flags: [-undef, -nostdinc, -Iinclude]}}\n"
                                  "units: {overlays: {cpp: {flags: [-undef, -nostdinc, -Iinclude, -DVERSION_US]}}}\n")}, "base")
    py(tmp_path, "lint_accepted.py", "--baseline", base, "--tool", "devicelint", "--write", ok=(0,))
    rules = {e["rule"] for e in lint_accepted.Baseline(root=str(tmp_path)).entries()}
    assert {"D7 early-address", "D2 cancelling-ops"} <= rules, rules
    return tmp_path, base


def test_a_proved_swap_that_removes_a_baselined_finding_reports_it_stale(repo_d2):
    repo, base = repo_d2
    head = commit(repo, {UNIT: SRC_D2.replace("put(D_800B51C8 * 0)", "put(ZERO_TERM())")}, "zero term macro")
    r = py(repo, "devicelint.py", "--range", base, head)
    assert r.returncode == 0 and "[D7 early-address]" in r.stdout and "[D2" not in r.stdout, r.stdout + r.stderr
    r = py(repo, "lint_accepted.py", "--stale", base, head)
    assert r.returncode == 1, r.stdout + r.stderr
    stale = [x for x in r.stdout.splitlines() if x.startswith(STALE_ID)]
    assert len(stale) == 1 and "[D2 cancelling-ops] a term is multiplied by literal 0" in stale[0], r.stdout
    assert "[D7 early-address]" not in r.stdout, r.stdout                 # still found, still matched: not stale
    assert "lint_accepted --stale: 1 stale baseline entry" in r.stderr, r.stderr


def test_a_proved_swap_that_keeps_the_baselined_findings_reports_none_stale(repo_d2):
    repo, base = repo_d2
    head = commit(repo, {UNIT: SRC_D2.replace("use((SVECTOR *)D_800B51C4)", "use(POS_SV())")}, "accessor")
    r = py(repo, "devicelint.py", "--range", base, head)
    assert r.returncode == 0 and r.stdout.count("BASELINE (bl-devicelint-ovl.st05-func_80101000-") == 2, r.stdout + r.stderr
    r = py(repo, "lint_accepted.py", "--stale", base, head)
    assert r.returncode == 0 and "BASELINE STALE" not in r.stdout, r.stdout + r.stderr
    assert "lint_accepted --stale: 0 stale baseline entries" in r.stderr, r.stderr


def test_an_unproved_edit_that_removes_a_finding_is_not_judged_stale(repo_d2):
    """Without a proved swap no entry is carried: the range check counts the function's other findings again; --stale is silent."""
    repo, base = repo_d2
    head = commit(repo, {UNIT: SRC_D2.replace("put(D_800B51C8 * 0)", "put(D_800B51C8)")}, "edit")
    r = py(repo, "lint_accepted.py", "--stale", base, head)
    assert r.returncode == 0 and "BASELINE STALE" not in r.stdout, r.stdout + r.stderr


def test_a_proved_swap_then_a_proved_function_rename_still_reports_it_stale(repo_d2):
    """The swap removes the D2 finding, then a [sym] commit names the function with its symbol row: the shared proof carries the
    entry under the function's current name, so the D2 entry is still reported stale and the D7 entry stays baselined
    (m7-macroproof1fix2, macroproof1fix1 review P2 #1)."""
    repo, base = repo_d2
    swapped = SRC_D2.replace("put(D_800B51C8 * 0)", "put(ZERO_TERM())")
    commit(repo, {UNIT: swapped}, "zero term macro")
    head = commit(repo, {UNIT: swapped.replace("void func_80101000", "void Stg_test_hold"),
                         "config/symbols.us.ovl.st05.txt": "Table_lookup_entry_stage = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"},
                  "[sym] st05: name it")
    r = py(repo, "devicelint.py", "--range", base, head)
    assert r.returncode == 0 and "[D7 early-address]" in r.stdout and "[D2" not in r.stdout, r.stdout + r.stderr
    assert "BASELINE (bl-devicelint-ovl.st05-func_80101000-" in r.stdout, r.stdout
    r = py(repo, "lint_accepted.py", "--stale", base, head)
    assert r.returncode == 1, r.stdout + r.stderr
    stale = [x for x in r.stdout.splitlines() if x.startswith(STALE_ID)]
    assert len(stale) == 1 and "[D2 cancelling-ops] a term is multiplied by literal 0" in stale[0], r.stdout
    assert "[D7 early-address]" not in r.stdout, r.stdout
    assert "lint_accepted --stale: 1 stale baseline entry" in r.stderr, r.stderr

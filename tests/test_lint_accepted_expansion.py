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
UNIT = "src/ovl/st05/text.c"
# The D7 shape of tests/test_lint_baseline.py (an address held across a call for one later read), plus one call argument that the
# swap replaces by the accessor macro.
SRC = ('#include "pos.h"\nvoid func_8002F9C4(StgRec *a);\nvoid use(SVECTOR *v);\n\nvoid func_80101000(StgRec *a) {\n'
       "    u8 *g = (u8 *)a + 0x348;\n    use((SVECTOR *)D_800B51C4);\n    if (a->f03 == 2) {\n        func_8002F9C4(a);\n"
       "        return;\n    }\n    a->f56 = g[0];\n    func_8002F9C4(a);\n}\n")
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
        UNIT: SRC, "include/pos.h": POS_H, "config/symbols.us.ovl.st05.txt": "func_8002F9C4 = 0x8002F9C4;\n",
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

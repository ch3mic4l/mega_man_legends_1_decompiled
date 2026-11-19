"""tools/settingprobe.py, the compiler-setting probe: the matrix (exact labels and counts), the body splice, and the
refusals (an unknown function, a body without the function, an output directory inside the repository), on fakes;
no game data, no compile."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT))
import diff  # noqa: E402
import settingprobe as sp  # noqa: E402

COMP = {"cc1": {"version": "2.7.2-psx", "path": "bin/gcc-2.7.2-psx/cc1"}, "opt": "-O2", "g": 32, "char": "unsigned",
        "aspsx": "2.56"}


def test_matrix_counts_and_labels():
    rows = sp.matrix(COMP)
    labels = [r[0] for r in rows]
    assert labels[0] == "cur" and len(rows) == 50 and len(set(labels)) == 50
    assert [lab for lab in labels if lab.startswith("G")] == ["G0", "G4", "G8", "G16", "G32", "G64"]
    assert sum(lab.startswith("f:") for lab in labels) == 20
    assert sum(lab.startswith("cc:") for lab in labels) == 12
    assert sum(lab.startswith("as:") for lab in labels) == 6
    combos = {r[0]: r[1]["opt"] for r in rows if r[0].startswith("O2+")}
    assert combos == {"O2+nosched": "-O2 -fno-schedule-insns -fno-schedule-insns2",
                      "O2+nocse": "-O2 -fno-gcse -fno-expensive-optimizations"}
    o3 = dict((r[0], r[1]) for r in rows)["O3"]
    assert o3["opt"] == "-O3" and COMP["opt"] == "-O2"  # the file's comp is never mutated
    cc = dict((r[0], r) for r in rows)["cc:2.6.3-psx/G8"]
    assert cc[1]["cc1"]["path"] == "bin/gcc-2.6.3-psx/cc1" and cc[2] == 8


def test_pairs_count():
    rows = sp.pairs(COMP)
    assert len(sp.PAIR_FLAGS) == 19 and len(rows) == 4 * 171 == 684
    assert rows[0][0] == "p:2.7.2-psx:-fno-schedule-insns+-fno-schedule-insns2"
    assert all(r[2] == 32 for r in rows)
    assert sp.by_label(COMP, "p:2.8.1-psx:-fno-force-mem+-fno-common")[1]["opt"] == "-O2 -fno-force-mem -fno-common"
    with pytest.raises(sp.ProbeError):
        sp.by_label(COMP, "f:-fno-such-flag")


SRC = """/* a file */
#ifdef NON_MATCHING
extern int g;
void func_80000000(void) {
    g = 1; /* } in a comment */
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/x", func_80000000);
#endif
void other(void) { func_80000000(); }
"""


def test_splice_replaces_only_the_definition():
    out = sp.splice(SRC, "func_80000000", "void func_80000000(void) {\n    g = 2;\n}\n")
    assert "g = 2;" in out and "g = 1;" not in out
    assert 'INCLUDE_ASM("asm/us/main/nonmatchings/x", func_80000000);' in out
    assert out.endswith("void other(void) { func_80000000(); }\n")
    with pytest.raises(sp.ProbeError, match="no definition of"):
        sp.splice(SRC, "func_80000000", "void func_80000001(void) {}\n")
    with pytest.raises(sp.ProbeError, match="no definition in the file"):
        sp.splice(SRC, "func_80000002", "void func_80000002(void) {}\n")


def test_unknown_function_refused(monkeypatch, capsys):
    def resolve(root, func, unit=None):
        raise diff.DiffError(f"no unit has a function named {func}")
    monkeypatch.setattr(sp.diff, "resolve", resolve)
    assert sp.main(["func_DEADBEEF"]) == 2
    assert "settingprobe: error: no unit has a function named func_DEADBEEF" in capsys.readouterr().err


def test_out_inside_repo_refused(monkeypatch, capsys):
    monkeypatch.setattr(sp.diff, "resolve", lambda root, func, unit=None: {"name": "main/x", "source": "src/x.c",
                                                                          "target": "expected/x.o", "base": "build/x.o"})
    monkeypatch.setattr(sp.m2ctx, "unit_compiler", lambda name, source=None: COMP)
    assert sp.main(["func_80000000", "--out", str(ROOT / "build" / "probe")]) == 2
    assert "inside the repository" in capsys.readouterr().err
    assert not (ROOT / "build" / "probe").exists()


def test_list_prints_every_variant(monkeypatch, capsys):
    monkeypatch.setattr(sp.diff, "resolve", lambda root, func, unit=None: {"name": "main/x", "source": "src/x.c",
                                                                          "target": "expected/x.o", "base": "build/x.o"})
    monkeypatch.setattr(sp.m2ctx, "unit_compiler", lambda name, source=None: COMP)
    assert sp.main(["func_80000000", "--list", "--pairs"]) == 0
    lines = capsys.readouterr().out.splitlines()
    assert len(lines) == 50 + 684
    assert lines[0] == "cur\t2.7.2-psx -O2 -G32 char=unsigned aspsx=2.56"

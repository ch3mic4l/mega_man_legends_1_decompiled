"""tools/pc/functest_cov.py: the command plan (which commands rerun, and where their files go); no build, no gcov."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import functest_cov as fc  # noqa: E402

CMDS = [
    "gcc -O2 -MMD -MF build/pc/obj/src/a.o.d -c src/a.c -o build/pc/obj/src/a.o",
    "gcc -O2 -MMD -MF build/pc/obj/src/b.o.d -c src/b.c -o build/pc/obj/src/b.o",
    "gcc -O2 -MMD -MF build/pc/obj/src/ab.o.d -c src/ab.c -o build/pc/obj/src/ab.o",
    "gcc -O2 -MMD -MF build/pc/functest/a.dbl.o.d -c src/a.c -o build/pc/functest/a.dbl.o",
    "objcopy --weaken-symbol=F build/pc/functest/a.dbl.o build/pc/functest/a.weak.o",
    "rm -f build/pc/libgame.a && ar rcs build/pc/libgame.a build/pc/obj/src/a.o build/pc/obj/src/b.o",
    ".venv/bin/python tools/pc/ovl_link.py --id st01 --elf x.elf --out build/pc/ovl/st01.o build/pc/obj/src/ab.o",
    "gcc -m64 -o build/pc/pc_functest build/pc/functest/a.weak.o build/pc/libgame.a build/pc/ovl/st01.o -lm && "
    ".venv/bin/python tools/pc/build_rev.py --write build/pc/pc_functest",
]


def test_outputs():
    assert fc.outputs(CMDS[0]) == ["build/pc/obj/src/a.o"]
    assert fc.outputs(CMDS[4]) == ["build/pc/functest/a.weak.o"]
    assert fc.outputs(CMDS[5]) == ["build/pc/libgame.a"]
    assert fc.outputs(CMDS[6]) == ["build/pc/ovl/st01.o"]


def test_plan_moves_changed_paths_and_reruns_downstream_only():
    steps = fc.plan(CMDS, ["src/a.c"])
    # both compiles of src/a.c, the weaken, the archive and the link; not b.c, ab.c or the overlay link
    assert len(steps) == 5
    assert steps[0] == ("gcc -O2 -MMD -MF build/pc-cov/build/pc/obj/src/a.o.d -O0 --coverage -c src/a.c "
                        "-o build/pc-cov/build/pc/obj/src/a.o")
    assert "build/pc-cov/build/pc/functest/a.weak.o" in steps[2]
    assert "ar rcs build/pc-cov/build/pc/libgame.a build/pc-cov/build/pc/obj/src/a.o build/pc/obj/src/b.o" in steps[3]
    assert steps[4].startswith("gcc --coverage -m64 -o build/pc-cov/build/pc/pc_functest build/pc-cov/build/pc/functest/a.weak.o "
                               "build/pc-cov/build/pc/libgame.a build/pc/ovl/st01.o -lm && ")
    assert steps[4].endswith("build_rev.py --write build/pc-cov/build/pc/pc_functest")
    assert not any("src/ab.c" in s or "src/b.c" in s for s in steps)


def test_plan_overlay_chain():
    steps = fc.plan(CMDS, ["src/ab.c"])
    assert len(steps) == 3
    assert "--out build/pc-cov/build/pc/ovl/st01.o build/pc-cov/build/pc/obj/src/ab.o" in steps[1]
    assert "build/pc-cov/build/pc/ovl/st01.o" in steps[2] and "build/pc/libgame.a" in steps[2]


def test_plan_unknown_source_is_a_setup_error():
    try:
        fc.plan(CMDS, ["src/none.c"])
    except fc.SetupError:
        return
    raise AssertionError("expected SetupError")


def test_final_rows_are_the_22():
    assert len(fc.FINAL) == 22 and len({r for r, *_ in fc.FINAL}) == 22


def test_cases_of_one_test_run_together():
    cases = [("F194", "t1", "a.c", "f", "a.c"), ("F215", "t2", "b.c", "g", "b.c"), ("F232", "t1", "c.c", "f", "c.c"),
             ("-", "t3", "d.c", "h", "d.c"), ("-", "t2", "e.c", "k", "e.c")]
    assert [c[0] for c in fc.by_test(cases)] == ["F194", "F232", "F215", "-", "-"]
    assert [c[1] for c in fc.by_test(cases)] == ["t1", "t1", "t2", "t2", "t3"]

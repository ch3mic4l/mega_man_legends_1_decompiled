"""tools/pc/jitter_play.py's count of image rebuilds (m7-jitter20c review, finding 1; m7-reactive20afix1): made-up views, no game;
and the full launcher's path to it (m7-reactive20afix2): tools/pc/jitter_play.sh itself with stand-in build tools, window() without J_REV."""
import contextlib
import io
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import jitter_play as jp  # noqa: E402

VIEW = "1 2 0 3 0 0 0 0 0 100 200 300 0 0".split()       # stage area scene screen page movie load fade placed x y z yaw pitch
PRINTED = "image-rebuild move=0 presenter=0 from=1 scale=2\nimage-rebuild move=1 presenter=1 from=2 scale=2\n"


def views(steps=(5,)):
    """Twelve passes: the first picture, then nothing changes but the image set at the passes of `steps`, each with its reset."""
    rows, made = [], 2
    for p in range(1, 13):
        made += p in steps
        cut = "1" if p == 1 or p in steps else "0"
        rows.append([str(p), cut, cut, *VIEW, str(made)])
    return rows


def counted(trace):
    with contextlib.redirect_stdout(io.StringIO()):
        return jp.cuts(trace)


def test_one_rebuild_in_the_views_and_one_printed_passes():
    assert jp.rebuilds(counted(views()), PRINTED).startswith("image rebuilds: 1 in the views, the renderer printed ['image-rebuild move=1 presenter=1 ")


def test_a_second_generation_step_with_its_own_reset_is_refused():
    bad = jp.extra_rebuild(views())
    stats = counted(bad)            # the cut check alone accepts it: the fault of the review
    assert stats["recreated"] == 2 and not stats["missed"] and not stats["false"]
    with pytest.raises(ValueError, match="image rebuilds: 2 in the views, 1 printed"):
        jp.rebuilds(stats, PRINTED)
    assert [r[-1] for r in bad] != [r[-1] for r in views()] and bad[4] == views()[4]


@pytest.mark.parametrize("printed, told", [("", "1 in the views, 0 printed"), (PRINTED + PRINTED, "1 in the views, 2 printed"),
                                           (PRINTED.replace("presenter=1", "presenter=0"), "1 in the views, 0 printed")])
def test_the_renderer_s_lines_must_say_the_same(printed, told):
    with pytest.raises(ValueError, match=told):
        jp.rebuilds(counted(views()), printed)


def test_no_rebuild_at_all_is_refused():
    with pytest.raises(ValueError, match="0 in the views, 1 printed"):
        jp.rebuilds(counted(views(steps=())), PRINTED)


# ---- the ordinary launcher (no J_REV): m7-reactive20afix1 review, finding 1 ----
# The full `bash tools/pc/jitter_play.sh` built its tip without the renderer's line and jitter_play.py's window() skipped rebuilds().
# Both halves are run here the way the full entry runs them: the launcher's own text from its first line (mode compile-only: the
# full run's path up to the link, on any machine) over the real renderer and game sources, and window() without J_REV over the
# lines the renderer really printed (MJS 261226-214427-884dde, `jitter_play.sh window` at 89110e961d, the "on" run).
ROOT = Path(__file__).resolve().parents[1]
REAL = ["image-rebuild move=0 presenter=0 from=1 scale=2", "image-rebuild move=1 presenter=1 from=2 scale=2",
        "image-rebuild move=1 presenter=0 from=3 scale=2"]
STEP = 213      # the pass whose view first showed the new image set in that run
TRACE = 'printf("image-rebuild move='
GIT = """#!/bin/bash
case "$1 $2" in
"rev-parse HEAD") echo 0123456789012345678901234567890123456789 ;;
"cat-file -e") exit 0 ;;
"diff --quiet") exit 0 ;;
"diff 265ee73d3db13364d4e1b242c9e6b0637ab7d6fb") cat "$STUB/tip.patch" ;;
*) echo "stub git: $*" >&2; exit 97 ;;
esac
"""
MAKE = """#!/bin/bash
case "$1" in
all) ;;
pc-vk-game) mkdir -p build/pc; cat src/marker.c $STUB_SOURCES >build/pc/pc_game ;;
*) echo "stub make: $*" >&2; exit 97 ;;
esac
"""
PYTHON = """#!/bin/bash
[[ "$*" == *kept-name* ]] && echo kit
exit 0
"""
PATCH = """--- a/src/marker.c
+++ b/src/marker.c
@@ -1 +1 @@
-built from the base
+built from the tip
"""


def launcher(tmp_path, renderer=None, sources="src/pc/gpu/vk/gpu_vk.c src/pc/game/pc_main.c", environment=()):
    """`bash tools/pc/jitter_play.sh compile-only` in a made-up checkout: the launcher, the renderer and the game's main file are the
    tree's own; git, make and the project's Python are stand-ins (`make pc-vk-game` joins the sources into the "program")."""
    tree, stub = tmp_path / "tree", tmp_path / "stub"
    for name in ("tools/pc/jitter_play.sh", "src/pc/gpu/vk/gpu_vk.c", "src/pc/game/pc_main.c"):
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(ROOT / name, tree / name)
    if renderer:
        gpu = tree / "src/pc/gpu/vk/gpu_vk.c"
        text = gpu.read_text()
        assert renderer[0] in text
        gpu.write_text(text.replace(*renderer))
    (tree / "src/marker.c").write_text("built from the tip\n")
    (tree / ".venv/bin").mkdir(parents=True)
    stub.mkdir()
    (stub / "tip.patch").write_text(PATCH)
    for path, text in ((stub / "git", GIT), (stub / "make", MAKE), (tree / ".venv/bin/python", PYTHON)):
        path.write_text(text)
        path.chmod(0o755)
    env = {k: v for k, v in os.environ.items() if k not in ("J_REV", "MJS_GPU")}
    env.update(PATH=f"{stub}:{env['PATH']}", STUB=str(stub), STUB_SOURCES=sources, MJS_JOB_ID="000000-000000-000000", GAME_WORK=str(tmp_path))
    env.update(environment)
    done = subprocess.run(["bash", "tools/pc/jitter_play.sh", "compile-only"], cwd=tree, env=env, capture_output=True, text=True, timeout=120)
    return done, tree / "build/pc"


def test_the_ordinary_launcher_builds_its_tip_with_the_renderer_s_line(tmp_path):
    done, built = launcher(tmp_path)
    assert done.returncode == 0, done.stderr
    tip, base = (built / "tip_game").read_text(), (built / "base_game").read_text()
    assert tip.count(TRACE) == 1 and "#define JITTER_TIP" in tip and "built from the tip" in tip
    lines = tip.splitlines()
    head = next(i for i, line in enumerate(lines) if line.startswith("static int rebuild("))
    assert lines[head + 1].strip().startswith(TRACE)        # the first line of that function
    assert TRACE not in base and "built from the base" in base and "capture_pass(ev->pass)" in base
    assert "JITTER_RESUME" not in tip and "focus-event" not in tip       # the continuation's probes stay the continuation's


def test_the_launcher_refuses_a_renderer_whose_rebuild_it_cannot_trace(tmp_path):
    done, built = launcher(tmp_path, renderer=("static int rebuild(", "static int remake("))
    assert done.returncode == 1 and "the renderer's rebuild has no trace line" in done.stderr
    assert not (built / "tip_game").exists()


def test_the_launcher_refuses_a_tip_program_without_the_line(tmp_path):
    done, _ = launcher(tmp_path, sources="src/pc/game/pc_main.c")      # the renderer is not in the "program"
    assert done.returncode == 1 and "the tip program: rebuild trace 0" in done.stderr


def window_run(monkeypatch, tmp_path, printed, steps=(STEP,)):
    """jitter_play.window() as the full run calls it (no J_REV), the game replaced by its output: one view a pass, the image set
    remade at `steps`, and the lines `printed`."""
    import steady_window_game as swg
    monkeypatch.delenv("J_REV", raising=False)
    monkeypatch.setenv("GAME_WORK", str(tmp_path))
    monkeypatch.setattr(jp.v, "PC", tmp_path)
    monkeypatch.setattr(jp.v, "sound_of", lambda wav: "sound")
    monkeypatch.setattr(jp.v, "window_sound", lambda a, b: "sound equal")
    monkeypatch.setattr(swg, "events", lambda: [])
    monkeypatch.setattr(swg, "faults_of", lambda states: [])
    made, text = 2, []
    for p in range(1, swg.END + 2):
        made += p in steps
        cut = "1" if p == 1 or p in steps else "0"
        text.append(" ".join(["view", str(p), cut, cut, *VIEW, str(made)]))
    views = "".join(line + "\n" for line in text)

    def game(work, name, args, plan):
        if name == "on":
            Path(os.environ["J_TRACE"]).write_text(views)
        return [], {}, "".join(f"P6 {p} 2\n" for p in range(1, swg.END + 2)) + "".join(x + "\n" for x in printed[:1]) + views + \
            "".join(x + "\n" for x in printed[1:]), b""
    monkeypatch.setattr(swg, "game", game)
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
        stats = jp.window()
    return stats, out.getvalue()


def test_the_full_run_s_window_counts_the_rebuilds(monkeypatch, tmp_path):
    stats, said = window_run(monkeypatch, tmp_path, REAL)
    assert stats["recreated"] == 1
    assert "image rebuilds: 1 in the views, the renderer printed ['image-rebuild move=1 presenter=1 from=2 scale=2']" in said
    assert "planted: image rebuilds: 2 in the views, 1 printed" in said and "planted: image rebuilds: 1 in the views, 0 printed" in said


@pytest.mark.parametrize("printed, steps, told", [
    ([], (STEP,), "1 in the views, 0 printed by the renderer"),                 # the full run's tip before this fix: no line at all
    (REAL + [REAL[1]], (STEP,), "1 in the views, 2 printed by the renderer"),   # the renderer made one more than the views show
    (REAL, (STEP, 500), "2 in the views, 1 printed by the renderer"),           # the review's fault: a second step with its own reset
    ([REAL[0], REAL[2]], (), "0 in the views, 0 printed by the renderer"),      # no window's picture at all
])
def test_the_full_run_s_window_refuses_another_count(monkeypatch, tmp_path, printed, steps, told):
    with pytest.raises(ValueError, match=told):
        window_run(monkeypatch, tmp_path, printed, steps)

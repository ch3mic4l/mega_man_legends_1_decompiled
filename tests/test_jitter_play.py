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
"diff 076104626f00844b2ec11931ba0b31303116af3b") cat "$STUB/tip.patch" ;;
*) echo "stub git: $*" >&2; exit 97 ;;
esac
"""
MAKE = """#!/bin/bash
echo "$*" >>"$STUB/make.log"
case "$1" in
all|pc-vk-sdk|pc-fsr-jitter-replay) ;;
pc-vk-game) mkdir -p build/pc; cat src/marker.c $STUB_SOURCES >build/pc/pc_game ;;
*) echo "stub make: $*" >&2; exit 97 ;;
esac
"""
PYTHON = """#!/bin/bash
[[ "$*" == *kept-name* ]] && echo kit
echo "$* | part=${J_PART:-} first=${J_FIRST:-} prepared=${J_PREPARED:-} kits=${JITTER_KITS:-} rev=${J_REV:-}" >>"$STUB/python.log"
exit 0
"""
PATCH = """--- a/src/marker.c
+++ b/src/marker.c
@@ -1 +1 @@
-built from the base
+built from the tip
"""


SOURCES = ("src/pc/gpu/vk/gpu_vk.c", "src/pc/game/pc_main.c", "src/pc/sdl/video.c", "src/main/world_draw.c")


def launcher(tmp_path, renderer=None, sources="src/pc/gpu/vk/gpu_vk.c src/pc/game/pc_main.c", environment=(), mode=("compile-only",),
             changed=None):
    """`bash tools/pc/jitter_play.sh compile-only` in a made-up checkout: the launcher, the renderer and the game's main file are the
    tree's own; git, make and the project's Python are stand-ins (`make pc-vk-game` joins the sources into the "program")."""
    tree, stub = tmp_path / "tree", tmp_path / "stub"
    for name in ("tools/pc/jitter_play.sh", "tools/pc/jitter_sdk.sh", *SOURCES):
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(ROOT / name, tree / name)
    if changed:
        text = (tree / changed[0]).read_text()
        assert changed[1] in text
        (tree / changed[0]).write_text(text.replace(*changed[1:]))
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
    done = subprocess.run(["bash", "tools/pc/jitter_play.sh", *mode], cwd=tree, env=env, capture_output=True, text=True, timeout=120)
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


# ---- `resume` at the tree it is called from (m7-fsrjoin20a, OPEN A of m7-reactive20afix2) ----
# The launcher's own text again, from its first line, with the stand-in tools: which prepared set it takes, what it builds and what it
# hands to jitter_play.py. Then jitter_play.resume() itself with the game replaced by what a group gives back.
REV = "0123456789012345678901234567890123456789"       # the stand-in git's HEAD
PREPARED, FIRST, JOB = "261227-000001-aaaaaa", "261227-000002-bbbbbb", "261227-000003-cccccc"


def prepared(tmp_path, ready=f"{REV} {PREPARED}\n", without=()):
    """A prepare job's folder as `jitter_play.sh prepare` leaves it (made-up cards: no game data here)."""
    src = tmp_path / "jobs" / PREPARED / "work" / "jitter-cards"
    (src / "cards").mkdir(parents=True)
    (src / "cards" / "town-scene2.mcd").write_text("a made-up card\n")
    (src / "generator").write_text("the generator\n")
    (src / "kits" / "kit").mkdir(parents=True)
    (src / "ready").write_text(ready)
    (tmp_path / "kit").mkdir()                      # the renderer's kit, where a card job finds it ($GAME_WORK)
    for name in without:
        target = src / name
        shutil.rmtree(target) if target.is_dir() else target.unlink()
    return src


def resumed(tmp_path, mode, **more):
    env = {"MJS_GPU": "1", "J_JOBS": str(tmp_path / "jobs"), **more.pop("environment", {})}
    done, built = launcher(tmp_path, sources=" ".join(SOURCES), environment=env, mode=mode, **more)
    log = lambda name: (tmp_path / "stub" / name).read_text().splitlines() if (tmp_path / "stub" / name).exists() else []  # noqa: E731
    return done, built, log("python.log"), log("make.log")


def test_resume_plays_every_group_at_the_tree_it_is_called_from(tmp_path):
    src = prepared(tmp_path)
    done, built, python, make = resumed(tmp_path, ("resume", PREPARED))
    assert done.returncode == 0, done.stderr
    told = f"part=all first= prepared={PREPARED} kits={src}/kits rev={REV}"
    assert python[-1] == f"tools/pc/gpu_run.py -- .venv/bin/python -u tools/pc/jitter_play.py resume | {told}"
    checked = [i for i, line in enumerate(python) if line.startswith("-u tools/pc/jitter_play.py verify ")]
    assert checked == [0]                                   # the set is judged before anything is built
    assert any(line.startswith(f"tools/pc/fsr_kept.py restore {src}/kits/kit ") for line in python)       # the prepared kit, not a build
    assert not any("pc-vk-sdk" in line for line in make) and "pc-fsr-jitter-replay" in make
    assert (built / "frame/cards/town-scene2.mcd").read_text() == "a made-up card\n" and (built / "generator").read_text() == "the generator\n"
    tip, base = (built / "tip_game").read_text(), (built / "base_game").read_text()
    # the reference program of the first group and this tree's tip with every probe: nothing of an older tree
    assert "built from the base" in base and TRACE not in base and "JITTER_RESUME" not in base and "focus-event" not in base
    assert "built from the tip" in tip and tip.count(TRACE) == 1 and tip.count('printf("focus-event %d') == 2
    assert tip.count("jitter_caption") == 3 and "#define JITTER_RESUME" in tip and "#define JITTER_TIP" in tip
    assert "/mjs/jobs/261226" not in "\n".join(python)


def test_the_probes_of_resume_compile_on_any_machine(tmp_path):
    """`compile-only probes`: the same two programs without a card or a prepared set (a CPU job proves that the probes still compile)."""
    (tmp_path / "kit").mkdir()
    done, built, python, _ = resumed(tmp_path, ("compile-only", "probes"), environment={"MJS_GPU": ""})
    assert done.returncode == 0, done.stderr
    tip = (built / "tip_game").read_text()
    assert tip.count('printf("focus-event %d') == 2 and tip.count("jitter_caption") == 3 and "#define JITTER_RESUME" in tip
    assert "JITTER_RESUME" not in (built / "base_game").read_text() and not any("jitter_play.py" in line for line in python)


def test_resume_in_two_card_jobs(tmp_path):
    prepared(tmp_path)
    done, built, python, make = resumed(tmp_path, ("resume", PREPARED, "first"))
    assert done.returncode == 0, done.stderr
    assert python[-1].endswith(f"jitter_play.py resume | part=first first= prepared={PREPARED} kits={tmp_path}/jobs/{PREPARED}/work/jitter-cards/kits rev={REV}")
    assert (built / "base_game").exists() and "pc-fsr-jitter-replay" in make
    shutil.rmtree(tmp_path / "tree")
    shutil.rmtree(tmp_path / "stub")
    done, built, python, make = resumed(tmp_path, ("resume", PREPARED, "rest", FIRST))
    assert done.returncode == 0, done.stderr
    assert python[-1].split(" | ")[1].startswith(f"part=rest first={FIRST} prepared={PREPARED} ")
    assert not (built / "base_game").exists() and "pc-fsr-jitter-replay" not in make       # the reference twin and the capture are the first job's
    assert "#define JITTER_RESUME" in (built / "tip_game").read_text()


@pytest.mark.parametrize("mode, told", [
    (("resume",), "usage: jitter_play.sh resume PREPARED"), (("resume", "261227-000001"), "usage:"), (("resume", PREPARED, "rest"), "usage:"),
    (("resume", PREPARED, "first", FIRST), "usage:"), (("resume", PREPARED, "rest", "the-first"), "usage:"),
    (("resume", PREPARED, "window"), "usage:"), (("resume", PREPARED, "all", FIRST), "usage:")])
def test_resume_refuses_another_call(tmp_path, mode, told):
    prepared(tmp_path)
    done, built, python, _ = resumed(tmp_path, mode)
    assert done.returncode == 2 and told in done.stderr and python == [] and not built.exists()


@pytest.mark.parametrize("ready, without, told", [
    (None, ("ready",), "no prepared set at"),                             # a prepare job that did not end: `ready` is its last file
    (None, ("cards",), "no prepared set at"), (None, ("generator",), "no prepared set at"), (None, ("",), "no prepared set at"),
    (f"{'f' * 40} {PREPARED}\n", (), "a foreign prepared set"),            # the cards of another tree (89110e961d's, say)
    (f"{REV} {FIRST}\n", (), "a foreign prepared set"),                    # another job's folder copied here
    (f"{REV}\n", (), "a foreign prepared set")])
def test_resume_refuses_a_missing_or_foreign_prepared_set(tmp_path, ready, without, told):
    prepared(tmp_path, **({"ready": ready} if ready else {}), without=without)
    done, built, python, make = resumed(tmp_path, ("resume", PREPARED))
    assert done.returncode == 1 and told in done.stderr
    assert python == [] and make == [] and not built.exists()            # nothing was verified, built or played


@pytest.mark.parametrize("changed, told", [
    (("src/pc/sdl/video.c", "v->unfocused = 1;", "v->unfocused = !0;"), "the window's focus has not its two trace lines"),
    (("src/main/world_draw.c", "void Debug_draw_text(void) {", "void Debug_draw_text(void)\n{"), "the caption is not drawn where it was"),
    (("src/main/world_draw.c", "    addPrim(order_entry, draw_mode);", "    addPrim(order_entry,  draw_mode);"), "the caption is not drawn where it was")])
def test_resume_refuses_a_tree_its_probes_do_not_fit(tmp_path, changed, told):
    prepared(tmp_path)
    done, built, python, _ = resumed(tmp_path, ("resume", PREPARED), changed=changed)
    assert done.returncode == 1 and told in done.stderr
    assert not (built / "tip_game").exists() and not any("jitter_play.py resume" in line for line in python)


STATS = dict(first=1, cuts=3, missed=0, false=0, map=1, scene=1, page=1, load=1, fade=1, camera=1, still=1, turn=1)


def resume_run(monkeypatch, tmp_path, part, job=JOB, first="", fail=(), captures=("played",), drop=()):
    """jitter_play.resume() as `jitter_play.sh resume` starts it, the game replaced: a group gives its counts and its lines back."""
    from collections import Counter
    work = tmp_path / "jobs" / job / "work"
    work.mkdir(parents=True)
    for name, value in dict(MJS_JOB_ID=job, J_REV=REV, J_PART=part, J_FIRST=first, J_JOBS=str(tmp_path / "jobs"), J_PREPARED=PREPARED,
                            GAME_WORK=str(work)).items():
        monkeypatch.setenv(name, value)
    monkeypatch.delenv("J_WINDOW", raising=False)
    (tmp_path / "pc").mkdir(exist_ok=True)
    monkeypatch.setattr(jp.v, "PC", tmp_path / "pc")
    calls = []

    def play(label, first, continuation=False, generator=None):
        calls.append((label, first, continuation, generator, "J_WINDOW" in os.environ))
        if label in fail:
            raise ValueError(f"{label} different state rows")
        if first:
            print("off equal", label, 7000, "passes, allocated and draws", 1, 2)
        print("cuts", label, STATS)
        if label in captures:
            print("replay", label, [("375", "6494")])
        return Counter(STATS), int(label in captures)

    def window():
        calls.append(("window", False, False, None, "J_WINDOW" in os.environ))
        return Counter(STATS)
    monkeypatch.setattr(jp, "play", play)
    monkeypatch.setattr(jp, "window", window)
    for label in drop:
        monkeypatch.setattr(jp, "OLD", [k for k in jp.OLD if k != label])
    out = io.StringIO()
    try:
        with contextlib.redirect_stdout(out):
            jp.resume()
    finally:
        (work.parent / "out.log").write_text(f"mjs-entry: rev={REV} cpus=4\n" + out.getvalue())
    (work.parent / "exit").write_text("0\n")
    return calls, out.getvalue(), work


GROUPS = "played scene machine death shop boss flight played2 mines save screens special weapons".split()


def test_resume_plays_the_thirteen_groups_and_the_window_once_each(monkeypatch, tmp_path):
    calls, said, work = resume_run(monkeypatch, tmp_path, "all")
    generator = tmp_path / "pc" / "generator"
    assert calls == [(k, k == "played", k in ("special", "weapons"), generator, False) for k in GROUPS] + [("window", False, False, None, True)]
    records = [__import__("json").loads(line) for line in (work / "jitter-results.jsonl").read_text().splitlines()]
    assert [r[:3] for r in records] == [[JOB, REV, k] for k in GROUPS + ["window"]]
    assert said.splitlines()[-1] == f"jitter-play resume: PASS 13 groups and the window at {REV}"
    assert said.count("planted: wrong group or origin") == 4 * 5 + 1 and said.count("planted: invalid cuts") == 4


@pytest.mark.parametrize("more, told", [
    (dict(fail=("boss",)), r"failed routes \['boss'\]"),            # a group whose twins differ: the others are still played, the run is red
    (dict(captures=()), "0 captures"), (dict(captures=("played", "shop")), "2 captures"),
    (dict(drop=("mines",)), "routes changed")])                     # a group left out of the list
def test_resume_refuses_a_run_that_is_short(monkeypatch, tmp_path, more, told):
    with pytest.raises(ValueError, match=told):
        resume_run(monkeypatch, tmp_path, "all", **more)
    assert "PASS" not in (tmp_path / "jobs" / JOB / "out.log").read_text()
    if "fail" in more:
        assert "FAILED boss boss different state rows" in (tmp_path / "jobs" / JOB / "out.log").read_text()
        assert "cuts weapons" in (tmp_path / "jobs" / JOB / "out.log").read_text()


def test_two_failed_groups_end_the_run(monkeypatch, tmp_path):
    with pytest.raises(ValueError, match="machine different state rows"):
        resume_run(monkeypatch, tmp_path, "all", fail=("scene", "machine"))
    assert "cuts death" not in (tmp_path / "jobs" / JOB / "out.log").read_text()


def two_jobs(monkeypatch, tmp_path, between=None, **first):
    calls, said, work = resume_run(monkeypatch, tmp_path, "first", job=FIRST, **first)
    assert [c[0] for c in calls] == GROUPS[:11] and said.splitlines()[-1].startswith("jitter-play first: PASS 11 groups at " + REV)
    assert said.splitlines()[-1].endswith(f"the rest: resume {PREPARED} rest {FIRST}")
    if between:
        between(work.parent)
    return resume_run(monkeypatch, tmp_path, "rest", first=FIRST)


def test_the_second_card_job_judges_the_first_one_s_records_with_its_own(monkeypatch, tmp_path):
    calls, said, work = two_jobs(monkeypatch, tmp_path)
    assert [c[0] for c in calls] == ["special", "weapons", "window"] and [c[2] for c in calls] == [True, True, False]
    assert f"aggregate 14 {[[FIRST, REV, k] for k in GROUPS[:11]] + [[JOB, REV, k] for k in ('special', 'weapons', 'window')]}" in said
    assert said.splitlines()[-1] == f"jitter-play resume: PASS 13 groups and the window at {REV}"
    for told in ("first part missing", "first part foreign or not ended", "first part of another revision", "first part's records are not its log's",
                 "first part without its capture or its reference twin"):
        assert "planted: " + told in said
    assert said.count("planted: first part") == 9


def edit(name, old, new):
    def change(folder):
        text = (folder / name).read_text()
        assert old in text
        (folder / name).write_text(text.replace(old, new, 1))
    return change


@pytest.mark.parametrize("between, told", [
    (lambda folder: (folder / "work" / "jitter-first.done").unlink(), "first part missing"),      # a first job cut off by its limit
    (edit("exit", "0", "124"), "first part foreign or not ended"),                                 # its last file is there, the job ended red
    (lambda folder: (folder / "exit").unlink(), "first part missing"),
    (edit("work/jitter-first.done", FIRST, PREPARED), "first part foreign or not ended"),
    (edit("out.log", "rev=" + REV, "rev=" + "f" * 40), "first part of another revision"),
    (edit("out.log", "\ncuts mines ", "\ncuts mine "), "first part's records are not its log's"),
    (lambda folder: (folder / "work" / "jitter-results.jsonl").write_text(
        "".join(line for line in (folder / "work" / "jitter-results.jsonl").read_text().splitlines(True) if '"boss"' not in line)),
     "first part's records are not its log's"),                                                     # a group dropped from the file
    (edit("out.log", "\noff equal played ", "\noff unequal played "), "first part without its capture or its reference twin")])
def test_the_second_card_job_refuses_a_first_one_that_is_not_whole(monkeypatch, tmp_path, between, told):
    with pytest.raises(ValueError, match=told):
        two_jobs(monkeypatch, tmp_path, between=between)


def test_a_first_job_with_a_failed_group_leaves_no_last_file(monkeypatch, tmp_path):
    with pytest.raises(ValueError, match=r"failed routes \['flight'\]"):
        resume_run(monkeypatch, tmp_path, "first", job=FIRST, fail=("flight",))
    assert not (tmp_path / "jobs" / FIRST / "work" / "jitter-first.done").exists()
    with pytest.raises(ValueError, match="first part missing"):
        resume_run(monkeypatch, tmp_path, "rest", first=FIRST)


# ---- the prepared cards: the card job makes none ----
def test_the_card_job_refuses_a_card_that_is_not_in_the_prepared_set(monkeypatch, tmp_path):
    """jitter_play.py verify (cards) over the tree's own moment files with an empty card cache: the first group's card is refused
    before any generator starts."""
    (tmp_path / "generator").write_text("the generator\n")
    monkeypatch.setattr(jp.v, "PC", tmp_path)
    monkeypatch.setattr(jp.v.frame_card, "CACHE", Path("build/pc/frame/no-cards-" + tmp_path.name))
    started = []
    monkeypatch.setattr(jp.v.frame_card, "replay_release", lambda *a, **k: started.append(a))
    monkeypatch.setattr(jp.v.frame_card.game_run, "run", lambda *a, **k: started.append(a))
    with pytest.raises(ValueError, match="missing card: not in the prepared set"):
        jp.cards("verify")
    assert started == []


@pytest.mark.parametrize("label", ["scene", "shop"])            # a plain card and an earned one
def test_each_kind_of_card_is_refused_when_missing(monkeypatch, tmp_path, label):
    (tmp_path / "generator").write_text("the generator\n")
    monkeypatch.setattr(jp.v.frame_card, "CACHE", Path("build/pc/frame/no-cards-" + tmp_path.name))
    started = []
    monkeypatch.setattr(jp.v.frame_card, "replay_release", lambda *a, **k: started.append(a))
    monkeypatch.setattr(jp.v.frame_card.game_run, "run", lambda *a, **k: started.append(a))
    with jp.prepared_only(), pytest.raises(ValueError, match="missing card: not in the prepared set"):
        jp.v.setup(label, tmp_path / "generator")
    assert started == []


def test_a_card_made_in_the_card_job_is_refused_and_a_prepared_one_taken(monkeypatch, tmp_path, capsys):
    (tmp_path / "generator").write_text("the generator\n")
    for made, told in ((True, "missing card: made in the card job"), (False, None)):
        monkeypatch.setattr(jp.v.frame_card, "ensure", lambda *a, made=made, **k: (tmp_path / "x.mcd", "0" * 64, made))
        with jp.prepared_only():
            if told:
                with pytest.raises(ValueError, match=told):
                    jp.v.setup("shop", tmp_path / "generator")
            else:
                assert jp.v.setup("shop", tmp_path / "generator")[2] == ["--card1", str(tmp_path / "x.mcd"), "--card1-scratch"]
    assert "junk-shop taken from the cache" in capsys.readouterr().out


def test_the_groups_with_a_card_are_all_prepared(monkeypatch, tmp_path):
    seen = []
    monkeypatch.setattr(jp.v, "setup", lambda label, program: seen.append((label, program)))
    monkeypatch.setattr(jp.v, "PC", tmp_path)
    jp.cards("prepare")
    assert seen == [(k, tmp_path / "pc_game") for k in "scene machine shop boss flight mines save special weapons".split()]
    assert {k for k, spec in jp.v.GROUPS.items() if spec[1]} == {k for k, _ in seen}

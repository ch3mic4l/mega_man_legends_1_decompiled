"""Real card entry points refuse an ordinary worker before the build or any drawing."""
import os
from pathlib import Path
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
LAUNCH = ["bash", "tools/pc/card_play.sh"]
TARGETS = ["present-test", "scaleplay-test", "smoothedges-test", "glyph-test", "select-test", "steady-test", "scaleplay-layer"]
PLAYS = ["depth_play", "velocity_play", "vk_scale"]
TARGETS += ["gfxrows-test", "smoothedges", "scaleplay", "skip", "shadow", "test"]


def call(command, **extra):
    env = {k: v for k, v in os.environ.items() if not k.startswith(("MML_CARD", "MJS_GPU", "VK_SWDRIVER", "MAKEFLAGS", "MAKEOVERRIDES", "MAKELEVEL", "MFLAGS"))}      # MAKELEVEL: under another make (mergetests-range) it prints "Entering directory" first
    return subprocess.run(command, env={**env, **extra}, cwd=ROOT, text=True, capture_output=True, timeout=20)


@pytest.mark.parametrize("command", [["make", "pc-vk-" + t] for t in TARGETS] + [["bash", "tools/pc/" + p + ".sh"] for p in PLAYS]
                         + [["make", "pc-fsr-test", "FSR_SWDRIVER=1"], ["bash", "tools/pc/optionpairs_card.sh", "7"]]
                         + [["make", "pc-options-test", "VK=1", *more] for more in ([], ["OPTIONS_ARGS=--list"], ["PLANTED=1"], ["QUICK=1"])])
@pytest.mark.parametrize("driver", ["", "1"])
def test_no_card(command, driver):
    p = call(command, VK_SWDRIVER=driver)
    assert p.returncode == 2 and "No graphics card reserved" in p.stderr, p
    assert "optionpairs:" not in p.stdout and "ninja" not in p.stdout, p      # before the first step of the options' test, and before a build


def test_the_wrapper_gets_its_own_options(tmp_path):
    """--screen and --asked-only are for gpu_run.py, before the command; what the command itself is given stays with it."""
    python = tmp_path / ".venv/bin/python"
    python.parent.mkdir(parents=True)
    python.write_text('#!/bin/sh\necho "$@"\n')
    python.chmod(0o755)
    env = {k: v for k, v in os.environ.items() if not k.startswith(("MML_CARD", "VK_SWDRIVER"))}

    def start(*args, **extra):
        p = subprocess.run(["bash", str(ROOT / "tools/pc/card_play.sh"), *args], cwd=tmp_path, env={**env, "MJS_GPU": "1", **extra}, text=True, capture_output=True, timeout=20)
        assert p.returncode == 0, p
        return p.stdout.strip()
    ran = "tools/pc/gpu_run.py --window-manager "
    assert start("echo", "x", "--asked-only") == ran + "-- echo x --asked-only"
    assert start("--screen", "1024x768", "echo", "x") == ran + "--screen 1024x768 -- echo x"
    assert start("--screen", "1024x768", "--asked-only", "echo", "x") == ran + "--screen 1024x768 --asked-only -- echo x"
    assert start("--screen", "1024x768", "--asked-only", "echo", "x", MML_CARD="Card", MML_CARD_LEDGER="ledger") == "x"      # inside a group


@pytest.mark.parametrize("level", ["", "1"])
def test_the_options_target_starts_the_wrapper(level, monkeypatch):
    """The recipe as make would run it: the wrapper around the test, `--asked-only` for the list alone, High resolution asked for; nothing of it without VK.
    The same when this suite itself was started by make (level 1), as `make mergetests-range` does."""
    monkeypatch.setenv("MAKELEVEL", level) if level else monkeypatch.delenv("MAKELEVEL", raising=False)
    def recipe(*more):
        p = call(["make", "-n", "pc-options-test", *more])
        assert p.returncode == 0, p
        return [" ".join(line.split()) for line in p.stdout.splitlines()]
    wrapped, tool = "bash tools/pc/card_play.sh --screen 1024x768 ", ".venv/bin/python tools/pc/optionpairs.py"
    lines = recipe("VK=1")
    assert lines[0] == "bash tools/pc/card_play.sh --preflight" and lines[-1] == wrapped + tool + " --high"
    assert recipe("VK=1", "OPTIONS_ARGS=--jobs 4 --list")[-1] == wrapped + "--asked-only " + tool + " --high --jobs 4 --list"
    assert recipe("VK=1", "PLANTED=1")[-1].startswith(wrapped + "env OPTIONPAIRS_REAL=1 .venv/bin/python -m pytest ")
    lines = recipe("OPTIONS_ARGS=--list")
    assert lines[-1] == tool + " --list" and not any("card_play" in line for line in lines)


def test_no_cpu_in_gpu_job():
    p = call(LAUNCH + ["true"], VK_SWDRIVER="cpu", MJS_GPU="1")
    assert p.returncode == 2 and "cannot run" in p.stderr


def test_fsr_result(tmp_path):
    env = dict(MJS_GPU="1", MML_CARD="NVIDIA GeForce RTX 5080", MML_CARD_LEDGER=str(tmp_path / "ledger"))
    command = LAUNCH + ["--fsr", "bash", "-c"]
    assert call(command + ["exit 17"], **env).returncode == 17
    line = "fsrtest: device 0: NVIDIA GeForce RTX 5080 [discrete GPU], Vulkan 1.4.0, driver 595.112.7\n"
    end = "fsrtest: PASS (2 versions, 4 checks each)\n"
    for bad in (end, line, line * 2 + end, end + line, line.replace("5080", "2080") + end,
                line.replace("discrete GPU", "CPU (software driver)") + end):
        assert call(command + ['printf "%s" "$OUTPUT"'], OUTPUT=bad, **env).returncode
    for finish in (end, "fsrtest: colour study complete (2 versions)\n"):
        assert call(command + ['printf "%s" "$OUTPUT"'], OUTPUT=line + finish, **env).returncode == 0


def test_nested_wrapper(tmp_path):
    env = dict(MJS_GPU="1", MML_CARD="Card", MML_CARD_LEDGER=str(tmp_path / "ledger"))
    assert call(LAUNCH + ["sh", "-c", "exit 17"], **env).returncode == 17
    for key in ("MML_CARD", "MML_CARD_LEDGER"):
        p = call(LAUNCH + ["--require-wrapper"], **{**env, key: ""})
        assert p.returncode == 2 and "gpu_run.py" in p.stderr


def test_comparison(tmp_path):
    path = tmp_path / "cmp"
    env = dict(MJS_GPU="1", MML_CARD="NVIDIA GeForce RTX 5080", MML_CARD_LEDGER=str(tmp_path / "ledger"))
    command = LAUNCH + ["--comparison", str(path)]
    line = 'pc_gpuvkcmp: device "NVIDIA GeForce RTX 5080", VRAM scale 1 (1024 x 512)\n'
    assert call(command, **env).returncode
    for bad in ("", line[:38], line * 2, line.replace("5080", "2080"), line.replace(",", " (a software driver),")):
        path.write_text(bad)
        assert call(command, **env).returncode, bad
    path.write_text(line)
    assert call(command, **env).returncode == 0


def test_velocity_requires_every_real_capture_fault_once_in_order(monkeypatch):
    monkeypatch.syspath_prepend(str(ROOT / "tools"))
    monkeypatch.syspath_prepend(str(ROOT / "tools/pc"))
    import velocity_play

    rows = """planted: FAIL pass 2 area
planted: FAIL pass 2 RAM
planted: FAIL pass 2 colour
planted: FAIL pass 2 velocity pixel 0 class
planted: FAIL pass 2 velocity pixel 0 vector
planted: FAIL pass 2 velocity pixel 0 spare""".splitlines()
    velocity_play.check_plants("\n".join(rows))
    for bad in [[], rows[::-1], rows + rows[:1], rows + ["planted: FAIL pass 2 unknown"],
                *(rows[:i] + rows[i+1:] for i in range(len(rows)))]:
        with pytest.raises(ValueError, match="planted refusals"):
            velocity_play.check_plants("\n".join(bad))

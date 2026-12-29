"""Real card entry points refuse an ordinary worker before the build or any drawing."""
import os
from pathlib import Path
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
LAUNCH = ["bash", "tools/pc/card_play.sh"]
TARGETS = ["present-test", "scaleplay-test", "smoothedges-test", "select-test", "steady-test", "scaleplay-layer"]
PLAYS = ["depth_play", "velocity_play", "vk_scale"]


def call(command, **extra):
    env = {k: v for k, v in os.environ.items() if not k.startswith(("MML_CARD", "MJS_GPU", "VK_SWDRIVER", "MAKEFLAGS", "MAKEOVERRIDES"))}
    return subprocess.run(command, env={**env, **extra}, cwd=ROOT, text=True, capture_output=True, timeout=20)


@pytest.mark.parametrize("command", [["make", "pc-vk-" + t] for t in TARGETS] + [["bash", "tools/pc/" + p + ".sh"] for p in PLAYS])
@pytest.mark.parametrize("driver", ["", "1"])
def test_no_card(command, driver):
    p = call(command, VK_SWDRIVER=driver)
    assert p.returncode == 2 and "No graphics card reserved" in p.stderr, p


def test_no_cpu_in_gpu_job():
    p = call(LAUNCH + ["true"], VK_SWDRIVER="cpu", MJS_GPU="1")
    assert p.returncode == 2 and "cannot run" in p.stderr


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

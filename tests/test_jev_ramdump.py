"""pc_game --jev-ramdump (m7-replaydiv1): the raw ps1ram at listed loop tops, for RAM bisections against Redux (docs/hard-m7-replaydiv1.md)."""
import os
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = ROOT / "build/pc/pc_game"
CUE = ROOT / "build/us/MML.cue"
needs_game = pytest.mark.skipif(not PROGRAM.is_file(), reason="build/pc/pc_game is not built (make pc-game)")


def run(args, timeout=120):
    env = {**os.environ, "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"}
    return subprocess.run([str(PROGRAM), *args], cwd=ROOT, env=env, capture_output=True, text=True, timeout=timeout,
                          stdin=subprocess.DEVNULL)


@needs_game
@pytest.mark.parametrize("spec", ["0", "5-3", "x", "1,,2", "1-", "-1", "3,", ",".join(["1"] * 65)])
def test_a_malformed_list_is_a_setup_error(spec):
    p = run(["--jev-log", "build/pc/test-jev-ramdump/x.jev", "--jev-ramdump", spec])
    assert p.returncode == 2
    assert "--jev-ramdump is not a list of passes P or ranges A-B" in p.stdout + p.stderr


@needs_game
@pytest.mark.skipif(not CUE.is_file(), reason="build/us/MML.cue is not built (make disc)")
def test_the_listed_passes_get_two_mebibytes_each_and_no_other():
    out = ROOT / "build/pc/test-jev-ramdump"
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    try:
        p = run(["--cue", str(CUE), "--frames", "30", "--no-audio", "--no-card2", "--jev-log", str(out / "x.jev"),
                 "--jev-from", "1", "--jev-step", "1", "--jev-ramdump", "10,20-21"])
        assert p.returncode == 0, p.stdout[-400:] + p.stderr[-400:]
        dumps = sorted(f.name for f in out.glob("x.jev.*.ram"))
        assert dumps == ["x.jev.10.ram", "x.jev.20.ram", "x.jev.21.ram"]
        assert all((out / d).stat().st_size == 0x200000 for d in dumps)
        # the same run without the option writes the same state lines: the dump only reads ps1ram
        p2 = run(["--cue", str(CUE), "--frames", "30", "--no-audio", "--no-card2", "--jev-log", str(out / "y.jev"),
                  "--jev-from", "1", "--jev-step", "1"])
        assert p2.returncode == 0
        states = lambda f: [line for line in f.read_text().splitlines() if line.startswith("S ")]
        assert states(out / "x.jev") == states(out / "y.jev") and len(states(out / "y.jev")) >= 30
    finally:
        shutil.rmtree(out, ignore_errors=True)

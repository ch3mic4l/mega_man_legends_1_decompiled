"""Synthetic packed-program runs. No game, disc or driver needed."""
from pathlib import Path
import subprocess
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import try_dist  # noqa: E402

START = "pc_game: renderer=vulkan (CPU)\n"
SCALE = "pc_game: scale 4\n"
VIDEO = "pc_game: video=offscreen renderer=vulkan (CPU (test))\n"
END = "gpu_select: renderer=vulkan (CPU) frames=0 commands=1076 fallbacks=0\n"
OK = START + SCALE + VIDEO + END
FINISH = "pc_game: frames 120 reached\n"


@pytest.mark.parametrize("fault,reason", [
    ("", "expected one offscreen"), ("renderers: original, vulkan\n", "expected one offscreen"),
    (VIDEO + END, "expected one Vulkan"),
    (OK.replace(START, START[:-3] + "\n"), "expected one Vulkan"),
    (START + OK, "expected one Vulkan"),
    (OK + "pc_game: Vulkan stopped: lost; using the original renderer\n", "unexpected Vulkan stopped:"),
    (OK + "pc_game: Vulkan cannot start: absent; using the original renderer\n", "unexpected Vulkan cannot start:"),
    (OK + "pc_game: Vulkan cannot start: surface; using the standard renderer\n", "unexpected Vulkan cannot start:"),
    (OK + "pc_game: Vulkan stopped: lost; using the standard renderer\n", "unexpected Vulkan stopped:"),
    ("pc_game: Vulkan cannot start: other\n" + OK, "unexpected Vulkan cannot start:"),
    (OK + "pc_game: Vulkan stopped:", "unexpected Vulkan stopped:"),
    (OK + "using the original renderer\n", "unexpected using the original"),
    (OK + "using the standard renderer\n", "unexpected using the standard"),
    (OK + "pc_game: the window shows the picture at the original size: it is not shown through Vulkan\n",
     "unexpected not shown through Vulkan"),
    (OK + "pc_game: Vulkan: device lost; started again on CPU\n", "unexpected pc_game: Vulkan: "),
    ("pc_game: Vulkan: device lost; started again on CPU\n" + OK, "unexpected pc_game: Vulkan: "),
    (OK.replace(VIDEO, ""), "expected one offscreen"),
    (OK.replace(VIDEO, "pc_game: video=offscreen renderer=software startup=default\n"), "expected one offscreen"),
    (OK.replace("offscreen", "dummy"), "expected one offscreen"),
    # m7-pairsdist20afix1: the hidden screen's driver, which tools/pc/fsr_play.py takes in a card run, is none of the package check's (below)
    (OK.replace(VIDEO, "pc_game: video=x11 renderer=vulkan (NVIDIA GeForce RTX 2080)\n"), "expected one offscreen"),
    (OK.replace("offscreen", "wayland"), "expected one offscreen"),
    (OK.replace(VIDEO, "pc_game: video=offscreen renderer=vulkan (CPU\n"), "expected one offscreen"),
    (OK + VIDEO, "expected one offscreen"),
    (OK.replace(END, ""), "renderer fallback"),
    (OK + END, "renderer fallback"),
    (OK.replace("fallbacks=0", "fallbacks=1"), "renderer fallback"),
    (OK.replace("gpu_select: renderer=vulkan", "gpu_select: renderer=original"), "renderer fallback"),
    (START + SCALE + END + VIDEO, "summary before window"),
    (START + VIDEO + SCALE + END, "window started before scale"),
    (OK.replace(SCALE, ""), "missing scale"), (OK.replace("4", "3"), "missing scale"),
    (SCALE + START + VIDEO + END, "missing scale"), (OK + SCALE, "missing scale"),
    ("exit", "game exited 8"), ("timeout", "timed out"), ("exec", "permission denied"),
    ("short", "expected 120 completed frames"), ("second", "game exited 9"), ("none", None),
    ("pc_game: FSR 1 unavailable at 960x720, using Filter\n", "unexpected FSR 1 unavailable"),
    ("pc_game: --option graphics.upscaler has no effect: disabled\n", "an --option has no effect"),
    ("pc_game: --option other has no effect\n", "an --option has no effect"),
    ("pc_game: fullscreen unavailable: no mode; staying windowed\n", "unexpected fullscreen unavailable"),
    ("windowed", None)])
def test_packed_runs(tmp_path, monkeypatch, capsys, fault, reason):
    refusal = fault.startswith(("pc_game: FSR", "pc_game: --option", "pc_game: fullscreen"))
    archive = tmp_path / "mml-pc-2.0-linux-x86_64.tar.gz"
    name = "Mega Man Legends"
    try_dist.dist.build_archive(archive, archive.name[:-7], {name: b"packed"}, 1764547200)
    monkeypatch.setattr(try_dist.dist, "check_archive", lambda path: None)
    calls = []

    def run(args, cwd, env, **kwargs):
        calls.append(args)
        assert Path(args[0]).read_bytes() == b"packed" and Path(args[0]).parent == cwd
        assert env["VK_DRIVER_FILES"] == env["VK_ICD_FILENAMES"] == str(tmp_path / "driver")
        assert env["SDL_VIDEO_DRIVER"] == "offscreen"
        i = args.index("--renderer")
        assert args[1:i] == ["--play", "--no-launcher", "--chd", str(tmp_path / "disc.chd"),
                             "--card1-scratch", "--no-audio", "--frames", "120"]
        assert (cwd / "build").is_dir() and Path(env["HOME"]).parent == cwd
        for key in ("CONFIG", "DATA", "CACHE", "STATE"):
            assert Path(env[f"XDG_{key}_HOME"]).parent == Path(env["HOME"])
        assert args[i:] == (["--renderer", "vulkan", "--scale", "4"] if len(calls) == 1 else
                            ["--renderer", "vulkan", "--scale", "2", "--fullscreen", "--option", "graphics.upscaler=fsr1"])
        if fault == "timeout":
            raise subprocess.TimeoutExpired(args, 180)
        if fault == "exec":
            raise OSError("permission denied")
        if len(calls) == 2:
            return subprocess.CompletedProcess(args, 9 if fault == "second" else 0, FINISH,
                                               OK.replace("4", "2") + (fault if refusal else ""))
        if fault == "windowed":     # the nearest case that still passes: the line in the launch that did not ask for the whole screen
            return subprocess.CompletedProcess(args, 0, FINISH, OK + "pc_game: fullscreen unavailable: no mode; staying windowed\n")
        return subprocess.CompletedProcess(args, 8 if fault == "exit" else 0, "" if fault == "short" else FINISH,
                                          OK if refusal or fault in ("none", "exit", "second", "short") else fault)

    monkeypatch.setattr(subprocess, "run", run)
    if "x11" in fault or "wayland" in fault:    # even inside a card run the package starts on `offscreen` (run_once sets it), and only that passes
        monkeypatch.setenv("MML_CARD", "NVIDIA GeForce RTX 2080")
        monkeypatch.setenv("MML_CARD_SCREEN", ":77")
    rc = try_dist.main([str(archive), "--chd", str(tmp_path / "disc.chd"), "--icd", str(tmp_path / "driver")])
    assert len(calls) == (2 if refusal or fault in ("none", "second", "windowed") else 1)
    captured = capsys.readouterr()
    if reason:
        assert rc == 1 and "try_dist: PASS" not in captured.out
        assert "try_dist: FAIL: " in captured.err and reason in captured.err.rsplit("try_dist: FAIL: ", 1)[1]
        print(captured.err.splitlines()[-1])
    else:
        assert rc == 0
        assert captured.out.splitlines()[-1] == (
            "try_dist: PASS (Vulkan drawing and window at scales 4 and 2, FSR 1 requested at scale 2 without refusal)")


def test_bad_archive(tmp_path):
    archive = tmp_path / "mml-pc-2.0-linux-x86_64.tar.gz"
    for path in (archive, tmp_path / "a.zip"):
        assert try_dist.main([str(path), "--icd", "driver"]) == 1
    archive.write_bytes(b"torn")
    assert try_dist.main([str(archive), "--icd", "driver"]) == 1

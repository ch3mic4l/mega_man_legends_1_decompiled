"""Synthetic packed-program runs. No game, disc or driver needed."""
from pathlib import Path
import subprocess
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import try_dist  # noqa: E402

START = "pc_game: renderer=vulkan (CPU)\n"
SCALE = "pc_game: scale 4\n"
OK = START + SCALE
FINISH = "pc_game: frames 120 reached\n"


@pytest.mark.parametrize("fault,reason", [
    ("", "expected one Vulkan"), ("renderers: original, vulkan\n", "expected one Vulkan"),
    ("pc_game: video=offscreen renderer=vulkan (CPU)\n", "expected one Vulkan"),
    (START[:-3], "expected one Vulkan"), (START * 2 + SCALE, "expected one Vulkan"),
    (OK + "pc_game: Vulkan stopped: lost; using the original renderer\n", "expected one Vulkan"),
    ("pc_game: Vulkan cannot start: absent; using the original renderer\n", "expected one Vulkan"),
    (START, "missing scale"), (START + "pc_game: scale 3\n", "missing scale"),
    (SCALE + START, "missing scale"), (OK + SCALE, "missing scale"),
    ("exit", "game exited 8"), ("timeout", "timed out"), ("exec", "permission denied"),
    ("short", "expected 120 completed frames"), ("second", "game exited 9"), ("none", None)])
def test_packed_runs(tmp_path, monkeypatch, capsys, fault, reason):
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
        assert args[1:i] == ["--play", "--no-launcher", "--chd", str(try_dist.dist.ROOT.resolve() / "disks/us/MEGAMAN_LEGENDS.chd"),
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
            return subprocess.CompletedProcess(args, 9 if fault == "second" else 0, FINISH, OK.replace("4", "2"))
        return subprocess.CompletedProcess(args, 8 if fault == "exit" else 0, "" if fault == "short" else FINISH,
                                          OK if fault in ("none", "exit", "second", "short") else fault)

    monkeypatch.setattr(subprocess, "run", run)
    rc = try_dist.main([str(archive), "--icd", str(tmp_path / "driver")])
    assert len(calls) == (2 if fault in ("none", "second") else 1)
    if reason:
        assert rc == 1 and reason in capsys.readouterr().err
    else:
        assert rc == 0


def test_bad_archive(tmp_path):
    archive = tmp_path / "mml-pc-2.0-linux-x86_64.tar.gz"
    for path in (archive, tmp_path / "a.zip"):
        assert try_dist.main([str(path), "--icd", "driver"]) == 1
    archive.write_bytes(b"torn")
    assert try_dist.main([str(archive), "--icd", "driver"]) == 1

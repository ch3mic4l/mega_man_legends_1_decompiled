"""Run the checked Linux release from a private copy with the CPU Vulkan driver."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile

import dist
import vk_window


def play(game, chd, icd, scale, options):
    args = [str(game), "--play", "--no-launcher", "--chd", str(chd), "--card1-scratch", "--no-audio", "--frames", "120",
            "--renderer", "vulkan", "--scale", str(scale), *options]
    env = dict(os.environ, SDL_VIDEO_DRIVER="offscreen", SDL_VIDEODRIVER="offscreen",
               VK_ICD_FILENAMES=str(icd), VK_DRIVER_FILES=str(icd))
    home = game.parent / f"home-{scale}"
    home.mkdir()
    env["HOME"] = str(home)
    for key in ("CONFIG", "DATA", "CACHE", "STATE"):
        folder = home / key.lower()
        folder.mkdir()
        env[f"XDG_{key}_HOME"] = str(folder)
    print("try_dist:", *args, flush=True)
    result = subprocess.run(args, cwd=game.parent, env=env, capture_output=True, text=True, timeout=180)
    print(result.stdout, end="")
    print(result.stderr, end="", file=sys.stderr)
    if result.returncode:
        raise dist.Refusal(f"game exited {result.returncode}")
    problem = vk_window.problem(result.stderr)
    if problem:
        raise dist.Refusal(problem)
    lines = result.stderr.splitlines()
    # video.c: "pc_game: fullscreen unavailable: WHY; staying windowed": at this scale the window is then as large as the picture, and
    # nothing is enlarged, so FSR 1 cannot run at all
    if "--fullscreen" in options and any(line.startswith("pc_game: fullscreen unavailable") for line in lines):
        raise dist.Refusal("unexpected fullscreen unavailable: the window stayed windowed, where nothing is enlarged")
    starts = [line for line in lines if line.startswith("pc_game: renderer=")]
    if (len(starts) != 1 or
            not re.fullmatch(r"pc_game: renderer=vulkan \(.+\)", starts[0])):
        raise dist.Refusal("expected one Vulkan start and no fallback")
    scales = [line for line in lines if line.startswith("pc_game: scale ")]
    if scales != [f"pc_game: scale {scale}"] or lines.index(scales[0]) < lines.index(starts[0]):
        raise dist.Refusal(f"missing scale {scale}")
    window = next(line for line in lines if line.startswith("pc_game: video="))
    if lines.index(window) < lines.index(scales[0]):
        raise dist.Refusal("window started before scale selection")
    if result.stdout.splitlines().count("pc_game: frames 120 reached") != 1:
        raise dist.Refusal("expected 120 completed frames")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("--icd", type=Path, required=True, help="driver file from vk_sdk.py swdriver")
    parser.add_argument("--chd", type=Path, default=dist.ROOT / "disks/us/MEGAMAN_LEGENDS.chd")
    args = parser.parse_args(argv)
    try:
        if not args.archive.name.endswith("-linux-x86_64.tar.gz"):
            raise dist.Refusal("expected the Linux tar.gz")
        with tempfile.TemporaryDirectory() as tmp:
            archive = Path(tmp) / args.archive.name
            shutil.copyfile(args.archive, archive)
            dist.check_archive(archive)
            game = Path(tmp) / dist.RELEASE_EXE["linux"]
            with tarfile.open(archive, "r:gz") as tar:
                member = archive.name.removesuffix(".tar.gz") + "/" + game.name
                game.write_bytes(tar.extractfile(member).read())
            game.chmod(0o700)
            (game.parent / "build").mkdir()
            chd, icd = args.chd.resolve(), args.icd.resolve()
            play(game, chd, icd, 4, [])
            play(game, chd, icd, 2, ["--fullscreen", "--option", "graphics.upscaler=fsr1"])
    except (dist.Refusal, OSError, EOFError, tarfile.TarError, subprocess.TimeoutExpired, ValueError) as err:
        print(f"try_dist: FAIL: {err}", file=sys.stderr)
        return 1
    print("try_dist: PASS (Vulkan drawing and window at scales 4 and 2, FSR 1 requested at scale 2 without refusal)")
    return 0


if __name__ == "__main__":
    sys.exit(main())

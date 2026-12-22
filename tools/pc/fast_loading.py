"""Replay New Game through the first door in an isolated MJS build with make pc.

Run .venv/bin/python tools/pc/fast_loading.py from the root. The developer
save runs after the walk, before the next movement at pass 742. Use a fresh
output directory for each run. Never print card contents.
"""
from pathlib import Path
import hashlib
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from statecmp import card_image


def replay(folder, label, options):
    # Sample 31 passes after spawn in each run, before the next UP.
    end = "741" if label == "fast" else "740"
    log = folder / (label + ".jev")
    card = Path("build/pc/cards") / (folder.name + "-" + label + ".mcd")
    result = subprocess.run([
        "build/pc/pc_game", "--no-audio", "--trace-state", "--frames", "750",
        "--press-file", "config/pc_play_stage4.press", "--jev-log", log,
        "--jev-step", "1", "--jev-end-pass", end, "--save-at", "pass:" + end, "0",
        "--save-card", card.name, *options,
    ], check=True, text=True, stdout=subprocess.PIPE)
    print(label, flush=True)
    for line in result.stdout.splitlines():
        if any(tag in line for tag in ("main state", "stage visit", "fast wait", "seq 0/0", "first XA", "saved ")):
            print(line)
    print(label, "Jev SHA256", hashlib.sha256(log.read_bytes()).hexdigest(), flush=True)
    if "seq 0/0 playing 1" not in result.stdout:
        raise RuntimeError(f"{label}: no music after the door")
    if "stage=0 win=19 area=1 " not in result.stdout or "result 0" not in result.stdout:
        raise RuntimeError(f"{label}: missing first door or save")
    if label == "fast" and "fast wait begin" not in result.stdout:
        raise RuntimeError("no accelerated wait observed")
    return log, card_image(card)


def main():
    folder = Path(tempfile.mkdtemp(prefix="fastload-", dir="build/pc")).resolve().relative_to(Path.cwd())
    normal, a = replay(folder, "normal", [])
    fast, b = replay(folder, "fast", ["--fast-loading"])
    subprocess.run([sys.executable, "tools/statecmp.py", "state", normal, fast,
                    "--allow", "pass,rand_calls"], check=True)
    # Save_image_build copies 1, 8 and 4 blocks of 32 bytes. The gap
    # after 0x32c includes the seed and sums written by Save_image_seal.
    for name, start, end in (("money", 0x184, 0x190), ("stage", 0x194, 0x198),
                             ("position", 0x1C0, 0x1CA), ("equipment", 0x1D4, 0x1D7),
                             ("parts", 0x1D8, 0x1DD), ("slots", 0x1DE, 0x1E0),
                             ("player", 0x208, 0x32C), ("inventory", 0x1C80, 0x1D00),
                             ("flags", 0x380, 0x480)):
        if a[start:end] != b[start:end]:
            raise RuntimeError(f"different saved {name}")
        print(f"equal saved {name}", flush=True)


if __name__ == "__main__":
    main()

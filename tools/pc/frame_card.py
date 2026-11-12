#!/usr/bin/env python3
"""The memory cards of `make pc-frame`'s card moments, made on the PC and cached (m7-cardframe1; docs/pc-port.md, "Same-moment frames").

    .venv/bin/python tools/pc/frame_card.py [--moments config/pc_frame_moments.yaml] [--program build/pc/pc_game] [--cue CUE] [NAME ...]

A moment of `config/pc_frame_moments.yaml` with `card: NAME` is taken after Continue from card 1, on both sides from the same card bytes.
The card is the `cards:` entry NAME (redux_frame.load_cards): a committed press file played from power-on and a save at one `pass:P`
moment, optionally forged (`stage`, `entry`, `pos`: pc_game's --save-stage / --save-entry / --save-pos), under a CD timing (`cd_timing`,
the one the press file was recorded with). It is made by pc_game's own card generator (`--save-at pass:P 0 --save-card`, a new card in
build/pc/cards/ under a temporary name, then moved here) and kept as build/pc/frame/cards/NAME.mcd beside NAME.json, which records the key
it was made for: the SHA-256 of the PC program, of the press file and of the generator's arguments. A card whose key still holds is reused;
another key (the program rebuilt, the press file or the entry edited) makes it again. The making is deterministic: the same key gives
the same bytes (the card's SHA-256 is in NAME.json and in redux.json, which `frame_run.py` checks). No card is ever committed; the cards
are game output under build/.

Without NAMEs every card of the list is made or reused. Prints one line per card: `frame-card: NAME made|cached <sha256> (<path>)`.
Exit status: 0, 1 the generator failed (no save line, a stop, a crash), 2 setup error (no program, a malformed list, a missing press file).
"""
import argparse
import hashlib
import json
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import game_run  # noqa: E402
import redux_frame as rf  # noqa: E402
import smoke  # noqa: E402

SetupError = rf.SetupError
CACHE = "build/pc/frame/cards"           # relative to ROOT
KEY_VERSION = 1                          # bumped when the generator's arguments change shape
FRAMES_AFTER_SAVE = 60                   # passes run past the save moment (the save is written at the moment; the run then ends)
TIMEOUT = 300.0                          # wall-clock seconds per card (a 15,600-pass route takes about 15 s)
SAVED_RE = re.compile(r"^pc_game: saved \S+ on card 1 at pass=(\d+) .*: result (-?\d+)$", re.M)


class CardError(Exception):
    """The generator ran but made no usable card (exit status 1)."""


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def generator_args(spec):
    """pc_game's arguments for the card, without the press file's path, the card's file name and the disc: the part of the key that is
    the entry itself (the press file goes in by its bytes)."""
    save_pass = int(spec["save_at"][len("pass:"):])
    args = ["--save-at", spec["save_at"], "0", "--frames", str(save_pass + FRAMES_AFTER_SAVE), "--no-audio"]
    if spec.get("stage") is not None:
        args += ["--save-stage", str(spec["stage"])]
    if spec.get("entry") is not None:
        args += ["--save-entry", str(spec["entry"])]
    if spec.get("pos") is not None:
        args += ["--save-pos", spec["pos"]]
    if spec.get("cd_timing") is not None:
        args += ["--cd-timing", spec["cd_timing"]]
    return args


def card_key(spec, program, root=None):
    """(key, inputs): the SHA-256 of the program's bytes, the press file's bytes and the generator's arguments; what the cache is keyed
    by. A missing press file or program is a SetupError."""
    root = ROOT if root is None else root
    press = Path(root) / spec["press_file"]
    if not press.is_file():
        raise SetupError(f"card press file {spec['press_file']} not found (the `cards:` entry's press_file, relative to the repository)")
    if not Path(program).is_file():
        raise SetupError(f"{program} not found: run `make pc-frame` (or `make pc-game`) first")
    inputs = {"version": KEY_VERSION, "program_sha256": sha256_file(program), "press_file": spec["press_file"],
              "press_sha256": sha256_file(press), "args": generator_args(spec)}
    key = hashlib.sha256(json.dumps(inputs, sort_keys=True).encode()).hexdigest()
    return key, inputs


def cached(name, spec, program, root=None):
    """(path, sha256) of the cached card when its key still holds and its bytes are the ones recorded, else None."""
    root = ROOT if root is None else root
    key, _ = card_key(spec, program, root)
    cache = Path(root) / CACHE
    mcd, meta = cache / f"{name}.mcd", cache / f"{name}.json"
    try:
        doc = json.loads(meta.read_text())
        data = mcd.read_bytes()
    except (OSError, ValueError):
        return None
    if not isinstance(doc, dict) or doc.get("key") != key or doc.get("sha256") != hashlib.sha256(data).hexdigest():
        return None
    return mcd, doc["sha256"]


def ensure(name, spec, program, cue=None, root=None, timeout=TIMEOUT):
    """(path, sha256, made) of the card NAME: the cached one when its key holds (made False), else made now with pc_game's card generator
    (made True). A SetupError for a missing press file or program, a CardError when the generator gives no card."""
    root = ROOT if root is None else root
    program = Path(program)
    hit = cached(name, spec, program, root)
    if hit:
        return hit[0], hit[1], False
    key, inputs = card_key(spec, program, root)
    cache = rf.under_build(Path(root) / CACHE, "the card cache")
    mcd = rf.checked_destination(cache / f"{name}.mcd", "a card")
    meta = rf.checked_destination(cache / f"{name}.json", "a card's key")
    log = rf.checked_destination(cache / f"{name}.log", "the card generator's log")
    try:
        cache.mkdir(parents=True, exist_ok=True)
        (Path(root) / game_run.CARD_DIR).mkdir(parents=True, exist_ok=True)
        meta.unlink(missing_ok=True)                # a stale card is never taken for the new key, whatever happens next
        mcd.unlink(missing_ok=True)
    except OSError as e:
        raise SetupError(f"{e.filename or cache}: {e.strerror or e}") from e
    temp_name = f"pc-frame-{name}-{key[:12]}-{os.getpid()}.mcd"     # pc_game refuses an existing card: a name of its own
    temp = Path(root) / game_run.CARD_DIR / temp_name
    lock = temp.with_name(temp_name + ".lock")
    try:
        extra = ["--press-file", str(Path(root) / spec["press_file"]), *inputs["args"], "--save-card", temp_name,
                 *game_run.disc_args(cue, [])]
        ok, msg = game_run.run(program, timeout, log, extra)
        text = log.read_text(errors="replace") if log.is_file() else ""
        saves = SAVED_RE.findall(text)
        want = spec["save_at"][len("pass:"):]
        if msg.startswith("pc-game: setup error:"):
            raise SetupError(f"card {name}: {msg.removeprefix('pc-game: setup error: ')} (log {log})")
        if not ok or saves != [(want, "0")] or not temp.is_file():
            why = msg.removeprefix("pc-game: ") if not ok else (f"saves {saves}, wanted one at pass {want} with result 0" if saves != [(want, "0")]
                                                               else "no card file")
            raise CardError(f"card {name}: the generator gave no card ({why}; log {log})")
        data = temp.read_bytes()
    finally:
        for p in (temp, lock):
            try:
                p.unlink(missing_ok=True)
            except OSError:
                pass
    sha = hashlib.sha256(data).hexdigest()
    rf.publish_bytes(mcd, data, "a card")
    rf.publish_bytes(meta, (json.dumps({"key": key, "sha256": sha, "inputs": inputs}, indent=1, sort_keys=True) + "\n").encode(), "a card's key")
    return mcd, sha, True


def main(argv=None):
    ap = argparse.ArgumentParser(description="Make or reuse the cards of make pc-frame's card moments.")
    ap.add_argument("--moments", default=str(rf.MOMENTS_FILE))
    ap.add_argument("--program", default="build/pc/pc_game")
    ap.add_argument("--cue", default=None, help="the disc image (default: game_run.py's)")
    ap.add_argument("names", nargs="*", metavar="NAME")
    a = ap.parse_args(argv)
    try:
        cards = rf.load_cards(a.moments, rf.load_moments(a.moments))
        bad = [n for n in a.names if n not in cards]
        if bad:
            raise SetupError("no such card: " + ", ".join(bad) + " (listed: " + ", ".join(sorted(cards)) + ")")
        for name in a.names or list(cards):
            path, sha, made = ensure(name, cards[name], ROOT / a.program, a.cue)
            print(f"frame-card: {name} {'made' if made else 'cached'} {sha} ({path.relative_to(ROOT)})")
    except (SetupError, game_run.SetupError) as e:
        print(f"frame-card: error: {e}", file=sys.stderr)
        return 2
    except CardError as e:
        print(f"frame-card: FAIL ({e})")
        return 1
    except smoke.Terminated as e:
        print(f"frame-card: interrupted by signal {e.signum}", file=sys.stderr)
        return 128 + e.signum
    return 0


if __name__ == "__main__":
    sys.exit(main())

"""Do the shots of a locked-on buster reach the enemy, in the real game? Run in a disposable MJS --game-data checkout after building pc_game.

    lock_hits.py --look PLACE...   plays each place as a player does (mouse, keys, the right button) and prints every target and every shot

    lock_hits.py --pad CASE...     a New Game's first enemies with a controller: HOLD-STICK (l2, r2, both; rest, up, down, drift) or `all`; the same table

A PLACE is `card` (Continue from the card named by LOCK_CARD), `new` (New Game, then the first ruin's enemies), or stage/candidate of
stage_spawns.py (Continue from a card made there). The player's settings are the ones of the report: scheme 2.0 and the game options on, in the
settings file, not as arguments. It measures and judges nothing (lock_aim.py and lock_shots.py judge); exit 1 when a run did not come to its end."""
from concurrent.futures import ThreadPoolExecutor
import math
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/pc")]
import crosshair_foes as foes  # noqa: E402
import crosshair_join as join  # noqa: E402
import lock_aim  # noqa: E402

HERE = ROOT / "build/pc/lock-hits"
OPTIONS = ("controls.button_pictures=ybax\ngame.run_and_shoot=on\ngame.fast_loading=on\ngame.save_anywhere=on\ngame.play_timer=on\n"
           "game.skip_cutscenes=on\ngame.mash_text=on\ngraphics.fix_flicker=on\n")
CONTINUE = "title~Return .60 S Space .120 @8~Space:300 play~Space .30 "
NEW = "title~Return .30 Return ?game scene~Space .60 Return .30 Space:120 .10 free~Space .10 play~Space .20 "
ROUND = "*right:1 .20 *down .40 *up .4 *right:0 .4 *down .16 *up .4 "


def look():
    """A walk with the lock pressed again and again: standing and running, after a look up, level and down, near and far."""
    s = ROUND
    for n, (turn, up) in enumerate([(0, 0), (300, -250), (300, 0), (-900, 250), (0, 0), (500, -250), (700, 0), (0, 250), (-1024, 0), (0, 0)]):
        s += f"*look:{turn},{up} .6 {ROUND}+W .{20 + 6 * n} {ROUND.replace('*right:0', '*right:0')}- .4 "
    return s


def play(game, place):
    from test_options_live import DISC, DUMMY
    name = place.replace("/", "+")
    log, home = HERE / f"{name}.log", HERE / f"home-{name}"
    log.unlink(missing_ok=True)
    ini = home / "config/mml-pc/config-2.0.ini"
    ini.parent.mkdir(parents=True, exist_ok=True)
    ini.write_text("[options]\ncontrols.scheme=2.0\n" + OPTIONS)
    if place == "new":
        script, card = NEW + look(), ["--no-card1"]
    else:
        path = os.environ["LOCK_CARD"] if place == "card" else ROOT / "build/pc/cards" / foes.make_card(place)
        script, card = CONTINUE + look(), ["--card1", str(path), "--card1-scratch"]
    env = {**DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "LIVE": script, "LIVE_LOG": str(log)}
    done = subprocess.run([str(game), "--play", "--no-launcher", "--chd", str(DISC), *card, "--no-audio", "--scale", "2"],
                          cwd=ROOT, env=env, capture_output=True, text=True, timeout=600)
    if done.returncode:
        raise ValueError(f"exit {done.returncode}\n{done.stdout[-300:]}\n{done.stderr[-400:]}\nlast {log.read_text()[-300:] if log.exists() else 'no log'}")
    return lock_aim.read(log.read_text())


# The first enemies of a New Game with a controller. 2+1: the stance (R2) and the lock-on button (L2); the stick's y is negative when it is pushed up.
HOLDS = {"l2": "+1", "r2": "+2", "both": "+2+1"}
STICKS = {"rest": 0, "up": -20000, "down": 20000, "drift": -9500}


def pad(hold, stick):
    """The stick is held before the button, during the hold, or both; standing and running; let go again and shots after it."""
    b, s, rest = HOLDS[hold], f"*stick:0,{STICKS[stick]} ", "*stick:0,0 "
    out = "*pad .1400 "
    for when in ("before", "during", "both"):
        for walk in ("", "+Up"):
            out += f"={hold}_{stick}_{when}_{'run' if walk else 'stand'} *life:0 {s if when != 'during' else ''}.12 {rest if when == 'before' else ''}{walk or '.1'} .8 "
            out += f"{b} .4 {s if when != 'before' else ''}.8 {rest if when == 'during' else ''}{b}+A .50 {rest}- .4 +A .20 - .20 "
    return out


def first_enemy(cases):
    folder = HERE / "pad"
    folder.mkdir(parents=True, exist_ok=True)
    program, bad = join.build(HERE, "pc_lock_live.c", lock_aim.WRAPS), 0
    if cases == ["all"]:
        cases = [f"{h}-{s}" for h in HOLDS for s in STICKS] + ["r2-rest-original", "both-rest-original"]
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        runs = {}
        for c in cases:
            hold, stick, *old = c.split("-")
            runs[c] = pool.submit(lock_aim.play, program, folder, c, (pad(hold, stick), lock_aim.DEATH + ([] if old else lock_aim.KEEN), "1.0" if old else "2.0"))
        for c in cases:
            print(f"== {c}")
            try:
                log = runs[c].result()
            except (ValueError, subprocess.TimeoutExpired) as exc:
                print(f"{c} DID NOT RUN: {exc}")
                bad = 1
                continue
            targets(log)
            lock_aim.survey(c, log)
    return bad


def pitch(a, b):
    return round(math.atan2(b[1] - a[1], math.hypot(b[0] - a[0], b[2] - a[2])) * 4096 / math.tau)


def targets(log):
    """One line for each stretch with one target: where it says it is (+0x14), where its sphere is, the pitch to each."""
    out, k = [], None
    for kind, v in log:
        if kind == "K":
            k = v
        elif kind == "P" and k is not None:
            me = (v["x"], v["y"], v["z"])
            row = (v["n"], k[0], v["type"], me, k[2:5], k[5:8], k[8], pitch(me, k[2:5]), pitch(me, k[5:8]))
            if not out or out[-1][-1][1] != k[0]:
                out.append([])
            out[-1].append(row)
            k = None
    for s in out:
        for n, ident, kind, me, at, ball, r, a, b in (s[0], max(s, key=lambda x: abs(x[7] - x[8]))):
            print(f"  target {ident:#x} kind {kind} pass {n} ({len(s)} passes): he {me} its place {at} sphere {ball} r {r} | pitch to the place {a}, to the sphere {b}")


if __name__ == "__main__":
    if not os.environ.get("GAME_WORK"):
        raise SystemExit("run it in a disposable MJS --game-data checkout")
    if sys.argv[1:2] == ["--pad"]:
        HERE.mkdir(parents=True, exist_ok=True)
        raise SystemExit(first_enemy(sys.argv[2:]))
    if sys.argv[1:2] != ["--look"]:
        raise SystemExit(__doc__)
    places = sys.argv[2:]
    if places == ["spawns"]:
        places = foes.spawn_places()
    HERE.mkdir(parents=True, exist_ok=True)
    program, bad = join.build(HERE, "pc_lock_live.c", lock_aim.WRAPS), 0
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        runs = {p: pool.submit(play, program, p) for p in places}
        for p in places:
            print(f"== {p}")
            try:
                log = runs[p].result()
            except (ValueError, subprocess.TimeoutExpired) as exc:
                print(f"{p} DID NOT RUN: {exc}")
                bad = 1
                continue
            targets(log)
            lock_aim.survey(p, log)
    raise SystemExit(bad)

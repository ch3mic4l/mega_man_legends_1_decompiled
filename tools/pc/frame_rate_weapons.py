#!/usr/bin/env python3
"""Every special weapon at 30, at 60 and switched (docs/design-2.0/interpolation.md, "Special weapons at 60"; task m7-pace60x20afix1).

    .venv/bin/python tools/pc/frame_rate_weapons.py [--weapons N ...] [--foes staged|real] [--seed N] [--option KEY=VALUE ...]
                                                    [--out build/pc/framerate-weapons] [--jobs 3]

Needs `make pc-vk-game`, the disc image and a Vulkan driver (the CPU one will do). The game is linked once more with tests/pc_weapon_give.c,
which writes the slot into the player's hand as the equip menu leaves it, at the same pass in every run, and prints which handler of
Weapon_special_handlers (0x8008A08C, src/main/weapon_attacks.c Weapon_dispatch_special) the game itself then enters for him.

On the second Sub-City street he has each weapon for PLAY passes (the mine for more, WAITS): TRIANGLE tapped, held, held with the lock-on (R2), held while he turns, held while he
walks. The order of the weapons and the ways he turns and walks come from --seed. --foes staged: no enemies, a target that stands still;
real: the street's enemies, with his life kept. frame_rate_play.py judges the runs: RAM, chain, sound, every picture of the window, and the
pixels of every picture in between and every finished one against a second drawing.

The third run changes the rate SWITCHES times in each weapon's play: between two calls of its handler while he taps or holds the trigger, between
two with a target locked (or in that stretch, where the game locks none), and while he turns or walks. The passes come from the run that finds
the last pass, which enters the same handlers.

One row per weapon. A weapon fails unless the slot in his hand is that weapon's in every call, the handler is HANDLERS' and no other, it was
entered after the tap, while held and (staged) with a target locked, a shot of its own type flew, and enough
pictures in between were shown while it ran. The calls must be the same in the three runs. In the switched run its handler, and the calls with a
target locked, must have been entered at both rates, with pictures in between.

Last line `pc-frame-rate-weapons: PASS|FAIL ...`. Exit status: 0 pass, 1 a check failed, 2 setup error."""
import argparse
import os
import random
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/pc"), str(ROOT / "tools"), str(ROOT / "tests")]

import frame_card  # noqa: E402
import frame_rate_play as frp  # noqa: E402
import game_run  # noqa: E402
import redux_frame as rf  # noqa: E402
import scale_play as sp  # noqa: E402

ATTACK, RECOIL, SUSTAINED, LUNGE = ("Weapon_step_special_attack", "Weapon_step_special_recoil", "Weapon_step_sustained_special", "Weapon_step_special_lunge")
# slot: (name, handler). The equip menu writes 0 or 2 to 13 (src/main/start_menu.c, Start_down_menu_step: a choice above 0 is slot choice + 1).
HANDLERS = {0: ("nothing equipped (the kick)", ATTACK), 2: ("Machine Buster", ATTACK), 3: ("Powered Buster", RECOIL), 4: ("Drill Arm", SUSTAINED),
            5: ("Grenade Arm", ATTACK), 6: ("Spread Buster", ATTACK), 7: ("Vacuum Arm", SUSTAINED), 8: ("Active Buster", ATTACK),
            9: ("Blade Arm", LUNGE), 10: ("Grand Grenade", ATTACK), 11: ("Splash Mine", ATTACK), 12: ("Shield Arm", SUSTAINED),
            13: ("Shining Laser", SUSTAINED)}
CARD, MOMENTS = "subcity-street2-shot", "config/pc_frame_moments.yaml"
# He plays on the street from about pass 5400. A weapon's turn begins with CHANGE passes in which he only stands: the last weapon's shots and effects end (a
# mine lies for 300 passes), then the next one's program is read over the old one's. No player changes a weapon with a shot in the air: Roll does it.
START, CHANGE, PLAY = 5700, 420, 460
# what he does in a stretch: (name, first pass, last pass)
PARTS = (("tap", 80, 149), ("held", 150, 234), ("lock", 240, 334), ("turn", 345, 394), ("walk", 395, 459))
# At most four mines lie at a time, and each for some 300 passes: he waits for the old ones before he lays more.
MINE, WAITS = 11, {"lock": 320, "turn": 640, "walk": 640}
LEAST_BETWEEN = 10
SWITCHES = 3            # in each weapon's play: on the trigger, in the lock-on, and while he turns or walks
CALL = re.compile(r"^weapon: pass=(\d+) handler=(\w+) slot=(-?\d+) phase=(-?\d+) lock=([01])$", re.M)
GIVE = re.compile(r"^weapon: pass=(\d+) give=(\d+) energy=(-?\d+)$", re.M)
SHOT = re.compile(r"^weapon: pass=(\d+) shot=(\d+)$", re.M)
DRAWN = re.compile(r"^drawn: pass=(\d+) live=([0-9a-f]{40}) between=([0-9a-f]{40}|split|-)$", re.M)
WRAPS = ["pc_frame_rate_pass", "pc_between_capture", "Nearobj_pick_nearest", ATTACK, RECOIL, SUSTAINED, LUNGE]


def parts(weapon):
    """PARTS as this weapon has them: ({name: passes later}, [(name, first pass, last pass)])."""
    later = {name: WAITS.get(name, 0) if weapon == MINE else 0 for name, _, _ in PARTS}
    return later, [(name, first + later[name], last + later[name]) for name, first, last in PARTS]


def play(weapon):
    return PLAY + max(parts(weapon)[0].values())


def plan(weapons, foes, seed):
    """(the program's plan, presses, first pass of each weapon's play() passes, the pass after the last)."""
    rng = random.Random(f"{foes}-{seed}")
    order = list(weapons)
    rng.shuffle(order)
    words, presses, at = [(START - 10, "calm" if foes == "staged" else "alive"), (START - 10, "foe:none" if foes == "staged" else "foe:real")], [], {}
    end = START
    for weapon in order:
        base = at[weapon] = end + CHANGE
        end = base + play(weapon)
        later, _ = parts(weapon)
        words.append((base - CHANGE, f"weapon:{weapon}"))
        turn, way = rng.choice(("L1", "R1")), rng.choice(("UP", "DOWN", "LEFT", "RIGHT"))
        if foes == "staged":
            words += [(base + later["lock"] + 236, f"foe:{rng.choice((250, 400, 700))},{rng.choice((-200, 0, 200))},{rng.choice((-150, 0, 250))}"), (base + later["lock"] + 335, "foe:none")]
        for part, first, buttons, hold in (("tap", 80, "TRIANGLE", 4), ("held", 150, "TRIANGLE", 60), ("lock", 240, "R2", 90), ("lock", 256, "R2+TRIANGLE", 50),
                                           ("turn", 345, f"{turn}+TRIANGLE", 35), ("walk", 395, f"{way}+TRIANGLE", 40)):
            presses.append({"spec": f"pass:{base + later[part] + first}", "button": buttons, "hold": hold})
    return " ".join(f"{p} {w}" for p, w in words), presses, at, end


def schedule(at, text, seed):
    """The passes to switch the rate at: SWITCHES in each weapon's play, each between two calls of its handler. `text`: a run of the same
    plan, for the passes the game enters the handler in."""
    rng, out = random.Random(f"switch-{seed}"), []
    calls = [(int(p), lock == "1") for p, _, _, _, lock in CALL.findall(text)]
    for weapon, base in sorted(at.items(), key=lambda x: x[1]):
        own = {part: (base + first, base + last) for part, first, last in parts(weapon)[1]}
        held = [p for p, _ in calls if own["tap"][0] <= p <= own["held"][1]]
        lock = [(p, on) for p, on in calls if own["lock"][0] <= p <= own["lock"][1]]
        aimed = [p for p, on in lock if on]
        for what, got in (("tap and held", held), ("lock", aimed if len(aimed) >= 8 else [p for p, _ in lock]),
                          ("turn and walk", [p for p, _ in calls if own["turn"][0] <= p <= own["walk"][1]])):
            if len(got) < 8:
                raise sp.Problem(f"weapon {weapon}: its handler was entered {len(got)} times in {what}: too few to switch between")
            out.append(rng.choice(got[len(got) // 4:3 * len(got) // 4]))
    return out


def drawn(run, path, first, last, scale):
    """frame_rate_play.captured() for this program, which prints the hashes: one line for each of the passes `first` to `last`, in their order."""
    rows = []
    for line in run.text.splitlines():
        if "drawn:" not in line:
            continue
        if not (m := DRAWN.fullmatch(line)):
            raise ValueError(f"a line nobody can read: {line[:120]!r}")
        rows.append((int(m[1]), m[2], {"-": None, "split": frp.SPLIT}.get(m[3], m[3])))
    for n, want in zip([r[0] for r in rows] + [None], [*range(first, last + 1), None]):
        if n != want:
            raise ValueError(f"pass {n} where pass {want} was due, {len(rows)} lines for passes {first} to {last}")
    return {n: (live, mid) for n, live, mid in rows}


def judge(at, runs, foes):
    """(problems, one row per weapon) of {mode: (run, rows, walks)}."""
    calls = {mode: CALL.findall(run.text) for mode, (run, *_) in runs.items()}
    shots = {mode: SHOT.findall(run.text) for mode, (run, *_) in runs.items()}
    gives = {mode: GIVE.findall(run.text) for mode, (run, *_) in runs.items()}
    problems = [f"{mode}: other {what} than at 30" for what, got in (("handler calls", calls), ("shots", shots), ("weapons in hand", gives))
                for mode in got if got[mode] != got["30"]]
    between, by_turns = ({r.b for r in runs[mode][1] if r.kind == "blend" and r.took} for mode in ("60", "switched"))
    rate = {w[0]: 60 if w[5] else 30 for w in runs["switched"][2]}      # of each pass of the switched run
    out = []
    for weapon, base in sorted(at.items()):
        name, handler = HANDLERS[weapon]
        until, own = base + play(weapon), parts(weapon)[1]
        mine = [(int(p) - base, h, int(slot), lock == "1") for p, h, slot, _, lock in calls["60"] if base <= int(p) < until]
        seen = {part: [m for m in mine if first <= m[0] <= last] for part, first, last in own}
        types = sorted({int(t) for p, t in shots["60"] if base <= int(p) < until})
        given = [int(g) for p, g, _ in gives["60"] if base - CHANGE <= int(p) < base + PARTS[0][1]]
        ran = sum(base + m[0] in between for m in mine)
        locked = sum(m[3] for m in seen["lock"])
        wrong = []
        if given != [weapon] or {m[2] for m in mine} - {weapon}:
            wrong.append(f"in his hand: {given}, the handlers saw slot {sorted({m[2] for m in mine})}")
        if {m[1] for m in mine} != {handler}:
            wrong.append(f"handlers {sorted({m[1] for m in mine})}, not {handler}")
        wrong += [f"the handler was not entered: {part}" for part in ("tap", "held", "lock", "turn", "walk") if not seen[part]]
        if foes == "staged" and not locked:
            wrong.append("never entered with a target locked")
        if 128 + weapon not in types:
            wrong.append(f"no shot of its own, only {types}")
        if ran < LEAST_BETWEEN:
            wrong.append(f"only {ran} pictures in between while it ran")
        entered = sorted({base + m[0] for m in mine})
        aimed = sorted({base + m[0] for m in seen["lock"] if m[3]})
        changes = [f"{p}:{rate[p]}" for p in range(base, until) if rate.get(p) != rate.get(p - 1) and p in rate]
        switched = [f"{what} {sum(rate.get(p) == 30 for p in got)} at 30 and {sum(rate.get(p) == 60 for p in got)} at 60, {len(by_turns & set(got))} with a picture in between"
                    for what, got in (("calls", entered), ("with a target locked", aimed)) if got]
        for what, got in (("the handler ran", entered), ("he had a target locked", aimed)):
            if got and {rate.get(p) for p in got} != {30, 60}:
                wrong.append(f"the switched run never changed the rate while {what}")
            elif got and not by_turns & set(got):
                wrong.append(f"the switched run shows no picture in between while {what}")
        out.append(f"weapon  {weapon:2} {name}: slot {sorted({m[2] for m in mine})}, {' '.join(sorted({m[1] for m in mine})) or '-'}; calls " +
                   ", ".join(f"{part} {len(got)}" for part, got in seen.items()) + f" (target locked {locked}); shot types {types}; pictures in between while it "
                   f"ran {ran}, in its stretch {sum(base <= b < until for b in between)}; switched at {' '.join(changes) or '-'}: {'; '.join(switched) or '-'}" +
                   (": WRONG" if wrong else ""))
        problems += [f"weapon {weapon} {name}: {w}" for w in wrong]
    return problems, out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--weapons", type=int, nargs="+", default=sorted(HANDLERS), choices=sorted(HANDLERS), metavar="N")
    ap.add_argument("--foes", choices=("staged", "real"), default="staged")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--option", action="append", default=[], metavar="KEY=VALUE")
    ap.add_argument("--out", default="build/pc/framerate-weapons")
    ap.add_argument("--cue", default=game_run.DEFAULT_CUE)
    ap.add_argument("--timeout", type=float, default=7200.0)
    ap.add_argument("--jobs", type=int, default=3, choices=(1, 2, 3))
    ap.set_defaults(game_arg=[], compared=0, switches=SWITCHES, scale=2, seeds=[1], random_passes=0, expect=["blend"])
    a = ap.parse_args(argv)
    weapons = list(dict.fromkeys(a.weapons))
    words, presses, at, end = plan(weapons, a.foes, a.seed)
    a.pixels = (START, end)
    label = f"{a.foes}-{a.seed}"
    try:
        out = rf.under_build(ROOT / a.out, "--out")
        out.mkdir(parents=True, exist_ok=True)
        card, _, _ = frame_card.ensure(CARD, rf.load_cards(MOMENTS, rf.load_moments(MOMENTS))[CARD], ROOT / "build/pc/pc_game", a.cue)
        way = rf.load_cards(MOMENTS, rf.load_moments(MOMENTS))[CARD]["press"][:6]
        from test_pc_overlay import build_game
        folder = out / f"program-{label}"
        folder.mkdir(exist_ok=True)
        program = build_game(folder, (ROOT / "tests/pc_weapon_give.c").read_text(), WRAPS)
    except (rf.SetupError, game_run.SetupError, frame_card.SetupError, frame_card.CardError, AssertionError) as e:
        print(f"pc-frame-rate-weapons: error: {e}", file=sys.stderr)
        return 2
    os.environ.update(SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy", WEAPONS=words)
    for name in ("DISPLAY", "WAYLAND_DISPLAY"):
        os.environ.pop(name, None)
    kept = {}
    print(f"plan    {label}: {words}", flush=True)
    try:
        problems, report = frp.group(a, program, out, label, [{"name": "end", "spec": f"pass:{end}"}], way + presses, ["--card1", str(card), "--card1-scratch"], drawn, kept,
                                     lambda text: schedule(at, text, a.seed))
    except sp.Problem as e:
        problems, report = [str(e)], []
    print("\n".join(report))
    runs = {mode: x for mode, x in kept.get(1, {}).items() if mode in ("30", "60", "switched")}
    if len(runs) == 3:
        got, lines = judge(at, runs, a.foes)
        print("\n".join(lines))
        problems += got
    else:
        problems.append("not every run was there to look for the weapons")
    for p in problems:
        print(f"FAIL    {p}")
    print(f"pc-frame-rate-weapons: {'FAIL' if problems else 'PASS'} {len(weapons)} weapons, foes {a.foes}, seed {a.seed}: {len(problems)} problems; "
          f"the pixels of {a.compared} pictures in between compared")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())

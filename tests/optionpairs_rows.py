"""The tests of the options that change play, for tools/pc/optionpairs.py (src/pc/features/options/option_checks.yaml, `used`): each gets one row of
options as it was played on one route (optionpairs.Case) and says what is wrong with it. pytest does not collect them; tests/test_optionpairs.py
feeds them made-up runs."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import savesum_check  # noqa: E402

PLACE = ("stage", "area", "x", "y", "z", "yaw")
SLOT = 1            # the save goes to the card's second file, the first free one


def number(p, *names):
    return tuple(int(p[n]) for n in names)


def start_opens(run):
    """Where the START screen comes up: the first pass of main state 4."""
    return next(i for i, p in enumerate(run["passes"]) if p["gmode"] == "4")


def run_and_shoot(case):
    """Firing changes nothing of the run: with SQUARE never pressed, the player is at the same place, with the same life, on every pass until START.
    The one other field is `lock`, which belongs to the shot: the game sets it on each pass of its own running fire, and on no other here."""
    run, twin, out = case.run, case.twin, []
    ends = [start_opens(r) for r in (run, twin, case.without)]
    if len(set(ends)) != 1:
        return [f"START opens at another pass: {ends}"]
    shown = (*PLACE, "hp", "gmode", "mode", "stun")
    shots, stopped = 0, False
    for a, b, off, before in zip(run["passes"][1:ends[0]], twin["passes"][1:], case.without["passes"][1:], run["passes"]):
        wrong = [f"{n} {b[n]} -> {a[n]}" for n in shown if a[n] != b[n]]
        if (lock := "1" if a["fire"] == "1" else b["lock"]) != a["lock"]:
            wrong.append(f"lock {lock} -> {a['lock']}")
        if wrong and not out:
            out.append(f"pass {a['pass']}: not as without the shots: {', '.join(wrong)}")
        if b["fire"] == "1":
            out.append(f"pass {b['pass']}: the run without SQUARE fires")
            break
        shots += a["fire"] == "1" and number(a, "x", "z") != number(before, "x", "z")
        stopped |= number(off, "x", "z") != number(a, "x", "z")
    if shots < 20:
        out.append(f"only {shots} passes on which it fires and moves")
    if not stopped:
        out.append("without the option the player runs as far, so this route does not show it")
    if run["files"] != case.without["files"]:
        out.append(f"{run['files']} saves on the card, {case.without['files']} without the option")
    return out


def entrance():
    """Where a new game's first room puts the player. The route's mark cd:14+590 holds the defaults' run to the same place."""
    return dict(zip(PLACE, (0, 1, 2822, -1, -4833, 0)))


def image(path, slot):
    """The save image of a file of the card, its sums checked."""
    card, name = path.read_bytes(), f"BASLUS-00603-DASH{slot:02d}"
    if savesum_check.check_card(card, name) != [(name, [])]:
        raise ValueError(f"{name}: its sums are wrong")
    at = [128 * i for i in range(1, 16) if card[128 * i] == 0x51 and card[128 * i + 10:128 * i + 30].split(b"\0")[0].decode() == name]
    return card[64 * at[0]:64 * at[0] + 0x2000]


def save_anywhere(case):
    """START, Save, the second file: the file holds what the game had, at the entrance; the game goes on as it was."""
    passes, out = case.run["passes"], []
    opened = passes[start_opens(case.run) - 1]
    screens = [i for i, p in enumerate(passes) if p["gmode"] == "6"]
    if not screens:
        return ["the save screen never opened"]
    after = passes[screens[-1] + 1:]
    kept = (*PLACE, "hp", "flags", "pieces")
    back = next((p for p in after if p["gmode"] == "3"), None)
    if back is None:
        return ["play does not go on after the save"]
    out += [f"the save changed {n}: {opened[n]} -> {back[n]}" for n in kept if back[n] != opened[n]]
    if case.run["files"] != case.without["files"] + 1:
        return [*out, f"{case.run['files']} saves on the card, {case.without['files']} without the option"]
    b, want = image(case.run["card_path"], SLOT), entrance()
    held = dict(zip(PLACE, (*struct.unpack_from("<BB", b, 0x194), *struct.unpack_from("<hhh2xH", b, 0x1C0))))
    out += [f"the save holds {n}={held[n]}, the entrance has {want[n]}" for n in PLACE if held[n] != want[n]]
    if struct.unpack_from("<h", b, 0x1CC)[0] != int(opened["hp"]):
        out.append(f"the save holds hp={struct.unpack_from('<h', b, 0x1CC)[0]}, the game had {opened['hp']}")
    if number(opened, "x", "z") == (want["x"], want["z"]):
        out.append("the player stands at the entrance, so this route does not show where a save puts them")
    if number(back, "x", "z") == number(passes[-1], "x", "z"):
        out.append("the step after the save moves nobody")
    return out


def saved_anywhere(case):
    """Continue from that file: the player is at the entrance of the area, in play."""
    want = {**entrance(), "gmode": 3}
    p = case.run["passes"][-1]
    out = [f"after Continue {n}={p[n]}, not {v}" for n, v in want.items() if int(p[n]) != v]
    if all(int(case.without["passes"][-1][n]) == v for n, v in want.items()):
        out.append("without the option the game is there too, so this route does not show it")
    return out

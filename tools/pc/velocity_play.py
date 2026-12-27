"""The velocity picture (plan row P6; docs/design-2.0/motion-vectors.md) in the running game. Run by tools/pc/velocity_play.sh
in a disposable game-data job: it builds the game of BASE and of the tip with tests/vk_velocity_capture.h at the pass boundary.

For each group of moments, one replay from power-on or from a card, then a camera turn and random presses (fixed seed):
  the game of BASE writes every pass's display area, RAM and colour; the tip with the switch off, then with MML_VK_VELOCITY=1,
  must equal it byte for byte on every pass (the first differing pass is printed);
  with the switch on every pixel of every pass is checked for what the picture promises and counted by class, per stage;
  the passes whose display is in the 24-bit mode (a film's frame) are counted, must be BASE's, and get their classes (`film` lines);
  at the moments and twice in the walk the colour and the velocity picture go side by side into a PNG in the job's private folder;
  at six passes of the walk, and at up to eight passes of the whole run in which much of the picture moves (the program names
  them: `P6 auto`), the vectors are tried on the colour of the pass before (`back` lines): the place a vector names must hold
  the pixel's colour better than the same place, half the vector, twice the vector and the vector reversed. Left out, and
  counted in the line: a pixel with a tried place outside the picture, under a semi-transparent primitive's box (the veil), or
  where both passes show something without a projection record (class no-record standing there: the status display, text).
  A wrong vector there is not found by this comparison;
  beside each kind the reversed vectors must still be refused (`planted:` lines). A group that claims
  this comparison (COMPARED) and has no judged pass FAILS as inconclusive; one that does not claim it is printed as
  `not compared` and named in the last line.
Groups with situations (config/pc_steady_situations.yaml and its scheme 2.0 twin, or WINDOWS below): the situation's presses are
  added, its needs are judged from the state lines of the run with the picture on (tools/pc/steady_check.py's judge_needs), and
  the classes are counted over its passes (`situation` lines).
`special`: the route fires the Active Buster itself; the probe of `weapons` is linked in without a plan and only says which
  handler the game entered and which shots came to life (`fired` line; FIRED).
`weapons`: every slot of the equip menu, and the empty hand, on the second Sub-City street, given by tests/velocity_weapons_probe.c
  at the same pass in all three runs; per slot the handler of Weapon_special_handlers the game entered (HANDLERS) and the classes.
`window`: tests/steady_window_game.py's run in a window (the focus lost and back, the pause), without the picture and with it:
  the display area, the RAM and the colour of every pass (the capture's file) and the sound file, sample for sample.
`time`: milliseconds a pass over 144 passes, BASE, off and on, at 2x and 4x, and three planted faults of the off-cost checks, each
  in a run of its own. In a --gpu job (tools/pc/gpu_run.py) on the card.
`unjudged`: the planted fault of the comparison: no pass is handed to the `back` check; every COMPARED group named must fail.
`--link OUT`: the game as it stands in build/pc linked once more with tests/velocity_weapons_probe.c (velocity_play.sh)."""
from collections import defaultdict
import hashlib
import os
from pathlib import Path
import random
import re
import shutil
import struct
import sys
import tempfile
import time
from types import SimpleNamespace

sys.path.insert(1, str(Path(__file__).resolve().parents[2] / "tests"))

import frame_card
import game_run
import redux_frame as rf
import scale_play as sp
import steady_check as sc

PC = Path("build/pc").resolve()
BASE, TIP = PC / "base_game", PC / "tip_game"
BASE_WEAPONS, TIP_WEAPONS = PC / "base_weapons", PC / "tip_weapons"
OUT = PC / "p6"
A = SimpleNamespace(cue=game_run.DEFAULT_CUE, timeout=3600, game_arg=[])    # game_arg: vk_shadow.probe's (its --game-arg)
CLASSES = ("none", "known", "no-record", "cut", "new-object", "object-jump", "unresolved")
PAINT = ((0, 0, 0), None, (0, 0, 90), (160, 0, 0), (160, 160, 0), (160, 0, 160), (200, 100, 0))
SHARE = re.compile(r"^P6 share (\d+) stage (-?\d+) pixels (\d+) :((?: \d+){7}) longest ([0-9.]+)$", re.M)
SITUATIONS, SCHEME2 = "config/pc_steady_situations.yaml", "config/pc_steady_situations_scheme2.yaml"
SCHEME = "controls.scheme="
# label: (the moments file, the card or None, the power-on press file, more). More: `sits`: the file's `situations:` section gives
# each moment its window, presses and needs; `only`: these moments of it; `args`: more arguments for every run of the group.
GROUPS = {
    "death": ("config/pc_scale_play_moments.yaml", None, "config/pc_play_death.press", {}),
    "shop": ("config/pc_scale_play_moments.yaml", "junk-shop", None, {}),
    "boss": ("config/pc_steady_moments.yaml", "ruin-boss", None, {}),
    # a scripted scene and the play after it (the police scene of the town, then talking to an actor), and the flight scene
    "scene": ("config/pc_frame_moments.yaml", "town-scene2", None, {}),
    "flight": ("config/pc_frame_moments.yaml", "island-top", None, {}),
    # steady_check's played situations: the title and the opening, the pause, the buster with no special weapon, the lock-on and
    # the quick turns, in both control schemes (the scheme's proof is the turn button's need)
    "played": (SITUATIONS, None, "config/pc_play_death.press",
               {"sits": True, "only": ("boot", "pause", "buster", "lock-turn", "turn-side", "turn-button"), "args": ("--option", SCHEME + "1.0")}),
    "played2": (SCHEME2, None, "config/pc_play_death.press", {"sits": True, "args": ("--option", SCHEME + "2.0")}),
    "mines": (SITUATIONS, "woods-mines", None, {"sits": True}),
    "machine": (SITUATIONS, "mb-door", None, {"sits": True}),
    "save": (SITUATIONS, "support-car", None, {"sits": True}),      # Continue, the stage's load, the SUPPORT screen, the save screen
    "screens": ("config/pc_scale_play_screens.yaml", None, "config/pc_scale_play_screens.press", {}),   # the map, the options page
    # the Active Buster fired in the street's fight: the route's own presses; the probe only watches (no plan, nothing written)
    "special": ("config/pc_shadow_situations_screens.yaml", "street1-foes", None, {"probe": True}),
    "weapons": ("config/pc_frame_moments.yaml", "subcity-street2-shot", None, {"weapons": True}),
}
# The windows of the groups whose file has no `situations:` section: moment: (first pass, last pass, needs as steady_check's).
WINDOWS = {
    "screens": {"map": (3500, 3660, {}), "options": (4100, 4270, {}), "options-changed": (4280, 4300, {})},
    "special": {"special-weapon": (5936, 6420, {})},
}
# Does the group claim the comparison of its vectors with the game's colour? True: at least one pass of the run must be judged,
# else the job FAILS as inconclusive. False: nothing is claimed; `not compared` is printed and the last line names the group.
# `save` claims nothing: its screens stand still, and the one pass of its route in which much moves (5093, the stage shown after its
# load) lies whole under a semi-transparent box or names places outside (MJS 261226-024756-dee7fe: 0 pixels left to judge of 110345).
COMPARED = {"death": True, "shop": True, "boss": True, "scene": True, "flight": True, "played": True, "played2": True, "mines": True,
            "machine": True, "save": False, "screens": True, "special": True, "weapons": True}
# The weapons group (the way of tests/pc_weapon_give.c on the branch frame-rate): slot: (name, the handler the game must enter).
# The equip menu writes 0 or 2 to 13 (src/main/start_menu.c, Start_down_menu_step: a choice above 0 is slot choice + 1).
W_ATTACK, W_RECOIL, W_SUSTAINED, W_LUNGE = ("Weapon_step_special_attack", "Weapon_step_special_recoil", "Weapon_step_sustained_special",
                                            "Weapon_step_special_lunge")
HANDLERS = {0: ("nothing equipped (the kick)", W_ATTACK), 2: ("Machine Buster", W_ATTACK), 3: ("Powered Buster", W_RECOIL), 4: ("Drill Arm", W_SUSTAINED),
            5: ("Grenade Arm", W_ATTACK), 6: ("Spread Buster", W_ATTACK), 7: ("Vacuum Arm", W_SUSTAINED), 8: ("Active Buster", W_ATTACK),
            9: ("Blade Arm", W_LUNGE), 10: ("Grand Grenade", W_ATTACK), 11: ("Splash Mine", W_ATTACK), 12: ("Shield Arm", W_SUSTAINED),
            13: ("Shining Laser", W_SUSTAINED)}
WRAPS = ["capture_pass", W_ATTACK, W_RECOIL, W_SUSTAINED, W_LUNGE]
# The windows in which the route itself fires a special weapon: group: {moment: (slot, the handler the game must enter)}. Judged
# from the probe's `weapon:` lines (judge_fired), not from the state lines: with `special_shot` and `lock: 1` as needs the run of
# MJS 261225-203709-30362e was refused although its pictures show the fight (the state line's `lock` is the bit 2 of +0x174 and
# its `shots` two pools; what the Active Buster sets of them in this fight was not looked at further).
FIRED = {"special": {"special-weapon": (8, W_ATTACK)}}
# He plays on the street from about pass 5400. A weapon's stretch begins with W_CHANGE passes in which he only stands: the probe
# waits until the last weapon's shots and effects are over (at most 340 passes; a mine lies for 300), then the hand is empty W_WAIT
# passes while the next one's program is read. The values of tools/pc/frame_rate_weapons.py (branch frame-rate). A weapon given
# with a shot of the old one alive stopped BASE's game too (MJS 261225-210653-3e09a8: the Shield Arm 88 passes after the Splash
# Mine's last press).
W_START, W_CHANGE, W_PLAY, W_WAIT = 5700, 420, 380, 60
W_STRETCH = W_CHANGE + W_PLAY
W_REST = 80     # passes with no button at the end of a stretch: a weapon asked for 8 passes after the last press, while the old one's
                # handler still ran, stopped BASE's game as well (MJS 261225-203711-40883a: the Machine Buster in phase 4)
W_CALL = re.compile(r"^weapon: pass=(\d+) handler=(\w+) slot=(-?\d+) phase=(-?\d+) lock=([01])$", re.M)
W_GIVE = re.compile(r"^weapon: pass=(\d+) give=(\d+) energy=(-?\d+)$", re.M)
W_SHOT = re.compile(r"^weapon: pass=(\d+) shot=(\d+)$", re.M)
PLANTED = {-1.0: False, 2.0: False, 0.5: False}     # the `back` check's planted faults: refused yet?
VEILED = []     # the first accepted pass with pixels left out under the veil, on which the reversed vectors were refused
FLATTED = []    # the same for the pixels left out because a tried place shows something standing without a record in both passes
# The class of what stands in front of the scene: no-record (the status display, text). A tried place is left out only when BOTH
# passes have it there. The class alone is not enough: a polygon of the scene whose corner the recorder lost is no-record too, and
# with every such place of the pass before left out the boss room's pass 5215 lost the 2040 pixels whose vector names the boss's
# own body one pass earlier and was refused (MJS 261226-041752-a6bdb2). Class none (nothing drawn) is never left out: a vector
# that names a place where nothing was drawn is something this comparison must see.
STANDING = 2.0
LATE = []       # failures of the `back` lines: told at the end, after every other line of the job is out
UNCOMPARED = []  # the groups run that do not claim the comparison with the game's colour
shares = defaultdict(lambda: [0, [0]*7, (0.0, "")])    # stage -> passes, pixels by class, the longest vector in PS1 pixels and where
# Wall seconds for one card of the chain, replayed without drawing (release_check's own limit for one replay). frame_card's 300 s
# was too short for the 87,281 passes of card-attack on a busy farm host (MJS 261225-104850-97255f: `replay timed out`).
CARD_TIMEOUT = 1800


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def pass_list(text, n, frames):
    seen = re.findall(r"^P6 (\d+) (\d+)$", text, re.M)
    require(seen == [(str(i), str(n)) for i in range(1, frames+2)], f"pass gap {len(seen)} vs {frames+1}")


def share_rows(text, n, frames):
    """{pass: (stage, pixels, counts, longest)} of a run with the picture on: one line for every pass (a blank display has none)."""
    rows = {int(p): (int(s), int(px), [int(c) for c in counts.split()], float(longest)/n)
            for p, s, px, counts, longest in SHARE.findall(text)}
    blank = {int(p) for p in re.findall(r"^P6 share (\d+) stage -?\d+ blank$", text, re.M)}
    missing = sorted(set(range(1, frames+2)) ^ (set(rows) | blank))
    require(not missing and not set(rows) & blank,
            f"share gap: {len(rows)} + {len(blank)} blank of {frames+1} passes (first without a line: {missing[0] if missing else 'none'})")
    for p, (_, px, counts, _) in rows.items():
        require(sum(counts) == px, f"pass {p}: the classes do not add up to the picture")
    return rows


def film_passes(text):
    """The passes of a run whose display was in the 24-bit mode (a film's frame): the capture names each (`P6 depth24`)."""
    return [int(p) for p in re.findall(r"^P6 depth24 (\d+)$", text, re.M)]


def judge_film(label, name, ref, one, frames, rows=None):
    """The line of the 24-bit passes; a ValueError when the run's are not BASE's."""
    film, base = film_passes(one), film_passes(ref)
    require(film == base, f"{label} {name}: the passes with a 24-bit display are not BASE's (first {next(iter(sorted(set(film) ^ set(base))), None)})")
    line = f"film    {label} {name}: {len(film)} of {frames+1} passes show a 24-bit display (a film's frame), as in BASE's run"
    if film and rows is not None:
        total = [sum(rows[p][2][c] for p in film if p in rows) for c in range(7)]
        line += f" (first {film[0]}, last {film[-1]}): " + " ".join(f"{c} {v/max(sum(total), 1):.1%}" for c, v in zip(CLASSES, total))
    return line


def reject(action, expected):
    try:
        action()
    except ValueError as e:
        require(expected in str(e), str(e))
        print("planted:", e)
    else:
        raise ValueError("accepted fault: " + expected)


def sheet(label, n, k, row):
    """One dump: the colour beside the velocity picture, recounted here against the run's own line for that pass."""
    raw = (PC / f"v{k}.bin").read_bytes()
    require(len(raw) >= 24, "short capture")
    p, scale, w, h, depth24, stage = struct.unpack_from("<6I", raw)
    cw = w*3//2 if depth24 else w
    require(p == k and scale == n and len(raw) == 24 + 2*cw*h + 17*w*h, "short capture")
    colour = struct.unpack_from(f"<{cw*h}H", raw, 24)
    v = struct.unpack_from(f"<{4*w*h}f", raw, 24 + 2*cw*h)
    counts, rows = [0]*7, bytearray()
    for y in range(h):
        left, right = bytearray(), bytearray()
        for x in range(w):
            dx, dy, _, c = v[4*(y*w+x):4*(y*w+x)+4]
            require(c in range(7), "invalid class")
            c = int(c)
            counts[c] += 1
            if c == 1:      # grey: still; red and green: the way back, 16 PS1 pixels a pass fill the range
                right.extend((max(0, min(255, round(128 + dx*127/(16*n)))), max(0, min(255, round(128 + dy*127/(16*n)))), 128))
            else:
                require(dx == 0 and dy == 0, "a vector without the class for it")
                right.extend(PAINT[c])
            word = 0 if depth24 else colour[y*w+x]
            left.extend(((word >> shift) & 31)*255//31 for shift in (0, 5, 10))
        rows += left + right
    require(row is not None and counts == row[2], f"pass {k}: the dump's classes {counts} are not the run's line {row and row[2]}")
    dest = Path("/mjs/jobs") / os.environ["MJS_JOB_ID"] / f"{label}-{n}x-pass{k}.png"
    sp.write_png(dest, 2*w, h, rows)
    known = counts[1]
    drawn = sum(counts[1:])
    print(f"picture {label} {n}x pass {k} stage {stage & 0xff}: {dest} ({w}x{h}; with a vector {known/(w*h):.1%} of the picture, "
          f"{known/max(drawn, 1):.1%} of what polygons drew)")


def dump_of(k, n):
    raw = (PC / f"v{k}.bin").read_bytes()
    require(len(raw) >= 24, f"pass {k}: short capture")
    p, scale, w, h, depth24, _ = struct.unpack_from("<6I", raw)
    require(not depth24, f"pass {k}: a 24-bit display has no colour words to try the vectors on")
    require(p == k and scale == n and len(raw) == 24 + 19*w*h, f"pass {k}: short capture")
    veil = raw[24 + 18*w*h:]
    require(set(veil) <= {0, 1}, f"pass {k}: the veil holds another value than 0 and 1")
    return w, h, struct.unpack_from(f"<{w*h}H", raw, 24), struct.unpack_from(f"<{4*w*h}f", raw, 24 + 2*w*h), veil


TRIED = (1, 0, 0.5, 2, -1)      # the vector as given, none, half, twice, reversed
MOVING = 200                    # PS1 pixels moving two PS1 pixels or more: fewer and a pass says nothing
AUTO = 20 * MOVING              # so many, and the program dumps the pass by itself (P6_AUTO): a twentieth of the picture


def back(n, k, given=1.0):
    """The vectors of pass K tried on the colour of pass K-1: (pixels judged, {multiple: summed colour difference}, pixels left
    out because one of the tried places is outside the picture, pixels left out because the pixel in pass K or one of the tried
    places in pass K-1 lies under the veil: in the box of a semi-transparent primitive, where the colour is a mix of two layers
    and says nothing of the layer the vector belongs to, pixels left out because one of the tried places is class no-record
    in pass K-1 and in pass K (STANDING: the status display, text): it stood in front of the surface there, and the colour
    there is not the surface's. With most of a pass under the veil the pixels beside the status display were all that was
    left, and the pass was refused where the vector is the ground's (played2 2x pass 2185, MJS 261226-024756-dee7fe)).
    `given`: a planted fault, the picture's vectors times it."""
    w, h, now, v, veil = dump_of(k, n)
    w0, h0, before, v_before, veil_before = dump_of(k-1, n)
    require((w0, h0) == (w, h), f"pass {k}: the display's size changed")
    judged, outside, veiled, flat, gaps = 0, 0, 0, 0, dict.fromkeys(TRIED, 0)
    for i in range(w*h):
        if v[4*i+3] != 1.0:
            continue
        dx, dy = given*v[4*i], given*v[4*i+1]
        if abs(dx) < 2*n and abs(dy) < 2*n:
            continue
        places = [(i % w + round(m*dx), i // w + round(m*dy)) for m in TRIED]
        if not all(0 <= x < w and 0 <= y < h for x, y in places):
            outside += 1
            continue
        if veil[i] or any(veil_before[y*w+x] for x, y in places):
            veiled += 1
            continue
        if any(v_before[4*(y*w+x)+3] == STANDING and v[4*(y*w+x)+3] == STANDING for x, y in places):
            flat += 1
            continue
        judged += 1
        a = now[i]
        for m, (x, y) in zip(TRIED, places):
            b = before[y*w+x]
            gaps[m] += abs((a & 31) - (b & 31)) + abs((a >> 5 & 31) - (b >> 5 & 31)) + abs((a >> 10 & 31) - (b >> 10 & 31))
    return judged, gaps, outside, veiled, flat


def look(label, n, k, rows):
    """A refused pass is shown: its sheet, the sheet of the pass before, and a map of the judged pixels (green: the colour of the
    pass before fits the vector better than no vector; red: no vector fits better; grey: the same; blue: moving, but under the
    veil here or at the vector's place in the pass before; blue-green: moving, but both passes show something without a record
    at the vector's place; black: not judged)."""
    for p in (k-1, k):
        sheet(label, n, p, rows.get(p))
    w, h, now, v, veil = dump_of(k, n)
    _, _, before, v_before, veil_before = dump_of(k-1, n)

    def gap(a, b):
        return abs((a & 31) - (b & 31)) + abs((a >> 5 & 31) - (b >> 5 & 31)) + abs((a >> 10 & 31) - (b >> 10 & 31))
    out, red, green, same = bytearray(), 0, 0, 0
    for i in range(w*h):
        dx, dy = v[4*i], v[4*i+1]
        x, y = i % w + round(dx), i // w + round(dy)
        if v[4*i+3] != 1.0 or (abs(dx) < 2*n and abs(dy) < 2*n) or not (0 <= x < w and 0 <= y < h):
            out.extend((0, 0, 0))
            continue
        if veil[i] or veil_before[y*w+x] or veil_before[i]:
            out.extend((0, 0, 140))
            continue
        if v_before[4*(y*w+x)+3] == STANDING and v[4*(y*w+x)+3] == STANDING:
            out.extend((0, 110, 110))
            continue
        with_vector, without = gap(now[i], before[y*w+x]), gap(now[i], before[i])
        if with_vector < without:
            green += 1
            out.extend((0, min(255, 80 + 12*(without - with_vector)), 0))
        elif without < with_vector:
            red += 1
            out.extend((min(255, 80 + 12*(with_vector - without)), 0, 0))
        else:
            same += 1
            out.extend((90, 90, 90))
    dest = Path("/mjs/jobs") / os.environ["MJS_JOB_ID"] / f"{label}-{n}x-pass{k}-fit.png"
    sp.write_png(dest, w, h, out)
    print(f"look    {label} {n}x pass {k}: {dest}: of the moving pixels (a place outside not left out here unless the vector's own is) "
          f"the vector fits better in {green}, no vector in {red}, the same in {same}")


def back_verdict(n, judged, gaps):
    """None: too few moving pixels to say anything; "": the vector as given fits best; else what fits better."""
    if judged < MOVING*n*n:
        return None
    better = [m for m in TRIED[1:] if gaps[m] <= gaps[1]]
    return "" if not better else "the colour of the pass before fits the vector times " + ", ".join(f"{m:g}" for m in better) + " at least as well"


def group_verdict(compared, said, least):
    """Empty, or why a group that claims the comparison with the game's colour (COMPARED) has not got it."""
    if compared and not said:
        return f"INCONCLUSIVE: no pass of the run had {least} moving pixels to judge: the vectors were not tried on the game's colour"
    return ""


def windows_of(label, moments):
    """{name: {first, last, press, needs}} of the group's situations: the file's own section, or WINDOWS."""
    source, _, _, more = GROUPS[label]
    if more.get("sits"):
        return sc.load_situations(Path(source), moments)
    out = {}
    for name, (first, last, needs) in WINDOWS.get(label, {}).items():
        require(name in {m["name"] for m in moments} and first <= last, f"{label}: the window {name} has no moment")
        out[name] = {"first": first, "last": last, "press": [], "needs": needs}
    return out


def weapon_plan(slots, play=W_PLAY):
    """(P6_WEAPONS, presses, {slot: first pass of its stretch}): tapped, held, held with the lock-on button, held in a turn; the
    presses begin W_CHANGE passes into the stretch. A ValueError when the presses leave fewer than W_REST passes without a button
    before the next weapon is asked for."""
    words, presses, at = [f"{W_START - 10} alive"], [], {}
    stretch = W_CHANGE + play
    for k, slot in enumerate(slots):
        at[slot] = W_START + k * stretch
        base = at[slot] + W_CHANGE
        words.append(f"{at[slot]} weapon:{slot}")
        for first, buttons, hold in ((80, "TRIANGLE", 4), (125, "TRIANGLE", 60), (195, "R2", 45), (200, "R2+TRIANGLE", 38), (245, "L1+TRIANGLE", 20),
                                     (268, "R1+TRIANGLE", 24)):
            presses.append({"spec": f"pass:{base + first}", "button": buttons, "hold": hold})
            require(first + hold + W_REST <= play, f"weapon {slot}: {buttons} is let go at pass {first + hold} of {play} passes of play: "
                                                   f"fewer than {W_REST} passes of rest before the next weapon")
    return " ".join(words), presses, at


def weapons_given(text, at):
    """{slot: the pass from which it is in his hand}; a ValueError when a slot's `give` line is missing, is another slot's, or
    lies outside the change passes of its stretch (the presses would meet an empty hand)."""
    gives = [(int(p), int(n)) for p, n, _ in W_GIVE.findall(text)]
    out = {}
    for slot, base in at.items():
        mine = [(p, n) for p, n in gives if base <= p < base + W_STRETCH]
        require(len(mine) == 1 and mine[0][1] == slot and base + W_WAIT <= mine[0][0] <= base + W_CHANGE,
                f"weapon {slot} ({HANDLERS[slot][0]}): not in his hand in the passes {base + W_WAIT}..{base + W_CHANGE} "
                f"(the give lines of its stretch: {mine})")
        out[slot] = mine[0][0]
    return out


def judge_weapons(text, at):
    """One line per slot of what the run's `weapon:` lines say; a ValueError when a slot was not in his hand, its handler was
    not entered, or another one was."""
    given = weapons_given(text, at)
    calls = [(int(p), h, int(s), int(lock)) for p, h, s, _, lock in W_CALL.findall(text)]
    shots = [(int(p), int(kind)) for p, kind in W_SHOT.findall(text)]
    lines = []
    for slot, base in at.items():
        name, handler = HANDLERS[slot]
        first, last = given[slot], base + W_STRETCH - 1
        mine = [c for c in calls if first <= c[0] <= last]
        require(mine, f"weapon {slot} ({name}): no handler was entered in the passes {first}..{last}")
        wrong = [c for c in mine if c[1] != handler or c[2] != slot]
        for p, entered, held, _ in wrong[:1]:
            raise ValueError(f"weapon {slot} ({name}): entered {entered} with slot {held} at pass {p}, expected {handler}")
        flown = sorted({kind for p, kind in shots if first <= p <= last})
        lines.append(f"weapon  {slot} {name}: in his hand from pass {first}; {handler} entered in {len({c[0] for c in mine})} passes "
                     f"(first {mine[0][0]}, last {mine[-1][0]}: {last - mine[-1][0]} passes before the next weapon), "
                     f"{sum(c[3] for c in mine)} calls with a target locked; shot types {flown or 'none'}")
    return lines


def judge_fired(text, name, first, last, slot, handler):
    """The line of a window in which the route fires the weapon `slot`; a ValueError when its handler was not entered for it in
    the passes, another handler or slot was, or no shot record of a special weapon came to life there."""
    calls = [(int(p), h, int(s), int(lock)) for p, h, s, _, lock in W_CALL.findall(text) if first <= int(p) <= last]
    require(calls, f"{name}: no handler of a special weapon was entered in the passes {first}..{last}")
    for p, entered, held, _ in [c for c in calls if c[1] != handler or c[2] != slot][:1]:
        raise ValueError(f"{name}: entered {entered} with slot {held} at pass {p}, expected {handler} with slot {slot}")
    shots = [(int(p), int(kind)) for p, kind in W_SHOT.findall(text) if first <= int(p) <= last]
    require(shots, f"{name}: no shot of a special weapon came to life in the passes {first}..{last}")
    return (f"fired   {name}: slot {slot} ({HANDLERS[slot][0]}): {handler} entered in {len({c[0] for c in calls})} of the passes {first}..{last} "
            f"(first {calls[0][0]}, last {calls[-1][0]}), {sum(c[3] for c in calls)} calls with a target locked; {len(shots)} shots came to life "
            f"(first at pass {shots[0][0]}), types {sorted({k for _, k in shots})}")


def sheet_faults(label, n, k, row):
    path = PC / f"v{k}.bin"
    original = path.read_bytes()
    _, _, w, h, depth24, _ = struct.unpack_from("<6I", original)
    first = 24 + 2*(w*3//2 if depth24 else w)*h
    known = next(i for i in range(w*h) if struct.unpack_from("<f", original, first + 16*i + 12)[0] == 1.0)
    other = next(i for i in range(w*h) if struct.unpack_from("<f", original, first + 16*i + 12)[0] != 1.0)
    moved = 3.0 if struct.unpack_from("<f", original, first + 16*other + 12)[0] == 2.0 else 2.0     # another class without a vector
    for offset, data, why in (
            (0, None, "short capture"),
            (first + 16*known + 12, struct.pack("<f", 9), "invalid class"),
            (first + 16*other, struct.pack("<f", 1), "a vector without the class for it"),
            (first + 16*other + 12, struct.pack("<f", moved), "are not the run's line")):
        try:
            path.write_bytes(original[:100] if data is None else original[:offset] + data + original[offset+len(data):])
            reject(lambda: sheet("fault", n, k, row), why)
        finally:
            path.write_bytes(original)
    reject(lambda: share_rows("P6 share 1 stage 0 pixels 4 : 1 1 1 0 0 0 0 longest 0.000\n", 1, 0), "do not add up")
    reject(lambda: share_rows("P6 share 2 stage 0 pixels 2 : 1 1 0 0 0 0 0 longest 0.000\n", 1, 1), "share gap")
    reject(lambda: pass_list("P6 1 1", 1, 1), "pass gap")


def setup(label, generator=None):
    source, card, press, more = GROUPS[label]
    source = Path(source)
    listed = rf.load_moments(source)
    moments = [m for m in listed if m.get("card") == card and m["name"] in more.get("only", [m["name"]])]
    require(moments, f"{label}: no moments")
    program = TIP_WEAPONS if more.get("weapons") or more.get("probe") else TIP
    if card is None:
        return moments, sp.power_on_presses(source, press), game_run.card_args([], "pc_velocity")
    spec = rf.load_cards(source, listed)[card]
    os.environ.pop("P6_MODE", None)
    began = time.monotonic()
    path, _, made = frame_card.ensure(card, spec, generator or program, A.cue, timeout=CARD_TIMEOUT)
    print(f"card    {label}: {card} {'made' if made else 'taken from the cache'} in {time.monotonic() - began:.0f} s (limit {CARD_TIMEOUT} s a card)")
    return moments, spec["press"], ["--card1", str(path), "--card1-scratch"]


def run(program, label, mode, n, steady, ms, presses, opts, frames, *, velocity, capture, start, dump=(), fault=None, auto=0, weapons=None,
        states=None):
    for name in ("MML_VK_VELOCITY", "P6_FAULT", "P6_DUMP", "P6_AUTO", "P6_WEAPONS"):
        os.environ.pop(name, None)
    os.environ.update(P6_MODE=capture, P6_START=str(start))
    if velocity:
        os.environ["MML_VK_VELOCITY"] = "1"
    if fault:
        os.environ["P6_FAULT"] = fault
    if dump:
        os.environ["P6_DUMP"] = "," + ",".join(map(str, dump)) + ","
    if auto:
        os.environ["P6_AUTO"] = str(auto)
    if weapons:
        os.environ["P6_WEAPONS"] = weapons
    args = sp.scale_args(n) + ["--option", "graphics.steady_models=" + ("on" if steady else "off")] + list(GROUPS[label][3].get("args", ()))
    log = OUT / label / mode / "state.jev"
    if states is not None:
        log.parent.mkdir(parents=True, exist_ok=True)
        log.unlink(missing_ok=True)
        args += ["--jev-log", os.path.relpath(log), "--jev-from", str(states), "--jev-step", "1", "--jev-recs"]
    one = sp.Run(A, program, OUT, label, mode, args, ms, presses, opts, frames)
    one.states = sc.state_rows(log.read_text(errors="replace")) if states is not None and log.is_file() else {}
    return one


def prepare(label, seed=421, generator=None):
    more = GROUPS[label][3]
    probed = bool(more.get("weapons") or more.get("probe"))
    base_game, tip_game = (BASE_WEAPONS, TIP_WEAPONS) if probed else (BASE, TIP)
    A.game_arg = list(more.get("args", ()))
    for name in ("P6_MODE", "P6_WEAPONS"):
        os.environ.pop(name, None)
    ms, presses, opts = setup(label, generator)
    windows = windows_of(label, ms)
    presses = presses + [e for w in windows.values() for e in w["press"]]
    os.environ.pop("P6_MODE", None)
    end, _, _ = sp.probe(A, tip_game, OUT, label, ms, presses, opts)
    A.game_arg = []
    end = max([end] + [w["last"] for w in windows.values()])
    plan, at = None, {}
    if more.get("weapons"):
        plan, pressed, at = weapon_plan(sorted(HANDLERS))
        require(end < W_START - 10, f"{label}: the card's own moments end at pass {end}, after the first weapon's pass")
        presses = presses + pressed
        end = W_START + len(at) * W_STRETCH
    states = min(w["first"] for w in windows.values()) if windows else None
    frames = end + 144
    presses = presses + [{"spec": f"pass:{end+1}", "button": "R1", "hold": 42}]
    presses += sp.random_presses(random.Random(seed), end+44, 100)
    return base_game, tip_game, ms, presses, opts, windows, plan, at, states, end, frames


def play(label, configs, faults, judging=True):
    base_game, tip_game, ms, presses, opts, windows, plan, at, states, end, frames = prepare(label)
    probed = tip_game == TIP_WEAPONS
    named = {int(m["spec"].removeprefix("pass:")): m["name"] for m in ms if m["spec"].startswith("pass:")}
    for name, w in windows.items():
        named.setdefault(w["first"], name)
        named.setdefault((w["first"] + w["last"]) // 2, name + " (the middle of its passes)")
    for slot, first in at.items():
        named[first + 150] = f"weapon {slot} held"
    dump = sorted({*named, end+12, end+36, end+100})
    pairs = [end+k for k in (12, 21, 36, 61, 81, 100)] if judging else []     # the camera turn (R1 to +42), then the random presses
    dumped = sorted({*dump, *pairs, *(k-1 for k in pairs)})
    for n, steady in configs:
        tag = f"{n}x{'-steady' if steady else ''}"
        ref = run(base_game, label, f"base-{tag}", n, steady, ms, presses, opts, frames, velocity=False, capture="w", start=end, weapons=plan,
                  states=states)
        print(ref.line())
        require(ref.ok, ref.text[-1400:])
        pass_list(ref.text, n, frames)
        if faults and (n, steady) == configs[0]:
            for fault in ("area", "RAM", "colour", "class", "vector", "spare"):
                bad = run(tip_game, label, f"fault-{fault}", n, steady, ms, presses, opts, frames, velocity=True, capture="r", start=end, fault=fault,
                          weapons=plan, states=states)
                reason = "FAIL pass 2 " + (fault if fault in ("area", "RAM", "colour") else "velocity pixel 0")
                require(not bad.ok and reason in bad.text, bad.text[-500:])
                print("planted:", reason, "(the capture given a wrong", fault + ")")
        for velocity in (False, True):
            name = f"{'on' if velocity else 'off'}-{tag}"
            for old in PC.glob("v[0-9]*.bin"):
                old.unlink()
            one = run(tip_game, label, name, n, steady, ms, presses, opts, frames, velocity=velocity, capture="r", start=end, dump=dumped,
                      auto=AUTO*n*n if judging else 0, weapons=plan, states=states)
            print(one.line())
            if not one.ok:
                print(*re.findall(r"^FAIL .*", one.text, re.M), sep="\n")
            require(one.ok, one.text[-1400:])
            require(not sp.judge_vulkan(one, [n]), sp.judge_vulkan(one, [n]))
            pass_list(one.text, n, frames)
            errors, lines = sp.judge_definition(ref, one)
            print(*lines, sep="\n")
            require(not errors, errors)
            print(f"twin    {label} {name}: {frames+1} passes, the display area, the RAM and the colour of every pass equal to BASE's")
            if probed:
                said = [re.findall(r"^weapon: .*", x.text, re.M) for x in (ref, one)]
                require(said[0] == said[1], f"{label} {name}: the weapons' lines are not BASE's")
            require(one.states == ref.states, f"{label} {name}: the state lines are not BASE's")
            if not velocity:
                print(judge_film(label, name, ref.text, one.text, frames))
                if faults and (n, steady) == configs[0]:    # planted: a run with one 24-bit pass BASE's has not
                    reject(lambda: judge_film(label, name, ref.text, one.text + "P6 depth24 2\n", frames), "are not BASE's (first 2)")
            motion = re.findall(r"^motion: .*", one.text, re.M)
            if not velocity:
                require(not SHARE.search(one.text) and not motion, "the switch is off and the picture was read")
                continue
            require(motion, "no polygon counts at the end of the run")
            print(*(f"counts  {label} {name}: {line}" for line in motion), sep="\n")
            rows = share_rows(one.text, n, frames)
            print(judge_film(label, name, ref.text, one.text, frames, rows))
            for p, (stage, px, counts, longest) in rows.items():
                s = shares[stage]
                s[0] += 1
                s[1] = [a + b for a, b in zip(s[1], counts)]
                s[2] = max(s[2], (longest, f"{label} {tag} pass {p}"))
            for p in dump:
                what = named.get(p, f"walk +{p-end}")
                if p not in rows:
                    print(f"moment  {label} {tag} {what} pass {p}: the display is blank")
                    continue
                stage, px, counts, longest = rows[p]
                print(f"moment  {label} {tag} {what} pass {p} stage {stage}: " +
                      " ".join(f"{c} {v/px:.1%}" for c, v in zip(CLASSES, counts)) + f", longest {longest:.2f} PS1 pixels")
                if faults and (n, steady) == configs[0] and p == end+12:
                    sheet_faults(label, n, p, rows[p])
                sheet(label, n, p, rows[p])
            for wname, w in windows.items():
                held = [one.states.get(p, {}) for p in range(w["first"], w["last"] + 1)]
                seen = {key: sorted({s.get(key) for s in held}, key=str)[:8] for key in ("gmode", "step", "title", "stage", "area", "msg", "lock", "wsel", "mode")}
                print(f"state   {label} {tag} {wname}: passes {w['first']}..{w['last']}: " + " ".join(f"{k}={v}" for k, v in seen.items()))
                problems, lines = sc.judge_needs(wname, w, one.states, presses, None, 0) if w["needs"] else ([], [])
                require(not problems, "; ".join(problems))
                print(*(f"{line} ({label} {tag})" for line in lines), sep="\n")
                if wname in FIRED.get(label, {}):
                    slot, handler = FIRED[label][wname]
                    print(judge_fired(one.text, wname, w["first"], w["last"], slot, handler) + f" ({label} {tag})")
                    kept = "".join(x + "\n" for x in one.text.splitlines() if not W_CALL.match(x))     # planted: no handler line; another slot
                    reject(lambda: judge_fired(kept, wname, w["first"], w["last"], slot, handler), "no handler of a special weapon was entered")
                    reject(lambda: judge_fired(one.text, wname, w["first"], w["last"], slot + 1, handler), f"expected {handler} with slot {slot + 1}")
                    reject(lambda: judge_fired("".join(x + "\n" for x in one.text.splitlines() if not W_SHOT.match(x)), wname, w["first"], w["last"],
                                               slot, handler), "no shot of a special weapon came to life")
                inside = [rows[p] for p in range(w["first"], w["last"] + 1) if p in rows]
                total = [sum(r[2][c] for r in inside) for c in range(7)]
                print(f"situation {label} {tag} {wname}: passes {w['first']}..{w['last']} ({len(inside)} with a picture, "
                      f"{w['last'] - w['first'] + 1 - len(inside)} blank): " + " ".join(f"{c} {v/max(sum(total), 1):.1%}" for c, v in zip(CLASSES, total)))
            if plan:
                weapon_lines = judge_weapons(one.text, at)
                given = weapons_given(one.text, at)
                for slot, first in at.items():
                    inside = [rows[p] for p in range(given[slot], first + W_STRETCH) if p in rows]
                    total = [sum(r[2][c] for r in inside) for c in range(7)]
                    print(next(x for x in weapon_lines if x.startswith(f"weapon  {slot} ")) + f"; classes over {len(inside)} passes: " +
                          " ".join(f"{c} {v/max(sum(total), 1):.1%}" for c, v in zip(CLASSES, total)))
                slot, first = next(iter(at.items()))
                other = next(h for h in (W_ATTACK, W_RECOIL) if h != HANDLERS[slot][1])
                mine = [m.group(0) for m in W_CALL.finditer(one.text) if given[slot] <= int(m.group(1)) < first + W_STRETCH]
                lost, swapped = one.text, one.text
                for line in mine:
                    lost = lost.replace(line + "\n", "")
                    swapped = swapped.replace(line + "\n", line.replace(HANDLERS[slot][1], other) + "\n")
                reject(lambda: judge_weapons(lost, at), "no handler was entered")
                reject(lambda: judge_weapons(swapped, at), "expected " + HANDLERS[slot][1])
                reject(lambda: judge_weapons(one.text.replace(f"pass={given[slot]} give={slot} ", f"pass={given[slot]} give=1 "), at), "not in his hand")
            auto = [int(k) for k in re.findall(r"^P6 auto (\d+) moving \d+$", one.text, re.M)]
            print(f"auto    {label} {tag}: the program dumped {len(auto)} passes with {AUTO*n*n} or more moving pixels: {auto}")
            said = 0
            for k in sorted({*pairs, *auto}):
                if k not in rows or k-1 not in rows:
                    print(f"back    {label} {tag} pass {k}: the display is blank in it or in the pass before, nothing tried")
                    continue
                judged, gaps, outside, veiled, flat = back(n, k)
                verdict = back_verdict(n, judged, gaps)
                print(f"back    {label} {tag} pass {k}: {judged} pixels moving 2 PS1 pixels or more ({outside} more name a place outside, "
                      f"{veiled} more lie under a semi-transparent primitive's box in one of the two passes, "
                      f"{flat} more name a place where both passes show something without a record); "
                      "colour difference to the pass before, a pixel (three 5-bit channels summed): " +
                      " ".join(f"x{m:g} {gaps[m]/max(judged, 1):.3f}" for m in TRIED) +
                      (": too few to judge" if verdict is None else ": the vector fits best" if not verdict else ": FAIL " + verdict))
                if verdict:
                    LATE.append(f"{label} {tag} pass {k}: {verdict}")
                    look(label, n, k, rows)
                if verdict is None:
                    continue
                said += 1
                # planted on real passes: the picture's vectors reversed, doubled, halved must each be refused, on the first
                # pass that has enough pixels moving for it (halved: twice as far)
                # planted on the first accepted pass that leaves pixels out under the veil, and on the first that leaves some out
                # at something standing without a record: what is left still refuses a wrong vector
                for count, done, what, at in ((veiled, VEILED, "beside the veil", 3), (flat, FLATTED, "beside what stands without a record", 4)):
                    if count and not verdict and not done:
                        wrong = back(n, k, -1.0)
                        refused = back_verdict(n, wrong[0], wrong[1])
                        if refused is not None:
                            require(refused, f"{label} {tag} pass {k}: {what} the vectors times -1 were accepted ({wrong[0]} pixels, {wrong[1]})")
                            done.append(f"{label} {tag} pass {k}")
                            print(f"planted: {label} {tag} pass {k}: the vectors times -1 {what} ({wrong[0]} pixels judged, {wrong[at]} left out): {refused}")
                for wrong in [m for m, seen in PLANTED.items() if not seen]:
                    j, g = back(n, k, wrong)[:2]
                    refused = back_verdict(n, j, g)
                    if refused is None:
                        continue
                    require(refused, f"{label} {tag} pass {k}: the vectors times {wrong:g} were accepted ({j} pixels, {g})")
                    PLANTED[wrong] = True
                    print(f"planted: {label} {tag} pass {k}: the vectors times {wrong:g} ({j} pixels): {refused}")
            verdict = group_verdict(COMPARED[label], said, MOVING*n*n)
            print(f"judged  {label} {tag}: {said} of {len({*pairs, *auto})} passes had enough moving pixels to try the vectors on the game's colour" +
                  (": FAIL " + verdict if verdict else "" if COMPARED[label] else ": not compared (the group does not claim the comparison)"))
            if verdict:
                LATE.append(f"{label} {tag}: {verdict}")
            if not COMPARED[label] and label not in UNCOMPARED:
                UNCOMPARED.append(label)
        (PC / "twin.bin.gz").unlink()


def judge_time(n, got):
    """The off-cost checks on {BASE, off, on: [(ms, bytes allocated, the picture's image exists, velocity draws, the line)]}."""
    for name, rows in got.items():
        require(all(r[2] == (name == "on") and (r[3] > 0) == (name == "on") for r in rows), f"{name}: the picture's state is not the switch's")
    require(got["off"][0][1] == got["BASE"][0][1], f"{n}x: with the switch off the renderer allocates {got['off'][0][1]} bytes, BASE {got['BASE'][0][1]}")


def sound_of(path):
    """(bytes, sha256) of a run's sound file; None without the file."""
    return (path.stat().st_size, hashlib.sha256(path.read_bytes()).hexdigest()) if path.is_file() else None


def window_sound(plain, on):
    """The window runs' sound, with the picture against without it: the line, or the refusal (a file missing, a file too short to
    hold the run's sound, another sound)."""
    require(plain is not None and on is not None, f"window: no sound file to compare (without the picture {plain}, with it {on})")
    require(plain[0] >= 100000, f"window: the sound file of the run without the picture has only {plain[0]} bytes")
    require(on == plain, f"window: with the picture the sound is not the run's without it ({on[0]} bytes against {plain[0]})")
    return f"sound   window on: {on[0]} bytes, sample for sample the sound of the run without the picture"


def window_fault(swg, work, fault, args):
    """Planted: the run with the picture is given a wrong RAM or colour at pass 2; the capture must stop it there."""
    os.environ["P6_FAULT"] = fault
    try:
        swg.game(work, "fault-" + fault, args, swg.events())
    except AssertionError as e:
        require(f"FAIL pass 2 {fault}" in str(e), f"window: the run given a wrong {fault} failed otherwise: {str(e)[-600:]}")
        print(f"planted: window: FAIL pass 2 {fault} (the run with the picture given a wrong {fault})")
    else:
        raise ValueError(f"window: accepted fault: a wrong {fault} at pass 2")
    finally:
        os.environ.pop("P6_FAULT")


def window():
    """tests/steady_window_game.py's run in a window: the focus lost while Up is held, the focus back, the pause; without the picture
    and with it. The same pads, states, places and RAM hash file; the display area, the RAM and the colour of every pass (the run
    without the picture writes the capture's file, the run with it compares); the same sound file; the classes counted while the
    focus is gone and in the pause."""
    import steady_window_game as swg
    for name in ("MML_VK_VELOCITY", "P6_FAULT", "P6_DUMP", "P6_AUTO", "P6_WEAPONS"):
        os.environ.pop(name, None)
    wavs = {}

    def sound(name):
        wavs[name] = rf.checked_destination(OUT / "window" / name / "sound.wav", "the sound file")
        wavs[name].parent.mkdir(parents=True, exist_ok=True)
        wavs[name].unlink(missing_ok=True)
        return ["--audio-wav", str(wavs[name])]

    # the capture closes its file at the pass P6_START + 145: the run's last (END + 1)
    os.environ.update(P6_MODE="w", P6_START=str(swg.END - 144))
    with tempfile.TemporaryDirectory(dir="build") as folder:
        work = Path(folder).resolve()
        plain = swg.game(work, "plain", sound("plain"), swg.events())
        os.environ.update(MML_VK_VELOCITY="1", P6_MODE="r")
        on = swg.game(work, "on", sound("on"), swg.events())
        for fault in ("RAM", "colour"):
            window_fault(swg, work, fault, sound("fault-" + fault))
        os.environ["P6_MODE"] = "c"
        kept = swg.game(work, "kept", sound("kept"), swg.events(lose_focus=False))
    os.environ.pop("MML_VK_VELOCITY")
    os.environ.pop("P6_MODE")
    for name, got in (("plain", plain), ("on", on)):     # every pass of the run was written, and compared
        pass_list(got[2], swg.SCALE, swg.END)
    print(f"twin    window on: {swg.END + 1} passes, the display area, the RAM and the colour of every pass equal to the run's without the picture")
    heard = {name: sound_of(path) for name, path in wavs.items()}
    print(window_sound(heard["plain"], heard["on"]))
    try:        # the run that keeps the focus walks on: if its sound is another, the comparison is shown to refuse a real run's
        window_sound(heard["plain"], heard["kept"])
    except ValueError as e:
        print("planted: window: a run that keeps the focus:", e)
    else:
        print("window: the run that keeps the focus has the sound of the run that loses it: no real run refused by the sound's comparison here")
    for name, got in (("plain", plain), ("on", on)):
        faults = swg.faults_of(got[1])
        require(not faults, f"window {name}: " + "; ".join(faults))
    require(not SHARE.search(plain[2]) and "motion:" not in plain[2], "window plain: the switch is off and the picture was read")
    rows = share_rows(on[2], swg.SCALE, max(int(p) for p in re.findall(r"^P6 (\d+) \d+$", on[2], re.M)) - 1)
    require(re.search(r"^motion: ", on[2], re.M), "window on: no polygon counts at the end of the run")

    def differing(other):
        return [what for what, i in (("pads", 0), ("states and places", 1), ("RAM hash file", 3)) if other[i] != plain[i]]

    require(not differing(on), f"window: with the picture the {', '.join(differing(on))} are not the run's without it")
    print(f"window  on against plain: {len(on[0])} pad changes, the states and places of {len(on[1])} passes and the RAM hash file ({len(on[3])} bytes) "
          f"equal; {swg.places(on[1], swg.WALK + 6, swg.LOST)} places with the focus, {swg.places(on[1], swg.LOST + swg.STILL, swg.BACK)} without it")
    require(differing(kept), "window: a run that keeps the focus has the states of the run that loses it")
    print(f"planted: window: a run that keeps the focus: its {', '.join(differing(kept))} are not plain's")
    for what, first, last in (("the focus lost", swg.LOST + swg.STILL, swg.BACK), ("paused", swg.PAUSE + 20, swg.RESUME - 1)):
        inside = [rows[p] for p in range(first, last + 1) if p in rows]
        require(inside, f"window: no picture in the passes {first}..{last}")
        total = [sum(r[2][c] for r in inside) for c in range(7)]
        print(f"situation window {swg.SCALE}x {what}: passes {first}..{last} ({len(inside)} with a picture): " +
              " ".join(f"{c} {v/max(sum(total), 1):.1%}" for c, v in zip(CLASSES, total)))


def time_rows(label, scales):
    ms, presses, opts = setup(label)
    os.environ.pop("P6_MODE", None)
    end, _, _ = sp.probe(A, TIP, OUT, label, ms, presses, opts)
    frames = end + 144
    presses = presses + [{"spec": f"pass:{end+1}", "button": "R1", "hold": 42}]
    for n in scales:
        got = {}

        def one_time(program, mode, velocity, fault=None):
            timed = run(program, label, mode, n, False, ms, presses, opts, frames, velocity=velocity, capture="t", start=end, fault=fault)
            require(timed.ok and not sp.judge_vulkan(timed, [n]), timed.text[-1000:])
            line, = re.finditer(r"^P6 time ([0-9.]+) ms/pass allocated (\d+) bytes velocity (\d) draws (\d+)$", timed.text, re.M)
            return float(line[1]), int(line[2]), int(line[3]), int(line[4]), line[0]

        for name, program, velocity in (("BASE", BASE, False), ("off", TIP, False), ("on", TIP, True)) * 2:
            got.setdefault(name, []).append(one_time(program, f"time-{name}-{n}", velocity))
        for name, rows in got.items():
            print(f"time    {label} {n}x {name}: {min(r[0] for r in rows):.3f} ms a pass (the faster of {', '.join(f'{r[0]:.3f}' for r in rows)}), "
                  f"{rows[0][1]} bytes of device memory, {rows[0][3]} velocity draws")
        judge_time(n, got)
        if n == scales[0]:      # planted, each in a run of its own: what the two off-cost checks must refuse of a run called `off`
            for what, velocity, fault, why in (("a buffer the switch did not ask for", False, "alloc", "with the switch off the renderer allocates"),
                                               ("a velocity draw counted", False, "draws", "off: the picture's state is not the switch's"),
                                               ("the switch on", True, None, "off: the picture's state is not the switch's")):
                bad = one_time(TIP, f"time-planted-{fault or 'switch'}-{n}", velocity, fault)
                print(f"planted: time {label} {n}x: a run called off with {what}: `{bad[4]}`")
                reject(lambda: judge_time(n, {**got, "off": [bad]}), why)
        print(f"time    {label} {n}x: off allocates what BASE allocates, to the byte; on adds {got['on'][0][1] - got['off'][0][1]} bytes and "
              f"{min(r[0] for r in got['on']) - min(r[0] for r in got['off']):.3f} ms a pass")


def main():
    args = sys.argv[1:]
    if args[:1] == ["--link"]:
        from test_pc_overlay import build_game
        require(len(args) == 2, "expected: --link OUT")
        with tempfile.TemporaryDirectory(dir=PC) as folder:
            shutil.copy(build_game(Path(folder), Path("tests/velocity_weapons_probe.c").read_text(), WRAPS), args[1])
        print("velocity-play: linked", args[1])
        return
    require(args and set(args) <= {*GROUPS, "matrix", "time", "card", "window", "unjudged"},
            "expected: " + " ".join(GROUPS) + " [window] [matrix] [time] [card] [unjudged]")
    OUT.mkdir(exist_ok=True)
    require(set(COMPARED) == set(GROUPS), "COMPARED does not name every group")
    require("unjudged" not in args or any(COMPARED[g] for g in args if g in GROUPS), "unjudged: no group that claims the comparison")
    refused = group_verdict(True, 0, 0)     # planted: the group the verdict must refuse, and the two it must not
    require(refused and not group_verdict(True, 1, 0) and not group_verdict(False, 0, 0), "group_verdict accepts a compared group with 0 judged passes")
    print(f"planted: a group that claims the comparison with 0 judged passes: {refused}")
    first = True
    for label in GROUPS:
        if label not in args:
            continue
        configs = [(2, False)]
        if "card" in args:
            configs = [(2, False), (4, False)]
        elif "matrix" in args and label == "boss":
            configs = [(2, False), (1, False), (2, True), (4, False), (4, True)]
        play(label, configs, first and "card" not in args, "unjudged" not in args)
        first = False
    if "window" in args:
        window()
    for stage, (passes, counts, (longest, where)) in sorted(shares.items()):
        total, drawn = sum(counts), sum(counts[1:])
        print(f"share   stage {stage}: {passes} passes; pixels with a vector {counts[1]/total:.1%} of the picture, {counts[1]/max(drawn, 1):.1%} of what "
              f"polygons drew; " + " ".join(f"{c} {v/total:.1%}" for c, v in zip(CLASSES, counts)) + f"; longest vector {longest:.1f} PS1 pixels ({where or 'none'})")
    if "time" in args:
        time_rows("boss", (2, 4))
    if shares and "unjudged" not in args:
        LATE.extend(f"the planted vectors times {m:g} were never judged: no pass had enough moving pixels" for m, seen in PLANTED.items() if not seen)
    if LATE:
        print(*("FAIL back: " + line for line in LATE), sep="\n")
        raise SystemExit("velocity-play: FAIL " + " ".join(args))
    print("velocity-play: PASS " + " ".join(args) + ("; not compared with the game's colour: " + " ".join(UNCOMPARED) if UNCOMPARED else ""))


if __name__ == "__main__":
    main()

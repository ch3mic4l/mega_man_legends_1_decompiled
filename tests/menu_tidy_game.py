"""The menus without our play time, and the Crosshair row, in the running game (m7-menutidy20a; docs/design-2.0/save-timer.md, docs/playing.md).

Run in an MJS game-data job after `make` and `make pc`, outside pytest: .venv/bin/python tests/menu_tidy_game.py FOLDER [PART...]
  menus    a new player's game: START, the save list, a save, GAME OVER, the title's load list, Continue, START again; once with the play
           timer as a player has it (on) and once off. No list of things drawn over the picture, in any pass, holds a line of the play time.
  ending   the release check's route through the last fight, the ending and the epilogue to the title (about 80,000 passes, after the chain of
           replays that makes its card): the clear-time screen has the line "Real time HH:MM:SS" with the option on, and not with it off;
           before that screen neither run has one.
  twin     the crosshair on and off over the same random input (fixed seeds; the mouse, then a gamepad): the game's memory and its picture
           are the same on every pass, the off twin never has an aiming mark, the on twin has; the sample on the Controls page the same way.
  pages    the Controls page at its top, on the new row, with it off, on a greyed row and at its end: everything drawn lies in its window.
           Then the Graphics page, the cursor once round it: the rows of the agreed table, Upscaler and Upscaler quality among them.
  oldfile  a settings file from before the row left the page, with game.play_timer on and off: no word about it, and its line stays when the
           Options screen saves another row.
  places   the crosshair on and off as `twin` judges it, where the start test (tests/player_start_game.py) has a new player's script and card:
           a boss fight (random turns, shots, lock-on, quick turns and the special weapon's button, then START and its Save), a shop, every
           page of START and a lost focus in play (in town, where no sight is drawn with the option on either), the title's demo
           with a lost focus, and GAME OVER with the title's load list and Continue.
           places:SEED: another fight.
  armed    the same twin in that boss fight with each special weapon in his hand in turn (slots 2 to 13, the boss card with the weapon forged
           into it as tools/pc/story_card.py equips one) and with none (slot 0: Triangle kicks). A run counts only if a shot record of that
           weapon's own type came to life in both twins; the twin with the crosshair has a mark in the picture while the weapon's action runs.
           armed:SLOT...: only these slots. MENU_TIDY_FIGHT in the environment: another seed for the fight.
  rest     the same twin on the stage's map (SELECT in a ruin: the game's main state 7) and the island's (in town: 8; START has no map page,
           src/main/game_states.c Game_play_state), on Quit game's question (START, two entries up; it holds the game), through the opening
           scene after New Game without a skip, and for a player of control scheme 1.0 whose settings file says controls.crosshair=off (the
           row reads On there: in force 1, stored 0; no aiming mark in play in either twin, the default mark in the sample of both).
           No pass of any run of `armed` and `rest` may show a 24-bit picture: the PC game has no movie, and one that appears is refused.
           rest:NAME...: only these (map island quit opening old).
A part may be given numbers (twin:MOUSE_SEED:PAD_SEED...): other seeds than the kept ones. MENU_TIDY_MORE in the environment: more words for both
twins' command lines (`--option graphics.frame_rate=60`: the pictures in between two passes draw the mark through the same function).
The pictures of every part are written to FOLDER/look (they stay on the machine: pictures of the game are never committed).
Each part prints what it found and one line `menu_tidy: PART ok`; anything else ends the command with exit 1 and the findings.
The judges are plain functions over a run's lines; tests/test_menu_tidy.py feeds each of them a fault it has to name.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os
import random
import re
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))

CLOCK = re.compile(r"(?:^|[|\[])([^|\[]*\btime \d\d:\d\d:\d\d[^|\]]*)")       # any line of the layer that tells a time; a mark's overlay is [text|text|]
REAL = re.compile(r"(?:^|[|\[])(Real time \d\d:\d\d:\d\d(?: \(imported\))?)\|")
REASON = "Crosshair is off"
SAME = ("pass", "vblank", "main", "stage", "scene", "x", "y", "z", "yaw", "pitch", "act", "fire", "pad", "seen", "moves", "text", "page", "row", "sub")
MARK_ROWS = ("Crosshair color", "Crosshair size", "Crosshair opacity")
SCHEME_REASON = "Needs control scheme 2.0"
# what a mark's `crosshair` (in force/stored) has to be in the twin with the row on and in the one with it off. Under scheme 1.0 the row is
# greyed and reads On whatever is stored (option_table.c: .fallback = 1, .needs = NEEDS_SCHEME).
ROW = {"2.0": ("1/1", "0/0"), "1.0": ("1/1", "1/0")}


# --- the judges: no program is needed -------------------------------------------------------------------------------------------------------

def counted(run):
    """(lists handed to the window, with a clock, with an aiming mark, too long to judge) up to the run's last mark; None without a mark."""
    last = max(run.marks.values(), key=lambda m: int(m.get("sets", -1)), default=None)
    return None if last is None or "sets" not in last else tuple(int(last[k]) for k in ("sets", "clocks", "sights", "full"))


def clock_faults(run, wanted, passes=600):
    """What is wrong with a run that must show no play time of ours: `wanted` are the marks it has to have reached (START, the lists, ...)."""
    out = [f"no mark {name}" for name in wanted if name not in run.marks]
    got = counted(run)
    if got is None:
        return [*out, "no mark with the lists' counts: nothing was looked at"]
    sets, clocks, _, full = got
    if sets < passes:
        out.append(f"only {sets} lists were handed to the window, fewer than {passes}: the run was too short to say anything")
    if clocks:
        out.append(f"{clocks} of {sets} lists hold a play time")
    if full:
        out.append(f"{full} lists were too long to judge")
    out += [f"mark {name}: {CLOCK.search(m.get('overlay', ''))[1]!r} is drawn" for name, m in run.marks.items() if CLOCK.search(m.get("overlay", ""))]
    return out


def ending_faults(on, off, stage):
    """The two runs of the ending. `on` has the line "Real time ..." at some mark, only in the epilogue's stage, no other line with a time, and
    no list with a time before the first such mark; `off` reaches the same marks in the same stage and never has a line with a time."""
    out = []
    lines = {name: REAL.search(m.get("overlay", "")) for name, m in on.marks.items()}
    shown = [name for name, hit in lines.items() if hit]
    if not shown:
        out.append("option on: no mark has the line Real time HH:MM:SS")
    out += [f"option on: mark {name} has the line in stage {on.marks[name]['stage']}, not {stage}" for name in shown if on.marks[name]["stage"] != str(stage)]
    others = [f"{name}: {CLOCK.search(m.get('overlay', ''))[1]!r}" for name, m in on.marks.items() if CLOCK.search(m.get("overlay", "")) and not lines[name]]
    out += [f"option on: another line with a time, {o}" for o in others]
    first = min((int(on.marks[n]["pass"]) for n in shown), default=None)
    early = [n for n, m in on.marks.items() if first is not None and int(m["pass"]) < first and int(m.get("clocks", 0))]
    out += [f"option on: mark {n} before the clear-time screen already counts a list with a time" for n in early]
    if set(on.marks) != set(off.marks):
        out.append(f"the two runs have other marks: {sorted(set(on.marks) ^ set(off.marks))}")
    out += [f"option off: mark {name} is in stage {off.marks[name]['stage']}, the other run in {on.marks[name]['stage']}"
            for name in shown if name in off.marks and off.marks[name]["stage"] != on.marks[name]["stage"]]
    got, with_it = counted(off), counted(on)
    if got is None or got[1] or got[3]:
        out.append(f"option off: lists, with a time, with a mark, too long: {got}")
    if with_it is None or with_it[3]:
        out.append(f"option on: lists, with a time, with a mark, too long: {with_it}")
    if got is not None and with_it is not None and got[0] != with_it[0]:
        out.append(f"lists handed to the window: {with_it[0]} with the option and {got[0]} without")
    out += [f"option off: mark {name}: {CLOCK.search(m.get('overlay', ''))[1]!r} is drawn" for name, m in off.marks.items() if CLOCK.search(m.get("overlay", ""))]
    return out


TWIN = re.compile(r"twin (\d+) ([0-9a-f]{16}) ([0-9a-f]{16}) ([0-9a-f]{8}) ([0-9a-f]{16}) ([0-9a-f]{16})")


def twins(text):
    """The `twin` lines of a run: (pass, memory, picture, button pictures, memory without the pad's record, memory without key names). The game
    prints one for every pass, the first for pass 1 (tests/pc_options_live.c): a line that begins with `twin` and is not whole, and a line whose
    pass is not the one after the last line's (one missing, one twice, two in another order), is a ValueError: such a run was not looked at."""
    out = []
    for line in text.splitlines():
        if not line.startswith("twin"):
            continue
        m = TWIN.fullmatch(line)
        if m is None:
            raise ValueError(f"a twin line that cannot be read, after pass {len(out)}: {line[:60]!r}")
        if int(m[1]) != len(out) + 1:
            raise ValueError(f"the twin line after pass {len(out)} is of pass {int(m[1])}: a line is missing, there twice or out of its order")
        out.append(m.groups())
    return out


def passes(run):
    """How many passes a run's twin lines cover, for a line of the output; `unreadable` where twins() refuses them."""
    try:
        return len(twins(run.text))
    except ValueError:
        return "unreadable"


def twin_faults(on, off, previews=(), passes=1500, aims=100, scheme="2.0"):
    """The crosshair on against off over one script. The same game on every pass; a mark in the on twin and never in the off twin; at the marks
    `previews`, on a row of the mark on the Controls page, the sample has its mark in the one and the reason in the other. `aims`: the least
    lists with a mark in the on twin (0 for a place where nobody aims: a shop, the demo; the off twin's count is judged all the same).
    `scheme` "1.0": a player of control scheme 1.0, where the row is greyed and reads On whatever is stored. Then both twins are scheme 1.0's
    own: no mark at any mark outside the Controls page, as many lists with a mark in the one as in the other (the sample's), and at `previews`
    the sample has the default mark and the scheme's reason in both."""
    try:
        a, b = twins(on.text), twins(off.text)
    except ValueError as e:
        return [f"{e}: nothing was compared"]
    out = []
    # The marks are lines of their own, each with its pass: the twin lines of either run have to reach the last of them. Without this bound
    # two runs that both lost the same end would be compared up to where they stop, and pass.
    for mode, run, data in (("with the crosshair", on, a), ("without", off, b)):
        try:
            last = max((int(m["pass"]) for m in run.marks.values()), default=None)
        except (KeyError, ValueError):
            out.append(f"a mark of the run {mode} has no pass: where its twin lines have to end is not known")
            continue
        if last is not None and len(data) < last:
            out.append(f"the twin lines {mode} end at pass {len(data)}, before the last mark's pass {last}: the end of the run was not compared")
    if len(a) < passes or len(a) != len(b):
        out.append(f"{len(a)} passes with the crosshair and {len(b)} without, want the same number and at least {passes}")
    first = next((x for x, y in zip(a, b) if x != y), None)
    if first:
        out.append(f"first differing pass {first[0]}: {first[1:]} with the crosshair, {b[a.index(first)][1:]} without")
    if list(on.marks) != list(off.marks):
        out.append(f"other marks: {sorted(set(on.marks) ^ set(off.marks))}")
    for name in on.marks:
        if name in off.marks:
            other = [(k, on.marks[name].get(k), off.marks[name].get(k)) for k in SAME if on.marks[name].get(k) != off.marks[name].get(k)]
            if other:
                out.append(f"mark {name}: {other[0][0]} is {other[0][1]} with the crosshair and {other[0][2]} without")
                break
    got_on, got_off = counted(on), counted(off)
    if got_on is None or got_off is None:
        return [*out, "a twin without a mark: nothing was counted"]
    if got_on[0] != got_off[0] or got_on[3] or got_off[3]:
        out.append(f"lists handed to the window: {got_on[0]} and {got_off[0]}, too long to judge {got_on[3]} and {got_off[3]}")
    if scheme not in ROW:
        return [*out, f"no control scheme {scheme!r}: {sorted(ROW)}"]
    old = scheme == "1.0"
    if got_on[2] < aims:
        out.append(f"the twin with the crosshair shows a mark in {got_on[2]} lists only: the script does not aim")
    if old and got_on[2] != got_off[2]:
        out.append(f"scheme 1.0: a mark in {got_on[2]} lists with the row on and in {got_off[2]} with it stored off: the stored value does something")
    if not old and got_off[2]:
        out.append(f"crosshair off: an aiming mark in {got_off[2]} of {got_off[0]} lists")
    stored = {m.get("crosshair") for m in off.marks.values()} | {"on:" + str(m.get("crosshair")) for m in on.marks.values()}
    if stored != {ROW[scheme][1], "on:" + ROW[scheme][0]}:
        out.append(f"the Crosshair row as in force/stored at the marks: {sorted(stored)}, want {ROW[scheme][0]} in the one twin and {ROW[scheme][1]} in the other")
    if old:
        out += [f"scheme 1.0, mark {name}, crosshair {mode}: {m.get('sight')} aiming marks outside the Controls page"
                for mode, run in (("on", on), ("off", off)) for name, m in run.marks.items() if name not in previews and m.get("sight") != "0"][:4]
    for name in previews:
        m, n = on.marks.get(name), off.marks.get(name)
        if m is None or n is None:
            out.append(f"no mark {name}")
            continue
        label = next((row for row in MARK_ROWS if row in m.get("drawn", "")), None)
        if label is None or m["page"] != "1":
            out.append(f"mark {name}: not on the Controls page with the mark's rows drawn")
        if old:
            out += [f"mark {name}, scheme 1.0, crosshair {mode}: the sample has {k['sight']} marks, the scheme's reason {'is' if SCHEME_REASON in k['drawn'] else 'is not'} drawn, "
                    f"the row's own {'is' if REASON in k['drawn'] else 'is not'}"
                    for mode, k in (("on", m), ("off", n)) if k["sight"] != "1" or SCHEME_REASON not in k["drawn"] or REASON in k["drawn"]]
            continue
        if m["sight"] != "1" or REASON in m["drawn"]:
            out.append(f"mark {name}, crosshair on: the sample has {m['sight']} marks, the reason {'is' if REASON in m['drawn'] else 'is not'} drawn")
        if n["sight"] != "0" or REASON not in n["drawn"]:
            out.append(f"mark {name}, crosshair off: the sample has {n['sight']} marks, the reason {'is' if REASON in n['drawn'] else 'is not'} drawn")
    return out


# The lines of tests/pc_menu_tidy_live.c, each field a number (fire: two hex digits). A line that begins with `tidy` and is none of these is refused.
TIDY = {"hand": ("pass", "slot", "chosen", "allowed", "armed", "energy"), "shot": ("pass", "type", "slot"), "action": ("pass", "slot", "fire", "sight"),
        "movie": ("pass",)}


def tidy(text):
    """{kind: [fields as numbers]} of a run's `tidy` lines; a ValueError for one that cannot be read, and for a run without the first `hand`
    line (the program prints it in its first pass: without it nothing looked at his hand)."""
    out = {kind: [] for kind in TIDY}
    for line in text.splitlines():
        if not line.startswith("tidy"):
            continue
        words = line.split(" ")
        fields = TIDY.get(words[1]) if len(words) > 1 and words[0] == "tidy" else None
        got = [w.partition("=") for w in words[2:]]
        if fields is None or tuple(k for k, _, _ in got) != fields or not all(re.fullmatch(r"[0-9a-f]{2}" if k == "fire" else r"-?\d+", v) for k, _, v in got):
            raise ValueError(f"a tidy line that cannot be read: {line[:80]!r}")
        out[words[1]].append({k: int(v, 16 if k == "fire" else 10) for k, _, v in got})
    if not out["hand"]:
        raise ValueError("no tidy hand line: nothing looked at what he has in his hand")
    return out


def movie_faults(runs):
    """No pass of these runs (name: run) may show a 24-bit picture: the PC game has no movie (LOGO, the only caller of the decoder, is not
    built: docs/pc-port/what-is-in-build-pc.md), so no twin was made inside one. Should one appear, this refuses until there is."""
    out = []
    for name, run in runs.items():
        try:
            shown = tidy(run.text)["movie"]
        except ValueError as e:
            out.append(f"{name}: {e}")
            continue
        if shown:
            out.append(f"{name}: a 24-bit picture (a movie) in {len(shown)} passes, first {shown[0]['pass']}: the crosshair's twin inside a movie is owed now")
    return out


def armed_faults(on, off, slot, least=1):
    """The twins of a fight with special weapon `slot` in his hand (0: none, Triangle kicks). In both: the weapon in use is `slot` when a shot of
    its own type (128 + slot) comes to life, at least `least` such shots, and the same shots and the same passes of its action in the one as in
    the other. The twin with the crosshair has a mark in the picture in a pass in which the weapon's action runs; the other in none."""
    try:
        a, b = tidy(on.text), tidy(off.text)
    except ValueError as e:
        return [f"{e}: no shot was counted"]
    out = []
    own = [[s for s in side["shot"] if s["type"] == 128 + slot and s["slot"] == slot] for side in (a, b)]
    if len(own[0]) < least or len(own[1]) < least:
        other = sorted({(s["type"], s["slot"]) for s in a["shot"] + b["shot"]})
        out.append(f"slot {slot}: {len(own[0])} shots of its own type {128 + slot} with the crosshair and {len(own[1])} without, want {least} in each "
                   f"(shot types and slots seen: {other}; his hand: {a['hand'][-1]})")
    if a["shot"] != b["shot"]:
        out.append(f"slot {slot}: other shots with the crosshair than without: {len(a['shot'])} and {len(b['shot'])}")
    acts = [[(x["pass"], x["slot"], x["fire"]) for x in side["action"]] for side in (a, b)]
    if acts[0] != acts[1]:
        out.append(f"slot {slot}: the special weapon's action ran in other passes with the crosshair than without: {len(acts[0])} and {len(acts[1])}")
    if not any(x["slot"] == slot for x in a["action"]):
        out.append(f"slot {slot}: its action ran in no pass")
    elif not any(x["slot"] == slot and x["sight"] for x in a["action"]):
        out.append(f"slot {slot}: with the crosshair, no pass of the weapon's action had an aiming mark in the picture")
    marked = [x["pass"] for x in b["action"] if x["sight"]]
    if marked:
        out.append(f"slot {slot}: crosshair off: an aiming mark while the weapon's action ran, in {len(marked)} passes, first {marked[0]}")
    return out


def fight_mark_faults(on, off, names=("f1", "f3")):
    """The marks of an armed fight. Each of `names` comes after a look that brings the sight back: the twin with the crosshair has one mark in
    the picture there, unless the special weapon's action runs in that very pass (fire & 0x40). Then the mark is where that weapon reaches, and
    a weapon that reaches nothing there has none (the Blade Arm in mid swing: crosshair.c, endpoint): armed_faults judges those passes. A fight
    in which every one of `names` lies in the action judged nothing here and is refused. The twin without the crosshair has no mark at any mark."""
    out, judged = [], 0
    for n in names:
        m = on.marks.get(n)
        if m is None:
            out.append(f"no mark {n}")
            continue
        fire = m.get("fire")
        if fire is None or not re.fullmatch(r"[0-9a-f]{2}", fire):
            out.append(f"mark {n}: fire is {fire!r}: it cannot be said whether the weapon's action ran")
        elif int(fire, 16) & 0x40:
            continue
        else:
            judged += 1
            if m.get("sight") != "1":
                out.append(f"mark {n}, crosshair on: the picture has {m.get('sight')} aiming marks")
    if not judged and not out:
        out.append(f"the weapon's action ran at every one of the marks {list(names)}: no mark of the plain sight was looked at")
    out += [f"mark {n}, crosshair off: the picture has {m.get('sight')} aiming marks" for n, m in off.marks.items() if m.get("sight") != "0"]
    return out


def reached(run, wants):
    """Is the run where the script meant it to be: `wants` is {mark: {field: the value it must have, or a test of it}}."""
    out = []
    for name, fields in wants.items():
        m = run.marks.get(name)
        if m is None:
            out.append(f"no mark {name}")
            continue
        for field, want in fields.items():
            got = m.get(field)
            if got is None or not (want(got) if callable(want) else got == want):
                out.append(f"mark {name}: {field} is {got if got is None else got[:60]!r}" + ("" if callable(want) else f", not {want!r}"))
    return out


WINDOWS = ((32, 12), (62, 108), (188, 24))      # the heading, the list and the help window: top and height in the game's pixels (tests/test_options_menu.py)


def boxes(mark):
    """What the Options layer draws at a mark: (x, y, width, height, text), a picture's text `#`."""
    drawn = [item.split(";", 3) for item in mark["drawn"].strip("[]").split("|") if item]
    high = [h for h in mark["high"].strip("[]").split("|") if h]
    if len(drawn) != len(high) or not drawn:
        raise ValueError(f"{len(drawn)} things drawn, {len(high)} heights")
    return [(float(x), float(y), float(w), float(h), text) for (x, y, w, text), h in zip(drawn, high)]


def page_faults(mark, has, has_not=()):
    """The Controls page at a mark: the texts `has` are drawn and `has_not` are not, and every text and picture lies inside one of the three
    windows. (The position bar of a page with more rows than lines is a box, which a mark does not list: tests/test_options_menu.py has it.)"""
    try:
        items = boxes(mark)
    except (KeyError, ValueError) as e:
        return [f"the page's drawing cannot be read: {e}"]
    texts = [i[4] for i in items]
    out = [f"{label!r} is not drawn" for label in has if label not in texts] + [f"{label!r} is drawn" for label in has_not if label in texts]
    for x, y, w, h, text in items:
        if x < 27.9 or x + w > 292.1:
            out.append(f"{text!r} reaches from x {x:g} to {x + w:g}, outside 28..292")
        if not any(top - .1 <= y and y + h <= top + height + .1 for top, height in WINDOWS):
            out.append(f"{text!r} at y {y:g}, {h:g} high, lies in none of the three windows")
    return out


def graphics_faults(marks, rows, fewer):
    """The Graphics page, the cursor once round it and one row on: mark g0 at its top, then g1, g2, ... after one Down each, one more than the
    page has rows. `rows`: [(id, label)] of the page from top to bottom as the agreed table has them (tests/test_option_table.py ROWS);
    `fewer`: the same in a program built without the High resolution renderer, whose rows a player's page leaves out. The cursor's rows have to
    be the one or the other, each row once and then the top again; the page is the Graphics page at every mark; the row under the cursor is
    drawn; Upscaler and Upscaler quality are rows of both and are drawn at the top; every text lies in its window."""
    labels = [label for _, label in rows]
    lost = [label for label in ("Upscaler", "Upscaler quality") if label not in labels or label not in [l for _, l in fewer]]
    if lost or labels.index("Upscaler quality") != labels.index("Upscaler") + 1:
        return [f"the table's Graphics rows have no {lost}, or the quality not directly under the upscaler: {labels}"]
    names = [f"g{n}" for n in range(len(rows) + 2)]
    out = [f"no mark {n}" for n in names if n not in marks]
    if out:
        return out
    out += [f"mark {n}: page {marks[n].get('page')}, not 2 (Graphics)" for n in names if marks[n].get("page") != "2"]
    seen = [marks[n].get("row") for n in names]
    fits = [want for want in (rows, fewer) if seen == [str(want[k % len(want)][0]) for k in range(len(names))]]
    if not fits:
        return [*out, f"the cursor's rows {seen}: neither the page's {[i for i, _ in rows]} nor, without the renderer, {[i for i, _ in fewer]}, each once and on from the top"]
    out += [f"g0: {f}" for f in page_faults(marks["g0"], ["Graphics", "Upscaler", "Upscaler quality"])]
    for k, n in enumerate(names[1:], 1):
        out += [f"{n}: {f}" for f in page_faults(marks[n], ["Graphics", fits[0][k % len(fits[0])][1]])]
    return out


def graphics_rows():
    """([(id, label)] of the Graphics page top to bottom, the same without the renderer's rows): from the tests' agreed table, not from the program."""
    import test_option_table as table
    import test_options_menu as menu
    ids = list(table.ROWS)
    rows = [(ids.index(key), table.ROWS[key][4]) for key in menu.KEYS[2]]
    return rows, [(ids.index(key), table.ROWS[key][4]) for key in menu.KEYS[2] if key not in menu.NO_RENDERER]


# --- the runs -------------------------------------------------------------------------------------------------------------------------------

def setup():
    import player_start_game as psg
    import test_options_live as live
    return psg, live


def build(folder):
    """The player's program with tests/pc_menu_tidy_live.c after tests/pc_options_live.c: the same player, and a line for what is in his hand."""
    _, live = setup()
    source = "".join((ROOT / "tests" / name).read_text() for name in ("pc_options_live.c", "pc_menu_tidy_live.c"))
    return live.build_game(folder, source, [*live.WRAPS, "pc_frame_rate_pass"])


class Pairs:
    """The twins that were compared, for the last line: tools/pc/compare_guard.py refuses a pair with a side that is not a whole run of its own."""

    def __init__(self):
        import compare_guard
        self.lib, self.guard, self.wanted = compare_guard, compare_guard.Guard("menu_tidy", "passes"), []

    def want(self, labels):
        self.wanted += labels

    def add(self, label, script, runs, sides, program, scheme="2.0"):
        """One pair into the guard; what it refuses is a finding. `sides`: {mode: (Started, the file the run's lines went to, its own words)}."""
        marks = set(re.findall(r"(?<= )=(\w+)", " " + script))

        def side(mode):
            began, out, how = sides[mode]
            try:
                data = twins(runs[mode].text)
            except ValueError:
                data = None
            return self.lib.Side(mode, data, program=program, how=(mode, *how), log=runs[mode].text + runs[mode].errors, output=out, began=began,
                                 end=(len(marks & set(runs[mode].marks)), len(marks)))
        try:
            self.guard.pair(label, side("on"), side("off"), same_program="one program, the Crosshair row apart", same_output="the same game is the right answer",
                            acted=f"crosshair={ROW[scheme][1]} ")
        except self.lib.Refused as e:
            return [f"the comparison is refused: {e}"]
        return []

    def done(self):
        """The last line's part on the pairs, or what is missing of them."""
        if not self.wanted:
            return "menu_tidy: no part with twins was asked for", []
        try:
            return self.guard.done(self.wanted), []
        except self.lib.Refused as e:
            return None, [f"the twins: {e}"]


PAIRS = None        # main() makes it: one for all the parts of a command


def two(folder, program, label, script, card=None, scheme="2.0"):
    """Both twins of one script, the one after the other: (runs, what the runs alone did wrong, the sides for Pairs.add). Scheme 2.0: a new
    player, the row by --option. Scheme 1.0: 1.0's settings file, which says controls.crosshair=off in the off twin and nothing of it in the other."""
    psg, live = setup()
    import compare_guard
    import original
    runs, found, sides = {}, [], {}
    for mode in ("on", "off"):
        home, shots, out = folder / f"{label}-{mode}", folder / f"shots-{label}-{mode}", folder / f"{label}-{mode}.txt"
        home.mkdir(parents=True)
        options = []
        if card is not None:
            shutil.copy(card, home / "card.mcd")
            options = ["--card1", str(home / "card.mcd")]
        if scheme == "1.0":
            settings = home / "config/mml-pc/config-2.0.ini"
            settings.parent.mkdir(parents=True)
            settings.write_text(original.CONFIG + ("controls.crosshair=off\n" if mode == "off" else ""))
        else:
            options += ["--option", f"controls.crosshair={mode}", *os.environ.get("MENU_TIDY_MORE", "").split()]
        began = compare_guard.Started(out)
        runs[mode] = live.play(program, home, script, *options, shots=shots, new=scheme != "1.0", timeout=2400, more={"LIVE_TWIN": "1"})
        out.write_text(runs[mode].text + runs[mode].errors)
        found += [f"{mode}: {f}" for f in psg.faults(runs[mode], script, shots)]
        sides[mode] = (began, out, options)
    return runs, found, sides


def keep(shots, look, prefix, names):
    """The pictures `names` of a run, as look/PREFIX-NAME.png."""
    look.mkdir(parents=True, exist_ok=True)
    for name in names:
        if (shots / f"{name}.png").is_file():
            shutil.copy(shots / f"{name}.png", look / f"{prefix}-{name}.png")


def lines(run):
    return "\n".join(line[:600] for line in run.text.splitlines() if re.match(r"mark|state|stuck", line))


def menus(folder, program):
    psg, live = setup()
    script = re.sub(r"\[\[(.*?)\]\]", r"\1", psg.PLACES["over"][1].format(**psg.KEYS["on"]))
    wanted = re.findall(r"(?<= )=(\w+)", " " + script)
    bad = []
    for mode in ("on", "off"):
        shots = folder / f"shots-menus-{mode}"
        run = live.play(program, folder / f"menus-{mode}", script, *(["--option", "game.play_timer=off"] if mode == "off" else []), shots=shots, new=True, timeout=1500)
        (folder / f"menus-{mode}.txt").write_text(run.text + run.errors)
        found = psg.faults(run, script, shots) + clock_faults(run, wanted)
        places = {name: (run.marks[name]["main"], run.marks[name]["title"], run.marks[name]["stage"]) for name in wanted if name in run.marks}
        for name, main in (("start", "4"), ("card", "6"), ("slot", "6"), ("start2", "4")):
            if places.get(name, (None,))[0] != main:
                found.append(f"mark {name} is not in the game's main state {main}: {places.get(name)}")
        print(f"== menus, play timer {mode}: {counted(run)} lists/with a time/with a mark/too long; main state, title step, stage at the marks: {places}")
        print(f"   overlay at start: {run.marks.get('start', {}).get('overlay')}; at card: {run.marks.get('card', {}).get('overlay')}; at list: {run.marks.get('list', {}).get('overlay')}")
        keep(shots, folder / "look", f"menus-timer-{mode}", ("start", "card", "slot", "saved", "list", "start2"))
        bad += [f"menus {mode}: {f}" for f in found]
    return bad


EPILOGUE = 21       # the stage of the epilogue (src/ovl/st15), whose last cue draws the clear-time screen (epilogue.c, PC_HOOK(clear_time_screen))
ROUTE = "seg_heal_stage8_ending"    # the release check's own route from sub-city 1's exit through the last fight, the ending and the epilogue to the title
ROOT = Path(__file__).resolve().parents[1]
# The route is in the epilogue by pass 71576 and at the title by 76664 (its checks in config/release_milestones.yaml) and ends at 79686. A mark
# costs three passes besides its wait, so mark N stands at about 70103 + 103 N: 90 marks end near 79270, inside the route. (96 did not fit:
# the last two were never reached, and a mark that is asked for and missing is a finding.)
MARKS = (70000, 79000, 100)


def ending(folder, program, first=MARKS[0], last=MARKS[1], step=MARKS[2]):
    """The real ending: the release check makes the route's start card with its own chain of replays, then the route is played twice in the test's
    window (SDL's dummy one) by its kept presses, the play time counting in both (--play-timer) and its option on and off."""
    _, live = setup()
    import skip_compare
    entries, _, _, commands = skip_compare.prepare([ROUTE], 2, 3600, program)
    words = list(commands[ROUTE])
    at = words.index("--jev-log")           # the release check's own sampling: both runs would write one file, and the marks say where the game is
    del words[at:at + 6]
    names = [f"e{i}" for i in range((last - first) // step)]
    script = f".{first} " + " ".join(f".{step} ={n} !{n}" for n in names)

    def one(mode):
        home, shots = folder / f"ending-{mode}", folder / f"shots-ending-{mode}"
        shots.mkdir(parents=True, exist_ok=True)
        home.mkdir(parents=True, exist_ok=True)
        env = {**live.DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "LIVE": script, "LIVE_SHOTS": str(shots)}
        p = subprocess.run([*words, "--window", "--dump-shown", "--play-timer", "--option", f"game.play_timer={mode}"], cwd=ROOT, env=env, capture_output=True,
                           text=True, errors="replace", timeout=5400)
        (folder / f"ending-{mode}.txt").write_text("\n".join(line[:3000] for line in (p.stdout + p.stderr).splitlines() if not line.startswith("S ")) + "\n")
        return live.Live(p.stdout, p.stderr, p.returncode)

    with ThreadPoolExecutor(2) as pool:
        on, off = pool.map(one, ("on", "off"))
    shown = [name for name, m in on.marks.items() if REAL.search(m.get("overlay", ""))]
    print(f"== ending ({ROUTE}, {entries[ROUTE]['frames']} passes, {len(names)} marks, one about every {step + 3} passes from {first + step}): the line at {len(shown)} marks, {shown[:1]} to {shown[-1:]}: "
          f"{[REAL.search(on.marks[n]['overlay'])[1] for n in (shown[:1] + shown[-1:])]}")
    print("   stage/main at the marks, option on: " + " ".join(f"{n}:{m['stage']}/{m['main']}/{m.get('clocks')}" for n, m in on.marks.items()))
    print(f"   lists/with a time/with a mark/too long: on {counted(on)}, off {counted(off)}")
    print("   the program's own last word on the time: " + "; ".join(f"{mode}: {re.findall(r'^pc_game: play time .*$', r.errors, re.M)}" for mode, r in (("on", on), ("off", off))))
    pictures = shown[:1] + ([shown[len(shown) // 2], shown[-1]] if len(shown) > 2 else [])
    stages = sorted({m["stage"] for m in on.marks.values()}, key=int)
    for mode in ("on", "off"):
        keep(folder / f"shots-ending-{mode}", folder / "look", f"ending-timer-{mode}", pictures or names[-1:])
    found = [f"{mode}: exit {r.code}: {r.errors[-300:]}" for mode, r in (("on", on), ("off", off)) if r.code]
    found += [f"{mode}: no mark {n}" for mode, r in (("on", on), ("off", off)) for n in names if n not in r.marks][:6]
    found += [f"{mode}: no picture {n}" for mode in ("on", "off") for n in pictures if not (folder / f"shots-ending-{mode}" / f"{n}.png").is_file()]
    if str(EPILOGUE) not in stages or "1" not in stages:
        found.append(f"the route's marks are in the stages {stages}: not in the epilogue ({EPILOGUE}) and then at the title (1)")
    return [f"ending: {f}" for f in found + ending_faults(on, off, EPILOGUE)]


def visit(rng, keys, n):
    """START, Options, the Controls page, down to one of the mark's rows (the cursor only: a press to the side would change a row in the one
    twin and not in the greyed other), a mark there, and back to play."""
    down = " ".join([keys["D"]] * rng.randint(5, 7))
    return (f"menu~Return .60 {keys['D']} {keys['D']} {keys['D']} {keys['D']} {keys['OK']} ?options .30 2 .30 {down} .20 =preview{n} !preview{n} "
            f"{keys['TRI']} ?menu .30 play~Return .30 ")


def mouse_script(seed, psg):
    """A new player with the mouse: turns, aims up and down, fires, walks, jumps, holds the lock-on button, and visits the Controls page."""
    rng, keys, words, used, n = random.Random(seed), psg.KEYS["on"], [], 0, 0
    while used < 2400:
        kind = rng.random()
        if kind < .35:
            words.append(f"*look:{rng.choice([-1, 1]) * rng.randint(1, 260)},{rng.randint(-70, 70)} .{rng.randint(2, 12)}")
        elif kind < .50:
            words.append(f"*down .{rng.randint(2, 30)} *look:{rng.randint(-90, 90)},{rng.randint(-20, 20)} .{rng.randint(2, 10)} *up .{rng.randint(2, 12)}")
        elif kind < .70:
            words.append(f"+{'+'.join(rng.sample(['W', 'A', 'S', 'D'], rng.choice([1, 1, 2])))} .{rng.randint(4, 40)} - .{rng.randint(2, 8)}")
        elif kind < .78:
            words.append(f"Space:{rng.randint(2, 12)}")
        elif kind < .90:
            words.append(f"*mb:3:1 .{rng.randint(6, 40)} *look:{rng.randint(-120, 120)},{rng.randint(-30, 30)} .{rng.randint(4, 20)} *mb:3:0 .{rng.randint(2, 10)}")
        elif n < 3:
            n += 1
            words.append(visit(rng, keys, n).strip())
            used += 200
        used += 30
        if len(words) % 12 == 0:
            words.append(f"=r{len(words)}")
    while n < 2:
        n += 1
        words.append(visit(rng, keys, n).strip())
    return psg.FIRST.format(**keys) + "*look:50,0 .3 " + (psg.SKIP + psg.READ).format(**keys) + "=begin " + " ".join(words) + " - .20 =end"


PAD_WAY = "*pad .30 title~Return .30 Return ?game scene~Z .60 Return .30 Z:120 .10 ?free text~Up @8~A:800 .30 Right .20 Z .60 ?play =begin "     # tests/player_start_game.py, "pad"


def pad_script(seed, psg):
    """The same player with a gamepad: the right stick turns and aims, the left one walks, Square fires, R2 is the aim stance, L2 the lock-on."""
    rng, keys, words, used, n = random.Random(seed), psg.KEYS["off"], [], 0, 0      # with a gamepad plugged in the keys of the original bindings press its buttons
    while used < 2400:
        kind = rng.random()
        if kind < .30:
            words.append(f"*stick:{rng.choice([-1, 1]) * rng.randint(6000, 32000)},{rng.randint(-30000, 30000)} .{rng.randint(4, 30)} *stick:0,0 .{rng.randint(2, 20)}")
        elif kind < .50:
            words.append(f"*left:{rng.randint(-32000, 32000)},{rng.randint(-32000, 32000)} .{rng.randint(6, 40)} *left:0,0 .{rng.randint(2, 8)}")
        elif kind < .68:
            words.append(f"A:{rng.randint(2, 30)}")
        elif kind < .80:
            words.append(f"+2 .{rng.randint(8, 40)} *stick:{rng.randint(-20000, 20000)},{rng.randint(-20000, 20000)} .{rng.randint(4, 16)} *stick:0,0 - .{rng.randint(2, 10)}")
        elif kind < .90:
            words.append(f"+1 .{rng.randint(8, 40)} - .{rng.randint(2, 10)}")
        elif kind < .95:
            words.append(f"Z:{rng.randint(2, 10)}")
        elif n < 3:
            n += 1
            words.append(visit(rng, keys, n).strip())
            used += 200
        used += 34
        if len(words) % 12 == 0:
            words.append(f"=r{len(words)}")
    while n < 2:
        n += 1
        words.append(visit(rng, keys, n).strip())
    return PAD_WAY + " ".join(words) + " *stick:0,0 *left:0,0 - .20 =end"


MOUSE_SEEDS, PAD_SEEDS = (4101, 4102, 4103), (5201, 5202)


def twin(folder, program, *seeds):
    """`seeds` (twin:MOUSE:PAD...): other seeds than the kept ones, the first for the mouse, the rest for the gamepad."""
    psg, live = setup()
    mouse, pad = (seeds[:1], seeds[1:]) if seeds else (MOUSE_SEEDS, PAD_SEEDS)
    jobs = [("mouse", seed, mouse_script(seed, psg)) for seed in mouse] + [("pad", seed, pad_script(seed, psg)) for seed in pad]

    def one(job):
        kind, seed, script = job
        return job, two(folder, program, f"twin-{kind}-{seed}", script)

    bad = []
    PAIRS.want([f"twin-{kind}-{seed}" for kind, seed, _ in jobs])
    with ThreadPoolExecutor(3) as pool:
        for (kind, seed, script), (runs, found, sides) in pool.map(one, jobs):
            previews = re.findall(r"=(preview\d+)", script)
            found += twin_faults(runs["on"], runs["off"], previews)
            found += PAIRS.add(f"twin-{kind}-{seed}", script, runs, sides, program)
            end = runs["on"].marks.get("end", {})
            print(f"== twin {kind} seed {seed}: {passes(runs['on'])} passes with the crosshair, {passes(runs['off'])} without; "
                  f"lists/with a time/with a mark/too long: on {counted(runs['on'])}, off {counted(runs['off'])}; {len(previews)} visits to the Controls page; "
                  f"at the end stage {end.get('stage')} x {end.get('x')} z {end.get('z')} yaw {end.get('yaw')} pitch {end.get('pitch')}: {'; '.join(found) or 'the same game'}")
            for mode in ("on", "off"):
                keep(folder / f"shots-twin-{kind}-{seed}-{mode}", folder / "look", f"twin-{kind}-{seed}-crosshair-{mode}", previews[:1])
            bad += [f"twin {kind} {seed}: {f}" for f in found]
    return bad


def pages(folder, program):
    psg, live = setup()
    keys = psg.KEYS["on"]
    d, labels = keys["D"], ["Control scheme", "Crosshair", *MARK_ROWS, "Button pictures", "Key bindings"]
    page = (f"title~Return .30 {d} {d} {keys['OK']} ?options .30 2 .30 =top !top {d} {d} {d} {d} .20 =row !row {keys['L']} .20 =off !off {d} .20 =greyed !greyed "
            f"{d} {d} {d} {d} .20 =bottom !bottom {keys['U']} {keys['U']} {keys['U']} {keys['U']} {keys['U']} {keys['R']} .20 =on !on {keys['TRI']} ?title .20 =title")
    play = (psg.FIRST + "*look:50,0 .3 " + psg.SKIP + psg.READ).format(**keys) + "=m0 *look:200,0 .6 =aim !aim *down .4 =fire !fire .30 *up .30 *mb:3:1 .20 =lock !lock *mb:3:0 .20 =end"
    bad = []
    shots = folder / "shots-pages"
    run = live.play(program, folder / "pages", page, shots=shots, new=True, timeout=900)
    (folder / "pages.txt").write_text(run.text + run.errors)
    found = psg.faults(run, page, shots)
    m = run.marks
    if not found:
        found += [f"top: {f}" for f in page_faults(m["top"], labels[:5], ["Key bindings"])]
        found += [f"row: {f}" for f in page_faults(m["row"], labels[:5], ["Key bindings"])]
        found += [f"off: {f}" for f in page_faults(m["off"], labels[:5])]
        found += [f"greyed: {f}" for f in page_faults(m["greyed"], labels[:5] + [REASON])]
        found += [f"bottom: {f}" for f in page_faults(m["bottom"], labels[1:], ["Control scheme"])]
        want = {"top": ("1/1", "0"), "row": ("1/1", "1"), "off": ("0/0", "0"), "greyed": ("0/0", "0"), "on": ("1/1", "1")}
        found += [f"{name}: the Crosshair row is {m[name]['crosshair']} with {m[name]['sight']} marks in the sample, want {v}" for name, v in want.items()
                  if (m[name]["crosshair"], m[name]["sight"]) != v]
        if not (m["row"]["row"] == m["off"]["row"] == m["on"]["row"] != m["greyed"]["row"]) or m["row"]["page"] != "1":
            found.append(f"the cursor's rows: {[(k, m[k]['page'], m[k]['row']) for k in want]}")
        # off and on again is the value the run began with, and the file keeps a line only for a value that changed (user_config.c): no line, or on
        if live.saved(folder / "pages").get("controls.crosshair", "on") != "on":
            found.append(f"the settings file after off and on again: {live.saved(folder / 'pages').get('controls.crosshair')}")
    print(f"== pages: rows of the cursor {[(k, v['row']) for k, v in m.items()]}; {'; '.join(found) or 'every text in its window at top, row, off, greyed, bottom'}")
    print(lines(run))
    keep(shots, folder / "look", "controls-page", ("top", "row", "off", "greyed", "bottom", "on"))
    bad += [f"pages: {f}" for f in found]
    # the Graphics page since FSR 2.3 and 3.1 joined (m7-menutidy20ajoin): the cursor once round it, the upscaler's two rows among them
    rows, fewer = graphics_rows()
    round_it = "".join(f"{d} .20 =g{n} !g{n} " for n in range(1, len(rows) + 2))
    page = f"title~Return .30 {d} {d} {keys['OK']} ?options .30 2 .10 2 .30 =g0 !g0 {round_it}{keys['TRI']} ?title .20 =title"
    shots = folder / "shots-graphics"
    run = live.play(program, folder / "graphics", page, shots=shots, new=True, timeout=900)
    (folder / "graphics.txt").write_text(run.text + run.errors)
    found = psg.faults(run, page, shots) or graphics_faults(run.marks, rows, fewer)
    at = {m.get("row"): name for name, m in reversed(list(run.marks.items())) if name.startswith("g")}      # the first mark on each row
    two = [at.get(str(i)) for i, label in rows if label in ("Upscaler", "Upscaler quality")]
    print(f"== pages, Graphics: rows of the cursor {[(k, v.get('row')) for k, v in run.marks.items()]}; Upscaler and its quality at {two}; "
          f"{'; '.join(found) or 'the page has the rows of the table, each once, the upscaler and its quality among them, every text in its window'}")
    for name in ["g0", *two]:
        if name in run.marks:
            print(f"   {name}: " + " | ".join(text for _, y, _, _, text in boxes(run.marks[name]) if text != "#" and y >= 62))
    keep(shots, folder / "look", "graphics-page", ["g0", *[name for name in two if name]])
    bad += [f"pages, Graphics: {f}" for f in found]
    for mode in ("on", "off"):
        shots = folder / f"shots-play-{mode}"
        run = live.play(program, folder / f"play-{mode}", play, "--option", f"controls.crosshair={mode}", shots=shots, new=True, timeout=900)
        (folder / f"play-{mode}.txt").write_text(run.text + run.errors)
        found = psg.faults(run, play, shots)
        sights = {k: v["sight"] for k, v in run.marks.items()}
        if not found and {sights["aim"], sights["fire"]} != {"1" if mode == "on" else "0"}:
            found.append(f"aiming marks at the marks: {sights}")
        print(f"== play, crosshair {mode}: aiming marks at the marks {sights}; lists/with a time/with a mark/too long {counted(run)}: {'; '.join(found) or 'ok'}")
        keep(shots, folder / "look", f"play-crosshair-{mode}", ("aim", "fire", "lock"))
        bad += [f"play {mode}: {f}" for f in found]
    return bad


def oldfile(folder, program):
    """A settings file from before the row left the page, in the real game: read without a word about it, and after the Options screen saved
    another row its line and its comment are still there, word for word, for both values."""
    _, live = setup()
    import original
    bad = []
    for value in ("on", "off"):
        home = folder / f"oldfile-{value}"
        path = home / "config/mml-pc/config-2.0.ini"
        path.parent.mkdir(parents=True, exist_ok=True)
        before = "# mine\n" + original.CONFIG.replace("game.play_timer=off", f"game.play_timer={value}")
        path.write_text(before)
        run = live.play(program, home, "title~Return .30 Down Down Z ?options .30 1 .20 Right .30 S ?title .30 =title", timeout=900)
        (folder / f"oldfile-{value}.txt").write_text(run.text + run.errors)
        after = path.read_text()
        rows = lambda text: dict(re.findall(r"^((?:game|controls|graphics)\.\w+)\s*=\s*(\S+)", text, re.M))     # noqa: E731
        changed = {k: (rows(before).get(k), v) for k, v in rows(after).items() if rows(before).get(k) != v}
        found = [f"exit {run.code}"] if run.code else []
        found += [] if "title" in run.marks else ["no mark title"]
        found += [f"the program says of it: {line[:200]}" for line in run.errors.splitlines() if "play_timer" in line]
        if f"game.play_timer={value}" not in after.splitlines() or "# mine" not in after.splitlines():
            found.append(f"the file lost the line or the comment: {after!r}")
        if len(changed) != 1 or "game.play_timer" in changed:
            found.append(f"the page should have changed one other row, and changed {changed}")
        if "title" in run.marks and run.marks["title"]["options"][4] != str(int(value == "on")):
            found.append(f"in force at the end: options={run.marks['title']['options']}, whose fifth digit is the play timer (tests/pc_options_live.c, ids)")
        print(f"== oldfile, game.play_timer={value}: the page changed {changed}; the line and the comment kept: {not found}; "
              f"options at the end {run.marks.get('title', {}).get('options')}: {'; '.join(found) or 'ok'}")
        bad += [f"oldfile {value}: {f}" for f in found]
    return bad


# name -> (the least lists with a mark in the twin with the crosshair, marks at which that twin's picture has the mark, pictures kept)
# Only the boss room has a sight to turn off. In town (shop, pages: the gate's card) the run with the crosshair on has no sight either,
# also after a look that turns him (0 of 5425 lists; why the game shows none there was not traced: the aim code is untouched by this
# option), and in the demo and at GAME OVER nobody plays: there both twins have to be without a mark, and the same game.
PLACES = {"boss": (100, ("f1", "f3", "f5"), ("fight", "f3", "start", "save")), "shop": (0, (), ("talk", "c")),
          "pages": (0, (), ("special", "weapons", "controls", "aim")), "demo": (0, (), ("d2", "menu")), "over": (0, (), ("over", "list"))}
FIGHT = 6301


def fight(seed, keys):
    """A fight with the mouse: turns, shots, the lock-on button, walking, jumps, quick turns and the special weapon's button, a mark every eighth."""
    rng, words = random.Random(seed), ["*look:60,0 .6"]
    for i in range(48):
        kind = rng.random()
        if kind < .22:
            words.append(f"*look:{rng.choice([-1, 1]) * rng.randint(1, 260)},{rng.randint(-70, 70)} .{rng.randint(2, 12)}")
        elif kind < .38:
            words.append(f"*down .{rng.randint(2, 30)} *look:{rng.randint(-90, 90)},{rng.randint(-20, 20)} .{rng.randint(2, 10)} *up .{rng.randint(2, 12)}")
        elif kind < .52:
            words.append(f"+{'+'.join(rng.sample(['W', 'A', 'S', 'D'], rng.choice([1, 1, 2])))} .{rng.randint(4, 40)} - .{rng.randint(2, 8)}")
        elif kind < .60:
            words.append(f"Space:{rng.randint(2, 12)}")
        elif kind < .72:
            words.append(f"*mb:3:1 .{rng.randint(6, 40)} *look:{rng.randint(-120, 120)},{rng.randint(-30, 30)} .{rng.randint(4, 20)} *mb:3:0 .{rng.randint(2, 10)}")
        elif kind < .86:
            words.append(f"{keys['L2']}:{rng.randint(2, 8)} .{rng.randint(6, 24)}")         # the quick turn
        else:
            words.append(f"{keys['TRI']}:{rng.randint(2, 20)} .{rng.randint(6, 24)}")       # the special weapon
        if i % 8 == 7:
            words.append(f"*look:{rng.randint(20, 90)},0 .6 =f{i // 8} !f{i // 8}")
    return " ".join(words) + " - "


def places(folder, program, seed=FIGHT):
    """The start test's own places and cards, each played twice by a new player (scheme 2.0, the mouse): the crosshair on and off."""
    psg, live = setup()
    keys, jobs = psg.KEYS["on"], []
    for name in PLACES:
        maker, text = psg.PLACES[name]
        script = re.sub(r"\[\[(.*?)\]\]", r"\1", text.format(**keys))
        for at, more in (("boss", ("=fight !fight ", fight(seed, keys))), ("pages", ("=play !play ", "*look:120,0 .6 =aim !aim "))):
            if name == at:
                if script.count(more[0]) != 1:
                    return [f"places {name}: the start test's script has no `{more[0].strip()}` any more"]
                script = script.replace(more[0], more[0] + more[1])
        jobs.append((name, maker(folder) if maker else None, script))

    def one(job):
        name, card, script = job
        return job, two(folder, program, f"place-{name}", script, card)

    bad = []
    PAIRS.want([f"place-{name}" for name, _, _ in jobs])
    with ThreadPoolExecutor(3) as pool:
        for (name, card, script), (runs, found, sides) in pool.map(one, jobs):
            aims, seen, pictures = PLACES[name]
            on, off = runs["on"], runs["off"]
            found += twin_faults(on, off, passes=300, aims=aims)
            found += PAIRS.add(f"place-{name}", script, runs, sides, program)
            found += [f"mark {n}, crosshair on: the picture has {on.marks[n].get('sight')} aiming marks" for n in seen if n in on.marks and on.marks[n].get("sight") != "1"]
            found += [f"mark {n}, crosshair off: the picture has {off.marks[n].get('sight')} aiming marks" for n in off.marks if off.marks[n].get("sight") != "0"]
            print(f"== place {name}{f' (fight {seed})' if name == 'boss' else ''}: {passes(on)} passes with the crosshair, {passes(off)} without; "
                  f"lists/with a time/with a mark/too long: on {counted(on)}, off {counted(off)}; {'; '.join(found) or 'the same game'}")
            print("   mark:main state/stage/fire/aiming marks with the crosshair: " + " ".join(f"{n}:{m.get('main')}/{m.get('stage')}/{m.get('fire')}/{m.get('sight')}" for n, m in on.marks.items()))
            print(f"   times away: {script.count('*away:')}, told {len(live.away(on))} and {len(live.away(off))}")
            for mode in ("on", "off"):
                keep(folder / f"shots-place-{name}-{mode}", folder / "look", f"place-{name}-crosshair-{mode}", pictures)
            bad += [f"place {name}: {f}" for f in found]
    return bad


# The special weapons by their slot (the START screen's list writes 2 to 13: src/main/start_menu.c, Start_down_menu_step; the names as
# tools/pc/velocity_play.py has them) and 0, nothing equipped. crosshair.c's endpoint() has a reach of its own for 2, 3, 5, 6, 8, 9, 10, 11 and
# 13 and the buster's for 4, 7 and 12: all twelve are played, so no kind is left out whichever way they are counted.
WEAPONS = {0: "nothing equipped (the kick)", 2: "Machine Buster", 3: "Powered Buster", 4: "Drill Arm", 5: "Grenade Arm", 6: "Spread Buster", 7: "Vacuum Arm",
           8: "Active Buster", 9: "Blade Arm", 10: "Grand Grenade", 11: "Splash Mine", 12: "Shield Arm", 13: "Shining Laser"}
LEVELS = (0, 0, 0, 0)       # a weapon as Roll hands it over: no level bought
WORKERS = int(os.environ.get("MENU_TIDY_JOBS", "3"))


def armed_fight(seed, keys):
    """A fight around the special weapon's button: taps, holds with a look while it is down, and between them looks, the buster, steps, the
    lock-on button and quick turns; a mark every eighth word, after a look that brings the sight back."""
    rng, words = random.Random(seed), ["*look:60,0 .6"]
    for i in range(40):
        kind = rng.random()
        if kind < .30:
            words.append(f"{keys['TRI']}:{rng.randint(2, 6)} .{rng.randint(10, 40)}")
        elif kind < .50:
            words.append(f"+{keys['TRI']} .{rng.randint(8, 40)} *look:{rng.randint(-120, 120)},{rng.randint(-30, 30)} .{rng.randint(4, 20)} - .{rng.randint(6, 20)}")
        elif kind < .65:
            words.append(f"*look:{rng.choice([-1, 1]) * rng.randint(1, 260)},{rng.randint(-70, 70)} .{rng.randint(2, 12)}")
        elif kind < .75:
            words.append(f"*down .{rng.randint(2, 30)} *look:{rng.randint(-90, 90)},{rng.randint(-20, 20)} .{rng.randint(2, 10)} *up .{rng.randint(2, 12)}")
        elif kind < .85:
            words.append(f"+{'+'.join(rng.sample(['W', 'A', 'S', 'D'], rng.choice([1, 1, 2])))} .{rng.randint(4, 40)} - .{rng.randint(2, 8)}")
        elif kind < .93:
            words.append(f"*mb:3:1 .{rng.randint(6, 40)} *look:{rng.randint(-120, 120)},{rng.randint(-30, 30)} .{rng.randint(4, 20)} *mb:3:0 .{rng.randint(2, 10)}")
        else:
            words.append(f"{keys['L2']}:{rng.randint(2, 8)} .{rng.randint(6, 24)}")
        if i % 8 == 7:
            words.append(f"*look:{rng.randint(20, 90)},0 .6 =f{i // 8} !f{i // 8}")
    return " ".join(words) + " - "


def armed_card(card, slot, folder):
    """The boss card with special weapon `slot` owned, chosen, armed and full, as tools/pc/story_card.py forges one into a card (its --equipment:
    flag 0x4C0 + slot, the slot's levels and energy from the user's own executable); slot 0: the card as it is, with no weapon."""
    if slot == 0:
        return card
    import story_card
    name = f"menu-tidy-slot-{slot}"
    story_card.EQUIPMENT[name] = {"parts": (), "special": (slot, LEVELS)}
    exe = story_card.MAIN_EXE.read_bytes()
    out = folder / f"armed-{slot}.mcd"
    out.write_bytes(story_card.forge(card.read_bytes(), equipment=name, energy=lambda s, level: story_card.slot_energy(exe, s, level)))
    return out


def armed(folder, program, *slots):
    """The boss fight's twin with each special weapon in his hand and with none."""
    psg, live = setup()
    keys, seed = psg.KEYS["on"], int(os.environ.get("MENU_TIDY_FIGHT", FIGHT))
    unknown = [s for s in slots if s not in WEAPONS]
    if unknown:
        return [f"armed: no special weapon slot {unknown}: {sorted(WEAPONS)}"]
    maker, text = psg.PLACES["boss"]
    script = re.sub(r"\[\[(.*?)\]\]", r"\1", text.format(**keys))
    if script.count("=fight !fight ") != 1:
        return ["armed: the start test's boss script has no `=fight !fight` any more"]
    script = script.replace("=fight !fight ", "=fight !fight " + armed_fight(seed, keys))
    card = maker(folder)
    jobs = [(slot, armed_card(card, slot, folder)) for slot in slots or WEAPONS]

    def one(job):
        slot, made = job
        return job, two(folder, program, f"armed-{slot}", script, made)

    bad = []
    PAIRS.want([f"armed-{slot}" for slot, _ in jobs])
    with ThreadPoolExecutor(WORKERS) as pool:
        for (slot, _), (runs, found, sides) in pool.map(one, jobs):
            on, off = runs["on"], runs["off"]
            fight = {f"f{i}": {"main": "3", "stage": "26"} for i in range(5)}
            found += twin_faults(on, off, passes=300, aims=100) + armed_faults(on, off, slot) + movie_faults({"on": on, "off": off})
            found += [f"{mode}: {f}" for mode, run in runs.items() for f in reached(run, fight)]
            found += fight_mark_faults(on, off)
            found += PAIRS.add(f"armed-{slot}", script, runs, sides, program)
            try:
                seen = {mode: tidy(run.text) for mode, run in runs.items()}
                told = "; ".join(f"{mode}: hand {[(h['pass'], h['slot'], h['allowed'], h['armed'], h['energy']) for h in s['hand']][-3:]}, "
                                 f"shots by type {dict(sorted((k, [x['type'] for x in s['shot']].count(k)) for k in {x['type'] for x in s['shot']}))}, "
                                 f"passes of its action {sum(x['slot'] == slot for x in s['action'])}, with a mark in the picture {sum(x['slot'] == slot and x['sight'] > 0 for x in s['action'])}"
                                 for mode, s in seen.items())
            except ValueError as e:
                told = str(e)
            print(f"== armed slot {slot} ({WEAPONS[slot]}; fight {seed}): {passes(on)} passes with the crosshair, {passes(off)} without; "
                  f"lists/with a time/with a mark/too long: on {counted(on)}, off {counted(off)}; {'; '.join(found) or 'the same game'}")
            print(f"   {told}")
            print("   mark:main state/stage/fire/aiming marks with the crosshair: " + " ".join(f"{n}:{m.get('main')}/{m.get('stage')}/{m.get('fire')}/{m.get('sight')}" for n, m in on.marks.items()), flush=True)
            for mode in ("on", "off"):
                keep(folder / f"shots-armed-{slot}-{mode}", folder / "look", f"armed-{slot}-crosshair-{mode}", ("f1", "f3"))
            bad += [f"armed slot {slot}: {f}" for f in found]
    return bad


OLD_SEED = 7301


def old_script(seed, live):
    """A player of control scheme 1.0 at the keyboard, by the original's keys: walks and turns, fires, jumps, kicks, holds L2 and R2, and visits
    the Controls page (START, three entries up; the cursor only), a mark on one of the aiming mark's rows."""
    rng, words, used, n = random.Random(seed), [], 0, 0

    def visit(n):
        # a text the walk before it opened is read with Right and the key (the opening's own words): the key alone takes a question's first
        # answer, which asks again (four seeds of five stood there to the end of the run)
        return ("play~Right,Z menu~Return .60 Up Up Up Z ?options .30 2 .30 " + " ".join(["Down"] * rng.randint(5, 7)) + f" .20 =preview{n} !preview{n} "
                "S ?menu .30 play~Return .30")
    while used < 2000:
        kind = rng.random()
        if kind < .40:
            words.append(f"+{'+'.join(rng.sample(['Up', 'Down', 'Left', 'Right'], rng.choice([1, 1, 2])))} .{rng.randint(4, 40)} - .{rng.randint(2, 8)}")
        elif kind < .60:
            words.append(f"A:{rng.randint(2, 30)}")
        elif kind < .70:
            words.append(f"Z:{rng.randint(2, 10)}")
        elif kind < .78:
            words.append(f"S:{rng.randint(2, 10)} .{rng.randint(10, 30)}")
        elif kind < .86:
            words.append(f"+{rng.choice(['1', '2'])} .{rng.randint(8, 40)} - .{rng.randint(2, 10)}")
        elif n < 3:
            n += 1
            words.append(visit(n))
            used += 200
        used += 30
        if len(words) % 12 == 0:
            words.append(f"=r{len(words)}")
    while n < 2:
        n += 1
        words.append(visit(n))
    # the first free pass lies before the opening's load: the mark waits for the one after it
    return live.NEW_GAME + "free~Z play~Right,Z .90 play~Right,Z .20 =begin " + " ".join(words) + " - .20 =end"


def rest_jobs(psg, live):
    """name -> (the card's maker or None, the script, the scheme, the least lists with a mark in the twin with the crosshair, what the marks
    have to show in both twins, marks at which the twin with the crosshair has a mark in the picture, pictures kept)."""
    keys = psg.KEYS["on"]
    ruin = (psg.FIRST + "*look:50,0 .3 " + psg.SKIP + psg.READ).format(**keys) + "=m0 *look:200,0 .6 =aim !aim "
    play, scene = {"main": "3", "stage": "0"}, {"main": "3", "scene": lambda s: s.split("/")[0] != "0"}
    asked = {"main": "4", "overlay": lambda o: "Quit the game?" in o}
    return {
        "map": (None, ruin + f"Right_Shift:3 ?main7 .30 =map !map *look:80,0 .10 {keys['TRI']} ?play .30 *look:60,0 .6 =back !back *down .4 =fire .30 *up .30 =end",
                "2.0", 30, {"aim": play, "map": {"main": "7"}, "back": play}, ("aim", "back"), ("aim", "map", "back")),
        "island": (psg.gate, psg.CONTINUE.format(**keys) + f"?play .30 =in !in *look:120,0 .6 Right_Shift:3 ?main8 .30 =map !map {keys['TRI']} ?play .30 =back !back",
                   "2.0", 0, {"in": {"main": "3"}, "map": {"main": "8"}, "back": {"main": "3"}}, (), ("in", "map")),
        "quit": (None, "*question " + ruin + f"menu~Return .20 {keys['U']} {keys['U']} .10 {keys['OK']} .65 =asked !asked play~Return .30 *look:60,0 .6 =again !again",
                 "2.0", 30, {"aim": play, "question": asked, "asked": {"main": "4"}, "again": play}, ("aim", "again"), ("aim", "asked", "again")),
        "opening": (None, psg.FIRST.format(**keys) + "=o0 !o0 .300 =o1 !o1 .300 =o2 !o2 .300 =o3 !o3",
                    "2.0", 0, {f"o{i}": scene for i in range(4)}, (), ("o1", "o3")),
        "old": (None, old_script(OLD_SEED, live), "1.0", 0, {"begin": {**play, "options": lambda o: o[7] == "0"}, "end": {"options": lambda o: o[7] == "0"}}, (), ("preview1", "end")),
    }


def rest(folder, program, *names):
    """The crosshair's twin in the situations the other parts leave open; each shows by its marks that the place was reached."""
    psg, live = setup()
    table = rest_jobs(psg, live)
    unknown = [n for n in names if n not in table]
    if unknown:
        return [f"rest: no situation {unknown}: {sorted(table)}"]
    jobs = [(name, table[name][0](folder) if table[name][0] else None) for name in names or table]

    def one(job):
        name, card = job
        return job, two(folder, program, f"rest-{name}", table[name][1], card, table[name][2])

    bad = []
    PAIRS.want([f"rest-{name}" for name, _ in jobs])
    with ThreadPoolExecutor(WORKERS) as pool:
        for (name, _), (runs, found, sides) in pool.map(one, jobs):
            _, script, scheme, aims, wants, seen, pictures = table[name]
            on, off = runs["on"], runs["off"]
            previews = re.findall(r"=(preview\d+)", script)
            found += twin_faults(on, off, previews, passes=300, aims=aims, scheme=scheme) + movie_faults({"on": on, "off": off})
            found += [f"{mode}: {f}" for mode, run in runs.items() for f in reached(run, wants)]
            found += [f"mark {n}, crosshair on: the picture has {on.marks[n].get('sight')} aiming marks" for n in seen if n in on.marks and on.marks[n].get("sight") != "1"]
            if scheme == "2.0":
                found += [f"mark {n}, crosshair off: the picture has {off.marks[n].get('sight')} aiming marks" for n in off.marks if off.marks[n].get("sight") != "0"]
            found += PAIRS.add(f"rest-{name}", script, runs, sides, program, scheme)
            print(f"== rest {name} (scheme {scheme}): {passes(on)} passes with the crosshair, {passes(off)} without; "
                  f"lists/with a time/with a mark/too long: on {counted(on)}, off {counted(off)}; {'; '.join(found) or 'the same game'}")
            for mode, run in runs.items():
                print(f"   crosshair {mode}, mark:main state/stage/scene/row in force and stored/aiming marks: "
                      + " ".join(f"{n}:{m.get('main')}/{m.get('stage')}/{m.get('scene')}/{m.get('crosshair')}/{m.get('sight')}" for n, m in run.marks.items()))
            if "question" in on.marks:
                print(f"   the question's lines over the picture: {on.marks['question'].get('overlay', '')[:120]}")
            sys.stdout.flush()
            for mode in ("on", "off"):
                keep(folder / f"shots-rest-{name}-{mode}", folder / "look", f"rest-{name}-crosshair-{mode}", pictures)
            bad += [f"rest {name}: {f}" for f in found]
    return bad


PARTS = {"menus": menus, "ending": ending, "twin": twin, "pages": pages, "oldfile": oldfile, "places": places, "armed": armed, "rest": rest}
NAMED = ("rest",)       # the parts whose words after the colon are names, not numbers
# What a part's children may do to end it: a program that cannot be started or does not come back, a card's maker or the release check with a
# code that is not 0, a card or a list that cannot be read. Each is a finding of that part, and the command ends with exit 1.
BROKEN = (subprocess.CalledProcessError, subprocess.TimeoutExpired, OSError, ValueError, KeyError, RuntimeError)


def main(folder, *names):
    global PAIRS
    asked = [name.partition(":") for name in names or list(PARTS)]
    unknown = [part for part, _, _ in asked if part not in PARTS]
    words = [name for part, _, more in asked if more and part not in NAMED for name in more.split(":") if not re.fullmatch(r"\d+", name)]
    if unknown or words:
        sys.exit(f"menu_tidy: NOT DONE: no part {unknown}: {sorted(PARTS)}" if unknown else f"menu_tidy: NOT DONE: {words} after a part's colon: want numbers")
    folder = Path(folder).resolve()
    folder.mkdir(parents=True, exist_ok=True)
    try:
        program = build(folder)
    except BROKEN + (AssertionError,) as e:
        sys.exit(f"menu_tidy: NOT DONE: the player's program was not built: {type(e).__name__}: {str(e)[-600:]}")
    PAIRS = Pairs()
    bad = []
    for part, _, more in asked:
        name = part + (":" + more if more else "")
        args = [w if part in NAMED else int(w) for w in more.split(":")] if more else []
        try:
            found = PARTS[part](folder, program, *args)
        except BROKEN as e:
            found = [f"{part}: stopped by {type(e).__name__}: {str(e)[-600:]}"]
        print(f"menu_tidy: {name} {'ok' if not found else 'NOT OK'}", flush=True)
        bad += found
    line, found = PAIRS.done()
    bad += found
    if bad:
        sys.exit("menu_tidy: NOT DONE:\n  " + "\n  ".join(bad))
    print(line, flush=True)
    print("menu_tidy: every part as it has to be", flush=True)


if __name__ == "__main__":
    main(*sys.argv[1:])

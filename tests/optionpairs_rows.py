"""The tests of the options that change play, for tools/pc/optionpairs.py (src/pc/features/options/option_checks.yaml, `used`): each gets one row of
options as it was played on one route (optionpairs.Case) and says what is wrong with it. pytest does not collect them; tests/test_optionpairs.py
feeds them made-up runs."""
import math
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import optionpairs as op  # noqa: E402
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


def times_and_seals():
    """The bytes of a save's block that a longer way to the same place changes: the play time in its four places, and the sums over them. Each of the
    game's sums starts from two rand() values (Save_image_seal)."""
    spans = [(0x28, 0x10), (0x101, 8), (0x180, 4), (0x1F0C, 8)]     # the title's and the list's digits, the game's counter, 2.0's milliseconds
    spans += [(4 * seed, 0x10) for _, seed, *_ in savesum_check.BLOCKS] + [(0x1EF0, 0x10), (0x1F14, 0x14)]
    return {at + i for at, size in spans for i in range(size)}


def saved_after_scene(case):
    """Continue from a save made after the scene that was skipped: the scene's time is in it and nothing else is another one, so every pass is as without
    the option but for the memory's hash, which holds the save's image. Without a save not even that."""
    run, off = case.run, case.without
    if run["files"] != off["files"]:
        return [f"{run['files']} saves on the card, {off['files']} without the option"]
    if "game.save_anywhere" not in case.row:
        return op.every_pass(run, off)
    a, b = (image(r["card_path"], SLOT) for r in (run, off))
    wrong = [i for i in range(len(b)) if a[i] != b[i] and i not in times_and_seals()]
    out = [f"the save holds 0x{i:X} {b[i]:02x} -> {a[i]:02x}" for i in wrong[:4]]
    kept = [{"passes": [{**p, "ram": ""} for p in r["passes"]], "wav": r["wav"]} for r in (run, off)]
    return out + op.every_pass(*kept)


# --- the 2.0 controls -------------------------------------------------------------------------------------------------------------------------

LOOKS = (590, 848)          # the passes of cd:14 in which the route `look` moves the mouse and the stick (config/pc_options_look.hands)
HALF, TURN = 5, 4096        # a sensitivity of 100 %; a whole turn in the game's units
STICK, DEAD = 72, 8000      # a pass at full deflection turns 72 units; the stick's dead zone (docs/pc-port.md, "The 2.0 actions")
PITCH = 0x200               # how far up and down the game aims


def looked(hands, settings):
    """{since: (yaw, pitch)} of cd:14 with scheme 2.0, from what the hands do and the player's settings; the numbers are written down here. A hand
    is felt from the second pass after its moment on; what is less than a unit waits for the next pass. Up is a negative pitch, as in the game
    (src/pc/features/aim/aim.c subtracts the look's up since m7-lockup20a; a hand's y is SDL's, down positive)."""
    mouse, stick = (int(settings.get(f"controls.{k}_sensitivity", HALF)) / HALF for k in ("mouse", "stick"))
    down = -1 if settings.get("controls.invert_stick") == "on" else 1
    moves = [(int(m[1]) + 2, int(m[5]), m[2], int(m[3]), int(m[4]))
             for m in re.finditer(r"^cd:14\+(\d+) (look|stick) (-?\d+),(-?\d+) (\d+)$", hands, re.M)]
    if {what for _, _, what, _, _ in moves} != {"look", "stick"}:
        raise ValueError("the route's hands move no mouse or no stick")
    out, yaw, pitch, left = {}, 0, 0, [0.0, 0.0]
    for since in range(LOOKS[0], LOOKS[1] + 1):
        for first, passes, what, x, y in moves:
            if first <= since < first + passes:
                size = math.hypot(x, y)
                rate = (mouse, mouse) if what == "look" else (STICK * stick * (max(0, size - DEAD) / (32767 - DEAD)) ** 2 / size,) * 2
                left = [left[0] + x * rate[0], left[1] + y * rate[1] * (down if what == "stick" else 1)]
        whole = [int(v) for v in left]
        left = [v - w for v, w in zip(left, whole)]
        yaw, pitch = (yaw + whole[0]) % TURN, max(-PITCH, min(PITCH, pitch + whole[1]))
        out[since] = (yaw, pitch)
    return out


def look_turns(case):
    """The mouse and the right stick turn the player and aim by the settings' measure on every pass, a run goes the way he looks, and without the
    scheme neither does anything."""
    want = looked((ROOT / case.route["hands"]).read_text(), case.settings["options"])
    run, off = ({int(p["since"]): p for p in r["passes"] if p["cd"] == "14"} for r in (case.run, case.without))
    if not set(want) <= set(run) or not set(want) <= set(off) or 855 not in run:
        return ["GAP: the first room is left before the last look"]
    out = [f"cd:14+{s}: he looks at yaw {run[s]['yaw']} pitch {run[s]['pitch']}, not {yaw} {pitch}" for s, (yaw, pitch) in want.items()
           if number(run[s], "yaw", "pitch") != (yaw, pitch)][:1]
    if case.key == "controls.scheme":
        out += [f"cd:14+{s}: without the scheme he looks at yaw {off[s]['yaw']} pitch {off[s]['pitch']}, not 0 0" for s in want
                if number(off[s], "yaw", "pitch") != (0, 0)][:1]
    x, z = (int(run[855][k]) - int(run[LOOKS[1]][k]) for k in "xz")
    yaw = want[LOOKS[1]][0] * 2 * math.pi / TURN
    along = math.degrees(math.acos(max(-1, min(1, -(x * math.sin(yaw) + z * math.cos(yaw)) / (math.hypot(x, z) or 1)))))
    if math.hypot(x, z) < 60 or along > 2:
        out.append(f"the run after it goes {x},{z}, which is {along:.0f} degrees off where he looks")
    return out


def heading_rounded(case):
    """No mouse and no stick: the scheme keeps the heading between 0 and a turn (-256 becomes 3840), and nothing else is another one on any pass. The
    bones of the player's picture are turned by it, so they are some units off (of 4096) at the marks, and only they."""
    run, off, out = case.run, case.without, []
    loose = {"ram", "pad", "pictures", "player", "yaw"}
    if len(run["passes"]) != len(off["passes"]):
        return [f"{len(run['passes'])} passes, not {len(off['passes'])}"]
    for a, b in zip(run["passes"], off["passes"]):
        wrong = [f"{k} {b[k]} -> {a[k]}" for k in b if k not in loose and a[k] != b[k]] + ([f"yaw {b['yaw']} -> {a['yaw']}"] if (int(a["yaw"]) - int(b["yaw"])) % TURN else [])
        if wrong:
            return [f"pass {b['pass']} cd:{b['cd']}+{b['since']}: {', '.join(wrong[:4])}"]
    for mark in run["end"]["parts"]:
        a, b = (r["end"]["parts"][mark]["player"] for r in (run, off))
        for at in range(0, len(b), 2):
            x, y = (int.from_bytes(p[at:at + 2], "little", signed=True) for p in (a, b))
            if x != y and not (at in (0x56, 0x5E) and (x - y) % TURN == 0) and not (0x1A8 <= at < 0x428 and abs(x - y) <= 8):
                out.append(f"mark {mark}: player+0x{at:X} {y} -> {x}")
    return out[:4]


# --- Skip cutscene, Mash through text -------------------------------------------------------------------------------------------------------------

LUCK = {"rand_calls": "the scene run to its end rolls its random numbers, the game's own skip leaves them out",
        "player+0x111..0x111": "the count of his blinking after a hit: one below 0 once a scene has run on"}
FOUGHT = {"cd:21+1000", "cd:24+300"}    # of the route `ruin`: a fight with other random numbers. Who wins and what the story keeps is the same
AFTER = {"cd:28+1400", "cd:30+1290", "cd:32+300"}   # and the marks after it, where all is compared but what the fight and its random numbers left behind:
LEFT_OVER = {**{f"{m} game+0x1E0..0x20F": "Sound_voice_distance: how far away each voice's last sound was, the fight's own here" for m in AFTER},
             "cd:32+300 foes": "where the people of the town have walked to by rand(); who is there, and how they are, is compared below"}
ENDS = ("flags", "pieces", "stage", "area", "hp", "gmode", "start", "msg", "ask", "title", "step")


def who(foes):
    """The actors of a state line without where they stand (x and z)."""
    return [[v for i, v in enumerate(f.split(":")) if i not in (3, 5)] for f in foes.split(",")]


def scene_skipped(case):
    """The scene of a new game is run to its end where the game's own skip leaves it out, and the game is in the same state after it."""
    said = [re.findall(r"^pc_game: skip: (.*?): (\d+) passes", (op.ROOT / r["log"]).read_text(errors="replace"), re.M) for r in (case.run, case.without)]
    if [what for what, _ in said[0]] != ["stage 00 scene 01 run fast"] or said[1]:
        return [f"skipped: {said[0]}, without the option {said[1]}; want the first scene, once, run fast"]
    waits = {**op.load_routes()[2], **LUCK, **LEFT_OVER}
    marks = [m for m in case.route["marks"] if op.split_mark(m)[0] not in FOUGHT]
    out = [f"not as without it: {f}" for f in op.at_marks(case.run, case.without, {**case.route, "marks": marks}, waits)]
    for mark in [m for m in (op.split_mark(m)[0] for m in marks) if f"{m} foes" in LEFT_OVER]:
        at = [op.index_of(r, mark) for r in (case.run, case.without)]
        if None not in at:      # else at_marks has said so
            a, b = case.run["passes"][at[0]]["foes"], case.without["passes"][at[1]]["foes"]
            out += [f"mark {mark}: foes {b} -> {a}"] if who(a) != who(b) else []
    for mark in FOUGHT & {op.split_mark(m)[0] for m in case.route["marks"]}:
        at = [op.index_of(r, mark) for r in (case.run, case.without)]
        if None in at:
            out.append(f"GAP: the mark {mark} was not reached")
            continue
        a, b = case.run["passes"][at[0]], case.without["passes"][at[1]]
        out += [f"mark {mark}: {k} {b[k]} -> {a[k]}" for k in ENDS if a[k] != b[k]]
    return out


TALK, POINTS, ANSWERS = "cd:15+8", 556, 568     # config/pc_options_talk.hands: Cross tapped on and on; then Right; then Cross again


def text_mashed(case):
    """Cross tapped all the way through a talk: it is over sooner, its question waits for a real answer, and what comes of it is the same."""
    ends, out = [], []
    for run, how in ((case.run, "with"), (case.without, "without")):
        p, first = run["passes"], op.index_of(run, TALK)
        asked = next((i for i, q in enumerate(p) if q["ask"] == "1"), None)
        if first is None or asked is None or len(p) < first + ANSWERS + 60:
            return [f"GAP: {how} the option the question never came"]
        for i in range(asked, first + ANSWERS):
            if (p[i]["ask"], p[i]["sel"], p[i]["msg"]) != ("1", "0" if i <= first + POINTS else p[i]["sel"], "1"):
                return [f"{how} the option pass {p[i]['pass']}: the question is answered or moved before the player does: ask {p[i]['ask']} sel {p[i]['sel']} msg {p[i]['msg']}"]
        if p[first + ANSWERS]["sel"] != "1":
            out.append(f"{how} the option the second answer is not the chosen one")
        over = next((i for i in range(first + ANSWERS, len(p)) if p[i]["msg"] == "0"), None)
        if over is None or over > first + ANSWERS + 30:
            return [*out, f"{how} the option the talk does not end with the answer"]
        ends.append((asked - first, p[over + 1]))
    (soon, a), (late, b) = ends
    if soon > late / 2:
        out.append(f"the question comes after {soon} passes, and after {late} without the option: the text was not mashed through")
    same = ("flags", "pieces", "game", *PLACE, "hp", "gmode", "foes", "chapter", "step", "rand_calls")
    return out + [f"after the talk {k} is {a[k]}, not {b[k]}" for k in same if a[k] != b[k]]


WAIT, BLINK = 150, (30, 37)     # the original's: the passes a drop lies, and the blink's countdown, which rand() gives (src/main/stage_fx.c)


def drops_last(case):
    """The drops of the route's spray lie twice 150 passes and blink twice the number rand() gave them, the same number as without the option;
    nothing else is another one: every drop falls in the same slot at the same pass, and each pass of the run is the same in all the recorder
    holds until the pass that ends the first original wait, and from there on in all but the memory as a whole (the drops' own records are
    in it), the scratchpad and the pictures. The run it is compared with has none of the row's options that draw only (`case.drawn`), so in a
    row with one of them the pictures say nothing before that pass either (the row's pictures are judged by those options' own entries); the
    rest counts as ever. The drops are read from each run's own trace (`pc_game --drop-trace`, tools/pc/drop_trace.py)."""
    import drop_trace
    run, ref, drawn = case.run, case.without, bool(case.drawn)
    try:
        got, was = (drop_trace.read(r["drops"])[0] for r in (run, ref))
    except (drop_trace.Broken, OSError, KeyError) as e:
        return [f"GAP: a trace of the drops cannot be read: {e}"]
    if not was or not got:
        return [f"GAP: {len(got)} drops with the option, {len(was)} without: nothing shows how long a drop lasts"]
    born = lambda d: (d["slot"], d["from"], d["rest"], d["kind"], d["size"])  # noqa: E731
    if [born(d) for d in got] != [born(d) for d in was]:
        return [f"the drops are other ones than without the option (slot, first pass, pass of rest, kind, size): {[born(d) for d in got][:3]}, not {[born(d) for d in was][:3]}"]
    out = []
    for a, b in zip(got, was):
        if not (b["end"] == "timeout" and b["wait"] == WAIT and BLINK[0] <= (b["first_blink"] or 0) <= BLINK[1] and b["blink"] == b["first_blink"] and not b["still"]):
            out.append(f"GAP: without the option the drop of slot {b['slot']} is not one that ran out its time: {b['end']}, lay {b['wait']}, blinked {b['blink']} "
                       f"(countdown {b['first_blink']}), stood still {b['still']}")
        elif not (a["end"] == "timeout" and a["wait"] == 2 * WAIT and a["first_blink"] == b["first_blink"] and a["blink"] == 2 * b["first_blink"] and not a["still"]):
            out.append(f"the drop of slot {a['slot']}: {a['end']}, lay {a['wait']}, blinked {a['blink']} (countdown {a['first_blink']}); want timeout, {2 * WAIT} and twice "
                       f"the countdown {b['first_blink']} it has without the option")
    ends = [d["wait150"] for d in was if d["wait150"] is not None]
    if not ends:
        return out + ["GAP: without the option no drop came to the end of its wait"]
    first, later = min(ends), False
    if len(run["passes"]) != len(ref["passes"]):
        out.append(f"{len(run['passes'])} passes, not {len(ref['passes'])}")
    for a, b in zip(run["passes"], ref["passes"]):
        past = int(b["pass"]) > first
        off = [k for k in b if a.get(k) != b[k] and not (past and k in ("ram", "pad", "pictures")) and not (drawn and k == "pictures")]
        if off or set(a) != set(b):
            out.append(f"pass {b['pass']} ({'after' if past else 'up to'} pass {first}, which ends the first wait): {', '.join(f'{k} {b[k]} -> {a.get(k)}' for k in off[:4])}")
            return out
        later |= past and a["ram"] != b["ram"]
    if not later:
        out.append(f"the memory is the same on every pass after pass {first}, so no drop's record shows the longer time")
    return out

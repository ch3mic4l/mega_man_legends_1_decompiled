"""Escape on the screens of the game (docs/playing.md): it does what Triangle does in the maps, the menus, the questions Triangle leaves and a high score's name entry (`race`, `raceFE`, `ball`, `ball36`), and never closes the game.

Run in a disposable MJS --game-data checkout after `make` and `make pc`, outside pytest (the judge's own tests: tests/test_escape_game.py):
    .venv/bin/python tests/escape_game.py FOLDER [NAME...]      every place, or those named
    .venv/bin/python tests/escape_game.py FOLDER --random SEED...  a shop with random presses
    .venv/bin/python tests/escape_game.py FOLDER --fault        breaks the checkout's source on purpose: passes when each fault turns its place red
    .venv/bin/python tests/escape_game.py FOLDER --show [NAME...]  only prints the marks: nothing is judged

Each script is played twice: with BACK as Escape, and with BACK as Triangle, which is the original's way back (`words`, `kick` and `mandatory`, in ALONE, with
Escape only). WANT says what each mark must show, written from
the pictures of the Triangle runs; and up to the first mark named start... both runs must be in the same state at every mark, but for one thing: Triangle is
also the special weapon's button, and still down when play goes on it makes an unarmed Mega Man kick, which moves him (place `kick`). Escape must leave him where he stood. The cards are
player_start_game.py's; tests/pc_options_live.c plays the scripts. Exit 0: all passed."""
from concurrent.futures import ThreadPoolExecutor
from functools import cache
from itertools import zip_longest
from pathlib import Path
import fnmatch
import os
import random
import re
import shutil
import subprocess
import sys

import player_start_game as places
import test_options_live as live

sys.path.insert(0, str(places.ROOT))
from tools.glyph_census import walk_archive

K = places.KEYS["on"]
LOAD = places.CONTINUE + "?play .30 =in "
OPEN = places.FIRST + places.SKIP
TALK = LOAD + "{CIR} ?text .20 @8~{SQU}:200 .60 "
SAVE = LOAD + "menu~Return .60 {D} {D} {D} {D} {D} {OK} ?main6 .400 =card "
SCORES = {"race": ("st05_00.msg", 2), "raceFE": ("st05_fe.msg", 2),
          "ball": ("st08_03.msg", 28), "ball36": ("st08_03.msg", 36)}
BANKS = {name: bank for name, (bank, _) in SCORES.items()}
BANKS["mandatory"] = "st06_01.msg"


@cache
def banks():
    """Use the whole message bank, including relative references and the editable cells."""
    found = {}
    for path in sorted((places.ROOT / "extract/us/disc/CDDATA/DAT").glob("*.BIN")):
        for ent in walk_archive(path.read_bytes()):
            key = ent.header.path.lower().replace("\\", "/").split("/")[-1]
            if key in BANKS.values():
                data = ent.payload[:ent.header.size]
                if not 0 < len(data) == ent.header.size <= 65536 or found.setdefault(key, data) != data:
                    raise ValueError(f"invalid or ambiguous bank {key}")
    return found


def build(folder, names):
    if not BANKS.keys() & set(names):
        return live.build(folder)
    banks()
    source = (places.ROOT / "tests/pc_options_live.c").read_text()
    return live.build_game(folder, "#define LIVE_SCORE 1\n" + source, [*live.WRAPS, "Sound_queue_command"])


# name -> (card, script, what each mark shows: `main` the game's state (3 play, 4 START, 5 the Support Car, 6 the card, 7 and 8 the maps), a pattern of the
# commands the five text windows stand at, and + if a text was drawn since the mark before, = if none was)
PLACES = {
    "island": (places.gate, LOAD + "Right_Shift .60 =map BACK .60 =out Right_Shift .60 =again BACK:90 .60 =held Escape .60 =start",
               "map 8 0000000000 = out 3 0000000000 = again 8 0000000000 = held 3 0000000000 = start 4 97* +"),
    "local": (None, OPEN + places.READ.replace("=end", "=said") + "Right_Shift .60 =map BACK .60 =out Escape .60 =start",
              "map 7 0000000000 = out 3 0000000000 = start 4 97* +"),
    "support": (places.car, LOAD + "*support ?main5 .300 =car {D} {OK} .200 =data BACK .200 =back BACK .200 =out Escape .60 =start",
                "car 5 9700000000 + data 5 978d000000 + back 5 9700000000 + out 3 0000000000 + start 4 97* +"),
    # Buy, Item, the list of goods; back three times, and he is out
    "shop": (places.shop, TALK + "=top {OK} .100 =buy {OK} .100 =goods BACK .100 =g1 BACK .100 =g2 BACK .100 =out Escape .60 =start",
             "top 3 00978d8d00 + buy 3 00978d8d00 + goods 3 00978d8b00 + g1 3 00978d8d00 + g2 3 00978d8d00 + out 3 0000000000 + start 4 97* +"),
    "kick": (places.gate, LOAD + "{TRI} .60 =kick", "kick 3 0000000000 ="),
    # a question with the cancel bit: Triangle takes its last answer
    "question": (None, OPEN + "text~{U} =text @8~{SQU}:800 .30 =ask BACK .60 =out Escape .60 =start",
                 "ask 3 9700000000 + out 3 0000000000 + start 4 97* +"),
    # City Hall's compulsory choice stays open through a hold and a tap. Only OK answers it.
    "mandatory": (places.shop, LOAD + "*message:48 .300 =asked {D} .18 =no Escape:47 .50 =held {U} .20 Escape .40 =tap {OK} .80 =ok",
                  "asked 3 9700000000 + no 3 9700000000 = held 3 9700000000 = tap 3 9700000000 = ok 3 0000000000 +"),
    "save": (places.gate, SAVE + "BACK .200 =out Escape .200 =start", "card 6 9595970000 + out 3 0000000000 + start 4 97* +"),
    "save2": (places.gate, SAVE + "{OK} .400 =slot BACK .200 =s0 {OK} .400 =f0 {OK} .400 =over BACK .200 =s1 BACK .200 =s2 BACK .200 =out",
              "card 6 9595970000 + slot 6 9595d9* + s0 6 9595970000 + f0 6 9595d9* + over 6 9595959700 + s1 6 9595d9* + s2 6 9595970000 + out 3 0000000000 +"),
    # a page of text is no menu: Escape turns none, OK does (Triangle does too, so there is no second run)
    "words": (places.shop, TALK + "=top {OK} .100 {OK} .100 =goods {OK} .100 =poor Escape .100 =w0 Escape:90 .60 =w1 {OK} .100 =w2",
              "poor 3 00958d9f00 + w0 3 00958d9f00 = w1 3 00958d9f00 = w2 3 00978d8b00 +"),
}
for place, (_, entry) in SCORES.items():
    # Vary the pauses in both twins identically, including the delay before the second Back.
    rng = random.Random(830 + entry)
    presses = ["{U}", "{OK}", "{D}", "=second", "BACK", "=back", "BACK", "=edge", "{OK}", "{OK}", "{U}", "{OK}", "=saved"]
    edit = " ".join(p if p.startswith("=") else f"{p} .{rng.randrange(9, 23)}" for p in presses)
    PLACES[place] = (places.shop, LOAD + f"*score:{entry} .300 =ready " + edit + " .30",
                     "ready 3 ce* + second 3 ce* = back 3 ce* = edge 3 ce* = saved 3 * +")
ALONE = ("words", "kick", "mandatory")
SHOWN = ("main", "ops", "leaves", "card", "act", "x", "z", "text", "moves")
SOURCE = "src/pc/features/start_menu_save.c"
RANGE = "Game_work[0] >= START_MENU && Game_work[0] <= ISLAND_MAP"
FAULTS = {      # name -> (the place that must turn red, the source's text, its replacement)
    "no backspace": ("race", "op == NAME_ENTRY || ", ""),
    "nothing on the island map": ("island", RANGE, "Game_work[0] >= START_MENU && Game_work[0] < ISLAND_MAP"),
    "nothing on the local map": ("local", RANGE, f"{RANGE} && Game_work[0] != 7"),
    "nothing in the Support Car": ("support", RANGE, f"{RANGE} && Game_work[0] != 5"),
    "nothing on the card screens": ("save", RANGE, f"{RANGE} && Game_work[0] != 6"),
    "nothing in the list of goods": ("shop", "(CANCEL | SCROLLS)", "CANCEL"),
    "nothing at a shop's choices": ("shop", "(CANCEL | SCROLLS)", "SCROLLS"),
    "START over a shop": ("shop", "if (menu_goes_back()) return 0x1000;", "if (menu_goes_back()) return 8;"),
    "a question is not left": ("question", "if (menu_goes_back()) return 0x1000;", "if (menu_goes_back()) return Moji_work[1].flags >> 31 ? 0x1000 : 0;"),
    "a page of text is turned": ("words", "if (menu_goes_back()) return 0x1000;", "if (menu_goes_back() || Moji_work[1].flags >> 31) return 0x1000;"),
}


def dice(seed):
    """A shop with random presses; whenever he is out of it he walks up to the counter and talks again."""
    rng, s = random.Random(5000 + seed), TALK + "=r0 "
    for n in range(1, 41):
        press = rng.choice(("{U}", "{D}", "{OK}", "{OK}", "BACK", "BACK:30"))
        s += f"{press} .60 @8~{{SQU}}:40 .20 =r{n} text~{{U}},{{CIR}} .20 @8~{{SQU}}:120 .20 =t{n} "
    return places.shop, s, ""


def play(folder, program, name, place, card, back):
    home = folder / f"{name}-{back}"
    home.mkdir(parents=True)
    options = []
    if card is not None:
        shutil.copy(card, home / "card.mcd")
        options = ["--card1", str(home / "card.mcd")]
    script = place[1]
    if name in SCORES:
        # menu_sample injects Escape directly. Triangle waits for the next pad refresh.
        # A .0 word takes one pass. Keep both the sample and the following marks aligned.
        script = script.replace("BACK", ".0 BACK" if back == "escape" else "BACK .0")
    script = script.replace("BACK", K["TRI"] if back == "triangle" else "Escape").format(**K)
    env = {}
    if name in BANKS:
        bank = home / "score.msg"
        bank.write_bytes(banks()[BANKS[name]])
        env["LIVE_BANK"] = str(bank)
    # The harness's *score loader opens any stage message. Keep the score oracle specific to name entry.
    run = live.play(program, home, script.replace("*message:", "*score:"), *options, new=True, timeout=1500, more=env)
    run.script, run.same_card = script, card is None or (home / "card.mcd").read_bytes() == card.read_bytes()
    return run


def table(text):
    words = text.split()
    return [tuple(words[i:i + 4]) for i in range(0, len(words), 4)]


def score_errors(run):
    """Fixed glyph indices from Up, advance, Down (wrap), Back twice, advance twice, Up, commit."""
    expected = {"ready": "0 0 000000", "second": "1 36 013600", "back": "0 1 013600", "edge": "0 1 013600"}
    lines = run.text.splitlines()
    trace = [line for line in lines if line.startswith("score ")]
    first = int(run.marks["ready"]["pass"]) - 1
    last = int(run.marks["end"]["pass"]) - 1
    frames = [line.split() for line in trace]
    if first >= last or not frames or any(len(f) != 7 for f in frames) or [f[1] for f in frames] != [str(i) for i in range(first - 301, last + 1)]:
        return [f"incomplete score trace: {trace[:1]} .. {trace[-1:]}, ready {first}, end {last}"]
    for mark in (*expected, "saved", "end"):
        f = frames[int(run.marks[mark]["pass"]) - 1 - int(frames[0][1])]
        want = expected.get(mark, "-1 -1 -")
        if f[2] != "3" or " ".join(f[3:6]) != want or f[6] != ("-1" * 6 if mark in expected else "013601-1-1-1"):
            return [f"{mark}: wanted {want} and {'untouched record' if mark in expected else 'stored 013601'}, got {f}"]
    cues = [line for line in run.text.split("mark ready ", 1)[1].splitlines() if line.startswith("cue ")]
    if cues != [f"cue 8{i} 1 0" for i in "121332212"]:
        return [f"wrong name sounds {cues}"]
    return []


def judge(want, run, twin=None):
    """What is wrong with a run, and with it beside its twin."""
    bad = []
    for who, r in (("Escape", run), ("Triangle", twin)):
        if r is None:
            continue
        order = re.findall(r"(?<= )=(\w+)", " " + r.script)
        missing = [m for m in [*order, "end"] if m not in r.marks]
        if r.code or missing or "window closed" in r.text:
            bad.append(f"{who}: exit {r.code}, no mark {missing}{', the window was closed' if 'window closed' in r.text else ''}: it shows nothing {r.errors[-300:]}")
            continue
        if not r.same_card:
            bad.append(f"{who}: the card was written")
        if "*score:" in r.script:
            bad.extend(f"{who}: {error}" for error in score_errors(r))
        for name, main, ops, moved in table(want):
            m, before = r.marks[name], r.marks[order[order.index(name) - 1]]
            if m["main"] != main or not fnmatch.fnmatchcase(m["ops"], ops) or (m["moves"] != before["moves"]) != (moved == "+"):
                bad.append(f"{who}: at {name} state {m['main']}, windows {m['ops']}, texts {before['moves']} -> {m['moves']}; wanted {main} {ops} {moved}")
    if twin is not None and not bad:
        if "*score:" in run.script:
            def trace(r):
                return (line for line in r.text.splitlines() if line.startswith(("score ", "cue ")))
            for i, (a, b) in enumerate(zip_longest(trace(run), trace(twin))):
                if a != b:
                    bad.append(f"first name difference at sample {i}: {a} vs {b}")
                    break
        stood = ""
        for name in re.findall(r"(?<= )=(\w+)", " " + run.script):
            if name.startswith("start"):
                break
            mine, other, last = run.marks[name], twin.marks[name], run.marks.get(stood, {})
            kept = all(mine[k] == last.get(k) for k in "xz") and mine["main"] == "3"
            unlike = [f"{k} {mine[k]}, with Triangle {other[k]}" for k in SHOWN if mine[k] != other[k] and not (k in "xz" and kept)]
            if unlike:
                bad.append(f"at {name}: {'; '.join(unlike)}")
                break
            stood = name
    return bad


def show(name, run):
    print(f"  {name}: exit {run.code}, card {'unchanged' if run.same_card else 'CHANGED'}")
    for mark, m in run.marks.items():
        print("   ", mark, *(f"{k}={m[k]}" for k in SHOWN))


def cards(pool, folder, wanted):
    makers = list({make for make in wanted if make is not None})
    return {None: None, **dict(zip(makers, pool.map(lambda make: make(folder), makers)))}


def main(folder, *args):
    folder = Path(folder).resolve()
    folder.mkdir(parents=True, exist_ok=True)
    mode = args[0] if args and args[0].startswith("--") else ""
    names = args[1:] if mode else args
    if mode not in ("", "--random", "--fault", "--show") or (mode == "--random") > bool(names) or mode == "--fault" and names:
        raise SystemExit(__doc__)
    if mode == "--fault":
        return faults(folder)
    chosen = {f"random{n}": dice(int(n)) for n in names} if mode == "--random" else {n: PLACES[n] for n in names or PLACES}
    program, bad = build(folder, chosen), 0
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        made = cards(pool, folder, [p[0] for p in chosen.values()])
        runs = {(n, back): pool.submit(play, folder, program, n, p, made[p[0]], back) for n, p in chosen.items() for back in ("escape", "triangle")
                if back == "escape" or n not in ALONE}
        for n, p in chosen.items():
            run, twin = runs[n, "escape"].result(), runs[n, "triangle"].result() if n not in ALONE else None
            if mode == "--show":
                show(n, run)
                continue
            wrong = judge(p[2], run, twin)
            print(f"{n} {'FAIL ' + ' | '.join(wrong) if wrong else 'PASS'}: {len(run.marks)} marks{'' if twin is None else ', each as with Triangle'}", flush=True)
            if wrong:
                bad = 1
                show(n + " Escape", run)
                if twin is not None:
                    show(n + " Triangle", twin)
            elif mode == "--random":
                print(f"  {n}: Escape or Triangle left {sum(m['main'] == '3' and m['text'] == '0' for k, m in run.marks.items() if k[0] == 'r')} times; "
                      f"lists seen {sorted({m['ops'] for m in run.marks.values()})}")
    return bad


def faults(folder):
    """Each fault turns its place red; without one every place is green (the run without --fault says so)."""
    path = places.ROOT / SOURCE
    source, programs = path.read_text(), {}
    try:
        for i, (name, (place, site, change)) in enumerate(FAULTS.items()):
            if source.count(site) != 1:
                raise RuntimeError(f"fault {name}: {source.count(site)} sites of {site!r}")
            path.write_text(source.replace(site, change))
            made = subprocess.run(["make", "pc", f"PC_JOBS={os.environ.get('MJS_CPUS', 4)}"], cwd=places.ROOT, capture_output=True, text=True)
            if made.returncode:
                raise RuntimeError(f"fault {name} does not build: {(made.stdout + made.stderr)[-1500:]}")
            (folder / f"fault{i}").mkdir()
            programs[name] = folder / f"fault{i}", build(folder / f"fault{i}", [place])
    finally:
        path.write_text(source)
    bad = 0
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        made = cards(pool, folder, [PLACES[case][0] for case, _, _ in FAULTS.values()])
        runs = {name: pool.submit(play, *programs[name], case, PLACES[case], made[PLACES[case][0]], "escape") for name, (case, _, _) in FAULTS.items()}
        for name, (case, _, _) in FAULTS.items():
            wrong = judge(PLACES[case][2], runs[name].result())
            told = [w for w in wrong if "it shows nothing" not in w]        # a run that did not end is no red
            print(f"fault {name} ({case}): {'RED: ' + told[0] if told else 'the check stayed GREEN ' + ' | '.join(wrong)}", flush=True)
            bad |= not told
    return bad


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))

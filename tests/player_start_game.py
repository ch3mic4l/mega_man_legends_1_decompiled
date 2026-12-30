"""What a new player meets with the defaults of a player's start: scheme 2.0, Fix flicker and the Game options on, together (docs/pc-port/option-table.md, "Option table").

Run in an MJS game-data job after `make` and `make pc`, outside pytest: .venv/bin/python tests/player_start_game.py FOLDER [NAME...]
Developer runs of kept press files make the cards: each is the save of the moment before a talk, a shop or a fight. Then tests/pc_options_live.c plays the
script of each place twice from a settings folder of its own: without settings (a new player) and with 1.0's. A script's part in [[ ]] is for the new
player alone (there is no Save in START without the option).
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import shutil
import subprocess
import sys
from threading import Lock

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import test_options_live as live

ROOT = live.ROOT
CARDS = ROOT / "build/pc/cards"
CITY = "card-cityhall-unforged-heal"
CITY_LOCK = Lock()
DEV = ["build/pc/pc_game", "--chd", str(live.DISC), "--no-audio", "--no-card2"]


def dev(*args):
    subprocess.run([*DEV, *map(str, args)], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)


def states(log):
    for line in log.read_text().splitlines():
        if line.startswith("S "):
            yield {k: int(v) for k, v in re.findall(r"(\w+)=(-?\d+)(?= |$)", line)}


def before(folder, name, press, frames, found, card=None, back=0):
    """The save of the route `press` at the first pass that `found` knows, `back` passes earlier."""
    start = ["--press-file", press, *(["--card1", card, "--card1-scratch"] if card else ["--no-card1"])]
    log = folder / f"{name}.jev"
    dev(*start, "--frames", frames, "--jev-log", log, "--jev-step", 1)
    at = next(s["pass"] for s in states(log) if found(s)) - back
    (CARDS / f"start-{name}.mcd").unlink(missing_ok=True)
    dev("--press-file", press, "--frames", frames, "--save-at", f"pass:{at}", 0, "--save-card", f"start-{name}.mcd", *(["--save-card-from", card] if card else []))
    print("card", name, "at pass", at, flush=True)
    return CARDS / f"start-{name}.mcd"


def city_card(folder):
    """The card of the city's milestone, made once: two places start from it."""
    with CITY_LOCK:
        if (folder / "city.mcd").exists():
            return folder / "city.mcd"
        made = make_city_card(folder)
        shutil.copy(made, folder / "city.mcd")
        return folder / "city.mcd"


def make_city_card(folder):
    rows = {r["id"]: r for r in yaml.safe_load((ROOT / "config/release_milestones.yaml").read_text())["milestones"]}
    chain, name = [], CITY
    while name != "new_game":
        chain.append(rows[name])
        name = rows[name].get("start", "new_game")
    config = folder / "chain.yaml"
    config.write_text(yaml.safe_dump({"version": 1, "milestones": chain[::-1]}))
    subprocess.run([sys.executable, "tools/pc/release_check.py", "--no-build", "--jobs", "2", "--chd", live.DISC, "--config", config], cwd=ROOT, check=True,
                   stdout=subprocess.DEVNULL)
    return max(CARDS.glob(f"release-*-{CITY}.mcd"), key=lambda p: p.stat().st_mtime)


def gate(folder):
    press = "config/pc_play_citygate.press"
    return before(folder, "gate", press, 32030, lambda s: s["pass"] > 31900 and s["area"] == 2 and s["msg"], back=8)


def shop(folder):
    return before(folder, "shop", "config/pc_play_road_stage10_shop.press", 8400, lambda s: s["pass"] > 5230 and s["gmode"] == 3 and s["area"] != 0 and s["msg"],
                  city_card(folder), back=8)


def car(folder):
    dev("--press-file", "config/pc_play_citygate.press", "--frames", 26800, "--save-at", "pass:26716", 0, "--save-card", "start-car.mcd",
        "--save-entry", 1, "--save-pos", "-3306,-1,1664,1024", "--save-car", "3,1") if not (CARDS / "start-car.mcd").exists() else None
    return CARDS / "start-car.mcd"


def door(folder):
    """In front of the first door into another stage on the way to the shop: Circle opens it."""
    return before(folder, "door", "config/pc_play_road_stage10_shop.press", 6000, lambda s: s["pass"] > 5230 and s["stage"] == 6 and s["gmode"] == 1,
                  city_card(folder), back=61)


def boss(folder):
    if not (CARDS / "arena.mcd").exists():
        dev("--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", 8100, "--save-at", "pass:8000", 0, "--save-card",
            "arena-seed.mcd", "--save-stage", 26, "--save-entry", 2, "--save-pos", "0,-1,-3072,0")
        subprocess.run([sys.executable, "tools/pc/story_card.py", CARDS / "arena-seed.mcd", CARDS / "arena.mcd", "--chapter", "8"], cwd=ROOT, check=True)
    return before(folder, "boss", "config/pc_play_seg_maingate.press", 9900, lambda s: s["area"] == 15 and s["gmode"] == 3, CARDS / "arena.mcd", back=-4)


# K: the keys of OK, Triangle, Circle, Square, up, down, left, right, L2, R2 in the two schemes
KEYS = {"on": dict(OK="Space", TRI="E", CIR="Left_Shift", SQU="F", U="W", D="S", L="A", R="D", L2="Q", R2="2", LEAVE="*away:1500 .30 =focus"),
        "off": dict(OK="Z", TRI="S", CIR="X", SQU="A", U="Up", D="Down", L="Left", R="Right", L2="1", R2="2", LEAVE="*blur .30 =blur *focus .30 =focus")}      # LEAVE: Pause in background is on for a new player, off with 1.0's settings
CONTINUE = "title~Return .30 {D} .10 {OK} .300 {OK} .200 {OK} .200 {OK} ?main3 "
FIRST = "title~Return .30 Return ?game scene~{OK} .60 "       # New Game, in its first scene
SKIP = "Return .30 {OK}:120 .10 ?free "
SAVE = "[[ menu~Return .60 =start !start {D} {D} {D} {D} {D} {OK} ?main6 .400 =card !card {OK} .400 {OK} .400 =slot !slot {OK} .400 {OK} .600 =saved !saved " \
       "{D} .60 {D} .60 {OK} ?play .30 =back !back ]] "
COPIED = "[keyboard]\ntriangle=W\nr1=E\n[mouse]\ncross=left\n"      # a 1.0 player's own: two keys and a mouse button that 2.0 uses for something else
READ = "text~{U} =text !text @8~{SQU}:800 .30 =ask !ask {R} .20 {OK} .60 =end !end ?play "     # the first text, mashed up to its question; No
PLACES = {      # name -> (card, on's way through the opening scene or None, script)
    "gate": (gate, CONTINUE + "?play .30 =in !in {CIR} ?text .20 =talk !talk %play~{SQU} .20 =end !end {CIR} ?text %play~{OK} .20 =end2 {CIR} ?text %play~{TRI} .20 =end3 "
                   "{CIR} ?text %play~{CIR} .20 =end4 *down *up menu~Return .30 =start !start play~Return .20 =out"),
    "shop": (shop, CONTINUE + "?play .30 =in !in {CIR} ?text .20 =talk !talk @8~{SQU}:200 =a !a .60 =b !b {OK} .60 =c !c @8~{SQU}:160 .60 =d !d {OK} .60 =e !e {TRI} .60 =f !f {TRI} .60 =g !g"),
    "car": (car, CONTINUE + "?play .30 =in !in *support ?main5 .300 =car !car {OK} .200 =c1 !c1 {OK} .200 =c2 !c2 {TRI} .60 =c3 !c3"),
    "boss": (boss, CONTINUE + ".60 =in !in .200 =scene !scene Return .30 =prompt !prompt {OK}:120 .60 =fight !fight +Return .8 - .60 =start !start "
                   "{D} {D} {D} {D} {D} {OK} .60 =save !save Return .60 =out !out"),
    # After openskip20a, Start in the opening (00/01) skips at once with no skip prompt (non-opening scenes like "boss" still show it).
    "ruin": (None, FIRST + "@8~{OK}:200 =mashed !mashed +{OK} .10 +{OK}+Return .10 =held !held .60 =held2 !held2 - .20 =let !let {OK}:120 .60 =skipped !skipped ?free "
                   + READ + "+{U} .15 =w0 +{U}+{SQU} .20 =w1 - .30 {OK}:2 =jump !jump .60 "
                   "+{L} .3 +{L}+{CIR} .12 =quick !quick - .40 +{L2}+{R2} .20 =lock !lock - .40 {TRI} .10 =special .60 " + SAVE),
    "over": (None, FIRST + SKIP + READ + SAVE + "+{U} .60 - text~{U},{D} .240 {OK} .60 @8~{OK}:200 main9~{OK} .260 =over !over title~Return .30 =title !title [[ {D} .10 {OK} .300 =list !list {OK} .200 {OK} .200 {OK} ?main3 ?play .60 =cont !cont "
                   "menu~Return .60 =start2 !start2 ]]"),
    "pages": (gate, CONTINUE + "?play .30 menu~Return .60 =top !top {OK} .60 =items !items {TRI} .60 {D} {OK} .60 =special !special {TRI} .60 {D} {D} {OK} .60 =parts !parts "
                    "{TRI} .60 {D} {D} {D} {OK} .60 =weapons !weapons {TRI} .60 {D} {D} {D} {D} {OK} ?options .30 =general !general 2 .30 =controls !controls 2 .30 =graphics !graphics 2 .30 =game !game {TRI} ?menu .30 "
                    "play~Return .30 =play !play {LEAVE}"),
    "copied": (gate, CONTINUE + "?play .30 +W .3 =W - .20 +E .3 =E - .20 +4 .3 =4 - .20 *down .3 =left *up .30 menu~Return .60 {D} {D} {D} {D} {OK} ?options .30 2 .30 =controls !controls"),
    "door": (door, CONTINUE + "?play .30 =in !in {CIR} ?main1 =gone ?play .30 =there !there +{U} .40 =walked - .20 menu~Return .60 =start !start play~Return .30 =play !play"),
    "demo": (None, ".300 =d0 !d0 .600 =d1 !d1 .2000 =d2 !d2 .1000 =d3 !d3 .600 =d4 !d4 .1000 =d5 !d5 .1000 =d6 !d6 title~Return .30 =menu !menu .60 {LEAVE}"),
    # scheme 2.0's own devices: only for the new player
    "mouse": (None, FIRST + "*look:50,0 .3 " + SKIP + READ + "=m0 *look:200,0 .6 =m1 *look:0,60 .6 =m2 *down .4 =fire .30 *up .30 +W .15 =w0 *down .20 =w1 *up - .30 "
                    "menu~Return .60 =start !start *look:100,0 .5 =look play~Return .30 =end"),
    # After openskip20a, Start in the opening (00/01) skips at once; the =prompt mark name stays for script compatibility.
    "pad": (None, "*pad .30 title~Return .30 =menu !menu Return ?game scene~Z .60 Return .30 =prompt !prompt Z:120 .10 ?free text~Up =text @8~A:800 .30 =ask !ask Right .20 Z .60 "
                  "?play =p0 *stick:20000,0 .8 =p1 *stick:0,-20000 .8 =p2 *stick:0,0 .10 A .20 =fire +Up .15 =w0 +Up+A .20 =w1 - .20 menu~Return .60 =start !start "
                  "Down Down Down Down Z ?options .30 =opts !opts 2 .30 =controls !controls S ?menu .20 play~Return .30 =end *unplug .30 =gone +W .20 =k1 - .10 *look:50,0 .5 =k2"),
}
ONLY_NEW = ("copied", "mouse", "pad")


def one(job):
    folder, program, name, mode, card = job
    home, new = folder / f"{name}-{mode}", mode == "on"
    home.mkdir(parents=True)
    options = []
    if card is not None:
        shutil.copy(card, home / "card.mcd")
        options = ["--card1", str(home / "card.mcd")]
    if name == "copied":
        (home / "config/mml-pc").mkdir(parents=True)
        (home / "config/mml-pc/config.ini").write_text(COPIED)
    script = re.sub(r"\[\[(.*?)\]\]", r"\1" if new else "", PLACES[name][1].format(**KEYS[mode]))
    shots = folder / f"shots-{name}-{mode}"
    run = live.play(program, home, script, *options, shots=shots, new=new, timeout=1500)
    return name, mode, run, faults(run, script, shots)


def faults(run, script, shots):
    """What a run did not do of its script: a run that got stuck or lost a mark or a picture shows nothing about its place."""
    marks = set(re.findall(r"(?<= )=(\w+)", " " + script)) - set(run.marks)
    pictures = {n for n in re.findall(r"(?<= )!(\w+)", " " + script) if not (shots / f"{n}.png").is_file()}
    gone = live.away(run)
    return [*([f"exit {run.code}"] if run.code else []), *(f"no mark {m}" for m in sorted(marks)), *(f"no picture {p}" for p in sorted(pictures)),
            *([f"{script.count('*away:')} times away, {len(gone)} told"] if script.count("*away:") != len(gone) else []),
            *(f"away: {live.went_on(line)}" for line in gone if live.went_on(line))]


def main(folder, *names):
    folder = Path(folder).resolve()
    folder.mkdir(parents=True, exist_ok=True)
    program = live.build(folder)
    names = names or list(PLACES)
    with ThreadPoolExecutor(3) as pool:
        makers = list({PLACES[n][0] for n in names} - {None})        # one card for all the places it is for
        made = dict(zip(makers, pool.map(lambda make: make(folder), makers)))
        cards = {n: made.get(PLACES[n][0]) for n in names}
        bad = []
        for name, mode, run, wrong in pool.map(one, [(folder, program, n, mode, cards[n]) for n in names for mode in KEYS if mode == "on" or n not in ONLY_NEW]):
            print(f"== {name} {mode}: {'; '.join(wrong) or 'ok'}")
            bad += [f"{name} {mode}: {w}" for w in wrong]
            (folder / f"{name}-{mode}.txt").write_text(run.text + run.errors)
            print("\n".join(line for line in run.text.splitlines() if re.match(r"mark|state|stuck|away|pc_game: fast", line)))
            print("\n".join(line for line in run.errors.splitlines() if "START world" not in line)[-600:], flush=True)
    if bad:
        sys.exit("player_start_game: NOT DONE: " + ", ".join(bad))
    print("player_start_game: every place played to its end", flush=True)


if __name__ == "__main__":
    main(*sys.argv[1:])

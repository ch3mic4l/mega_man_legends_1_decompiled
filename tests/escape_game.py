"""Escape on the screens of the game (docs/playing.md): it does what Triangle does there, answers no question and never closes the game.

Run in an MJS game-data job after `make` and `make pc`, outside pytest: .venv/bin/python tests/escape_game.py FOLDER [NAME...]
The cards are player_start_game.py's. tests/pc_options_live.c plays each script; the marks say which screen he is on.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os
import re
import shutil
import sys

import player_start_game as places
import test_options_live as live

K = places.KEYS["on"]
LOAD = places.CONTINUE + "?play .30 =in "
OPEN = places.FIRST + places.SKIP
SHOP = LOAD + "{CIR} ?text .20 @8~{SQU}:200 .60 =talk "
SAVE = LOAD + "menu~Return .60 {D} {D} {D} {D} {D} {OK} ?main6 .400 =card "
PLACES = {      # name -> (card, script)
    "island": (places.gate, LOAD + "Right_Shift .60 =map Escape .60 =out Right_Shift .60 =again Escape:90 .60 =held"),
    "local": (None, OPEN + places.READ + "Right_Shift .60 =map Escape .60 =out"),
    "support": (places.car, LOAD + "*support ?main5 .300 =car {OK} .200 =c1 {OK} .200 =c2 Escape .60 =c3 Escape .60 =c4 Escape .60 =c5"),
    "shop": (places.shop, SHOP + "Escape .60 =s0 {OK} .60 =s1 Escape .60 =s2 {OK} .60 =s3 @8~{SQU}:160 .60 =s4 {OK} .60 =s5 Escape .60 =s6 Escape .60 =s7 Escape .60 =s8"),
    "question": (None, OPEN + "text~{U} =text Escape .30 =t0 @8~{SQU}:800 .30 =ask Escape .60 =a0 Escape:90 .60 =a1"),
    "save": (places.gate, SAVE + "Escape .200 =e0 Escape .200 =e1 Escape .200 =e2"),
    "save2": (places.gate, SAVE + "{OK} .400 =slot Escape .200 =e0 {OK} .400 =f0 {OK} .400 =f1 Escape .200 =e1 Escape .200 =e2 Escape .200 =e3 Escape .200 =e4"),
}
SHOWN = ("main", "ops", "leaves", "card", "act", "x", "z", "text", "moves")


def one(job):
    folder, program, name, card = job
    home = folder / name
    home.mkdir(parents=True)
    options = []
    if card is not None:
        shutil.copy(card, home / "card.mcd")
        options = ["--card1", str(home / "card.mcd")]
    script = PLACES[name][1].format(**K)
    run = live.play(program, home, script, *options, shots=folder / f"shots-{name}", new=True, timeout=1500)
    same = card is None or (home / "card.mcd").read_bytes() == card.read_bytes()
    return name, run, same


def main(folder, *names):
    folder = Path(folder).resolve()
    folder.mkdir(parents=True, exist_ok=True)
    program = live.build(folder)
    names = names or list(PLACES)
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        makers = list({PLACES[n][0] for n in names} - {None})
        made = dict(zip(makers, pool.map(lambda make: make(folder), makers)))
        for name, run, same in pool.map(one, [(folder, program, n, made.get(PLACES[n][0])) for n in names]):
            print(f"== {name}: exit {run.code}, card {'unchanged' if same else 'CHANGED'}{', CLOSED' if 'window closed' in run.text else ''}")
            for line in run.text.splitlines():
                m = re.match(r"(mark|state|stuck) (\S+) ", line)
                if m:
                    fields = dict(re.findall(r"(\w+)=(\S+)", line))
                    print("  ", m[1], m[2], *(f"{k}={fields.get(k)}" for k in SHOWN))
            if run.code:
                print(run.errors[-600:])
            sys.stdout.flush()


if __name__ == "__main__":
    main(*sys.argv[1:])

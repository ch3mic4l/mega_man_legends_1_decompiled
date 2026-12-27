"""The launcher's labels in the real game, for an MJS game-data job, outside pytest (`.venv/bin/python tests/bindings_game.py`).

For each settings file the launcher's Controls page (pc_launcher_demo --bindings) says which key each button has. Those keys are pressed in the
running game's window as SDL key events: the title's Start and New Game, a walk, START and back, in both control schemes: 2.0 as a new player
has it, with no word in the settings, and 1.0 chosen there. The pads the game was shown must be the buttons
the keys stand for, and the twin, a run with no settings and the keys of KEYS (written down here, from docs/playing.md's defaults) at the same
passes, must have the same state and position on every pass. (No press script as the twin: its pads are there at the first vertical blank of a
pass, a key's at the second.)

Needs build/pc/pc_game, build/pc/pc_launcher_demo, the disc and gdb, which sends the events and reads the state (this file is its script too).
"""
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import original

DISC = "disks/us/MEGAMAN_LEGENDS.chd"
BITS = {name: 1 << i for i, name in enumerate(
    "SELECT L3 R3 START UP RIGHT DOWN LEFT L2 R2 L1 R1 TRIANGLE CIRCLE CROSS SQUARE".split())}
WALK, MENU, END = 740, 800, 960
KEYS = {"2.0": {"START": "Return", "CROSS": "Space", "CIRCLE": "Left Shift", "UP": "W"},
        "1.0": {"START": "Return", "CROSS": "Z", "CIRCLE": "X", "UP": "Up"}}
CHOSEN = {"2.0": "", "1.0": "[options]\ncontrols.scheme=1.0\n"}
# the recorded way counts passes: the game's own options as they were
GAME_OPTIONS = original.options(renderer="original")[2:]       # the scheme is the first
SETTINGS = {
    "one-key-given": "[keyboard]\ncross=X\nstart=Tab\nup=I\n",                                   # Circle has no line: it gets Cross's key
    "one-key-twice": "[keyboard]\ncross=K\nsquare=K\ncircle=nothing-like-it\nup=Up\n[mouse]\nl2=none-such\n",
}


def schedule():
    """[(pass, buttons, passes held)]: the recorded way from the title into the first ruin, a run forwards, START opened and closed."""
    rows = []
    for line in Path("config/pc_play_area2.press").read_text().splitlines():
        if line.startswith("pass:"):
            moment, press = line.split()
            buttons, hold = press.split(",")
            if int(moment[5:]) < WALK:
                rows.append((int(moment[5:]), buttons.split("+"), int(hold)))
    return rows + [(WALK, ["UP", "CIRCLE"], 18), (MENU, ["START"], 6), (MENU + 100, ["START"], 6)]


def labels(settings):
    """{button: its first key} as the launcher's page draws them."""
    out = subprocess.run(["build/pc/pc_launcher_demo", "--bindings", settings], check=True, capture_output=True, text=True).stdout
    keys = {}
    for line in out.splitlines():
        if line.startswith("keyboard."):
            button, text = line[9:].split("=", 1)
            keys[button.upper()] = text.split(", ")[0]
    assert keys.keys() == BITS.keys(), keys
    return keys


def game(work, name, settings, args, keys):
    """One run under gdb: (the pads the game was shown [(pass, mask)], {pass: (main state, sub state, x, y, z)})."""
    home = work / name
    (home / "mml-pc").mkdir(parents=True)
    (home / "mml-pc/config-2.0.ini").write_text(settings)
    log, plan = home / "pads.jev", home / "plan.json"
    plan.write_text(json.dumps(dict(keys=keys, states=str(home / "states.json"))))
    command = original.checked(["build/pc/pc_game", "--play", "--chd", DISC, "--no-audio", "--no-card1", "--no-card2", "--frames", str(END),
                                "--jev-log", str(log), "--jev-record", *GAME_OPTIONS, *args])
    env = {**os.environ, "XDG_CONFIG_HOME": str(home), "XDG_DATA_HOME": str(home), "SDL_VIDEODRIVER": "dummy", "SDL_RENDER_DRIVER": "software",
           "BINDINGS_GAME_PLAN": str(plan)}
    p = subprocess.run(["gdb-multiarch", "-nx", "-batch", "-x", __file__, "--args", *command], env=env, capture_output=True, text=True, timeout=600)
    assert p.returncode == 0 and log.is_file(), (name, p.returncode, p.stdout[-3000:], p.stderr[-3000:])
    states = {int(k): tuple(v) for k, v in json.loads((home / "states.json").read_text()).items()}
    assert len(states) >= END - 2, (name, len(states), p.stdout[-3000:])
    pads = [(int(line.split()[1]), int(line.split()[2], 16)) for line in log.read_text().splitlines() if line.startswith("pad ")]
    return pads, states


def held(pads):
    """[(pass, mask, passes held)] of the mask's changes."""
    return [(at, mask, next_at - at) for (at, mask), (next_at, _) in zip(pads, pads[1:] + [(END, 0)]) if mask]


def events(keys):
    """The schedule as key events [(pass, key, down)]."""
    return sorted((at + (0 if down else hold), keys[button], down) for at, buttons, hold in schedule() for button in buttons for down in (1, 0))


def faults_of(pads, states):
    """What the pads shown and the way walked do not hold: [] or the texts."""
    shown, faults = held(pads), []
    masks = [sum(BITS[b] for b in buttons) for _, buttons, _ in schedule()]
    if [mask for _, mask, _ in shown] != masks:
        faults.append(f"buttons shown to the game {[hex(m) for _, m, _ in shown]}, pressed {[hex(m) for m in masks]}")
    walk = {states[p][2:] for p in range(WALK, MENU)}
    menu = {states[p][0] for p in range(MENU, MENU + 100)}
    if states[WALK][0] != 3 or len(walk) < 10 or 4 not in menu or states[END - 2][0] != 3:
        faults.append(f"not where the route goes: state {states[WALK][0]}, {len(walk)} places, START {menu}, end {states[END - 2][0]}")
    return faults


def compare(work, name, settings, keys, twin):
    """What does not hold when `keys` ({button: key}) are pressed, against the twin's (pads, states)."""
    pads, states = game(work, name, settings, ["--no-launcher", "--window"], events(keys))
    faults = faults_of(pads, states)
    if held(pads) != held(twin[0]):
        faults.append(f"the twin's pads differ: {held(twin[0])} and {held(pads)}")
    if states.keys() != twin[1].keys():
        faults.append(f"{len(states)} passes, the twin {len(twin[1])}")
    different = [p for p in sorted(states.keys() & twin[1].keys()) if states[p] != twin[1][p]]
    if different:
        faults.append(f"{len(different)} passes differ from the twin, first {different[0]}: {states[different[0]]} and {twin[1][different[0]]}")
    print(name, "keys", {b: keys[b] for b in KEYS["1.0"]}, "presses", len(held(pads)), "passes equal to the twin",
          len(states.keys() & twin[1].keys()) - len(different), "of", len(states), flush=True)
    return faults


def main():
    bad = 0
    with tempfile.TemporaryDirectory(dir="build") as folder:
        for scheme, defaults in KEYS.items():
            work = Path(folder).resolve() / scheme
            work.mkdir()

            def file(name, settings):
                path = work / (name + ".ini")
                path.write_text(settings + CHOSEN[scheme])
                return path

            page = labels(file("none", ""))
            twin = game(work, "twin", CHOSEN[scheme], ["--no-launcher", "--window"], events(defaults))
            faults = faults_of(*twin) + [f"without settings the page shows {page[b]} for {b}, not {k}" for b, k in defaults.items() if page[b] != k]
            print(f"{scheme} twin: presses", held(twin[0]), "passes", len(twin[1]), "places", len({s[2:] for s in twin[1].values()}), flush=True)
            for fault in faults:
                print("FAIL", scheme, "twin", fault)
                bad = 1
            for name, settings in SETTINGS.items():
                path = file(name, settings)
                for fault in compare(work, name, path.read_text(), labels(path), twin):
                    print("FAIL", scheme, name, fault)
                    bad = 1
            # two faults, planted: Circle's label as the launcher drew it once (1.0's default, which Cross has here), and the other scheme's keys
            name = "one-key-given"
            other = KEYS["1.0" if scheme == "2.0" else "2.0"]
            for planted, path, keys in (("circle", work / (name + ".ini"), {**labels(work / (name + ".ini")), "CIRCLE": "X"}),
                                        ("other-scheme", work / "none.ini", {**page, **other})):
                faults = compare(work, "planted-" + planted, path.read_text(), keys, twin)
                print(scheme, "planted fault", planted, faults)
                if not any("buttons shown" in f for f in faults) or not any("passes differ" in f for f in faults):
                    print("FAIL the planted fault was not found")
                    bad = 1
    print("bindings_game:", "FAIL" if bad else "PASS")
    return bad


def under_gdb():
    import gdb

    plan = json.loads(Path(os.environ["BINDINGS_GAME_PLAN"]).read_text())
    number = lambda text: int(gdb.parse_and_eval(text))
    states, at = {}, 0
    for line in ("pagination off", "confirm off", "breakpoint pending off", "print thread-events off"):
        gdb.execute("set " + line)
    gdb.execute("handle SIGPIPE SIGALRM nostop noprint pass")
    top = gdb.Breakpoint("pc_hook_frame")
    gdb.execute("run")
    memory = None
    while gdb.selected_inferior().pid != 0:
        if top.hit_count != at + 1:                        # stopped by something else
            gdb.execute("bt 8")
            gdb.execute("quit 1")
        at += 1
        if memory is None:
            memory = number("(long)((void *(*)(unsigned long))malloc)(128)")

        def push(event):
            gdb.selected_inferior().write_memory(memory, event.ljust(128, b"\0"))
            assert number(f"((_Bool (*)(void *))SDL_PushEvent)((void *){memory})") == 1

        if at == 1 and plan["keys"]:
            push(number("(int)SDL_EVENT_WINDOW_FOCUS_GAINED").to_bytes(4, "little"))
        for moment, name, down in plan["keys"]:
            if moment != at:
                continue
            code = number(f'((int (*)(const char *))SDL_GetScancodeFromName)("{name}")')
            assert code > 0, name
            kind = number("(int)SDL_EVENT_KEY_DOWN" if down else "(int)SDL_EVENT_KEY_UP")
            # SDL_KeyboardEvent: type, reserved, timestamp, windowID, which, scancode, key, mod, raw, down, repeat
            push(kind.to_bytes(4, "little") + bytes(20) + code.to_bytes(4, "little") + bytes(8) + bytes([down, 0]))
        player = gdb.selected_inferior().read_memory(number("(long)&Player_work"), 0x20).tobytes()
        states[at] = [number("*(unsigned char *)&Game_work"), number("*((unsigned char *)&Game_work + 1)"),
                      *(int.from_bytes(player[i:i + 2], "little", signed=True) for i in (0x14, 0x16, 0x18))]
        gdb.execute("continue")
    Path(plan["states"]).write_text(json.dumps(states))
    gdb.execute(f"quit {int(gdb.convenience_variable('_exitcode') or 0)}")


if "BINDINGS_GAME_PLAN" in os.environ:
    under_gdb()
elif __name__ == "__main__":
    sys.exit(main())

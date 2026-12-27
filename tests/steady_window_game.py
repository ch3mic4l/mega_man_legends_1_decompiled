"""Steady models in a window that loses the focus and in a paused game, for an MJS game-data job, outside pytest
(`.venv/bin/python tests/steady_window_game.py`; m7-steady20afix1, docs/design-2.0/steady-models.md, "Proof and tools").

The game runs in a window (SDL's offscreen video driver, the Vulkan renderer at 4x) under gdb, which sends SDL events at the top of
game passes and reads the state: the keys of the way from the title into the first ruin (tests/bindings_game.py's schedule), then
Up held down, the window's focus lost while it is held, the focus back, a walk on, START (the pause) and START again. Three runs:
`plain` (the option off), `on` (`--option graphics.steady_models=on`) and `kept` (as plain, but the focus is never taken: the
planted fault of the standing-still check).

Judged: in plain and on the player walks while Up is held with the focus, stands on one spot while the focus is gone (in `kept` it
must NOT: there the check has to find the walk), walks again, and the game is paused (main state 4) between the two STARTs; on's
pads, states and positions are plain's on every pass, and so is its RAM hash file; on drew polygons exactly, plain printed no line
of the feature.

Needs build/pc/pc_game (make pc-vk-game), the disc and gdb, which sends the events and reads the state (this file is its script too).
"""
import json
import os
import subprocess
import sys
import tempfile
import types
from pathlib import Path

DISC = "disks/us/MEGAMAN_LEGENDS.chd"
SCALE = 4
# The walks are short on purpose: a run of about 40 passes from the start reaches the place where the game takes the pad away
# for a scene (the first job's runs stood still from pass 785 on, with and without the focus, and START did nothing). The
# whole way stays inside what tests/bindings_game.py walks (18 passes) before its START at pass 800.
WALK, LOST, BACK, AGAIN, PAUSE, RESUME, END = 740, 750, 766, 772, 800, 900, 960
STILL = 6               # passes after the focus is lost before the player must stand
AGAIN_FOR = 10          # passes Up is held after the focus is back
FOCUS = {"lost": "(int)SDL_EVENT_WINDOW_FOCUS_LOST", "gained": "(int)SDL_EVENT_WINDOW_FOCUS_GAINED"}


def events(lose_focus=True):
    """[(pass, kind, name, down)]: bindings_game's keys to the ruin, then this file's."""
    import bindings_game as bg
    keys = bg.KEYS["1.0"]         # game() below writes original.CONFIG: control scheme 1.0, whose keys the recorded way is for
    out = [(at + (0 if down else hold), "key", keys[b], down) for at, buttons, hold in bg.schedule() if at < WALK for b in buttons for down in (1, 0)]
    out += [(WALK, "key", keys["UP"], 1), (BACK + 2, "key", keys["UP"], 0), (AGAIN, "key", keys["UP"], 1), (AGAIN + AGAIN_FOR, "key", keys["UP"], 0)]
    if lose_focus:
        out += [(LOST, "focus", "lost", 0), (BACK, "focus", "gained", 0)]
    for at in (PAUSE, RESUME):
        out += [(at, "key", keys["START"], 1), (at + 6, "key", keys["START"], 0)]
    return sorted(out)


def game(work, name, args, plan_events, question=None):
    """One run under gdb: (pads [(pass, mask)], {pass: (main state, sub state, x, y, z)}, the program's output, the RAM hash file's bytes).
    `question` (m7-reactive20afix1): [(stop, key, down)], the keys sent inside the Quit question, where the game's passes stand:
    `stop` counts the question's readings of the buttons. Such a run may end before END (the player's Yes): its states are those of
    the passes it had, its output says `question-stops N`, and the two files of the run's end may be missing."""
    import original         # 1.0's keys and options, which the schedule is for: a player's start has 2.0's
    home = work / name
    (home / "mml-pc").mkdir(parents=True)
    (home / "mml-pc/config-2.0.ini").write_text(original.CONFIG)
    log, plan, ram = home / "pads.jev", home / "plan.json", home / "ramhash.json"
    plan.write_text(json.dumps(dict(events=plan_events, states=str(home / "states.json"), question=question)))
    command = ["build/pc/pc_game", "--play", "--chd", DISC, "--no-audio", "--no-card1", "--no-card2", "--frames", str(END), "--no-launcher", "--window",
               "--renderer", "vulkan", "--scale", str(SCALE), "--ramhash", str(ram), "--checkpoints", "64", "--jev-log", str(log), "--jev-record", *args]
    env = {**os.environ, "XDG_CONFIG_HOME": str(home), "XDG_DATA_HOME": str(home), "SDL_VIDEO_DRIVER": "offscreen", "SDL_AUDIO_DRIVER": "dummy",
           "STEADY_WINDOW_PLAN": str(plan)}
    for gone in ("DISPLAY", "WAYLAND_DISPLAY", "SDL_VIDEODRIVER"):
        env.pop(gone, None)
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
    import gpu_run
    env = gpu_run.child_env(env, command)       # in a run on the card: its hidden screen, else unchanged
    p = subprocess.run(["gdb-multiarch", "-nx", "-batch", "-x", __file__, "--args", *command], env=env, capture_output=True, text=True, timeout=3000)
    text = p.stdout + p.stderr
    if "MML_CARD" in env:
        problem = gpu_run.check_run(text, command, name)
        if problem:
            raise ValueError(problem)
    assert p.returncode == 0 and (question is not None or (log.is_file() and ram.is_file())), (name, p.returncode, text[-4000:])
    states = {int(k): tuple(v) for k, v in json.loads((home / "states.json").read_text()).items()}
    assert question is not None or len(states) >= END - 2, (name, len(states), text[-3000:])
    pads = [(int(line.split()[1]), int(line.split()[2], 16)) for line in log.read_text().splitlines() if line.startswith("pad ")] if log.is_file() else []
    return pads, states, text, ram.read_bytes() if ram.is_file() else b""


def places(states, first, last):
    return len({states[p][2:] for p in range(first, last + 1)})


def faults_of(states, lose_focus=True):
    """What the run does not hold of the way: [] or the texts. Counted from the states gdb read, not from the program's output."""
    faults = []
    held, gone, again = places(states, WALK + 6, LOST), places(states, LOST + STILL, BACK), places(states, AGAIN + 4, AGAIN + AGAIN_FOR)
    paused = {states[p][0] for p in range(PAUSE + 20, RESUME)}
    if states[WALK][0] != 3 or held < 4:
        faults.append(f"no walk while Up is held with the focus: state {states[WALK][0]}, {held} places over the passes {WALK + 6}..{LOST}")
    if lose_focus and gone != 1:
        faults.append(f"the player does not stand still without the focus: {gone} places over the passes {LOST + STILL}..{BACK}")
    if again < 5:
        faults.append(f"no walk after the focus is back: {again} places over the passes {AGAIN + 4}..{AGAIN + AGAIN_FOR}")
    if paused != {4} or states[END - 2][0] != 3:
        faults.append(f"not paused between the two STARTs: main states {sorted(paused)} over the passes {PAUSE + 20}..{RESUME - 1}, {states[END - 2][0]} at the end")
    return faults


def main():
    here = Path(__file__).resolve().parent
    sys.path[:0] = [str(here), str(here.parent / "tools/pc")]
    import steady_check as sc
    bad = 0
    with tempfile.TemporaryDirectory(dir="build") as folder:
        work = Path(folder).resolve()
        plain = game(work, "plain", [], events())
        on = game(work, "on", ["--option", "graphics.steady_models=on", "--steady-count"], events())
        kept = game(work, "kept", [], events(lose_focus=False))
    faults = [f"plain: {f}" for f in faults_of(plain[1])] + [f"on: {f}" for f in faults_of(on[1])]
    for what, i in (("pads", 0), ("states and positions", 1), ("RAM hash file", 3)):
        if on[i] != plain[i]:
            faults.append(f"on's {what} are not plain's")
    faults += sc.judge_feature_lines(types.SimpleNamespace(text=on[2], name="on"), "on")
    faults += sc.judge_feature_lines(types.SimpleNamespace(text=plain[2], name="plain"), "plain")
    print(f"window: plain and on, {len(plain[1])} passes each at {SCALE}x: walking over {places(plain[1], WALK + 6, LOST)} places with the focus, "
          f"{places(plain[1], LOST + STILL, BACK)} place over the passes {LOST + STILL}..{BACK} without it, {places(plain[1], AGAIN + 4, AGAIN + AGAIN_FOR)} places after it is back; "
          f"main state {sorted({plain[1][p][0] for p in range(PAUSE + 20, RESUME)})} over the passes {PAUSE + 20}..{RESUME - 1} (4: paused)")
    print(f"window: on against plain: pads {'equal' if on[0] == plain[0] else 'DIFFERENT'} ({len(on[0])} changes), states and positions "
          f"{'equal' if on[1] == plain[1] else 'DIFFERENT'} on {len(on[1])} passes, RAM hash file {'equal' if on[3] == plain[3] else 'DIFFERENT'} ({len(on[3])} bytes)")
    print("window: on:", " | ".join(line for line in on[2].splitlines() if line.startswith("steady: renderer")))
    planted = faults_of(kept[1])
    print(f"planted fault (the focus is never taken; {places(kept[1], LOST + STILL, BACK)} places over the passes {LOST + STILL}..{BACK}):", planted)
    if not any("does not stand still without the focus" in f for f in planted):
        faults.append("the planted fault was not found: a run that keeps the focus passes the standing-still check")
    if kept[1] == plain[1]:
        faults.append("the run that keeps the focus has plain's states: the focus events change nothing")
    for f in faults:
        print("FAIL", f)
        bad = 1
    print("steady_window_game:", "FAIL" if bad else "PASS")
    return bad


def under_gdb():
    import gdb

    plan = json.loads(Path(os.environ["STEADY_WINDOW_PLAN"]).read_text())
    number = lambda text: int(gdb.parse_and_eval(text))     # noqa: E731
    states, at = {}, 0
    for line in ("pagination off", "confirm off", "breakpoint pending off", "print thread-events off"):
        gdb.execute("set " + line)
    gdb.execute("handle SIGPIPE SIGALRM nostop noprint pass")
    top = gdb.Breakpoint("pc_hook_frame")
    # the Quit question reads the buttons once a turn of its own loop, and nowhere else is this function called
    ask = gdb.Breakpoint("pc_video_question_buttons") if plan.get("question") is not None else None
    asked = 0
    gdb.execute("run")
    memory = None

    def push(event):
        gdb.selected_inferior().write_memory(memory, event.ljust(128, b"\0"))
        assert number(f"((_Bool (*)(void *))SDL_PushEvent)((void *){memory})") == 1

    def key(name, down):
        code = number(f'((int (*)(const char *))SDL_GetScancodeFromName)("{name}")')
        assert code > 0, name
        what = number("(int)SDL_EVENT_KEY_DOWN" if down else "(int)SDL_EVENT_KEY_UP")
        # SDL_KeyboardEvent: type, reserved, timestamp, windowID, which, scancode, key, mod, raw, down, repeat
        push(what.to_bytes(4, "little") + bytes(20) + code.to_bytes(4, "little") + bytes(8) + bytes([down, 0]))

    while gdb.selected_inferior().pid != 0:
        if ask is not None and ask.hit_count == asked + 1 and memory is not None:      # inside the question: no pass begins
            asked += 1
            if asked > 3000:                # nobody answers: some 50 s of the question
                gdb.execute("quit 3")
            for stop, name, down in plan["question"]:
                if stop == asked:
                    key(name, down)
            gdb.execute("continue")
            continue
        if top.hit_count != at + 1:                        # stopped by something else
            gdb.execute("bt 8")
            gdb.execute("quit 1")
        at += 1
        if memory is None:
            memory = number("(long)((void *(*)(unsigned long))malloc)(128)")
        if at == 1:
            push(number(FOCUS["gained"]).to_bytes(4, "little"))
        for moment, kind, name, down in plan["events"]:
            if moment != at:
                continue
            if kind == "focus":
                push(number(FOCUS[name]).to_bytes(4, "little"))
                continue
            key(name, down)
        player = gdb.selected_inferior().read_memory(number("(long)&Player_work"), 0x20).tobytes()
        states[at] = [number("*(unsigned char *)&Game_work"), number("*((unsigned char *)&Game_work + 1)"),
                      *(int.from_bytes(player[i:i + 2], "little", signed=True) for i in (0x14, 0x16, 0x18))]
        gdb.execute("continue")
    Path(plan["states"]).write_text(json.dumps(states))
    if ask is not None:
        print(f"question-stops {asked}")
    gdb.execute(f"quit {int(gdb.convenience_variable('_exitcode') or 0)}")


if "STEADY_WINDOW_PLAN" in os.environ:
    under_gdb()
elif __name__ == "__main__":
    sys.exit(main())

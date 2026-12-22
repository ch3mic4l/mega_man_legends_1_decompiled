"""N7 camera census. Run in a disposable MJS game job after make and make pc.
Use the N2 draw history and the charged release manifest (including its card
dependencies). Instrument only the observer build. Never edit a lane checkout.
"""
from collections import defaultdict, Counter
from pathlib import Path
import math
import os
import subprocess
import sys

CAMERA = "main/camera.c"
SCRIPT = "main/scene_script.c"
# Line, expected source prefix. Each bit marks execution, even at zero speed.
SITES = [
    (CAMERA, 555, "void Camera_scene_reset("),
    (CAMERA, 1106, "void Camera_reset_to_player("),
    (CAMERA, 1361, "void Camera_start_player("),
    (CAMERA, 1559, "void Camera_reset_behind_player("),
    (CAMERA, 1206, "Camera_work = Camera_saved_work;"),
    (CAMERA, 1282, "void Camera_set_move_start("),
    (CAMERA, 1006, "void Camera_reset_aim_view("),
    (CAMERA, 1037, "void Camera_reset_follow_state("),
    (CAMERA, 1255, "void Camera_set_follow_pose("),
    (SCRIPT, 372, "void Camera_init_scene_motion("),
    *((SCRIPT, line, f"case {cmd}:") for line, cmd in zip(
        (606, 610, 614, 618, 622, 626, 635, 640), ("3", "4", "5", "6", "0x10", "0x11", "0x14", "0x15"), strict=True)),
    ("main/game_states.c", 270, "if (spawn->mode == -1) {"),
    ("ovl/st06/license_scene.c", 356, "camera->eye[0] = 0x09300000;"),
    ("ovl/st06/license_scene.c", 390, "camera->eye[0] = 0x02FA0000;"),
    ("ovl/st04/gate_tour_actors.c", 892, "Camera_work.blendWeight = 0x10;"),
]


def insert(lines, line, prefix, code):
    if not lines[line-1].strip().startswith(prefix):
        raise ValueError(f"missing observer site {line} {prefix}")
    lines[line-1] += code + "\n"


def prepare():
    import interp_probe as probe
    sys.path.insert(0, str(Path("tests").resolve()))
    import test_pc_overlay as overlay
    from overlay_draw_sites import sites

    if not os.environ.get("MJS_JOB_ID"):
        raise ValueError("disposable MJS checkout required")
    sources = {}
    for i, (name, line, token) in enumerate(SITES):
        path = Path("src") / name
        if path not in sources:
            sources[path] = path.read_text().splitlines(True)
        insert(sources[path], line, token, f"    n7_events |= {1 << i}u;")
    for path, lines in sources.items():
        lines.insert(0, ("unsigned" if path.name == "camera.c" else "extern unsigned") + " n7_events;\n")
    # N11's static call-site inventory complements the runtime callee bits.
    for path in sorted(Path("src/ovl").glob("*/*.c")):
        for fn, kind, token, line in sites(path.read_text()):
            if kind == "camera-call" and token == "Camera_init_scene_motion":
                print("seed", path, line, fn)
    inp = Path("src/pc/features/input/input.c")
    sources[inp] = [inp.read_text(), """
void n7_motion(int x, int y) {
    SDL_Event e = {0};
    focused = captured = true; /* headless stand-in for a focused window */
    settings.mouse_sensitivity = 500;
    e.type = SDL_EVENT_MOUSE_MOTION;
    e.motion.xrel = (float)x;
    e.motion.yrel = (float)y;
    pc_input_handle_event(&e);
}
"""]
    aim = Path("src/pc/features/aim/aim.c")
    sources[aim] = aim.read_text().splitlines(True)
    insert(sources[aim], 64, "pl->rot.y =", "        n7_consumed = pc_input_look_x();")
    sources[aim].insert(0, "int n7_consumed;\n")
    actor = Path("src/main/actor_actions.c")
    sources[actor] = actor.read_text().splitlines(True)
    insert(sources[actor], 1026, "void Actor_action_snap_turn(", '    puts("N7TURN");')
    sources[actor].insert(0, "#include <stdio.h>\n")
    originals = {p: p.read_bytes() for p in sources}
    try:
        for path, lines in sources.items():
            path.write_text("".join(lines))
        subprocess.run(["ninja", "-f", "build/pc/build.ninja", "-j4", "build/pc/pc_game"],
                       check=True, timeout=900)
        probe.WORK.mkdir(parents=True, exist_ok=True)
        code = "#define N2_GAME 1\n#define N7_GAME 1\n#undef NDEBUG\n"
        code += Path("tests/pc_interp_census.c").read_text() + Path("tests/pc_interp_history.c").read_text()
        return overlay.build_game(probe.WORK, code, ["pc_hook_frame"])
    finally:
        for path, data in originals.items():
            path.write_bytes(data)


def trace(text, end):
    rows = []
    for line in text.splitlines():
        if line == "N7TURN" or not line.startswith("N7"):
            continue
        tag, *fields = line.split()
        if tag != "N7" or len(fields) != 12 or any(not s.removeprefix("-").isascii() or
                not s.removeprefix("-").isdigit() for s in fields):
            raise ValueError("malformed camera row")
        frame, stage, area, scene, views, x, y, z, yaw, pitch, mask, look = map(int, fields)
        if (frame != len(rows)+1 or not 0 <= stage <= 255 or not 0 <= area <= 255 or
                scene not in (0, 1) or not 0 <= views <= 0xffffffff or not 0 <= mask < 1 << len(SITES)
                or any(not -32768 <= v <= 32767 for v in (yaw, pitch, look))
                or any(not -2**31 <= v < 2**31 for v in (x, y, z))):
            raise ValueError(f"invalid camera row {frame}")
        rows.append((stage, area, scene, views, (x, y, z), yaw, pitch, mask, look))
    if not rows or len(rows) != end:
        raise ValueError(f"camera rows {len(rows)} expected {end}")
    return rows


def turn(x, y):
    return abs((x-y+2048) % 4096 - 2048)


def pairs(rows):
    for frame, (a, b) in enumerate(zip(rows, rows[1:]), 2):
        if a[3] != 1 or b[3] != 1:
            continue
        reason = "map" if a[:2] != b[:2] else str(b[7]) if b[7] else ""
        delta = (sum((x-y)**2 for x, y in zip(a[4], b[4])), turn(a[5], b[5]), turn(a[6], b[6]))
        yield frame, reason, delta


def ledger(runs, overlap, stream):
    """Keep every shared triple, including stationary pairs and simultaneous calls."""
    count = 0
    for name, rows in runs.items():
        for frame, reason, delta in pairs(rows):
            if delta not in overlap:
                continue
            stage, area, scene, _, _, _, _, mask, _ = rows[frame-1]
            sites = [f"{path}:{line}" for i, (path, line, _) in enumerate(SITES) if mask & (1 << i)]
            why = ["area/stage"] if reason == "map" else []
            why.extend(sites)
            if not why:
                why.append("scene motion" if scene else "play motion")
            print(name, frame, stage, area, scene, *delta, "+".join(why), file=stream)
            count += 1
    return count


def report(runs):
    groups = defaultdict(Counter)
    by_delta = defaultdict(set)
    totals = Counter()
    for name, rows in runs.items():
        totals["passes"] += len(rows)
        totals["boundaries"] += 1
        totals["no_pair"] += len(rows)-1
        for frame, reason, delta in pairs(rows):
            totals["no_pair"] -= 1
            kind = reason or ("scene" if rows[frame-1][2] else "play")
            groups[kind][delta] += 1
            by_delta[delta].add(bool(reason))
            if name == "mouse":
                groups["mouse_cut" if reason else "mouse_smooth"][delta] += 1
                if rows[frame-1][-1]:
                    print("flick", frame, reason or "smooth", delta)
    overlap = {d for d, classes in by_delta.items() if len(classes) == 2}
    with Path("build/n2/overlap.txt").open("w") as output:
        written = ledger(runs, overlap, output)
    if written != sum(n for k, c in groups.items() if not k.startswith("mouse_")
                      for d, n in c.items() if d in overlap):
        raise ValueError("incomplete overlap ledger")
    print("shared triples", len(overlap), "passes", written)
    print("coverage", len(runs), totals)
    for kind, counts in sorted(groups.items()):
        print("distribution", kind, counts.total(), "overlap", sum(n for d,n in counts.items() if d in overlap),
              "max", math.ceil(math.sqrt(max(d[0] for d in counts))), max(d[1] for d in counts),
              max(d[2] for d in counts), "stationary", counts[0,0,0])
    for eye, angle in [(1024, 96), (512, 96), (256, 96), (128, 96), (128, 128), (64, 64), (0, 0)]:
        errors = Counter()
        for name, rows in runs.items():
            for frame, reason, (sq, yaw, pitch) in pairs(rows):
                reject = sq > eye**2 or max(yaw, pitch) > angle
                if reject != bool(reason):
                    errors["miss" if reason else "false"] += 1
                    if name == "mouse":
                        errors["mouse_miss" if reason else "mouse_false"] += 1
        print("limit", eye, angle, "before hooks", errors, "after hooks misses 0 false", errors["false"])
    if not overlap or not groups["play"] or not groups["scene"] or not groups["mouse_smooth"]:
        raise ValueError("missing overlap or capture class")


def replay(release, binary):
    rc = release.main(["--no-build", "--program", str(binary), "--jobs", "4"])
    if rc != 0:
        raise ValueError(f"release replay exit {rc}")


def main():
    import release_check as release
    import interp_probe as probe
    binary = prepare()
    runs = {}
    for name, args, end in [
            ("mouse", ["--aim-2.0", "--press-file", "config/pc_play_area2.press"], 1200),
            ("quick", ["--press-file", "config/pc_play_area2.press", "--press", "pass:756", "L2,8",
                       "--press", "pass:1300", "L2,8", "--press", "pass:1540", "L2,8"], 1800),
            ("opening", [], 12000)]:
        if name == "mouse":
            os.environ["N7_MOUSE"] = "1"
        _, text = probe.run(binary, ["--no-card1", *args], end)
        os.environ.pop("N7_MOUSE", None)
        if name == "quick":
            turns = text.splitlines().count("N7TURN")
            print("snap-turn handler passes", turns)
            if not turns:
                raise ValueError("no snap turn")
        runs[name] = trace(text, end)
        print(name, "look", Counter(r[-1] for r in runs[name]), flush=True)
    if not {2000, -2000} <= {r[-1] for r in runs["mouse"]}:
        raise ValueError("flick did not reach player")
    doc, warnings = release.load(charged=True)
    if warnings:
        raise ValueError(warnings)
    root = Path("build/pc/release-check")
    before = set(root.glob("run-*"))
    replay(release, binary)
    work, = set(root.glob("run-*")) - before
    for entry in doc["milestones"]:
        name = entry["id"]
        if name in runs:
            raise ValueError(f"duplicate {name}")
        card = entry.get("card", {})
        end = card["at"]-1 if card.get("generate") else entry["frames"]
        runs[name] = trace((work / (name+".log")).read_text(), end)
    report(runs)


if __name__ == "__main__":
    main()

"""N7 camera census. Run in a disposable MJS game job after make and make pc.
Use the N2 draw history and the charged release manifest (including its card
dependencies). Instrument only the observer build. Never edit a lane checkout.
"""
from collections import defaultdict, Counter
from pathlib import Path
import gzip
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
    (CAMERA, 1016, "camera->position = camera->home;"),
    (CAMERA, 1037, "void Camera_reset_follow_state("),
    (CAMERA, 1255, "void Camera_set_follow_pose("),
    (SCRIPT, 372, "void Camera_init_scene_motion("),
    *((SCRIPT, line, f"case {cmd}:") for line, cmd in zip(
        (606, 610, 614, 618, 622, 626, 635, 640), ("3", "4", "5", "6", "0x10", "0x11", "0x14", "0x15"), strict=True)),
    ("main/game_states.c", 270, "if (spawn->mode == -1) {"),
    ("ovl/st06/license_scene.c", 356, "camera->eye[0] = 0x09300000;"),
    ("ovl/st06/license_scene.c", 390, "camera->eye[0] = 0x02FA0000;"),
    ("ovl/st04/gate_tour_actors.c", 892, "Camera_work.blendWeight = 0x10;"),
    (SCRIPT, 400, "void Camera_set_motion_position("),
    (SCRIPT, 411, "void Camera_set_motion_angles("),
    ("ovl/st03/area_spawns_and_forest_scenes.c", 2115, "*(u32 *)(scene_obj + 0x10) ="),
    ("ovl/st03/area_spawns_and_forest_scenes.c", 2269, "Camera_motion_pos_x ="),
    ("ovl/st04/gate_tour_actors.c", 277, "camera->eye[0] ="),
    ("ovl/st05/stage_objects.c", 7292, "Camera_motion_pos_x[0] ="),
    ("ovl/st05/tossed_object.c", 859, "*(s32 *)(obj + 0x10) ="),
    ("ovl/st05/roamers_and_spawns.c", 254, "camera->eye[0] ="),
    ("ovl/st08/near_actors.c", 204, "*(s32 *)(scene_object + 0x10) ="),
    ("ovl/st08/near_actors.c", 260, "*(s32 *)(scene_object + 0x10) ="),
    ("ovl/st08/walkers_and_painter.c", 268, "*(s32 *)(obj + 0x10) ="),
    ("ovl/st08/area_spawns_and_score_scene.c", 912, "motion->f14 ="),
    ("ovl/st0d/boat_shop_scenes.c", 1170, "Camera_motion_pos_x ="),
    ("ovl/st1b/flutter_story_scenes.c", 109, "Camera_motion_pos_x ="),
]
EXTRA = {
    41: ("ovl/st08/walkers_and_painter.c", 328, "*(s32 *)(obj + 0x14) = 0xFF9C0000;"),
    42: (CAMERA, 1029, "camera->pitch = 0x30;"),
    43: ("ovl/st05/roamers_and_spawns.c", 288, "*(s32 *)((u8 *)camera + 0x40) ="),
}
PLACEMENTS = dict(enumerate(SITES)) | EXTRA

# Additional bits 36..40. Several paths assign aim yaw, including the
# transition endpoint. Follow the actual writes, not the requested mode.
ENTRIES = {
    36: (747,), 37: (718, 731, 743), 38: (932,), 39: (810,), 40: (856,),
}


def insert(lines, line, prefix, code):
    if not lines[line-1].strip().startswith(prefix):
        raise ValueError(f"missing observer site {line} {prefix}")
    lines[line-1] += code + "\n"


POSITION = {44: (745, 846), 45: (819,), 46: (1075,)}

def instrument_camera(lines):
    insert(lines, 683, "Camera_run_queued_command();", """
    n7_previous = n7_path;
    n7_path = 1;
    n7_mode = Camera_work.f04;
    n7_x = Player_work_pos[0];
    n7_y = D_800B51C6[0];
    n7_z = D_800B51C8[0];""")
    # Distinguish a scripted orbit from a look-at, especially near zero radius.
    insert(lines, 684, "if (Camera_work.f04 != 1)", "        n7_path = 2;")
    insert(lines, 492, "yaw = ratan2(", "    n7_path = dist <= 2 ? 8 : 9;")
    for line in POSITION[44]:
        condition = "Camera_follow_frames != 1" if line == 745 else "1"
        insert(lines, line, "CAM_FOLLOW_PLAYER();",
               "    if (n7_previous != 5 && n7_previous != 36 && n7_previous != 7 && n7_previous != 40 &&"
               f" ({condition})) n7_events |= 1ull << 44;")
    insert(lines, 819, "CAM_FOLLOW_TARGET();",
           "    if (n7_previous != 39 && n7_previous != 6) n7_events |= 1ull << 45;")
    for bit, anchors in ENTRIES.items():
        for line in anchors:
            prefix = ("PS1_RAM_REF(s32, Camera_yaw[0]) =" if bit == 38 else
                      "cam->heading = CAM_TARGET()" if bit == 39 else
                      "cam->heading = D_800B5206[0] + 0x800;")
            guard = "" if bit == 36 else f"if (n7_previous != {bit}) "
            insert(lines, line, prefix, f"    n7_path = {bit}; {guard}n7_events |= 1ull << {bit};")
    for line, token, path in [
            (721, "cam->heading = (cam->yaw", 3),
            (733, "cam->heading = cam->goal;", 4), (771, "cam->heading = Camera_yaw_limit", 5),
            (819, "CAM_FOLLOW_TARGET();", 6), (846, "CAM_FOLLOW_PLAYER();", 7)]:
        insert(lines, line, token, f"    n7_path = {path};")
    insert(lines, 1075, "camera->home.w[0] = Player_work_pos[0];",
           "    if (!n7_was_direct) { n7_events |= 1ull << 46; } n7_direct = 1;")
    lines.insert(0, "int n7_direct, n7_was_direct; int n7_path, n7_previous, n7_mode, n7_x, n7_y, n7_z;\n")


def prepare():
    import interp_probe as probe
    sys.path.insert(0, str(Path("tests").resolve()))
    import test_pc_overlay as overlay
    from overlay_draw_sites import sites

    if not os.environ.get("MJS_JOB_ID"):
        raise ValueError("disposable MJS checkout required")
    sources = {}
    for i, (name, line, token) in PLACEMENTS.items():
        path = Path("src") / name
        if path not in sources:
            sources[path] = path.read_text().splitlines(True)
        mark = f"n7_events |= {1 << i}ull;"
        if i == 43:
            mark = "if (!n7_tracked) { " + mark + " } n7_tracking = 1;"
        insert(sources[path], line, token, "    " + mark)
    instrument_camera(sources[Path("src") / CAMERA])
    script = sources[Path("src") / SCRIPT]
    insert(script, 671, "OW(0x48) +=", """
    for (int i = 0; i < 3; ++i) {
        n7_velocity[i] = OW(0x20 + 4*i);
        n7_rate[i] = OW(0x80 + 4*i);
        long long next = (long long)OW(0x70 + 4*i) + n7_rate[i];
        if (camera[8] && (next < -2147483648LL || next > 2147483647LL))
            n7_events |= 1ull << 47;
    }""")
    insert(script, 357, "target[2] =", """
    for (int i = 0; i < 3; ++i) { n7_goal[i] = target[i]; n7_origin[i] = eye[i]; }""")
    script.insert(0, "int n7_goal[3], n7_rate[3], n7_origin[3], n7_velocity[3];\n")
    for path, lines in sources.items():
        lines.insert(0, ("unsigned" if path.name == "camera.c" else "extern unsigned") + " long long n7_events, n7_tracking, n7_tracked;\n")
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
    insert(sources[actor], 1026, "void Actor_action_snap_turn(", "    n7_turned = 1;")
    sources[actor].insert(0, "int n7_turned;\n")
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
        if tag != "N7" or len(fields) != 17 or any(not s.removeprefix("-").isascii() or
                not s.removeprefix("-").isdigit() for s in fields):
            raise ValueError("malformed camera row")
        frame, stage, area, scene, views, x, y, z, yaw, pitch, mode, path, px, py, pz, mask, look = map(int, fields)
        if (frame != len(rows)+1 or not 0 <= stage <= 255 or not 0 <= area <= 255 or
                scene not in (0, 1) or not 0 <= views <= 0xffffffff or not 0 <= mask < 1 << 48
                or not 0 <= mode <= 255 or path not in (*range(10), *ENTRIES)
                or any(not -32768 <= v <= 32767 for v in (px, py, pz))
                or any(not -32768 <= v <= 32767 for v in (yaw, pitch, look))
                or any(not -2**31 <= v < 2**31 for v in (x, y, z))):
            raise ValueError(f"invalid camera row {frame}")
        rows.append((stage, area, scene, views, (x, y, z), yaw, pitch, mask, (mode, path, px, py, pz), look))
    if not rows or len(rows) != end:
        raise ValueError(f"camera rows {len(rows)} expected {end}")
    return rows


def turn(x, y):
    return abs((x-y+2048) % 4096 - 2048)


# Entry marks alone cannot see a saved pose restored on a later pass.
# Sample the player at Camera_scene_step, before the camera follows it.
PLAYER_STEP = 128


def follow_cut(a, b):
    path = b[8][1]
    if path in (5, 7, 36, 38, 40):
        step = sum(((x-y+32768) % 65536 - 32768)**2
                   for x, y in zip(a[8][2:], b[8][2:]))
        if step > PLAYER_STEP**2:
            return "player-placement"
        # Camera_yaw_limit may snap to the edge of the facing window.
        # A consumed mouse turn can intentionally cross that window.
        if path == a[8][1] == 5 and not b[9] and turn(a[5], b[5]) > 512:
            return "follow-snap"
    return ""


def pairs(rows):
    for frame, (a, b) in enumerate(zip(rows, rows[1:]), 2):
        if a[3] != 1 or b[3] != 1:
            continue
        reason = "map" if a[:2] != b[:2] else str(b[7]) if b[7] else follow_cut(a, b)
        delta = (sum(((x-y+32768) % 65536 - 32768)**2 for x, y in zip(a[4], b[4])), turn(a[5], b[5]), turn(a[6], b[6]))
        yield frame, reason, delta


def ledger(runs, overlap, stream):
    """Keep every shared triple, including stationary pairs and simultaneous calls."""
    count = 0
    for name, rows in runs.items():
        for frame, reason, delta in pairs(rows):
            if delta not in overlap:
                continue
            stage, area, scene, _, _, _, _, mask, _, _ = rows[frame-1]
            sites = [f"{path}:{line}" for i, (path, line, _) in PLACEMENTS.items() if mask & (1 << i)]
            sites.extend(f"{CAMERA}:{'/'.join(map(str, anchors))}" for i, anchors in (ENTRIES | POSITION).items()
                         if mask & (1 << i))
            if mask & (1 << 47):
                sites.append(f"{SCRIPT}:355-358/666-674")
            why = ["area/stage"] if reason == "map" else [reason] if reason and not mask else []
            why.extend(sites)
            if not why:
                why.append("scene motion" if scene else "play motion")
            print(name, frame, stage, area, scene, *delta, "+".join(why), file=stream)
            count += 1
    return count


def observed_cut(a, b):
    """Independent geometric test for the decision and ledger audits."""
    if b[8][1] not in (5, 7, 36, 38, 40):
        return False
    distance = math.hypot(*(math.remainder(b[8][k]-a[8][k], 65536) for k in (2, 3, 4)))
    return distance > 128 or (a[8][1] == b[8][1] == 5 and b[9] == 0
                              and abs(math.remainder(a[5]-b[5], 4096)) > 512)


def decisions(rows, eye, angle, hooks):
    """Compare proposed hooks + fallback against all observed placement sites."""
    for frame, reason, (sq, yaw, pitch) in pairs(rows):
        placed = reason == "map" or rows[frame-1][7] & hooks or observed_cut(rows[frame-2], rows[frame-1])
        reject = bool(placed) or sq > eye**2 or max(yaw, pitch) > angle
        if reject != bool(reason):
            yield frame, "miss" if reason else "false"


def void_fall(rows):
    """Positive Y is down. Require at least two full halfword spans in 128 steps."""
    streak = 0
    for a, b in zip(rows, rows[1:]):
        dy = (b[8][3] - a[8][3] + 32768) % 65536 - 32768
        streak = streak + 1 if dy > 1024 else 0
        if streak == 128:
            return True
    return False


def rejected(counts, eye, angle):
    return sum(n for (sq, turn_size), n in counts.items() if sq > eye*eye or turn_size > angle)


def tightest(populations):
    """Minimize integral eye first, then turn at that eye. Cuts consume no budget."""
    if not populations or any(total <= 0 for _, total, _ in populations):
        raise ValueError("empty limit population")

    def fits(eye, angle):
        return all(rejected(c, eye, angle)*scale <= total for c, total, scale in populations)

    def first(hi, ok):
        lo = -1
        if not ok(hi):
            raise ValueError("unreachable limit")
        while hi - lo > 1:
            mid = (hi+lo)//2
            if ok(mid):
                hi = mid
            else:
                lo = mid
        return hi

    eye = first(65536, lambda x: fits(x, 2048))
    return eye, first(2048, lambda y: fits(eye, y))


def limits(runs, falls):
    hist = defaultdict(Counter)
    totals = Counter()
    per_run = {}
    for name, rows in runs.items():
        groups = ["fall" if name in falls else "played"]
        if name not in falls and any(r[8][1] == 37 for r in rows):
            groups.append("aim")
            print("aim run", name)
        if name == "mouse":
            groups.append("mouse")
        own = Counter()
        total = 0
        for frame, reason, (sq, yaw, pitch) in pairs(rows):
            total += 1
            if not reason:
                own[sq, max(yaw, pitch)] += 1
            if name == "mouse" and rows[frame-1][-1]:
                totals["flick"] += 1
                if not reason:
                    hist["flick"][sq, max(yaw, pitch)] += 1
        for group in groups:
            totals[group] += total
            hist[group].update(own)
        if name not in falls:
            per_run[name] = own
    print("comparable", totals, "motion", {k: v.total() for k,v in hist.items()})
    populations = [(hist[k], totals[k], 1000 if k == "played" else 100)
                   for k in ("played", "aim", "mouse", "flick")]
    for end in range(1, 5):
        print("tightest", end, tightest(populations[:end]))
    chosen = tightest(populations)
    for eye, angle in [(e, a) for e in (64,128,256,512,1024) for a in (64,96,128,256)] + [
            chosen, (chosen[0]-1, 2048), (chosen[0], chosen[1]-1)]:
        print("limit", eye, angle, *(rejected(hist[k], eye, angle)
                                     for k in ("played", "aim", "mouse", "flick", "fall")))
    rates = []
    for name, counts in per_run.items():
        n = rejected(counts, *chosen)
        rates.append((1800*n/len(runs[name]), name, n, len(runs[name])))
    print("worst per minute", max(rates))
    for name in ("mouse", "quick", "opening"):
        print("selected", name, rejected(per_run[name], *chosen))
    return chosen


def report(runs):
    falls = {name for name, rows in runs.items() if void_fall(rows)}
    print("falls", len(falls), sorted(falls))
    runs = {name: rows for name, rows in runs.items() if name not in falls}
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
                if name == "mouse" and rows[frame-1][-1]:
                    print("flick", frame, reason or "smooth", delta)
    overlap = {d for d, classes in by_delta.items() if len(classes) == 2}
    folder = Path(os.environ.get("MML_MJS_JOBS", "/mjs/jobs")) / os.environ["MJS_JOB_ID"]
    if not folder.is_dir():
        folder = Path("build/n2")
    with (folder / "overlap.txt").open("w") as output:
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
    for name in ("mouse", "quick", "opening"):
        print(name, "pairs", Counter("cut" if reason else "smooth" for _, reason, _ in pairs(runs[name])))
    if not overlap or not groups["play"] or not groups["scene"] or not groups["mouse_smooth"]:
        raise ValueError("missing overlap or capture class")


def active_card(command, entry, args, work, cards):
    """The port imports persistent --card1 once, then saves to its 2.0 sibling.
    Keep the source argument intact. Validate and chain the actual output.
    """
    cmd = command(entry, args, work, cards)
    if entry.get("card") and not entry["card"].get("generate"):
        name = entry["id"]
        source = cards[name]
        if (cmd.count("--card1") != 1 or "--card1-scratch" in cmd or
                cmd[cmd.index("--card1")+1:][:1] != [str(source)] or source.suffix != ".mcd"):
            raise ValueError(f"unexpected persistent card command {name}")
        active = source.with_name(source.stem + "-2.0.mcd")
        if active.exists():
            raise ValueError(f"stale active card {name}")
        cards[name] = active
    return cmd


def replay(release, binary):
    from functools import partial
    command = release.command
    try:
        release.command = partial(active_card, command)
        rc = release.main(["--no-build", "--program", str(binary), "--jobs", "4", "--timeout", "7200"])
    finally:
        release.command = command
    if rc != 0:
        raise ValueError(f"release replay exit {rc}")


def quick_inputs():
    # Same New Game presses as pc_play_area2, then stay clear of the tutorial.
    # Actor_try_move_back enters action 2. Actor_action_choose_by_facing
    # (facing 2, phase <5) switches to action 5 when the modifier joins Down.
    args = ["--press", "pass:235", "START,6", "--press", "pass:374", "CROSS,4",
            "--press", "pass:395", "CROSS,4", "--press", "pass:611", "CROSS,4",
            "--press", "pass:626", "START,5"]
    for frame in range(750, 1700, 80):
        args.extend(["--press", f"pass:{frame}", "DOWN,2",
                     "--press", f"pass:{frame+2}", "DOWN+CIRCLE,8"])
    return args


def check_inputs(mouse, quick):
    if not quick.splitlines().count("N7TURN"):
        raise ValueError("no snap turn")
    # Twenty alternating 400-count events at 500%, starting positive (740 modulo 40 is 20).
    if [r[-1] for r in mouse if r[-1]] != [2000, -2000] * 10:
        raise ValueError("incomplete or reordered flicks")
    if [frame for frame, _, _ in pairs(mouse) if mouse[frame-1][-1]] != list(range(741, 1141, 20)):
        raise ValueError("missing or mistimed flick pair")


def partition(entries, index):
    """Four disjoint sets of destinations. Replay card ancestors locally too."""
    if index not in range(4) or len(entries) != 373:
        raise ValueError("unexpected shard or manifest size")
    owned = {e["id"] for e in entries[index::4]}
    needed = owned.copy()
    for entry in reversed(entries):
        if entry["id"] in needed and entry.get("start", "new_game") != "new_game":
            needed.add(entry["start"])
    selected = [e for e in entries if e["id"] in needed]
    if len(selected) != len(needed):
        raise ValueError("missing ancestor")
    return selected, owned


def selected_entries(entries, owned):
    needed = set(owned)
    for entry in reversed(entries):
        if entry["id"] in needed and entry.get("start", "new_game") != "new_game":
            needed.add(entry["start"])
    selected = [entry for entry in entries if entry["id"] in needed]
    if not owned or {entry["id"] for entry in selected} != needed:
        raise ValueError("missing refresh run or ancestor")
    return selected


def main(shard=None, refresh=None):
    import release_check as release
    import interp_probe as probe
    binary = prepare()
    runs = {}
    for name, args, end in [
            ("mouse", ["--aim-2.0", "--press-file", "config/pc_play_area2.press"], 1200),
            ("quick", quick_inputs(), 1800),
            ("opening", [], 12000)]:
        if refresh and name not in refresh:
            continue
        if name == "mouse":
            os.environ["N7_MOUSE"] = "1"
        _, text = probe.run(binary, ["--no-card1", *args], end)
        os.environ.pop("N7_MOUSE", None)
        if name == "quick":
            print("snap-turn handler passes", text.splitlines().count("N7TURN"))
            check_inputs(runs["mouse"], text)
        runs[name] = trace(text, end)
        print(name, "look", Counter(r[-1] for r in runs[name]), flush=True)
    doc, warnings = release.load(charged=True)
    if warnings:
        raise ValueError(warnings)
    if refresh or shard is not None:
        if refresh:
            owned = set(refresh) - runs.keys()
            selected = selected_entries(doc["milestones"], owned)
        else:
            selected, owned = partition(doc["milestones"], shard)
        local = release.run_local
        release.run_local = lambda plan, args: local(dict(plan, milestones=selected), args)
        doc = dict(doc, milestones=selected)
    root = Path("build/pc/release-check")
    before = set(root.glob("run-*"))
    gaps = []
    try:
        replay(release, binary)
    except ValueError as exc:
        gaps.append(str(exc))
        print("GAP", exc, flush=True)
    work, = set(root.glob("run-*")) - before
    for entry in doc["milestones"]:
        name = entry["id"]
        if name in runs:
            raise ValueError(f"duplicate {name}")
        card = entry.get("card", {})
        end = card["at"]-1 if card.get("generate") else entry["frames"]
        try:
            text = (work / (name+".log")).read_text()
            if refresh and name in owned:
                for line in text.splitlines():
                    if line.startswith("TARGET "):
                        print(name, line)
            runs[name] = trace(text, end)
        except (ValueError, OSError) as exc:
            print("GAP", name, exc, flush=True)
            gaps.append(name)
    if gaps:
        print("INCOMPLETE diagnostic only", gaps)
    if shard is None and not refresh:
        report(runs)
    if gaps:
        raise ValueError(f"incomplete capture {gaps}")


    if refresh or shard is not None:
        folder = Path("/mjs/jobs") / os.environ["MJS_JOB_ID"] / "n7"
        folder.mkdir()
        for name, rows in runs.items():
            if name not in owned and (shard or name not in ("mouse", "quick", "opening")):
                continue
            with gzip.open(folder / (name + ".gz"), "wt", compresslevel=1) as out:
                for frame, (stage, area, scene, views, eye, yaw, pitch, mask, info, look) in enumerate(rows, 1):
                    print("N7", frame, stage, area, scene, views, *eye, yaw, pitch, *info, mask, look, file=out)
        print("saved shard", shard, len(owned), flush=True)


def read_shards(entries, folders):
    """Read exactly the four partitions in manifest order, including the controls once."""
    runs = {}
    if len(folders) != 4 or len({e["id"] for e in entries}) != len(entries):
        raise ValueError("invalid shard count or duplicate milestone")
    for index, folder in enumerate(folders):
        _, owned = partition(entries, index)
        expected = {} if index else {"mouse": 1200, "quick": 1800, "opening": 12000}
        for entry in entries:
            name = entry["id"]
            if name in owned:
                card = entry.get("card", {})
                expected[name] = card["at"]-1 if card.get("generate") else entry["frames"]
        actual = {p.name for p in folder.iterdir()}
        if actual != {name+".gz" for name in expected} or runs.keys() & expected.keys():
            raise ValueError(f"wrong files for shard {index}")
        for name, end in expected.items():
            with gzip.open(folder / (name+".gz"), "rt") as f:
                text = f.read()
            if not text.endswith("\n") or any(not line.startswith("N7 ") for line in text.splitlines()):
                raise ValueError(f"invalid shard text {name}")
            runs[name] = trace(text, end)
    if len(runs) != 376:
        raise ValueError("missing capture")
    return runs


def outliers(runs, stream, eye, turn_limit):
    """Include raw boundary crossings even if the wrapped result is in range."""
    groups = Counter()
    examples = {}
    print("run pass stage area scene mode from path dx dy dz yaw pitch player_dx player_dy player_dz raw_x raw_y raw_z group",
          file=stream)
    for name, rows in runs.items():
        for frame, reason, (sq, yaw, pitch) in pairs(rows):
            if reason:
                continue
            a, b = rows[frame-2], rows[frame-1]
            raw = tuple(y-x for x, y in zip(a[4], b[4]))
            over = sq > eye**2 or max(yaw, pitch) > turn_limit
            if not over and sum(d*d for d in raw) <= eye**2:
                continue
            xyz = tuple((v+32768) % 65536 - 32768 for v in raw)
            angles = tuple((y-x+2048) % 4096 - 2048 for x, y in zip(a[5:7], b[5:7]))
            player = tuple((y-x+32768) % 65536 - 32768 for x, y in zip(a[8][2:], b[8][2:]))
            mode, path = b[8][:2]
            kind = ("wrap-only" if not over else
                    "player" if sum(d*d for d in player) > eye**2 else
                    "turn" if yaw > turn_limit else "pitch" if pitch > turn_limit else "eye")
            group = (kind, mode, a[8][1], path, raw != xyz)
            groups[group] += 1
            row = (name, frame, *b[:3], mode, a[8][1], path, *xyz, *angles, *player, *raw, kind)
            examples.setdefault(group, row)
            print(*row, file=stream)
    for group, count in groups.most_common():
        print("outlier", group, count, "example", *examples[group])
    return groups


def verify_outliers(runs, stream, eye, turn_limit):
    """Reconstruct all fields independently of pairs and the writer."""
    if not stream.readline().startswith("run pass stage area "):
        raise ValueError("missing ledger header")
    count = 0
    for name, rows in runs.items():
        for i in range(1, len(rows)):
            a, b = rows[i-1], rows[i]
            if a[3] != 1 or b[3] != 1 or a[:2] != b[:2] or b[7]:
                continue
            angle = max(abs(math.remainder(a[k]-b[k], 4096)) for k in (5, 6))
            if observed_cut(a, b):
                continue
            if angle <= turn_limit and math.dist(a[4], b[4]) <= eye:
                continue
            fields = stream.readline().split()
            def signed(value, span):
                r = int(math.remainder(value, span))
                return -span//2 if r == span//2 else r
            raw = [b[4][j]-a[4][j] for j in range(3)]
            xyz = [signed(v, 65536) for v in raw]
            turns = [signed(b[j]-a[j], 4096) for j in (5, 6)]
            player = [signed(b[8][j]-a[8][j], 65536) for j in (2, 3, 4)]
            if angle <= turn_limit and math.hypot(*xyz) <= eye:
                kind = "wrap-only"
            elif math.hypot(*player) > eye:
                kind = "player"
            elif abs(turns[0]) > turn_limit:
                kind = "turn"
            else:
                kind = "pitch" if abs(turns[1]) > turn_limit else "eye"
            expected = [name, i+1, *b[:3], b[8][0], a[8][1], b[8][1],
                        *xyz, *turns, *player, *raw, kind]
            if fields != list(map(str, expected)):
                raise ValueError(f"wrong ledger row {name} {i+1}")
            count += 1
    if stream.readline():
        raise ValueError("extra ledger row")
    return count


def refresh_rows(runs, folder, expected, first_bit=46):
    """Replace only requested captures. All old observations must agree."""
    if not expected or len(set(expected)) != len(expected) or set(folder.iterdir()) != {folder / (n+".gz") for n in expected}:
        raise ValueError("wrong refresh files")
    for name in sorted(expected):
        old = runs[name]
        with gzip.open(folder / (name+".gz"), "rt") as f:
            text = f.read()
        if not text.endswith("\n") or any(not s.startswith("N7 ") for s in text.splitlines()):
            raise ValueError("bad refresh text")
        fresh = trace(text, len(old))
        marks = Counter()
        for frame, (a, b) in enumerate(zip(old, fresh, strict=True), 1):
            if a != (*b[:7], b[7] & ((1 << first_bit)-1), *b[8:]):
                raise ValueError(f"changed capture {name} {frame}")
            for bit in (46, 47):
                if b[7] & (1 << bit):
                    marks[bit] += 1
                    if marks[bit] <= 3:
                        print("first marks", name, bit, frame)
        print("refreshed", name, marks)
        runs[name] = fresh
    print("unchanged reuse", len(runs)-len(expected))


def verify_turns(runs, origins):
    # Identify the second refresh from the old paths and angles, before
    # reading any new mask. Each of these half turns needs its own witness.
    turns = {(name, i) for name, rows in runs.items()
             for i, reason, (_, yaw, _) in pairs(rows)
             if not reason and yaw == 2048 and rows[i-1][8][1] in (8, 9)}
    refresh_rows(runs, origins, {name for name, _ in turns}, first_bit=47)
    observed = {(name, i) for name in {name for name, _ in turns}
                for i, row in enumerate(runs[name], 1) if row[7] & (1 << 47)}
    if turns != observed:
        raise ValueError(f"wrong origin cuts {sorted(turns ^ observed)}")
    print("origin cuts", sorted(observed))


def combine(folders, replacements=None, expected=None, origins=None):
    import release_check as release
    doc, warnings = release.load(charged=True)
    if warnings:
        raise ValueError(warnings)
    runs = read_shards(doc["milestones"], folders)
    if replacements or expected:
        refresh_rows(runs, replacements, expected)
    if origins:
        verify_turns(runs, origins)
    folder = Path("/mjs/jobs") / os.environ["MJS_JOB_ID"]
    falls = {name for name, rows in runs.items() if void_fall(rows)}
    chosen = limits(runs, falls)
    played = {name: rows for name, rows in runs.items() if name not in falls}
    with (folder / "outliers.tsv").open("w") as stream:
        groups = outliers(played, stream, *chosen)
    with (folder / "outliers.tsv").open() as stream:
        if verify_outliers(played, stream, *chosen) != groups.total():
            raise ValueError("incomplete outlier groups")
    print("unmarked", groups.total(), flush=True)
    report(runs)


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--shard", type=int, choices=range(4))
    mode.add_argument("--refresh", nargs="+")
    mode.add_argument("--combine", nargs=4, type=Path)
    parser.add_argument("--replacements", type=Path)
    parser.add_argument("--origins", type=Path)
    parser.add_argument("--expected", nargs="+")
    args = parser.parse_args()
    if (args.replacements or args.expected or args.origins) and not (args.combine and args.replacements and args.expected):
        parser.error("replacements require combine and expected names")
    if args.combine:
        combine(args.combine, args.replacements, args.expected, args.origins)
    else:
        main(args.shard, args.refresh)

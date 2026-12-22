"""Run only in a disposable MJS game checkout after building pc_game.

With the same input every Jev state line must match the hook-free control, with no exceptions.
The observer build is separate from the three timing builds.
"""
from pathlib import Path
import random
import re
import shutil
import statistics
import subprocess
import sys
import time

GAME = Path("build/pc/pc_game")
KEYS = Path("src/pc/features/interp/keys.c")
END = 26660


def instrument(path, changes):
    decl = """void audit_birth(const void *);
void audit_cut(void);
void audit_frame(int);
void audit_mesh(unsigned, const unsigned char *, unsigned, unsigned, unsigned, const void *, unsigned);
"""
    source = path.read_text()
    for anchor, code, count in changes:
        if source.count(anchor) != count:
            raise ValueError((path, anchor, source.count(anchor)))
        source = source.replace(anchor, code + "\n    " + anchor)
    path.write_text(decl + source)


def observe():
    main = Path("src/main")
    instrument(main/"pool_alloc.c", [("return slot;", "audit_birth(slot);", 4)])
    instrument(main/"pool_bearing.c", [("return slot;", "audit_birth(slot);", 3),
                                       ("return rec;", "audit_birth(rec);", 1)])
    instrument(main/"actor_math.c", [
        ("Memory_range_zero(Player_work,", "audit_birth(Player_work);", 1),
        ("Memory_range_zero(Pool_child_effect_records,", "audit_cut();", 1),
        ("Spawn_head((SpawnHead *)player,", "audit_birth(player);", 1)])
    instrument(Path("src/ovl/st00/stage_entry_and_intro_cues.c"),
               [("Pool_player_in_use = 1u << 31;", "audit_birth(pl);", 1)])
    instrument(main/"game.c", [("lim = *vsync_lim;",
              "audit_frame(Frame_prim_bank[0] || Frame_skip_draw_otag[0] || Frame_skip_put_env);", 1)])
    camera = main/"camera.c"
    instrument(camera, [("Camera_work = Camera_saved_work;", "audit_cut();", 1)])
    source = camera.read_text()
    for name in ("scene_reset", "reset_to_player", "start_player", "reset_behind_player"):
        anchor = f"void Camera_{name}(void) {{"
        assert source.count(anchor) == 1
        source = source.replace(anchor, anchor + "\n    audit_cut();")
    camera.write_text(source)
    instrument(main/"world_draw.c", [
        ("Mesh_draw_gouraud_tris(PS1_P",
         "audit_mesh(1, pl, j-1, Player_mesh_part_indices[j-1], PS1_P(MeshHdr, CUR)->verts, OUT, 0);", 1),
        ("Model_draw_block_bounded(PS1_P",
         "audit_mesh(2, obj, i, obj[248+4*i], *(u32 *)(obj+136), SPAD(192), *(u8 *)SPAD(0x74));", 1),
        ("Model_draw_jointed_block(PS1_P",
         "audit_mesh(3, obj, i, obj[248+4*i], *(u32 *)(obj+136), SPAD(192), *(u8 *)SPAD(0x74));", 1),
        ("Mesh_draw_textured(PS1_P(MeshList, SW(0xE8) +",
         "audit_mesh(4, rec, 0, *(u16 *)(rec+42), *(u32 *)rec, SPAD(192), 0);", 1),
        ("Mesh_draw_textured(PS1_P(MeshList, SW(0xE8)),",
         "audit_mesh(4, rec, 0, 0, *(u32 *)rec, SPAD(192), 0);", 1)])
    KEYS.write_text(KEYS.read_text() + '\n#define N8_AUDIT\n#include "../../../../tests/interp_keys.c"\n')


def build(name):
    subprocess.run(["ninja", "-j4", "-f", "build/pc/build.ninja", str(GAME)], check=True)
    shutil.copy2(GAME, "build/" + name)


def control(source):
    lines = source.splitlines(True)
    hooks = [line for line in lines if b"PC_HOOK(key_" in line]
    if not hooks or any(not re.fullmatch(rb"\s*PC_HOOK\(key_\w+[^;]*\);(?: /\* PS1-layout \*/)?\s*", line)
                        for line in hooks):
        raise ValueError("missing or non-standalone key hook")
    return b"".join(line for line in lines if line not in hooks)


def binaries():
    if sys.flags.optimize or Path("build/audit").exists():
        raise RuntimeError("requires assertions and fresh MJS build")
    # Other tasks can land above N8 while its gate runs. Keep their changes
    # identical in both twins and remove only the N8 game hooks for the control.
    paths = [Path(p) for p in subprocess.check_output(
        ["git", "grep", "-l", "-F", "PC_HOOK(key_", "--", "src/main", "src/ovl"],
        text=True).splitlines()]
    assert len(paths) == 8
    saved = {p: p.read_bytes() for p in [*paths, KEYS]}
    try:
        build("off")
        KEYS.write_text(KEYS.read_text() + """
__attribute__((constructor)) static void enable_test(void) { pc_interp_keys_enable(true); }
""")
        build("on")
        KEYS.write_bytes(saved[KEYS])
        observe()
        build("audit")
        KEYS.write_bytes(saved[KEYS])
        for p in paths:
            p.write_bytes(control(saved[p]))
        build("base")
    finally:
        for p, data in saved.items():
            p.write_bytes(data)


def states(path, end):
    rows = []
    last = []
    for line in path.read_bytes().splitlines():
        if line.startswith(b"S "):
            if not line.startswith(f"S pass={len(rows)+1} ".encode()):
                raise ValueError((path, "missing or duplicate pass", len(rows)+1))
            rows.append(line)
        elif line.startswith(b"end "):
            last.append(line)
    if len(rows) != end or len(last) != 1 or not last[0].startswith(
            f"end pass={end} errors=0 midpass=0 reason=end_pass ".encode()):
        raise ValueError((path, len(rows), last))
    return rows


def compare(left, right):
    for n, (a, b) in enumerate(zip(left, right, strict=True), 1):
        if a != b:
            raise ValueError(("first differing pass", n, a, b))


def route(rows):
    records = [dict(re.findall(rb"(\w+)=(-?\d+)", row)) for row in rows]
    points = [(int(r[b"stage"]), int(r[b"area"]), int(r[b"flag606"])) for r in records]
    start = points.index((0, 3, 0))
    death = points.index((0, 3, 1), start)
    flight = next(n for n, p in enumerate(points) if n > death and p[0] == 2)
    assert flight < len(points)-1 and points[-1][:2] == (3, 1)


def run():
    binaries()
    times = {name: [] for name in ["base", "off", "on"]}
    prefix = "".join(line for line in Path("config/pc_play_area2.press").read_text().splitlines(True)
                     if line.startswith("pass:") and int(line.split(":")[1].split()[0]) < 740)
    for seed in range(6):
        end = 1200 if seed else END
        press = Path("config/pc_play_kattelox.press")
        order = list(times)
        if seed:
            rng = random.Random(seed)
            rng.shuffle(order)
            press = Path("build/random.press")
            keys = "UP LEFT DOWN RIGHT CROSS SQUARE R1 UP+SQUARE".split()
            press.write_text(prefix + "".join(f"pass:{t} {rng.choice(keys)},8\n"
                                             for t in range(740, end-8, 9)))
        else:
            order.append("audit")
        traces = {}
        for name in order:
            path = Path(f"build/{name}-{seed}.jev")
            start = time.monotonic()
            result = subprocess.run(["build/" + name, "--chd", "disks/us/MEGAMAN_LEGENDS.chd",
                            "--no-card1", "--no-audio", "--frames", str(end+1),
                            "--press-file", press, "--jev-log", path, "--jev-step", "1",
                            "--jev-from", "1", "--jev-end-pass", str(end)], check=True,
                            stdout=subprocess.PIPE if name == "audit" else None)
            elapsed = time.monotonic() - start
            if name == "audit":
                snaps = require_audit(result.stdout)
                for event in (("40/05", 16190, 651, True), ("00/00", 22272, 4584, False)):
                    if snaps[event] != 18:
                        raise ValueError(("missing placement", event, snaps[event]))
            if seed:
                times[name].append(round(elapsed, 4))
            traces[name] = states(path, end)
        if not seed:
            route(traces["base"])
        for name in order:
            if name != "base":
                compare(traces["base"], traces[name])
                subprocess.run([sys.executable, "tools/statecmp.py", "lines",
                                f"build/base-{seed}.jev", f"build/{name}-{seed}.jev"], check=True)
    for name, runs in times.items():
        print(name, runs, "median", statistics.median(runs))


def movement(values):
    x, y, *points = values
    if not (0 <= x <= 3 and 0 <= y <= 3 and len(points) == 12):
        raise ValueError(values)
    part = max(abs(points[i] / (1 << x) - points[i+3] / (1 << y)) for i in range(3))
    root = max(abs(points[i] - points[i+3]) for i in range(6, 9))
    return part, root, x != y


def p95(histogram):
    total = sum(histogram.values())
    seen = 0
    for speed in sorted(histogram):
        seen += histogram[speed]
        if seen * 100 >= 95 * total:
            return speed
    return 0


def classify(part, root, ordinary, speed):
    if root > 6 * speed:
        return "snap"
    if part > ordinary or root > speed:
        return "moving" if root else "articulation"
    return "ordinary"


def require_audit(output):
    from collections import Counter, defaultdict
    summaries = []
    expected = {}
    groups = defaultdict(Counter)
    events = Counter()
    snaps = Counter()
    misses = []
    retakes = []
    serial = 0
    for line in output.decode().splitlines():
        if line.startswith("pair "):
            _, kind, index, tick, slot, part, draw, previous, current, *values = line.split()
            serial += 1
            if int(index) != serial:
                raise ValueError(("missing or repeated pair", line))
            if int(previous) != int(current):
                raise ValueError("wrong spawn join: " + line)
            step = movement(list(map(int, values)))
            groups[kind][step] += 1
            events[kind, int(tick), step[1], step[2]] += 1
        elif line.startswith("kind "):
            _, kind, counts, pairs, changed = line.split()
            a, b = map(int, counts.split("/"))
            if kind in expected or a != b or not a:
                raise ValueError(line)
            expected[kind] = (a, int(pairs.removeprefix("pairs=")))
        elif line.startswith("N8 frames="):
            summaries.append(line)
            print(line)
        elif line.startswith(("miss ", "retake ")):
            (misses if line.startswith("miss ") else retakes).append(line)
            print(line)
    if len(summaries) != 1 or not summaries[0].endswith(" failures=0"):
        raise ValueError(("missing or invalid audit", summaries))
    totals = dict(pair.split("=") for pair in summaries[0].split()[1:])
    if len(misses) != 1 or not any(" slot=81 kind=80 site=4 " in line for line in retakes):
        raise ValueError("missing miss or pool retake evidence")
    counts = dict(pair.split("=") for pair in misses[0].split()[1:])
    if (int(counts["retakes"]) != len(retakes) or
            sum(int(counts[k]) for k in "new cut area load absent model kind draw".split())
            != int(counts["total"]) or int(counts["total"]) != int(totals["no_previous"])):
        raise ValueError("incomplete miss or retake counts")
    if (not expected or groups.keys() - expected.keys() or
            sum(n for n, _ in expected.values()) != int(totals["samples"]) or
            sum(n for _, n in expected.values()) != int(totals["matches"])):
        raise ValueError("missing kind evidence")
    speeds = {}
    for kind, (samples, pairs) in expected.items():
        hist = groups[kind]
        if sum(hist.values()) != pairs:
            raise ValueError(("missing pair evidence", kind))
        origins, roots = Counter(), Counter()
        for (part, root, changed), n in hist.items():
            origins[part] += n
            roots[root] += n
        ordinary, speed = p95(origins), p95(roots)
        speeds[kind] = speed
        above = Counter()
        for step, n in hist.items():
            part, root, changed = step
            cause = classify(part, root, ordinary, speed)
            if cause != "ordinary":
                above[cause, changed] += n
        print("distribution", kind, samples, pairs, "part95/max", ordinary, max(origins, default=0),
              "root95/max", speed, max(roots, default=0), "above", dict(above))
    for event, count in events.items():
        kind, tick, root, changed = event
        if classify(0, root, 0, speeds[kind]) == "snap":
            snaps[event] = count
            print("snap", event, count)
            # Independent Kattelox replay landmarks. A new discontinuity in
            # the two placement tracks needs review even with a stable ID.
            if kind in ("40/05", "00/00") and event not in {
                    ("40/05", 16190, 651, True), ("40/05", 18858, 264, False),
                    ("40/05", 21197, 270, False), ("00/00", 22272, 4584, False)}:
                raise ValueError(("unexpected displacement", event))
    return snaps


if __name__ == "__main__":
    run()

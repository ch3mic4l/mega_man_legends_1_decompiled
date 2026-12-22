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
                sys.stdout.buffer.write(result.stdout)
                require_audit(result.stdout)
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


def movement(line, p95):
    fields = dict(pair.split("=") for pair in line.split()[2:])
    def points(key):
        a, b = fields[key].split("->")
        return [tuple(map(int, p.strip("()").split(","))) for p in (a, b)]

    before, after = points("origin")
    start, end = points("pos")
    x, y = map(int, fields["scale"].split("/"))
    delta = max(abs(a-b) for a, b in zip(before, after, strict=True))
    if delta != int(fields["d"]) or len(before) != 3 or len(start) != 3 or len(end) != 3:
        raise ValueError(line)
    if fields["hit"] == "0" and int(fields["reset"]):
        return "invalidated"
    # Four 512-unit map cells of headroom above the kind's ordinary step.
    # Log even the headroom cases so the cutoff can be inspected afterwards.
    if delta <= 2048 + p95 and delta < 32768:
        return "within allowance"
    if delta < 32768 and x != y and max(x, y) <= 3 and min(x, y) >= 0:
        if (max(abs(a-b) for a, b in zip(start, end)) <= 1024 and
                max(abs(a/(1 << x)-b/(1 << y)) for a, b in zip(before, after)) <= 1024):
            return "draw scale"
    if (line.startswith("jump 00/00 pass=22272 area=3/1 slot=00 ") and
            start == (0, -1, 0) and end == (-4584, -1, 1431) and
            max(abs((b-a)-(d-c)) for a, b, c, d in zip(before, after, start, end)) <= 64):
        return "player placement"
    raise ValueError("unexplained movement: " + line)


def require_audit(output):
    summaries = [line for line in output.splitlines() if line.startswith(b"N8 frames=")]
    if len(summaries) != 1 or not summaries[0].endswith(b" failures=0"):
        raise ValueError(("missing or invalid audit", summaries))
    from collections import Counter
    limits, remaining, causes = {}, {}, Counter()
    lines = output.decode().splitlines()
    for line in lines:
        if line.startswith("kind "):
            _, kind, counts, pairs, changed, speed, jumps = line.split()
            if kind in limits:
                raise ValueError(line)
            limits[kind] = int(speed.removeprefix("p95upper="))
            remaining[kind] = int(jumps.removeprefix("jumps="))
    for line in lines:
        if line.startswith("jump "):
            kind = line.split()[1]
            remaining[kind] -= 1
            causes[kind, movement(line, limits[kind])] += 1
    if not causes or any(remaining.values()):
        raise ValueError(("missing jump evidence", remaining))
    print("movement", causes)


if __name__ == "__main__":
    run()

"""Run in a disposable MJS game-data checkout after configuring pc_game.

Each special loadout is staged, not earned. Only the replay copy gets the
equipment, mouse driver and probes. The game runs both attack handlers.

    crosshair.py            the mouse aims
    crosshair.py --stick    the right stick aims: the driver's counts reach the
                            game through the stick's part of pc_input_pass, pass
                            for pass the same look. The trials with real shots,
                            their twins and planted faults and the other
                            loadouts run; the turn sheets do not (a sweep with
                            no look has no crosshair with the stick: aim.h).
"""
import math
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path("src/pc")
BUILD = Path("build/pc")
FRAMES = 1760
DRIVER = """
    static unsigned tick, seed = 71237;
    focused = true;
    if (++tick >= (unsigned)atoi(getenv("START"))) {
        seed = seed * 1664525u + 1013904223u;
        motion_x = tick < (unsigned)atoi(getenv("START")) + 146 ? atoi(getenv("RATE")) : (int)(seed >> 27) - 15;
        if (tick == (unsigned)atoi(getenv("START"))) motion_x += atoi(getenv("TURN"));
        /* TILT and the jitter are the pitch the trials were measured at (4062dc120f turned the look's sign: counts down now aim down) */
        motion_y = -(tick == (unsigned)atoi(getenv("START")) ? atoi(getenv("TILT")) : tick < (unsigned)atoi(getenv("START")) + 146 ? 0 : tick % 32 == 0 ? (int)((seed >> 18) & 63) - 32 : 0);
    }
"""

PROBE = r"""
#include "hooks.h"
#include "../input/input.h"
#include "runtime.h"
#include <stdio.h>
#include <time.h>
extern s8 Game_stage[];
#include <stdlib.h>

extern u8 Pool_child_effect_records[];

static unsigned landings;
extern void (*landing_observer)(u8 *);
static void watch_landing(u8 *p) {
    for (int i = 0; i < 16; ++i) {
        if (p == Pool_child_effect_records + 268*i && ((u8 *)p)[2] == 133) {
            ++landings;
            fprintf(stderr, "BOUNCE %d\n", i);
            return;
        }
    }
}

void watch_pass(void);
void watch_pass(void) {
    if (getenv("GENERATE")) return;
    landing_observer = watch_landing;
    unsigned pass = pc_hooks_frames_completed();
    unsigned offset = atoi(getenv("OFFSET"));
    unsigned t = pass < offset ? 0 : pass - offset;
    int slot = atoi(getenv("SLOT"));
    if (slot != 1 && t == 1248) {
        extern void Stage_sync_player_sounds(void);
        PLW_U8(0x170) = PLW_U8(0x172) = slot;
        Stage_sync_player_sounds();
        PLW_U8(0x44F) = 1;
        Player_work[0x4FA + slot*8] = 200;
        Player_work[0x4FB + slot*8] = 0;
    }
    if (getenv("DRAW")) {
        u8 before[1024];
        memcpy(before, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(before));
        clock_t start = clock();
        probe_hit = 0;
        pc_crosshair_capture();
        clock_t elapsed = clock() - start;
        if (memcmp(before, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(before))) {
            fprintf(stderr, "scratch changed at %u\n", t);
            abort();
        }
        if (t >= 1349) {
            fprintf(stderr, "HIT %u %d %d %d %d\n", t, probe_hit,
                    probe_point[0], probe_point[1], probe_point[2]);
            fprintf(stderr, "COST %u %d %.3f\n", t, Game_stage[0],
                    1000000.0 * elapsed / CLOCKS_PER_SEC);
            Mark saved[2];
            memcpy(saved, marks, sizeof(saved));
            ignore_map = 1;
            pc_crosshair_capture();
            ignore_map = 0;
            PcOverlay bad;
            pc_overlay_clear(&bad, NULL);
            pc_crosshair_draw(&bad, D_80098934[0] == PS1_A(&Display_buffers[1]));
            if (bad.count == 4) {
                PcOverlayRect rect, full = {0,0,320,240};
                pc_overlay_item_rect(&bad.item[2], &full, &rect);
                fprintf(stderr, "FAULT %u %d %d\n", t, rect.x+rect.w/2, rect.y+rect.h/2);
            }
            else fprintf(stderr, "FAULT %u hidden\n", t);
            memcpy(marks, saved, sizeof(saved));
        }
    }
    unsigned long long h = 14695981039346656037ULL;
    for (size_t i = 0; i < sizeof(ps1ram); i += 8) {
        unsigned long long word;
        memcpy(&word, ps1ram + i, 8);
        h = (h ^ word) * 1099511628211ULL;
    }
    extern unsigned shot_count;
    static unsigned mouse_looks, stick_looks;
    if (pc_input_look_x() || pc_input_look_y()) {
        if (pc_input_look_mouse()) mouse_looks++;
        if (pc_input_look_stick()) stick_looks++;
    }
    if (t == FRAMES_END) fprintf(stderr, "LOOKS %u %u\n", mouse_looks, stick_looks);
    if (t == FRAMES_END) fprintf(stderr, "TOTAL %u %u\n", shot_count, landings);
    fprintf(stderr, "STATE %u %llx\n", pass, h);
    if (!getenv("DRAW") || t < 1349) return;
    PcOverlay list;
    pc_overlay_clear(&list, NULL);
    pc_crosshair_draw(&list, D_80098934[0] == PS1_A(&Display_buffers[1]));
    const MATRIX *m = MEMMAP_PTR(SCRATCHPAD(8));
    fprintf(stderr, "VIEW %u %d", t, list.count);
    if (list.count) {
        PcOverlayRect rect, full = {0,0,320,240};
        pc_overlay_item_rect(&list.item[2], &full, &rect);
        fprintf(stderr, " %d %d", rect.x + rect.w/2, rect.y + rect.h/2);
    }
    for (int i=0; i<3; i++) {
        for (int j=0; j<3; j++) fprintf(stderr, " %d", m->m[i][j]);
        fprintf(stderr, " %d", m->t[i]);
    }
    fprintf(stderr, " %u %d %d %d\n", pc_gte.ctrl[26] & 65535u,
            (s32)pc_gte.ctrl[24], (s32)pc_gte.ctrl[25], *(u8*)MEMMAP_PTR(SCRATCHPAD(0x74)));
    unsigned count = 0;
    for (int k=0;k<16;k++) {
        const u8 *q = Pool_child_effect_records + 268*k;
        if (!(q[0]&1) || q[2] != 128+slot) continue;
        ++count;
        fprintf(stderr,"SHOT %u %d %d %d",t,k,q[8],q[11]);
        for (int i=0;i<3;i++) fprintf(stderr," %d", ((const s16*)(q+20))[i]);
        for (int i=0;i<3;i++) fprintf(stderr," %d", ((const s16*)(q+68))[i]);
        fprintf(stderr," %d\n", q[0xC7]);
    }
    fprintf(stderr,"COUNT %u %u\n", t, count);
}
"""


def patch(path, old, new):
    text = path.read_text()
    if text.count(old) != 1:
        raise ValueError(f"missing or duplicate probe site {old}")
    path.write_text(text.replace(old, new))


def build():
    if not os.environ.get("GAME_WORK"):
        raise RuntimeError("probe edits require a disposable MJS game-data checkout")
    inp = ROOT / "features/input/input.c"
    main = ROOT / "game/pc_main.c"
    aim = ROOT / "features/aim/crosshair.c"
    patch(inp, "void pc_input_pass(void) {", "#include <stdlib.h>\nvoid pc_input_pass(void) {" + DRIVER)
    # --stick (STICK in the environment): what the driver put into the mouse's counts is the stick's deflection instead, the same units a pass
    patch(inp, "        stick_look(&x, &y);\n", """        stick_look(&x, &y);
        if (getenv("STICK")) {
            x = motion_x * mouse / stick;
            y = motion_y * mouse / stick;
            motion_x = motion_y = 0.0f;
        }
""")
    patch(inp, "    return pc_pad_sdl_gamepad_count() > 0;", '    return getenv("STICK") != NULL || pc_pad_sdl_gamepad_count() > 0;')
    patch(main, "    pc_crosshair_capture();", "    extern void watch_pass(void);\n    watch_pass();")
    # In scheme 1.0 the game installs no pass callback. Observe the
    # same boundary without installing aim handlers or taking mouse input;
    # with --aim-2.0 change_scheme puts on_aim_pass in its place.
    scheme = "    pc_option_on_change(PC_OPT_SCHEME, change_scheme);"
    patch(main, scheme, "    extern void watch_pass(void);\n    pc_hooks_set_pass_start(watch_pass);\n" + scheme)
    patch(aim, "static Mark marks[2];",
          "static Mark marks[2];\nstatic int ignore_map, probe_hit;\nstatic s16 probe_point[3];")
    restore = "memcpy(MEMMAP_PTR(SCRATCHPAD(0)), saved, sizeof(saved));"
    patch(aim, restore, "probe_hit = hit != 0; memcpy(probe_point, point, sizeof(probe_point));\n"
          '    if (!getenv("OMIT_RESTORE")) ' + restore)
    patch(aim, '#include "crosshair.h"', '#include "crosshair.h"\n#include <stdlib.h>')
    patch(aim, "hit = Map_probe_move_blocked", "hit = ignore_map ? 0 : Map_probe_move_blocked")
    patch(aim, "hit = Contact_move_effect", "hit = ignore_map ? 0 : Contact_move_effect")
    # Neither the overlay nor main can import a new host function.
    # Register the callback from the host before the first shot.
    collision = Path("src/main/collide_moji_hud.c")
    patch(collision, "s32 Contact_move_actor(u8 *rec) {", """
void (*landing_observer)(u8 *);
static s32 observed_move(u8 *rec);
s32 Contact_move_actor(u8 *rec) {
    s32 result = observed_move(rec);
    if (result && landing_observer) landing_observer(rec);
    return result;
}
static s32 observed_move(u8 *rec) {""")
    patch(aim, "if (!hit &&", "if (!ignore_map && !hit &&")
    spawn = Path("src/main/nearobj_slots.c")
    patch(spawn, "void Player_start_hit_effect(SVECTOR *vec,",
          "unsigned shot_count;\nvoid Player_start_hit_effect(SVECTOR *vec,")
    patch(spawn, "        *(s16 *)(fx + 0x1A) = side;",
          "        shot_count++;\n        *(s16 *)(fx + 0x1A) = side;")
    with aim.open("a") as out:
        out.write(PROBE.replace("FRAMES_END", str(FRAMES)))
    compile_game()


def compile_game():
    subprocess.run(["ninja", "-j4", "-f", "build/pc/build.ninja", "build/pc/pc_game"],
                   check=True, timeout=900)


GAME = ["build/pc/pc_game", "--chd", "disks/us/MEGAMAN_LEGENDS.chd"]
CARD = "crosshair.mcd"


def make_card():
    args = ["--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS",
            "--frames", "10000", "--save-at", "pass:8000", "0", "--save-card", CARD,
            "--save-stage", "14", "--save-entry", "0", "--save-pos", "-3179,-385,2816,0"]
    proc = subprocess.run(GAME + args, env=dict(os.environ, GENERATE="1", START="20000"),
                          capture_output=True, check=True, timeout=420)
    if not any(b"pc_game: saved " in line and b"result 0" in line for line in proc.stdout.splitlines()):
        raise ValueError(f"card not saved: {proc.stdout[-400:]!r}")


def route_prefix(source, slot):
    rows = source.splitlines(keepends=True)
    marker = f"pass:{1351 if slot == 1 else 1363} "
    sites = [i for i, row in enumerate(rows) if row.startswith(marker)]
    if len(sites) != 1 or rows[sites[0]].rstrip() != marker + "UP,6":
        raise ValueError(f"missing or repeated route cutoff {marker}")
    return "".join(rows[:sites[0]])


def replay(slot, draw, offset, tilt, turn=0, enabled=True, fire=True, movement=False, rate=1):
    start = 1351 if slot == 1 else 1384
    route = BUILD / "shots.press"
    route.write_text(route_prefix(Path("config/pc_play_death.press").read_text(), slot))
    log = BUILD / f"shot-{slot}-{draw}.log"
    env = dict(os.environ, SLOT=str(slot), START=str(start + offset), OFFSET=str(offset), TILT=str(tilt))
    env["TURN"] = str(turn)
    env["RATE"] = str(rate)
    env.pop("GENERATE", None)
    env.pop("DRAW", None)
    if draw:
        env["DRAW"] = "1"
    button = "SQUARE" if slot == 1 else "TRIANGLE"
    with log.open("w") as out:
        intro = ["--press-file", str(route)]
        if offset:
            intro = ["--card1", str(BUILD / "cards" / CARD), "--card1-scratch"]
            for when, key in [(400,"START"), (700,"DOWN"), (800,"CROSS"), (1100,"CROSS"), (1300,"CROSS"), (1500,"CROSS")]:
                intro.extend(["--press", f"cd:9+{when}", key])
        cmd = GAME + ["--frames", str(FRAMES + offset),
               *(["--aim-2.0"] if enabled else []), *intro]
        if fire:
            cmd.extend(["--press", f"pass:{offset+start+5}", button + ",130"])
        if movement:
            for t, key in [(1530, "UP+CROSS,24"), (1570, "UP,36"), (1610, "L2,50"),
                           (1670, "DOWN+CROSS,6"), (1700, "START,4")]:
                cmd.extend(["--press", f"pass:{t}", key])
        proc = subprocess.run(cmd, stdout=out, stderr=out, env=env, timeout=420)
    lines = log.read_text().splitlines()
    if proc.returncode:
        print(*lines[-15:], sep="\n")
        proc.check_returncode()
    return lines


def chain(lines, offset):
    rows = [line.split()[1:] for line in lines if line.startswith("STATE ")]
    if len(rows) != FRAMES + offset + 1:
        raise ValueError(f"incomplete pass history: {len(rows)} of {FRAMES + offset + 1}")
    for i, (t, h) in enumerate(rows):
        if int(t) != i or not int(h, 16):
            raise ValueError(f"missing pass {i}")
    return rows


def twin(a, b):
    for left, right in zip(a, b, strict=True):
        if left != right:
            raise ValueError(f"first difference at pass {left[0]}")


def project(view, point):
    h, x, y, shift = view[-4:]
    xyz = [sum(view[i+j]*point[j] for j in range(3))/4096 + view[i+3]/(1 << shift)
           for i in (0, 4, 8)]
    if xyz[2] <= 0 or not h:
        raise ValueError("invalid projection")
    return x/65536 + h*xyz[0]/xyz[2], y/65536 + h*xyz[1]/xyz[2]


def measure(lines, slot, expected_stage):
    views, marks, shots, faults, costs = {}, {}, {}, {}, []
    totals = []
    contacts = set()
    current = 1348
    count = 0
    for line in lines:
        tag, *fields = line.split() or [""]
        if tag == "BOUNCE":
            k, = map(int, fields)
            if slot != 5 or not 0 <= k < 16 or (current+1, k) in contacts:
                raise ValueError(line)
            contacts.add((current+1, k))
        elif tag == "TOTAL":
            totals.append(tuple(map(int, fields)))
        elif tag == "COST":
            t, stage, us = fields
            if (int(t) != current + 1 or int(t) != 1349 + len(costs)
                    or int(stage) != expected_stage or not 0 <= float(us) < math.inf):
                raise ValueError(line)
            costs.append(float(us))
        elif tag == "FAULT":
            t = int(fields[0])
            if t in faults or t != current + 1 or t != 1348 + len(costs):
                raise ValueError(line)
            if fields[1:] == ["hidden"]:
                faults[t] = None
            else:
                x, y = map(int, fields[1:])
                faults[t] = x, y
        elif tag == "VIEW":
            t, n, *data = map(int, fields)
            if t != current + 1 or t not in faults or t in views or n not in (0, 4) or len(data) != (18 if n else 16):
                raise ValueError(line)
            if n:
                marks[t] = data[:2]
            views[t] = data[-16:]
        elif tag == "SHOT":
            t, k, phase, age, *data = map(int, fields)
            if (t != current + 1 or t not in views or (t,k) in shots or len(data) != 7
                    or not 0 <= k < 16 or phase not in ((0,1,3) if slot == 5 else (0,1))):
                raise ValueError(line)
            shots[t,k] = phase, data
            count += 1
        elif tag == "COUNT":
            t, n = map(int, fields)
            if t != current + 1 or t not in views or n != count or t > FRAMES:
                raise ValueError(line)
            current, count = t, 0
    if (current != FRAMES or count or len(costs) != FRAMES - 1348 or len(faults) != len(views)
            or not contacts.issubset(shots)):
        raise ValueError("incomplete camera or timing history")
    starts = [(t,k) for (t,k), (phase, _) in shots.items() if phase == 0]
    if not starts or totals != [(len(starts), len(contacts))]:
        raise ValueError(f"launch count {len(starts)} disagrees with spawn hook {totals}")
    print("slot", slot, "capture us/pass", sum(costs)/len(costs), "max", max(costs))
    errors, faulty, intercepted = [], [], []
    tracks = [(t,k,t+1) for t,k in starts]
    if slot == 6:
        for t,k in starts:
            children = [j for j in range(16) if j != k and (t+1,j) in shots and (t,j) not in shots]
            if len(children) != 2:  # base level, one pair at +/-0x80
                raise ValueError(f"missing spread pair at {t}: {children}")
            tracks.extend((t,j,t+1) for j in children)
    seen = set(starts)
    for t,k,first in tracks:
        if t not in marks or t not in faults or (t+1,k) not in shots:
            raise ValueError(f"missing mark, fault or launched shot at {t}")
        origin = shots.get((t,k), shots[first,k])[1][:3]
        end = first
        if shots[end,k][0] == 0:
            raise ValueError(f"no launch at {t}")
        while shots[end,k][0] == 1 and (end+1,k) in shots:
            if shots[end+1,k][0] == 0:
                raise ValueError(f"slot reused before release at {end}")
            end += 1
        if end == FRAMES:
            raise ValueError(f"unfinished shot at {t}")
        seen.update((i,k) for i in range(first, end+1))
        contact = next((i for i in range(first,end+1) if (i,k) in contacts), end)
        if slot == 5 and shots[end,k][0] == 3 and (contact,k) not in contacts:
            raise ValueError(f"missing landing at {end}")
        last = shots[contact,k][1]
        truth = project(views[t], last[:3])
        delta = [a-b for a,b in zip(truth, marks[t], strict=True)]
        errors.append(delta)
        if last[-1]:
            intercepted.append(t)
        faulty.append([a-b for a,b in zip(truth, faults[t], strict=True)] if faults[t] else None)
        print("launch", slot, t, k, origin, "contact", contact, last[:3], "last", end,
              shots[end,k][1][:3], "enemy", last[-1],
              "mark", marks[t], "error %.3f" % math.hypot(*delta), "no-map", faulty[-1])
    if any(key not in seen and phase != 3 for key, (phase, _) in shots.items()):
        raise ValueError("untracked projectile")
    if slot == 2 and not intercepted:
        raise ValueError("missing enemy interception")
    def score(vectors):
        if slot in (2, 6):
            if len(vectors) < 2:
                raise ValueError("missing spread series")
            return math.hypot(*(sum(axis)/len(vectors) for axis in zip(*vectors, strict=True)))
        return max(math.hypot(*d) for d in vectors)

    return score(errors), "hidden" if None in faulty else score(faulty)


def survivor(lines, slot, stage, expected):
    marks = {}
    for line in lines:
        if line.startswith("VIEW "):
            _, t, count, *row = line.split()
            marks[t] = " ".join(row[:2]) if count == "4" else "hidden"
    edited = []
    for line in lines:
        if line.startswith("FAULT "):
            t = line.split()[1]
            line = f"FAULT {t} {marks[t]}"
        edited.append(line)
    _, value = measure(edited, slot, stage)
    if value != expected:
        raise ValueError(f"same marks scored differently: {value} vs {expected}")
    try:
        check_map_fault(value)
    except ValueError as exc:
        print("planted map-on survivor", slot, exc)
    else:
        raise ValueError("accepted map-on marks as map-off")


def termination_faults(lines, t, k):
    # Insert a late independent track into the empty tail. Keep both
    # counters consistent so the track guards themselves have to fire.
    def insert(at, index, phase):
        return f"SHOT {at} {index} {phase} 0 0 0 0 0 0 0 0"

    for reason, additions in [
            ("slot reused before release", {t+2: 0}),
            ("unfinished shot", {FRAMES-1: 0, FRAMES: 1}),
            ("untracked projectile", {FRAMES: 1})]:
        edited = []
        for line in lines:
            if line.startswith("TOTAL "):
                _, starts, bounces = line.split()
                line = f"TOTAL {int(starts)+list(additions.values()).count(0)} {bounces}"
            if line.startswith("SHOT ") and line.split()[1:3] == [str(t+2), str(k)] and t+2 in additions:
                line = insert(t+2, k, 0)
            if line.startswith("COUNT "):
                _, at, count = line.split()
                if int(at) in additions and int(at) != t+2:
                    edited.append(insert(at, k, additions[int(at)]))
                    line = f"COUNT {at} {int(count)+1}"
            edited.append(line)
        try:
            measure(edited, 1, 0)
        except ValueError as exc:
            if not str(exc).startswith(reason):
                raise
            print("planted termination:", exc)
        else:
            raise ValueError(f"accepted {reason}")


def limit(error):
    if not math.isfinite(error) or error > 4:
        raise ValueError(f"error {error!r} exceeds 4 PS1 pixels")


def check_map_fault(fault):
    if fault != "hidden" and not (math.isfinite(fault) and fault > 4):
        raise ValueError(f"map-off survived: {fault}")
    print("planted map-off FAIL", fault)


def hidden(lines):
    rows = [line.split()[1:] for line in lines if line.startswith("VIEW ")]
    if len(rows) != FRAMES - 1348:
        raise ValueError("missing disabled views")
    for t, row in enumerate(rows, 1349):
        if len(row) != 18 or row[:2] != [str(t), "0"]:
            raise ValueError(f"invalid disabled view at {t}")


def turn_sheet(sweep, rate=1, tilt=120, show=False):
    if [line for line in sweep if line.startswith("TOTAL ")] != ["TOTAL 0 0"]:
        raise ValueError("unexpected shot in turn sheet")
    rows = [list(map(int, line.split()[1:])) for line in sweep if line.startswith("VIEW ")]
    hits = [list(map(int, line.split()[1:])) for line in sweep if line.startswith("HIT ")]
    for name, records in (("view", rows), ("hit", hits)):
        if [row[0] for row in records] != list(range(1349, FRAMES+1)):
            raise ValueError(f"missing or unordered turn {name}")
    previous = None
    peak = (0, 0)
    back = []
    changes = []
    sides = []
    for t in range(1351, 1497):
        _, hit, x, y, z = hits[t-1349]
        _, count, u, v, *view = rows[t-1349]
        if hit != 1 or count != 4 or len(view) != 16:
            raise ValueError(f"missing corner hit or mark at {t}")
        dx, dy = (u-previous[0], v-previous[1]) if previous else (0, 0)
        surface = "left" if x == 2576 else "right" if x == 3056 else "floor" if y == -16 else "far"
        if previous and previous[2] != surface:
            changes.append((t, surface, dx, dy))
        else:
            peak = max(peak, (math.hypot(dx, dy), t))
        previous = u, v, surface
        if dx > 0 or dy < 0:
            back.append((t, dx, dy))
            if (rate, tilt, t) == (1, -40, 1443):
                raise ValueError("reversed turn at 1443")
        if show:
            print("TURN", rate, tilt, t, "hit", x, y, z, "mark", u, v, "move", dx, dy, surface)
        if 1405 <= t <= 1435:
            sides.append((t, x, z, dx, dy))
    if show:
        print("sheet", rate, tilt, "largest move", peak, "changes", changes, "back", back)
    if peak[0] > (math.sqrt(2) if not rate else 4):
        raise ValueError(f"jump on one surface {peak}")
    # A one-pixel component can cross a raster boundary even at rest.
    for t, dx, dy in back:
        if dx > 1 or dy < -1:
            raise ValueError(f"large reverse component at {t}")
    if (rate, tilt) != (1, 120):
        return
    # Stage 0, no recoil. The far contact is near z -7200. After the
    # corner the blocked points follow x 2576 toward the camera.
    side = False
    for t, x, z, dx, dy in sides:
        if -7220 <= z <= -7190 and x != 2576:
            if side:
                raise ValueError(f"returned to far wall at {t}")
        elif x == 2576 and z >= -7200:
            if t == 1405:
                raise ValueError("missing far wall")
            side = True
        else:
            raise ValueError(f"unknown surface at {t}")
    if not side:
        raise ValueError("missing side wall")

    for (_, _, last_z, _, _), (t, _, z, dx, dy) in zip(sides, sides[1:]):
        if dx > 0 or dy < 0:
            raise ValueError(f"reversed turn at {t}")
        if (dx or dy) and z == last_z:
            raise ValueError(f"mark moved at steady depth at {t}")


def scratch_fault():
    from unittest.mock import patch as mock

    with mock.dict(os.environ, OMIT_RESTORE="1"):
        try:
            replay(1, True, 0, 120, fire=False)
        except subprocess.CalledProcessError as exc:
            lines = (BUILD / "shot-1-True.log").read_text().splitlines()
            if not any(line.startswith("scratch changed at ") for line in lines):
                raise
            print("planted scratch: child exit", exc.returncode)
        else:
            raise ValueError("accepted missing scratch restore")


def trial(slot, offset, tilt, turn=0):
    stage = 14 if offset else 0
    print("trial", stage, slot, tilt, turn)
    on = replay(slot, True, offset, tilt, turn)
    a, b = chain(on, offset), chain(replay(slot, False, offset, tilt, turn), offset)
    twin(a, b)
    print("twin", slot, len(a), "passes equal")
    result = measure(on, slot, stage)
    print("score", slot, result, "looks: mouse %d, stick %d passes" % by_stick(on))
    off = replay(slot, True, offset, tilt, turn, enabled=False)
    chain(off, offset)
    hidden(off)
    print("aim disabled hidden", slot, FRAMES - 1348)
    try:
        hidden(on)
    except ValueError as exc:
        print("planted visible:", exc)
    else:
        raise ValueError("accepted visible sight with aim disabled")
    b[1400] = (b[1400][0], "0")
    try:
        twin(a, b)
    except ValueError as exc:
        print("planted state:", exc)
    else:
        raise ValueError("missed state change")
    if STICK and slot == 1 and tilt == 120:
        print("stick: no turn sheets (a sweep with no look has no crosshair with the stick)")
    if not STICK and slot == 1 and tilt == 120:
        for pitch in (-40, 120):
            for rate in (0, -4, 4, -1, 1):
                sweep = replay(slot, True, offset, pitch, fire=False, rate=rate)
                chain(sweep, offset)
                turn_sheet(sweep, rate, pitch, show=True)
                if (rate, pitch) in ((1, -40), (0, 120)):
                    mark = "152 133" if rate else "154 60"
                    bad = [f"VIEW 1443 4 {mark} " + line.split(" ", 5)[5]
                           if line.startswith("VIEW 1443 ") else line for line in sweep]
                    try:
                        turn_sheet(bad, rate, pitch)
                    except ValueError as exc:
                        print("planted sheet:", exc)
                    else:
                        raise ValueError("accepted hop at 1443")
        for bad_mark in ("156 58", "154 56"):
            bad = ["VIEW 1411 4 " + bad_mark + " " + line.split(" ", 5)[5]
                   if line.startswith("VIEW 1411 ") else line for line in sweep]
            try:
                turn_sheet(bad)
            except ValueError as exc:
                if str(exc) != "large reverse component at 1411":
                    raise
                print("planted reversal:", exc)
            else:
                raise ValueError("accepted two-pixel reversal")
        for bad in (on, ["VIEW 1411 4 0 0 " + line.split(" ", 5)[5]
                         if line.startswith("VIEW 1411 ") else line for line in sweep],
                    ["HIT 1411 1 2586 -368 -7189" if line.startswith("HIT 1411 ") else line for line in sweep],
                    ["HIT 1415 1 2576 -366 -7201" if line.startswith("HIT 1415 ") else line for line in sweep],
                    ["HIT " + line.split()[1] + " 1 2600 -368 -7215" if line.startswith("HIT ") else line for line in sweep],
                    ["VIEW 1411 4 154 59 " + line.split(" ", 5)[5]
                     if line.startswith("VIEW 1411 ") else line for line in sweep],
                    ["HIT 1420 1 2574 -351 -7215" if line.startswith("HIT 1420 ") else line for line in sweep],
                    ["HIT 1420 1 2600 -351 -7115" if line.startswith("HIT 1420 ") else line for line in sweep],
                    ["HIT 1405 1 2576 -351 -7115" if line.startswith("HIT 1405 ") else line for line in sweep],
                    ["HIT 1411 0 0 0 0" if line.startswith("HIT 1411 ") else line for line in sweep],
                    [line for line in sweep if not line.startswith("VIEW 1411 ")],
                    [line for line in sweep if not line.startswith("HIT 1411 ")]):
            try:
                turn_sheet(bad)
            except ValueError as exc:
                print("planted turn:", exc)
            else:
                raise ValueError("accepted invalid turn sheet")
    limit(result[0])
    check_map_fault(result[1])
    survivor(on, slot, stage, result[0])
    spawn = next(line.split() for line in on if line.startswith("SHOT ") and line.split()[3] == "0")
    t, k = map(int, spawn[1:3])
    if slot == 1 and not offset and tilt == -40:
        termination_faults(on, t, k)
    try:
        measure(on, slot, 0 if stage else 14)
    except ValueError as exc:
        print("planted wrong stage:", exc)
    else:
        raise ValueError("accepted a different stage")
    if slot == 2:
        no_enemy = [line.rsplit(" ", 1)[0] + " 0" if line.startswith("SHOT ") else line for line in on]
        try:
            measure(no_enemy, slot, stage)
        except ValueError as exc:
            print("planted enemy:", exc)
        else:
            raise ValueError("accepted missing enemy")
    prefixes = ["STATE ", "VIEW ", "TOTAL ", "COUNT ", "COST ", f"FAULT {t} ",
                f"SHOT {t} {k} ", f"SHOT {t+1} {k} "]
    if slot == 5:
        prefixes.append("BOUNCE ")
    for prefix in prefixes:
        missing = on.copy()
        del missing[next(i for i, line in enumerate(on) if line.startswith(prefix))]
        try:
            if prefix == "STATE ":
                chain(missing, offset)
            else:
                measure(missing, slot, stage)
        except ValueError as exc:
            print("planted omission", prefix, exc)
        else:
            raise ValueError(f"accepted missing {prefix}row")
    return result


def exercise(slot):
    # Extra loadouts exercise the real handlers without claiming an
    # endpoint oracle for attached, homing or non-projectile actions.
    on = replay(slot, True, 0, -40, movement=True)
    twin(chain(on, 0), chain(replay(slot, False, 0, -40, movement=True), 0))
    off = replay(slot, True, 0, -40, enabled=False, movement=True)
    chain(off, 0)
    hidden(off)
    def visible(lines):
        rows = [line.split()[1:] for line in lines if line.startswith("VIEW ")]
        if len(rows) != FRAMES - 1348:
            raise ValueError("missing exercise views")
        for t, row in enumerate(rows, 1349):
            if (row[:2] not in ([str(t), "0"], [str(t), "4"])
                    or len(row) != (20 if row[1] == "4" else 18)):
                raise ValueError(f"bad exercise view at {t}")
        return sum(row[1] == "4" for row in rows)
    n = visible(on)
    if not n or visible(off):
        raise ValueError(f"no on/off contrast for slot {slot}")
    try:
        visible([line for line in on if not line.startswith("VIEW 1500 ")])
    except ValueError as exc:
        print("planted exercise:", exc)
    else:
        raise ValueError("accepted missing exercise view")
    print("exercise", slot, "twin equal, visible", n, "disabled hidden")


def check_inputs():
    from unittest.mock import patch as mock

    with mock("subprocess.run", return_value=subprocess.CompletedProcess(GAME, 0, b"")):
        try:
            make_card()
        except ValueError as exc:
            print("planted card:", exc)
        else:
            raise ValueError("accepted missing save marker")
    for value in (4.0, 0, math.nan, math.inf):
        try:
            check_map_fault(value)
        except ValueError as exc:
            print("planted survivor:", exc)
        else:
            raise ValueError("accepted surviving map-off trial")

    for slot, cutoff in [(1, 1351), (2, 1363)]:
        marker = f"pass:{cutoff} UP,6\n"
        if route_prefix("start\n" + marker + "end\n", slot) != "start\n":
            raise ValueError("wrong route selection")
        for text in ("", marker*2, marker.replace("UP", "DOWN")):
            try:
                route_prefix(text, slot)
            except ValueError as exc:
                print("planted route", exc)
            else:
                raise ValueError("accepted bad route")
    # Exercise the actual subprocess policies without launching extra games.
    for name, call in [("build", compile_game), ("card", make_card),
                       ("game", lambda: replay(1, True, 0, 0))]:
        for fault in ("exit", "timeout", "missing"):
            def child(cmd, **kwargs):
                if fault == "timeout":
                    raise subprocess.TimeoutExpired(cmd, 1)
                if fault == "missing":
                    raise FileNotFoundError(cmd[0])
                result = subprocess.CompletedProcess(cmd, 7, b"")
                if kwargs.get("check"):
                    result.check_returncode()
                return result

            with mock("subprocess.run", child):
                try:
                    call()
                except (subprocess.SubprocessError, FileNotFoundError) as exc:
                    print("planted", name, fault, type(exc).__name__)
                else:
                    raise ValueError(f"ignored {name} {fault}")


STICK = False


def by_stick(lines):
    """--stick: the mouse never looked and the stick did. The driver's own count of each (LOOKS, at the last pass) says so, not the crosshair."""
    rows = [line.split()[1:] for line in lines if line.startswith("LOOKS ")]
    if len(rows) != 1 or len(rows[0]) != 2:
        raise ValueError(f"missing or repeated LOOKS row: {rows}")
    mouse, stick = map(int, rows[0])
    if STICK and (mouse or stick < 100) or not STICK and (stick or mouse < 100):
        raise ValueError(f"the wrong device looked: mouse {mouse}, stick {stick} passes")
    return mouse, stick


if __name__ == "__main__":
    if sys.argv[1:2] == ["--stick"]:
        STICK = True
        os.environ["STICK"] = "1"
        del sys.argv[1]
    if sys.argv[1:] not in ([], ["--queued-contact"]):
        raise SystemExit("usage: crosshair.py [--stick] [--queued-contact]")
    check_inputs()
    build()
    # Reproduce the separate dynamic hit-queue limitation at the entry
    # object. Keep the same four-pixel assertion for this diagnostic.
    if sys.argv[1:]:
        make_card()
        trial(1, 5600, 0)
        raise SystemExit(0)
    scratch_fault()
    results = []
    failures = []
    for slot, offset, tilt in [(i, 0, -40) for i in (1, 2, 5, 6, 10)] + [(1, 0, 120), (1, 0, -160), (1, 5600, 0)]:
        try:
            if offset:
                make_card()
            # Turn left from the entry object toward the side wall.
            results.append(trial(slot, offset, tilt, -1024 if offset else 0))
        except Exception as exc:
            print("FAILED", slot, offset, tilt, repr(exc))
            failures.append((slot, offset, tilt))
    for slot in (1, 3, 4, 7, 8, 9, 11, 12, 13):
        try:
            exercise(slot)
        except Exception as exc:
            print("FAILED exercise", slot, repr(exc))
            failures.append((slot, "exercise"))
    if failures:
        raise ValueError(f"failed trials {failures}")
    peak = max(error for error, _ in results)
    limit(peak)
    limit(4.0)
    for fault_value in (math.nextafter(4.0, math.inf), math.nan):
        try:
            limit(fault_value)
        except ValueError as exc:
            print("planted error:", exc)
        else:
            raise ValueError("accepted planted projection error")
    print(f"launch PASS {peak:.3f} px, map-off refused in {len(results)} trials")

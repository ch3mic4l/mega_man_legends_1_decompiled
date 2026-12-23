"""Run in a disposable MJS game-data checkout after configuring pc_game.

The second loadout is staged, not earned. Only the replay copy gets the
equipment, mouse driver and probes. The game runs both attack handlers.
"""
import math
import os
from pathlib import Path
import subprocess

ROOT = Path("src/pc")
BUILD = Path("build/pc")
FRAMES = 1600
DRIVER = """
    static unsigned tick, seed = 71237;
    focused = true;
    if (++tick >= (unsigned)atoi(getenv("START"))) {
        seed = seed * 1664525u + 1013904223u;
        motion_x = (int)(seed >> 27) - 15;
        motion_y = tick % 32 == 0 ? (int)((seed >> 18) & 63) - 32 : 0;
    }
"""

PROBE = r"""
#include "hooks.h"
#include "runtime.h"
#include <stdio.h>
#include <stdlib.h>

extern u8 Pool_child_effect_records[];

void watch_pass(void);
void watch_pass(void) {
    unsigned t = pc_hooks_frames_completed();
    int slot = atoi(getenv("SLOT"));
    if (slot == 2 && t == 1248) {
        extern void Stage_sync_player_sounds(void);
        PLW_U8(0x170) = PLW_U8(0x172) = 2;
        Stage_sync_player_sounds();
        PLW_U8(0x44F) = 1;
        PLW_U8(0x50A) = 200;
        PLW_U8(0x50B) = 0;
    }
    if (slot == 2 && t >= 1388 && t < 1420)
        fprintf(stderr, "ATTACK %u slot=%u flags=%u allowed=%u frame=%u phase=%u ammo=%u held=%u\n",
                t, PLW_U8(0x170), PLW_U8(0x174), PLW_U8(0x175), PLW_U8(0x100),
                PLW_U8(0x178), PLW_U8(0x50A), PLW_U8(0x11D));
    if (getenv("DRAW")) {
        pc_crosshair_capture();
        if (t >= 1349) {
            Mark saved[2];
            memcpy(saved, marks, sizeof(saved));
            stale_camera = 1;
            pc_crosshair_capture();
            stale_camera = 0;
            PcOverlay bad;
            pc_overlay_clear(&bad, NULL);
            pc_crosshair_draw(&bad, D_80098934[0] == PS1_A(&Display_buffers[1]));
            if (bad.count == 4) {
                PcOverlayRect rect, full = {0,0,320,240};
                pc_overlay_item_rect(&bad.item[2], &full, &rect);
                fprintf(stderr, "FAULT %u %d %d\n", t, rect.x+rect.w/2, rect.y+rect.h/2);
            }
            memcpy(marks, saved, sizeof(saved));
        }
        memcpy(&previous_view, MEMMAP_PTR(SCRATCHPAD(8)), sizeof(previous_view));
        memcpy(previous_view.t, MEMMAP_PTR(SCRATCHPAD(0x30)), sizeof(previous_view.t));
    }
    unsigned long long h = 14695981039346656037ULL;
    for (size_t i = 0; i < sizeof(ps1ram); i += 8) {
        unsigned long long word;
        memcpy(&word, ps1ram + i, 8);
        h = (h ^ word) * 1099511628211ULL;
    }
    extern unsigned shot_count;
    if (t == FRAMES_END) fprintf(stderr, "TOTAL %u\n", shot_count);
    fprintf(stderr, "STATE %u %llx\n", t, h);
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
    for (int k=0;k<16;k++) {
        const u8 *q = Pool_child_effect_records + 268*k;
        if (!(q[0]&1) || q[2] != 128+slot || q[8]>1) continue;
        fprintf(stderr,"SHOT %u %d %d %d",t,k,q[8],q[11]);
        for (int i=0;i<3;i++) fprintf(stderr," %d", ((const s16*)(q+20))[i]);
        for (int i=0;i<3;i++) fprintf(stderr," %d", ((const s16*)(q+68))[i]);
        fprintf(stderr,"\n");
    }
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
    patch(main, "    pc_crosshair_capture();", "    extern void watch_pass(void);\n    watch_pass();")
    patch(aim, "static Mark marks[2];",
          "static Mark marks[2];\nstatic MATRIX previous_view;\nstatic int stale_camera;")
    patch(aim, "    double world[3], camera[3];",
          "    if (stale_camera) { view = &previous_view; translation = view->t; }\n"
          "    double world[3], camera[3];")
    spawn = Path("src/main/nearobj_slots.c")
    patch(spawn, "void Player_start_hit_effect(SVECTOR *vec,",
          "unsigned shot_count;\nvoid Player_start_hit_effect(SVECTOR *vec,")
    patch(spawn, "        *(s16 *)(fx + 0x1A) = side;",
          "        shot_count++;\n        *(s16 *)(fx + 0x1A) = side;")
    with aim.open("a") as out:
        out.write(PROBE.replace("FRAMES_END", str(FRAMES)))
    subprocess.run(["ninja", "-j4", "-f", "build/pc/build.ninja", "build/pc/pc_game"], check=True)


def replay(slot, draw):
    start = 1351 if slot == 1 else 1384
    route = BUILD / "shots.press"
    source = Path("config/pc_play_death.press").read_text()
    marker = f"pass:{1351 if slot == 1 else 1363} "
    if source.count(marker) != 1:
        raise ValueError(f"missing or repeated route cutoff {marker}")
    route.write_text(source.split(marker)[0])
    log = BUILD / f"shot-{slot}-{draw}.log"
    env = dict(os.environ, SLOT=str(slot), START=str(start))
    env.pop("DRAW", None)
    if draw:
        env["DRAW"] = "1"
    button = "SQUARE" if slot == 1 else "TRIANGLE"
    with log.open("w") as out:
        cmd = ["build/pc/pc_game", "--chd", "disks/us/MEGAMAN_LEGENDS.chd", "--frames", str(FRAMES),
               "--aim-2.0", "--press-file", str(route), "--press", f"pass:{start+5}", button + ",180"]
        proc = subprocess.run(cmd, stdout=out, stderr=out, env=env)
    lines = log.read_text().splitlines()
    if proc.returncode:
        print(*lines[-15:], sep="\n")
        proc.check_returncode()
    return lines


def chain(lines):
    rows = [line.split()[1:] for line in lines if line.startswith("STATE ")]
    if len(rows) != FRAMES + 1:
        raise ValueError("incomplete pass history")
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


def measure(lines, slot):
    views, marks, shots, faults = {}, {}, {}, {}
    totals = []
    for line in lines:
        if line.startswith("TOTAL "):
            totals.append(int(line[6:]))
        if line.startswith("FAULT "):
            t, x, y = map(int, line.split()[1:])
            if t in faults:
                raise ValueError(line)
            faults[t] = x, y
        if line.startswith("VIEW "):
            t, count, *data = map(int, line.split()[1:])
            if t in views or count not in (0, 4) or len(data) != (18 if count else 16):
                raise ValueError(line)
            if count:
                marks[t] = data[:2]
            views[t] = data[-16:]
        if line.startswith("SHOT "):
            t, k, phase, age, *data = map(int, line.split()[1:])
            if (t,k) in shots or len(data) != 6:
                raise ValueError(line)
            shots[t,k] = phase, age, data
    if list(views) != list(range(1349, FRAMES+1)):
        raise ValueError("missing camera pass")
    launches = sum(phase == 0 for phase, _, _ in shots.values())
    if totals != [launches]:
        raise ValueError(f"launch count {launches} disagrees with spawn hook {totals}")
    errors, stale, directions = [], [], set()
    for (t,k), (phase, _, spawn) in shots.items():
        if phase:
            continue
        if (t+1, k) not in shots or t not in faults:
            raise ValueError(f"missing velocity or fault at {t}")
        active, age, row = shots[t+1,k]
        if active != 1 or row[:3] != spawn[:3] or t not in marks:
            raise ValueError(f"missing launch or mark at {t}: {active} {row} {spawn}")
        steps = 18 if slot == 1 else age
        if steps <= 0 or not any(row[3:]):
            raise ValueError(f"empty shot at {t}")
        end = [row[i]+steps*row[i+3]/256 for i in range(3)]
        truth = project(views[t], end)
        error = math.dist(truth, marks[t])
        errors.append(error)
        stale.append(math.dist(truth, faults[t]))
        directions.add(tuple(row[3:]))
        print("launch", slot, t, row[:3], row[3:], steps, marks[t], "error %.3f stale %.3f" % (error, stale[-1]))
    if len(directions) < 12:
        raise ValueError(f"only {len(directions)} directions for slot {slot}")
    print(f"slot {slot}: {len(directions)} directions, max {max(errors):.3f}, stale {max(stale):.3f}")
    return errors, stale


def limit(error):
    if not math.isfinite(error) or error > 4:
        raise ValueError(f"error {error!r} exceeds 4 PS1 pixels")


if __name__ == "__main__":
    build()
    runs = []
    for slot in (1, 2):
        on = replay(slot, True)
        a, b = chain(on), chain(replay(slot, False))
        twin(a, b)
        print("twin", slot, len(a), "passes equal")
        b[1400] = (b[1400][0], "0")
        try:
            twin(a, b)
        except ValueError as exc:
            print("planted state:", exc)
        else:
            raise ValueError("missed state change")
        spawn = next(line.split() for line in on if line.startswith("SHOT ") and line.split()[3] == "0")
        t, k = map(int, spawn[1:3])
        for prefix in ("STATE ", "VIEW ", "TOTAL ", f"FAULT {t} ", f"SHOT {t} {k} ", f"SHOT {t+1} {k} "):
            missing = on.copy()
            del missing[next(i for i, line in enumerate(on) if line.startswith(prefix))]
            try:
                if prefix == "STATE ":
                    chain(missing)
                else:
                    measure(missing, slot)
            except ValueError as exc:
                print("planted omission", prefix, exc)
            else:
                raise ValueError(f"accepted missing {prefix}row")
        runs.append((on, slot))
    results = [measure(lines, slot) for lines, slot in runs]
    peak = max(max(errors) for errors, _ in results)
    fault = max(max(stale) for _, stale in results)
    limit(peak)
    limit(4.0)
    for fault_value in (math.nextafter(4.0, math.inf), fault):
        try:
            limit(fault_value)
        except ValueError as exc:
            print("planted error:", exc)
        else:
            raise ValueError("accepted planted projection error")
    print(f"launch PASS {peak:.3f} px, planted previous camera FAIL {fault:.3f} px")

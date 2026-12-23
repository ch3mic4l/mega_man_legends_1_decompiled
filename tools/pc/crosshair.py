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
    if (slot == 2 && t == 1348) {
        FILE *f = fopen("build/us/ovl/shl_02.bin", "rb");
        if (!f || fread(PS1_P(u8, PS1_OVL_WINDOW_FIRST), 1, 4096, f) != 4096 ||
            fgetc(f) != EOF || fclose(f)) abort();
        PLW_U8(0x170) = PLW_U8(0x172) = 2;
        PLW_U8(0x44F) = 1;
        PLW_U8(0x50A) = 200;
        PLW_U8(0x50B) = 0;
    }
    if (getenv("DRAW")) pc_crosshair_capture();
    unsigned long long h = 14695981039346656037ULL;
    for (size_t i = 0; i < sizeof(ps1ram); i += 8) {
        unsigned long long word;
        memcpy(&word, ps1ram + i, 8);
        h = (h ^ word) * 1099511628211ULL;
    }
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
    inp = ROOT / "features/input/input.c"
    main = ROOT / "game/pc_main.c"
    aim = ROOT / "features/aim/crosshair.c"
    patch(inp, "void pc_input_pass(void) {", "#include <stdlib.h>\nvoid pc_input_pass(void) {" + DRIVER)
    patch(main, "    pc_crosshair_capture();", "    extern void watch_pass(void);\n    watch_pass();")
    with aim.open("a") as out:
        out.write(PROBE)
    subprocess.run(["ninja", "-j4", "-f", "build/pc/build.ninja", "build/pc/pc_game"], check=True)


def replay(slot, draw):
    start = 1351 if slot == 1 else 1384
    route = BUILD / "shots.press"
    source = Path("config/pc_play_death.press").read_text()
    route.write_text(source.split(f"pass:{1351 if slot == 1 else 2401} ")[0])
    log = BUILD / f"shot-{slot}-{draw}.log"
    env = dict(os.environ, SLOT=str(slot), START=str(start))
    env.pop("DRAW", None)
    if draw:
        env["DRAW"] = "1"
    button = "SQUARE" if slot == 1 else "TRIANGLE"
    with log.open("w") as out:
        cmd = ["build/pc/pc_game", "--chd", "disks/us/MEGAMAN_LEGENDS.chd", "--frames", "1920",
               "--aim-2.0", "--press-file", str(route), "--press", f"pass:{start+5}", button + ",480"]
        proc = subprocess.run(cmd, stdout=out, stderr=out, env=env)
    lines = log.read_text().splitlines()
    if proc.returncode:
        print(*lines[-15:], sep="\n")
        proc.check_returncode()
    return lines


def chain(lines):
    rows = [line.split()[1:] for line in lines if line.startswith("STATE ")]
    if not rows or int(rows[0][0]) > 1 or int(rows[-1][0]) < 1850:
        raise ValueError("incomplete pass history")
    for i, (t, h) in enumerate(rows, int(rows[0][0])):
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
    views, marks, shots = {}, {}, {}
    for line in lines:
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
    errors, stale, directions = [], [], set()
    for (t,k), (phase, _, spawn) in shots.items():
        if phase:
            continue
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
        stale.append(math.dist(project(views[t-1], end), marks[t]))
        directions.add(tuple(row[3:]))
        print("launch", slot, t, row[:3], row[3:], steps, marks[t], "error %.3f stale %.3f" % (error, stale[-1]))
    if len(directions) < 6:
        raise ValueError(f"only {len(directions)} directions for slot {slot}")
    print(f"slot {slot}: {len(directions)} directions, max {max(errors):.3f}, stale {max(stale):.3f}")
    return errors, stale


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
        runs.append((on, slot))
    results = [measure(lines, slot) for lines, slot in runs]
    peak = max(max(errors) for errors, _ in results)
    fault = max(max(stale) for _, stale in results)
    if peak > 4 or fault <= 4:
        raise ValueError(f"peak {peak:.3f}, stale {fault:.3f}, limit 4 px")
    print(f"launch PASS {peak:.3f} px, planted previous camera FAIL {fault:.3f} px")

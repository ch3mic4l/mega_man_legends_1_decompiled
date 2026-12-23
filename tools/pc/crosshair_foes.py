"""Real shots at real targets against the sight (docs/pc-port.md, "2.0 aim").

Run in a disposable MJS game-data checkout after configuring pc_game. The
replay copy steers the mouse at the nearest target the game has registered,
keeps the player alive and fires; the game launches and ends every shot.
"""
from concurrent.futures import ThreadPoolExecutor
import math
import os
from pathlib import Path
import re
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import crosshair as base
import stage_spawns

LOGS = base.BUILD / "foes"

PROBE = r"""
#include "actorhelpers.h"
#include "crosshair.h"
#include "gamedb.h"
#include "runtime.h"
#include <math.h>
#include <stdio.h>
#define ENV(name) (getenv(name) ? atoi(getenv(name)) : 0)
extern u8 Pool_child_effect_records[];
extern s8 Game_stage[];
u8 *Nearobj_lookup_id(s32 id);
int foe_mark(int *x, int *y);
extern double foe_world[3];
extern s16 foe_path[260][3];
extern int foe_steps;
static int foe_id = -1;
extern void (*foe_solid_observer)(u32, u32, s32);
extern void (*foe_map_observer)(u8 *);

/* What ends a shot, told by the game's own code as it happens: the shot's record keeps neither. */
static int foe_shot(const u8 *rec) {
    long at = rec - Pool_child_effect_records;
    return at >= 0 && at < 268 * 16 && at % 268 == 0 ? (int)(at / 268) : -1;
}
static void foe_solid_hit(u32 target, u32 obj, s32 hit) {
    int k = foe_shot(PS1_P(u8, target));
    if (k >= 0) fprintf(stderr, "SOLIDHIT %u %d %u %d\n", pc_hooks_frames_completed(), k, AT8(PS1_P(u8, obj), 1), (s16)hit);
}
static void foe_map_hit(u8 *rec) {
    int k = foe_shot(rec);
    if (k >= 0) fprintf(stderr, "MAPHIT %u %d\n", pc_hooks_frames_completed(), k);
}

static int fault(const char *name) {
    const char *planted = getenv("FAULT");
    return planted != NULL && strcmp(planted, name) == 0;
}
static u8 foe_flying[16];

static int foe_row(unsigned k) {
    return spheres[k].link >> 24 >= 0x20 && sphere_values[k] >> 24 != 0 &&
           ((Nearobj_pair_class_masks[spheres[k].flags >> 13] << 2) & 0x80);
}

/* The look that turns the muzzle's line onto the nearest target. It stands from 6 passes before each press of the fire button to 12 after
 * it: the mark of the launch pass is judged, and the same pass's look would still turn the shot. The arm goes up for the shot, so the
 * line is laid from where the muzzle was at the last launch. */
static s16 muzzle_rise[3];
static int muzzle_known;
static void foe_steer(float *dx, float *dy) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    int slot = ENV("SLOT"), best = -1;
    s16 muzzle[3];
    double nearest = 1e9;
    if (pc_hooks_frames_completed() < (unsigned)ENV("BEGIN") + 100) return;
    memcpy(muzzle, slot == 1 ? &PLW_U8(0x3E0) : &PLW_U8(0x3C8), 6);
    if (muzzle_known) {
        muzzle[0] = (s16)(pl->pos.x + muzzle_rise[0]);
        muzzle[1] = (s16)(pl->pos.y + muzzle_rise[1]);
        muzzle[2] = (s16)(pl->pos.z + muzzle_rise[2]);
    }
    int press = (int)pc_hooks_frames_completed() - ENV("BEGIN") - 154;
    if (press >= 0 && press % 40 < 18) return;
    for (unsigned k = 0; k < sphere_count; k++) {
        if (!foe_row(k)) continue;
        double d = hypot(spheres[k].x - pl->pos.x, spheres[k].z - pl->pos.z);
        if ((int)(spheres[k].link >> 24) == foe_id) d -= 400;
        if (d < nearest) { nearest = d; best = (int)k; }
    }
    if (getenv("HOLD") && pc_hooks_frames_completed() >= (unsigned)ENV("HOLD")) return; /* the aim stands, the enemies walk */
    if (best < 0) { *dx = 1; return; }
    foe_id = (int)(spheres[best].link >> 24);
    double x = spheres[best].x - muzzle[0], y = spheres[best].y - muzzle[1], z = spheres[best].z - muzzle[2];
    double flat = hypot(x, z), aside = ENV("ASIDE");
    if (getenv("SEED")) { /* one point near the target per shot: the edges, not only the middle */
        unsigned n = (unsigned)(press + 200) / 40 * 2654435761u + (unsigned)ENV("SEED") * 40503u;
        int reach = 3 * (spheres[best].flags & 0x1FF) * 4;
        n ^= n >> 15;
        aside = (int)(n % (unsigned)(2 * reach + 1)) - reach;
        y += (int)((n >> 12) % 241) - 120;
    }
    if (flat < 1) return;
    double ax = x + aside * z / flat, az = z - aside * x / flat;
    double pitch = atan2(y, flat) * 2048 / M_PI;
    if (slot == 10) {
        double speed = Weapon_get_slot_range(Player_work, slot), miss = 1e9;
        for (int p = -512; p <= 512; p += 4) {
            double a = (p - 128) * M_PI / 2048, n = flat / (speed * cos(a));
            double m = fabs(speed * sin(a) * n + n * (n + 1) - y);
            if (m < miss) { miss = m; pitch = p; }
        }
    }
    int turn = ((int)lround(atan2(-ax, -az) * 2048 / M_PI) - pl->rot.y) & 0xFFF;
    if (turn > 2048) turn -= 4096;
    PcAimCrosshair aim;
    pc_aim_crosshair(&aim);
    *dx = (float)turn;
    *dy = -(float)(lround(pitch) - aim.pitch);
}

void foe_look(float *dx, float *dy);
void foe_look(float *dx, float *dy) {
    foe_steer(dx, dy);
    if (*dx != 0 || *dy != 0) fprintf(stderr, "LOOK %u %.0f %.0f\n", pc_hooks_frames_completed(), *dx, *dy);
}

void foe_watch(void);
void foe_watch(void) {
    unsigned pass = pc_hooks_frames_completed(), begin = (unsigned)ENV("BEGIN");
    int slot = ENV("SLOT"), x, y;
    if (getenv("GENERATE")) return;
    foe_solid_observer = foe_solid_hit;
    foe_map_observer = foe_map_hit;
    /* the recorded routes were played without the option: it comes on where the measuring starts */
    if (pass < begin && pc_aim_on()) pc_aim_set(0);
    if (pass == begin) pc_aim_set(1);
    if (pass >= begin) ((PL_WORK *)Player_work)->life = ((PL_WORK *)Player_work)->life_max; /* staged: he does not die */
    if (slot != 1 && pass == begin) {
        extern void Stage_sync_player_sounds(void);
        PLW_U8(0x170) = PLW_U8(0x172) = (u8)slot;
        Stage_sync_player_sounds();
        PLW_U8(0x44F) = 1;
        Player_work[0x4FA + slot * 8] = 200;
        Player_work[0x4FB + slot * 8] = 0;
    }
    if (getenv("DRAW")) {
        u8 before[1024];
        memcpy(before, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(before));
        PcGte gte = pc_gte;
        clock_t clock_start = clock();
        pc_crosshair_capture();
        double us = 1e6 * (double)(clock() - clock_start) / CLOCKS_PER_SEC;
        if (memcmp(before, MEMMAP_PTR(SCRATCHPAD(0)), sizeof(before))) fprintf(stderr, "scratch changed at %u\n", pass), abort();
        if (memcmp(&gte, &pc_gte, sizeof(gte))) fprintf(stderr, "GTE changed at %u\n", pass), abort();
        if (pass >= begin) {
            int shown = foe_mark(&x, &y);
            fprintf(stderr, "MARK %u %d %d %d %.1f %u %u %.0f %.0f %.0f\n", pass, shown, shown ? x : 0, shown ? y : 0, us, sphere_count,
                    solid_count, foe_world[0], foe_world[1], foe_world[2]);
            no_targets = 1;
            pc_crosshair_capture();
            no_targets = 0;
            shown = foe_mark(&x, &y);
            fprintf(stderr, "WALL %u %d %d %d %.0f %.0f %.0f\n", pass, shown, shown ? x : 0, shown ? y : 0, foe_world[0], foe_world[1], foe_world[2]);
            pc_crosshair_capture();
        }
    }
    if (fault("write") && pass == begin + 200) ps1ram[0x1FFFF0] ^= 1;
    unsigned long long h = 14695981039346656037ULL, word;
    for (size_t i = 0; i < PS1_RAM_SIZE; i += 8) {
        memcpy(&word, ps1ram + i, 8);
        h = (h ^ word) * 1099511628211ULL;
    }
    fprintf(stderr, "STATE %u %llx\n", pass, h);
    if (!getenv("DRAW") || pass < begin) return;
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    const MATRIX *m = MEMMAP_PTR(SCRATCHPAD(8));
    const s32 *t = MEMMAP_PTR(SCRATCHPAD(0x30));
    if (pass % 50 == 0) fprintf(stderr, "PLACE %u %d %d %d %d %d\n", pass, Game_stage[0], pl->pos.x, pl->pos.y, pl->pos.z, pl->rot.y);
    fprintf(stderr, "VIEW %u", pass);
    for (int i = 0; i < 3; i++) fprintf(stderr, " %d %d %d %d", m->m[i][0], m->m[i][1], m->m[i][2], t[i]);
    fprintf(stderr, " %u %d %d 0\n", pc_gte.ctrl[26] & 65535u, (s32)pc_gte.ctrl[24], (s32)pc_gte.ctrl[25]);
    int busy = 0;
    for (int k = 0; k < 16; k++) {
        const u8 *q = Pool_child_effect_records + 268 * k;
        /* where the game left the shot when it freed it: after the contact's push */
        if (foe_flying[k] && !(q[0] & 1)) fprintf(stderr, "SPARK %u %d %d %d %d %d\n", pass, k, AT16(q, 20), AT16(q, 22), AT16(q, 24), (u16)AT16(q, 0x7C));
        foe_flying[k] = (q[0] & 1) && q[2] == 128 + slot;
        if (!foe_flying[k]) continue;
        busy = 1;
        if (q[8] == 0) {
            muzzle_known = 1;
            muzzle_rise[0] = (s16)(AT16(q, 20) - pl->pos.x);
            muzzle_rise[1] = (s16)(AT16(q, 22) - pl->pos.y);
            muzzle_rise[2] = (s16)(AT16(q, 24) - pl->pos.z);
            fprintf(stderr, "PATH %u", pass);
            for (int n = 0; n < foe_steps; n++) fprintf(stderr, " %d,%d,%d", foe_path[n][0], foe_path[n][1], foe_path[n][2]);
            fprintf(stderr, "\n");
        }
        fprintf(stderr, "SHOT %u %d %d %d %d %d %d %d %d\n", pass, k, q[8], AT16(q, 20), AT16(q, 22), AT16(q, 24), q[0xC7],
                (u16)AT16(q, 0x7C), q[3]);
    }
    for (unsigned k = 0; k < sphere_count; k++) {
        unsigned id = spheres[k].link >> 24;
        if (!foe_row(k)) continue;
        const u8 *rec = Nearobj_lookup_id((s32)id);
        fprintf(stderr, "FOE %u %u %u %d %d %d %d %d %08x\n", pass, id, rec != NULL ? (unsigned)(rec[2] << 8 | rec[3]) : 0,
                (spheres[k].flags & 0x1FF) * 4, spheres[k].flags >> 13, spheres[k].x, spheres[k].y, spheres[k].z, sphere_values[k]);
    }
    for (unsigned k = 0; k < solid_count && (busy || pass % 50 == 0); k++) {
        s16 at[3];
        solid_position(&solids[k], at);
        fprintf(stderr, "SOLID %u %u %d %d %d %d %d\n", pass, solids[k].id, solids[k].kind, solids[k].arg, at[0], at[1], at[2]);
    }
}
"""

MARK = r"""
int foe_mark(int *x, int *y);
int foe_mark(int *x, int *y) {
    PcOverlay list;
    PcOverlayRect rect, full = {0, 0, 320, 240};
    pc_overlay_clear(&list, NULL);
    pc_crosshair_draw(&list, D_80098934[0] == PS1_A(&Display_buffers[1]));
    if (list.count != 4) return 0;
    pc_overlay_item_rect(&list.item[2], &full, &rect);
    *x = rect.x + rect.w / 2;
    *y = rect.y + rect.h / 2;
    return 1;
}
"""


def build():
    if not os.environ.get("GAME_WORK"):
        raise RuntimeError("probe edits require a disposable MJS game-data checkout")
    main = base.ROOT / "game/pc_main.c"
    targets = base.ROOT / "features/aim/targets.c"
    base.patch(base.ROOT / "features/input/input.c", "void pc_input_pass(void) {", """void foe_look(float *dx, float *dy);
void pc_input_pass(void) {
    focused = true;
    foe_look(&motion_x, &motion_y);""")
    sight = base.ROOT / "features/aim/crosshair.c"
    base.patch(sight, "static Mark marks[2];", "static Mark marks[2];\ndouble foe_world[3];\ns16 foe_path[260][3];\nint foe_steps;")
    base.patch(sight, "        hit = pc_targets_stop(pos, point, previous);", """        memcpy(foe_path[n], point, 6);
        foe_steps = n + 1;
        hit = pc_targets_stop(pos, point, previous);""")
    base.patch(sight, "world[i] = point[i];", "foe_world[i] = world[i] = point[i];")
    base.patch(main, "    pc_crosshair_capture();", "    extern void foe_watch(void);\n    foe_watch();")
    # without DRAW nothing of the sight runs at all, neither the copies nor the trace
    for name in ("solids", "spheres"):
        base.patch(targets, f"void pc_targets_keep_{name}(void) {{\n    if (!pc_aim_on()) return;",
                   f"void pc_targets_keep_{name}(void) {{\n    if (!pc_aim_on() || getenv(\"DRAW\") == NULL) return;")
    contact = Path("src/main/collide_moji_hud.c")
    base.patch(contact, "                PS1_P(StgRec, *target_ptr)->f7C = hit;", """                PS1_P(StgRec, *target_ptr)->f7C = hit;
                if (foe_solid_observer) foe_solid_observer(*target_ptr, hit_rec->obj, hit);""")
    base.patch(contact, "void Contact_run_queue(void) {", "void (*foe_solid_observer)(u32, u32, s32);\nvoid Contact_run_queue(void) {")
    base.patch(contact, "s32 Contact_move_actor(u8 *rec) {", """void (*foe_map_observer)(u8 *);
static s32 observed_move(u8 *rec);
s32 Contact_move_actor(u8 *rec) {
    s32 result = observed_move(rec);
    if (result && foe_map_observer) foe_map_observer(rec);
    return result;
}
static s32 observed_move(u8 *rec) {""")
    base.patch(targets, "/* ---- the trace ---- */", "static int no_targets;\n")
    base.patch(targets, "    int hit = 0;\n", "    int hit = 0;\n    if (no_targets) return 0;\n")
    # the planted faults: every sphere 300 larger, and a sight that goes through the map
    base.patch(targets, "    s32 reach = ((a0->flags & 0x1FF) + (b0->flags & 0x1FF)) * 4;",
               "    s32 grow = planted_wide() ? 300 : 0;\n    s32 reach = ((a0->flags & 0x1FF) + (b0->flags & 0x1FF)) * 4 + grow;")
    base.patch(targets, "                     (b1->flags & 0x1FF) * 4 * b) / 8;", "                     (b1->flags & 0x1FF) * 4 * b) / 8 + grow;")
    base.patch(targets, "/* The radius each launch routine", "static int planted_wide(void) { return getenv(\"FAULT\") && !strcmp(getenv(\"FAULT\"), \"wide\"); }\n/* The radius each launch routine")
    base.patch(sight, "        hit = Map_probe_move_blocked(", "        hit = getenv(\"FAULT\") && !strcmp(getenv(\"FAULT\"), \"nomap\") ? 0 : Map_probe_move_blocked(")
    base.patch(sight, '#include "crosshair.h"', '#include "crosshair.h"\n#include <stdlib.h>')
    base.patch(targets, "#include <stdlib.h>\n", "#include <stdlib.h>\n#include <time.h>\n")
    with targets.open("a") as out:
        out.write(PROBE)
    with sight.open("a") as out:
        out.write(MARK)
    base.compile_game()


# name: press route, or stage card arguments; the pass the steering starts at
PLACES = {
    "ruin": ("config/pc_play_death.press", 1249),
    "ruin-area2": ("config/pc_play_kattelox.press", 4100),
    "ruin-boss": ("config/pc_play_kattelox.press", 11000),
    "uptown": ("config/pc_play_attack.press", 95310),
}
OVERLAYS = {}
CONTINUE = [(400, "START"), (700, "DOWN"), (800, "CROSS"), (1100, "CROSS"), (1300, "CROSS"), (1500, "CROSS")]


def named_table(text, patterns, what, *_):
    """stage_spawns.table_symbol for tables that have a name: the address comes from the overlay's ELF."""
    found = {m for pat in patterns for m in pat.findall(text)}
    if len(found) != 1:
        raise stage_spawns.SetupError(f"{what}: {len(found)} candidates in the C, need one")
    name = found.pop()
    rows = subprocess.run(["mipsel-linux-gnu-nm", f"build/us/ovl/{what[:4]}.elf"], capture_output=True, text=True, check=True).stdout
    at = {int(row.split()[0], 16) for row in rows.splitlines() if row.split()[-1] == name and len(row.split()) == 3}
    if len(at) != 1:
        raise stage_spawns.SetupError(f"{what}: {len(at)} addresses of {name} in the ELF, need one")
    return at.pop()


def spawn_candidates(stage):
    # stage_spawns knows only tables without a name (D_80...); m7-oldnames20afix1 repairs it
    stage_spawns.ENT_RE = tuple(re.compile(p) for p in (r"SCRATCHPAD\(0x50\)\) = ([A-Z]\w*)\[", r"extra = &([A-Z]\w*)\["))
    stage_spawns.SPAWN_RE = (re.compile(r"Stage_spawn_entry_list\(PS1_P\(\w+, ([A-Z]\w*)\["),)
    stage_spawns.table_symbol = named_table
    return stage_spawns.candidates(stage_spawns.ROOT, stage, OVERLAYS)


def spawn_args(stage, choice):
    pick = spawn_candidates(stage)[stage_spawns.AUTO_PICK.get(stage, 0) if choice is None else choice]
    return ["--save-entry", str(pick["area"]), "--save-pos", "{x},{y},{z},{ang}".format(**pick)]


def spawn_places():
    """Every area of every stage a table of the disc names a point of, one place each: "stage/candidate"."""
    out = []
    for stage in range(stage_spawns.NSTAGES):
        seen = set()
        for k, found in enumerate(spawn_candidates(stage)):
            if found["area"] not in seen:
                seen.add(found["area"])
                out.append(f"{stage}/{k}")
    return out


def make_card(place):
    """A place is "stage" (its usual spawn), "stage/candidate" of stage_spawns or "stage@area,x,y,z,angle"."""
    name = f"foes{place}.mcd".replace("/", "+")
    stage = re.match(r"\d+", place)[0]
    if "@" in place:
        area, pos = place.split("@")[1].split(",", 1)
        place = ["--save-entry", area, "--save-pos", pos]
    else:
        place = spawn_args(int(stage), int(place.split("/")[1]) if "/" in place else None)
    args = ["--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", "8100", "--save-at", "pass:8000", "0",
            "--save-card", name, "--save-stage", stage, *place]
    proc = subprocess.run(base.GAME + args, env=dict(os.environ, GENERATE="1", BEGIN="99999", SLOT="1"),
                          capture_output=True, text=True, timeout=600)
    if proc.returncode or not any("pc_game: saved " in line and "result 0" in line for line in proc.stdout.splitlines()):
        raise ValueError(f"card {name} not saved: {proc.stdout[-300:]!r} {proc.stderr[-300:]!r}")
    return name


def run(place, slot, draw=True, aside=0, passes=900, fault="", hold=0, seed=0):
    """One replay: steer from `begin` + 100, fire from `begin` + 160. With `hold` the aim stands from `begin` + `hold` on."""
    name = f"{place}.{slot}.{draw}.{aside}.{fault}.{hold}.{seed}".replace("/", "+")
    if place not in PLACES:
        begin = 6900
        intro = ["--card1", str(base.BUILD / "cards" / f"foes{place}.mcd".replace("/", "+")), "--card1-scratch"]
        for when, key in CONTINUE:
            intro += ["--press", f"cd:9+{when}", key]
    else:
        source, begin = PLACES[place]
        rows = [row for row in Path(source).read_text().splitlines(keepends=True)
                if not row.startswith("pass:") or int(row.split()[0][5:]) < begin]
        route = LOGS / f"{name}.press"
        route.write_text("".join(rows))
        intro = ["--press-file", str(route)]
    frames = begin + passes
    cmd = base.GAME + ["--aim-2.0", "--no-audio", "--frames", str(frames), *intro]
    for t in range(begin + 160, frames - 120, 40):
        cmd += ["--press", f"pass:{t}", ("SQUARE" if slot == 1 else "TRIANGLE") + ",6"]
    env = {k: v for k, v in os.environ.items() if k not in ("GENERATE", "DRAW", "FAULT", "HOLD", "SEED")}
    # each run its own default card folder: two runs of one route may not share a card
    env["XDG_DATA_HOME"] = str(LOGS.resolve() / f"data-{name}")
    env.update(SLOT=str(slot), BEGIN=str(begin), ASIDE=str(aside), **({"DRAW": "1"} if draw else {}))
    if fault:
        env["FAULT"] = fault
    if seed:
        env["SEED"] = str(seed)
    if hold:
        env["HOLD"] = str(begin + hold)
    log = LOGS / f"{name}.log"
    with log.open("w") as out:
        proc = subprocess.run(cmd, stdout=out, stderr=out, env=env, timeout=1500)
    lines = log.read_text().splitlines()
    if proc.returncode:
        raise ValueError(f"{log.name}: exit {proc.returncode}: {lines[-6:]}")
    return lines


def table(lines, tag):
    rows = {}
    for line in lines:
        name, _, rest = line.partition(" ")
        if name == tag:
            fields = rest.split()
            rows.setdefault(int(fields[0]), []).append(fields[1:])
    return rows


def launches(lines):
    """Every shot the game launched: the mark and view of its launch pass, its real end, and what was there."""
    marks, walls, views = table(lines, "MARK"), table(lines, "WALL"), table(lines, "VIEW")
    foes, sparks = table(lines, "FOE"), table(lines, "SPARK")
    live = {}
    for t, rows in table(lines, "SHOT").items():
        for row in rows:
            k, *data = map(int, row)
            live[t, k] = data
    paths, looks = table(lines, "PATH"), table(lines, "LOOK")
    solids, maps = ({(t, int(r[0])): r for t, rows in table(lines, tag).items() for r in rows} for tag in ("SOLIDHIT", "MAPHIT"))
    out = []
    for (t, k), data in sorted(live.items()):
        if data[0] != 0:
            continue
        if t in looks:
            raise ValueError(f"the look moved in the launch pass {t}")
        end = t
        while (end + 1, k) in live and live[end + 1, k][0] != 0:
            end += 1
        if end == t or (end + 1, k) in live:
            raise ValueError(f"unfinished shot {t} {k}: last seen {end}")
        _, x, y, z, struck, solid, sub = live[end, k]
        view = list(map(int, views[t][0]))
        truth = base.project(view, (x, y, z))
        def at(rows):
            shown, px, py, *_ = rows[t][0]
            return (int(px), int(py)) if shown == "1" else None
        near = None
        for foe in foes.get(end - 1, []) + foes.get(end, []):
            gap = math.dist((x, y, z), tuple(map(int, foe[4:7]))) - int(foe[2])
            if near is None or gap < near[0]:
                near = gap, foe
        moved = drift = None
        if near is not None:
            first = [f for f in foes.get(t, []) if f[0] == near[1][0] and f[2] == near[1][2]]
            if first:
                moved = math.dist(tuple(map(int, first[0][4:7])), tuple(map(int, near[1][4:7])))
                if moved:
                    try:
                        drift = math.dist(base.project(view, tuple(map(int, first[0][4:7]))), base.project(view, tuple(map(int, near[1][4:7]))))
                    except (ValueError, ZeroDivisionError):
                        pass
        mark, wall = at(marks), at(walls)
        left = [tuple(map(int, row[1:])) for row in sparks.get(end + 1, []) if int(row[0]) == k]
        if len(left) != 1:
            raise ValueError(f"shot {t} {k}: {len(left)} ends")
        solid = int(solids[end, k][1]) if (end, k) in solids else 0
        on_map = (end, k) in maps
        left = [left[0][:3]]
        spark = math.dist(mark, base.project(view, left[0])) if mark else None
        flight = [tuple(live[u, k][1:4]) for u in range(t, end + 1)]
        out.append(dict(flight=flight, sight=[tuple(map(int, at.split(","))) for at in paths[t][0]], near=foes.get(t, []), trace=tuple(map(int, marks[t][0][6:9])), left=left[0] if left else None, spark=spark, t=t, k=k, passes=end - t, end=(x, y, z), struck=struck, solid=solid, on_map=on_map, sub=sub, drift=drift, truth=truth, mark=mark, wall=wall,
                        error=math.dist(mark, truth) if mark else None, before=math.dist(wall, truth) if wall else None,
                        foe=near[1] if near else None, gap=near[0] if near else None, moved=moved))
    return out


# ---- the verdict ----

LIMIT = 4.0   # PS1 pixels: the walls' own limit (crosshair.py, limit)


def side(shot, foe):
    """Where a foe stood at the launch, from the shot's own flight: (its distance to the flown path less its radius, whether it lies
    farther along the last step's direction than the end, its distance to that extended line less its radius)."""
    centre, radius = tuple(map(int, foe[4:7])), int(foe[2])
    a, b = shot["flight"][-2:]
    step = [q - p for p, q in zip(a, b)]
    size = math.hypot(*step)
    if not size:
        raise ValueError("a shot without a last step")
    along = sum((c - q) * d for c, q, d in zip(centre, b, step)) / size
    off = math.dist(centre, [q + along * d / size for q, d in zip(b, step)])
    def segment(p, q):
        d = [v - u for u, v in zip(p, q)]
        n = sum(v * v for v in d)
        f = 0 if not n else min(1, max(0, sum((c - u) * v for c, u, v in zip(centre, p, d)) / n))
        return math.dist(centre, [u + f * v for u, v in zip(p, d)])
    return min(segment(p, q) for p, q in zip(shot["flight"], shot["flight"][1:])) - radius, along > 0, off - radius


def judge(lines, want, kinds, least):
    """The case's shots, all within the limit. The game's records say what ended a shot: a sphere's mark, an object's contact or neither."""
    shots = launches(lines)
    if want == "sphere":
        mine = [s for s in shots if s["struck"] and s["foe"] and int(s["foe"][1]) in kinds]
    elif want == "solid":
        mine = [s for s in shots if not s["struck"] and s["solid"]]
    else:
        mine = []
        for s in shots:
            if s["struck"] or s["solid"] or not s["on_map"]:
                continue
            for foe in s["near"]:
                gap, beyond, off = side(s, foe)
                if int(foe[1]) in kinds and (beyond and off < 0 if want == "behind" else not beyond and 0 < gap < 400):
                    mine.append(s)
                    break
    if len(mine) < least:
        raise ValueError(f"{len(mine)} of {len(shots)} shots are {want}, need {least}")
    hidden = [s["t"] for s in mine if s["mark"] is None]
    if hidden:
        raise ValueError(f"no mark at {hidden}")
    worst = max(s["error"] for s in mine)
    if not worst <= LIMIT:
        raise ValueError(f"error {worst:.3f} over {LIMIT} at {[s['t'] for s in mine if not s['error'] <= LIMIT]}")
    return mine, worst


def states(lines, passes):
    rows = [row for row in (line.split() for line in lines) if row and row[0] == "STATE"]
    if [int(row[1]) for row in rows] != list(range(passes)):
        raise ValueError(f"{len(rows)} states, need {passes} in order")
    return [row[2] for row in rows]


def same(a, b):
    for t, (left, right) in enumerate(zip(a, b, strict=True)):
        if left != right:
            raise ValueError(f"RAM differs first at pass {t}")


def crossings(lines):
    """The spans of passes in which the sight ended at a target and not at the wall behind: (first pass, passes, marks on the way)."""
    marks, walls = table(lines, "MARK"), table(lines, "WALL")
    spans = []
    for t in sorted(marks):
        near, far = marks[t][0], walls[t][0]
        if near[6:9] != far[3:6]:
            if not spans or spans[-1][0] + len(spans[-1][1]) != t:
                spans.append((t, []))
            spans[-1][1].append((near[0], near[1], near[2], far[1], far[2], *near[6:9]))
    return spans


CHAIN = r"""
/* the RAM chain of a build without the option, the probe of crosshair_foes.py --chain */
static void chain_pass(void) {
    unsigned pass = pc_hooks_frames_completed();
    unsigned long long h = 14695981039346656037ULL, word;
    if (getenv("FAULT") && pass == 1500) ps1ram[0x1FFFF0] ^= 1;
    for (size_t i = 0; i < PS1_RAM_SIZE; i += 8) {
        memcpy(&word, ps1ram + i, 8);
        h = (h ^ word) * 1099511628211ULL;
    }
    fprintf(stderr, "STATE %u %llx\n", pass, h);
}
"""


def chain(out):
    """The RAM chain of this checkout's pc_game with the option off, written to `out`: run it at two revisions and compare the files."""
    if not os.environ.get("GAME_WORK"):
        raise RuntimeError("probe edits require a disposable MJS game-data checkout")
    main = base.ROOT / "game/pc_main.c"
    base.patch(main, "static void on_aim_pass(void) {", CHAIN + "\nstatic void on_aim_pass(void) {")
    base.patch(main, "        pc_hooks_set_pass_start(on_aim_pass);\n    }",
               "        pc_hooks_set_pass_start(on_aim_pass);\n    } else {\n        pc_hooks_set_pass_start(chain_pass);\n    }")
    base.compile_game()
    passes = 4000
    text = []
    for fault in ("", "write"):
        cmd = base.GAME + ["--no-audio", "--frames", str(passes), "--press-file", "config/pc_play_death.press"]
        env = dict(os.environ, XDG_DATA_HOME=str(LOGS.resolve() / f"data-chain{fault}"))
        env.pop("FAULT", None)
        if fault:
            env["FAULT"] = fault
        proc = subprocess.run(cmd, capture_output=True, text=True, env=env, timeout=1500)
        if proc.returncode:
            raise ValueError(f"chain: exit {proc.returncode}: {proc.stderr[-400:]}")
        text.append(states(proc.stderr.splitlines(), passes + 1))
    try:
        same(*text)
    except ValueError as exc:
        print("planted write in the chain:", exc)
    else:
        raise ValueError("the planted write was not seen")
    Path(out).write_text("\n".join(text[0]) + "\n")
    print(f"chain: {len(text[0])} passes written, last {text[0][-1]}")


def survey(places, slots, asides=(0,)):
    def one(job):
        place, slot, aside = job
        place, *more = place.split("+")   # "PLACE+hold=N+seed=N"
        try:
            return job, run(place, slot, aside=aside, **{k: int(v) for k, v in (m.split("=") for m in more)})
        except (ValueError, subprocess.SubprocessError) as exc:
            return job, exc
    jobs = [(p, s, a) for p in places for s in slots for a in asides]
    with ThreadPoolExecutor(8) as pool:
        for (place, slot, aside), lines in pool.map(one, jobs):
            print(f"== {place} weapon {slot} aside {aside}")
            if isinstance(lines, Exception):
                print("  FAILED", repr(lines)[:900])
                continue
            for line in lines:
                if line.startswith("PLACE ") and int(line.split()[1]) % 300 == 0:
                    print("  " + line)
            kinds = {}
            for t, rows in table(lines, "FOE").items():
                for foe in rows:
                    kinds.setdefault((foe[1], foe[2], foe[3], foe[7]), set()).add(foe[0])
            for kind, ids in sorted(kinds.items()):
                print("  kind", *kind, "ids", *sorted(ids))
            seen = {}
            for t, rows in sorted(table(lines, "FOE").items()):
                for foe in rows:
                    seen.setdefault((foe[0], foe[1], foe[2]), {}).setdefault(t, tuple(map(int, foe[4:7])))
            for key, at in seen.items():
                step = [math.dist(at[t], at[t - 1]) for t in at if t - 1 in at]
                span = math.dist(*[tuple(f(p[i] for p in at.values()) for i in range(3)) for f in (min, max)])
                here = [tuple(map(int, r[0][1:4])) for t, r in table(lines, "PLACE").items() if min(at) <= t <= max(at)]
                near = min((math.dist(p, q) for p in here for q in at.values()), default=-1)
                print("  motion", *key, "passes", min(at), max(at), f"span {span:.0f} fastest {max(step, default=0):.0f} nearest {near:.0f}")
            for first, rows in crossings(lines):
                print("  target from", first, "passes", len(rows), "first", *rows[0], "last", *rows[-1])
            try:
                shots = launches(lines)
            except ValueError as exc:
                print("  FAILED", exc)
                continue
            for s in shots:
                fmt = lambda v: "-" if v is None else f"{v:.1f}"
                print("  shot", s["t"], "passes", s["passes"], "end", *s["end"], "struck", s["struck"], "solid", s["solid"], "map", int(s["on_map"]), "drift", fmt(s["drift"]),
                      "trace", *s["trace"], "left", s["left"], "spark", fmt(s["spark"]), "mark", s["mark"], "error", fmt(s["error"]), "wall-only", fmt(s["before"]), "foe", *(s["foe"] or ["-"]),
                      "gap", fmt(s["gap"]), "moved", fmt(s["moved"]))
                if (s["error"] is None or s["error"] > 4) and sys.argv[2] != "all":
                    print("    sight", *s["sight"])
                    print("    shot ", *s["flight"])
            us = [float(rows[0][3]) for rows in table(lines, "MARK").values()]
            if us:
                print(f"  cost us mean {sum(us)/len(us):.0f} max {max(us):.0f}")


if __name__ == "__main__":
    LOGS.mkdir(parents=True, exist_ok=True)
    if sys.argv[1:2] == ["--chain"] and len(sys.argv) == 3:
        chain(sys.argv[2])
        raise SystemExit
    if sys.argv[1:2] == ["--compare"] and len(sys.argv) == 4:
        left, right = (Path(name).read_text().split() for name in sys.argv[2:])
        if len(left) != len(right) or not left:
            raise ValueError(f"chains of {len(left)} and {len(right)} passes")
        same(left, right)
        print(f"compare: {len(left)} passes equal")
        raise SystemExit
    if sys.argv[1:2] != ["--survey"] or len(sys.argv) != 4:
        raise SystemExit("usage: crosshair_foes.py --survey all|PLACE;... SLOT,... | --chain FILE | --compare FILE FILE")
    build()
    places = spawn_places() if sys.argv[2] == "all" else sys.argv[2].split(";")
    def card(stage):
        try:
            make_card(stage)
        except (ValueError, OSError, stage_spawns.SetupError, subprocess.SubprocessError) as exc:
            print("no card for stage", stage, repr(exc)[:600])
            return stage
    with ThreadPoolExecutor(8) as pool:
        lost = set(pool.map(card, sorted({p.split("+")[0] for p in places} - set(PLACES))))
    survey([p for p in places if p.split("+")[0] not in lost], [int(s) for s in sys.argv[3].split(",")])

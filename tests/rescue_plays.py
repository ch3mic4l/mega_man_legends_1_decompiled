"""Temporary (m7-saverescue20b), run in a disposable MJS checkout: Continue the stuck saves and look for presses that finish each fight.
rescue_plays.py PART CARDS OUT"""
import os, re, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT = Path.cwd()
sys.path[:0] = [str(ROOT / "tools/pc"), str(ROOT / "tests"), str(ROOT / "tools")]
import release_check as rc
import test_save_rescue as t
part, cards, out = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
out.mkdir(parents=True, exist_ok=True)
work = ROOT / "build/pc/rp"
work.mkdir(parents=True)
# The bot: walks to the points of RP_WALK (stage.area:x,z,...), prints where he is and the pad it held, so that its play can be repeated by presses.
BOT = r"""
unsigned rp_pad(unsigned pass, unsigned mask) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    static int n = -1, i, px[64], pz[64], ps[64], pa[64], py[64], stuck;
    static unsigned held;
    int s = (u8)Game_work[0x50], a = (u8)Game_work[0x51];
    if (getenv("RP_TRACK") && Game_work[0] == 3 && pass % 20 == 0)
        fprintf(stderr, "\nAT %u %d.%d %d %d %d yaw%d life%d scene%d hud%d\n", pass, s, a, pl->pos.x, pl->pos.y, pl->pos.z, pl->rot.y & 4095, pl->life, D_800C4C48, Hud_rows_taken);
    if (!getenv("RP_WALK") || pass < 5000) return mask;
    if (n < 0) { /* "stage.area:x,z,yaw ...", yaw -1 for a point on the way, else the heading in front of a door */
        const char *p = getenv("RP_WALK");
        for (n = 0; n < 64 && p && sscanf(p, "%d.%d:%d,%d,%d", ps + n, pa + n, px + n, pz + n, py + n) == 5; n++) if ((p = strchr(p, ' '))) p++;
        if (!n || n == 64) abort();
    }
    unsigned pad = 0;
    if (Game_work[0] == 3 && Game_work[1] == 2 && !D_800C4C48 && !(pl->fBD & 0x40)) {
        int j = i;
        while (j < n && (ps[j] != s || pa[j] != a)) j++;
        if (j < n) {
            i = j;
            int dx = px[i] - pl->pos.x, dz = pz[i] - pl->pos.z, near = py[i] < 0 ? 150 : 100;
            if (abs(dx) < near && abs(dz) < near) {
                int e = ((py[i] - pl->rot.y + 2048) & 4095) - 2048;
                if (py[i] < 0) i++, stuck = 0;
                else if (abs(e) > 80) pad = e > 0 ? 0x800 : 0x400;
                else pad = (pass % 12 < 5 ? 0x2000 : 0) | (pass % 24 < 3 ? 16 : 0);
            } else {
                double yaw = pl->rot.y * (6.283185307179586 / 4096), f = -dx * sin(yaw) - dz * cos(yaw), l = dx * cos(yaw) - dz * sin(yaw), th = hypot(dx, dz) * 0.38;
                pad = (f > th ? 16 : f < -th ? 64 : 0) | (l > th ? 128 : l < -th ? 32 : 0);
                if (++stuck > 60 && stuck % 56 < 20) pad |= 0x4000;
            }
        }
    } else pad = pass % 32 < 6 ? 0x4000 : 0;
    if (pad != held) fprintf(stderr, "\nPAD %u %x\n", pass, held = pad);
    return pad;
}
"""
swaps = dict(t.SWAPS)
swaps["src/pc/features/start_menu_save.c"] = [(o, n.replace("static void rescue_watch", "#include <math.h>\nextern u8 D_800C4C48;\n" + BOT.replace("extern u8 D_800C4C48;", "") + "static void rescue_watch", 1) if "rescue_watch(void)" in n else n) for o, n in swaps["src/pc/features/start_menu_save.c"]]
marker = "mask = pc_pad_script_step(ev, &changed);"
swaps["src/pc/game/pc_main.c"] = [(marker, marker + '\n        { extern unsigned rp_pad(unsigned, unsigned); unsigned was = mask; mask = rp_pad(ev->pass, mask); if (mask != was || getenv("RP_WALK")) changed = 1; }')]
t.SWAPS = swaps
programs = t.build_programs(ROOT, work)
if part == "build":
    print("both programs built", sorted(programs))
    sys.exit(0)
E_ = {e["id"]: e for e in rc.load(charged=True)[0]["milestones"]}
CONTINUE = [x for at, key in zip((400, 700, 800, 1100, 1300, 1500), ["START", "DOWN"] + ["CROSS"] * 4) for x in ("--press", f"cd:9+{at}", key)]

def script(link, frm, shift, to=10**9):
    """The recorded presses of LINK from pass FRM on, moved by SHIFT passes."""
    lines = rc.pressscript.format_script(E_[link]["_presses"], min_hold=rc.MIN_HOLD).splitlines()
    rows = []
    for x in lines:
        m = re.match(r"pass:(\d+)(.*)", x)
        if m and frm <= int(m[1]) < to: rows.append(f"pass:{int(m[1]) + shift}{m[2]}")
    return rows

def run(name, card, frames, rows=(), program="watched", limit=1500, more=(), **env):
    press = work / f"{name}.press"
    press.write_text("\n".join(rows) + "\n")
    begin = time.monotonic()
    cmd = [str(programs[program]), *rc.gr.disc_args(None, []), "--no-audio", "--trace-state", "--card1", str(card), "--card1-scratch", "--no-card2", "--cd-timing", "cpu", "--stage-setup-charge",
           *CONTINUE, *(["--press-file", str(press)] if rows else []), *more, "--frames", str(frames)]
    d = subprocess.run(cmd, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=limit, env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", MML_PC_MISSING="abort", **env))
    log = d.stdout.decode(errors="replace")
    (out / f"{name}.log").write_text(log)
    print(f"RUN {name} exit {d.returncode} {time.monotonic() - begin:.0f} s rescue {re.findall(r'save rescue: (.*)', log)} places {[(v['stage'], v['area']) for v in rc.stage_visits(log)]}", flush=True)
    if d.returncode: print(log[-900:], flush=True)
    return log

def flags(log, *ns):
    return {f"{n:x}": t.changes(log, n)[f"{n:x}"][:4] for n in ns}

def first(log, n):
    """The pass at which flag N was set after the player was placed, None when it was not or was there from the start."""
    start = int(re.search(r"^WATCH (\d+)", log, re.M)[1])
    return next((int(m[1]) for m in re.finditer(r"^FLAG (\d+) \S+ ([0-9a-f]+)=1", log, re.M) if int(m[2], 16) == n and int(m[1]) > start), None)

def life(log):
    rows = re.findall(r"^LIFE (\d+) (-?\d+)", log, re.M)
    return rows[:1] + rows[-1:], min(int(v) for _, v in rows)

def raid():
    link, F = "route-cityhall_raid", (0x620, 0x621, 0x622, 0x623, 0x624, 0x625, 0x627, 0x628, 0x626, 0x640, 0x641, 0x630)
    # The recorded raid itself, watched.
    with ThreadPoolExecutor(4) as pool:
        rec = pool.submit(run, "recorded-raid", cards / "card-attack-unforged-win.mcd", 38006, script(link, 0, 0))
        idle = pool.submit(run, "raid-idle", cards / "raid-first.mcd", 9000, more=("--save-anywhere",))
        off = pool.submit(run, "raid-off-idle", cards / "raid-first.mcd", 9000, RESCUE_OFF="1")
        rec, idle, off = rec.result(), idle.result(), off.result()
        for n, x in (("recorded", rec), ("idle", idle), ("off", off)): print(n, flags(x, *F), "life", life(x), flush=True)
        p, q = first(rec, 0x620), first(idle, 0x620)
        print("scene F recorded at", p, "after Continue at", q, flush=True)
        jobs = {}
        for name in ("raid-first", "raid-late"):
            for v in (0, 1, 2, 3):
                jobs[f"{name}+{v}"] = pool.submit(run, f"{name}-{v}", cards / f"{name}.mcd", 40000, script(link, p, q - p + v))
        for k, j in jobs.items(): x = j.result(); print("TRY", k, flags(x, *F), "life", life(x), flush=True)

def woods():
    F = (0x26, 0x604, 0x10, 0x13, 0x19, 0x47)
    link = "card-earned-woods-license"
    way = os.environ.get("RP_WAY", "")
    with ThreadPoolExecutor(4) as pool:
        jobs = {"recorded": pool.submit(run, "recorded-woods", cards / "card-road-stage10.mcd", 55526, script(link, 0, 0), RP_TRACK="1"),
                "road": pool.submit(run, "recorded-road", cards / "card-cityhall-unforged-heal.mcd", 30350, script("card-road-stage10", 0, 0), RP_TRACK="1"),
                **{n: pool.submit(run, n, cards / f"{n}.mcd", 9000, RP_TRACK="1") for n in ("woods-first", "woods-late") if (cards / f"{n}.mcd").is_file()},
                "off": pool.submit(run, "woods-off", cards / "woods-first.mcd", 9000, RESCUE_OFF="1")}
        for k, j in jobs.items(): x = j.result(); print("TRY", k, flags(x, *F), "life", life(x), flush=True)

def uptown():
    F = (0x34, 0x52, 0x53, 0x54)
    link = "card-lake-earned-mb-uptown-win"
    with ThreadPoolExecutor(4) as pool:
        jobs = {"recorded": pool.submit(run, "recorded-uptown", cards / "card-lake-earned-mb-city-gauge.mcd", 32012, script(link, 0, 0), RP_TRACK="1"),
                **{n: pool.submit(run, n, cards / f"{n}.mcd", 9000, RP_TRACK="1") for n in ("uptown-first", "uptown-late") if (cards / f"{n}.mcd").is_file()},
                "off": pool.submit(run, "uptown-off", cards / "uptown-first.mcd", 9000, RP_TRACK="1", RESCUE_OFF="1")}
        for k, j in jobs.items(): x = j.result(); print("TRY", k, flags(x, *F), "life", life(x), flush=True)

{"raid": raid, "woods": woods, "uptown": uptown}[part]()
print("rescue_plays.py: end", flush=True)

"""Live SDL crosshair trials in an MJS game-data checkout after make pc."""
from concurrent.futures import ThreadPoolExecutor, as_completed
import os
from pathlib import Path
import random
import re
import shutil
import subprocess
import sys
import uuid

sys.path.insert(0, str(Path("tests").resolve()))
from test_options_live import DISC, Live, WRAPS, build_game, play

# Record the final sight separately from other overlays, including the menu sample.
WATCH = r"""
static int visible;
void __real_pc_crosshair_draw(PcOverlay *o, unsigned page);
void __wrap_pc_crosshair_draw(PcOverlay *o, unsigned page) {
    int before = o->count;
    __real_pc_crosshair_draw(o, page);
    visible = o->count > before;
}
"""

SET = r"""
    if (word[0] == '%') {
        char why[128];
        if (pc_option_command(word + 1, why, sizeof(why)) < 0) exit(11);
        pc_option_moment(PC_OPTION_ON_CLOSE);
        return 1;
    }
"""

COLORS = "white red orange yellow green cyan blue pink".split()

WIDE = """
    if (pc_option(PC_OPT_SCALING) == PC_USER_FIT_STRETCH) {
        static int resized;
        if (!resized) {
            SDL_Window *window = SDL_GetRenderWindow(r);
            if (!window || !SDL_SetWindowSize(window, 480, 240) || !SDL_SyncWindow(window)) exit(12);
            resized = 1;
        }
    }
"""


def probe(folder, live=False):
    watch = WATCH
    tick = 'say("tick", visible ? "aim" : "hidden");'
    if live:
        watch = ACTION_WATCH + WATCH.replace("static int visible;", "").replace("visible = o->count > before;", "record_sight(o, before);")
        tick = "action_tick();"
    source = Path("tests/pc_options_live.c").read_text()
    for old, new in [
        ("bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {", "bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {" + WIDE),
        ("static char *words[8000];", watch + "static char *words[8000];"),
        ("    if (word[0] == '=')", SET + "    if (word[0] == '=')"),
        ("    __real_pc_hook_frame();", '    __real_pc_hook_frame();\n    ' + tick),
    ]:
        if source.count(old) != 1:
            raise ValueError(old)
        source = source.replace(old, new)
    return build_game(folder, source, [*WRAPS, "pc_crosshair_draw"])


STYLE = ("controls.crosshair_color", "controls.crosshair_size", "controls.crosshair_opacity")


def unstyled(tick):
    """The tick without what the three sight rows hold. Since first-fix the player prints every row's stored value (`stored=`, in the table's
    order: tests/test_option_table.py ROWS), and those three are what the styled run sets; every other place stays in the comparison. A tick
    without the field, or with another count of rows than the table, is refused."""
    from test_option_table import ROWS
    found = re.search(r" stored=(\S*) ", tick + " ")
    values = found[1].split(",") if found else []
    if len(values) != len(ROWS) + 1 or values[-1] != "":
        raise ValueError(f"the tick's stored values do not fit the table's {len(ROWS)} rows: {tick[:300]}")
    for key in STYLE:
        values[list(ROWS).index(key)] = "-"
    return tick[:found.start(1)] + ",".join(values) + tick[found.end(1):]


def twin(left, right):
    if not left or len(left) != len(right):
        raise ValueError(f"incomplete twins {len(left)} {len(right)}")
    for i, (a, b) in enumerate(zip(left, right), 1):
        if a != b:
            raise ValueError(f"first differing pass {i}: {a} vs {b}")


def wide(game, folder, shots):
    script = ("title~Return .30 Down Down Z ?options .30 2 .20 Down Down Down Down Down Right .10 =grey !grey "
              "Up Up Up Up Up Right .10 S ?title .30 Space ?options .30 2 .20 S S S S S D D D .10 =yellow !wide .5")      # Crosshair color is the sixth row
    result = play(game, folder / "wide", script, "--scale", "1", "--option", "graphics.scaling=stretch", shots=shots)
    if result.code or list(result.marks) != ["grey", "yellow", "end"]:
        raise ValueError(result.text[-1000:] + result.errors[-500:])
    for name, text, picture in (("grey", "Needs control scheme 2.0", "grey"), ("yellow", "Yellow|Crosshair color", "wide")):
        overlay = result.marks[name]["overlay"]
        if text not in overlay or (shots / (picture + ".png")).read_bytes()[16:24] != bytes.fromhex("000001e0000000f0"):
            raise ValueError((name, overlay, picture))
        print(name, "480x240", overlay)


def run(case):
    folder = Path("build/pc/sight").resolve() / case
    folder.mkdir(parents=True)
    game = probe(folder)
    shots = Path(os.environ["GAME_WORK"]) / case
    day = case == "day"
    route = "kattelox" if day else "death"
    args = ["--scale", "1", "--jev-record", "--jev-log", f"build/{case}.log", "--press-file", f"config/pc_play_{route}.press",
            "--option", "controls.scheme=" + ("1.0" if day else "2.0")]
    start = (".26660 menu~Return .30 Up Up Up .12 Z ?options .40 2 .20 Right .20 S ?menu .30 play~Return .30 *look:1,-150 .6 "
             if day else ".1347 *look:1,0 .6 ")
    settings = [(str(a), "white", 4, a) for a in (100, 60, 30)]
    if not day:
        settings.extend((c, c, 4, 100) for c in COLORS)
        settings.extend((f"size{s}", "white", s, 100) for s in (1, 4, 6, 10))
    rng = random.Random(9161)
    moves = "".join(f"*look:{rng.choice([-2, 1, 2])},0 .{rng.randrange(2, 6)} " for _ in range(16))
    runs = []
    for styled in (False, True):
        script = start
        for name, color, size, alpha in settings:
            if not styled:
                color, size, alpha = "white", 4, 100
            script += f"%controls.crosshair_color={color} %controls.crosshair_size={size} %controls.crosshair_opacity={alpha} .2 ={name} !{name} "
        script += moves
        if not day:
            script += "menu~Return .25 W W W .12 Space ?options .40 2 .20 S S S S S D .10 =color !options S D .10 =size S A .10 =alpha !opacity .5"
        out = shots if styled else folder / "default"
        result = play(game, folder / str(styled), script, *args, shots=out)
        if result.code:
            raise ValueError(result.text[-800:] + result.errors[-800:])
        ticks = [unstyled(line.split(" overlay=")[0]) for line in result.text.splitlines() if line.startswith("tick ")]
        names = [s[0] for s in settings] + ([] if day else ["color", "size", "alpha"]) + ["end"]
        if re.findall(r"^mark (\S+) ", result.text, re.M) != names or len(ticks) != int(result.marks["end"]["pass"]):
            raise ValueError((list(result.marks), len(ticks), result.marks.get("end")))
        for name, *_ in settings:
            index = int(result.marks[name]["pass"]) - 1
            if not ticks[index].startswith("tick aim ") or not (out / (name + ".png")).stat().st_size:
                raise ValueError((name, ticks[index]))
        if not day:
            for name in ("color", "size", "alpha"):
                print(name, result.marks[name]["overlay"])
            for name, value in (("color", "Red|Crosshair color"), ("size", ("10" if styled else "5") + "|Crosshair size"),
                                ("alpha", "90%|Crosshair opacity")):
                if value not in result.marks[name]["overlay"]:
                    raise ValueError(result.marks[name])
            for picture in ("options.png", "opacity.png"):
                if not (out / picture).stat().st_size:
                    raise ValueError(picture)
        runs.append(ticks)
    twin(*runs)
    # the last one: another row's stored value (the first place, the scheme) is still compared
    for bad in (runs[0][1:], ["fault", *runs[0][1:]], [re.sub(r" stored=(\d+),", lambda m: f" stored={int(m[1]) ^ 1},", runs[0][0]), *runs[0][1:]]):
        try:
            twin(runs[0], bad)
        except ValueError as e:
            print("fault", str(e)[:65])
        else:
            raise ValueError("missed twin fault")
    if not day:
        wide(game, folder, shots)
        sheets = [*COLORS, "size1", "size4", "size6", "size10"]
        (shots / "sheet.html").write_text('<!doctype html><title>Mouse aim</title><style>body{background:#182130;color:white;font:18px sans-serif;display:grid;grid-template-columns:repeat(4,320px);gap:12px}figure{margin:0}img{display:block}</style>' +
            "".join(f'<figure><img src="{name}.png"><figcaption>{name}</figcaption></figure>' for name in sheets))
    print(case, "PASS", len(runs[0]), "passes", len(settings), "settings")



ACTION_WATCH = r"""
#include "memmap.h"
#include "jev_foe.h"
extern s32 Nearobj_target[];
extern u32 Hud_drawn_gauges[], Pool_class40_in_use;
extern u8 Pool_class40_records[];

static int sight;
static void record_sight(PcOverlay *o, int before) {
    sight = 0;
    if (o->count == before) return;
    const PcOverlayLook *last = &o->item[o->count - 1].look;
    PcOverlayColor c = last->color;
    if (o->count - before == 4 && last->kind == PC_OVERLAY_BOX && last->h == 9 * PC_OVERLAY_GAME_PIXEL &&
        c.r == 255 && c.g == 255 && c.b == 255 && c.a == 255) sight = 1;
    else if (o->count - before == 1 && last->kind == PC_OVERLAY_CROSS && last->w == 19 * PC_OVERLAY_GAME_PIXEL &&
             c.r == 0 && c.g == 255 && c.b == 255 && c.a == 153) sight = 2;
    else exit(14);
}

static void action_tick(void) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    unsigned long long hash = 14695981039346656037ULL;
    int boss = 0;
    s16 energy = 0;
    for (size_t i = 0; i < PS1_RAM_SIZE; i += 8) {
        unsigned long long word;
        memcpy(&word, ps1ram + i, sizeof(word));
        hash = (hash ^ word) * 1099511628211ULL;
    }
    if (Game_stage == 0) {
        for (int i = 0; i < JEV_FOE_POOL3_RECORDS; i++) {
            JevFoe foe;
            memcpy(&foe, Pool_class40_records + i * JEV_FOE_POOL3_STRIDE, sizeof(foe));
            if ((Pool_class40_in_use & (1u << (31 - i))) && (foe.flag & foe.mask & 1) && foe.kind == 2 && foe.life > 0)
                boss = foe.life;
        }
    }
    /* PS1-layout: the energy halfword of Splash Mine slot 11, as in jev_link.c. */
    memcpy(&energy, &PLW_U8(0x4F4 + 8 * 11 + 6), sizeof(energy));
    printf("playtick %u %016llx %d %d %d %d %d %d %d %d %d %d %d\n",
           pc_hooks_frames_completed() + 1, hash, sight, Game_stage, pl->f09, pl->f174 & 0xc0,
           Nearobj_target[0] != 0 && (Hud_drawn_gauges[0] & 2), pl->pos.x, pl->pos.z, boss, pl->f170, energy, Game_work[0]);
    sight = 0;
}
"""

FIELDS = "n ram sight stage act fire locked x z boss slot energy main".split()


def action_rows(result, styled):
    rows = []
    for line in result.text.splitlines():
        if not line.startswith("playtick"):
            continue
        parts = line.split()
        if len(parts) != len(FIELDS) + 1 or parts[0] != "playtick":
            raise ValueError(f"bad fields at pass {len(rows) + 1}")
        _, n, digest, style, *values = parts
        if int(n) != len(rows) + 1 or not re.fullmatch("[0-9a-f]{16}", digest):
            raise ValueError(f"bad pass {len(rows) + 1}: {line}")
        if int(style) not in (0, 1 + styled):
            raise ValueError(f"wrong look at pass {n}: {style}")
        rows.append(dict(zip(FIELDS, (int(n), digest, bool(int(style)), *map(int, values)), strict=True)))
    if result.code or not rows or len(rows) != int(result.marks.get("end", {}).get("pass", -1)):
        raise ValueError(f"incomplete play {result.code}: {result.text[-600:]} {result.errors[-600:]}")
    return rows


def witnesses(case, rows, only=None):
    if case == "death":
        tests = {"walk": lambda r: 1351 < r["n"] <= 1381 and (r["x"], r["z"]) != (rows[1350]["x"], rows[1350]["z"]),
                 "lock": lambda r: r["act"] == 14 and r["locked"],
                 "turn": lambda r: r["act"] == 5,
                 "jump": lambda r: r["act"] == 7,
                 "fire": lambda r: r["fire"] & 128}
    elif case == "kattelox":
        tests = {"boss": lambda r: r["n"] > 10990 and r["stage"] == 0 and r["boss"] > 0}
    else:
        tests = {"mine": lambda r: r["stage"] == 5 and r["slot"] == 11 and r["fire"] & 64 and 0 <= r["energy"] < 24}
    named = {}
    for name, action in tests.items():
        if only and name != only:
            continue
        matches = [r for r in rows if r["main"] == 3 and action(r)]
        mark = next((r for r in matches if r["sight"]), None)
        if not mark:
            raise ValueError(f"missing visible {name}, action passes {len(matches)}, last {rows[-1]}")
        named[name] = mark
    return named


def reject(fn, message):
    try:
        fn()
    except ValueError as e:
        if message not in str(e):
            raise
        print("planted fault:", str(e)[:110])
    else:
        raise ValueError("accepted " + message)


def actions(game, folder, case):
    rng = random.Random(9161)
    if case == "death":
        script = (f"*pad .1347 *look:1,0 .{rng.randrange(52, 58)} +2 .16 +2+1 .{rng.randrange(46, 54)} +2 .4 - .4 "
                  f"+Down .3 +Down+X .{rng.randrange(18, 23)} - .60 Z:{rng.randrange(10, 15)} .60 "
                  f"+A .{rng.randrange(24, 35)} - .30 +Left .3 +Left+X .20 - .30 +Right .3 +Right+X .20 - .30")
    elif case == "kattelox":
        script = ".10990 %controls.scheme=2.0 *look:1,0 .120"
    else:
        # Generate release_milestones.yaml's card-attack once, then play
        # through Continue in two independent homes with the earned weapon.
        card = Path("build/pc/cards") / (uuid.uuid4().hex + ".mcd")
        subprocess.run(["build/pc/pc_game", "--chd", str(DISC), "--frames", "87281",
                        "--no-audio", "--no-card2", "--cd-timing", "cpu", "--no-stage-setup-charge",
                        "--press-file", "config/pc_play_attack.press", "--save-at", "pass:87281", "0",
                        "--save-card", card.name], check=True, stdout=subprocess.DEVNULL, timeout=3600)
        route = folder / "continue.press"
        presses = Path("config/pc_play_attack_unforged.press").read_text().splitlines()
        route.write_text("\n".join(presses[:presses.index("pass:9198 UP,6")]) + "\n")
        script = ".9190 %controls.scheme=2.0 *look:1,0 .12 E:24 E:24 *look:-1,0 E:24 E:24 - .30"

    def one(styled):
        home = folder / (case + str(styled))
        options = ["--option", "controls.scheme=" + ("2.0" if case == "death" else "1.0")]
        if styled:
            options += ["--option", "controls.crosshair_color=cyan", "--option", "controls.crosshair_size=8",
                        "--option", "controls.crosshair_opacity=60"]
        if case == "attack":
            home.mkdir(parents=True, exist_ok=True)
            source = home / card.name
            shutil.copyfile(card, source)
            options += ["--card1", str(source), "--card1-scratch", "--cd-timing", "cpu",
                        "--no-stage-setup-charge", "--press-file", str(route)]
        else:
            options += ["--press-file", f"config/pc_play_{case}.press"]
        result = play(game, home, script, "--scale", "1", "--jev-record", "--jev-log", str(home / "play.log"),
                      *options)
        rows = action_rows(result, styled)
        if case == "attack":
            print("Continue", styled, rows[5199], rows[-1], flush=True)
            witnesses(case, rows)
        if styled:
            reject(lambda: action_rows(result, False), "wrong look")
        if case == "death" and styled:
            lines = result.text.splitlines()
            ticks = [line for line in lines if line.startswith("playtick ")]
            end = next(line for line in lines if line.startswith("mark end "))
            def replay(lines, code=0):
                return action_rows(Live("\n".join(lines), "", code), True)
            reject(lambda: replay(ticks[1:] + [end]), "bad pass 1")
            reject(lambda: replay([ticks[0].rsplit(" ", 1)[0]]), "bad fields")
            reject(lambda: replay(ticks[:-1] + [end]), "incomplete play")
            reject(lambda: replay(ticks), "incomplete play")
            reject(lambda: replay(ticks + [end], 14), "incomplete play 14")
        return rows

    with ThreadPoolExecutor(2) as pool:
        left, right = pool.map(one, (False, True))
    twin(left, right)
    print(case, script, len(left), "identical passes", flush=True)
    if case == "death":
        print("walk start", left[1350])
    named = witnesses(case, left)
    for name, row in named.items():
        print(name, row, flush=True)
        reject(lambda: witnesses(case, [dict(r, sight=False) for r in left], only=name), "missing visible " + name)
    n = next(iter(named.values()))["n"]
    right[n - 1]["ram"] = f"{int(right[n - 1]['ram'], 16) ^ 1:016x}"
    reject(lambda: twin(left, right), f"first differing pass {n}:")
    reject(lambda: twin(left, right[:-1]), "incomplete twins")


if __name__ == "__main__":
    if sys.argv[1:] == ["actions"]:
        folder = Path("build/pc/sight/actions").resolve()
        folder.mkdir(parents=True)
        game = probe(folder, live=True)
        with ThreadPoolExecutor(2) as pool:
            trials = [pool.submit(actions, game, folder, route) for route in ("attack", "death", "kattelox")]
            for trial in as_completed(trials):
                trial.result()
    else:
        for case in ("dark", "day"):
            run(case)

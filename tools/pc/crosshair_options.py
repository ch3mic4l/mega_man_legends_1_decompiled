"""Live SDL crosshair trials in an MJS game-data checkout after make pc."""
import os
from pathlib import Path
import random
import re
import sys

sys.path.insert(0, str(Path("tests").resolve()))
from test_options_live import WRAPS, build_game, play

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


def probe(folder):
    source = Path("tests/pc_options_live.c").read_text()
    for old, new in [
        ("bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {", "bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {" + WIDE),
        ("static char *words[400];", WATCH + "static char *words[800];"),
        ("    if (word[0] == '=')", SET + "    if (word[0] == '=')"),
        ("    __real_pc_hook_frame();", '    __real_pc_hook_frame();\n    say("tick", visible ? "aim" : "hidden");'),
    ]:
        if source.count(old) != 1:
            raise ValueError(old)
        source = source.replace(old, new)
    return build_game(folder, source, [*WRAPS, "pc_crosshair_draw"])


def twin(left, right):
    if not left or len(left) != len(right):
        raise ValueError(f"incomplete twins {len(left)} {len(right)}")
    for i, (a, b) in enumerate(zip(left, right), 1):
        if a != b:
            raise ValueError(f"first differing pass {i}: {a} vs {b}")


def wide(game, folder, shots):
    script = ("title~Return .30 Down Down Z ?options .30 2 .20 Down Down Down Down Right .10 =grey !grey "
              "Up Up Up Up Right .10 S ?title .30 W W Space ?options .30 2 .20 S S S S D D D .10 =yellow !wide .5")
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
    start = (".26660 menu~Return .30 Up Up .12 Z ?options .40 2 .20 Right .20 S ?menu .30 play~Return .30 *look:1,-150 .6 "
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
            script += "menu~Return .25 W W .12 Space ?options .40 2 .20 S S S S D .10 =color !options S D .10 =size S A .10 =alpha !opacity .5"
        out = shots if styled else folder / "default"
        result = play(game, folder / str(styled), script, *args, shots=out)
        if result.code:
            raise ValueError(result.text[-800:] + result.errors[-800:])
        ticks = [line.split(" overlay=")[0] for line in result.text.splitlines() if line.startswith("tick ")]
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
    for bad in (runs[0][1:], ["fault", *runs[0][1:]]):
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


if __name__ == "__main__":
    for case in ("dark", "day"):
        run(case)

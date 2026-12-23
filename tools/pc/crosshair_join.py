"""Window trials for the mouse sight. Run after building pc_game in a disposable MJS checkout."""
import os
from pathlib import Path
import random
import sys

sys.path.insert(0, str(Path("tests").resolve()))
from test_options_live import WRAPS, build_game, play

# Observe the final list handed to SDL, independently of the sight's page cache.
WATCH = r"""
    bars = 0;
    for (int j = 0; o && j < o->count; j++) {
        const PcOverlayItem *p = &o->item[j];
        if (p->place.anchor == PC_OVERLAY_CENTRE && p->look.kind == PC_OVERLAY_BOX &&
            (p->look.h < 3.5f / 240 || p->look.w < 3.5f / 240) &&
            (p->look.h > 8.5f / 240 || p->look.w > 8.5f / 240)) bars++;
    }
    if (bars && (options_up() || !pc_option(PC_OPT_SCHEME))) {
        fprintf(stderr, "unexpected sight at pass %u\n", pc_hooks_frames_completed());
        exit(10);
    }
"""


def check(records, expected):
    if list(records) != [*expected, "end"]:
        raise ValueError(f"incomplete or repeated marks {list(records)}")
    for name, want in expected.items():
        got = records[name]
        if got != want:
            raise ValueError(f"{name}: expected {want}, saw {got}")


def run(case):
    folder = Path("build/pc/join").resolve() / case
    folder.mkdir(parents=True)
    source = Path("tests/pc_options_live.c").read_text()
    for site, replacement in [
        ("static char *words[400];", "static int bars; static char *words[1200];"),
        ("    __real_pc_video_set_overlay(v, o);", WATCH + "    __real_pc_video_set_overlay(v, o);"),
        ('printf("%s %s pass=', 'printf("%s %s bars=%d pass='),
        ("kind, name,\n", "kind, name, bars,\n"),
    ]:
        if source.count(site) != 1:
            raise ValueError(f"probe site {site!r}")
        source = source.replace(site, replacement)
    game = build_game(folder, source, WRAPS)
    shots = Path(os.environ["GAME_WORK"]) / case
    expected = {}
    args = ["--scale", "1"]
    if case == "menus":
        rng = random.Random(71237)
        script = "*pad title~Return .30 Return ?game scene~Z .60 Return .30 free~Z play~Z .40 play~Z =original "
        expected["original"] = (3, 0, 0)
        for i in range(24):
            # Two complete scheme cycles surround twenty unchanged visits.
            change = {0: "Right", 21: "Left", 22: "Right", 23: "Left"}.get(i, "")
            scheme = int(i not in (21, 23))
            script += f".{rng.randrange(6, 25)} menu~Return .25 Up Up .12 Z ?options .{rng.randrange(30, 55)} 2 .18 "
            script += f"=open{i} {change} .12 S ?menu .30 play~Return .20 "
            expected[f"open{i}"] = (4, int(i not in (0, 22)), 0)
            if i in (20, 22):
                script += "*stick:0,-20000 .8 *stick:0,0 .8 "
            else:
                script += f"*look:{rng.choice((-2, 2))},0 .10 "
            script += f"=play{i} "
            expected[f"play{i}"] = (3, scheme, 4 if scheme and i not in (20, 22) else 0)
    elif case in ("enemy", "day"):
        day = case == "day"
        route = "kattelox" if day else "death"
        args += ["--jev-record", "--jev-log", f"build/{case}.log", "--press-file", f"config/pc_play_{route}.press"]
        script = (".26660 menu~Return .30 Up Up .12 Z ?options .40 2 .20 Right .20 S ?menu .30 play~Return .30 " if day else ".1347 ")
        script += "*look:1,-150 .6 " if day else "*look:1,0 .6 "
        for i in range(12):
            script += f"=aim{i} !aim{i} .4 "
            expected[f"aim{i}"] = (3, 1, 4)
        if not day:
            script += "menu~Return .25 W W .12 Space ?options .40 2 .20 =options !options .4"
            expected["options"] = (4, 1, 0)
    else:
        raise ValueError(case)
    result = play(game, folder / "home", script, *args, "--option", "controls.scheme=" + ("2.0" if case == "enemy" else "1.0"), shots=shots)
    for line in result.text.splitlines():
        if line.startswith(("mark ", "stuck ")):
            print(line[:185])
    if result.code or result.text.count("\nmark ") != len(expected) + 1:
        raise ValueError(result.text[-800:] + result.errors[-800:])
    records = {name: (int(m["main"]), int(m["options"][7]), int(m["bars"])) for name, m in result.marks.items()}
    for key in expected:
        if case != "menus" and not (shots / f"{key}.png").stat().st_size:
            raise ValueError(key)
    check(records, expected)
    for name, fault in [("missing", dict(list(records.items())[1:])),
                        ("wrong sight", {**records, next(iter(expected)): (3, 0, 1)})]:
        try:
            check(fault, expected)
        except ValueError as exc:
            print("fault", name, str(exc)[:100])
        else:
            raise ValueError(f"accepted {name}")
    print(case, "PASS", len(expected))


if __name__ == "__main__":
    run(sys.argv[1])

#!/usr/bin/env python3
"""Line and branch coverage of a FUNCTIONAL function under its own functest (m7-finalaudit1; docs/hard/tail-final.md, "Functest audit").

    .venv/bin/python tools/pc/functest_cov.py [--final] [--case TEST:SOURCE:FUNCTION[:UNIT] ...] [--timeout S] [--show N]

Needs a built `build/pc/pc_functest` (`tools/pc/configure_pc.py`, then `ninja -f build/pc/build.ninja build/pc/pc_functest`) and runs
as an MJS job on a committed revision (every job through MJS). It changes nothing under `build/pc`: it takes the commands ninja would
run for `build/pc/pc_functest` (`ninja -t commands`), compiles each named SOURCE again with `-O0 --coverage` into `build/pc-cov/<the
same path>`, reruns only the commands downstream of those objects (archives, the overlay link `tools/pc/ovl_link.py`, the weakened
functest copies, the final link with `--coverage`) with every changed path moved under `build/pc-cov/`, and then, per case, deletes the
old counters, runs `build/pc-cov/build/pc/pc_functest --only TEST` and reads `gcov --json-format --stdout --branch-probabilities --branch-counts` over every
instrumented object of SOURCE. A function compiled into two objects (the functest's weakened copy and the library's) has its counts
summed per line.

Per case it prints one line
    functest-cov: TEST FUNCTION (SOURCE): test PASS|FAIL, calls N, lines E/T, branches B/A taken; unexecuted: L1 L2 ...
and the source text of up to `--show` (default 40) unexecuted lines. `--final` adds the 22 final rows of docs/hard/tail-final.md
(`FINAL`). The last line is `functest-cov: PASS (...)` when every test passed and every function was entered at least once, else
`functest-cov: FAIL (...)`; exit 0 / 1, 2 a setup error (no ninja file, no such compile command, gcov missing).
-O0 is chosen so that a line counts where it is written; the test's verdict at -O0 is printed but the coverage is the result, the
normal build's verdict is make pc-test's.
"""
import argparse
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
NINJA = "build/pc/build.ninja"
TARGET = "build/pc/pc_functest"
COV = "build/pc-cov/"

# The 22 final FUNCTIONAL rows (docs/hard/tail-final.md): (row, functest name, source, function)
FINAL = [
    ("F017", "Load_screen_spin_step", "src/main/cd_loader.c", "Load_screen_spin_step"),
    ("F018", "Load_screen_close_ring", "src/main/cd_loader.c", "Load_screen_close_ring"),
    ("F020", "Sound_init", "src/main/cd_loader.c", "Sound_init"),
    ("F021", "Sound_mixer_step", "src/main/cd_loader.c", "Sound_mixer_step"),
    ("F022", "Cd_read_buffer_start", "src/main/cd_loader.c", "Cd_read_buffer_start"),
    ("F023", "Cd_state_read_range", "src/main/cd_loader.c", "Cd_state_read_range"),
    ("F024", "Cd_state_read_chunks", "src/main/cd_loader.c", "Cd_state_read_chunks"),
    ("F032", "Backdrop_draw_layers", "src/main/world_draw.c", "Backdrop_draw_layers"),
    ("F062", "StgFx_step_effect", "src/main/stage_fx.c", "StgFx_step_effect"),
    ("F075", "Map_part_collide", "src/main/collide_moji_hud.c", "Map_part_collide"),
    ("F094", "Hud_draw_weapon_gauge", "src/main/collide_moji_hud.c", "Hud_draw_weapon_gauge"),
    ("F109", "Model_block_draw", "src/main/actor_math.c", "Model_block_draw"),
    ("F118", "Nearobj_pair_collide", "src/main/nearobj_collide.c", "Nearobj_pair_collide"),
    ("F134", "st02_Stg_scene_phase_step", "src/ovl/st02/opening_flight_scene.c", "Stg_scene_phase_step"),
    ("F139", "st03_St03_step_area_2_scene_select", "src/ovl/st03/area_spawns_and_forest_scenes.c", "St03_step_area_2_scene_select"),
    ("F194", "st14_Stg_fx_sparks_update", "src/ovl/st0e/switches_and_objects.c", "Stg_fx_sparks_update"),
    ("F208", "st14_Stg_fx_sparks_update", "src/ovl/st14/stage_objects.c", "Stg_fx_sparks_update"),
    ("F215", "st17_St17_draw_sphere_quads", "src/ovl/st17/point_actors_shots.c", "St17_draw_sphere_quads"),
    ("F217", "st19_St19_step_aim_release_child", "src/ovl/st19/near_actors_and_gun_foes.c", "St19_step_aim_release_child"),
    ("F232", "st14_Stg_fx_sparks_update", "src/ovl/st1a/effects.c", "Stg_fx_sparks_update"),
    ("F241", "st1d_Stg_spawn_pass_nodes", "src/ovl/st1d/key_door.c", "Stg_spawn_pass_nodes"),
    ("F247", "support_Support_draw_weapon_list", "src/ovl/support/support_screen.c", "Support_draw_weapon_list"),
]


class SetupError(Exception):
    pass


def path_re(path):
    """`path` as a whole word of a command line (a following `.d` or other suffix is part of the same file and moves with it)."""
    return re.compile(r"(?<![\w/.-])" + re.escape(path) + r"(?![\w/-])")


def is_compile_of(cmd, source):
    return re.search(r"(?:^|\s)-c\s+" + re.escape(source) + r"(?:\s|$)", cmd) is not None


def outputs(cmd):
    """The files a build command writes: after -o / --out / `ar rcs`; an objcopy's last argument."""
    try:
        toks = shlex.split(cmd)
    except ValueError:
        toks = cmd.split()
    outs = []
    for i, t in enumerate(toks[:-1]):
        if t in ("-o", "--out", "rcs"):
            outs.append(toks[i + 1])
    if toks and Path(toks[0]).name == "objcopy" and not outs:
        outs.append(toks[-1])
    return outs


def rewrite(cmd, changed):
    for p in sorted(changed, key=len, reverse=True):
        cmd = path_re(p).sub(COV + p, cmd)
    return cmd


def plan(commands, sources):
    """The commands to run, rewritten: each SOURCE compiled with -O0 --coverage into build/pc-cov, then every command downstream."""
    changed, out = set(), []
    for src in sources:
        hits = [c for c in commands if is_compile_of(c, src)]
        if not hits:
            raise SetupError(f"no compile command for {src} in the commands of {TARGET}")
        for c in hits:
            changed.update(outputs(c))
    for c in commands:
        if any(is_compile_of(c, s) for s in sources):
            out.append(re.sub(r"(\s)-c(\s)", r"\1-O0 --coverage -c\2", rewrite(c, changed), count=1))
            continue
        if not any(path_re(p).search(c) for p in changed):
            continue
        changed.update(outputs(c))
        r = rewrite(c, changed)
        if TARGET in outputs(c):
            # right after the driver: the link command may go on (`&& tools/pc/build_rev.py --write $out`)
            r = re.sub(r"^(\S+)", r"\1 --coverage", r, count=1)
        out.append(r)
    return out


def gcov_lines(source, function):
    """{line: count}, [(line, taken, total)], calls for `function` summed over every instrumented object of `source`."""
    counts, branches, calls, found = {}, {}, 0, False
    for obj in sorted((ROOT / COV).rglob("*.o")):
        if not obj.with_suffix(".gcno").exists():
            continue
        # gcov takes the object itself and reads its .gcno/.gcda; the file filter below picks `source` (also a file
        # #included by another translation unit, the LOGO functest's case)
        r = subprocess.run(["gcov", "--json-format", "--stdout", "--branch-probabilities", "--branch-counts", str(obj)],
                           cwd=ROOT, capture_output=True, text=True)
        for line in r.stdout.splitlines():
            if not line.startswith("{"):
                continue
            for f in json.loads(line).get("files", []):
                if not f.get("file", "").endswith(source):
                    continue
                for fn in f.get("functions", []):
                    if fn.get("name") == function:
                        found = True
                        calls += fn.get("execution_count", 0)
                        lo, hi = fn["start_line"], fn["end_line"]
                        for ln in f.get("lines", []):
                            n = ln["line_number"]
                            if lo <= n <= hi and ln.get("function_name", function) == function:
                                counts[n] = counts.get(n, 0) + ln.get("count", 0)
                                bs = ln.get("branches", [])
                                prev = branches.get(n, [0] * len(bs))
                                if len(prev) == len(bs):
                                    branches[n] = [a + b.get("count", 0) for a, b in zip(prev, bs)]
    return (counts, branches, calls) if found else None


def by_test(cases):
    """`cases` with each test's cases together, in the order the tests first appear: a test's counters are read before the next
    test's run clears them (F194, F208 and F232 share one test; F232 after F215 and F217 read cleared counters)."""
    order = {}
    for c in cases:
        order.setdefault(c[1], len(order))
    return sorted(cases, key=lambda c: order[c[1]])


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--final", action="store_true", help="the 22 final rows of docs/hard/tail-final.md")
    ap.add_argument("--case", action="append", default=[],
                    help="TEST:SOURCE:FUNCTION[:UNIT] (UNIT, the file compiled, when SOURCE is #included by it)")
    ap.add_argument("--timeout", type=int, default=1800)
    ap.add_argument("--show", type=int, default=40, help="unexecuted source lines printed per case")
    a = ap.parse_args()
    cases = [(row, t, s, f, s) for row, t, s, f in FINAL] if a.final else []
    for c in a.case:
        t, s, f, *unit = c.split(":")
        cases.append(("-", t, s, f, unit[0] if unit else s))
    if not cases:
        ap.error("nothing to do: --final or --case")
    try:
        if not (ROOT / NINJA).exists() or not (ROOT / TARGET).exists():
            raise SetupError(f"{NINJA} / {TARGET} missing: configure and build the PC functest first")
        if not shutil.which("gcov"):
            raise SetupError("gcov not found")
        cmds = subprocess.run(["ninja", "-f", NINJA, "-t", "commands", TARGET], cwd=ROOT, capture_output=True, text=True,
                              check=True).stdout.splitlines()
        steps = plan(cmds, sorted({u for *_x, u in cases}))
    except (SetupError, subprocess.CalledProcessError) as e:
        print(f"functest-cov: setup error: {e}", file=sys.stderr)
        return 2
    if (ROOT / COV).exists():
        shutil.rmtree(ROOT / COV)
    for step in steps:
        for o in outputs(step):
            (ROOT / o).parent.mkdir(parents=True, exist_ok=True)
        print(f"functest-cov: step: {step[:200]}{' ...' if len(step) > 200 else ''}", flush=True)
        if subprocess.run(["bash", "-c", step], cwd=ROOT).returncode != 0:
            print(f"functest-cov: setup error: step failed: {step[:300]}", file=sys.stderr)
            return 2
    prog = ROOT / COV / TARGET
    results, bad = {}, []
    for row, test, src, func, _unit in by_test(cases):
        if test not in results:
            for g in (ROOT / COV).rglob("*.gcda"):
                g.unlink()
            try:
                r = subprocess.run([str(prog), "--only", test], cwd=ROOT, capture_output=True, text=True, timeout=a.timeout)
                # the verdict is the runner's own `pc-functest: PASS|FAIL` line on stdout (a test may print notes on stderr)
                verdict = [ln for ln in r.stdout.splitlines() if ln.startswith("pc-functest: ")]
                tail = verdict[-1:] or (r.stdout + r.stderr).strip().splitlines()[-1:] or [""]
                ok = r.returncode == 0 and tail[0].startswith("pc-functest: PASS")
            except subprocess.TimeoutExpired:
                ok, tail = False, ["timeout"]
            results[test] = (ok, tail[0], {})
        ok, tail, cache = results[test]
        if (src, func) not in cache:
            cache[(src, func)] = gcov_lines(src, func)
        got = cache[(src, func)]
        if got is None:
            print(f"functest-cov: {row} {test} {func} ({src}): test {'PASS' if ok else 'FAIL'}, function not found in gcov output")
            bad.append(row)
            continue
        counts, branches, calls = got
        unexec = sorted(n for n, c in counts.items() if c == 0)
        btot = sum(len(v) for v in branches.values())
        btaken = sum(1 for v in branches.values() for c in v if c > 0)
        print(f"functest-cov: {row} {test} {func} ({src}): test {'PASS' if ok else 'FAIL'} [{tail}], calls {calls}, "
              f"lines {len(counts) - len(unexec)}/{len(counts)}, branches {btaken}/{btot} taken; "
              f"unexecuted: {' '.join(map(str, unexec)) or 'none'}")
        text = (ROOT / src).read_text(errors="replace").splitlines()
        for n in unexec[:a.show]:
            print(f"    {src}:{n}: {text[n - 1].strip()[:140]}")
        partial = [n for n in sorted(branches) if counts.get(n, 0) and any(c == 0 for c in branches[n])]
        for n in partial[:a.show]:
            print(f"    branch {src}:{n}: counts {branches[n]}: {text[n - 1].strip()[:110]}")
        if not ok or calls == 0:
            bad.append(row)
    print(f"functest-cov: {'FAIL' if bad else 'PASS'} ({len(cases)} case(s); {len(bad)} failed or not entered"
          f"{': ' + ' '.join(bad) if bad else ''})")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

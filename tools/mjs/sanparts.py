#!/usr/bin/env python3
"""`make pc-san-test` cut in two for a routed tip test (m7-gatecode1fix1; review of m7-gatecode1 r1, finding 2).

    .venv/bin/python tools/mjs/sanparts.py code|disc [--build-dir build/pc-san] [--timeout S] [--gte-count N]

Run after `make pc-san`, inside an MJS job. Together with the sanitized function batches (tools/pc/functest_farm.py --san on
the submitting host) the two parts are exactly the steps tools/pc/san_test.py runs, with san_test's own functions and verdict
rules:

  code  1. the negative controls; 2. every program of `make pc-test` except pc_functest (pc_selftest ... pc_launcher_demo,
        pc_cardtest); 3. the GTE replay. They read no disc data (measured on the code-only route, docs/mjs.md "Gate routing"),
        so this part runs in the code half.
  disc  4. the check programs on the disc image (`make pc-cd/pc-xa/pc-data/pc-gtelib` wrappers) and 5. the game on the disc
        image and on the CHD. They need disks/ and extract/: this part uses --game-data, and a missing disc is a FAIL here (exit 1),
        never a skip, since the routed plan has no other place that runs it.

Prints san_test's per-program lines and one last line `pc-san part code|disc: PASS|FAIL (...)`; exit 0 PASS, 1 FAIL,
2 setup error.
"""
import argparse
import shlex
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import san_test as s  # noqa: E402

# (program, extra argument folders under the build dir, PASS pattern): san_test.main's order, pc_functest left out
PROGRAMS = [("pc_selftest", [], "pc-selftest"), ("pc_gputest", [], "pc-gputest"), ("pc_gpusoft", [], "pc-gpusoft"),
            ("pc_gtetest", [], "pc-gtetest"), ("pc_cdtest", ["cdtest-work"], "pc-cdtest"),
            ("pc_xatest", ["xatest-work"], "pc-xatest"), ("pc_xaplay --dummy", None, "pc-xaplay"),
            ("pc_padtest", ["padtest-work"], "pc-padtest"), ("pc_padinput", [], "pc-padinput"),
            ("pc_datatest", [], "pc-datatest"), ("pc_threadtest", [], "pc-threadtest"),
            ("pc_libgtetest", [], "pc-libgtetest"), ("pc_sndtest", "sound", "pc-sndtest"), ("pc_sputest", [], "pc-sputest"),
            ("pc_videotest", ["videotest-work"], "pc-videotest"), ("pc_launcher_demo", "launcher", "pc-launcher-demo"),
            ("pc_cardtest", [], "pc-cardtest")]


def code_part(rep, build, w, env, t, count):
    from mml_temp import scratch
    s.run_controls(rep, build, env, t)
    for name, extra, pat in PROGRAMS:
        if extra is None:                                       # pc_xaplay reads the arguments pc_xatest wrote
            args = ROOT / w / "xatest-work" / "play.args"
            if not args.is_file():
                rep.programs += 1
                rep.fail(name, f"{w}/xatest-work/play.args is missing (pc_xatest writes it)")
                continue
            s.check_program(rep, name, [str(build / "pc_xaplay"), "--dummy"] + shlex.split(args.read_text()), env, t,
                            pat + ": PASS")
        elif extra in ("sound", "launcher"):
            with scratch("pc") as work:
                e = dict(env, TMPDIR=str(work), **({"MML_TMPDIR": str(work)} if extra == "sound" else {}))
                argv = [str(build / name)] + (["--test"] if extra == "launcher" else [])
                s.check_program(rep, name, argv, e, t, pat + ": PASS")
        else:
            s.check_program(rep, name, [str(build / name)] + [f"{w}/{d}" for d in extra], env, t, pat + ": PASS")
    s.run_replay(rep, build, env, t, count)


def disc_part(rep, build, env, t):
    s.run_wrappers(rep, build, env, t)
    s.run_game(rep, build, env, t)
    s.run_game(rep, build, env, t, chd=s.CHD)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("part", choices=("code", "disc"))
    ap.add_argument("--build-dir", default=s.DEFAULT_DIR)
    ap.add_argument("--timeout", type=float, default=s.TIMEOUT)
    ap.add_argument("--gte-count", type=int, default=None)
    a = ap.parse_args(argv)
    try:
        build = (ROOT / a.build_dir).resolve()
        if not build.is_relative_to((ROOT / "build").resolve()):
            raise s.SetupError(f"--build-dir {a.build_dir}: not under build/")
        w = build.relative_to(ROOT).as_posix()
        if a.part == "disc":
            missing = [p for p in (s.CUE, s.DISC_XML, s.CHD) if not (ROOT / p).is_file()]
            if missing:
                print(f"pc-san part disc: FAIL (no {', '.join(map(str, missing))}: this part requires verified game inputs)")
                return 1
            dirs = [o for _t, _p, o, _l, _g in s.WRAPPERS] + ["game", "game-chd"]
        else:
            import gte_vectors as gv     # noqa: PLC0415
            dirs = ["gte", "cdtest-work", "xatest-work", "padtest-work"]
        for d in dirs:
            s.prepare_dir(f"{w}/{d}")
        env, rep, t0 = s.environment(), s.Report(), time.monotonic()
        if a.part == "code":
            count = a.gte_count if a.gte_count is not None else gv.DEFAULT_COUNT
            code_part(rep, build, w, env, a.timeout, count)
        else:
            disc_part(rep, build, env, a.timeout)
    except s.SetupError as e:
        print(f"pc-san part {a.part}: setup error: {e}", file=sys.stderr)
        return 2
    summary = f"{rep.programs} programs, {rep.controls} negative controls, {time.monotonic() - t0:.0f} s"
    if rep.failed:
        print(f"pc-san part {a.part}: FAIL ({len(rep.failed)} failed: {', '.join(rep.failed)}; {summary})")
        return 1
    print(f"pc-san part {a.part}: PASS ({summary})")
    return 0


if __name__ == "__main__":
    sys.exit(main())

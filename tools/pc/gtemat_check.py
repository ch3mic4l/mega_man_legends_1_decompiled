#!/usr/bin/env python3
"""The contract check of the libgte matrix and light HLEs against the original library (docs/pc-port/libgte-set-up-and-libsys.md, "libgte set-up and libsys";
`make pc-gtemat`; needs `make`, `make extract` and `make redux`).

    .venv/bin/python tools/pc/gtemat_check.py [--only NAME ...] [--count N] [--seed N] [--out build/pc/gtemat] [--timeout S]
                                              [--redux PATH] [--program build/pc/pc_libgtetest] [--no-build] [--reuse-redux]

1. tools/pc/redux_gtemat.py measures the original library in PCSX-Redux: per case the return, all 64 GTE registers after the call and
   the memory the case looks at (`redux.out`; the plan is `replay.in`, the raw log `gtemat.log`).
2. `build/pc/pc_libgtetest --replay replay.in pc.out EXE` runs the same plan through the HLEs in src/pc/psyq/libgte.c on the PC GTE
   (the library's own sine table from the extracted ROCK_NEO.EXE, whose SHA-1 is checked against config/disc.us.yaml) and writes the
   same format.
3. Per function `MATCH <fn>: N cases` or `DIFF <fn>: first at <case>/<tag>: <what differs>; K of N cases differ`, what being the return,
   a GTE register (by name) or a memory area, ours against Redux. Then a negative run on each function: one register word of the
   function's first case changed in a copy of our output must be reported (else the comparison proves nothing).

`--reuse-redux` skips step 1 when `build/pc/gtemat/redux.meta.json` records the same Redux binary, probe script, stub, booted EXE, resolved addresses and plan
(a change of src/pc/ alone is then judged in seconds). The EXE is the built `build/us/ROCK_NEO.EXE`, which Redux boots; its SHA-1 must be the
original's (`config/disc.us.yaml`, else exit 2), and the addresses resolved from `build/us/main.elf` (the hook and every function of the plan) are part of the identity. Nothing of the game is stored: arguments, register values and bytes of our own
buffers only, all under build/ (an outside or symlinked --out, an output that is not a plain file with a single link, is exit 2).

Last line `pc-gtemat: PASS (...)` / `pc-gtemat: FAIL (...)`; exit 0 / 1 a difference or a failed run / 2 setup error.
"""
import argparse
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import cd_check  # noqa: E402
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)
import redux_gtemat as rg  # noqa: E402
import smoke  # noqa: E402
from cd_check import SetupError  # noqa: E402

TIMEOUT = 300
SCHEMA = 2
REG_NAMES = (["VXY0", "VZ0", "VXY1", "VZ1", "VXY2", "VZ2", "RGBC", "OTZ", "IR0", "IR1", "IR2", "IR3", "SXY0", "SXY1", "SXY2", "SXYP", "SZ0",
              "SZ1", "SZ2", "SZ3", "RGB0", "RGB1", "RGB2", "RES1", "MAC0", "MAC1", "MAC2", "MAC3", "IRGB", "ORGB", "LZCS", "LZCR",
              "R11R12", "R13R21", "R22R23", "R31R32", "R33", "TRX", "TRY", "TRZ", "L11L12", "L13L21", "L22L23", "L31L32", "L33", "RBK",
              "GBK", "BBK", "LR1LR2", "LR3LG1", "LG2LG3", "LB1LB2", "LB3", "RFC", "GFC", "BFC", "OFX", "OFY", "H", "DQA", "DQB", "ZSF3",
              "ZSF4", "FLAG"])
assert len(REG_NAMES) == 64


def parse_output(text):
    """[(id, {'ret': str, 'post': [64 words], 'mem': {tag: hex}})] from a replay or Redux output; ValueError on a malformed one."""
    steps, cur = [], None
    for raw in text.splitlines():
        line = raw.strip()
        if not line:
            continue
        kind, _, rest = line.partition(" ")
        if kind == "step":
            cur = (rest, {"ret": None, "post": None, "mem": {}})
            steps.append(cur)
        elif cur is None:
            raise ValueError(f"{kind} outside a step: {line!r}")
        elif kind == "ret":
            cur[1]["ret"] = rest
        elif kind == "post":
            words = rest.split()
            if len(words) != 64:
                raise ValueError(f"post line with {len(words)} words in step {cur[0]}")
            cur[1]["post"] = words
        elif kind == "mem":
            parts = rest.split(" ", 2)
            if len(parts) != 3:
                raise ValueError(f"bad mem line in step {cur[0]}")
            cur[1]["mem"][parts[0]] = (parts[1], parts[2])
        elif kind == "end":
            if cur[1]["ret"] is None or cur[1]["post"] is None:
                raise ValueError(f"step {cur[0]} is incomplete")
            cur = None
        else:
            raise ValueError(f"unknown line: {line!r}")
    if cur is not None:
        raise ValueError("the output ends inside a step")
    return steps


def diff_step(ours, theirs):
    """What differs in one step: a list of 'what: ours X Redux Y' texts."""
    out = []
    if ours["ret"] != theirs["ret"]:
        out.append(f"return: ours {ours['ret']} Redux {theirs['ret']}")
    for i, (a, b) in enumerate(zip(ours["post"], theirs["post"])):
        if a != b:
            out.append(f"{REG_NAMES[i]} (register {i}): ours {a} Redux {b}")
    for tag in sorted(set(ours["mem"]) | set(theirs["mem"])):
        a, b = ours["mem"].get(tag), theirs["mem"].get(tag)
        if a != b:
            if a is None or b is None or a[1] == b[1]:
                out.append(f"memory '{tag}': looked at in one output only")
            else:
                first = next(k for k in range(0, min(len(a[1]), len(b[1])), 2) if a[1][k:k + 2] != b[1][k:k + 2])
                out.append(f"memory '{tag}' byte {first // 2}: ours {a[1][first:first + 2]} Redux {b[1][first:first + 2]}")
    return out


def compare(plan, ours, theirs):
    """{function: [cases, [(id, [what ...]) of the differing cases]]} for the plan's steps (a function in plan order)."""
    if not (len(plan) == len(ours) == len(theirs)):
        raise SetupError(f"the plan has {len(plan)} steps, our output {len(ours)}, Redux's {len(theirs)}")
    result = {}
    for st, (oid, o), (rid, r) in zip(plan, ours, theirs):
        want = f"{st['case']} {st['tag']}"
        if oid != want or rid != want:
            raise SetupError(f"output out of step with the plan at {want!r}: ours {oid!r}, Redux's {rid!r}")
        ent = result.setdefault(st["fn"], [0, []])
        ent[0] += 1
        d = diff_step(o, r)
        if d:
            ent[1].append((st["tag"], d))
    return result


def judge(result, limit=3):
    """(lines, number of functions that differ)."""
    lines, bad = [], 0
    for fn, (n, diffs) in result.items():
        if not diffs:
            lines.append(f"MATCH {fn}: {n} cases")
            continue
        bad += 1
        tag, what = diffs[0]
        lines.append(f"DIFF {fn}: first at {tag}: {'; '.join(what[:limit])}{'; ...' if len(what) > limit else ''}; {len(diffs)} of {n} cases differ")
    return lines, bad


def negative_control(plan, ours, theirs):
    """Per function the comparer must see a changed word: the first case's register 0 (VXY0) flipped in a copy of our output.
    Returns the functions whose change was not reported."""
    missed, seen = [], set()
    mutated = [(i, {"ret": o["ret"], "post": list(o["post"]), "mem": dict(o["mem"])}) for i, o in ours]
    for k, st in enumerate(plan):
        if st["fn"] in seen:
            continue
        seen.add(st["fn"])
        w = mutated[k][1]["post"]
        w[0] = f"{int(w[0], 16) ^ 1:08x}"
    res = compare(plan, mutated, theirs)
    for fn in seen:
        if not res[fn][1] or res[fn][1][0][0] != next(s["tag"] for s in plan if s["fn"] == fn):
            missed.append(fn)
    return missed


def sha256_of(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def booted_exe_sha1(exe, want):
    """SHA-1 of the EXE Redux boots (the built one); a setup error unless it is the original's (a recording of a rebuilt EXE would be labelled
    as the original's)."""
    exe = Path(exe)
    if not exe.is_file():
        raise SetupError(f"{cd_check.label_of(exe)} is missing (make)")
    got = hashlib.sha1(exe.read_bytes()).hexdigest()
    if got != want:
        raise SetupError(f"{cd_check.label_of(exe)} (the EXE Redux boots) is not the original ROCK_NEO.EXE of {cd_check.CONFIG}")
    return got


def address_map(plan, elf):
    """{name: address} of what the probe resolves from the built ELF: the hook and every function of the plan (a setup error for a missing
    one). The recording depends on these addresses (the code the stub calls), not on the rest of the ELF."""
    elf = Path(elf)
    if not elf.is_file():
        raise SetupError(f"{cd_check.label_of(elf)} is missing (make)")
    symbols = {n: a for n, a, _, _ in smoke.elf_symbols(elf)}
    out = {}
    for name in sorted({rg.HOOK} | {st["fn"] for st in plan}):
        if name not in symbols:
            raise SetupError(f"{cd_check.label_of(elf)}: no symbol {name}")
        out[name] = f"{symbols[name]:08x}"
    return out


def recorded_bios(path):
    """The identity in `redux.bios` (the `bios <identity>` line `redux_gtemat.run` writes beside a successful recording), "?" when the file is
    missing (a recording made before the BIOS was kept) or has no such line."""
    try:
        for line in Path(path).read_text().splitlines():
            if line.startswith("bios "):
                return line[5:].strip() or "?"
    except OSError:
        pass
    return "?"


def meta_of(redux, exe_sha1, plan_text, addresses):
    """What a recording depends on: the Redux binary, the probe, the stub, the EXE Redux booted, the addresses resolved from the built ELF and the plan."""
    return {"schema": SCHEMA, "redux": str(redux), "redux_sha256": sha256_of(redux), "probe_sha256": sha256_of(rg.LUA),
            "stub_sha256": sha256_of(rg.STUB_S), "stub_ld_sha256": sha256_of(rg.STUB_LD), "exe_sha1": exe_sha1, "addresses": addresses,
            "plan_sha256": hashlib.sha256(plan_text.encode()).hexdigest()}


def prepare_output(path):
    """Remove a previous file (a plain file with one link, else a setup error), so nothing is written through a link."""
    if os.path.lexists(path):
        st = os.lstat(path)
        if not os.path.isfile(path) or os.path.islink(path) or st.st_nlink != 1:
            raise SetupError(f"{cd_check.label_of(path)}: not a plain file with a single link")
        os.unlink(path)


def write_new(path, text):
    prepare_output(path)
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o644)
    with os.fdopen(fd, "w") as f:
        f.write(text)


def recording(plan, plan_text, want_meta, out, redux, timeout, reuse_requested):
    """Redux's recording of `plan` in `out`: the one on disk when `reuse_requested` and `redux.meta.json` matches `want_meta`, else a new
    run. Returns (reused, ok, message, bios); a reused recording's BIOS is the one beside it (`redux.bios`). A refresh first drops the old
    metadata: a failed run leaves the old results behind, and without it they would be taken for the new Redux's recording."""
    meta, replay_in, redux_out = out / "redux.meta.json", out / "replay.in", out / "redux.out"
    reuse = False
    if reuse_requested:
        try:
            reuse = (json.loads(meta.read_text()) == want_meta and redux_out.is_file() and replay_in.is_file()
                     and replay_in.read_text() == plan_text)
        except (OSError, ValueError):
            reuse = False
        print("pc-gtemat: reusing the recording of Redux" if reuse else "pc-gtemat: no matching recording, running Redux")
    if reuse:
        return True, True, "", recorded_bios(out / "redux.bios")
    prepare_output(meta)
    ok, msg, _, bios = rg.run(plan, out, redux, timeout)
    return False, ok, msg, bios


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", nargs="+", metavar="FUNCTION")
    ap.add_argument("--count", type=int, default=300, help="random cases per function (default 300)")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--out", default="build/pc/gtemat")
    ap.add_argument("--timeout", type=float, default=900.0, help="Redux's wall-clock limit in seconds")
    ap.add_argument("--redux", default=str(rg.REDUX))
    ap.add_argument("--program", default="build/pc/pc_libgtetest")
    ap.add_argument("--no-build", action="store_true", help="do not run ninja for the program first")
    ap.add_argument("--reuse-redux", action="store_true", help="skip Redux when its recording of this plan is on disk and nothing it depends on changed")
    args = ap.parse_args(argv)
    try:
        with smoke.terminate_guard() as guard:
            code = check(args, guard)
            guard.check()
            return code
    except (SetupError, rg.SetupError, smoke.SetupError, OSError, ValueError, yaml.YAMLError) as e:
        print(f"pc-gtemat: setup error: {e}")
        return 2
    except smoke.Terminated as e:
        print(f"pc-gtemat: stopped by signal {e.signum}")
        return 128 + e.signum


def check(args, guard):
    out = cd_check.under_build(args.out)
    program = cd_check.under_build(args.program)
    cd_check.preflight(out, ["gtemat_check.log", "replay.in", "redux.out", "pc.out", "redux.meta.json", "redux.bios", "gtemat.bios"])   # before the first mkdir or subprocess
    config = yaml.safe_load((ROOT / cd_check.CONFIG).read_text())
    sha1 = cd_check.expected_sha1(config)
    exe_path = ROOT / cd_check.EXTRACTED_EXE
    if not exe_path.is_file():
        raise SetupError(f"{cd_check.EXTRACTED_EXE} is missing (make extract)")
    if hashlib.sha1(exe_path.read_bytes()).hexdigest() != sha1:
        raise SetupError(f"{cd_check.EXTRACTED_EXE} does not match {cd_check.CONFIG}")
    redux = Path(args.redux).resolve()
    if not redux.is_file():
        raise SetupError(f"no Redux binary (make redux): {redux}")
    if args.out != str(out) and Path(args.out).resolve() != out:
        raise SetupError(f"--out {args.out} resolves to {out}")

    plan = rg.make_steps(set(args.only) if args.only else None, args.count, args.seed)
    if not plan:
        raise SetupError("the plan is empty")
    plan_text = rg.replay_in(plan)
    out.mkdir(parents=True, exist_ok=True)
    replay_in, redux_out, pc_out, meta = out / "replay.in", out / "redux.out", out / "pc.out", out / "redux.meta.json"

    if not args.no_build:
        r = subprocess.run(["nice", "-n", "19", "ninja", "-f", str((program.parent / "build.ninja").relative_to(ROOT)), "-j", str(jobs.PC_JOBS),
                            str(program.relative_to(ROOT))], cwd=ROOT)
        if r.returncode != 0:
            raise SetupError("building the program failed")
    if not program.is_file():
        raise SetupError(f"{cd_check.label_of(program)}: not built")

    booted = booted_exe_sha1(rg.EXE, sha1)
    addresses = address_map(plan, rg.ELF)
    want_meta = meta_of(redux, booted, plan_text, addresses)
    reuse, ok, msg, bios = recording(plan, plan_text, want_meta, out, redux, args.timeout, args.reuse_redux)
    if not reuse:
        print(f"redux: {'PASS' if ok else 'FAIL'}: {msg} ({smoke.bios_text(bios)})")
        if not ok:
            print(f"pc-gtemat: FAIL (the probe run failed: {msg}; log {cd_check.label_of(out / 'gtemat.log')})")
            return 1
        # what Redux booted and resolved must be what was fingerprinted before the run (a rebuild in between would mislabel the recording)
        if booted_exe_sha1(rg.EXE, sha1) != booted or address_map(plan, rg.ELF) != addresses:
            raise SetupError("build/us changed while Redux ran: run again")
        write_new(meta, json.dumps(want_meta, indent=1, sort_keys=True) + "\n")

    prepare_output(pc_out)
    with cd_check.open_log(out / "gtemat_check.log") as log:
        code, line = cd_check.run_program(program, ["--replay", str(replay_in), str(pc_out), str(exe_path)], log, "replay")
        print(f"replay: {line}")
        if code == 2:
            raise SetupError(f"the program reports a setup error: {line}")
        if code != 0:
            print(f"pc-gtemat: FAIL (the program {cd_check.describe(code)}: {line}; log {cd_check.label_of(out / 'gtemat_check.log')})")
            return 1
        ours, theirs = parse_output(pc_out.read_text()), parse_output(redux_out.read_text())
        result = compare(plan, ours, theirs)
        lines, bad = judge(result)
        for ln in lines:
            print(ln)
            log.write(ln + "\n")
        missed = negative_control(plan, ours, theirs)
        for fn in missed:
            print(f"negative control: a changed register word of {fn} was not reported")
    n_cases = sum(n for n, _ in result.values())
    if bad or missed:
        print(f"pc-gtemat: FAIL ({bad} of {len(result)} functions differ{', the negative control missed ' + ', '.join(missed) if missed else ''}; "
              f"log {cd_check.label_of(out / 'gtemat_check.log')})")
        return 1
    print(f"pc-gtemat: PASS ({len(result)} functions, {n_cases} cases: return, all 64 GTE registers and the memory looked at equal Redux's; "
          f"a changed word is reported in every function; Redux's recording: {smoke.bios_text(bios)})")
    return 0


if __name__ == "__main__":
    sys.exit(main())

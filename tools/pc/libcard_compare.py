#!/usr/bin/env python3
"""Compare the return values of two sets of retained libcard captures, step by step (docs/pc-card.md, "Memory card", "Measured record", "T1
r2: the returns across the two BIOSes"; M7 task 19).

    .venv/bin/python tools/pc/libcard_compare.py DIR_A DIR_B [--variant V ...]

`DIR_A/<variant>.log` and `DIR_B/<variant>.log` are probe logs of `redux_libcard.py` (default variants: present swapped nocard infoq loadq,
the five that exist in both BIOSes' captures). Both are parsed with the tool's own strict parser and must have the plan's steps (same case,
tag, function address, argument registers and delay, in the plan's order, as many as the current plan, the plan being resolved on the built
ELF and the assembled stub, so `make` first); anything else is exit 2: a different call must not be classed under the planned function's name. Each step's return value is compared, and
a difference is put in a class by the function that returned it, never by its value:

    undefined   `StartPAD`, `_new_card`: the call has no defined return value (void in the SDK; the game ignores it, and the register holds
                what the caller left there, which depends on the BIOS)
    timing      `VSync`: the counter of horizontal blanks or frames since an earlier call, a function of the time the earlier steps took
    mask        `r_wait_all`: the event mask the polling wait took (bit i = event i hit): which events were ready when the wait looked
    other       every other function: a real result of the call; any such difference is a failure

The output is one line per difference (`variant case/tag fn: A 0x.. B 0x.. [class]`), then a summary per variant and the last line
`libcard-compare: N steps, E equal, U undefined, T timing, M mask, X other`; exit 0 when no `other` difference, 1 when there is one, 2 for
a setup error (a missing or unparsable log, a step list that is not the plan's). Nothing is written, nothing is read but the two logs.
This is the comparison behind the sentence in the docs about the old OpenBIOS captures and the SCPH-7001 recaptures: it does **not**
say the returns are equal; it says which differ, and of what kind.
"""
import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import redux_libcard as rl  # noqa: E402

DEFAULT_VARIANTS = ("present", "swapped", "nocard", "infoq", "loadq")
CLASSES = {"StartPAD": "undefined", "_new_card": "undefined", "VSync": "timing", "r_wait_all": "mask"}


class SetupError(Exception):
    pass


def plan_of(variant):
    """The plan of `variant` resolved to addresses (`redux_libcard.capture_plan`: the built ELF and the assembled stub; needs `make`)."""
    return rl.capture_plan(variant)


def returns(path, variant):
    """[(case, tag, fn name, return)] of the capture `path` against the current plan of `variant`."""
    try:
        text = Path(path).read_text()
    except OSError as e:
        raise SetupError(f"{path}: {e.strerror or e}") from e
    try:
        logs = rl.parse_log(text)
    except ValueError as e:
        raise SetupError(f"{path}: the log does not parse: {e}") from e
    try:
        plan = plan_of(variant)
    except rl.SetupError as e:
        raise SetupError(str(e)) from e
    if len(logs) != len(plan):
        raise SetupError(f"{path}: {len(logs)} steps, the plan of {variant} has {len(plan)}")
    # the class of a return is the planned function's, so the logged call must be that function: address, argument registers and delay
    # (a descriptor argument against the open before it) are checked against the plan resolved on the built ELF and the assembled stub
    bad = rl.identity_problems(plan, logs)
    if bad:
        raise SetupError(f"{path}: the log is not a record of the plan's calls: {bad[0]}" + (f" (+{len(bad) - 1} more)" if len(bad) > 1 else ""))
    out = []
    for k, (p, st) in enumerate(zip(plan, logs)):
        if st.ret is None:
            raise SetupError(f"{path}: step {k + 1} ({st.case}/{st.tag}) has no return line")
        out.append((p["case"], p["tag"], p["fname"], st.ret[0]))
    return out


def compare(dir_a, dir_b, variants):
    """(lines, counts): the printed lines and {'steps', 'equal', 'undefined', 'timing', 'mask', 'other'}."""
    counts = dict(steps=0, equal=0, undefined=0, timing=0, mask=0, other=0)
    lines = []
    for v in variants:
        a, b = returns(Path(dir_a) / f"{v}.log", v), returns(Path(dir_b) / f"{v}.log", v)
        c = dict.fromkeys(counts, 0)
        for (case, tag, fn, ra), (_c, _t, _f, rb) in zip(a, b):
            c["steps"] += 1
            if ra == rb:
                c["equal"] += 1
                continue
            cls = CLASSES.get(fn, "other")
            c[cls] += 1
            lines.append(f"{v} {case}/{tag} {fn}: A {ra:#x} B {rb:#x} [{cls}]")
        lines.append(f"== {v}: " + ", ".join(f"{k} {n}" for k, n in c.items()))
        for k, n in c.items():
            counts[k] += n
    return lines, counts


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir_a")
    ap.add_argument("dir_b")
    ap.add_argument("--variant", action="append", choices=sorted(rl.VARIANT_CASES))
    a = ap.parse_args(argv)
    try:
        lines, c = compare(a.dir_a, a.dir_b, a.variant or list(DEFAULT_VARIANTS))
    except SetupError as e:
        print(f"libcard-compare: setup error: {e}", file=sys.stderr)
        return 2
    print("\n".join(lines))
    print(f"libcard-compare: {c['steps']} steps, {c['equal']} equal, {c['undefined']} undefined, {c['timing']} timing, {c['mask']} mask, "
          f"{c['other']} other")
    return 1 if c["other"] else 0


if __name__ == "__main__":
    sys.exit(main())

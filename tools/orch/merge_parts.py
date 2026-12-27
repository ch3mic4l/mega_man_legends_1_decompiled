"""Whole-file merge shards and their independent collection/result reconciliation."""
from collections import Counter, defaultdict
import json
import hashlib
import fcntl
import math
import os
from pathlib import Path
import re
import sys
import time

import mergetests as mt


def weigh(files, times):
    return {f: (times or {}).get(f, mt.LONG_SECS.get(f, mt.DEFAULT_SECS)) for f in files}


# Measured 2026-12-25 with 8 cores (jobs 261225-104302-88e1ea and 261225-102357-*). A part costs about 9 minutes before its first
# test: queue 75 s, clone and set-up 40-60 s, configure 22, ninja 20, expected 14, disc and gprobe 11, make pc 347.
# (The build job alone also pays make check 54 and make pc-check 123.)
MAX_PARTS = 4
# Up to this expected wall the tests run in the build job. merge 331befa1be: expected 239 s, really 190. The 164 files of merge
# 92fb0a5e2e: expected 504 (88 files had no stored time), really 783 in six jobs, where three parts take as long as no part.
# So the limit lies between the two. Lower, a part costs more than it saves; higher, one job carries what untimed files hide.
INLINE_SECS = 400.0
PART_SECS = 240.0      # expected wall per part: a half of the 9 minutes a further part costs, 504 s make three parts
INLINE_CAP = 2400.0    # a wrong estimate stops here: build 11 min + 40 min stay inside the build job's 90 min
NEEDS_PARTS = 4        # exit status of --inline, no part count


def expected_wall(files, times):
    return sum(weigh(files, times).values()) / mt.speedup(mt.DEFAULT_WORKERS)


def count(files, times):
    """How many part jobs the selection is worth; 0 = none, its tests run in the build job."""
    secs = expected_wall(files, times)
    return 0 if secs <= INLINE_SECS else min(MAX_PARTS, len(files), math.ceil(secs / PART_SECS))


def split(files, times, count=4):
    parts = [[] for _ in range(min(count, len(files)))]
    costs = [0.] * len(parts)
    weights = weigh(files, times)
    for f in sorted(files, key=lambda f: (-weights[f], f)):
        i = min(range(len(parts)), key=lambda i: (costs[i], len(parts[i]), i))
        parts[i].append(f)
        costs[i] += weights[f]
    return parts


def selection(base):
    files = mt.git("ls-files", "-z", "--", "tests/test_*.py").split("\0")
    return mt.select(mt.changed_paths(base), {f: Path(f).read_text() for f in files if mt.TEST.fullmatch(f)})


read_rows = mt.read_rows


def summary(results):
    counts = Counter(row[2] for row in results.values())
    reasons = Counter(row[3] for row in results.values() if row[2] == "skipped")
    times = defaultdict(float)
    for _, node, _, _, seconds in results.values():
        times[node.split("::")[0]] += seconds
    print(f"mergetests: selected={len(results)} passed={counts['passed']} skipped={counts['skipped']} "
          f"failed={counts['failed']} not run=0 reasons={dict(reasons)}")
    print("mergetests: slowest", Counter(times).most_common(10))
    return times


def worker(base, files, prior, journal, extra=()):
    start = time.monotonic()
    if not files or not set(files) <= selection(base).keys():
        raise ValueError("wrong selection")
    old, finished = read_rows(prior, False)
    if any(n.split("::")[0] not in files for n in old):
        raise ValueError("foreign checkpoint")
    journal.write_text("")
    mt.JOURNAL = journal
    mt.PRIOR = finished
    args = ["--base", base, "--base-compare", "--known", "docs/mergetests-known-failures.md", *extra]
    mt.PART = files
    rc = mt.main(args)
    rows = [json.loads(line) for line in journal.read_text().splitlines()]
    expected, done = read_rows(rows, False)
    if old - finished.keys() - expected or expected.intersection(finished):
        raise ValueError("changed collection on retry")
    expected.update(old)
    done.update(finished)
    missing = expected - done.keys()
    absent = set(files) - {n.split("::")[0] for n in expected}
    if missing or absent:
        raise ValueError(f"not run={len(missing)} missing files={sorted(absent)} " + " ".join(sorted(missing)))
    summary(done)
    print(f"mergetests: part seconds={time.monotonic()-start:.2f}")
    if not rc:
        print("mt-complete", len(done))
    return rc


# What mergetests.py writes for a run the cap or a kill stopped with no failed test. Any other line is a red merge.
CUT_OFF = re.compile(r"cut off running .*|pytest exit (?:-9|-15|137|143)(?: without comparable results)?")


def inline(base, files, times, journal, failed):
    """Run a short selection in the build job. NEEDS_PARTS: it is long, or was cut off here, so the host starts parts for all of it."""
    n = count(files, times)
    print(f"mergetests: build job: {len(files)} files, expected wall {expected_wall(files, times):.0f} s, "
          + (f"{n} parts" if n else "run here"), flush=True)
    if n:
        return NEEDS_PARTS
    mt.STREAM = False
    cap = min(INLINE_CAP, float(os.environ.get("MERGETESTS_CAP") or INLINE_CAP))
    try:
        if not worker(base, files, [], journal, ["--cap", str(cap), "--failed", str(failed)]):
            return 0
    except ValueError as error:
        print(f"mergetests: build job: incomplete: {error}")
    # The running test may still finish after the cap: then no result is missing, and only this list tells the cut-off.
    why = failed.read_text().splitlines() if failed.is_file() else []
    if why and all(CUT_OFF.fullmatch(line) for line in why):
        print("mergetests: build job: cut off with no failure; every file runs again in parts")
        return NEEDS_PARTS
    return 1


ROOTS = ("build", "expected", "asm", "assets")
# Build bookkeeping only. Keep real outputs like cpu_time.o and SDL_time.h.
METADATA = {
    "build/pc_check_cache.json",  # incremental syntax-check results
    "CMakeCache.txt", "cmake.check_cache",  # CMake configure state
    ".ninja_deps", ".ninja_log",  # dependency cache and command timings
    "configure.log", "CMakeConfigureLog.yaml", "CMakeOutput.log", "CMakeError.log",  # diagnostics
    ".splat-stamp",  # split freshness marker
    "pytest-times.tsv",  # historical scheduling estimates
}


def required(paths):
    return sorted(p for p in paths if p not in METADATA and Path(p).name not in METADATA)


def products():
    names = []
    def fail(error):
        raise error
    for root in ROOTS:
        try:
            os.stat(root)
        except FileNotFoundError:
            if root == "assets" and not os.path.lexists(root):
                continue
            raise
        for folder, _, files in os.walk(root, onerror=fail):
            for name in files:
                path = Path(folder, name)
                if not path.is_file():
                    raise ValueError(f"missing product {path}")
                names.append(str(path))
    return required(names)


def manifest(names):
    if (not isinstance(names, list) or not names or
            any(not isinstance(p, str) or not p.startswith(tuple(r + "/" for r in ROOTS))
                or ".." in Path(p).parts or str(Path(p)) != p for p in names)
            or names != sorted(set(names))):
        raise ValueError("invalid merge products")
    return names


def verify_products(expected):
    missing = [p for p in manifest(expected) if not Path(p).is_file()]
    if missing:
        raise ValueError(f"missing {len(missing)} merge products: " + ", ".join(missing[:20]))


def checkpoint(path, digest):
    payload = path.read_bytes()
    if hashlib.sha256(payload).hexdigest() != digest:
        raise ValueError("wrong merge checkpoint digest")
    return json.loads(payload)


if __name__ == "__main__":
    folder = Path(os.environ["GAME_WORK"])
    if sys.argv[1:] == ["--products"]:
        payload = json.dumps(manifest(products())).encode()
        (folder / "merge-products.json").write_bytes(payload)
        print(hashlib.sha256(payload).hexdigest())
        sys.exit(0)
    if sys.argv[1] == "--inline":
        base, plan, failed = sys.argv[2:]
        sys.exit(inline(base, json.loads(Path(plan).read_text()), mt.load_times(".team/orch/pytest-times.tsv"),
                        folder / "merge.jsonl", Path(failed)))
    base, files, digest = sys.argv[1:]
    data = checkpoint(folder / f"merge-{digest}.json", digest)
    verify_products(data["products"])
    journal = folder / "merge.jsonl"
    fcntl.fcntl(1, fcntl.F_SETFL, fcntl.fcntl(1, fcntl.F_GETFL) | os.O_APPEND)
    sys.exit(worker(base, json.loads(files), data["prior"], journal))

"""Whole-file merge shards and their independent collection/result reconciliation."""
from collections import Counter, defaultdict
import json
import hashlib
import fcntl
import os
from pathlib import Path
import sys
import time

import mergetests as mt


def split(files, times, count=4):
    parts = [[] for _ in range(min(count, len(files)))]
    costs = [0.] * len(parts)
    weights = {f: (times or {}).get(f, mt.LONG_SECS.get(f, mt.DEFAULT_SECS)) for f in files}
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


def worker(base, files, prior, journal):
    start = time.monotonic()
    if not files or not set(files) <= selection(base).keys():
        raise ValueError("wrong selection")
    old, finished = read_rows(prior, False)
    if any(n.split("::")[0] not in files for n in old):
        raise ValueError("foreign checkpoint")
    journal.write_text("")
    mt.JOURNAL = journal
    mt.PRIOR = finished
    args = ["--base", base, "--base-compare", "--known", "docs/mergetests-known-failures.md"]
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


def products():
    """Fingerprint generated paths before pytest can create or remove any products."""
    names = []
    def fail(error):
        raise error
    for root in ("build", "expected", "asm", "assets"):
        if os.path.lexists(root):
            for folder, _, files in os.walk(root, onerror=fail):
                for name in files:
                    path = Path(folder, name)
                    if not path.is_file():
                        raise ValueError(f"missing product {path}")
                    names.append(str(path))
    return hashlib.sha256(json.dumps(sorted(names)).encode()).hexdigest()


def verify_products(expected):
    actual = products()
    if actual != expected:
        raise ValueError(f"merge build products differ: {actual} expected {expected}")


def checkpoint(path, digest):
    payload = path.read_bytes()
    if hashlib.sha256(payload).hexdigest() != digest:
        raise ValueError("wrong merge checkpoint digest")
    return json.loads(payload)


if __name__ == "__main__":
    if sys.argv[1:] == ["--products"]:
        print(products())
        sys.exit(0)
    base, expected, files, digest = sys.argv[1:]
    verify_products(expected)
    folder = Path(os.environ["GAME_WORK"])
    prior = checkpoint(folder / f"merge-{digest}.json", digest) if digest else []
    journal = folder / "merge.jsonl"
    fcntl.fcntl(1, fcntl.F_SETFL, fcntl.fcntl(1, fcntl.F_GETFL) | os.O_APPEND)
    sys.exit(worker(base, json.loads(files), prior, journal))

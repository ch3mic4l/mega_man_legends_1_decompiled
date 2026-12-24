"""V14 paired replay timings. Each side emits every capture at every scale."""
import os
import re
import resource
import subprocess
import sys
import time
from pathlib import Path
from statistics import median
from tempfile import TemporaryFile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import card_run  # noqa: E402

names = "title stage street talk items parts options map shop".split()
keys = [(name, n) for n in range(1, 9) for name in names]
device = None
supported = None


def read_run(side, stream):
    global device, supported
    rows = {}
    for name, n in keys:
        if name == "title":
            header = stream.readline()
            match = re.fullmatch(fr"V14 time-{side} N={n} device (\S.*)\n", header)
            if not match or device not in (None, match[1]):
                raise ValueError(f"unexpected device record: {header!r}")
            device = match[1]
        line = stream.readline()
        fields = line.split()
        if (not line.endswith("\n") or len(fields) != 18 or
                fields[:4] != ["V14", side, name, str(n)] or
                not all(re.fullmatch("[1-9][0-9]*", x) for x in fields[4:15])):
            raise ValueError(f"expected {side} {name} N={n}, got {line!r}")
        gpu = fields[-1] != "unsupported"
        times = fields[15:18 if gpu else 17]
        if supported not in (None, gpu) or not all(re.fullmatch(r"[0-9]{1,12}\.\d{3}", x) for x in times):
            raise ValueError(f"invalid times: {line!r}")
        supported = gpu
        rows[name, n] = fields[4:15], [int(x.replace(".", "")) for x in times]
    if stream.read(1):
        raise ValueError("extra V14 records")
    return rows


def machine(proc=Path("/proc")):
    # Linux procfs CPU counters are system-wide. Reject a virtualized
    # /proc/stat (e.g. lxcfs) mounted over the kernel file, even if its
    # CPU count happens to match. Also require the online CPU inventory.
    stat = proc / "stat"
    if stat.stat().st_dev != (proc / "self/stat").stat().st_dev:
        raise ValueError("substituted /proc/stat")
    with stat.open("rb") as stream:
        return counters(stream, os.sysconf("SC_NPROCESSORS_ONLN"))


def counters(stream, online):
    cpus = []
    for line in stream:
        fields = line.split()
        label = b"cpu" if not cpus else b"cpu%d" % (len(cpus)-1)
        if not fields or not fields[0].startswith(b"cpu"):
            break
        if (fields[0] != label or len(fields) != 11 or not line.endswith(b"\n")
                or not all(x.isdigit() for x in fields[1:])):
            raise ValueError("invalid CPU record")
        cpus.append(tuple(map(int, fields[1:9])))
    if online < 1 or len(cpus) != online + 1:
        raise ValueError("incomplete CPU inventory")
    return cpus[0], online


def snapshot():
    try:
        ticks, online = machine()
        usage = resource.getrusage(resource.RUSAGE_CHILDREN)
        return ticks, online, time.monotonic(), usage.ru_utime + usage.ru_stime
    except (OSError, ValueError) as error:
        print("V14 CPU accounting:", error, file=sys.stderr)
        return None


def others(before, after):
    if before is None or after is None:
        return None
    ticks, online, start, prior = before
    end, count, stop, current = after
    wall, own = stop-start, current-prior
    delta = [b-a for a, b in zip(ticks, end)]
    hz = os.sysconf("SC_CLK_TCK")
    # First eight fields include idle and iowait. Guest is already in
    # user/nice. Allow tick rounding and scheduling skew across CPUs.
    if (online != count or min(delta) < 0 or wall <= 0 or own <= 0 or hz <= 0
            or abs(sum(delta)/hz - online*wall) > online*(0.05*wall + 2/hz)):
        return None
    busy = (sum(delta)-delta[3]-delta[4])/hz
    if busy + 2*online/hz < own:
        return None
    return max(0, busy-own)/wall


def compare(a, b, shared):
    ma, mb = median(a), median(b)
    sa, sb = max(a)-min(a), max(b)-min(b)
    delta = mb-ma
    result = "no measurable difference" if abs(delta) <= max(sa, sb) else f"{delta/1000:+.3f}"
    if shared:
        result = "SHARED: not a figure"
    return f"{ma/1000:.3f}/{sa/1000:.3f} {mb/1000:.3f}/{sb/1000:.3f} {result}"


def main():
    loads = []
    runs = {"base": [], "tip": []}
    for r in range(6):
        order = ("base", "tip") if r % 2 else ("tip", "base")
        print("V14", f"round {r}" if r else "warm-up discarded", *order, flush=True)
        for side in order:
            with TemporaryFile(mode="w+", dir="build") as output:
                before = snapshot() if r else None
                subprocess.run([f"build/v14-{side}", f"time-{side}"], stdout=output, check=True)
                if r:
                    loads.append(others(before, snapshot()))
                output.seek(0)
                rows = read_run(side, output)
            if r:
                runs[side].append(rows)

    # Every measured process contributes to every row.
    shared = any(x is None or x > 0.5 for x in loads)
    load = ("cannot tell if shared" if None in loads else
            f"others peak {max(loads):.6f} CPUs")
    figures = 0
    print("V14 device", device)
    card_run.check_device(device, "vk_speed")
    print("V14 counts: passes pipelines sets barriers copies pixels blits submits waits reads bytes")
    print("V14 ms/pass: metric base_median/spread tip_median/spread tip-base")
    for key in keys:
        samples = []
        for side in runs:
            counts = runs[side][0][key][0]
            if any(run[key][0] != counts for run in runs[side]):
                raise ValueError(f"inconsistent counts {side} {key}")
            print("V14 counts", *key, side, *counts)
            samples.append([run[key][1] for run in runs[side]])
        for i, metric in enumerate(("cpu", "wall", "gpu")):
            result = "unsupported" if i == 2 and not supported else compare(
                *([row[i] for row in group] for group in samples), shared=shared)
            if result == "unsupported" and shared:
                result += " SHARED: not a figure"
            print("V14 time", *key, metric, load, result)
            if not shared and result != "unsupported":
                figures += 1
    print(f"V14 figures: {figures} of {3*len(keys)} rows")
    return int(figures == 0)


if __name__ == "__main__":
    sys.exit(main())

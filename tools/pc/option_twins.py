"""`optionpairs.py --twins N`: is a difference a rule, or one of several outcomes of the same run? (m7-fin20c1a)

Each row of --only runs N times on each route, in homes of their own. Every pass (all fields but the pictures) and every hashed picture is then compared
over ALL those runs: runs that are the same make a group, `A` the largest. One row in two groups means that its difference from another row may be
no doing of an option. With --watch each picture of the first range is compared by itself, and those of the second pixel by pixel; the pictures
that differ are written as PNG files into --keep (or the run folder). They are pictures of the game: never commit them.

Status 0: every run is without a finding, and all runs of each row are the same. 1: anything else, a run without a record included."""
import re
import struct
import zlib


def groups(values):
    """{value: letter}, the most frequent value first, among equals the first seen."""
    order = sorted(dict.fromkeys(values), key=lambda v: (-values.count(v), values.index(v)))
    return {v: chr(65 + i) if i < 26 else f"Z{i}" for i, v in enumerate(order)}


def state(passes):
    return tuple(tuple(v for k, v in p.items() if k != "pictures") for p in passes)


def first_difference(a, b, only_pictures=False):
    for p, q in zip(a, b):
        off = [k for k in p if p[k] != q[k] and (k == "pictures") == only_pictures]
        if off:
            return f"pass {p['pass']} (vblank {p['vblank']}, cd:{p['cd']}+{p['since']}): " + ", ".join(f"{k} {p[k]} -> {q[k]}" for k in off[:4])
    return "none" if len(a) == len(b) else f"{len(a)} passes and {len(b)}"


def differing(a, b, passes):
    """The passes at which two runs' state differs, as ranges."""
    out = []
    for p, q in zip(a, b):
        if any(p[k] != q[k] for k in p if k != "pictures"):
            n = int(p["pass"])
            if out and out[-1][1] == n - 1:
                out[-1][1] = n
            else:
                out.append([n, n])
    return ", ".join(f"{x}-{y}" for x, y in out[:passes]) + (f" and {len(out) - passes} more" if len(out) > passes else "")


def pixels_off(a, b, w, h):
    """(pixels that differ, the largest difference of a channel, (x0, y0, x1, y1) around them) of two RGBA pictures."""
    count = most = 0
    box = [w, h, -1, -1]
    for y in range(h):
        p, q = a[y * w * 4:(y + 1) * w * 4], b[y * w * 4:(y + 1) * w * 4]
        if p == q:
            continue
        for x in range(w):
            i = x * 4
            if p[i:i + 4] != q[i:i + 4]:
                count += 1
                most = max(most, *(abs(p[i + c] - q[i + c]) for c in range(4)))
                box = [min(box[0], x), min(box[1], y), max(box[2], x), max(box[3], y)]
    return count, most, tuple(box)


def png(path, rgba, w, h):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    rows = b"".join(b"\0" + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


def parse_watch(spec):
    """Parse `--watch FROM-TO:FROM-TO` into `((first, last), (raw_first, raw_last))`; ValueError on bad syntax or reversed range."""
    m = re.fullmatch(r"(\d+)-(\d+):(\d+)-(\d+)", spec or "")
    if not m:
        raise ValueError("--watch: want FROM-TO:FROM-TO")
    f1, t1, f2, t2 = map(int, m.groups())
    if f1 > t1 or f2 > t2:
        raise ValueError(f"--watch: FROM must not exceed TO: {spec}")
    return (f1, t1), (f2, t2)


def watched(record):
    """{number: (w, h, hash)} of a run's OPTIONPAIRS_LOG.watch; ValueError when a line is none, dimensions are zero, or a number comes twice."""
    out = {}
    for line in record.with_name(record.name + ".watch").read_text().splitlines():
        m = re.fullmatch(r"(\d+) \d+ (\d+) (\d+) ([0-9a-f]{16})", line)
        if not m or int(m[1]) in out or int(m[2]) == 0 or int(m[3]) == 0:
            raise ValueError(f"not a line of a watched picture, or one twice: {line[:80]!r}")
        out[int(m[1])] = (int(m[2]), int(m[3]), m[4])
    return out


def watch(name, runs, first, last, out, raw_first=None, raw_last=None):
    """The watched pictures of a route's runs [(label, the record's path)], compared one by one across both ranges
    (and pixel by pixel for raw_first..raw_last); the number of findings."""
    if first > last or (raw_first is not None and (raw_last is None or raw_first > raw_last)):
        print(f"twins: {name}: GAP: invalid watch range {first}-{last}"
              + (f":{raw_first}-{raw_last}" if raw_first is not None else ""))
        return 1
    if len(runs) < 2:
        print(f"twins: {name}: GAP: need at least 2 runs to compare watched pictures, got {len(runs)}")
        return 1
    raw_range = range(raw_first, raw_last + 1) if raw_first is not None and raw_last is not None else range(0)
    wanted = sorted(set(range(first, last + 1)) | set(raw_range))
    scope = f"{first}-{last}" if not raw_range or (raw_first >= first and raw_last <= last) else f"{first}-{last} and {raw_first}-{raw_last}"
    seen, raw_bytes, bad = {}, {}, 0
    for label, record in runs:
        try:
            seen[label] = watched(record)
        except (OSError, ValueError) as e:
            print(f"twins: {name}: GAP: {label}: the watched pictures cannot be read: {e}")
            bad += 1
            continue
        if missing := [n for n in wanted if n not in seen[label]]:
            print(f"twins: {name}: GAP: {label}: {len(missing)} of the pictures {scope} were not seen, first {missing[0]}")
            bad += 1
        for n in raw_range:
            if n not in seen[label]:
                continue
            raw = record.with_name(f"{record.name}.{n}.rgba")
            try:
                data = raw.read_bytes()
            except OSError as e:
                print(f"twins: {name}: GAP: {label}: raw picture {n} cannot be read: {e.strerror or e}")
                bad += 1
                continue
            w, h, _ = seen[label][n]
            if len(data) != w * h * 4:
                print(f"twins: {name}: GAP: {label}: raw picture {n} has {len(data)} bytes, want {w * h * 4}")
                bad += 1
                continue
            raw_bytes[(label, n)] = data
    paths, off = dict(runs), []
    for number in wanted:
        have = {label: pictures[number] for label, pictures in seen.items() if number in pictures}
        if number in raw_range:
            key = {label: (v, raw_bytes.get((label, number))) for label, v in have.items()}
        else:
            key = have
        letters = groups(list(key.values()))
        if len(letters) > 1:
            off.append((number, key, have, letters))
    print(f"twins: {name}: pictures {scope} of {len(seen)} runs: {len(off)} are not the same in all of them"
          + (f": {', '.join(str(n) for n, _, _, _ in off[:60])}{' ...' if len(off) > 60 else ''}" if off else ""))
    for number, key, have, letters in off:
        print(f"twins: {name}: picture {number}: " + " ".join(f"{label}={letters[key[label]]}" for label in have))
        kept = {}
        for label, v in have.items():
            letter = letters[key[label]]
            if letter in kept:
                continue
            if (label, number) in raw_bytes:
                kept[letter] = (raw_bytes[(label, number)], v[0], v[1])
            elif raw_first is None:
                raw = paths[label].with_name(f"{paths[label].name}.{number}.rgba")
                if raw.is_file():
                    kept[letter] = (raw.read_bytes(), v[0], v[1])
        if "A" not in kept:
            continue
        base, w, h = kept["A"]
        for letter, (data, w2, h2) in kept.items():
            png(out / f"{name}-{number}-{letter}.png", data, w2, h2)
            if letter != "A" and (w2, h2) == (w, h):
                count, most, box = pixels_off(base, data, w, h)
                print(f"twins: {name}: picture {number}: {letter} against A: {count} of {w * h} pixels, a channel by {most} at most, in x {box[0]}..{box[2]} y {box[1]}..{box[3]}")
    return bad + bool(off)


def memory(name, runs, letters):
    """The bytes of the game's memory (OPTIONPAIRS_LOG.ram) of a route's runs [(label, the record's path)], each group's first run against A's first;
    the number of findings. `letters`: {label: letter} of the runs' state."""
    first, bad = {}, 0
    for label, record in runs:
        try:
            data = record.with_name(record.name + ".ram").read_bytes()
        except OSError as e:
            print(f"twins: {name}: GAP: {label}: no memory at that moment: {e.strerror}")
            bad += 1
            continue
        first.setdefault(letters[label], (label, data))
    if "A" in first:
        at, base = first["A"]
        for letter, (label, data) in sorted(first.items()):
            if letter == "A":
                continue
            off = [i for i, (x, y) in enumerate(zip(base, data)) if x != y]
            print(f"twins: {name}: memory of {letter} ({label}) against A ({at}): {len(off)} bytes differ: "
                  + ", ".join(f"0x{0x80000000 + i:08X} {base[i]:02x} -> {data[i]:02x}" for i in off[:40]) + (" ..." if len(off) > 40 else ""))
    return bad


def compare(runner, rows, names, count):
    def label(i, k):
        return f"{i + 1}.{k + 1}"
    for i, row in enumerate(rows):
        print(f"twins: row {i + 1}: {' '.join(f'{k}={v}' for k, v in sorted(row.items())) or 'everything off'}")
    for name in names:
        for k in range(count):
            for row in rows:
                runner.start(row, name, again=k + 1 if k else False)
    out = runner.keep or runner.work
    out.mkdir(parents=True, exist_ok=True)
    bad = 0
    for name in names:
        good = {}
        for i, row in enumerate(rows):
            for k in range(count):
                run = runner.get(row, name, again=k + 1 if k else False)
                for f in run["found"] or ([] if run["passes"] else ["GAP: the run has no record"]):
                    bad += 1
                    print(f"twins: {name}: {label(i, k)}: {f}")
                if run["passes"]:
                    good[label(i, k)] = run
        for what, value in (("state", lambda r: state(r["passes"])), ("pictures", lambda r: r["end"]["hash"])):
            values = {at: value(r) for at, r in good.items()}
            letters = groups(list(values.values()))
            print(f"twins: {name}: {what}: {len(letters)} outcomes in {len(values)} runs: " + " ".join(f"{at}={letters[v]}" for at, v in values.items())
                  + (" (" + " ".join(f"{letter}: {v}" for v, letter in letters.items()) + ")" if what == "pictures" else ""))      # the hashes, for runs of another command
            first = {}
            for at, v in values.items():
                first.setdefault(letters[v], at)
            for letter, at in sorted(first.items()):
                if letter != "A":
                    a, b = good[first["A"]]["passes"], good[at]["passes"]
                    print(f"twins: {name}: {what} {letter} ({at}) against A ({first['A']}): first {first_difference(a, b, what == 'pictures')}"
                          + (f"; the state differs at passes {differing(a, b, 8)}" if what == "state" else ""))
            bad += sum(len({letters[v] for at, v in values.items() if at.startswith(f"{i + 1}.")}) > 1 for i in range(len(rows)))
            if what == "state":
                states = {at: letters[v] for at, v in values.items()}
        if runner.bytes and good:
            bad += memory(name, [(at, r["record"]) for at, r in good.items()], states)
        if runner.watch and good:
            try:
                (first, last), (raw_first, raw_last) = parse_watch(runner.watch)
            except ValueError as e:
                print(f"twins: {name}: GAP: {e}")
                bad += 1
            else:
                bad += watch(name, [(at, r["record"]) for at, r in good.items()], first, last, out, raw_first, raw_last)
    runner.pool.shutdown()
    print(f"twins: {'FAIL' if bad else 'PASS'}: {len(rows)} rows, {count} runs of each on {len(names)} routes, {bad} findings")
    return int(bool(bad))

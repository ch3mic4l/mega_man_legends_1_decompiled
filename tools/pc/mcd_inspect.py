#!/usr/bin/env python3
"""Memory-card images of the libcard probe, built from a formula, and their structural read-back (docs/pc-card.md, "Memory card", "Measured
record"; M7 task 19, T1).

    .venv/bin/python tools/pc/mcd_inspect.py build NAME OUT            write the image NAME (below) to OUT (under build/)
    .venv/bin/python tools/pc/mcd_inspect.py inspect FILE              print the structure of an image: facts only
    .venv/bin/python tools/pc/mcd_inspect.py diff A B                  the frames that differ between two images (numbers only)

A raw card is 131,072 bytes: 16 blocks of 8,192 bytes = 1,024 frames of 128 bytes (psx-spx, "Memory Card Data Format"). Block 0 holds
frame 0 (`MC`, zeros, XOR of bytes 0..126 in byte 127), frames 1-15 (the directory, one per data block), frames 16-35 (the broken-sector
list), frames 36-55 (replacement frames), frames 56-62 (unused) and frame 63 (the write test, a copy of frame 0 on a formatted card);
blocks 1-15 hold the files. A directory frame is: state u32 (0x51 first or only block of a file, 0x52 middle, 0x53 last, 0xA0 free,
0xA1..0xA3 free after a delete), size u32 (first block only), next-block u16 (the index of the next directory frame 0..14, 0xFFFF
none), name (20 bytes, first block only), zeros, XOR of bytes 0..126 in byte 127.

The images the probe uses (`IMAGES`) are all synthetic: names of ours, data by `pattern_k` (a formula) or a constant fill. `inspect`
prints structure only: the header and every directory frame decoded (state, size, next, name, whether the XOR is right), the
broken-sector and replacement frames and frames 56-63 as "all <byte>" or the FNV-1a of the frame, per block how much of its start equals
a pattern of ours and what its tail is. It never prints a data byte of a card except the single value of a uniform run.
"""
import argparse
import functools
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import buildpath  # noqa: E402


class SetupError(Exception):
    pass

SIZE = 131072
FRAME = 128
BLOCK = 8192
FRAMES = SIZE // FRAME
DIRTY = 0xC3                  # the constant that fills the data blocks of the `dirty` image

STATE_NAMES = {0x51: "first", 0x52: "middle", 0x53: "last", 0xA0: "free", 0xA1: "deleted-first", 0xA2: "deleted-middle", 0xA3: "deleted-last"}


def xor_sum(b):
    x = 0
    for v in b:
        x ^= v
    return x


@functools.lru_cache(maxsize=256)
def pattern_k(k, n):
    """The data of a file of ours: byte i = (7 i + 13 (i >> 8) + 0x5A + k) mod 256; k = 0 is the probe's own write pattern."""
    return bytes(((7 * i + 13 * (i >> 8) + 0x5A + k) & 0xFF) for i in range(n))


def fnv1a(data):
    h = 0x811C9DC5
    for b in data:
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return h


def set_frame(img, n, content):
    assert len(content) == FRAME
    img[n * FRAME:(n + 1) * FRAME] = content


def header_frame():
    f = bytearray(FRAME)
    f[0:2] = b"MC"
    f[127] = xor_sum(f[:127])
    return bytes(f)


def dir_frame(state, size=0, nxt=0xFFFF, name=""):
    f = bytearray(FRAME)
    f[0:4] = state.to_bytes(4, "little")
    f[4:8] = size.to_bytes(4, "little")
    f[8:10] = nxt.to_bytes(2, "little")
    nb = name.encode("ascii")
    assert len(nb) <= 20
    f[10:10 + len(nb)] = nb
    f[127] = xor_sum(f[:127])
    return bytes(f)


def broken_frame():
    f = bytearray(FRAME)
    f[0:4] = b"\xFF\xFF\xFF\xFF"
    f[8:10] = b"\xFF\xFF"
    f[127] = xor_sum(f[:127])
    return bytes(f)


def build_formatted():
    """A freshly formatted card as psx-spx lays it out: header, 15 free directory frames, 20 empty broken-sector frames, 0xFF in the
    replacement and unused frames, the write-test frame equal to frame 0, zeros in the 15 data blocks."""
    img = bytearray(SIZE)
    set_frame(img, 0, header_frame())
    for k in range(1, 16):
        set_frame(img, k, dir_frame(0xA0))
    for k in range(16, 36):
        set_frame(img, k, broken_frame())
    for k in range(36, 63):
        set_frame(img, k, b"\xFF" * FRAME)
    set_frame(img, 63, header_frame())
    return img


def build_dirty():
    """Formatted, the 15 data blocks full of the constant 0xC3: a create over them shows whether the BIOS clears what it allocates."""
    img = build_formatted()
    img[BLOCK:] = bytes([DIRTY]) * (SIZE - BLOCK)
    return img


def build_unformatted():
    return bytearray(SIZE)


def build_bad_header():
    """The populated image with frame 0's XOR sum wrong ("MC" and the rest intact)."""
    img = build_populated()
    img[127] ^= 0x55
    return img


def build_bad_directory():
    """The populated image with directory frame 1's (DASH00's) XOR sum wrong."""
    img = build_populated()
    img[1 * FRAME + 127] ^= 0x55
    return img


def put_file(img, first, blocks, name, seed, deleted=False):
    """A file of `blocks` blocks starting at data block `first` (1..15, consecutive), data `pattern_k(seed + i)` per block."""
    for i in range(blocks):
        b = first + i
        if blocks == 1:
            state = 0x51
        else:
            state = 0x51 if i == 0 else 0x53 if i == blocks - 1 else 0x52
        if deleted:
            state = {0x51: 0xA1, 0x52: 0xA2, 0x53: 0xA3}[state]
        nxt = (b - 1 + 1) if i < blocks - 1 else 0xFFFF       # the next directory frame's index: block b is entry b - 1
        set_frame(img, b, dir_frame(state, blocks * BLOCK if i == 0 else 0, nxt, name if i == 0 else ""))
        img[b * BLOCK:(b + 1) * BLOCK] = pattern_k(seed + i, BLOCK)


def build_populated():
    """Formatted with: DASH00 (1 block, block 1), a 3-block file of another title (blocks 2-4), DASH02 (block 5), a deleted 1-block file
    (block 6, data still there); blocks 7-15 free and zero."""
    img = build_formatted()
    put_file(img, 1, 1, "BASLUS-00603-DASH00", 1, False)
    put_file(img, 2, 3, "BESLES-00001OTHER", 2, False)
    put_file(img, 5, 1, "BASLUS-00603-DASH02", 5, False)
    put_file(img, 6, 1, "BESLES-00001GONE", 6, True)
    return img


def build_full():
    """Formatted with 15 one-block files: DASH00-DASH04 and ten of another title: no free block."""
    img = build_formatted()
    for k in range(5):
        put_file(img, 1 + k, 1, f"BASLUS-00603-DASH{k:02d}", 1 + k)
    for k in range(10):
        put_file(img, 6 + k, 1, f"BESLES-00001FILL{k:02d}", 6 + k)
    return img


IMAGES = {"formatted": build_formatted, "dirty": build_dirty, "unformatted": build_unformatted, "badhdr": build_bad_header,
          "baddir": build_bad_directory, "populated": build_populated, "full": build_full}


def image(name):
    data = bytes(IMAGES[name]())
    assert len(data) == SIZE
    return data


# --- the read-back ----------------------------------------------------------------------------------------------------------------

def frame(data, n):
    return data[n * FRAME:(n + 1) * FRAME]


def uniform_run(b):
    """(value, count) of the run of equal bytes at the end of `b`."""
    v = b[-1]
    n = 0
    for x in reversed(b):
        if x != v:
            break
        n += 1
    return v, n


def describe_frame(f):
    if len(set(f)) == 1:
        return f"all {f[0]:02x}"
    return f"fnv {fnv1a(f):08x}"


def describe_range(data, lo, hi):
    """Frames lo..hi-1 as groups of equal descriptions."""
    out, start, cur = [], lo, None
    for n in range(lo, hi + 1):
        d = describe_frame(frame(data, n)) if n < hi else None
        if d != cur:
            if cur is not None:
                out.append(f"{start}" + (f"-{n - 1}" if n - 1 > start else "") + f": {cur}")
            start, cur = n, d
    return "; ".join(out)


def pattern_prefix(block):
    """(shift, bytes) of the longest start of `block` equal to a pattern of ours (`pattern_k`, shifts 0..31)."""
    best = (0, 0)
    for s in range(32):
        p = pattern_k(s, len(block))
        n = 0
        while n < len(block) and block[n] == p[n]:
            n += 1
        if n > best[1]:
            best = (s, n)
    return best


def dir_entry(f):
    return dict(state=int.from_bytes(f[0:4], "little"), size=int.from_bytes(f[4:8], "little"), nxt=int.from_bytes(f[8:10], "little"),
                name=f[10:30].split(b"\0")[0].decode("ascii", "replace"), sum_ok=xor_sum(f[:127]) == f[127],
                rest_zero=not any(f[30:127]), high=f[3] | f[2] | f[1])


def describe(data):
    """Structural facts of an image (a list of lines); nothing of a file's content but formulas matched and uniform runs."""
    if len(data) != SIZE:
        return [f"size {len(data)}: not a card image"]
    out = []
    f0 = frame(data, 0)
    out.append(f"header: magic={'MC' if f0[:2] == b'MC' else repr(bytes(f0[:2]).hex())} rest={'zero' if not any(f0[2:127]) else 'nonzero'} "
               f"sum={'ok' if xor_sum(f0[:127]) == f0[127] else 'BAD'}")
    entries = [dir_entry(frame(data, k)) for k in range(1, 16)]
    groups = []
    for k, e in enumerate(entries):
        key = (e["state"], e["size"], e["nxt"], e["name"], e["sum_ok"], e["rest_zero"])
        if groups and groups[-1][1] == key and key[0] in (0xA0,):
            groups[-1][0].append(k + 1)
        else:
            groups.append(([k + 1], key))
    for ks, (state, size, nxt, name, ok, rz) in groups:
        rng = f"{ks[0]}" if len(ks) == 1 else f"{ks[0]}-{ks[-1]}"
        out.append(f"dir {rng}: state={state:#x}({STATE_NAMES.get(state, '?')}) size={size} next={nxt:#x} name={name!r} sum={'ok' if ok else 'BAD'}"
                   f"{'' if rz else ' padding-nonzero'}")
    used = [k + 1 for k, e in enumerate(entries) if e["state"] in (0x51, 0x52, 0x53)]
    free = [k + 1 for k, e in enumerate(entries) if e["state"] in (0xA0, 0xA1, 0xA2, 0xA3)]
    other = [k + 1 for k, e in enumerate(entries) if e["state"] not in (0x51, 0x52, 0x53, 0xA0, 0xA1, 0xA2, 0xA3)]
    out.append(f"blocks: {len(used)} used, {len(free)} free, {len(other)} other")
    chains = []
    for k, e in enumerate(entries):
        if e["state"] == 0x51:
            seq, cur, seen = [k + 1], e["nxt"], {k}
            while cur != 0xFFFF and cur < 15 and cur not in seen:
                seen.add(cur)
                seq.append(cur + 1)
                cur = entries[cur]["nxt"]
            chains.append(f"{e['name']!r}: blocks {'->'.join(map(str, seq))}"
                          f"{'' if cur == 0xFFFF else ' (chain does not end)'} states {'/'.join(f'{entries[b - 1]['state']:#x}' for b in seq)}")
    out += [f"chain {c}" for c in chains]
    out.append("broken frames 16-35: " + describe_range(data, 16, 36))
    out.append("replacement frames 36-55: " + describe_range(data, 36, 56))
    out.append("frames 56-62: " + describe_range(data, 56, 63))
    f63 = frame(data, 63)
    rel = "== frame 0" if f63 == f0 else "all " + f"{f63[0]:02x}" if len(set(f63)) == 1 else f"fnv {fnv1a(f63):08x}"
    out.append(f"frame 63: {rel}")
    descs = []
    for b in range(1, 16):
        blk = data[b * BLOCK:(b + 1) * BLOCK]
        shift, n = pattern_prefix(blk)
        v, run = uniform_run(blk)
        tail = f"tail {v:02x}x{run}" if run >= 128 else "tail mixed"
        descs.append((f"pattern+{shift} x{n}, " if n >= 128 else "no pattern, ") + tail)
    runs = []
    for b, d in enumerate(descs, 1):
        # a pattern run's shift differs per block on purpose (one pattern per file): group by the text without the shift
        key = re.sub(r"pattern\+\d+", "pattern+K", d)
        if runs and runs[-1][2] == key:
            runs[-1][1] = b
            runs[-1][3].append(d)
        else:
            runs.append([b, b, key, [d]])
    out.append("data " + "; ".join((f"{lo}" if lo == hi else f"{lo}-{hi}") + ": " + (ds[0] if lo == hi else (key if "pattern+K" not in key else
               "pattern+" + ",".join(re.search(r"pattern\+(\d+)", x).group(1) for x in ds) + key.split("pattern+K", 1)[1])) for lo, hi, key, ds in runs))
    return out


# --- the description as a structured record ----------------------------------------------------------------------------------------

_RANGE = r"(\d+)(?:-(\d+))?"
_GROUP = re.compile(_RANGE + r": (all [0-9a-f]{2}|fnv [0-9a-f]{8})$")
_DATA_GROUP = re.compile(_RANGE + r": ((?:pattern\+\d+(?:,\d+)* x\d+|no pattern), tail (?:mixed|[0-9a-f]{2}x\d+))$")
_DIR = re.compile(_RANGE + r": state=(0x[0-9a-f]+)\(([^)]*)\) size=(\d+) next=(0x[0-9a-f]+) name=(.*) sum=(ok|BAD)( padding-nonzero)?$")
_CHAIN = re.compile(r"chain (.*): blocks (\d+(?:->\d+)*)( \(chain does not end\))? states (0x[0-9a-f]+(?:/0x[0-9a-f]+)*)$")
_CHANGED = re.compile(r"changed since (.*?): (-|none|\d+ frames: .+)$")
_FRAMES = re.compile(_RANGE + r" \((block|blocks) (\d+)(?:-(\d+))?\)$")


def _span(m, i=1):
    lo = int(m.group(i))
    hi = int(m.group(i + 1)) if m.group(i + 1) else lo
    if hi < lo:
        raise ValueError(f"a range {lo}-{hi} that runs backwards")
    return lo, hi


def _tiles(spans, lo, hi, what):
    """The (lo, hi) spans, in order, cover lo..hi exactly once."""
    at = lo
    for a, b in spans:
        if a != at:
            raise ValueError(f"{what}: expected a group starting at {at}, found {a}-{b}")
        at = b + 1
    if at != hi + 1:
        raise ValueError(f"{what}: the groups end at {at - 1}, not {hi}")


def _groups(line, prefix, lo, hi, pattern=_GROUP):
    if not line.startswith(prefix):
        raise ValueError(f"expected a `{prefix.strip()}` line, found {line[:40]!r}")
    spans, descs = [], []
    for part in line[len(prefix):].split("; "):
        m = pattern.match(part)
        if not m:
            raise ValueError(f"`{prefix.strip()}`: a group that is not `<range>: <description>`: {part[:40]!r}")
        spans.append(_span(m))
        descs.append(m.group(3))
    _tiles(spans, lo, hi, prefix.strip())
    return list(zip(spans, descs))


def dir_chains(dirs):
    """[{name, blocks, ends, states}] from parsed `dir` records (the 15 directory entries, a group expanded to its blocks): for each
    first block (state 0x51) the walk over the next pointers that `describe` makes: stops at 0xFFFF (`ends`), at a pointer beyond block
    15 or at a block already in the chain (`ends` False). `name` is the entry's text as the `dir` line prints it."""
    entries = {}
    for d in dirs:
        for b in range(d["span"][0], d["span"][1] + 1):
            entries[b] = d
    out = []
    for b in range(1, 16):
        e = entries[b]
        if e["state"] != 0x51:
            continue
        seq, cur, seen = [b], e["nxt"], {b - 1}
        while cur != 0xFFFF and cur < 15 and cur not in seen:
            seen.add(cur)
            seq.append(cur + 1)
            cur = entries[cur + 1]["nxt"]
        out.append(dict(name=e["name"], blocks=seq, ends=cur == 0xFFFF, states=[entries[x]["state"] for x in seq]))
    return out


def parse_description(lines):
    """The structured record of `describe`'s lines, or ValueError naming what is missing, malformed or inconsistent. The lines are, in
    order: `header`, the directory groups (`dir`, tiling blocks 1-15), `blocks`, one `chain` per first block, `broken frames 16-35`,
    `replacement frames 36-55`, `frames 56-62`, `frame 63`, `data` (tiling blocks 1-15), `changed since` (the previous copy of the slot
    and which frames differ from it, or `nothing earlier`). Returns a dict of the parsed fields."""
    it = iter(lines)
    cur = next(it, None)
    rec = {}

    def take():
        nonlocal cur
        out, cur = cur, next(it, None)
        return out

    if cur is None:
        raise ValueError("no description lines")
    m = re.match(r"header: magic=(\S+) rest=(zero|nonzero) sum=(ok|BAD)$", cur)
    if not m:
        raise ValueError(f"expected the `header` line, found {cur[:40]!r}")
    rec["header"] = dict(magic=m.group(1), rest=m.group(2), sum=m.group(3))
    take()
    dirs = []
    while cur is not None and cur.startswith("dir "):
        m = _DIR.match(take()[4:])
        if not m:
            raise ValueError("a `dir` line that is not `<range>: state=... size=... next=... name=... sum=...`")
        state = int(m.group(3), 16)
        if m.group(4) != STATE_NAMES.get(state, "?"):
            raise ValueError(f"a `dir` line whose state name {m.group(4)!r} is not the one of {state:#x}")
        dirs.append(dict(span=_span(m), state=state, size=int(m.group(5)), nxt=int(m.group(6), 16), name=m.group(7), sum_ok=m.group(8) == "ok",
                         padding_nonzero=bool(m.group(9))))
    _tiles([d["span"] for d in dirs], 1, 15, "the `dir` lines")
    rec["dirs"] = dirs
    m = re.match(r"blocks: (\d+) used, (\d+) free, (\d+) other$", cur or "")
    if not m:
        raise ValueError(f"expected the `blocks` line, found {(cur or 'the end')[:40]!r}")
    take()
    count = lambda states: sum(d["span"][1] - d["span"][0] + 1 for d in dirs if d["state"] in states)  # noqa: E731
    used, free = count((0x51, 0x52, 0x53)), count((0xA0, 0xA1, 0xA2, 0xA3))
    want = (used, free, 15 - used - free)
    if tuple(int(g) for g in m.groups()) != want:
        raise ValueError(f"the `blocks` line {m.group(0)!r} does not match the `dir` lines ({want[0]} used, {want[1]} free, {want[2]} other)")
    rec["blocks"] = want
    chains = []
    while cur is not None and cur.startswith("chain "):
        m = _CHAIN.match(take())
        if not m:
            raise ValueError("a `chain` line that is not `chain <name>: blocks a->b states ...`")
        seq = [int(x) for x in m.group(2).split("->")]
        states = [int(x, 16) for x in m.group(4).split("/")]
        if len(states) != len(seq) or states[0] != 0x51:
            raise ValueError(f"a `chain` line whose states do not fit its blocks {seq}")
        chains.append(dict(name=m.group(1), blocks=seq, ends=not m.group(3), states=states))
    # each chain is derived from the directory the record itself gives (`dir_chains`: the walk `describe` makes, over the next pointers, for
    # every first block), and the full sequence, the states and the termination must be the retained ones. A malformed card is described
    # as it is: what is checked is that the description matches its own directory, not that the card is healthy.
    want = dir_chains(dirs)
    if [(c["blocks"][0], c["name"]) for c in chains] != [(w["blocks"][0], w["name"]) for w in want]:
        raise ValueError(f"the `chain` lines {[(c['blocks'][0], c['name']) for c in chains]} are not one per first block "
                         f"{[(w['blocks'][0], w['name']) for w in want]}")
    for c, w in zip(chains, want):
        for key in ("blocks", "states", "ends"):
            if c[key] != w[key]:
                raise ValueError(f"the `chain` line of {c['name']} has {key} {c[key]}; the directory's next pointers give {w[key]}")
    rec["chains"] = chains
    for key, prefix, lo, hi in (("broken", "broken frames 16-35: ", 16, 35), ("replacement", "replacement frames 36-55: ", 36, 55),
                                ("unused", "frames 56-62: ", 56, 62)):
        rec[key] = _groups(take() if cur is not None else "", prefix, lo, hi)
    m = re.match(r"frame 63: (== frame 0|all [0-9a-f]{2}|fnv [0-9a-f]{8})$", cur or "")
    if not m:
        raise ValueError(f"expected the `frame 63` line, found {(cur or 'the end')[:40]!r}")
    take()
    rec["frame63"] = m.group(1)
    rec["data"] = _groups(take() if cur is not None else "", "data ", 1, 15, _DATA_GROUP)
    m = _CHANGED.match(cur or "")
    if not m:
        raise ValueError(f"expected the `changed since` line, found {(cur or 'the end')[:40]!r}")
    take()
    prev, what = m.group(1), m.group(2)
    if prev == "nothing earlier":
        if what != "-":
            raise ValueError("`changed since nothing earlier` with a frame list")
        rec["changed"] = (None, [])
    elif what == "-":
        raise ValueError(f"`changed since {prev}` without a frame list")
    elif what == "none":
        rec["changed"] = (prev, [])
    else:
        total, _, rest = what.partition(" frames: ")
        spans = []
        for part in rest.split("; "):
            fm = _FRAMES.match(part)
            if not fm:
                raise ValueError(f"`changed since`: a frame range that is not `<a>-<b> (block n)`: {part[:40]!r}")
            lo, hi = _span(fm)
            b0, b1 = _span(fm, 4)
            if (b0, b1) != (lo // 64, hi // 64) or (fm.group(3) == "block") != (b0 == b1) or hi >= FRAMES:
                raise ValueError(f"`changed since`: the blocks of frames {lo}-{hi} are not what the text says")
            spans.append((lo, hi))
        if sum(b - a + 1 for a, b in spans) != int(total) or any(x[1] >= y[0] for x, y in zip(spans, spans[1:])):
            raise ValueError("`changed since`: the frame total or the order of the ranges is wrong")
        rec["changed"] = (prev, spans)
    if cur is not None:
        raise ValueError(f"a line after the `changed since` line: {cur[:40]!r}")
    return rec


def changed_frames(a, b):
    """The frames that differ between two images, as [(first, last)] ranges."""
    out = []
    for n in range(FRAMES):
        if frame(a, n) != frame(b, n):
            if out and out[-1][1] == n - 1:
                out[-1] = (out[-1][0], n)
            else:
                out.append((n, n))
    return out


def frames_text(ranges):
    """`changed_frames`' ranges as text, with the block of each: `frames 1 (block 0), 8192-8255 ...` is not used: frames and blocks
    separately, `frames 1-2 (block 0); 64-127 (block 1)`."""
    if not ranges:
        return "none"
    parts, total = [], 0
    for lo, hi in ranges:
        total += hi - lo + 1
        b0, b1 = lo // 64, hi // 64
        blk = f"block {b0}" if b0 == b1 else f"blocks {b0}-{b1}"
        parts.append((f"{lo}" if lo == hi else f"{lo}-{hi}") + f" ({blk})")
    return f"{total} frames: " + "; ".join(parts)


def build_image_file(name, out, build=None):
    """Writes the image `name` to `out` under `build` (default the repository's build/): the path judged by `buildpath.under_build`, an
    existing file must be a plain file with one hard link (preflight, before any directory is created), the directories are created, the
    rule is judged again and the bytes are published through a temporary file and a rename by `buildpath.publish_confined` (a file
    hard-linked or linked after the preflight is refused there, never truncated). Raises SetupError."""
    build = ROOT / "build" if build is None else Path(build)
    out = buildpath.under_build(out, "OUT", build=build, error=SetupError)
    buildpath.check_output_file(out, "OUT", SetupError)
    try:
        out.parent.mkdir(parents=True, exist_ok=True)
    except OSError as e:
        raise SetupError(f"OUT {out}: {e.strerror or e}") from e
    buildpath.publish_confined(out, image(name), "OUT", build=build, error=SetupError)
    return out


def cli(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build")
    b.add_argument("name", choices=sorted(IMAGES))
    b.add_argument("out")
    i = sub.add_parser("inspect")
    i.add_argument("file")
    d = sub.add_parser("diff")
    d.add_argument("file_a")
    d.add_argument("file_b")
    a = ap.parse_args(argv)
    if a.cmd == "build":
        try:
            out = build_image_file(a.name, a.out)
        except SetupError as e:
            print(f"mcd_inspect: setup error: {e}", file=sys.stderr)
            return 2
        return 0
    if a.cmd == "diff":
        print(frames_text(changed_frames(Path(a.file_a).read_bytes(), Path(a.file_b).read_bytes())))
        return 0
    data = Path(a.file).read_bytes()
    print("\n".join(describe(data)))
    return 0


if __name__ == "__main__":
    sys.exit(cli())

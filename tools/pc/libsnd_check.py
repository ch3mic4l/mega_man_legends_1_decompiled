#!/usr/bin/env python3
"""The contract check of the libsnd/libspu stubs against the original library (docs/pc-port.md, "libsnd/libspu stubs"; `make pc-libsnd`;
needs `make pc` and the probe's file `build/pc/libsnd/libsnd.json`, which `tools/pc/redux_libsnd.py` writes: needs `make redux`).

    .venv/bin/python tools/pc/libsnd_check.py [--json build/pc/libsnd/libsnd.json --json build/pc/libsnd/libsnd-sep.json]
                                              [--program build/pc/pc_sndtest] [--out build/pc/libsnd] [--acknowledged FILE] [--no-build]

The probe's recorded sequence of calls made by the game's own code (the library's internal calls are left out) is written as
`build/pc/libsnd/replay.in`; there are two recordings, each replayed on a fresh program (the stubs start from reset): `libsnd.json`, the
plain boot smoke (title, menu, first stage), and `libsnd-sep.json`, the scripted run that reaches the sound command of the first stage
(`redux_libsnd.py --press ... --until-pass`; the sequence player's calls), whose files are `replay-libsnd-sep.in/.out`; for each SsVabOpenHeadSticky call the line before it describes the head the original saw as numbers only
(address, programs, VAGs, the VAG table's sum in bytes, the file size: the probe's `vab` lines). `build/pc/pc_sndtest --replay IN OUT`
feeds the sequence to the C stubs and writes what each returned. Every return is compared with Redux's, in the width of the stub's C
return type; a stub whose C declaration has no result (the game ignores it) is listed as "return ignored". Differences are
`call #N name: ours X Redux Y`; the listed ones (`config/pc_libsnd_acknowledged.yaml`: per function a count, the one value the stub
may return and the reference values it may differ from) are `ACK`; any other difference, or a changed count, is a failure. Nothing of the game is stored: sizes, counts and return values only.

Last line `pc-libsnd: PASS (...)` / `pc-libsnd: FAIL (...)`; exit 0 / 1 a difference / 2 setup error (a missing input, an unusable output
path, a program that exits 2). The same output-path safety rules as `pc-cd` (tools/pc/cd_check.py).
"""
import argparse
import collections
import json
from functools import lru_cache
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
from cd_check import SetupError  # noqa: E402

ACK_FILE = ROOT / "config" / "pc_libsnd_acknowledged.yaml"
SCHEMA = 2
SCHEMAS = (1, 2)            # redux_libsnd.py's format 1 and 2 (2 adds frames, keys, voices, eos; the calls are the same)
# the width in bits of each stub's C return value (src/pc/psyq/libsnd.c, libspu.c); None = the declaration is void
RETURN_BITS = {
    "SsSetReservedVoice": 8, "SsUtSetReverbType": 16, "SsUtKeyOffV": 16, "SsVabOpenHeadSticky": 16, "SsVabTransBodyPartly": 16,
    "SsVabTransCompleted": 16, "SpuGetKeyStatus": 32, "SsUtGetVagAddr": 32, "SsSepOpen": 16, "SsIsEos": 16,
    "SsSeqOpen": 16,
}
VOID = ("SsInit", "SsSetTableSize", "SsSetTickMode", "SsSetSerialAttr", "SsSetSerialVol", "SpuSetEnv", "SsStart", "SsSetMVol",
        "SsSetStereo", "SsUtReverbOn", "SpuSetKey", "func_80070974", "SpuSetKeyOnWithAttr", "SsVabClose", "SsSetRVol",
        "SsUtSetReverbDepth", "SsSepPlay", "SsSepClose", "SsSeqClose", "func_80070114", "_SsSndPlay_8007013c", "SsSetMono",
        "func_80070634", "func_80070694", "SsSeqPlay")
DEFAULT_JSON = ("build/pc/libsnd/libsnd.json", "build/pc/libsnd/libsnd-sep.json")
TIMEOUT = 120


def signed(v, bits):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v >> (bits - 1) else v


def load_json(path):
    try:
        doc = json.loads(Path(path).read_text())
    except (OSError, ValueError) as e:
        raise SetupError(f"{path}: {e}") from e
    if not isinstance(doc, dict) or doc.get("schema") not in SCHEMAS or not isinstance(doc.get("calls"), list) \
            or not isinstance(doc.get("vabs"), list):
        raise SetupError(f"{path}: not a libsnd.json of schema " + " or ".join(map(str, SCHEMAS)))
    return doc


def recorded_bios(doc):
    """The BIOS the recording ran on, as redux_libsnd.py wrote it into the JSON (`bios`); a file from before the field existed says so."""
    b = doc.get("bios")
    if b is None:
        return "BIOS unknown (not recorded in the JSON)"
    return f"BIOS {b}" if isinstance(b, str) and b != "?" else "BIOS unknown (Redux printed no start-up line)"


def game_calls(doc):
    """The calls the game's own code made, in order (the probe's `from` is `game` or `lib`)."""
    out = [c for c in doc["calls"] if c["from"] == "game"]
    for c in out:
        if c["fn"] not in RETURN_BITS and c["fn"] not in VOID:
            raise SetupError(f"call #{c['seq']}: {c['fn']} is not one of the stubs")
    return out


@lru_cache(maxsize=1)
def local_vag_tables():
    """Numbers only from local extracted VH: old probe JSON kept the sum, not each sample length.

    Replaying real sample addresses needs the independent size table, never inferred from recorded returns.
    No payload bytes are written. Ambiguous or absent metadata fails rather than inventing addresses.
    """
    from mmlarc import walk_archive

    tables = collections.defaultdict(set)
    for archive in sorted((ROOT / "extract/us/disc/CDDATA/DAT").glob("*.BIN")):
        for chunk in walk_archive(archive.read_bytes()):
            if chunk.header.type != 5:
                continue
            h = chunk.payload
            ps = int.from_bytes(h[18:20], "little")
            vs = int.from_bytes(h[22:24], "little")
            end = 0xA20 + 512 * ps
            if not 1 <= ps <= 128 or len(h) < end or vs > 255:
                continue
            sizes = tuple(int.from_bytes(h[end - 512 + 2*i:end - 510 + 2*i], "little") for i in range(256))
            key = (ps, vs, int.from_bytes(h[12:16], "little"), sum(sizes) * 8)
            tables[key].add(sizes)
    return tables


def sample_sizes(v):
    key = (v["ps"], v["vs"], v["fsize"], v["vagsum8"])
    tables = local_vag_tables()
    if not tables:
        raise SetupError("no extracted DAT archives under extract/us/disc/CDDATA/DAT (run make extract)")
    choices = tables.get(key, set())
    if len(choices) != 1:
        raise SetupError("sample-address replay needs one unambiguous local extracted VH size table; "
                         f"metadata {key} matched {len(choices)} tables")
    return next(iter(choices))


def replay_text(doc, calls):
    """The program's input: `head` lines (numbers only) before each SsVabOpenHeadSticky call, then `call` lines."""
    by_seq = {v["seq"]: v for v in doc["vabs"]}
    lines = []
    need_samples = any(c["fn"] == "SsUtGetVagAddr" for c in calls)
    for c in calls:
        if c["fn"] == "SsVabOpenHeadSticky":
            v = by_seq.get(c["seq"])
            if v is None:
                raise SetupError(f"call #{c['seq']}: SsVabOpenHeadSticky has no header measurement in the probe's file")
            if not v["form_ok"]:
                raise SetupError(f"call #{c['seq']}: the probe saw a head without the VAB form; the check cannot rebuild it")
            lines.append(f"head {v['head']:x} {v['ps']} {v['vs']} {v['vagn']} {v['vagsum8']} {v['fsize']}")
            if need_samples:
                lines.extend(f"vag {i} {size}" for i, size in enumerate(sample_sizes(v)))
        a = [x & 0xFFFFFFFF for x in (c["args"] + [0, 0, 0, 0])[:4]]
        lines.append(f"call {c['seq']} {c['fn']} " + " ".join(f"{x:x}" for x in a))
    return "\n".join(lines) + "\n"


def parse_results(text):
    """{seq: int or None (void)} from the program's `ret` lines."""
    out = {}
    for ln in text.splitlines():
        parts = ln.split()
        if len(parts) != 3 or parts[0] != "ret":
            raise ValueError(f"bad result line: {ln!r}")
        out[int(parts[1])] = None if parts[2] == "void" else int(parts[2])
    return out


def compare(calls, results):
    """(differences [(call, ours, redux)], compared per function, ignored per function, a missing-result list)."""
    diffs, compared, ignored, missing = [], collections.Counter(), collections.Counter(), []
    for c in calls:
        if c["seq"] not in results:
            missing.append(c["seq"])
            continue
        ours = results[c["seq"]]
        bits = RETURN_BITS.get(c["fn"])
        if bits is None:
            if ours is not None:
                missing.append(c["seq"])           # a void stub that returned a value: the table here is stale
            ignored[c["fn"]] += 1
            continue
        if ours is None or c["v0"] is None:
            missing.append(c["seq"])
            continue
        compared[c["fn"]] += 1
        want = signed(c["v0"], bits)
        if signed(ours, bits) != want:
            diffs.append((c, signed(ours, bits), want))
    return diffs, compared, ignored, missing


def load_acknowledged(path):
    try:
        doc = yaml.safe_load(Path(path).read_text())
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"acknowledged list {path}: {e}") from e
    if not isinstance(doc, dict) or set(doc) != {"functions"} or not isinstance(doc["functions"], dict):
        raise SetupError(f"acknowledged list {path}: expected a mapping with the single key `functions`")
    for name, e in doc["functions"].items():
        if name not in RETURN_BITS:
            raise SetupError(f"acknowledged list {path}: {name!r} is not a stub with a return value")
        if not isinstance(e, dict) or set(e) != {"reason", "count", "ours", "redux"} or not isinstance(e["reason"], str) \
                or not e["reason"] or not isinstance(e["count"], int) or isinstance(e["count"], bool) or e["count"] < 1:
            raise SetupError(f"acknowledged list {path}: {name!r} needs `reason` (text), `count` (a positive integer), `ours` "
                             f"(the stub's permitted return) and `redux` (the permitted reference values)")
        bits = RETURN_BITS[name]
        if not isinstance(e["ours"], int) or isinstance(e["ours"], bool) or not -(1 << (bits - 1)) <= e["ours"] < (1 << (bits - 1)):
            raise SetupError(f"acknowledged list {path}: {name!r}: `ours` must be an integer of {bits} bits, signed")
        r = e["redux"]
        if r != "nonzero" and not (isinstance(r, list) and r and all(isinstance(v, int) and not isinstance(v, bool) for v in r)):
            raise SetupError(f"acknowledged list {path}: {name!r}: `redux` must be a list of integers or the word `nonzero`")
        if (r == "nonzero" and e["ours"] != 0) or (isinstance(r, list) and e["ours"] in r):
            raise SetupError(f"acknowledged list {path}: {name!r}: `ours` is also a permitted reference value (not a difference)")
    return doc["functions"]


def permitted(ack, ours, redux):
    """True when a difference is one the entry justifies: the stub returned exactly `ours` and Redux one of `redux` (signed values
    in the stub's width)."""
    if ours != ack["ours"]:
        return False
    return redux != 0 if ack["redux"] == "nonzero" else redux in ack["redux"]


def judge(diffs, acks):
    """(lines, acknowledged count, unexpected count) for the differences against the list. A difference is acknowledged only when it
    is a permitted one (the stub's value and the reference value the entry names) and the permitted ones are as many as the entry's
    count; anything else is a DIFF."""
    by_fn = collections.defaultdict(list)
    for d in diffs:
        by_fn[d[0]["fn"]].append(d)
    lines, n_ack, n_bad = [], 0, 0
    for fn in sorted(by_fn):
        ds = by_fn[fn]
        ack = acks.get(fn)
        ok = [d for d in ds if ack is not None and permitted(ack, d[1], d[2])]
        if ack is not None and ok and ack["count"] == len(ok):
            n_ack += len(ok)
            lines.append(f"ACK    {fn}: {len(ok)} call(s) [{ack['reason'].split(';')[0]}]")
            ds = [d for d in ds if d not in ok]
            why = f" (the entry permits ours {ack['ours']}, Redux {ack['redux']})"
        elif ack is not None:
            why = (f" (listed as {ack['count']} with ours {ack['ours']}, Redux {ack['redux']}; found {len(ok)} such of {len(ds)})")
        else:
            why = ""
        n_bad += len(ds)
        for c, ours, want in ds:
            lines.append(f"DIFF   call #{c['seq']}{c.get('src', '')} {fn}: ours {ours} Redux {want}{why}")
    for fn in sorted(set(acks) - set(by_fn)):
        lines.append(f"note:  {fn} is in the acknowledged list but no longer differs: remove the entry")
    return lines, n_ack, n_bad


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


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--json", action="append", help="a recording of redux_libsnd.py, repeatable (default: " + ", ".join(DEFAULT_JSON) + ")")
    ap.add_argument("--program", default="build/pc/pc_sndtest")
    ap.add_argument("--out", default="build/pc/libsnd")
    ap.add_argument("--acknowledged", default=str(ACK_FILE), metavar="FILE")
    ap.add_argument("--no-build", action="store_true", help="do not run ninja for the program first")
    args = ap.parse_args(argv)
    args.json = args.json or list(DEFAULT_JSON)
    try:
        return check(args)
    except (SetupError, OSError, ValueError, KeyError, yaml.YAMLError) as e:
        print(f"pc-libsnd: setup error: {e}")
        return 2


def stem_of(path):
    return Path(path).stem


def check(args):
    out = cd_check.under_build(args.out)
    program = cd_check.under_build(args.program)
    json_paths = [cd_check.under_build(j) for j in args.json]
    if len({stem_of(j) for j in json_paths}) != len(json_paths):
        raise SetupError("two recordings with the same file name")
    names = {j: ("replay.in", "replay.out") if i == 0 else (f"replay-{stem_of(j)}.in", f"replay-{stem_of(j)}.out")
             for i, j in enumerate(json_paths)}
    cd_check.preflight(out, ["libsnd_check.log"] + [n for pair in names.values() for n in pair])     # before the first mkdir or subprocess
    for j in json_paths:
        if not j.is_file():
            raise SetupError(f"{cd_check.label_of(j)} is missing (run tools/pc/redux_libsnd.py: needs make redux)")
    acks = load_acknowledged(args.acknowledged)
    docs = []
    for j in json_paths:
        doc = load_json(j)
        calls = game_calls(doc)
        if not calls:
            raise SetupError(f"{cd_check.label_of(j)} holds no call made by the game")
        tag = "" if len(json_paths) == 1 or j == json_paths[0] else f" [{stem_of(j)}]"
        for c in calls:
            c["src"] = tag
        docs.append((j, doc, calls))
    out.mkdir(parents=True, exist_ok=True)
    if not args.no_build:
        r = subprocess.run(["nice", "-n", "19", "ninja", "-f", str((program.parent / "build.ninja").relative_to(ROOT)), "-j", str(jobs.PC_JOBS),
                            str(program.relative_to(ROOT))], cwd=ROOT)
        if r.returncode != 0:
            raise SetupError("building the program failed")
    if not program.is_file():
        raise SetupError(f"{cd_check.label_of(program)}: not built")
    all_diffs, compared, ignored, n_calls = [], collections.Counter(), collections.Counter(), 0
    with cd_check.open_log(out / "libsnd_check.log") as log:
        for j, doc, calls in docs:
            replay_in, replay_out = (out / n for n in names[j])
            write_new(replay_in, replay_text(doc, calls))
            prepare_output(replay_out)
            try:
                r = subprocess.run(["nice", "-n", "10", str(program), "--replay", str(replay_in), str(replay_out)],
                                   capture_output=True, text=True, timeout=TIMEOUT)
            except subprocess.TimeoutExpired:
                log.write(f"== replay {stem_of(j)}: timed out after {TIMEOUT} s\n")
                print(f"pc-libsnd: FAIL (the program timed out; log {cd_check.label_of(out / 'libsnd_check.log')})")
                return 1
            log.write(f"== replay {stem_of(j)}: exit {r.returncode}\n{r.stdout}{r.stderr}")
            last = cd_check.last_line(r.stdout)
            if r.returncode == 2:
                raise SetupError(f"the program reports a setup error: {last or cd_check.last_line(r.stderr)}")
            if r.returncode != 0:
                print(f"pc-libsnd: FAIL (the program exit {r.returncode}: {last}; log {cd_check.label_of(out / 'libsnd_check.log')})")
                return 1
            results = parse_results(replay_out.read_text())
            diffs, cmp_, ign, missing = compare(calls, results)
            if missing:
                print(f"pc-libsnd: FAIL (no usable result for {len(missing)} call(s) of {stem_of(j)}, first #{missing[0]}; log "
                      f"{cd_check.label_of(out / 'libsnd_check.log')})")
                return 1
            all_diffs += diffs
            compared.update(cmp_)
            ignored.update(ign)
            n_calls += len(calls)
        lines, n_ack, n_bad = judge(all_diffs, acks)
        for fn in sorted(compared):
            print(f"{fn}: {compared[fn]} call(s) compared")
        if ignored:
            print("return ignored (void in the game's declaration): " + ", ".join(f"{k} x{v}" for k, v in sorted(ignored.items())))
        for ln in lines:
            print(ln)
            log.write(ln + "\n")
    n_cmp = sum(compared.values())
    if n_bad or any(ln.startswith("DIFF") for ln in lines):
        print(f"pc-libsnd: FAIL ({n_bad} of {n_cmp} compared returns differ, {n_ack} acknowledged; log "
              f"{cd_check.label_of(out / 'libsnd_check.log')})")
        return 1
    bios = "; ".join(recorded_bios(d) for _, d, _ in docs)
    print(f"pc-libsnd: PASS ({len(docs)} recording(s), {n_calls} game calls replayed, {n_cmp} returns compared, {sum(ignored.values())} "
          f"ignored, {n_cmp - n_ack} equal, {n_ack} acknowledged; Redux's recording: {bios})")
    return 0


if __name__ == "__main__":
    sys.exit(main())

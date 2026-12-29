#!/usr/bin/env python3
"""Compare the PC GTE with PCSX-Redux's, vector by vector (docs/pc-port/gte.md, "GTE", "Measured against PCSX-Redux"; M6 exit test 2).

    .venv/bin/python tools/pc/redux_gte.py [--out build/pc/gte] [--seed 1] [--count 60000] [--only SUBSTR ...] [--timeout 900]
                                           [--replay build/pc/pc_gtetest] [--redux PATH] [--reuse-redux] [--explain SUBSTR [-n 3]]

  1. tools/pc/gte_vectors.py makes the vectors from the seed (nothing is stored in the repo): a stream of operations, each one
     MIPS instruction word (MTC2 / CTC2 / MFC2 / CFC2 / LWC2 / SWC2 / a COP2 command) and a value, written to OUT/vectors.bin;
  2. `pc_gtetest --replay OUT/vectors.bin OUT/ours.out` runs the stream through the PC GTE's own register-access path (pc_gte_*);
  3. the guest tools/pc/redux/gte_player.S (our own MIPS code, assembled and linked under build/, wrapped in a PS-X EXE) runs the
     same stream on PCSX-Redux's GTE, headless (`-no-ui -interpreter`, a process group of its own, `nice -n 10`, the wall-clock
     timeout, as redux_vram.py), in batches that redux/gte_vectors.lua feeds it; one result word per operation comes back;
  4. every vector's results are compared word for word. A difference is classed by (vector family, where, register, signature):
         <family> <pre|op|post>:<register> <off-by-1|high16|low16|differs>      (FLAG: one class per differing bit, `bit N`)
     `pre` is the read-back of the load (a mismatch of the access path), `op` a read of the vector's own script, `post` the read-back
     of all 64 registers after it. Per family a line `MATCH  <family> (N vectors)`; per class
         ACK    <class>: N vectors [...]      (listed in config/pc_gte_acknowledged.yaml, count as listed)
         DIFF   <class>: N vectors, e.g. vector #V (<what>): <register> ours 0x.. Redux 0x..   (unlisted, or the count changed)
     plus `note:` for a listed class that no longer occurs. The acknowledged list (`--acknowledged FILE`) names a class, the psx-spx
     statement Redux departs from, the reason, and the vector count of the default run (counts are only checked for the default
     seed and count without --only). A malformed or unknown entry is a setup error before anything runs.
Everything the tool writes (OUT and every file in it, the scratch directory, --log) is under this repository's build/ and none of
those paths is a symbolic link (checked for each one before the first write or subprocess; an outside or symlinked path is a setup
error, as is any OSError of the setup or of the I/O: one `pc-gte: setup error:` line, exit 2, the scratch directory and the Redux
process group cleaned up). The replay program is rebuilt first (`nice -n 19 ninja -j16 build/pc/pc_gtetest` through
build/pc/build.ninja; a `--replay FILE` of your own is used as it is).
`--reuse-redux` skips the Redux run when OUT holds its results (`redux.out` + `redux.meta.json`) and the recorded identity of the
reference equals the current one in everything: the Redux binary (path, SHA-256, commit), the guest (the SHA-256 of the built
EXE, its symbols), the Lua driver, the execution flags, the batch size and the stream (SHA-1, seed, count, families, the
generator's SHA-256). Any difference is a fresh Redux run (the `info:` line says what differed); the summary names the commit
recorded with the results. So a change to src/pc/gte/ is re-judged without the 24 s Redux run. `--explain SUBSTR` prints the loaded state, the
script and the differing words of the first `-n` vectors of every class whose line contains SUBSTR (register values only).
The last line is `pc-gte: N vectors, M match, K acknowledged, U unexpected (Redux <commit> -interpreter)`; exit 0 every difference
acknowledged / 1 an unacknowledged one or a Redux failure / 2 setup error / 128+n a terminating signal.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
from datetime import datetime, timezone
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import buildpath  # noqa: E402
import gte_vectors as gv  # noqa: E402
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)
import redux_vram as rv  # noqa: E402
import smoke  # noqa: E402

SetupError = rv.SetupError

REDUX = rv.REDUX
REPLAY = ROOT / "build" / "pc" / "pc_gtetest"
PLAYER_S = ROOT / "tools" / "pc" / "redux" / "gte_player.S"
PLAYER_LD = ROOT / "tools" / "pc" / "redux" / "gte_player.ld"
LUA = ROOT / "redux" / "gte_vectors.lua"
ACK_FILE = ROOT / "config" / "pc_gte_acknowledged.yaml"
BUILD = rv.BUILD
DEFAULT_OUT = BUILD / "pc" / "gte"
SCRATCH_PARENT = BUILD / "pc" / "gte-work"
BUILD_NINJA = ROOT / "build" / "pc" / "build.ninja"
PC_JOBS = jobs.PC_JOBS          # the PC build's cap, shared (tools/pc/jobs.py)
CACHE_FORMAT = 1

# the guest's memory map (gte_player.S)
IN_BUF = 0x80020000
OUT_BUF = 0x80120000
MAX_BATCH_OPS = 100000          # IN_BUF holds 131072 operations; vectors are never split
PLAYER_SYMBOLS = ("mailbox", "sync_point", "finished_spin")
# what Redux prints for a command number it does not implement (the guest handles the exception itself)
EXPECTED_EXCEPTION_RE = re.compile(r"Encountered reserved opcode|ReservedInstruction")


# --- the stream ----------------------------------------------------------------------------------------------------------------

class Pack:
    """The vectors of a run laid end to end: `data` (the 8-byte operations), per vector its first operation `starts[i]` and the
    vector itself (`vecs[i]`, without its operations: they are in `data`)."""

    def __init__(self, vecs):
        """`vecs`: an iterable of gte_vectors.Vector, consumed once (a vector's operations are packed and dropped at once: a
        default run is 11 million of them)."""
        self.vecs = []
        self.starts, self.counts = [], []
        parts, n = [], 0
        for v in vecs:
            self.vecs.append(gv.Vector(v.family, v.desc, None, v.segs))
            self.starts.append(n)
            self.counts.append(len(v.ops))
            parts.append(gv.pack_ops(v.ops))
            n += len(v.ops)
        self.data = b"".join(parts)
        self.total = n
        self.sha1 = hashlib.sha1(self.data).hexdigest()

    def ops(self, i):
        return gv.unpack_ops(self.data[8 * self.starts[i]:8 * (self.starts[i] + self.counts[i])])


def make_batches(pack, limit=MAX_BATCH_OPS):
    """[(first op, op count)]: consecutive vectors, whole, up to `limit` operations a batch (a vector longer than the limit is a
    ValueError: it would not fit the guest's buffer)."""
    batches, cur_start, cur = [], 0, 0
    for s, c in zip(pack.starts, pack.counts):
        if c > limit:
            raise ValueError(f"a vector of {c} operations does not fit a batch of {limit}")
        if cur and cur + c > limit:
            batches.append((cur_start, cur))
            cur_start, cur = s, 0
        cur += c
    if cur:
        batches.append((cur_start, cur))
    return batches


def plan_lua(pack_path, out_dir, batches):
    body = ", ".join(f"{{off={8 * first}, ops={n}}}" for first, n in batches)
    return f'return {{ pack="{pack_path}", out="{out_dir}", batches={{{body}}} }}\n'


def syms_lua(syms):
    body = ", ".join(f"{k}=0x{v:08X}" for k, v in sorted(syms.items()))
    return f"-- generated by tools/pc/redux_gte.py\nreturn {{ {body} }}\n"


# --- the guest and Redux -------------------------------------------------------------------------------------------------------

def build_player(workdir):
    exe, syms = rv.build_guest(workdir, PLAYER_S, PLAYER_LD, "gte_player", PLAYER_SYMBOLS)
    syms.update(in_buf=IN_BUF, out_buf=OUT_BUF)
    return exe, syms


def run_redux(redux, pack, work, timeout, log=None, grace=5.0, player=None):
    """Run the stream in Redux; returns (ok, message, results bytes (one u32 per operation, possibly partial), seconds, the BIOS Redux
    says it loaded). `player`:
    the (exe, symbols) of build_player(), when the caller built it already (to identify the reference)."""
    exe, syms = player or build_player(work)
    batches = make_batches(pack)
    out = work / "redux"
    out.mkdir()
    (work / "pack.bin").write_bytes(pack.data)
    (work / "plan.lua").write_text(plan_lua(work / "pack.bin", out, batches))
    (work / "syms.lua").write_text(syms_lua(syms))
    result = work / "result.txt"
    env = dict(os.environ, MML_GTE_SYMS=str(work / "syms.lua"), MML_GTE_PLAN=str(work / "plan.lua"), MML_GTE_RESULT=str(result))
    cmd = rv.redux_command(redux, exe, LUA, (work / "mc1.mcd", work / "mc2.mcd"))
    run = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, grace=grace, log=log, ignore_re=EXPECTED_EXCEPTION_RE)
    text = result.read_text().strip() if result.is_file() else ""
    got = bytearray()
    done = 0
    for i, (_, n) in enumerate(batches):
        f = out / f"{i:04d}.out"
        if not f.is_file() or f.stat().st_size != 4 * n:
            break
        got += f.read_bytes()
        done += 1
    if run.exception:
        return False, f"Redux reported a CPU exception: {run.exception.strip()}", bytes(got), run.seconds, run.bios
    if text.startswith("PASS") and run.returncode == 0 and done == len(batches):
        return True, text, bytes(got), run.seconds, run.bios
    if run.timed_out:
        return False, f"wall-clock timeout of {timeout:g} s after {done} of {len(batches)} batches ({text or 'no result'})", bytes(got), run.seconds, run.bios
    tail = " | ".join(list(run.tail)[-3:])
    return False, f"Redux stopped after {done} of {len(batches)} batches (status {run.returncode}): {text or 'no result'}" \
        f"{' | ' + tail if tail else ''}", bytes(got), run.seconds, run.bios


def build_replay(ninja_file=None, root=ROOT):
    """Bring the replay program up to date: `nice -n 19 ninja -j16` on build/pc/build.ninja (written by tools/pc/configure_pc.py), so
    a change of src/pc/gte/ is always judged, never the previous binary. SetupError when ninja or the ninja file is missing or the
    build fails."""
    ninja_file = Path(ninja_file or BUILD_NINJA)
    ninja = shutil.which("ninja")
    if ninja is None:
        raise SetupError("ninja not found")
    if not ninja_file.is_file():
        raise SetupError(f"no {ninja_file}: run tools/pc/configure_pc.py (`make pc-gte` does)")
    cmd = ["nice", "-n", "19", ninja, "-f", str(ninja_file), "-j", str(PC_JOBS), str(REPLAY.relative_to(ROOT))]
    r = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    if r.returncode != 0:
        raise SetupError(f"building the replay program failed ({r.returncode}): {(r.stdout + r.stderr).strip()[-600:]}")


def run_replay(binary, pack_path, out_path):
    binary = Path(binary)
    if not binary.is_file():
        raise SetupError(f"no replay program {binary}: build it with `make pc-gte` (ninja -f build/pc/build.ninja build/pc/pc_gtetest)")
    t0 = time.monotonic()
    try:
        r = subprocess.run(["nice", "-n", "10", str(binary), "--replay", str(pack_path), str(out_path)], capture_output=True, text=True)
    except OSError as e:
        raise SetupError(f"cannot run {binary}: {e}") from e
    if r.returncode != 0:
        raise SetupError(f"{binary} --replay failed ({r.returncode}): {(r.stdout + r.stderr).strip()[-400:]}")
    return time.monotonic() - t0


# --- the outputs: only regular files under build/ ------------------------------------------------------------------------------

def check_output(path, what):
    """The absolute path of an output, which `rv.under_build` judges by its **raw spelling** (no `..` component, below build/, no
    symbolic link among the existing components from build/ down, the path itself included: a symlink at an output would let a write
    truncate whatever it points to) and, when it is an existing file, no second hard link. SetupError otherwise. The raw spelling goes to
    the helper first: normalizing it here would erase a `..` and the link it cancels before the rule saw them. Called for every output
    before the first write or subprocess."""
    p = rv.under_build(path, what)
    if p.is_file() and p.stat().st_nlink > 1:
        raise SetupError(f"{what} {p} has {p.stat().st_nlink} hard links (outputs must be plain files)")
    return p


def write_output(path, data):
    """Write `data` to `path` (checked by check_output): created or truncated, never through a symbolic link."""
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_TRUNC | os.O_NOFOLLOW | getattr(os, "O_CLOEXEC", 0), 0o644)
    with os.fdopen(fd, "wb") as f:
        f.write(data)


# --- the identity of a reference run -----------------------------------------------------------------------------------------------

def sha256_file(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def reference_identity(redux, player, pack, seed, count, only, lua=None):
    """Everything that produced a Redux result, as plain data: the Redux binary (path, SHA-256, commit), the guest (the built EXE's
    SHA-256 and symbols), the Lua driver, the execution flags and batch size, and the stream (SHA-1, size, seed, count, families,
    the generator's SHA-256). Kept results are reused only when this equals the recorded one."""
    exe, syms = player
    redux = Path(redux)
    return {
        "format": CACHE_FORMAT,
        "redux": {"path": str(redux.resolve()), "sha256": sha256_file(redux), "commit": rv.redux_version(redux)},
        "guest": {"exe_sha256": sha256_file(exe), "symbols": {k: int(v) for k, v in sorted(syms.items())}},
        "driver": {"lua_sha256": sha256_file(lua or LUA), "max_batch_ops": MAX_BATCH_OPS},
        "run": {"command": list(rv.redux_command("REDUX", "EXE", "SCRIPT", ("MEMCARD1", "MEMCARD2")))},
        "stream": {"sha1": pack.sha1, "operations": pack.total, "vectors": len(pack.vecs), "seed": seed, "count": count,
                   "only": sorted(only), "generator_sha256": sha256_file(Path(gv.__file__))},
    }


def first_difference(a, b, path=""):
    """The dotted path of the first place where two identity dicts differ, or None."""
    if isinstance(a, dict) and isinstance(b, dict):
        for k in sorted(set(a) | set(b)):
            if k not in a or k not in b:
                return f"{path}{k}"
            d = first_difference(a[k], b[k], f"{path}{k}.")
            if d:
                return d
        return None
    return None if a == b else path.rstrip(".")


def load_cache(cached, meta, ident, total):
    """(results, recorded meta, None) when `cached` and `meta` hold Redux results of exactly the reference `ident`, else
    (None, None, reason). An unreadable file (OSError) is not a reason: it propagates (setup error)."""
    if not meta.is_file() or not cached.is_file():
        return None, None, "no kept results"
    try:
        rec = json.loads(meta.read_text())
    except ValueError:
        return None, None, "the kept metadata is not valid JSON"
    if not isinstance(rec, dict) or not isinstance(rec.get("identity"), dict):
        return None, None, "the kept metadata has no identity"
    d = first_difference(rec["identity"], ident)
    if d:
        return None, None, f"the kept results come from another reference ({d} differs)"
    data = cached.read_bytes()
    if len(data) != 4 * total or hashlib.sha256(data).hexdigest() != rec.get("results_sha256"):
        return None, None, "the kept results do not match their metadata"
    return data, rec, None


def save_cache(cached, meta, ident, theirs, message, seconds, bios="?"):
    """Keep the results of a fresh Redux run: the metadata is removed first and written last, so a stop in between leaves no pair
    that looks valid."""
    if meta.exists():
        meta.unlink()
    write_output(cached, theirs)
    rec = {"identity": ident, "results_sha256": hashlib.sha256(theirs).hexdigest(), "message": message, "redux_seconds": round(seconds, 1),
           "bios": bios, "made": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")}
    write_output(meta, (json.dumps(rec, indent=1, sort_keys=True) + "\n").encode())


# --- classes -----------------------------------------------------------------------------------------------------------------------

CLASS_RE = re.compile(r"^(?P<family>\S+) (?P<seg>pre|op|post):(?P<reg>\S+) (?P<sig>off-by-1|high16|low16|differs|bit \d+)$")


def signatures(reg, ours, theirs):
    """The signatures of one differing word: FLAG one `bit N` per differing bit, any other register one of off-by-1 / high16 /
    low16 / differs."""
    if reg == "FLAG":
        x = (ours ^ theirs) & 0xFFFFFFFF
        return [f"bit {b}" for b in range(32) if x >> b & 1]
    return [signature(reg, ours, theirs)]


def signature(reg, ours, theirs):
    """A short description of how two words differ: off-by-one / only one half / anything else."""
    x = (ours ^ theirs) & 0xFFFFFFFF
    d = (theirs - ours + 0x80000000) % (1 << 32) - 0x80000000
    if abs(d) == 1:
        return "off-by-1"
    if x & 0xFFFF == 0:
        return "high16"
    if x >> 16 == 0:
        return "low16"
    return "differs"


class Cls:
    """One class of difference: its key, the vectors showing it (count), and the first one (index, op index, ours, theirs)."""

    def __init__(self, key, family):
        self.key, self.family, self.count, self.first, self.vectors = key, family, 0, None, []


def classify(pack, ours, theirs, indexes=None):
    """({key: Cls}, {vector index: [keys]}) for the vectors where `ours` and `theirs` (bytes, a u32 per operation) differ."""
    classes, per_vec = {}, {}
    for i, vec in enumerate(pack.vecs):
        a, n = pack.starts[i], pack.counts[i]
        if ours[4 * a:4 * (a + n)] == theirs[4 * a:4 * (a + n)]:
            continue
        keys = []
        ops = pack.ops(i)
        for k in range(n):
            o = struct.unpack_from("<I", ours, 4 * (a + k))[0]
            t = struct.unpack_from("<I", theirs, 4 * (a + k))[0]
            if o == t:
                continue
            kind, num = gv.decode(ops[k][0])
            seg = gv.segment_of(vec, k)
            reg = gv.reg_name(kind, num)
            for sig in signatures(reg, o, t):
                key = f"{vec.family} {seg}:{reg} {sig}"
                if key not in keys:
                    keys.append(key)
                    c = classes.setdefault(key, Cls(key, vec.family))
                    c.count += 1
                    if c.first is None:
                        c.first = (i, k, o, t)
                    c.vectors.append(i)
        per_vec[i] = keys
    return classes, per_vec


# --- the acknowledged list ---------------------------------------------------------------------------------------------------------

class Ack:
    def __init__(self, spec, note, count):
        self.spec, self.note, self.count = spec, note, count

    def label(self):
        return f"{self.note} (psx-spx: {self.spec})"


def valid_class_key(key):
    """Whether `key` is a class `classify` can emit: a known family; a snapshot segment (`pre`/`post`) carries register reads only,
    `cmd` (a command's exception count) exists only in a script (`op`); FLAG alone has `bit N` signatures (N in 0..31, written
    without leading zeros) and no other signature; every other register has no `bit N`."""
    m = CLASS_RE.fullmatch(key) if isinstance(key, str) else None
    if not m or m["family"] not in gv.FAMILIES:
        return False
    seg, reg, sig = m["seg"], m["reg"], m["sig"]
    is_bit = sig.startswith("bit ")
    if reg == "cmd":
        return seg == "op" and not is_bit
    if reg not in gv.REG_NAMES:
        return False
    if reg == "FLAG":
        return is_bit and sig[4:] == str(int(sig[4:])) and int(sig[4:]) < 32
    return not is_bit


def load_acknowledged(path):
    """{class key: Ack} from the YAML list: a mapping `classes:` of key -> {spec: "...", note: "...", count: N}. A missing or
    malformed file, a repeated key, a merge key, an anchor or alias, an unknown field, a class key that is not
    `<family> <pre|op|post>:<register> <signature>` of a known family and register, an empty one-line spec or note, or a bad count is
    a SetupError."""
    path = Path(path)
    try:
        doc = yaml.load(path.read_text(), Loader=rv._UniqueKeyLoader)  # noqa: S506 (SafeLoader subclass)
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"acknowledged list {path}: {e}") from e
    if not isinstance(doc, dict) or set(doc) != {"classes"} or not isinstance(doc["classes"], dict):
        raise SetupError(f"acknowledged list {path}: expected a mapping with the single key `classes`")
    acks = {}
    for key, e in doc["classes"].items():
        where = f"acknowledged list {path}: class {key!r}"
        if not valid_class_key(key):
            raise SetupError(f"{where}: not a class of a known family and register (<family> <pre|op|post>:<register> <signature>)")
        if not isinstance(e, dict) or set(e) != {"spec", "note", "count"}:
            raise SetupError(f"{where}: expected a mapping with `spec`, `note` and `count`")
        for f in ("spec", "note"):
            if not isinstance(e[f], str) or not e[f].strip() or "\n" in e[f].strip():
                raise SetupError(f"{where}: `{f}` must be a one-line, non-empty string")
        if not isinstance(e["count"], int) or isinstance(e["count"], bool) or e["count"] < 1:
            raise SetupError(f"{where}: `count` must be a positive integer")
        acks[key] = Ack(e["spec"].strip(), e["note"].strip(), e["count"])
    return acks


def describe_example(pack, cls):
    i, k, o, t = cls.first
    kind, num = gv.decode(pack.ops(i)[k][0])
    return f"vector #{i} ({pack.vecs[i].desc}): {gv.reg_name(kind, num)} ours 0x{o:08x} Redux 0x{t:08x}"


def judge(pack, classes, per_vec, acks, check_counts, families_run):
    """(report lines, {vector index: status}, counts) with status 'ack' or 'unexpected' for a differing vector (the others match).
    A class is unexpected when unlisted, or when listed with another count and `check_counts`."""
    lines, class_ok = [], {}
    fam_has = {}
    for key in sorted(classes, key=lambda k: (gv.FAMILIES.index(classes[k].family), k)):
        c = classes[key]
        fam_has[c.family] = True
        ack = acks.get(key)
        if ack is None:
            lines.append((c.family, f"DIFF   {key}: {c.count} vectors, e.g. {describe_example(pack, c)}"))
            class_ok[key] = False
        elif check_counts and ack.count != c.count:
            lines.append((c.family, f"DIFF   {key}: {c.count} vectors [acknowledged ({ack.label()}), but the count changed: listed "
                                    f"{ack.count}, now {c.count}], e.g. {describe_example(pack, c)}"))
            class_ok[key] = False
        else:
            lines.append((c.family, f"ACK    {key}: {c.count} vectors [{ack.label()}]"))
            class_ok[key] = True
    counts = {}
    for v in pack.vecs:
        counts[v.family] = counts.get(v.family, 0) + 1
    out = []
    for fam in sorted(counts, key=gv.FAMILIES.index):
        if fam not in fam_has:
            out.append(f"MATCH  {fam} ({counts[fam]} vectors)")
        out += [ln for f, ln in lines if f == fam]
    for key in acks:
        m = CLASS_RE.fullmatch(key)
        if key not in classes and m["family"] in families_run:
            out.append(f"note:  {key} is in the acknowledged list ({acks[key].label()}) but no longer differs: remove the entry")
    status = {}
    for i, keys in per_vec.items():
        status[i] = "ack" if all(class_ok[k] for k in keys) else "unexpected"
    return out, status


def explain(pack, classes, theirs, ours, needle, n):
    """Text for `--explain`: the state a vector loaded and the words that differ, for the first n vectors of matching classes."""
    out = []
    for key in sorted(classes):
        if needle not in key:
            continue
        out.append(f"== {key}: {classes[key].count} vectors")
        for i in classes[key].vectors[:n]:
            ops = pack.ops(i)
            vec = pack.vecs[i]
            a = pack.starts[i]
            out.append(f"-- vector #{i}: {vec.desc}")
            head, pre, script = vec.segs[0], vec.segs[1], vec.segs[2]
            loaded = []
            for insn, value in ops[:head]:
                kind, num = gv.decode(insn)
                if kind in ("mtc2", "ctc2") and value:
                    loaded.append(f"{gv.reg_name(kind, num)}=0x{value:08x}")
            out.append("   load: " + " ".join(loaded))
            for k in range(head + pre, head + pre + script):
                kind, num = gv.decode(ops[k][0])
                out.append(f"   script: {kind} {gv.reg_name(kind, num)} value 0x{ops[k][1]:08x}"
                           + (f" -> ours 0x{struct.unpack_from('<I', ours, 4 * (a + k))[0]:08x} Redux 0x{struct.unpack_from('<I', theirs, 4 * (a + k))[0]:08x}"
                              if gv.is_read(ops[k][0]) else ""))
            for k in range(len(ops)):
                o = struct.unpack_from("<I", ours, 4 * (a + k))[0]
                t = struct.unpack_from("<I", theirs, 4 * (a + k))[0]
                if o != t:
                    kind, num = gv.decode(ops[k][0])
                    out.append(f"   {gv.segment_of(vec, k)}:{gv.reg_name(kind, num)}: ours 0x{o:08x} Redux 0x{t:08x}")
    return "\n".join(out)


# --- main ---------------------------------------------------------------------------------------------------------------------------

def make_scratch(parent=None):
    """A fresh scratch directory under build/pc/gte-work/ (the player, the pack, Redux's raw dumps)."""
    parent = check_output(parent or SCRATCH_PARENT, "the scratch directory")
    parent.mkdir(parents=True, exist_ok=True)
    return Path(tempfile.mkdtemp(prefix="mml-gte-", dir=parent))


def one_line(e):
    return " ".join(str(e).split())


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="vectors, results (default build/pc/gte; must be under build/)")
    ap.add_argument("--seed", type=int, default=gv.DEFAULT_SEED)
    ap.add_argument("--count", type=int, default=gv.DEFAULT_COUNT, help="vectors in all (the default run is the acknowledged list's)")
    ap.add_argument("--only", action="append", default=[], metavar="SUBSTR", help="only vectors whose family contains this")
    ap.add_argument("--replay", default=str(REPLAY), help="the PC replay program (pc_gtetest --replay); the default is rebuilt first")
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--timeout", type=float, default=900, help="wall-clock seconds for the Redux run")
    ap.add_argument("--reuse-redux", action="store_true",
                    help="reuse OUT/redux.out when it was made by the same Redux, guest, driver, flags and vectors (else Redux runs)")
    ap.add_argument("--log", metavar="FILE", help="also write Redux's stdout here (under build/)")
    ap.add_argument("--acknowledged", default=str(ACK_FILE), metavar="FILE", help="the list of differences kept on purpose")
    ap.add_argument("--explain", metavar="SUBSTR", help="print the state of the first vectors of the classes containing SUBSTR")
    ap.add_argument("-n", type=int, default=3, help="vectors per class for --explain")
    ap.add_argument("--grace", type=float, default=5.0, help="seconds between SIGINT and SIGKILL")
    args = ap.parse_args(argv)
    try:
        out = check_output(args.out, "--out")
        paths = {name: check_output(out / name, name) for name in ("vectors.bin", "ours.out", "redux.out", "redux.meta.json")}
        log = check_output(args.log, "--log") if args.log else None
        scratch_parent = check_output(SCRATCH_PARENT, "the scratch directory")
        if not Path(args.redux).is_file():
            raise SetupError(f"no Redux binary {args.redux}: make redux")
        acks = load_acknowledged(args.acknowledged)
        if args.count < 1:
            raise SetupError("--count must be at least 1")
        pack = Pack(gv.generate(args.seed, args.count, args.only))
        if not pack.vecs:
            raise SetupError("no vector matches --only " + ", ".join(args.only))
        out.mkdir(parents=True, exist_ok=True)
        write_output(paths["vectors.bin"], pack.data)
        if Path(args.replay).resolve() == REPLAY.resolve():
            build_replay()
        if paths["ours.out"].exists():
            paths["ours.out"].unlink()
        replay_s = run_replay(args.replay, paths["vectors.bin"], paths["ours.out"])
        ours = paths["ours.out"].read_bytes()
        if len(ours) != 4 * pack.total:
            raise SetupError(f"the replay wrote {len(ours)} bytes, expected {4 * pack.total}")
        redux_s, ok, message, theirs, bios, bios_note = 0.0, True, "", b"", "?", None
        work = make_scratch(scratch_parent)
        try:
            player = build_player(work)
            ident = reference_identity(args.redux, player, pack, args.seed, args.count, args.only)
            reason = "--reuse-redux not given"
            if args.reuse_redux:
                theirs, rec, reason = load_cache(paths["redux.out"], paths["redux.meta.json"], ident, pack.total)
            if reason is None:
                recorded = rec["identity"]["redux"]
                bios = rec.get("bios")             # recorded by the run that made the kept results; None: made before the field existed
                if bios is None:
                    bios_note = "BIOS unknown (not recorded in redux.meta.json)"
                message = f"reused: made {rec.get('made', '?')} by Redux {recorded['commit']} (binary sha256 {recorded['sha256'][:12]})"
            else:
                if args.reuse_redux:
                    print(f"info:  not reusing the kept Redux results: {reason}; running Redux")
                with smoke.terminate_guard() as guard:
                    guard.check()
                    # Redux's stdout goes to a file in the private scratch directory, never to a name the caller chose
                    # (smoke.run_group opens its log with a plain open("wb")); --log gets it afterwards without following a link
                    redux_log = work / "redux.log"
                    try:
                        ok, message, theirs, redux_s, bios = run_redux(Path(args.redux), pack, work, args.timeout, redux_log, args.grace,
                                                                 player=player)
                    finally:
                        if log:
                            try:
                                buildpath.write_output_file(log, redux_log.read_text(errors="replace") if redux_log.is_file() else "",
                                                            "--log", SetupError)
                            except SetupError as e:
                                print(f"pc-gte: --log not written: {one_line(e)}", file=sys.stderr)
                    guard.check()
                if ok:
                    save_cache(paths["redux.out"], paths["redux.meta.json"], ident, theirs, message, redux_s, bios)
        finally:
            shutil.rmtree(work, ignore_errors=True)
    except (SetupError, smoke.SetupError) as e:
        print(f"pc-gte: setup error: {one_line(e)}", file=sys.stderr)
        return 2
    except OSError as e:
        print(f"pc-gte: setup error: {one_line(e)}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"pc-gte: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum
    if not ok:
        print(f"pc-gte: FAIL {message}", file=sys.stderr)
        print(f"pc-gte: FAIL {len(pack.vecs)} vectors, none compared ({message})")
        return 1
    classes, per_vec = classify(pack, ours, theirs)
    default_run = args.seed == gv.DEFAULT_SEED and args.count == gv.DEFAULT_COUNT and not args.only
    families_run = {v.family for v in pack.vecs}
    lines, status = judge(pack, classes, per_vec, acks, default_run, families_run)
    print("\n".join(lines))
    if args.explain:
        print(explain(pack, classes, theirs, ours, args.explain, args.n))
    n_bad = sum(1 for s in status.values() if s == "unexpected")
    n_ack = sum(1 for s in status.values() if s == "ack")
    n_match = len(pack.vecs) - n_bad - n_ack
    print(f"info:  {pack.total} operations, seed {args.seed}, Redux {redux_s:.1f} s ({message}), replay {replay_s:.1f} s"
          + ("" if default_run else "; counts of the acknowledged list not checked (not the default seed/count/families)"))
    print(f"pc-gte: {len(pack.vecs)} vectors, {n_match} match, {n_ack} acknowledged, {n_bad} unexpected (Redux "
          f"{ident['redux']['commit']} -interpreter, {bios_note or smoke.bios_text(bios)})")
    return 1 if n_bad else 0


if __name__ == "__main__":
    sys.exit(main())

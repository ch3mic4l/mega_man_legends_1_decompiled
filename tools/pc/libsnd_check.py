#!/usr/bin/env python3
"""The contract check of the libsnd/libspu stubs against the original library (docs/pc-port/libsnd-libspu-stubs.md, "libsnd/libspu stubs"; `make pc-libsnd`;
needs `make pc` and the probe's file `build/pc/libsnd/libsnd.json`, which `tools/pc/redux_libsnd.py` writes: needs `make redux`).

    .venv/bin/python tools/pc/libsnd_check.py [--json build/pc/libsnd/libsnd.json --json build/pc/libsnd/libsnd-sep.json]
                                              [--program build/pc/pc_sndtest] [--out build/pc/libsnd] [--acknowledged FILE] [--no-build]
                                              [--bank-diagnostic] [--require-evidence]

The probe's recorded sequence of calls made by the game's own code (the library's internal calls are left out) is written as
`build/pc/libsnd/replay.in`; there are two recordings, each replayed on a fresh program (the stubs start from reset): `libsnd.json`, the
plain boot smoke (title, menu, first stage), and `libsnd-sep.json`, the scripted run that reaches the sound command of the first stage
(`redux_libsnd.py --press ... --until-pass`; the sequence player's calls), whose files are `replay-libsnd-sep.in/.out`; for each SsVabOpenHeadSticky call the line before it describes the head the original saw as numbers only
(address, programs, VAGs, the VAG table's sum in bytes, the file size: the probe's `vab` lines). `build/pc/pc_sndtest --replay IN OUT`
feeds the sequence to the C stubs and writes what each returned. Every return is compared with Redux's, in the width of the stub's C
return type; a stub whose C declaration has no result (the game ignores it) is listed as "return ignored". Differences are
`call #N name: ours X Redux Y`; the listed ones (`config/pc_libsnd_acknowledged.yaml`: per function a count, the one value the stub
may return and the reference values it may differ from) are `ACK`; any other difference, or a changed count, is a failure. Nothing of the game is stored: sizes, counts and return values only.

The bank replay (D9 S12): when the local extract (`make extract`) holds every bank the
recording opens (found by the probe's numbers) and the score (KNOWN_SCORES), they are copied to `build/pc/libsnd/bank/` and
`pc_sndtest --replay bank-<stem>.in bank-<stem>.out --bank bank --trace bank-<stem>.trace` plays the real data with the library's
recorded tick pairs (`tick N OFF ON`, one per recorded sequencer tick): `bank replay <stem>: ...` lines give the tick masks equal and
different, the key ons paired in order (same voice, native minus recorded tick), the SE key ons (voice and address), each play and
EOS; the masks that differ are in the log. It judges: each difference (kinds `tick` a mask, `se` an SE key on's voice or start
address, `voice` a key event's normalized start address or pitch (ADSR and volume reported, not judged), `eos` an EOS at another tick,
or a stop/pause/close told from a natural end) is a failure unless the yaml's `bank:` section lists that recording and kind with its
exact count, the digest of the differing identities (each the whole difference line: its position and both sides' values, masks
included) and a reason (`ACK`); a listed entry that no longer differs is a `note:`.
`--bank-diagnostic` reports them as `INFO` and never fails. A recording that cannot be rebuilt is `skipped (reason)`. Nothing of
the game is printed.

Last line `pc-libsnd: PASS (...)` / `pc-libsnd: FAIL (...)` / `pc-libsnd: SKIP (reason)`; exit 0 a pass or a SKIP / 1 a difference /
2 setup error (an unusable output path, a recording that is not valid JSON or not a file, an extract without the needed archives, a
program that exits 2). The SKIP is checked before any build or replay: a recording that does not exist (it is local, from
`tools/pc/redux_libsnd.py`), or no extract directory while a recording calls SsUtGetVagAddr (both real recordings do: the sample sizes
come from the extract). The same output-path safety rules as `pc-cd` (tools/pc/cd_check.py).

`--require-evidence` (the D9 S13 acceptance; `make pc-libsnd` stays the optional smoke) turns "nothing to compare" into a failure: exit 1 and
`pc-libsnd: FAIL (required evidence missing: ...)` for a missing recording or extract (no SKIP), or when any recording has no compared
return, no bank replay, no recorded or native sequencer key on, no recorded or native sequencer voice record, or no recorded natural end
or native EOS. `--bank-diagnostic` does not relax it: it only changes how differences are judged, not what must exist.
"""
import argparse
import collections
import hashlib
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


def dat_dir():
    """The local extract's archives (`make extract`; read only, never copied into git or the reports)."""
    return ROOT / "extract/us/disc/CDDATA/DAT"


def needs_extract(calls):
    """True when the return replay needs the local extract (SsUtGetVagAddr returns a sample address: it needs the VH size tables)."""
    return any(c["fn"] == "SsUtGetVagAddr" for c in calls)


@lru_cache(maxsize=1)
def local_vag_tables():
    """Numbers only from local extracted VH: old probe JSON kept the sum, not each sample length.

    Replaying real sample addresses needs the independent size table, never inferred from recorded returns.
    No payload bytes are written. Ambiguous or absent metadata fails rather than inventing addresses.
    """
    from mmlarc import walk_archive

    tables = collections.defaultdict(set)
    for archive in sorted(dat_dir().glob("*.BIN")):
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


def read_acknowledged(path):
    try:
        doc = yaml.safe_load(Path(path).read_text())
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"acknowledged list {path}: {e}") from e
    if not isinstance(doc, dict) or "functions" not in doc or not set(doc) <= {"functions", "bank"} \
            or not isinstance(doc["functions"], dict) or not isinstance(doc.get("bank", {}), dict):
        raise SetupError(f"acknowledged list {path}: expected a mapping with the key `functions` and optionally `bank`")
    return doc


def load_bank_acknowledged(path):
    """The `bank` section: {recording stem: {kind: {count, digest, reason}}} (BANK_KINDS). An entry permits exactly the differences
    whose number is `count` and whose identities hash to `digest` (bank_digest), so a new, lost or moved difference, or another value at an acknowledged
    position (bank_diff: the identity carries both sides' values), fails."""
    bank = read_acknowledged(path).get("bank") or {}
    for stem, kinds in bank.items():
        if not isinstance(kinds, dict) or not kinds or not set(kinds) <= set(BANK_KINDS):
            raise SetupError(f"acknowledged list {path}: bank {stem!r}: expected a mapping of " + ", ".join(BANK_KINDS))
        for kind, e in kinds.items():
            if not isinstance(e, dict) or set(e) != {"count", "digest", "reason"} or not isinstance(e["reason"], str) \
                    or not e["reason"] or not isinstance(e["count"], int) or isinstance(e["count"], bool) or e["count"] < 1 \
                    or not isinstance(e["digest"], str) or len(e["digest"]) != 16:
                raise SetupError(f"acknowledged list {path}: bank {stem!r} {kind}: needs `count` (a positive integer), `digest` "
                                 f"(16 hex digits, bank_digest of the differences' identities) and `reason` (text)")
    return bank


def load_acknowledged(path):
    doc = read_acknowledged(path)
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


# ---- the bank replay (D9 S12): the real banks and score from the local extract, the sequencer's key masks against the recording ----
SEP_RA_TICK_OFF, SEP_RA_TICK_ON, SEP_RA_SE_ON = 0x80072990, 0x800729B0, 0x8006A9D4    # the library's SpuSetKey sites (tick off/on, SE)
# The probe does not record which score SsSepOpen got. Keyed by its arguments (address, VAB id, sequence count): the first stage's sound
# command (libsnd-sep.json) opens m_op01b.sep (two sequences), the game-over screen (D9 S13, libsnd-gover) opens m_gover.sep (one) at
# the same address and bank. The archive chunk is checked by its type, size, form, path and its count of SEP records.
KNOWN_SCORES = {(0x8013B000, 4, 2): ("ST00.BIN", 39, 14859, "m_op01b.sep"),
                (0x8013B000, 4, 1): ("GAMEOVER.BIN", 3, 314, "m_gover.sep")}
PC_VOICE_BITS = (1 << 24) - 1
BANK_DEFAULTS = (0x1000, 0x80FF, 0x1FC0, 0x3FFF, 0x3FFF)      # pitch, ADSR1, ADSR2, volume L/R for an SE key on with no voice record


@lru_cache(maxsize=1)
def local_vab_payloads():
    """{(ps, vs, fsize, VAG table sum * 8): {md5: the logical VAB}} from the local extract (never written into git or the reports). The stored
    payload pads the head to a sector and the body starts on the next one (docs/sound-d9-study.md, "Container detail"); the logical VAB
    is the head followed directly by the body."""
    import hashlib
    from mmlarc import walk_archive

    out = collections.defaultdict(dict)
    for archive in sorted(dat_dir().glob("*.BIN")):
        for chunk in walk_archive(archive.read_bytes()):
            if chunk.header.type != 5:
                continue
            h = chunk.payload
            ps, vs, fsize = (int.from_bytes(h[a:b], "little") for a, b in ((18, 20), (22, 24), (12, 16)))
            end = 0xA20 + 512 * ps
            body_at = (end + 0x7FF) & ~0x7FF
            if not 1 <= ps <= 128 or len(h) < end or vs > 255 or fsize < end or body_at + fsize - end > len(h):
                continue
            total = sum(int.from_bytes(h[end - 512 + 2*i:end - 510 + 2*i], "little") for i in range(256))
            body = h[:end] + h[body_at:body_at + fsize - end]
            out[(ps, vs, fsize, total * 8)][hashlib.md5(body).hexdigest()] = body
    return out


def sep_records(body):
    """The number of sequence records in a SEP score (a 6-byte "pQES" head, then per record a 13-byte head whose last 4 bytes are the
    big-endian data length, then the data), or None when the records do not end exactly at the end of the score."""
    off, n = 6, 0
    while off + 13 <= len(body):
        off += 13 + int.from_bytes(body[off + 9:off + 13], "big")
        n += 1
    return n if off == len(body) else None


def score_payload(addr, bank, nseq):
    """The bytes of a known score (KNOWN_SCORES, keyed by the open's address, VAB id and sequence count) or None."""
    from mmlarc import walk_archive

    known = KNOWN_SCORES.get((addr, bank, nseq))
    if known is None:
        return None
    name, index, size, path = known
    chunks = list(walk_archive((dat_dir() / name).read_bytes()))
    c = chunks[index] if index < len(chunks) else None
    if c is None or c.header.type != 8 or c.header.size != size or not c.payload.startswith(b"pQES") or \
            not c.header.path.endswith(path) or sep_records(c.payload[:size]) != nseq:
        raise SetupError(f"{name} chunk {index} is not {path} ({size} B, SEP form, {nseq} sequences)")
    return c.payload[:size]


def bank_files(doc):
    """{file name: bytes} of every bank and score the recording opens; None and the reason when the recording cannot be rebuilt."""
    files = {}
    if not dat_dir().is_dir():
        return None, "no extracted DAT archives (run make extract)"
    if not doc.get("vabs"):
        return None, "the recording opens no VAB"
    for v in doc["vabs"]:
        key = (v["ps"], v["vs"], v["fsize"], v["vagsum8"])
        found = local_vab_payloads().get(key, {})
        if len(found) != 1:
            return None, f"VAB {key} (call #{v['seq']}) matched {len(found)} distinct local files"
        files[bank_name(v)] = next(iter(found.values()))
    for c in doc["calls"]:
        if c["from"] == "game" and c["fn"] in ("SsSepOpen", "SsSeqOpen"):
            n = c["args"][2] if c["fn"] == "SsSepOpen" else 1
            body = score_payload(c["args"][0] & 0xFFFFFFFF, c["args"][1] & 0xFFFF, n)
            if body is None:
                return None, f"call #{c['seq']}: {c['fn']} at {c['args'][0] & 0xFFFFFFFF:08x} opens a score the check does not know"
            files[score_name(c)] = body
    return files, None


def bank_name(v):
    return f"vab-{v['ps']}-{v['vs']}-{v['fsize']}-{v['vagsum8']}.bin"


def score_name(c):
    """One file per open (call number in the name): two opens at the same address load different scores (m_op01b, m_gover)."""
    return f"score-{c['args'][0] & 0xFFFFFFFF:08x}-{c['seq']}.bin"


def se_voice_record(doc, call, mask):
    """The voice record a format-2 recording kept for this SE key on (same frame, same voice), or None (format 1 has none)."""
    hit = [v for v in doc.get("voices", []) if "frame" in call and v.get("frame") == call["frame"] and mask == 1 << v["voice"]]
    return hit[0] if len(hit) == 1 else None


def bank_text(doc, files):
    """The program's input for the bank replay: `load` lines (the real head, each body part, the score), `tick N OFF ON` per recorded
    sequencer tick (the library's own pair of SpuSetKey calls), an `attr` line before each SE key on, and the game's calls."""
    calls = sorted(doc["calls"], key=lambda c: c["seq"])
    vab_by_seq = {v["seq"]: v for v in doc["vabs"]}
    lines, open_by_id, last_vag = [], {}, 0
    pending_off, ticks = 0, 0
    for i, c in enumerate(calls):
        fn, a = c["fn"], [x & 0xFFFFFFFF for x in (c["args"] + [0, 0, 0, 0])[:4]]
        if c["from"] == "lib":
            if fn == "SpuSetKey" and c["ra"] == SEP_RA_TICK_OFF:
                pending_off = a[1]
            elif fn == "SpuSetKey" and c["ra"] == SEP_RA_TICK_ON:
                ticks += 1
                lines.append(f"tick {ticks} {pending_off & PC_VOICE_BITS:x} {a[1] & PC_VOICE_BITS:x}")
                pending_off = 0
            continue
        if fn == "SsVabOpenHeadSticky":
            v = vab_by_seq[c["seq"]]
            lines.append(f"load {a[0]:x} {bank_name(v)} 0 {v['hsize']}")
            open_by_id[c["v0"] & 0xFFFF] = [v, 0]
        elif fn == "SsVabTransBodyPartly":
            cur = open_by_id.get(a[2] & 0xFFFF)
            if cur is None:
                raise SetupError(f"call #{c['seq']}: SsVabTransBodyPartly for VAB {a[2]} that no recorded open made")
            v, cum = cur
            rem = v["fsize"] - v["hsize"] - cum
            if rem > 0:
                lines.append(f"load {a[0]:x} {bank_name(v)} {v['hsize'] + cum} {min(a[1], rem)}")
            cur[1] = cum + a[1]
        elif fn in ("SsSepOpen", "SsSeqOpen"):
            lines.append(f"load {a[0]:x} {score_name(c)} 0 {len(files[score_name(c)])}")
        elif fn == "SsUtGetVagAddr":
            last_vag = c["v0"] & 0xFFFFFFFF
        elif fn == "SpuSetKeyOnWithAttr":
            mask = next((d["args"][1] for d in calls[i + 1:] if d["from"] == "lib" and d["fn"] == "SpuSetKey" and
                         d["ra"] == SEP_RA_SE_ON), None)
            if mask is None:
                raise SetupError(f"call #{c['seq']}: no library key write follows the SE key on")
            r = se_voice_record(doc, c, mask & PC_VOICE_BITS)
            pitch, a1, a2, vl, vr = (r["pitch"], r["adsr1"], r["adsr2"], r["vl"], r["vr"]) if r else BANK_DEFAULTS
            # the programmed start (bytes) and pitch register the recording saw, else ADDR & ~7 and PITCH. The capture has no copy
            # of the game's record, so the recorded register is both the input pitch and the expected one.
            start = f" {r['addr']:x} {r['pitch']:x}" if r else ""
            lines.append(f"attr {mask & PC_VOICE_BITS:x} {last_vag:x} {pitch:x} {a1:x} {a2:x} {vl:x} {vr:x}{start}")
        lines.append(f"call {c['seq']} {fn} " + " ".join(f"{x:x}" for x in a))
    return "\n".join(lines) + "\n"


def write_new_bytes(path, data):
    prepare_output(path)
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o644)
    with os.fdopen(fd, "wb") as f:
        f.write(data)


def parse_trace(text):
    """The program's --trace file: {"ticks": [(tick, off, on, want_off, want_on)], "voices": [...], "plays": [...], "attrs": [...]}
    (a tick line without `mismatch` wants what it got; the program prints only ticks that keyed something or differ)."""
    t = {"ticks": [], "voices": [], "plays": [], "attrs": [], "eos_wants": [], "rewinds": [], "summary": None}
    for ln in text.splitlines():
        w = ln.split()
        if not w:
            continue
        if w[0] == "tick":
            off, on = int(w[3], 16), int(w[5], 16)
            want = (int(w[9], 16), int(w[11], 16)) if len(w) > 6 and w[6] == "mismatch" else (off, on)
            t["ticks"].append((int(w[1]), off, on) + want)
        elif w[0] == "voice":
            t["voices"].append((int(w[1]), int(w[2]), int(w[3], 16), int(w[4]), int(w[5], 16), int(w[6], 16), int(w[7]), int(w[8])))
        elif w[0] in ("play", "eos"):
            t["plays"].append((w[0], int(w[1]), int(w[2]), int(w[3])))
        elif w[0] == "rewind":
            t["rewinds"].append((int(w[1]), int(w[2]), int(w[3]), int(w[4])))
        elif w[0] == "attr":
            got, _, want = ln.partition(" want ")
            g, h = got.split(), want.split()
            a = {"seq": int(g[1]), "bad": "mismatch" in g}
            a.update({k: int(v, 16) for k, v in zip(g[2::2], g[3::2]) if k != "mismatch"})
            a.update({"want_" + k: int(v, 16) for k, v in zip(h[::2], h[1::2])})
            t["attrs"].append(a)
        elif w[0] == "want" and w[1] == "eos":
            t["eos_wants"].append((int(w[2]), int(w[3]), int(w[4]), None if w[6] == "none" else int(w[6]), "mismatch" in w))
        elif w[0] == "summary":
            t["summary"] = {w[i]: int(w[i + 1]) for i in range(1, len(w) - 1, 2)}
    return t


def recorded_ticks(doc):
    """[(tick, off, on)] of the recording, numbered as bank_text numbers its `tick` lines (from 1, every tick, empty ones too)."""
    out, pending = [], 0
    for c in sorted(doc["calls"], key=lambda c: c["seq"]):
        if c["from"] == "lib" and c["fn"] == "SpuSetKey" and c["ra"] == SEP_RA_TICK_OFF:
            pending = c["args"][1] & PC_VOICE_BITS
        elif c["from"] == "lib" and c["fn"] == "SpuSetKey" and c["ra"] == SEP_RA_TICK_ON:
            out.append((len(out) + 1, pending, c["args"][1] & PC_VOICE_BITS))
            pending = 0
    return out


def sequencer_voices(doc):
    """[(tick, voice record)] of the recording's key-on voice records that a sequencer tick keyed (an SE voice has no tick)."""
    tick_of, out = {}, []
    for c in sorted(doc["calls"], key=lambda c: c["seq"]):
        if c["from"] == "lib" and c["fn"] == "SpuSetKey" and c["ra"] == SEP_RA_TICK_ON:
            tick_of[c["seq"]] = len(tick_of) + 1
    for r in doc.get("voices") or []:
        k = doc["keys"][r["key"]] if 0 <= r["key"] < len(doc.get("keys", [])) else None
        tick = tick_of.get(k["inner"]) if k else None
        if tick is not None:
            out.append((tick, r))
    return out


def key_on_events(ticks):
    """[(tick, voice)] of every voice a tick keys on, in tick order, lowest voice first within a tick."""
    return [(t[0], v) for t in sorted(ticks) for v in range(24) if t[2] >> v & 1]


def aligned_key_ons(rec, native):
    """The sequencer's key ons paired in order (the n-th recorded with the n-th native): how many pick the same voice and how far
    apart in ticks they are (the tick-by-tick masks above mix a timing offset with a voice choice; this separates the two)."""
    r, n = key_on_events(rec), key_on_events(native)
    pairs = list(zip(r, n))
    offsets = collections.Counter(b[0] - a[0] for a, b in pairs)
    same = sum(1 for a, b in pairs if a[1] == b[1])
    first = next((i for i, (a, b) in enumerate(pairs) if a[1] != b[1]), None)
    lines = [f"key ons in order: {len(r)} recorded, {len(n)} native, {len(pairs)} paired: {same} same voice; native minus recorded "
             f"tick: " + ", ".join(f"{d:+d} x{k}" for d, k in sorted(offsets.items()))]
    if first is not None:
        a, b = pairs[first]
        lines.append(f"  first other voice: key on #{first + 1}, recorded voice {a[1]} at tick {a[0]}, native voice {b[1]} at tick {b[0]}")
    return lines


def rewind_lines(rec, native, rewinds):
    """Each native CC99 loop rewind (D9 S21; `rewind TICK ACC SEQ N` in the trace) against the recording: the key ons paired in order
    (aligned_key_ons' pairing), the last one keyed by the tick of the rewind and the first after it, each with the native minus recorded
    tick. Redux logs no rewind; its rewind is on the native tick when the first key on after it is on the same tick on both sides (the
    score's own delay after the loop start is the same data), and the score after it keeps that tick until the next rewind."""
    pairs = list(zip(key_on_events(rec), key_on_events(native)))
    lines = []
    for k, (tick, acc, seq, n) in enumerate(rewinds):
        until = rewinds[k + 1][0] if k + 1 < len(rewinds) else None
        before = [p for p in pairs if p[1][0] <= tick]
        after = [p for p in pairs if p[1][0] > tick and (until is None or p[1][0] <= until)]
        text = f"rewind {n} of access {acc} sequence {seq} at native tick {tick}: "
        if not after:
            lines.append(text + "no paired key on after it")
            continue
        a = after[0]
        offs = collections.Counter(q[1][0] - q[0][0] for q in after)
        same = sum(1 for q in after if q[0][1] == q[1][1])
        last = f"last key on before it native tick {before[-1][1][0]} recorded {before[-1][0][0]}; " if before else ""
        verdict = "on Redux's tick (+0)" if a[1][0] == a[0][0] else f"Redux's tick {a[1][0] - a[0][0]:+d}"
        lines.append(text + last + f"first after it native tick {a[1][0]} recorded {a[0][0]}: {verdict}; the {len(after)} key ons to "
                     f"{'the next rewind' if until is not None else 'the end'}: native minus recorded tick "
                     + ", ".join(f"{d:+d} x{c}" for d, c in sorted(offs.items())) + f", {same} on the recorded voice")
    return lines


def bank_report(doc, trace):
    """The lines that compare the native sequencer's ticks and the SE key ons with the recording (sizes, masks and counts only)."""
    rec = recorded_ticks(doc)
    got = {t[0]: t for t in trace["ticks"]}
    keyed = [r for r in rec if r[1] or r[2]]
    same = sum(1 for r in keyed if got.get(r[0], (r[0], 0, 0))[1:3] == r[1:3])
    extra = [t for t in trace["ticks"] if (t[1] or t[2]) and not (t[3] or t[4])]
    lines = [f"ticks {len(rec)} recorded, {len(keyed)} with a key mask: {same} equal masks, {len(keyed) - same} differ, "
             f"{len(extra)} native-only"]
    for r in keyed:
        g = got.get(r[0], (r[0], 0, 0))
        if g[1:3] != r[1:3]:
            lines.append(f"  tick {r[0]}: native off {g[1]:06x} on {g[2]:06x}, recorded off {r[1]:06x} on {r[2]:06x}")
    for t in extra:
        lines.append(f"  tick {t[0]}: native off {t[1]:06x} on {t[2]:06x}, recorded nothing")
    lines += aligned_key_ons(rec, trace["ticks"])
    lines += rewind_lines(rec, trace["ticks"], trace.get("rewinds", []))
    a = trace["attrs"]
    lines.append(f"SE key ons {len(a)}: {sum(not x['bad'] for x in a)} same voice and address, {sum(x['bad'] for x in a)} differ")
    for x in a:
        if x["bad"]:
            lines.append(f"  call #{x['seq']}: native on {x['on']:06x} addr {x['addr']:x} start {x['start']:x} pitch "
                         f"{x['pitch']:x}, recorded on {x['want_on']:06x} addr {x['want_addr']:x} start {x['want_start']:x} pitch "
                         f"{x['want_pitch']:x}")
    for p in trace["plays"]:
        lines.append(f"{p[0]} tick {p[1]} access {p[2]} sequence {p[3]}")
    eos = [p for p in trace["plays"] if p[0] == "eos"]
    rec = ", ".join(f"frame {e.get('frame')} access {e.get('access')} sequence {e.get('sequence')}" for e in doc.get("eos") or [])
    ends = ", ".join(f"ticks ({t[2]}, {t[3]}] access {t[0]} sequence {t[1]}" for t in eos_transitions(doc))
    lines.append(f"EOS: native {', '.join(str(p[1]) for p in eos) or 'none'}; recorded {rec or 'none'}; natural ends polled "
                 f"{ends or 'none (the recording ends before the end of a sequence)'}")
    return lines


BANK_KINDS = ("tick", "se", "voice", "eos")
EOS_STOPS = {"SsSepStop": "sep", "SsSepPause": "sep", "SsSeqStop": "seq", "SsSeqPause": "seq", "SsSepClose": "all",
             "SsSeqClose": "all"}


def bank_digest(ids):
    """16 hex digits that name a set of difference identities (sorted, one per line, sha256)."""
    return hashlib.sha256("\n".join(sorted(ids)).encode()).hexdigest()[:16]


def bank_diff(kind, text):
    """One bank difference (kind, identity, text). The identity is the whole line: the position (tick, call, voice, end) and both
    sides' values (the native and recorded masks of a tick, the SE's on/address/start/pitch, the voice's start and pitch, the EOS
    answer or the native end ticks), so an acknowledgment admits those values only, never another value at the same position."""
    return (kind, text, text)


def eos_transitions(doc):
    """The natural ends the recording shows: [(access, sequence, after_tick, by_tick, call seq)] for every SsIsEos poll of a pair
    that answers 0 where the pair's previous poll answered nonzero, with no stop, pause, close or pause-mode play of that pair
    between the two polls. Ticks count the recorded sequencer ticks (bank_text's numbering), so the end lies in (after, by]."""
    ticks, last, stopped, out = 0, {}, set(), []
    for c in sorted(doc["calls"], key=lambda c: c["seq"]):
        a = [x & 0xFFFF for x in (c["args"] + [0, 0, 0, 0])[:4]]
        if c["from"] == "lib":
            ticks += c["fn"] == "SpuSetKey" and c["ra"] == SEP_RA_TICK_ON
            continue
        fn = c["fn"]
        if fn in EOS_STOPS:
            stopped.add((a[0], None) if EOS_STOPS[fn] == "all" else (a[0], a[1] if EOS_STOPS[fn] == "sep" else 0))
        elif fn in ("SsSepPlay", "SsSeqPlay"):
            pair = (a[0], a[1] if fn == "SsSepPlay" else 0)
            if (a[2] if fn == "SsSepPlay" else a[1]) == 0:              # SSPLAY_PAUSE: no natural end until the next play
                stopped.add(pair)
            else:
                last[pair] = (1, ticks)
        elif fn == "SsIsEos":
            pair, v = (a[0], a[1]), (c["v0"] & 0xFFFF) != 0
            prev = last.get(pair)
            if prev and prev[0] and not v and pair not in stopped and (pair[0], None) not in stopped:
                out.append((pair[0], pair[1], prev[1], ticks, c["seq"]))
            last[pair] = (v, ticks)
            stopped -= {pair, (pair[0], None)}
    return out


def bank_diffs(doc, trace, results):
    """([(kind, identity, text)], [note]) between the native bank replay and the recording, kinds BANK_KINDS:
    tick  a recorded sequencer tick (or a native one) whose key-off or key-on mask differs (a dropped key off is one);
    se    an SE key on whose voice, sample address, programmed start or pitch differs (ADSR and volume are reported, not judged);
    voice a sequencer voice of a format-2 recording whose programmed start (bytes) or pitch differs from the native voice keyed on
          at the same tick, or that no native voice matches (format 1 kept no registers: a note);
    eos   a game SsIsEos call whose answer (playing or ended) differs, or a natural end (eos_transitions) that the native sequencer
          does not reach in the same window of ticks."""
    diffs, notes = [], []
    for t in trace["ticks"]:
        if t[1:3] != t[3:5]:
            diffs.append(bank_diff("tick", f"tick {t[0]}: native off {t[1]:06x} on {t[2]:06x}, recorded off {t[3]:06x} "
                                           f"on {t[4]:06x}"))
    for x in trace["attrs"]:
        if x["bad"]:
            diffs.append(bank_diff("se", f"call #{x['seq']}: native on {x['on']:06x} addr {x['addr']:x} start "
                          f"{x['start']:x} pitch {x['pitch']:x}, recorded on {x['want_on']:06x} addr {x['want_addr']:x} start "
                          f"{x['want_start']:x} pitch {x['want_pitch']:x}"))
    other = sum(1 for x in trace["attrs"] if any(x[k] != x["want_" + k] for k in ("adsr1", "adsr2", "vl", "vr")))
    if other:
        notes.append(f"SE key ons with other ADSR or volume (reported, not judged): {other}")
    if doc.get("voices"):
        native = {(v[0], v[1]): v for v in trace["voices"]}
        n_cmp = n_other = 0
        for tick, r in sequencer_voices(doc):                      # an SE voice has no tick: its attr line judges it
            n_cmp += 1
            n = native.get((tick, r["voice"]))
            ident = f"tick {tick} voice {r['voice']}"
            if n is None:
                diffs.append(bank_diff("voice", f"{ident}: recorded start {r['addr']:x} pitch {r['pitch']:x}, no native key on"))
            elif (n[2], n[3]) != (r["addr"], r["pitch"]):
                diffs.append(bank_diff("voice", f"{ident}: native start {n[2]:x} pitch {n[3]:x}, recorded start {r['addr']:x} "
                                              f"pitch {r['pitch']:x}"))
            elif (n[4], n[5], n[6], n[7]) != (r["adsr1"], r["adsr2"], r["vl"], r["vr"]):
                n_other += 1
        notes.append(f"sequencer voices compared: {n_cmp}, other ADSR or volume only (reported, not judged): {n_other}")
    else:
        notes.append("sequencer voice registers not recorded (format 1): start and pitch not compared")
    for c in sorted(doc["calls"], key=lambda c: c["seq"]):
        if c["from"] == "game" and c["fn"] == "SsIsEos":
            ours, want = results.get(c["seq"]), (c["v0"] & 0xFFFF) != 0
            if ours is None or (ours != 0) != want:
                diffs.append(bank_diff("eos", f"call #{c['seq']} SsIsEos{tuple(x & 0xFFFF for x in c['args'][:2])}: "
                                                         f"native {ours}, recorded {int(want)}"))
    native_ends = collections.defaultdict(list)
    for p in trace["plays"]:
        if p[0] == "eos":
            native_ends[(p[2], p[3])].append(p[1])
    for acc, sq, after, by, seq in eos_transitions(doc):
        ident = f"end {acc} {sq} by call {seq}"
        if not any(after < t <= by for t in native_ends.get((acc, sq), [])):
            diffs.append(bank_diff("eos", f"{ident}: recorded in ticks ({after}, {by}], native "
                          f"{', '.join(map(str, native_ends.get((acc, sq), []))) or 'never'}"))
    notes.append(f"natural ends recorded: {len(eos_transitions(doc))}")
    return diffs, notes


def judge_bank(stem, diffs, back, diagnostic):
    """(lines, acknowledged count, unexpected count) for one recording's bank differences against its `bank` entries; with
    `diagnostic` the unexpected ones are INFO lines and count 0."""
    lines, n_ack, n_bad = [], 0, 0
    entries = back.get(stem, {})
    for kind in BANK_KINDS:
        ds = [d for d in diffs if d[0] == kind]
        e, dig = entries.get(kind), bank_digest(d[1] for d in ds)
        if e is not None and ds and e["count"] == len(ds) and e["digest"] == dig:
            n_ack += len(ds)
            lines.append(f"ACK    bank {stem} {kind}: {len(ds)} difference(s) [{e['reason'].split(';')[0]}]")
            continue
        if e is not None and not ds:
            lines.append(f"note:  bank {stem} {kind} is in the acknowledged list but no longer differs: remove the entry")
            continue
        if not ds:
            continue
        why = f" (listed as {e['count']} digest {e['digest']})" if e is not None else ""
        tag = "INFO  " if diagnostic else "DIFF  "
        n_bad += 0 if diagnostic else len(ds)
        lines.append(f"{tag} bank {stem} {kind}: {len(ds)} difference(s), digest {dig}{why}")
        lines += [f"  {d[2]}" for d in ds]
    return lines, n_ack, n_bad


def bank_evidence(doc, trace):
    """What one bank replay really had to compare: {what: count}, every count must be above 0 under --require-evidence."""
    return {"recorded sequencer key on": len(key_on_events(recorded_ticks(doc))),
            "native sequencer key on": len(key_on_events(trace["ticks"])),
            "recorded sequencer voice record": len(sequencer_voices(doc)),
            "native sequencer voice record": len(trace["voices"]),
            "recorded natural end": len(eos_transitions(doc)),
            "native EOS": sum(1 for p in trace["plays"] if p[0] == "eos")}


def evidence_problems(stems, returns, banks):
    """What --require-evidence misses, per recording: returns {stem: compared returns}, banks {stem: bank_evidence} (replayed ones only)."""
    out = []
    for stem in stems:
        if not returns.get(stem):
            out.append(f"{stem}: no return compared")
        if stem not in banks:
            out.append(f"{stem}: no bank replay")
            continue
        out += [f"{stem}: no {what}" for what, n in banks[stem].items() if not n]
    return out


def unavailable(args, reason):
    """An absent local prerequisite: a SKIP (exit 0) for the optional smoke, a failure under --require-evidence."""
    if args.require_evidence:
        print(f"pc-libsnd: FAIL (required evidence missing: {reason})")
        return 1
    print(f"pc-libsnd: SKIP ({reason})")
    return 0


def bank_pass(out, program, docs, log, names, back=None, diagnostic=False, evidence=None):
    """The bank replay of every recording that has one, judged (bank_diffs, judge_bank): returns (lines, acknowledged count,
    unexpected count); the program's own exit 1 (an expectation differs) is a result, not a setup error. `evidence`, a dict, receives
    {stem: bank_evidence} of each recording really replayed."""
    back = back or {}
    result = [[], 0, 0]
    built = {}
    for j, doc, _ in docs:
        files, why = bank_files(doc)
        if files is None:
            print(f"bank replay {stem_of(j)}: skipped ({why})")
            continue
        built[j] = (doc, files)
    if not built:
        return result
    bank = out / "bank"
    bank.mkdir(exist_ok=True)
    written = {}
    for doc, files in built.values():
        for name, data in files.items():
            if written.get(name, data) != data:
                raise SetupError(f"two different files would be bank/{name}")
            if name not in written:
                write_new_bytes(bank / name, data)
                written[name] = data
    for j, (doc, files) in built.items():
        b_in, b_out, b_trace = (out / n for n in names[j][2:])
        write_new(b_in, bank_text(doc, files))
        prepare_output(b_out)
        prepare_output(b_trace)
        try:
            r = subprocess.run(["nice", "-n", "10", str(program), "--replay", str(b_in), str(b_out), "--bank", str(bank),
                                "--trace", str(b_trace)], capture_output=True, text=True, timeout=TIMEOUT)
        except subprocess.TimeoutExpired:
            raise SetupError(f"the bank replay of {stem_of(j)} timed out after {TIMEOUT} s")
        log.write(f"== bank replay {stem_of(j)}: exit {r.returncode}\n{r.stdout}{r.stderr}")
        if r.returncode not in (0, 1):
            raise SetupError(f"the bank replay of {stem_of(j)} exits {r.returncode}: "
                             f"{cd_check.last_line(r.stdout) or cd_check.last_line(r.stderr)}")
        trace = parse_trace(b_trace.read_text())
        if trace["summary"] is None:
            raise SetupError(f"the bank replay of {stem_of(j)} wrote no summary line to its trace")
        if evidence is not None:
            evidence[stem_of(j)] = bank_evidence(doc, trace)
        lines = bank_report(doc, trace)
        print(f"bank replay {stem_of(j)}: {cd_check.last_line(r.stdout)}")
        for ln in lines:
            log.write(f"bank {stem_of(j)}: {ln}\n")
        for ln in [ln for ln in lines if not ln.startswith("  ")]:
            print(f"bank replay {stem_of(j)}: {ln}")
        diffs, notes = bank_diffs(doc, trace, parse_results(b_out.read_text()))
        for ln in notes:
            print(f"bank replay {stem_of(j)}: {ln}")
        jl, a, b = judge_bank(stem_of(j), diffs, back, diagnostic)
        for ln in jl:
            log.write(ln + "\n")
            if not ln.startswith("  "):
                print(ln)
        result[0] += jl
        result[1] += a
        result[2] += b
    for stem in sorted(set(back) - {stem_of(j) for j in built}):
        result[0].append(f"note:  bank {stem} is in the acknowledged list but no recording of that name was replayed")
        print(result[0][-1])
    return result


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--json", action="append", help="a recording of redux_libsnd.py, repeatable (default: " + ", ".join(DEFAULT_JSON) + ")")
    ap.add_argument("--program", default="build/pc/pc_sndtest")
    ap.add_argument("--out", default="build/pc/libsnd")
    ap.add_argument("--acknowledged", default=str(ACK_FILE), metavar="FILE")
    ap.add_argument("--no-build", action="store_true", help="do not run ninja for the program first")
    ap.add_argument("--bank-diagnostic", action="store_true",
                    help="print the bank replay's unacknowledged differences as INFO lines instead of failing the check")
    ap.add_argument("--require-evidence", action="store_true",
                    help="the D9 S13 acceptance: a missing recording or extract, or a recording with no compared return, no bank replay, "
                         "no key on, no voice record or no EOS fails (exit 1) instead of skipping or passing")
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
    names = {j: (("replay.in", "replay.out") if i == 0 else (f"replay-{stem_of(j)}.in", f"replay-{stem_of(j)}.out")) +
             tuple(f"bank-{stem_of(j)}.{e}" for e in ("in", "out", "trace")) for i, j in enumerate(json_paths)}
    cd_check.preflight(out, ["libsnd_check.log"] + [n for pair in names.values() for n in pair],     # before the first mkdir or subprocess
                       dirs=[("bank", "*.bin")])
    for j in json_paths:                     # absent local prerequisites are a SKIP (exit 0) before any build or replay work
        if not j.exists():
            return unavailable(args, f"{cd_check.label_of(j)} is missing: run tools/pc/redux_libsnd.py, needs make redux")
        if not j.is_file():
            raise SetupError(f"{cd_check.label_of(j)} is not a file")
    acks = load_acknowledged(args.acknowledged)
    back = load_bank_acknowledged(args.acknowledged)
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
    if not dat_dir().is_dir() and any(needs_extract(calls) for _, _, calls in docs):
        return unavailable(args, f"no extracted DAT archives under {cd_check.label_of(dat_dir())}: run make extract; the recordings' "
                                 "SsUtGetVagAddr calls and the bank replay need them")
    out.mkdir(parents=True, exist_ok=True)
    if not args.no_build:
        r = subprocess.run(["nice", "-n", "19", "ninja", "-f", str((program.parent / "build.ninja").relative_to(ROOT)), "-j", str(jobs.PC_JOBS),
                            str(program.relative_to(ROOT))], cwd=ROOT)
        if r.returncode != 0:
            raise SetupError("building the program failed")
    if not program.is_file():
        raise SetupError(f"{cd_check.label_of(program)}: not built")
    all_diffs, compared, ignored, n_calls = [], collections.Counter(), collections.Counter(), 0
    returns, banks = {}, {}
    with cd_check.open_log(out / "libsnd_check.log") as log:
        for j, doc, calls in docs:
            replay_in, replay_out = (out / n for n in names[j][:2])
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
            returns[stem_of(j)] = sum(cmp_.values())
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
        b_lines, b_ack, b_bad = bank_pass(out, program, docs, log, names, back, args.bank_diagnostic, banks)
    n_cmp = sum(compared.values())
    missing = evidence_problems([stem_of(j) for j, _, _ in docs], returns, banks) if args.require_evidence else []
    for ln in missing:
        print(f"EVIDENCE MISSING {ln}")
    if n_bad or b_bad or any(ln.startswith("DIFF") for ln in lines + b_lines):
        print(f"pc-libsnd: FAIL ({n_bad} of {n_cmp} compared returns differ, {n_ack} acknowledged; bank replay {b_bad} "
              f"unexpected difference(s), {b_ack} acknowledged; log {cd_check.label_of(out / 'libsnd_check.log')})")
        return 1
    if missing:
        print(f"pc-libsnd: FAIL (required evidence missing: {len(missing)} item(s), first {missing[0]}; log "
              f"{cd_check.label_of(out / 'libsnd_check.log')})")
        return 1
    if args.require_evidence:
        for stem in returns:
            print(f"required evidence {stem}: {returns[stem]} returns compared, " + ", ".join(f"{what} {n}" for what, n in banks[stem].items()))
    bios = "; ".join(recorded_bios(d) for _, d, _ in docs)
    print(f"pc-libsnd: PASS ({len(docs)} recording(s), {n_calls} game calls replayed, {n_cmp} returns compared, {sum(ignored.values())} "
          f"ignored, {n_cmp - n_ack} equal, {n_ack} acknowledged; bank replay {b_ack} acknowledged difference(s); Redux's "
          f"recording: {bios})")
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""The live game against the Redux capture over the game-over jingle (D9 S13; docs/pc-port.md, "Game-over jingle").

    .venv/bin/python tools/pc/libsnd_live.py LOG JSON [--before N] [--after N] [--require-evidence]

LOG is the stderr of `pc_game --trace-sound --audio-wav ...` (the `snd call`, `snd key` and `snd voice` lines; local, gitignored),
JSON the Redux capture `tools/pc/redux_libsnd.py` wrote (build/pc/libsnd-gover.json). Both are put on one clock: frame 0 is the
game's `SsSepOpen(0x8013B000, 4, 1)` on each side (the playback start). Compared over [-before, +after] frames:

- the game's own calls (Redux `from: game`, the live `in=0` lines; the sequencer's own calls are the library's): the per-function
  counts, the order (a diff of (frame, function)) and the arguments within each function's arity;
- the sequencer's ticks from 0 to the EOS: the live key lines (`in=1`) ORed per vblank against the capture's tick SpuSetKey pairs,
  with libsnd_check.aligned_key_ons (the n-th key on against the n-th);
- the key-on voice records, grouped by frame (one tick's key ons), the n-th group against the n-th: the voice set (a difference
  tagged A when one side keys a voice it still holds on, else B), the start addresses and pitches as multisets, the ADSR.

Each difference is printed with the rule that explains it (see RULES). Counts, frames, voices, SPU RAM addresses and register values
only; nothing of the game. Exit 0 (a report, not a gate), 2 a setup error.

`--require-evidence` (the S13 acceptance; the log then also needs `--trace-state` for its `seq 0/0 playing` lines) makes the same report a
check that the comparison was not empty: after the report, one `required evidence:` line with the counts and a last line
`libsnd-live: evidence PASS (...)` (exit 0) or `libsnd-live: evidence FAIL (missing: ...)` (exit 1). It fails with no game call compared
besides the anchor itself, no sequencer key on on either side, no key-on voice record on either side, no Redux EOS after the anchor, or no
live `seq 0/0 playing 0` after the anchor. It checks that the evidence exists; the differences stay the report's, with their rules.
"""
import argparse
import collections
import difflib
import itertools
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/pc"))
import libsnd_check as lc  # noqa: E402
import redux_frame  # noqa: E402

SEP_ADDR, SEP_VAB, SEP_COUNT = 0x8013B000, 4, 1
# the arguments each call really takes (the rest of a recorded slot is a raw register on Redux, 0 on the PC)
ARITY = {"SsSepOpen": 3, "SsSepPlay": 4, "SsSepClose": 1, "SsIsEos": 2, "SsSetMVol": 2, "SsSetStereo": 0, "SsVabClose": 1,
         "SsVabOpenHeadSticky": 3, "SpuSetKey": 2, "SsVabTransBodyPartly": 3, "SsVabTransCompleted": 1, "SpuGetKeyStatus": 1,
         "SpuSetKeyOnWithAttr": 0, "SsUtGetVagAddr": 2, "func_80070694": 4, "_SsSndPlay_8007013c": 2, "SsUtKeyOffV": 1}
# _SsSndPlay_8007013c(access, sequence) stops that sequence (src/pc/psyq/libsnd_seq.c); SpuSetKeyOnWithAttr's one argument is a pointer:
# --bgm compares its effective key on instead (the voice mask keyed and the voices' registers, se_attr)
# pointer arguments: the PC records 0, Redux the address
POINTERS = {("SsVabOpenHeadSticky", 0), ("SsVabTransBodyPartly", 0), ("SpuSetKeyOnWithAttr", 0)}
RULES = {
    "T": "frame stamp: the live line is stamped at the vblank the tick runs in, Redux at the frame its probe sees the write",
    "SE": "gameplay before the game-over (SE key ons and key status polls depend on the run)",
    "slot": "a recorded slot past the call's arity or a pointer (PC 0, Redux the raw register)",
    "P": "pitch: the sequencer's pitch for the 0x6A180 sample (the tone's fine; resolved in m7-sndalloc2-r1)",
    "K": "the key off of the reserved voices (0x7FFF) in the tick after a stop, close or end of score (resolved in "
         "m7-sndalloc2-r1: native emits it too, docs/sound-d9-alloc.md)",
    "A": "a stolen voice that differs (R<v>: Redux, L<v>: live; rule A, resolved in m7-sndalloc2-r1: the lowest envelope, "
         "then the older key on, then the lower index, docs/sound-d9-alloc.md; a live one left is a tie reached at another "
         "render phase)",
    "B": "another choice among free or releasing voices on the run's own release state, after an earlier different "
         "choice and on the voices it left different (no rule of its own: it follows rule A; --bgm: a move that touches no voice "
         "whose state differed is not B)",
    "R": "a pitch one step apart on the same sample (the floored step table; resolved in m7-sndalloc2-r1)",
    "L": "bank transfer pacing: a SsVabTransBodyPartly/SsVabTransCompleted pair at another frame, same totals",
    "E": "--bgm: a voice difference of its own cause (from the same state, or on voices an earlier difference does not reach) "
         "that config/pc_libsnd_bgm_voices.yaml lists exactly (docs/sound-d9-alloc.md, \"R5 and S21\": Redux's ENVX ignores a "
         "code-1 sample end, group 9's class)",
}


class SetupError(Exception):
    pass


CALL = re.compile(r"snd call vblank=(\d+) tick=(\d+) in=([01]) (\S+)((?: -?\d+)*)")
KEY = re.compile(r"snd key vblank=(\d+) tick=(\d+) in=([01]) (on|off) mask=0x([0-9a-f]+)")
VOICE = re.compile(r"snd voice vblank=(\d+) tick=(\d+) v=(\d+) start=0x([0-9a-f]+) pitch=0x([0-9a-f]+) adsr1=0x([0-9a-f]+) "
                   r"adsr2=0x([0-9a-f]+) vl=0x([0-9a-f]+) vr=0x([0-9a-f]+)")
ENDED = re.compile(r"seq 0/0 playing 0 at .*\bvblank=(\d+)")       # --trace-state: SsIsEos(0, 0) turned to 0


def read_log(path):
    """The live log's calls, keys and key-on voice records (each with `line`, its line number: the log's order) and the EOS vblanks."""
    calls, keys, voices, ended = [], [], [], []
    for n, line in enumerate(open(path, errors="replace")):
        m = CALL.search(line)
        if m:
            calls.append({"frame": int(m[1]), "lib": m[3] == "1", "fn": m[4],
                          "args": [int(x) for x in m[5].split()], "line": n})
            continue
        m = KEY.search(line)
        if m:
            keys.append({"frame": int(m[1]), "tick": int(m[2]), "lib": m[3] == "1", "on": m[4] == "on", "mask": int(m[5], 16),
                         "line": n})
            continue
        m = VOICE.search(line)
        if m:
            voices.append({"frame": int(m[1]), "voice": int(m[3]), "addr": int(m[4], 16), "pitch": int(m[5], 16),
                           "adsr1": int(m[6], 16), "adsr2": int(m[7], 16), "vl": int(m[8], 16), "vr": int(m[9], 16), "line": n})
            continue
        m = ENDED.search(line)
        if m:
            ended.append(int(m[1]))
    if not calls:
        raise SetupError(f"{path}: no `snd call` lines (run pc_game with --trace-sound)")
    return calls, keys, voices, ended


def anchor(calls, args_of):
    hits = [c for c in calls if c["fn"] == "SsSepOpen" and (args_of(c) + [0, 0, 0])[:3] == [SEP_ADDR, SEP_VAB, SEP_COUNT]]
    if not hits:
        raise SetupError("no SsSepOpen(0x8013B000, 4, 1) (the game-over score)")
    return hits[-1]["frame"]


def norm(fn, args, n, live=False):
    """The comparable arguments: Redux records the argument registers, the PC stub its scalar arguments (no pointer slot),
    so a live call of a function with a pointer first is shifted one slot right."""
    args = list(args)
    if live and (fn, 0) in POINTERS:
        args = [0] + args[:3]
    out = []
    for i, a in enumerate((args + [0, 0, 0, 0])[:4]):
        out.append(None if i >= ARITY.get(fn, n) or (fn, i) in POINTERS else a & 0xFFFFFFFF)
    return out


def voices_in(masks):
    return sum(bin(m).count("1") for m in masks)


def voice_groups(rv, lv, rt, lt, red0, live0, stamp=-1):
    """The key-on voice records grouped by frame (one tick's key ons), the n-th group against the n-th: (lines, tally, same voice, rows).
    Each group is tagged with the rules that explain its differences (RULES); `stamp` is the live minus Redux frame of an equal tick
    (rule T). A row is (tags, line, same state): same state when, before the group, every voice held the same note on both sides."""
    def groups(recs, base):
        g = collections.OrderedDict()
        for v in recs:
            g.setdefault(v["frame"] - base, []).append(v)
        return list(g.items())

    def states(ticks, f):
        """each voice before the key ons at frame f: on (keyed on, no key off since), rel (keyed off) or free (no key line yet)"""
        st = {}
        for t, offm, onm in ticks:
            if t > f:
                break
            for v in range(24):
                if offm >> v & 1:
                    st[v] = "rel"
                if t < f and onm >> v & 1:
                    st[v] = "on"
        return st

    rg, lg = groups(rv, red0), groups(lv, live0)
    out = [f"  groups: Redux {len(rg)}, live {len(lg)}"]
    tally = collections.Counter()
    same_voice = 0
    rows = []
    rmap, lmap = {}, {}          # voice -> the note it holds: (group, start address, pitch), a note keyed in the same group on both sides
    for i in range(max(len(rg), len(lg))):
        rf, rr = rg[i] if i < len(rg) else (None, [])
        lf, ll = lg[i] if i < len(lg) else (None, [])
        same_state = rmap == lmap
        for recs, m in ((rr, rmap), (ll, lmap)):
            for v in recs:
                m[v["voice"]] = (i, v["addr"], v["pitch"])
        rs_, ls_ = sorted(v["voice"] for v in rr), sorted(v["voice"] for v in ll)
        same_voice += len(set(rs_) & set(ls_))
        tags = []
        if rf is None or lf is None:
            tags.append("unpaired")
        else:
            if lf - rf != stamp:
                tags.append(f"dt{lf - rf:+d}")
            if rs_ != ls_:
                rst, lst = states(rt, rf), states(lt, lf)
                only_r = [v for v in rs_ if v not in ls_]
                only_l = [v for v in ls_ if v not in rs_]
                re_key = [f"R{v}" for v in only_r if rst.get(v) == "on"] + [f"L{v}" for v in only_l if lst.get(v) == "on"]
                tags.append("A(" + ",".join(re_key) + ")" if re_key else "B")
            ra = collections.Counter(v["addr"] for v in rr)
            la = collections.Counter(v["addr"] for v in ll)
            if ra != la:
                tags.append("addr")
            rp = collections.Counter((v["addr"], v["pitch"]) for v in rr)
            lp = collections.Counter((v["addr"], v["pitch"]) for v in ll)
            if ra == la and rp != lp:
                for (ad, pi), n in (rp - lp).items():
                    other = [q for (a2, q) in (lp - rp) if a2 == ad]
                    tags.append("P" if ad == 0x6A180 else
                                "R" if other and abs(other[0] - pi) == 1 else "pitch")
            rad = collections.Counter((v["adsr1"], v["adsr2"]) for v in rr)
            lad = collections.Counter((v["adsr1"], v["adsr2"]) for v in ll)
            if rad != lad:
                tags.append("adsr")
        for t in tags:
            tally[t.split("(")[0]] += 1
        rtxt = f"{rf:+4d} v{','.join(map(str, rs_))}" if rf is not None else "-"
        ltxt = f"{lf:+4d} v{','.join(map(str, ls_))}" if lf is not None else "-"
        addrs = " ".join(f"{v['addr']:05x}/p{v['pitch']:04x}" for v in sorted(rr, key=lambda v: v["voice"]))
        out.append(f"  g{i + 1:<2d} Redux {rtxt:16s} live {ltxt:16s} {'=' if not tags else ' '.join(tags):10s} Redux {addrs}")
        rows.append(([t.split("(")[0] for t in tags], out[-1], same_state))
    return out, tally, same_voice, rows


# ---- D9 S21: the long stage-music run R5 (config/pc_r5_bgm.press; --bgm) ----
BGM_OPEN = (0x8013B000, 4, 2)          # m_op01b.sep (both sequences), the first stage's score; R5 opens it twice
SCORE_VOICES = 0x7FFF                  # SsSetReservedVoice(15): the score's voices 0..14, the direct SEs 15..23
BGM_STAMP = 0                          # live minus Redux phase (frame minus score tick of a key on), both counted from the score's open:
                                       # R5 measures 1 on both sides (Redux's first chord of each play one frame later: rule T); the
                                       # game-over window's -1 norm (rule T) is that anchor's phase, not this one's
SOUND_HZ = 60                          # libsnd's sound ticks a second (one a vblank on NTSC; src/pc/psyq/libsnd_seq.c's SOUND_HZ)
PAUSE_OPEN, PAUSE_CLOSE = 12, 13       # config/pc_r5_bgm.press: the presses that open and close the pause screen (START, START)
PAUSE_TAIL = 30                        # passes after the close's release still counted as the pause's
MIN_SAME_VOICE = 0.65                  # S21: the game-over capture's figure (824 of 1,273 on Redux's voice)
REOPEN_FNS = ("_SsSndPlay_8007013c", "SsSepClose", "SsSepOpen", "SsSepPlay", "SsVabClose", "SsVabOpenHeadSticky")
REWIND = re.compile(r"snd rewind vblank=(\d+) tick=(\d+) acc=(\d+) seq=(\d+) n=(\d+)")
PRESS = re.compile(r"press (\d+) (\S+) (\S+) (down|up) at pass=(\d+) cd=(\d+) since=(\d+) vblank=(\d+)")
IDENTITY = ("addr", "pitch", "adsr1", "adsr2")     # a key-on's note: its sample start, pitch and envelope (the voice it got aside)
SE_REGS = ("voice", "addr", "pitch", "adsr1", "adsr2", "vl", "vr")
VOICE_ACK = "config/pc_libsnd_bgm_voices.yaml"     # the own-cause voice differences of R5 kept on purpose (rule E), exact
TRUSTED = "config/pc_libsnd_bgm_recordings.yaml"   # the recordings made before the JSON bound frame.log: (JSON, frame.log) sha256 pairs


def read_extras(path):
    """The live log's `snd rewind` lines [(tick, acc, seq, n)] and press events [{k, spec, what, pass}]."""
    rewinds, presses = [], []
    for line in open(path, errors="replace"):
        m = REWIND.search(line)
        if m:
            rewinds.append((int(m[2]), int(m[3]), int(m[4]), int(m[5])))
            continue
        m = PRESS.search(line)
        if m:
            presses.append({"k": int(m[1]), "spec": m[2], "what": m[4], "pass": int(m[5])})
    return rewinds, presses


def pass_starts(calls):
    """{pass: index in `calls` of its SsSetMVol}: the game calls SsSetMVol once a pass (Sound_mixer_step), so the n-th falls in pass n,
    on both sides (the PC's `press` lines and the frame probe's `pass=` count the same tops)."""
    out, n = {}, 0
    for i, c in enumerate(calls):
        if c["fn"] == "SsSetMVol":
            n += 1
            out[n] = i
    return out


def press_pass(events, k, what):
    hits = [e["pass"] for e in events if e["k"] == k and e["what"] == what]
    if len(hits) != 1:
        raise SetupError(f"press {k} {what}: {len(hits)} events (the R5 route, config/pc_r5_bgm.press, has presses {PAUSE_OPEN} and "
                         f"{PAUSE_CLOSE} for the pause)")
    return hits[0]


def first_after(calls, fn, frame):
    return next((c["frame"] for c in calls if c["fn"] == fn and c["frame"] > frame), None)


def load_trusted(path):
    """{(JSON sha256, frame.log sha256)} of TRUSTED: one `- json SHA frame SHA` line per pair."""
    out = set()
    p = ROOT / path
    if not p.is_file():
        return out
    for n, line in enumerate(p.read_text().splitlines(), 1):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        m = re.fullmatch(r"- json ([0-9a-f]{64}) frame ([0-9a-f]{64})", line)
        if not m:
            raise SetupError(f"{path}:{n}: not `- json SHA256 frame SHA256`")
        out.add((m[1], m[2]))
    return out


def redux_presses(doc, json_path, rgame):
    """Redux's press events, from the recording itself. A recording made since m7-sndbgm1 r2 carries them (`frame_log`: the validated
    frame-probe log's sha256 and presses, published with the JSON by tools/pc/redux_libsnd.py); frame.log beside it must then be that
    log. An older recording has only frame.log: it is taken only when TRUSTED names the pair (the sha256 of the JSON and of frame.log),
    and then its press events must still sit on the recording's own pass clock (the frame the probe stamped pass n with lies from the
    (n-1)-th SsSetMVol's frame to the n-th's: the game calls it once a pass) with its endpoint the pass after the recording's last."""
    import hashlib
    frame_log = Path(json_path).with_name("frame.log")
    bound = doc.get("frame_log")
    if bound is not None:
        if frame_log.exists():
            got = hashlib.sha256(frame_log.read_bytes()).hexdigest()
            if got != bound.get("sha256"):
                raise SetupError(f"{frame_log} is not the frame-probe log recorded with {json_path} (sha256 {got[:16]}, the recording "
                                 f"names {str(bound.get('sha256'))[:16]}): another run's; record again")
        return [{"k": p["k"], "what": p["what"], "pass": p["pass"]} for p in bound["presses"]]
    data = frame_log.read_bytes()
    pair = (hashlib.sha256(Path(json_path).read_bytes()).hexdigest(), hashlib.sha256(data).hexdigest())
    if pair not in load_trusted(TRUSTED):
        raise SetupError(f"{json_path} binds no frame-probe log (recorded before m7-sndbgm1 r2) and {TRUSTED} does not name it with "
                         f"{frame_log} (sha256 {pair[0][:16]} and {pair[1][:16]}): record again")
    text = data.decode(errors="replace")
    parsed = redux_frame.parse_log(text)
    starts = pass_starts(rgame)
    clock = {n: rgame[i]["frame"] for n, i in starts.items()}
    stamped = [(f"press {p['k']} {p['what']}", p["pass"], p["frame"]) for p in parsed["presses"]]
    off = [(what, n, f) for what, n, f in stamped if n not in clock or not clock.get(n - 1, -1) <= f <= clock[n]]
    last = max(clock, default=0)
    ends = [m["pass"] for m in parsed["moments"]]
    if not stamped or off or ends != [last + 1]:
        what, n, f = off[0] if off else ("no press", 0, 0) if not stamped else ("the endpoint", ends, None)
        raise SetupError(f"{frame_log} does not belong to {json_path}: {what} at pass {n} frame {f}, the recording's pass "
                         + (f"{n - 1}..{n} SsSetMVol at frames {clock.get(n - 1)}..{clock.get(n)}" if isinstance(n, int) else
                            f"clock ends at pass {last}") + f" ({len(off)} of {len(stamped)} presses off it); record again")
    return parsed["presses"]


def sep_sequences(body):
    """[(resolution, tempo, rhythm, data)] of a SEP score: a 6-byte "pQES" head, then per sequence a 13-byte head (id 2, resolution 2,
    tempo 3, rhythm 2, data length 4; big-endian) and its data (libsnd_check.sep_records' layout)."""
    out, off = [], 6
    while off + 13 <= len(body):
        h = body[off:off + 13]
        n = int.from_bytes(h[9:13], "big")
        out.append((int.from_bytes(h[2:4], "big"), int.from_bytes(h[4:7], "big"), bytes(h[7:9]), bytes(body[off + 13:off + 13 + n])))
        off += 13 + n
    if not out or off != len(body):
        raise SetupError("the score is not a SEP (its records do not end at its end)")
    return out


def score_schedule(body, seq, limit):
    """The played sequence's timetable in score ticks (sound ticks counted from the play; an event of delta 0 at the start falls on
    tick 1): (Counter {tick: note ons of velocity > 0}, [the ticks of the CC99 30 loop ends that rewind]), up to tick `limit`.

    An event's tick is ceil(the summed delta x tempo x SOUND_HZ / (resolution x 10^6)), at least 1, libsnd's tick budget (a tempo event
    sets the tempo of the deltas after it). The loop (libsnd's documented marks): CC99 20 marks its start, a CC6 after it sets the count
    (127: forever) and moves the start after itself, CC99 30 goes back to the start while the count lasts; the end of track ends the
    timetable. Read from the score's bytes in the public SEQ form (seq_build.parse); bgm() accepts it only after every key-on group
    of Redux's in the window falls on it, so the loop ends it yields are Redux's own boundaries."""
    import seq_build
    recs = sep_sequences(body)
    if not 0 <= seq < len(recs):
        raise SetupError(f"the score has {len(recs)} sequence(s), the play names sequence {seq}")
    res, tempo, rhythm, data = recs[seq]
    try:
        events = seq_build.parse(seq_build.MAGIC + (1).to_bytes(4, "big") + res.to_bytes(2, "big") + tempo.to_bytes(3, "big") + rhythm
                                 + data).events
    except ValueError as e:
        raise SetupError(f"the score's sequence {seq}: {e}") from None
    if not res or not tempo:
        raise SetupError(f"the score's sequence {seq}: resolution {res}, tempo {tempo}")
    ons, loop_ends = collections.Counter(), []
    i, wait, loop, left, nrpn, steps, budget = 0, 0, None, 0, {}, 0, res * 10 ** 6
    while i < len(events):
        e = events[i]
        steps += 1
        if steps > 50_000_000:
            raise SetupError(f"the score's sequence {seq}: no time passes in its loop")
        wait += e.delta * tempo * SOUND_HZ
        t = max(1, -(-wait // budget))
        if t > limit:
            break
        i += 1
        if e.kind == "tempo":
            tempo = e.a
        elif e.kind == "note_on" and e.b:
            ons[t] += 1
        elif e.kind == "control" and e.a == 99:
            nrpn[e.channel] = e.b
            if e.b == 20:
                loop, left = i, 0
            elif e.b == 30 and loop is not None and left:
                left -= left != 127
                loop_ends.append(t)
                i = loop
        elif e.kind == "control" and e.a == 6 and nrpn.get(e.channel) == 20 and loop is not None:
            left, loop = e.b, i
        elif e.kind == "end":
            break
    return ons, loop_ends


def score_bytes(open_args):
    """The bytes of the score SsSepOpen opened (the local extract; libsnd_check.KNOWN_SCORES); tests replace this function."""
    try:
        body = lc.score_payload(*open_args)
    except OSError as e:
        raise SetupError(f"the score of SsSepOpen(0x{open_args[0]:x}, {open_args[1]}, {open_args[2]}) is not readable ({e}; make "
                         "extract)") from None
    if body is None:
        raise SetupError(f"SsSepOpen(0x{open_args[0]:x}, {open_args[1]}, {open_args[2]}) is no known score")
    return body


def phase(frames, ticks, end, late_first_ok):
    """A side's key-on group frames (from its open, sorted) against the score's note-on ticks (sorted), the n-th against the n-th:
    (c, off, late) with c the most common frame minus tick, `off` every group that is not on tick + c ([(n, frame, wanted frame)],
    None where one side has no n-th), `late` when the first group is one frame later (rule T, allowed with late_first_ok)."""
    n = min(len(frames), len(ticks))
    if not n:
        return None, [(0, frames[0] if frames else None, None)] if frames or ticks else [], False
    c = collections.Counter(f - t for f, t in zip(frames, ticks)).most_common(1)[0][0]
    want = [t + c for t in ticks if t + c <= end]
    late = bool(late_first_ok and frames and want and frames[0] == want[0] + 1)
    off = [(j, frames[j] if j < len(frames) else None, want[j] if j < len(want) else None)
           for j in range(max(len(frames), len(want)))
           if (frames[j] if j < len(frames) else None) != (want[j] if j < len(want) else None) and not (j == 0 and late)]
    return c, off, late


def match_rewinds(expected, marks):
    """Each expected loop end (score ticks) against the live markers [(score tick, n, acc, seq, index)], one to one: equal ticks first, the
    rest paired in order (displaced), what is left over missing or extra. Returns [(expected or None, mark or None)]."""
    left = sorted(marks)
    out = []
    rest = []
    for t in sorted(expected):
        hit = next((m for m in left if m[0] == t), None)
        if hit is None:
            rest.append(t)
        else:
            left.remove(hit)
            out.append((t, hit))
    for k in range(max(len(rest), len(left))):
        out.append((rest[k] if k < len(rest) else None, left[k] if k < len(left) else None))
    return sorted(out, key=lambda p: p[0] if p[0] is not None else p[1][0])


def voice_states(ticks, f):
    """each voice before the key ons at frame f: on (keyed on, no key off since), rel (keyed off) or free (no key line yet)"""
    st = {}
    for t, offm, onm in ticks:
        if t > f:
            break
        for v in range(24):
            if offm >> v & 1:
                st[v] = "rel"
            if t < f and onm >> v & 1:
                st[v] = "on"
    return st


def identity(v):
    return tuple(v[k] for k in IDENTITY)


def allocator_states(ticks, c):
    """A side's voice states, advanced one score tick at a time: step(s) applies the key offs of every tick up to score tick s (a
    tick's frame minus the side's phase c; a key off before the key on of its tick) and returns the state map, which the caller
    updates with the group's key ons. A voice keyed on holds ("on", note identity, score tick); a key off turns it into ("rel",
    envelope (ADSR), key-on tick, key-off tick): its note no longer counts, the release it follows does (the allocator weighs it)."""
    st, todo = {}, sorted(ticks)

    def step(s):
        while todo and todo[0][0] - c <= s:
            f, offm, _ = todo.pop(0)
            for v in range(15):
                if offm >> v & 1 and st.get(v, ("free",))[0] == "on":
                    _, ident, s_on = st[v]
                    st[v] = ("rel", ident[2:], s_on, f - c)
        return st
    return step


def voice_moves(rr, ll):
    """The notes of one group that got another voice: [(Redux voice, live voice)], one pair per note keyed on both sides (by
    identity) but on a different voice. A note only one side keys is no move (its tag, addr or pitch, says so)."""
    rby, lby = collections.defaultdict(list), collections.defaultdict(list)
    for v in rr:
        rby[identity(v)].append(v["voice"])
    for v in ll:
        lby[identity(v)].append(v["voice"])
    moves = []
    for ident in sorted(set(rby) & set(lby)):
        rv, lv = collections.Counter(rby[ident]), collections.Counter(lby[ident])
        moves += zip(sorted((rv - lv).elements()), sorted((lv - rv).elements()))
    return moves


def unreached(moves, differ):
    """The moves the prior difference cannot explain. The allocator picks from the voices' states: with every state equal but on
    the voices `differ`, two sides that pick different voices pick at least one of `differ` (the rest rank the same on both). A move
    explained so adds its two voices to the difference for the group's next notes (their order unknown: repeated to a fixpoint)."""
    d, left = set(differ), list(moves)
    while True:
        hit = [m for m in left if m[0] in d or m[1] in d]
        if not hit:
            return left
        for m in hit:
            d.update(m)
            left.remove(m)


def bgm_groups(rside, lside, rt, lt, c_r=0, c_l=0):
    """The key-on groups of one play paired by score tick (rside/lside: {tick: (frame, key-on mask, [voice records], late)}), each
    group's notes matched by identity (start address, pitch, ADSR) and the voice each one got compared. Returns (lines, tally,
    same, rows): same = the key ons whose note is on the same voice on both sides; a row is (tags, line, same state, key, left)
    where same state means every voice was in the same state on both sides before the group (allocator_states: the note it holds,
    or the release it follows, with their ticks), key names the group's assignment (VOICE_ACK) and left the voice moves the voices
    whose state differed cannot explain (unreached; all of them from the same state)."""
    tally = collections.Counter()
    same_total = 0
    rows, lines = [], []
    rstep, lstep = allocator_states(rt, c_r), allocator_states(lt, c_l)
    for s in sorted(set(rside) | set(lside)):
        rf, rmask, rr, late = rside.get(s, (None, 0, [], False))
        lf, lmask, ll, _ = lside.get(s, (None, 0, [], False))
        rmap, lmap = rstep(s), lstep(s)
        differ = {v for v in set(rmap) | set(lmap) if rmap.get(v) != lmap.get(v)}
        same_state = not differ
        tags = []
        if rf is None or lf is None:
            tags.append("unpaired")
        for side, mask, recs in (("R", rmask, rr), ("L", lmask, ll)):
            if (rf if side == "R" else lf) is not None and \
                    (sorted(v["voice"] for v in recs) != [v for v in range(24) if mask >> v & 1]):
                tags.append(f"records({side})")
        if late:
            tags.append("T")
        rp = collections.Counter((identity(v), v["voice"]) for v in rr)
        lp = collections.Counter((identity(v), v["voice"]) for v in ll)
        same = sum((rp & lp).values())
        same_total += same
        if rf is not None and lf is not None:
            ra, la = collections.Counter(v["addr"] for v in rr), collections.Counter(v["addr"] for v in ll)
            if ra != la:
                tags.append("addr")
            rq = collections.Counter((v["addr"], v["pitch"]) for v in rr)
            lq = collections.Counter((v["addr"], v["pitch"]) for v in ll)
            if ra == la and rq != lq:
                for (ad, pi), n in (rq - lq).items():
                    other = [q for (a2, q) in (lq - rq) if a2 == ad]
                    tags.append("P" if ad == 0x6A180 else "R" if other and abs(other[0] - pi) == 1 else "pitch")
            if collections.Counter((v["adsr1"], v["adsr2"]) for v in rr) != collections.Counter((v["adsr1"], v["adsr2"]) for v in ll):
                tags.append("adsr")
            if same < max(len(rr), len(ll)):
                only_r = sorted({v for _, v in (rp - lp)})
                only_l = sorted({v for _, v in (lp - rp)})
                rst, lst = voice_states(rt, rf), voice_states(lt, lf)
                re_key = [f"R{v}" for v in only_r if rst.get(v) == "on"] + [f"L{v}" for v in only_l if lst.get(v) == "on"]
                tags.append("A(" + ",".join(re_key) + ")" if re_key else "B")
        left = unreached(voice_moves(rr, ll), differ)
        for recs, m in ((rr, rmap), (ll, lmap)):
            for v in recs:
                m[v["voice"]] = ("on", identity(v), s)
        base = [t.split("(")[0] for t in tags]
        for t in base:
            tally[t] += 1

        def show(recs):
            return " ".join(f"v{v['voice']}={v['addr']:05x}/p{v['pitch']:04x}" for v in sorted(recs, key=lambda v: v["voice"]))
        rtxt = f"{rf:+6d}" if rf is not None else "     -"
        ltxt = f"{lf:+6d}" if lf is not None else "     -"
        line = (f"  tick {s:+6d} Redux {rtxt} live {ltxt} {' '.join(tags) or '=':12s} Redux {show(rr)}"
                + (f" | live {show(ll)}" if rp != lp else ""))
        lines.append(line)
        key = None                   # the assignment, when both sides key the same notes: each note's voice, notes in identity order
        if sorted(map(identity, rr)) == sorted(map(identity, ll)):
            key = (s, tuple(v["voice"] for v in sorted(rr, key=lambda v: (identity(v), v["voice"]))),
                   tuple(v["voice"] for v in sorted(ll, key=lambda v: (identity(v), v["voice"]))))
        rows.append((base, line, same_state, key, left))
    return lines, tally, same_total, rows


def load_voice_ack(path):
    """{(play, tick, redux voices, live voices)} of VOICE_ACK: one `- play P tick T redux V,V live V,V` line per acknowledged group, the
    tick the score tick and each list the voice of every note of the group, the notes in identity order (start, pitch, ADSR, voice)."""
    out = set()
    p = ROOT / path
    if not p.is_file():
        return out
    for n, line in enumerate(p.read_text().splitlines(), 1):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        m = re.fullmatch(r"- play (\d+) tick (\d+) redux ([\d,]+) live ([\d,]+)", line)
        if not m:
            raise SetupError(f"{path}:{n}: not `- play P tick T redux V[,V...] live V[,V...]`")
        out.add((int(m[1]), int(m[2]), tuple(int(x) for x in m[3].split(",")), tuple(int(x) for x in m[4].split(","))))
    return out


def redux_se_attrs(doc):
    """{seq of a game SpuSetKeyOnWithAttr call: (voice mask, registers)}: the effective key on Redux recorded for it, the library's SE
    SpuSetKey(1, mask) (SEP_RA_SE_ON) before the next game call and the registers of each voice that write keyed (SE_REGS)."""
    keys = doc.get("keys") or []
    by_inner = collections.defaultdict(list)
    for v in doc.get("voices") or []:
        k = keys[v["key"]] if 0 <= v.get("key", -1) < len(keys) else None
        if k and k.get("on") and k.get("inner") is not None:
            by_inner[k["inner"]].append(v)
    out, cur = {}, None
    for c in sorted(doc["calls"], key=lambda c: c["seq"]):
        if c["from"] == "game":
            cur = c["seq"] if c["fn"] == "SpuSetKeyOnWithAttr" else None
            if cur is not None:
                out[cur] = [0, []]
        elif cur is not None and c["fn"] == "SpuSetKey" and c["ra"] == lc.SEP_RA_SE_ON and c["args"][0] == 1:
            out[cur][0] |= c["args"][1] & lc.PC_VOICE_BITS
            out[cur][1] += by_inner.get(c["seq"], [])
    return {s: (m, tuple(sorted(tuple(v[k] for k in SE_REGS) for v in recs))) for s, (m, recs) in out.items()}


def live_se_attrs(calls, keys, voices):
    """{line of a game SpuSetKeyOnWithAttr call: (voice mask, registers)}: the effective key on the live log shows for it, the game's
    key-on lines (in=0) after the call and the voice records after them, up to the next call line."""
    events = sorted([(c["line"], "call", c) for c in calls] + [(k["line"], "key", k) for k in keys] +
                    [(v["line"], "voice", v) for v in voices], key=lambda e: e[0])
    out, cur = {}, None
    for line, kind, x in events:
        if kind == "call":
            cur = line if not x["lib"] and x["fn"] == "SpuSetKeyOnWithAttr" else None
            if cur is not None:
                out[cur] = [0, []]
        elif cur is not None and kind == "key" and not x["lib"] and x["on"]:
            out[cur][0] |= x["mask"]
        elif cur is not None and kind == "voice" and out[cur][0] >> x["voice"] & 1:
            out[cur][1].append(x)
    return {s: (m, tuple(sorted(tuple(v[k] for k in SE_REGS) for v in recs))) for s, (m, recs) in out.items()}


def play_of(game, frame):
    """The arguments of the first SsSepPlay at or after the open's frame (access, sequence, mode, repeats), or None."""
    return next(([x & 0xFFFF for x in (c["args"] + [0] * 4)[:4]] for c in game if c["fn"] == "SsSepPlay" and c["frame"] >= frame), None)


def bgm(a):
    """The R5 comparison; returns the exit status."""
    try:
        calls, keys, voices, _ = read_log(a.log)
        rewinds, lpress = read_extras(a.log)
        doc = json.load(open(a.json))
        rgame = sorted(lc.game_calls(doc), key=lambda c: c["seq"])
        rpress = redux_presses(doc, a.json, rgame)
        acked = load_voice_ack(VOICE_ACK)
    except (OSError, ValueError, KeyError, TypeError, SetupError, lc.SetupError) as e:
        print(f"libsnd-live: setup error: {e}")
        return 2
    try:
        lgame = [c for c in calls if not c["lib"]]
        lopen = [c["frame"] for c in lgame if c["fn"] == "SsSepOpen" and
                 [x & 0xFFFFFFFF for x in (c["args"] + [0] * 3)[:3]] == list(BGM_OPEN)]
        ropen = [c["frame"] for c in rgame if c["fn"] == "SsSepOpen" and [x & 0xFFFFFFFF for x in (c["args"] + [0] * 3)[:3]] == list(BGM_OPEN)]
        if not lopen or not ropen:
            raise SetupError(f"no SsSepOpen(0x{BGM_OPEN[0]:x}, {BGM_OPEN[1]}, {BGM_OPEN[2]}) (the first stage's score) on "
                             f"{'both sides' if not lopen and not ropen else 'the live side' if not lopen else 'Redux'}")
        lp_open, lp_close = press_pass(lpress, PAUSE_OPEN, "down"), press_pass(lpress, PAUSE_CLOSE, "up")
        rp_open, rp_close = press_pass(rpress, PAUSE_OPEN, "down"), press_pass(rpress, PAUSE_CLOSE, "up")
        score = score_bytes(BGM_OPEN)
        stamps = collections.Counter(k["frame"] - k["tick"] for k in keys if k["lib"])
        if len(stamps) > 1:
            raise SetupError(f"the live sequencer key lines' vblank minus tick is not one value: {dict(stamps)}")
        key_lag = next(iter(stamps), 1)    # a tick's sequencer key lines print at the next vblank: a marker's tick + key_lag is its frame
    except (SetupError, lc.SetupError, KeyError, TypeError) as e:
        print(f"libsnd-live: setup error: {e}")
        return 2
    problems = []
    print(f"R5: the score SsSepOpen(0x{BGM_OPEN[0]:x}, {BGM_OPEN[1]}, {BGM_OPEN[2]}) at Redux frames {ropen}, live vblanks {lopen}")
    if len(lopen) != len(ropen):
        problems.append(f"the score opens {len(ropen)} times on Redux, {len(lopen)} live")
    r_last = max(c["frame"] for c in doc["calls"])
    l_last = max([c["frame"] for c in calls] + [k["frame"] for k in keys])
    rticks_all, pend = [], 0
    for c in sorted(doc["calls"], key=lambda c: c["seq"]):
        if c["from"] == "lib" and c["fn"] == "SpuSetKey" and c["ra"] == lc.SEP_RA_TICK_OFF:
            pend = c["args"][1] & SCORE_VOICES
        elif c["from"] == "lib" and c["fn"] == "SpuSetKey" and c["ra"] == lc.SEP_RA_TICK_ON:
            rticks_all.append((c["frame"], pend, c["args"][1] & SCORE_VOICES))
            pend = 0
    total_keys = total_same = 0
    tally_all = collections.Counter()
    expected_all = rewind_ok = 0
    heads_all = loose_all = follows_all = 0
    acked_seen, same_state_new = set(), []
    # every live rewind marker (its frame: the vblank its tick's key lines print at) must be consumed by one play's comparison
    marker_frames = [m + key_lag for m, _, _, _ in rewinds]
    consumed, intervals = set(), []
    for i, (red0, live0) in enumerate(zip(ropen, lopen)):
        play = i + 1
        rstop, lstop = first_after(rgame, "_SsSndPlay_8007013c", red0), first_after(lgame, "_SsSndPlay_8007013c", live0)
        end = min((rstop if rstop is not None else r_last) - red0, (lstop if lstop is not None else l_last) - live0)
        intervals.append((play, live0, lstop if lstop is not None else l_last, end))
        print(f"play {play}: Redux frame {red0}, live vblank {live0} (Redux minus live {red0 - live0}); compared to +{end} "
              f"({'the stop' if rstop is not None and lstop is not None else 'the end of a run'}; {end / 60:.1f} s)")
        rplay, lplay = play_of(rgame, red0), play_of(lgame, live0)
        if rplay is None or lplay is None:
            problems.append(f"play {play}: no SsSepPlay after the open on {'Redux' if rplay is None else 'the live side'}")
            continue
        if rplay != lplay:
            problems.append(f"play {play}: SsSepPlay{tuple(rplay)} on Redux, SsSepPlay{tuple(lplay)} live")
        acc, seq = rplay[0], rplay[1]
        rt = [(f - red0, off, on) for f, off, on in rticks_all if 0 <= f - red0 <= end and (off or on)]
        lm = collections.defaultdict(lambda: [0, 0])
        for k in keys:
            if k["lib"] and 0 <= k["frame"] - live0 <= end:
                lm[k["frame"] - live0][1 if k["on"] else 0] |= k["mask"] & SCORE_VOICES
        lt = [(f, m[0], m[1]) for f, m in sorted(lm.items()) if m[0] or m[1]]
        print(f"  ticks with a score key mask: Redux {len(rt)}, live {len(lt)}")
        for ln in lc.aligned_key_ons(rt, lt):
            print("  " + ln.strip())
        # the score's timetable, accepted only when Redux's key-on groups fall on it (the derived boundaries are then Redux's)
        try:
            ons, ends = score_schedule(score, seq, end + 2)
        except SetupError as e:
            print(f"libsnd-live: setup error: {e}")
            return 2
        ticks = sorted(ons)
        rframes, lframes = [f for f, _, on in rt if on], [f for f, _, on in lt if on]
        c_r, r_off, late = phase(rframes, ticks, end, True)
        c_l, l_off, _ = phase(lframes, ticks, end, False)
        print(f"  the score's sequence {seq} (access {acc}): {sum(1 for t in ticks if c_r is not None and t + c_r <= end)} key-on ticks "
              f"in the window; Redux's {len(rframes)} groups on tick {'+' if (c_r or 0) >= 0 else ''}{c_r} ({len(r_off)} off it"
              f"{'; the first one frame later, rule T' if late else ''}), live's {len(lframes)} on tick "
              f"{'+' if (c_l or 0) >= 0 else ''}{c_l} ({len(l_off)} off it)")
        for side, off in (("Redux", r_off), ("live", l_off)):
            for j, f, w in off[:a.show]:
                print(f"    {side} key-on group #{j + 1}: frame {f if f is not None else 'none'}, the score's tick at "
                      f"{w if w is not None else 'none'}")
            if off:
                problems.append(f"play {play}: {len(off)} {side} key-on group(s) off the score's timetable")
        if c_r is None or c_l is None:
            problems.append(f"play {play}: no score key on to place on the timetable")
            continue
        if c_l - c_r != BGM_STAMP:
            problems.append(f"play {play}: the live key ons {c_l - c_r:+d} frame(s) from Redux's (BGM_STAMP {BGM_STAMP:+d})")
        # the loop rewinds: each loop end of the timetable in the window (Redux's boundary) against the live markers, one to one
        expected = [t for t in ends if 0 < t + c_r <= end]
        marks = [(f - live0 - c_l, n, ma, ms, j) for j, (f, (_, ma, ms, n)) in enumerate(zip(marker_frames, rewinds))
                 if 0 < f - live0 <= end]
        expected_all += len(expected)
        for t, mk in match_rewinds(expected, marks):
            if mk is not None:
                consumed.add(mk[4])
            if mk is not None and (mk[2], mk[3]) != (acc, seq):
                problems.append(f"play {play}: a rewind of access {mk[2]} sequence {mk[3]} (live marker {mk[1]}), not the play's")
            if t is not None and mk is not None and mk[0] == t and (mk[2], mk[3]) == (acc, seq):
                rewind_ok += 1
                verdict = "on Redux's tick (+0)"
            elif t is None:
                verdict = "extra: Redux's timetable has no loop end there"
                problems.append(f"play {play}: live rewind {mk[1]} at score tick {mk[0]} has no loop end on Redux")
            elif mk is None:
                verdict = "missing: no live marker"
                problems.append(f"play {play}: Redux's loop end at score tick {t} has no live rewind")
            else:
                verdict = f"displaced: Redux's tick {mk[0] - t:+d}"
                problems.append(f"play {play}: rewind {mk[1]} (score tick {mk[0]}) not on Redux's tick {t} ({mk[0] - t:+d})")
            print(f"  rewind: Redux's loop end at score tick {t if t is not None else '-'} (frame "
                  f"{t + c_r if t is not None else '-'}), live marker {f'{mk[1]} at score tick {mk[0]}' if mk else '-'}: {verdict}")
        # the key-on groups, paired by score tick, notes matched by identity
        rv = [v for v in doc.get("voices") or [] if 0 <= v["frame"] - red0 <= end and v["voice"] < 15]
        lv = [v for v in voices if 0 <= v["frame"] - live0 <= end and v["voice"] < 15]
        rmasks = {f: on for f, _, on in rt}
        lmasks = {f: on for f, _, on in lt}
        rside, lside = {}, {}
        for side, recs, base, masks, c, first_late in (("R", rv, red0, rmasks, c_r, late), ("L", lv, live0, lmasks, c_l, False)):
            by = collections.defaultdict(list)
            for v in recs:
                by[v["frame"] - base].append(v)
            frames = sorted(set(by) | {f for f, m in masks.items() if m})
            first = min((f for f, m in masks.items() if m), default=None)
            out = rside if side == "R" else lside
            for f in frames:
                lag = c + (1 if first_late and f == first else 0)
                out.setdefault(f - lag, (f, masks.get(f, 0), by.get(f, []), first_late and f == first))
        lines, tally, same, rows = bgm_groups(rside, lside, [(f, o, n) for f, o, n in rt], [(f, o, n) for f, o, n in lt], c_r, c_l)
        tally_all.update(tally)
        total_keys += len(rv)
        total_same += same
        print(f"  key-on voice records (voices 0..14): Redux {len(rv)}, live {len(lv)}; groups: Redux {len(rside)}, live {len(lside)}; "
              f"{same} key ons on Redux's voice; tally: " + (", ".join(f"{k} x{n}" for k, n in sorted(tally.items())) or "none"))
        heads = loose = follows = 0
        for tags, ln, same_state, key, left in rows:
            if any(t in ("A", "B") for t in tags):
                if same_state or left:           # its own cause: listed exactly (rule E) or a failure
                    heads += same_state
                    loose += not same_state
                    ack = (play, *key) if key else None
                    if ack in acked:
                        acked_seen.add(ack)
                    else:
                        same_state_new.append((play, ln, same_state, left))
                else:
                    follows += 1
        heads_all += heads
        loose_all += loose
        follows_all += follows
        print(f"  groups on other voices: {heads + loose + follows}: {heads} from the same state (every voice in the same state on both "
              f"sides: each its own cause, rule E when {VOICE_ACK} lists it), {follows} from a state an earlier choice left different "
              f"and on the voices it left different (rule B's cascade), {loose} on voices the earlier difference does not reach "
              f"(listed like rule E or a failure)")
        shown = collections.Counter()
        for tags, ln, _, _, _ in rows:
            if any(shown[t] < a.show for t in tags):
                shown.update(tags)
                print("  " + ln.strip())
    left = [j for j in range(len(rewinds)) if j not in consumed]
    for j in left[:a.show]:
        f = marker_frames[j]
        inside = next(((p, l0, e) for p, l0, l1, e in intervals if l0 <= f <= l1), None)
        where = (f"in play {inside[0]} at +{f - inside[1]}, outside its compared window (+1..+{inside[2]})" if inside else
                 "outside every live play of the score (" + ", ".join(f"play {p} {l0}..{l1}" for p, l0, l1, _ in intervals) + ")")
        print(f"  live rewind marker {rewinds[j][3]} (tick {rewinds[j][0]}, vblank {f}, access {rewinds[j][1]} sequence {rewinds[j][2]}): {where}")
    if left:
        problems.append(f"{len(left)} live rewind marker(s) not on any play's compared loop ends (first: marker {rewinds[left[0]][3]} at "
                        f"vblank {marker_frames[left[0]]})")
    share = total_same / total_keys if total_keys else 0.0
    print(f"score key ons: Redux {total_keys}, {total_same} with the same note on Redux's voice ({100 * share:.1f} %; at least "
          f"{100 * MIN_SAME_VOICE:.0f} % wanted)")
    if share < MIN_SAME_VOICE:
        problems.append(f"{100 * share:.1f} % of the score key ons on Redux's voice")
    print(f"loop rewinds: {expected_all} on Redux's timetable, {rewind_ok} live on Redux's tick")
    if expected_all < 2:
        problems.append(f"{expected_all} loop rewind(s) compared (R5 needs at least two)")
    unexplained = sorted(k for k in tally_all if k not in RULES)
    print("voice-group differences: " + (", ".join(f"{k} x{n}" for k, n in sorted(tally_all.items())) or "none") +
          (f"; without a rule: {', '.join(unexplained)}" if unexplained else "; each with its rule"))
    if unexplained:
        problems.append("voice-group differences without a rule: " + ", ".join(f"{k} x{tally_all[k]}" for k in unexplained))
    stale = sorted(acked - acked_seen)
    new_same = [x for x in same_state_new if x[2]]
    new_loose = [x for x in same_state_new if not x[2]]
    print(f"groups on other voices from the same state: {heads_all}, on voices an earlier difference does not reach: {loose_all} "
          f"({len(acked_seen)} listed in {VOICE_ACK}, rule E; {len(same_state_new)} not), from a state left different on the voices "
          f"it left different: {follows_all} (B)")
    for play, ln, same_state, left in same_state_new[:a.show]:
        print(f"  not listed: play {play} {ln.strip()}" + ("" if same_state else
              " (moves " + ", ".join(f"R{r}/L{lv}" for r, lv in left) + " touch no voice whose state differed)"))
    if new_same:
        problems.append(f"{len(new_same)} voice difference(s) from the same state not in {VOICE_ACK}")
    if new_loose:
        problems.append(f"{len(new_loose)} voice difference(s) on voices the earlier difference does not reach, not in {VOICE_ACK}")
    if stale:
        problems.append(f"{len(stale)} group(s) of {VOICE_ACK} did not occur (first: play {stale[0][0]} tick {stale[0][1]})")

    # ---- the stage change: the stop, the bank reloads and the score's close and reopen ----
    if len(ropen) >= 2 and len(lopen) >= 2:
        def reopen(game, first, second, live):
            stop = first_after(game, "_SsSndPlay_8007013c", first)
            return [(c["frame"] - second, c["fn"], tuple(norm(c["fn"], c["args"], 4, live=live))) for c in game
                    if c["fn"] in REOPEN_FNS and stop <= c["frame"] <= second]
        rr, ll = reopen(rgame, ropen[0], ropen[1], False), reopen(lgame, lopen[0], lopen[1], True)
        eq = [x[1:] for x in rr] == [x[1:] for x in ll]
        print(f"stage change (from the first stop to the reopen): Redux {len(rr)} calls, live {len(ll)}: "
              f"{'equal in order and arguments' if eq else 'differ'}")
        for x, y in zip(rr, ll):
            print(f"  {x[1]:22s} Redux {x[0]:+6d} live {y[0]:+6d}  {x[2][:ARITY.get(x[1], 4)]}"
                  f"{'' if x[1:] == y[1:] else f'  differs: Redux {x[1:]} live {y[1:]}'}")
        if not eq:
            problems.append("the stage change's score and bank calls differ")
    else:
        problems.append("no reopen of the score to compare")

    # ---- the pause screen: the game's calls from the open's press to the close's release (+PAUSE_TAIL passes) ----
    r_se, l_se = redux_se_attrs(doc), live_se_attrs(calls, keys, voices)

    def pause_calls(game, p0, p1, live):
        starts = pass_starts(game)
        if p0 not in starts or p1 + PAUSE_TAIL not in starts:
            raise SetupError("the run ends inside the pause window")
        return [(c["fn"], ("key on", *(l_se if live else r_se).get(c["line" if live else "seq"], (None, ())))
                 if c["fn"] == "SpuSetKeyOnWithAttr" else tuple(norm(c["fn"], c["args"], 4, live=live)))
                for c in game[starts[p0]:starts[p1 + PAUSE_TAIL]]]
    try:
        rpc, lpc = pause_calls(rgame, rp_open, rp_close, False), pause_calls(lgame, lp_open, lp_close, True)
    except SetupError as e:
        print(f"libsnd-live: setup error: {e}")
        return 2
    rc_, lc_ = collections.Counter(f for f, _ in rpc), collections.Counter(f for f, _ in lpc)
    print(f"pause screen: Redux passes {rp_open}..{rp_close + PAUSE_TAIL} ({len(rpc)} calls), live {lp_open}..{lp_close + PAUSE_TAIL} "
          f"({len(lpc)} calls): {'equal in order and arguments' if rpc == lpc else 'differ'}")
    for fn in sorted(set(rc_) | set(lc_)):
        print(f"  {fn:24s} Redux {rc_[fn]:5d} live {lc_[fn]:5d}{'' if rc_[fn] == lc_[fn] else '   <- differs'}")
    # the SE key ons paired among themselves, in order (a call more or less elsewhere must not pair one with another call)
    for x, y in itertools.zip_longest([x for fn, x in rpc if fn == "SpuSetKeyOnWithAttr"],
                                      [y for fn, y in lpc if fn == "SpuSetKeyOnWithAttr"], fillvalue=("key on", None, ())):
        print(f"  SE key on: Redux mask 0x{x[1] or 0:06x} {list(x[2])}, live mask 0x{y[1] or 0:06x} {list(y[2])} "
              f"({SE_REGS}){'' if x == y else '   <- differs'}")
    if any(fn == "SpuSetKeyOnWithAttr" and not x[1] for fn, x in rpc + lpc):
        problems.append("a pause SE with no effective key on recorded")
    # the evidence of each key on: one voice record for every voice of its mask, on each side (masks alone compare nothing)
    for side, calls_ in (("Redux", rpc), ("live", lpc)):
        short = [(x[1], [r[0] for r in x[2]]) for fn, x in calls_ if fn == "SpuSetKeyOnWithAttr" and x[1] and
                 sorted(r[0] for r in x[2]) != [v for v in range(24) if x[1] >> v & 1]]
        for mask, got in short[:a.show]:
            print(f"  {side} SE key on mask 0x{mask:06x}: voice records for {got or 'no voice'}, not one for each voice of the mask")
        if short:
            problems.append(f"{len(short)} {side} pause SE key on(s) without a voice record for each voice of the mask")
    if rpc != lpc:
        sm = difflib.SequenceMatcher(None, rpc, lpc, autojunk=False)
        for op, i1, i2, j1, j2 in [o for o in sm.get_opcodes() if o[0] != "equal"][:a.show]:
            print(f"  {op}: Redux {rpc[i1:i2][:4]} live {lpc[j1:j2][:4]}")
        problems.append("the pause screen's calls differ")
    print("rules: " + "; ".join(f"{k} = {v}" for k, v in RULES.items()))
    if problems:
        print(f"libsnd-live: bgm FAIL ({'; '.join(problems)})")
        return 1
    print(f"libsnd-live: bgm PASS ({len(ropen)} plays, {rewind_ok} of {expected_all} rewinds on Redux's tick, {total_same} of {total_keys} "
          f"score key ons with the same note on Redux's voice ({100 * share:.1f} %), the stage change and the pause equal)")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("log")
    ap.add_argument("json")
    ap.add_argument("--before", type=int, default=420, help="frames before the playback start (default 420)")
    ap.add_argument("--after", type=int, default=520, help="frames after it (default 520)")
    ap.add_argument("--require-evidence", action="store_true",
                    help="the S13 acceptance: exit 1 unless calls, key ons, voice records and the EOS exist on both sides")
    ap.add_argument("--bgm", action="store_true",
                    help="D9 S21: the R5 stage-music run (config/pc_r5_bgm.press) instead of the game-over jingle: the score's plays, "
                         "loop rewinds against the score's own loop ends, key ons matched by note on the score's timetable, the stage "
                         "change (stop arguments included) and the pause screen (its SE's effective key on); JSON's frame.log must "
                         "sit beside it (bound by the JSON's frame_log); the last line is `libsnd-live: bgm PASS|FAIL`, exit 1 on a "
                         "FAIL (docs/sound-d9-alloc.md, \"R5 and S21\")")
    ap.add_argument("--show", type=int, default=3, help="with --bgm: the differing lines shown per class (default 3)")
    a = ap.parse_args(argv)
    if a.bgm:
        return bgm(a)
    try:
        calls, keys, voices, ended = read_log(a.log)
        doc = json.load(open(a.json))
    except (OSError, ValueError, SetupError) as e:
        print(f"libsnd-live: setup error: {e}")
        return 2
    try:
        live0 = anchor([c for c in calls if not c["lib"]], lambda c: [x & 0xFFFFFFFF for x in c["args"]])
        rgame = lc.game_calls(doc)
        red0 = anchor(rgame, lambda c: list(c["args"]))
    except (SetupError, lc.SetupError, KeyError, TypeError, AttributeError) as e:
        print(f"libsnd-live: setup error: {e}")
        return 2
    print(f"anchor: SsSepOpen(0x8013B000, 4, 1) at Redux frame {red0}, live vblank {live0} (Redux minus live {red0 - live0})")
    lo, hi = -a.before, a.after

    def win(f, base):
        return lo <= f - base <= hi

    # ---- the game's own calls ----
    L = [c for c in calls if not c["lib"] and win(c["frame"], live0)]
    R = [c for c in rgame if win(c["frame"], red0)]
    lc_, rc_ = collections.Counter(c["fn"] for c in L), collections.Counter(c["fn"] for c in R)
    print(f"game calls in [{lo:+d}, {hi:+d}]: Redux {len(R)}, live {len(L)}")
    for fn in sorted(set(lc_) | set(rc_)):
        mark = "" if lc_[fn] == rc_[fn] else "   <- differs"
        print(f"  {fn:24s} Redux {rc_[fn]:4d} live {lc_[fn]:4d}{mark}")
    rs = [(c["frame"] - red0, c["fn"]) for c in R]
    ls = [(c["frame"] - live0, c["fn"]) for c in L]
    sm = difflib.SequenceMatcher(None, rs, ls, autojunk=False)
    eq = sum(b.size for b in sm.get_matching_blocks())
    print(f"order: {eq} of Redux {len(rs)} / live {len(ls)} calls equal in (frame, function); the other runs:")
    first_det = None
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == "equal":
            continue
        fr = [f for f, _ in rs[i1:i2]] + [f for f, _ in ls[j1:j2]]
        fns = {fn for _, fn in rs[i1:i2]} | {fn for _, fn in ls[j1:j2]}
        rule = "SE" if max(fr) < -84 else "L" if fns <= {"SsVabTransBodyPartly", "SsVabTransCompleted"} else "?"
        if rule == "?" and first_det is None:
            first_det = min(fr)
        rf = collections.Counter(fn for _, fn in rs[i1:i2])
        lf = collections.Counter(fn for _, fn in ls[j1:j2])
        print(f"  [{rule}] {op} frames {min(fr):+d}..{max(fr):+d}: Redux {dict(rf)} live {dict(lf)}")
    # arguments, in matched pairs
    bad = collections.Counter()
    slot = 0
    for blk in sm.get_matching_blocks():
        for k in range(blk.size):
            r, l = R[blk.a + k], L[blk.b + k]
            rn, ln = norm(r["fn"], r["args"], 4), norm(l["fn"], l["args"], 4, live=True)
            raw = [x & 0xFFFFFFFF for x in (r["args"] + [0] * 4)[:4]] != [x & 0xFFFFFFFF for x in (l["args"] + [0] * 4)[:4]]
            if rn != ln:
                bad[r["fn"]] += 1
                if bad[r["fn"]] <= 3:
                    print(f"  args differ {r['fn']} at {r['frame'] - red0:+d}: Redux {rn} live {ln}")
            elif raw:
                slot += 1
    print(f"arguments within arity: {eq - sum(bad.values())} of {eq} matched calls equal; {slot} differ only in a slot past "
          f"the arity or a pointer [slot]; differ: {dict(bad) or 'none'}")
    if first_det is not None:
        print(f"  first difference from frame -84 on: {first_det:+d}")

    # ---- the sequencer's ticks over the playback ----
    eos = [e["frame"] for e in doc.get("eos") or [] if e.get("frame", 0) > red0 and not e.get("value", 0)]
    red_end = (eos[0] - red0) if eos else hi
    rt, pend = [], 0
    for c in sorted(doc["calls"], key=lambda c: c["seq"]):
        if c["from"] == "lib" and c["fn"] == "SpuSetKey" and c["ra"] == lc.SEP_RA_TICK_OFF:
            pend = c["args"][1] & lc.PC_VOICE_BITS
        elif c["from"] == "lib" and c["fn"] == "SpuSetKey" and c["ra"] == lc.SEP_RA_TICK_ON:
            if 0 <= c["frame"] - red0 <= red_end:
                rt.append((c["frame"] - red0, pend, c["args"][1] & lc.PC_VOICE_BITS))
            pend = 0
    lm = collections.defaultdict(lambda: [0, 0])
    for k in keys:
        if k["lib"] and 0 <= k["frame"] - live0 <= red_end:
            lm[k["frame"] - live0][1 if k["on"] else 0] |= k["mask"]
    lt = [(f, m[0], m[1]) for f, m in sorted(lm.items())]
    print(f"sequencer ticks 0..{red_end} (Redux EOS frame {eos[0] if eos else '?'}): Redux {sum(1 for t in rt if t[1] or t[2])} "
          f"with a key mask, live {len(lt)}")
    for line in lc.aligned_key_ons(rt, lt):
        print("  " + line.strip())
    roff = [t for t in rt if t[1]]
    loff = [t for t in lt if t[1]]
    print(f"  key offs: Redux {len(roff)} ticks, live {len(loff)}; Redux first {roff[0][0]:+d} mask {roff[0][1]:06x}" if roff else
          "  key offs: Redux none")
    if loff:
        print(f"  live first key off {loff[0][0]:+d} mask {loff[0][1]:06x}")

    # ---- the key-on voice records, per key-on group (one tick's key ons) ----
    rv = [v for v in doc.get("voices") or [] if 0 <= v["frame"] - red0 <= red_end]
    lv = [v for v in voices if 0 <= v["frame"] - live0 <= red_end]
    print(f"key-on voice records 0..{red_end}: Redux {len(rv)}, live {len(lv)}")

    lines, tally, same_voice, _ = voice_groups(rv, lv, rt, lt, red0, live0)
    for ln in lines:
        print(ln)
    print(f"  key ons on the same voice: {same_voice} of Redux {len(rv)} / live {len(lv)}; "
          f"tally: " + (", ".join(f"{k} x{n}" for k, n in sorted(tally.items())) or "none"))
    print("rules: " + "; ".join(f"{k} = {v}" for k, v in RULES.items()))
    if a.require_evidence:
        live_end = [f - live0 for f in ended if f > live0]
        have = {"game call compared besides the anchor": eq - 1,
                "Redux sequencer key on": voices_in(t[2] for t in rt), "live sequencer key on": voices_in(t[2] for t in lt),
                "Redux key-on voice record": len(rv), "live key-on voice record": len(lv),
                "Redux EOS after the anchor": len(eos), "live EOS after the anchor": len(live_end)}
        ends = f"; EOS Redux {red_end:+d}, live {live_end[0]:+d}" if eos and live_end else ""
        print("required evidence: " + ", ".join(f"{what} {max(n, 0)}" for what, n in have.items()) + ends)
        absent = [what for what, n in have.items() if n <= 0]
        if absent:
            print(f"libsnd-live: evidence FAIL (missing: {'; '.join(absent)})")
            return 1
        print(f"libsnd-live: evidence PASS ({eq} game calls compared, {len(rv)} Redux / {len(lv)} live voice records)")
    return 0


if __name__ == "__main__":
    sys.exit(main())

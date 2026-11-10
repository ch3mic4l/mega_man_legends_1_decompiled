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
         "SpuSetKeyOnWithAttr": 0, "SsUtGetVagAddr": 2, "func_80070694": 4, "_SsSndPlay_8007013c": 0, "SsUtKeyOffV": 1}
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
         "choice (no rule of its own: it follows rule A)",
    "R": "a pitch one step apart on the same sample (the floored step table; resolved in m7-sndalloc2-r1)",
    "L": "bank transfer pacing: a SsVabTransBodyPartly/SsVabTransCompleted pair at another frame, same totals",
}


class SetupError(Exception):
    pass


CALL = re.compile(r"snd call vblank=(\d+) tick=(\d+) in=([01]) (\S+)((?: -?\d+)*)")
KEY = re.compile(r"snd key vblank=(\d+) tick=(\d+) in=([01]) (on|off) mask=0x([0-9a-f]+)")
VOICE = re.compile(r"snd voice vblank=(\d+) tick=(\d+) v=(\d+) start=0x([0-9a-f]+) pitch=0x([0-9a-f]+) adsr1=0x([0-9a-f]+) "
                   r"adsr2=0x([0-9a-f]+) vl=0x([0-9a-f]+) vr=0x([0-9a-f]+)")
ENDED = re.compile(r"seq 0/0 playing 0 at .*\bvblank=(\d+)")       # --trace-state: SsIsEos(0, 0) turned to 0


def read_log(path):
    calls, keys, voices, ended = [], [], [], []
    for line in open(path, errors="replace"):
        m = CALL.search(line)
        if m:
            calls.append({"frame": int(m[1]), "lib": m[3] == "1", "fn": m[4],
                          "args": [int(x) for x in m[5].split()]})
            continue
        m = KEY.search(line)
        if m:
            keys.append({"frame": int(m[1]), "lib": m[3] == "1", "on": m[4] == "on", "mask": int(m[5], 16)})
            continue
        m = VOICE.search(line)
        if m:
            voices.append({"frame": int(m[1]), "voice": int(m[3]), "addr": int(m[4], 16), "pitch": int(m[5], 16),
                           "adsr1": int(m[6], 16), "adsr2": int(m[7], 16)})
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
BGM_STAMP = 0                          # live minus Redux frame of one tick's key write, both counted from the score's open: measured on
                                       # R5, 5,052 of 5,056 key ons +0 and each play's first chord -1 (the bank replay's first note, rule T);
                                       # the game-over window's -1 norm (rule T) is that anchor's phase, not this one's
PAUSE_OPEN, PAUSE_CLOSE = 12, 13       # config/pc_r5_bgm.press: the presses that open and close the pause screen (START, START)
PAUSE_TAIL = 30                        # passes after the close's release still counted as the pause's
MIN_SAME_VOICE = 0.65                  # S21: the game-over capture's figure (824 of 1,273 on Redux's voice)
REOPEN_FNS = ("_SsSndPlay_8007013c", "SsSepClose", "SsSepOpen", "SsSepPlay", "SsVabClose", "SsVabOpenHeadSticky")
REWIND = re.compile(r"snd rewind vblank=(\d+) tick=(\d+) acc=(\d+) seq=(\d+) n=(\d+)")
PRESS = re.compile(r"press (\d+) (\S+) (\S+) (down|up) at pass=(\d+) cd=(\d+) since=(\d+) vblank=(\d+)")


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
    """{pass: index in `calls` of its SsSetMVol}: the game calls SsSetMVol once a pass (func_8001AEF0), so the n-th falls in pass n,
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


def bgm(a):
    """The R5 comparison; returns the exit status."""
    try:
        calls, keys, voices, _ = read_log(a.log)
        rewinds, lpress = read_extras(a.log)
        doc = json.load(open(a.json))
        frame_log = Path(a.json).with_name("frame.log")
        rpress = redux_frame.parse_log(frame_log.read_text(errors="replace"))["presses"]
    except (OSError, ValueError, SetupError) as e:
        print(f"libsnd-live: setup error: {e}")
        return 2
    try:
        lgame = [c for c in calls if not c["lib"]]
        rgame = sorted(lc.game_calls(doc), key=lambda c: c["seq"])
        lopen = [c["frame"] for c in lgame if c["fn"] == "SsSepOpen" and
                 [x & 0xFFFFFFFF for x in (c["args"] + [0] * 3)[:3]] == list(BGM_OPEN)]
        ropen = [c["frame"] for c in rgame if c["fn"] == "SsSepOpen" and [x & 0xFFFFFFFF for x in (c["args"] + [0] * 3)[:3]] == list(BGM_OPEN)]
        if not lopen or not ropen:
            raise SetupError(f"no SsSepOpen(0x{BGM_OPEN[0]:x}, {BGM_OPEN[1]}, {BGM_OPEN[2]}) (the first stage's score) on "
                             f"{'both sides' if not lopen and not ropen else 'the live side' if not lopen else 'Redux'}")
        lp_open, lp_close = press_pass(lpress, PAUSE_OPEN, "down"), press_pass(lpress, PAUSE_CLOSE, "up")
        rp_open, rp_close = press_pass(rpress, PAUSE_OPEN, "down"), press_pass(rpress, PAUSE_CLOSE, "up")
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
    total_pairs = total_same = 0
    tally_all = collections.Counter()
    rewinds_checked = 0
    heads_all = follows_all = 0
    for i, (red0, live0) in enumerate(zip(ropen, lopen)):
        rstop, lstop = first_after(rgame, "_SsSndPlay_8007013c", red0), first_after(lgame, "_SsSndPlay_8007013c", live0)
        end = min((rstop if rstop is not None else r_last) - red0, (lstop if lstop is not None else l_last) - live0)
        print(f"play {i + 1}: Redux frame {red0}, live vblank {live0} (Redux minus live {red0 - live0}); compared to +{end} "
              f"({'the stop' if rstop is not None and lstop is not None else 'the end of a run'}; {end / 60:.1f} s)")
        rt = [(f - red0, off, on) for f, off, on in rticks_all if 0 <= f - red0 <= end and (off or on)]
        lm = collections.defaultdict(lambda: [0, 0])
        for k in keys:
            if k["lib"] and 0 <= k["frame"] - live0 <= end:
                lm[k["frame"] - live0 - BGM_STAMP][1 if k["on"] else 0] |= k["mask"] & SCORE_VOICES
        lt = [(f, m[0], m[1]) for f, m in sorted(lm.items()) if m[0] or m[1]]
        print(f"  ticks with a score key mask: Redux {len(rt)}, live {len(lt)} (live frames moved by {-BGM_STAMP:+d}, BGM_STAMP)")
        for ln in lc.aligned_key_ons(rt, lt):
            print("  " + ln.strip())
        pairs = list(zip(lc.key_on_events(rt), lc.key_on_events(lt)))
        same = sum(1 for x, y in pairs if x[1] == y[1])
        total_pairs += len(pairs)
        total_same += same
        n_r, n_l = len(lc.key_on_events(rt)), len(lc.key_on_events(lt))
        if n_r != n_l:
            problems.append(f"play {i + 1}: {n_r} score key ons on Redux, {n_l} live")
        rw = [(t - live0, acc, seq, n) for t, acc, seq, n in rewinds if 0 < t - live0 <= end]
        for ln in lc.rewind_lines(rt, lt, rw):
            print("  " + ln)
        for t, acc, seq, n in rw:
            after = [(x, y) for x, y in pairs if y[0] > t]
            rewinds_checked += 1
            if not after or after[0][0][0] != after[0][1][0]:
                problems.append(f"play {i + 1}: rewind {n} (live tick {t:+d}) not on Redux's tick")
        rv = [v for v in doc.get("voices") or [] if 0 <= v["frame"] - red0 <= end and v["voice"] < 15]
        lv = [v for v in voices if 0 <= v["frame"] - live0 <= end and v["voice"] < 15]
        lines, tally, _, rows = voice_groups(rv, lv, rt, [(f + BGM_STAMP, o, n) for f, o, n in lt], red0, live0,
                                       stamp=BGM_STAMP)
        tally_all.update(tally)
        print(f"  key-on voice records (voices 0..14): Redux {len(rv)}, live {len(lv)}; " + lines[0].strip() + "; tally: " +
              (", ".join(f"{k} x{n}" for k, n in sorted(tally.items())) or "none"))
        heads = follows = 0
        for tags, _, same_state in rows:
            if any(t in ("A", "B", "unpaired") for t in tags):
                heads, follows = heads + same_state, follows + (not same_state)
        heads_all += heads
        follows_all += follows
        print(f"  groups on other voices: {heads + follows}: {heads} from the same state (every voice holding the same note on both sides: "
              f"each its own cause), {follows} from a state an earlier choice left different (rule B's cascade)")
        shown = collections.Counter()
        for tags, ln, _ in rows:
            if any(shown[t] < a.show for t in tags):
                shown.update(tags)
                print("  " + ln.strip())
    share = total_same / total_pairs if total_pairs else 0.0
    print(f"score key ons: {total_pairs} paired, {total_same} on Redux's voice ({100 * share:.1f} %; at least "
          f"{100 * MIN_SAME_VOICE:.0f} % wanted)")
    if share < MIN_SAME_VOICE:
        problems.append(f"{100 * share:.1f} % of the score key ons on Redux's voice")
    if rewinds_checked < 2:
        problems.append(f"{rewinds_checked} loop rewind(s) compared (R5 needs at least two)")
    unexplained = sorted(k for k in tally_all if k not in RULES and not k.startswith("dt"))
    print("voice-group differences: " + (", ".join(f"{k} x{n}" for k, n in sorted(tally_all.items())) or "none") +
          (f"; without a rule: {', '.join(unexplained)}" if unexplained else "; each with its rule"))
    print(f"groups on other voices from the same state: {heads_all} (docs/sound-d9-alloc.md, \"R5 and S21\", attributes them), "
          f"from a state left different: {follows_all} (B)")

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
            print(f"  {x[1]:22s} Redux {x[0]:+6d} live {y[0]:+6d}  {'' if x[1:] == y[1:] else f'differs: Redux {x[2]} live {y[2]}'}")
        if not eq:
            problems.append("the stage change's score and bank calls differ")
    else:
        problems.append("no reopen of the score to compare")

    # ---- the pause screen: the game's calls from the open's press to the close's release (+PAUSE_TAIL passes) ----
    def pause_calls(game, p0, p1, live):
        starts = pass_starts(game)
        if p0 not in starts or p1 + PAUSE_TAIL not in starts:
            raise SetupError("the run ends inside the pause window")
        return [(c["fn"], tuple(norm(c["fn"], c["args"], 4, live=live))) for c in game[starts[p0]:starts[p1 + PAUSE_TAIL]]]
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
    if rpc != lpc:
        sm = difflib.SequenceMatcher(None, rpc, lpc, autojunk=False)
        for op, i1, i2, j1, j2 in [o for o in sm.get_opcodes() if o[0] != "equal"][:a.show]:
            print(f"  {op}: Redux {rpc[i1:i2][:4]} live {lpc[j1:j2][:4]}")
        problems.append("the pause screen's calls differ")
    print("rules: " + "; ".join(f"{k} = {v}" for k, v in RULES.items()))
    if problems:
        print(f"libsnd-live: bgm FAIL ({'; '.join(problems)})")
        return 1
    print(f"libsnd-live: bgm PASS ({len(ropen)} plays, {rewinds_checked} rewinds on Redux's tick, {total_same} of {total_pairs} score key "
          f"ons on Redux's voice ({100 * share:.1f} %), the stage change and the pause equal)")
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
                         "loop rewinds, key ons, the stage change and the pause screen; JSON's frame.log must sit beside it; the last "
                         "line is `libsnd-live: bgm PASS|FAIL`, exit 1 on a FAIL")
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

#!/usr/bin/env python3
"""Run PCSX-Redux with redux/jev_probe.lua: the pad recorder, the press-script replayer and the pipe to an external player (docs/emulator.md,
"Input recording and the Jev player"). The library behind `jev_play.py`; no command line of its own.

`run_probe(...)` boots the disc headless (redux/boot_smoke.lua with MML_SMOKE_NO_INPUT=1, `-interpreter -softgpu`, own process group, `nice -n 10`,
wall-clock timeout: the same rules as redux_frame.py) with the probe in one of its modes, and returns what it logged. In `live` mode two named
pipes in the private scratch directory carry one state line out and one action line back per step; a service thread answers them while the
main thread waits for Redux (smoke.run_group must run on the main thread: it installs the signal guard). Redux does not run on while it waits.

Everything written stays under build/ (an outside or symlinked destination is a SetupError, checked before Redux starts).
"""
import hashlib
import os
import re
import select
import shutil
import sys
import tempfile
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import buildpath  # noqa: E402
import jev_client  # noqa: E402
import pressscript  # noqa: E402
import redux_frame  # noqa: E402
import redux_otmap  # noqa: E402
import smoke  # noqa: E402

SetupError = redux_otmap.SetupError

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
BOOT = ROOT / "redux" / "boot_smoke.lua"
PROBE = ROOT / "redux" / "jev_probe.lua"
WWATCH_LUA = ROOT / "redux" / "jev_wwatch.lua"
BUILD = ROOT / "build"
SCRATCH_PARENT = BUILD / "pc" / "jev-work"
LIVE_FRAMES = 1_000_000          # the smoke's own end of a run is out of the way: the probe ends it
MODES = ("replay", "record", "live")
PRESS_ENV_MAX = 120_000          # one environment string's size Linux allows (131,072 bytes, MAX_ARG_STRLEN), less a margin: the press list
                                 # is longer than that for a long chain, so it travels in a file (press_file; m7-pcplay44)
REDUX_TAIL = 60                  # lines of Redux's output kept in redux.log (smoke.Run.tail)
TERMINATING_JOIN_S = 2.0         # how long a terminating run waits for the player thread


class RunFailed(Exception):
    """The run did not produce a usable log (the message says why); `.log_text` holds whatever the probe wrote."""

    def __init__(self, msg, log_text=""):
        super().__init__(msg)
        self.log_text = log_text


# --- the probe's log ------------------------------------------------------------------------------------------------------

KV_RE = re.compile(r"(\w+)=(-?\d+)")


def parse_state_line(line):
    """{pass, cd, stage, win, x, ...} of an `S ...` line (all integers)."""
    if not line.startswith("S "):
        raise ValueError(f"not a state line: {line!r}")
    out = {k: int(v) for k, v in KV_RE.findall(line)}
    m = RECS_RE.search(line)
    if m:
        # pc_game --jev-recs (m7-segroute60): the lock target and every in-use pool record (src/pc/game/jev_link.h)
        out["lk"] = m.group(1)
        out["recs"] = parse_recs(m.group(2))
    m = SHOTS_RE.search(line)
    if m:
        # m7-segroute62: every in-use record of the two 0x10C pools (the arena boss's shots; src/pc/game/jev_link.c)
        out["shots"] = parse_recs(m.group(1))
    m = PIECES_RE.search(line)
    if m:
        # m7-segroute114: the stage pieces the save would clear once worn down (src/pc/game/jev_link.c, append_pieces)
        out["pieces"] = parse_pieces(m.group(1))
    return out


PIECES_RE = re.compile(r" pieces=(\S+)")


def parse_pieces(text):
    """The items of a `pieces=` value: [{rec, x, z, d}] ('-': none)."""
    if text == "-":
        return []
    out = []
    for item in text.split(","):
        m = re.fullmatch(r"p(\d+):(-?\d+):(-?\d+):(\d+)", item)
        if not m:
            raise ValueError(f"bad pieces item {item!r}")
        out.append(dict(zip(("rec", "x", "z", "d"), (int(v) for v in m.groups()))))
    return out


RECS_RE = re.compile(r" lk=(\S+) recs=(\S+)")
SHOTS_RE = re.compile(r" shots=(\S+)")
RECS_KEYS = ("kind", "life", "x", "y", "z", "mode", "sub", "run")


def parse_recs(text):
    """The items of a `recs=` or `shots=` value: [{pool: 'f'|'b'|'s'|'t', index, kind, life, x, y, z, mode, sub, run}] ('-': none)."""
    if text == "-":
        return []
    out = []
    for item in text.split(","):
        m = re.fullmatch(r"([fbst])(\d+):(-?\d+(?::-?\d+){7})", item)
        if not m:
            raise ValueError(f"bad recs item {item!r}")
        rec = dict(zip(RECS_KEYS, (int(v) for v in m.group(3).split(":"))))
        rec.update(pool=m.group(1), index=int(m.group(2)))
        out.append(rec)
    return out


def parse_probe_log(text):
    """{states: [dict], acts: [(pass, buttons, hold)], pads: [(pass, mask)], presses: [str], errors: [str], end: dict|None, modes: str}.
    A line that is none of the kinds is a ValueError (a probe/parser mismatch must not pass silently)."""
    out = {"states": [], "acts": [], "pads": [], "presses": [], "errors": [], "end": None, "mode": None, "backend": "redux"}
    for n, line in enumerate(text.splitlines(), 1):
        if not line.strip():
            continue
        if line.startswith("S "):
            out["states"].append(parse_state_line(line))
        elif line.startswith("act "):
            m = re.fullmatch(r"act pass=(\d+) buttons=(\S+) hold=(\d+)", line)
            if not m:
                raise ValueError(f"line {n}: bad act line {line!r}")
            out["acts"].append((int(m.group(1)), m.group(2), int(m.group(3))))
        elif line.startswith("pad "):
            m = re.fullmatch(r"pad (\d+) 0x([0-9a-f]{4})", line)
            if not m:
                raise ValueError(f"line {n}: bad pad line {line!r}")
            out["pads"].append((int(m.group(1)), int(m.group(2), 16)))
        elif line.startswith("press "):
            out["presses"].append(line)
        elif line.startswith("error "):
            out["errors"].append(line)
        elif line.startswith("end "):
            d = {k: int(v) for k, v in KV_RE.findall(line)}
            m = re.search(r"reason=(\S+)", line)
            d["reason"] = m.group(1) if m else ""
            out["end"] = d
        elif line.startswith("jev "):
            m = re.search(r"mode=(\w+)", line)
            out["mode"] = m.group(1) if m else None
            m = re.search(r"backend=(\w+)", line)
            out["backend"] = m.group(1) if m else "redux"       # jev_probe.lua writes none; src/pc/game/jev_link.c writes backend=pc
        else:
            raise ValueError(f"line {n}: unknown log line {line!r}")
    return out


STATE_KEYS = ("stage", "win", "x", "y", "z", "yaw", "hp", "gmode", "mode", "msg", "ask", "sel", "txt", "stun", "lock", "fire", "rand_calls", "chapter", "pending_chapter")
# Compare newer observer fields only when both logs contain them (Redux and old PC logs omit them).
OPTIONAL_KEYS = ("chapter", "pending_chapter", "rand_calls", "area", "step", "title", "flag1a", "flag0", "flag4",
                 "flag605", "flag606", "flag608", "flag609", "flag7e1", "flag21", "flag44", "flag53", "flag534", "flag535", "flag536", "flag49", "flag607", "flag2a",
                 "flag44b", "flag563", "flag4c8", "wsel", "flag604", "flag521", "jump", "flag53d", "boat_hp", "boat_max", "zenny_raw", "buster_attack",
                 "buster_energy", "buster_range", "buster_rapid", "part0", "part1", "part2", "flag50b", "flag50d", "flag50f", "hp_max", "flag523", "flag537", "flag538", "flag539", "sp_energy", "flag68", "flag618", "canteen", "canteen_max",
                 "units5", "units6", "wrcut")


RAND_SYMBOL = "rand"


def rand_symbol(symbols):
    """The address of main's `rand` wrapper (the BIOS A(2Fh) call every `jal rand` of main and the overlays goes through), for the call count."""
    for name, addr, _, _ in symbols:
        if name == RAND_SYMBOL:
            return addr
    raise SetupError(f"symbol(s) not in the ELF: {RAND_SYMBOL}")


def state_fields(state):
    """The comparable part of a state dict (what the game's RAM said)."""
    return tuple(state.get(k) for k in STATE_KEYS)


def field_diffs(a, b, keys=STATE_KEYS):
    """[(key, a's value, b's value)] of the keys on which two state dicts (a sample or an end line) differ. The one comparator of the sample
    comparison, the end-state comparison and the cross-check: no field is left out of one of them."""
    return [(k, a.get(k), b.get(k)) for k in keys
            if a.get(k) != b.get(k) and not (k in OPTIONAL_KEYS and (a.get(k) is None or b.get(k) is None))]


def closure_stop(log):
    """True when the log's end line is a closure stub's stop (`pc_missing_func:...` / `pc_missing_lib:...`): the run ended in the middle of a pass."""
    return log["end"] is not None and log["end"].get("reason", "").startswith("pc_missing_")


def compare_trajectories(a, b):
    """[] when the two logs' state lines are the same at every logged pass (all fields), else one text per difference (at most 10). The end
    lines are compared on `pass` and every state field, and, when either run ended at a closure stub, on the stop's identity too."""
    out = []
    sa = {s["pass"]: s for s in a["states"]}
    sb = {s["pass"]: s for s in b["states"]}
    for p in sorted(set(sa) | set(sb)):
        if p not in sa or p not in sb:
            out.append(f"pass {p}: only in the {'first' if p in sa else 'second'} log")
        elif [d for d in field_diffs(sa[p], sb[p], tuple(sorted((set(sa[p]) | set(sb[p])) - {"cd"})))]:
            out.append(f"pass {p}: {sa[p]} vs {sb[p]}")
        if len(out) >= 10:
            break
    ea, eb = a["end"], b["end"]
    if ea is None or eb is None:
        out.append("a log has no end line")
    else:
        for k, x, y in field_diffs(ea, eb, ("pass",) + STATE_KEYS):
            out.append(f"end {k}: {x} vs {y}")
        if (closure_stop(a) or closure_stop(b)) and ea.get("reason") != eb.get("reason"):
            out.append(f"end reason: {ea.get('reason')} vs {eb.get('reason')}")
    return out


WINDOW_ID_MAX = 0xFFF        # a window word above this is not a window id: it is what the BIOS left in RAM (0x80010... on Redux, passes 1-121)


def window_is_boot_residue(pc, other, started):
    """True when a `win` difference is the initial BIOS residue: the PC build has not set the word yet (it is 0 and no earlier sample of its
    run had a window) and Redux's word is not a window id. Once the PC run has shown a window, 0 against anything is a difference."""
    return not started and pc.get("win") == 0 and (other.get("win") or 0) > WINDOW_ID_MAX


def crosscheck(pc, other, text_tolerance=0):
    """The cross-backend comparison (docs/emulator.md, "The PC backend"): `pc` is the PC run's parsed log, `other` the Redux replay of its
    script. They are compared at every pass both logged, up to the earlier of the two end passes (a log that has no end line, a run that
    crashed, reaches as far as its last state line), with the one comparator (`field_diffs`) on every state field except `cd` (the cd counter
    is not the same count on the two backends), the samples and the end state alike, `txt` included. One allowance: `win` while the PC run has
    not set its window word yet and Redux's holds what the BIOS left (`window_is_boot_residue`); after the first window a 0 is a difference.
    The end line is compared only when the PC run ended at its end pass (a run that stopped at a closure stub ends in the middle of a pass,
    which Redux cannot be stopped at).
    `text_tolerance` (bytes, default 0 = strict): a `txt` difference of at most that many bytes is counted and shown, not a difference, and
    the result then says `SAME except text`, never a plain SAME. The message text's parse position follows the print speed, which the two
    backends time a little apart.
    Returns (lines, first): `lines` the report (the first difference with every field that differs at that pass, the first difference outside
    `txt` when the first one is a text difference, the number of lines that differ, the allowed text differences), `first` the pass of the
    first difference or None."""
    sa = {s["pass"]: s for s in pc["states"]}
    sb = {s["pass"]: s for s in other["states"]}
    # a log without an end line (a run that crashed) reaches as far as its last state line
    ends = [log["end"]["pass"] if log["end"] else max((s["pass"] for s in log["states"]), default=0) for log in (pc, other)]
    last = min(ends)
    started = False                        # the PC run has shown a window word
    entries = []                           # (pass, label, diffs): every sample and the end state that differs
    soft = []                              # (pass, bytes): allowed txt differences
    compared, last_same = 0, 0

    def judge(p, label, a, b):
        nonlocal started
        diffs = [d for d in field_diffs(a, b) if not (d[0] == "win" and window_is_boot_residue(a, b, started))]
        if a.get("win"):
            started = True
        for d in list(diffs):
            if d[0] == "txt" and abs((d[1] or 0) - (d[2] or 0)) <= text_tolerance:
                diffs.remove(d)
                soft.append((p, abs((d[1] or 0) - (d[2] or 0))))
        if diffs:
            entries.append((p, label, diffs))
        return not diffs

    for p in sorted(q for q in set(sa) | set(sb) if q <= last):
        if p not in sa or p not in sb:
            entries.append((p, "", [("(line)", "present" if p in sa else "missing", "present" if p in sb else "missing")]))
            continue
        compared += 1
        if judge(p, "", sa[p], sb[p]) and not entries:
            last_same = p
    ea = pc["end"]
    if ea is not None and other["end"] is not None and ea.get("reason") == "end_pass" and ea["pass"] == other["end"]["pass"]:
        judge(ea["pass"], "end state: ", ea, other["end"])

    def text(entry):
        p, label, diffs = entry
        return label + ", ".join(f"{k} PC {x} vs Redux {y}" for k, x, y in diffs)

    lines = []
    if not entries:
        if soft:
            lines.append(f"cross-check: SAME except text to pass {last} ({compared} state lines compared)")
        else:
            lines.append(f"cross-check: SAME to pass {last} ({compared} state lines compared)")
    else:
        lines.append(f"cross-check: DIFFERENT, first at pass {entries[0][0]} (same to pass {last_same}): {text(entries[0])}")
        lines.append(f"cross-check: {len(entries)} of {compared} compared state lines differ")
        if all(k == "txt" for k, _, _ in entries[0][2]):
            rest = next((e for e in entries if any(k != "txt" for k, _, _ in e[2])), None)
            lines.append(f"cross-check: first difference outside txt: {'pass ' + str(rest[0]) + ': ' + text(rest) if rest else 'none'}")
        elif any(k == "rand_calls" for k, _, _ in entries[0][2]):
            # the count of rand() calls differs at the first difference: the two backends have made a different number of draws (a shifted
            # actor-update pass, docs/pc-port.md "Timing"); say whether anything else differs there, and where else first
            others = [k for k, _, _ in entries[0][2] if k != "rand_calls"]
            rest = next((e for e in entries if any(k != "rand_calls" for k, _, _ in e[2])), None)
            lines.append("cross-check: the rand() call count differs" + (" alone" if not others else f" with {', '.join(others)}")
                         + f" at the first difference; first difference outside rand_calls: "
                         + (f"pass {rest[0]}: {text(rest)}" if rest else "none"))
    if soft:
        lines.append(f"cross-check: txt differs by at most {text_tolerance} bytes (--text-tolerance) at {len(soft)} state lines, first at pass "
                     f"{soft[0][0]}, by at most {max(d for _, d in soft)} bytes")
    return lines, (entries[0][0] if entries else None)


# --- running --------------------------------------------------------------------------------------------------------------

class Result:
    """What a run produced: the log text, the parsed log, the end screenshot's SHA-1 and size, the run's wall time and the BIOS line."""

    def __init__(self):
        self.log_text = ""
        self.log = None
        self.end_sha1 = None
        self.end_bytes = 0
        self.seconds = 0.0
        self.message = ""
        self.bios = None
        self.stop_reason = None      # the PC backend: why the run ended (jev_pcrun.run_pc); None on Redux
        self.steps = 0


def checked_dir(path, what):
    p = redux_otmap.under_build(path, what)
    return p


class PipeService(threading.Thread):
    """Answers the probe's state lines. `decide(state_dict) -> "A BUTTONS HOLD" | "Q why"` is called on this thread; an exception in it is
    kept in `.error` and the probe is told to quit."""

    def __init__(self, state_fd, action_fd, decide, stop):
        super().__init__(daemon=True)
        self.state_fd, self.action_fd, self.decide, self.stop = state_fd, action_fd, decide, stop
        self.error = None
        self.steps = 0
        self.buf = b""

    def run(self):
        try:
            while not self.stop.is_set():
                r, _, _ = select.select([self.state_fd], [], [], 0.2)
                if not r:
                    continue
                chunk = os.read(self.state_fd, 4096)
                self.buf += chunk
                while b"\n" in self.buf:
                    line, self.buf = self.buf.split(b"\n", 1)
                    text = line.decode("ascii", "replace")
                    if not text.startswith("S "):
                        continue
                    self.steps += 1
                    try:
                        reply = self.decide(parse_state_line(text))
                    except BaseException as e:      # noqa: BLE001 - the probe must be told, whatever happened
                        self.error = e
                        reply = "Q the player failed"
                    os.write(self.action_fd, (reply.rstrip("\n") + "\n").encode("ascii", "replace"))
        except OSError as e:
            self.error = self.error or e


CARD_BYTES = 131072                     # a raw memory card image (.mcd): 16 blocks of 8 KiB, the size pc_game's --card1 and Redux read


def card_image(path):
    """The bytes of the memory card image `path` (m7-gotitle1: `--card1`, the same card for both backends): a regular file of exactly
    CARD_BYTES; anything else is a SetupError. The caller never writes the file."""
    p = Path(path)
    try:
        if not p.is_file():
            raise SetupError(f"--card1 {path}: not a file")
        data = p.read_bytes()
    except OSError as e:
        raise SetupError(f"--card1 {path}: {e.strerror or e}") from e
    if len(data) != CARD_BYTES:
        raise SetupError(f"--card1 {path}: {len(data)} bytes, a memory card image has {CARD_BYTES}")
    return data


def input_card(path):
    """An explicit input card must exist; callers play a scratch copy, never save to it. The resolved path, after `card_image`'s check
    (one error text for both backends), or None."""
    if path is None:
        return None
    p = Path(path).resolve()
    card_image(p)
    return p


def press_file(work, presses):
    """Write the probe's press text (pressscript.press_env: `MOMENT|BUTTON[+BUTTON...]|HOLD;...`) to `work`/presses.txt for
    jev_probe.lua's MML_JEV_PRESS_FILE and return the path: no environment-string size limit applies to it (m7-pcplay44)."""
    path = Path(work) / "presses.txt"
    path.write_text(pressscript.press_env(presses) + "\n")
    return path


def run_probe(mode, presses, out, *, end_pass=0, from_pass=0, step=6, synth="", decide=None, timeout=900.0, redux=REDUX,
              cue=None, elf=None, exe=None, window=False, wait_s=120, grace=5.0, log=None, watch=None, watch_every=6, watch_from=0, shots=(), wwatch=None, wwatch_from=0, wwatch_max=20000,
              on_log=None, on_stop=None, join_s=40.0, card1=None):
    """One Redux run in `mode` ('replay' | 'record' | 'live'). `presses` = pressscript presses (pass: and cd: moments). `out` = a directory
    under build/ that receives probe.log and redux.log. `decide` is the player (live). Returns a Result; raises SetupError for a setup
    problem and RunFailed for a run that did not end by the probe (the probe's log text is kept in the exception and in `out`).

    `log`: a copy of Redux's output, written into the private scratch directory during the run and published (confined, all or nothing) at
    the end. `on_log(text)` gets the probe's log text as soon as Redux has stopped, whatever happened (a timeout, a signal): the caller can keep
    the partial run. `on_stop()` is called after Redux has stopped and before the player thread is joined (the Jev player cancels its budget
    there), and the thread is waited for up to `join_s` seconds before any descriptor is closed; one that is still inside a query after that
    is a RunFailed (it can send nothing more: its budget is cancelled and its request log closed by the caller afterwards).

    The terminating signals are held from the start of Redux's run to the return (and after it, by the caller's own guard): the join, the
    publication of probe.log / redux.log / `log` (on every path out, a refusal on a non-normal path is a stderr note and never replaces the
    outcome in flight) and the removal of the scratch directory finish, then `smoke.Terminated` is raised.

    `card1`: a memory card image (a raw 128 KiB .mcd, `card_image`) that Redux gets as card 1, as a copy in the scratch directory (the
    file itself is never written); default a blank card."""
    if mode not in MODES:
        raise SetupError(f"mode {mode!r}")
    if mode == "live" and decide is None:
        raise SetupError("live mode needs a player")
    card1 = input_card(card1)
    redux = Path(redux).resolve()
    cue = Path(cue or ROOT / "build" / "us" / "MML.cue").resolve()
    elf = Path(elf or ROOT / "build" / "us" / "main.elf").resolve()
    exe = Path(exe or ROOT / "build" / "us" / "ROCK_NEO.EXE")
    for what, p in (("Redux binary (make redux)", redux), ("disc image cue (make disc)", cue), ("ELF (make)", elf), ("EXE (make)", exe),
                    ("boot script", BOOT), ("probe script", PROBE), ("write-watch module", WWATCH_LUA)):
        if not Path(p).is_file():
            raise SetupError(f"no {what}: {p}")
    card1_bytes = card_image(card1) if card1 else None
    out = redux_otmap.under_build(out, "the output directory")
    final_log = redux_otmap.checked_destination(out / "probe.log", "the probe log")
    final_redux_log = redux_otmap.checked_destination(out / "redux.log", "the Redux log")
    if log:
        log = redux_otmap.checked_destination(log, "--log")
    try:
        out.mkdir(parents=True, exist_ok=True)
        if log:
            log.parent.mkdir(parents=True, exist_ok=True)
        parent = redux_otmap.under_build(SCRATCH_PARENT, "the scratch directory")
        parent.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="mml-jev-", dir=parent))
        if card1_bytes is not None:
            (work / "mc1.mcd").write_bytes(card1_bytes)
    except OSError as e:
        raise SetupError(f"{e.filename or out}: {e.strerror or e}") from e
    res = Result()
    stop = threading.Event()
    service = None
    fds = []
    run = {"r": None, "done": set()}
    probe_log, tee = work / "probe.log", work / "redux-tee.log"

    def read_text(path):
        try:
            return path.read_text() if path.is_file() else None
        except OSError:
            return None

    def publish_logs(strict):
        """probe.log, redux.log and the optional --log, from what the scratch directory holds, through the confined publisher. `strict`
        (the run went to its end): a refusal is a SetupError. Otherwise (a signal, a failure, a join that timed out) the run's own outcome
        is already on its way and a refusal is only a note on stderr: every destination not yet published (`run["done"]` holds the finished
        ones) is tried, none replaces the outcome. A strict call that raised at one destination leaves the later ones to the cleanup's call."""
        r = run["r"]
        items = [(final_log, read_text(probe_log), "the probe log")]
        if r is not None:
            items.append((final_redux_log, "\n".join(r.tail) + "\n", "the Redux log"))
        else:
            lines = (read_text(tee) or "").splitlines()[-REDUX_TAIL:]
            items.append((final_redux_log, "\n".join(lines) + "\n" if lines else None, "the Redux log"))
        if watch:
            items.append((final_log.parent / "watch.txt", read_text(work / "watch.txt"), "the watch dump"))
        if wwatch:
            items.append((final_log.parent / "wwatch.txt", read_text(work / "wwatch.txt"), "the write watch log"))
        for p in shots:
            shot = work / "raw" / f"shot{p}.raw"
            try:
                if shot.is_file():
                    items.append((final_log.parent / shot.name, shot.read_bytes(), "a diagnostic screenshot"))
            except OSError:
                pass
        if log is not None and tee.is_file():
            try:
                items.append((log, tee.read_bytes(), "--log"))
            except OSError:
                pass
        for dest, text, what in items:
            if text is None or dest in run["done"]:
                continue
            try:
                buildpath.publish_confined(dest, text, what, build=BUILD, error=SetupError)
                run["done"].add(dest)
            except (SetupError, OSError) as e:
                if strict:
                    raise
                print(f"jev-run: could not publish {what}: {jev_client.safe_text(e)}", file=sys.stderr)

    # The terminating signals are held for the whole run: run_group has its own guard while Redux runs, this one covers everything after
    # it (the join of the player thread, the publication of the logs, the removal of the scratch directory) and the caller's cleanup
    # that follows the return, so a signal there is recorded and re-raised as `Terminated` once the cleanup is done.
    with smoke.terminate_guard() as guard:
        try:
            try:
                symbols = smoke.elf_symbols(elf)
                smoke_syms = work / "smoke_syms.lua"
                smoke.write_syms(elf, smoke_syms, ranges=smoke.SMOKE_RANGES)
                psyms = redux_frame.probe_syms(symbols, exe)
                jev_syms = work / "jev_syms.lua"
                jev_syms.write_text(smoke.syms_lua({**{k: psyms[k] for k in ("Game_stage", "Main_entry", "Cd_request_finish", "Main_gp", "Loop_top")},
                                                    "Rand": rand_symbol(symbols)}))
                raw_dir = work / "raw"
                raw_dir.mkdir()
                result = work / "result.txt"
                env = dict(os.environ, MML_SMOKE_RESULT=str(result), MML_SMOKE_SYMS=str(smoke_syms), MML_SMOKE_NO_INPUT="1",
                           MML_SMOKE_LIVE_FRAMES=str(LIVE_FRAMES), MML_SMOKE_PROBE=str(PROBE), MML_JEV_LOG=str(probe_log),
                           MML_JEV_OUT=str(raw_dir), MML_JEV_SYMS=str(jev_syms), MML_JEV_MODE=mode, MML_JEV_END_PASS=str(end_pass),
                           MML_JEV_FROM=str(from_pass), MML_JEV_STEP=str(step), MML_JEV_WAIT_S=str(wait_s),
                           # m7-gotitle1: the probe ends the run, so the smoke's LIVE state must not fail when the play leaves the first
                           # stage (a death, GAME OVER and the attract, a Continue into another stage); it keeps its heartbeat check
                           # while the stage is up (redux/boot_smoke.lua). The PC backend has no such limit.
                           MML_SMOKE_LIVE_ANY_WINDOW="1")
                for k in ("MML_SMOKE_SHOTS", "MML_SMOKE_MENU_DWELL", "MML_JEV_PRESS", "MML_JEV_PRESS_FILE", "MML_JEV_SYNTH", "MML_JEV_WATCH", "MML_JEV_WATCH_FROM", "MML_JEV_WWATCH", "MML_JEV_WWATCH_FROM", "MML_JEV_WWATCH_MAX", "MML_JEV_WWATCH_LIB", "MML_JEV_SHOTS", "MML_FRAME_PRESS"):
                    env.pop(k, None)
                if presses:
                    # m7-pcplay44: the list goes in a file of the scratch directory (MML_JEV_PRESS_FILE, read by jev_probe.lua), not in
                    # one environment string, which Linux caps at 131,072 bytes (MAX_ARG_STRLEN: about 4,200 presses)
                    env["MML_JEV_PRESS_FILE"] = str(press_file(work, presses))
                if synth:
                    env["MML_JEV_SYNTH"] = synth
                if watch:
                    env["MML_JEV_WATCH"] = watch
                    env["MML_JEV_WATCH_OUT"] = str(work / "watch.txt")
                    env["MML_JEV_WATCH_EVERY"] = str(watch_every)
                    env["MML_JEV_WATCH_FROM"] = str(watch_from)
                if wwatch:
                    env["MML_JEV_WWATCH"] = wwatch
                    env["MML_JEV_WWATCH_OUT"] = str(work / "wwatch.txt")
                    env["MML_JEV_WWATCH_LIB"] = str(WWATCH_LUA)
                    env["MML_JEV_WWATCH_FROM"] = str(wwatch_from)
                    env["MML_JEV_WWATCH_MAX"] = str(wwatch_max)
                if shots:
                    env["MML_JEV_SHOTS"] = ",".join(str(p) for p in shots)
                if mode == "live":
                    sp, ap = work / "state.fifo", work / "action.fifo"
                    os.mkfifo(sp, 0o600)
                    os.mkfifo(ap, 0o600)
                    sfd = os.open(sp, os.O_RDWR | os.O_NONBLOCK)
                    afd = os.open(ap, os.O_RDWR)
                    fds += [sfd, afd]
                    env["MML_JEV_STATE_FIFO"], env["MML_JEV_ACTION_FIFO"] = str(sp), str(ap)
                    service = PipeService(sfd, afd, decide, stop)
                    service.start()
                if card1 is not None:
                    (work / "mc1.mcd").write_bytes(card1.read_bytes())
                cmd = smoke.redux_command(redux, cue, BOOT, (work / "mc1.mcd", work / "mc2.mcd"))
                if window:
                    cmd.remove("-no-ui")
                else:
                    cmd.insert(cmd.index("-interpreter") + 1, "-softgpu")
                terminating = False
                try:
                    run["r"] = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, grace=grace, log=tee)
                except smoke.Terminated:
                    terminating = True
                    raise
                finally:
                    stop.set()
                    if on_stop:
                        on_stop()
                    if service:
                        # a signal (here or during Redux's run) shortens the wait: the player is cancelled and the process is ending
                        end = time.monotonic() + (min(join_s, TERMINATING_JOIN_S) if terminating else join_s)
                        while service.is_alive() and guard.signum is None and time.monotonic() < end:
                            service.join(timeout=0.1)
                    partial = read_text(probe_log) or ""
                    if on_log:
                        on_log(partial)
                guard.check()
                r = run["r"]
                if service and service.is_alive():
                    raise RunFailed("the player thread did not stop in time", partial)
                res.seconds = r.seconds
                res.bios = r.bios
                text = read_text(result) or ""
                res.log_text = read_text(probe_log) or ""
                raw = raw_dir / "end.raw"
                if raw.is_file():
                    data = raw.read_bytes()
                    res.end_sha1, res.end_bytes = hashlib.sha1(data).hexdigest(), len(data)
                publish_logs(strict=True)
                if r.exception:
                    raise RunFailed(f"Redux reported a CPU exception: {r.exception.strip()}", res.log_text)
                if r.timed_out and not window:
                    raise RunFailed(f"wall-clock timeout of {timeout:g} s ({text.strip() or 'no result'})", res.log_text)
                if service and service.error:
                    raise RunFailed(f"the player failed ({type(service.error).__name__})", res.log_text)
                if not window and ("jev-probe" not in text or r.returncode != 0):
                    raise RunFailed(f"the run did not end by the probe: {text.strip() or 'no result'} (Redux status {r.returncode})",
                                    res.log_text)
                try:
                    res.log = parse_probe_log(res.log_text)
                except ValueError as e:
                    raise RunFailed(f"the probe log is malformed: {e}", res.log_text) from e
                if res.log["errors"]:
                    raise RunFailed("the probe reported errors: " + "; ".join(res.log["errors"][:3]), res.log_text)
                if res.log["end"] is None and not window:
                    raise RunFailed("the probe log has no end line", res.log_text)
                res.message = text.strip()
                res.steps = service.steps if service else 0
            except BaseException:
                # whatever ends the run (a signal, a failed join, a failure, a refusal of the normal publication): every log not yet
                # published is published before the scratch directory goes, and the outcome in flight is the one that propagates
                try:
                    publish_logs(strict=False)
                except BaseException as e:               # noqa: BLE001 - never replaces the outcome
                    print(f"jev-run: could not publish the logs: {jev_client.safe_text(e)}", file=sys.stderr)
                raise
            finally:
                for fd in fds:
                    try:
                        os.close(fd)
                    except OSError:
                        pass
                shutil.rmtree(work, ignore_errors=True)
        except smoke.Terminated:
            raise
        except BaseException:
            guard.check()                      # a signal that arrived during the cleanup outranks the failure
            raise
        guard.check()
    return res

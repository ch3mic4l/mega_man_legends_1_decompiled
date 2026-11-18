#!/usr/bin/env python3
"""Run `pc_game` as the Jev player's game: the PC backend of `jev_play.py` (docs/emulator.md, "The PC backend").

`run_pc(...)` is `jev_run.run_probe(...)` for the PC build: the same arguments where they apply, the same `jev_run.Result` back, the same probe
log (`probe.log`: `jev` / `S` / `act` / `end` / `error` lines, written by src/pc/game/jev_link.c). The preamble presses go to the program as
a `--press-file`; in `live` mode two FIFOs in the private scratch directory carry a state line out and an action line back, answered by
`jev_run.PipeService` on a thread (the game does not run on while it waits); the program runs under `game_run.run` (its own process group,
a wall-clock timeout, the aborting mode of the closure stubs).

How a run ends (`Result.stop_reason`, the text of the log's `end` line, with spaces):
  end_pass                          the top of --end-pass was reached
  player quit: <why> / bad reply / player: <why>     as on the Redux backend
  pc_missing_func: <name> (0x<addr>)    a closure stub fired (`pc_missing_lib` the same): the program aborts, writes its end line from a
                                    SIGABRT handler (reason `abort`) and this module replaces the reason with the stop line's text; this
                                    is the result the PC backend exists for: the next function the PC build needs
Anything else (a timeout, another signal, a setup error of the program, no end line) is a `jev_run.RunFailed`, with the probe log text kept.
"""
import hashlib
import os
import re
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
import game_run  # noqa: E402
import jev_client  # noqa: E402
import jev_run  # noqa: E402
import pressscript  # noqa: E402
import redux_otmap  # noqa: E402
import smoke  # noqa: E402

SetupError = redux_otmap.SetupError
RunFailed = jev_run.RunFailed
PROGRAM = ROOT / "build" / "pc" / "pc_game"
BUILD = ROOT / "build"
SCRATCH_PARENT = BUILD / "pc" / "jev-work"
CARD_NAME = "jev_play"                # the scratch card (game_run.card_args): never written, never the user's
MISSING_RE = re.compile(r"^(pc_missing_(?:func|lib)): (\S+) \((0x[0-9A-Fa-f]+)[,)]", re.M)
END_REASON_RE = re.compile(r"^(end .*? reason=)(\S+)", re.M)
END_PICTURE = "end.png"
SYNTH_RE = re.compile(r"(\d+)\|([A-Z0-9]+(?:\+[A-Z0-9]+)*)\|(\d+)")


def synth_presses(synth):
    """Presses from a `--synth "PASS|BUTTON[+BUTTON]|HOLD;..."` spec (the synthetic pad source of `record`): [{spec, button, hold}]."""
    out = []
    for part in (p.strip() for p in synth.split(";")):
        if not part:
            continue
        m = SYNTH_RE.fullmatch(part)
        if not m:
            raise SetupError(f"--synth: not PASS|BUTTON[+BUTTON]|HOLD: {part!r}")
        try:
            button = pressscript.norm_buttons(m.group(2).split("+"))
        except pressscript.ScriptError as e:
            raise SetupError(f"--synth: {e}") from e
        out.append({"spec": f"pass:{int(m.group(1))}", "button": button, "hold": int(m.group(3))})
    return out


def stop_of(output):
    """(kind, name, address) of the program's stop line, or None."""
    found = MISSING_RE.findall(output)
    return found[-1] if found else None


def stop_reason(stop):
    return f"{stop[0]}: {stop[1]} ({stop[2]})"


def program_args(work, presses, mode, *, end_pass, from_pass, step, wait_s, synth="", window=False, foe=False, foe_sel=None, cd_timing=None,
                 card1=None, recs=False, wrec=None, root=ROOT):
    """The arguments of one run: the disc, a scratch card, the preamble as a press file, the jev options (`foe`: --jev-foe, the HUD enemy's
    life and point on each state line; `foe_sel`: --jev-foe-sel, a selector list such as "0x1C": the foe is the nearest live record of the
    pool D_8009F108 with one of those selectors, m7-pcplay11). Relative to the repository root
    (the run's working directory) so that the log stays under build/ whatever the checkout is called."""
    # card 1: `card1` (m7-gotitle1: the same card image both backends get; pc_game reads it and never writes it, --card1-scratch), else
    # the scratch card
    cards = ["--card1", str(Path(card1).resolve()), "--card1-scratch"] if card1 else game_run.card_args([], CARD_NAME)
    extra = [*game_run.disc_args(game_run.DEFAULT_CUE, []), *cards]
    if presses:
        pf = work / "preamble.txt"
        # pc_game's --press-file takes a 1-pass hold (a hand-placed press of a committed preamble, m7-pcplay8)
        pf.write_text(pressscript.format_script(presses, ["the press script of one jev_pcrun run"], min_hold=1))
        extra += ["--press-file", str(pf)]
    extra += ["--jev-log", os.path.relpath(work / "probe.log", root), "--jev-from", str(from_pass), "--jev-step", str(step)]
    if end_pass:
        extra += ["--jev-end-pass", str(end_pass)]
    if foe_sel:
        extra += ["--jev-foe-sel", str(foe_sel)]
    elif foe:
        extra += ["--jev-foe"]
    if recs:
        extra += ["--jev-recs"]   # m7-segroute60: the lock target and every pool record (tools/pc/livewalk.py)
    if wrec:
        extra += ["--jev-wrec", wrec]   # m7-uptown2: `wrG_R` / `wdG_R` of stage window records (src/pc/game/jev_link.c)
    if cd_timing:
        extra += ["--cd-timing", cd_timing]   # m7-cdlag3: pc_game's CPU-time model (pc_game's default since 2026-11-11, m7-cdflip1)
    if not window:
        # m7-gotitle1: a headless run needs a sound sink, or main state 9 (GAME OVER) never ends (P2, docs/pc-playthrough.md);
        # --no-audio is the null sink (the same state trace as --audio-wav, m7-pcplay2). A window run keeps pc_game's own audio.
        extra += ["--no-audio"]
    if mode == "live":
        extra += ["--jev-live", str(work / "state.fifo"), str(work / "action.fifo"), "--jev-wait", str(wait_s)]
    if mode in ("record", "replay") and end_pass >= 2 and not window:
        # the end picture: the display area at the top of the pass before the end pass (the end pass's own top exits first), a PNG whose
        # SHA-1 the replay checks compare (the Redux backend's is a raw display area at the end pass: the two are never compared with each other)
        extra += ["--dump-at", f"pass:{end_pass - 1}", os.path.relpath(work / END_PICTURE, root)]
    if mode == "record":
        extra += ["--jev-record"]
        if synth:
            extra += ["--jev-synth", synth]
        if window:
            extra += ["--window"]
    return extra


def run_pc(mode, presses, out, *, end_pass=0, from_pass=0, step=6, decide=None, timeout=900.0, wait_s=120, program=None,
           on_log=None, on_stop=None, join_s=40.0, synth="", window=False, foe=False, foe_sel=None, cd_timing=None, card1=None,
           recs=False, wrec=None, decide_log=False, **_unused):
    """One `pc_game` run in `mode` ('replay' | 'live' | 'record': the pad recorder of src/pc/game/jev_link.c, fed by `synth`
    ("PASS|BUTTON[+BUTTON]|HOLD;...", headless) or by the keyboard of `window`). Same contract as jev_run.run_probe: a
    Result, SetupError for a setup problem, RunFailed for a run that did not end by itself (the program's output tail is in the message,
    the probe log text in the exception and in `out`). `**_unused` takes the Redux-only arguments (cue, elf, exe, redux, ...) so that the
    callers can pass one argument set to both backends."""
    if mode not in ("replay", "live", "record"):
        raise SetupError(f"mode {mode!r}")
    if mode == "live" and decide is None:
        raise SetupError("live mode needs a player")
    card1 = jev_run.input_card(card1)
    if window and mode != "record":
        raise SetupError("--window is for record")
    program = Path(program or PROGRAM)
    if card1:
        jev_run.card_image(card1)              # the same check as the Redux backend's (a SetupError)
    if not program.is_file():
        raise SetupError(f"no pc_game (make pc-game): {program}")
    out = redux_otmap.under_build(out, "the output directory")
    final_log = redux_otmap.checked_destination(out / "probe.log", "the probe log")
    final_out = redux_otmap.checked_destination(out / "pc_game.log", "the program's output")
    try:
        out.mkdir(parents=True, exist_ok=True)
        parent = redux_otmap.under_build(SCRATCH_PARENT, "the scratch directory")
        parent.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="mml-jevpc-", dir=parent))
    except OSError as e:
        raise SetupError(f"{e.filename or out}: {e.strerror or e}") from e
    res = jev_run.Result()
    res.stop_reason = None
    res.steps = 0
    stop = threading.Event()
    service = None
    fds = []
    probe_log, tee = work / "probe.log", work / "pc_game.log"

    def read_text(path):
        try:
            return path.read_text(errors="replace") if path.is_file() else None
        except OSError:
            return None

    def publish(strict):
        for dest, text, what in ((final_log, read_text(probe_log), "the probe log"), (final_out, read_text(tee), "the program's output")):
            if text is None:
                continue
            try:
                buildpath.publish_confined(dest, text, what, build=BUILD, error=SetupError)
            except (SetupError, OSError) as e:
                if strict:
                    raise
                print(f"jev-pcrun: could not publish {what}: {jev_client.safe_text(e)}", file=sys.stderr)

    with smoke.terminate_guard() as guard:
        try:
            try:
                extra = program_args(work, presses, mode, end_pass=end_pass, from_pass=from_pass, step=step, wait_s=wait_s, synth=synth,
                                     window=window, foe=foe, foe_sel=foe_sel, cd_timing=cd_timing, card1=card1, recs=recs, wrec=wrec)
                if mode == "live":
                    sp, ap = work / "state.fifo", work / "action.fifo"
                    os.mkfifo(sp, 0o600)
                    os.mkfifo(ap, 0o600)
                    sfd = os.open(sp, os.O_RDWR | os.O_NONBLOCK)
                    afd = os.open(ap, os.O_RDWR)
                    fds += [sfd, afd]
                    # m7-segroute100: decide_log calls decide(state, probe_log_path): the log line of a pass (with the PC route facts
                    # the FIFO line leaves out) is written and flushed before that pass's FIFO line
                    dec = (lambda s, _d=decide, _p=probe_log: _d(s, _p)) if decide_log else decide
                    service = jev_run.PipeService(sfd, afd, dec, stop)
                    service.start()
                t0 = time.monotonic()
                terminating = False
                try:
                    ok, msg = game_run.run(program, timeout, tee, extra)
                except smoke.Terminated:
                    terminating = True
                    raise
                finally:
                    stop.set()
                    if on_stop:
                        on_stop()
                    if service:
                        end = time.monotonic() + (min(join_s, jev_run.TERMINATING_JOIN_S) if terminating else join_s)
                        while service.is_alive() and guard.signum is None and time.monotonic() < end:
                            service.join(timeout=0.1)
                    partial = read_text(probe_log) or ""
                    if on_log:
                        on_log(partial)
                res.seconds = time.monotonic() - t0
                guard.check()
                if service and service.is_alive():
                    raise RunFailed("the player thread did not stop in time", partial)
                output = read_text(tee) or ""
                res.log_text = partial
                stop_line = stop_of(output) if ok and msg.startswith("pc-game: stopped at") else None
                if stop_line:
                    res.stop_reason = stop_reason(stop_line)
                    res.log_text = END_REASON_RE.sub(lambda m: m.group(1) + res.stop_reason.replace(" ", "_"), partial, count=1)
                    probe_log.write_text(res.log_text)
                publish(strict=True)
                if service and service.error:
                    raise RunFailed(f"the player failed ({type(service.error).__name__})", res.log_text)
                try:
                    res.log = jev_run.parse_probe_log(res.log_text)
                except ValueError as e:
                    raise RunFailed(f"the probe log is malformed: {e}", res.log_text) from e
                if res.log["errors"]:
                    raise RunFailed("the probe reported errors: " + "; ".join(res.log["errors"][:3]), res.log_text)
                if not ok:
                    tail = " | ".join(output.strip().splitlines()[-3:])
                    raise RunFailed(f"{msg.removeprefix('pc-game: ')}{': ' + tail if tail else ''}", res.log_text)
                if res.log["end"] is None:
                    raise RunFailed("the probe log has no end line", res.log_text)
                if res.stop_reason is None:
                    # for display only: the parsed log keeps the protocol reason (`end_pass`), which jev_run.crosscheck reads
                    res.stop_reason = res.log["end"]["reason"].replace("_", " ")
                res.message = msg
                res.steps = service.steps if service else 0
                try:
                    data = (work / END_PICTURE).read_bytes()
                    res.end_sha1, res.end_bytes = hashlib.sha1(data).hexdigest(), len(data)
                except OSError:
                    pass
            except BaseException:
                try:
                    publish(strict=False)
                except BaseException as e:               # noqa: BLE001 - never replaces the outcome
                    print(f"jev-pcrun: could not publish the logs: {jev_client.safe_text(e)}", file=sys.stderr)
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
            guard.check()
            raise
        guard.check()
    return res

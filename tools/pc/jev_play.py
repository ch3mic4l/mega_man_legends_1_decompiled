#!/usr/bin/env python3
"""Input recording and the Jev player (docs/emulator.md, "Input recording and the Jev player").

    .venv/bin/python tools/pc/jev_play.py record  --end-pass N [--synth "PASS|BUTTON[+BUTTON]|HOLD;..."] [--preamble FILE] [--window]
    .venv/bin/python tools/pc/jev_play.py play    [--dry-run [--seed N]] [--from-pass 4500] [--step 6] [--max-queries 3000]
                                                  [--max-seconds 3600] [--max-dollars 1.00] [--preamble FILE]
    .venv/bin/python tools/pc/jev_play.py replay  SCRIPT [--end-pass N] [--from-pass F --step K] [--compare PROBE.LOG]
    (all: [--backend redux|pc [--cd-timing off|cpu]] [--card1 MCD] [--redux PATH] [--out DIR] [--timeout S] [--check-replay N] [--script FILE];
     play: [--crosscheck redux [--text-tolerance BYTES]]; replay: [--compare LOG [--text-tolerance BYTES]])

Every mode leaves a press script (`pressscript.py`: `pass:P BUTTON[+BUTTON],HOLD`, the spelling of `pc_game --press`) under build/:
  record   the user plays a window (`--window`: Redux's, or with `--backend pc` pc_game's own, keyboard or gamepad), or a synthetic pad source
           drives a headless run (`--synth`, for tests); every pad change is logged (redux/jev_probe.lua, or `pc_game --jev-record`) and
           written as presses.
  play     Redux runs headless; every STEP passes (default 6) from pass FROM the probe pauses the game, sends a state line, and gets
           one action back from the Jev player (or, with --dry-run, a seeded random one; no key, no network). The actions are the script.
  replay   plays a script back through the same probe with no player.
`--backend` (default redux) picks the game that is played: PCSX-Redux running the disc (redux/jev_probe.lua) or the PC build (`build/pc/pc_game`,
src/pc/game/jev_link.c; docs/emulator.md, "The PC backend"): the same state line, the same replies, the same logs and press scripts. A PC run
may end at `pc_missing_func: <name> (0x<addr>)`, the next function the PC build needs: that is its result, not a failure. `play --backend pc
--crosscheck redux` replays the run's script on Redux afterwards and prints where the two first differ; `replay SCRIPT --backend redux --compare
PC_PROBE.LOG` does the same for a PC run's log (the end pass and the schedule come from that log).
`--check-replay N` (default 2 for record and play) replays the recorded script N times and compares each replay with the recorded run:
the state line at every step pass, the end state and the SHA-1 of the end screenshot (Redux's softgpu display area at the end pass), and
the replays with each other.

The API key (play without --dry-run) comes from JEV_API_TOKEN, else TYPESAFE_API_KEY, else ~/.config/typesafe/api_key (exit 2 with a message
naming all three when none is usable); it is never printed, logged, put on a command line or written anywhere. What leaves the machine is
logged in full (minus the key) in <out>/requests.jsonl, one "request" record flushed before every HTTP attempt and one "outcome" record
after: only numbers, booleans and our own option names (jev_agent.py). A run that fails or is interrupted still publishes the presses made so
far as an INCOMPLETE press script.

Exit status: 0 done (and the replay checks passed), 1 the run or a check failed, 2 setup error (no Redux/disc/ELF, key problem, an
output outside build/), 128+n a terminating signal.
"""
import argparse
import json
import os
import re
import sys
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import buildpath  # noqa: E402
import jev_agent  # noqa: E402
import jev_client  # noqa: E402
import jev_pcrun  # noqa: E402
import jev_run  # noqa: E402
import pressscript  # noqa: E402
import redux_otmap  # noqa: E402
import smoke  # noqa: E402

SetupError = redux_otmap.SetupError
BUILD = ROOT / "build"
DEFAULT_OUT_PARENT = BUILD / "pc" / "jev"
# the play path's first presses (docs/hard-ptrorder.md): the title, the New Game menu, the first corridor
DEFAULT_PREAMBLE = ("cd:9+400 START\ncd:9+700 START\npass:4400 START\n")
DEFAULT_FROM = 4500


def fail(msg):
    print(f"jev-play: FAIL ({msg})")
    return 1


def setup_error(msg):
    print(f"jev-play: setup error: {msg}")
    return 2


def out_dir(args, mode):
    d = Path(args.out) if args.out else DEFAULT_OUT_PARENT / f"{mode}-{time.strftime('%Y%m%d-%H%M%S')}"
    return redux_otmap.under_build(d, "--out")


def publish(path, text, what):
    p = redux_otmap.checked_destination(path, what)
    p.parent.mkdir(parents=True, exist_ok=True)
    buildpath.publish_confined(p, text, what, build=BUILD, error=SetupError)
    return p


def load_script_file(path, min_hold=pressscript.MIN_REDUX_HOLD):
    try:
        return pressscript.parse_script(Path(path).read_text(), min_hold=min_hold)
    except (OSError, pressscript.ScriptError) as e:
        raise SetupError(f"{path}: {e}") from e


def preamble_presses(args):
    if args.preamble == "none":
        return []
    if args.preamble:
        return load_script_file(args.preamble)
    return pressscript.parse_script(DEFAULT_PREAMBLE)


# --- the backends ---------------------------------------------------------------------------------------------------------------

def run_game(args, mode, presses, out, **kw):
    """One run of the chosen backend: jev_run.run_probe (Redux) or jev_pcrun.run_pc (the PC build). Same arguments, same Result."""
    if getattr(args, "backend", "redux") == "pc":
        return jev_pcrun.run_pc(mode, presses, out, timeout=args.timeout, cd_timing=getattr(args, "cd_timing", None),
                                card1=getattr(args, "card1", None), **kw)
    return jev_run.run_probe(mode, presses, out, timeout=args.timeout, redux=args.redux, cue=args.cue, elf=args.elf, exe=args.exe,
                             card1=getattr(args, "card1", None), **kw)


def replay_other(args, presses, out, end_pass, from_pass, step):
    """The same script on the other backend (Redux when the run was PC's): a Result."""
    return jev_run.run_probe("replay", presses, out, end_pass=end_pass, from_pass=from_pass, step=step, timeout=args.timeout,
                             redux=args.redux, cue=args.cue, elf=args.elf, exe=args.exe, card1=getattr(args, "card1", None))


def replay_end_pass(ref_log, end_pass, backend):
    """The end pass to replay `ref_log`'s script to on `backend`. A reference that ended at a closure stub (reason `pc_missing_*`) ended in the
    middle of pass `end_pass`; the PC build can be run through that pass (bound at the top of the next) and stops at the same stub, Redux cannot
    be stopped mid-pass and keeps `end_pass`."""
    return end_pass + 1 if backend == "pc" and jev_run.closure_stop(ref_log) else end_pass


# --- replay checks ------------------------------------------------------------------------------------------------------------

def replay_checks(args, presses, ref, end_pass, from_pass, step, out, what):
    """Replay `presses` N times (--check-replay) and compare each with `ref` (a jev_run.Result of the recorded run). Returns (ok, [lines])."""
    lines, ok = [], True
    seen = []
    # a closure stub stops the run in the middle of pass P: the replay must run through P to reach it (--jev-end-pass P would stop at its top)
    run_end = replay_end_pass(ref.log, end_pass, "pc")
    for i in range(1, args.check_replay + 1):
        res = run_game(args, "replay", presses, out / f"replay{i}", end_pass=run_end, from_pass=from_pass, step=step)
        diffs = jev_run.compare_trajectories(ref.log, res.log)
        same_pic = ref.end_sha1 is None or res.end_sha1 == ref.end_sha1
        if ref.end_sha1 is None and seen:
            same_pic = res.end_sha1 == seen[0].end_sha1
        state = "MATCH" if not diffs and same_pic else "DIFF"
        lines.append(f"replay {i}/{args.check_replay} of the {what}: {state} ({len(res.log['states'])} state lines, end pass "
                     f"{res.log['end']['pass']}, end picture sha1 {res.end_sha1 and res.end_sha1[:12]}, {res.seconds:.0f} s)")
        for d in diffs[:5]:
            lines.append(f"  {d}")
        if not same_pic:
            lines.append(f"  end picture differs from the recorded run's ({ref.end_sha1 and ref.end_sha1[:12]})")
        ok = ok and state == "MATCH"
        seen.append(res)
    if len(seen) >= 2 and seen[0].end_sha1 != seen[1].end_sha1:
        lines.append("  the replays disagree with each other")
        ok = False
    return ok, lines


# --- record -------------------------------------------------------------------------------------------------------------------

def cmd_record(args):
    out = out_dir(args, "record")
    presses = preamble_presses(args) if args.preamble else []
    from_pass = args.from_pass or 1
    pc = args.backend == "pc"
    step = args.step if not args.window else 30
    synth = args.synth or ""
    if pc:
        # the same spec through the same validator as the press spelling, then handed to pc_game's --jev-synth in its canonical form
        synth = ";".join(f"{p['spec'].split(':')[1]}|{p['button']}|{p['hold']}" for p in jev_pcrun.synth_presses(synth))
        if args.window:
            print("jev-play: record --backend pc --window: pc_game opens its window; play with the keyboard or a gamepad (arrows = D-pad, Z X A S = "
                  "CROSS CIRCLE SQUARE TRIANGLE, Q W = L1 R1, 1 2 = L2 R2, Enter = START, Right Shift = SELECT), close the window to stop. "
                  "Nothing is recorded before the game is in its frame loop.")
    elif args.window:
        print("jev-play: record --window: Redux opens a window; play with the keyboard (Redux's default pad 1 mapping), close the window "
              "to stop. Nothing is recorded before the game is in `main`.")
    res = run_game(args, "record", presses, out, end_pass=args.end_pass, from_pass=from_pass, step=step, synth=synth, window=args.window)
    log = res.log
    end_pass = (log["end"] or {}).get("pass") or max([s["pass"] for s in log["states"]] + [p for p, _ in log["pads"]] + [1])
    script_presses, notes = pressscript.samples_to_presses(log["pads"], end_pass)
    header = [f"recorded by jev_play.py record{' --backend pc' if pc else ''}, end pass {end_pass}",
              f"{len(log['pads'])} pad changes, midpass changes ignored: {(log['end'] or {}).get('midpass', '?')}"] + notes[:20]
    script_path = publish(args.script or out / "script.txt", pressscript.format_script(script_presses, header), "the press script")
    print(f"jev-play: recorded {len(log['pads'])} pad changes -> {len(script_presses)} presses, end pass {end_pass}"
          f"{f' ({res.stop_reason})' if pc else ''}: {script_path}")
    for n in notes[:10]:
        print(f"  note: {n}")
    ok = True
    if args.check_replay:
        ok, lines = replay_checks(args, script_presses, res, end_pass, from_pass, step, out, "recording")
        for l in lines:
            print(l)
    return 0 if ok else fail("a replay of the recording did not reproduce the run")


# --- play ---------------------------------------------------------------------------------------------------------------------

class RequestLog:
    """The streaming request log: opened through confined directory descriptors (`buildpath.open_confined_log`: no link followed anywhere
    below build/, the opened file checked before it is truncated), every record written with one `os.write` (nothing buffered: a record
    is in the file when the call returns). A record after `close` raises, so a worker still inside a query cannot send anything more
    (the client writes its request record before each send)."""

    def __init__(self, path):
        p = redux_otmap.under_build(path, "the request log")
        p.parent.mkdir(parents=True, exist_ok=True)
        self.path = p
        self.fd = buildpath.open_confined_log(p, "the request log", build=BUILD, error=SetupError)
        self.n = 0
        self.lock = threading.Lock()

    def __call__(self, rec):
        with self.lock:
            if self.fd is None:
                raise OSError("the request log is closed")
            self.n += 1
            line = (json.dumps({"n": self.n, **rec}, sort_keys=True) + "\n").encode()
            while line:
                line = line[os.write(self.fd, line):]

    def close(self):
        with self.lock:
            if self.fd is not None:
                os.close(self.fd)
                self.fd = None


def acts_from_log_text(text):
    """The `act` lines of a probe log (possibly cut off, possibly with a malformed line): [(pass, buttons, hold)] of the valid ones."""
    out = []
    for line in text.splitlines():
        m = re.fullmatch(r"act pass=(\d+) buttons=(\S+) hold=(\d+)", line)
        if m and m.group(2) != "-":
            out.append((int(m.group(1)), m.group(2), int(m.group(3))))
    return out


def presses_from_acts(presses, acts):
    """The preamble plus one press per act. A button name that is not one of the known ones (a damaged line) is dropped."""
    out = list(presses)
    for p, b, h in acts:
        try:
            out.append({"spec": f"pass:{p}", "button": pressscript.norm_buttons(b.split("+")), "hold": h})
        except (pressscript.ScriptError, KeyError, ValueError):
            continue
    return out


def cmd_play(args):
    """`play`, with the terminating signals held for all of it: run_probe and the cleanup below (the partial press script, the results,
    closing the request log) finish whatever signal arrives, and the signal's status (`Terminated`) is raised after, replacing a failure."""
    with smoke.terminate_guard() as guard:
        try:
            rc = play(args)
        except smoke.Terminated:
            raise
        except BaseException:
            guard.check()
            raise
        guard.check()
        return rc


def play(args):
    out = out_dir(args, "play")
    presses = preamble_presses(args)
    key = None
    budget = jev_client.Budget(args.max_queries, args.max_seconds, args.max_dollars)
    reqlog = None
    if args.dry_run:
        inner = {"tutorial": jev_agent.TutorialDecider, "frontier": jev_agent.FrontierDecider}.get(args.dry_decider,
                                                                                         lambda: jev_agent.RandomDecider(args.seed))()
        decider = jev_agent.CappedDecider(inner, budget)
    else:
        try:
            key = jev_client.load_key()
        except jev_client.KeyProblem as e:
            return setup_error(str(e))
        reqlog = RequestLog(out / "requests.jsonl")
        decider = jev_client.JevClient(key, budget, log=reqlog)
    agent = jev_agent.Agent(decider, step=args.step, min_confidence=args.min_confidence, budget=budget)
    end_pass = args.end_pass or args.from_pass + args.step * (args.max_queries + 2)
    t0 = time.monotonic()
    partial = {"text": None}          # None until Redux has run: a setup error leaves no partial script
    mode = ("dry run, %s" % (f"seed {args.seed}" if args.dry_decider == "random" else f"{args.dry_decider} rule")) if args.dry_run else "Jev"
    done = False
    try:
        try:
            res = run_game(args, "live", presses, out, end_pass=end_pass, from_pass=args.from_pass, step=args.step,
                           decide=lambda s: agent.decide(s), wait_s=120, on_log=lambda t: partial.__setitem__("text", t), on_stop=budget.cancel)
        except jev_run.RunFailed as e:
            print(f"jev-play: the live run failed: {jev_client.safe_text(e, key, 300)}")
            if e.log_text:
                publish(out / "failed-probe.log", e.log_text, "the failed run's probe log")
                partial["text"] = partial["text"] or e.log_text
            return fail("the live run")
        done = True
    finally:
        budget.cancel()                     # whatever ended the run, the worker sends nothing more; the log closes only now
        if reqlog:
            reqlog.close()
        if not done and partial["text"] is not None:
            write_incomplete(args, out, presses, partial["text"], mode, agent, budget)
    wall = time.monotonic() - t0
    log = res.log
    end = log["end"]
    reason = res.stop_reason or end.get("reason")          # the log keeps the protocol text (`end_pass`); the display text is the Result's
    acts = [(p, b, h) for p, b, h in log["acts"] if b != "-"]
    script_presses = presses_from_acts(presses, acts)
    summ = agent.summary()
    header = [f"jev_play.py play ({mode}), from pass {args.from_pass}, step {args.step}",
              f"end pass {end['pass']}: {reason}", f"{summ['asked']} queries, {summ['cells_visited']} cells, min hp {summ['min_hp']}"]
    script_path = publish(args.script or out / "script.txt", pressscript.format_script(script_presses, header), "the press script")
    result = {"mode": "dry-run" if args.dry_run else "jev", "complete": True, "from_pass": args.from_pass, "step": args.step,
              "end_pass": end["pass"], "end_reason": reason, "wall_seconds": round(wall, 1), "redux_seconds": round(res.seconds, 1),
              "backend": args.backend, "backend_seconds": round(res.seconds, 1),
              "agent": summ, "budget": budget.summary(), "end_picture_sha1": res.end_sha1, "script": str(script_path),
              "states": len(log["states"]), "presses": len(script_presses)}
    publish(out / "result.json", json.dumps(result, indent=1, sort_keys=True) + "\n", "the result")
    print(f"jev-play: ended at pass {end['pass']} ({reason}) after {summ['steps']} steps; wall {wall:.0f} s "
          f"({args.backend} {res.seconds:.0f} s)")
    if args.backend == "pc":
        print(f"jev-play: stop reason: {res.stop_reason}")
    print(f"jev-play: asked {summ['asked']}, rule fall-backs {summ['fallbacks']}, escape overrides {summ['escape_overrides']}, "
          f"cells visited {summ['cells_visited']}, min health {summ['min_hp']}, died {summ['died']}, stop reason {summ['stop_reason']}")
    print(f"jev-play: message windows: longest {summ['max_window_steps']} steps, code handled {summ['window_rule_steps']} steps, "
          f"escape buttons {summ['window_escapes']}, answer flips {summ['answer_flips']}; lock-on fire after damage {summ['hurt_fire_steps']} steps")
    print(f"jev-play: map: {summ['cells_visited']} cells, {summ['walls']} walls found ({summ['crossed_edges']} edges seen crossed, {summ['align_turns']} turns to line a move up), turn answers replaced {summ['turn_overrides']} "
          f"(longest turn run {summ['max_turn_streak']}), code walks to an unvisited cell {summ['explore_steps']} steps in "
          f"{summ['explore_episodes']} walks, steps with nothing left to visit {summ['nowhere_steps']}, "
          f"fight bursts when the area was walked out {summ['fight_steps']} steps in {summ['fight_episodes']}")
    print(f"jev-play: stage/window over time: {summ['timeline'][:12]}")
    print(f"jev-play: {'dry run (nothing sent, nothing spent)' if args.dry_run else 'spend'}: {budget.summary()}")
    print(f"jev-play: press script ({len(script_presses)} presses): {script_path}")
    ok = True
    if args.check_replay:
        ok, lines = replay_checks(args, script_presses, res, end["pass"], args.from_pass, args.step, out, "run")
        for l in lines:
            print(l)
    if args.crosscheck:
        try:
            other = replay_other(args, script_presses, out / "crosscheck", end["pass"], args.from_pass, args.step)
            other_log, what = other.log, f"to pass {other.log['end']['pass']} ({other.seconds:.0f} s)"
        except jev_run.RunFailed as e:
            # a Redux that died part-way (docs/emulator.md, "The PC backend": a Lua stack overflow near frame 32,768) still shows what it did
            print(f"jev-play: the Redux replay failed: {jev_client.safe_text(e, None, 300)}")
            ok = False
            try:
                other_log, what = jev_run.parse_probe_log(e.log_text), "as far as it got"
            except ValueError:
                other_log = None
        if other_log is not None:
            lines, first = jev_run.crosscheck(log, other_log, args.text_tolerance)
            print(f"jev-play: replayed the script on Redux {what}:")
            for l in lines:
                print("  " + l)
            ok = ok and first is None
    return 0 if ok else fail("a replay of the run did not reproduce it" if args.check_replay and not ok else "the cross-check found a difference")


def write_incomplete(args, out, presses, log_text, mode, agent, budget):
    """A run that failed or was interrupted: the valid presses made so far (the preamble plus the probe log's `act` lines) as a press script
    marked INCOMPLETE, and a result.json with `complete: false`. Best effort: a failure here never hides the run's own."""
    try:
        script_presses = presses_from_acts(presses, acts_from_log_text(log_text))
        summ = agent.summary()
        header = [f"INCOMPLETE: jev_play.py play ({mode}) did not finish; these are the presses made before it stopped",
                  f"from pass {args.from_pass}, step {args.step}; not a verified recording (no end line, no replay check)",
                  f"{summ['asked']} queries, stop reason: {jev_client.safe_text(summ['stop_reason'])}"]
        script_path = publish(args.script or out / "script.txt", pressscript.format_script(script_presses, header), "the press script")
        result = {"mode": "dry-run" if args.dry_run else "jev", "complete": False, "script": str(script_path),
                  "presses": len(script_presses), "agent": summ, "budget": budget.summary()}
        publish(out / "result.json", json.dumps(result, indent=1, sort_keys=True) + "\n", "the result")
        print(f"jev-play: INCOMPLETE press script ({len(script_presses)} presses): {script_path}")
    except (SetupError, OSError, ValueError) as e:
        print(f"jev-play: could not publish the partial press script: {jev_client.safe_text(e)}")


# --- replay -------------------------------------------------------------------------------------------------------------------

def parse_shots(text):
    if not text:
        return ()
    try:
        return tuple(int(p) for p in text.split(",") if p.strip())
    except ValueError:
        raise SetupError("--shots: passes `P,P,...`")


def schedule_of(log):
    """(from_pass, step) of a probe log's state lines: the first pass and the common step (the gcd of the gaps), or None for no state line.
    One state line keeps its own pass; its step is one past the distance to the log's end pass, so that a replay logs that line and no other
    (6, the default step, when the log has no end line)."""
    import math
    passes = sorted(s["pass"] for s in log["states"])
    if not passes:
        return None
    if len(passes) == 1:
        return passes[0], (max(log["end"]["pass"] - passes[0] + 1, 1) if log["end"] else 6)
    g = 0
    for a, b in zip(passes, passes[1:]):
        g = math.gcd(g, b - a)
    return passes[0], g


def cmd_replay(args):
    out = out_dir(args, "replay")
    presses = load_script_file(args.script_file, min_hold=args.min_hold)
    os.environ["MML_JEV_MIN_HOLD"] = str(args.min_hold)     # redux/jev_probe.lua's floor (the run's env is built from os.environ)
    other = None
    if args.compare:
        try:
            other = jev_run.parse_probe_log(Path(args.compare).read_text())
        except (OSError, ValueError) as e:
            raise SetupError(f"--compare {args.compare}: {e}") from e
    cross = other is not None and other["backend"] != args.backend
    end_pass, from_pass, step = args.end_pass or 0, args.from_pass, args.step
    if other is not None and (end_pass <= 0 or cross):
        # the schedule of the log compared with is the one replayed, so that every one of its state lines has a partner (unless given)
        if other["end"] is None and end_pass <= 0:
            raise SetupError(f"--compare {args.compare}: the log has no end line; give --end-pass")
        end_pass = end_pass or replay_end_pass(other, other["end"]["pass"], args.backend)
        sched = schedule_of(other)
        if sched is None:
            if from_pass is None or step is None:
                raise SetupError(f"--compare {args.compare}: the log has no state line to take the schedule from; give --from-pass and --step")
            sched = (from_pass, step)
        from_pass = sched[0] if from_pass is None else from_pass
        step = sched[1] if step is None else step
    if end_pass <= 0:
        raise SetupError("replay needs --end-pass N (or --compare LOG)")
    from_pass, step = 0 if from_pass is None else from_pass, 6 if step is None else step
    res = run_game(args, "replay", presses, out, end_pass=end_pass, from_pass=from_pass, step=step,
                   **({} if args.backend == "pc" else dict(watch=args.watch, watch_every=args.watch_every, watch_from=args.watch_from,
                                                           shots=parse_shots(args.shots), wwatch=args.wwatch, wwatch_from=args.wwatch_from,
                                                           wwatch_max=args.wwatch_max)))
    end = res.log["end"]
    print(f"jev-play: replayed {len(presses)} presses on {args.backend} to pass {end['pass']} ({res.stop_reason or end.get('reason')}): "
          f"stage {end['stage']} window 0x{end['win']:x} x {end['x']} z {end['z']} hp {end['hp']} end picture sha1 {res.end_sha1} [{res.seconds:.0f} s]")
    if other is not None:
        if cross:
            pc_log, redux_log = (other, res.log) if other["backend"] == "pc" else (res.log, other)
            lines, first = jev_run.crosscheck(pc_log, redux_log, args.text_tolerance)
            print("jev-play: cross-check with " + args.compare + ":")
            for l in lines:
                print("  " + l)
            return 0 if first is None else 1
        diffs = jev_run.compare_trajectories(other, res.log)
        print("jev-play: compare with " + args.compare + ": " + ("MATCH" if not diffs else "DIFF"))
        for d in diffs:
            print("  " + d)
        return 0 if not diffs else 1
    return 0


# --- command line -------------------------------------------------------------------------------------------------------------

def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)

    def common(p):
        p.add_argument("--backend", choices=("redux", "pc"), default="redux",
                       help="the game that is played: PCSX-Redux on the disc (default) or the PC build build/pc/pc_game")
        p.add_argument("--redux", default=str(jev_run.REDUX), help="the PCSX-Redux binary (default bin/pcsx-redux/pcsx-redux)")
        p.add_argument("--cue", default=None)
        p.add_argument("--elf", default=None)
        p.add_argument("--exe", default=None)
        p.add_argument("--out", default=None, help="output directory under build/ (default build/pc/jev/<mode>-<time>)")
        p.add_argument("--timeout", type=float, default=None, help="wall-clock limit of one Redux run, seconds")
        p.add_argument("--cd-timing", choices=("off", "cpu"), default=None,
                       help="--backend pc: pc_game's --cd-timing (m7-cdlag3: cpu = the CPU-time model and no Seek bit; default: pc_game's, cpu since 2026-11-11)")
        p.add_argument("--card1", default=None,
                       help="a memory card image (raw 128 KiB .mcd) as card 1 on either backend, never written (default: a blank card on "
                            "Redux, the scratch card on the PC)")
        p.add_argument("--script", default=None, help="where to write the press script (under build/; default <out>/script.txt)")
        p.add_argument("--check-replay", type=int, default=2, help="replay the recorded script this many times and compare (default 2)")

    r = sub.add_parser("record", help="record a pad (a window, or --synth for a headless synthetic source)")
    common(r)
    r.add_argument("--end-pass", type=int, default=0, help="end the run at the top of this pass (required headless)")
    r.add_argument("--synth", default=None, help="synthetic pad source: PASS|BUTTON[+BUTTON]|HOLD;...")
    r.add_argument("--preamble", default=None, help="a press script played before (or `none`); recorded as well")
    r.add_argument("--window", action="store_true", help="open Redux's window and record the keyboard (by hand; close the window to end)")
    r.add_argument("--from-pass", type=int, default=0)
    r.add_argument("--step", type=int, default=6)

    pl = sub.add_parser("play", help="the Jev player (or --dry-run)")
    common(pl)
    pl.add_argument("--dry-run", action="store_true", help="a seeded random decider: no key, no network")
    pl.add_argument("--seed", type=int, default=1)
    pl.add_argument("--dry-decider", choices=("random", "tutorial", "frontier"), default="random",
                    help="with --dry-run: the seeded random decider, the rule 'confirm in a window, else forward', or the rule 'confirm in a "
                         "window, else walk toward unexplored_is'")
    pl.add_argument("--from-pass", type=int, default=DEFAULT_FROM, help="the pass the player takes over at (default 4500, the corridor)")
    pl.add_argument("--step", type=int, default=6, help="passes per decision (default 6)")
    pl.add_argument("--end-pass", type=int, default=0)
    pl.add_argument("--preamble", default=None, help="a press script played first (default the play path's three START presses; `none`)")
    pl.add_argument("--crosscheck", choices=("redux",), default=None,
                    help="with --backend pc: replay the run's press script on Redux afterwards and print where the two first differ")
    pl.add_argument("--text-tolerance", type=int, default=0,
                    help="with --crosscheck: allow a txt (message text position) difference of up to this many bytes; the result then says "
                         "`SAME except text` (default 0: any txt difference is a difference)")
    pl.add_argument("--max-queries", type=int, default=3000)
    pl.add_argument("--max-seconds", type=float, default=3600.0)
    pl.add_argument("--max-dollars", type=float, default=1.00)
    pl.add_argument("--min-confidence", type=float, default=jev_agent.DEFAULT_MIN_CONFIDENCE)

    rp = sub.add_parser("replay", help="replay a press script")
    common(rp)
    rp.add_argument("script_file")
    rp.add_argument("--min-hold", type=int, default=pressscript.MIN_REDUX_HOLD, choices=range(1, pressscript.MIN_REDUX_HOLD + 1),
                    metavar="N", help="m7-segroute62: the shortest hold the script may have, 1..4 passes (default 4); on Redux it is passed "
                                      "to redux/jev_probe.lua as MML_JEV_MIN_HOLD (the pad override spans every vsync of the hold)")
    rp.add_argument("--end-pass", type=int, default=0, help="end the run at the top of this pass (default: with --compare, that log's end pass)")
    rp.add_argument("--from-pass", type=int, default=None, help="first state line (default 0; with --compare across backends, that log's)")
    rp.add_argument("--step", type=int, default=None, help="passes between state lines (default 6; with --compare across backends, that log's)")
    rp.add_argument("--compare", default=None,
                    help="a probe.log of an earlier run to compare the state lines with: the same backend's log must match exactly; a PC log "
                         "compared on Redux (or the reverse) is the cross-check (jev_run.crosscheck)")
    rp.add_argument("--text-tolerance", type=int, default=0,
                    help="with a cross-backend --compare: allow a txt difference of up to this many bytes; the result then says `SAME except "
                         "text` (default 0: any txt difference is a difference)")
    rp.add_argument("--watch", default=None, help="diagnostics: raw RAM ranges `0xADDR:0xLEN[,...]` dumped to <out>/watch.txt (a local file)")
    rp.add_argument("--watch-every", type=int, default=6, help="dump every N passes (default 6)")
    rp.add_argument("--watch-from", type=int, default=0, help="first pass of the dump")
    rp.add_argument("--wwatch", default=None, help="diagnostics: byte ranges `0xADDR:0xLEN[,...]` whose changing writes (pc, ra, old, new) go to <out>/wwatch.txt")
    rp.add_argument("--wwatch-from", type=int, default=0, help="first pass of the write log")
    rp.add_argument("--wwatch-max", type=int, default=20000, help="at most this many write lines")
    rp.add_argument("--shots", default=None, help="diagnostics: passes `P,P,...` whose display area is saved as <out>/shot<P>.raw")

    args = ap.parse_args(argv)
    if args.cmd == "play" and args.timeout is None:
        args.timeout = args.max_seconds + 900
    if args.cmd in ("record", "replay") and args.timeout is None:
        args.timeout = 3600.0 if getattr(args, "window", False) else 1800.0
    if args.cmd == "record" and not args.window and args.end_pass <= 0:
        return setup_error("record needs --end-pass N (or --window)")
    if args.cmd == "record" and args.window:
        args.check_replay = 0
    if args.cmd == "play" and args.crosscheck and args.backend != "pc":
        return setup_error("--crosscheck redux needs --backend pc (a Redux run is already Redux)")
    if args.cmd == "play" and (args.max_queries < 1 or args.max_dollars <= 0 or args.step < jev_run.pressscript.MIN_REDUX_HOLD):
        return setup_error("--max-queries >= 1, --max-dollars > 0 and --step >= 4 are required")
    try:
        return {"record": cmd_record, "play": cmd_play, "replay": cmd_replay}[args.cmd](args)
    except SetupError as e:
        return setup_error(str(e))
    except jev_run.RunFailed as e:
        return fail(str(e))
    except smoke.Terminated as e:
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())

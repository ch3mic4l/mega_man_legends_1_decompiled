#!/usr/bin/env python3
"""One search tool for input routes on the PC build, in place of a new scratch script per task (2026-11-15 usage review: the lanes
held about 190 one-off sweep / climb / beam / score / cut scripts under build/pc, each written and debugged in a session's context).

  .venv/bin/python tools/pc/routesearch.py sweep SPEC.json OUT --pre PRESS --from P --end E (--grid KEY=V1,V2 ... | --variants FILE | --random N)
  .venv/bin/python tools/pc/routesearch.py climb SPEC.json OUT --parent DIR [--parent-press PRESS] --end E [--after P] [--backs 40,100]
                                                 [--max-hits N] [--rounds N] (--grid ... | --variants FILE | --random N)
  .venv/bin/python tools/pc/routesearch.py beam  SPEC.json OUT --pre PRESS --start P --stop P [--seg 300] [--k 24] [--width 4]
  .venv/bin/python tools/pc/routesearch.py score SPEC.json DIR [DIR ...]
  .venv/bin/python tools/pc/routesearch.py hits  PROBE.log [--after P]
  .venv/bin/python tools/pc/routesearch.py cut   PRESS P [--game-log pc_game.log] -o OUT.press
  .venv/bin/python tools/pc/routesearch.py splice PARENT.press SAVE CHILD.press --child-log pc_game.log --ready P --child-cd N
                                                 --parent-cd N [--parent-log pc_game.log] -o OUT.press
  common: [--jobs 8] [--top 10] [--keep 10|all] [--seed N]

A candidate is (a parent press file, a from-pass, an end-pass, a dict of parameters). Running one replays the parent to the from-pass and
plays on live to the end-pass; it leaves `OUT/LABEL/probe.log` (the state lines), `OUT/LABEL/script.txt` (its whole press script, the next
parent) and `OUT/LABEL/cand.json` (parameters, score, the columns). OUT must be under build/.

SPEC.json (what stays the same over a search):
  runner   "livewalk" (default): `tools/pc/livewalk.py walk` on `route` (a list of legs, or a file of one) with the parameters patched
           into leg `leg` (default -1, the last): key `evade.1` sets leg["evade"]["1"], a null value deletes the key. `card1` is
           the card to Continue from; leave it out for a preamble that starts at New Game (m7-segroute111).
           `leg` may also be a list of indices, or "*": every leg that already has the key's first part (m7-pcplay65: one
           "dodge.r" for all of a route's dodging legs).
           or {"cmd": [...]}: any program that takes a candidate, for a decider of your own. Each word is formatted with {params} (the
           parameters as JSON), {out}, {pre}, {from}, {end}, {label}, {py} (this Python) and {root}; it must write {out}/probe.log and
           {out}/script.txt (as livewalk.py and a jev_pcrun.run_pc live run do).
  step (2), timeout (2400 s per candidate), fight (false), wrec (none): livewalk's options. wrec "G:R[,G:R...]" (m7-uptown2) puts stage
           window records on the state line: wrG_R the saved 2-bit state, wdG_R the live d (-1 off the group; 0 = destroyed, its state
           cleared at the next write), so a fight can keep one: alive "... and min_of('wd3_59') != 0".
  score    a Python expression over the names below; the highest wins. alive (default "hp > 0") and goal (optional) likewise.
  columns  expressions shown beside the score (default ["hp", "last_pass"]).
  params   for --random and beam: {"name": [choices] | {"int": [lo, hi]} | {"float": [lo, hi]} | constant}.
Names in an expression (from the candidate's state lines): hp, hp_min, last_pass, stage, area, hits (times hp dropped), hit_list (their passes), died_at (pass or
None), done (livewalk said "route done"), rc, params; last(field, default), first_pass(field, value), min_of(field), max_of(field) for
any integer field of the state line (flags and a probe build's own fields too), at(field, pass, default) its value in the last line at
or before a pass (None pass: default; e.g. at('hp', foe_dead(19)), the life when the boss died), first_below(field, value) the first pass
where it is below the value (a branch that starts already low counts at its first line); foe_min(kind) (lowest life of a record of that kind while
the player lived, None when never seen; foe_min(kind, before) only before that pass), foe_dead(kind) (the pass it first reached 0 with the player alive, else None), foe_gone(kind)
(the pass a seen kind first left the lists, else None); foe_dmg(kind, ...) (damage summed over every record of those kinds:
highest life seen less the last life while the player lived; a record that left the lists counts its whole highest life); presses_after(button, pass); p(name, default); min max abs int float bool len next any all
sum round. A failing expression scores the candidate None (ranked last, the error in summary.tsv).

sweep runs every variant once and ranks them. climb is branch-before-each-hit hill climbing: each round takes the passes where the
parent's hp dropped (after --after), cuts the parent's presses `back` passes before each hit, plays every variant from there, and makes
the best child the next parent; it stops when no child beats the parent, when the parent takes no more hits, or after --rounds. beam plays [start, stop) in --seg slices: every
beam member gets k/width random draws of `params`, the --width best that live to the slice's end go on; when all die it redraws (3
times), then steps back one slice (m7-uptown2: n slices when that slice has failed n times). score ranks runs that already exist. hits prints the passes where hp dropped. cut drops the presses
from pass P on (with --game-log, by the pass each press really went down at, which a `cd:N+K` press needs). splice (m7-pcplay66) makes
one run across a card: the parent's presses before its save, then the child leg's presses moved onto that run (see splice_press).

Output is short on purpose: one line per round or slice, the --top best rows and the best candidate's paths; everything else goes to
`OUT/summary.tsv` and `OUT/best.json`. After ranking, the big logs of all but the --keep best candidates are deleted (probe.log,
pc_game.log, walker.log: about 6 MB per candidate at step 2). Candidates run under `nice`, --jobs at a time (at most jobs.PC_JOBS),
and every search on this host shares PC_JOBS slots (flock files in $ROUTESEARCH_SLOTS, default /tmp/mml-routesearch-slots-UID), so
two lanes searching at once stay inside the 16-job rule. Not on the farm: a live run needs the walker beside the game.
Exit 0 a ranked result, 1 nothing ran to a score (or beam/climb found nothing alive), 2 a bad spec or arguments. Tests: tests/test_routesearch.py.
"""
import argparse
import concurrent.futures
import fcntl
import itertools
import json
import os
import random
import re
import signal
import subprocess
import sys
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
import jev_run  # noqa: E402
import jobs  # noqa: E402
import livewalk  # noqa: E402
import pressscript  # noqa: E402

BIG_LOGS = ("probe.log", "pc_game.log", "walker.log")
DOWN_RE = re.compile(r"pc_game: press \d+ (\S+) (\S+) down at pass=(\d+)")
SAFE = {"min": min, "max": max, "abs": abs, "int": int, "float": float, "bool": bool, "len": len, "sum": sum, "round": round, "next": next, "any": any, "all": all}


class SpecError(Exception):
    pass


# ---------------------------------------------------------------- what a run's state lines say
def read_states(path):
    """The state lines of a probe.log as dicts ([] when the file is missing)."""
    try:
        with open(path, errors="replace") as f:
            return [jev_run.parse_state_line(line.rstrip("\n")) for line in f if line.startswith("S ")]
    except OSError:
        return []


def playing(states, start=None):
    """The states from the start of play on. A run from a card begins at hp 0 (the title, the Continue, a load; a title demo may show a
    life before it), which is not a death. With `start` (a candidate's from-pass: the parent was alive there), play begins at the last
    rise of hp from 0 at or before it, so a later death stays a death; without it, at the last rise of hp from 0 in the log (a run that
    died and went back to the title then looks alive: give such a search an `alive` that names the stage)."""
    i, low = None, True
    for k, s in enumerate(states):
        hp = s.get("hp")
        if hp is None:
            continue
        if start is not None and s.get("pass", 0) > start and i is not None:
            break
        if hp > 0 and low:
            i = k
        low = hp <= 0
    return states[i:] if i is not None else []


def hit_passes(states, after=0, start=None):
    """The passes where hp dropped (the one that takes it to 0 is the last)."""
    out, prev = [], None
    for s in playing(states, start):
        hp = s.get("hp")
        if hp is None:
            continue
        if prev is not None and hp < prev and s.get("pass", 0) > after:
            out.append(s["pass"])
        if hp <= 0:
            break
        prev = hp
    return out


def at_pass(states, field, pas, default=None):
    """m7-segroute101: a field's value in the last state line at or before pass `pas` (e.g. the life when the boss died); `default`
    when `pas` is None or no line with the field comes that early."""
    if pas is None:
        return default
    v = default
    for s in states:
        if s.get("pass", 0) > pas:
            break
        v = s.get(field, v)
    return v


def names(states, params=None, press_text="", done=False, rc=None, start=None):
    """The names an expression may use, for one candidate."""
    last_s = states[-1] if states else {}
    states = playing(states, start)
    hps = [s["hp"] for s in states if "hp" in s] or ([last_s["hp"]] if "hp" in last_s else [])

    def recs(s):
        return s.get("recs", []) + s.get("shots", [])

    def alive_states():
        for s in states:
            if s.get("hp", 1) <= 0:
                return
            yield s

    def foe_min(kind, before=None):
        # before (m7-segroute101): only the states before that pass (None: all), e.g. the boss's life when a hit came
        lives = [r["life"] for s in alive_states() if before is None or s["pass"] < before for r in recs(s) if r["kind"] == kind]
        return min(lives) if lives else None

    def foe_dead(kind):
        return next((s["pass"] for s in alive_states() if any(r["kind"] == kind and r["life"] <= 0 for r in recs(s))), None)

    def foe_gone(kind):
        seen = False
        for s in alive_states():
            here = any(r["kind"] == kind for r in recs(s))
            if seen and not here:
                return s["pass"]
            seen = seen or here
        return None

    def foe_dmg(*kinds):
        # m7-segroute96: the damage summed over every record of those kinds (pool and index name a record): its highest life
        # seen less its life in the last state the player lived; a record that left the lists counts all of its highest life.
        top, now, last_keys = {}, {}, set()
        for s in alive_states():
            last_keys = set()
            for r in recs(s):
                if r["kind"] in kinds:
                    k = (r.get("pool"), r.get("index"), r["kind"])
                    top[k] = max(top.get(k, 0), r["life"])
                    now[k] = r["life"]
                    last_keys.add(k)
        return sum(top[k] - (max(now[k], 0) if k in last_keys else 0) for k in top)

    def presses_after(button, after):
        n = 0
        for p in pressscript.parse_script(press_text, min_hold=1) if press_text else []:
            m = pressscript.PASS_RE.match(p["spec"])
            n += bool(m and int(m.group(1)) > after and button in p["button"].split("+"))
        return n

    env = dict(SAFE)
    env.update(hp=hps[-1] if hps else 0, hp_min=min(hps) if hps else 0, last_pass=last_s.get("pass", 0), stage=last_s.get("stage"),
               area=last_s.get("area"), hits=len(hit_passes(states, 0, start)), hit_list=hit_passes(states, 0, start), died_at=next((s["pass"] for s in states if s.get("hp", 1) <= 0), None),
               done=done, rc=rc, params=params or {}, foe_min=foe_min, foe_dead=foe_dead, foe_gone=foe_gone, foe_dmg=foe_dmg, presses_after=presses_after,
               last=lambda f, d=None: last_s.get(f, d), p=lambda n, d=None: (params or {}).get(n, d),
               first_pass=lambda f, v: next((s["pass"] for s in states if s.get(f) == v), None),
               at=lambda f, pas, d=None: at_pass(states, f, pas, d),
               first_below=lambda f, v: next((s["pass"] for s in states if f in s and s[f] < v), None),
               min_of=lambda f: min((s[f] for s in states if f in s), default=None),
               max_of=lambda f: max((s[f] for s in states if f in s), default=None))
    return env


def evaluate(expr, env):
    """-> (value, error text or None)."""
    try:
        # the spec is the coder's own file; the names are the globals so that a comprehension in an expression sees them too
        return eval(compile(expr, "<spec>", "eval"), dict(env, __builtins__={})), None
    except Exception as e:  # noqa: BLE001  (any error in a spec expression is the candidate's result, not a crash)
        return None, f"{type(e).__name__}: {e}"


# ---------------------------------------------------------------- press files
def cut_press(text, at, game_log=""):
    """A press script without the presses that go down at pass `at` or later -> (text, kept, dropped, unknown cd: presses kept).

    A `pass:N` press goes down at N. A `cd:N+K` press goes down where `game_log` (the parent's pc_game.log) says; without that line it is
    kept and counted as unknown (the cd: presses are the menu presses at the start of a file)."""
    down = {(m.group(1), m.group(2)): int(m.group(3)) for m in DOWN_RE.finditer(game_log)}
    header = [line[2:] if line.startswith("# ") else line[1:] for line in text.splitlines() if line.startswith("#")]
    keep, dropped, unknown = [], 0, 0
    for p in pressscript.parse_script(text, min_hold=1):
        m = pressscript.PASS_RE.match(p["spec"])
        when = down.get((p["spec"], p["button"]), int(m.group(1)) if m else None)
        if when is None:
            unknown += 1
        if when is not None and when >= at:
            dropped += 1
        else:
            keep.append(p)
    return pressscript.format_script(keep, header, min_hold=1), len(keep), dropped, unknown


def splice_press(parent, save, child, child_log, ready, child_cd, parent_cd, parent_log=""):
    """One press run across a card (m7-pcplay66): the parent's presses that go down before its save pass `save`, then the child's (a
    leg that Continued from the card saved there) moved onto the parent's run -> (text, parent kept, child moved, child dropped).

    `ready` is the child's first pass in control after its Continue (its state there is the parent's at `save`), `child_cd` the child's
    CD request count at `ready` and `parent_cd` the parent's at `save`. A child press that went down before `ready` (the Continue menu,
    presses during the fade-in) is dropped; a `pass:P` press becomes `pass:(P + save - ready)`; a `cd:N+K` press with N <= child_cd
    becomes the `pass:` press where `child_log` (the child's pc_game.log) says it went down, moved the same; a later `cd:N+K` becomes
    `cd:(N + parent_cd - child_cd)+K` (the same loads follow, numbered on from the parent's count). The header is the parent's."""
    head_text, kept, _, _ = cut_press(parent, save, parent_log)
    keep = pressscript.parse_script(head_text, min_hold=1)
    header = [line[2:] if line.startswith("# ") else line[1:] for line in parent.splitlines() if line.startswith("#")]
    down = {(m.group(1), m.group(2)): int(m.group(3)) for m in DOWN_RE.finditer(child_log)}
    off, moved, dropped = save - ready, [], 0
    for p in pressscript.parse_script(child, min_hold=1):
        m, c = pressscript.PASS_RE.fullmatch(p["spec"]), pressscript.CD_RE.fullmatch(p["spec"])
        when = int(m.group(1)) if m else down.get((p["spec"], p["button"]))
        if c and int(c.group(1)) > child_cd:
            if when is not None and when < ready:
                raise ValueError(f"{p['spec']} {p['button']} went down at {when}, before ready {ready}, after CD request {child_cd}")
            moved.append(dict(p, spec=f"cd:{int(c.group(1)) + parent_cd - child_cd}+{c.group(2)}"))
            continue
        if when is None:
            raise ValueError(f"{p['spec']} {p['button']}: no down line in the child's pc_game.log")
        if when < ready:
            dropped += 1
            continue
        moved.append(dict(p, spec=f"pass:{when + off}"))
    return pressscript.format_script(keep + moved, header, min_hold=1), kept, len(moved), dropped


# ---------------------------------------------------------------- variants
def parse_grid(items):
    """['evade.1=0,600', 'jy=-100,null'] -> every combination as a dict."""
    keys, values = [], []
    for item in items:
        if "=" not in item:
            raise SpecError(f"--grid {item!r}: not KEY=V1,V2,...")
        k, vs = item.split("=", 1)
        keys.append(k)
        values.append([_value(v) for v in vs.split(",")])
    return [dict(zip(keys, combo)) for combo in itertools.product(*values)]


def _value(text):
    try:
        return json.loads(text)
    except ValueError:
        return text


def draw(rng, space):
    """One random parameter dict from a `params` space."""
    out = {}
    for k, v in space.items():
        if isinstance(v, list):
            out[k] = rng.choice(v)
        elif isinstance(v, dict) and "int" in v:
            out[k] = rng.randint(*v["int"])
        elif isinstance(v, dict) and "float" in v:
            out[k] = round(rng.uniform(*v["float"]), 4)
        else:
            out[k] = v
    return out


def patch_leg(route, leg, params):
    """A copy of the route with the parameters set in one leg (`a.b` reaches into a dict; None deletes; a `_name` key is a label only).
    `leg` is an index, a list of indices, or "*" (every leg that already holds the key's first part)."""
    route = json.loads(json.dumps(route))
    for key, value in params.items():
        if key.startswith("_"):
            continue
        parts = key.split(".")
        if leg == "*":
            legs = [i for i, l in enumerate(route) if parts[0] in l]
        else:
            legs = leg if isinstance(leg, list) else [leg]
        for i in legs:
            d = route[i]
            for part in parts[:-1]:
                d = d.setdefault(part, {})
            if value is None:
                d.pop(parts[-1], None)
            else:
                d[parts[-1]] = value
    return route


MIN_HOLD = 4   # the game's JEV_MIN_HOLD (src/pc/game/jev_link.c): a shorter reply ends the run with "bad reply"


def check_holds(params_list, where):
    """m7-segroute98: a `hold` below MIN_HOLD (key `hold` or `*.hold`) makes the walker send `A RIGHT 3`, which the game refuses;
    the run stops at once and, as it never took the next hit, was ranked alive and best. Refuse it before anything runs."""
    for params in params_list:
        for k, v in params.items():
            vals = v if isinstance(v, list) else v.get("int", []) if isinstance(v, dict) else [v]
            if k.split(".")[-1] == "hold" and any(isinstance(x, int) and not isinstance(x, bool) and x < MIN_HOLD for x in vals):
                raise SpecError(f"{where}: {k}={v}: a hold below {MIN_HOLD} frames is refused by the game (JEV_MIN_HOLD)")
    return params_list


def variants_of(a, spec, rng):
    if a.grid:
        return check_holds(parse_grid(a.grid), "--grid")
    if a.variants:
        v = json.loads(Path(a.variants).read_text())
        if not isinstance(v, list) or not all(isinstance(x, dict) for x in v):
            raise SpecError(f"{a.variants}: not a JSON list of parameter dicts")
        return check_holds(v, a.variants)
    if a.random:
        if not isinstance(spec.get("params"), dict):
            raise SpecError("--random needs a `params` space in the spec")
        check_holds([spec["params"]], "the spec's params")
        return [draw(rng, spec["params"]) for _ in range(a.random)]
    raise SpecError("give --grid KEY=V1,V2 (repeatable), --variants FILE or --random N")


# ---------------------------------------------------------------- running candidates
class Slots:
    """PC_JOBS host-wide run slots shared by every routesearch on this machine (a flock per slot; a dead process frees its slot)."""

    def __init__(self, count=jobs.PC_JOBS, where=None):
        self.dir = Path(where or os.environ.get("ROUTESEARCH_SLOTS") or f"/tmp/mml-routesearch-slots-{os.getuid()}")
        self.dir.mkdir(parents=True, exist_ok=True)
        self.count = count

    def take(self, stop):
        while not stop.is_set():
            for i in range(self.count):
                f = open(self.dir / f"slot-{i:02d}", "a")
                try:
                    fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
                    return f
                except OSError:
                    f.close()
            stop.wait(2)
        return None


class Runner:
    def __init__(self, spec, out, jobs_n, slots=None):
        self.spec, self.out = spec, Path(out).resolve()
        self.jobs = max(1, min(jobs_n, jobs.PC_JOBS))
        self.slots = slots or Slots()
        self.live, self.lock, self.stop = set(), threading.Lock(), threading.Event()
        runner = spec.get("runner", "livewalk")
        if runner == "livewalk":
            if "route" not in spec:
                raise SpecError("the livewalk runner needs `route` in the spec (and `card1` unless the preamble starts at New Game)")
            route = spec["route"]
            self.route = json.loads((ROOT / route).read_text()) if isinstance(route, str) else route
            self.cmd = None
            try:
                livewalk.check_route(self.route)
            except livewalk.LiveError as e:
                raise SpecError(f"the spec's route: {e}") from None
        elif isinstance(runner, dict) and isinstance(runner.get("cmd"), list):
            self.cmd = runner["cmd"]
        else:
            raise SpecError('`runner` is "livewalk" or {"cmd": [...]}')
        for key in ("score",):
            if not isinstance(spec.get(key), str):
                raise SpecError(f"the spec needs a `{key}` expression")

    def command(self, c):
        d = self.out / c["label"]
        if self.cmd is None:
            route_file = self.out / (c["label"] + ".route.json")
            route_file.parent.mkdir(parents=True, exist_ok=True)
            route_file.write_text(json.dumps(patch_leg(self.route, self.spec.get("leg", -1), c["params"])))
            cmd = [sys.executable, str(HERE / "livewalk.py"), "walk", str(route_file), str(d)] + (["--card1", str(self.spec["card1"])] if self.spec.get("card1") else []) + ["--preamble",
                   str(Path(c["pre"]).resolve()), "--from-pass", str(c["from"]), "--end-pass", str(c["end"]), "--step", str(self.spec.get("step", 2)),
                   "--timeout", str(self.spec.get("timeout", 2400))] + (["--fight"] if self.spec.get("fight") else []) + \
                (["--wrec", str(self.spec["wrec"])] if self.spec.get("wrec") else [])
        else:
            fill = {"params": json.dumps(c["params"]), "out": str(d), "pre": str(Path(c["pre"]).resolve()), "from": c["from"], "end": c["end"],
                    "label": c["label"], "py": sys.executable, "root": str(ROOT)}
            cmd = [str(word).format(**fill) for word in self.cmd]
        return ["nice"] + cmd

    def run_one(self, c):
        d = self.out / c["label"]
        d.mkdir(parents=True, exist_ok=True)
        slot = self.slots.take(self.stop)
        if slot is None:
            return dict(c, rc=None, seconds=0.0, note="stopped")
        t0 = time.time()
        try:
            with open(str(d) + ".log", "w") as log:
                proc = subprocess.Popen(self.command(c), cwd=ROOT, stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
                with self.lock:
                    self.live.add(proc)
                try:
                    rc, note = proc.wait(timeout=self.spec.get("timeout", 2400) + 120), ""
                except subprocess.TimeoutExpired:
                    self._kill(proc)
                    rc, note = None, "timeout"
                finally:
                    with self.lock:
                        self.live.discard(proc)
        except OSError as e:
            rc, note = None, f"could not start: {e}"
        finally:
            slot.close()
        return self.judge(dict(c, rc=rc, seconds=round(time.time() - t0, 1), note=note))

    def judge(self, c):
        """Score a candidate from the files its run left (also used for runs that already exist)."""
        d = self.out / c["label"] if "dir" not in c else Path(c["dir"])
        states = read_states(d / "probe.log")
        try:
            press = (d / "script.txt").read_text()
        except OSError:
            press = ""
        try:
            done = "livewalk: route done" in Path(str(d) + ".log").read_text(errors="replace")
        except OSError:
            done = False
        c = dict(c, dir=str(d), press=str(d / "script.txt") if press else None, states=len(states))
        if not states:
            try:
                said = [x for x in Path(str(d) + ".log").read_text(errors="replace").splitlines() if x.strip()][-1][:160]
            except (OSError, IndexError):
                said = "nothing in its .log"
            return dict(c, score=None, alive=False, goal=False, cols=[], note=c.get("note") or f"no state lines; its .log ends: {said}")
        env = names(states, c.get("params"), press, done, c.get("rc"), c.get("from"))
        score, err = evaluate(self.spec["score"], env)
        alive, err2 = evaluate(self.spec.get("alive", "hp > 0"), env)
        goal, err3 = evaluate(self.spec["goal"], env) if self.spec.get("goal") else (False, None)
        cols = [evaluate(x, env)[0] for x in self.spec.get("columns", ["hp", "last_pass"])]
        c.update(score=score if isinstance(score, (int, float)) and not isinstance(score, bool) else None, alive=bool(alive), goal=bool(goal),
                 cols=cols, last_pass=env["last_pass"], hit_passes=hit_passes(states, 0, c.get("from")), note=c.get("note") or err or err2 or err3 or "")
        if "label" in c and (d / "probe.log").exists():
            (d / "cand.json").write_text(json.dumps({k: v for k, v in c.items()}, default=str))
        return c

    def run_all(self, cands):
        old = {}
        if threading.current_thread() is threading.main_thread():
            old = {s: signal.signal(s, self._interrupt) for s in (signal.SIGINT, signal.SIGTERM)}
        try:
            with concurrent.futures.ThreadPoolExecutor(self.jobs) as pool:
                return list(pool.map(self.run_one, cands))
        finally:
            for s, h in old.items():
                signal.signal(s, h)

    def _kill(self, proc):
        try:
            os.killpg(proc.pid, signal.SIGKILL)
        except OSError:
            pass
        proc.wait()

    def _interrupt(self, signum, frame):
        self.stop.set()
        with self.lock:
            live = list(self.live)
        for proc in live:
            self._kill(proc)
        raise KeyboardInterrupt

    def prune(self, results, keep):
        """Delete the big logs of every candidate outside the `keep` best (None keeps all) -> bytes freed."""
        if keep is None:
            return 0
        freed = 0
        for c in rank(results)[keep:]:
            for name in BIG_LOGS:
                f = Path(c["dir"]) / name
                if f.exists():
                    freed += f.stat().st_size
                    f.unlink()
        return freed


def rank(results):
    """Best first: a scored candidate before an unscored one, then the higher score."""
    return sorted(results, key=lambda c: (c.get("score") is None, -(c.get("score") or 0), c.get("label", "")))


def rel(path):
    """A path as short as it can be said from here."""
    if not path:
        return "-"
    r = os.path.relpath(path)
    return r if not r.startswith("..") else str(path)


def fmt(v):
    return "-" if v is None else (f"{v:.1f}" if isinstance(v, float) else str(v))


def report(title, results, spec, out, top, t0, freed=0):
    """The short result on stdout; the whole table in OUT/summary.tsv, the winner in OUT/best.json."""
    cols = spec.get("columns", ["hp", "last_pass"])
    ranked = rank(list({c.get("dir", id(c)): c for c in results}.values()))        # a climb's last parent is also one of its children
    failed = sum(c.get("score") is None for c in ranked)
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    head = ["rank", "score", "label", "alive"] + cols + ["params", "note"]
    rows = [[str(i), fmt(c.get("score")), c.get("label", ""), "yes" if c.get("alive") else "no"]
            + [fmt(v) for v in (c.get("cols") or [None] * len(cols))] + [json.dumps(c.get("params") or {}, sort_keys=True), c.get("note", "")] for i, c in enumerate(ranked, 1)]
    (out / "summary.tsv").write_text("\n".join("\t".join(r) for r in [head] + rows) + "\n")
    print(f"routesearch {title}: {len(ranked)} candidates in {(time.time() - t0) / 60:.1f} min, {failed} without a score"
          + (f", {freed / 1e6:.0f} MB of logs pruned" if freed >= 1e6 else "") + f"; table {rel(out / 'summary.tsv')}")
    width = max([len(r[2]) for r in rows[:top]] + [5])
    for r in [head] + rows[:top]:
        print("  " + "  ".join([r[0].rjust(4), r[1].rjust(9), r[2].ljust(width), r[3].ljust(5)] + [x.rjust(8) for x in r[4:4 + len(cols)]])
              + "  " + r[-2][:90] + (f"  [{r[-1][:150]}]" if r[-1] and r is not head and r[1] == "-" else ""))
    best = ranked[0] if ranked and ranked[0].get("score") is not None else None
    if best:
        (out / "best.json").write_text(json.dumps({k: best.get(k) for k in ("label", "score", "alive", "goal", "dir", "press", "params", "from", "end",
                                                                             "pre", "cols", "note")}, indent=1) + "\n")
        print(f"best: {best['label']} score {fmt(best['score'])}{' GOAL' if best.get('goal') else ''}  press {rel(best.get('press'))}")
    return best


# ---------------------------------------------------------------- the searches
def cmd_sweep(a, spec, rng):
    run = Runner(spec, a.out, a.jobs)
    vs = variants_of(a, spec, rng)
    t0 = time.time()
    results = run.run_all([{"label": f"v{i:03d}", "pre": a.pre, "from": a.from_pass, "end": a.end, "params": v} for i, v in enumerate(vs)])
    freed = run.prune(results, a.keep)
    return 0 if report("sweep", results, spec, a.out, a.top, t0, freed) else 1


def cmd_climb(a, spec, rng):
    run = Runner(spec, a.out, a.jobs)
    vs = variants_of(a, spec, rng)
    out, t0 = Path(a.out), time.time()
    parent = run.judge({"dir": a.parent, "params": {}})
    parent["label"] = "parent"
    if a.parent_press:
        parent["press"] = a.parent_press
    if not parent["states"] or not parent.get("press"):
        raise SpecError(f"--parent {a.parent}: needs probe.log, and script.txt or --parent-press")
    after, everything = a.after, []
    for rnd in range(1, a.rounds + 1):
        hits = [h for h in parent["hit_passes"] if h > after][:a.max_hits]
        if not hits:
            print(f"round {rnd}: the parent takes no hit after pass {after}; nothing to branch before")
            break
        try:
            game_log = (Path(parent["dir"]) / "pc_game.log").read_text(errors="replace")
        except OSError:
            game_log = ""
        cands, seen = [], set()
        for h in hits:
            for back in a.backs:
                at = h - back
                if at <= after or at in seen:
                    continue
                seen.add(at)
                text, kept, dropped, unknown = cut_press(Path(parent["press"]).read_text(), at, game_log)
                pre = out / f"r{rnd}" / f"P{at}.pre.press"
                pre.parent.mkdir(parents=True, exist_ok=True)
                pre.write_text(text)
                cands += [{"label": f"r{rnd}/P{at}_v{i:02d}", "pre": str(pre), "from": at, "end": a.end, "params": v, "at": at} for i, v in enumerate(vs)]
        results = run.run_all(cands)
        everything += results
        best = rank(results)[0] if results else None
        better = best is not None and best.get("score") is not None and (parent.get("score") is None or best["score"] > parent["score"])
        print(f"round {rnd}: {len(results)} children of {parent['label']} (score {fmt(parent.get('score'))}, {len(hits)} hits): best "
              f"{best['label'] if best else '-'} {fmt(best.get('score')) if best else '-'}{'' if better else ': no improvement, stopping'}")
        run.prune(results, a.keep)
        if not better:
            break
        parent, after = best, best["at"]                         # a child that reached the goal is still climbed: the score says what is better
    return 0 if report("climb", everything + [parent], spec, a.out, a.top, t0) else 1


def cmd_beam(a, spec, rng):
    if not isinstance(spec.get("params"), dict):
        raise SpecError("beam needs a `params` space in the spec")
    check_holds([spec["params"]], "the spec's params")
    run = Runner(spec, a.out, a.jobs)
    out, t0 = Path(a.out), time.time()
    out.mkdir(parents=True, exist_ok=True)
    slack = max(12, 2 * spec.get("step", 2))
    beam, frm, stack, everything, backs, best = [{"label": "root", "press": a.pre, "score": 0}], a.start, [], [], 0, None
    fails = {}   # m7-uptown2: slice start -> times no draw lived; a slice that fails again backs off one slice further each time
    while frm < a.stop:
        end, alive = min(frm + a.seg, a.stop), []
        for attempt in range(4):
            per = max(1, a.k // len(beam))
            cands = [{"label": f"s{frm}{'_t%d' % attempt if attempt else ''}/b{bi}_{i:02d}", "pre": b["press"], "from": frm, "end": end,
                      "params": draw(rng, spec["params"])} for bi, b in enumerate(beam) for i in range(per)]
            results = run.run_all(cands)
            everything += results
            alive = [c for c in results if c.get("alive") and c.get("score") is not None and c.get("last_pass", 0) >= end - slack]
            run.prune(results, a.keep if a.keep is None else max(a.keep, a.width))
            if alive:
                break
        line = f"{frm}-{end}: {len(alive)}/{len(results)} alive"
        if not alive:
            if not stack or backs >= a.max_back:
                print(line + "; no earlier slice to go back to, stopping" if not stack else line + f"; went back {backs} times, stopping")
                break
            fails[frm] = fails.get(frm, 0) + 1
            for _ in range(min(fails[frm], len(stack))):
                beam, frm = stack.pop()
            backs += 1
            print(line + f" after 4 draws; back to the slice at {frm}")
            continue
        stack.append((beam, frm))
        beam = rank(alive)[:a.width]
        best = beam[0]
        line += f", best {best['label']} score {fmt(best['score'])} " + " ".join(f"{k}={fmt(v)}" for k, v in zip(spec.get("columns", ["hp", "last_pass"]), best["cols"]))
        print(line, flush=True)
        with open(out / "beam.log", "a") as f:
            f.write(line + "\n")
        if best.get("goal"):
            print(f"goal reached at pass {best.get('last_pass')}")
            break
        frm = end
    if best is None:
        print("routesearch beam: nothing lived through the first slice")
        return 1
    # the beam's last best is the result, whatever an earlier slice scored: only it reached this far
    (out / "best.json").write_text(json.dumps({k: best.get(k) for k in ("label", "score", "alive", "goal", "dir", "press", "params", "from", "end",
                                                                         "pre", "cols", "last_pass")}, indent=1) + "\n")
    print(f"routesearch beam: {len(everything)} candidates in {(time.time() - t0) / 60:.1f} min; reached pass {best.get('last_pass')}"
          f"{' GOAL' if best.get('goal') else ''}; best {best['label']} press {rel(best.get('press'))}; slices {rel(out / 'beam.log')}")
    return 0


def cmd_score(a, spec, rng):
    run = Runner(dict(spec, runner={"cmd": []}), ".", 1)
    results = [dict(run.judge({"dir": d, "params": {}}), label="/".join(Path(d).parts[-2:])) for d in a.dirs]
    return 0 if report("score", results, spec, a.out or Path(a.dirs[0]).parent, a.top, time.time()) else 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0], epilog="The docstring at the top of this file is the manual.")
    sub = ap.add_subparsers(dest="cmd", required=True)

    def common(p, variants=False):
        p.add_argument("--jobs", type=int, default=8)
        p.add_argument("--top", type=int, default=10)
        p.add_argument("--keep", default="10", help="keep the big logs of this many best candidates (`all`: every one)")
        p.add_argument("--seed", type=int, default=1)
        if variants:
            p.add_argument("--grid", action="append", default=[], metavar="KEY=V1,V2")
            p.add_argument("--variants")
            p.add_argument("--random", type=int, default=0)
    p = sub.add_parser("sweep")
    p.add_argument("spec"), p.add_argument("out"), p.add_argument("--pre", required=True)
    p.add_argument("--from", dest="from_pass", type=int, required=True), p.add_argument("--end", type=int, required=True)
    common(p, True)
    p = sub.add_parser("climb")
    p.add_argument("spec"), p.add_argument("out"), p.add_argument("--parent", required=True), p.add_argument("--parent-press")
    p.add_argument("--end", type=int, required=True), p.add_argument("--after", type=int, default=0)
    p.add_argument("--backs", type=lambda s: [int(x) for x in s.split(",")], default=[40, 100])
    p.add_argument("--max-hits", type=int, default=8), p.add_argument("--rounds", type=int, default=6)
    common(p, True)
    p = sub.add_parser("beam")
    p.add_argument("spec"), p.add_argument("out"), p.add_argument("--pre", required=True)
    p.add_argument("--start", type=int, required=True), p.add_argument("--stop", type=int, required=True)
    p.add_argument("--seg", type=int, default=300), p.add_argument("--k", type=int, default=24), p.add_argument("--width", type=int, default=4)
    p.add_argument("--max-back", type=int, default=5)
    common(p)
    p = sub.add_parser("score")
    p.add_argument("spec"), p.add_argument("dirs", nargs="+"), p.add_argument("--out")
    common(p)
    p = sub.add_parser("hits")
    p.add_argument("probe"), p.add_argument("--after", type=int, default=0)
    p = sub.add_parser("cut")
    p.add_argument("press"), p.add_argument("at", type=int), p.add_argument("--game-log"), p.add_argument("-o", "--out", required=True)
    p = sub.add_parser("splice")
    p.add_argument("parent"), p.add_argument("save", type=int), p.add_argument("child"), p.add_argument("--parent-log", default="")
    p.add_argument("--child-log", required=True), p.add_argument("--ready", type=int, required=True)
    p.add_argument("--child-cd", type=int, required=True), p.add_argument("--parent-cd", type=int, required=True)
    p.add_argument("-o", "--out", required=True)
    a = ap.parse_args(argv)
    try:
        if a.cmd == "splice":
            plog = Path(a.parent_log).read_text(errors="replace") if a.parent_log else ""
            text, kept, moved, dropped = splice_press(Path(a.parent).read_text(), a.save, Path(a.child).read_text(),
                                                      Path(a.child_log).read_text(errors="replace"), a.ready, a.child_cd, a.parent_cd, plog)
            Path(a.out).write_text(text)
            print(f"splice at pass {a.save}: parent kept {kept}, child moved {moved} (by {a.save - a.ready} passes, "
                  f"cd +{a.parent_cd - a.child_cd}), dropped {dropped} before ready {a.ready}")
            return 0
        if a.cmd == "hits":
            states = read_states(a.probe)
            if not states:
                raise SpecError(f"{a.probe}: no state lines")
            hits = hit_passes(states, a.after)
            print(f"{len(hits)} hits after pass {a.after}: {' '.join(map(str, hits))}; hp {states[-1].get('hp')} at pass {states[-1].get('pass')}")
            return 0
        if a.cmd == "cut":
            log = Path(a.game_log).read_text(errors="replace") if a.game_log else ""
            text, kept, dropped, unknown = cut_press(Path(a.press).read_text(), a.at, log)
            Path(a.out).write_text(text)
            print(f"cut at pass {a.at}: kept {kept}, dropped {dropped}" + (f", {unknown} cd: presses kept without a pc_game.log line" if unknown else ""))
            return 0
        a.keep = None if a.keep == "all" else int(a.keep)
        spec = json.loads(Path(a.spec).read_text())
        if not isinstance(spec, dict):
            raise SpecError(f"{a.spec}: not a JSON object")
        return {"sweep": cmd_sweep, "climb": cmd_climb, "beam": cmd_beam, "score": cmd_score}[a.cmd](a, spec, random.Random(a.seed))
    except (SpecError, pressscript.ScriptError, OSError, ValueError) as e:
        print(f"routesearch: {e}", file=sys.stderr)
        return 2
    except KeyboardInterrupt:
        print("routesearch: interrupted, the running candidates were killed", file=sys.stderr)
        return 130


if __name__ == "__main__":
    sys.exit(main())

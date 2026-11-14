#!/usr/bin/env python3
"""The live walker: route legs that react to the game's pool records (m7-segroute60; docs/playthrough/4-maingate-ending.md, P-S60).

`doorroute.py walk` steers by the player's point and one foe (the HUD row, or the nearest record of one selector set). A rand-driven fight
(sub-city 1's roofs: three roof records 0x0E and their walking kind-0x02 parts) needs more: which records are in the pools now, where each
one is, which one R2 locks. `pc_game --jev-recs` puts that on every state line (`lk=` the lock target, `recs=` every in-use record of the
pools D_8009F108 and D_800C3580; src/pc/game/jev_link.h), and the legs below read it. The walker answers each state line live; the presses it
used come out as an ordinary press file (`--press-out`), and `cdfy` rewrites its pass moments as `cd:N+K` moments from a replay, so the
release check replays the route deterministically with no walker.

  livewalk.py walk ROUTE.json OUTDIR --card1 MCD --preamble PRESS --from-pass P --end-pass E [--press-out FILE] [--header LINE ...]
  livewalk.py cdfy SCRIPT OUT --card1 MCD --end-pass E [--from-pass P]

Nothing from the disc is kept: the route (JSON) holds points, selectors and button names; the press file holds button timings.

Legs (each a JSON object; doorroute.Walker's walking legs and acts CIRCLE / THROUGH / SHOOT / FIGHT / KITE / WAIT work as there):
- {"act": "HUNT", "kinds": [2], "fire": D, "aim": E, "seq": [...], "n": N, "all": true, "near": [X, Z], "wake": true}
  picks the nearest live record (life > 0) of those selectors (to "near" when given, else to the player; with "within": R only records
  within R of that point count), walks toward it until it is
  within D units (default 1200), turns to it with L1 / R1 to within E yaw units (default 60; 0: no turn, R2's lock turns the player),
  and cycles the fire presses `seq` (default ["R2+TRIANGLE 12"]) until that record leaves the pool or its life is 0. With "all" it
  picks the next one until none is left. Records whose run bit is 0 (asleep, the picker of --jev-foe-sel skips them) count unless
  "wake" is false. Ends the run with `Q` after N steps (default 1500) unless "soft" is true (then it goes on to the next leg).
- {"act": "AIMAT", "at": [X, Z], "aim": E, "seq": [...], "once": true, "until": {"kinds": [14], "near": [X, Z], "r": R}, "n": N}
  turns to the point with 4-pass L1 / R1 presses to within E (default 20) and then plays `seq` once ("once") or in a cycle. With
  "until" the leg ends when the record of those selectors nearest that point (within R, default 400; chosen at the leg's start) is
  gone ("all": true: when no live record of those selectors is within R of the point any more, whichever and wherever they were);
  it ends the run with `Q` when that is not so after N steps (default 400) or after a "once" sequence.
- {"act": "SEQ", "seq": [...]}: the presses in turn, once.
- {"act": "UNTIL", "empty": true, "n": N}: waits (nothing pressed) until both pools are empty, or `Q` after N steps (default 300).
- {"act": "TURN", "yaw": Y, "tol": T}: L1 / R1 4-pass presses until the yaw is within T (default 40) of Y.

A press is "BUTTONS HOLD" ("- 6": nothing for 6 passes, the step's own length). The walker's log (OUTDIR/walker.log) gives each state's
player point, the lock target and the leg's target record.
"""
import argparse
import json
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import doorroute  # noqa: E402

DEFAULT_FIRE = ["R2+TRIANGLE 12"]


class LiveError(Exception):
    pass


def live_records(s, kinds=None, wake=True):
    """The records of the state's `recs` with life above 0 (of the selectors `kinds` when given; asleep ones only with wake)."""
    out = []
    for r in s.get("recs", []):
        if r["life"] <= 0 or (kinds is not None and r["kind"] not in kinds) or (not wake and not r["run"]):
            continue
        out.append(r)
    return out


def find(s, key):
    """The live record of (pool, index, kind) `key`, or None."""
    for r in s.get("recs", []):
        if (r["pool"], r["index"], r["kind"]) == key and r["life"] > 0:
            return r
    return None


def nearest(recs, x, z):
    return min(recs, key=lambda r: (r["x"] - x) ** 2 + (r["z"] - z) ** 2) if recs else None


def key_of(r):
    return (r["pool"], r["index"], r["kind"])


def aim_err(s, tx, tz):
    """The yaw error (wrapped, L1 lowers the yaw, R1 raises it) from the player's facing to the point."""
    return doorroute.yaw_wrap(doorroute.yaw_to(tx - s["x"], tz - s["z"]) - s["yaw"])


class LiveWalker(doorroute.Walker):
    """doorroute.Walker plus the record legs above."""

    def __init__(self, route, fight=False, log=None):
        # an act leg with no point acts at once (doorroute's convention: a point 0, 0 and radius 100000)
        route = [dict(leg, x=leg.get("x", 0), z=leg.get("z", 0), r=leg.get("r", 10 ** 9)) if "act" in leg and "x" not in leg else leg
                 for leg in route]
        super().__init__(route, fight=fight, log=None)
        self.rlog = log
        self.target = None       # the leg's record key (pool, index, kind)
        self.si = 0              # the position in a leg's press sequence
        self.aimed = False       # an AIMAT leg finished turning
        self.kills = []          # (pass, key, leg) of each target that left the pool

    def __call__(self, s):
        r = self.decide(s)
        if self.rlog is not None:
            recs = s.get("recs", [])
            self.rlog.write(f"{s['pass']} i={self.i} ph={self.phase} x={s['x']} y={s['y']} z={s['z']} yaw={s['yaw']} hp={s['hp']} "
                            f"msg={s['msg']} st={s['stage']} ar={s.get('area')} lk={s.get('lk')} n={len(recs)} t={self.target} -> {r}\n")
        return r

    def next_leg(self):
        self.target, self.si, self.aimed = None, 0, False
        return super().next_leg()

    def act(self, s, leg):
        a = leg.get("act")
        if a == "HUNT":
            return self.hunt_leg(s, leg)
        if a == "AIMAT":
            return self.aim_leg(s, leg)
        if a == "SEQ":
            return self.seq_leg(s, leg)
        if a == "UNTIL":
            self.k += 1
            if not s.get("recs"):
                return self.next_leg()
            return "A - 6" if self.k <= leg.get("n", 300) else "Q the pools did not empty"
        if a == "TURN":
            err = doorroute.yaw_wrap(leg["yaw"] - s["yaw"])
            if abs(err) <= leg.get("tol", 40):
                return self.next_leg()
            self.k += 1
            return f"A {'R1' if err > 0 else 'L1'} 4" if self.k <= 200 else "Q the turn did not end"
        return super().act(s, leg)

    def seq_leg(self, s, leg):
        seq = leg["seq"]
        if self.si >= len(seq):
            return self.next_leg()
        self.si += 1
        return "A " + seq[self.si - 1]

    def hunt_leg(self, s, leg):
        kinds = leg.get("kinds")
        wake = leg.get("wake", True)
        if self.target is not None and find(s, self.target) is None:
            self.kills.append((s["pass"], self.target, self.i))
            self.target, self.si = None, 0
            if not leg.get("all"):
                return self.next_leg()
        if self.target is None:
            px, pz = leg.get("near", (s["x"], s["z"]))
            cand = [r for r in live_records(s, kinds, wake) if math.hypot(r["x"] - px, r["z"] - pz) <= leg.get("within", 1e9)]
            if not cand:
                return self.next_leg()
            self.target = key_of(nearest(cand, px, pz))
        self.k += 1
        if self.k > leg.get("n", 1500):
            return self.next_leg() if leg.get("soft") else f"Q hunt {self.target} not done"
        r = find(s, self.target)
        dx, dz = r["x"] - s["x"], r["z"] - s["z"]
        d = math.hypot(dx, dz) or 1.0
        if d > leg.get("fire", 1200):
            self.si = 0
            return self.walk_press(s, dx / d, dz / d)
        tol = leg.get("aim", 60)
        if tol:
            err = aim_err(s, r["x"], r["z"])
            if abs(err) > tol:
                self.si = 0
                return f"A {'R1' if err > 0 else 'L1'} {6 if abs(err) > 3 * tol else 4}"
        seq = leg.get("seq", DEFAULT_FIRE)
        self.si += 1
        return "A " + seq[(self.si - 1) % len(seq)]

    def aim_leg(self, s, leg):
        until = leg.get("until")
        if until is not None and until.get("all"):
            # every record of those selectors within R of the point gone (the parts that walk into a held beam)
            ux, uz = until.get("near", leg["at"])
            if not [r for r in live_records(s, until.get("kinds")) if math.hypot(r["x"] - ux, r["z"] - uz) <= until.get("r", 400)]:
                return self.next_leg()
        elif until is not None:
            if self.target is None and self.k == 0:
                ux, uz = until.get("near", leg["at"])
                cand = [r for r in live_records(s, until.get("kinds")) if math.hypot(r["x"] - ux, r["z"] - uz) <= until.get("r", 400)]
                if not cand:
                    return self.next_leg()            # already gone
                self.target = key_of(nearest(cand, ux, uz))
            if self.target is not None and find(s, self.target) is None:
                self.kills.append((s["pass"], self.target, self.i))
                return self.next_leg()
        self.k += 1
        if self.k > leg.get("n", 400):
            return f"Q aim leg {self.i} not done" if until is not None else self.next_leg()
        tx, tz = leg["at"]
        if not self.aimed:
            err = aim_err(s, tx, tz)
            if abs(err) > leg.get("aim", 20) and self.k <= 150:
                return f"A {'R1' if err > 0 else 'L1'} 4"
            self.aimed = True
        seq = leg["seq"]
        if leg.get("once") and self.si >= len(seq):
            if until is not None:
                return f"Q aim leg {self.i}: the sequence ended with the record alive"
            return self.next_leg()
        self.si += 1
        return "A " + seq[(self.si - 1) % len(seq)]


# ---- press moments ---------------------------------------------------------------------------------------------------------------

PRESS_RE = re.compile(r"^pc_game: press (\d+) (\S+) \S+ down at pass=(\d+) cd=(\d+) since=(\d+) ", re.M)


def cd_moments(script_text, log_text):
    """The script with each `pass:P` moment replaced by the `cd:N+K` moment its press fired at in a replay's log (pc_game's
    `press <index> <moment> <buttons> down at pass= cd= since=` lines; index 1 is the script's first press). A press whose CD count
    since is 0 (fired on the request's own pass, which `cd:N+K` cannot name) stays a pass moment. Returns (text, changed, kept)."""
    fired = {}
    for m in PRESS_RE.finditer(log_text):
        fired.setdefault(int(m.group(1)), (m.group(2), int(m.group(3)), int(m.group(4)), int(m.group(5))))
    out, n, changed, kept = [], 0, 0, 0
    for line in script_text.splitlines():
        if not line.strip() or line.lstrip().startswith("#"):
            out.append(line)
            continue
        n += 1
        spec = line.split()[0]
        if spec.startswith("pass:"):
            if n not in fired:
                raise LiveError(f"press {n} ({line.strip()}) did not fire in the replay")
            moment, at, cd, since = fired[n]
            if moment != spec or int(spec[5:]) != at:
                raise LiveError(f"press {n}: the replay fired {moment} at pass {at}, the script says {spec}")
            if cd >= 1 and since >= 1:
                line = f"cd:{cd}+{since}" + line[len(spec):]
                changed += 1
            else:
                kept += 1
        out.append(line)
    return "\n".join(out) + "\n", changed, kept


# ---- the commands ------------------------------------------------------------------------------------------------------------

def cmd_walk(a):
    import jev_pcrun  # noqa: E402  (the PC backend; imported here so the tests need no build)
    import jev_play  # noqa: E402
    import pressscript  # noqa: E402
    route = json.loads(Path(a.route).read_text())
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    pre = jev_play.load_script_file(a.preamble, min_hold=1)
    with open(out / "walker.log", "w") as log:
        w = LiveWalker(route, fight=a.fight, log=log)
        res = jev_pcrun.run_pc("live", pre, out, end_pass=a.end_pass, from_pass=a.from_pass, step=a.step, decide=w, timeout=a.timeout,
                               foe=True, card1=a.card1, cd_timing="cpu", recs=True)
    end = res.log["end"] or {}
    acts = [(p, b, h) for p, b, h in res.log["acts"] if b != "-"]
    presses = jev_play.presses_from_acts(pre, acts)
    head = [f"livewalk.py walk {a.route} from pass {a.from_pass} (preamble {a.preamble})",
            "end " + " ".join(f"{k}={end.get(k)}" for k in ("pass", "stage", "area", "x", "y", "z", "hp", "reason"))]
    (out / "script.txt").write_text(pressscript.format_script(presses, head, min_hold=1))
    if a.press_out:
        Path(a.press_out).write_text(pressscript.format_script(presses, a.header + head, min_hold=1))
    done = w.i >= len(route)
    print(f"livewalk: {'route done' if done else 'route not done'}: leg {w.i} of {len(route)}, kills {w.kills}, end pass {end.get('pass')} "
          f"stage {end.get('stage')} area {end.get('area')} at ({end.get('x')}, {end.get('y')}, {end.get('z')}) hp {end.get('hp')}, "
          f"stop: {res.stop_reason}")
    return 0 if done else 1


def cmd_cdfy(a):
    import jev_pcrun  # noqa: E402
    import jev_play  # noqa: E402
    text = Path(a.script).read_text()
    presses = jev_play.load_script_file(a.script, min_hold=1)
    work = Path(a.out).with_suffix(".cdfy")
    res = jev_pcrun.run_pc("replay", presses, work, end_pass=a.end_pass, from_pass=a.from_pass, step=a.step, card1=a.card1,
                           cd_timing="cpu", timeout=a.timeout)
    log = (work / "pc_game.log").read_text(errors="replace")
    new, changed, kept = cd_moments(text, log)
    Path(a.out).write_text(new)
    print(f"livewalk: cdfy: {changed} moments rewritten, {kept} kept as pass moments; replay stop: {res.stop_reason}")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    w = sub.add_parser("walk")
    w.add_argument("route")
    w.add_argument("out")
    w.add_argument("--card1", type=Path, required=True, help="start from this card (Continue in the preamble), writes only in scratch")
    w.add_argument("--preamble", required=True)
    w.add_argument("--from-pass", type=int, required=True)
    w.add_argument("--end-pass", type=int, required=True)
    w.add_argument("--step", type=int, default=6)
    w.add_argument("--timeout", type=float, default=3000)
    w.add_argument("--fight", action="store_true", help="doorroute's hit burst (R2 + SQUARE after a hit) outside FIGHT / KITE legs")
    w.add_argument("--press-out")
    w.add_argument("--header", nargs="*", default=[])
    c = sub.add_parser("cdfy")
    c.add_argument("script")
    c.add_argument("out")
    c.add_argument("--card1", type=Path, required=True)
    c.add_argument("--end-pass", type=int, required=True)
    c.add_argument("--from-pass", type=int, default=0)
    c.add_argument("--step", type=int, default=60)
    c.add_argument("--timeout", type=float, default=3000)
    a = ap.parse_args(argv)
    try:
        return {"walk": cmd_walk, "cdfy": cmd_cdfy}[a.cmd](a)
    except (OSError, LiveError, json.JSONDecodeError) as e:
        print(f"livewalk: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())

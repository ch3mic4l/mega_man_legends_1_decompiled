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
- {"act": "HUNT", "kinds": [2], "fire": D, "aim": E, "seq": [...], "n": N, "all": true, "near": [X, Z], "wake": true,
  "dodge": {"shot": [9], "r": R, "side": 0, "jump": D}, "spot": {"x": X, "z": Z, "r": R}, "back": B}
  picks the nearest live record (life > 0) of those selectors (to "near" when given, else to the player; with "within": R only records
  within R of that point count), walks toward it until it is
  within D units (default 1200), turns to it with L1 / R1 to within E yaw units (default 60; 0: no turn, R2's lock turns the player),
  and cycles the fire presses `seq` (default ["R2+TRIANGLE 12"]) until that record leaves the pool or its life is 0. With "all" it
  picks the next one until none is left. Records whose run bit is 0 (asleep, the picker of --jev-foe-sel skips them) count unless
  "wake" is false. Ends the run with `Q` after N steps (default 1500) unless "soft" is true (then it goes on to the next leg).
  M7-segroute90: "shots": true hunts the `shots=` items of those selectors instead (life is not read; killed = gone from the list).
- {"kill": [DX, DZ], "r": R, ...}: a walking leg whose point is the last HUNT kill's point plus (DX, DZ), set when the leg starts
  (m7-segroute100: walking over a killed foe's zenny drops); with no kill yet it keeps its own "x" / "z".
- any leg's "yawoff": N (m7-segroute100): N is added to the yaw the leg steers from, for a room where the d-pad moves the player as
  if it faced elsewhere (the Main Gate's area 8: 0x800, the camera in front of him).
- {"act": "AIMAT", "at": [X, Z], "aim": E, "seq": [...], "once": true, "until": {"kinds": [14], "near": [X, Z], "r": R}, "n": N}
  turns to the point with 4-pass L1 / R1 presses to within E (default 20) and then plays `seq` once ("once") or in a cycle. With
  "until" the leg ends when the record of those selectors nearest that point (within R, default 400; chosen at the leg's start) is
  gone ("all": true: when no live record of those selectors is within R of the point any more, whichever and wherever they were);
  it ends the run with `Q` when that is not so after N steps (default 400) or after a "once" sequence.
- {"act": "SEQ", "seq": [...]}: the presses in turn, once.
- {"act": "UNTIL", "empty": true, "n": N}: waits (nothing pressed) until both pools are empty, or `Q` after N steps (default 300).
- {"act": "TURN", "yaw": Y, "tol": T}: L1 / R1 4-pass presses until the yaw is within T (default 40) of Y.
- {"act": "DODGE", "boss": [19], "jump": [5], "shot": [48], "r": R, "seq": [...], "lock": true, "n": N} (m7-segroute62): fights the
  boss record and runs across the line of its jump (boss sub-mode in "jump") or of an approaching shot (`shots=` items, pc_game
  --jev-recs), firing `seq` otherwise; ends when the boss record is gone (see LiveWalker.dodge_leg). M7-segroute64, timed by the
  passes since the boss entered its sub-mode: "jumps" {sub: T} jumps once T passes in, "still" {sub: [[from, to], ...]} fires
  without dodging, "flee" {sub: [[from, to, R], ...]} runs straight away from the boss until R from it. M7-segroute68: "heal"
  {"below": H, "seq": [...]}: once life is below H, plays those presses in turn, once (the START screen's Energy Canteen; the
  message taps are held off while they play), then fights on; m7-segroute100: not while the state line says canteen 0. M7-segroute82: "sseq" {sub: [...]} fires those presses instead of
  `seq` while the boss is in that sub-mode. M7-segroute86: "mark" {"shot": [kinds], "r": R}: a shot of those kinds within R,
  moving or not, makes the player run straight away from it, before every other rule.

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
        # m7-segroute86: a DODGE leg's "r" is its shot radius, not a walk radius, so a DODGE leg with no point acts at once wherever
        # the player is (it used to walk to within "r" of 0, 0 first: every branch that started farther out walked toward the
        # middle for a while, ignoring the boss)
        route = [dict(leg, x=leg.get("x", 0), z=leg.get("z", 0), r=leg.get("r", 10 ** 9), _here=leg.get("act") == "DODGE")
                 if "act" in leg and "x" not in leg else leg for leg in route]
        super().__init__(route, fight=fight, log=None)
        self.here_phase()
        self.rlog = log
        self.target = None       # the leg's record key (pool, index, kind)
        self.si = 0              # the position in a leg's press sequence
        self.aimed = False       # an AIMAT leg finished turning
        self.dg_heal = None      # m7-segroute68: a DODGE leg's heal presses played so far (None: not started)
        self.kills = []          # (pass, key, leg) of each target that left the pool
        self.last_t = {}         # m7-segroute100: a HUNT target's last seen point, by its key
        self.kill_at = None      # m7-segroute100: the point of the last HUNT kill (a "kill" leg walks to it)
        self.shotprev = {}       # a DODGE leg's shots on the previous step: (pool, index) -> (x, z)

    def __call__(self, s):
        r = None
        off = self.route[self.i].get("yawoff") if self.i < len(self.route) else None
        if off:
            # m7-segroute100: a leg's "yawoff" is added to the yaw it steers from (the Main Gate's area 8, after its foe: the d-pad
            # moved the player as if facing yaw + 0x800, the camera in front of him); the log shows the offset yaw
            s = dict(s, yaw=(s["yaw"] + off) & 0xFFF)
        dg =self.route[self.i].get("dodge") if self.i < len(self.route) and self.route[self.i].get("act") != "HUNT" else None
        if dg:
            # m7-segroute62: any leg with "dodge" ({"shot": [kinds], "r": R, "side": 0|1|-1, "hold": H}, as HUNT's) steps out of a shot
            # of those selectors coming at the player within R first, and goes on with the leg afterwards
            th = self.shot_threat(s, dg.get("shot", []), dg.get("r", 700))
            if th is not None:
                r = self.dodge_press(s, th, dg)
        if r is None:
            r = self.decide(s)
        if self.rlog is not None:
            recs = s.get("recs", [])
            self.rlog.write(f"{s['pass']} i={self.i} ph={self.phase} x={s['x']} y={s['y']} z={s['z']} yaw={s['yaw']} hp={s['hp']} "
                            f"msg={s['msg']} st={s['stage']} ar={s.get('area')} lk={s.get('lk')} n={len(recs)} t={self.target} -> {r}\n")
        return r

    def next_leg(self):
        self.target, self.si, self.aimed, self.dg_heal = None, 0, False, None
        # m7-segroute64 (segroute62 review P2): each fight starts clean, so a DODGE leg's area-change test only compares its own
        # positions, and the boss tracking (sub-mode, height, jump, side) does not carry over from the previous fight
        self.fpos = None
        if self.i < len(self.route) and self.route[self.i].get("act") == "DODGE":
            self.shotprev = {}   # only after a fight: a walking leg's dodge keeps its shot history across legs
        for k in ("dg_by", "dg_sub", "dg_since", "dg_jumped", "dg_threat", "dg_side", "dg_tjump"):
            self.__dict__.pop(k, None)
        r = super().next_leg()
        if self.i < len(self.route) and "kill" in self.route[self.i] and self.kill_at is not None:
            # m7-segroute100: a walking leg {"kill": [DX, DZ], "r": R} walks to the last HUNT kill's point plus (DX, DZ) (its drops)
            leg = self.route[self.i]
            leg["x"], leg["z"] = self.kill_at[0] + leg["kill"][0], self.kill_at[1] + leg["kill"][1]
        self.here_phase()
        return r

    def here_phase(self):
        """A point-less DODGE leg starts in its act phase (see __init__)."""
        if self.i < len(self.route) and self.route[self.i].get("_here"):
            self.phase = "act"

    def decide(self, s):
        # m7-segroute68: a DODGE leg's heal presses, once started, are played as written, before doorroute.Walker's message taps
        # (the START screen's menus are questions the taps would answer)
        heal = self.route[self.i].get("heal", {}) if self.i < len(self.route) else {}
        if self.dg_heal is not None and self.dg_heal < len(heal.get("seq", ())):
            # m7-segroute78: the area-change test compares with the latest position, so a knock-back while the menu presses play
            # (dodge_leg is not called then) does not read as the phase's end
            self.fpos = (s["x"], s["z"])
            return self.heal_press(self.route[self.i])
        return super().decide(s)

    def heal_press(self, leg):
        self.dg_heal += 1
        return "A " + leg["heal"]["seq"][self.dg_heal - 1]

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
        if a == "DODGE":
            return self.dodge_leg(s, leg)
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
        # m7-segroute90: "shots": true hunts `shots=` items (their life field is 0) in place of `recs=` records: Clozer area 5's
        # kind-19 crawlers, which the buster's lock-on shoots down; an item counts as killed when it leaves the list
        if leg.get("shots"):
            find_t = lambda s, key: next((r for r in s.get("shots", []) if key_of(r) == key), None)
            pick = lambda s: [r for r in s.get("shots", []) if kinds is None or r["kind"] in kinds]
        else:
            find_t = find
            pick = lambda s: live_records(s, kinds, wake)
        if self.target is not None and find_t(s, self.target) is None:
            last = self.last_t.get(self.target)
            if last is not None:
                self.kill_at = last
            self.kills.append((s["pass"], self.target, self.i))
            self.target, self.si = None, 0
            if not leg.get("all"):
                return self.next_leg()
        if self.target is None:
            px, pz = leg.get("near", (s["x"], s["z"]))
            cand = [r for r in pick(s) if math.hypot(r["x"] - px, r["z"] - pz) <= leg.get("within", 1e9)]
            if not cand:
                return self.next_leg()
            self.target = key_of(nearest(cand, px, pz))
        self.k += 1
        if self.k > leg.get("n", 1500):
            return self.next_leg() if leg.get("soft") else f"Q hunt {self.target} not done"
        dg = leg.get("dodge")
        if dg:
            # m7-segroute62: {"shot": [kinds], "r": R, "side": 0|1|-1, "hold": H}: a shot of those selectors coming at the player within
            # R (Main Gate area 5's turret shots, kind 9) is stepped out of, across its motion (side 0, the default: away from its
            # line), before the hunt goes on
            th = self.shot_threat(s, dg.get("shot", []), dg.get("r", 700))
            if th is not None:
                self.si = 0
                return self.dodge_press(s, th, dg)
        sp = leg.get("spot")
        if sp:
            # m7-segroute62: {"x": X, "z": Z, "r": R}: the hunt fires from within R of this spot (area 3's turrets are hit only from the
            # line z ~ -22250); a dodge steps off it, and the player walks back before aiming again
            sx, sz = sp["x"] - s["x"], sp["z"] - s["z"]
            sd = math.hypot(sx, sz)
            if sd > sp.get("r", 60):
                self.si = 0
                return self.walk_press(s, sx / sd, sz / sd, 4)
        r = find_t(s, self.target)
        self.last_t[self.target] = (r["x"], r["z"])
        dx, dz = r["x"] - s["x"], r["z"] - s["z"]
        d = math.hypot(dx, dz) or 1.0
        if d > leg.get("fire", 1200):
            self.si = 0
            return self.walk_press(s, dx / d, dz / d)
        if d < leg.get("back", 0):
            # m7-segroute62: a foe that hits by contact (the second Main Gate visit's kind-0x3D foes) is kept beyond "back"
            self.si = 0
            return self.walk_press(s, -dx / d, -dz / d)
        tol = leg.get("aim", 60)
        if tol:
            err = aim_err(s, r["x"], r["z"])
            if abs(err) > tol:
                self.si = 0
                return f"A {'R1' if err > 0 else 'L1'} {6 if abs(err) > 3 * tol else 4}"
        seq = leg.get("seq", DEFAULT_FIRE)
        self.si += 1
        return "A " + seq[(self.si - 1) % len(seq)]

    def shot_threat(self, s, kinds, radius):
        """(distance, vx, vz, x, z) of the nearest shot (`shots=` items of the selectors `kinds`) within `radius` of the player that came
        nearer since the previous state line (its motion is (vx, vz)), or None; remembers this line's shots for the next call."""
        prev, now, threat = self.shotprev, {}, None
        for r in s.get("shots", []):
            if r["kind"] not in kinds:
                continue
            k = (r["pool"], r["index"])
            now[k] = (r["x"], r["z"])
            d = math.hypot(r["x"] - s["x"], r["z"] - s["z"])
            if k in prev and d <= radius:
                d0 = math.hypot(prev[k][0] - s["x"], prev[k][1] - s["z"])
                if d < d0 and (threat is None or d < threat[0]):
                    threat = (d, r["x"] - prev[k][0], r["z"] - prev[k][1], r["x"], r["z"])
        self.shotprev = now
        return threat

    def dodge_press(self, s, th, dg):
        """The step out of the threat `th` (shot_threat's tuple) for a leg's `dodge` dict: across its line, and with "jump": D (m7-segroute78)
        also CROSS (a jump) once the shot is within D (a corridor's wall leaves no room to step aside)."""
        r = self.across(s, th[1], th[2], dg.get("side", 0), dg.get("hold", 6), at=(th[3], th[4]))
        if dg.get("jump") and th[0] <= dg["jump"] and r.startswith("A "):
            b, _, h = r[2:].partition(" ")
            r = f"A {b}+CROSS {h}" if b != "-" else f"A CROSS {h}"
        return r

    def across(self, s, vx, vz, side, hold, at=None):
        """A walking press across the line (vx, vz), to its left (side 1) or right (-1) as the world sees it; side 0 with `at` (a point
        on the line, the shot) steps to the side of the line the player is already on (away from it)."""
        n = math.hypot(vx, vz) or 1.0
        px, pz = -vz / n, vx / n
        if not side:
            side = 1 if at is None or px * (s["x"] - at[0]) + pz * (s["z"] - at[1]) >= 0 else -1
            last = getattr(self, "dg_across", None)
            # the previous step of this dodge did not move the player (a wall on that side): keep stepping the other way
            if last and s["pass"] - last[0] <= 4 and math.hypot(s["x"] - last[1], s["z"] - last[2]) < 4:
                last[4] = -last[3]
            if last and s["pass"] - last[0] <= 4 and last[4]:
                side = last[4]
            self.dg_across = [s["pass"], s["x"], s["z"], side, last[4] if last and s["pass"] - last[0] <= 4 else 0]
        return self.walk_press(s, px * side, pz * side, hold)

    def dodge_leg(self, s, leg):
        """A DODGE leg (m7-segroute62): fight a boss record (selectors leg['boss']) and step out of its attacks, read from the state
        line: while the boss is in one of the sub-modes leg['jump'] (its jump at the player's point) and within leg['jr'] (default
        1500), and while a shot (selectors leg['shot'], `shots=` items) within leg['r'] (default 700) came nearer since the previous
        step, the player runs across the threat's line (boss -> player, or the shot's own motion), on the side nearer the point
        leg['home'] (default 0, 0); else it plays the fire presses leg['seq'] in turn (default R2+TRIANGLE 4). The run keeps R2 when
        leg['lock'] (the lock-on keeps the facing on the boss). Ends when no live boss record is left or the player is moved more than
        1,500 units in one step (an area change: the phase is over), or `Q` after leg['n'] steps (default 3000)."""
        boss = live_records(s, leg.get("boss"))
        if self.fpos is not None and abs(s["x"] - self.fpos[0]) + abs(s["z"] - self.fpos[1]) > 1500:
            self.fpos, self.shotprev = None, {}
            self.arrived.append((self.i, s["pass"]))
            return self.next_leg()
        self.fpos = (s["x"], s["z"])
        if self.k > 0 and not boss:
            self.shotprev = {}
            return self.next_leg()
        self.k += 1
        if self.k > leg.get("n", 3000):
            return "Q the dodge leg's boss is alive"
        # m7-segroute68: leg['heal'] {"below": H, "seq": [...]}: once life is below H, play those presses in turn, once (the START
        # screen's Energy Canteen), then fight on
        hl = leg.get("heal")
        # m7-segroute100: not with an empty canteen (a state line's `canteen` 0): START then opens a menu the presses do not close,
        # and the game stays paused (a walker started after the canteen was used, as a search's branch is)
        if hl and self.dg_heal is None and s["hp"] < hl["below"] and s.get("canteen", 1) != 0:
            self.dg_heal = 0
            return self.heal_press(leg)
        threat = self.shot_threat(s, leg.get("shot", []), leg.get("r", 700))
        b = nearest(boss, s["x"], s["z"]) if boss else None
        by0, self.dg_by = getattr(self, "dg_by", None), (b["y"] if b else None)
        if b is not None and b["sub"] != getattr(self, "dg_sub", None):
            self.dg_sub, self.dg_since = b["sub"], s["pass"]       # the pass the boss entered this sub-mode
        # m7-segroute86: leg['mark'] {"shot": [kinds], "r": R}: a shot of those kinds within R of the player, moving or not (the
        # Main Gate's kind-50 missiles fall onto the player's spot), makes the player run away from them: from the sum of their
        # pushes (1/distance each; from the boss for one on the player's spot). Only shots above y mk['air'] (default 0; y points
        # down) count: a landed missile is left alone. Before every other rule
        mk = leg.get("mark")
        if mk:
            vx = vz = 0.0
            for r in s.get("shots", []):
                d = math.hypot(r["x"] - s["x"], r["z"] - s["z"])
                if r["kind"] not in mk.get("shot", []) or d > mk.get("r", 300) or r["y"] >= mk.get("air", 0):
                    continue
                if d < 1:
                    ux, uz = ((s["x"] - b["x"], s["z"] - b["z"]) if b is not None else (0.0, 1.0))
                    un = math.hypot(ux, uz) or 1.0
                    vx, vz = vx + ux / un, vz + uz / un
                else:
                    vx, vz = vx + (s["x"] - r["x"]) / d / d * 100, vz + (s["z"] - r["z"]) / d / d * 100
            if vx or vz:
                n = math.hypot(vx, vz) or 1.0
                self.si = 0
                press = self.walk_press(s, vx / n, vz / n, leg.get("hold", 4))
                # a timed jump (leg['jumps'], below) that falls due now is pressed with the run: jump and run on
                jt = {int(k): v for k, v in leg.get("jumps", {}).items()}.get(b["sub"]) if b is not None else None
                if (jt is not None and s["pass"] - self.dg_since >= jt and getattr(self, "dg_tjump", None) != self.dg_since
                        and press.startswith("A ")):
                    self.dg_tjump = self.dg_since
                    btn, _, _h = press[2:].partition(" ")
                    jb = leg.get("jumpb", "CROSS")
                    press = f"A {btn}+{jb} {leg.get('jumph', 6)}" if btn != "-" else f"A {jb} {leg.get('jumph', 6)}"
                return press
        if b is not None:
            # m7-segroute64: leg['jumps'] {sub-mode: T}: jump once T passes after the boss entered that sub-mode (a landing's shock
            # at a fixed delay); leg['still'] {sub-mode: [[from, to], ...]}: stand and fire then, no dodge (an attack aimed at a mover)
            t = s["pass"] - self.dg_since
            jt = {int(k): v for k, v in leg.get("jumps", {}).items()}.get(b["sub"])
            if jt is not None and t >= jt and getattr(self, "dg_tjump", None) != self.dg_since:
                self.dg_tjump = self.dg_since
                return f"A {leg.get('jumpb', 'CROSS')} {leg.get('jumph', 6)}"
            # leg['flee'] {sub-mode: [[from, to, R], ...]}: run straight away from the boss until R from it (an aimed attack with a
            # range), then stand and fire
            for lo, hi, rr in {int(k): v for k, v in leg.get("flee", {}).items()}.get(b["sub"], []):
                d = math.hypot(b["x"] - s["x"], b["z"] - s["z"])
                if lo <= t <= hi and d < rr:
                    n = d or 1.0
                    self.si = 0
                    return self.walk_press(s, (s["x"] - b["x"]) / n, (s["z"] - b["z"]) / n, leg.get("hold", 4))
            if any(lo <= t <= hi for lo, hi in {int(k): v for k, v in leg.get("still", {}).items()}.get(b["sub"], [])):
                seq = self.fire_seq(leg, b)
                self.si += 1
                return "A " + seq[(self.si - 1) % len(seq)]
        if b is not None and b["sub"] in leg.get("jump", []):
            if by0 is not None and b["y"] <= by0 and b["y"] >= leg.get("ground", -10):
                self.dg_jumped = False                            # on the floor again: the next hop gets its own jump
            # the boss comes down (y up, the y axis points down) below leg['jy']: jump once (its landing shakes the floor)
            if ("jy" in leg and by0 is not None and b["y"] > by0 and b["y"] >= leg["jy"] and not getattr(self, "dg_jumped", False)):
                self.dg_jumped = True
                return f"A {leg.get('jumpb', 'CROSS')} {leg.get('jumph', 6)}"
        else:
            self.dg_jumped = False
        if threat is None and b is not None:
            d = math.hypot(b["x"] - s["x"], b["z"] - s["z"])
            ev = {int(k): v for k, v in leg.get("evade", {}).items()}   # sub-mode -> radius: run across its line there too
            # sub-mode -> [[from, to], ...] passes after the boss entered it: run across its line then (its shots' timing)
            win = {int(k): v for k, v in leg.get("windows", {}).items()}
            t = s["pass"] - self.dg_since
            if ((b["sub"] in leg.get("jump", []) and d <= leg.get("jr", 1500)) or (b["sub"] in ev and d <= ev[b["sub"]])
                    or any(lo <= t <= hi for lo, hi in win.get(b["sub"], []))):
                threat = (d, s["x"] - b["x"], s["z"] - b["z"])
                if leg.get("away"):
                    # run straight away from the boss rather than across its line
                    n = math.hypot(threat[1], threat[2]) or 1.0
                    self.si = 0
                    return self.walk_press(s, threat[1] / n, threat[2] / n, leg.get("hold", 4))
        if threat is not None:
            vx, vz = threat[1], threat[2]
            n = math.hypot(vx, vz) or 1.0
            px, pz = -vz / n, vx / n                     # across the threat's line
            if not getattr(self, "dg_threat", False):
                # a new threat: the side nearer home when the player is more than leg['hr'] (default 300) from it, else the last side
                hx, hz = leg.get("home", (0, 0))
                if math.hypot(hx - s["x"], hz - s["z"]) > leg.get("hr", 300):
                    self.dg_side = 1 if px * (hx - s["x"]) + pz * (hz - s["z"]) >= 0 else -1
                else:
                    self.dg_side = getattr(self, "dg_side", 1)
            self.dg_threat = True
            px, pz = px * self.dg_side, pz * self.dg_side
            self.si = 0
            press = self.walk_press(s, px, pz, leg.get("hold", 4))
            return press.replace("A ", "A R2+", 1) if leg.get("lock") else press
        self.dg_threat = False
        seq = self.fire_seq(leg, b)
        self.si += 1
        return "A " + seq[(self.si - 1) % len(seq)]

    @staticmethod
    def fire_seq(leg, b):
        """The DODGE leg's fire presses: leg['sseq'][sub] in that boss sub-mode (m7-segroute82, from lane6's pcplay54 bench: the
        Machine Buster held in sub-mode 6), else leg['seq']."""
        if b is not None and str(b["sub"]) in leg.get("sseq", {}):
            return leg["sseq"][str(b["sub"])]
        return leg.get("seq", ["R2+TRIANGLE 4"])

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

def log_facts(path, s, keys=("canteen", "canteen_max", "hp_max", "zenny_raw")):
    """m7-segroute100: the state `s` plus the PC route facts (`keys`) of its pass's `S` line in the run's probe log. jev_link.c appends
    them to the log line only (the live FIFO line keeps the shared fields) and writes and flushes that line before it sends the same
    pass down the FIFO, so the log's tail holds it. `s` unchanged when the facts are there already or the line is not found."""
    if all(k in s for k in keys):
        return s
    try:
        with open(path, "rb") as f:
            f.seek(0, 2)
            f.seek(max(0, f.tell() - 16384))
            tail = f.read().decode("ascii", "replace").splitlines()
    except OSError:
        return s
    want = f"S pass={s['pass']} "
    for line in reversed(tail):
        if line.startswith(want):
            facts = dict(kv.split("=", 1) for kv in line.split()[1:] if "=" in kv)
            add = {k: int(facts[k]) for k in keys if k not in s and k in facts and facts[k].lstrip("-").isdigit()}
            return dict(s, **add) if add else s
    return s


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
        res = jev_pcrun.run_pc("live", pre, out, end_pass=a.end_pass, from_pass=a.from_pass, step=a.step,
                               decide=lambda s, probe: w(log_facts(probe, s)), decide_log=True, timeout=a.timeout,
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

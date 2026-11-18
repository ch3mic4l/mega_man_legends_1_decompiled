#!/usr/bin/env python3
"""The live walker: route legs that react to the game's pool records (m7-segroute60; docs/playthrough/4-maingate-ending.md, P-S60).

`doorroute.py walk` steers by the player's point and one foe (the HUD row, or the nearest record of one selector set). A rand-driven fight
(sub-city 1's roofs: three roof records 0x0E and their walking kind-0x02 parts) needs more: which records are in the pools now, where each
one is, which one R2 locks. `pc_game --jev-recs` puts that on every state line (`lk=` the lock target, `recs=` every in-use record of the
pools D_8009F108 and D_800C3580; src/pc/game/jev_link.h), and the legs below read it. The walker answers each state line live; the presses it
used come out as an ordinary press file (`--press-out`), and `cdfy` rewrites its pass moments as `cd:N+K` moments from a replay, so the
release check replays the route deterministically with no walker.

  livewalk.py walk ROUTE.json OUTDIR [--card1 MCD] --preamble PRESS --from-pass P --end-pass E [--press-out FILE] [--header LINE ...]
  livewalk.py cdfy SCRIPT OUT [--card1 MCD] --end-pass E [--from-pass P]

Nothing from the disc is kept: the route (JSON) holds points, selectors and button names; the press file holds button timings.

Legs (each a JSON object; doorroute.Walker's walking legs and acts CIRCLE / THROUGH / SHOOT / FIGHT / KITE / WAIT work as there):
- {"act": "HUNT", "kinds": [2], "fire": D, "aim": E, "seq": [...], "n": N, "all": true, "near": [X, Z], "wake": true,
  "dodge": {"shot": [9], "r": R, "side": 0, "jump": D}, "spot": {"x": X, "z": Z, "r": R}, "back": B}
  (a "dodge" on HUNT or on any walking leg: with "rec": [kinds], m7-pcplay68, `recs=` records of those selectors that come nearer are
  stepped out of like shots)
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
- {"act": "TURN", "yaw": Y, "tol": T, "hold": H, "settle": W, "n": N}: L1 / R1 H-pass presses (default 4), each followed by W passes
  of nothing when W is given (m7-pcplay68: 1-pass taps with a settle land a facing exactly), until the yaw is within T (default 40)
  of Y; `Q` after N steps (default 200).
- {"act": "ORBIT", "boss": [65], "far": F, "close": C, "side": 1, "fire": "SQUARE", "lob": {...}, "n": N} (m7-pcplay69): circles the
  boss at a standoff distance and fires on the move, no R2, and steps across a thrown shot's path; "lock": K (m7-pcplay70) makes
  every K-th step an R2+fire press (see LiveWalker.orbit_leg).
- {"act": "DODGE", "boss": [19], "jump": [5], "shot": [48], "r": R, "seq": [...], "lock": true, "n": N} (m7-segroute62): fights the
  boss record and runs across the line of its jump (boss sub-mode in "jump") or of an approaching shot (`shots=` items, pc_game
  --jev-recs), firing `seq` otherwise; ends when the boss record is gone (see LiveWalker.dodge_leg). M7-segroute64, timed by the
  passes since the boss entered its sub-mode: "jumps" {sub: T} jumps once T passes in, "still" {sub: [[from, to], ...]} fires
  without dodging, "flee" {sub: [[from, to, R], ...]} runs straight away from the boss until R from it. M7-segroute68: "heal"
  {"below": H, "seq": [...]}: once life is below H, plays those presses in turn, once (the START screen's Energy Canteen; the
  message taps are held off while they play), then fights on; m7-segroute100: not while the state line says canteen 0. M7-segroute82: "sseq" {sub: [...]} fires those presses instead of
  `seq` while the boss is in that sub-mode. M7-segroute86: "mark" {"shot": [kinds], "r": R}: a shot of those kinds within R,
  moving or not, makes the player run straight away from it, before every other rule. M7-pcplay69: "lob" {"shot": [kinds], "miss": M,
  "t": T, "speed": V, "hold": H, "lock": true, "fire": "SQUARE"}: a shot of those kinds moving faster than V units a pass whose
  straight path comes within M of the player inside T passes makes the player step across that path (R2 held too with "lock")
  and press the fire button on every other step (LiveWalker.lob_threat); it comes before "mark". "near": D (m7-pcplay69): with no
  threat, a boss farther than D is walked toward (the fire button "near_fire" on every other step) instead of firing from afar.

- a leg's "keep": {"pts": [[X, Z, R], ...], "pieces": {"off": O, "r": R}, "shot": [kinds], "hold": H, "step": D, "max": M} (m7-segroute114,
  the Uptown boss's stage pieces): the boss's line of fire is kept off those discs; with "pieces", also off a disc of radius R centred
  O units up both axes from each piece of the state line's `pieces=` (pc_game --jev-recs) whose d is not yet 0. The source is the point where the newest shot of those kinds was first seen (the stream's
  origin; the state line's foe point before any); the ray from it through the player is the line a missed shot flies on. A dodge picks the
  side whose point after the step leaves that ray clearer of the discs (keep_clear); with no shot to dodge, a ray that comes within a
  disc makes the player step across it, to the clearer side, held H passes (default 6), instead of the leg's own step. The dodge
  side holds in any leg with "dodge", HUNT's own too (m7-segroute114fix3). The step with no shot holds in the act phase only, after a
  pending message or menu is answered and after the act's own arrival, end and step-budget checks and its threat handling, never
  before them (m7-segroute114fix3; the table KEEP_AT says where in each act). A plain walking leg (no "act") takes no keep step.
  A keep step is inserted between the act's own steps, never one of them (m7-segroute114fix4, doorroute's act_step): it changes
  none of the act's counters, press schedule, phase or step budget, so the act's own presses and its end are those it has
  without keep; after M keep steps in a row (default 8) the act takes its own step.

A press is "BUTTONS HOLD" ("- 6": nothing for 6 passes, the step's own length). A route's own presses (`seq`, `sseq`, `heal`'s
`seq`) hold at least 4 passes (m7-pcplay69): the live probe refuses a shorter one (src/pc/game/jev_link.c JEV_MIN_HOLD, the Redux
pad's rule) and ends the run with `bad reply`, so `walk` (and routesearch's spec check) refuses such a route before it starts.
The walker's log (OUTDIR/walker.log) gives each state's player point, the lock target and the leg's target record.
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


MIN_LIVE_HOLD = 4  # src/pc/game/jev_link.c JEV_MIN_HOLD: a live reply's hold below it is `bad reply` (the run ends there)


def route_presses(route):
    """(leg index, where, press) for every press a route plays itself: each leg's `seq`, its `sseq` lists and its `heal`'s `seq`."""
    for i, leg in enumerate(route):
        if not isinstance(leg, dict):
            continue
        lists = [("seq", leg.get("seq"))] + [(f"sseq.{k}", v) for k, v in (leg.get("sseq") or {}).items()]
        if isinstance(leg.get("heal"), dict):
            lists.append(("heal.seq", leg["heal"].get("seq")))
        for where, presses in lists:
            for n, press in enumerate(presses or ()):
                yield i, f"{where}[{n}]", press


def check_route(route):
    """Raise LiveError naming the first press the live probe would refuse: not "BUTTONS HOLD", or a hold below MIN_LIVE_HOLD."""
    if not isinstance(route, list):
        raise LiveError("a route is a JSON list of legs")
    for i, where, press in route_presses(route):
        act = route[i].get("act", "walk")
        parts = str(press).split()
        if len(parts) != 2 or not parts[1].isdigit():
            raise LiveError(f"leg {i} ({act}) {where} {press!r}: not \"BUTTONS HOLD\"")
        if int(parts[1]) < MIN_LIVE_HOLD:
            raise LiveError(f"leg {i} ({act}) {where} {press!r}: hold {parts[1]} is below {MIN_LIVE_HOLD} passes; the live probe "
                            f"refuses it (`bad reply`, src/pc/game/jev_link.c JEV_MIN_HOLD): hold it {MIN_LIVE_HOLD} or more")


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


# where each act takes its keep step (m7-segroute114; m7-segroute114fix3: always after the act's own end checks): every act calls
# keep_step itself, in doorroute (CIRCLE, THROUGH, EXPLORE, SHOOT, FIGHT, KITE, WAIT) or here. m7-segroute114fix4: a keep step is
# inserted between the act's own steps (doorroute act_step puts the act's state back), so it counts against no step budget and
# moves no press schedule; tests/test_keep_invariant.py checks every act and keep_step call site
KEEP_AT = {
    "CIRCLE": "the wait after the presses (after the arrival / k >= 45 check and the k < 120 timeout); never in the turn (it "
              "does not check the arrival, m7-segroute114fix4), one of the three CIRCLE presses or the retry",
    "THROUGH": "after the arrival and step-budget checks, in place of the steer step",
    "EXPLORE": "after the step-budget check, before the bump test (which compares with the walking step before the keep step)",
    "SHOOT": "the aim's turn steps and the shots, after the shot-count end check (the shot index stays: fire, release in turn)",
    "FIGHT": "after the arrival and step-budget checks",
    "KITE": "after the arrival, foe-gone and step-budget checks",
    "WAIT": "after the step-budget check",
    "HUNT": "after the target-gone, no-target and step-budget checks and its dodge, before the spot, walk, aim and fire steps",
    "AIMAT": "after the until (record gone), step-budget and once-sequence-end checks, before the aim and the presses",
    "SEQ": "after the end-of-sequence check, before each press (the press waits)",
    "UNTIL": "after the pools-empty and step-budget checks",
    "DODGE": "after the arrival, boss-gone and step-budget checks, the heal start and every threat (lob, mark, timed jump, flee, "
             "still window, the boss's jump, evade / windows, a shot): before the near walk and the fire presses",
    "ORBIT": "after the boss-gone and step-budget checks and a lob threat, before the orbit step",
    "TURN": "after the facing-reached and step-budget checks",
}


def keep_discs(s, kp):
    """A "keep" dict's discs [[x, z, r], ...] (m7-segroute114): kp['pts'], and with kp['pieces'] {"off": O, "r": R} one disc per piece
    of the state line's `pieces=` whose d is above 0, centred at (x + O, z + O)."""
    out = [list(p) for p in kp.get("pts", [])]
    pc = kp.get("pieces")
    if pc:
        out += [[p["x"] + pc.get("off", 0), p["z"] + pc.get("off", 0), pc.get("r", 500)] for p in s.get("pieces", []) if p["d"] > 0]
    return out


def keep_clear(src, p, pts):
    """How far the ray from `src` through `p` (and on past it) stays outside the discs `pts` ([[x, z, r], ...]): the least
    (distance from a disc's centre to the ray) - r over the discs, negative when the ray crosses one (m7-segroute114: a missed shot
    flies on along it). A disc behind `src` is measured from `src`."""
    vx, vz = p[0] - src[0], p[1] - src[1]
    n = math.hypot(vx, vz) or 1.0
    ux, uz = vx / n, vz / n
    best = math.inf
    for x, z, r in pts:
        t = max(0.0, (x - src[0]) * ux + (z - src[1]) * uz)
        best = min(best, math.hypot(src[0] + ux * t - x, src[1] + uz * t - z) - r)
    return best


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
        self.shotprev = {}       # a DODGE leg's shots on the previous step: (src, pool, index) -> (x, z), src "s" a shot, "r" a record (m7-pcplay68)

    def __call__(self, s):
        r = None
        off = self.route[self.i].get("yawoff") if self.i < len(self.route) else None
        if off:
            # m7-segroute100: a leg's "yawoff" is added to the yaw it steers from (the Main Gate's area 8, after its foe: the d-pad
            # moved the player as if facing yaw + 0x800, the camera in front of him); the log shows the offset yaw
            s = dict(s, yaw=(s["yaw"] + off) & 0xFFF)
        kp = self.route[self.i].get("keep") if self.i < len(self.route) else None
        src = self.keep_source(s, kp) if kp else None
        dg =self.route[self.i].get("dodge") if self.i < len(self.route) and self.route[self.i].get("act") != "HUNT" else None
        if dg:
            # m7-segroute62: any leg with "dodge" ({"shot": [kinds], "r": R, "side": 0|1|-1, "hold": H}, as HUNT's) steps out of a shot
            # of those selectors coming at the player within R first, and goes on with the leg afterwards
            th = self.shot_threat(s, dg.get("shot", []), dg.get("r", 700), dg.get("rec", ()))
            if th is not None and self.fight_jumped(s, self.route[self.i]):
                # m7-segroute113fix (segroute113 review P1): this sample is the armed FIGHT / KITE leg's arrival (moved more than
                # 1,500 units in one step); the leg's own step must see it, so no dodge consumes it
                th = None
            if th is not None:
                r = self.dodge_press(s, th, dg, kp and dict(kp, pts=keep_discs(s, kp)), src)
                if self.route[self.i].get("act") in ("FIGHT", "KITE") and self.fpos is not None:
                    # m7-segroute113: a dodge step skips the leg's own step, so keep its previous position current; else the
                    # "moved more than 1,500 units in one step" arrival rule compares with a point from before the dodge
                    self.fpos = (s["x"], s["z"])
        # m7-segroute114fix (segroute114 review P1): the proactive keep step is the FIGHT / KITE leg's own step (keep_step, called by
        # doorroute's fight_leg / kite_leg after their arrival, end and step-budget checks, and after decide's message and menu
        # handling); here only the source is tracked, on every sample
        self.keep_now = (src, kp) if src is not None else None
        if r is None:
            r = self.decide(s)
        if self.rlog is not None:
            recs = s.get("recs", [])
            self.rlog.write(f"{s['pass']} i={self.i} ph={self.phase} x={s['x']} y={s['y']} z={s['z']} yaw={s['yaw']} hp={s['hp']} "
                            f"msg={s['msg']} st={s['stage']} ar={s.get('area')} lk={s.get('lk')} n={len(recs)} t={self.target} -> {r}\n")
        return r

    def fight_jumped(self, s, leg):
        """True when the sample is the FIGHT / KITE leg's "moved more than 1,500 units in one step" arrival, as fight_leg and kite_leg
        (doorroute) test it: only in the act phase, after the leg's first step, and for a KITE leg with leg['await'] only once the
        foe was seen."""
        if leg.get("act") not in ("FIGHT", "KITE") or self.phase != "act" or self.act_n <= 0 or self.fpos is None:
            return False
        if leg.get("act") == "KITE" and leg.get("await") and not self.foe_seen:
            return False
        return abs(s["x"] - self.fpos[0]) + abs(s["z"] - self.fpos[1]) > 1500

    def next_leg(self):
        self.target, self.si, self.aimed, self.dg_heal = None, 0, False, None
        # m7-segroute64 (segroute62 review P2): each fight starts clean, so a DODGE leg's area-change test only compares its own
        # positions, and the boss tracking (sub-mode, height, jump, side) does not carry over from the previous fight
        self.fpos = None
        if self.i < len(self.route) and self.route[self.i].get("act") == "DODGE":
            self.shotprev = {}   # only after a fight: a walking leg's dodge keeps its shot history across legs
        # m7-pcplay69fix (pcplay69 review P2): the lob and ORBIT state (lob sides and positions, step counts, the orbit's side and
        # last point) is a fight's too, and starts clean with each leg
        for k in ("dg_by", "dg_sub", "dg_since", "dg_jumped", "dg_threat", "dg_side", "dg_tjump",
                  "lobprev", "lob_sides", "lob_n", "orb_side", "orb_last", "orb_stuck", "orb_n", "keep_src", "keep_seen", "keep_now",
                  "keep_run"):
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
        # m7-segroute114fix3 (segroute114fix2 review P2): no keep step here, before the act's checks: each act takes it after them
        # (KEEP_AT)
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
            if self.k > leg.get("n", 300):
                return "Q the pools did not empty"
            r = self.keep_step(s, leg)
            return "A - 6" if r is None else r
        if a == "DODGE":
            return self.dodge_leg(s, leg)
        if a == "ORBIT":
            return self.orbit_leg(s, leg)
        if a == "TURN":
            err = doorroute.yaw_wrap(leg["yaw"] - s["yaw"])
            if abs(err) <= leg.get("tol", 40):
                return self.next_leg()
            self.k += 1
            if self.k > leg.get("n", 200):
                return "Q the turn did not end"
            r = self.keep_step(s, leg)
            if r is not None:
                return r
            # m7-pcplay68: "hold" H (default 4) and "settle" W (default 0): H-pass presses, each followed by W passes of nothing, so
            # short taps can land a facing exactly (the turn lags its press by about 4 passes and speeds up while held)
            if leg.get("settle") and self.k % 2 == 0:
                return f"A - {leg['settle']}"
            return f"A {'R1' if err > 0 else 'L1'} {leg.get('hold', 4)}"
        return super().act(s, leg)

    def seq_leg(self, s, leg):
        seq = leg["seq"]
        if self.si >= len(seq):
            return self.next_leg()
        r = self.keep_step(s, leg)
        if r is not None:
            return r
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
            last = self.last_t.pop(self.target, None)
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
            self.last_t.pop(self.target, None)      # m7-segroute96mergefix: never a point left by an earlier hunt of this slot
        # m7-segroute96mergefix: the target's point is recorded on every sample it is seen, before the dodge and steer-back returns
        # below, so a "kill" leg after it walks to where it really died
        cur = find_t(s, self.target)
        if cur is not None:
            self.last_t[self.target] = (cur["x"], cur["z"])
        self.k += 1
        if self.k > leg.get("n", 1500):
            return self.next_leg() if leg.get("soft") else f"Q hunt {self.target} not done"
        dg = leg.get("dodge")
        if dg:
            # m7-segroute62: {"shot": [kinds], "r": R, "side": 0|1|-1, "hold": H}: a shot of those selectors coming at the player within
            # R (Main Gate area 5's turret shots, kind 9) is stepped out of, across its motion (side 0, the default: away from its
            # line), before the hunt goes on
            th = self.shot_threat(s, dg.get("shot", []), dg.get("r", 700), dg.get("rec", ()))
            if th is not None:
                self.si = 0
                # m7-segroute114fix3 (segroute114fix2 review P3): with the leg's "keep", the side that leaves the line of fire
                # clearer of its discs, as in any other leg with "dodge"
                kn = getattr(self, "keep_now", None)
                return self.dodge_press(s, th, dg, kn and dict(kn[1], pts=keep_discs(s, kn[1])), kn and kn[0])
        r = self.keep_step(s, leg)
        if r is not None:
            return r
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

    def shot_threat(self, s, kinds, radius, rec_kinds=()):
        """(distance, vx, vz, x, z) of the nearest shot (`shots=` items of the selectors `kinds`) within `radius` of the player that came
        nearer since the previous state line (its motion is (vx, vz)), or None; remembers this line's shots for the next call.
        `rec_kinds` (a dodge's "rec", m7-pcplay68): `recs=` records of those selectors count as shots too (Lake area 1's charging
        kind-0x61 records, which a walking leg steps out of like a shot)."""
        prev, now, threat = self.shotprev, {}, None
        items = [("s", r) for r in s.get("shots", []) if r["kind"] in kinds]
        items += [("r", r) for r in s.get("recs", []) if r["kind"] in rec_kinds]
        for src, r in items:
            k = (src, r["pool"], r["index"])
            now[k] = (r["x"], r["z"])
            d = math.hypot(r["x"] - s["x"], r["z"] - s["z"])
            if k in prev and d <= radius:
                d0 = math.hypot(prev[k][0] - s["x"], prev[k][1] - s["z"])
                if d < d0 and (threat is None or d < threat[0]):
                    threat = (d, r["x"] - prev[k][0], r["z"] - prev[k][1], r["x"], r["z"])
        self.shotprev = now
        return threat

    def orbit_leg(self, s, leg):
        """An ORBIT leg (m7-pcplay69, the Uptown boss): circle the boss record (selectors leg['boss']) at a standoff distance and fire
        on the move. No R2: with R2 held the d-pad does not walk (it turns, or with a lock holds the player still), while a plain d-pad
        press strafes with the facing kept on the boss (the game's own lock, `lock=1`) and SQUARE fires toward it. Each step walks the
        tangent of the circle (side leg['side'], default 1), pulled in when the boss is farther than leg['far'] (default 1600) and out
        when nearer than leg['close'] (default 900), with leg['fire'] (default SQUARE) on every other step. A step that moved the
        player less than leg['stuck'] units (default 12) twice running turns the circle the other way (a wall). leg['lob'] (see
        lob_threat) comes first: a thrown shot whose path passes the player is stepped across, away from its line, firing too.
        M7-pcplay70: leg['lock'] = K makes every K-th step with no lob in flight a stand-still R2 press with the fire button (R2 turns
        the player to the boss, so that shot goes at it). Hold leg['hold'] (default 4); give the walk `--step` 4 so that presses do not overlap. Ends when no live boss record is left,
        or `Q` after leg['n'] steps (default 3000)."""
        boss = live_records(s, leg.get("boss"))
        if self.act_n > 0 and not boss:
            return self.next_leg()
        self.k += 1
        if self.k > leg.get("n", 3000):
            return "Q the orbit leg's boss is alive"
        hold, fire = leg.get("hold", 4), leg.get("fire", "SQUARE")
        last = getattr(self, "orb_last", None)
        if last is not None and math.hypot(s["x"] - last[0], s["z"] - last[1]) < leg.get("stuck", 12):
            self.orb_stuck = getattr(self, "orb_stuck", 0) + 1
            if self.orb_stuck >= 2:
                self.orb_side, self.orb_stuck = -getattr(self, "orb_side", leg.get("side", 1)), 0
        else:
            self.orb_stuck = 0
        self.orb_last = (s["x"], s["z"])
        side = getattr(self, "orb_side", leg.get("side", 1))
        self.orb_side = side
        lb = leg.get("lob")
        th = self.lob_threat(s, lb) if lb else None
        if th is None:
            r = self.keep_step(s, leg)
            if r is not None:
                return r
        if th is not None:
            n, sd = math.hypot(th[0], th[1]) or 1.0, self.lob_side(s, lb, th)
            ux, uz = -th[1] / n * sd, th[0] / n * sd
        elif boss:
            b = nearest(boss, s["x"], s["z"])
            rx, rz = s["x"] - b["x"], s["z"] - b["z"]
            d = math.hypot(rx, rz) or 1.0
            rx, rz = rx / d, rz / d
            ux, uz = -rz * side, rx * side
            if d > leg.get("far", 1600):
                ux, uz = ux - rx * leg.get("pull", 1.0), uz - rz * leg.get("pull", 1.0)
            elif d < leg.get("close", 900):
                ux, uz = ux + rx * leg.get("pull", 1.0), uz + rz * leg.get("pull", 1.0)
        else:
            return f"A {fire} {hold}"
        self.orb_n = getattr(self, "orb_n", 0) + 1
        if th is None and leg.get("lock") and self.orb_n % leg["lock"] == 0:
            # m7-pcplay70: every leg['lock']-th step with no lob in flight, stand and press R2 with the fire button (R2 turns the
            # player to the locked boss, so the shot goes at it; the strafes alone keep the old facing)
            return f"A R2+{fire} {hold}" if fire else f"A R2 {hold}"
        n = math.hypot(ux, uz) or 1.0
        press = self.walk_press(s, ux / n, uz / n, hold)
        if fire and self.orb_n % 2 == 0:
            btn, _, h = press[2:].partition(" ")
            press = f"A {btn}+{fire} {h}" if btn != "-" else f"A {fire} {h}"
        return press

    def lob_threat(self, s, lb):
        """leg['lob'] (m7-pcplay69, the Uptown boss's kind-2 lobs: held by the boss, then thrown in a straight line at the player's point,
        about 90 units a pass, 10 passes from the throw to the blast): of the shots of selectors lb['shot'] that moved faster than
        lb['speed'] (default 20) units a pass since the previous state line (a lob still held or already landed is left alone), the one
        whose straight path, at its own speed, comes nearest the player within lb['t'] passes (default 30) and nearer than lb['miss']
        (default 400): (vx, vz, x, z, key) per pass, its point and its (pool, index), the soonest first; else None."""
        prev, now, best = getattr(self, "lobprev", {}), {}, None
        for r in s.get("shots", []):
            if r["kind"] not in lb.get("shot", []):
                continue
            k = (r["pool"], r["index"])
            now[k] = (s["pass"], r["x"], r["z"])
            if k not in prev or s["pass"] <= prev[k][0]:
                continue
            dt = s["pass"] - prev[k][0]
            vx, vz = (r["x"] - prev[k][1]) / dt, (r["z"] - prev[k][2]) / dt
            sp2 = vx * vx + vz * vz
            if sp2 < lb.get("speed", 20) ** 2:
                continue
            rx, rz = s["x"] - r["x"], s["z"] - r["z"]
            t = (rx * vx + rz * vz) / sp2
            if t < 0 or t > lb.get("t", 30):
                continue
            if math.hypot(rx - vx * t, rz - vz * t) < lb.get("miss", 400) and (best is None or t < best[0]):
                best = (t, vx, vz, r["x"], r["z"], k)
        self.lobprev = now
        # m7-pcplay69fix (pcplay69 review P2): a shot that left the pool gives up its side, so a new shot in the same slot picks its own
        sides = self.__dict__.get("lob_sides")
        if sides:
            for k in [k for k in sides if k not in now]:
                del sides[k]
        return best[1:] if best else None

    def lob_side(self, s, lb, th):
        """The side (1 left of the lob's line, -1 right, as across() counts them) to strafe from lob_threat's `th`: lb['side'] when
        given, else the side the player is on when the lob is first seen as a threat, kept for that lob (its pool and index)."""
        if lb.get("side"):
            return lb["side"]
        sides = self.__dict__.setdefault("lob_sides", {})
        if th[4] not in sides:
            sides[th[4]] = 1 if -th[1] * (s["x"] - th[2]) + th[0] * (s["z"] - th[3]) >= 0 else -1
        return sides[th[4]]

    def lob_press(self, s, lb, th):
        """The strafe out of a lob_threat: across the lob's line, away from it (lb['side'] 1 / -1 forces a side), held lb['hold'] passes
        (default 4); with lb['lock'] R2 is held too (default false: with R2 held the d-pad turns the facing instead of walking, the
        Uptown run of m7-pcplay69 turned in place under a lob); with lb['fire'] (a button, e.g. "SQUARE") it is pressed with every
        other strafe step. The side is chosen once per lob (its pool and index) and kept while it flies: a lob aimed dead at the
        player would otherwise flip the side each step, as the player crosses its line, and the strafe would go nowhere."""
        press = self.across(s, th[0], th[1], self.lob_side(s, lb, th), lb.get("hold", 4), at=(th[2], th[3]))
        btn, _, hold = press[2:].partition(" ")
        chord = [] if btn == "-" else [btn]
        if lb.get("lock", False):
            chord.insert(0, "R2")
        self.lob_n = getattr(self, "lob_n", 0) + 1
        if lb.get("fire") and self.lob_n % 2 == 0:
            chord.append(lb["fire"])
        return f"A {'+'.join(chord) or '-'} {hold}"

    def dodge_press(self, s, th, dg, kp=None, src=None):
        """The step out of the threat `th` (shot_threat's tuple) for a leg's `dodge` dict: across its line, and with "jump": D (m7-segroute78)
        also CROSS (a jump) once the shot is within D (a corridor's wall leaves no room to step aside). With the leg's "keep" `kp`
        (m7-segroute114) the side is the one whose point after the step leaves the line of fire clearer of the keep discs, when the
        two differ."""
        side = dg.get("side", 0)
        if kp and src is not None:
            n = math.hypot(th[1], th[2]) or 1.0
            px, pz, d = -th[2] / n, th[1] / n, kp.get("step", 200)
            a = keep_clear(src, (s["x"] + px * d, s["z"] + pz * d), kp["pts"])
            b = keep_clear(src, (s["x"] - px * d, s["z"] - pz * d), kp["pts"])
            if a != b:
                side = 1 if a > b else -1
        r = self.across(s, th[1], th[2], side, dg.get("hold", 6), at=(th[3], th[4]))
        if dg.get("jump") and th[0] <= dg["jump"] and r.startswith("A "):
            b, _, h = r[2:].partition(" ")
            r = f"A {b}+CROSS {h}" if b != "-" else f"A CROSS {h}"
        return r

    def keep_source(self, s, kp):
        """The line of fire's source for a leg's "keep" `kp` (m7-segroute114): the point where the newest shot of the kinds kp['shot']
        (default [1]) was first seen, kept across samples (self.keep_src); before any, the state line's foe point (fx, fz) when a foe
        is shown, else None."""
        seen, now = self.__dict__.setdefault("keep_seen", set()), set()
        for r in s.get("shots", []):
            if r["kind"] in kp.get("shot", [1]):
                k = (r["pool"], r["index"])
                now.add(k)
                if k not in seen:
                    self.keep_src = (r["x"], r["z"])
        self.keep_seen = now
        if getattr(self, "keep_src", None) is None and s.get("foe", -1) >= 0 and "fx" in s:
            return (s["fx"], s["fz"])
        return getattr(self, "keep_src", None)

    def keep_hook(self, s, leg):
        """doorroute's hook for an act's keep step (keep_step, once the act goes on; m7-segroute114fix; WAIT m7-segroute114fix2; every
        act m7-segroute114fix3, KEEP_AT): the keep press of this sample's line of fire (keep_press), or None for the leg's own step.
        m7-segroute114fix4: a keep step is inserted between the act's own steps (doorroute's act_step puts the act's state back), so
        it no longer counts against a step budget; after kp['max'] keep steps in a row (default 8) the act takes its own step, so a
        keep at a wall never stops the act."""
        kn = getattr(self, "keep_now", None)
        if kn is None or leg is not self.route[self.i]:
            self.keep_run = 0
            return None
        if getattr(self, "keep_run", 0) >= kn[1].get("max", 8):
            self.keep_run = 0
            return None
        r = self.keep_press(s, kn[0], dict(kn[1], pts=keep_discs(s, kn[1])))
        self.keep_run = getattr(self, "keep_run", 0) + 1 if r is not None else 0
        return r

    def keep_press(self, s, src, kp):
        """With no shot to dodge (m7-segroute114): when the ray from `src` through the player comes within a keep disc, a step across
        it to the side whose point after the step leaves the ray clearer (kp['hold'] passes, default 6); else None (the leg goes on)."""
        here = keep_clear(src, (s["x"], s["z"]), kp["pts"])
        if here >= 0:
            return None
        vx, vz = s["x"] - src[0], s["z"] - src[1]
        n = math.hypot(vx, vz) or 1.0
        px, pz, d = -vz / n, vx / n, kp.get("step", 200)
        a = keep_clear(src, (s["x"] + px * d, s["z"] + pz * d), kp["pts"])
        b = keep_clear(src, (s["x"] - px * d, s["z"] - pz * d), kp["pts"])
        return self.walk_press(s, px * (1 if a >= b else -1), pz * (1 if a >= b else -1), kp.get("hold", 6))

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
        if self.act_n > 0 and not boss:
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
        # m7-pcplay69: leg['lob'] (see lob_threat): a thrown shot whose straight path passes the player's point: strafe across it
        lb = leg.get("lob")
        if lb:
            th = self.lob_threat(s, lb)
            if th is not None:
                self.si = 0
                return self.lob_press(s, lb, th)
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
        if threat is None:
            # m7-segroute114fix3 (segroute114fix2 review P1): after the arrival, boss-gone and step-budget checks and every threat
            # above; before the near walk and the fire presses
            r = self.keep_step(s, leg)
            if r is not None:
                return r
        if threat is None and b is not None and leg.get("near"):
            d = math.hypot(b["x"] - s["x"], b["z"] - s["z"])
            if d > leg["near"]:
                # m7-pcplay69: leg['near'] D: walk toward a boss farther than D (out of the lock's reach), firing leg['near_fire']
                self.si, self.dg_threat = 0, False
                self.near_n = getattr(self, "near_n", 0) + 1
                press = self.walk_press(s, (b["x"] - s["x"]) / d, (b["z"] - s["z"]) / d, leg.get("hold", 4))
                if leg.get("near_fire") and self.near_n % 2 == 0 and not press.startswith("A - "):
                    btn, _, hold = press[2:].partition(" ")
                    press = f"A {btn}+{leg['near_fire']} {hold}"
                return press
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
            if self.target is None and self.act_n == 0:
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
        seq = leg["seq"]
        if leg.get("once") and self.si >= len(seq):
            # m7-segroute114fix4: the end of a "once" sequence before the keep step (si moves only once aimed)
            if until is not None:
                return f"Q aim leg {self.i}: the sequence ended with the record alive"
            return self.next_leg()
        r = self.keep_step(s, leg)
        if r is not None:
            return r
        tx, tz = leg["at"]
        if not self.aimed:
            err = aim_err(s, tx, tz)
            if abs(err) > leg.get("aim", 20) and self.k <= 150:
                return f"A {'R1' if err > 0 else 'L1'} 4"
            self.aimed = True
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
    check_route(route)
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    pre = jev_play.load_script_file(a.preamble, min_hold=1)
    with open(out / "walker.log", "w") as log:
        w = LiveWalker(route, fight=a.fight, log=log)
        res = jev_pcrun.run_pc("live", pre, out, end_pass=a.end_pass, from_pass=a.from_pass, step=a.step,
                               decide=lambda s, probe: w(log_facts(probe, s)), decide_log=True, timeout=a.timeout,
                               foe=True, card1=a.card1, cd_timing="cpu", recs=True, wrec=a.wrec)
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
    w.add_argument("--card1", type=Path, default=None,
                   help="start from this card (Continue in the preamble), writes only in scratch; none: the preamble starts at New Game")
    w.add_argument("--preamble", required=True)
    w.add_argument("--from-pass", type=int, required=True)
    w.add_argument("--end-pass", type=int, required=True)
    w.add_argument("--step", type=int, default=6)
    w.add_argument("--timeout", type=float, default=3000)
    w.add_argument("--fight", action="store_true", help="doorroute's hit burst (R2 + SQUARE after a hit) outside FIGHT / KITE legs")
    w.add_argument("--wrec", help="pc_game --jev-wrec G:R[,G:R...]: stage window records on the state line (wrG_R the saved state, wdG_R the live d)")
    w.add_argument("--press-out")
    w.add_argument("--header", nargs="*", default=[])
    c = sub.add_parser("cdfy")
    c.add_argument("script")
    c.add_argument("out")
    c.add_argument("--card1", type=Path, default=None)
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

#!/usr/bin/env python3
"""The door-table route maker (m7-pcplay2; docs/pc-playthrough.md, P1; docs/emulator.md, "Where an exit is").

A stage's door lists are `Stg_ent` entries (0x18 bytes, src/main/collide_moji_hud.c): s16 flags, s16 kind, s16 h4, u8 b6, u8 b7,
s16 pos[4] (x, y, z, angle of the trigger), s16 dst[4] (where a transfer leads); a first halfword of -1 ends a list. A table of
u32 pointers (stage 0: `D_8011AC40`, indexed by the area byte `D_800C1B61[0]`) gives each area's list. Flags 0x8000 makes a door a
transfer (to the area in b7), else it is a local door. The game opens a door with CIRCLE when the player stands in its cell facing
its angle (or that plus 0x800) on the right side of its point: the quarter q = ((a + 0x200) >> 10) & 3 of the player's angle a
wants z >= door z (q 0), x >= door x (1), z <= door z (2), x <= door x (3) (`Stage_trigger_test`, case 3).

Nothing from the disc is kept: `decode` reads the bytes at run time, from the extracted overlay file (`--ovl`, gitignored
`extract/`) or a RAM dump (`--ram`, 2 MiB from 0x80000000), and prints the doors as JSON. Only a route's press file (button
timings) is meant to be committed.

  doorroute.py decode [--ovl FILE --vram ADDR | --ram FILE] [--table ADDR] [--areas N]
  doorroute.py plan DOORS.json --area A --door I [--from X,Z] [--far] [--via X,Z ...] > ROUTE.json
  doorroute.py walk ROUTE.json OUTDIR --preamble PRESS --from-pass P --end-pass E [--press-out FILE] [--no-fight] [--timeout S]

`plan` turns one door into walker legs: optional via points, then the approach point 96 units in front of the door (on the side
the quarter rule accepts for the facing; `--far` the other side, facing angle + 0x800), then CIRCLE facing the door; a transfer
door's leg waits for the arrival near its destination and tries again (up to 3 times) when the player did not move there.
`walk` drives `pc_game` live (`jev_pcrun`, no network) with the waypoint walker below and writes OUTDIR/script.txt, probe.log,
walker.log (and `--press-out`, the same presses with a header). Its exit status is 0 when the route was done, 1 otherwise.

The walker (from m7-pcplay1's local helper): message windows alternate nothing / CROSS (on a question the cursor first goes to the leg's "sel", default 1: RIGHT once;
a list whose cursor the first RIGHT / LEFT leaves where it was is walked with DOWN / UP, and a cursor that moved and then
stops takes the choice it stopped at; under a leg that names its "sel", a question on that choice gets CROSS on every other tap,
so a 2-pass step releases it between presses); a hit starts
an R2 + SQUARE burst (not with --no-fight); a walking leg steers with the d-pad toward its point. Wall contact (m7-pcplay5, P13):
a walking press that gains no more than 8 units along its own direction (a stop, or a slide along a wall) 3 steps running, or 8 steps
with no gain toward the point, is a stuck event. Odd events jump toward the blocked direction (the first ruin's platforms need it);
even ones detour: back off from the wall, then side-step along it for 4, 4, 8, 8, 16, 16, 32 steps (the first to the point's side,
then alternating), steered from the current yaw at each step. A walking leg with "fine": D (m7-pcplay35) uses 4-pass presses (the live minimum), with no wall-contact rule, inside D units of its point, so that
a small radius (a door's approach point) is reached instead of run past. A route leg {"act": "SHOOT", "at": [X, Z], "n": N} (m7-p5wall1) turns
the player toward the point (L1 / R1, to within 20 units) and then fires N R2 + SQUARE shots: the first ruin's area-2 barrier opens
only when two breakable objects are shot down (docs/pc-playthrough.md, P5).

m7-pcplay3: `walk` runs pc_game with
`--jev-foe`, so each state line carries the HUD enemy's life and point (foe=, fx=, fz=, fm=; foe=-1 with no life bar). Three more
acts: {"act": "FIGHT", "n": N, "seq": [...]} cycles its presses for N steps; {"act": "KITE", "near": D, "turn": T, "n": N} runs away
from the foe on a circle while it is nearer than D (the away vector turned T units, the side flipping when the run is stuck) and
fires (R2 + SQUARE) when it is farther, until its life is 0 (the first ruin's area-3 boss); "hold": B holds R2 + B there
instead (m7-segroute6: TRIANGLE, the special weapon, for st1a's arena-15 boss; with "pulse": true pressed on every other step,
for a weapon that fires once per press, m7-pcplay43; with "runfire": B, R2 + B on every other step of the run away too, locked on,
m7-pcplay44), and with "aim": E it holds B alone once
L1 / R1 have turned the player to within E yaw units of the foe; {"act": "THROUGH", "to": [X, Z],
"arrive": [X, Z], "n": N} walks on toward a point past a walk-in door (a trigger cell that transfers without CIRCLE) until the
arrival. FIGHT and KITE end early, as an arrival, when the player is moved more than 1,500 units in one step; the hit burst is off
during them. A door whose lock flag 0x7E0 + (flags & 0x1F) is set does not open (`Stage_trigger_check_locked`; CIRCLE then shows the door's
own message, h4): `decode` prints the flags, and the lock flags are scene flags of the save.

m7-pcplay11 (P18, st05 area 1's robots: pool records with no HUD life bar, which no lock-on turns the player to): `walk --foe-sel
0x1C` runs pc_game with `--jev-foe-sel`, so foe= names the nearest live record of the pool D_8009F108 with that selector (and fn= the
live count; foe=-1 when none is left), and `walk --card1 MCD` starts from a card (Continue in the preamble). KITE gets four keys:
"far": D walks toward a foe farther than D; "rush": D closes in to D on a foe that did not move since the previous step and shoots it
(the robots park and stop shooting); "strafe": "LEFT" side-steps while firing (the other side after two steps with no move); "await":
true counts the jump rule only after the foe was first seen (the scene before the fight moves the player); "ambush": true stands still
and fires at a foe within "fire" units (default 2500; the robots drive fixed loops and the buster fires along the facing), walking back
to "home": [x, z] (within "hr", default 150) when pushed off and no foe is in reach.
m7-pcplay13: with "rapid": true the ambush fires on every step (R2 + SQUARE held 4 passes), not every other one.
"""
import argparse
import copy
import json
import math
import random
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENT_SIZE = 0x18
RAM_BASE = 0x80000000
STAGE0_TABLE = 0x8011AC40    # D_8011AC40 (st00): the area byte's door lists
STAGE0_VRAM = 0x80100000     # st00's load address (config/overlays.us.yaml)
STAGE0_AREAS = 5             # D_8011AC54 follows the table
APPROACH = 96                # the approach point's distance in front of the door's point
TRANSFER = 0x8000


class RouteError(Exception):
    pass


# ---- decode ---------------------------------------------------------------------------------------------------------

class Image:
    """Bytes loaded at a base address (an overlay file at its vram, or a RAM dump at 0x80000000)."""

    def __init__(self, data, base):
        self.data, self.base = data, base

    def u32(self, addr):
        off = addr - self.base
        if off < 0 or off + 4 > len(self.data):
            raise RouteError(f"0x{addr:08X} is outside the image (0x{self.base:08X}, {len(self.data)} bytes)")
        return struct.unpack_from("<I", self.data, off)[0]

    def entry(self, addr):
        off = addr - self.base
        if off < 0 or off + ENT_SIZE > len(self.data):
            raise RouteError(f"entry at 0x{addr:08X} is outside the image")
        return struct.unpack_from("<hhhBB4h4h", self.data, off)


def decode_list(img, addr, limit=64):
    """The doors of one list (until the -1 halfword)."""
    doors = []
    for i in range(limit):
        e = img.entry(addr + i * ENT_SIZE)
        if e[0] == -1:
            return doors
        flags = e[0] & 0xFFFF
        doors.append({"index": i, "flags": flags, "kind": e[1], "h4": e[2] & 0xFFFF, "b6": e[3], "b7": e[4],
                      "transfer": bool(flags & TRANSFER), "pos": list(e[5:8]), "ang": e[8] & 0xFFF,
                      "dst": list(e[9:12]), "dst_ang": e[12] & 0xFFF})
    raise RouteError(f"list at 0x{addr:08X}: no end within {limit} entries")


def decode_table(img, table, areas):
    out = []
    for a in range(areas):
        ptr = img.u32(table + 4 * a)
        out.append({"area": a, "list": f"0x{ptr:08X}", "doors": decode_list(img, ptr)})
    return out


# ---- plan ---------------------------------------------------------------------------------------------------------------

def quarter(ang):
    return ((ang + 0x200) >> 10) & 3


def facing(ang):
    """The unit vector of a player angle (angle 0 faces -z, 0x400 faces -x)."""
    th = 2 * math.pi * (ang & 0xFFF) / 4096.0
    return -math.sin(th), -math.cos(th)


def side_ok(ang, door, px, pz):
    """The quarter rule of Stage_trigger_test's case 3 for a player at (px, pz) with angle ang."""
    q = quarter(ang)
    dx, dz = door["pos"][0], door["pos"][2]
    return (q == 0 and pz >= dz) or (q == 1 and px >= dx) or (q == 2 and pz <= dz) or (q == 3 and px <= dx)


def approach(door, far=False):
    """(x, z, face): the point APPROACH units behind the door's point along the facing, and the facing angle."""
    face = (door["ang"] + (0x800 if far else 0)) & 0xFFF
    fx, fz = facing(face)
    x = int(round(door["pos"][0] - fx * APPROACH))
    z = int(round(door["pos"][2] - fz * APPROACH))
    if not side_ok(face, door, x, z):
        raise RouteError(f"approach ({x}, {z}) facing {face} fails the side rule")   # never for a whole quarter
    return x, z, face


def plan(doors, area, index, far=False, via=()):
    lists = {d["area"]: d["doors"] for d in doors}
    if area not in lists:
        raise RouteError(f"no area {area}")
    found = [d for d in lists[area] if d["index"] == index]
    if not found:
        raise RouteError(f"area {area} has no door {index} ({len(lists[area])} doors)")
    door = found[0]
    x, z, face = approach(door, far)
    legs = [{"x": vx, "z": vz} for vx, vz in via]
    legs.append({"x": x, "z": z, "r": 48, "note": f"approach area {area} door {index}"})
    leg = {"x": x, "z": z, "r": 100000, "act": "CIRCLE", "yaw": face, "door": [area, index]}
    if door["transfer"]:
        leg["arrive"] = [door["dst"][0], door["dst"][2]]
    legs.append(leg)
    return legs


# ---- the walker -------------------------------------------------------------------------------------------------------

def yaw_wrap(e):
    return (e + 2048) % 4096 - 2048


def yaw_to(dx, dz):
    """The player angle that faces the direction (dx, dz): the inverse of `facing`."""
    return round(math.atan2(-dx, -dz) * 4096 / (2 * math.pi)) & 0xFFF


# m7-segroute114fix5 (orchestrator 2026-11-18, after five review rounds each found a keep step breaking a timed act): the proactive keep
# step runs only in acts whose presses no schedule picks (no elapsed passes, shot index, press-sequence position, heal or response
# sequence, post-press release or settle): its job is steering a walking leg's line of fire off the discs, and combat and timed acts
# do without it. KEEP_AT: the acts that take it, where, and why it is safe there; KEEP_REFUSED: every other act and its schedule.
# A leg of a refused act with "keep" is refused when the route is loaded (every loader: Walker, LiveWalker, livewalk's
# check_route; m7-segroute114fix6); a plain walking leg (no "act") takes no keep
# step, its "keep" only picks a "dodge" step's side. A keep step is inserted between the act's own steps (doorroute's act_step puts
# the act's state back), so it counts against no step budget. tests/test_keep_invariant.py derives both sets from the code.
KEEP_AT = {
    "THROUGH": "after the arrival and step-budget checks, in place of the steer step: the steer press is chosen from the player's "
               "point on each sample (toward leg['to']), no counter but the step budget",
    "WAIT": "after the step-budget check: its own step presses nothing; it ends on its own step count only",
    "UNTIL": "after the pools-empty and step-budget checks: its own step presses nothing; it ends when the pools empty",
}
KEEP_REFUSED = {
    "CIRCLE": "its presses follow its step count: the turn, three CIRCLE presses at k 31..33, the wait to k 45 or 120, the retry",
    "EXPLORE": "its random runs count down (left) and a bump queues a jump, a shot and its release",
    "SHOOT": "fire and release alternate on the shot index",
    "FIGHT": "its fire sequence follows its step count",
    "KITE": "fire and release alternate, and its strafe side flips on still steps",
    "HUNT": "its aim and fire sequence (si), a spot walk-back and its dodge restart the sequence",
    "AIMAT": "its press sequence (si), once or repeated",
    "SEQ": "its press sequence (si)",
    "DODGE": "its responses are timed by elapsed passes (windows, the still window, timed jumps), its heal sequence and its "
             "pass-scheduled shots",
    "ORBIT": "its fire and lock presses follow its orbit step count",
    "TURN": "with 'settle' its presses alternate with settle waits on its step count; held turns speed up, so a press between "
            "them changes where the turn lands",
}


def check_keep(route, err=RouteError):
    """Refuse (raise `err`) a route whose leg sets "keep" on an act outside KEEP_AT (m7-segroute114fix5), at load time; the one
    check of every route loader (m7-segroute114fix6)."""
    for n, leg in enumerate(route):
        if not isinstance(leg, dict):
            continue
        a = leg.get("act")
        if "keep" in leg and a is not None and a not in KEEP_AT:
            why = KEEP_REFUSED.get(a, "not an act that takes a keep step")
            raise err(f"leg {n}: act {a} refuses \"keep\" ({why}); keep runs only in {', '.join(sorted(KEEP_AT))} "
                            "and a plain walking leg's dodge side")


class Walker:
    """One decision per state line (jev_pcrun live mode): returns 'A BUTTONS HOLD' or 'Q why'."""

    KEEP_ERROR = RouteError     # what check_keep raises (LiveWalker: LiveError)

    def __init__(self, route, fight=True, log=None):
        check_keep(route, self.KEEP_ERROR)     # m7-segroute114fix6: every loader refuses a refused act's "keep" at load
        self.route, self.fight_on, self.log = route, fight, log
        self.i, self.phase, self.k = 0, "walk", 0
        self.last, self.still, self.hp, self.fight = None, 0, None, 0
        self.queue = []          # presses queued by a jump or a sidestep
        self.stuck_n = 0         # stuck events on this leg: odd a jump, even a detour (back off, then a side-step)
        self.cmd = None          # the world direction (unit) of the last walking press, for the wall-contact rule
        self.plan = []           # a detour's moves: [ux, uz, steps, done], steered from the current yaw at each step
        self.dside = 0           # the detour's side-step side on this leg (0: not chosen yet)
        self.tapped = False
        self.atap = False        # a question already on the wanted choice: CROSS on every other tap only (see decide)
        self.vmenu = False       # this question's list moves with DOWN / UP (its first RIGHT / LEFT press left sel unchanged)
        self.csel = None         # sel when the last cursor press went out
        self.moved = False       # a cursor press of this question moved sel
        self.tries = {}          # transfer attempts per CIRCLE leg
        self.arrived = []        # (leg index, pass) of each transfer arrival
        self.rng = None          # an EXPLORE leg's random source
        self.seen = set()        # the 512-unit cells an EXPLORE leg visited
        self.best = None         # [leg, best distance to the point, steps without a gain] of a walking leg
        self.fpos = None         # a FIGHT / KITE leg's previous position
        self.foe_seen = False    # a KITE leg saw its foe's life bar
        self.klast, self.kstill, self.kside = None, 0, 1    # a KITE leg's run: last position, steps without a move, circle side
        self.fprev = None        # a KITE leg's foe point on the previous step (leg['rush']: a foe that stands still)
        self.act_n = 0           # m7-segroute114fix4: the samples this leg's act phase saw before this one, keep steps included

    def __call__(self, s):
        r = self.decide(s)
        if self.log is not None:
            self.log.write(f"{s['pass']} i={self.i} ph={self.phase} x={s['x']} y={s['y']} z={s['z']} yaw={s['yaw']} hp={s['hp']} "
                           f"msg={s['msg']} st={s['stage']} gm={s['gmode']}"
                           + (f" foe={s['foe']} fx={s.get('fx')} fz={s.get('fz')} fm={s.get('fm', 0):#x}" if s.get("foe", -1) >= 0 else "")
                           + (f" fn={s['fn']}" if "fn" in s else "") + f" -> {r}\n")
        return r

    def decide(self, s):
        x, z = s["x"], s["z"]
        # wall contact: the last walking press made no headway (8 units) along its own direction: a stop, or a slide along a wall
        wall, self.cmd = self.cmd, None
        blocked = (wall is not None and self.last is not None
                   and (x - self.last[0]) * wall[0] + (z - self.last[1]) * wall[1] <= 8)
        self.last = (x, z)
        hit = s["stun"] or (self.hp is not None and s["hp"] < self.hp)
        self.hp = s["hp"]
        if not (s["msg"] and s["ask"]):
            self.vmenu, self.csel, self.moved, self.atap = False, None, False, False
        if s["msg"]:
            self.queue = []
            self.tapped = not self.tapped
            if not self.tapped:
                return "A - 4"
            # a question: move the cursor to the leg's "sel" (default 1, RIGHT once from the first choice), then CROSS. A list whose
            # cursor the first RIGHT / LEFT leaves where it was (Roll's menu in the Flutter, m7-pcplay6) is walked with DOWN / UP;
            # a cursor that moved and then stops (the leg's sel lies past the last choice) takes the choice it stopped at
            want = self.route[self.i].get("sel", 1) if self.i < len(self.route) else 1
            if s["ask"] and s["sel"] != want:
                if self.csel is not None and s["sel"] == self.csel:
                    if self.vmenu or self.moved:
                        self.csel = None
                        return "A CROSS 4"
                    self.vmenu = True
                elif self.csel is not None:
                    self.moved = True
                self.csel = s["sel"]
                if self.vmenu:
                    return "A DOWN 4" if s["sel"] < want else "A UP 4"
                return "A RIGHT 4" if s["sel"] < want else "A LEFT 4"
            self.csel = None
            if s["ask"] and self.i < len(self.route) and "sel" in self.route[self.i]:
                # a leg that names its choice: a question takes a fresh CROSS (at a 2-pass step a CROSS 4 on every other step is
                # never released, so a question whose cursor already sat on the choice was never confirmed: Main Gate area 1,
                # m7-segroute66); a leg without "sel" keeps the old taps (the Main Gate shop's exit relies on them)
                self.atap = not self.atap
                if not self.atap:
                    return "A - 4"
            return "A CROSS 4"
        own = self.i < len(self.route) and self.route[self.i].get("act") in ("FIGHT", "KITE")   # a fight leg does its own fighting
        if hit and self.fight <= 0 and self.fight_on and not own:
            self.fight = 10
        if self.fight > 0:
            self.fight -= 1
            return "A R2+SQUARE 4" if self.fight % 2 else "A R2 4"
        if self.queue:
            return self.queue.pop(0)
        if self.i >= len(self.route):
            return "Q route done"
        leg = self.route[self.i]
        if self.phase == "walk":
            dx, dz = leg["x"] - x, leg["z"] - z
            d = math.hypot(dx, dz)
            if d < leg.get("r", 90):
                self.plan = []
                self.phase, self.k = "act", 0
                return self.act_step(s, leg)
            if leg.get("fine") and d < leg["fine"]:
                # m7-pcplay35: inside "fine" units of the point, 4-pass presses (the live minimum; a 6-pass one runs ~180 units past a 30-unit
                # radius) and no wall-contact rule (a short press gains too little to count as a move)
                self.plan = []
                return self.walk_press(s, dx / d, dz / d, hold=4)
            if self.plan:
                r = self.detour_step(s, blocked)
                if r:
                    return r
            elif blocked:
                self.still += 1
                if self.still >= 3:
                    self.still = 0
                    return self.stuck(s, wall, dx / d, dz / d)
            else:
                self.still = 0
            # no gain toward the point over 8 steps (moving, but round and round): stuck too, the point's direction taken as the wall's
            if self.best is None or self.best[0] != self.i or d < self.best[1] - 16:
                self.best = [self.i, d, 0]
            else:
                self.best[2] += 1
                if self.best[2] >= 8:
                    return self.stuck(s, None, dx / d, dz / d)
            return self.walk_press(s, dx / d, dz / d)
        return self.act_step(s, leg)

    def explore(self, s, leg):
        """Random d-pad legs (3..15 steps; turns 4..30) for leg['n'] steps from leg['seed']; at a bump: CIRCLE, a jump, a shot."""
        if self.rng is None:
            self.rng = random.Random(leg.get("seed", 1))
            self.dirn, self.left, self.prev = "UP", 0, None
        self.k += 1
        if self.k > leg.get("n", 3000):
            self.rng = None
            return self.next_leg()
        x, z = s["x"], s["z"]
        self.seen.add((x >> 9, z >> 9))
        # a bump is judged only after a walking step (prev is set by one), so the bump's own presses never count as one
        bumped = self.prev is not None and abs(x - self.prev[0]) + abs(z - self.prev[1]) <= 8
        self.prev = None
        if bumped:
            self.left = 0
            self.queue = ["A UP+CROSS 6", "A UP 6", "A R2+SQUARE 4", "A R2 4"]
            return "A CIRCLE 4"
        if self.left <= 0:
            self.dirn = self.rng.choice(["UP", "UP", "UP", "DOWN", "LEFT", "RIGHT", "UP+LEFT", "UP+RIGHT", "L1", "R1"])
            self.left = self.rng.randint(4, 30) if self.dirn in ("L1", "R1") else self.rng.randint(3, 15)
        self.left -= 1
        if self.dirn not in ("L1", "R1"):
            self.prev = (x, z)
        return f"A {self.dirn} 6"

    def walk_press(self, s, ux, uz, hold=6):
        """A walking press toward the world direction (ux, uz), remembered for the wall-contact rule."""
        way = steer(ux, uz, 1, s["yaw"])
        self.cmd = pad_dir(way, s["yaw"])
        return f"A {way} {hold}"

    def stuck(self, s, wall, tx, tz):
        """A stuck event (m7-pcplay5, P13): odd ones jump toward the wall's direction (the first ruin's platforms need it), even ones
        detour: back off from the wall for n / 2 steps (2 at least), then side-step along it for n = 4, 4, 8, 8, 16, 16, 32 steps.
        The first side-step goes to the side of the point (tx, tz) and later ones alternate. Both moves are world directions, steered
        from the current yaw at each step (the d-pad is relative to the facing, P11), so no turn is needed; a move that is itself
        blocked is dropped. `wall` is the blocked press's direction, else the point's."""
        self.stuck_n += 1
        self.best = None
        cx, cz = wall or (tx, tz)
        if self.stuck_n % 2:
            way = steer(cx, cz, 1, s["yaw"])
            self.queue = [f"A {way} 6"] * 2
            return f"A {way}+CROSS 6"
        n = min(32, 4 << ((self.stuck_n // 2 - 1) // 2))
        px, pz = -cz, cx
        if self.dside == 0:
            self.dside = 1 if px * tx + pz * tz >= 0 else -1
        else:
            self.dside = -self.dside
        self.plan = [[-cx, -cz, max(2, n // 2), 0], [self.dside * px, self.dside * pz, n, 0]]
        return self.detour_step(s, False)

    def detour_step(self, s, blocked):
        """The detour's next press, or None when it is over (the walk goes on toward the point)."""
        if blocked and self.plan[0][3] >= 2:
            self.plan.pop(0)
        while self.plan and self.plan[0][3] >= self.plan[0][2]:
            self.plan.pop(0)
        if not self.plan:
            return None
        move = self.plan[0]
        move[3] += 1
        return self.walk_press(s, move[0], move[1])

    def next_leg(self):
        self.i += 1
        self.phase, self.k, self.stuck_n, self.act_n = "walk", 0, 0, 0
        self.plan, self.dside = [], 0
        return "A - 4"

    def act(self, s, leg):
        act = leg.get("act")
        if act == "CIRCLE":
            err = yaw_wrap(leg["yaw"] - s["yaw"])
            if self.k < 30 and abs(err) > 120:
                self.k += 1
                return f"A {'R1' if err > 0 else 'L1'} 4"
            self.k = max(self.k, 30) + 1
            if self.k <= 33:
                return "A CIRCLE 4"
            if "arrive" not in leg:
                if self.k >= 45:
                    return self.next_leg()
                return "A - 4"
            ax, az = leg["arrive"]
            if math.hypot(ax - s["x"], az - s["z"]) < 300:
                self.arrived.append((self.i, s["pass"]))
                return self.next_leg()
            if self.k < 120:
                return "A - 4"
            self.tries[self.i] = self.tries.get(self.i, 0) + 1
            if self.tries[self.i] >= 3:
                return f"Q door {leg.get('door')} did not transfer"
            if self.i > 0 and self.route[self.i - 1].get("act") is None:
                self.i -= 1      # walk the approach leg again
            self.phase, self.k = "walk", 0
            return "A DOWN 6"
        if act == "THROUGH":
            # a walk-in door (trigger types 2/4/5/6/8 of Stage_trigger_test: no CIRCLE, the cell itself transfers): keep walking toward
            # leg["to"] (past the door's point) until the player arrives near leg["arrive"], for leg["n"] steps at most
            ax, az = leg["arrive"]
            if math.hypot(ax - s["x"], az - s["z"]) < 300:
                self.arrived.append((self.i, s["pass"]))
                return self.next_leg()
            self.k += 1
            if self.k > leg.get("n", 100):
                return f"Q door {leg.get('door')} did not transfer"
            r = self.keep_step(s, leg)         # m7-segroute114fix3: after the arrival and step-budget checks
            if r is not None:
                return r
            tx, tz = leg["to"]
            dx, dz = tx - s["x"], tz - s["z"]
            d = math.hypot(dx, dz)
            if d < 30:
                return "A - 4"
            return "A " + steer(dx, dz, d, s["yaw"]) + " 6"
        if act == "EXPLORE":
            return self.explore(s, leg)
        if act == "SHOOT":
            tx, tz = leg["at"]
            err = yaw_wrap(yaw_to(tx - s["x"], tz - s["z"]) - s["yaw"])
            if self.k < 150 and abs(err) > 20:
                # L1 / R1 turn 10 units a pass and a press holds 4 passes at least (JEV_MIN_HOLD): 40 units a step, so the aim
                # ends within 20 units (a breakable pillar is narrow; the old CIRCLE bound of 120 shot past it)
                self.k += 1
                return f"A {'R1' if err > 0 else 'L1'} 4"
            self.k = max(self.k, 150) + 1
            shot = self.k - 151
            if shot >= 2 * leg.get("n", 20):
                return self.next_leg()
            return "A R2+SQUARE 4" if shot % 2 == 0 else "A R2 4"
        if act == "FIGHT":
            return self.fight_leg(s, leg)
        if act == "KITE":
            return self.kite_leg(s, leg)
        if act == "WAIT":
            self.k += 1
            if self.k >= leg.get("n", 10):
                return self.next_leg()
            r = self.keep_step(s, leg)     # m7-segroute114fix2: after the end check
            if r is not None:
                return r
            return "A - 4"
        return self.next_leg()

    def strafe_side(self, s, side):
        """The strafe direction of a KITE leg's firing band: `side`, or the other one after two steps with no move (8 units)."""
        if self.klast is not None and abs(s["x"] - self.klast[0]) + abs(s["z"] - self.klast[1]) <= 8:
            self.kstill += 1
            if self.kstill >= 2:
                self.kside, self.kstill = -self.kside, 0
        else:
            self.kstill = 0
        self.klast = (s["x"], s["z"])
        return side if self.kside > 0 else _flip(side)

    # m7-segroute114fix4: what a keep step leaves as the act's step set it (act_step): the samples' observations (the player's and
    # the foe's last points, a HUNT / AIMAT target, the boss's sub-mode and height, the shots' previous points), and the keep
    # press's own wall-contact direction. An own step's move tests (EXPLORE's prev, ORBIT's orb_last / orb_stuck, KITE's klast /
    # kstill) are put back: they then compare with the point before the keep step, as with no keep step in between
    KEEP_OBSERVED = ("cmd", "fpos", "foe_seen", "target", "last_t", "dg_by", "dg_sub", "dg_since", "dg_jumped", "dg_across",
                     "shotprev", "lobprev")
    KEEP_SHARED = ("route", "log", "rlog")

    def act_step(self, s, leg):
        """The act's step on this sample (m7-segroute114fix4): a keep press is inserted between the act's own steps, never one of
        them. The act runs its end checks first (an end on this sample is the same with keep or without); when it then returns a
        keep press (keep_step), every attribute it changed is put back except KEEP_OBSERVED and the keep_* state, so its counters,
        phase and step budget are as before the sample, and its next own step is the one it would have taken here. Only the acts
        of livewalk's KEEP_AT, whose presses no schedule picks, take keep steps (m7-segroute114fix5)."""
        snap = {k: copy.deepcopy(v) for k, v in self.__dict__.items() if k not in self.KEEP_SHARED and not k.startswith("keep_")}
        self.keep_taken = False
        i0, n0 = self.i, self.act_n
        r = self.act(s, leg)
        if self.keep_taken:
            seen = {k: self.__dict__[k] for k in self.KEEP_OBSERVED if k in self.__dict__}
            for k in [k for k in self.__dict__ if k not in snap and k not in self.KEEP_SHARED and not k.startswith("keep_")]:
                del self.__dict__[k]
            self.__dict__.update(snap)
            self.__dict__.update(seen)
        # a "not the leg's first sample" guard (an arrival by a jump, a foe or boss gone after a sighting) reads act_n, not k: k
        # counts own steps only
        self.act_n = n0 + 1 if self.i == i0 and self.phase == "act" else 0
        return r

    def keep_step(self, s, leg):
        """An act's keep step, called once the leg goes on (after its arrival, end and step-budget checks; KEEP_AT in livewalk):
        keep_hook's press, recorded so that act_step puts the act's own state back, or None for the act's own step."""
        r = self.keep_hook(s, leg)
        if r is not None:
            self.keep_taken = True
        return r

    def keep_hook(self, s, leg):
        """None here; livewalk's LiveWalker steps the boss's line of fire off its "keep" discs (m7-segroute114fix). Only the acts
        of livewalk's KEEP_AT call keep_step (THROUGH, WAIT here; UNTIL there; m7-segroute114fix5): no act with a timed or scheduled
        press takes a keep step, and every loader refuses "keep" on one (check_keep, KEEP_REFUSED)."""
        return None

    def fight_leg(self, s, leg):
        """A FIGHT leg: the presses of leg['seq'] in turn ('BUTTONS HOLD' each, default R2+SQUARE+LEFT / R2+LEFT: locked on, circling
        the target while firing) for leg['n'] steps. It ends early, as an arrival, when the player is moved more than 1,500 units in one
        step (the game put the player elsewhere: an area change after the fight)."""
        seq = leg.get("seq", ["R2+SQUARE+LEFT 6", "R2+LEFT 6"])
        if self.act_n > 0 and self.fpos is not None and abs(s["x"] - self.fpos[0]) + abs(s["z"] - self.fpos[1]) > 1500:
            self.arrived.append((self.i, s["pass"]))
            self.fpos = None
            return self.next_leg()
        self.fpos = (s["x"], s["z"])
        self.k += 1
        if self.k > leg.get("n", 600):
            self.fpos = None
            return self.next_leg()
        return "A " + seq[(self.k - 1) % len(seq)]

    def kite_leg(self, s, leg):
        """A KITE leg (a boss of the HUD's life bar: the state line's foe= fields, `pc_game --jev-foe`): while the foe is nearer than
        leg['near'] the player runs away from it on a circle (the run direction is the away vector turned by leg['turn'] units, the
        side flipping when the run is stuck); farther, it locks on and fires (R2+SQUARE / R2, or R2 + leg['hold'] held). The leg ends when the foe's life is 0 or
        its row is gone after a sighting (the fight is won), after leg['n'] steps, or as an arrival when the player is moved more than
        1,500 units in one step (with leg['await'], only after the foe was seen). With leg['far'] (m7-pcplay11) a foe farther than
        that is walked toward first; with leg['rush'] a foe that did not move since the previous step is closed in on to that
        distance and shot, whatever near / far say; with leg['ambush'] it stands (at leg['home']) and fires at a foe in leg['fire']
        units. Under `walk --foe-sel`
        the foe is the nearest live pool record of those selectors, so the leg goes on to the next one until none is left."""
        # leg['await'] (m7-pcplay11): the scene before the fight moves the player (st05 area 1: twice, 7164 and 7344 from the card):
        # the jump rule counts only once the foe was seen on an earlier step
        armed = self.foe_seen or not leg.get("await")
        if (armed and self.act_n > 0 and self.fpos is not None
                and abs(s["x"] - self.fpos[0]) + abs(s["z"] - self.fpos[1]) > 1500):
            self.arrived.append((self.i, s["pass"]))
            self.fpos = None
            return self.next_leg()
        self.fpos = (s["x"], s["z"])
        self.k += 1
        foe = s.get("foe", -1)
        if foe >= 0:
            self.foe_seen = True
        if self.k > leg.get("n", 3000) or (self.foe_seen and foe <= 0):
            self.fpos, self.foe_seen = None, False
            return self.next_leg()
        if foe < 0:
            return "A - 4"
        dx, dz = s["x"] - s["fx"], s["z"] - s["fz"]
        d = math.hypot(dx, dz) or 1.0
        here = (s["fx"], s["fz"])
        still = self.fprev is not None and abs(here[0] - self.fprev[0]) + abs(here[1] - self.fprev[1]) <= 16
        self.fprev = here
        if "rush" in leg and still:
            # m7-pcplay11: a foe that stands still (st05's robots parked, sub-mode 9: they neither move nor hit) is closed in on to
            # leg['rush'] units and shot from there; a moving one is kept at the near/far distance (they ram and shoot while driving)
            if d > leg["rush"]:
                return "A " + steer(-dx, -dz, d, s["yaw"]) + " 6"
            return "A R2+SQUARE 4" if self.k % 2 else "A R2 4"
        if leg.get("ambush"):
            # m7-pcplay11: stand on the foe's road (st05's robots drive fixed loops; the buster fires along the player's facing, with
            # no lock-on) and fire while it is within leg['fire'] units
            if d > leg.get("fire", 2500):
                hx, hz = leg.get("home", (s["x"], s["z"]))
                hd = math.hypot(hx - s["x"], hz - s["z"])
                if hd > leg.get("hr", 150):           # pushed off the spot by a hit: walk back while no foe is in reach
                    return "A " + steer(hx - s["x"], hz - s["z"], hd, s["yaw"]) + " 6"
                return "A - 4"
            if leg.get("rapid"):
                # m7-pcplay13: a shot every step (the 4-pass hold Redux's pad needs, then a 2-pass release) instead of every
                # other one: R2 turns the player to the robot, the buster reaches about 1,700 units and a crossing is short
                return "A R2+SQUARE 4"
            return "A R2+SQUARE 4" if self.k % 2 else "A R2 4"
        if "far" in leg and d > leg["far"]:
            # m7-pcplay11: a foe out of the buster's reach (a robot of --foe-sel, which no lock-on turns the player to): walk toward it
            self.kstill = 0
            return "A " + steer(-dx, -dz, d, s["yaw"]) + " 6"
        if d >= leg.get("near", 900):
            if "strafe" in leg:
                # m7-pcplay11: locked on (R2), the d-pad side-steps around the foe while firing (the robots' shots go where the player
                # stood); the side flips when the player stops moving (a wall)
                side = self.strafe_side(s, leg["strafe"])
                return f"A R2+SQUARE+{side} 4" if self.k % 2 else f"A R2+{side} 4"
            self.kstill = 0
            if "hold" in leg:
                if "aim" in leg:                        # turn in place (L1 lowers the yaw, R1 raises it) until the foe is ahead
                    want = math.atan2(dx, dz) * 4096 / (2 * math.pi)     # facing(want) points from the player to the foe
                    err = (round(want) - s["yaw"] + 2048) % 4096 - 2048
                    if abs(err) > leg["aim"]:
                        return "A L1 6" if err < 0 else "A R1 6"
                    return f"A {leg['hold']} 6"
                if leg.get("pulse"):                    # m7-pcplay43: a weapon that fires once per press (the Active Buster)
                    return f"A R2+{leg['hold']} 4" if self.k % 2 else "A R2 4"
                return f"A R2+{leg['hold']} 6"        # a held weapon (a beam fires while its button is down)
            return "A R2+SQUARE 4" if self.k % 2 else "A R2 4"
        if self.klast is not None and abs(s["x"] - self.klast[0]) + abs(s["z"] - self.klast[1]) <= 8:
            self.kstill += 1
            if self.kstill >= 2:
                self.kside, self.kstill = -self.kside, 0
        else:
            self.kstill = 0
        self.klast = (s["x"], s["z"])
        th = self.kside * leg.get("turn", 700) * 2 * math.pi / 4096
        rx = dx * math.cos(th) - dz * math.sin(th)
        rz = dx * math.sin(th) + dz * math.cos(th)
        if "runfire" in leg:
            # m7-pcplay44: run locked on (R2: the player keeps facing the foe and the d-pad moves it relative to that facing) and fire
            # leg['runfire'] ("SQUARE": the buster) on every other step, so the shots go on while it backs away
            way = steer(rx, rz, d, s["yaw"])
            return f"A R2+{leg['runfire']}+{way} 6" if self.k % 2 else f"A R2+{way} 6"
        return "A " + steer(rx, rz, d, s["yaw"]) + " 6"


def aim_turn(yaw, px, pz, tx, tz, tol):
    """The held-R2 turn toward (tx, tz) from (px, pz) for a facing yaw, or None within tol: in aim mode (R2 held) RIGHT raises the
    yaw and LEFT lowers it, the other way round from a walk's turn (m7-pcplay46, the Woods boss's north strip)."""
    err = yaw_wrap(yaw_to(tx - px, tz - pz) - yaw)
    if abs(err) <= tol:
        return None
    return "R2+RIGHT" if err > 0 else "R2+LEFT"


def dodge_point(stance, side, width, dz=0):
    """An east-west sidestep point from a stance (x, z): width units to -x for side 1 (+x for side -1), dz units along z. On a narrow
    ledge (the Woods north strip, z 8704..9600) a sidestep across the missile's line keeps the height; the driver flips side on arrival."""
    return stance[0] - width * side, stance[1] + dz


def _flip(side):
    return {"LEFT": "RIGHT", "RIGHT": "LEFT"}.get(side, side)


def pad_dir(way, yaw):
    """The world direction (unit) a d-pad press 'UP+LEFT' moves the player for a facing yaw: the inverse of `steer`."""
    fx, fz = facing(yaw)
    lx, lz = -fz, fx
    vx = vz = 0.0
    for b, (ax, az) in (("UP", (fx, fz)), ("DOWN", (-fx, -fz)), ("LEFT", (lx, lz)), ("RIGHT", (-lx, -lz))):
        if b in way.split("+"):
            vx, vz = vx + ax, vz + az
    n = math.hypot(vx, vz)
    return (vx / n, vz / n) if n else None


def steer(dx, dz, d, yaw):
    """The d-pad toward (dx, dz) for a camera behind the player at angle yaw: UP/DOWN along the facing, LEFT/RIGHT across it."""
    fx, fz = facing(yaw)
    lx, lz = -fz, fx      # the player's left: the facing turned by +0x400
    fa, la = (dx * fx + dz * fz) / d, (dx * lx + dz * lz) / d
    b = []
    if fa > 0.38:
        b.append("UP")
    elif fa < -0.38:
        b.append("DOWN")
    if la > 0.38:
        b.append("LEFT")
    elif la < -0.38:
        b.append("RIGHT")
    return "+".join(b or ["UP"])


# ---- the commands -------------------------------------------------------------------------------------------------------

def parse_xz(text):
    try:
        x, z = (int(v, 0) for v in text.split(","))
    except ValueError as e:
        raise argparse.ArgumentTypeError(f"{text!r}: want X,Z") from e
    return x, z


def cmd_decode(a):
    if a.ram:
        img = Image(Path(a.ram).read_bytes(), RAM_BASE)
    else:
        img = Image(Path(a.ovl).read_bytes(), a.vram)
    json.dump(decode_table(img, a.table, a.areas), sys.stdout, indent=1)
    print()
    return 0


def cmd_plan(a):
    doors = json.loads(Path(a.doors).read_text())
    json.dump(plan(doors, a.area, a.door, a.far, a.via), sys.stdout)
    print()
    return 0


def cmd_walk(a):
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import jev_pcrun  # noqa: E402  (the PC backend; imported here so decode/plan and the tests need no build)
    import jev_play  # noqa: E402
    import pressscript  # noqa: E402
    route = json.loads(Path(a.route).read_text())
    check_keep(route)      # m7-segroute114fix6: refused at load, before the out folder or the run (Walker checks again)
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    pre = jev_play.load_script_file(a.preamble, min_hold=1)   # walk drives pc_game only, which takes a 1-pass hold (m7-pcplay8)
    with open(out / "walker.log", "w") as log:
        w = Walker(route, fight=not a.no_fight, log=log)
        res = jev_pcrun.run_pc("live", pre, out, end_pass=a.end_pass, from_pass=a.from_pass, step=a.step, decide=w,
                               timeout=a.timeout, foe=True, foe_sel=a.foe_sel, card1=a.card1)
    end = res.log["end"]
    acts = [(p, b, h) for p, b, h in res.log["acts"] if b != "-"]
    presses = jev_play.presses_from_acts(pre, acts)
    head = [f"doorroute.py walk {a.route} from pass {a.from_pass} (preamble {a.preamble})",
            "end " + " ".join(f"{k}={end.get(k)}" for k in ("pass", "stage", "x", "y", "z", "hp", "gmode", "reason"))]
    (out / "script.txt").write_text(pressscript.format_script(presses, head, min_hold=1))
    if a.press_out:
        Path(a.press_out).write_text(pressscript.format_script(presses, a.header + head, min_hold=1))
    done = w.i >= len(route)
    if w.seen:
        print(f"doorroute: explored {len(w.seen)} cells: {sorted(w.seen)}")
    print(f"doorroute: {'route done' if done else 'route not done'}: leg {w.i} of {len(route)}, arrivals {w.arrived}, "
          f"end pass {end.get('pass')} stage {end.get('stage')} at ({end.get('x')}, {end.get('y')}, {end.get('z')}), "
          f"stop: {res.stop_reason}")
    return 0 if done else 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    d = sub.add_parser("decode")
    d.add_argument("--ovl", default=str(ROOT / "extract/us/ovl/st00.bin"))
    d.add_argument("--vram", type=lambda v: int(v, 0), default=STAGE0_VRAM)
    d.add_argument("--ram")
    d.add_argument("--table", type=lambda v: int(v, 0), default=STAGE0_TABLE)
    d.add_argument("--areas", type=int, default=STAGE0_AREAS)
    p = sub.add_parser("plan")
    p.add_argument("doors")
    p.add_argument("--area", type=int, required=True)
    p.add_argument("--door", type=int, required=True)
    p.add_argument("--far", action="store_true")
    p.add_argument("--via", type=parse_xz, nargs="*", default=[])
    w = sub.add_parser("walk")
    w.add_argument("route")
    w.add_argument("--card1", type=Path, help="start from this card, with writes only in scratch")
    w.add_argument("out")
    w.add_argument("--preamble", required=True)
    w.add_argument("--from-pass", type=int, required=True)
    w.add_argument("--end-pass", type=int, required=True)
    w.add_argument("--step", type=int, default=6)
    w.add_argument("--timeout", type=float, default=900)
    w.add_argument("--no-fight", action="store_true")
    w.add_argument("--foe-sel", help="pc_game --jev-foe-sel: the foe is the nearest live record of the pool D_8009F108 with one of these "
                   "selectors (e.g. 0x1C, st05 area 1's robots), not the HUD's enemy row")
    w.add_argument("--press-out")
    w.add_argument("--header", nargs="*", default=[])
    a = ap.parse_args(argv)
    try:
        return {"decode": cmd_decode, "plan": cmd_plan, "walk": cmd_walk}[a.cmd](a)
    except (OSError, RouteError, json.JSONDecodeError) as e:
        print(f"doorroute: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""The player behind `jev_play.py play`: goal, memory and the question it asks Jev (docs/emulator.md, "Input recording and the Jev player").

Code keeps everything that is arithmetic or memory (the coarse grid of visited cells, the recent actions, what each action did last time,
stuck detection, the budget, the fall-back rules); Jev is asked one Choice per step and answers with an option name. What reaches the
API is `Agent.request_state` plus the instructions and option descriptions below: numbers, booleans and our own words, derived from the
state line the probe sends (numbers read from RAM), never memory contents, text or images.

Pure Python; the decider (Jev over HTTP, a random one, a scripted one) is passed in.
"""
import collections
import math
import random

CELL = 512              # the coarse grid: world units per cell (the player moved ~800 units in a 100-pass walk on the play path)
SLIDE_MAX = 200         # units: the farthest along a wall a blocked move can slide in one step and still count as a slide (a step is ~160)
MOVE_EPS = 40           # units: a displacement below this is "no movement"
TURN_EPS = 100          # yaw units (4096 a turn): a yaw change above this with no movement is "turned"
STUCK_AFTER = 3         # consecutive steps with a movement action and no effect
ESCAPE_AFTER = 5        # after this many, code takes over with the escape sequence
DEFAULT_MIN_CONFIDENCE = 0.15
WINDOW_IDLE_AFTER = 30  # steps with a window open and nothing about it changing (the typing delay is at most 29 passes, the step is 6)
WINDOW_MAX_STEPS = 300  # steps a window may stay open (the first tutorial's is ~150 at the play path's pace) before the code tries things
WINDOW_RESTARTS = 4     # text restarts in one window episode before the code tries things
RESTART_BACK = 0x10     # bytes: a parse position that moves back by more than this is the text starting again
WINDOW_RECOVERY_STEPS = 80   # decisions of the window code (question actions and escape buttons alike; ~480 passes) with no progress before the run quits
HURT_FIRE_STEPS = 10    # steps of lock-on fire after a hit, counted once the knock-down is over (the first fight, docs/emulator.md: a hit knocks the player
                        # down for ~26 passes, ~5 steps, the game takes no pad input then, and one enemy took ~100 passes of R2+SQUARE held to kill)
HURT_FIRE_MAX = 30      # fire steps in all between two queries, knocked down or not, however often health falls (r7 review: loss/recovery renewed
                        # the fire for ever); the stun steps count here, so a stun flag that never cleared cannot hold the fire either
CODE_IDLE_MAX = 100     # consecutive steps decided by a code-owned rule (window, escape, hurt fire) with no progress: the run quits
CODE_RUN_MAX = 200      # consecutive steps decided by a code-owned rule, progress or not (the hard bound): the run quits
WALL_AFTER = 2          # failed ALIGNED attempts (the move lies along the cell edge's axis) to walk out of a cell in one direction (nothing moved, not
                        # knocked down, no window) before that edge is a wall; an edge the player was seen to cross is never one (m7-jevnav r2: a failed
                        # oblique sidestep into the side wall of the dead end was read as a wall on the corridor behind it)
ALIGN_TAN = 0.35        # a move is aligned when its minor world component is at most this fraction of its major one (about 19 degrees off the axis)
EXACT_TAN = 0.001       # ... and exact when at most this (0.06 degrees: a heading on the axis to within the rounding of a step, ~0.2 units of a 160-unit step):
                        # then its failure cannot be the minor component hitting some other wall. A heading a degree or two off the axis is not exact: the game
                        # does not slide, so even 0.7 units of minor component into a flush side wall stops the whole move (m7-jevnav r2 review, P1)
SAME_SPOT = 64          # units along the minor axis: failures this close together (a turn on the spot leaves them at 0) were made from the same place, where
                        # the player cannot be within reach (<= ALIGN_TAN * 160 = 56 units) of the side walls on both sides of a passage
SPOTS_MAX = 16          # failed positions kept per sign of the minor component (the newest; an opposite pair within SAME_SPOT makes the edge conclusive
                        # when its second half arrives, so a dropped old position only loses a pair that could still come)
ALIGN_TURNS_MAX = 6     # consecutive turns the code's walk makes to line a blocked oblique move up with its axis before it tries the move anyway
ALIGN_EPISODES = 2      # such runs of turns for one edge of one cell, until a walk or a crossing there clears the count (a coarse turn may never line up)
TURN_STREAK_MAX = 12    # consecutive turn-on-the-spot answers (L1/R1; a turn ramps up to ~430 yaw units a step: about a full circle in 10 steps) before the
                        # code replaces the next one (m7-jevnav: real-4 spent 838 steps on `left`, which strafes into a wall)
STALL_STEPS = 45        # steps with no new cell (~270 passes) before the code walks the path to the nearest unvisited cell itself
EXPLORE_MAX = 30        # steps of one such walk (a new cell ends it sooner); then EXPLORE_COOLDOWN steps pass before another may start
EXPLORE_COOLDOWN = 40
FIGHT_STEPS = 12        # steps of lock-on fire the code gives when every reachable cell is visited and nothing new came for STALL_STEPS steps (m7-jevnav:
                        # the first area is a closed 16-cell corridor with enemies in it, so exploring runs out and the fight is what is left); then
FIGHT_COOLDOWN = 40     # steps pass, in which Jev is asked, before another burst

# option -> (buttons, hold in passes (None = the step length), description). The buttons are the ones the play path uses
# (docs/hard-ptrorder.md, "The play path"); START and SELECT are not offered. Measured (docs/emulator.md, "The first corridor (m7-jevnav)"): the
# d-pad up/down walk along the facing, the d-pad LEFT/RIGHT sidestep (the position changes by ~160 units a 6-pass step, the facing does not),
# L1/R1 turn on the spot (the facing changes, the position does not), so `left`/`right` of the first four runs were sidesteps and the
# "sidestep" options (L1/R1) were turns.
OPTIONS = {
    "forward": ("UP", None, "hold the d-pad up: walk ahead, the way the player faces"),
    "back": ("DOWN", None, "hold the d-pad down: walk backwards"),
    "sidestep_left": ("LEFT", None, "hold the d-pad left: step sideways to the left; the player keeps facing the same way"),
    "sidestep_right": ("RIGHT", None, "hold the d-pad right: step sideways to the right; the player keeps facing the same way"),
    "forward_left": ("UP+LEFT", None, "hold up and left: walk ahead while stepping to the left"),
    "forward_right": ("UP+RIGHT", None, "hold up and right: walk ahead while stepping to the right"),
    "turn_left": ("L1", None, "hold L1: turn on the spot to the left (the player does not move, only the facing changes)"),
    "turn_right": ("R1", None, "hold R1: turn on the spot to the right (the player does not move, only the facing changes)"),
    "confirm": ("CROSS", 4, "tap the cross button: turn a text page, select the highlighted answer, open a door, jump"),
    "cancel": ("CIRCLE", 4, "tap the circle button: close or refuse"),
    "attack": ("SQUARE", 4, "tap the square button: fire the buster at what is in front"),
    "lock_on_attack": ("R2+SQUARE", None, "hold the lock-on button and fire: shoot the nearest enemy"),
    "wait": ("-", None, "press nothing for one step"),
}
WINDOW_QUIT = "<quit>"  # window_action's answer when the recovery allowance is spent
# What the code tries when a window will not go away: the buttons of the play path, one per step, round and round.
WINDOW_ESCAPE = ("cancel", "confirm", "sidestep_right", "sidestep_left", "forward", "back", "attack", "wait")
ESCAPE = ("back", "sidestep_left", "sidestep_right", "forward_left", "forward_right", "turn_left", "turn_right")
TRANSLATIONS = ("forward", "back", "sidestep_left", "sidestep_right", "forward_left", "forward_right")   # actions that move the player
TURNS = ("turn_left", "turn_right")                                                                       # actions that change the facing only
MOVES = TRANSLATIONS + TURNS
# the body-frame vector of a translation: (ahead, to the left); the world direction is ahead * facing + left * left-of-facing
BODY = {"forward": (1, 0), "back": (-1, 0), "sidestep_left": (0, 1), "sidestep_right": (0, -1), "forward_left": (1, 1), "forward_right": (1, -1)}
PURE_MOVES = ("forward", "back", "sidestep_left", "sidestep_right")
COMPASS4 = {"x_plus": (1, 0), "x_minus": (-1, 0), "z_plus": (0, 1), "z_minus": (0, -1)}
OPPOSITE = {"x_plus": "x_minus", "x_minus": "x_plus", "z_plus": "z_minus", "z_minus": "z_plus"}
SECTORS = ("ahead", "ahead_left", "left", "behind_left", "behind", "behind_right", "right", "ahead_right")
NOWHERE = "nowhere_reachable"
BLOCKED_WORDS = ("wall", "blocked_from_here")

INSTRUCTIONS = (
    "You are controlling the player character, a robot hero, in a 3D action-adventure game with a gamepad. Choose the next action. "
    "The goal: explore new places, advance tutorials, text windows and doors, and avoid dying (health is health; when health_lost_last_step is "
    "above 0 an enemy is hurting the player, and the code then shoots the nearest enemy by itself for about a minute, as soon as the "
    "player can move again; knocked_down is true while the player is knocked down and cannot act). "
    "The code divides the map into cells and remembers which ones the player has been in and where it ran into a wall. unexplored_is says "
    "where the nearest cell never visited lies, relative to the way the player faces (ahead, ahead_left, left, behind_left, behind, "
    "behind_right, right, ahead_right), and unexplored_cells_away how many cells away it is; nowhere_reachable means every cell that can be "
    "reached has been visited: the area is walked out, so what is left is to fight the enemies in it (lock_on_attack shoots the nearest one) "
    "and to advance any window or door. what_each_move_leads_to says where each walking action goes: wall (blocked, do not choose it), blocked_from_here (this "
    "slanted move just failed here; turn a little, or choose another), unvisited, or visited_N_times. The d-pad moves the player without turning: forward/back walk the way the player faces, sidestep_left/sidestep_right "
    "step sideways, so to reach something on the left take sidestep_left, no turning needed. turn_left/turn_right only change the facing and "
    "never move the player: do not turn for more than a few steps in a row. "
    "If message_window_open is true, choose confirm to turn the page (the code answers questions by itself). "
    "Otherwise pick the walking action that leads toward unexplored_is, preferring moves that lead to unvisited cells; "
    "what_each_action_did_last_time says what each action did the last time it was tried (moved, turned, blocked). "
    "If stuck is true the last actions did not move the player: choose a different action from recent_actions."
)


def compass(dx, dz):
    """The 8-way bucket of a ground-plane displacement as one of x_plus, x_minus, z_plus, z_minus or a diagonal of two."""
    ax, az = abs(dx), abs(dz)
    xs = "x_plus" if dx > 0 else "x_minus"
    zs = "z_plus" if dz > 0 else "z_minus"
    if ax > 2.4 * az:
        return xs
    if az > 2.4 * ax:
        return zs
    return f"{xs}_{zs}"


def cell_of(x, z):
    return (x // CELL, z // CELL)


def facing(yaw):
    """The ground-plane unit vectors (x, z) of the way the player faces and of its left, from the yaw word (4096 units a turn). Measured on
    the first corridor (docs/emulator.md, "The first corridor (m7-jevnav)"): yaw 0 walks toward -z and its left is +x; a larger yaw turns the
    facing to the right (yaw 1024 walks toward -x)."""
    th = 2.0 * math.pi * yaw / 4096.0
    return (-math.sin(th), -math.cos(th)), (math.cos(th), -math.sin(th))


def world_dir(action, yaw):
    """The world direction (x, z) a walking action takes the player in at this yaw."""
    (fx, fz), (lx, lz) = facing(yaw)
    a, l = BODY[action]
    return a * fx + l * lx, a * fz + l * lz


def dominant(vx, vz):
    """The compass4 name of the axis a ground-plane vector mostly lies along (ties go to x)."""
    if abs(vx) >= abs(vz):
        return "x_plus" if vx > 0 else "x_minus"
    return "z_plus" if vz > 0 else "z_minus"


def angle_to(direction, yaw):
    """Degrees from the facing to a compass4 direction, positive toward the left, in (-180, 180]."""
    (fx, fz), (lx, lz) = facing(yaw)
    tx, tz = COMPASS4[direction]
    return math.degrees(math.atan2(lx * tx + lz * tz, fx * tx + fz * tz))


def sector_of(direction, yaw):
    """One of SECTORS: where a compass4 direction lies relative to the facing."""
    return SECTORS[int(round(angle_to(direction, yaw) / 45.0)) % 8]


def pure_move_toward(direction, yaw):
    """The one of forward / back / sidestep_left / sidestep_right (the four d-pad directions) that takes the player closest to a compass4
    direction at this yaw."""
    a = angle_to(direction, yaw)
    e = 1e-6                                               # a facing exactly 45 degrees off an axis is not a coin toss of rounding errors
    if -45.0 - e <= a <= 45.0 + e:
        return "forward"
    if 45.0 < a <= 135.0 + e:
        return "sidestep_left"
    if -135.0 - e <= a < -45.0:
        return "sidestep_right"
    return "back"


def aligned(vx, vz):
    """True when a ground-plane vector lies along its dominant axis (minor component <= ALIGN_TAN of the major one)."""
    major, minor = max(abs(vx), abs(vz)), min(abs(vx), abs(vz))
    return minor <= ALIGN_TAN * major


def misalignment(direction, yaw, move=None):
    """Degrees by which the d-pad move nearest a compass4 direction (or `move`) is off that direction, positive when the direction lies to the
    left of the move: a positive value is cured by turning left."""
    a = angle_to(direction, yaw)
    base = {"forward": 0.0, "sidestep_left": 90.0, "back": 180.0, "sidestep_right": -90.0}[move or pure_move_toward(direction, yaw)]
    return (a - base + 180.0) % 360.0 - 180.0


def stop_text(e):
    """Why the decider ended, for the summary, the reply line and the logs: the exception's `.reason` (a fixed text: BudgetStop, ApiFailure,
    the scripted decider's end), else only the exception's class name. Never the exception's own text, which could hold anything."""
    reason = getattr(e, "reason", None)
    if not isinstance(reason, str) or not reason:
        return f"decider failed ({type(e).__name__})"
    return "".join(c if " " <= c <= "~" else "?" for c in reason)[:120]


class Agent:
    """One run's memory and the step function. `decider.choose(request_state, instructions, criteria) -> (option, confidence, probs)` may raise
    any exception with a `.reason` attribute (BudgetStop) or ApiFailure: the agent then answers with a quit and keeps `stop_reason`."""

    def __init__(self, decider, step=6, min_confidence=DEFAULT_MIN_CONFIDENCE, goal_pass=0, budget=None):
        self.decider = decider
        self.budget = budget               # its time cap (and cancel) also covers the code's own escape overrides, which never reach the decider
        self.step = step
        self.min_confidence = min_confidence
        self.visited = collections.Counter()
        self.recent = collections.deque(maxlen=6)
        self.effects = {}
        self.prev = None
        self.prev_action = None
        self.steps = 0
        self.new_cell_last = False
        self.since_new = 0
        self.nomove_streak = 0
        self.hp_lost = 0
        self.fallbacks = 0
        self.overrides = 0
        self.asked = 0
        self.timeline = []                 # (pass, stage, win) at each change
        self.actions = collections.Counter()
        self.min_hp = None
        self.dead = False
        self.stop_reason = None
        self.max_streak = 0
        self.last_answer = None
        # message windows: how long the current one has been open, whether anything about it moves, how often its text started again
        self.win_steps = 0
        self.win_idle = 0
        self.win_restarts = 0
        self.win_escape = 0
        self.win_recovery = 0              # escape buttons since the last progress
        self.win_txt_max = 0               # the furthest the text got in this episode
        self.want_sel = 1                  # the answer the code gives to a question: 1 = the second (the first tutorial's "again?" is No)
        self.confirmed_question = False
        self.confirmed_sel = 1
        self.window_rule_steps = 0
        self.window_escapes = 0
        self.answer_flips = 0
        self.max_win_steps = 0
        self.hurt_left = 0                 # steps of code-owned lock-on fire still to go (the knock-down steps are not counted)
        self.stunned = False               # this step's state: the player is knocked down (the game takes no pad input)
        self.fire_seen = 0                 # states in which the game said the shot button was accepted (`fire`): the evidence the fire worked
        self.stun_steps = 0                # states in which the player was knocked down
        self.hurt_steps = 0
        self.hurt_since_query = 0          # fire steps since the decider was last asked
        self.progressed = True             # this step's state shows progress: the player moved, health changed, a new cell, the window closed or the text got further
        self.txt_progress = False
        self.code_run = 0                  # consecutive steps a code-owned rule decided, no query in between
        self.code_idle = 0                 # of those, the steps since the last progress
        self.code_rule = None
        self.max_code_run = 0
        self.blocked = collections.Counter()   # (cell, compass4) -> failed aligned attempts to walk out of the cell that way; >= WALL_AFTER is a wall
        self.oblique = collections.Counter()   # (cell, compass4) -> failed oblique attempts (evidence about the position and heading, not about the edge)
        self.pending = {}                      # (cell, compass4) -> [failures, {sign of the minor component: [the positions along the minor axis of its failed attempts]}, an exact one seen]
        self.crossed = set()                   # (cell, compass4): edges the player was seen to cross (either way); these are never walls
        self.align_episodes = collections.Counter()   # (cell, compass4) -> runs of line-up turns made for that edge
        self.align_dir = None                  # the direction of that run of turns
        self.align_streak = 0                  # consecutive turns the code's walk made to line a move up
        self.align_turns = 0
        self.turn_streak = 0               # consecutive steps whose action was a turn on the spot
        self.max_turn_streak = 0
        self.turn_overrides = 0            # Jev's turn answers the code replaced after TURN_STREAK_MAX turns in a row
        self.explore_left = 0              # steps still to go in the code's walk to the nearest unvisited cell
        self.explore_cool = 0              # steps before another such walk may start
        self.explore_steps = 0
        self.explore_episodes = 0
        self.nowhere_steps = 0             # states in which every reachable cell was visited
        self.fight_left = self.fight_cool = self.fight_steps = self.fight_episodes = 0

    # --- memory ------------------------------------------------------------------------------------------------------
    def observe(self, s):
        """Fold one state (dict from the probe) into the memory, judging the effect of the action taken at the previous step."""
        cell = cell_of(s["x"], s["z"])
        self.new_cell_last = self.visited[cell] == 0
        self.visited[cell] += 1
        self.since_new = 0 if self.new_cell_last else self.since_new + 1
        if not self.timeline or self.timeline[-1][1:] != (s["stage"], s["win"]):
            self.timeline.append((s["pass"], s["stage"], s["win"]))
        self.min_hp = s["hp"] if self.min_hp is None else min(self.min_hp, s["hp"])
        self.hp_lost = 0
        self.stunned = bool(s.get("stun", 0))
        self.stun_steps += self.stunned
        self.fire_seen += bool(s.get("fire", 0))
        self.progressed = self.prev is None or self.new_cell_last
        if self.prev is not None:
            self.hp_lost = max(0, self.prev["hp"] - s["hp"])
            self.note_crossing(self.prev, s)           # by any means: a walk, or the slide of a knock-down
            if self.hp_lost > 0:
                # a hit renews the fire, but never beyond HURT_FIRE_MAX fire steps between two queries
                self.hurt_left = min(HURT_FIRE_STEPS, max(0, HURT_FIRE_MAX - self.hurt_since_query))
            if self.prev_action in MOVES:
                dx, dz = s["x"] - self.prev["x"], s["z"] - self.prev["z"]
                dyaw = (s["yaw"] - self.prev["yaw"] + 2048) % 4096 - 2048
                moved = abs(dx) + abs(dz) >= MOVE_EPS
                if moved or abs(dyaw) >= TURN_EPS:
                    self.effects[self.prev_action] = "moved" if moved else "turned"
                    self.nomove_streak = 0
                else:
                    self.effects[self.prev_action] = "blocked"
                    if self.prev["msg"] == 0 and s["msg"] == 0:
                        self.nomove_streak += 1
                if self.prev_action in TRANSLATIONS and moved:
                    wx, wz = world_dir(self.prev_action, self.prev["yaw"])
                    key = (cell_of(self.prev["x"], self.prev["z"]), dominant(wx, wz))
                    sx, sz = COMPASS4[key[1]]
                    if dominant(dx, dz) == key[1]:           # a walk that went that way takes the failures away
                        self.forget(key)
                    elif self.slid(wx, wz, dx, dz, sx, sz) and self.can_judge(s):
                        # a shallow move into a wall slides along it (m7-jevnav r3, the live 4506 dry run: `sidestep_left` at yaw 1865, (-0.96, -0.28),
                        # at the x = 2593 wall moved z by 44 and x not at all): it "moved", but not along the edge it was meant for, and its other
                        # component got through, so that component is not what stopped it
                        self.failure(key, wx, wz, self.prev["z"] if abs(wx) >= abs(wz) else self.prev["x"], slid=True)
                elif self.prev_action in TRANSLATIONS:
                    # a walk out of a cell that moved nothing (the game takes no input while knocked down, and none in a window). The game does not
                    # slide along a wall (a sidestep into the side wall stands still although its other component is free), so an oblique failure
                    # says nothing about the edge it points at: only a move along the edge's axis counts against it
                    if self.can_judge(s):
                        wx, wz = world_dir(self.prev_action, self.prev["yaw"])
                        key = (cell_of(self.prev["x"], self.prev["z"]), dominant(wx, wz))
                        self.failure(key, wx, wz, self.prev["z"] if abs(wx) >= abs(wz) else self.prev["x"])
            elif self.prev_action is not None:
                self.nomove_streak = 0
        self.max_streak = max(self.max_streak, self.nomove_streak)
        self.observe_window(s)
        if self.prev is not None:
            self.progressed = (self.progressed or self.txt_progress or s["hp"] != self.prev["hp"]
                               or abs(s["x"] - self.prev["x"]) + abs(s["z"] - self.prev["z"]) >= MOVE_EPS
                               or (self.prev["msg"] != 0 and s["msg"] == 0))     # the window closed
        self.prev = s

    def observe_window(self, s):
        """The message-window memory: consecutive steps open, steps in which nothing about it changed (position of the text, question,
        selected answer, which slots are open) and restarts of the text (the parse position jumps back)."""
        self.txt_progress = False
        if s["msg"] == 0:
            self.win_steps = self.win_idle = self.win_restarts = self.win_escape = self.win_recovery = 0
            self.win_txt_max = 0
            self.confirmed_question = False
            return
        was_open = self.prev is not None and self.prev["msg"] != 0
        self.win_steps += 1
        self.max_win_steps = max(self.max_win_steps, self.win_steps)
        if not was_open:
            self.win_idle = self.win_restarts = self.win_escape = self.win_recovery = 0
            self.win_txt_max = s.get("txt", 0)
            return
        sig = lambda t: (t["msg"], t.get("ask", 0), t.get("sel", 0), t.get("txt", 0))  # noqa: E731
        self.win_idle = self.win_idle + 1 if sig(s) == sig(self.prev) else 0
        # progress ends the recovery allowance's count: the text got further than ever in this episode (a looping text does not), the
        # player moved or the health changed (a new question, a changed selection or a text going back and forth are not progress)
        progress = False
        if s.get("txt", 0) > self.win_txt_max:
            self.win_txt_max = s.get("txt", 0)
            progress = self.txt_progress = True
            self.confirmed_question = False        # the text got past where the confirmed answer was given: the answer worked
        if abs(s["x"] - self.prev["x"]) + abs(s["z"] - self.prev["z"]) >= MOVE_EPS or s["hp"] != self.prev["hp"]:
            progress = True
        if progress:
            self.win_recovery = 0
        if s.get("txt", 0) < self.prev.get("txt", 0) - RESTART_BACK:
            self.win_restarts += 1
            if self.confirmed_question:
                # the question was confirmed and the text began again: that answer sends the text round, take the other one next time
                self.want_sel = self.confirmed_sel ^ 1
                self.answer_flips += 1
                self.confirmed_question = False
        if s.get("ask", 0) and not self.prev.get("ask", 0):
            self.confirmed_question = False        # a question appears with no restart in between: the confirmed answer led somewhere else

    def forget(self, key):
        self.blocked.pop(key, None)
        self.oblique.pop(key, None)
        self.pending.pop(key, None)
        self.align_episodes.pop(key, None)

    @staticmethod
    def slid(wx, wz, dx, dz, sx, sz):
        """True when a move commanded along (wx, wz) went nowhere along the edge's axis (sx, sz) but along the other one, in the commanded
        direction and by no more than a step (SLIDE_MAX), the axis displacement itself below MOVE_EPS in either direction (a carry backwards
        along the axis is not a slide): a slide along a wall, not a carry (a knock-down, a cutscene) or a teleport."""
        lat_c, lat = (wz, dz) if sx else (wx, dx)
        return abs(dx * sx + dz * sz) < MOVE_EPS and lat * lat_c > 0 and abs(lat) <= SLIDE_MAX

    def can_judge(self, s):
        """True when the previous action's effect says something about the map: the game takes no pad input while knocked down or in a window."""
        return not self.prev.get("stun", 0) and not s.get("stun", 0) and self.prev["msg"] == 0 and s["msg"] == 0

    def failure(self, key, wx, wz, lateral=0, slid=False):
        """One failed move whose world direction (wx, wz) mostly points along the edge `key`, made at position `lateral` along the other axis.
        The game does not slide along a wall, so a move with ANY component into some other wall (the player stands flush against it, or against
        the side of a dead end) fails too, however small the component. The edge is a wall after WALL_AFTER failures of which one was exact (a
        heading on the axis: no minor component at all) or two, with the minor component on opposite sides, were made from the same spot (a
        side wall can stop only one of them), or one that slid (moved along the wall with its other component: that component got through); a
        slanted move is also counted in `oblique`, which the walk reads to line it up."""
        major, minor = (wx, wz) if abs(wx) >= abs(wz) else (wz, wx)
        ev = self.pending.setdefault(key, [0, {}, False])
        ev[0] += 1
        if slid or abs(minor) <= EXACT_TAN * abs(major):
            ev[2] = True
        else:
            seen = ev[1].setdefault(minor > 0, [])
            if lateral not in seen:
                seen.append(lateral)
                del seen[:-SPOTS_MAX]
        if not aligned(wx, wz):
            self.oblique[key] += 1
        if ev[0] >= WALL_AFTER and self.conclusive(ev):
            self.blocked[key] = max(self.blocked[key], WALL_AFTER)

    @staticmethod
    def conclusive(ev):
        """True when the failures of `ev` rule out that a side wall alone stopped them: an exact one, or failures with the minor component on
        both sides from (nearly) the same spot."""
        if ev[2]:
            return True
        if len(ev[1]) < 2:
            return False
        return any(abs(a - b) <= SAME_SPOT for a in ev[1][True] for b in ev[1][False])

    def note_crossing(self, a, b):
        """An observed move from one cell into the one next to it: that edge is open (either way), whatever failed there before or fails later."""
        ca, cb = cell_of(a["x"], a["z"]), cell_of(b["x"], b["z"])
        for d, (dx, dz) in COMPASS4.items():
            if (ca[0] + dx, ca[1] + dz) == cb:
                self.crossed.add((ca, d))
                self.crossed.add((cb, OPPOSITE[d]))
                for key in ((ca, d), (cb, OPPOSITE[d])):
                    self.forget(key)

    def is_wall(self, cell, direction):
        """True when walking out of `cell` toward `direction` failed WALL_AFTER aligned times (from this cell, or into it from the other side)
        and the player was never seen to cross that edge."""
        if (cell, direction) in self.crossed:
            return False
        dx, dz = COMPASS4[direction]
        other = (cell[0] + dx, cell[1] + dz)
        return self.blocked[(cell, direction)] >= WALL_AFTER or self.blocked[(other, OPPOSITE[direction])] >= WALL_AFTER

    @property
    def walls(self):
        return sum(1 for k, v in self.blocked.items() if v >= WALL_AFTER and k not in self.crossed)

    def frontier(self, s):
        """The nearest never-visited cell the player may walk to: a breadth-first search over the visited cells, across edges that are not
        walls, trying the directions nearest the facing first. Returns (compass4 direction of the first step, cells to walk) or None when
        every reachable cell has been visited."""
        start = cell_of(s["x"], s["z"])
        order = sorted(COMPASS4, key=lambda d: abs(angle_to(d, s["yaw"])))
        seen = {start}
        queue = collections.deque([(start, None, 0)])
        while queue:
            cell, first, dist = queue.popleft()
            for d in order:
                if self.is_wall(cell, d):
                    continue
                nxt = (cell[0] + COMPASS4[d][0], cell[1] + COMPASS4[d][1])
                if nxt in seen:
                    continue
                step = first or d
                if self.visited[nxt] == 0:
                    return step, dist + 1
                seen.add(nxt)
                queue.append((nxt, step, dist + 1))
        return None

    def walk_action(self, s, align=True):
        """The action that takes the player toward the nearest unvisited cell, or forward when there is none. The code walks along the grid
        axes: when the d-pad move nearest the first step's compass direction is more than ~19 degrees off that direction (a slanted move
        that fails says nothing about the edge: the game does not slide along a wall), a turn on the spot comes first, at most
        ALIGN_TURNS_MAX in a row. Failures that are not yet telling (one side of the minor component only, however small: a flush side wall
        stops a nearly cardinal move too) get up to ALIGN_EPISODES more runs of turns per edge, toward the axis and past it, so that the next
        attempt has the minor component on the other side (a turn is 26 degrees: for a nearly cardinal head it lands outside the aligned
        window, and that oblique attempt is made at once; its failure from the same spot is what makes the edge a wall)."""
        f = self.frontier(s)
        if not f:
            return "forward"
        move = pure_move_toward(f[0], s["yaw"])
        if not align:
            return move
        key = (cell_of(s["x"], s["z"]), f[0])
        err = misalignment(f[0], s["yaw"])
        want = abs(err) > math.degrees(math.atan(ALIGN_TAN))
        episode = False
        ev = self.pending.get(key)
        if not want and ev is not None and not self.conclusive(ev) and abs(err) > math.degrees(math.atan(EXACT_TAN)):
            vx, vz = world_dir(move, s["yaw"])
            minor = vx if abs(vz) >= abs(vx) else vz
            want = episode = (minor > 0) in ev[1]
        turn = "turn_left" if err > 0 else "turn_right"
        if self.align_streak > 0 and turn != self.align_dir:
            want = False                     # the last turn overshot the window: take the heading, a turn back would only swing round again
        if want and self.align_streak < ALIGN_TURNS_MAX and (self.align_streak > 0 or not episode or self.align_episodes[key] < ALIGN_EPISODES):
            if self.align_streak == 0 and episode:
                self.align_episodes[key] += 1
            self.align_streak += 1
            self.align_turns += 1
            self.align_dir = turn
            return turn
        self.align_streak = 0
        return move

    def confirm_due(self, s):
        """True when the walk toward the nearest unvisited cell has unconfirmed one-sided failures at its first edge and line-up runs left for it."""
        f = self.frontier(s)
        if not f:
            return False
        key = (cell_of(s["x"], s["z"]), f[0])
        ev = self.pending.get(key)
        return (ev is not None and not self.conclusive(ev) and self.align_episodes[key] < ALIGN_EPISODES
                and abs(misalignment(f[0], s["yaw"])) > math.degrees(math.atan(EXACT_TAN)))

    def moves_lead_to(self, s):
        """For each of the four d-pad directions: wall, unvisited or visited_N_times, for the cell the move leads into."""
        cell = cell_of(s["x"], s["z"])
        out = {}
        for a in PURE_MOVES:
            vx, vz = world_dir(a, s["yaw"])
            d = dominant(vx, vz)
            if self.is_wall(cell, d):
                out[a] = "wall"
            elif self.oblique[(cell, d)] >= WALL_AFTER and not aligned(vx, vz):
                out[a] = "blocked_from_here"
            else:
                n = self.visited[(cell[0] + COMPASS4[d][0], cell[1] + COMPASS4[d][1])]
                out[a] = "unvisited" if n == 0 else f"visited_{n}_times"
        return out

    @property
    def stuck(self):
        return self.nomove_streak >= STUCK_AFTER

    def request_state(self, s):
        """The state object sent to Jev: derived numbers and booleans, nothing else."""
        cell = cell_of(s["x"], s["z"])
        front = self.frontier(s)
        return {
            "step": self.steps,
            "message_window_open": s["msg"] != 0,
            "question_open": s.get("ask", 0) != 0,
            "steps_in_window": self.win_steps,
            "health": s["hp"],
            "health_lost_last_step": self.hp_lost,
            "visits_to_current_cell": self.visited[cell],
            "cells_visited_total": len(self.visited),
            "new_cell_last_step": self.new_cell_last,
            "steps_since_new_cell": self.since_new,
            "stuck": self.stuck,
            "knocked_down": bool(s.get("stun", 0)),
            "unexplored_is": NOWHERE if front is None else sector_of(front[0], s["yaw"]),
            "unexplored_cells_away": 0 if front is None else front[1],
            "what_each_move_leads_to": self.moves_lead_to(s),
            "recent_actions": list(self.recent),
            "what_each_action_did_last_time": dict(self.effects),
        }

    # --- rules (the fall-back and the escape) --------------------------------------------------------------------------
    def rule_action(self, s):
        """The code's own choice: confirm in a message window, the escape sequence when stuck, else the step toward the nearest unvisited cell."""
        if s["msg"] != 0:
            return "confirm"
        if self.stuck:
            return ESCAPE[(self.nomove_streak - STUCK_AFTER) % len(ESCAPE)]
        return self.walk_action(s)

    def explore_action(self, s):
        """The code's walk to the nearest unvisited cell when the player has found nothing new for STALL_STEPS steps: at most EXPLORE_MAX steps
        (a new cell ends it sooner), then EXPLORE_COOLDOWN steps before another. Returns the action, or None when no walk is due. Only called
        for a step no other code-owned rule decides."""
        if self.explore_left > 0 and self.new_cell_last:
            self.explore_left = 0                                 # it found something: Jev takes over again
        if self.explore_left <= 0:
            if self.explore_cool > 0:
                self.explore_cool -= 1
                return None
            if self.since_new < STALL_STEPS or self.frontier(s) is None:
                return None
            self.explore_left = EXPLORE_MAX
            self.explore_episodes += 1
        action = self.walk_action(s)
        self.explore_left -= 1
        self.explore_steps += 1
        if self.explore_left == 0:
            self.explore_cool = EXPLORE_COOLDOWN
        return action

    def fight_action(self, s):
        """Lock-on fire when the area is walked out (no unvisited cell reachable) and nothing new came for STALL_STEPS steps: bursts of
        FIGHT_STEPS steps, FIGHT_COOLDOWN steps apart. Returns the action or None. Only called for a step no other code-owned rule decides."""
        if self.fight_left <= 0:
            if self.fight_cool > 0:
                self.fight_cool -= 1
                return None
            if self.since_new < STALL_STEPS or self.frontier(s) is not None:
                return None
            self.fight_left = FIGHT_STEPS
            self.fight_episodes += 1
        self.fight_left -= 1
        self.fight_steps += 1
        if self.fight_left == 0:
            self.fight_cool = FIGHT_COOLDOWN
        return "lock_on_attack"

    def window_action(self, s):
        """The code's own handling of an open message window, or None to let Jev choose (text pages: confirm). A question is answered by
        moving the selection to `want_sel` (right = the second answer) and confirming; a window that stays (open too long, nothing
        changing, the text restarting again and again) gets the buttons of WINDOW_ESCAPE one step at a time."""
        if s.get("ask", 0) and self.win_idle < WINDOW_IDLE_AFTER:
            # a question keeps its priority over the duration and restart thresholds: select the wanted answer and confirm it; only a
            # question in which nothing moves for WINDOW_IDLE_AFTER steps falls through to the escape buttons
            if self.win_recovery >= WINDOW_RECOVERY_STEPS:
                return WINDOW_QUIT
            self.win_recovery += 1               # question actions are decisions of the window code too: a question loop is bounded like the escapes
            sel = 1 if s.get("sel", 0) else 0
            if sel != self.want_sel:
                return "sidestep_right" if self.want_sel else "sidestep_left"
            self.confirmed_question, self.confirmed_sel = True, sel
            return "confirm"
        stuck = (self.win_idle >= WINDOW_IDLE_AFTER or self.win_steps >= WINDOW_MAX_STEPS or self.win_restarts >= WINDOW_RESTARTS)
        if stuck:
            if self.win_recovery >= WINDOW_RECOVERY_STEPS:
                return WINDOW_QUIT
            action = WINDOW_ESCAPE[self.win_escape % len(WINDOW_ESCAPE)]
            self.win_escape += 1
            self.win_recovery += 1
            self.window_escapes += 1
            if action == "confirm" and s.get("ask", 0):
                self.confirmed_question, self.confirmed_sel = True, 1 if s.get("sel", 0) else 0   # an escape-mode confirm answers too
            return action
        return None

    def code_owned_step(self, rule):
        """Book-keeping for a step a code-owned rule (message window, hurt fire, escape override) decides without a query: the budget's caps
        hold (an exhausted query, dollar or time cap ends the run although the decider is not asked), and the steps of this kind in a row are
        bounded: CODE_IDLE_MAX of them with no progress, or CODE_RUN_MAX with or without, end the run with the rule named. Returns the quit
        reply line, or None."""
        self.code_rule = rule
        if self.budget is not None:
            try:
                self.budget.check_caps()
            except Exception as e:           # noqa: BLE001 - BudgetStop
                self.stop_reason = stop_text(e)
                return "Q " + self.stop_reason[:70]
        self.code_run += 1
        self.code_idle = 0 if self.progressed else self.code_idle + 1
        self.max_code_run = max(self.max_code_run, self.code_run)
        if self.code_idle > CODE_IDLE_MAX:
            self.stop_reason = f"{rule}: {CODE_IDLE_MAX} steps decided by the code, no progress, no query"
        elif self.code_run > CODE_RUN_MAX:
            self.stop_reason = f"{rule}: {CODE_RUN_MAX} steps in a row decided by the code, no query"
        else:
            return None
        return "Q " + self.stop_reason[:70]

    # --- the step ------------------------------------------------------------------------------------------------------
    def decide(self, s):
        """The reply line for one state: `A BUTTONS HOLD` or `Q why`."""
        self.observe(s)
        if s["hp"] < 0 or s["gmode"] == 9:
            self.dead = True
            self.stop_reason = "the player died"
            return "Q " + self.stop_reason
        if self.budget is not None:
            try:
                self.budget.check_time()
            except Exception as e:           # noqa: BLE001 - BudgetStop: the time cap holds for every decision, the escape included
                self.stop_reason = stop_text(e)
                return "Q " + self.stop_reason[:70]
        self.steps += 1
        window = self.window_action(s) if s["msg"] else None
        if window == WINDOW_QUIT:
            self.stop_reason = f"stuck in a message window: no progress in {WINDOW_RECOVERY_STEPS} window decisions"
            return "Q " + self.stop_reason[:70]
        if window is not None:
            action, how = window, "window"
            self.window_rule_steps += 1
        elif self.hurt_left > 0 and self.hurt_since_query < HURT_FIRE_MAX:
            # an enemy hit the player: the code shoots the nearest enemy (lock-on), as Jev never did. The hit knocks the player down and the
            # game ignores the pad until the player is up again (the first fight: every R2+SQUARE of the real-3 run was pressed inside that
            # window and no shot left), so a step spent knocked down is fired but not counted; at most HURT_FIRE_MAX such steps until the
            # decider has been asked
            if not self.stunned:
                self.hurt_left -= 1
            self.hurt_steps += 1
            self.hurt_since_query += 1
            action, how = "lock_on_attack", "hurt fire"
        elif self.nomove_streak >= ESCAPE_AFTER and self.confirm_due(s):
            # the failures are one-sided so far (a flush side wall or the edge itself): turn past the axis and try that heading before the escape
            # sequence takes the player away from the spot, or the edge could never become a wall (m7-jevnav r3)
            action, how = self.walk_action(s), "confirm"
        elif self.nomove_streak >= ESCAPE_AFTER:
            action, how = ESCAPE[(self.nomove_streak - ESCAPE_AFTER) % len(ESCAPE)], "escape override"
            self.overrides += 1
        else:
            action = self.explore_action(s)
            how = "explore" if action is not None else None
            if action is None:
                action = self.fight_action(s)
                how = "fight" if action is not None else None
        if how is not None:
            quit_line = self.code_owned_step(how if window is None else "message window")
            if quit_line:
                return quit_line
        else:
            criteria = {name: desc for name, (_, _, desc) in OPTIONS.items()}
            try:
                option, conf, _ = self.decider.choose(self.request_state(s), INSTRUCTIONS, criteria)
                self.asked += 1
                self.last_answer = (option, conf)
            except Exception as e:           # noqa: BLE001 - BudgetStop / ApiFailure / the decider's own end
                self.stop_reason = stop_text(e)
                return "Q " + self.stop_reason[:70]
            self.code_run = self.code_idle = self.hurt_since_query = 0     # a query happened: every count of code-owned steps starts over
            if self.hurt_left > 0:
                self.hurt_left = 0           # fire the cap cut off does not resume after the query
            if self.frontier(s) is None:
                self.nowhere_steps += 1
            if conf < self.min_confidence:
                action, how = self.rule_action(s), "rule"
                self.fallbacks += 1
            elif option in TURNS and self.turn_streak >= TURN_STREAK_MAX:
                # turning moves nothing: after a full circle of it the code takes the next step toward an unvisited cell itself
                action, how = self.walk_action(s, align=False), "turn limit"
                self.turn_overrides += 1
            else:
                action, how = option, "jev"
        self.turn_streak = self.turn_streak + 1 if action in TURNS else 0
        self.max_turn_streak = max(self.max_turn_streak, self.turn_streak)
        self.recent.append(action)
        self.actions[action] += 1
        self.prev_action = action
        buttons, hold, _ = OPTIONS[action]
        return f"A {buttons} {self.step if hold is None else hold}"

    def summary(self):
        return {"steps": self.steps, "asked": self.asked, "fallbacks": self.fallbacks, "escape_overrides": self.overrides,
                "cells_visited": len(self.visited), "min_hp": self.min_hp, "died": self.dead, "max_nomove_streak": self.max_streak,
                "timeline": self.timeline[:40], "actions": dict(self.actions), "stop_reason": self.stop_reason,
                "window_rule_steps": self.window_rule_steps, "hurt_fire_steps": self.hurt_steps, "stun_steps": self.stun_steps, "fire_seen": self.fire_seen,
                "window_escapes": self.window_escapes, "answer_flips": self.answer_flips,
                "max_window_steps": self.max_win_steps, "max_code_run": self.max_code_run,
                "walls": self.walls, "crossed_edges": len(self.crossed) // 2, "align_turns": self.align_turns, "turn_overrides": self.turn_overrides, "max_turn_streak": self.max_turn_streak,
                "explore_steps": self.explore_steps, "explore_episodes": self.explore_episodes, "nowhere_steps": self.nowhere_steps,
                "fight_steps": self.fight_steps, "fight_episodes": self.fight_episodes}


# --- deciders without a network ------------------------------------------------------------------------------------------

class RandomDecider:
    """Dry run: a seeded random option at confidence 1 (every code path except the HTTP call)."""

    def __init__(self, seed=1, bias_forward=0.5):
        self.rng = random.Random(seed)
        self.bias = bias_forward
        self.queries = 0

    def choose(self, state, instructions, criteria):
        self.queries += 1
        if state.get("message_window_open"):
            return "confirm", 1.0, {"confirm": 1.0}
        names = list(criteria)
        option = "forward" if self.rng.random() < self.bias else self.rng.choice(names)
        return option, 1.0, {option: 1.0}


class TutorialDecider:
    """Dry run with a rule instead of a dice: confirm in a message window, else walk forward (the proof that the player gets through the
    first tutorial; no network, no randomness)."""

    def __init__(self):
        self.queries = 0

    def choose(self, state, instructions, criteria):
        self.queries += 1
        option = "confirm" if state.get("message_window_open") else "forward"
        return option, 1.0, {option: 1.0}


class FrontierDecider:
    """Dry run with a rule that follows the request's own words: confirm in a message window, else walk toward `unexplored_is` with the d-pad
    direction nearest it (a move the request says leads into a wall is never chosen when another leads somewhere), and when nowhere is left
    to go, the first of forward / back whose move is no wall. No network, no randomness: it shows what the information is worth."""

    TOWARD = {"ahead": "forward", "ahead_left": "forward", "ahead_right": "forward", "left": "sidestep_left", "behind_left": "sidestep_left",
              "right": "sidestep_right", "behind_right": "sidestep_right", "behind": "back"}

    def __init__(self):
        self.queries = 0

    def choose(self, state, instructions, criteria):
        self.queries += 1
        if state.get("message_window_open"):
            return "confirm", 1.0, {"confirm": 1.0}
        leads = state["what_each_move_leads_to"]
        option = self.TOWARD.get(state["unexplored_is"])
        if option is not None and leads.get(option) == "blocked_from_here":
            # a slanted move that failed here: turn toward the side the unexplored cell lies on, then it is lined up
            side = state["unexplored_is"]
            option = "turn_right" if "right" in side else "turn_left"
        elif option is None or leads.get(option) in BLOCKED_WORDS:
            option = next((m for m in ("forward", "sidestep_left", "sidestep_right", "back") if leads.get(m) not in BLOCKED_WORDS), "wait")
        return option, 1.0, {option: 1.0}


class CappedDecider:
    """Dry run with the real caps: one zero-cost attempt per answer (`begin_attempt(0)`: queries and seconds checked, nothing spent)."""

    def __init__(self, inner, budget):
        self.inner, self.budget = inner, budget

    def choose(self, state, instructions, criteria):
        reserved = self.budget.begin_attempt(0)
        out = self.inner.choose(state, instructions, criteria)
        self.budget.settle(reserved, {"input_tokens": 0, "output_tokens": 0})
        return out


class ScriptedDecider:
    """Tests: answers from a list of (option, confidence); a list that runs out ends the run."""

    class Done(Exception):
        reason = "the scripted answers ran out"

    def __init__(self, answers):
        self.answers = list(answers)
        self.seen = []
        self.queries = 0

    def choose(self, state, instructions, criteria):
        self.queries += 1
        self.seen.append((state, instructions, dict(criteria)))
        if not self.answers:
            raise self.Done()
        option, conf = self.answers.pop(0)
        return option, conf, {option: conf}

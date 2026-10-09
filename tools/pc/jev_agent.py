#!/usr/bin/env python3
"""The player behind `jev_play.py play`: goal, memory and the question it asks Jev (docs/emulator.md, "Input recording and the Jev player").

Code keeps everything that is arithmetic or memory (the coarse grid of visited cells, the recent actions, what each action did last time,
stuck detection, the budget, the fall-back rules); Jev is asked one Choice per step and answers with an option name. What reaches the
API is `Agent.request_state` plus the instructions and option descriptions below: numbers, booleans and our own words, derived from the
state line the probe sends (numbers read from RAM), never memory contents, text or images.

Pure Python; the decider (Jev over HTTP, a random one, a scripted one) is passed in.
"""
import collections
import random

CELL = 512              # the coarse grid: world units per cell (the player moved ~800 units in a 100-pass walk on the play path)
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

# option -> (buttons, hold in passes (None = the step length), description). The buttons are the ones the play path uses
# (docs/hard.md, "The play path"); START and SELECT are not offered.
OPTIONS = {
    "forward": ("UP", None, "hold the d-pad up: walk ahead"),
    "forward_left": ("UP+LEFT", None, "hold up and left: walk ahead while turning left"),
    "forward_right": ("UP+RIGHT", None, "hold up and right: walk ahead while turning right"),
    "left": ("LEFT", None, "hold the d-pad left: turn or move left"),
    "right": ("RIGHT", None, "hold the d-pad right: turn or move right"),
    "back": ("DOWN", None, "hold the d-pad down: walk or turn back"),
    "confirm": ("CROSS", 4, "tap the cross button: turn a text page, select the highlighted answer, open a door, jump"),
    "cancel": ("CIRCLE", 4, "tap the circle button: close or refuse"),
    "attack": ("SQUARE", 4, "tap the square button: fire the buster at what is in front"),
    "lock_on_attack": ("R2+SQUARE", None, "hold the lock-on button and fire: shoot the nearest enemy"),
    "sidestep_left": ("L1", None, "hold L1: sidestep left"),
    "sidestep_right": ("R1", None, "hold R1: sidestep right"),
    "wait": ("-", None, "press nothing for one step"),
}
WINDOW_QUIT = "<quit>"  # window_action's answer when the recovery allowance is spent
# What the code tries when a window will not go away: the buttons of the play path, one per step, round and round.
WINDOW_ESCAPE = ("cancel", "confirm", "right", "left", "forward", "back", "attack", "wait")
ESCAPE = ("back", "left", "right", "forward_left", "forward_right", "sidestep_left", "sidestep_right")
MOVES = ("forward", "forward_left", "forward_right", "left", "right", "back", "sidestep_left", "sidestep_right")

INSTRUCTIONS = (
    "You are controlling the player character, a robot hero, in a 3D action-adventure game with a gamepad. Choose the next action. "
    "The goal: explore new places by walking into map cells that have not been visited (the neighbour_cell_visits numbers count past visits; "
    "0 means never visited), advance tutorials, text windows and doors, and avoid dying (health is health; when health_lost_last_step is "
    "above 0 an enemy is hurting the player, and the code then shoots the nearest enemy by itself for about a minute, as soon as the "
    "player can move again; knocked_down is true while the player is knocked down and cannot act). "
    "If message_window_open is true, choose confirm to turn the page (the code answers questions by itself). "
    "Otherwise pick the action whose entry in what_each_action_did_last_time moves toward the neighbour cell with the fewest visits; an "
    "action that is not listed there has not been tried yet. If stuck is true the last actions did not move the player: choose a different "
    "action from recent_actions."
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
            if self.hp_lost > 0:
                # a hit renews the fire, but never beyond HURT_FIRE_MAX fire steps between two queries
                self.hurt_left = min(HURT_FIRE_STEPS, max(0, HURT_FIRE_MAX - self.hurt_since_query))
            if self.prev_action in MOVES:
                dx, dz = s["x"] - self.prev["x"], s["z"] - self.prev["z"]
                dyaw = (s["yaw"] - self.prev["yaw"] + 2048) % 4096 - 2048
                if abs(dx) + abs(dz) >= MOVE_EPS:
                    self.effects[self.prev_action] = compass(dx, dz)
                    self.nomove_streak = 0
                elif abs(dyaw) >= TURN_EPS:
                    self.effects[self.prev_action] = "turned_in_place"
                    self.nomove_streak = 0
                else:
                    self.effects[self.prev_action] = "no_movement"
                    if self.prev["msg"] == 0 and s["msg"] == 0:
                        self.nomove_streak += 1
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

    def neighbours(self, s):
        cx, cz = cell_of(s["x"], s["z"])
        return {"x_plus": self.visited[(cx + 1, cz)], "x_minus": self.visited[(cx - 1, cz)],
                "z_plus": self.visited[(cx, cz + 1)], "z_minus": self.visited[(cx, cz - 1)]}

    @property
    def stuck(self):
        return self.nomove_streak >= STUCK_AFTER

    def request_state(self, s):
        """The state object sent to Jev: derived numbers and booleans, nothing else."""
        cell = cell_of(s["x"], s["z"])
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
            "neighbour_cell_visits": self.neighbours(s),
            "recent_actions": list(self.recent),
            "what_each_action_did_last_time": dict(self.effects),
        }

    # --- rules (the fall-back and the escape) --------------------------------------------------------------------------
    def rule_action(self, s):
        """The code's own choice: confirm in a message window, the escape sequence when stuck, else the action whose last effect points at
        the least-visited neighbour, else forward."""
        if s["msg"] != 0:
            return "confirm"
        if self.stuck:
            return ESCAPE[(self.nomove_streak - STUCK_AFTER) % len(ESCAPE)]
        nb = self.neighbours(s)
        best = min(nb.values())
        goals = {k for k, v in nb.items() if v == best}
        for action, eff in self.effects.items():
            if action in MOVES and any(g in eff for g in goals) and eff != "no_movement":
                return action
        untried = [m for m in MOVES if m not in self.effects]
        if untried:
            return untried[0]
        return "forward"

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
                return "right" if self.want_sel else "left"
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
        elif self.nomove_streak >= ESCAPE_AFTER:
            action, how = ESCAPE[(self.nomove_streak - ESCAPE_AFTER) % len(ESCAPE)], "escape override"
            self.overrides += 1
        else:
            how = None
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
            if conf < self.min_confidence:
                action, how = self.rule_action(s), "rule"
                self.fallbacks += 1
            else:
                action, how = option, "jev"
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
                "max_window_steps": self.max_win_steps, "max_code_run": self.max_code_run}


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

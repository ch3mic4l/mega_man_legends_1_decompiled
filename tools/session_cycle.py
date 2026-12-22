#!/usr/bin/env python3
"""Ends the orchestrator's session and starts the next one: waits for its turn to finish, `/clear`s its pane,
waits for the fresh session, sends `/pickup`. Replaces the hand-launched mml-automater pane.

Usage (from the orchestrator, after it wrote HANDOFF.md, as its last tool call before ending the turn):

    .venv/bin/python tools/session_cycle.py --pane "$HERDR_PANE_ID"

The default run checks every guard, starts a detached copy of itself (`--foreground`, in a session of its
own, stdin/stdout/stderr redirected, so it outlives the `/clear` of the session that started it and the kill
of that session's process group) and returns at once; the copy logs to `${XDG_CACHE_HOME:-$HOME/.cache}/mml-cycle.log`.
Exit codes: 0 done (or started, or dry run), 1 the cycle failed after it began, 2 refused or setup error.
Every option and safety rule: docs/commands.md, "tools/session_cycle.py".
"""
import argparse
import fcntl
import json
import os
import re
import subprocess
import sys
import time
from datetime import datetime
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent

DEFAULT_PROMPT = "/pickup then start the next steps from HANDOFF.md"
ORCH_NAME = "mml-orchestrator"
RENAME_ATTEMPTS = 5  # retries for re-applying and verifying the pane's agent name after /clear
WHY_EVERY = 30.0  # seconds between two "why it is still waiting" log lines
READY = ("idle", "done")  # herdr states in which the agent takes input
WORKER_NAME = re.compile(r"coder|reviewer|automater")  # any agent name containing one is a worker's
# The titles team.sh and the user give the workers, by the same prefix rule as team.sh's should_run ("MML Coder"*, "MML Reviewer"*,
# "MML Automater"*): no word boundary, so "MML Coder2" and "MML Reviewer3" are workers' titles too.
WORKER_TITLE = re.compile(r"^MML (Coder|Reviewer|Automater)")


class Refused(Exception):
    """A guard failed or the setup is wrong: nothing was sent (exit 2)."""


class Failed(Exception):
    """The cycle failed after it began (exit 1)."""


def cache_dir():
    return Path(os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache")


def log_path():
    return cache_dir() / "mml-cycle.log"


class Log:
    def __init__(self, path, echo=False):
        self.path, self.echo = path, echo

    def __call__(self, msg):
        line = f"[{datetime.now().astimezone().isoformat(timespec='seconds')}] [{os.getpid()}] {msg}"
        try:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            with open(self.path, "a") as f:
                f.write(line + "\n")
        except OSError as e:
            print(f"(cannot write {self.path}: {e})", file=sys.stderr)
        if self.echo:
            print(line, file=sys.stderr, flush=True)


class Clock:
    def now(self):
        return time.monotonic()

    def sleep(self, s):
        time.sleep(s)

    def child_timeout(self, s):
        """The real seconds a child process may run when `s` seconds of this clock are left for it: the same here. A clock
        that does not run with the machine's (the tests' virtual one) answers with a hang guard instead."""
        return s


class Herdr:
    """The few herdr CLI calls the cycle makes. `session` (a herdr test session) is put in front of every one."""

    def __init__(self, session=None, timeout=30, clock=None):
        self.prefix = ["herdr"] + (["--session", session] if session else [])
        self.timeout = timeout
        self.clock = clock or Clock()
        self.limit = None  # `clock.now()` value after which no call may run (the cycle's overall deadline)

    def run(self, *args):
        """(exit code, parsed JSON or None, raw stdout+stderr). A hung call counts as exit 124, and so does a call
        that would end after `limit`: its timeout is cut to the time left."""
        timeout = self.timeout
        if self.limit is not None:
            left = self.limit - self.clock.now()
            if left <= 0:
                return 124, None, "past the overall deadline"
            timeout = min(timeout, left)
        try:
            p = subprocess.run(self.prefix + list(args), capture_output=True, text=True, timeout=self.clock.child_timeout(timeout), stdin=subprocess.DEVNULL)
        except subprocess.TimeoutExpired:
            return 124, None, "timeout"
        except OSError as e:
            return 127, None, str(e)
        raw = (p.stdout + p.stderr).strip()
        for text in (p.stdout, p.stderr):
            try:
                return p.returncode, json.loads(text), raw
            except ValueError:
                pass
        return p.returncode, None, raw

    def agent(self, pane):
        """The raw agent record (a dict) on `pane`, None when herdr documents there is none (`agent_not_found`); OSError
        for a failed lookup or an answer that is not an agent record. The record is NOT yet trusted: parse_agent decides."""
        rc, js, raw = self.run("agent", "get", pane)
        result = js.get("result") if rc == 0 and isinstance(js, dict) else None
        if isinstance(result, dict) and isinstance(result.get("agent"), dict):
            return result["agent"]
        code = js.get("error", {}).get("code") if isinstance(js, dict) and isinstance(js.get("error"), dict) else None
        if rc != 0 and code == "agent_not_found":
            return None
        raise OSError(f"herdr agent get {pane} failed or gave no agent record (exit {rc}): {raw[:200]}")

    def pane(self, pane):
        """The raw pane record (`pane get`, which answers for a pane whose agent is not registered); OSError when the
        lookup fails or the answer has no pane object. Not yet trusted: parse_pane decides."""
        rc, js, raw = self.run("pane", "get", pane)
        result = js.get("result") if rc == 0 and isinstance(js, dict) else None
        if isinstance(result, dict) and isinstance(result.get("pane"), dict):
            return result["pane"]
        raise OSError(f"herdr pane get {pane} failed or gave no pane record (exit {rc}): {raw[:200]}")

    def prompt(self, pane, text):
        """Submits `text`; returns the raw agent record of herdr's `agent_prompted` answer (its state and counters at the
        submission, a turn that is just starting or has already finished included) or None when the answer has none.
        Not trusted until parse_agent accepts it, and only ever used as positive evidence of a turn."""
        rc, js, raw = self.run("agent", "prompt", pane, text)
        if rc != 0:
            raise OSError(f"herdr agent prompt {pane} failed (exit {rc}): {raw[:200]}")
        result = js.get("result") if isinstance(js, dict) else None
        agent = result.get("agent") if isinstance(result, dict) else None
        return agent if isinstance(agent, dict) else None

    def keys(self, pane, *keys):
        rc, _, raw = self.run("agent", "send-keys", pane, *keys)
        if rc != 0:
            raise OSError(f"herdr agent send-keys {pane} failed (exit {rc}): {raw[:200]}")

    def rename(self, pane, name):
        """Renames the agent on `pane` to `name`; OSError when herdr fails."""
        rc, _, raw = self.run("agent", "rename", pane, name)
        if rc != 0:
            raise OSError(f"herdr agent rename {pane} {name} failed (exit {rc}): {raw[:200]}")

    def screen(self, pane):
        """The visible screen text; OSError when it cannot be read (an empty string is a screen, a failure is not)."""
        rc, _, raw = self.run("agent", "read", pane, "--source", "visible", "--lines", "60")
        if rc != 0:
            raise OSError(f"herdr agent read {pane} failed (exit {rc}): {raw[:200]}")
        return raw


    def prompt_screen(self, pane):
        """The visible screen with its styling (SGR escapes), for `screen_prompt`; OSError when it cannot be read."""
        rc, _, raw = self.run("agent", "read", pane, "--source", "visible", "--lines", "60", "--format", "ansi")
        if rc != 0:
            raise OSError(f"herdr agent read {pane} failed (exit {rc}): {raw[:200]}")
        return raw


class Unusable(Exception):
    """A herdr record does not have the shape this script relies on: it is "unknown", and unknown always means refuse,
    abort or wait, never send."""


class Active(Exception):
    """The agent did something between the caller's gate and the send's own fresh read (or the read cannot be told from
    activity): nothing was sent, and the caller restarts its settle."""


class Delivered(Exception):
    """At the send's own fresh read before a retry, the pickup prompt was found to have started a turn already: nothing
    more is sent; the cycle is done."""


def _id(v):
    """A pane id: a nonempty string without whitespace or control characters."""
    return isinstance(v, str) and re.fullmatch(r"\S+", v) is not None


def _int(v):
    return v if isinstance(v, int) and not isinstance(v, bool) else None


def parse_agent(rec, pane=None, terminal=None):
    """The one parser of a herdr agent record (`agent get`, the `agent_prompted` answer). Returns a dict of only what the
    decisions use, or raises Unusable. Identity fields must be well formed or the record is rejected: `pane_id` a nonempty
    string (equal to `pane` when given: the pinned id), `terminal_id` absent (herdr's agent answer need not carry it: lookup_agent
    then asks `pane get`) or a nonempty string (equal to `terminal` when given: the pinned terminal), `agent` a nonempty string, `name` a string or null/absent (herdr
    omits it for an unnamed agent) and nothing else, `terminal_title_stripped` a string ("" is a title), `cwd` a nonempty
    absolute path, `agent_session` absent/null or an object whose `value` is a string or null. Activity and readiness
    evidence is not an identity: `agent_status` (a string, else None), `interactive_ready` (a bool; null or absent is None,
    "herdr does not report it" (an agent not started by `herdr agent start`), which Cycle.poll settles from the screen; any
    other type is False), `state_change_seq` and `completion_seq` (integers; `completion_seq` null is absent: herdr sends null while
    a turn runs and before the first completion) are None here when missing or of another type, and every decision that needs
    them (settled, ready, delivered, unchanged) treats None as "cannot tell": it waits, and never sends or retries on it."""
    if not isinstance(rec, dict):
        raise Unusable("the agent record is not an object")
    pid = rec.get("pane_id")
    if not _id(pid):
        raise Unusable(f"the agent record has no usable pane_id ({pid!r})")
    if pane is not None and pid != pane:
        raise Unusable(f"the agent record is for pane {pid!r}, not the pinned pane {pane!r}")
    term = rec.get("terminal_id") if "terminal_id" in rec else None
    if "terminal_id" in rec and not _id(term):
        raise Unusable(f"the agent record has no usable terminal_id ({term!r})")
    if terminal is not None and term is not None and term != terminal:
        raise Unusable(f"the agent record is for terminal {term!r}, not the pinned terminal {terminal!r}")
    kind = rec.get("agent")
    if not isinstance(kind, str) or not kind:
        raise Unusable(f"the agent record has no usable agent kind ({kind!r})")
    name = rec.get("name")
    if name is not None and not isinstance(name, str):
        raise Unusable(f"the agent record's name is not a string ({name!r})")
    title = rec.get("terminal_title_stripped")
    if not isinstance(title, str):
        raise Unusable("the agent record has no usable title (missing or not a string): cannot rule out that it is a worker")
    cwd = rec.get("cwd")
    if not isinstance(cwd, str) or not cwd or not os.path.isabs(cwd):
        raise Unusable(f"the agent record's cwd is not a nonempty absolute path ({cwd!r})")
    sess = rec.get("agent_session")
    if sess is not None and not isinstance(sess, dict):
        raise Unusable(f"the agent record's agent_session is not an object ({sess!r})")
    sv = sess.get("value") if isinstance(sess, dict) else None
    if sv is not None and not isinstance(sv, str):
        raise Unusable(f"the agent record's session id is not a string ({sv!r})")
    status = rec.get("agent_status")
    ready = rec.get("interactive_ready")
    if ready is not None and not isinstance(ready, bool):
        ready = False  # a value of another type is an answer, and not "ready"; only null/absent is "not reported"
    comp = rec.get("completion_seq")
    return {"pane_id": pid, "terminal": term, "agent": kind, "name": name, "title": title, "cwd": cwd, "session": sv or None,
            "status": status if isinstance(status, str) else None, "ready": ready,
            "state_seq": _int(rec.get("state_change_seq")), "completion_seq": _int(comp),
            "completion_bad": comp is not None and _int(comp) is None}


def parse_pane(rec, pane):
    """The one parser of a herdr pane record (`pane get`): `pane_id` equal to the pane asked for and `terminal_title_stripped`
    a string; returns the title or raises Unusable."""
    if not isinstance(rec, dict) or rec.get("pane_id") != pane:
        raise Unusable(f"the pane record is not for pane {pane!r}")
    title = rec.get("terminal_title_stripped")
    if not isinstance(title, str):
        raise Unusable("the pane record has no usable title (missing or not a string): cannot rule out that it is a worker")
    return title


def pane_terminal(herdr, pane, terminal=None):
    """The terminal id of `pane` from a validated `pane get` (the pane record is for that pane and its `terminal_id` a nonempty
    string, equal to `terminal` when given). OSError when the lookup fails, Unusable when the record does not parse."""
    rec = herdr.pane(pane)
    if not isinstance(rec, dict) or rec.get("pane_id") != pane:
        raise Unusable(f"the pane record is not for pane {pane!r}")
    term = rec.get("terminal_id")
    if not _id(term):
        raise Unusable(f"the pane record has no usable terminal_id ({term!r})")
    if terminal is not None and term != terminal:
        raise Unusable(f"pane {pane!r} now has terminal {term!r}, not the pinned terminal {terminal!r}")
    return term


def lookup_agent(herdr, pane, pinned=None, terminal=None):
    """The parsed agent record on `pane`, None when the pane hosts no agent. OSError for a failed lookup, Unusable for a
    record that does not parse, is for another pane than `pinned` or another terminal than `terminal`. Every record returned
    carries its terminal: the agent answer's own `terminal_id` or, when it carries none, the one of a validated `pane get`
    (also checked against `terminal`)."""
    raw = herdr.agent(pane)
    if raw is None:
        return None
    a = parse_agent(raw, pinned, terminal)
    if a["terminal"] is None:
        a["terminal"] = pane_terminal(herdr, pane, terminal)
    return a


def check_agent(agent, pane, checkout):
    """Refuses (Refused) unless `agent` (a parsed record) is a claude whose cwd is `checkout` and is not a worker."""
    if agent is None:
        raise Refused(f"pane {pane} hosts no agent")
    if agent["agent"] != "claude":
        raise Refused(f"pane {pane} hosts a {agent['agent']!r} agent, not claude")
    if os.path.realpath(agent["cwd"]) != os.path.realpath(checkout):
        raise Refused(f"pane {pane}'s agent runs in {agent['cwd']!r}, not in this checkout ({checkout})")
    refuse_worker(agent, pane)


def refuse_worker(agent, pane):
    name, title = agent["name"] or "", agent["title"]
    if WORKER_NAME.search(name):
        raise Refused(f"pane {pane} is the worker {name!r}; only the orchestrator is cycled")
    if WORKER_TITLE.match(title):
        raise Refused(f"pane {pane} is titled {title!r}, a worker's title; only the orchestrator is cycled")


def is_ready(a):
    """Ready for input: a state herdr takes input in and `interactive_ready` exactly true: herdr's own, or (when herdr does not report
    it) the one Cycle.poll sets from the screen. Null/absent (not yet settled from the screen), false, 0 and "false" are not."""
    return a["status"] in READY and a["ready"] is True


def has_counters(a):
    """The activity counter is a known integer: only then can "nothing happened since" be told from "cannot tell".
    `state_change_seq` is the one herdr always sends and bumps on every status change (a turn moves it twice at least);
    `completion_seq` is only sent once the agent has completed a turn (herdr 0.9.5: absent on a fresh agent), so an
    absent `completion_seq` is compared as it is (absent == absent, absent != 4) and never stands alone as evidence; one that
    is present but not an integer is unknown like any malformed counter."""
    return a["state_seq"] is not None and not a["completion_bad"]


def unchanged(a, ref):
    """The whole gate of a send, on one record `a` against the reference record `ref` it was judged ready from: the agent
    is there, ready for input, both records have a known activity counter, and nothing happened since (same session, equal
    `state_change_seq` and `completion_seq`). Anything else, or anything that cannot be told, is False."""
    if a is None or not is_ready(a) or not has_counters(ref) or not has_counters(a):
        return False
    return a["session"] == ref["session"] and a["state_seq"] == ref["state_seq"] and a["completion_seq"] == ref["completion_seq"]


SGR = re.compile(r"\x1b\[([0-9;:]*)m")
RULE = re.compile(r"[─━]{20,}")
# A rule that carries the session name (`/rename`): rule characters, one space, the title, one space, rule characters (Claude Code draws
# "──── MML Orchestrator ─"). The title holds no rule character and no `❯` (a name that does is not a rule: the screen is refused) and no
# control character; at least 20 rule characters in all.
TITLED_RULE = re.compile(r"[─━]+ [^─━❯\x00-\x1f\x7f\s](?:[^─━❯\x00-\x1f\x7f]{0,78}[^─━❯\x00-\x1f\x7f\s])? [─━]+")


def is_rule(line):
    """A rule line of the input box: 20+ rule characters, or rule characters around one space-padded title."""
    line = line.strip()
    if RULE.fullmatch(line):
        return True
    return bool(TITLED_RULE.fullmatch(line)) and sum(ch in "─━" for ch in line) >= 20
# The passive footer forms seen below the input box on real screens (2.1.302): the mode line `⏵⏵ auto mode on (shift+tab to cycle)`, the
# background-shell notice `2 shells · ↓ to manage`, `/rc`, `Ctrl+Y to paste deleted text`, the context notice (`5% until auto-compact`, below), in any
# order, separated by spaces or ` · `.
# A footer line made of anything else (another `❯` line or box, `search prompts:`, a menu or approval text, another mode) is refused.
# The context notice Claude Code draws on its own line below the footer, right-aligned (grey), when the context fills (2.1.302 renderer,
# the token-warning component: `${pct}% until auto-compact`, or `${pct}% context used` when auto-compact does not apply, then ` · /model <alias>`
# when a bigger-context model is on offer; the error-coloured `Context low (N% remaining)` with ` · Run /compact to compact & continue` or
# ` · /model <alias>` when the context is nearly full). Seen on a real screen (2026-10-18 09:02): `5% until auto-compact`. The rest are the
# renderer's exact strings, not yet seen on a screen; the model alias is any run of name characters. At 0% left, 2.1.332's renderer draws
# `auto-compact next` instead of the percentage (seen on a real screen 2026-11-27 09:14, beside the mode line: the cycle refused /clear
# for it, ~/.cache/mml-cycle.log; m7-flowalert1).
# The auto-updater's notice, also on its own right-aligned line below the footer, seen on a real screen (2026-10-19 03:01, it stalled a
# cycle for 15 min): `✔ Update installed · Restart to update`.
_UPDATE_NOTICE = r"(?:✔ Update installed · Restart to update)"
_PCT = r"(?:100|[1-9]?[0-9])"
_MODEL_HINT = r"(?: · /model [A-Za-z0-9._\[\]-]+)"
_CONTEXT_NOTICE = (rf"(?:(?:{_PCT}% until auto-compact|{_PCT}% context used|auto-compact next){_MODEL_HINT}?"
                   rf"|Context low \({_PCT}% remaining\)(?: · Run /compact to compact & continue|{_MODEL_HINT})?)")
_FOOTER_ITEM = rf"(?:Weekly {_PCT}%|⏵⏵ auto mode on|\(shift\+tab to cycle\)|Ctrl\+Y to paste deleted text|/rc|[0-9]+ shells?|↓ to manage|{_CONTEXT_NOTICE}|{_UPDATE_NOTICE})"
FOOTER_LINE = re.compile(rf"{_FOOTER_ITEM}(?:(?:\s*·\s*|\s+){_FOOTER_ITEM})*")
# The subagent panel Claude Code draws below the footer once a background subagent ran, seen on a real screen (2026-10-21 17:11, it
# stalled a cycle for 15 min): a `● main` line (the session itself; `◯` when another row is selected) and one row per subagent,
# `◯ general-purpose  Wr… 45m 57s · ↓ 87.9k tokens`. Passive like the shell notice; the panel may run past the 6-line footer cap.
PANEL_MAIN = re.compile(r"[●◯] main")
PANEL_AGENT = re.compile(r"[●◯] [A-Za-z0-9_:.-]+ .* · ↓ [0-9.,]+[kKmM]? tokens")
NOT_AN_INPUT_SCREEN = re.compile(r"esc to interrupt|esc to cancel|enter to (select|confirm)|to navigate|\(y/n\)|\[y/n\]", re.I)
RUNNING_LINE = re.compile(r"^[^\w\s]\s.*(…|\.\.\.)")  # a spinner or tool line ("✻ Cooking… (2s · thinking)", "⎿  Running…")


# Claude Code's built-in placeholder in an empty input box (2.1.302 draws `Try "<one of these>"` dim; the example file is the user's
# frequently modified file, or `<filepath>`; the text is a real screen's only for `how does <filepath> work?`, the rest is the renderer's
# own list). Any other dim text is not a placeholder: voice dictation draws its interim draft dim, so dim alone proves nothing.
_EXAMPLE_FILE = r"(?:<filepath>|[A-Za-z0-9_./@+-]{1,100})"
PLACEHOLDER = re.compile(
    r'Try "(?:fix lint errors|fix typecheck errors|how do I log an error\?|create a util logging\.py that\.\.\.'
    rf'|how does {_EXAMPLE_FILE} work\?|refactor {_EXAMPLE_FILE}|edit {_EXAMPLE_FILE} to\.\.\.|write a test for {_EXAMPLE_FILE})"')


def _typed_after_prompt(line):
    """None when the input line (`❯` then the rest) holds nothing, or exactly one of Claude Code's built-in placeholders drawn dim
    (SGR 2); otherwise the first character that is (or may be) pending input: any non-dim text, and any dim text that is not the placeholder."""
    dim, seen, text = False, False, ""
    for tok in re.split(r"(\x1b\[[0-9;:]*m)", line):
        m = SGR.fullmatch(tok)
        if m:
            codes = m.group(1).split(";") if m.group(1) else ["0"]
            i = 0
            while i < len(codes):
                c = codes[i].split(":")[0] or "0"
                if c in ("38", "48", "58"):  # a colour: its arguments are not attributes
                    mode = codes[i + 1] if i + 1 < len(codes) else ""
                    i += 1 + (2 if mode == "5" else 4 if mode == "2" else 0)
                    continue
                if c == "2":
                    dim = True
                elif c in ("0", "22"):
                    dim = False
                i += 1
            continue
        for ch in tok:
            if not seen:
                seen = ch == "❯"
            elif not ch.isspace():
                if not dim:
                    return ch
                text += ch
            elif text:
                text += " "
    text = text.strip()
    return None if not text or PLACEHOLDER.fullmatch(text) else text[0]


def screen_prompt(ansi):
    """(True, "") when `ansi` (the visible screen with its SGR styling) shows Claude Code's input box with nothing typed in it and
    nothing running or asking, else (False, why). Only positively recognised forms pass, everything else is "not ready": the screen
    must END in the box (a rule line, exactly one line starting with `❯`, a rule line; a rule may carry the session name,
    `──── MML Orchestrator ─`) followed by at most 6 footer lines, each made only of the known passive footer items (`FOOTER_LINE`:
    the mode line, `N shells · ↓ to manage`, `/rc`, `Ctrl+Y to paste deleted text`; another `❯` line or box, `search prompts:`, a
    menu or approval text, `esc to interrupt` all refuse); after the `❯` nothing, or exactly one built-in placeholder drawn dim
    (`PLACEHOLDER`: any other text, dim or not, is pending input); only SGR escapes. A menu or a question (herdr can call those
    `idle` or `blocked`) has no such box at the bottom."""
    if not isinstance(ansi, str) or not ansi.strip():
        return False, "the screen is empty"
    if "\x1b" in SGR.sub("", ansi):
        return False, "the screen has an escape sequence that is not styling"
    raw = [ln.rstrip("\r") for ln in ansi.split("\n")]  # CRLF reads end every line in \r
    if any("\r" in ln for ln in raw):
        return False, "a carriage return inside a line"
    plain = [SGR.sub("", ln).replace("\xa0", " ").rstrip() for ln in raw]
    end = len(plain)
    while end and not plain[end - 1].strip():
        end -= 1
    rules = [i for i in range(end) if is_rule(plain[i])]
    if not rules:
        return False, "no input box on the screen"
    bottom = rules[-1]
    footer = [ln for ln in plain[bottom + 1:end] if ln.strip()]
    for ln in footer:  # the whole footer, the subagent panel's rows included: a row may say `esc to interrupt` or ask (y/n)
        if NOT_AN_INPUT_SCREEN.search(ln):
            return False, f"the footer says a turn is running or a question is open ({ln.strip()[:60]!r})"
    panel = next((i for i, ln in enumerate(footer) if PANEL_MAIN.fullmatch(ln.strip())), None)
    if panel is not None and all(PANEL_AGENT.fullmatch(ln.strip()) for ln in footer[panel + 1:]):
        footer = footer[:panel]
    if len(footer) > 6:
        return False, "more than 6 lines below the input box (a menu or a question?)"
    for ln in footer:
        if not FOOTER_LINE.fullmatch(ln.strip()):
            return False, f"the footer holds something that is not a known passive footer line ({ln.strip()[:60]!r})"
    if bottom < 2 or not is_rule(plain[bottom - 2]) or not plain[bottom - 1].startswith("❯"):
        return False, "the last rule line does not close an input box of one `❯` line"
    typed = _typed_after_prompt(raw[bottom - 1])
    if typed is not None:
        return False, f"the input line holds typed text (starting {typed!r})"
    above = next((plain[i].strip() for i in range(bottom - 3, -1, -1) if plain[i].strip()), "")
    if NOT_AN_INPUT_SCREEN.search(above) or RUNNING_LINE.match(above):
        return False, f"a turn looks to be running ({above[:60]!r})"
    return True, ""


ANSWER_STAMP = ".team/orch/last-answer.json"  # tools/orch/answer.py writes it when it saves a user answer (m7-sluser1)


def answer_quiet(checkout, minutes, now=None):
    """Refused when the last user answer `tools/orch/answer.py` saved is under `minutes` old: the user may still be reading the
    reply to it (session-log review 2026-12-07 item 8: 3 answers lost to a cycle). No stamp, or an unreadable one: no answer known."""
    try:
        at = float(json.loads((checkout / ANSWER_STAMP).read_text())["time"])
    except (OSError, ValueError, KeyError, TypeError):
        return
    age = ((time.time() if now is None else now) - at) / 60
    if 0 <= age < minutes:
        raise Refused(f"a user answer was saved {age:.1f} min ago ({checkout / ANSWER_STAMP}); no cycle within {minutes:g} min of one "
                      "(--ignore-answer to cycle anyway)")


def handoff_age(checkout, limit):
    """Minutes since HANDOFF.md was written; Refused when it is missing or older than `limit`."""
    p = checkout / "HANDOFF.md"
    try:
        age = (time.time() - p.stat().st_mtime) / 60
    except OSError:
        raise Refused(f"{p} is missing: write the handoff first")
    if age > limit:
        raise Refused(f"{p} is {age:.0f} min old (limit {limit:g}): the handoff must be fresh")
    return age


class Cycle:
    def __init__(self, herdr, log, clock, pane, terminal, checkout, opts):
        # pane and terminal are pinned together at resolution (preflight): every record read later must carry both
        self.h, self.log, self.clock, self.pane, self.terminal, self.checkout, self.o = herdr, log, clock, pane, terminal, checkout, opts
        self.names = {None, ORCH_NAME}  # the names the orchestrator's agent may have (run() adds the one seen at the start)
        self.deadline = clock.now() + opts.timeout * 60
        if hasattr(herdr, "limit"):
            herdr.limit = self.deadline  # the same clock (main gives both one): no herdr call outlives the overall deadline

    # -- helpers -----------------------------------------------------------------------------------------------
    def check_time(self, what):
        if self.clock.now() >= self.deadline:
            raise Failed(f"overall timeout ({self.o.timeout:g} min) while {what}")

    def sleep(self, seconds):
        """Sleeps, but never past the overall deadline (the caller's next check_time then fails)."""
        self.clock.sleep(max(0.0, min(seconds, self.deadline - self.clock.now())))

    def gate(self, what, ref):
        """The fresh lookup made immediately before every send: the agent record when the pane still hosts the
        orchestrator (Failed otherwise), the deadline is not past, HANDOFF.md is fresh, the agent is ready for input (exactly
        `interactive_ready: true`) and nothing happened since `ref` (same session, equal `state_change_seq` (a known integer) and equal `completion_seq`); None when something did or cannot be told (the caller waits for a new settle) or the lookup gave no
        answer."""
        self.check_time(what)
        handoff_age(self.checkout, self.o.max_handoff_age)
        a = self.poll()
        return a if unchanged(a, ref) else None

    def send(self, what, kind, *args, ref, retry=False):
        """The one place the cycle changes anything in herdr (`/clear`, the pickup prompt, the retry's ctrl+u; a test greps this
        file for any other call of Herdr.prompt / Herdr.keys). It writes by pane id, and only after a fresh strict read of that
        pane immediately before, which gets the WHOLE gate of its phase, not identity only: the agent record must parse, carry
        the pinned pane id AND terminal id, be the claude of this checkout, not be a worker (name or title), be named as the
        orchestrator is (the name seen at resolution, none (a /clear loses it) or `mml-orchestrator` (team.sh gives it back)),
        and be `unchanged` against `ref` (ready, same session, same counters). If it is not: before the /clear or the first
        pickup (`retry` False) Active, nothing sent, the caller restarts its settle; before a retry (`retry` True) Delivered when
        the record shows the pickup prompt started a turn (no second send), otherwise Failed (unclear: abort). A lookup that
        fails, or an identity that does not hold, writes nothing: Failed. Returns what Herdr.prompt returns (the raw answer
        record or None) for kind "prompt"."""
        self.check_time(what)
        a = self.poll()
        if a is None:
            raise Failed(f"{what}: the pane could not be read (or hosts no agent) immediately before the write; nothing sent")
        if a["name"] not in self.names:
            raise Failed(f"{what}: the pane's agent is named {a['name']!r}, not as the orchestrator is ({sorted(n or '' for n in self.names)}); nothing sent")
        if not unchanged(a, ref):
            if not retry:
                raise Active(f"{what}: the agent was active (or could not be told idle) at the last read; nothing sent")
            if self.delivered(a, ref):
                raise Delivered(f"{what}: the last read shows a turn started")
            raise Failed(f"{what}: could not establish at the last read that no turn started and the agent is ready; nothing sent (the pickup prompt may or may not have landed)")
        if kind == "prompt":
            return self.h.prompt(self.pane, *args)
        if kind == "keys":
            return self.h.keys(self.pane, *args)
        raise ValueError(f"unknown kind of write {kind!r}")

    def delivered(self, a, base):
        """True when `a` (a parsed record, polled or from the answer of the prompt command) shows the prompt sent after `base`
        was read started a turn, one still running or already finished: working/blocked, a completed turn counted, or any
        state change since. Counters that are unknown on either side prove nothing."""
        if a["status"] in ("working", "blocked"):
            return True
        if a["completion_seq"] is not None and base["completion_seq"] is not None and a["completion_seq"] > base["completion_seq"]:
            return True
        return a["state_seq"] is not None and base["state_seq"] is not None and a["state_seq"] != base["state_seq"]

    def poll(self):
        """The pane's agent now, as a parsed record, identity re-checked against the pinned pane id and terminal id (Failed if the
        record is unusable, is for another pane or terminal or stopped being the orchestrator), or None while the pane has no agent or herdr does
        not answer (both are transient around a /clear)."""
        try:
            a = lookup_agent(self.h, self.pane, self.pane, self.terminal)
        except OSError as e:
            self.log(f"WARN: {e}")
            return None
        except Unusable as e:
            raise Failed(f"the pane changed under the cycle: {e}")
        if a is not None:
            try:
                check_agent(a, self.pane, self.checkout)
            except Refused as e:
                raise Failed(f"the pane changed under the cycle: {e}")
            if a["status"] in READY and a["ready"] is None:
                self.settle_ready_from_screen(a)
        return a

    def settle_ready_from_screen(self, a):
        """herdr does not report `interactive_ready` for an agent it did not start itself (null or absent in every state): that is
        "not reported", not "not ready". For a ready state the record then gets `ready` True only on positive evidence, a fresh read
        of the pinned pane that `screen_prompt` accepts (Claude Code's empty input box and nothing else); a failed read, a question,
        a menu, typed text or a running turn leave it None (not ready), with the reason in `ready_why` for the log."""
        try:
            ok, why = screen_prompt(self.h.prompt_screen(self.pane))
        except OSError as e:
            a["ready_why"] = f"interactive_ready is not reported and the screen cannot be read ({e})"
            return
        if ok:
            a["ready"] = True
        else:
            a["ready_why"] = f"interactive_ready is not reported and there is no empty input prompt on the screen ({why})"

    def why_not_waiting(self, a, need_session_change_from, since, last_seq, settle):
        """One sentence on what a wait is waiting for (for the log)."""
        if a is None:
            return "the pane has no readable agent record"
        if a["status"] not in READY:
            return f"the agent is {a['status']}, not idle/done"
        if not is_ready(a):
            return "not ready: " + (a.get("ready_why") or f"interactive_ready is {a['ready']!r}")
        if not has_counters(a):
            return "not ready: state_change_seq/completion_seq are not usable integers"
        if need_session_change_from is not None and a["session"] in (None, need_session_change_from):
            return f"the session id has not changed yet (still {a['session']})"
        if since is not None and last_seq is not None and a["state_seq"] != last_seq:
            return "state_change_seq moved; the settle restarts"
        return f"ready; settling ({self.clock.now() - since:.0f} of {settle:g} s)" if since is not None else "ready; settling"

    def wait_ready(self, what, settle, need_session_change_from=None, give_up=None):
        """Waits until the agent is ready for input and stays so for `settle` seconds (any other state, a lost
        agent or a state change restarts it); returns the agent record. With `need_session_change_from`, the
        session id must also differ from it."""
        since, last_seq, last_state, last_why_at = None, None, None, None
        limit = self.clock.now() + give_up if give_up else None
        while True:
            self.check_time(what)
            if limit is not None and self.clock.now() > limit:
                raise Failed(f"{what}: gave up after {give_up:g} s (last state {last_state})")
            a = self.poll()
            state = a["status"] if a else None
            if state != last_state:
                self.log(f"{what}: state {last_state} -> {state}")
                last_state = state
            ok = a is not None and is_ready(a) and has_counters(a)
            if ok and need_session_change_from is not None and a["session"] in (None, need_session_change_from):
                ok = False
            seq = a["state_seq"] if a else None
            if ok:
                if since is None or seq != last_seq:
                    since = self.clock.now()
                if self.clock.now() - since >= settle:
                    return a
            else:
                since = None
            if last_why_at is None or self.clock.now() - last_why_at >= WHY_EVERY:  # say why it waits, at most every 30 s
                self.log(f"{what}: {self.why_not_waiting(a, need_session_change_from, since, last_seq, settle)}")
                last_why_at = self.clock.now()
            last_seq = seq
            self.sleep(self.o.poll)

    # -- the steps -----------------------------------------------------------------------------------------------
    def run(self):
        o, log = self.o, self.log
        a = self.poll()
        check_agent(a, self.pane, self.checkout)
        self.names.add(a["name"])
        wanted_name = a["name"] or ORCH_NAME
        age = handoff_age(self.checkout, o.max_handoff_age)
        log(f"cycle starting: pane {self.pane}, state {a['status']}, session {a['session']}, HANDOFF.md {age:.0f} min old, "
            f"settle {o.settle:g} s, timeout {o.timeout:g} min")
        if o.dry_run:
            log(f"dry run: would wait until the agent is idle/done for {o.settle:g} s, send '/clear' to pane {self.pane}, "
                f"wait for a new session id and idle, restore name {wanted_name!r} if dropped, send {o.prompt!r} (retry once if it does not start a turn); sending nothing")
            return

        # (a) never interrupt a turn; every send is preceded by a fresh gate (identity, readiness, the state-change
        # counter, HANDOFF.md, the deadline), and anything that happened in between restarts the settle time
        while True:
            a = self.wait_ready("waiting for the turn to end", o.settle)
            handoff_age(self.checkout, o.max_handoff_age)
            if not o.ignore_answer:  # an answer saved while the cycle waited for the turn to end holds it too (m7-sluser1)
                answer_quiet(self.checkout, o.answer_quiet)
            old = a["session"]
            before = None
            if old is None:
                log("WARN: the agent reports no session id; the /clear will be judged by the screen instead")
                try:
                    before = self.h.screen(self.pane)
                except OSError as e:
                    raise Failed(f"no session id and the screen cannot be read, so the /clear could not be verified; nothing was sent: {e}")
            if self.gate("checking the agent before the /clear", a) is None:
                log("the agent was active again before the /clear could be sent; waiting for a new settle")
                continue
            # (b) /clear, by pane id (the name is lost on /clear); the send reads the pane once more and applies the gate again
            log(f"sending '/clear' to pane {self.pane} (session {old})")
            try:
                self.send("sending the /clear", "prompt", "/clear", ref=a)
            except Active:
                log("the agent was active again at the last read before the /clear; nothing sent, waiting for a new settle")
                continue
            except OSError as e:
                raise Failed(str(e))
            break
        self.wait_cleared(old, before)

        # (c) the new session, ready and idle (the SessionStart hook starts team.sh --background, which exits early when
        # the worker panes are intact without renaming the orchestrator); re-apply and verify the pane's agent name if
        # /clear dropped it, then send the pickup prompt from inside this loop so activity at the send's own read restarts
        # the settle
        raw = None
        while True:
            a = self.wait_ready("waiting for the new session", o.ready_settle, need_session_change_from=old if old else None,
                                give_up=o.ready_timeout)
            log(f"new session {a['session']} is ready")
            if a["name"] != wanted_name:
                a = self.restore_name(wanted_name)
                if not is_ready(a) or not has_counters(a):
                    log("the new session was not ready after restoring its name; waiting for a new settle")
                    continue
            if self.gate("checking the new session before the pickup prompt", a) is None:
                log("the new session was active again before the prompt could be sent; waiting for a new settle")
                continue
            log(f"sending the pickup prompt (attempt 1): {o.prompt!r}")
            try:
                raw = self.send("sending the pickup prompt", "prompt", o.prompt, ref=a)
            except Active:
                log("the new session was active again at the last read before the prompt; nothing sent, waiting for a new settle")
                continue
            except OSError as e:
                log(f"WARN: {e}")
            break

        # (d) the pickup prompt; it landed when a turn started (still running or already finished). Every send of the retry
        # gets the whole gate on its own read: a turn found there means delivered, anything unclear aborts
        base = a
        try:
            for attempt in (1, 2):
                if attempt == 2:
                    log("retrying: clearing the input line (ctrl+u) and sending the prompt again")
                    if self.gate("checking the agent before the retry", base) is None:
                        # something happened since the first send, or the lookup gave no answer: it may have landed after all
                        cur = self.poll()
                        if cur is not None and self.delivered(cur, base):
                            raise Delivered("a state change was seen at the retry gate")
                        raise Failed("could not establish that no turn started before the retry; not resending (the pickup prompt may or may not have landed)")
                    try:
                        self.send("clearing the input line", "keys", "ctrl+u", ref=base, retry=True)
                    except OSError as e:
                        log(f"WARN: {e}")
                    if self.gate("checking the agent before the retry prompt", base) is None:
                        raise Failed("the agent changed while the input line was cleared; not resending")
                    log(f"sending the pickup prompt (attempt {attempt}): {o.prompt!r}")
                    try:
                        raw = self.send("sending the pickup prompt", "prompt", o.prompt, ref=base, retry=True)
                    except OSError as e:
                        log(f"WARN: {e}")
                        raw = None
                ack = None
                if raw is not None:
                    try:
                        ack = parse_agent(raw, self.pane, self.terminal)  # positive evidence only, and only if it parses
                        if ack["terminal"] is None:  # an answer that does not say which terminal it is from proves nothing about this one
                            log("WARN: the prompt command's answer carries no terminal id; not used as evidence")
                            ack = None
                    except Unusable as e:
                        log(f"WARN: the prompt command's answer is not usable as evidence: {e}")
                if ack is not None and self.delivered(ack, base):
                    log("the pickup prompt landed (herdr's answer shows the turn). Cycle done.")
                    return
                if self.landed(base):
                    log("the pickup prompt landed: a turn started. Cycle done.")
                    return
                log(f"WARN: no turn started within {o.land_timeout:g} s of attempt {attempt}")
        except Delivered as e:
            log(f"the pickup prompt landed ({e}). Cycle done.")
            return
        raise Failed("the pickup prompt did not land after one retry; the new session is waiting at its prompt")

    def restore_name(self, name):
        """Re-applies `name` to the pinned pane after the new session is up and verifies it with a fresh `herdr agent get`.
        Every rename call is preceded by a fresh strict read of the pane (pinned pane_id, terminal_id, check_agent, and
        the agent's current name in `self.names`). Retries up to RENAME_ATTEMPTS times, then raises Failed loudly."""
        last_name, last_err = None, None
        for attempt in range(1, RENAME_ATTEMPTS + 1):
            self.check_time("restoring the pane's agent name")
            cur = self.poll()
            if cur is None:
                last_name, last_err = None, "the pane could not be read (or hosts no agent)"
                self.log(f"WARN: rename attempt {attempt}/{RENAME_ATTEMPTS}: {last_err}")
            elif cur["name"] == name:
                self.log(f"pane {self.pane} already has agent name {name!r}")
                return cur
            elif cur["name"] not in self.names:
                raise Failed(
                    f"restoring the pane's agent name: the pane's agent is named {cur['name']!r}, "
                    f"not as the orchestrator is ({sorted(n or '' for n in self.names)}); not renaming"
                )
            else:
                try:
                    self.h.rename(self.pane, name)
                except OSError as e:
                    last_name, last_err = cur["name"], str(e)
                    self.log(f"WARN: rename attempt {attempt}/{RENAME_ATTEMPTS}: {e}")
                else:
                    verified = self.poll()
                    if verified is not None and verified["name"] == name:
                        self.log(f"restored pane {self.pane} agent name to {name!r} (verified on attempt {attempt}/{RENAME_ATTEMPTS})")
                        return verified
                    last_name = verified["name"] if verified is not None else None
                    last_err = f"herdr agent get returned name {last_name!r}, expected {name!r}"
                    self.log(f"WARN: rename attempt {attempt}/{RENAME_ATTEMPTS}: {last_err}")
            if attempt < RENAME_ATTEMPTS:
                self.sleep(self.o.poll)
        raise Failed(
            f"could not restore pane {self.pane} agent name to {name!r} after {RENAME_ATTEMPTS} attempts "
            f"(last name {last_name!r}; {last_err})"
        )

    def wait_cleared(self, old, before):
        end = self.clock.now() + self.o.clear_timeout
        while True:
            self.check_time("waiting for the /clear")
            a = self.poll()
            if a is not None:
                new = a["session"]
                if old is not None and new is not None and new != old:
                    self.log(f"the /clear took: session {old} -> {new}")
                    return
                if old is None and self.screen_is_fresh(before):
                    self.log("the /clear took: the screen shows a fresh session")
                    return
            if self.clock.now() > end:
                raise Failed(f"the /clear did not take within {self.o.clear_timeout:g} s (session still {old}); nothing else was sent")
            self.sleep(self.o.poll)

    def screen_is_fresh(self, before):
        """True only on positive evidence: the screen was read, shows something, and most of the long lines it showed
        before the /clear are gone. A failed read is not evidence (False)."""
        lines = {ln.strip() for ln in before.splitlines() if len(ln.strip()) >= 20}
        if not lines:
            return False
        try:
            now = self.h.screen(self.pane)
        except OSError as e:
            self.log(f"WARN: {e}")
            return False
        if not now.strip():
            return False
        left = sum(1 for ln in lines if ln in now)
        return left * 5 <= len(lines)

    def landed(self, base):
        """Polls for `land_timeout` s (never past the overall deadline) for a sign that the prompt sent after `base` started
        a turn."""
        end = self.clock.now() + self.o.land_timeout
        while self.clock.now() <= end:
            self.check_time("waiting for the pickup prompt to land")
            a = self.poll()
            if a is not None and self.delivered(a, base):
                return True
            self.sleep(self.o.poll)
        return False


def lock_cycle():
    """The exclusive lock of a running cycle (the fd is returned and kept open for the process's life), or None."""
    cache_dir().mkdir(parents=True, exist_ok=True)
    fd = os.open(cache_dir() / "mml-cycle.lock", os.O_RDWR | os.O_CREAT, 0o644)
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        os.close(fd)
        return None
    return fd


def parse(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], epilog="Exit: 0 done/started, 1 failed, 2 refused/setup error.")
    ap.add_argument("--pane", required=True, help="the orchestrator's herdr pane id ($HERDR_PANE_ID)")
    ap.add_argument("--prompt", default=DEFAULT_PROMPT, help="the prompt sent to the new session (default: %(default)r)")
    ap.add_argument("--settle", type=float, default=10.0, help="seconds the agent must stay idle/done before /clear (default 10)")
    ap.add_argument("--timeout", type=float, default=15.0, help="overall timeout, minutes (default 15)")
    ap.add_argument("--max-handoff-age", type=float, default=60.0, help="HANDOFF.md must be younger than this, minutes (default 60)")
    ap.add_argument("--answer-quiet", type=float, default=5.0,
                    help="refuse while the last saved user answer (tools/orch/answer.py) is younger than this, minutes (default 5)")
    ap.add_argument("--ignore-answer", action="store_true", help="cycle even within --answer-quiet of a saved user answer")
    ap.add_argument("--dry-run", action="store_true", help="check the guards and log what would be sent; send nothing, do not wait")
    ap.add_argument("--foreground", action="store_true", help="run in this process instead of detaching (debugging, tests)")
    ap.add_argument("--poll", type=float, default=1.0, help="seconds between state polls (default 1)")
    ap.add_argument("--clear-timeout", type=float, default=30.0, help="seconds for the /clear to take (default 30)")
    ap.add_argument("--ready-settle", type=float, default=3.0, help="seconds the new session must stay idle before the prompt (default 3)")
    ap.add_argument("--ready-timeout", type=float, default=120.0, help="seconds for the new session to become ready (default 120)")
    ap.add_argument("--land-timeout", type=float, default=10.0, help="seconds after a prompt for the agent to start working (default 10)")
    ap.add_argument("--session", help="a herdr test session (`herdr --session NAME`) instead of the running one")
    ap.add_argument("--checkout", help="the checkout the agent's cwd must be (default: this repository); a test seam")
    ap.add_argument("--terminal", help=argparse.SUPPRESS)  # the terminal id the starting copy pinned; the detached copy refuses if the pane has another
    return ap.parse_args(argv)


def preflight(args, herdr, checkout):
    """Every guard that can be checked before anything is sent; Refused on the first that fails. Returns (pane id, terminal
    id) of the agent, resolved once and validated: `--pane` may name the agent, but the name is lost on /clear and may be
    reused, so everything later is addressed by this id, and a pane id can be reused by another terminal, so the terminal id
    is pinned with it; every later record must carry both. A detached copy gets the terminal its parent pinned
    (`--terminal`) and refuses if the pane now has another."""
    if "MML_ROLE" in os.environ:  # set at all, even empty: a worker's environment
        raise Refused(f"MML_ROLE={os.environ['MML_ROLE']!r} is set: this is a worker's environment")
    try:
        agent = lookup_agent(herdr, args.pane)
    except (OSError, Unusable) as e:
        raise Refused(str(e))
    check_agent(agent, args.pane, checkout)
    pane, terminal = agent["pane_id"], agent["terminal"]
    if args.terminal is not None and args.terminal != terminal:
        raise Refused(f"pane {pane} now has terminal {terminal!r}, not the {args.terminal!r} the cycle was started on")
    if args.pane not in (pane, agent["name"]):
        raise Refused(f"--pane {args.pane!r} is neither the id ({pane!r}) nor the name ({agent['name']!r}) of the agent it resolved to")
    try:  # the resolved id must lead back to the same agent, whatever the name does from now on
        again = lookup_agent(herdr, pane, pane, terminal)
    except (OSError, Unusable) as e:
        raise Refused(f"cannot confirm the resolved pane {pane}: {e}")
    check_agent(again, pane, checkout)
    own = os.environ.get("HERDR_PANE_ID")
    if own is not None and own != pane:
        if not _id(own):
            raise Refused(f"HERDR_PANE_ID={own!r} is not a usable pane id: cannot identify the calling pane")
        try:
            mine = lookup_agent(herdr, own, own)
            if mine is not None:
                refuse_worker(mine, own)
            else:  # no agent registered (a restarted worker pane keeps its title but not its name): the pane's title decides
                title = parse_pane(herdr.pane(own), own)
                if WORKER_TITLE.match(title):
                    raise Refused(f"pane {own} is titled {title!r}, a worker's title; only the orchestrator is cycled")
        except (OSError, Unusable) as e:
            raise Refused(f"cannot identify the calling pane {own}: {e}")
    handoff_age(checkout, args.max_handoff_age)
    if not args.ignore_answer:
        answer_quiet(checkout, args.answer_quiet)
    return pane, terminal


def main(argv=None):
    args = parse(sys.argv[1:] if argv is None else argv)
    checkout = Path(args.checkout or REPO).resolve()
    clock = Clock()
    herdr = Herdr(args.session, clock=clock)
    log = Log(log_path(), echo=args.foreground and sys.stderr.isatty())  # a detached copy's stderr is the log itself
    try:
        pane, terminal = preflight(args, herdr, checkout)
        if args.dry_run:
            Cycle(herdr, log, clock, pane, terminal, checkout, args).run()
            return 0
        if not args.foreground:
            fd = lock_cycle()
            if fd is None:
                raise Refused("another cycle is running (lock held); see " + str(log_path()))
            os.close(fd)  # only a probe: the detached copy takes the lock for real
            out = open(log_path(), "a")
            child = subprocess.Popen([sys.executable, os.path.abspath(__file__), "--foreground", *argv_for_child(argv, pane, terminal)],
                                     stdin=subprocess.DEVNULL, stdout=out, stderr=out, close_fds=True, start_new_session=True,
                                     env={**os.environ, "PYTHONUNBUFFERED": "1"})
            log(f"started the detached cycle, pid {child.pid}")
            print(f"session_cycle: detached copy running as pid {child.pid}; log {log_path()}")
            return 0
        fd = lock_cycle()
        if fd is None:
            raise Refused("another cycle is running (lock held)")
        Cycle(herdr, log, clock, pane, terminal, checkout, args).run()
        return 0
    except Refused as e:
        log(f"REFUSED: {e}")
        print(f"session_cycle: refused: {e}", file=sys.stderr)
        return 2
    except Failed as e:
        log(f"FAILED: {e}")
        print(f"session_cycle: FAILED: {e}", file=sys.stderr)
        alert(herdr, args, str(e))
        return 1
    except Exception as e:  # a bug must not leave the orchestrator guessing
        log(f"FAILED: unexpected {type(e).__name__}: {e}")
        print(f"session_cycle: FAILED: {type(e).__name__}: {e}", file=sys.stderr)
        alert(herdr, args, f"{type(e).__name__}: {e}")
        return 1


def alert(herdr, args, why):
    """A detached copy's failure reaches nobody's screen (2026-10-21: one sat unnoticed for 6 h): show a herdr notification."""
    if not args.foreground or args.dry_run or sys.stderr.isatty():
        return
    herdr.limit = None  # the overall deadline may be what failed
    herdr.run("notification", "show", "MML session cycle failed", "--body", f"{why[:200]} (log: {log_path()})", "--sound", "request")


def argv_for_child(argv, pane, terminal):
    """The detached copy's arguments: ours, with --pane replaced by the resolved pane id and --terminal by the pinned terminal id."""
    out, skip = [], False
    for a in sys.argv[1:] if argv is None else argv:
        if skip:
            skip = False
        elif a in ("--pane", "--terminal"):
            skip = True
        elif not a.startswith(("--pane=", "--terminal=")):
            out.append(a)
    return out + ["--pane", pane, "--terminal", terminal]


if __name__ == "__main__":
    sys.exit(main())

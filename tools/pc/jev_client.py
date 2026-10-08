#!/usr/bin/env python3
"""The TypeSafe "System One" HTTP client for the Jev player (docs/emulator.md, "Input recording and the Jev player").

`POST https://api.typesafe.ai/v1/systemone`, `Authorization: Bearer <key>`, body `{state, model, questions}`; one Choice question per
request. Standard library only (`urllib.request`).

The API key (hard rules): read from `TYPESAFE_API_KEY`, else from `~/.config/typesafe/api_key`, which must be a plain file, not a symbolic
link, and not readable by group or world. It lives in memory only and goes out in the `Authorization` header of the request: never in
argv, never in a log, never in a file, and every error text this module builds is passed through `redact`.

The budget (`Budget`): queries, wall-clock seconds and dollars. The dollar cap is computed from the `usage.input_tokens` each response
reports at $0.042 per million input tokens (output is free: https://docs.typesafe.ai/models.md); a response without usage is estimated from
the request body's size (and marked as an estimate). A query that would cross a cap is not sent.
"""
import json
import math
import os
import stat
import time
import urllib.error
import urllib.request
from pathlib import Path

API_URL = "https://api.typesafe.ai/v1/systemone"
MODEL = "jev-latest"
DOLLARS_PER_MTOK = 0.042
KEY_ENV = "TYPESAFE_API_KEY"
KEY_FILE = Path("~/.config/typesafe/api_key")
RETRY_STATUS = (429, 500, 502, 503, 504, 529)
MAX_ATTEMPTS = 5
HTTP_TIMEOUT = 30.0
MAX_RETRY_AFTER = 30.0
CHARS_PER_TOKEN = 3.0          # a deliberately low figure for JSON full of digits: the estimate errs high, never low


class KeyProblem(Exception):
    """No key, or a key file that may not be used (exit status 2)."""


class ApiFailure(Exception):
    """The API could not answer (after the retries, or a non-retryable status); the run stops cleanly. `status` is the HTTP status or None."""

    def __init__(self, msg, status=None):
        super().__init__(msg)
        self.status = status


class BudgetStop(Exception):
    """A cap would be crossed by the next query; `.reason` says which."""

    def __init__(self, reason):
        super().__init__(reason)
        self.reason = reason


def redact(text, key):
    """`text` with the key (and any Bearer token) replaced; safe to print."""
    text = str(text)
    if key:
        text = text.replace(key, "[redacted-key]")
    out, i = [], 0
    low = text.lower()
    while True:
        j = low.find("bearer ", i)
        if j < 0:
            out.append(text[i:])
            break
        out.append(text[i:j] + "Bearer [redacted]")
        k = j + len("bearer ")
        while k < len(text) and not text[k].isspace() and text[k] not in "\"',;":
            k += 1
        i = k
    return "".join(out)


def load_key(environ=None, path=None):
    """The API key from the environment or the key file; a `KeyProblem` says where to put it or what is wrong with the file."""
    environ = os.environ if environ is None else environ
    key = environ.get(KEY_ENV, "").strip()
    if key:
        return key
    p = Path(path or KEY_FILE).expanduser()
    try:
        st = os.lstat(p)
    except FileNotFoundError:
        raise KeyProblem(f"no API key: set {KEY_ENV} or put the key in {KEY_FILE} (a plain file, mode 600)") from None
    except OSError as e:
        raise KeyProblem(f"{KEY_FILE}: {e.strerror or e}") from None
    if stat.S_ISLNK(st.st_mode):
        raise KeyProblem(f"{KEY_FILE} is a symbolic link: the key file must be a plain file")
    if not stat.S_ISREG(st.st_mode):
        raise KeyProblem(f"{KEY_FILE} is not a plain file")
    if st.st_mode & 0o077:
        raise KeyProblem(f"{KEY_FILE} is readable by group or others (mode {st.st_mode & 0o777:03o}): chmod 600 it")
    try:
        flags = os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0)
        fd = os.open(p, flags)
        try:
            data = os.read(fd, 4096).decode("ascii", "strict")
        finally:
            os.close(fd)
    except (OSError, UnicodeDecodeError) as e:
        raise KeyProblem(f"{KEY_FILE}: cannot read it ({type(e).__name__})") from None
    key = data.strip()
    if not key or any(c.isspace() for c in key):
        raise KeyProblem(f"{KEY_FILE} does not hold exactly one key")
    return key


def build_request(state, instructions, criteria, question="step"):
    """The request body for one Choice question: {state, model, questions: {question: {type: choice, instructions, criteria}}}."""
    return {"state": state, "model": MODEL,
            "questions": {question: {"type": "choice", "instructions": instructions, "criteria": dict(criteria)}}}


def body_text(body):
    return json.dumps(body, separators=(",", ":"), sort_keys=True)


def estimate_tokens(body):
    return math.ceil(len(body_text(body)) / CHARS_PER_TOKEN)


def parse_choice(resp, question="step"):
    """(option, confidence, probabilities, usage dict) of a response; a malformed response is an ApiFailure."""
    try:
        ans = resp["answers"][question]
        if ans.get("type") != "choice":
            raise ValueError("not a choice answer")
        probs = {str(k): float(v) for k, v in ans["probabilities"].items()}
        return str(ans["choice"]), float(ans["confidence"]), probs, resp.get("usage")
    except (KeyError, TypeError, ValueError, AttributeError) as e:
        raise ApiFailure(f"malformed response ({type(e).__name__})") from None


class Budget:
    """Caps and the running spend. `check(est_tokens)` raises BudgetStop before a query that would cross a cap; `record(usage, est_tokens)`
    adds a finished one. `estimated` counts queries whose cost came from the body size because the response had no usage."""

    def __init__(self, max_queries=3000, max_seconds=3600.0, max_dollars=1.00, clock=time.monotonic):
        self.max_queries, self.max_seconds, self.max_dollars = max_queries, max_seconds, max_dollars
        self.clock = clock
        self.t0 = clock()
        self.queries = 0
        self.input_tokens = 0
        self.output_tokens = 0
        self.estimated = 0
        self.ratio = 1.0                 # actual input tokens per estimated token, learnt from responses that report usage
        self.ratio_n = 0

    @property
    def dollars(self):
        return self.input_tokens * DOLLARS_PER_MTOK / 1e6

    @property
    def seconds(self):
        return self.clock() - self.t0

    def next_cost(self, est_tokens):
        """Dollars the next query is expected to cost: the estimate scaled by what responses have shown, plus 10 %."""
        return est_tokens * self.ratio * 1.1 * DOLLARS_PER_MTOK / 1e6

    def check(self, est_tokens):
        if self.queries >= self.max_queries:
            raise BudgetStop(f"--max-queries {self.max_queries} reached")
        if self.seconds >= self.max_seconds:
            raise BudgetStop(f"--max-seconds {self.max_seconds:g} reached")
        if self.dollars + self.next_cost(est_tokens) > self.max_dollars:
            raise BudgetStop(f"--max-dollars {self.max_dollars:.2f}: spent ${self.dollars:.4f}, the next query ~${self.next_cost(est_tokens):.5f}")

    def record(self, usage, est_tokens):
        self.queries += 1
        if isinstance(usage, dict) and isinstance(usage.get("input_tokens"), int) and usage["input_tokens"] >= 0:
            self.input_tokens += usage["input_tokens"]
            if isinstance(usage.get("output_tokens"), int):
                self.output_tokens += usage["output_tokens"]
            if est_tokens > 0:
                self.ratio_n += 1
                self.ratio += (usage["input_tokens"] / est_tokens - self.ratio) / min(self.ratio_n + 1, 20)
        else:
            self.input_tokens += math.ceil(est_tokens * self.ratio)
            self.estimated += 1

    def summary(self):
        s = (f"{self.queries} queries, {self.input_tokens} input tokens, {self.output_tokens} output tokens, ${self.dollars:.4f} "
             f"(input x ${DOLLARS_PER_MTOK}/Mtok), {self.seconds:.0f} s")
        if self.estimated:
            s += f"; {self.estimated} of the queries had no usage in the response and are estimated from the body size"
        return s


class JevClient:
    """One Choice per call. `transport(request_bytes, headers, timeout) -> (status, headers dict, body bytes)` is replaceable (the tests);
    the default uses urllib. Retries 429/5xx/529 and connection errors with exponential backoff (Retry-After honoured up to 30 s)."""

    def __init__(self, key, budget, transport=None, sleep=time.sleep, log=None):
        self._key = key
        self.budget = budget
        self.transport = transport or self._urllib
        self.sleep = sleep
        self.log = log                     # callable(dict) for the request log, or None

    def __repr__(self):
        return "JevClient(key=[redacted])"

    def _urllib(self, data, headers, timeout):
        req = urllib.request.Request(API_URL, data=data, headers=headers, method="POST")
        try:
            with urllib.request.urlopen(req, timeout=timeout) as r:
                return r.status, dict(r.headers), r.read()
        except urllib.error.HTTPError as e:
            return e.code, dict(e.headers or {}), e.read()

    def choose(self, state, instructions, criteria, question="step"):
        """Ask one Choice. Returns (option, confidence, probabilities). Raises BudgetStop (nothing sent) or ApiFailure."""
        body = build_request(state, instructions, criteria, question)
        est = estimate_tokens(body)
        self.budget.check(est)
        data = body_text(body).encode()
        headers = {"Authorization": f"Bearer {self._key}", "Content-Type": "application/json", "Accept": "application/json",
                   "User-Agent": "mml-jev-player/1"}
        last = None
        for attempt in range(1, MAX_ATTEMPTS + 1):
            try:
                status, rh, raw = self.transport(data, headers, HTTP_TIMEOUT)
            except (OSError, TimeoutError) as e:
                status, rh, raw, last = None, {}, b"", f"connection error: {type(e).__name__}"
            if status == 200:
                try:
                    resp = json.loads(raw.decode("utf-8"))
                except (ValueError, UnicodeDecodeError):
                    raise ApiFailure("the response is not JSON", 200) from None
                option, conf, probs, usage = parse_choice(resp, question)
                if option not in criteria:
                    raise ApiFailure(f"the answer {option!r} is not one of the options")
                self.budget.record(usage, est)
                if self.log:
                    self.log({"request": body, "est_tokens": est, "answer": option, "confidence": conf, "usage": usage})
                return option, conf, probs
            if status is not None:
                last = f"HTTP {status}"
                if status not in RETRY_STATUS:
                    detail = redact(raw[:200].decode("utf-8", "replace"), self._key)
                    raise ApiFailure(f"{last}: {detail}", status)
            if attempt == MAX_ATTEMPTS:
                break
            wait = min(2.0 ** (attempt - 1), 16.0)
            ra = (rh or {}).get("Retry-After") or (rh or {}).get("retry-after")
            try:
                wait = min(max(float(ra), 0.0), MAX_RETRY_AFTER) if ra is not None else wait
            except ValueError:
                pass
            self.sleep(wait)
        raise ApiFailure(f"{last} after {MAX_ATTEMPTS} attempts", status)

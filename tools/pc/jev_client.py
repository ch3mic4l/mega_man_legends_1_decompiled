#!/usr/bin/env python3
"""The TypeSafe "System One" HTTP client for the Jev player (docs/emulator.md, "Input recording and the Jev player").

`POST https://api.typesafe.ai/v1/systemone`, `Authorization: Bearer <key>`, body `{state, model, questions}`; one Choice question per
request. Standard library only (`http.client`).

The API key (hard rules): read from `JEV_API_TOKEN`, else `TYPESAFE_API_KEY`, else the file `~/.config/typesafe/api_key` (first one that holds
something wins; a value that is empty or only whitespace counts as absent; one trailing newline is stripped, nothing else). The file is
reached through directory descriptors opened without following links (no symbolic link anywhere on the path), opened without blocking, and
checked **on the opened descriptor**: a plain file, one hard link, owned by the user, no group/other permission bits. The key lives in memory
only and goes out in the `Authorization` header: never in argv, a log or a file. No text that came from the network or from an exception
reaches the agent, a log or stdout: every failure below is a fixed message plus validated integers (`ApiFailure`), and the usage a response
reports is logged only as two validated counters.

The budget (`Budget`): queries, wall-clock seconds and dollars, **per HTTP attempt** (a retry is an attempt). Every attempt first reserves
`MAX_INPUT_TOKENS` input tokens (64k, the API's documented per-request limit, https://docs.typesafe.ai/models.md; a request cannot be billed
for more input than that, whatever its size or the tokenizer): the attempt is refused when spent + held + in flight + this reservation would
cross `--max-dollars`. A response with valid usage replaces the reservation by the reported count; a failure, a malformed answer, a missing
usage or an unknown outcome (timeout, connection loss, 5xx) *keeps* the reservation as spent. Output tokens are free (same page). A key-free
record of every request is written and flushed before it is sent, the outcome after.

The deadline and the shutdown. The whole HTTP exchange (name lookup, connect, TLS handshake, sending the request, the status line, every
header line, the body) runs on a worker thread; the caller waits for it at most until the absolute deadline (the time the run has left,
at most 30 s) and then cancels it from outside: the sockets are shut down (`shutdown(SHUT_RDWR)` wakes a blocked `recv` at once), the
worker is abandoned, and the caller gets a `TimeoutError`, whatever the server is still sending. A worker still inside the name lookup
(the one step no socket can interrupt) finds the exchange cancelled when the lookup returns, closes its socket and sends nothing. The
caller returns at the deadline plus thread-scheduling slop (the tests allow 20 s, for a busy machine). Dispatch and shutdown share the budget's lock:
`Budget.begin_send` (called after the request record is flushed and before the transport) refuses once `Budget.cancel` has begun, or
when the time is up, and the attempt's reservation is released; `cancel` cancels the exchanges in flight and waits until every send that
had started has ended, so when it returns no send is running and none can start.
"""
import http.client
import json
import math
import os
import socket
import ssl
import stat
import threading
import time
import urllib.parse
from pathlib import Path

API_URL = "https://api.typesafe.ai/v1/systemone"
MODEL = "jev-latest"
DOLLARS_PER_MTOK = 0.042
KEY_ENVS = ("JEV_API_TOKEN", "TYPESAFE_API_KEY")       # in this order, then the file
KEY_ENV = KEY_ENVS[0]
KEY_FILE = Path("~/.config/typesafe/api_key")
KEY_WHERE = f"{' or '.join(KEY_ENVS)} or {KEY_FILE}"
RETRY_STATUS = (429, 500, 502, 503, 504, 529)
MAX_ATTEMPTS = 5
HTTP_TIMEOUT = 30.0
MAX_RETRY_AFTER = 30.0
MAX_INPUT_TOKENS = 65536       # the API's documented limit per request ("64k tokens per request"): the reservation of every attempt
MAX_BODY_BYTES = 4 * MAX_INPUT_TOKENS    # a body this large cannot fit the limit (a token is never shorter than a byte): not sent
MAX_RESPONSE_BYTES = 1 << 20
MAX_KEY_BYTES = 512
MAX_COUNTER = 10**9
SHUTDOWN_WAIT = 10.0           # real seconds `Budget.cancel` waits for sends that already started (each is cancelled first)
LOOPBACK = ("127.0.0.1", "localhost", "::1")     # the only hosts a plain-http URL (tests) may name


class KeyProblem(Exception):
    """No key, or a key (file) that may not be used (exit status 2). The message never holds a key."""


class ApiFailure(Exception):
    """The API could not answer (after the retries, or a non-retryable status); the run stops cleanly. The message is a fixed text plus
    validated integers (`status` is the HTTP status or None): nothing from the network is interpolated. `.reason` is the same text."""

    def __init__(self, msg, status=None):
        super().__init__(msg)
        self.reason = msg
        self.status = status


class BudgetStop(Exception):
    """A cap would be crossed by the next attempt; `.reason` says which."""

    def __init__(self, reason):
        super().__init__(reason)
        self.reason = reason


def safe_text(text, key=None, limit=120):
    """`text` as printable ASCII, the key and Bearer tokens removed, cut to `limit`: the last line of defence before a print, a log or a reply."""
    text = redact(text, key)
    return "".join(c if " " <= c <= "~" else "?" for c in text)[:limit]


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


def clean_key(raw, where):
    """The key in `raw` (one trailing newline stripped), None when it is empty or only whitespace; a `KeyProblem` (naming `where`, never the
    value) when it is anything but one printable-ASCII token."""
    v = raw[:-2] if raw.endswith("\r\n") else raw[:-1] if raw.endswith("\n") else raw
    if not v.strip():
        return None
    if len(v) > MAX_KEY_BYTES or any(not ("!" <= c <= "~") for c in v):
        raise KeyProblem(f"{where} does not hold exactly one key (printable ASCII, no spaces)")
    return v


def _read_key_file(path):
    """The text of the key file, read from a descriptor reached without following a link and checked on that descriptor."""
    path = Path(os.path.abspath(path))
    parts = path.parts[1:]
    if not parts:
        raise KeyProblem(f"{KEY_FILE} is not a plain file")
    dflags = os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW | getattr(os, "O_CLOEXEC", 0)
    dirs = []
    try:
        try:
            dirs.append(os.open("/", dflags))
            for part in parts[:-1]:
                dirs.append(os.open(part, dflags, dir_fd=dirs[-1]))
        except FileNotFoundError:
            raise KeyProblem(f"no API key: set {KEY_WHERE} (the file a plain file, mode 600)") from None
        except OSError as e:
            if os.name == "posix" and e.errno in (40, 20):      # ELOOP, ENOTDIR: a link or a file where a directory should be
                raise KeyProblem(f"{KEY_FILE}: a directory on its path is a symbolic link or not a directory: the key file must be reached "
                                 f"through real directories") from None
            raise KeyProblem(f"{KEY_FILE}: {e.strerror or 'cannot open a directory on its path'}") from None
        try:
            fd = os.open(parts[-1], os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK | getattr(os, "O_CLOEXEC", 0), dir_fd=dirs[-1])
        except FileNotFoundError:
            raise KeyProblem(f"no API key: set {KEY_WHERE} (the file a plain file, mode 600)") from None
        except OSError as e:
            if e.errno == 40:
                raise KeyProblem(f"{KEY_FILE} is a symbolic link: the key file must be a plain file") from None
            raise KeyProblem(f"{KEY_FILE}: {e.strerror or 'cannot open it'}") from None
        try:
            st = os.fstat(fd)
            if not stat.S_ISREG(st.st_mode):
                raise KeyProblem(f"{KEY_FILE} is not a plain file")
            if st.st_nlink != 1:
                raise KeyProblem(f"{KEY_FILE} has {st.st_nlink} hard links: the key file must have one")
            if st.st_uid != os.geteuid():
                raise KeyProblem(f"{KEY_FILE} is not owned by you")
            if st.st_mode & 0o077:
                raise KeyProblem(f"{KEY_FILE} is readable by group or others (mode {st.st_mode & 0o777:03o}): chmod 600 it")
            data = os.read(fd, MAX_KEY_BYTES + 1)
            if len(data) > MAX_KEY_BYTES:
                raise KeyProblem(f"{KEY_FILE} is too large to hold a key")
            return data.decode("ascii", "strict")
        except UnicodeDecodeError:
            raise KeyProblem(f"{KEY_FILE} does not hold exactly one key (printable ASCII, no spaces)") from None
        except OSError:
            raise KeyProblem(f"{KEY_FILE}: cannot read it") from None
        finally:
            os.close(fd)
    finally:
        for d in reversed(dirs):
            os.close(d)


def load_key(environ=None, path=None):
    """The API key: `JEV_API_TOKEN`, else `TYPESAFE_API_KEY`, else the key file; a `KeyProblem` names all three places when there is none,
    or what is wrong with the one found."""
    environ = os.environ if environ is None else environ
    for name in KEY_ENVS:
        key = clean_key(environ.get(name, ""), name)
        if key:
            return key
    key = clean_key(_read_key_file(Path(path or KEY_FILE).expanduser()), str(KEY_FILE))
    if not key:
        raise KeyProblem(f"{KEY_FILE} does not hold exactly one key")
    return key


def build_request(state, instructions, criteria, question="step"):
    """The request body for one Choice question: {state, model, questions: {question: {type: choice, instructions, criteria}}}."""
    return {"state": state, "model": MODEL,
            "questions": {question: {"type": "choice", "instructions": instructions, "criteria": dict(criteria)}}}


def body_text(body):
    return json.dumps(body, separators=(",", ":"), sort_keys=True)


def clean_usage(usage):
    """{input_tokens, output_tokens} of a response's usage when both are plain non-negative integers (no bool) below MAX_COUNTER, else None.
    Nothing else of the object is kept."""
    if not isinstance(usage, dict):
        return None
    out = {}
    for k in ("input_tokens", "output_tokens"):
        v = usage.get(k, 0 if k == "output_tokens" else None)
        if not isinstance(v, int) or isinstance(v, bool) or not 0 <= v < MAX_COUNTER:
            return None
        out[k] = v
    return out


def parse_choice(resp, question="step"):
    """(option, confidence, probabilities, usage-or-None) of a response; a malformed response is an ApiFailure with a fixed message.
    `usage` is `clean_usage`'s result. The option is returned unchecked: the caller compares it with its options and never prints it."""
    try:
        ans = resp["answers"][question]
        if ans.get("type") != "choice":
            raise ValueError
        probs = {str(k): float(v) for k, v in ans["probabilities"].items()}
        choice, conf = ans["choice"], float(ans["confidence"])
        if not isinstance(choice, str) or not math.isfinite(conf) or not 0.0 <= conf <= 1.0:
            raise ValueError
    except (KeyError, TypeError, ValueError, AttributeError):
        raise ApiFailure("the response is not a valid choice answer") from None
    return choice, conf, probs, clean_usage(resp.get("usage"))


class Budget:
    """Caps and the running spend, per HTTP attempt. `begin_attempt()` reserves `MAX_INPUT_TOKENS` (raises BudgetStop, sending nothing, when a
    cap would be crossed); `settle(reserved, usage)` replaces the reservation by the reported input tokens, or keeps it as spent when the usage
    is missing or invalid (`held`); `release(reserved)` gives one back for an attempt that was never sent. `cancel()` ends the budget for good
    (the run is over: a worker still inside a query sends nothing more)."""

    def __init__(self, max_queries=3000, max_seconds=3600.0, max_dollars=1.00, clock=time.monotonic):
        self.max_queries, self.max_seconds, self.max_dollars = max_queries, max_seconds, max_dollars
        self.clock = clock
        self.t0 = clock()
        self.attempts = 0
        self.confirmed = 0          # input tokens reported by responses
        self.held = 0               # reservations kept for attempts whose usage is missing or whose outcome is unknown
        self.inflight = 0
        self.unconfirmed = 0        # attempts that kept their reservation
        self.output_tokens = 0
        self.exceeded = False       # a response reported more than the reservation: the API broke its documented limit, no further attempt
        self._cancelled = threading.Event()
        self._lock = threading.Lock()
        self._cond = threading.Condition(self._lock)
        self._sending = 0           # sends between begin_send and end_send
        self._hooks = []            # cancel callbacks of the exchanges in flight

    queries = property(lambda self: self.attempts)

    @property
    def dollars(self):
        """Spent: confirmed input tokens plus the reservations that were kept."""
        return (self.confirmed + self.held) * DOLLARS_PER_MTOK / 1e6

    @property
    def committed(self):
        """Spent plus what attempts in flight may still cost: the figure the cap is held against."""
        return (self.confirmed + self.held + self.inflight) * DOLLARS_PER_MTOK / 1e6

    @property
    def seconds(self):
        return self.clock() - self.t0

    def remaining_seconds(self):
        return self.max_seconds - self.seconds

    def cancel(self, wait=SHUTDOWN_WAIT):
        """End the budget for good, synchronized with dispatch: from here `begin_send` refuses, the exchanges in flight are cancelled, and the
        call returns when every send that had started has finished (True), settlement of its reservation and its outcome record included, or
        after `wait` real seconds (False). The same lock orders it against
        `begin_send`, so a send either began before this call (and is waited for) or never begins."""
        with self._lock:
            self._cancelled.set()
            hooks = list(self._hooks)
        for hook in hooks:
            hook()
        end = time.monotonic() + wait
        with self._cond:
            while self._sending > 0:
                left = end - time.monotonic()
                if left <= 0:
                    return False
                self._cond.wait(left)
        return True

    def on_cancel(self, hook):
        """Register `hook()` to be called by `cancel` (at once when it already happened); returns the function that unregisters it."""
        with self._lock:
            if not self._cancelled.is_set():
                self._hooks.append(hook)

                def unhook():
                    with self._lock:
                        if hook in self._hooks:
                            self._hooks.remove(hook)
                return unhook
        hook()
        return lambda: None

    def begin_send(self):
        """The last check before a request goes out, after its record is flushed: raises BudgetStop when the run was cancelled or the time is
        up (the caller releases its reservation), else counts a send in progress for `cancel` to wait for. The caller calls `end_send` only
        after it settled the reservation and wrote the outcome record."""
        with self._lock:
            self.check_time()
            self._sending += 1

    def end_send(self):
        with self._cond:
            self._sending -= 1
            self._cond.notify_all()

    def check_time(self):
        if self._cancelled.is_set():
            raise BudgetStop("the run is over")
        if self.remaining_seconds() <= 0:
            raise BudgetStop(f"--max-seconds {self.max_seconds:g} reached")

    def _check_caps(self, reserve):
        """Raises BudgetStop when the run is over, the time is up, or one more attempt reserving `reserve` input tokens would cross a cap."""
        self.check_time()
        if self.attempts >= self.max_queries:
            raise BudgetStop(f"--max-queries {self.max_queries} reached (every HTTP attempt, retries included, counts)")
        if self.exceeded:
            raise BudgetStop("a response reported more input tokens than the API's documented limit")
        if (self.confirmed + self.held + self.inflight + reserve) * DOLLARS_PER_MTOK / 1e6 > self.max_dollars:
            raise BudgetStop(f"--max-dollars {self.max_dollars:.2f}: spent ${self.dollars:.4f}, an attempt reserves "
                             f"${reserve * DOLLARS_PER_MTOK / 1e6:.5f}")

    def check_caps(self):
        """Every cap, as `begin_attempt` would judge it for a free attempt: the player calls it on steps the code decides itself, so an
        exhausted query or dollar cap ends the run although the decider is not asked."""
        with self._lock:
            self._check_caps(0)

    def begin_attempt(self, reserve=MAX_INPUT_TOKENS):
        with self._lock:
            self._check_caps(reserve)
            self.attempts += 1
            self.inflight += reserve
            return reserve

    def settle(self, reserved, usage):
        """The attempt that reserved `reserved` ended; `usage` is `clean_usage`'s result or None (unknown: the reservation stays spent)."""
        with self._lock:
            self.inflight -= reserved
            if usage is None:
                self.held += reserved
                self.unconfirmed += 1
                return
            self.confirmed += usage["input_tokens"]
            self.output_tokens += usage["output_tokens"]
            if usage["input_tokens"] > reserved:
                self.exceeded = True

    def release(self, reserved):
        with self._lock:
            self.inflight -= reserved
            self.attempts -= 1

    def summary(self):
        s = (f"{self.attempts} HTTP attempts, {self.confirmed} input tokens reported + {self.held} reserved for {self.unconfirmed} attempts "
             f"without usage = ${self.dollars:.4f} (input x ${DOLLARS_PER_MTOK}/Mtok; each attempt reserves {MAX_INPUT_TOKENS} tokens first), "
             f"{self.output_tokens} output tokens, {self.seconds:.0f} s")
        return s


def _open_socket(host, port, timeout):
    """A connected TCP socket (name lookup and connect; the lookup is the one step nothing can interrupt)."""
    return socket.create_connection((host, port), timeout=timeout)


def _wrap_tls(sock, host):
    """`sock` in TLS with certificate and host name checked (the default context); the handshake happens here."""
    return ssl.create_default_context().wrap_socket(sock, server_hostname=host)


def _shutdown_handle(sock):
    """An object whose `shutdown`/`close` act on `sock`'s connection even after the socket is wrapped in TLS (which detaches the original
    object): a duplicate of the descriptor."""
    return socket.fromfd(sock.fileno(), sock.family, sock.type, sock.proto)


class _Exchange:
    """The cancellable part of one HTTPS exchange: the sockets the worker opened and the flag it checks before it sends. `cancel` (any
    thread) shuts the sockets down, which wakes a blocked read at once, and wakes the waiting caller."""

    def __init__(self):
        self.lock = threading.Lock()
        self.cancelled = False
        self.handles = []
        self.wake = threading.Event()

    def check(self):
        with self.lock:
            if self.cancelled:
                raise TimeoutError("the exchange was cancelled")

    def register(self, sock):
        handle = _shutdown_handle(sock)
        with self.lock:
            if self.cancelled:
                handle.close()
                raise TimeoutError("the exchange was cancelled")
            self.handles.append(handle)

    def cancel(self):
        with self.lock:
            self.cancelled = True
            handles = list(self.handles)
        for h in handles:
            try:
                h.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
        self.wake.set()

    def release(self):
        with self.lock:
            handles, self.handles = self.handles, []
        for h in handles:
            try:
                h.close()
            except OSError:
                pass


def _exchange(ex, url, data, headers, deadline):
    """The whole exchange, run on the worker thread: (status, headers, body). Every step checks `ex` before it sends and the sockets are
    shut down from outside at the deadline; each socket operation also carries the time left as its own timeout."""
    u = urllib.parse.urlsplit(url)
    https = u.scheme == "https"
    host, port = u.hostname, u.port or (443 if https else 80)
    raw = _open_socket(host, port, max(0.001, deadline - time.monotonic()))
    conn = None
    try:
        ex.register(raw)
        sock = _wrap_tls(raw, host) if https else raw
        conn = (http.client.HTTPSConnection if https else http.client.HTTPConnection)(host, port, timeout=max(0.001, deadline - time.monotonic()))
        conn.sock = sock
        ex.check()
        conn.request("POST", u.path, body=data, headers=headers)
        resp = conn.getresponse()
        chunks, total = [], 0
        while True:
            left = deadline - time.monotonic()
            if left <= 0:
                raise TimeoutError("the deadline passed")
            sock.settimeout(left)
            chunk = resp.read1(65536)
            if not chunk:
                break
            total += len(chunk)
            if total > MAX_RESPONSE_BYTES:
                raise OSError("the response is too large")
            chunks.append(chunk)
        return resp.status, dict(resp.getheaders()), b"".join(chunks)
    finally:
        if conn is not None:
            conn.close()
        raw.close()
        ex.release()


class JevClient:
    """One Choice per call. `transport(request_bytes, headers, timeout) -> (status, headers dict, body bytes)` is replaceable (the tests); `timeout`
    is the absolute deadline of the whole exchange, already cut to the time the run has left. The default runs the exchange on a worker
    and cancels it at the deadline or when the budget is cancelled (see the module docstring). Retries 429/5xx/529 and connection errors
    with exponential backoff (Retry-After honoured up to 30 s), every attempt counted and checked against the budget. `log` is a
    callable(dict) for the request log or None: a "request" record (key-free body, attempt id) is written before each send and an
    "outcome" record after; a log that cannot be written means nothing is sent. `url` is the API address; a plain-http URL is accepted
    for a loopback host only (the tests' local server), so the key never leaves the machine unencrypted."""

    def __init__(self, key, budget, transport=None, sleep=time.sleep, log=None, url=API_URL):
        u = urllib.parse.urlsplit(url)
        if not (u.scheme == "https" or (u.scheme == "http" and u.hostname in LOOPBACK)):
            raise ValueError("the API URL must be https (plain http only for a loopback host)")
        self._key = key
        self.budget = budget
        self.url = url
        self.transport = transport or self._https
        self.sleep = sleep
        self.log = log
        self._attempt_id = 0

    def __repr__(self):
        return "JevClient(key=[redacted])"

    def _https(self, data, headers, timeout):
        deadline = time.monotonic() + timeout
        ex, out = _Exchange(), {}

        def work():
            try:
                out["ok"] = _exchange(ex, self.url, data, headers, deadline)
            except BaseException as e:               # noqa: BLE001 - handed to the caller, which classifies it
                out["err"] = e
            finally:
                ex.wake.set()

        unhook = self.budget.on_cancel(ex.cancel)
        try:
            threading.Thread(target=work, daemon=True).start()
            if not ex.wake.wait(timeout) or "ok" not in out and "err" not in out:
                ex.cancel()                          # the deadline, or the budget was cancelled: nothing may go on
                raise TimeoutError("the exchange was cancelled or its deadline passed")
        finally:
            unhook()
        if "err" in out:
            if ex.cancelled:
                raise TimeoutError("the exchange was cancelled")
            raise out["err"]
        return out["ok"]

    def _record(self, rec):
        if self.log:
            self.log(rec)

    def choose(self, state, instructions, criteria, question="step"):
        """Ask one Choice. Returns (option, confidence, probabilities). Raises BudgetStop (the cap was hit before an attempt) or ApiFailure."""
        body = build_request(state, instructions, criteria, question)
        data = body_text(body).encode()
        if len(data) > MAX_BODY_BYTES:
            raise ApiFailure("the request body is larger than the API accepts")
        headers = {"Authorization": f"Bearer {self._key}", "Content-Type": "application/json", "Accept": "application/json",
                   "User-Agent": "mml-jev-player/1"}
        last, last_status = "no attempt", None
        for attempt in range(1, MAX_ATTEMPTS + 1):
            reserved = self.budget.begin_attempt()
            self._attempt_id += 1
            aid = self._attempt_id
            try:
                self._record({"event": "request", "attempt": aid, "try": attempt, "request": body, "reserved_input_tokens": reserved})
            except (OSError, ValueError):
                self.budget.release(reserved)            # nothing was sent
                raise ApiFailure("the request log cannot be written: nothing was sent") from None
            try:
                self.budget.begin_send()         # again after the log: cancelled or out of time since the check above -> nothing is sent
            except BudgetStop:
                self.budget.release(reserved)
                self._outcome({"event": "outcome", "attempt": aid, "result": "not_sent"})
                raise
            status, rh, raw, kind = None, {}, b"", None
            try:
                # the send stays pending for `Budget.cancel` until the reservation is settled and the outcome is written (the answer's
                # path included), so a shutdown waits for the accounting and the log record of an attempt that was cut short
                try:
                    timeout = max(0.001, min(HTTP_TIMEOUT, self.budget.remaining_seconds()))
                    status, rh, raw = self.transport(data, headers, timeout)
                    if not isinstance(status, int) or isinstance(status, bool) or not isinstance(raw, bytes):
                        status, rh, raw, kind = None, {}, b"", "bad_transport_result"
                except TimeoutError:
                    kind = "timeout"
                except OSError:
                    kind = "connection_error"
                except Exception:                                  # noqa: BLE001 - its text could hold the Authorization header
                    kind = "transport_error"
                if status == 200:
                    return self._answer(raw, aid, reserved, criteria, question)
                self.budget.settle(reserved, None)                 # not a usable answer: the reservation stays spent
                self._outcome({"event": "outcome", "attempt": aid, "result": kind or f"http_{status}"})
            finally:
                self.budget.end_send()
            if status is None:
                last, last_status = kind.replace("_", " "), None
            else:
                last, last_status = f"HTTP {status}", status
            if status is not None and status not in RETRY_STATUS:
                raise ApiFailure(last, status)
            if attempt == MAX_ATTEMPTS:
                break
            wait = min(2.0 ** (attempt - 1), 16.0)
            ra = (rh or {}).get("Retry-After") or (rh or {}).get("retry-after")
            try:
                if ra is not None:
                    w = float(ra)
                    if math.isfinite(w):
                        wait = min(max(w, 0.0), MAX_RETRY_AFTER)
            except (ValueError, TypeError):
                pass
            if wait >= self.budget.remaining_seconds():
                raise BudgetStop(f"--max-seconds {self.budget.max_seconds:g} reached before the retry")
            self.sleep(wait)
        raise ApiFailure(f"{last} after {MAX_ATTEMPTS} attempts", last_status)

    def _outcome(self, rec):
        try:
            self._record(rec)
        except (OSError, ValueError):
            pass                                                # the next attempt's request record fails the same way and stops the run

    def _answer(self, raw, aid, reserved, criteria, question):
        usage = None
        try:
            try:
                resp = json.loads(raw.decode("utf-8"))
            except (ValueError, UnicodeDecodeError):
                raise ApiFailure("the response is not JSON", 200) from None
            usage = clean_usage(resp.get("usage")) if isinstance(resp, dict) else None
            option, conf, probs, usage = parse_choice(resp, question)
            if option not in criteria:
                raise ApiFailure("the answer is not one of the options")
        except ApiFailure as e:
            self.budget.settle(reserved, usage)
            self._outcome({"event": "outcome", "attempt": aid, "result": "invalid_response", "usage": usage})
            raise e
        self.budget.settle(reserved, usage)
        self._outcome({"event": "outcome", "attempt": aid, "result": "ok", "answer": option, "confidence": conf, "usage": usage})
        return option, conf, probs

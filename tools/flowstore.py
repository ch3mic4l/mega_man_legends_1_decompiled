"""tools/flowstore.py: the flow report's SQLite database (task flowdb1, 2026-11-17). The only code that touches `sqlite3`.

One file, ORCH/flow.db, holds the runs of tools/flowreport.py, every numeric figure of each run under a dotted key, the alert episodes
(what `flow-state.json` held) and the alert events (what `flow-alerts.log` held). Every `sqlite3.Error`, `OSError` and `ValueError` /
`OverflowError` (a lone surrogate, a number SQLite cannot hold) a method can meet is one `StoreError`, which flowreport reports as
`flowreport: error: ...` and exit 2. Docs: tools/orch/README.md "Flow report".

Schema version 1 (`PRAGMA user_version`): meta, runs, metrics, alert_episodes, alert_events. Journal mode is SQLite's default (not WAL), so a
reader needs no write access. A version this code does not know is an error and the file is never rewritten."""
import contextlib
import functools
import os
import re
import sqlite3
import time
import urllib.parse
from pathlib import Path

VERSION = 1
BUSY_TIMEOUT = 30.0  # seconds; a test replaces it with a short one
TABLES = ("meta", "runs", "metrics", "alert_episodes", "alert_events")
DAY = 86400.0

SCHEMA = (
    "CREATE TABLE meta (key TEXT PRIMARY KEY, value TEXT NOT NULL)",
    "CREATE TABLE runs (id INTEGER PRIMARY KEY, time REAL NOT NULL, window_hours REAL NOT NULL, figures TEXT NOT NULL)",
    "CREATE INDEX runs_time ON runs (time)",
    "CREATE TABLE metrics (run_id INTEGER NOT NULL, time REAL NOT NULL, key TEXT NOT NULL, value REAL NOT NULL, PRIMARY KEY (run_id, key))",
    "CREATE INDEX metrics_key_time ON metrics (key, time)",
    "CREATE TABLE alert_episodes (id INTEGER PRIMARY KEY, key TEXT NOT NULL, subject TEXT NOT NULL, text TEXT NOT NULL,"
    " first_seen REAL NOT NULL, last_reported REAL NOT NULL, cleared REAL)",
    "CREATE UNIQUE INDEX alert_episodes_open ON alert_episodes (key, subject) WHERE cleared IS NULL",
    "CREATE TABLE alert_events (id INTEGER PRIMARY KEY, time REAL NOT NULL, key TEXT NOT NULL, subject TEXT NOT NULL,"
    " kind TEXT NOT NULL CHECK (kind IN ('new', 'repeat', 'cleared')), text TEXT NOT NULL)",
    "CREATE INDEX alert_events_time ON alert_events (time)",
)
CAUGHT = (sqlite3.Error, OSError, ValueError, OverflowError)


class StoreError(Exception):
    """Anything the database, its file or its directory did wrong (exit 2, one line)."""


def local_day(ts):
    return time.strftime("%Y-%m-%d", time.localtime(ts))


def _guard(fn):
    """Turn what the database can raise into one StoreError (and roll back an open transaction)."""
    @functools.wraps(fn)
    def wrapper(self, *a, **kw):
        try:
            return fn(self, *a, **kw)
        except StoreError:
            raise
        except CAUGHT as e:
            self._rollback_quiet()
            raise StoreError(f"database {self.path}: {' '.join(str(e).split())}") from e
    return wrapper


class FlowStore:
    """An open database. `FlowStore.open_rw(path)` creates it (mode 0600) when missing; `FlowStore.open_ro(path)` returns None when there
    is none (missing or empty file). `is_new` is true for a rw store whose file has no schema yet (the first run creates it)."""

    def __init__(self, path, con, version):
        self.path, self.con, self.version = str(path), con, version
        self.in_txn = False

    # ---- opening --------------------------------------------------------------------------------------------------------------
    @classmethod
    def _connect(cls, path, uri):
        try:
            con = sqlite3.connect(uri, uri=True, timeout=BUSY_TIMEOUT, isolation_level=None)
        except CAUGHT as e:
            raise StoreError(f"database {path}: {' '.join(str(e).split())}") from e
        return con

    @classmethod
    def _open(cls, path, mode):
        path = Path(path)
        uri = "file:" + urllib.parse.quote(str(path.resolve() if mode == "ro" else path.absolute())) + f"?mode={mode}"
        con = cls._connect(path, uri)
        try:
            con.execute(f"PRAGMA busy_timeout = {int(BUSY_TIMEOUT * 1000)}")
            version = con.execute("PRAGMA user_version").fetchone()[0]
            tables = {r[0] for r in con.execute("SELECT name FROM sqlite_master WHERE type = 'table'")}
        except CAUGHT as e:  # `file is not a database`, `database is locked`, a read error
            con.close()
            raise StoreError(f"database {path}: {' '.join(str(e).split())}") from e
        store = cls(path, con, version)
        try:
            if version == 0 and not tables:
                return store  # an empty file: no schema yet
            if version == 0:
                raise StoreError(f"database {path}: not a flow database (a schema with no version)")
            if version != VERSION:
                raise StoreError(f"database {path}: schema version {version}, this code knows only version {VERSION}; not touched")
            missing = [t for t in TABLES if t not in tables]
            if missing:
                raise StoreError(f"database {path}: schema version {version} but table {', '.join(missing)} is missing; not touched")
        except StoreError:
            con.close()
            raise
        return store

    @classmethod
    def open_rw(cls, path):
        """Open for writing; a missing file is created with mode 0600 (empty: the first run's transaction creates the schema)."""
        p = Path(path)
        try:
            os.close(os.open(str(p), os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600))
        except FileExistsError:
            pass
        except OSError as e:
            raise StoreError(f"database {path}: cannot create: {e.strerror or e}") from e
        return cls._open(p, "rw")

    @classmethod
    def open_ro(cls, path):
        """Open read-only; None when there is no database (no file, or an empty one)."""
        p = Path(path)
        try:
            if not p.exists():
                return None
        except OSError as e:
            raise StoreError(f"database {path}: {e.strerror or e}") from e
        store = cls._open(p, "ro")
        if store.is_new:
            store.close()
            return None
        return store

    @property
    def is_new(self):
        return self.version == 0

    def close(self):
        try:
            self.con.close()
        except sqlite3.Error:
            pass

    # ---- transaction ----------------------------------------------------------------------------------------------------------
    def _rollback_quiet(self):
        if self.in_txn:
            self.in_txn = False
            try:
                self.con.execute("ROLLBACK")
            except sqlite3.Error:
                pass

    @_guard
    def _begin(self):
        self.con.execute("BEGIN IMMEDIATE")
        self.in_txn = True

    @_guard
    def _commit(self):
        self.con.execute("COMMIT")
        self.in_txn = False

    @contextlib.contextmanager
    def transaction(self):
        """One write transaction: BEGIN IMMEDIATE, the body, COMMIT. Any exception from the body (also KeyboardInterrupt) rolls back and
        propagates; so does a failing commit. Leaving the file unwritten is a rollback: sqlite's own journal covers a killed process."""
        self._begin()
        try:
            yield self
        except BaseException:
            self._rollback_quiet()
            raise
        self._commit()

    # ---- the run --------------------------------------------------------------------------------------------------------------
    @_guard
    def stage_run(self, now, window_hours, figures_json, metrics, alerts, planner, history_full_days, old=None):
        """Inside `transaction()`: create the schema if the file has none (and import `old`, see `import_old`), decide the alerts through
        `planner(in_force)` -> (new, kinds), record the run, its metrics, the alert changes and thin the history. Returns (new, imported)."""
        con = self.con
        imported = False
        if con.execute("PRAGMA user_version").fetchone()[0] == 0:  # re-read under the lock: another run may have created it meanwhile
            if con.execute("SELECT count(*) FROM sqlite_master").fetchone()[0]:
                raise StoreError(f"database {self.path}: not a flow database (a schema with no version)")
            for stmt in SCHEMA:
                con.execute(stmt)
            con.execute(f"PRAGMA user_version = {VERSION}")
            self.version = VERSION
            if old:
                self._import_old(old)
                imported = True
        in_force = {(k, s): last for k, s, last in con.execute("SELECT key, subject, last_reported FROM alert_episodes WHERE cleared IS NULL")}
        new, kinds = planner(in_force)
        current = set()
        for (k, s, t) in alerts:
            if (k, s) in current:
                continue
            current.add((k, s))
            kind = kinds[(k, s)]
            if kind == "new":
                con.execute("INSERT INTO alert_episodes (key, subject, text, first_seen, last_reported) VALUES (?, ?, ?, ?, ?)", (k, s, t, now, now))
                con.execute("INSERT INTO alert_events (time, key, subject, kind, text) VALUES (?, ?, ?, 'new', ?)", (now, k, s, t))
            elif kind == "repeat":
                con.execute("UPDATE alert_episodes SET text = ?, last_reported = ? WHERE key = ? AND subject = ? AND cleared IS NULL", (t, now, k, s))
                con.execute("INSERT INTO alert_events (time, key, subject, kind, text) VALUES (?, ?, ?, 'repeat', ?)", (now, k, s, t))
            else:
                con.execute("UPDATE alert_episodes SET text = ? WHERE key = ? AND subject = ? AND cleared IS NULL", (t, k, s))
        for k, s, t in con.execute("SELECT key, subject, text FROM alert_episodes WHERE cleared IS NULL").fetchall():
            if (k, s) not in current:
                con.execute("UPDATE alert_episodes SET cleared = ? WHERE key = ? AND subject = ? AND cleared IS NULL", (now, k, s))
                con.execute("INSERT INTO alert_events (time, key, subject, kind, text) VALUES (?, ?, ?, 'cleared', ?)", (now, k, s, t))
        run_id = con.execute("INSERT INTO runs (time, window_hours, figures) VALUES (?, ?, ?)", (now, window_hours, figures_json)).lastrowid
        con.executemany("INSERT INTO metrics (run_id, time, key, value) VALUES (?, ?, ?, ?)",
                        [(run_id, now, k, v) for k, v in metrics.items()])
        self._thin(now, history_full_days)
        return new, imported

    def _import_old(self, old):
        """The first run on the old files: `old` = {"alerts": {"KEY SUBJECT": last reported epoch}, "events": [(time, key, subject, text)]}.
        Episodes in force keep their last-reported times (nothing is reported twice); the log's lines become `new` events."""
        con = self.con
        last_text = {}
        for (t, k, s, text) in old["events"]:
            con.execute("INSERT INTO alert_events (time, key, subject, kind, text) VALUES (?, ?, ?, 'new', ?)", (t, k, s, text))
            last_text[(k, s)] = text
        for key_subject, last in old["alerts"].items():
            k, _, s = key_subject.partition(" ")
            if not k or not s:
                continue
            con.execute("INSERT INTO alert_episodes (key, subject, text, first_seen, last_reported) VALUES (?, ?, ?, ?, ?)",
                        (k, s, last_text.get((k, s), ""), last, last))

    def _thin(self, now, history_full_days):
        """At most once a local day: runs older than history_full_days keep only the last run of each local day (with its metrics)."""
        con = self.con
        today = local_day(now)
        row = con.execute("SELECT value FROM meta WHERE key = 'thinned_day'").fetchone()
        if row and row[0] == today:
            return
        cutoff = now - history_full_days * DAY
        keep = {}
        olds = con.execute("SELECT id, time FROM runs WHERE time < ? ORDER BY time, id", (cutoff,)).fetchall()
        for rid, t in olds:
            keep[local_day(t)] = rid  # the last run of each day wins
        keep_ids = set(keep.values())
        drop = [(rid,) for rid, _ in olds if rid not in keep_ids]
        con.executemany("DELETE FROM metrics WHERE run_id = ?", drop)
        con.executemany("DELETE FROM runs WHERE id = ?", drop)
        con.execute("INSERT OR REPLACE INTO meta (key, value) VALUES ('thinned_day', ?)", (today,))

    # ---- reading --------------------------------------------------------------------------------------------------------------
    @_guard
    def in_force(self):
        """{(key, subject): last reported epoch} of the alert episodes that are not cleared."""
        if self.is_new:
            return {}
        return {(k, s): last for k, s, last in self.con.execute("SELECT key, subject, last_reported FROM alert_episodes WHERE cleared IS NULL")}

    @_guard
    def episodes_in_force(self):
        if self.is_new:
            return []
        return [dict(key=k, subject=s, text=t, first_seen=f, last_reported=lr) for k, s, t, f, lr in self.con.execute(
            "SELECT key, subject, text, first_seen, last_reported FROM alert_episodes WHERE cleared IS NULL ORDER BY first_seen, id")]

    @_guard
    def latest_run(self):
        """(time, window_hours, figures text, [(key, subject)] of the alerts reported at that run) or None."""
        if self.is_new:
            return None
        r = self.con.execute("SELECT time, window_hours, figures FROM runs ORDER BY time DESC, id DESC LIMIT 1").fetchone()
        if r is None:
            return None
        reported = [(k, s) for k, s in self.con.execute(
            "SELECT key, subject FROM alert_events WHERE time = ? AND kind IN ('new', 'repeat') ORDER BY id", (r[0],))]
        return r[0], r[1], r[2], reported

    @_guard
    def history(self, key, since=None):
        if self.is_new:
            return []
        return self.con.execute("SELECT time, value FROM metrics WHERE key = ? AND time >= ? ORDER BY time, run_id",
                                (key, -1e300 if since is None else since)).fetchall()

    @_guard
    def known_keys(self):
        if self.is_new:
            return []
        return [r[0] for r in self.con.execute("SELECT DISTINCT key FROM metrics ORDER BY key")]

    @_guard
    def alert_events(self, since=None):
        if self.is_new:
            return []
        return self.con.execute("SELECT time, key, subject, kind, text FROM alert_events WHERE time >= ? ORDER BY time, id",
                                (-1e300 if since is None else since,)).fetchall()

    @_guard
    def runs_with(self, keys, since):
        """[(run time, {key: value})] for every run since SINCE, oldest first; a run without a key just lacks it in its dict."""
        if self.is_new:
            return []
        runs = {}
        order = []
        for rid, t in self.con.execute("SELECT id, time FROM runs WHERE time >= ? ORDER BY time, id", (since,)):
            runs[rid] = {}
            order.append((t, rid))
        marks = ",".join("?" * len(keys))
        for rid, k, v in self.con.execute(f"SELECT run_id, key, value FROM metrics WHERE time >= ? AND key IN ({marks})", (since, *keys)):
            if rid in runs:
                runs[rid][k] = v
        return [(t, runs[rid]) for t, rid in order]

    @_guard
    def counts(self):
        """Row count per table (the hand run reports them)."""
        if self.is_new:
            return {t: 0 for t in TABLES}
        return {t: self.con.execute(f"SELECT count(*) FROM {t}").fetchone()[0] for t in TABLES}


# ---------------------------------------------------------------------------------------------------------------------------------
# The old files (flow-state.json, flow-alerts.log): parsed for the one-time import; never an error
# ---------------------------------------------------------------------------------------------------------------------------------

def storable(text):
    """True when `text` is a str that SQLite can store and a file can hold as UTF-8: no lone surrogate, no NUL."""
    if not isinstance(text, str) or "\x00" in text:
        return False
    try:
        text.encode("utf-8")
    except UnicodeEncodeError:
        return False
    return True


def safe_text(text):
    """Text that can always be stored and written, and an injective escape: two different inputs never give the same output.
    Every backslash is doubled (`\\` becomes `\\\\`), then a character UTF-8 cannot encode (a lone surrogate, from a JSON `\\ud800`) becomes its
    backslash escape (`\\ud800`, six ASCII characters) and a NUL becomes the four characters `\\x00`. After a backslash the next character
    is therefore always `\\`, `u` or `x`, so one output decodes to one input. Apply it once only (a second pass would double again)."""
    out = []
    for ch in text:
        if ch == "\\":
            out.append("\\\\")
        elif ch == "\x00":
            out.append("\\x00")
        elif "\ud800" <= ch <= "\udfff":
            out.append("\\u%04x" % ord(ch))
        else:
            out.append(ch)
    return "".join(out)


def safe_data(v):
    """`v` (nested dicts, lists and tuples of plain data) with `safe_text` applied to every string, dict keys included."""
    if isinstance(v, str):
        return safe_text(v)
    if isinstance(v, dict):
        return {safe_text(k) if isinstance(k, str) else k: safe_data(x) for k, x in v.items()}
    if isinstance(v, list):
        return [safe_data(x) for x in v]
    if isinstance(v, tuple):
        return tuple(safe_data(x) for x in v)
    return v


LOG_RE = re.compile(r"^(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d) ALERT (\S+) (\S+): (.*)$")


def parse_old_log(text):
    """([(epoch, key, subject, text)], number of non-empty lines skipped). A line that cannot be stored (a NUL), one that does not match the log's line form
    and one whose stamp is no time is skipped."""
    events, skipped = [], 0
    for line in text.splitlines():
        if not line.strip():
            continue
        m = LOG_RE.match(line) if storable(line) else None
        ts = None
        if m:
            try:
                ts = time.mktime(time.strptime(m.group(1), "%Y-%m-%d %H:%M:%S"))
            except (ValueError, OverflowError, OSError):
                ts = None
        if ts is None:
            skipped += 1
            continue
        events.append((ts, m.group(2), m.group(3), m.group(4)))
    return events, skipped

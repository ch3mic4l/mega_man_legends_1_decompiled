"""tools/flowstore.py: the flow report's SQLite database (task flowdb1, 2026-11-17). The only code that touches `sqlite3`.

One file, ORCH/flow.db, holds the runs of tools/flowreport.py, every numeric figure of each run under a dotted key, the alert episodes
(what `flow-state.json` held) and the alert events (what `flow-alerts.log` held). Every `sqlite3.Error`, `OSError` and `ValueError` /
`OverflowError` (a lone surrogate, a number SQLite cannot hold) a method can meet is one `StoreError`, which flowreport reports as
`flowreport: error: ...` and exit 2. Docs: tools/orch/README.md "Flow report".

Schema version 2 (`PRAGMA user_version`): meta, runs, metrics, alert_episodes, alert_events (version 1) and retro_log, retro_classes (added by
task flowdb2: the orchestrator's retro log and the daily class tally). A writer upgrades a version-1 file in one transaction (new tables only,
the version set last; `ensure_schema`); a reader of version 1 still reads everything version 1 holds and gets one error line from a command that
needs the new tables (`require_v2`). A version above 2 is an error and the file is never rewritten. Journal mode is SQLite's default (not WAL), so
a reader needs no write access."""
import contextlib
import difflib
import functools
import os
import re
import sqlite3
import time
import urllib.parse
from pathlib import Path

VERSION = 2
BUSY_TIMEOUT = 30.0  # seconds; a test replaces it with a short one
TABLES_V1 = ("meta", "runs", "metrics", "alert_episodes", "alert_events")
TABLES = TABLES_V1 + ("retro_log", "retro_classes")
DAY = 86400.0
DB_NAME = "flow.db"
RETRO_KINDS = ("applied", "declined", "reverted", "alert", "note")
CLASS_NAMES = ("docs", "lint", "rule", "code", "process")

SCHEMA_V1 = (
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
# Added by version 2. `retro_date` is the date of the retro the line is about (YYYY-MM-DD); `proposal` is NULL exactly for alert and note.
SCHEMA_V2 = (
    "CREATE TABLE retro_log (id INTEGER PRIMARY KEY, time REAL NOT NULL, retro_date TEXT NOT NULL,"
    " kind TEXT NOT NULL CHECK (kind IN ('applied', 'declined', 'reverted', 'alert', 'note')), proposal INTEGER,"
    " tier TEXT NOT NULL CHECK (tier IN ('', 'A', 'B')), metric TEXT NOT NULL, task TEXT NOT NULL, text TEXT NOT NULL,"
    " CHECK ((kind IN ('alert', 'note')) = (proposal IS NULL)))",
    "CREATE INDEX retro_log_time ON retro_log (time)",
    "CREATE TABLE retro_classes (day TEXT PRIMARY KEY, docs INTEGER NOT NULL, lint INTEGER NOT NULL, rule INTEGER NOT NULL,"
    " code INTEGER NOT NULL, process INTEGER NOT NULL)",
)
SCHEMA = SCHEMA_V1 + SCHEMA_V2
CAUGHT = (sqlite3.Error, OSError, ValueError, OverflowError)


class StoreError(Exception):
    """Anything the database, its file or its directory did wrong (exit 2, one line)."""


def local_day(ts):
    return time.strftime("%Y-%m-%d", time.localtime(ts))


def fmt_value(v):
    return str(int(v)) if v == int(v) and abs(v) < 1e15 else repr(v)


def unknown_key_message(key, known):
    """The one line for a metric key the database has never seen: the nearest known keys, or where the keys are listed."""
    near = difflib.get_close_matches(key, known, n=6, cutoff=0.5)
    return f"unknown metric key {key!r}; " + ("nearest known keys: " + ", ".join(near) if near
                                              else "no known key resembles it (see tools/orch/README.md \"Flow report\")")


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
            if version not in (1, VERSION):
                raise StoreError(f"database {path}: schema version {version}, this code knows only versions 1 and {VERSION}; not touched")
            missing = [t for t in (TABLES_V1 if version == 1 else TABLES) if t not in tables]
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

    @classmethod
    def open_existing_rw(cls, path):
        """Open for writing a database that a run of tools/flowreport.py has already made; never creates one (it would pre-empt the import
        of the old files). A missing or empty file is a StoreError."""
        p = Path(path)
        none = StoreError(f"database {path} does not exist or is empty: no run recorded yet")
        try:
            size = p.stat().st_size
        except FileNotFoundError:
            raise none
        except OSError as e:
            raise StoreError(f"database {path}: {e.strerror or e}") from e
        if not size:
            raise none
        store = cls._open(p, "rw")
        if store.is_new:
            store.close()
            raise none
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
        if self.ensure_schema() and old:  # a file with no schema yet: the first run imports the old files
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

    @_guard
    def ensure_schema(self):
        """Inside `transaction()`: make the schema current under the write lock and return True when this call created it from an empty file.
        The version is re-read here (another run may have created or upgraded the file since it was opened). Version 1 gets the version-2
        tables and then the new version number, in this one transaction: a failure rolls back and leaves version 1 as it was."""
        con = self.con
        version = con.execute("PRAGMA user_version").fetchone()[0]
        if version == 0:
            if con.execute("SELECT count(*) FROM sqlite_master").fetchone()[0]:
                raise StoreError(f"database {self.path}: not a flow database (a schema with no version)")
            for stmt in SCHEMA:
                con.execute(stmt)
            con.execute(f"PRAGMA user_version = {VERSION}")
            self.version = VERSION
            return True
        if version == 1:
            for stmt in SCHEMA_V2:
                con.execute(stmt)
            con.execute(f"PRAGMA user_version = {VERSION}")  # last
            self.version = VERSION
            return False
        if version != VERSION:
            raise StoreError(f"database {self.path}: schema version {version}, this code knows only versions 1 and {VERSION}; not touched")
        self.version = version
        return False

    def require_v2(self):
        """A command that needs the version-2 tables on a version-1 file: one line, nothing is changed."""
        if self.version < 2:
            raise StoreError(f"database {self.path} is schema version 1; a writing run (tools/flowreport.py) upgrades it")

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
        return {t: self.con.execute(f"SELECT count(*) FROM {t}").fetchone()[0] for t in (TABLES_V1 if self.version < 2 else TABLES)}

    # ---- the retro's records (version 2) ----------------------------------------------------------------------------------------
    @_guard
    def meta_get(self, key):
        row = self.con.execute("SELECT value FROM meta WHERE key = ?", (key,)).fetchone()
        return row[0] if row else None

    @_guard
    def meta_set(self, key, value):
        self.con.execute("INSERT OR REPLACE INTO meta (key, value) VALUES (?, ?)", (key, value))

    @_guard
    def add_retro_row(self, now, day, kind, proposal, tier, metric, task, text):
        """Inside `transaction()`. `proposal` is None for alert and note; `tier`, `metric` and `task` are '' when there is none; the text is
        already `safe_text`."""
        self.con.execute("INSERT INTO retro_log (time, retro_date, kind, proposal, tier, metric, task, text) VALUES (?, ?, ?, ?, ?, ?, ?, ?)",
                         (now, day, kind, proposal, tier, metric, task, text))

    @_guard
    def import_notes(self, lines, mtime):
        """Inside `transaction()`: the old retro-log.md's lines (already `safe_text`) as `note` rows stamped with the file's time, and the
        meta row that says it was done (so a rename that failed cannot make the next run import it twice)."""
        day = local_day(mtime)
        self.con.executemany("INSERT INTO retro_log (time, retro_date, kind, proposal, tier, metric, task, text) VALUES (?, ?, 'note', NULL, '', '', '', ?)",
                             [(mtime, day, ln) for ln in lines])
        self.meta_set("retro_log_imported", "1")

    @_guard
    def retro_rows(self, since=None, kind=None):
        """[(time, retro_date, kind, proposal or None, tier, metric, task, text)] oldest first."""
        self.require_v2()
        sql = "SELECT time, retro_date, kind, proposal, tier, metric, task, text FROM retro_log WHERE time >= ?"
        args = [-1e300 if since is None else since]
        if kind is not None:
            sql += " AND kind = ?"
            args.append(kind)
        return self.con.execute(sql + " ORDER BY time, id", args).fetchall()

    @_guard
    def applied_figures(self, first_day, before_day):
        """For each `applied` row whose retro date is in [first_day, before_day) (YYYY-MM-DD) without a later `reverted` row for the
        same retro date and proposal number, oldest first: ([(retro_date, proposal, text, metric, value in the last run before the
        row's time, value in the newest run)], taken_back). A value is None when that run has no such key or there is no such run."""
        self.require_v2()
        con = self.con
        newest = con.execute("SELECT id FROM runs ORDER BY time DESC, id DESC LIMIT 1").fetchone()
        out = []
        taken_back = 0
        for row_id, t, day, proposal, metric, text in con.execute(
                "SELECT id, time, retro_date, proposal, metric, text FROM retro_log WHERE kind = 'applied' AND retro_date >= ? AND retro_date < ?"
                " ORDER BY retro_date, proposal, id", (first_day, before_day)).fetchall():
            if con.execute(
                    "SELECT 1 FROM retro_log WHERE kind = 'reverted' AND retro_date = ? AND proposal = ?"
                    " AND (time > ? OR (time = ? AND id > ?)) LIMIT 1",
                    (day, proposal, t, t, row_id)).fetchone():
                taken_back += 1
                continue
            before = now = None
            if metric:
                prior = con.execute("SELECT id FROM runs WHERE time < ? ORDER BY time DESC, id DESC LIMIT 1", (t,)).fetchone()
                for run, slot in ((prior, "before"), (newest, "now")):
                    if run:
                        r = con.execute("SELECT value FROM metrics WHERE run_id = ? AND key = ?", (run[0], metric)).fetchone()
                        if r:
                            if slot == "before":
                                before = r[0]
                            else:
                                now = r[0]
            out.append((day, proposal, text, metric, before, now))
        return out, taken_back

    @_guard
    def store_classes(self, day, counts):
        """Inside `transaction()`: insert or replace the class tally of one retro date; COUNTS in CLASS_NAMES order."""
        self.con.execute("INSERT OR REPLACE INTO retro_classes (day, docs, lint, rule, code, process) VALUES (?, ?, ?, ?, ?, ?)", (day, *counts))

    @_guard
    def classes_rows(self, days):
        """{day: counts tuple} for those of DAYS that have a row."""
        self.require_v2()
        marks = ",".join("?" * len(days))
        return {d: tuple(c) for d, *c in self.con.execute(
            f"SELECT day, docs, lint, rule, code, process FROM retro_classes WHERE day IN ({marks})", tuple(days))}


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

"""Tests for tools/orch/staleset.py: the record of what servbot-dispatch loaded, and today's settings against it. Real files, real time stamps
and the real wake loop poll; only systemd's answer (and Servbot and Herdr) is made up."""
import json
import os
from pathlib import Path
import random
import shutil
import subprocess
import sys
import time

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import orch_wake as ow  # noqa: E402
from orch import staleset as ss  # noqa: E402

BASE = "overlay: local/o.yaml\nreview_lint: {command: [a]}\npanes: {p: {model: x}, q: {model: y}}\npre_review: {command: [c]}\n"
OVER = "panes: {p: {model: z}}\n"


class World:
    """A checkout and a service on real files with real time stamps. A ctime cannot be set, so the starts move: a plain start is given a time after
    every change so far; with `fine` (the fixture) it is this very moment, to the fraction of a second, and what follows is after it."""
    fine = False

    def __init__(self, tmp):
        self.root = tmp / "repo"
        (self.root / "config/local").mkdir(parents=True)
        (self.root / ".team/orch").mkdir(parents=True)
        (self.root / ".git").mkdir()
        self.config, self.overlay = self.root / ss.CONFIG, self.root / "config/local/o.yaml"
        self.config.write_text(BASE)
        self.overlay.write_text(OVER)
        self.record = self.root / ss.RECORD
        self.n = 0
        self.start()

    def start(self):
        self.n += 1
        if self.fine:
            time.sleep(0.06)
        self.t0 = time.time() if self.fine else int(time.time()) + 10
        self.answer = {"LoadState": "loaded", "ActiveState": "active", "SubState": "running", "InvocationID": f"{self.n:032x}",
                       "ExecMainStartTimestamp": f"@{self.t0}"}
        return self

    def run(self, argv):
        assert argv[:4] == ["systemctl", "--user", "show", ss.UNIT]
        return subprocess.CompletedProcess(argv, 0, "".join(f"{k}={v}\n" for k, v in self.answer.items()), "")

    def look(self, after=5, **kw):
        return ss.check(self.root, self.t0 + after, **{"run": self.run, **kw})


@pytest.fixture
def w(tmp_path):
    return World(tmp_path)


@pytest.fixture
def fine(monkeypatch):
    """Starts to the fraction of a second (systemd gives whole ones), so a test need not sleep for seconds between an edit and a start."""
    monkeypatch.setattr(World, "fine", True)
    monkeypatch.setattr(ss, "SLACK_S", 0.02)
    whole = ss.service

    def service(run):
        got = run(["systemctl", "--user", "show", ss.UNIT]).stdout
        at = float(got.split("ExecMainStartTimestamp=@")[1])
        return whole(lambda a: subprocess.CompletedProcess(a, 0, got.replace(f"@{at}", f"@{int(at)}"), ""))[0], at
    monkeypatch.setattr(ss, "service", service)


def status(r):
    assert (r.line is None) == (r.status in ("same", "stopped")) and (r.line is None or "\n" not in r.line)
    return r.status


# ---- the record
def test_first_poll_records_and_later_polls_compare(w):
    assert status(w.look()) == "same"
    rec = json.loads(w.record.read_text())
    assert rec["instance"] == f"{1:032x}" and rec["settings"]["panes"] == {"p": {"model": "z"}, "q": {"model": "y"}}
    assert status(w.look(after=90000)) == "same"                    # the record holds however old the start is


def test_a_service_already_running_is_unknown_and_not_recorded(w):
    r = w.look(after=ss.WINDOW_S + 1)
    assert status(r) == "unknown" and "restart it" in r.line and not w.record.exists()
    assert status(w.look(after=ss.WINDOW_S)) == "same"               # the last second that counts
    w.record.unlink()
    assert status(w.look(after=-1)) == "unknown"                     # a start in the future


def test_a_dry_run_writes_nothing(w):
    assert status(w.look(save=False)) == "same" and not w.record.exists()


EDITS = {
    "tracked": lambda w: w.config.write_text(BASE.replace("[a]", "[b]")),
    "overlay": lambda w: w.overlay.write_text("panes: {p: {model: k}}\n"),
    "overlay-deleted": lambda w: w.overlay.unlink(),
    "overlay-directory-deleted": lambda w: shutil.rmtree(w.overlay.parent),
    "fast-forward": lambda w: replace(w.config, BASE.replace("[a]", "[b]"), 1_000_000_000),      # an old mtime, as an old commit's file
    "overlay-swapped-old-mtime": lambda w: replace(w.overlay, "{}\n", 1_000_000_000),
    "directory-swapped": lambda w: swap_dir(w),
    "same-text": lambda w: w.config.write_text(BASE),
    "comment": lambda w: w.config.write_text(BASE + "# c\n"),
}


def replace(path, text, mtime):
    new = path.with_name("incoming")
    new.write_text(text)
    os.utime(new, (mtime, mtime))
    os.replace(new, path)


def swap_dir(w):
    other = w.root / "config/other"
    other.mkdir()
    (other / "o.yaml").write_text("panes: {p: {model: other}}\n")
    w.overlay.parent.rename(w.root / "config/was")
    other.rename(w.overlay.parent)


@pytest.mark.parametrize("name", EDITS)
def test_an_edit_after_the_record_is_the_same_comparison(w, name):
    assert status(w.look()) == "same"
    EDITS[name](w)
    r = w.look(after=600)
    if name in ("same-text", "comment"):
        assert status(r) == "same"
    else:
        key = "review_lint" if name in ("tracked", "fast-forward") else "panes"
        assert status(r) == "changed" and f": {key}: restart" in r.line


@pytest.mark.parametrize("name", EDITS)
def test_an_edit_between_the_start_and_the_first_poll_is_never_recorded(fine, w, name):
    w.start()
    assert status(w.look(save=False)) == "same"                    # nothing changed since: it would be recorded
    EDITS[name](w)
    r = w.look()
    assert status(r) == "unknown" and "changed at its start or since" in r.line and not w.record.exists()


@pytest.mark.parametrize("name", [n for n in EDITS if n not in ("same-text", "comment")])
def test_a_restored_edit_is_unknown_before_the_record_and_same_after_it(fine, w, name):
    """A dirty start: the service read the edit, the files are back when we look."""
    keep = w.root.parent / "keep"
    shutil.copytree(w.root / "config", keep)

    def restore():
        shutil.rmtree(w.root / "config")
        shutil.copytree(keep, w.root / "config")
    EDITS[name](w)
    w.start()
    assert status(w.look(save=False)) == "same"
    restore()
    assert status(w.look()) == "unknown"
    w.start()
    assert status(w.look()) == "same"
    EDITS[name](w)
    assert status(w.look(after=60)) == "changed"
    restore()
    assert status(w.look(after=120)) == "same"


@pytest.mark.parametrize("which", ["file-link", "directory-link", "config-link", "link-to-a-link"])
def test_a_retargeted_link(fine, w, which, tmp_path):
    far = tmp_path / "far"
    for d, text in (("a", OVER), ("b", "panes: {p: {model: b}}\n")):
        (far / d).mkdir(parents=True)
        (far / d / "o.yaml").write_text(text)
        (far / d / "c.yaml").write_text(BASE.replace("[a]", f"[{d}]"))
    shutil.rmtree(w.overlay.parent)
    link = {"file-link": w.overlay, "directory-link": w.overlay.parent, "config-link": w.config, "link-to-a-link": far / "mid"}[which]
    leaf = {"file-link": "o.yaml", "directory-link": "", "config-link": "c.yaml", "link-to-a-link": "o.yaml"}[which]

    def point(d):
        link.unlink(missing_ok=True)
        link.symlink_to(os.path.relpath(far / d / leaf, link.parent) if which == "file-link" else far / d / leaf)
    if which in ("file-link", "link-to-a-link"):
        w.overlay.parent.mkdir()
    if which == "link-to-a-link":
        w.overlay.symlink_to(link)
    point("a")
    w.start()
    assert status(w.look()) == "same"
    point("b")
    assert status(w.look(after=60)) == "changed"
    point("a")
    assert status(w.look(after=60)) == "same"
    w.start()
    point("b")                                                     # an older file behind a new link
    assert status(w.look()) == "unknown"
    w.start()
    assert status(w.look(save=False)) == "same"
    os.utime(far / "b" / (leaf or "o.yaml"))                       # a file changed behind an old link
    r = w.look()
    assert status(r) == "unknown" and str(far / "b") in r.line


def test_a_retargeted_link_in_the_checkouts_own_directory(fine, w):
    """That directory's own time stamps do not count (any file made in it moves them), so only the link itself tells."""
    shutil.copytree(w.root / "config", w.root / "other")
    (w.root / "other/servbot.yaml").write_text(BASE.replace("[a]", "[b]"))
    (w.root / "config").rename(w.root / "first")
    link = w.root / "config"
    link.symlink_to("first")
    w.start()
    assert status(w.look(save=False)) == "same"
    link.unlink()
    link.symlink_to("other")
    r = w.look()
    assert status(r) == "unknown" and f"{link} changed at its start or since" in r.line and not w.record.exists()


def test_whole_seconds_as_systemd_gives_them(w):
    time.sleep(2.1)
    w.answer["ExecMainStartTimestamp"], w.t0 = f"@{int(time.time())}", int(time.time())
    assert status(w.look(save=False)) == "same"
    os.utime(w.overlay)
    assert status(w.look()) == "unknown"


def test_new_files_beside_the_checkouts_own_directories_do_not_count(w):
    old = time.time() - 5
    above = {w.root, *w.root.parents}
    (w.root / "HANDOFF.md").write_text("x")
    for p in (w.config, w.overlay):                                # everything here is new: only names below the checkout may be reported
        hit = ss.changed_since(p, old, above)
        assert hit == w.root / "config"
    assert ss.changed_since(w.root / "gone.yaml", old, above) == w.root      # a missing name: its directory counts


def test_only_settings_held_from_the_start_are_compared(w):
    assert status(w.look()) == "same"
    w.config.write_text(BASE.replace("[c]", "[d]") + "".join(f"{k}: [1]\n" for k in sorted(ss.NOT_HELD - {"pre_review"})))
    assert status(w.look(after=60)) == "same"
    w.config.write_text(BASE + "brand_new: 1\n")                   # a key this tool does not know is compared
    assert ": brand_new: restart" in w.look(after=60).line
    for text in (BASE.replace("p: {model: x}, q: {model: y}", "q: {model: y}, p: {model: x}"),      # the dispatcher goes through panes in order
                 BASE + "tips: 1\n", BASE + "tips: true\n", BASE + "tips: 1.0\n", BASE + "tips: null\n"):
        w.config.write_text(text)
        assert status(w.look(after=60)) == "changed", text


def test_values_that_python_calls_equal_are_different(w):
    seen = []
    for v in ("1", "true", "1.0", "'1'", "null"):
        w.config.write_text(BASE + f"tips: {v}\n")
        w.start()
        assert status(w.look()) == "same"
        for u in ("1", "true", "1.0", "'1'", "null"):
            w.config.write_text(BASE + f"tips: {u}\n")
            seen.append((u == v, w.look(after=60).status))
    assert set(seen) == {(True, "same"), (False, "changed")}


# ---- the record file
def broken(w, how):
    rec = json.loads(w.record.read_text())
    if how == "missing":
        return w.record.unlink()
    if how == "directory":
        w.record.unlink()
        return w.record.mkdir()
    if how == "half":
        return w.record.write_text(w.record.read_text()[:-20])
    if how == "bytes":
        return w.record.write_bytes(b"\xff\xfe\x00")
    if how in ("[]", "{}", "null", ""):
        return w.record.write_text(how)
    if how == "edited":
        rec["settings"]["review_lint"] = {"command": ["b"]}
    else:                                                          # whole, but not this start's
        rec[how] = {"start": 1}.get(how, "0" * 32)
        rec.pop("fingerprint")
        rec["fingerprint"] = ss.digest(rec)
    w.record.write_text(json.dumps(rec))


@pytest.mark.parametrize("how", ["missing", "directory", "half", "bytes", "[]", "{}", "null", "", "edited", "unit", "instance", "start", "config"])
def test_a_record_that_is_missing_damaged_or_foreign_is_unknown(w, how):
    assert status(w.look()) == "same"
    broken(w, how)
    if how == "edited":
        w.config.write_text(BASE.replace("[a]", "[b]"))            # today equals the edited record: still no `same`
    assert status(w.look(after=ss.WINDOW_S + 1)) == "unknown"


def test_a_record_that_cannot_be_written_is_unknown(w):
    shutil.rmtree(w.root / ".team")
    assert status(w.look()) == "unknown"


# ---- systemd's answer
@pytest.mark.parametrize("change,want", [
    ({"ActiveState": "inactive"}, "stopped"), ({"ActiveState": "failed"}, "stopped"), ({"ActiveState": "activating"}, "stopped"),
    ({"ActiveState": "deactivating"}, "stopped"),
    ({"ActiveState": "reloading"}, "unknown"), ({"ActiveState": "active", "SubState": "exited"}, "unknown"), ({"ActiveState": ""}, "unknown"),
    ({"LoadState": "not-found", "ActiveState": "inactive"}, "unknown"), ({"LoadState": "masked"}, "unknown"),
    ({"InvocationID": ""}, "unknown"), ({"InvocationID": "xyz"}, "unknown"), ({"ExecMainStartTimestamp": ""}, "unknown"),
    ({"ExecMainStartTimestamp": "Wed 2026-12-23 03:39:52 PST"}, "unknown"), ({"ExecMainStartTimestamp": "@0"}, "unknown"),
    ({"Extra": "1"}, "unknown"), ({"SubState": None}, "unknown"),
])
def test_every_state_of_the_service(w, change, want):
    w.look()
    w.answer = {k: v for k, v in {**w.answer, **change}.items() if v is not None}
    assert status(w.look()) == want


def test_a_failed_systemctl_is_unknown(w):
    w.look()

    def raises(e):
        def run(argv):
            raise e
        return run
    for run in (lambda a: subprocess.CompletedProcess(a, 1, w.run(a).stdout, ""), lambda a: subprocess.CompletedProcess(a, 0, "", ""),
                lambda a: subprocess.CompletedProcess(a, 0, w.run(a).stdout + "ActiveState=inactive\n", ""),
                raises(FileNotFoundError("systemctl")), raises(subprocess.TimeoutExpired("systemctl", 15))):
        assert status(w.look(run=run)) == "unknown"


# ---- strange settings files, through the real poll of the wake loop
REFUSED = {
    "integer-key": "review_lint: {command: [a], 1: stray}\n", "null-key": "~: 1\n", "boolean-key": "yes: 1\n", "date-key": "2026-01-01: 1\n",
    "tuple-key": "? [a, b]\n: 1\n", "date": "a: 2026-01-01\n", "time": "a: 2026-01-01 10:00:00\n", "nan": "a: .nan\n", "inf": "a: -.inf\n",
    "bytes": "a: !!binary aGk=\n", "set": "a: !!set {x, y}\n", "omap": "a: !!omap [x: 1]\n", "pairs": "a: !!pairs [x: 1]\n",
    "loop": "a: &a [*a]\n", "loop-map": "a: &a {b: *a}\n", "alias": "a: &a 1\nb: *a\n",
    "doubling": "a0: &a0 [x, x]\n" + "".join(f"a{i}: &a{i} [*a{i-1}, *a{i-1}]\n" for i in range(1, 60)),
    "doubling-merge": "a0: &a0 {x: 1}\n" + "".join(f"a{i}: &a{i} {{<<: [*a{i-1}, *a{i-1}]}}\n" for i in range(1, 60)),
    "python-tag": "a: !!python/object/apply:os.getcwd []\n", "unknown-tag": "a: !x 1\n", "two-documents": "a: 1\n---\nb: 2\n",
    "list": "[1]\n", "scalar": "x\n", "not-yaml": "a: [\n", "tab": "a:\n\t- 1\n", "deep": "a: " + "[" * 5000 + "]" * 5000 + "\n",
    "unclosed-deep": "[" * 8000, "long-integer": "a: " + "9" * 5000 + "\n", "bad-escape": 'a: "\\q"\n', "nul": "a: \0\n",
    "bad-utf8": b"a: \xff\n", "too-long": "#" * (ss.MAX_BYTES + 1), "overlay-list": "overlay: [x]\n", "overlay-nul": 'overlay: "a\\0b"\n',
    "overlay-device": "overlay: /dev/zero\n", "overlay-directory": "overlay: .\n", "overlay-user": "overlay: ~nobody-here/x\n",
}
ACCEPTED = {
    "empty": "", "comment": "# x\n", "null": "~\n", "strings": "a: 'x'\nb: \"y\"\nc: |\n  z\nd: >\n  w\n", "numbers": "a: 1\nb: -1.5\nc: 0x1f\nd: 1e3\n",
    "words": "a: true\nb: off\nc: null\nd:\n", "flow": "a: {b: [1, {c: d}]}\n", "anchor-unused": "a: &x 1\n", "merge-key-inline": "a: {<<: {b: 1}, c: 2}\n",
    "twice": "a: 1\na: 2\n", "surrogate": 'a: "\\uD800"\n', "escape": 'a: "\\e[31m\\n"\n', "unicode": "ключ: ✓\n", "overlay-null": "overlay:\n",
    "overlay-missing": "overlay: none.yaml\n", "document-marks": "---\na: 1\n...\n",
}


class Shell(ow.Shell):
    """The real check_settings with a made-up systemd; no Servbot, no Herdr."""

    def __init__(self, w):
        self.w = w

    def check_settings(self, root, now, save):
        return ss.check(root, now, save, run=self.w.run)

    def servbot_json(self, *args):
        return []

    def merge_running(self):
        return False

    automerge_running = merge_running


def watcher(w, after=5):
    clock = [w.t0 + after]
    return ow.Watcher(Shell(w), root=w.root, now=lambda: clock[0]), clock


def put(path, text):
    path.write_bytes(text if isinstance(text, bytes) else text.encode())


@pytest.mark.parametrize("name", REFUSED)
@pytest.mark.parametrize("file", ["config", "overlay"])
def test_a_shape_that_cannot_be_compared_is_one_unknown_line_and_the_loop_goes_on(w, name, file):
    loop, clock = watcher(w)
    assert loop.poll() is None and w.record.exists()
    put(getattr(w, file), REFUSED[name])
    text = loop.poll()
    if name in ("overlay-user", "overlay-nul") and file == "config":      # a path that cannot exist: no overlay, for Servbot too
        assert text.startswith("SETTINGS c")
        return
    assert text.startswith("SETTINGS could not compare servbot-dispatch: ") and "\n" not in text and text.isascii()
    clock[0] += 60
    assert loop.poll() is None                                     # once
    w.config.write_text(BASE)
    w.overlay.write_text(OVER)
    assert loop.poll() is None and w.look(after=60).status == "same"


@pytest.mark.parametrize("name", ACCEPTED)
def test_a_shape_that_can_be_compared(w, name):
    put(w.config, ACCEPTED[name])
    w.start()
    loop, clock = watcher(w)
    assert loop.poll() is None and w.record.exists()               # recorded, and equal to itself after the way through JSON
    clock[0] += 60
    assert loop.poll() is None
    put(w.config, 'k: 1\n"\\uD800\\e[2J\\n": 1\n')                 # a hostile new key: one clean line
    text = loop.poll()
    assert text.startswith("SETTINGS changed since") and text.isascii() and text.isprintable()
    text.encode("ascii")


@pytest.mark.parametrize("make", ["fifo", "fifo-overlay", "gone", "directory", "loop-link", "dangling-overlay"])
def test_a_settings_file_that_is_no_file(w, make):
    loop, _ = watcher(w)
    assert loop.poll() is None
    path = w.overlay if "overlay" in make else w.config
    path.unlink()
    if "fifo" in make:
        os.mkfifo(path)
    elif make == "directory":
        path.mkdir()
    elif make == "loop-link":
        path.symlink_to(path)
    elif make == "dangling-overlay":
        path.symlink_to("nowhere")
    text = loop.poll()
    assert text.startswith("SETTINGS changed" if make == "dangling-overlay" else "SETTINGS could not compare")      # no overlay, as Servbot reads it
    assert ("is not a file" in text) == ("fifo" in make or make == "directory")       # refused, not opened and waited for


def test_a_read_that_does_not_end_is_cut_off(w, monkeypatch):
    monkeypatch.setattr(ss, "READ_S", 0.2)
    monkeypatch.setattr(ss, "refuse_aliases", lambda p: time.sleep(30))
    t = time.time()
    assert "took over" in w.look().line and time.time() - t < 10


# ---- the wake loop
def test_no_exception_ends_the_loop(w, monkeypatch):
    loop, clock = watcher(w)
    for e in (RuntimeError("x\ny"), KeyError("k"), MemoryError(), RecursionError(), UnicodeError("\ud800")):
        monkeypatch.setattr(ss, "check", lambda *a, _e=e, **k: (_ for _ in ()).throw(_e))
        text = loop.poll()
        assert text.startswith("SETTINGS could not compare: unexpected") and "\n" not in text
        clock[0] += 60
        assert loop.poll() is None
    monkeypatch.setattr(ss, "check", lambda *a, **k: None)
    assert loop.poll().startswith("SETTINGS could not compare")


def test_one_line_per_instance_and_change(w):
    loop, clock = watcher(w)
    assert loop.poll() is None
    w.config.write_text(BASE.replace("[a]", "[b]"))
    first = loop.poll()
    assert first.startswith("SETTINGS changed since servbot-dispatch started ") and ": review_lint: restart" in first
    assert loop.poll() is None
    ok, w.answer = w.answer, {}                                    # systemd is silent for one poll: said, then neither line again
    assert loop.poll().startswith("SETTINGS could not compare")
    w.answer = ok
    assert loop.poll() is None
    assert watcher(w, after=300)[0].poll() is None                 # a new wake loop: the record and what was said are kept
    w.config.write_text(BASE.replace("[a]", "[c]"))
    assert loop.poll().startswith("SETTINGS changed")              # other values of the same key: another change
    w.config.write_text(BASE)
    assert loop.poll() is None                                     # set back: over
    w.config.write_text(BASE.replace("[a]", "[b]"))
    assert loop.poll() == first
    w.start()
    clock[0] = w.t0 + 5
    assert loop.poll() is None and loop.poll() is None             # restarted with the new settings
    w.start()
    clock[0] = w.t0 + 500                                          # restarted while nobody looked
    assert "could not compare" in loop.poll() and loop.poll() is None


@pytest.mark.parametrize("said", [None, [], "old text", [None], [1, 2], {"a": 1}])
def test_any_saved_state_of_what_was_said(w, said):
    (w.root / ".team/orch/wake-state.json").write_text(json.dumps({"settings_said": said}))
    loop, _ = watcher(w)
    assert loop.poll() is None
    w.config.write_text(BASE.replace("[a]", "[b]"))
    assert loop.poll().startswith("SETTINGS changed")


def test_the_start_is_recorded_when_the_poll_wakes_for_something_else(w):
    (w.root / ".git/MERGE_HEAD").write_text("f" * 40)
    loop, _ = watcher(w)
    assert loop.poll().startswith("MERGE OPEN") and w.record.exists()
    (w.root / ".git/MERGE_HEAD").write_text("e" * 40)
    w.config.write_text(BASE.replace("[a]", "[b]"))
    text = loop.poll().splitlines()
    assert text[0].startswith("MERGE OPEN") and any(x.startswith("SETTINGS changed") for x in text)


# ---- random sequences: `same` only while the service holds what the files give
def test_random_sequences_never_say_same_for_other_settings(fine, tmp_path):
    counts = {"same": 0, "changed": 0, "unknown": 0}
    for seed in range(60):
        rnd = random.Random(seed)
        (tmp_path / str(seed)).mkdir()
        w = World(tmp_path / str(seed))
        far = tmp_path / str(seed) / "far"
        for d in "ab":
            (far / d).mkdir(parents=True)
            (far / d / "o.yaml").write_text(f"panes: {{p: {{model: {d}}}}}\n")
        w.start()
        held, late = truth(w), 5
        for step in range(25):
            act = rnd.choice(["edit", "over", "rm", "rmdir", "link", "dirlink", "start", "start", "look", "look", "look", "gap"])
            local = w.overlay.parent
            if act == "edit":
                w.config.write_text(BASE.replace("[a]", f"[{rnd.choice('abc')}]"))
            elif act in ("over", "link"):
                if not local.exists():
                    local.mkdir()
                w.overlay.unlink(missing_ok=True)
                w.overlay.write_text(rnd.choice([OVER, "{}\n"])) if act == "over" else w.overlay.symlink_to(far / rnd.choice("ab") / "o.yaml")
            elif act == "rm":
                w.overlay.unlink(missing_ok=True)
            elif act in ("rmdir", "dirlink"):
                local.unlink() if local.is_symlink() else shutil.rmtree(local, ignore_errors=True)
                if act == "dirlink":
                    local.symlink_to(far / rnd.choice("ab"))
            elif act == "start":
                w.start()
                held, late = truth(w), 5
            elif act == "gap":
                late += rnd.choice([30, 300])
            else:
                r = w.look(after=late)
                counts[r.status] += 1
                same = held == truth(w)
                assert not (r.status == "same" and not same), (seed, step)
                assert not (r.status == "changed" and same), (seed, step)
    assert min(counts.values()) > 20, counts


def truth(w):
    """What a service starting now would hold, read without the code under test (the fixed shape of these files)."""
    lint = w.config.read_text().split("command: [")[1][0]
    over = w.overlay.read_text() if w.overlay.exists() else ""
    return lint, over.split("model: ")[1][0] if "model" in over else "x"

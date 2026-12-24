"""Tests for tools/ci_prune.sh and its call from tools/servbot_farmtest.sh (task m7-ciprune1).

Every test builds a throwaway git repo and a fake cache under tmp_path (XDG_CACHE_HOME), with real worktrees in it named like
tools/ci_local.sh's trees. The real cache, the real repo and the real disc image are never touched: the "disc image" is a file in
tmp_path that each tree's disks/us/MEGAMAN_LEGENDS.chd links to.
"""
import datetime
import os
import shutil
import subprocess
import sys
import textwrap
import time
from pathlib import Path

import pytest
import ready_clock

# These tests share the process table. Worlds committed in the same second can
# have identical SHAs and tree names, so another worker's process can protect
# this worker's tree. Keep the module on one worker with --dist loadgroup.
# This does NOT close carry 233: its original failure occurred with grouping.
pytestmark = pytest.mark.xdist_group("ci_prune")

ROOT = Path(__file__).resolve().parent.parent
GIT = ["git", "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false"]
OLD = "20200101-000000"


def run(cmd, **kw):
    kw.setdefault("capture_output", True)
    kw.setdefault("text", True)
    return subprocess.run(cmd, **kw)


class World:
    def __init__(self, tmp):
        self.tmp = tmp
        self.repo = tmp / "repo"
        (self.repo / "tools").mkdir(parents=True)
        for f in ("ci_prune.sh", "servbot_farmtest.sh", "ci_local.sh", "mml_temp.py"):
            shutil.copy(ROOT / "tools" / f, self.repo / "tools" / f)
        (self.repo / ".gitignore").write_text("disks/\n")
        run(["git", "init", "-q", str(self.repo)], check=True)
        run(GIT + ["-C", str(self.repo), "add", "-A"], check=True)
        run(GIT + ["-C", str(self.repo), "commit", "-q", "-m", "x"], check=True)
        self.sha = run(["git", "-C", str(self.repo), "rev-parse", "HEAD"], check=True).stdout.strip()
        self.cache = tmp / "xdg" / "mml-ci"
        self.cache.mkdir(parents=True)
        self.disc = tmp / "disc" / "MEGAMAN_LEGENDS.chd"
        self.disc.parent.mkdir()
        self.disc.write_text("the real disc image\n")
        self.mmltmp = tmp / "mml-tmp"  # tools/mml_temp.py (run by ci_local.sh) sweeps its root: never the real ~/.cache/mml-tmp
        self.mmltmp.mkdir()
        self.env = dict(os.environ, XDG_CACHE_HOME=str(tmp / "xdg"), MML_TMPDIR=str(self.mmltmp), TMPDIR=str(self.mmltmp))

    def tree(self, stamp=OLD, sha9=None, logs=True):
        """A ci_local.sh-style tree: a registered worktree with the disc symlink, plus its .logs directory."""
        d = self.cache / f"{sha9 or self.sha[:9]}-{stamp}"
        run(GIT + ["-C", str(self.repo), "worktree", "add", "-q", "--detach", str(d), "HEAD"], check=True)
        (d / "disks/us").mkdir(parents=True)
        (d / "disks/us/MEGAMAN_LEGENDS.chd").symlink_to(self.disc)
        (d / "build").mkdir()
        (d / "build/out.o").write_text("ignored build output\n")
        if logs:
            (self.cache / f"{d.name}.logs").mkdir()
            (self.cache / f"{d.name}.logs/01-setup.log").write_text("log\n")
        return d

    def prune(self, *args, cwd=None):
        return run([str(self.repo / "tools/ci_prune.sh"), *args], cwd=cwd or self.repo, env=self.env)

    def registered(self):
        out = run(["git", "-C", str(self.repo), "worktree", "list", "--porcelain"], check=True).stdout
        return {line[len("worktree "):] for line in out.splitlines() if line.startswith("worktree ")}


@pytest.fixture
def world(tmp_path):
    return World(tmp_path)


def now_stamp():
    return datetime.datetime.now().strftime("%Y%m%d-%H%M%S")


def assert_disc_intact(w):
    assert w.disc.read_text() == "the real disc image\n"


def summary(r):
    return r.stdout.strip().splitlines()[-1]


def test_old_removed_recent_logs_and_others_kept(world):
    w = world
    old = w.tree()
    recent = w.tree(stamp=now_stamp())
    # names that do not match, and the farmtest bookkeeping: never touched
    (w.cache / "farmtest-queue").mkdir()
    (w.cache / "farmtest-queue/1-2").write_text("ticket\n")
    (w.cache / "farmtest-slot-1.lock").write_text("")
    (w.cache / "ci-prune.lock").write_text("")
    others = [w.cache / "012345-20200101-000000", w.cache / "abcdef012-2020-old", w.cache / "ABCDEF012-20200101-000000"]
    for o in others:
        o.mkdir()
    (w.cache / "abcdef012-20200102-000000").write_text("a file, not a directory\n")
    r = w.prune()
    assert r.returncode == 0, r.stderr
    assert summary(r) == "ci_prune: removed 1, kept 0 in use, 1 recent"
    assert not old.exists() and str(old) not in w.registered()
    assert not (w.repo / ".git/worktrees" / old.name).exists()
    assert (w.cache / f"{old.name}.logs/01-setup.log").read_text() == "log\n"
    assert recent.is_dir() and str(recent) in w.registered()
    assert all(o.is_dir() for o in others)
    assert (w.cache / "abcdef012-20200102-000000").is_file()
    assert (w.cache / "farmtest-queue/1-2").is_file() and (w.cache / "farmtest-slot-1.lock").is_file()
    assert (w.cache / "ci-prune.lock").is_file()
    assert_disc_intact(w)


def test_tree_names_of_any_short_sha_length(world):
    # m7-ciprune2: ci_local.sh names a tree after `git rev-parse --short`, which grew from 9 to 10 digits in the real repo
    # (~2026-11-21); the old 9-digit-only match then found no candidate at all. 9 and 10 digits (and 7, a small repo's
    # default) are trees; 6 or 41 hex digits, upper case, or a 10-digit name with a bad stamp are not, and stay.
    # The upper-case name is fixed: w.sha[:10].upper() equals w.sha[:10] when those ten are all digits (~0.9%)
    w = world
    old9, old10, old7 = w.tree(sha9=w.sha[:9]), w.tree(sha9=w.sha[:10]), w.tree(sha9=w.sha[:7])
    recent10 = w.tree(stamp=now_stamp(), sha9=w.sha[:10])
    others = [w.cache / f"{w.sha[:6]}-{OLD}", w.cache / f"{w.sha}0-{OLD}", w.cache / f"ABCDEF0123-{OLD}",
              w.cache / f"{w.sha[:10]}-2020010-000000", w.cache / f"{w.sha[:10]}-{OLD}x"]
    for o in others:
        o.mkdir()
    r = w.prune("--dry-run")
    assert r.returncode == 0, r.stderr
    assert summary(r) == "ci_prune: dry run: would remove 3, kept 0 in use, 1 recent", r.stdout + r.stderr
    for t in (old9, old10, old7):
        assert f"ci_prune: would remove {t}\n" in r.stdout and t.is_dir()
    assert "warning" not in r.stderr, r.stderr   # none of the non-matching names became a candidate
    r = w.prune()
    assert r.returncode == 0, r.stderr
    assert summary(r) == "ci_prune: removed 3, kept 0 in use, 1 recent", r.stdout + r.stderr
    assert not any(t.exists() for t in (old9, old10, old7))
    assert all((w.cache / f"{t.name}.logs/01-setup.log").is_file() for t in (old9, old10, old7))
    assert recent10.is_dir() and str(recent10) in w.registered()
    assert all(o.is_dir() for o in others)
    assert_disc_intact(w)


def test_days_option(world):
    w = world
    three = (datetime.datetime.now() - datetime.timedelta(days=3)).strftime("%Y%m%d-%H%M%S")
    t = w.tree(stamp=three)
    r = w.prune("--days", "5")
    assert summary(r) == "ci_prune: removed 0, kept 0 in use, 1 recent" and t.is_dir()
    r = w.prune()          # default 2 days
    assert summary(r) == "ci_prune: removed 1, kept 0 in use, 0 recent" and not t.exists()


def test_disc_symlink_target_untouched_even_as_a_directory(world):
    # a symlink to a directory is the worst case: a remover that followed it would empty the target
    w = world
    t = w.tree()
    target = w.tmp / "discdir"
    target.mkdir()
    (target / "MML.bin").write_text("keep me\n")
    (t / "disks/us/MEGAMAN_LEGENDS.chd").unlink()
    (t / "disks/us/MEGAMAN_LEGENDS.chd").symlink_to(target)
    r = w.prune()
    assert r.returncode == 0 and not t.exists()
    assert (target / "MML.bin").read_text() == "keep me\n"


def lives(args, **kw):
    """A process of the test that lives until it is killed (or the test process is gone): ARGS reads its standard input to the end."""
    return subprocess.Popen(args, stdin=subprocess.PIPE, **kw)


FAKE_RUN = "#!/usr/bin/env bash\nread -r _\n"       # a ci_local.sh or servbot_farmtest.sh that lives like that


def wait_for(cond, timeout=120.0):
    end = time.time() + timeout
    while time.time() < end:
        if cond():
            return True
        time.sleep(0.05)
    return False


def fd_targets(pid):
    """The targets of PID's open fds. An fd (or the whole process) may vanish between listdir and readlink
    (bash's transient fds before exec): skip it, never raise (retrotool16; it failed lane4 tip t718's gate)."""
    out = set()
    try:
        fds = os.listdir(f"/proc/{pid}/fd")
    except (FileNotFoundError, ProcessLookupError):
        return out
    for fd in fds:
        try:
            out.add(os.readlink(f"/proc/{pid}/fd/{fd}"))
        except (FileNotFoundError, ProcessLookupError):
            continue
    return out


def test_fd_targets_tolerates_vanishing_fds():
    # a process that opens and closes fds in a tight loop, read while it churns: never raises
    p = subprocess.Popen(["bash", "-c", "while :; do exec 3</dev/null; exec 3<&-; done"])
    try:
        for _ in range(2000):
            fd_targets(p.pid)
    finally:
        p.kill()
        p.wait()
    assert fd_targets(p.pid) == set()    # a reaped pid: empty, no error


def test_prune_tolerates_process_churn(world):
    # the tool side of the same race: processes (and their fds) that vanish between the /proc listing and the
    # readlink/cmdline read are skipped, so the prune neither crashes nor miscounts
    w = world
    t = w.tree()
    churn = subprocess.Popen(["bash", "-c", "while :; do (exec 3</dev/null; :); done"], cwd=w.tmp)
    try:
        for _ in range(5):
            r = w.prune("--dry-run")
            assert r.returncode == 0, r.stderr
            assert "kept 0 in use" in summary(r), r.stdout
    finally:
        churn.kill()
        churn.wait()
    r = w.prune()
    assert summary(r) == "ci_prune: removed 1, kept 0 in use, 0 recent" and not t.exists()


def test_in_use_cwd_kept(world):
    w = world
    t = w.tree()
    (t / "sub").mkdir()
    p = lives(["cat"], cwd=t / "sub")
    try:
        assert wait_for(lambda: os.readlink(f"/proc/{p.pid}/cwd") == str(t / "sub"))
        r = w.prune()
        assert summary(r) == "ci_prune: removed 0, kept 1 in use, 0 recent" and t.is_dir()
        r = w.prune("--dry-run")
        assert f"would keep {t} (in use: pid {p.pid} cwd)" in r.stdout
    finally:
        p.kill()
        p.wait()
    r = w.prune()
    assert summary(r) == "ci_prune: removed 1, kept 0 in use, 0 recent" and not t.exists()


def test_in_use_open_file_kept(world):
    w = world
    t = w.tree()
    p = lives(["bash", "-c", 'exec 3<"$1"; exec cat', "x", str(t / "build/out.o")], cwd=w.tmp)
    try:
        assert wait_for(lambda: str(t / "build/out.o") in fd_targets(p.pid))
        r = w.prune()
        assert summary(r) == "ci_prune: removed 0, kept 1 in use, 0 recent" and t.is_dir()
    finally:
        p.kill()
        p.wait()


@pytest.mark.parametrize("relative", [False, True])
def test_in_use_command_line_kept(world, relative):
    w = world
    t = w.tree()
    other = w.tree(stamp="20200101-000001")
    # names the tree's log directory only: that is not a use of the tree
    q = lives([*ready_clock.HOLD, f"{other}.logs/01-setup.log"], cwd=w.tmp)
    arg = f"{t.name}/build" if relative else f"{t}/build"
    p = lives([*ready_clock.HOLD, arg], cwd=w.cache if relative else w.tmp)
    try:
        assert wait_for(lambda: arg in Path(f"/proc/{p.pid}/cmdline").read_text())
        assert wait_for(lambda: str(other) in Path(f"/proc/{q.pid}/cmdline").read_text())
        r = w.prune()
        assert summary(r) == "ci_prune: removed 1, kept 1 in use, 0 recent"
        assert t.is_dir() and not other.exists()
    finally:
        for x in (p, q):
            x.kill()
            x.wait()


def test_live_farm_run_of_the_commit_kept(world):
    # a farm test of this commit is between steps (no process inside its tree): its commit's trees stay
    w = world
    t = w.tree()
    t10 = w.tree(sha9=w.sha[:10])   # m7-ciprune2: the commit matched on the name's whole hex prefix, any length
    unrelated = w.tree(sha9="0000000ab")
    fake = w.tmp / "bin" / "servbot_farmtest.sh"
    fake.parent.mkdir()
    fake.write_text(FAKE_RUN)
    fake.chmod(0o755)
    p = lives(["bash", str(fake), w.sha], cwd=w.repo, env=w.env)
    try:
        assert wait_for(lambda: "servbot_farmtest.sh" in Path(f"/proc/{p.pid}/cmdline").read_text())
        r = w.prune()
        assert summary(r) == "ci_prune: removed 1, kept 2 in use, 0 recent", r.stdout + r.stderr
        assert t.is_dir() and t10.is_dir() and not unrelated.exists()
    finally:
        p.kill()
        p.wait()


def test_identical_tree_names_in_another_cache_do_not_protect_ours(world):
    w = world
    other = World(w.tmp / "other")
    run(["git", "-C", str(other.repo), "fetch", "-q", str(w.repo), w.sha], check=True)
    run(["git", "-C", str(other.repo), "checkout", "-q", "--detach", w.sha], check=True)
    other.sha = w.sha
    ours, theirs = w.tree(), other.tree()
    assert ours.name == theirs.name
    fake = other.tmp / "servbot_farmtest.sh"
    fake.write_text(FAKE_RUN)
    p = lives([*ready_clock.HOLD, f"{theirs}/build"], cwd=other.tmp)
    q = lives(["bash", str(fake), other.sha], cwd=other.repo, env=other.env)
    try:
        assert wait_for(lambda: str(theirs) in Path(f"/proc/{p.pid}/cmdline").read_text())
        assert wait_for(lambda: "servbot_farmtest.sh" in Path(f"/proc/{q.pid}/cmdline").read_text())
        r = w.prune()
        assert r.returncode == 0, r.stderr
        assert summary(r) == "ci_prune: removed 1, kept 0 in use, 0 recent", r.stdout + r.stderr
        assert not ours.exists() and theirs.is_dir()
        assert_disc_intact(w)
        assert_disc_intact(other)
    finally:
        for proc in (p, q):
            proc.kill()
            proc.wait()


@pytest.mark.parametrize("script", ["ci_local.sh", "servbot_farmtest.sh"])
def test_run_exiting_after_command_line_scan_does_not_protect_ours(world, script):
    w = world
    ours = w.tree()
    # The matching basename makes prune resolve this argument after reading the
    # process's command line. The realpath shim stops it at that exact point.
    other = w.tmp / "other" / ours.name / "build"
    fifo = w.tmp / "run-input"
    os.mkfifo(fifo)
    fake = w.tmp / script
    fake.write_text(f'#!/usr/bin/env bash\nread -r line < "{fifo}"\n')
    p = lives(["bash", str(fake), w.sha, str(other)], cwd=w.repo,
                         env=dict(w.env, XDG_CACHE_HOME=str(w.tmp / "other-cache")))
    realpath = shutil.which("realpath")
    shim = w.tmp / "shim"
    shim.mkdir()
    stopped = w.tmp / "stopped"
    (shim / "realpath").write_text(f'''#!{sys.executable}
import os
from pathlib import Path
import signal
import sys
import time
if sys.argv[-1] == {str(other)!r}:
    os.kill({p.pid}, signal.SIGTERM)
    deadline = time.monotonic() + 120
    while time.monotonic() < deadline:
        try:
            state = Path('/proc/{p.pid}/stat').read_text().rsplit(') ', 1)[1].split()[0]
        except FileNotFoundError:
            break
        if state in ('Z', 'X'):
            break
        time.sleep(0.01)
    else:
        raise SystemExit('fixture process did not exit')
    Path({str(stopped)!r}).touch()
os.execv({realpath!r}, [{realpath!r}, *sys.argv[1:]])
''')
    (shim / "realpath").chmod(0o755)
    w.env["PATH"] = f"{shim}:{w.env['PATH']}"
    try:
        assert wait_for(lambda: script in Path(f"/proc/{p.pid}/cmdline").read_text())
        r = w.prune()
        assert stopped.exists(), r.stdout + r.stderr
        assert r.returncode == 0, r.stderr
        assert summary(r) == "ci_prune: removed 1, kept 0 in use, 0 recent", r.stdout + r.stderr
        assert not ours.exists()
        assert_disc_intact(w)
    finally:
        if p.poll() is None:
            p.terminate()
        p.wait()


UNREADABLE = """import ctypes, sys
assert ctypes.CDLL(None).prctl(4, 0, 0, 0, 0) == 0        # PR_SET_DUMPABLE 0: its /proc files are root's from here on
open(sys.argv[1], "w").close()
sys.stdin.read()
"""


@pytest.mark.parametrize("how", ["empty", "refused"])
@pytest.mark.parametrize("script", ["ci_local.sh", "servbot_farmtest.sh"])
def test_a_live_run_whose_environment_cannot_be_read_keeps_its_tree(world, script, how):
    """m7-flaketest1fix3: the tool deletes trees, so a process it cannot read is never taken for one that is gone, however often it has read it
    again: the tree stays and the reason names the process. Two ways to be unreadable: an empty environment, and a refused one (which names
    ANOTHER cache, as only a reader who is allowed to would know)."""
    w = world
    t = w.tree()
    fake, up = w.tmp / script, w.tmp / "up"
    if how == "empty":
        fake.write_text("#!/usr/bin/env bash\n: > \"$2\"\nread -r _\n")
        p = lives([shutil.which("bash"), str(fake), w.sha, str(up)], cwd=w.repo, env={})
    else:
        p = lives([sys.executable, "-c", UNREADABLE, str(up), str(fake), w.sha], cwd=w.repo,
                  env=dict(w.env, XDG_CACHE_HOME=str(w.tmp / "other-cache")))
    try:
        assert wait_for(up.exists)
        environ = Path(f"/proc/{p.pid}/environ")
        if how == "empty":
            assert environ.read_bytes() == b""
        else:
            try:
                environ.read_bytes()
            except PermissionError:
                pass
            else:
                pytest.skip("this user may read every process (root): nothing is refused here; the empty environment is the other case")
        r = w.prune()
        assert p.poll() is None and t.is_dir(), r.stdout + r.stderr
        assert summary(r) == "ci_prune: removed 0, kept 1 in use, 0 recent", r.stdout + r.stderr
        assert f"pid {p.pid} " in r.stderr and "its environment cannot be read)" in r.stderr, r.stderr
    finally:
        p.kill()
        p.wait()


def between_reads(w, code):
    """Python CODE runs once, when the prune waits before it reads a process again (the tool's own `sleep`). The file returned is there only
    when CODE has run to its end: the prune does not look at how a `sleep` ends, so a guard in CODE that runs out shows in this file alone."""
    shim = w.tmp / "shim"
    shim.mkdir()
    begun, once = w.tmp / "waiting", w.tmp / "waited"
    (shim / "sleep").write_text(f"#!{sys.executable}\nimport os, sys, time\nfrom pathlib import Path\n"
                                f"if not os.path.exists({str(begun)!r}):\n    open({str(begun)!r}, 'w').close()\n"
                                + textwrap.indent(textwrap.dedent(code), "    ")
                                + f"\n    open({str(once)!r}, 'w').close()"
                                + f"\nos.execv({shutil.which('sleep')!r}, ['sleep', *sys.argv[1:]])\n")
    (shim / "sleep").chmod(0o755)
    w.env["PATH"] = f"{shim}:{w.env['PATH']}"
    return once


@pytest.mark.parametrize("script", ["ci_local.sh", "servbot_farmtest.sh"])
def test_a_run_that_ends_while_it_is_read_again_does_not_protect_ours(world, script):
    """What turned these tests red on a busy machine: another test's ci_local.sh, seen while it ended, has no environment any more but is no
    zombie yet. It was taken for a live run at the first look."""
    w = world
    t = w.tree()
    fake = w.tmp / script
    fake.write_text(FAKE_RUN)
    p = lives([shutil.which("bash"), str(fake), w.sha], cwd=w.repo, env={})
    once = between_reads(w, f"""
        os.kill({p.pid}, 9)
        end = time.monotonic() + 120
        while Path('/proc/{p.pid}/stat').read_text().rsplit(') ', 1)[1][0] not in 'ZX':
            assert time.monotonic() < end, 'the fixture process did not end'
            time.sleep(0.01)
        """)
    try:
        assert wait_for(lambda: script in Path(f"/proc/{p.pid}/cmdline").read_text())
        r = w.prune()
        assert once.exists(), r.stdout + r.stderr
        assert summary(r) == "ci_prune: removed 1, kept 0 in use, 0 recent", r.stdout + r.stderr
        assert not t.exists()
    finally:
        p.kill()
        p.wait()


@pytest.mark.parametrize("cache, kept", [("xdg", 1), ("other-cache", 0)])
def test_a_run_that_can_be_read_at_the_second_look_is_judged_by_its_cache(world, cache, kept):
    w = world
    t = w.tree()
    fake, go = w.tmp / "ci_local.sh", w.tmp / "go"
    os.mkfifo(go)
    fake.write_text('#!/usr/bin/env bash\nif [[ -z ${XDG_CACHE_HOME:-} ]]; then read -r _ <"$1"; exec env XDG_CACHE_HOME="$2" bash "$0"; fi\nread -r _\n')
    p = lives([shutil.which("bash"), str(fake), str(go), str(w.tmp / cache)], cwd=w.repo, env={})
    once = between_reads(w, f"""
        with open({str(go)!r}, 'w') as f:
            f.write('go\\n')
        end = time.monotonic() + 120
        while b'XDG_CACHE_HOME=' not in Path('/proc/{p.pid}/environ').read_bytes():
            assert time.monotonic() < end, 'the fixture process did not start again'
            time.sleep(0.01)
        """)
    try:
        assert wait_for(lambda: "ci_local.sh" in Path(f"/proc/{p.pid}/cmdline").read_text())
        r = w.prune()
        assert once.exists(), r.stdout + r.stderr
        assert summary(r) == f"ci_prune: removed {1 - kept}, kept {kept} in use, 0 recent", r.stdout + r.stderr
        assert t.exists() is bool(kept) and "cannot be read" not in r.stderr
    finally:
        p.kill()
        p.wait()


def test_live_ci_local_without_a_pin_keeps_every_candidate(world):
    # a ci_local.sh with no pin (starting up, or an older ci_local.sh): its REV is never resolved again, every candidate stays
    w = world
    t = w.tree()
    unrelated = w.tree(sha9="0000000ab")
    fake = w.tmp / "bin" / "ci_local.sh"
    fake.parent.mkdir()
    fake.write_text(FAKE_RUN)
    fake.chmod(0o755)
    p = lives(["bash", str(fake), "--steps", "base", "--rev", "HEAD"], cwd=w.repo, env=w.env)
    # the same, with another cache (another XDG_CACHE_HOME): it owns none of this cache's trees
    q = lives(["bash", str(fake), "--rev", "HEAD"], cwd=w.repo, env=dict(w.env, XDG_CACHE_HOME=str(w.tmp / "other")))
    try:
        assert wait_for(lambda: "ci_local.sh" in Path(f"/proc/{p.pid}/cmdline").read_text())
        assert wait_for(lambda: "ci_local.sh" in Path(f"/proc/{q.pid}/cmdline").read_text())
        r = w.prune("--dry-run")
        assert f"pid {q.pid}" not in r.stdout
        for d in (t, unrelated):
            assert f"would keep {d} (in use: pid {p.pid} ci_local.sh run without a valid pin)" in r.stdout
        r = w.prune()
        assert summary(r) == "ci_prune: removed 0, kept 2 in use, 0 recent" and t.is_dir() and unrelated.is_dir()
    finally:
        for x in (p, q):
            x.kill()
            x.wait()
    r = w.prune()
    assert summary(r) == "ci_prune: removed 2, kept 0 in use, 0 recent"


FAKE_MAKE = """#!/usr/bin/env bash
# a ci_local.sh step that leaves the tree at once: from the prune's view the run is between steps
echo "$PWD" >"$FAKE_MAKE_STARTED.tmp" && mv "$FAKE_MAKE_STARTED.tmp" "$FAKE_MAKE_STARTED"
cd / && exec cat "$FAKE_MAKE_HOLD"     # a fifo the test keeps open: until this step is stopped, or the test process is gone
"""


def start_ci_local(w, *args):
    """The real tools/ci_local.sh of this repo with a fake `make`; returns (process, its tree) once its first step runs."""
    # ci_local.sh names a tree after `git rev-parse --short`: 9 digits in the real repo, 7 in a tiny one unless set
    run(["git", "-C", str(w.repo), "config", "core.abbrev", "9"], check=True)
    chd = w.repo / "disks/us/MEGAMAN_LEGENDS.chd"
    if not chd.is_symlink():
        chd.parent.mkdir(parents=True)
        chd.symlink_to(w.disc)
    fakebin = w.tmp / "fakebin"
    fakebin.mkdir(exist_ok=True)
    (fakebin / "make").write_text(FAKE_MAKE)
    (fakebin / "make").chmod(0o755)
    started = w.tmp / f"make-started-{len(list(w.tmp.glob('make-started-*')))}"
    env = dict(w.env, PATH=f"{fakebin}:{os.environ['PATH']}", FAKE_MAKE_STARTED=str(started), FAKE_MAKE_HOLD=f"{started}.hold")
    os.mkfifo(f"{started}.hold")
    hold = os.open(f"{started}.hold", os.O_RDWR)
    p = subprocess.Popen(["bash", str(w.repo / "tools/ci_local.sh"), *args], cwd=w.repo, env=env,
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    p.hold = hold
    assert wait_for(started.exists), "ci_local.sh never reached its first step"
    return p, Path(started.read_text().strip())


def stop_ci_local(p):
    p.terminate()   # ci_local.sh's TERM handler stops the step's process group and exits 130 (its EXIT trap removes the pin)
    out, _ = p.communicate(timeout=120)
    os.close(p.hold)
    assert p.returncode == 130, out


def test_live_ci_local_pinned_tree_kept_after_head_moves(world):
    # review P2 (m7-ciprune1 r1): a live `ci_local.sh --rev HEAD` between steps, its checkout's HEAD moved to another commit:
    # the tree it tests stays (the old prune resolved HEAD again and protected the new commit's trees instead)
    w = world
    first = w.sha
    p, t = start_ci_local(w, "--rev", "HEAD", "--steps", "base")
    try:
        assert t.parent == w.cache and t.name.startswith(first[:9] + "-")
        assert os.readlink(f"/proc/{p.pid}/cwd") == str(w.repo)
        pin = w.cache / f"{t.name}.logs/ci_local.pin"
        pid, boot, start, sha, d = pin.read_text().rstrip("\n").split(" ", 4)
        assert (int(pid), sha, d) == (p.pid, first, str(t))
        # between steps: no process has its cwd, an open file or its command line in the tree
        for proc in Path("/proc").glob("[0-9]*"):
            try:
                assert not os.readlink(proc / "cwd").startswith(str(t))
                assert str(t) + "/" not in (proc / "cmdline").read_text()
            except (PermissionError, FileNotFoundError, ProcessLookupError):
                pass
        run(GIT + ["-C", str(w.repo), "commit", "-q", "--allow-empty", "-m", "y"], check=True)
        second = run(["git", "-C", str(w.repo), "rev-parse", "HEAD"], check=True).stdout.strip()
        assert second != first
        newer = w.tree(sha9=second[:9])   # an old tree of the commit HEAD names now: nothing protects it
        time.sleep(1.1)   # --days 0: a tree stamped in this very second is still recent
        r = w.prune("--days", "0", "--dry-run")
        assert f"would keep {t} (in use: pid {p.pid} run of {first[:9]} (pinned))" in r.stdout, r.stdout
        r = w.prune("--days", "0")
        assert summary(r) == "ci_prune: removed 1, kept 1 in use, 0 recent", r.stdout + r.stderr
        assert t.is_dir() and str(t) in w.registered() and not newer.exists()
    finally:
        stop_ci_local(p)
    assert not pin.exists()   # removed on exit: the kept tree is an ordinary candidate now
    r = w.prune("--days", "0")
    assert summary(r) == "ci_prune: removed 1, kept 0 in use, 0 recent" and not t.exists()
    assert_disc_intact(w)


def test_live_ci_local_with_dir_outside_the_cache(world):
    # a relative --dir (ci_local.sh resolves it in its repo root): its pin is found beside that tree, so the cache's old trees go
    w = world
    old = w.tree()
    p, t = start_ci_local(w, "--dir", "../outside/run", "--steps", "base")
    try:
        assert t == w.tmp / "outside/run" and (w.tmp / "outside/run.logs/ci_local.pin").is_file()
        r = w.prune()
        assert summary(r) == "ci_prune: removed 1, kept 0 in use, 0 recent", r.stdout + r.stderr
        assert not old.exists() and t.is_dir()
    finally:
        stop_ci_local(p)


def test_stale_pin_ignored(world):
    # a pin whose process is gone, or whose pid now belongs to another process (other start time), protects nothing
    w = world
    dead = w.tree()
    reused = w.tree(stamp="20200101-000001")
    boot = Path("/proc/sys/kernel/random/boot_id").read_text().strip()
    q = subprocess.Popen(["true"])
    q.wait()
    (w.cache / f"{dead.name}.logs/ci_local.pin").write_text(f"{q.pid} {boot} 1 {w.sha} {dead}\n")
    (w.cache / f"{reused.name}.logs/ci_local.pin").write_text(f"{os.getpid()} {boot} 1 {w.sha} {reused}\n")
    r = w.prune()
    assert summary(r) == "ci_prune: removed 2, kept 0 in use, 0 recent", r.stdout + r.stderr
    assert not dead.exists() and not reused.exists()


def test_dry_run_removes_nothing(world):
    w = world
    t = w.tree()
    r = w.prune("--dry-run")
    assert r.returncode == 0
    assert r.stdout.splitlines() == [f"ci_prune: would remove {t}", "ci_prune: dry run: would remove 1, kept 0 in use, 0 recent"]
    assert t.is_dir() and str(t) in w.registered() and (t / "disks/us/MEGAMAN_LEGENDS.chd").is_symlink()


def test_not_a_worktree_left_alone(world):
    w = world
    d = w.cache / f"{w.sha[:9]}-{OLD}"
    d.mkdir()
    (d / "file").write_text("x\n")
    r = w.prune()
    assert r.returncode == 0
    assert "not a worktree of" in r.stderr and (d / "file").is_file()
    assert summary(r) == "ci_prune: removed 0, kept 1 in use, 0 recent"


def test_failed_removal_exits_1(world):
    w = world
    t = w.tree()
    run(["git", "-C", str(w.repo), "worktree", "lock", str(t)], check=True)   # a locked tree needs remove -f -f: this one fails
    r = w.prune()
    assert r.returncode == 1
    assert "git worktree remove failed" in r.stderr
    assert summary(r) == "ci_prune: removed 0, kept 0 in use, 0 recent, 1 failed"
    assert t.is_dir()
    # the disc symlink goes first, before git touches the tree (so nothing can follow it), and its target stays
    assert not (t / "disks/us/MEGAMAN_LEGENDS.chd").is_symlink()
    assert_disc_intact(w)


def test_no_cache_and_usage(world, tmp_path):
    w = world
    env = dict(w.env, XDG_CACHE_HOME=str(tmp_path / "none"))
    r = run([str(w.repo / "tools/ci_prune.sh")], cwd=w.repo, env=env)
    assert r.returncode == 0 and summary(r) == "ci_prune: removed 0, kept 0 in use, 0 recent"
    for bad in (["--days"], ["--days", "x"], ["--bogus"]):
        assert w.prune(*bad).returncode == 2
    assert w.prune("--help").returncode == 0
    r = run([str(w.repo / "tools/ci_prune.sh")], cwd=tmp_path / "xdg", env=w.env)
    assert r.returncode == 2 and "not inside a git repository" in r.stderr


def test_main_repo_found_from_a_linked_worktree(world):
    w = world
    t = w.tree()
    lane = w.tmp / "lane"
    run(GIT + ["-C", str(w.repo), "worktree", "add", "-q", "--detach", str(lane), "HEAD"], check=True)
    r = w.prune(cwd=lane)
    assert r.returncode == 0 and summary(r) == "ci_prune: removed 1, kept 0 in use, 0 recent"
    assert not t.exists() and lane.is_dir()


STUB_CI_LOCAL = "#!/usr/bin/env bash\necho \"ci_local stub: $*\"\n"


def farmtest(w, *args):
    (w.repo / "tools/ci_local.sh").write_text(STUB_CI_LOCAL)
    (w.repo / "tools/ci_local.sh").chmod(0o755)
    env = dict(w.env, FARMTEST_SLOTS="1")
    return run([str(w.repo / "tools/servbot_farmtest.sh"), *args], cwd=w.tmp, env=env, timeout=60)


def test_farmtest_prunes_before_the_build(world):
    w = world
    t = w.tree()
    r = farmtest(w, "0" * 40, "pc-check")
    assert r.returncode == 0, r.stdout + r.stderr
    lines = r.stdout.splitlines()
    i = lines.index("ci_prune: removed 1, kept 0 in use, 0 recent")
    assert any(line.startswith("ci_local stub: --rev") for line in lines[i + 1:])
    assert not t.exists() and (w.cache / f"{t.name}.logs").is_dir()


def test_farmtest_skips_prune_when_locked(world):
    w = world
    t = w.tree()
    p = lives(["flock", str(w.cache / "ci-prune.lock"), "cat"])
    try:
        assert wait_for(lambda: run(["flock", "-n", str(w.cache / "ci-prune.lock"), "true"]).returncode != 0)
        r = farmtest(w, "0" * 40, "pc-check")
        assert r.returncode == 0
        assert "farmtest: prune skipped (another run is pruning)" in r.stdout
        assert "ci_prune:" not in r.stdout and t.is_dir()
    finally:
        p.kill()
        p.wait()


@pytest.mark.parametrize("form", ["option", "shell"])
def test_toolcarry6fix1_embedded_relative_tree_kept(world, form):
    w = world
    tree = w.tree()
    arg = f"--out={tree.name}/build" if form == "option" else f"cd {tree.name} && make"
    p = lives([*ready_clock.HOLD, arg], cwd=w.cache)
    try:
        assert wait_for(lambda: arg in Path(f"/proc/{p.pid}/cmdline").read_text())
        r = w.prune()
        assert tree.is_dir(), r.stdout + r.stderr
        assert summary(r) == "ci_prune: removed 0, kept 1 in use, 0 recent", r.stdout + r.stderr
    finally:
        p.kill()
        p.wait()


def test_toolcarry6fix1_non_dry_failure_has_busy_reason(world):
    w = world
    tree = w.tree()
    fake = w.tmp / "ci_local.sh"
    fake.write_text(FAKE_RUN)
    p = lives(["bash", str(fake)], cwd=w.repo, env=w.env)
    try:
        assert wait_for(lambda: "ci_local.sh" in Path(f"/proc/{p.pid}/cmdline").read_text())
        r = w.prune()
        assert tree.is_dir(), r.stdout + r.stderr
        assert f"pid {p.pid} ci_local.sh run without a valid pin" in r.stderr, r.stdout + r.stderr
    finally:
        p.kill()
        p.wait()

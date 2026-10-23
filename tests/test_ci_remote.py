"""Tests for tools/ci_remote.sh, tools/ci_remote_run.sh, tools/runner_hosts.py, tools/runner_setup.sh's argument handling and
the --steps option of tools/ci_local.sh (task m7-runner1).

No real host is touched: `CI_REMOTE_SSH` names a fake ssh that runs the remote command on THIS machine, in a fake home directory
(the real `git push` into a bare mirror there, the real remote half of the script, a stub tools/ci_local.sh that prints what the real
one prints). ci_local.sh itself runs in a scratch repo with a stub `make` that only records its targets.
"""
import os
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import runner_hosts  # noqa: E402

GIT = ["git", "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false"]

FAKE_SSH = r"""#!/usr/bin/env bash
# runs the remote command here, in $FAKE_HOME (what ssh user@host CMD would do on a host whose home is $FAKE_HOME)
while [[ "$1" == -o ]]; do shift 2; done
shift
cd "$FAKE_HOME" || exit 255
export HOME="$FAKE_HOME" PATH="$PATH:$(git --exec-path)"
echo "$*" >>"$FAKE_HOME/ssh-commands.txt"
if [[ -n "${FAKE_SSH_DROP:-}" && "$*" == *flock* ]]; then echo "ci_local: testing (partial output)"; exit 255; fi
if [[ -n "${FAKE_SSH_END_RC:-}" && "$*" == *flock* ]]; then bash -c "$*"; exit "$FAKE_SSH_END_RC"; fi   # all output delivered, then ssh's own status
exec bash -c "$*"
"""

# prints what the real script prints; the mode comes from the environment of the test
STUB_CI_LOCAL = r"""#!/usr/bin/env bash
REV="" DIR="" STEPS=base KEEP=0
while [[ $# -gt 0 ]]; do
  case "$1" in --rev) REV="$2"; shift 2 ;; --dir) DIR="$2"; shift 2 ;; --steps) STEPS="$2"; shift 2 ;; --keep) KEEP=1; shift ;; *) exit 2 ;; esac
done
SHORT="$(git rev-parse --short "$REV")"
mkdir -p "$DIR.logs" "$DIR"
echo "args: rev=$REV steps=$STEPS keep=$KEEP jobs=${JOBS:-} pwd=$PWD" >"$DIR.logs/00-args.log"
echo "log of the setup step" >"$DIR.logs/01-setup.log"
echo "ci_local: testing $SHORT in $DIR (logs: $DIR.logs)"
echo "ci_local: setup ... ok (1s)"
case "${STUB_MODE:-pass}" in
  pass) echo "ci_local: $SHORT: PASS (setup, check) in 2s, worktree removed"; exit 0 ;;
  fail) echo "ci_local: check ... FAILED (exit 1), log: $DIR.logs/01-setup.log"; echo "ci_local: $SHORT: FAIL (check, exit 1), log: x, worktree kept: $DIR"; exit 1 ;;
  nopass) exit 0 ;;
  usage) echo "ci_local: bad" >&2; exit 2 ;;
esac
"""


def run(cmd, **kw):
    kw.setdefault("capture_output", True)
    kw.setdefault("text", True)
    return subprocess.run(cmd, **kw)


@pytest.fixture
def world(tmp_path):
    """A scratch project repo with the real ci_remote scripts and a stub ci_local.sh, plus a fake host home with a set-up runner."""
    proj = tmp_path / "proj"
    for rel in ("tools/ci_remote.sh", "tools/ci_remote_run.sh", "tools/runner_hosts.py"):
        (proj / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(ROOT / rel, proj / rel)
    (proj / "config").mkdir()
    (proj / "config/runners.yaml").write_text(
        "hosts:\n  fakehost:\n    address: 127.0.0.1\n    user: tester\n    jobs: 7\n    data: full-mirror\n    default: true\n"
        "  second:\n    address: 127.0.0.2\n    user: tester\n    jobs: 3\n    data: full-mirror\n")
    (proj / "tools/ci_local.sh").write_text(STUB_CI_LOCAL)
    for f in ("tools/ci_remote.sh", "tools/ci_remote_run.sh", "tools/ci_local.sh"):
        os.chmod(proj / f, 0o755)
    (proj / ".gitignore").write_text("build/\n")
    run(["git", "init", "-q", str(proj)], check=True)
    run(GIT + ["-C", str(proj), "add", "-A"], check=True)
    run(GIT + ["-C", str(proj), "commit", "-q", "-m", "tools"], check=True)

    home = tmp_path / "home"
    runner = home / "mml-runner"
    runner.mkdir(parents=True)
    run(["git", "init", "-q", "--bare", str(runner / "mirror.git")], check=True)
    run(["git", "clone", "-q", str(runner / "mirror.git"), str(runner / "repo")], check=True)
    (runner / "repo/disks/us").mkdir(parents=True)
    (runner / "repo/disks/us/MEGAMAN_LEGENDS.chd").write_text("not a disc")
    (runner / "repo/.git/info/exclude").write_text("disks/\n")
    (runner / "ci").mkdir()
    ssh = tmp_path / "fake_ssh"
    ssh.write_text(FAKE_SSH)
    os.chmod(ssh, 0o755)
    env = dict(os.environ, CI_REMOTE_SSH=str(ssh), FAKE_HOME=str(home), PYTHON=sys.executable)
    env.pop("FAKE_SSH_DROP", None)
    env.pop("FAKE_SSH_END_RC", None)
    env.pop("STUB_MODE", None)
    return proj, home, env


def ci_remote(world, *args, **env_extra):
    proj, home, env = world
    return run([str(proj / "tools/ci_remote.sh"), *args], cwd=proj, env=dict(env, **env_extra))


def head(proj):
    return run(["git", "-C", str(proj), "rev-parse", "HEAD"], check=True).stdout.strip()


# --- the hosts file ------------------------------------------------------------------------------------------------

def hosts_file(tmp_path, text):
    f = tmp_path / "runners.yaml"
    f.write_text(text)
    return f


GOOD = "hosts:\n  a:\n    address: 10.0.0.1\n    user: chris\n    jobs: 20\n    data: full-mirror\n    default: true\n"


def test_real_hosts_file_is_valid():
    hosts = runner_hosts.load(ROOT / "config/runners.yaml")
    assert hosts[0]["default"] and all(h["data"] == "full-mirror" and h["jobs"] >= 1 for h in hosts)


def test_hosts_default_first_and_line(tmp_path):
    f = hosts_file(tmp_path, GOOD + "  b:\n    address: b.lan\n    user: u\n    jobs: 4\n    data: full-mirror\n")
    hosts = runner_hosts.load(f)
    assert [h["name"] for h in hosts] == ["a", "b"]
    assert runner_hosts.line(hosts[0]) == "a\t10.0.0.1\tchris\t20\tfull-mirror"


@pytest.mark.parametrize("text,msg", [
    ("", "no `hosts:` mapping"),
    ("hosts: {}\n", "no `hosts:` mapping"),
    (GOOD.replace("default: true", "default: false"), "exactly one host"),
    (GOOD + "  b:\n    address: b\n    user: u\n    jobs: 1\n    data: full-mirror\n    default: true\n", "exactly one host"),
    (GOOD.replace("jobs: 20", "jobs: 0"), "`jobs`"),
    (GOOD.replace("jobs: 20", "jobs: lots"), "`jobs`"),
    (GOOD.replace("full-mirror", "no-disc"), "`data`"),
    (GOOD.replace("10.0.0.1", "a b; rm -rf"), "`address`"),
    (GOOD.replace("chris", "Chris Davis"), "`user`"),
    (GOOD.replace("  a:", "  a b:"), "name must match"),
    (GOOD + "    password: x\n", "unknown key"),
])
def test_hosts_rejected(tmp_path, msg, text):
    with pytest.raises(runner_hosts.HostsError, match=msg):
        runner_hosts.load(hosts_file(tmp_path, text))


def test_hosts_cli(tmp_path):
    f = hosts_file(tmp_path, GOOD)
    exe = ROOT / "tools/runner_hosts.py"
    assert run([sys.executable, str(exe), "--file", str(f)]).stdout == "a\t10.0.0.1\tchris\t20\tfull-mirror\n"
    r = run([sys.executable, str(exe), "--file", str(f), "--host", "zz"])
    assert r.returncode == 2 and "unknown host 'zz'" in r.stderr


# --- ci_local.sh --steps (stub make, scratch repo) -----------------------------------------------------------------

@pytest.fixture
def local_repo(tmp_path):
    repo = tmp_path / "lrepo"
    (repo / "tools").mkdir(parents=True)
    shutil.copy(ROOT / "tools/ci_local.sh", repo / "tools/ci_local.sh")
    (repo / ".gitignore").write_text("disks/\n")
    run(["git", "init", "-q", str(repo)], check=True)
    run(GIT + ["-C", str(repo), "add", "-A"], check=True)
    run(GIT + ["-C", str(repo), "commit", "-q", "-m", "x"], check=True)
    (repo / "disks/us").mkdir(parents=True)
    (repo / "disks/us/MEGAMAN_LEGENDS.chd").write_text("x")
    bindir = tmp_path / "stubbin"
    bindir.mkdir()
    make = bindir / "make"
    make.write_text('#!/usr/bin/env bash\necho "$*" >>"$MAKE_LOG"\n')
    os.chmod(make, 0o755)
    env = dict(os.environ, PATH=f"{bindir}:{os.environ['PATH']}", MAKE_LOG=str(tmp_path / "make.log"), XDG_CACHE_HOME=str(tmp_path / "cache"))
    return repo, env, tmp_path


def ci_local(local_repo, *args):
    repo, env, tmp = local_repo
    r = run([str(repo / "tools/ci_local.sh"), "--dir", str(tmp / "wt"), *args], cwd=repo, env=env)
    targets = (tmp / "make.log").read_text().split("\n") if (tmp / "make.log").exists() else []
    return r, [t for t in targets if t]


BASE = ["setup", "tools", "extract", "check", "hygiene"]   # the bare `make` (build) logs an empty line, which the helper drops
ALL_PC = ["pc-check", "pc-test", "pc-san-test", "pc-cd", "pc-xa", "pc-data", "pc-gtelib"]


@pytest.mark.parametrize("args,pc", [
    ([], []),
    (["--steps", "base"], []),
    (["--steps", "all"], ALL_PC),
    (["--pc"], ALL_PC),
    (["--steps", "pc-test"], ["pc-test"]),
    (["--steps", "pc-gtelib,pc-check"], ["pc-check", "pc-gtelib"]),   # PC_ALL's order, whatever the order given
    (["--steps", "base,pc-san-test,pc-san-test"], ["pc-san-test"]),
])
def test_ci_local_steps(local_repo, args, pc):
    r, targets = ci_local(local_repo, *args)
    assert r.returncode == 0, r.stdout + r.stderr
    assert targets == BASE + pc
    assert f"PASS (setup, tools, extract, build, check, hygiene{''.join(', ' + p for p in pc)}, clean tree)" in r.stdout


@pytest.mark.parametrize("args", [["--steps", "bogus"], ["--steps", "pc-test,nope"], ["--steps"], ["--steps", ""]])
def test_ci_local_steps_rejected(local_repo, args):
    r, targets = ci_local(local_repo, *args)
    assert r.returncode == 2 and targets == []
    assert "ci_local:" in r.stderr


# --- ci_remote.sh against the fake host --------------------------------------------------------------------------------

def test_pass(world):
    proj, home, env = world
    r = ci_remote(world, "--steps", "pc-test,pc-check", "--keep")
    sha = head(proj)
    assert r.returncode == 0, r.stdout + r.stderr
    assert f"ci_local: {sha[:7]}: PASS (setup, check) in 2s, worktree removed" in r.stdout   # git's own abbreviation, 7 here
    assert "ci_remote_run:" not in r.stdout                                  # the protocol line is not shown
    assert f"ci_remote: testing {sha[:8]} on fakehost (tester@127.0.0.1, jobs 7, steps pc-test,pc-check" in r.stdout
    # pushed to the mirror, fetched into the repo, the tool rev checked out there
    assert run(["git", "-C", str(home / "mml-runner/mirror.git"), "rev-parse", f"refs/ci/{sha}"]).stdout.strip() == sha
    assert run(["git", "-C", str(home / "mml-runner/repo"), "rev-parse", "HEAD"]).stdout.strip() == sha
    # the logs are fetched, the host's copy is gone
    out = proj / "build/ci_remote" / sha[:8]
    assert (out / "01-setup.log").read_text() == "log of the setup step\n"
    args = (out / "00-args.log").read_text()
    assert "steps=pc-test,pc-check keep=1 jobs=7" in args and f"rev={sha}" in args and "pwd=" + str(home / "mml-runner/repo") in args
    assert not list((home / "mml-runner/ci").glob("*.logs"))
    assert not list(proj.glob("build/ci_remote/.run.*"))


def test_fail_exit_code_and_logs(world):
    proj, home, env = world
    r = ci_remote(world, STUB_MODE="fail")
    sha = head(proj)
    assert r.returncode == 1, r.stdout + r.stderr
    assert f"ci_local: {sha[:7]}: FAIL (check, exit 1)" in r.stdout
    assert (proj / "build/ci_remote" / sha[:8] / "01-setup.log").exists()


def test_remote_precondition_error_is_passed_through(world):
    r = ci_remote(world, STUB_MODE="usage")
    assert r.returncode == 2


def test_exit_zero_without_pass_line_is_an_error(world):
    r = ci_remote(world, STUB_MODE="nopass")
    assert r.returncode == 3 and "no PASS line" in r.stderr


def test_lost_connection_is_an_error(world):
    proj, home, env = world
    r = ci_remote(world, FAKE_SSH_DROP="1")
    assert r.returncode == 3, r.stdout + r.stderr
    assert "no verdict" in r.stderr and "PASS" not in r.stdout


@pytest.mark.parametrize("mode,ssh_rc", [
    ("pass", 255),   # the connection fails after the marker: the review's repro, printed PASS and exited 0
    ("pass", 1),     # ssh disagrees with the run's exit 0
    ("fail", 0),     # a failed run reported as a success by ssh
    ("fail", 255),   # a failed run whose connection then failed: still no verdict, not exit 1
    ("fail", 2),
])
def test_ssh_status_must_agree_with_the_marker(world, mode, ssh_rc):
    proj, home, env = world
    r = ci_remote(world, STUB_MODE=mode, FAKE_SSH_END_RC=str(ssh_rc))
    assert r.returncode == 3, r.stdout + r.stderr
    assert f"ssh exit {ssh_rc} disagrees with the run's exit {0 if mode == 'pass' else 1}" in r.stderr
    assert "ci_remote: " + head(proj)[:8] + " on fakehost: exit" not in r.stdout   # no final line of a verdict


def test_ssh_status_agreeing_with_the_marker_is_accepted(world):
    assert ci_remote(world, STUB_MODE="fail", FAKE_SSH_END_RC="1").returncode == 1
    assert ci_remote(world, FAKE_SSH_END_RC="0").returncode == 0


def test_push_failure_is_an_error(world):
    proj, home, env = world
    shutil.rmtree(home / "mml-runner/mirror.git")
    r = ci_remote(world)
    assert r.returncode == 3 and "push to fakehost failed" in r.stderr


def test_busy_host(world):
    proj, home, env = world
    holder = subprocess.Popen(["flock", str(home / "mml-runner/lock"), "sleep", "30"], start_new_session=True)
    time.sleep(0.5)
    try:
        r = ci_remote(world)
        assert r.returncode == 2 and "busy" in r.stderr, r.stdout + r.stderr
    finally:
        os.killpg(holder.pid, signal.SIGKILL)   # flock and its sleep: the child holds the lock too
        holder.wait()
    assert ci_remote(world).returncode == 0   # free again


def test_wait_queues_behind_the_lock(world):
    proj, home, env = world
    holder = subprocess.Popen(["flock", str(home / "mml-runner/lock"), "sleep", "2"])
    time.sleep(0.5)
    try:
        r = ci_remote(world, "--wait", "20")
        assert r.returncode == 0, r.stdout + r.stderr
    finally:
        holder.wait()


def test_other_host_and_revs(world):
    proj, home, env = world
    first = head(proj)
    (proj / "x.txt").write_text("x")
    run(GIT + ["-C", str(proj), "add", "-A"], check=True)
    run(GIT + ["-C", str(proj), "commit", "-q", "-m", "second"], check=True)
    r = ci_remote(world, "--host", "second", "--rev", first)
    assert r.returncode == 0, r.stdout + r.stderr
    assert f"testing {first[:8]} on second" in r.stdout and "jobs 3" in r.stdout
    args = (proj / "build/ci_remote" / first[:8] / "00-args.log").read_text()
    assert f"rev={first}" in args
    assert run(["git", "-C", str(home / "mml-runner/repo"), "rev-parse", "HEAD"]).stdout.strip() == head(proj)   # tool rev = HEAD
    r = ci_remote(world, "--rev", first, "--tool-rev", first)
    assert r.returncode == 0 and run(["git", "-C", str(home / "mml-runner/repo"), "rev-parse", "HEAD"]).stdout.strip() == first


def test_old_kept_trees_are_removed_new_ones_kept(world):
    proj, home, env = world
    ci = home / "mml-runner/ci"
    for name, age in (("old-run", 5), ("fresh-run", 0)):
        (ci / name).mkdir()
        (ci / (name + ".logs")).mkdir()
        t = os.stat(ci).st_mtime - age * 86400
        os.utime(ci / name, (t, t))
        os.utime(ci / (name + ".logs"), (t, t))
    assert ci_remote(world).returncode == 0
    assert not (ci / "old-run").exists() and not (ci / "old-run.logs").exists()
    assert (ci / "fresh-run").exists() and (ci / "fresh-run.logs").exists()


@pytest.mark.parametrize("args,msg", [
    (["--host", "nope"], "unknown host 'nope'"),
    (["--rev", "doesnotexist"], "not a commit"),
    (["--tool-rev", "doesnotexist"], "not a commit"),
    (["--wait", "soon"], "--wait needs a number"),
    (["--steps", "a; rm -rf /"], "unusable list"),
    (["--steps"], "--steps needs an argument"),
    (["--frobnicate"], "unknown argument"),
])
def test_usage_errors(world, args, msg):
    r = ci_remote(world, *args)
    assert r.returncode == 2 and msg in r.stderr
    proj, home, env = world
    assert not (home / "ssh-commands.txt").exists()      # nothing went to the host


def test_warns_about_uncommitted_changes(world):
    proj, home, env = world
    (proj / "dirty.txt").write_text("x")
    r = ci_remote(world)
    assert r.returncode == 0 and "uncommitted changes" in r.stderr


def test_help():
    r = run([str(ROOT / "tools/ci_remote.sh"), "--help"])
    assert r.returncode == 0 and "Usage: tools/ci_remote.sh" in r.stdout


# --- runner_setup.sh: what is checkable without a host ---------------------------------------------------------------------

def test_setup_usage_errors():
    exe = str(ROOT / "tools/runner_setup.sh")
    assert run([exe, "--help"]).returncode == 0
    r = run([exe])
    assert r.returncode == 2 and "a host name is needed" in r.stderr
    r = run([exe, "nohost"], env=dict(os.environ, PYTHON=sys.executable))
    assert r.returncode == 2 and "unknown host 'nohost'" in r.stderr
    r = run([exe, "a", "b"])
    assert r.returncode == 2 and "one host only" in r.stderr

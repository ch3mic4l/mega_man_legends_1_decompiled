"""Tests for tools/ci_remote.sh, tools/ci_remote_run.sh, tools/runner_hosts.py, tools/runner_setup.sh's argument handling and
the --steps option of tools/ci_local.sh (task m7-runner1).

No real host is touched: `CI_REMOTE_SSH` names a fake ssh that runs the remote command on THIS machine, in a fake home directory
(the real `git push` into a bare mirror there, the real remote half of the script, a stub tools/ci_local.sh that prints what the real
one prints). ci_local.sh itself runs in a scratch repo with a stub `make` that only records its targets.
"""
import contextlib
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import ready_clock  # noqa: E402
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
    shutil.copy(ROOT / "tools/mml_temp.py", repo / "tools/mml_temp.py")
    shutil.copy(ROOT / "tools/farm_gate.py", repo / "tools/farm_gate.py")
    (repo / ".venv/bin").mkdir(parents=True)
    py = repo / ".venv/bin/python"
    py.write_text(f'#!/bin/sh\nexec "{sys.executable}" "$@"\n')
    py.chmod(0o755)
    (repo / ".gitignore").write_text("disks/\n")
    run(["git", "init", "-q", str(repo)], check=True)
    run(GIT + ["-C", str(repo), "add", "-A"], check=True)
    run(GIT + ["-C", str(repo), "commit", "-q", "-m", "x"], check=True)
    (repo / "disks/us").mkdir(parents=True)
    (repo / "disks/us/MEGAMAN_LEGENDS.chd").write_text("x")
    bindir = tmp_path / "stubbin"
    bindir.mkdir()
    make = bindir / "make"
    make.write_text('#!/usr/bin/env bash\necho "$*" >>"$MAKE_LOG"\nprintf "%s\\n" "$TMPDIR" >>"$MAKE_LOG.tmpdirs"\n'
                    'touch "$TMPDIR/stub-make" || exit 2\n[ -z "$FAIL_STEP" ] || [ "$1" != "$FAIL_STEP" ]\n')
    os.chmod(make, 0o755)
    env = dict(os.environ, PATH=f"{bindir}:{os.environ['PATH']}", MAKE_LOG=str(tmp_path / "make.log"), XDG_CACHE_HOME=str(tmp_path / "cache"),
               MML_TMPDIR=str(tmp_path / "temp root"))
    return repo, env, tmp_path


def ci_local(local_repo, *args):
    repo, env, tmp = local_repo
    r = run([str(repo / "tools/ci_local.sh"), "--dir", str(tmp / "wt"), *args], cwd=repo, env=env)
    targets = (tmp / "make.log").read_text().split("\n") if (tmp / "make.log").exists() else []
    return r, [t for t in targets if t]


@pytest.mark.parametrize("fail_step", ["", "extract"])
def test_ci_local_steps_use_and_clean_their_managed_tmpdir(local_repo, fail_step):
    _, env, tmp = local_repo
    env["FAIL_STEP"] = fail_step
    result, _ = ci_local(local_repo)
    assert result.returncode == bool(fail_step)
    used = {Path(line) for line in (tmp / "make.log.tmpdirs").read_text().splitlines()}
    assert len(used) == 1
    path, = used
    assert path.parent == Path(env["MML_TMPDIR"]) and not path.exists()
    assert (tmp / "wt").exists() == bool(fail_step)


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
@pytest.mark.parametrize("inside_mjs", [False, True])
def test_ci_local_steps(local_repo, args, pc, inside_mjs):
    _, env, _ = local_repo
    env.pop("MJS_NODE", None)
    env.pop("MJS_JOB_ID", None)
    if inside_mjs:
        env["MJS_JOB_ID"] = "synthetic-job"
    r, targets = ci_local(local_repo, *args)
    assert r.returncode == 0, r.stdout + r.stderr
    assert targets == BASE + [p + "-mjs" if not inside_mjs and p in ("pc-test", "pc-san-test") else p for p in pc]
    assert f"PASS (setup, tools, extract, build, check, hygiene{''.join(', ' + p for p in pc)}, clean tree)" in r.stdout


@pytest.mark.parametrize("args", [["--steps", "bogus"], ["--steps", "pc-test,nope"], ["--steps"], ["--steps", ""]])
def test_ci_local_steps_rejected(local_repo, args):
    r, targets = ci_local(local_repo, *args)
    assert r.returncode == 2 and targets == []
    assert "ci_local:" in r.stderr


# pc-farm-build then the disc checks (m7-farmfirst3): a stub .venv/bin/python (committed: the worktree is a fresh checkout) answers
# pc_farm_build.py with $FARM_LINE and logs every call; a stub ninja on PATH logs too. After a farm PASS no configure_pc.py, no Ninja
# and no make for the disc checks may run here: each check runs its script --no-build on the fetched programs.
PY_STUB = """#!/usr/bin/env bash
[[ $1 != */tools/farm_gate.py ]] || exit 0  # this synthetic suite explicitly opts in
echo "$*" >>"$PY_LOG"
case "$1" in tools/pc/pc_farm_build.py) echo "$FARM_LINE"; [[ $FARM_LINE != *"NO VERDICT"* ]] || exit 2; [[ $FARM_LINE != *FAIL* ]] ;; esac
"""
DISC = ["pc-cd", "pc-xa", "pc-data", "pc-gtelib"]


def farm_repo(local_repo):
    repo, env, tmp = local_repo
    py = repo / ".venv/bin/python"
    py.parent.mkdir(parents=True, exist_ok=True)
    py.write_text(PY_STUB)
    os.chmod(py, 0o755)
    run(GIT + ["-C", str(repo), "add", "-A"], check=True)
    run(GIT + ["-C", str(repo), "commit", "-q", "-m", "stub python"], check=True)
    ninja = Path(env["PATH"].split(":")[0]) / "ninja"
    ninja.write_text('#!/usr/bin/env bash\necho "$*" >>"$NINJA_LOG"\n')
    os.chmod(ninja, 0o755)
    env.update(PY_LOG=str(tmp / "py.log"), NINJA_LOG=str(tmp / "ninja.log"))
    return repo, env, tmp


def logged(path):
    return [line for line in path.read_text().split("\n") if line] if path.exists() else []


def test_ci_local_farm_pass_disc_checks_no_build(local_repo):
    repo, env, tmp = farm_repo(local_repo)
    env["FARM_LINE"] = "pc-farm-build: PASS (abc: job 1 on n, 38 programs, build 1 s wall, peak 1 MB, fetched 1.0 MB)"
    r, targets = ci_local(local_repo, "--steps", "pc-farm-build,pc-cd,pc-xa,pc-data,pc-gtelib")
    assert r.returncode == 0, r.stdout + r.stderr
    assert targets == BASE                                   # make ran none of the disc checks (their wrapper runs configure_pc.py)
    py = logged(tmp / "py.log")
    assert py == ["tools/pc/pc_farm_build.py --local-in-window"] + [f"tools/pc/{s[3:]}_check.py --no-build" for s in DISC]
    assert not any("configure_pc" in line for line in py)
    assert logged(tmp / "ninja.log") == []
    assert "PASS (setup, tools, extract, build, check, hygiene, pc-farm-build, pc-cd, pc-xa, pc-data, pc-gtelib, clean tree)" in r.stdout


def test_ci_local_farm_pass_other_steps_reuse(local_repo):
    repo, env, tmp = farm_repo(local_repo)
    env["MJS_NODE"] = "synthetic-worker"
    env["FARM_LINE"] = "pc-farm-build: PASS (abc: job 1 on n, 38 programs, build 1 s wall, peak 1 MB, fetched 1.0 MB)"
    r, targets = ci_local(local_repo, "--steps", "pc-farm-build,pc-test,pc-cd")
    assert r.returncode == 0, r.stdout + r.stderr
    assert targets == BASE + ["-o pc -o pc-san pc-test"]
    assert logged(tmp / "py.log")[1:] == ["tools/pc/cd_check.py --no-build"]


def test_ci_local_local_build_keeps_make(local_repo):
    # a LOCAL PASS built here inside the window: the later steps keep `make -o pc -o pc-san` (the behaviour before m7-farmfirst3)
    repo, env, tmp = farm_repo(local_repo)
    env["FARM_LINE"] = "pc-farm-build: LOCAL PASS (window + farm unreachable)"
    r, targets = ci_local(local_repo, "--steps", "pc-farm-build,pc-cd,pc-gtelib")
    assert r.returncode == 0, r.stdout + r.stderr
    assert targets == BASE + ["-o pc -o pc-san pc-cd", "-o pc -o pc-san pc-gtelib"]
    assert logged(tmp / "py.log") == ["tools/pc/pc_farm_build.py --local-in-window"]


def test_ci_local_farm_fail_stops(local_repo):
    repo, env, tmp = farm_repo(local_repo)
    env["FARM_LINE"] = "pc-farm-build: FAIL (ninja build/pc)"
    r, targets = ci_local(local_repo, "--steps", "pc-farm-build,pc-cd")
    assert r.returncode == 1, r.stdout + r.stderr
    assert targets == BASE and logged(tmp / "py.log") == ["tools/pc/pc_farm_build.py --local-in-window"]


def test_ci_local_farm_no_verdict_is_exit_3_and_its_own_line(local_repo):
    # m7-tiptest1: a farm build queued past its deadline is no verdict, not a failure: exit 3 and `ci_local: <sha>: NO VERDICT (...)`
    repo, env, tmp = farm_repo(local_repo)
    env["FARM_LINE"] = ("pc-farm-build: NO VERDICT: queued 14400 s (job x never started before the 14400 s deadline, --where any; it is cancelled) "
                        "(nothing was built here; retry the farm)")
    r, targets = ci_local(local_repo, "--steps", "pc-farm-build,pc-test-farm")
    assert r.returncode == 3, r.stdout + r.stderr
    assert targets == BASE                                   # nothing after the step without a verdict
    assert re.search(r"^ci_local: [0-9a-f]+: NO VERDICT \(pc-farm-build: queued 14400 s \(job x never started", r.stdout, re.M), r.stdout
    assert not re.search(r"^ci_local: [0-9a-f]+: (PASS|FAIL)", r.stdout, re.M)


def test_ci_local_functest_no_verdict_through_make_is_exit_3(local_repo):
    # make exits 2 for any failed recipe: the step's log decides (functest_farm's `pc-functest FARM: NO VERDICT:` line)
    repo, env, tmp = farm_repo(local_repo)
    env["FARM_LINE"] = "pc-farm-build: PASS (abc: job 1 on n, 38 programs, build 1 s wall, peak 1 MB, fetched 1.0 MB)"
    make = Path(env["PATH"].split(":")[0]) / "make"
    make.write_text(make.read_text() + '[[ "$*" != *pc-test-farm* ]] || { echo "pc-functest FARM: NO VERDICT: deadline: 3 of 24 job(s) still queued"; exit 2; }\n')
    r, targets = ci_local(local_repo, "--steps", "pc-farm-build,pc-test-farm")
    assert r.returncode == 3, r.stdout + r.stderr
    assert "NO VERDICT (pc-test-farm: deadline: 3 of 24 job(s) still queued)" in r.stdout


def test_ci_local_a_real_failure_with_no_verdict_text_elsewhere_stays_a_failure(local_repo):
    repo, env, tmp = farm_repo(local_repo)
    env["FARM_LINE"] = "pc-farm-build: FAIL (ninja build/pc: NO VERDICT: is not at the line start)"
    r, _ = ci_local(local_repo, "--steps", "pc-farm-build")
    assert r.returncode == 1 and re.search(r"^ci_local: [0-9a-f]+: FAIL \(pc-farm-build", r.stdout, re.M), r.stdout[-600:]


# --- tools/servbot_ci_local_check.sh (Servbot's farmtest check): PASS, FAIL, NO VERDICT, still running ---------------------------------

def check(tmp_path, out, rc):
    o, e = tmp_path / "out", tmp_path / "exit"
    o.write_text(out)
    if rc is not None:
        e.write_text(f"{rc}\n")
    r = run([str(ROOT / "tools/servbot_ci_local_check.sh"), "abc123", str(e), str(o)])
    return r.returncode, r.stdout.splitlines()[0] if r.stdout else ""


def test_farmtest_check_reads_each_verdict(tmp_path):
    head = "ci_local: testing abc in /w (logs: /w.logs)\n"
    assert check(tmp_path, head, None) == (2, "")                                                  # still running
    assert check(tmp_path, head + "ci_local: abc: PASS (setup, clean tree) in 2s, worktree removed\n", 0) == (0, "farmtest abc123: PASS (logs: /w.logs)")
    rc, line = check(tmp_path, head + "ci_local: abc: FAIL (pc-test-farm, exit 2), log: x, worktree kept: /w\n", 1)
    assert rc == 1 and line.startswith("farmtest abc123 exit 1: FAIL (pc-test-farm") and "NO VERDICT" not in line
    rc, line = check(tmp_path, head + "ci_local: pc-farm-build ... NO VERDICT (exit 2), log: l\n"
                     "ci_local: abc: NO VERDICT (pc-farm-build: queued 14400 s (job x never started)), log: l, worktree kept: /w\n", 3)
    assert (rc, line) == (1, "farmtest abc123: NO VERDICT: pc-farm-build: queued 14400 s (job x never started) (exit 3) (logs: /w.logs)")
    assert check(tmp_path, head, 3)[0] == 1                                                         # exit 3 with no line: a failure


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


@contextlib.contextmanager
def lock_held(home):
    """The runner's lock, held by another process from here until `ready_clock.release` (or the end of the block), however late the test is."""
    lock = str(home / "mml-runner/lock")
    with ready_clock.held(["flock", lock, "cat"]) as holder:
        ready_clock.wait_ready(lambda: subprocess.run(["flock", "-n", lock, "true"]).returncode != 0)
        yield holder


@contextlib.contextmanager
def ci_remote_started(world, *args):
    """ci_remote.sh in the background, in a session of its own; stopped with everything it started if the block fails."""
    proj, home, env = world
    p = subprocess.Popen([str(proj / "tools/ci_remote.sh"), *args], cwd=proj, env=env, text=True, stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE, start_new_session=True)
    try:
        yield p
    finally:
        if p.poll() is None:
            os.killpg(p.pid, signal.SIGKILL)
        p.communicate()


LATE = pytest.mark.parametrize("late", [0, 5])      # 5: the test process loses the machine for that long at each step of its own


@LATE
def test_busy_host(world, late):
    proj, home, env = world
    with lock_held(home):
        time.sleep(late)
        with ci_remote_started(world) as p:
            out, err = p.communicate(timeout=ready_clock.GUARD)
        assert p.returncode == 2 and "busy" in err, out + err
    assert ci_remote(world).returncode == 0   # free again


@LATE
def test_wait_queues_behind_the_lock(world, late):
    """The holder lets go only when the contender is blocked on the lock (the kernel's own list says so), so it has queued; --wait is a
    guard here, longer than the test's own."""
    proj, home, env = world
    with lock_held(home) as holder:
        time.sleep(late)
        with ci_remote_started(world, "--wait", str(int(2 * ready_clock.GUARD))) as p:
            ready_clock.wait_ready(lambda: ready_clock.lock_waited_for(holder.pid) or p.poll() is not None)
            assert p.poll() is None, "it did not wait for the held lock: " + "".join(p.communicate())
            time.sleep(late)
            assert p.poll() is None and ready_clock.lock_waited_for(holder.pid)
            ready_clock.release(holder)
            out, err = p.communicate(timeout=ready_clock.GUARD)
            assert p.returncode == 0, out + err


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


# --- runner_setup.sh --check changes nothing on the host ------------------------------------------------------------------

STUB_GCC = "#!/bin/sh\n" + 'case "$1" in -dumpversion) echo "$STUB_GCC_MAJOR".3.0 ;; -dumpfullversion) echo "$STUB_GCC_MAJOR".3.0 ;; esac\n'


def snapshot(root):
    """Every path under root with its type, mode, mtime and contents (or link target): any mutation shows."""
    snap = {}
    for dirpath, dirnames, filenames in os.walk(root):
        for name in dirnames + filenames:
            p = Path(dirpath) / name
            if name == "ssh-commands.txt":   # the fake ssh's own log, not the script's doing
                continue
            st = p.lstat()
            if p.is_symlink():
                body = os.readlink(p)
            elif p.is_file():
                body = p.read_bytes()
            else:
                body = None
            snap[str(p.relative_to(root))] = (st.st_mode, st.st_mtime_ns, body)
    return snap


@pytest.fixture
def setup_world(tmp_path):
    """A scratch project with the real runner_setup.sh, a fake disc image, a fake host home and stub gcc-13 tools first on PATH."""
    proj = tmp_path / "proj"
    for rel in ("tools/runner_setup.sh", "tools/runner_hosts.py"):
        (proj / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(ROOT / rel, proj / rel)
    (proj / "config").mkdir()
    shutil.copy(ROOT / "config/runners.yaml", proj / "config/runners.yaml")
    (proj / "disks/us").mkdir(parents=True)
    (proj / "disks/us/MEGAMAN_LEGENDS.chd").write_text("not a disc")
    home = tmp_path / "home"
    home.mkdir()
    stubs = tmp_path / "stubs"
    stubs.mkdir()
    for name in ("gcc", "gcc-13", "g++-13", "cpp-13", "gcov-13"):
        (stubs / name).write_text(STUB_GCC)
        os.chmod(stubs / name, 0o755)
    ssh = tmp_path / "fake_ssh"
    ssh.write_text(FAKE_SSH)
    os.chmod(ssh, 0o755)
    name = runner_hosts.load(ROOT / "config/runners.yaml")[0]["name"]
    env = dict(os.environ, CI_REMOTE_SSH=str(ssh), FAKE_HOME=str(home), PYTHON=sys.executable, PATH=f"{stubs}:{os.environ['PATH']}")
    return proj, home, stubs, name, env


def setup_check(setup_world, major):
    proj, home, stubs, name, env = setup_world
    return run([str(proj / "tools/runner_setup.sh"), name, "--check"], cwd=proj, env=dict(env, STUB_GCC_MAJOR=str(major)))


def stale_bin(home):
    """A bin/ a set-up host would have had under an older gcc: links, a wrapper, and a stray file."""
    b = home / "mml-runner/bin"
    b.mkdir(parents=True)
    (b / "g++").symlink_to("/nonexistent/g++-13")
    (b / "gcc").write_text("#!/bin/sh\nexec /old/gcc-13 \"$@\"\n")
    os.chmod(b / "gcc", 0o755)
    (b / "stray").write_text("x")
    return b


@pytest.mark.parametrize("major", [13, 11])
@pytest.mark.parametrize("bin_state", ["absent", "stale", "empty"])
def test_setup_check_changes_nothing(setup_world, major, bin_state):
    proj, home, stubs, name, env = setup_world
    if bin_state == "stale":
        stale_bin(home)
    elif bin_state == "empty":
        (home / "mml-runner/bin").mkdir(parents=True)
    before = snapshot(home)
    r = setup_check(setup_world, major)
    assert r.returncode == 1, r.stdout + r.stderr   # a bare host is incomplete
    assert snapshot(home) == before                 # not a file created, removed, relinked, rewritten or chmodded
    assert not (home / "mml-runner/bin").exists() or bin_state != "absent"
    # the gcc block reports instead
    if major == 11 and bin_state != "empty":
        assert "MISSING: gcc-13 links and the -Wno-error=maybe-uninitialized wrapper" in r.stdout
    if major == 13 and bin_state == "stale":
        assert "MISSING: stale files in" in r.stdout
    if major == 13 and bin_state != "stale":
        assert "gcc 13, no shim" in r.stdout and "stale files" not in r.stdout


def gcc_block():
    """The body's compiler block, taken from the script itself."""
    text = (ROOT / "tools/runner_setup.sh").read_text()
    a = text.index('echo "gcc for the PC build"')
    return text[a:text.index('echo "pyenv and CPython')]


def run_gcc_block(setup_world, major, mode):
    proj, home, stubs, name, env = setup_world
    script = (
        'set -euo pipefail\nMODE=%s R="$HOME/mml-runner" missing=0\n'
        'note() { echo "  $*"; }\nmiss() { echo "  MISSING: $*"; missing=1; }\n'
        'need_sudo() { echo "unexpected sudo: $*" >&2; exit 3; }\n%s\nexit "$missing"\n' % (mode, gcc_block()))
    return run(["bash", "-c", script], env=dict(env, HOME=str(home), STUB_GCC_MAJOR=str(major)))


def test_gcc_block_run_then_check_agree(setup_world):
    """Run mode builds the links and wrapper; check mode then finds them right, and still changes nothing."""
    proj, home, stubs, name, env = setup_world
    r = run_gcc_block(setup_world, 11, "check")
    assert r.returncode == 1 and not (home / "mml-runner/bin").exists()
    r = run_gcc_block(setup_world, 11, "run")
    assert r.returncode == 0, r.stdout + r.stderr
    b = home / "mml-runner/bin"
    assert sorted(p.name for p in b.iterdir()) == ["cpp", "g++", "gcc", "gcov"]
    assert (b / "gcc").read_text().endswith(f'exec {stubs}/gcc-13 "$@" -Wno-error=maybe-uninitialized\n') and os.access(b / "gcc", os.X_OK)
    assert os.readlink(b / "g++") == f"{stubs}/g++-13"
    before = snapshot(home)
    r = run_gcc_block(setup_world, 11, "check")
    assert r.returncode == 0 and "MISSING" not in r.stdout, r.stdout + r.stderr
    assert snapshot(home) == before
    # a file edited behind the setup's back is reported, not repaired
    (b / "gcc").write_text("#!/bin/sh\nexec gcc-13 \"$@\"\n")
    before = snapshot(home)
    r = run_gcc_block(setup_world, 11, "check")
    assert r.returncode == 1 and "MISSING: gcc-13 links" in r.stdout and snapshot(home) == before
    # a new gcc 13 makes the shims stale: run removes them, check only says so
    r = run_gcc_block(setup_world, 13, "check")
    assert r.returncode == 1 and "stale files" in r.stdout and snapshot(home) == before
    assert run_gcc_block(setup_world, 13, "run").returncode == 0 and list(b.iterdir()) == []


# --- the apt list follows the release; a gcc 13+ distro carries no PPA ----------------------------------------------------

def fuse_block():
    """fuse_pkg() and the APT list, taken from the script itself."""
    text = (ROOT / "tools/runner_setup.sh").read_text()
    a = text.index("fuse_pkg() {")
    return text[a:text.index('echo "apt packages"')]


def apt_list(release):
    script = ('RELEASE=%s\n%s\nprintf "%%s\\n" $APT\n' % (release, fuse_block().replace('RELEASE="$(. /etc/os-release && echo "$VERSION_ID")"', "")))
    r = run(["bash", "-c", script])
    assert r.returncode == 0, r.stderr
    return r.stdout.split()


@pytest.mark.parametrize("release,pkg,other", [("22.04", "libfuse2", "libfuse2t64"), ("24.04", "libfuse2t64", "libfuse2"),
                                               ("26.04", "libfuse2t64", "libfuse2"), ("20.04", "libfuse2", "libfuse2t64")])
def test_apt_list_follows_the_release(release, pkg, other):
    pkgs = apt_list(release)
    assert pkg in pkgs and other not in pkgs and "ninja-build" in pkgs


def test_setup_check_reports_libfuse_by_release(setup_world):
    """This box is 24.04 or newer: the fake host is asked for libfuse2t64, never libfuse2."""
    rel = dict(l.split("=", 1) for l in Path("/etc/os-release").read_text().splitlines() if "=" in l)["VERSION_ID"].strip('"')
    if tuple(int(x) for x in rel.split(".")) < (24, 4):
        pytest.skip("needs a 24.04+ box")
    r = setup_check(setup_world, 13)
    assert "libfuse2 " not in r.stdout.replace("libfuse2t64", "") + " "


def ppa_dir(tmp_path, names):
    d = tmp_path / "sources.list.d"
    d.mkdir()
    for n in names:
        (d / n).write_text("deb http://ppa.launchpadcontent.net/ubuntu-toolchain-r/test/ubuntu noble main\n")
    return d


@pytest.mark.parametrize("name", ["ubuntu-toolchain-r-ubuntu-test-noble.sources", "ubuntu-toolchain-r-ubuntu-test-jammy.list"])
def test_gcc_block_ppa_on_a_gcc13_distro(setup_world, tmp_path, name):
    """gcc 13+: check names a leftover PPA and changes nothing; run removes it (sudo stubbed to a logger)."""
    proj, home, stubs, _name, env = setup_world
    d = ppa_dir(tmp_path, [name, "other.list"])
    sudo = stubs / "sudo"
    sudo.write_text('#!/bin/sh\necho "sudo $*" >>"$HOME/sudo-log.txt"\n[ "$1" = -n ] && exit 0\n[ "$1" = rm ] && shift && exec rm "$@"\nexit 0\n')
    os.chmod(sudo, 0o755)
    env = dict(env, APT_SOURCES_DIR=str(d))
    script = lambda mode: ('set -euo pipefail\nMODE=%s R="$HOME/mml-runner" missing=0\n'
                           'note() { echo "  $*"; }\nmiss() { echo "  MISSING: $*"; missing=1; }\n'
                           'need_sudo() { :; }\n%s\nexit "$missing"\n' % (mode, gcc_block()))
    r = run(["bash", "-c", script("check")], env=dict(env, HOME=str(home), STUB_GCC_MAJOR="13"))
    assert r.returncode == 1 and "MISSING: the ubuntu-toolchain-r PPA" in r.stdout and name in r.stdout, r.stdout + r.stderr
    assert (d / name).exists()
    r = run(["bash", "-c", script("run")], env=dict(env, HOME=str(home), STUB_GCC_MAJOR="13"))
    assert r.returncode == 0 and "removed the ubuntu-toolchain-r PPA" in r.stdout, r.stdout + r.stderr
    assert sorted(p.name for p in d.iterdir()) == ["other.list"]
    r = run(["bash", "-c", script("check")], env=dict(env, HOME=str(home), STUB_GCC_MAJOR="13"))
    assert r.returncode == 0 and "MISSING" not in r.stdout


def test_gcc_block_ppa_is_kept_when_gcc_is_old(setup_world, tmp_path):
    """gcc < 13 needs the PPA: nothing is said about it, nothing removed."""
    proj, home, stubs, _name, env = setup_world
    d = ppa_dir(tmp_path, ["ubuntu-toolchain-r-ubuntu-test-jammy.list"])
    script = ('set -euo pipefail\nMODE=run R="$HOME/mml-runner" missing=0\nnote() { echo "  $*"; }\nmiss() { echo "  MISSING: $*"; missing=1; }\n'
              'need_sudo() { echo "unexpected sudo: $*" >&2; exit 3; }\n%s\nexit "$missing"\n' % gcc_block())
    r = run(["bash", "-c", script], env=dict(env, HOME=str(home), STUB_GCC_MAJOR="11", APT_SOURCES_DIR=str(d)))
    assert r.returncode == 0 and "PPA" not in r.stdout, r.stdout + r.stderr
    assert (d / "ubuntu-toolchain-r-ubuntu-test-jammy.list").exists()


def test_ci_local_closes_its_lease_before_removing_its_scratch():
    # m7-dualpath1fix1: on NFS (farm job scratch) the still-open .lease leaves a .nfsXXXX file, clean-ci fails and set -e
    # makes every ci_local run exit 1; the EXIT trap closes the lease fd first.
    text = (ROOT / "tools/ci_local.sh").read_text()
    body = text[text.index("cleanup_scratch() {"):text.index("trap cleanup_scratch EXIT")]
    assert body.index('exec {temp_fd}>&-') < body.index("clean-ci")

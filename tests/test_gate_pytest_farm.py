"""tools/orch/gate_pytest_farm.py against a fake Remote (no network, no farm, no pytest run there): remote shell commands run with `bash -c` here in
a temporary runs folder; `cd DIR && farm ...` goes to a small fake farm that "runs" a job by writing what job.sh would leave (w/<item>/status,
rc, pytest.log, junit.xml). Covered: PASS (results fetched, the folder gone, the keys), a failing shard (exit 1), a job without an rc (time limit:
a failing shard whose log names it), a `lost` job resubmitted once with the next key and a second loss (no verdict), a failed setup (no verdict),
an unreachable farm (no verdict, nothing made), Ctrl-C (own jobs cancelled, folder gone), what the upload holds (git archive: tracked files
only), and the shard plan. tools/orch/gate_pytest.sh's split and fallback: test_gate_pytest_sh_*."""
import importlib.util
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tarfile
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
if "functest_farm" in sys.modules:      # one module object (and one FarmError) for every test file
    ff = sys.modules["functest_farm"]
else:
    spec = importlib.util.spec_from_file_location("functest_farm", ROOT / "tools/pc/functest_farm.py")
    ff = importlib.util.module_from_spec(spec)
    sys.modules["functest_farm"] = ff
    spec.loader.exec_module(ff)
spec = importlib.util.spec_from_file_location("gate_pytest_farm", ROOT / "tools/orch/gate_pytest_farm.py")
gpf = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gpf)

needs_zstd = pytest.mark.skipif(not (os.access("/home/linuxbrew/.linuxbrew/bin/zstd", os.X_OK) or __import__("shutil").which("zstd")),
                                reason="no zstd")


class FakeFarm:
    def __init__(self):
        self.jobs = {}
        self.calls = []
        self.unreachable = False
        self.lose = {}                  # item -> how many of its attempts end `lost`
        self.fail_items = set()         # shards whose pytest exits 1
        self.no_rc = set()              # shards whose job hits the time limit (no rc)
        self.setup_fails = False
        self.cancel_on_wait = False
        self.uploads = []               # the archive's member names
        self.archive_rev = ""
        self.shard_revs = {}
        self.ls_hide = set()            # job ids `farm ls -a` no longer shows (pushed past its 2,001-record cap)
        self.ls_filler = 0              # other lanes' records `farm ls -a` shows first

    def farm(self, cwd, argv):
        self.calls.append(argv)
        cmd = argv[0]
        if cmd == "run":
            key = argv[argv.index("--key") + 1]
            old = [j for j in self.jobs.values() if j["key"] == key]
            if old:
                return 0, f"{old[0]['id']}\n".encode(), ""
            jid = f"job{len(self.jobs) + 1:04d}"
            job = argv[argv.index("bash") + 2:]            # bash job.sh MODE ARG...
            item = "setup" if job[0] == "setup" else job[1]
            n = sum(1 for j in self.jobs.values() if j["item"] == item)
            rec = {"id": jid, "key": key, "cwd": cwd, "state": "done", "exit": 0, "node": "newfarm", "reason": None, "item": item,
                   "submitted": time.time()}
            self.jobs[jid] = rec
            w = Path(cwd) / "w" / item
            w.mkdir(parents=True, exist_ok=True)
            if n < self.lose.get(item, 0):
                rec.update(state="lost", exit=143, reason="farm agent restarted - please resubmit")
                (w / "job.log").write_text("half\n")
            elif item == "setup":
                (w / "job.log").write_text("== setup\n" + ("== FAILED: uv pip install\n" if self.setup_fails else ""))
                (w / "status").write_text("fail uv pip install\n" if self.setup_fails else "ok\n")
                if self.setup_fails:
                    rec.update(state="failed", exit=1, reason="exit code 1")
            elif item in self.no_rc:
                rec.update(state="failed", exit=None, reason="time limit 50m reached")
                (w / "job.log").write_text("== shard\n")
            else:
                assert (Path(cwd) / "shards" / item).is_file() and (Path(cwd) / "job.sh").is_file() and (Path(cwd) / "src.tar.zst").is_file()
                bad = item in self.fail_items
                (w / "pytest.log").write_text("FAILED tests/test_a.py::test_x\n1 failed, 3 passed in 1.0s\n" if bad else "4 passed in 1.0s\n")
                (w / "rc").write_text("1\n" if bad else "0\n")
                rev = self.shard_revs.get(item, self.archive_rev)
                if rev is not None:
                    (w / "rev").write_text(rev + "\n")
                (w / "junit.xml").write_text("<testsuites/>\n")
                (w / "status").write_text(f"ok {1 if bad else 0} 1 1000\n")
            return 0, f"{jid}\n".encode(), ""
        if cmd == "wait":
            if self.cancel_on_wait:
                raise ff.Cancelled()
            return 0, b"", ""
        if cmd == "ls":
            recs = [{"id": f"other{i}", "key": f"x-{i}", "cwd": "/elsewhere", "state": "done"} for i in range(self.ls_filler)]
            recs += [r for r in self.jobs.values() if r["id"] not in self.ls_hide]
            recs = recs[:ff.LS_ALL_CAP]
            if "--active" in argv:
                recs = [r for r in recs if r["state"] in ("queued", "running")]
            return 0, json.dumps(recs).encode(), ""
        if cmd == "cancel":
            self.jobs[argv[-1]]["state"] = "cancelled"
            return 0, b"", ""
        return 2, b"", f"fake farm: unknown {argv}\n"


class FakeRemote(ff.Remote):
    def __init__(self, fake, sig=None):
        super().__init__([], "fake", sig, lambda m: None)
        self.fake = fake

    def run(self, cmd, stdin_path=None, timeout=120):
        if self.fake.unreachable:
            return 255, b"", "ssh: connect to host chris port 22: No route to host"
        m = re.match(r"^cd (\S+) && for j in (.*?); do printf '%s ' \"\$j\"; farm status \"\$j\" --json \|\| exit; echo; done$", cmd)
        if m:
            return 0, "".join(f"{j} {json.dumps(self.fake.jobs.get(j))}\n" for j in shlex.split(m.group(2))).encode(), ""
        m = re.match(r"^cd (\S+) && farm (.*)$", cmd)
        if m:
            return self.fake.farm(shlex.split(m.group(1))[0], shlex.split(m.group(2)))
        if stdin_path and str(stdin_path).endswith("src.tar.zst"):
            zstd = __import__("shutil").which("zstd") or "/home/linuxbrew/.linuxbrew/bin/zstd"
            raw = subprocess.run([zstd, "-dc", str(stdin_path)], capture_output=True, check=True).stdout
            self.fake.uploads = subprocess.run(["tar", "-tf", "-"], input=raw, capture_output=True, check=True).stdout.decode().split()
            self.fake.archive_rev = subprocess.run(["git", "get-tar-commit-id"], input=raw, capture_output=True, text=False,
                                                   check=True).stdout.decode().strip()
        stdin = open(stdin_path, "rb") if stdin_path else subprocess.DEVNULL
        try:
            p = subprocess.run(["bash", "-c", cmd], stdin=stdin, capture_output=True)
        finally:
            if stdin_path:
                stdin.close()
        return p.returncode, p.stdout, p.stderr.decode()


@pytest.fixture
def env(tmp_path, monkeypatch):
    tree = tmp_path / "tree"
    (tree / "tests").mkdir(parents=True)
    for n in ("a", "b", "c"):
        (tree / f"tests/test_{n}.py").write_text("def test_x():\n    pass\n")
    (tree / ".gitignore").write_text("/extract/\n")
    (tree / "extract").mkdir()
    (tree / "extract/GAME.BIN").write_text("game data\n")
    g = ["git", "-c", "user.name=t", "-c", "user.email=t@localhost"]
    subprocess.run(["git", "init", "-q"], cwd=tree, check=True)
    subprocess.run([*g, "add", "-A"], cwd=tree, check=True)
    subprocess.run([*g, "commit", "-q", "-m", "t"], cwd=tree, check=True)
    runs = (tmp_path / "runs").resolve()
    out = tmp_path / "out"
    fake = FakeFarm()
    monkeypatch.setattr(ff, "Remote", lambda ssh, host, sig, log: FakeRemote(fake, sig))
    monkeypatch.setenv("GATE_PYTEST_FARM_FAST", "1")
    times = tmp_path / "times.tsv"
    times.write_text("60\ttests/test_a.py\n60\ttests/test_b.py\n5\ttests/test_c.py\n")

    def main(*files, extra=()):
        files = files or ("tests/test_a.py", "tests/test_b.py", "tests/test_c.py")
        return gpf.legacy_main(["--runs-dir", str(runs), "--tag", "", "--out", str(out), "--times", str(times), *extra, *files], root=tree)

    return {"tree": tree, "runs": runs, "out": out, "fake": fake, "main": main}


def run_dirs(env):
    return sorted(p.name for p in env["runs"].iterdir()) if env["runs"].exists() else []


def keys(env):
    return [c[c.index("--key") + 1] for c in env["fake"].calls if c[0] == "run"]


@needs_zstd
def test_job_sh_keeps_pytest_scratch_out_of_home(tmp_path):
    home = tmp_path / "home"
    home.mkdir()
    job = tmp_path / "job"
    python = job / ".venv/bin/python"
    python.parent.mkdir(parents=True)
    python.write_text(f'#!/bin/sh\nexec {shlex.quote(sys.executable)} "$@"\n')
    python.chmod(0o755)
    (job / "shards").mkdir()
    (job / "shards/farm00").write_text("test_probe.py\n")
    (job / "job.sh").write_text(gpf.JOB_SH)
    shutil.copyfile(ROOT / "tools/mml_temp.py", job / "mml_temp.py")
    tree = tmp_path / "tree"
    tree.mkdir()
    probe = tree / "test_probe.py"
    probe.write_text(
        "import os\n"
        "from pathlib import Path\n\n"
        "def test_scratch(tmp_path):\n"
        "    root = Path(os.environ['MML_TMPDIR'])\n"
        "    assert root == Path.cwd().parent / 'tmp'\n"
        "    assert tmp_path.is_relative_to(root)\n"
    )
    zstd = shutil.which("zstd") or "/home/linuxbrew/.linuxbrew/bin/zstd"
    subprocess.run(["git", "init", "-q"], cwd=tree, check=True)
    subprocess.run(["git", "add", probe.name], cwd=tree, check=True)
    subprocess.run(["git", "-c", "user.name=gate", "-c", "user.email=gate@localhost",
                    "commit", "-qm", "probe"], cwd=tree, check=True)
    rev = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=tree, text=True)
    archive = subprocess.run(["git", "archive", "HEAD"], cwd=tree, capture_output=True, check=True)
    subprocess.run([zstd, "-q", "-o", "src.tar.zst"], input=archive.stdout, cwd=job, check=True)

    env = {
        **os.environ,
        "PATH": f"{Path(zstd).parent}:{os.environ['PATH']}",
        "HOME": str(home),
        "TMPDIR": str(home),
        "MML_TMPDIR": str(home / "inherited"),
        "PYTEST_DISABLE_PLUGIN_AUTOLOAD": "1",
    }
    result = subprocess.run(["bash", "job.sh", "shard", "farm00", "20"], cwd=job, env=env,
                            capture_output=True, text=True, timeout=30)

    assert result.returncode == 0, result.stdout + result.stderr
    assert not list(home.iterdir())
    work = job / "w/farm00"
    assert (work / "rc").read_text() == "0\n", (work / "pytest.log").read_text()
    assert (work / "rev").read_text() == rev


@needs_zstd
def test_pass_fetches_every_shard_and_deletes_the_folder(env, capsys):
    assert env["main"]() == 0
    out, err = capsys.readouterr()
    assert "gate-pytest-farm: PASS (" in out and "2 shards, 0 failed" in out
    assert sorted(p.name for p in env["out"].iterdir()) == [
        f"farm{i:02d}{suffix}" for i in range(2) for suffix in ("", ".log", ".rc", ".rev", ".xml")
    ]
    assert (env["out"] / "farm00.rc").read_text() == "0\n"
    rev = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=env["tree"], text=True)
    assert (env["out"] / "farm00.rev").read_text() == (env["out"] / "farm01.rev").read_text() == rev
    k = keys(env)
    assert len(k) == 3 and k[0].startswith("mml-gpt-") and k[0].endswith("-setup-a1") and all(x.endswith("-a1") for x in k)
    runs = [c for c in env["fake"].calls if c[0] == "run"]
    assert all("--where" in c and "nfs" in c and "--no-venv" in c for c in runs)
    assert run_dirs(env) == []
    # the upload: tracked files only (git archive), never the ignored game folder
    assert "tests/test_a.py" in env["fake"].uploads and not any(u.startswith("extract") for u in env["fake"].uploads)


@needs_zstd
@pytest.mark.parametrize("rev", [None, "0" * 40])
def test_a_numeric_exit_with_no_matching_archive_revision_has_no_verdict(env, capsys, rev):
    env["fake"].shard_revs["farm01"] = rev
    assert env["main"]() == 2
    assert f"no verdict (farm01: archive revision {rev or '(missing)'} !=" in capsys.readouterr().out
    assert not (env["out"] / "farm01.rc").exists() and run_dirs(env) == []


@needs_zstd
def test_a_failing_shard_is_a_verdict(env, capsys):
    env["fake"].fail_items = {"farm00"}
    assert env["main"]() == 1
    out, err = capsys.readouterr()
    assert "gate-pytest-farm: FAIL (" in out and "1 failed" in out
    assert (env["out"] / "farm00.rc").read_text() == "1\n" and "1 failed" in (env["out"] / "farm00.log").read_text()
    assert run_dirs(env) == []


@needs_zstd
def test_a_job_without_an_rc_is_a_failing_shard_naming_why(env, capsys):
    env["fake"].no_rc = {"farm01"}
    assert env["main"]() == 1
    log = (env["out"] / "farm01.log").read_text()
    assert (env["out"] / "farm01.rc").read_text() == "1\n" and "time limit 50m reached" in log.splitlines()[-1]


@needs_zstd
def test_a_lost_job_is_resubmitted_once_with_the_next_key(env, capsys):
    env["fake"].lose = {"farm00": 1, "setup": 1}
    assert env["main"]() == 0
    out, err = capsys.readouterr()
    k = keys(env)
    assert len(k) == 5 and sum(x.endswith("-a2") for x in k) == 2
    assert [x[:-3] for x in k if x.endswith("-a2")] == [x[:-3] for x in k if x.endswith("-a1") and ("setup" in x or "farm00" in x)]
    assert "(farm00) lost on newfarm (exit 143, reason 'farm agent restarted - please resubmit'): resubmitting once (attempt 2" in err
    assert run_dirs(env) == []


@needs_zstd
def test_a_second_loss_gives_no_verdict(env, capsys):
    env["fake"].lose = {"farm01": 2}
    assert env["main"]() == 2
    out, err = capsys.readouterr()
    assert "gate-pytest-farm: no verdict (" in out and "lost again on attempt 2" in out
    assert len(keys(env)) == 4 and run_dirs(env) == []


@needs_zstd
def test_a_failed_setup_gives_no_verdict(env, capsys):
    env["fake"].setup_fails = True
    assert env["main"]() == 2
    out, err = capsys.readouterr()
    assert "the setup job (venv) failed" in out and "uv pip install" in err
    assert len(keys(env)) == 1 and run_dirs(env) == []


def test_unreachable_gives_no_verdict_and_makes_nothing(env, capsys):
    env["fake"].unreachable = True
    assert env["main"]() == 2
    out, err = capsys.readouterr()
    assert "gate-pytest-farm: no verdict (farm unreachable" in out
    assert env["fake"].calls == [] and run_dirs(env) == []


@needs_zstd
def test_ctrl_c_cancels_its_own_jobs_and_deletes_the_folder(env, capsys):
    env["fake"].cancel_on_wait = True
    orig = env["fake"].farm

    def farm(cwd, argv):                # the setup job still runs when Ctrl-C arrives
        r = orig(cwd, argv)
        if argv[0] == "run":
            env["fake"].jobs[r[1].decode().strip()]["state"] = "running"
        return r
    env["fake"].farm = farm
    assert env["main"]() == 130
    assert env["fake"].jobs["job0001"]["state"] == "cancelled"
    assert ["cancel", "--wait", "--timeout", "60", "job0001"] in env["fake"].calls and run_dirs(env) == []


def test_bad_files_are_refused(env, capsys):
    assert env["main"]("tests/test_nope.py") == 2 and env["fake"].calls == []
    assert env["main"]("extract/GAME.BIN") == 2


def test_plan_balances_longest_first():
    t = {"a": 100, "b": 90, "c": 50, "d": 40, "e": 5}
    s = gpf.plan(list(t), t, target=100)
    assert len(s) == 3 and sorted(sum(t[f] for f in x) for x in s) == [90, 95, 100]
    assert gpf.plan(["a"], {}, shards=4) == [["a"]]
    assert len(gpf.plan([f"f{i}" for i in range(40)], {}, target=10)) == gpf.MAX_SHARDS


# --- tools/orch/gate_pytest.sh: the split by config/gate_pytest.tsv, the farm verdict, the local-window fallback and the retries ----------

FAKE_PYTEST = r"""#!/bin/bash
# fake pytest: records its files, fails when one of them holds FAIL; KILL in a file: its runner (the shard's subshell) dies, no rc written
for a in "$@"; do case $a in tests/*) grep -q KILL "$a" && kill -9 $(ps -o ppid= -p $PPID) $PPID;; esac; done
for a in "$@"; do case $a in tests/*) echo "$a" >> "$GP_RAN";; esac; done
for a in "$@"; do case $a in tests/*) grep -q FAIL "$a" && { echo "FAILED $a::t"; echo "1 failed in 0.1s"; exit 1; };; esac; done
for ((i=1; i<$#; i++)); do
  if [[ ${!i} = --basetemp ]]; then
    next=$((i + 1))
    printf '%s\n' "${!next}" >> "$GP_BASETEMPS"
  fi
done
# FLAKY in a file: it fails the first time only (a marker beside $GP_RAN remembers)
for a in "$@"; do case $a in tests/*) grep -q FLAKY "$a" && [ ! -e "$GP_RAN.flaked" ] && { touch "$GP_RAN.flaked"; echo "FAILED $a::t_flaky"; echo "1 failed in 0.1s"; exit 1; };; esac; done
echo "$# passed in 0.1s"
"""
FAKE_FARM = r"""#!/bin/bash
# fake gate_pytest_farm.py: --out DIR --rev R --times T FILE...; $GP_FARM_RC: 0 pass, 1 one failing shard, 2 no verdict,
# crash (a traceback, exit 1, no results), partial (exit 0 but only the first file's shard fetched), norc (exit 1, a shard without rc),
# norcpass (exit 0 and PASS, a shard without rc); $GP_FARM_RC2, when set, is the mode from the second call on (the retry)
echo try >> "$GP_FARM_CALLS"; echo "$4" >> "$GP_FARM_CALLS.rev"
# GP_MOVE: the branch moves while the first try runs (a commit lands on HEAD)
[ -n "$GP_MOVE" ] && git commit -q --allow-empty -m moved
[ -n "$GP_FARM_RC2" ] && [ "$(wc -l < "$GP_FARM_CALLS")" -ge 2 ] && GP_FARM_RC=$GP_FARM_RC2
out=$2; rev=$4; shift 6
[ "$GP_FARM_RC" = 2 ] && { echo "gate_pytest_farm: error: farm unreachable" >&2; echo "gate-pytest-farm: no verdict (farm unreachable)"; exit 2; }
# die: the coordinator (farm_part, this runner's parent) is killed before it records any result or fallback (review m7-retrolint3fix P1)
[ "$GP_FARM_RC" = die ] && { kill -9 $PPID; exit 1; }
printf '%s\n' "$rev" > "$out/farm00.rev"
# stale: no verdict (exit 2) but a complete set of rc-0 shards left, in a folder that cannot be written (it cannot be cleared either);
# pubfail: no verdict, and a folder farml0 beside the results blocks the fallback shard lists (review m7-retrolint3fix2 P1)
[ "$GP_FARM_RC" = stale ] && { printf '%s\n' "$@" > "$out/farm00"; echo "$# passed" > "$out/farm00.log"; echo 0 > "$out/farm00.rc"; chmod a-w "$out"
  echo "gate_pytest_farm: cleanup: rm failed" >&2; echo "gate-pytest-farm: no verdict (cleanup)"; exit 2; }
[ "$GP_FARM_RC" = pubfail ] && { mkdir -p "$(dirname "$out")/farml0"; echo "gate-pytest-farm: no verdict (farm unreachable)"; exit 2; }
[ "$GP_FARM_RC" = crash ] && { echo "FileNotFoundError: [Errno 2] No such file or directory: 'zstd'" >&2; exit 1; }
[ "$GP_FARM_RC" = partial ] && { echo "$1" > "$out/farm00"; echo "1 passed" > "$out/farm00.log"; echo 0 > "$out/farm00.rc"; echo "gate-pytest-farm: PASS (fake)"; exit 0; }
[ "$GP_FARM_RC" = norcpass ] && { printf '%s\n' "$@" > "$out/farm00"; echo "$# passed" > "$out/farm00.log"; echo "gate-pytest-farm: PASS (fake)"; exit 0; }
[ "$GP_FARM_RC" = norc ] && { printf '%s\n' "$@" > "$out/farm00"; echo "1 failed" > "$out/farm00.log"; echo "gate-pytest-farm: FAIL (fake)"; exit 1; }
printf '%s\n' "$@" > "$out/farm00"; echo "$# passed in 1.0s" > "$out/farm00.log"; echo 0 > "$out/farm00.rc"
[ "$GP_FARM_RC" = otherrev ] && printf '%s0000000000000000000000000000\n' "${rev:0:12}" > "$out/farm00.rev"
[ "$GP_FARM_RC" = norev ] && rm "$out/farm00.rev"
[ "$GP_FARM_RC" = nosummary ] && exit 0
case "$GP_FARM_RC" in
  split|swapped)
    a=$1 b=$2
    [ "$GP_FARM_RC" = swapped ] && { a=$2; b=$1; }
    printf '%s\n' "$a" > "$out/farm00"
    printf '%s\n' "$b" > "$out/farm01"
    cp "$out/farm00.rev" "$out/farm01.rev"
    cp "$out/farm00.log" "$out/farm01.log"
    cp "$out/farm00.rc" "$out/farm01.rc"
    ;;
esac
case "$GP_FARM_RC" in otherrev|norev|split|swapped|merged) echo "gate-pytest-farm: PASS (fake)"; exit 0;; esac
[ "$GP_FARM_RC" = flaky ] && [ "$(wc -l < "$GP_FARM_CALLS")" = 1 ] && { printf 'FAILED tests/test_a.py::t_net\n1 failed in 1.0s\n' > "$out/farm00.log"; echo 1 > "$out/farm00.rc"; echo "gate-pytest-farm: FAIL (fake)"; exit 1; }
[ "$GP_FARM_RC" = 1 ] && { printf 'FAILED tests/test_a.py::t_bad\n1 failed in 1.0s\n' > "$out/farm00.log"; echo 1 > "$out/farm00.rc"; echo "gate-pytest-farm: FAIL (fake)"; exit 1; }
echo "gate-pytest-farm: PASS (fake)"; [ "$GP_FARM_RC" = flaky ] && exit 0; exit $GP_FARM_RC
"""


@pytest.fixture
def shenv(tmp_path):
    t = tmp_path / "repo"
    for d in ("tools/orch", "tests", "config", ".team/orch"):
        (t / d).mkdir(parents=True)
    (t / "tools/orch/gate_pytest.sh").write_text((ROOT / "tools/orch/gate_pytest.sh").read_text())
    shutil.copy(ROOT / "tools/mml_temp.py", t / "tools/mml_temp.py")
    shutil.copy(ROOT / "tools/orch/gate_pytest_farm.py", t / "tools/orch")
    (t / "tools/pc").symlink_to(ROOT / "tools/pc", target_is_directory=True)
    (t / "tools/local_window.py").write_text((ROOT / "tools/local_window.py").read_text())
    (t / ".venv").symlink_to(ROOT / ".venv")
    for n in ("a", "b", "c", "pc_shutdown", "team_sh"):
        (t / f"tests/test_{n}.py").write_text("ok\n")
    (t / "config/gate_pytest.tsv").write_text("file\tclass\treason\ntests/test_a.py\tfarm\tx\ntests/test_b.py\tfarm\tx\ntests/test_c.py\tlocal\textract/\n")
    subprocess.run(["git", "init", "-q"], cwd=t, check=True)
    subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", "base"], cwd=t, check=True)
    for name, body in (("pytest", FAKE_PYTEST), ("farm", FAKE_FARM)):
        p = tmp_path / name
        p.write_text(body)
        p.chmod(0o755)
    e = dict(os.environ, GATE_PYTEST_PYTEST=str(tmp_path / "pytest"), GATE_PYTEST_FARM=str(tmp_path / "farm"), GATE_PYTEST_RETRY_SECS="0",
             GATE_PYTEST_TRIES="2", GP_RAN=str(tmp_path / "ran"), GP_FARM_CALLS=str(tmp_path / "calls"), GP_FARM_RC="0",
             LOCAL_WINDOW_NOW="invalid-policy-clock", GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t",
             GIT_COMMITTER_EMAIL="t@t")
    log = tmp_path / "gate.log"

    scratch = tmp_path / "temp root"
    e.update(MML_TMPDIR=str(scratch), GP_BASETEMPS=str(tmp_path / "basetemps"))

    def run(**kw):
        r = subprocess.run(["bash", str(t / "tools/orch/gate_pytest.sh"), str(log)], env={**e, **kw}, capture_output=True, text=True, timeout=120)
        ran = sorted(set((tmp_path / "ran").read_text().split())) if (tmp_path / "ran").exists() else []
        calls = len((tmp_path / "calls").read_text().split()) if (tmp_path / "calls").exists() else 0
        return r.returncode, log.read_text(), ran, calls
    return {"repo": t, "run": run, "scratch": scratch, "basetemps": tmp_path / "basetemps"}


def test_gate_pytest_sh_gives_each_local_shard_its_own_cleaned_basetemp(shenv):
    rc, _, _, _ = shenv["run"]()
    bases = list(map(Path, shenv["basetemps"].read_text().splitlines()))
    assert rc == 0 and len(set(bases)) == len(bases) == 2
    assert all(base.parent.parent == shenv["scratch"] for base in bases)
    assert not list(shenv["scratch"].glob("mml-*"))


def test_gate_pytest_sh_cleans_scratch_on_invalid_revision(shenv):
    rc, log, _, _ = shenv["run"](GATE_PYTEST_REV="missing")
    assert rc and "names no commit" in log
    assert not list(shenv["scratch"].glob("mml-*"))


def test_gate_pytest_sh_farm_files_go_to_the_farm_the_rest_runs_here(shenv):
    rc, log, ran, calls = shenv["run"]()
    assert rc == 0 and calls == 1
    assert ran == ["tests/test_c.py", "tests/test_pc_shutdown.py"]                  # the farm's files never ran here; team_sh is out
    assert "gate-pytest farm00 (2 files): rc 0: 2 passed in 1.0s" in log
    assert "gate-pytest shard0 (1 files): rc 0:" in log and "gate-pytest shardS (1 files): rc 0:" in log


def test_gate_pytest_sh_a_failing_farm_shard_fails_twice_and_keeps_both_logs(shenv):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="1")
    assert rc == 1 and calls == 2 and "gate-pytest farm00 (2 files): rc 1: 1 failed in 1.0s" in log
    assert "FLAKY: farm00 tests/test_a.py::t_bad FAILED twice (retry rc 1: gate-pytest-farm: FAIL (fake))" in log
    kept = sorted(p.name for p in (shenv["repo"] / ".team/orch").iterdir())
    assert len(kept) == 2 and all(k.startswith("gate-pytest-farm00-") for k in kept) and sum(k.endswith("-retry.log") for k in kept) == 1


def test_gate_pytest_sh_a_flaky_farm_shard_passes_on_retry_and_is_named(shenv):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="flaky")
    assert rc == 0 and calls == 2 and "gate-pytest farm00 (2 files): rc 1:" in log
    assert "FLAKY: farm00 tests/test_a.py::t_net failed once, passed on retry" in log
    kept = [p.name for p in (shenv["repo"] / ".team/orch").iterdir()]
    assert len(kept) == 1 and kept[0].startswith("gate-pytest-farm00-") and "FAILED tests/test_a.py::t_net" in (shenv["repo"] / ".team/orch" / kept[0]).read_text()


@pytest.mark.parametrize("mode,why", [("partial", "farm00: file list differs from the required shard"),
                                      ("norcpass", "farm00: no exit code")])
def test_gate_pytest_sh_an_incomplete_farm_retry_that_says_pass_keeps_the_gate_failing(shenv, mode, why):
    # review m7-loopfix1 P2: a complete failing first attempt, then a retry that exits 0 with PASS but without every file's verdict
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="1", GP_FARM_RC2=mode)
    assert rc == 1 and calls == 2 and "passed on retry" not in log
    assert f"FLAKY: farm00 tests/test_a.py::t_bad FAILED twice (retry rc 2: the farm gave no verdict on the retry (exit 0, incomplete results: {why}))" in log


def test_gate_pytest_sh_a_retry_with_a_different_full_revision_cannot_pass(shenv):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="1", GP_FARM_RC2="otherrev")
    assert rc == 1 and calls == 2 and "passed on retry" not in log
    assert "FAILED twice (retry rc 2:" in log and "farm00: archive revision" in log


@pytest.mark.parametrize("mode,diagnostic", [("split", ""), ("merged", "missing required shard farm01"),
                                           ("swapped", "file list differs from the required shard")])
def test_gate_pytest_sh_requires_each_planned_shard_even_with_full_file_coverage(shenv, mode, diagnostic):
    times = shenv["repo"] / ".team/orch/pytest-times.tsv"
    times.write_text("70\ttests/test_a.py\n60\ttests/test_b.py\n")
    rc, log, ran, calls = shenv["run"](GP_FARM_RC=mode)
    if diagnostic:
        assert rc == 1 and calls == 2 and diagnostic in log and "(0 recorded): no verdict" in log
        assert "gate-pytest farm00 (" not in log
    else:
        assert rc == 0 and calls == 1 and "gate-pytest farm01 (1 files): rc 0" in log


@pytest.mark.parametrize("mode,diagnostic", [("otherrev", "farm00: archive revision"),
                                           ("norev", "archive revision (missing)"),
                                           ("nosummary", "its last line disagree")])
def test_gate_pytest_sh_rejects_complete_lists_without_revision_and_verdict(shenv, mode, diagnostic):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC=mode)
    assert rc == 1 and calls == 2 and diagnostic in log and "(0 recorded): no verdict" in log
    assert "gate-pytest farm00 (" not in log


def test_gate_pytest_sh_a_flaky_local_shard_passes_on_retry_and_a_broken_one_fails_twice(shenv):
    (shenv["repo"] / "tests/test_c.py").write_text("FLAKY\n")
    rc, log, ran, calls = shenv["run"]()
    assert rc == 0 and "FLAKY: shard0 tests/test_c.py::t_flaky failed once, passed on retry" in log
    (shenv["repo"] / "tests/test_c.py").write_text("FAIL\n")
    rc, log, ran, calls = shenv["run"]()
    assert rc == 1 and "FLAKY: shard0 tests/test_c.py::t FAILED twice (retry rc 1: 1 failed in 0.1s)" in log


@pytest.mark.parametrize("now", ["2026-11-02T05:30", "2026-12-01T10:00", "2026-11-01T21:00"])
def test_gate_pytest_sh_no_verdict_at_any_hour_runs_the_farm_files_here(shenv, now):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="2", LOCAL_WINDOW_NOW=now)
    assert rc == 0 and calls == 1 and "inside the local window" in log
    assert ran == ["tests/test_a.py", "tests/test_b.py", "tests/test_c.py", "tests/test_pc_shutdown.py"]
    assert "gate-pytest farml0 (1 files): rc 0" in log and "gate-pytest farml1 (1 files): rc 0" in log


def test_gate_pytest_sh_invalid_policy_clock_retries_the_farm_then_fails(shenv):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="2")
    assert rc == 1 and calls == 2 and "retry the farm in 0 min (try 1)" in log
    assert "the farm gave no verdict after 2 tries" in log and "gate-pytest none (2 files): rc 2: no farm verdict" in log
    assert "tests/test_a.py" not in ran


@pytest.mark.parametrize("mode", ["crash", "partial", "norc"])
def test_gate_pytest_sh_a_runner_crash_or_partial_results_is_no_verdict(shenv, mode):
    # review m7-gatefarm1 P1: a runner that exits 0/1 without a complete set of shard results must never give a green gate
    rc, log, ran, calls = shenv["run"](GP_FARM_RC=mode)
    assert rc == 1 and calls == 2 and "incomplete results" in log
    assert "the farm gave no verdict after 2 tries" in log and "gate-pytest none (2 files): rc 2: no farm verdict" in log
    assert "tests/test_a.py" not in ran and "tests/test_b.py" not in ran


def test_gate_pytest_sh_a_moving_branch_keeps_one_revision_for_the_try_and_the_retry(shenv, tmp_path):
    # m7-retrolint3 (immutable revision input): HEAD was resolved per call, so a retry after a commit landed tested another revision
    base = subprocess.run(["git", "rev-parse", "HEAD"], cwd=shenv["repo"], capture_output=True, text=True).stdout.strip()
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="flaky", GP_MOVE="1")
    moved = subprocess.run(["git", "rev-parse", "HEAD"], cwd=shenv["repo"], capture_output=True, text=True).stdout.strip()
    assert rc == 0 and calls == 2 and moved != base
    assert (tmp_path / "calls.rev").read_text().split() == [base, base]


def test_gate_pytest_sh_a_given_branch_is_resolved_once_before_the_first_submit(shenv, tmp_path):
    # review m7-retrolint3 P2: GATE_PYTEST_REV went to the farm as given, so a branch name was re-resolved per try; it is now one commit
    repo = shenv["repo"]
    subprocess.run(["git", "branch", "lane9"], cwd=repo, check=True)
    subprocess.run(["git", "checkout", "-q", "lane9"], cwd=repo, check=True)
    base = subprocess.run(["git", "rev-parse", "HEAD"], cwd=repo, capture_output=True, text=True).stdout.strip()
    rc, log, ran, calls = shenv["run"](GATE_PYTEST_REV="lane9", GP_FARM_RC="flaky", GP_MOVE="1")   # lane9 moves during the first try
    moved = subprocess.run(["git", "rev-parse", "lane9"], cwd=repo, capture_output=True, text=True).stdout.strip()
    assert rc == 0 and moved != base and (tmp_path / "calls.rev").read_text().split() == [base, base]


def test_gate_pytest_sh_a_given_revision_that_names_no_commit_fails_before_any_submit(shenv, tmp_path):
    rc, log, ran, calls = shenv["run"](GATE_PYTEST_REV="1" * 40)
    assert rc == 1 and calls == 0 and f"gate-pytest: GATE_PYTEST_REV={'1' * 40} names no commit" in log


def test_gate_pytest_sh_a_local_shard_without_an_exit_code_fails_the_gate(shenv):
    # m7-retrolint3 (every shard accounted for): a local shard whose runner died left no .rc and was skipped, so the gate passed
    (shenv["repo"] / "tests/test_c.py").write_text("KILL\n")
    rc, log, ran, calls = shenv["run"]()
    assert rc == 1 and "gate-pytest shard0: no exit code (its runner died): no verdict" in log


def test_gate_pytest_sh_a_fallback_farm_shard_without_an_exit_code_fails_the_gate(shenv):
    # review m7-retrolint3 P1: inside the window the farm's files run here as farmlN; a farmlN runner that died left no .rc and was
    # skipped, so the gate passed with a farm-assigned file untested
    (shenv["repo"] / "tests/test_a.py").write_text("KILL\n")
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="crash", LOCAL_WINDOW_NOW="2026-11-02T05:30")
    assert rc == 1 and re.search(r"gate-pytest farml[01]: no exit code \(its runner died\): no verdict", log)


@pytest.mark.parametrize("now", ["2026-11-02T12:00", "2026-11-02T05:30"])
def test_gate_pytest_sh_a_dead_farm_coordinator_fails_the_gate(shenv, now):
    # review m7-retrolint3fix P1: the coordinator died after clearing the farm results and before recording a fallback; the farm files
    # had neither a farm result nor a fallback .rc, and the gate passed on the local shards alone
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="die", LOCAL_WINDOW_NOW=now)
    assert rc == 1 and calls == 1 and ran == ["tests/test_c.py", "tests/test_pc_shutdown.py"]
    assert "gate-pytest: the farm coordinator exited 137: no verdict" in log
    assert "gate-pytest: the farm files' recorded verdicts do not cover the 2 farm files exactly once (0 recorded): no verdict" in log


@pytest.mark.parametrize("now", ["2026-11-02T12:00", "2026-11-02T05:30"])
def test_gate_pytest_sh_a_rejected_try_s_stale_complete_results_never_count(shenv, now):
    # review m7-retrolint3fix2 P1: a no-verdict runner left complete rc-0 shards in a folder the coordinator could not clear (nor
    # publish the fallback lists into); the coordinator returned 0 and the final coverage check counted the rejected try's shards
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="stale", LOCAL_WINDOW_NOW=now)
    assert rc == 1 and calls == 1 and ran == ["tests/test_c.py", "tests/test_pc_shutdown.py"]
    assert "gate-pytest: farm try 1: cannot clear its rejected results: no verdict" in log
    assert "gate-pytest: the farm coordinator exited 1: no verdict" in log
    assert "(0 recorded): no verdict" in log and "gate-pytest farm00" not in log


def test_gate_pytest_sh_a_fallback_that_cannot_be_published_fails_the_coordinator(shenv):
    # review m7-retrolint3fix2 P1: the fallback shard lists could not be written, and the coordinator still returned 0
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="pubfail", LOCAL_WINDOW_NOW="2026-11-02T05:30")
    assert rc == 1 and calls == 1 and ran == ["tests/test_c.py", "tests/test_pc_shutdown.py"]
    assert "gate-pytest: cannot publish the fallback shard lists: no verdict" in log
    assert "gate-pytest: the farm coordinator exited 1: no verdict" in log


def test_gate_pytest_sh_a_runner_crash_inside_the_window_runs_the_farm_files_here(shenv):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="crash", LOCAL_WINDOW_NOW="2026-11-02T05:30")
    assert rc == 0 and calls == 1 and "incomplete results (missing required shard farm00)" in log
    assert ran == ["tests/test_a.py", "tests/test_b.py", "tests/test_c.py", "tests/test_pc_shutdown.py"]


def running_on_submit(env, hide=False):
    orig = env["fake"].farm

    def farm(cwd, argv):                # the setup job still runs when Ctrl-C arrives
        r = orig(cwd, argv)
        if argv[0] == "run":
            jid = r[1].decode().strip()
            env["fake"].jobs[jid]["state"] = "running"
            if hide:
                env["fake"].ls_hide.add(jid)
        return r
    env["fake"].farm = farm


@needs_zstd
def test_cleanup_cancels_an_own_running_job_beyond_the_listing_cap(env, capsys):
    # review m7-gatefarm1 P1: `farm ls -a --active` caps before it filters; an own running job pushed past the cap must still be
    # cancelled (asked for by id) before the run folder (its upload) is deleted
    env["fake"].cancel_on_wait = True
    env["fake"].ls_filler = ff.LS_ALL_CAP
    running_on_submit(env, hide=True)
    assert env["main"]() == 130
    assert env["fake"].jobs["job0001"]["state"] == "cancelled"
    assert ["cancel", "--wait", "--timeout", "60", "job0001"] in env["fake"].calls and run_dirs(env) == []


@needs_zstd
def test_cleanup_keeps_the_folder_when_a_job_is_not_confirmed_ended(env, capsys):
    env["fake"].cancel_on_wait = True
    running_on_submit(env, hide=True)
    orig = env["fake"].farm
    env["fake"].farm = lambda cwd, argv: (0, b"", "") if argv[0] == "cancel" else orig(cwd, argv)     # cancel "succeeds", job runs on
    assert env["main"]() == 2
    out, err = capsys.readouterr()
    assert "jobs still active: job0001" in err and len(run_dirs(env)) == 1


@needs_zstd
def test_cleanup_keeps_the_folder_after_an_unanswered_submit_on_a_capped_listing(env, capsys):
    env["fake"].ls_filler = ff.LS_ALL_CAP
    orig = env["fake"].farm

    def farm(cwd, argv):                # the job starts but every reply is lost; the capped listing cannot show it
        r = orig(cwd, argv)
        if argv[0] == "run":
            jid = r[1].decode().strip()
            env["fake"].jobs[jid]["state"] = "running"
            env["fake"].ls_hide.add(jid)
            return 255, b"", "ssh: connection reset"
        return r
    env["fake"].farm = farm
    assert env["main"]() == 2
    out, err = capsys.readouterr()
    assert "cannot rule out a running job" in err and len(run_dirs(env)) == 1


@needs_zstd
def test_an_uncaught_runner_exception_exits_2(env, capsys, monkeypatch):
    monkeypatch.setattr(gpf.shutil, "which", lambda n: "/nonexistent/zstd")
    assert env["main"]() == 2
    out, err = capsys.readouterr()
    assert "gate-pytest-farm: no verdict (crashed: FileNotFoundError" in out and run_dirs(env) == []


def test_no_farm_file_passes_silently_without_a_build_or_game_input():
    # review m7-gatefarm1 P2: a test that returns early when build/, expected/, objdiff or game data is missing counts as passed in the
    # farm's game-free archive, so the skip-count check cannot see the lost coverage; such a file must be class `local`
    guard = re.compile(r"^\s*(if|elif) .*(ROOT|build|expected|extract|asm/|objdiff|OBJDIFF|disks|assets).*(exists\(|is_file\(|is_dir\(|isfile|isdir)")
    rows = [l.split("\t") for l in (ROOT / "config/gate_pytest.tsv").read_text().splitlines() if l and not l.startswith(("#", "file\t"))]
    bad = []
    for f in (r[0] for r in rows if r[1] == "farm"):
        lines = (ROOT / f).read_text().splitlines()
        for i, l in enumerate(lines):
            if guard.match(l):
                nxt = " ".join(x.strip() for x in lines[i:i + 3])
                if re.search(r"\b(return|continue|pass)\b", nxt) and "skip" not in nxt:
                    bad.append(f"{f}:{i + 1}")
    assert bad == []


def test_gate_default_runs_all_classes_locally(shenv):
    rc, log, ran, calls = shenv["run"](MML_FARM='')
    assert rc == 0, log
    assert calls == 0
    assert {'tests/test_a.py', 'tests/test_b.py', 'tests/test_c.py'} <= set(ran)

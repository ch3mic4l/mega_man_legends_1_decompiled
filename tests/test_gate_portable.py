"""m7-gatefarm2: a gate's code half (tip/final and the commit gate's code-only job) is a real `--portable` MJS job.

Its submission carries `--portable` and only its staged `--input`s (the staged folder, one per content-addressed layer
(m7-toollayers1), the verified snapshot and any reviewer verdicts); the job's argv names only those inputs by base name (no
/mjs path, no image, no --home-only). The commit gate's
portable job is still recognised as commit-check evidence, a split plan's verdict is unchanged, and a standard tool the job's
host lacks fails as `MJS GAP: ... needs standard X` (exit 2), never a PASS. Invented trees; no MJS job, no git bundle."""
import json
import shutil
import os
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import gate  # noqa: E402
import gateplan  # noqa: E402
import portable_code  # noqa: E402
import portable_code_entry  # noqa: E402
import run as runner  # noqa: E402

R, B = "a" * 40, "b" * 40
TIPS = [("mml1-1.0", "1" * 40), ("lane6", "6" * 40)]
SPLIT = "split-" + "c" * 64
FARM = {"tests/test_farm_a.py"}
NINJA_JOB = ("bash", "-c", "set -o pipefail\nninja")


# the four tool layers (m7-toollayers1); the submodules travel in a code-subs-<sha> folder (m7-thinbundle1, m7-lane3land1)
LAYER_NAMES = [f"tools-{n}-{c * 64}" for n, c in (("python", "1"), ("venv", "2"), ("binutils", "3"), ("psxcc", "4"))]


def prepared(base, sha=R, refs=(), command=("bash", "-c", "ninja"), snap=SPLIT, digest="d" * 64):
    """What a finished preparation job leaves under BASE (portable_code.prepare's outputs, invented bytes): (key, staged,
    [layer folders], record). The key uses the real image tag, as run.py does."""
    # Callers supply the original argv. The staged record holds the worker command.
    command = runner.pipeline_command(command)
    key = portable_code.prep_key(sha, refs, command, snap, digest, runner.image_tag())
    sums = b"0" * 64 + b"  manifest.json\n"
    stage_digest = portable_code.sha256(sums)
    out = base / key                                    # m7-prepfarm1: everything in the job's own per-key folder
    staged = out / ("code-" + stage_digest)
    staged.mkdir(parents=True)
    (staged / "SHA256SUMS").write_bytes(sums)
    for name in ("manifest.json", "repo.bundle", "entry.sh", "entry.py"):
        (staged / name).write_bytes(b"x")
    (staged / "layers.txt").write_text("".join(n + "\n" for n in LAYER_NAMES))
    folders = []
    for name in LAYER_NAMES:                            # m7-toollayers1: one plain folder per layer, only layer.tar
        (out / name).mkdir()
        (out / name / "layer.tar").write_bytes(b"t" * 10)
        folders.append(out / name)
    rec = {"format": portable_code.PREP_FORMAT, "key": key, "rev": sha, "refs": portable_code.norm_refs(sha, refs),
           "command": list(command), "snapshot": snap, "staged": staged.name, "digest": stage_digest,
           "layers": [{"name": n, "size": 10} for n in LAYER_NAMES], "layers_size": 40, "staged_size": 5}
    (out / "record.json").write_text(json.dumps(rec))
    return key, staged, folders, rec


def fake_host(tmp_path, monkeypatch, wait_rc=0, keys=None):
    """run.py's host side with MJS faked: `mjs run` returns one job per --key (as MJS does), `mjs wait` WAIT_RC. Staging,
    the closure and check_layout fail the test if the host calls them. Returns (calls, snapshot folder)."""
    monkeypatch.setattr(runner.game_data, "STORE", tmp_path / "cold")
    snap = tmp_path / "snapshots" / SPLIT
    snap.mkdir(parents=True, exist_ok=True)
    monkeypatch.setenv("MML_CODEPREP_DIR", str(tmp_path / "prep-base"))
    monkeypatch.setattr(runner, "git", lambda *a, **kw: a[-1].split("^")[0] if a[0] == "rev-parse" else "")
    monkeypatch.setattr(runner.codesnap, "resolve", lambda sha, root: (snap, "d" * 64, "split"))
    monkeypatch.setattr(runner.subprocess, "check_output", lambda *a, **kw: (ROOT / "requirements.txt").read_bytes())
    monkeypatch.setattr(runner, "publish_all", lambda items, ref, audit=True: 0)
    monkeypatch.setattr(runner, "submodules", lambda *a: iter(()))
    monkeypatch.setattr(runner, "record_submission", lambda *a: None)
    for name in ("stage", "check_layout"):
        monkeypatch.setattr(portable_code, name, lambda *a, _n=name, **k: pytest.fail(f"host ran portable_code.{_n}"))
    for name in ("code_layers", "build_layer", "close_libraries", "write_tar", "sub_layer", "sha256_file"):
        monkeypatch.setattr(portable_code.layers, name, lambda *a, _n=name, **k: pytest.fail(f"host ran layers.{_n}"))
    keys = {} if keys is None else keys
    calls = []
    real_run = subprocess.run

    def run(args, **kw):
        if args[:2] == ["git", "show"]:
            return real_run(args, **kw)
        calls.append(list(args))
        if args[:2] == ["mjs", "wait"]:
            return subprocess.CompletedProcess(args, wait_rc)
        if args[:2] == ["mjs", "run"] and "--portable" not in args:
            key = args[args.index("--key") + 1]
            keys.setdefault(key, f"261210-00000{len(keys)}-prep{len(keys):02d}")
            return subprocess.CompletedProcess(args, 0, stdout=keys[key] + "\n")
        return subprocess.CompletedProcess(args, 0, stdout="261209-000000-abcdef\n")
    monkeypatch.setattr(runner.subprocess, "run", run)
    return calls, snap


def submit(tmp_path, monkeypatch, command=("bash", "-c", "ninja"), refs=()):
    """runner.main on the --code-portable route, preparation job faked as finished: (mjs argv, staged, tools, snapshot, seen)."""
    calls, snap = fake_host(tmp_path, monkeypatch)
    key, staged, tools, _rec = prepared(tmp_path / "prep-base", R, refs, command)
    argv = [R, "--code-portable", *[a for r in refs for a in ("--code-ref", r)],
            "-d", "-c", "4", "-m", "8G", "-t", "1h", "-n", "mml-x-gate-tip-code", "--key", "k1", "--", *command]
    assert runner.main(argv) == 0
    prep, wait, args = calls
    seen = {"prep": prep, "wait": wait, "key": key}
    return args, staged, tools, snap, seen


def test_code_half_argv_is_code_portable_for_tip_and_commit():
    """Fails at BASE (the code half was `--code-only`, an image job reading /mjs/repos and /mjs/runs)."""
    for kind in ("tip", "final", "commit"):
        argv = gate.run_argv(kind, "m7-x-r1", R, "true", "code", None, [t for _n, t in TIPS])
        assert "--code-portable" in argv
        assert "--code-only" not in argv and "--home-only" not in argv
        assert [argv[i + 1] for i, a in enumerate(argv) if a == "--code-ref"] == [t for _n, t in TIPS]
    home = gate.run_argv("tip", "m7-x-r1", R, "true", "home", None)
    assert "--game-data" in home and "--code-portable" not in home and "--code-ref" not in home


def test_submission_is_portable_with_only_staged_inputs(tmp_path, monkeypatch):
    monkeypatch.setattr(runner.game_data, "STORE", tmp_path)
    monkeypatch.setattr(runner.game_data, "recipe", lambda sha: pytest.fail("unexpected index lookup"))
    args, staged, folders, snap, seen = submit(tmp_path, monkeypatch, refs=["1" * 40])
    set_id = portable_code.layers.layer_set(LAYER_NAMES)[1]
    for image in (seen["prep"], args):
        assert "--image" in image
        inputs = [image[i + 1] for i, a in enumerate(image) if a == "--input"]
        assert not any("tools-bin-" in arg for arg in inputs)
    # m7-dualpath1fix1: the preparation (code entry) names the pinned tools so it verifies the bin it links; the portable job none
    assert [a for a in seen["prep"] if "MML_TOOLS_BIN" in a] == ["MML_TOOLS_BIN_SUM=" + runner.game_data.pinned()[2]]
    assert not any("MML_TOOLS_BIN" in a for a in args)
    assert args[:3] == ["mjs", "run", "--portable"]
    assert "--game-data" in args and "--image" in args
    sep = args.index("--")
    head, job = args[:sep], args[sep + 1:]
    inputs = [head[i + 1] for i, a in enumerate(head) if a == "--input"]
    assert inputs == [str(staged), *map(str, folders), str(snap)]          # m7-toollayers1: one --input per layer
    for banned in ("--home-only", "-e", "--env", "--dir", "--host", "--when", "--post"):
        assert banned not in head
    # the job names only its own inputs, by base name: no /mjs path, no image entry, no absolute path at all
    assert job[:6] == ["sh", staged.name + "/entry.sh", staged.name, staged.name[5:], set_id, snap.name]
    assert job[6:] == list(NINJA_JOB)
    assert not any("/mjs" in w or "/opt/mml" in w or w.startswith("/") or "disks" in w for w in job)
    assert portable_code.parse_argv(job) == (staged.name, staged.name[5:], set_id, snap.name, list(NINJA_JOB))
    prep = seen["prep"]
    assert prep[prep.index("--ref") + 1] == "1" * 40 and prep[prep.index("--rev") + 1] == R


def test_a_portable_test_job_carries_the_wait_script(tmp_path, monkeypatch):
    """m7-smalltools20a: this route too asks run.py's wait_script_input, with the job's revision and command."""
    asked = []
    monkeypatch.setattr(runner, "wait_script_input", lambda sha, command: asked.append((sha, list(command))) or ["--input", "/other/mjswake.py"])
    args, *_ = submit(tmp_path, monkeypatch)
    head = args[:args.index("--")]
    assert head[head.index("/other/mjswake.py") - 1] == "--input"
    assert asked == [(R, list(NINJA_JOB))]


def test_portable_verdict_input(tmp_path, monkeypatch, capsys):
    import lint_accepted

    repo = tmp_path / "source"
    review = tmp_path / "team" / "one-review.md"
    review.parent.mkdir()
    review.write_bytes(b"APPROVE")
    missing = review.with_name("missing-review.md")
    config = repo / "config/lint_accepted.yaml"
    config.parent.mkdir(parents=True)
    config.write_text(f'- id: "one"\n  review: "{review}"\n- id: "two"\n  review: "{missing}"\n')
    sha = tiny_repo(repo)
    config.write_text("")  # only the committed list counts
    calls, snap = fake_host(tmp_path, monkeypatch)
    monkeypatch.setattr(runner.verdicts, "REVIEW_DIR", review.parent, raising=False)
    key, _, _, _ = prepared(tmp_path / "prep-base", sha)
    # The tiny verdict repo has no image recipe. Keep the tag used by prepared().
    tag = runner.image_tag()
    monkeypatch.setattr(runner, "image_tag", lambda: tag)
    monkeypatch.setattr(runner, "ROOT", repo)
    pending = dict(sha=sha, opts=[], command=list(NINJA_JOB), refs=[], folder=str(snap),
                   kind="split", key=key, job="prep")
    assert runner.code_portable_finish(pending) == 0
    args = calls[-1]
    env = [a for a in args if a.startswith("MML_VERDICTS=")]
    assert len(env) == 1 and args[args.index(env[0]) - 1] == "-e"
    assert f"missing locally, not published: {missing}" in capsys.readouterr().err
    job = tmp_path / "job"
    cwd = job / "code-work/repo"
    cwd.mkdir(parents=True)
    for i, arg in enumerate(args):
        if arg == "--input" and Path(args[i + 1]).name.startswith("verdicts-"):
            source = Path(args[i + 1])
            shutil.copytree(source, job / source.name)
    review.unlink()
    monkeypatch.chdir(cwd)
    monkeypatch.setenv("MML_VERDICTS", env[0].split("=", 1)[1])
    assert lint_accepted.published_verdict(str(review), "list", "one")
    assert not lint_accepted.published_verdict(str(missing), "list", "two")
    obj = runner.verdicts.resolve(str(review))
    obj.chmod(0o600)
    obj.write_bytes(b"APPROVF")
    with pytest.raises(lint_accepted.LoadError, match="content does not match"):
        lint_accepted.published_verdict(str(review), "list", "one")


# --- m7-scratchwork1fix1: the verdict manifest an input in the job folder, the checkout in $MJS_SCRATCH ---------------------------
REAL_RUN = subprocess.run
ENTRY_ENV = ("PATH", "HOME", "TMPDIR", "MML_TMPDIR", "XDG_CACHE_HOME", "GIT_EXEC_PATH", "GIT_CONFIG_NOSYSTEM", "GIT_TEMPLATE_DIR",
             "MAKEFLAGS", "OMP_NUM_THREADS", "PYTHON_CPU_COUNT", "MML_SPLAT_JOBS", "MML_ARC_JOBS", "MML_CODE_ONLY",
             "MML_PORTABLE_CODE", "MML_PORTABLE_JOB", "MML_VERDICTS")


@pytest.mark.parametrize("scratch", [True, False])
def test_submitted_verdict_manifest_reaches_the_command_with_the_checkout_in_scratch(tmp_path, monkeypatch, scratch):
    """run.py's MML_VERDICTS (relative to the job folder's code-work/repo) reaches the command that entry.py starts from its
    checkout: in $MJS_SCRATCH (outside the job folder; before the fix it resolved to SCRATCH/verdicts-..., absent) and in the
    job folder's code-work (no usable scratch: the fallback). The command loads the accepted verdict, hash-checked."""
    repo = tmp_path / "source"
    review = tmp_path / "team" / "one-review.md"
    review.parent.mkdir()
    review.write_bytes(b"APPROVE")
    config = repo / "config/lint_accepted.yaml"
    config.parent.mkdir(parents=True)
    config.write_text(f'- id: "one"\n  review: "{review}"\n')
    sha = tiny_repo(repo)
    calls, snap = fake_host(tmp_path, monkeypatch)
    monkeypatch.setattr(runner.verdicts, "REVIEW_DIR", review.parent, raising=False)
    key, _, _, _ = prepared(tmp_path / "prep-base", sha)
    # The tiny verdict repo has no image recipe (tools/mjs/Containerfile): keep the tag prepared() used, as the test above
    # does; since the --game-data image route (m7-farmgamedata1) code_portable_finish computes it after ROOT moves
    tag = runner.image_tag()
    monkeypatch.setattr(runner, "image_tag", lambda: tag)
    monkeypatch.setattr(runner, "ROOT", repo)
    pending = dict(sha=sha, opts=[], command=list(NINJA_JOB), refs=[], folder=str(snap),
                   kind="split", key=key, job="prep")
    assert runner.code_portable_finish(pending) == 0
    args = calls[-1]
    sep = args.index("--")
    value = [a.split("=", 1)[1] for a in args[:sep] if a.startswith("MML_VERDICTS=")]
    assert len(value) == 1 and not os.path.isabs(value[0])
    monkeypatch.setattr(subprocess, "run", REAL_RUN)             # the job side runs for real from here
    # the job folder as MJS lays it out: each --input copied in by base name; the staged folder only needs the manifest here
    job = tmp_path / "job"
    job.mkdir()
    for i, arg in enumerate(args[:sep]):
        if arg == "--input" and Path(args[i + 1]).name.startswith("verdicts-"):
            shutil.copytree(args[i + 1], job / Path(args[i + 1]).name)
    staged = job / ("code-" + "e" * 64)
    staged.mkdir()
    (job / SPLIT).mkdir()
    # the command, started by entry.py from its checkout: the manifest must exist, and lint_accepted (hash checks) must load it
    probe = tmp_path / "probe.py"
    probe.write_text(f"import sys\nsys.path.insert(0, {str(ROOT / 'tools')!r})\nimport lint_accepted\n"
                     f"sys.exit(0 if lint_accepted.published_verdict({str(review)!r}, 'list', 'one') else 3)\n")
    command = ["sh", "-c", 'test -f "$MML_VERDICTS" || exit 4; exec "$0" "$1"', sys.executable, str(probe)]
    (staged / "manifest.json").write_text(json.dumps({
        "rev": sha, "command": command, "snapshot": {"folder": SPLIT, "kind": "split", "digest": "d" * 64},
        "glibc": [2, 0], "refs": [], "submodules": []}))
    work = (tmp_path / "scratch" / "code-work") if scratch else (job / "code-work")
    (work / "tools" / "py" / "bin").mkdir(parents=True)
    (work / "tools" / "py" / "bin" / "python3").symlink_to(sys.executable)
    review.unlink()                                              # the job has only the published copy
    for name in ENTRY_ENV:
        monkeypatch.delenv(name, raising=False)
    monkeypatch.setenv("PATH", "/usr/bin:/bin")
    monkeypatch.setenv("MML_VERDICTS", value[0])
    monkeypatch.setattr(sys, "path", list(sys.path))
    monkeypatch.setitem(sys.modules, "codesnap", type(sys)("codesnap"))
    sys.modules["codesnap"].install = lambda *a, **k: None
    ran = []
    monkeypatch.setattr(portable_code_entry, "run", lambda a, cwd=None, **kw: ran.append(a))
    monkeypatch.setattr(portable_code_entry, "base_bundle", lambda *a: None)
    monkeypatch.setattr(portable_code_entry, "check_layers", lambda *a: None)  # entry.sh checked the tool layers
    monkeypatch.setattr(portable_code_entry, "subs_dir", lambda staged, manifest: staged)
    monkeypatch.setattr(portable_code_entry, "submodules", lambda *a: None)
    monkeypatch.setattr(portable_code_entry, "clone", lambda root, *a: (root / ".git").mkdir(parents=True))
    monkeypatch.chdir(job)                                       # entry.sh never leaves the job folder
    # main() sets the job's environment in os.environ (GIT_EXEC_PATH, GIT_TEMPLATE_DIR, MML_CODE_ONLY, PATH, HOME, ...); the
    # delenv calls above record only the names that were set, so the whole environment is put back here: left behind, they broke
    # every later test on the same xdist worker (git without templates or `git submodule`, code-only configure; m7-scratchwork1fix2,
    # mergetests MJS 261213-072523-a76b87 and 261213-092326-9f4b9e)
    saved = dict(os.environ)
    try:
        rc = portable_code_entry.main([staged.name, SPLIT, str(work), *command])
        assert rc == 0, f"the command did not find the staged verdict manifest (rc {rc})"
        assert os.environ["MML_VERDICTS"] == str(job / Path(value[0]).relative_to("../.."))
    finally:
        os.environ.clear()
        os.environ.update(saved)


def test_portable_layout_ancestor(tmp_path):
    old = tmp_path / "docs/hard-m7-old.md"
    old.parent.mkdir()
    old.write_text("historical log\n")
    (tmp_path / "tools").mkdir()
    shutil.copyfile(ROOT / "tools/check_hygiene.py", tmp_path / "tools/check_hygiene.py")
    ancestor = tiny_repo(tmp_path)
    old.unlink()
    subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qam", "split"],
                   cwd=tmp_path, check=True)
    tip = portable_code.git("rev-parse", "HEAD", cwd=tmp_path, text=True).strip()
    with pytest.raises(subprocess.CalledProcessError):
        portable_code.check_layout([ancestor, tip], tmp_path)
    portable_code.check_layout([tip, ancestor], tmp_path)


def test_commit_gate_code_half_is_portable_and_still_evidence(tmp_path, monkeypatch):
    head = gateplan.header("e" * 12, "m7-x-r1", "commit", R, "code")
    body = gate.script([gate.CODE_BUILD, *gate.COMMIT_CODE], head)
    argv = gate.run_argv("commit", "m7-x-r1", R, body, "code")
    assert "--code-portable" in argv
    args, *_ = submit(tmp_path, monkeypatch, command=("bash", "-c", body))
    job = args[args.index("--") + 1:]
    assert not any("/mjs" in w for w in job[:-1]) and "/mjs" not in body
    assert gate.code_commit_gate(job) == R                                  # commitorder / commitgate accept it
    assert gate.code_commit_gate(job[:-1] + [job[-1] + "\nexit 0"]) is None  # anything appended
    other = gate.script([gate.CODE_BUILD, *gate.COMMIT_CODE], gateplan.header("e" * 12, "t", "tip", R, "code"))
    assert gate.code_commit_gate(job[:-1] + [other]) is None                  # not a commit gate


def test_code_portable_refuses_logo_and_mixed_routes(tmp_path, monkeypatch):
    for extra in (["--home-only"], ["--code-only"], ["--servbot-snapshot"]):
        with pytest.raises(ValueError):
            runner.main([R, "--code-portable", *extra, "-c", "4", "-m", "8G", "-t", "1h", "--key", "k", "--", "ninja"])
    with pytest.raises(ValueError, match="--code-portable only"):
        runner.main([R, "--code-ref", B, "--home-only", "--", "ninja"])
    with pytest.raises(ValueError, match="unsupported"):
        portable_code.options(["-c", "4", "-m", "8G", "-t", "1h", "--key", "k", "--host", "x"])


def test_split_plan_and_verdict_unchanged():
    checks = gate.steps("tip", "mml-m7-x-r1", B, R, ["tests/test_farm_a.py", "config/x.yaml"], TIPS, [])
    halves, why = gate.plan("tip", checks, R, "auto", resolve=lambda _s: (Path("/x/" + SPLIT), "d" * 64, "split"),
                            farm=FARM, paths=[], headers=[],
                            # the invented R has no tree: give it this checkout's code_entry.py (m7-gateroute1's entry_refusal)
                            entry=lambda _s: (ROOT / "tools/mjs/code_entry.py").read_text())
    assert sorted(h for h, _c in halves) == ["code", "home"] and "split" in why
    rec, argvs = gate.build_plan("m7-x-r1", "tip", R, halves, why, None, [t for _n, t in TIPS])
    by = {h: a for h, _p, a in argvs}
    assert "--code-portable" in by["code"] and "--game-data" in by["home"]
    assert "--code-ref" not in by["home"]
    # the plan names each half's key exactly as the submission carries it, so --verdict pairs the same jobs as before
    keys = {h["half"]: h["key"] for h in rec["halves"]}
    assert keys == {h: a[a.index("--key") + 1] for h, a in by.items()}


def manifest_dir(tmp_path, command, glibc=(2, 1)):
    staged = tmp_path / ("code-" + "e" * 64)
    staged.mkdir()
    names = LAYER_NAMES[:4]
    for name in names:
        (tmp_path / name).mkdir()
        (tmp_path / name / "layer.tar").write_bytes(b"")
    (staged / "layers.txt").write_text("".join(n + "\n" for n in names))
    (staged / "manifest.json").write_text(json.dumps({
        "rev": R, "refs": [], "command": command, "submodules": [], "layers": names, "glibc": list(glibc),
        "snapshot": {"folder": SPLIT, "digest": "d" * 64, "kind": "split"}}))
    return staged


def test_missing_standard_tool_is_an_mjs_gap_not_a_pass(tmp_path, monkeypatch, capsys):
    staged = manifest_dir(tmp_path, ["make", "pc-check"])
    monkeypatch.setattr(portable_code_entry.shutil, "which", lambda tool: None)
    monkeypatch.setattr(portable_code_entry.os, "environ", dict(os.environ))
    monkeypatch.setattr(portable_code_entry, "run", lambda *a, **k: pytest.fail("ran past the missing tool"))
    rc = portable_code_entry.main([str(staged), str(tmp_path / SPLIT), str(tmp_path / "work"), "make", "pc-check"])
    assert rc == 2
    assert "MJS GAP: portable code half needs standard gcc" in capsys.readouterr().err


def test_too_old_glibc_is_an_mjs_gap(tmp_path, monkeypatch, capsys):
    staged = manifest_dir(tmp_path, ["ninja"], glibc=(9, 99))
    monkeypatch.setattr(portable_code_entry, "run", lambda *a, **k: pytest.fail("ran on a too old glibc"))
    rc = portable_code_entry.main([str(staged), str(tmp_path / SPLIT), str(tmp_path / "work"), "ninja"])
    assert rc == 2 and "MJS GAP: portable code half needs standard glibc >= 9.99" in capsys.readouterr().err


def test_shell_entry_names_no_outside_path_and_gaps_on_missing_tools():
    text = (ROOT / "tools/mjs/portable_code_entry.sh").read_text()
    code = "\n".join(line for line in text.splitlines() if not line.lstrip().startswith("#"))
    assert "/mjs" not in code and "/opt/mml" not in code and "disks" not in code
    assert 'gap() { echo "MJS GAP: portable code half needs standard $1"' in code and "exit 2" in code
    entry = (ROOT / "tools/mjs/portable_code_entry.py").read_text()
    # repo-relative names such as tools/mjs/codesnap.py are files of the staged checkout, not host paths
    assert "/mjs/" not in entry.replace("tools/mjs/", "") and "make extract" not in entry


# --- m7-gatefarm2fix1 finding 2: the bootstrap's standard-tool preflight, executed (not read) ---------------------------------
ENTRY_SH = ROOT / "tools/mjs/portable_code_entry.sh"


def preflight_tools():
    import re
    m = re.search(r"^for tool in ([a-z0-9 ]+); do$", ENTRY_SH.read_text(), re.M)
    assert m, "entry.sh has no `for tool in ...; do` preflight line"
    return m[1].split()


def bootstrap_job(tmp_path, present, fake_python=b'#!/bin/sh\necho "handover $*"\n'):
    """A job folder with a valid staged folder, its tool layers (m7-toollayers1; the python one holds FAKE_PYTHON) and
    snapshot; entry.sh's PATH line points at a folder holding links to exactly PRESENT. Returns (argv, job folder, staged
    name)."""
    import hashlib
    import io
    import tarfile
    job = tmp_path / "job"
    job.mkdir()
    names = []
    for layer in ("python", "venv", "binutils", "psxcc"):
        buf = io.BytesIO()
        with tarfile.open(fileobj=buf, mode="w") as t:
            body = fake_python if layer == "python" else layer.encode()
            info = tarfile.TarInfo("py/bin/python3" if layer == "python" else f"{layer}.txt")
            info.size, info.mode = len(body), 0o755
            t.addfile(info, io.BytesIO(body))
        tar = buf.getvalue()
        folder = job / f"tools-{layer}-{hashlib.sha256(tar).hexdigest()}"
        folder.mkdir()
        (folder / "layer.tar").write_bytes(tar)
        names.append(folder.name)
    listing, set_id = portable_code.layers.layer_set(names)
    small = {"manifest.json": b"{}\n", "entry.py": b"# fake\n", "layers.txt": listing}
    sums = "".join(f"{hashlib.sha256(b).hexdigest()}  {n}\n" for n, b in sorted(small.items())).encode()
    digest = hashlib.sha256(sums).hexdigest()
    staged = job / ("code-" + digest)
    staged.mkdir()
    for name, body in small.items():
        (staged / name).write_bytes(body)
    (staged / "SHA256SUMS").write_bytes(sums)
    (job / SPLIT).mkdir()
    bindir = tmp_path / "bin"
    bindir.mkdir()
    for tool in present:
        found = shutil.which(tool)
        assert found, f"the test host lacks {tool}"
        (bindir / tool).symlink_to(found)
    text = ENTRY_SH.read_text()
    assert "\nPATH=/usr/bin:/bin\n" in text
    (staged / "entry.sh").write_text(text.replace("\nPATH=/usr/bin:/bin\n", f"\nPATH={bindir}\n"))
    argv = ["/bin/sh", f"{staged.name}/entry.sh", staged.name, digest, set_id, SPLIT, "make", "pc-check"]
    return argv, job, staged.name


@pytest.mark.parametrize("rc", [0, 1, 2, 143])
def test_copyback_cleanup(tmp_path, rc):
    fake = b"""#!/bin/sh
if [ "$1" = -c ]; then exit 0; fi
mkdir dash-out
echo keep > dash-out/functions.csv
if [ "$5" = 143 ]; then kill -TERM $$; fi
exit "$5"
"""
    argv, job, staged = bootstrap_job(tmp_path, preflight_tools(), fake)
    result = subprocess.run([*argv[:-2], str(rc)], cwd=job)
    assert result.returncode == rc
    assert (job / "dash-out/functions.csv").read_text() == "keep\n"
    assert (job / staged / "entry.py").is_file()
    assert not (job / "code-work").exists()


def test_copyback_version_failure(tmp_path):
    argv, job, _ = bootstrap_job(tmp_path, preflight_tools(), b"#!/bin/sh\nexit 1\n")
    result = subprocess.run(argv, cwd=job, capture_output=True, text=True)
    assert result.returncode == 2 and "bundled Python" in result.stderr
    assert not (job / "code-work").exists()


@pytest.mark.parametrize("rc,reason,notice", [
    (0, "its work folder could not all be copied back: the copy back took too long", True),
    (1, "work folder could not be copied back", False),
    (0, "other failure", False),
])
def test_copyback_verdict(tmp_path, capsys, rc, reason, notice):
    rec = gateplan.new("task", "commit", R, "split", [("code", "key", ["build"], False)], "plan")
    rec["complete"] = True
    rec["halves"][0]["job"] = "job"
    path = gateplan.save(rec, tmp_path / "plan.json")
    status = dict(id="job", key="key", state="failed", exit=rc, reason=reason)
    log = gateplan.header("plan", "task", "commit", R, "code") + "\ngate: build: PASS\ngate: 1/1 passed\n"
    assert gate.verdict(path, fetch=lambda job: (status, log)) == 1
    lines = capsys.readouterr().out.splitlines()
    assert ("gate: code half job: copy-back stop after a PASSing command" in lines) == notice
    assert lines[-1].startswith("gate: combined: FAIL")


def test_preflight_names_every_tool_the_bootstrap_runs():
    # the reviewer's three (cut, rm, mkdir) and the rest of the unconditional ones (find and wc: the layer check, m7-toollayers1)
    assert {"sha256sum", "cut", "sed", "head", "realpath", "rm", "mkdir", "tar", "find", "wc"} <= set(preflight_tools())


NO_SCRATCH = "portable-code: no MJS_SCRATCH (older MJS or a local run): work tree in the job folder\n"
BAD_SCRATCH = "portable-code: MJS_SCRATCH is not an absolute directory outside the job folder: work tree in the job folder\n"


def test_bootstrap_with_exactly_the_preflight_tools_reaches_the_handover(tmp_path):
    argv, job, staged = bootstrap_job(tmp_path, preflight_tools())
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True, env={"HOME": str(tmp_path)})
    # no MJS_SCRATCH (an older MJS, a local run): the job folder's code-work as before, with one note (m7-scratchwork1)
    assert (r.returncode, r.stderr) == (0, NO_SCRATCH)
    # the fake python answers the version check, then receives the handover argv
    assert r.stdout == ("handover -c import sys; sys.exit(0 if sys.version_info >= (3, 10) else 1)\n"
                        f"handover {staged}/entry.py {staged} {SPLIT} {job.resolve()}/code-work make pc-check\n")
    assert not (job / "code-work").exists()


# --- m7-scratchwork1: the work tree in MJS's scratch folder, never in the job folder MJS copies back ------------------------------
def test_bootstrap_puts_the_work_tree_in_mjs_scratch(tmp_path):
    argv, job, staged = bootstrap_job(tmp_path, preflight_tools())
    scratch = tmp_path / "scratch"
    scratch.mkdir()
    # an earlier attempt's job-folder work tree goes too (MJS would copy it back)
    (job / "code-work/old").mkdir(parents=True)
    before = sorted(p.name for p in job.iterdir())
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True,
                       env={"HOME": str(tmp_path), "MJS_SCRATCH": str(scratch)})
    assert (r.returncode, r.stderr) == (0, "")
    assert r.stdout.endswith(f"handover {staged}/entry.py {staged} {SPLIT} {scratch.resolve()}/code-work make pc-check\n")
    # the work tree was in the scratch (the handover names it) and is deleted on exit (the exit trap, mml1-1.0 a88ad92608)
    assert not (scratch / "code-work").exists()
    # before the fix: job/code-work held the closure (and in a real job the checkout and build: ~14k files copied back)
    assert not (job / "code-work").exists()
    assert sorted(p.name for p in job.iterdir()) == [n for n in before if n != "code-work"]


def test_bootstrap_reruns_clean_in_mjs_scratch(tmp_path):
    argv, job, _staged = bootstrap_job(tmp_path, preflight_tools())
    scratch = tmp_path / "scratch"
    (scratch / "code-work/stale").mkdir(parents=True)
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True,
                       env={"HOME": str(tmp_path), "MJS_SCRATCH": str(scratch)})
    assert r.returncode == 0 and not (scratch / "code-work/stale").exists()


@pytest.mark.parametrize("where", ["inside", "job", "relative", "missing"])
def test_bootstrap_falls_back_on_an_unusable_scratch(tmp_path, where):
    argv, job, staged = bootstrap_job(tmp_path, preflight_tools())
    value = {"inside": str(job / "s"), "job": str(job), "relative": "s", "missing": str(tmp_path / "absent")}[where]
    (job / "s").mkdir()
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True, env={"HOME": str(tmp_path), "MJS_SCRATCH": value})
    assert (r.returncode, r.stderr) == (0, BAD_SCRATCH)
    assert r.stdout.endswith(f"{job.resolve()}/code-work make pc-check\n")
    assert not (job / "code-work").exists()         # the job-folder work tree, deleted on exit (the exit trap)


@pytest.mark.parametrize("missing", ["cut", "rm", "mkdir", "sha256sum", "tar", "realpath", "find", "wc"])
def test_bootstrap_without_a_standard_tool_is_an_mjs_gap(tmp_path, missing):
    argv, job, _staged = bootstrap_job(tmp_path, [t for t in preflight_tools() if t != missing])
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True, env={"HOME": str(tmp_path)})
    # before the fix a missing `cut` gave "portable-code: SHA256SUMS differs from DIGEST" for a correct input
    assert (r.returncode, r.stdout, r.stderr) == (2, "", f"MJS GAP: portable code half needs standard {missing}\n")
    assert not (job / "code-work").exists()


def test_bootstrap_rejects_a_wrong_digest_with_all_tools_present(tmp_path):
    # the neighbouring form the script already supported: every tool there, a staged folder that does not match its DIGEST
    argv, job, staged = bootstrap_job(tmp_path, preflight_tools())
    (job / staged / "SHA256SUMS").write_bytes(b"0" * 64 + b"  entry.py\n")
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True, env={"HOME": str(tmp_path)})
    assert (r.returncode, r.stdout, r.stderr) == (2, "", "portable-code: SHA256SUMS differs from DIGEST\n")


# --- m7-gatefarm2fix1 finding 1: preparation (closure, bundle, layout rule) is ONE keyed MJS job, never host work ------------
CODE_ARGV = [R, "--code-portable", "-d", "-c", "4", "-m", "8G", "-t", "1h", "-n", "mml-x-gate-commit-code", "--key", "k1",
             "--", "bash", "-c", "ninja"]


def test_submit_issues_the_preparation_job_before_the_code_job(tmp_path, monkeypatch):
    args, staged, tools, snap, seen = submit(tmp_path, monkeypatch, refs=["1" * 40])
    prep, wait = seen["prep"], seen["wait"]
    # 1: the preparation job, on the code-only route (REV's checkout in the image, no disc), keyed, sized, never --portable
    assert prep[:4] == ["mjs", "run", "--image", runner.image_tag()]
    head, entry = prep[:prep.index("--")], prep[prep.index("--") + 1:]
    assert head[4:] == ["--game-data", "-d", "-c", "2", "-m", "4G", "-t", "30m",
                        "-e", "MML_TOOLS_BIN_SUM=" + runner.game_data.pinned()[2], "--priority", "40", "-n", "mml-codeprep-" + R[:12],
                        "--key", seen["key"], "--rerun-failed"]
    assert "--portable" not in head and "--home-only" not in head and "--input" not in head
    assert entry[:2] == ["python3", "-c"] and "tools/mjs/code_entry.py" in entry[2]
    assert entry[3:6] == [R, str(snap), "d" * 64]
    assert entry[6:] == portable_code.prep_command(seen["key"], R, ["1" * 40], snap, "d" * 64, "split", list(NINJA_JOB))
    assert entry[6:14] == [".venv/bin/python", "tools/mjs/portable_code.py", "prepare", "--key", seen["key"],
                           "--out", str(tmp_path / "prep-base" / seen["key"]), "--rev"]
    # 2: one blocking wait on exactly that job; 3: the portable job with the prepared inputs
    assert wait == ["mjs", "wait", "261210-000000-prep00", "--timeout", "3600"]
    assert args[:3] == ["mjs", "run", "--portable"] and str(staged) in args and all(str(f) in args for f in tools)


def test_same_submission_reuses_the_finished_preparation_job_by_key(tmp_path, monkeypatch, capsys):
    keys = {}
    calls, _snap = fake_host(tmp_path, monkeypatch, keys=keys)
    key, staged, _tools, _rec = prepared(tmp_path / "prep-base")
    assert runner.main(CODE_ARGV) == 0 and runner.main(CODE_ARGV) == 0
    preps = [c for c in calls if c[:2] == ["mjs", "run"] and "--portable" not in c]
    codes = [c for c in calls if "--portable" in c]
    assert [p[p.index("--key") + 1] for p in preps] == [key, key] and keys == {key: "261210-000000-prep00"}
    assert [c for c in calls if c[:2] == ["mjs", "wait"]] == [["mjs", "wait", "261210-000000-prep00", "--timeout", "3600"]] * 2
    assert len(codes) == 2 and codes[0] == codes[1] and str(staged) in codes[0]
    # a different command (or revision, tips, snapshot, image) is another key: a new preparation, never a stale reuse
    other = portable_code.prep_key(R, (), ["bash", "-c", "make"], SPLIT, "d" * 64, runner.image_tag())
    assert other != key and portable_code.KEY.fullmatch(other) and portable_code.KEY.fullmatch(key)
    assert portable_code.prep_key(R, ["1" * 40, R, "1" * 40], ["x"], SPLIT, "d" * 64, "i") == \
        portable_code.prep_key(R, ["1" * 40], ["x"], SPLIT, "d" * 64, "i")     # REV and repeats are not tips


@pytest.mark.parametrize("wait_rc,state", [(1, "failed"), (124, "is still active after the wait")])
def test_failed_or_unfinished_preparation_is_an_mjs_gap_and_submits_nothing(tmp_path, monkeypatch, capsys, wait_rc, state):
    calls, _snap = fake_host(tmp_path, monkeypatch, wait_rc=wait_rc)
    key, *_ = prepared(tmp_path / "prep-base")
    assert runner.main(CODE_ARGV) == 2
    assert not any("--portable" in c for c in calls) and len(calls) == 2
    err = capsys.readouterr().err.splitlines()
    assert f"MJS GAP: portable code preparation job 261210-000000-prep00 (key {key}) {state} (mjs wait exit {wait_rc}); " \
           "nothing submitted: read `mjs logs 261210-000000-prep00`; resubmit the gate to retry a failed prep by its key" in err


def break_record(base, key, staged, tools, how):
    record = base / key / "record.json"
    if how == "no record":
        record.unlink()
    elif how == "not json":
        record.write_text("{")
    elif how == "other revision":
        rec = json.loads(record.read_text())
        rec["rev"] = B
        record.write_text(json.dumps(rec))
    elif how == "no layer.tar":
        (tools[1] / "layer.tar").unlink()
    elif how == "layer not plain":
        (tools[1] / "x").symlink_to(tools[1] / "layer.tar")
    elif how == "layers.txt differs":
        (staged / "layers.txt").write_text(LAYER_NAMES[0] + "\n")
    elif how == "staged changed":
        (staged / "SHA256SUMS").write_bytes(b"1" * 64 + b"  manifest.json\n")
    elif how == "no bundle":
        (staged / "repo.bundle").unlink()


GAPS = {"no record": "its record {base}/{key}/record.json is missing (the preparation job wrote none); nothing submitted",
        "not json": "its record {base}/{key}/record.json is not JSON; nothing submitted",
        "other revision": "its record is for another submission (revision, tips, command or snapshot); nothing submitted",
        "no layer.tar": "layer {tools[1]} is missing, not plain or not the size the job recorded; nothing submitted",
        "layer not plain": "layer {tools[1]} is missing, not plain or not the size the job recorded; nothing submitted",
        "layers.txt differs": "staged folder {staged}: layers.txt differs from the record's layer list; nothing submitted",
        "staged changed": "staged folder {staged} is missing or does not match its DIGEST; nothing submitted",
        "no bundle": "staged folder {staged} lacks repo.bundle, manifest.json or layers.txt; nothing submitted"}


@pytest.mark.parametrize("how", sorted(GAPS))
def test_missing_or_mismatched_prepared_artifacts_fail_closed(tmp_path, monkeypatch, capsys, how):
    calls, _snap = fake_host(tmp_path, monkeypatch)
    base = tmp_path / "prep-base"
    key, staged, tools, _rec = prepared(base)
    break_record(base, key, staged, tools, how)
    assert runner.main(CODE_ARGV) == 2
    assert not any("--portable" in c for c in calls)
    line = f"MJS GAP: portable code preparation {key}: " + GAPS[how].format(base=base, key=key, staged=staged, tools=tools)
    assert line + " (preparation job 261210-000000-prep00)" in capsys.readouterr().err.splitlines()


def test_preparation_not_accepted_by_mjs_is_an_mjs_gap(tmp_path, monkeypatch, capsys):
    calls, _snap = fake_host(tmp_path, monkeypatch)
    monkeypatch.setattr(runner.subprocess, "run", lambda args, **kw: calls.append(args)
                        or subprocess.CompletedProcess(args, 3, stdout=""))
    assert runner.main(CODE_ARGV) == 2 and len(calls) == 1
    assert "MJS GAP: portable code preparation not submitted (mjs run exit 3); nothing submitted" in \
        capsys.readouterr().err.splitlines()


def test_collect_returns_the_prepared_inputs(tmp_path):
    key, staged, tools, rec = prepared(tmp_path, refs=["1" * 40])
    got = portable_code.collect(key, R, ["1" * 40, R], list(NINJA_JOB), SPLIT, tmp_path)
    assert got == (staged, staged.name[5:], tools, rec)


def test_prepare_runs_the_staging_in_the_job_and_writes_the_record(tmp_path, monkeypatch, capsys):
    base = tmp_path / "base"
    monkeypatch.setenv("MML_CODEPREP_DIR", str(base))
    key = portable_code.prep_key(R, ["1" * 40], ["ninja"], SPLIT, "d" * 64, "img")
    out = base / key
    staged = out / ("code-" + "e" * 64)
    staged.mkdir(parents=True)
    (staged / "repo.bundle").write_bytes(b"bb")
    (staged / "manifest.json").write_text("{}")          # stage() always writes one; no base, no submodule folder
    folders = []
    for name in LAYER_NAMES[:2]:
        (out / name).mkdir()
        (out / name / "layer.tar").write_bytes(b"ttt")
        folders.append(out / name)
    seen, fetched = [], []
    monkeypatch.setattr(portable_code, "stage", lambda *a, **k: seen.append((a, k)) or (staged, "e" * 64, folders))
    monkeypatch.setattr(portable_code.subprocess, "run", lambda *a, **k: subprocess.CompletedProcess(a, 1))  # tip not local
    monkeypatch.setattr(portable_code, "git", lambda *a, **k: fetched.append(a) or b"")
    rc = portable_code.main(["prepare", "--key", key, "--out", str(out), "--rev", R, "--ref", "1" * 40, "--snapshot", "/x/" + SPLIT,
                             "--snap-digest", "d" * 64, "--snap-kind", "split", "--", "ninja"])
    assert rc == 0
    assert fetched == [("fetch", "-q", "origin", "1" * 40)]
    # the layers land in OUT; earlier preparations' key folders (OUT's parent) are shared: a built layer, base or
    # submodule folder is linked from there
    assert seen == [((R, ["ninja"], "/x/" + SPLIT, "d" * 64, "split", ["1" * 40], portable_code.ROOT, out),
                     {"base": None, "share": base, "base_from": None})]
    rec = json.loads((out / "record.json").read_text())
    assert rec == {"format": 4, "key": key, "rev": R, "refs": ["1" * 40], "command": ["ninja"], "snapshot": SPLIT,
                   "staged": staged.name, "digest": "e" * 64,
                   "layers": [{"name": n, "size": 3} for n in LAYER_NAMES[:2]], "layers_size": 6, "staged_size": 4,
                   "base": None, "base_commit": None, "base_size": 0, "subs": None, "subs_size": 0}
    assert capsys.readouterr().out == (f"portable-code-prep: key={key} staged={staged.name} "
                                       f"layers={' '.join(LAYER_NAMES[:2])} base=None subs=None bytes=10 uncached=4\n")
    with pytest.raises(ValueError, match="invalid preparation key"):
        portable_code.prepare("k1", R, [], ["ninja"], SPLIT, "d" * 64, "split", base / "k1")
    with pytest.raises(ValueError, match="invalid preparation key or output folder"):   # OUT is not the key's own folder
        portable_code.prepare(key, R, [], ["ninja"], SPLIT, "d" * 64, "split", base)


# --- m7-prepfarm1: the preparation job names its exact /mjs/runs/mml-codeprep/<key> output folder and writes nowhere else ---
def test_prep_command_names_its_own_output_folder_which_exists_at_submit(tmp_path, monkeypatch):
    """Fails at BASE: the command named no output folder (MJS 261210-194538-034128: Read-only file system on the farm)."""
    calls, snap = fake_host(tmp_path, monkeypatch)
    base = tmp_path / "prep-base"
    existed = []
    run = runner.subprocess.run

    def watch(args, **kw):              # MJS mirrors the nearest EXISTING folder: the key folder must be there at submit time
        if args[:2] == ["mjs", "run"] and "--portable" not in args:
            out = args[args.index("--out") + 1]
            existed.append((out, Path(out).is_dir(), sorted(p.name for p in Path(out).iterdir())))
        return run(args, **kw)
    monkeypatch.setattr(runner.subprocess, "run", watch)
    key = portable_code.prep_key(R, (), list(NINJA_JOB), snap, "d" * 64, runner.image_tag())
    assert runner.main(CODE_ARGV) == 2                 # nothing prepared in this fake: an MJS GAP after the submit
    prep = calls[0]
    assert existed == [(str(base / key), True, [])]    # created empty by the host before `mjs run`
    entry = prep[prep.index("--") + 1:]
    assert entry[6:] == portable_code.prep_command(key, R, [], snap, "d" * 64, "split", list(NINJA_JOB))
    assert entry[entry.index("--out") + 1] == str(base / key)
    # the only path under the prep base the command names is that folder (never the base itself, 6+ GB)
    assert [w for w in entry if str(base) in w] == [str(base / key)]


def tiny_repo(root):
    """A git repo whose one commit holds the two entry files stage() reads by `git show`."""
    for name in portable_code.ENTRY_FILES:
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        (root / name).write_text("# " + name + "\n")
    env = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t",
           "GIT_COMMITTER_EMAIL": "t@t"}
    for args in (["init", "-q"], ["add", "-A"], ["commit", "-qm", "x"]):
        subprocess.run(["git", "-c", "core.hooksPath=/dev/null", *args], cwd=root, env=env, check=True)
    return subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=root, text=True).strip()


def tree_state(base, skip):
    return {str(p.relative_to(base)): (p.is_dir(), p.stat().st_size if p.is_file() else 0)
            for p in base.rglob("*") if not p.is_relative_to(skip)}


def test_prepare_writes_only_inside_its_output_folder(tmp_path, monkeypatch):
    """Real stage() and layers (layer sources faked as small files): with the prep base read-only except the key folder,
    everything (record, staged folder, layers, index, temporaries) lands in BASE/<key>; nothing else changes. A second key
    links the layers the first one built (same names, same inodes) instead of rebuilding them (m7-toollayers1)."""
    repo = tmp_path / "repo"
    repo.mkdir()
    sha = tiny_repo(repo)
    src = tmp_path / "toolsrc"
    src.mkdir()
    table = {}
    for layer in portable_code.layers.CODE_LAYERS:
        (src / layer).write_bytes(layer.encode() * 20)
        table[layer] = {f"{layer}/x": src / layer}
    monkeypatch.setattr(portable_code.layers, "sources", lambda layer, root: dict(table[layer]))
    monkeypatch.setattr(portable_code.layers, "close_libraries", lambda files, provided=(): (2, 17))
    monkeypatch.setattr(portable_code, "check_layout", lambda shas, root: None)
    base = tmp_path / "prep-base"
    key = portable_code.prep_key(sha, (), ["ninja"], SPLIT, "d" * 64, "img")
    old = base / ("code-tools-" + "0" * 64)              # an old-layout neighbour (format 1) that must stay untouched
    old.mkdir(parents=True)
    (old / "tools.tar").write_bytes(b"old")
    out = portable_code.out_dir(key, base)
    out.mkdir()
    before = tree_state(base, out)
    base.chmod(0o555)
    old.chmod(0o555)
    try:
        rec = portable_code.prepare(key, sha, [], ["ninja"], "/x/" + SPLIT, "d" * 64, "split", out, root=repo)
    finally:
        old.chmod(0o755)
        base.chmod(0o755)
    assert tree_state(base, out) == before
    assert (out / "record.json").is_file() and json.loads((out / "record.json").read_text()) == rec
    assert (out / rec["staged"] / "repo.bundle").is_file()
    assert [x["name"].split("-")[1] for x in rec["layers"]] == list(portable_code.layers.CODE_LAYERS)
    assert not [p for p in out.iterdir() if p.name.startswith(".")]        # no temporaries left
    got = portable_code.collect(key, sha, [], ["ninja"], SPLIT, base)
    assert got[0] == out / rec["staged"] and got[2] == [out / x["name"] for x in rec["layers"]] and got[3] == rec
    key2 = portable_code.prep_key(sha, (), ["make"], SPLIT, "d" * 64, "img")
    out2 = portable_code.out_dir(key2, base)
    out2.mkdir()
    monkeypatch.setattr(portable_code.layers, "write_tar", lambda *a, **k: pytest.fail("rebuilt a layer another key holds"))
    rec2 = portable_code.prepare(key2, sha, [], ["make"], "/x/" + SPLIT, "d" * 64, "split", out2, root=repo)
    assert rec2["layers"] == rec["layers"]
    for x in rec["layers"]:
        assert (out2 / x["name"] / "layer.tar").stat().st_ino == (out / x["name"] / "layer.tar").stat().st_ino


def test_old_layout_record_is_never_read(tmp_path):
    """A format-1 record (BASE/prep/<key>.json with shared folders) is a key miss, never misread; format 4 is a new key."""
    key, staged, tools, rec = prepared(tmp_path / "new")
    old = tmp_path / "old"
    (old / "prep").mkdir(parents=True)
    shutil.copytree(staged, old / staged.name)
    for folder in tools:
        shutil.copytree(folder, old / folder.name)
    (old / "prep" / (key + ".json")).write_text(json.dumps({**rec, "format": 1}))
    with pytest.raises(portable_code.PrepGap, match="record.json is missing"):
        portable_code.collect(key, R, [], list(NINJA_JOB), SPLIT, old)
    assert portable_code.PREP_FORMAT == 4


# --- m7-gittmpl1: git's template folder is its own empty folder, never TMPDIR (farm git init exit 128 in test_reportlint) -----
def entry_env(tmp_path, monkeypatch):
    """The environment portable_code_entry.main sets up for the job, captured at its first command (nothing runs)."""
    class Handover(Exception):
        pass

    def stop(*a, **k):
        raise Handover

    env = dict(os.environ)
    monkeypatch.setattr(portable_code_entry.os, "environ", env)
    monkeypatch.setattr(portable_code_entry.shutil, "which", lambda tool: "/usr/bin/" + tool)
    monkeypatch.setattr(portable_code_entry, "run", stop)
    staged = manifest_dir(tmp_path, ["ninja"])
    with pytest.raises(Handover):
        portable_code_entry.main([str(staged), str(tmp_path / SPLIT), str(tmp_path / "work"), "ninja"])
    return env


def test_git_template_dir_is_its_own_empty_folder_outside_tmpdir(tmp_path, monkeypatch):
    env = entry_env(tmp_path, monkeypatch)
    template, tmp = Path(env["GIT_TEMPLATE_DIR"]).resolve(), Path(env["TMPDIR"]).resolve()
    assert template != tmp and tmp not in template.parents and template not in tmp.parents
    assert Path(env["MML_TMPDIR"]).resolve() == tmp
    assert template.is_dir() and not any(template.iterdir())


def test_git_init_in_a_pytest_tmp_path_under_tmpdir_succeeds(tmp_path, monkeypatch):
    # the failing layout: a test's tmp_path under TMPDIR (pytest-of-USER/pytest-N/test_x0, its pytest-current link, a sibling)
    env = entry_env(tmp_path, monkeypatch)
    base = Path(env["TMPDIR"]) / "pytest-of-u" / "pytest-0"
    target = base / "test_x0" / "repo"
    (base / "test_other0").mkdir(parents=True)
    target.parent.mkdir()
    (base.parent / "pytest-current").symlink_to(base)
    git_env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
    git_env.update(TMPDIR=env["TMPDIR"], GIT_TEMPLATE_DIR=env["GIT_TEMPLATE_DIR"], GIT_CONFIG_NOSYSTEM="1", HOME=env["HOME"])
    r = subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "init", "-q", str(target)], cwd=target.parent,
                       env=git_env, capture_output=True, text=True, timeout=60)
    assert (r.returncode, r.stderr) == (0, "")
    assert sorted(p.name for p in (target / ".git").iterdir() if p.name.startswith("pytest")) == []


def test_a_format_2_record_of_an_older_revision_is_submitted_in_its_own_form(tmp_path, monkeypatch):
    """m7-toollayers1: REV's committed `prepare` runs in the job, so a gate of a revision before the layers writes a format-2
    record (one code-tools-<SHA>); the host submits it with that folder as before instead of an MJS GAP (found gating this
    task's BASE 7b2269f2d8: MJS 261212-021206-2ce214)."""
    calls, snap = fake_host(tmp_path, monkeypatch)
    key, staged, _folders, rec = prepared(tmp_path / "prep-base")
    out = tmp_path / "prep-base" / key
    tools = out / ("code-tools-" + "f" * 64)
    tools.mkdir()
    (tools / "tools.tar").write_bytes(b"t" * 10)
    old = {k: v for k, v in rec.items() if k not in ("layers", "layers_size")}
    old.update(format=2, tools=tools.name, tools_sha256="f" * 64, tools_size=10)
    (out / "record.json").write_text(json.dumps(old))
    assert runner.main(CODE_ARGV) == 0
    args = calls[-1]
    head, job = args[:args.index("--")], args[args.index("--") + 1:]
    assert [head[i + 1] for i, a in enumerate(head) if a == "--input"] == [str(staged), str(tools), str(snap)]
    assert job[4] == tools.name and portable_code.parse_argv(job)[2] == tools.name
    old["tools_size"] = 11
    (out / "record.json").write_text(json.dumps(old))
    with pytest.raises(portable_code.PrepGap, match="tool closure .* not the size"):
        portable_code.collect(key, R, [], list(NINJA_JOB), SPLIT, tmp_path / "prep-base")


# m7-sanbuildfarm1fix1: the functest build runs as a portable code job too; its sanitizer binary needs the runtimes `ldd` lists
# (libasan/libubsan), which travel in the tool closure's lib/ (LD_LIBRARY_PATH in the job), and the host's C/C++ compilers.
def test_functest_build_needs_the_host_compilers():
    command = [".venv/bin/python", "tools/pc/functest_mjs.py", "--build-portable", "--rev", R, "--san"]
    assert {"gcc", "cc", "g++"} <= set(portable_code_entry.standard_needs(command))
    assert "g++" not in portable_code_entry.standard_needs(["ninja"])


@pytest.mark.parametrize("too_new", [None, "libubsan.so"])
def test_closure_carries_the_sanitizer_runtimes_by_soname(tmp_path, monkeypatch, too_new):
    """lib/<SONAME> (the name `ldd` of a -fsanitize binary lists) for each runtime the preparing host's gcc links; a runtime
    needing a newer glibc than the farm's is left out (the build job then fails as an MJS GAP, never the gate's closure)."""
    real = {}
    for name, soname in (("libasan.so", "libasan.so.8"), ("libubsan.so", "libubsan.so.1")):
        target = tmp_path / (soname + ".0.0")
        target.write_bytes(b"\x7fELF invented")
        dev = tmp_path / "gcc" / name
        dev.parent.mkdir(exist_ok=True)
        dev.symlink_to(target)
        real[name] = (dev, target, soname)
    monkeypatch.setattr(portable_code.shutil, "which", lambda n: "/invented/gcc" if n == "gcc" else None)

    def fake_run(args, **kw):
        if args[0] == "/invented/gcc":
            name = args[1].split("=", 1)[1]
            return subprocess.CompletedProcess(args, 0, (str(real[name][0]) if name in real else name) + "\n", "")
        path = Path(args[-1])
        name = next(n for n, (_, t, _) in real.items() if t == path)
        if args[:2] == ["objdump", "-p"]:
            return subprocess.CompletedProcess(args, 0, f"Dynamic Section:\n  SONAME               {real[name][2]}\n", "")
        if args[:2] == ["objdump", "-T"]:
            version = "2.42" if name == too_new else "2.34"
            return subprocess.CompletedProcess(args, 0, f"0000 DF *UND* 0 GLIBC_{version} memcpy\n", "")
        pytest.fail("unexpected command " + repr(args))
    monkeypatch.setattr(portable_code.subprocess, "run", fake_run)
    got = portable_code.sanitizer_runtimes()
    want = {"lib/" + soname: target for name, (_, target, soname) in real.items() if name != too_new}
    assert got == want
    monkeypatch.setattr(portable_code.shutil, "which", lambda n: None)
    assert portable_code.sanitizer_runtimes() == {}


def test_entry_names_the_job_folder_for_returned_files(tmp_path, monkeypatch):
    # m7-lane6land1: the checkout may be in $MJS_SCRATCH (m7-scratchwork1); the command learns the job folder (STAGED's parent,
    # which MJS copies back) from MML_PORTABLE_JOB: functest_mjs.py --build-portable writes its outputs there
    env = entry_env(tmp_path, monkeypatch)
    assert env["MML_PORTABLE_JOB"] == str(tmp_path) and env["MML_PORTABLE_CODE"] == "1"


@pytest.mark.parametrize("command, status", [
    (["bash", "-c", "false | tail"], 1),
    (["bash", "-c", "-e", "false | tail; echo masked"], 1),
    (["bash", "-c", "--", "false | tail"], 1),
    (["bash", "-c", "-o", "errexit", "false | tail; echo masked"], 1),
    (["sh", "-c", "-e", "false | tail; echo masked"], 1),
    (["bash", "-c", "-x", "+e", "--", 'test "$1" = arg || exit 2; false | tail', "job", "arg"], 1),
    (["bash", "-ec", "false | tail; echo masked"], 1),
    (["nice", "bash", "-ec", "false | tail"], 1),
    (["nice", "-n", "1", "bash", "-ec", "false | tail"], 1),
    (["timeout", "5", "bash", "-c", "false | tail"], 1),
    (["timeout", "--foreground", "-k", "1", "--signal=TERM", "5", "sh", "-c", "false | tail"], 1),
    (["env", "A=1", "B=two words", "bash", "-c", 'test "$A:$B" = "1:two words" || exit 2; false | tail'], 1),
    (["env", "A=1", "nice", "timeout", "5", "sh", "-c", 'test "$1" = arg || exit 2; false | tail', "job", "arg"], 1),
    (["bash", "--posix", "-c", "false | tail"], 1),
    (["bash", "--norc", "-c", "false | tail"], 1),
    (["bash", "--noprofile", "--norc", "-c", "false | tail"], 1),
    (["sh", "-c", 'test "$1" = arg && false | tail', "job", "arg"], 1),
    (["bash", "-c", "set +o pipefail; false | tail"], 0),
    (["printf", "%s", "false | tail"], 0),
])
def test_pipefail_submission(tmp_path, monkeypatch, command, status):
    run = subprocess.run
    calls, _ = fake_host(tmp_path, monkeypatch)
    monkeypatch.setattr(runner, "game_options", lambda sha: ["--game-data"])
    monkeypatch.setattr(runner.verdicts, "publish_rev", lambda *_: (None, []))
    assert runner.main([R, "-d", "-c", "1", "-m", "1G", "-t", "1m", "--key", "test", "--", *command]) == 0
    job, = calls
    argv = job[job.index("./game/entry.sh") + 2:]
    if command[0] == "printf":
        assert argv == command
    else:
        expected = command.copy()
        script = next(i for i, word in enumerate(command) if "false | tail" in word)
        expected[script] = "set -o pipefail\n" + expected[script]
        if "sh" in expected:
            i = expected.index("sh")
            expected[i:i + 1] = ["bash", "--posix"]
        assert argv == expected
    assert run(argv, capture_output=True).returncode == status


@pytest.mark.parametrize("command", [
    ["bash", "x.sh"],
    ["bash", "-c"],
    ["bash", "-c", "--"],
    ["bash", "-c", "-o", "errexit"],
    ["env", "A=1", "printf", "bash", "-c", "false | tail"],
    ["timeout", "5", "bash", "--norc", "script", "-c", "arg"],
    ["timeout", "--unknown", "5", "bash", "-c", "arg"],
])
def test_pipeline_leaves_non_shell_and_unknown_forms_alone(command):
    assert runner.pipeline_command(command) == command

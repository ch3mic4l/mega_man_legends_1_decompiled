"""m7-gatefarm2: a gate's code half (tip/final and the commit gate's code-only job) is a real `--portable` MJS job.

Its submission carries `--portable` and only its three staged `--input`s (the staged folder, the tool closure, the verified
snapshot); the job's argv names only those inputs by base name (no /mjs path, no image, no --home-only). The commit gate's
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


def submit(tmp_path, monkeypatch, command=("bash", "-c", "ninja"), refs=()):
    """runner.main on the --code-portable route with staging faked: (mjs argv, staged, tools, snapshot)."""
    snap = tmp_path / "snapshots" / SPLIT
    staged = tmp_path / "cache" / ("code-" + "e" * 64)
    tools = tmp_path / "cache" / ("code-tools-" + "f" * 64)
    for folder in (snap, staged, tools):
        folder.mkdir(parents=True)
        (folder / "x").write_bytes(b"x")
    seen = {}
    monkeypatch.setattr(runner, "git", lambda *a, **kw: a[-1].split("^")[0] if a[0] == "rev-parse" else "")
    monkeypatch.setattr(runner.codesnap, "resolve", lambda sha, root: (snap, "d" * 64, "split"))

    def stage(sha, cmd, folder, digest, kind, refs_, root):
        seen.update(sha=sha, refs=list(refs_), folder=folder)
        return staged, "e" * 64, tools, "f" * 64
    monkeypatch.setattr(runner.portable_code, "stage", stage)
    monkeypatch.setattr(runner.portable, "submitted", lambda *a: None)
    monkeypatch.setattr(runner, "record_submission", lambda *a: None)
    calls = []
    monkeypatch.setattr(runner.subprocess, "run", lambda args, **kw: calls.append(args)
                        or subprocess.CompletedProcess(args, 0, stdout="261209-000000-abcdef\n"))
    argv = [R, "--code-portable", *[a for r in refs for a in ("--code-ref", r)],
            "-d", "-c", "4", "-m", "8G", "-t", "1h", "-n", "mml-x-gate-tip-code", "--key", "k1", "--", *command]
    assert runner.main(argv) == 0
    args, = calls
    return args, staged, tools, snap, seen


def test_code_half_argv_is_code_portable_for_tip_and_commit():
    """Fails at BASE (the code half was `--code-only`, an image job reading /mjs/repos and /mjs/runs)."""
    for kind in ("tip", "final", "commit"):
        argv = gate.run_argv(kind, "m7-x-r1", R, "true", "code", None, [t for _n, t in TIPS])
        assert "--code-portable" in argv
        assert "--code-only" not in argv and "--home-only" not in argv
        assert [argv[i + 1] for i, a in enumerate(argv) if a == "--code-ref"] == [t for _n, t in TIPS]
    home = gate.run_argv("tip", "m7-x-r1", R, "true", "home", None)
    assert "--home-only" in home and "--code-portable" not in home and "--code-ref" not in home


def test_submission_is_portable_with_only_staged_inputs(tmp_path, monkeypatch):
    args, staged, tools, snap, seen = submit(tmp_path, monkeypatch, refs=["1" * 40])
    assert args[:3] == ["mjs", "run", "--portable"]
    sep = args.index("--")
    head, job = args[:sep], args[sep + 1:]
    inputs = [head[i + 1] for i, a in enumerate(head) if a == "--input"]
    assert inputs == [str(staged), str(tools), str(snap)]
    for banned in ("--home-only", "--image", "-e", "--env", "--dir", "--host", "--when", "--post"):
        assert banned not in head
    # the job names only its own inputs, by base name: no /mjs path, no image entry, no absolute path at all
    assert job[:6] == ["sh", staged.name + "/entry.sh", staged.name, "e" * 64, tools.name, snap.name]
    assert job[6:] == ["bash", "-c", "ninja"]
    assert not any("/mjs" in w or "/opt/mml" in w or w.startswith("/") or "disks" in w for w in job)
    assert portable_code.parse_argv(job) == (staged.name, "e" * 64, tools.name, snap.name, ["bash", "-c", "ninja"])
    assert seen["sha"] == R and seen["refs"] == ["1" * 40]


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
                            farm=FARM, paths=[], headers=[])
    assert sorted(h for h, _c in halves) == ["code", "home"] and "split" in why
    rec, argvs = gate.build_plan("m7-x-r1", "tip", R, halves, why, None, [t for _n, t in TIPS])
    by = {h: a for h, _p, a in argvs}
    assert "--code-portable" in by["code"] and "--home-only" in by["home"]
    assert "--code-ref" not in by["home"]
    # the plan names each half's key exactly as the submission carries it, so --verdict pairs the same jobs as before
    keys = {h["half"]: h["key"] for h in rec["halves"]}
    assert keys == {h: a[a.index("--key") + 1] for h, a in by.items()}


def manifest_dir(tmp_path, command, glibc=(2, 1)):
    staged = tmp_path / ("code-" + "e" * 64)
    staged.mkdir()
    (staged / "manifest.json").write_text(json.dumps({
        "rev": R, "refs": [], "command": command, "submodules": [],
        "tools": {"sha256": "f" * 64, "glibc": list(glibc)},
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


def bootstrap_job(tmp_path, present):
    """A job folder with a valid staged folder, tool closure and snapshot; entry.sh's PATH line points at a folder holding
    links to exactly PRESENT. Returns (argv, job folder, staged name)."""
    import hashlib
    import io
    import tarfile
    job = tmp_path / "job"
    job.mkdir()
    fake_python = b'#!/bin/sh\necho "handover $*"\n'
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w") as t:
        info = tarfile.TarInfo("py/bin/python3")
        info.size, info.mode = len(fake_python), 0o755
        t.addfile(info, io.BytesIO(fake_python))
    tar = buf.getvalue()
    tools_sha = hashlib.sha256(tar).hexdigest()
    tools = job / ("code-tools-" + tools_sha)
    tools.mkdir()
    (tools / "tools.tar").write_bytes(tar)
    small = {"manifest.json": ('{\n "tools": {\n  "sha256": "%s"\n }\n}\n' % tools_sha).encode(), "entry.py": b"# fake\n"}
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
    argv = ["/bin/sh", f"{staged.name}/entry.sh", staged.name, digest, tools.name, SPLIT, "make", "pc-check"]
    return argv, job, staged.name


def test_preflight_names_every_tool_the_bootstrap_runs():
    # the reviewer's three (lines 27/30: cut, 34: rm, 35: mkdir) and the rest of the unconditional ones
    assert {"sha256sum", "cut", "sed", "head", "realpath", "rm", "mkdir", "tar"} <= set(preflight_tools())


def test_bootstrap_with_exactly_the_preflight_tools_reaches_the_handover(tmp_path):
    argv, job, staged = bootstrap_job(tmp_path, preflight_tools())
    r = subprocess.run(argv, cwd=job, capture_output=True, text=True, env={"HOME": str(tmp_path)})
    assert (r.returncode, r.stderr) == (0, "")
    assert r.stdout == f"handover {staged}/entry.py {SPLIT} {job.resolve()}/code-work make pc-check\n"
    assert (job / "code-work/tools/py/bin/python3").is_file()


@pytest.mark.parametrize("missing", ["cut", "rm", "mkdir", "sha256sum", "tar", "realpath"])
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

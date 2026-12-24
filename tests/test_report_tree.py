"""Exercise the review dispatcher boundary with independent Git and argv fixtures."""
import os
from pathlib import Path
import shutil
import signal
import subprocess
import sys

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = Path("tools/orch/report_tree.py")
PYTHON = sys.executable


def git(tree, *args):
    return subprocess.check_output(["git", "-C", tree, *args], text=True).strip()


@pytest.fixture
def repo(tmp_path, monkeypatch):
    monkeypatch.setenv("HOME", str(tmp_path))
    main = tmp_path / "main"
    main.mkdir()
    git(main, "init", "-q", "-b", "lane")
    git(main, "config", "user.name", "Test")
    git(main, "config", "user.email", "test@example.org")
    git(main, "commit", "-qm", "base", "--allow-empty")
    wt = tmp_path / "scratch"
    git(main, "worktree", "add", "-q", "-b", "review/topic", wt)
    git(wt, "commit", "-qm", "tip", "--allow-empty")
    script = main / SCRIPT
    script.parent.mkdir(parents=True)
    shutil.copyfile(ROOT / SCRIPT, script)
    report = tmp_path / ".team/m7-example-r1-report.md"
    report.parent.mkdir()
    tip = git(wt, "rev-parse", "HEAD")
    report.write_text(f"Worktree: {wt}, branch review/topic, tip {tip}\n")
    return main, wt, report, tip


def run(repo, *cmd):
    main, _, report, _ = repo
    return subprocess.run([PYTHON, main / SCRIPT, report, main, "--", *cmd], capture_output=True)


def test_agree(repo):
    main, wt, report, tip = repo
    git(main, "worktree", "lock", "--reason", "test", wt)
    report.write_text(f"Worktree: ~/scratch, branch review/topic, tip {tip}.\n")
    p = run(repo, PYTHON, "-c", "import sys; print(*sys.argv[1:])", "{tree}", "{tree}")
    assert p.returncode == 0 and p.stdout == f"{wt} {wt}\n".encode(), p
    assert len(p.stderr.splitlines()) == 1 and tip.encode() in p.stderr


@pytest.mark.parametrize("body", ["", "Task X, worktree `~/MML1-lane4`, branch `lane4`\n"])
def test_legacy(repo, body):
    main, _, report, _ = repo
    report.write_text("# Old report\n" + body)
    p = run(repo, "echo", "{tree}")
    assert p.returncode == 0 and p.stdout == f"{main}\n".encode() and b"no Worktree" in p.stderr


def test_legacy_naming_lane_itself_passes(repo):
    main, _, report, _ = repo
    report.write_text(f"# Legacy report\nRunning in lane worktree `{main}`, branch `lane`\n")
    p = run(repo, "echo", "{tree}")
    assert p.returncode == 0 and p.stdout == f"{main}\n".encode() and b"no Worktree" in p.stderr


@pytest.mark.parametrize("kind,content,line_no", [
    ("list-number", "1. Worktree: {wt}, branch review/topic, tip {tip}\n", 1),
    ("tag-prefix", "[meta] Worktree: {wt}, branch review/topic, tip {tip}\n", 1),
    ("worktree-branch", "Worktree/branch: {wt}, review/topic, tip {tip}\n", 1),
    ("later-no-colon", "# Report\nWorktree {wt}, branch review/topic, tip {tip}\n", 2),
])
def test_carried_header_like_forms_refused(repo, kind, content, line_no):
    _, wt, report, tip = repo
    text = content.format(wt=wt, tip=tip)
    offending = text.splitlines()[line_no - 1].strip()
    report.write_text(text)
    p = run(repo, "echo", "ran")
    stderr = p.stderr.decode()
    assert p.returncode == 1 and not p.stdout, (kind, p)
    assert f"line {line_no}:" in stderr and offending in stderr, (kind, stderr)


@pytest.mark.parametrize("label", [
    "**Worktree:**", "- Worktree:", "> Worktree:", "# Worktree:", "`Worktree:`",
    "worktree:", "  WoRkTrEe :", "**Worktree**:", "__Worktree__:",
])
@pytest.mark.parametrize("prefix,number", [("", 1), ("# Title\nBody\n", 3), ("valid", 2)])
def test_header_position(repo, label, prefix, number):
    report = repo[2]
    header = report.read_text()
    report.write_text((header if prefix == "valid" else prefix) + header.replace("Worktree:", label))
    p = run(repo, "echo", "ran")
    assert p.returncode == 1 and not p.stdout and f"line {number}:".encode() in p.stderr, p


@pytest.mark.parametrize("fault,reason", [
    ("bare", "line 1:"),
    ("branch", "git reports"), ("moved", "git reports"), ("short", "FULL_SHA"),
    ("detached", "detached"), ("unregistered", "registered"), ("symlink", "canonical"),
    ("relative", "canonical"), ("deleted", "No such file"), ("replaced", "disagrees"),
    ("missing", "No such file"), ("directory", "directory"), ("encoding", "decode"),
    ("empty", "empty"), ("partial", "FULL_SHA"), ("late", "misplaced"), ("duplicate", "duplicate"),
    ("git-error", "exit status 9"), ("git-partial", "incomplete"), ("git-unknown", "git reports"),
    ("rev-error", "exit status 8"), ("lane", "missing lane"),
])
def test_refusal(repo, fault, reason, monkeypatch):
    main, wt, report, tip = repo
    line = report.read_text()
    if fault == "branch":
        report.write_text(line.replace("review/topic", "lane"))
    elif fault == "moved":
        git(wt, "commit", "-qm", "move", "--allow-empty")
    elif fault == "short":
        report.write_text(line.replace(tip, tip[:12]))
    elif fault == "detached":
        git(wt, "checkout", "-q", "--detach")
    elif fault in ("unregistered", "symlink"):
        other = wt.with_name("alias")
        if fault == "symlink":
            other.symlink_to(wt)
        else:
            git(main, "clone", "-q", "-b", "review/topic", main, other)
        report.write_text(line.replace(str(wt), str(other)))
    elif fault == "relative":
        report.write_text(line.replace(str(wt), "scratch"))
    elif fault in ("deleted", "replaced"):
        wt.rename(wt.with_name("old"))
        if fault == "replaced":
            git(main, "clone", "-q", "-b", "review/topic", main, wt)
    elif fault in ("missing", "directory"):
        report.unlink()
        if fault == "directory":
            report.mkdir()
    elif fault == "encoding":
        report.write_bytes(b"\xff")
    elif fault in ("bare", "empty", "partial", "late", "duplicate"):
        report.write_text({"bare": "Worktree", "empty": "", "partial": "Worktree:", "late": "header\n" + line,
                           "duplicate": line * 2}[fault])
    elif fault == "lane":
        report.write_text("legacy")
        main.rename(main.with_name("moved"))
        p = subprocess.run([PYTHON, main.with_name("moved") / SCRIPT, report, main, "--", "echo", "ran"],
                           capture_output=True)
    else:
        fake = main / "git"
        real = shutil.which("git")
        body = {"git-error": "exit 9", "git-partial": "echo worktree",
                "git-unknown": f"printf 'worktree {wt}\\0HEAD {tip}\\0branch refs/heads/review/topic\\0unknown\\0\\0'",
                "rev-error": f'[ "$3" = rev-parse ] && exit 8\nexec "{real}" "$@"'}[fault]
        fake.write_text("#!/bin/sh\n" + body + "\n")
        fake.chmod(0o755)
        monkeypatch.setenv("PATH", f"{main}:{os.environ['PATH']}")
    if fault != "lane":
        p = run(repo, "echo", "ran")
    print(fault, p.stderr.decode().strip())
    assert p.returncode == 1 and not p.stdout and reason.encode() in p.stderr, p


@pytest.mark.parametrize("status", [0, 23, 126, 127, -signal.SIGTERM])
def test_exec(repo, status):
    code = ("import os,sys; os.write(1, bytes(range(256))); "
            + (f"os.kill(os.getpid(), {-status})" if status < 0 else f"sys.exit({status})"))
    p = run(repo, PYTHON, "-c", code)
    print(status, p.returncode, len(p.stdout))
    assert p.returncode == status and p.stdout == bytes(range(256))


def test_launch_errors(repo):
    for path, expected in [(repo[2], 126), (repo[2].with_name("missing"), 127)]:
        p = run(repo, path)
        print(p.returncode, p.stderr.decode().splitlines()[-1])
        assert p.returncode == expected and not p.stdout and str(path).encode() in p.stderr
    assert run(repo).returncode == 1


@pytest.mark.parametrize("section,key,tool,extra", [
    ("pre_review", "command", "reportlint.py", ["--brief", "{brief}", "--tree", "{report-tree}", "--pre-review"]),
    ("review_lint", "command", "mjs/reportlint_job.py", ["--brief", "{brief}", "--tree", "{report-tree}"]),
    ("review_rangelint", "command", "mjs/revlint_job.py", ["--tree", "{report-tree}", "--out", "{out}", "--review", "{review}"]),
    ("review_rangelint", "identity", "mjs/revlint_job.py", ["--tree", "{report-tree}", "--resolve"]),
])
def test_config(repo, section, key, tool, extra):
    main, wt, report, tip = repo
    config = yaml.safe_load((ROOT / "config/servbot.yaml").read_text())
    words = config[section][key]
    home = "/home/chris/MML1"
    python = home + "/.venv/bin/python"
    child = home + "/tools/" + tool
    wrapper = home + "/" + str(SCRIPT)
    assert words == [python, wrapper, "{report}", "{worktree}", "--", python, child, "{report}", *extra]
    base = git(main, "rev-parse", "HEAD")
    header = report.read_text()
    report.write_text(header + f"Review range: {base}..{tip}\nTested: {tip}\n")
    brief = report.with_name("m7-example-r1-task.md")
    brief.write_text("# Example\n")
    values = {python: PYTHON, wrapper: main / SCRIPT, child: ROOT / "tools" / tool, "{report}": report,
              "{brief}": brief, "{worktree}": main, "{out}": main / "out", "{review}": "example"}
    cmd = [values.get(w, w) for w in words]
    if section == "pre_review":
        cmd[-1] = "--list-inputs"  # reportlint forbids combining this with --pre-review
        expected = str(report)
    elif key == "identity":
        expected = f"revlint-range: {base} {tip}\n"
    else:
        cmd.append("--dry-run")
        expected = f"tree={wt} head={tip}" if section == "review_lint" else f"range={base}..{tip}"
    p = subprocess.run(cmd, capture_output=True, text=True)
    assert p.returncode == 0 and expected in p.stdout and str(wt) in p.stderr, p
    if key == "identity":
        assert p.stdout == expected
    report.write_text(header.replace("review/topic", "lane"))
    bad = subprocess.run(cmd, capture_output=True, text=True)
    print(section, key, bad.stderr.strip())
    assert bad.returncode == 1 and "git reports" in bad.stderr and not bad.stdout


@pytest.mark.parametrize("operation", ["worktree", "rev-parse"])
def test_git_timeout(repo, operation, monkeypatch):
    import runpy

    main, _, report, _ = repo
    entry = runpy.run_path(str(main / SCRIPT))["main"]
    real = subprocess.run

    def timeout(cmd, **kwargs):
        if cmd[3] == operation:
            raise subprocess.TimeoutExpired(cmd, kwargs["timeout"])
        return real(cmd, **kwargs)

    monkeypatch.setattr(subprocess, "run", timeout)
    monkeypatch.setattr(os, "execvp", lambda *_: pytest.fail("ran despite timeout"))
    with pytest.raises(SystemExit, match="timed out") as error:
        entry([str(report), str(main), "--", "echo"])
    print(operation, error.value)

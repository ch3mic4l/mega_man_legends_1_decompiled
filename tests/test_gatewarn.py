"""Gate policy through the real bash wrapper, Git histories and retained log readers."""
import shlex
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/mjs"), str(ROOT / "tests")]
import checksummary
import commitgate
import gate
import gateplan
import reportlint
from test_mergeloss import Repo, three

REV = "a" * 40
HEADER = gateplan.header("0123456789ab", "test", "tip", REV, "code")


def run(checks, exit_code, last):
    p = subprocess.run(["bash", "-ec", gate.script(checks, HEADER)], capture_output=True, text=True)
    print(p.stdout)
    assert (p.returncode, p.stdout.splitlines()[-1]) == (exit_code, last), p.stderr
    return p.stdout


def command(tool, *args):
    return shlex.join([sys.executable, str(ROOT / "tools" / (tool + ".py")), *args])


@pytest.mark.parametrize("integration,lane", [(False, True), (True, False), (True, True), (False, False)])
def test_clash(tmp_path, integration, lane):
    repo = Repo(tmp_path)
    path = "src/file with spaces.c"
    base = repo.commit({path: "base\n"})
    mine = repo.commit({path: "mine\n"}, base)
    repo.git("update-ref", "HEAD", mine)
    master = repo.commit({path: "integration\n"}, base) if integration else base
    other = repo.commit({path: "other\n"}, base) if lane else base
    cmd = command("branchclash", "--repo", str(tmp_path), "--base", base, "--master", master, "--branches", other)
    word = "FAIL" if integration else "WARN" if lane else "PASS"
    log = run([("branchclash", cmd)], int(integration),
              "gate: 0/1 passed" if integration else "gate: 1/1 passed, 1 WARN" if lane else "gate: 1/1 passed")
    assert f"gate: branchclash: {word}" in log
    for ref, clash in [(master, integration), (other, lane)]:
        assert (f"{path} with {ref}" in log) == clash


@pytest.mark.parametrize("lost,surplus", [(False, True), (True, False), (True, True), (False, False)])
@pytest.mark.parametrize("mode", ["--commit", "--range"])
def test_loss(tmp_path, lost, surplus, mode):
    repo = Repo(tmp_path)
    one, two = {"a.c": "a\n"}, {"b.c": "b\n"}
    msg = "merge\n\nMerge-dropped: b.c: already retained" if surplus else "merge"
    base, _, _, tip = three(repo, {}, one, two, two if lost else {**one, **two}, msg)
    cmd = command("mergeloss", "--root", str(tmp_path), mode, tip if mode == "--commit" else f"{base}..{tip}")
    log = run([("mergeloss", cmd)], int(lost),
              "gate: 0/1 passed" if lost else "gate: 1/1 passed, 1 WARN" if surplus else "gate: 1/1 passed")
    assert ("closes nothing" in log) == surplus
    assert ("gate: mergeloss: FAIL" in log) == lost


@pytest.mark.parametrize("cmd", ["false", "exit 42", "true", "echo bogus >&3", "printf WARN >&3; exit 1",
                                 "printf WARN >&3; kill -KILL $$", "false | true", "printf WARNWARN >&3"])
@pytest.mark.parametrize("name", ["branchclash", "mergeloss"])
def test_crash(name, cmd):
    log = run([(name, cmd)], 1, "gate: 0/1 passed")
    assert f"gate: {name}: FAIL" in log
    assert log.count(f"gate: {name}: no valid verdict on fd 3") == int(cmd in ("true", "echo bogus >&3", "printf WARNWARN >&3"))


def verdict(log):
    rec = gateplan.new("test", "tip", REV, "split", [("code", "key", ["branchclash", "mergeloss"], False)], "0123456789ab")
    rec["complete"] = True
    rec["halves"][0]["job"] = "j"
    return gateplan.evaluate(rec, lambda _: (dict(id="j", key="key", state="done", exit=0), log))


def test_readers():
    log = run([(name, "printf WARN >&3") for name in ("branchclash", "mergeloss")], 0, "gate: 2/2 passed, 2 WARN")
    rc, lines = verdict(log)
    assert rc == 0 and all("2 WARN" in x for x in lines)
    assert reportlint.h13_gate_log(log, None, None)[0] == "ok"
    assert checksummary.gate_section(log, "branchclash")[1] == 0
    job = dict(state="done", exit=0)
    assert commitgate.code_gate_run(job, log) == 0
    for bad in [log.replace("2 WARN", "1 WARN"), log.replace(", 2 WARN", ""), log.replace("mergeloss", "make check"),
                log.replace("mergeloss: WARN", "mergeloss: FAIL"), log.replace("mergeloss: WARN", "mergeloss: UNKNOWN"),
                log.split("gate: 2/")[0], log + "gate: 2/2 passed, 2 WARN\n", log.replace("mergeloss", "branchclash")]:
        assert verdict(bad)[0] != 0
        assert reportlint.h13_gate_log(bad, None, None)[0].startswith("gap")
        assert isinstance(checksummary.gate_section(bad, "branchclash"), str)
        assert commitgate.code_gate_run(job, bad) != 0
    assert verdict(log.replace("mergeloss", "x").replace("branchclash", "mergeloss").replace("x:", "branchclash:"))[0] != 0


def test_mixed():
    log = run([("mergeloss", "printf WARN >&3"), ("branchclash", "exit 1")], 1, "gate: 1/2 passed, 1 WARN")
    assert checksummary.gate_section(log, "branchclash")[1] == 1
    assert reportlint.h13_gate_log(log, None, None)[2][-1][1] == "FAIL"


def test_refusal(monkeypatch):
    monkeypatch.setattr(gate, "git", lambda *a, **k: REV if "lane3" in a[-1] else None)
    with pytest.raises(SystemExit, match="integration"):
        gate.other_tips("lane4")
    with pytest.raises(SystemExit, match="cannot publish"):
        gate.publish_tips([])


def test_bad_reason(tmp_path):
    repo = Repo(tmp_path)
    _, _, _, tip = three(repo, {}, {"a": "a"}, {"b": "b"}, {"a": "a", "b": "b"},
                         "merge\n\nMerge-dropped: b: already retained\nMerge-dropped: a: stale")
    cmd = command("mergeloss", "--root", str(tmp_path), "--commit", tip)
    log = run([("mergeloss", cmd)], 1, "gate: 0/1 passed")
    assert "unreadable reason" in log and "closes nothing" in log


def test_clash_integration_rename(tmp_path):
    repo = Repo(tmp_path)
    tail = "".join(f"unchanged {i}\n" for i in range(20))
    base = repo.commit({"src/a.c": "base\n" + tail})
    mine = repo.commit({"src/a.c": "mine\n" + tail}, base)
    repo.git("update-ref", "HEAD", mine)
    master = repo.commit({"src/b.c": "integration\n" + tail}, base)
    cmd = command("branchclash", "--repo", str(tmp_path), "--base", base, "--master", master, "--branches", base)
    log = run([("branchclash", cmd)], 1, "gate: 0/1 passed")
    assert f"branchclash: CONFLICT src/b.c with {master}" in log


@pytest.mark.parametrize("kind,field,rc,extra,ok", [
    ("branchclash", "WARN", 0, "", True),
    ("branchclash", None, 0, "", False),
    ("branchclash", "PASS", 0, "", False),
    ("branchclash", "UNKNOWN", 0, "", False),
    ("branchclash", "WARN", 1, "", False),
    ("claimslint", "WARN", 0, "", False),
    ("branchclash", "WARN", 0, " FAIL", False),
])
def test_warn_report_cli(tmp_path, kind, field, rc, extra, ok):
    repo = Repo(tmp_path)
    base = repo.commit({"x.md": "old"})
    tip = repo.commit({"x.md": "new"}, base)
    repo.git("update-ref", "HEAD", tip)
    team = tmp_path / ".team"
    team.mkdir()
    report = team / "m7-x-r1-report.md"
    brief = team / "m7-x-r1-task.md"
    brief.write_text(f"# Task m7-x (attempt r1)\nChecks: `tools/{kind}.py`\n")
    record = team / "m7-x-r1-check.txt"
    warning = f"# gate result: {field}\n" if field else ""
    record.write_text(f"# checksummary: record v1\n# check: {kind}\n# label: tip\n# command: tools/{kind}.py\n"
                      f"# rev: {tip}\n# dirty: 0\n# exit: {rc}\n{warning}# ---\nbranchclash: CONFLICT src/a.c with {base}{extra}\n")
    # A textual PASS can itself clear H11. Exercise the retained run separately.
    for claim, rules in [("", ["H11"]), (": PASS", ["U1", "K3"])]:
        body = f"- {kind}{claim} (`.team/{record.name}` exit 0)" if claim else f"- {kind}: retained record"
        report.write_text(f"Worktree: {tmp_path}, branch main, tip {tip}\n# m7-x r1 report\nReview range: {base}..{tip}\n"
                          f"## Checks\n{body}\nTested: {tip}\nSTATUS: DONE\n")
        p = subprocess.run([sys.executable, str(ROOT / "tools/reportlint.py"), str(report), "--brief", str(brief),
                            "--tree", str(tmp_path)], capture_output=True, text=True)
        print(p.stdout)
        assert p.returncode == int(not ok), (p.stdout, p.stderr)
        for rule in rules:
            assert (f"reportlint: [{rule}]" in p.stdout) == (not ok), p.stdout

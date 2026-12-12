"""Only synthetic cache trees and scheduler records."""
import json
import os
from pathlib import Path
import sys
import time

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/mjs"))
import runprune as rp  # noqa: E402

REV = "a" * 40
TIP = "b" * 40
KEY = "mml-codeprep-" + REV[:12] + "-" + "1" * 20
TOOLS = "code-tools-" + "e" * 64


def age(path, days=4):
    when = time.time() - days * rp.DAY
    for entry in [*path.rglob("*"), path]:
        os.utime(entry, (when, when), follow_symlinks=False)


def prep(base, key=KEY):
    p = base / key
    p.mkdir()
    (p / "record.json").write_text(json.dumps(dict(key=key, rev=REV)))
    (p / ("code-" + "c" * 64)).mkdir()
    age(p)
    return p


@pytest.fixture
def tree(tmp_path, monkeypatch):
    base, pm = tmp_path / "prep", tmp_path / "pm"
    base.mkdir()
    pm.mkdir()
    jobs = []

    def listing(cmd, **kwargs):
        assert cmd == ["mjs", "ls", "--json"]
        return json.dumps(jobs)

    monkeypatch.setattr(rp.subprocess, "check_output", listing)

    def run(apply=True, tips=(TIP,)):
        return rp.prune(base, pm, rp.active_names(), tips, time.time(), apply=apply)

    return base, pm, jobs, run


def test_dry_then_expire(tree):
    base, _, _, run = tree
    old = prep(base)
    before = list(base.rglob("*"))
    assert run(False) > 0
    assert list(base.rglob("*")) == before
    run()
    assert not old.exists()
    new = rp.reserve(base, KEY)
    assert new != KEY and rp.reserve(base, KEY) == new


@pytest.mark.parametrize("field", ["key", "inputs", "argv", "cwd"])
def test_live(tree, field):
    base, _, jobs, run = tree
    old = prep(base)
    jobs.append(dict(state="queued", inputs=[]))
    jobs[0][field] = dict(key=KEY, inputs=[str(old / "index")],
                          argv=["code-" + "c" * 64], cwd=str(old))[field]
    run()
    assert old.exists()


def test_nested_mtime_and_directory(tree):
    base, _, _, run = tree
    p = prep(base)
    os.utime(p / "record.json")
    run()
    assert p.exists()
    age(p)
    os.utime(p)
    run()
    assert p.exists()


def test_keep_tip_and_closure(tree):
    base, _, _, run = tree
    old, fresh = prep(base), prep(base, KEY[:-1] + "2")
    age(fresh, 3)
    code = base / ("code-" + "4" * 64)
    code.mkdir()
    (code / "manifest.json").write_text(json.dumps(dict(rev=REV, tools=dict(folder=TOOLS))))
    tools = base / TOOLS
    tools.mkdir()
    age(tools)
    age(code)
    run(tips=[REV])
    assert not old.exists() and fresh.exists() and code.exists() and tools.exists()


def test_race_after_scan(tree, monkeypatch):
    base, _, _, run = tree
    p = prep(base)
    plan = rp.plan

    def race(*args):
        result = plan(*args)
        assert p in result
        assert rp.reserve(base, KEY) == KEY
        return result

    monkeypatch.setattr(rp, "plan", race)
    run()
    assert p.is_dir()


def test_unrelated_and_symlink(tree):
    base, pm, _, run = tree
    p = prep(base)
    outside = pm / "unrelated"
    outside.write_text("keep")
    (p / "link").symlink_to(outside)
    age(p)
    run()
    assert p.exists() and outside.read_text() == "keep"


def test_harvest_and_sweep(tree):
    _, pm, jobs, run = tree
    token = "d" * 16
    p = pm / ("pf-" + token)
    p.mkdir()
    job = "261212-000000-abcdef"
    request = dict(rev=REV, token=token, func="example")
    (p / "request.json").write_text(json.dumps(dict(request, portable=True, sweep=True)))
    (p / "portable.json").write_text(json.dumps(dict(job=job)))
    age(p)
    run()
    assert p.exists()
    (p / "harvest.json").write_text(json.dumps(dict(request, job=job)))
    age(p)
    run()
    assert p.exists()
    (p / "sweep.done").write_text(token)
    age(p)
    jobs.append(dict(state="running", key=f"mml-pm-{REV}-{token}-search", inputs=[]))
    run()
    assert p.exists()
    jobs.clear()
    run()
    assert not p.exists()

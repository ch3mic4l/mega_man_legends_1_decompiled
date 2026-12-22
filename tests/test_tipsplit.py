"""m7-gatecode1fix1 (finding 2 of the m7-gatecode1 r1 review): tools/mjs/tip_test.py and suite.py split their code-only work
off the home allocation into one gate plan, with the function batches run on the submitting host. Fakes only: no MJS job."""
import json
from pathlib import Path
import re
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import gateplan  # noqa: E402
import tip_test as tip  # noqa: E402

R = "a" * 40
SNAP = (Path("/mjs/runs/mml-codesnap/split-" + "c" * 64), "d" * 64, "split")
DISC = {"make check", "pc-san part disc"}   # make hygiene: code-only since m7-homeshrink1 (untested_functional.unit_cpp_flags)
ENTRY_NOW = (ROOT / "tools" / "mjs" / "code_entry.py").read_text()


def names(part):
    return [n for n, _c in part]


def test_launch_cli_forwards_queue_wait_cap(monkeypatch):
    seen = []
    monkeypatch.setattr(tip.subprocess, "check_output", lambda *a, **kw: R)
    monkeypatch.setattr(tip, "launch", lambda *a, **kw: seen.append(kw) or 0)
    assert tip.main(["launch", R, "--steps", "check,pc-check", "--queue-wait-cap", "123"]) == 0
    assert seen == [{"cap": 123}]


@pytest.mark.parametrize("head,dirty,found,why", [("b" * 40, False, SNAP, "not the clean committed HEAD"),
                                                  (R, True, SNAP, "not the clean committed HEAD"),
                                                  (None, True, SNAP, "not the clean committed HEAD"),
                                                  (R, False, None, "no code-only snapshot")])
def test_home_route_when_the_split_cannot_run(head, dirty, found, why):
    got, line = tip.route(R, head, dirty, lambda _r: found, lambda _r: ENTRY_NOW)
    assert got is None and line.startswith("mjstest: route: home (") and why in line


def test_split_route_on_a_clean_head_with_a_snapshot():
    assert tip.route(R, R, False, lambda _r: SNAP, lambda _r: ENTRY_NOW) == (SNAP, None)


@pytest.mark.parametrize("text,why", [("if folder != '/mjs/runs/mml-codesnap/' + rev:\n    raise ValueError('x')\n",
                                       "'s code_entry.py predates split snapshots; merge some-int"),
                                      (None, " has no readable tools/mjs/code_entry.py")])
def test_home_route_when_the_revisions_code_entry_cannot_run_the_split_snapshot(text, why, monkeypatch):
    """m7-gateroute1: the code half runs REV's own code_entry.py; one from before m7-gatecode1 refuses a split folder."""
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "some-int")   # the message names the configured branch
    seen = []
    got, line = tip.route(R, R, False, lambda _r: SNAP, lambda r: seen.append(r) or text)
    assert got is None and line == "mjstest: route: home (" + R[:10] + why + ")" and seen == [R]


def test_pc_test_routes_runtime_programs_to_the_code_half_and_batches_to_the_host():
    home, code, host = tip.routed(["check", "pc-check", "pc-test"])
    assert names(home) == ["make check"]
    want = ["code build", "make pc-check", "make pc", *[n for n, _c in tip.RUNTIME if n not in tip.HOME_RUNTIME], "pc_cardtest"]
    assert names(code) == want and host == [("functest", "pc-test")]
    assert not set(names(code)) & DISC


def test_pc_san_test_keeps_the_disc_part_home():
    home, code, host = tip.routed(["check", "pc-check", "pc-san-test"])
    assert names(home) == ["make check", "make pc-san", "pc-san part disc"]
    assert names(code) == ["code build", "make pc-check", "make pc-san", "pc-san part code"]
    assert host == [("functest-san", "pc-san-test")] and "--san" in tip.FUNCTEST["pc-san-test"]


def test_quick_tier_passes_quick_to_the_host_batches():
    _h, _c, host = tip.routed(["pc-test-quick"])
    assert host == [("functest", "pc-test-quick")] and tip.FUNCTEST["pc-test-quick"][-1] == "--quick"
    with pytest.raises(ValueError):
        tip.routed(["pc-test", "pc-test-quick"])


def test_a_home_runtime_program_goes_home_with_its_build(monkeypatch):
    monkeypatch.setattr(tip, "HOME_RUNTIME", frozenset({"pc_cdtest"}))
    home, code, _host = tip.routed(["pc-test"])
    assert names(home) == ["make pc", "pc_cdtest"] and "pc_cdtest" not in names(code)


def test_runtime_list_is_the_makefile_list():
    text = (ROOT / "Makefile").read_text()
    block = re.search(r"^define PC_RUNTIME_TESTS\n(.*?)^endef", text, re.M | re.S)[1]
    progs = re.findall(r"build/pc/(pc_\w+)", block)
    assert [re.search(r"build/pc/(pc_\w+)", c)[1] for _n, c in tip.RUNTIME] == progs


def test_sanparts_covers_every_san_test_program_but_the_function_batches():
    import sanparts
    src = (ROOT / "tools" / "pc" / "san_test.py").read_text()
    main = src[src.index("        run_controls(rep, build, env, t)"):src.index("        run_replay(rep, build, env, t, count)")]
    ran = set(re.findall(r'check_program\(rep, "([^"]+)"', main))
    assert ran == {n for n, _e, _p in sanparts.PROGRAMS} and "run_functest(" in main


def fake_submit(fail_half=None):
    seen = []

    def submit(argv, key, cwd=None):
        half = argv[argv.index("-n") + 1].rsplit("-", 1)[1]
        seen.append((half, key, argv))
        if half == fail_half:
            return subprocess.CompletedProcess(argv, 1, stdout="")
        return subprocess.CompletedProcess(argv, 0, stdout=f"261209-00000{len(seen)}-abcdef\n")
    return submit, seen


def run_split(tmp_path, monkeypatch, *, home_ok=True, code_ok=True, functest=(0, None), fail_half=None,
              targets=("check", "pc-check", "pc-test")):
    monkeypatch.setattr(tip, "ROOT", tmp_path)
    submit, seen = fake_submit(fail_half)
    monkeypatch.setattr(tip.mjs_submit, "submit", submit)
    monkeypatch.setattr(tip, "status", lambda job: {"id": job, "state": "queued"})
    monkeypatch.setattr(tip, "logs", lambda job: "")
    real = subprocess.run
    monkeypatch.setattr(tip.subprocess, "run", lambda a, *r, **k: subprocess.CompletedProcess(a, 0)
                        if a[:2] == ["mjs", "wait"] else real(a, *r, **k))
    recs = {}

    def fetch(job):
        rec = recs["rec"]
        h = next(x for x in rec["halves"] if x.get("job") == job)
        ok = home_ok if h["half"] == "home" else code_ok
        n = len(h["checks"])
        lines = [gateplan.header(rec["plan"], "tip-test", "tip-test", R, h["half"])]
        lines += [f"gate: {c}: {'PASS' if ok or i else 'FAIL (exit 2)'}" for i, c in enumerate(h["checks"])]
        lines.append(f"gate: {n if ok else n - 1}/{n} passed")
        return {"id": job, "key": h["key"], "state": "done" if ok else "failed", "exit": 0 if ok else 1}, "\n".join(lines) + "\n"
    monkeypatch.setattr(gateplan, "mjs_fetch", fetch)
    real_save = gateplan.save

    def save(rec, path):
        recs["rec"] = rec
        return real_save(rec, path)
    monkeypatch.setattr(tip.gateplan, "save", save)
    code, line = functest
    line = line or f"pc-functest MJS: PASS (12 checks, 3 function(s); groups g1; rev {R})"
    if fail_half is None:
        rc = tip.launch(R, list(targets), wait=1, state=(R, False), resolve=lambda _r: SNAP, entry=lambda _r: ENTRY_NOW)
    else:
        with pytest.raises(ValueError, match="plan stays incomplete"):
            tip.launch_split(R, list(targets), 1, 0, SNAP, functest=lambda t: (code, line))
        return None, seen, recs.get("rec")
    return rc, seen, recs["rec"]


@pytest.fixture
def host(monkeypatch):
    calls = []

    def set_result(code=0, line=None):
        def fn(target):
            calls.append(target)
            return code, line or f"pc-functest MJS: PASS (12 checks, 3 function(s); groups g1; rev {R})"
        monkeypatch.setattr(tip, "host_functest", fn)
    set_result()
    return set_result, calls


def test_split_launch_passes_only_when_every_part_passed(tmp_path, monkeypatch, host, capsys):
    rc, seen, rec = run_split(tmp_path, monkeypatch)
    out = capsys.readouterr().out
    assert rc == 0 and out.splitlines()[-1] == f"mjstest {R}: PASS (plan {rec['plan']})"
    assert [h for h, _k, _a in seen] == ["home", "code"] and host[1] == ["pc-test"]
    assert "--code-only" in seen[1][2] and "--game-data" in seen[0][2] and rec["complete"] is True
    assert f"mjstest: {R} plan " in out and "mjstest: route: split" in out


@pytest.mark.parametrize("kw,want,word", [({"home_ok": False}, 1, "FAIL"), ({"code_ok": False}, 1, "FAIL")])
def test_split_launch_fails_when_a_job_half_fails(tmp_path, monkeypatch, host, capsys, kw, want, word):
    rc, _seen, rec = run_split(tmp_path, monkeypatch, **kw)
    assert rc == want and capsys.readouterr().out.splitlines()[-1] == f"mjstest {R}: {word} (plan {rec['plan']})"


@pytest.mark.parametrize("code,line,want,word", [
    (1, "pc-functest MJS: FAIL (group g1; job j1; rev " + R + ")", 1, "FAIL"),
    (2, "functest_mjs: NO VERDICT: MJS GAP: MJS unavailable", 2, "NO VERDICT"),
    (0, "pc-functest MJS: PASS (12 checks, 3 function(s); groups g1; rev " + "c" * 40 + ")", 2, "NO VERDICT")])
def test_split_launch_host_batches_decide_too(tmp_path, monkeypatch, host, capsys, code, line, want, word):
    host[0](code, line)
    rc, _seen, rec = run_split(tmp_path, monkeypatch)
    assert rc == want and capsys.readouterr().out.splitlines()[-1] == f"mjstest {R}: {word} (plan {rec['plan']})"


def test_partial_submission_leaves_an_incomplete_plan_without_verdict(tmp_path, monkeypatch, host):
    _rc, seen, rec = run_split(tmp_path, monkeypatch, fail_half="code")
    assert [h for h, _k, _a in seen] == ["home", "code"] and rec["complete"] is False
    assert gateplan.evaluate(rec, gateplan.mjs_fetch)[0] == 2


def test_check_reads_the_plan_line_and_never_trusts_the_waiter(tmp_path, monkeypatch, host, capsys):
    rc, _seen, rec = run_split(tmp_path, monkeypatch)
    out = tmp_path / "out"
    out.write_text(capsys.readouterr().out)
    assert tip.check(R, ["check", "pc-check", "pc-test"], out) == 0
    with pytest.raises(ValueError, match="is for"):        # a plan of another revision is never this revision's verdict
        tip.plan_verdict("c" * 40, next((tmp_path / ".team/gate-plans").glob("*.json")))


def test_home_fallback_is_todays_single_job(monkeypatch, capsys):
    seen = []
    monkeypatch.setattr(tip, "launch_single", lambda *a: seen.append(a) or 0)
    assert tip.launch(R, ["check", "pc-test"], wait=1, state=("b" * 40, False)) == 0
    assert seen == [(R, ["check", "pc-test"], 1, 0)] and "mjstest: route: home (" in capsys.readouterr().out


@pytest.mark.parametrize("target,limit", [("pc-test", "45m"), ("pc-san-test", "2h")])
def test_home_timeout_in_split_plan(target, limit):
    _, jobs, _ = tip.plan(R, ["check", target], 0, SNAP)
    home = next(argv for half, _, argv in jobs if half == "home")
    assert home[home.index("-t") + 1] == limit


def test_sizes_are_honest_and_small_where_they_can_be():
    for c, _m, t in (tip.HOME_SIZE, tip.CODE_SIZE):
        assert int(c) <= 4 and not t.endswith("h")


def test_hygiene_runs_in_the_code_half():
    """m7-homeshrink1: `make hygiene` leaves home (its one LOGO read, untested_functional --check, reads tracked configs there)."""
    home, code, _host = tip.routed(["check", "hygiene"])
    assert "make hygiene" in names(code) and "make hygiene" not in names(home) and names(home) == ["make check"]

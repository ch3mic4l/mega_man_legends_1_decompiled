"""m7-gatecode1: gate routing onto the code-only route and reusable split snapshots, with invented trees and no MJS job.

Covers the route chosen per check (a disc-reading or unclassified check never leaves home), the split-digest match and the
home fallback when no snapshot matches, the combined verdict (FAIL when either half fails) and the split snapshot's contents,
digest and install checks."""
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
# gate.py adds its own ROOT's folders; a test that points ROOT at a made-up repository needs the real ones here, whatever ran before it
sys.path.insert(0, str(ROOT / "tools" / "orch"))
sys.path.insert(0, str(ROOT / "tools" / "pc" / "win"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import codesnap as cs  # noqa: E402
import code_entry  # noqa: E402
import gate  # noqa: E402

B, R = "b" * 40, "a" * 40
SNAP = (Path("/mjs/runs/mml-codesnap/split-" + "c" * 64), "d" * 64, "split")
TIPS = [("mml1-1.0", "1" * 40), ("lane6", "6" * 40)]
FARM = {"tests/test_farm_a.py"}
# the gated revision's tools/mjs/code_entry.py (m7-gateroute1): today's file accepts both snapshot forms
ENTRY_NOW = (ROOT / "tools" / "mjs" / "code_entry.py").read_text()
# every check that reads disc data, or that nobody classified: never on the code-only route
HOME_ONLY = {"make check", "make mergetests-range", "make pc-test", "make pc-san-test", "pytest", "tools/routelint.py",
             "pc-san part disc"}
# m7-homeshrink1: the parts a final gate's two suites split into (tools/mjs/tip_test.py routed), by half
SUITE_PARTS = {"code build", "make pc", "pc_cardtest", "make pc-san", "pc-san part code", "pc-functest", "pc-functest (san)"}


def checks(kind, files=("tests/test_farm_a.py", "tests/test_local_b.py", "config/x.yaml"), also=("tools/routelint.py",)):
    return gate.steps(kind, "mml-m7-x-r1", B, R, list(files), TIPS, list(also))


def halves(kind, found=SNAP, route="auto", paths=(), headers=(), **kw):
    """PATHS/HEADERS: a commit gate's changed paths and LOGO's headers (default: an ordinary commit, no LOGO header)."""
    return gate.plan(kind, checks(kind, **kw), R, route, resolve=lambda _sha: found, farm=FARM, paths=list(paths),
                     headers=list(headers), entry=lambda _sha: ENTRY_NOW)


def test_ordinary_commit_takes_the_code_only_route():
    """GATECODE-Q1 (b): an src/ commit is one code-only job of make check's code parts; the brief's --also stays home."""
    got, why = halves("commit", paths=["src/main/main_80011940.c"], headers=[])
    assert [h for h, _c in got] == ["home", "code"] and why.startswith("gate: route: split (code half")
    home, code = (dict(c) for _h, c in got)
    assert list(code) == ["code build", "code payloads", "gprobe", "absrefs", "functest_names", "dataclash", "dualentry"]
    assert list(home) == ["tools/routelint.py"] and "make check" not in home and "make check" not in code
    plain, why = gate.plan("commit", checks("commit", also=()), R, "auto", resolve=lambda _s: SNAP, farm=FARM,
                           paths=["src/main/a.c"], headers=[], entry=lambda _s: ENTRY_NOW)
    assert [h for h, _c in plain] == ["code"] and why.startswith("gate: route: code (")


def test_the_tab_split_guard_joins_the_commit_code_job(monkeypatch):
    """m7-toolfix20afix1: at a revision with the guard it is the code half's last check, never a home half of its own."""
    monkeypatch.setattr(gate, "has_guard", lambda _rev: True)
    got, _why = halves("commit", paths=["src/main/a.c"], headers=[])
    home, code = (dict(c) for _h, c in got)
    assert list(code)[-2:] == ["dualentry", "tab-split guard"] and list(home) == ["tools/routelint.py"]
    alone, _why = halves("commit", paths=["src/main/a.c"], headers=[], also=())
    assert [h for h, _c in alone] == ["code"]
    full, _why = halves("commit", paths=["configure.py"], headers=[])
    assert [n for n, _c in full[0][1]] == ["make check", "tab-split guard", "tools/routelint.py"]


@pytest.mark.parametrize("path", ["tools/build_arc.py", "tools/mmlarc.py", "tools/disc/verify.py", "config/overlays.us.yaml",
                                  "config/disc.us.yaml", "src/logo/main.c", "config/check.us.sha1", "config/symbols.us.logo.txt",
                                  "tools/maspsx", "configure.py", "Makefile", "include/psyq/libcd.h"])
def test_a_packer_input_commit_runs_the_full_home_make_check(path):
    got, why = halves("commit", paths=["src/main/a.c", path], headers=["include/psyq/libcd.h"])
    assert [h for h, _c in got] == [None] and "packer input" in why and path in why
    assert [n for n, _c in got[0][1]] == ["make check", "tools/routelint.py"]


def test_commit_without_snapshot_falls_back_to_the_full_home_make_check():
    got, why = halves("commit", found=None, paths=["src/main/a.c"], headers=[])
    assert [h for h, _c in got] == [None] and "no code-only snapshot" in why
    assert [n for n, _c in got[0][1]] == ["make check", "tools/routelint.py"]


def test_packer_list_is_one_place_and_matches_folders_and_prefixes():
    assert gate.packer_input("tools/disc/cdsector.py") and gate.packer_input("tools/maspsx")
    assert gate.packer_input("config/symbols.us.logo.psyq.txt") and gate.packer_input("include/x.h", ["include/x.h"])
    assert not gate.packer_input("tools/discord.py") and not gate.packer_input("src/main/a.c")
    assert not gate.packer_input("include/x.h") and not gate.packer_input("config/symbols.us.main.txt")


def test_logo_headers_follow_includes_transitively():
    files = {"src/logo/main.c": '#include "common.h"\n#include "psyq/libcd.h"\n', "include/common.h": '#include "types.h"\n',
             "include/types.h": "", "include/psyq/libcd.h": "", "include/unused.h": ""}
    got = gate.logo_headers("x", show=files.get, listing=["src/logo/main.c"])
    assert got == ["include/common.h", "include/psyq/libcd.h", "include/types.h"]


def test_commit_code_checks_compare_exactly_the_code_payloads(tmp_path):
    """The `code payloads` check selects ROCK_NEO.EXE and the overlay BINs of check.us.sha1, never LOGO or an archive."""
    (tmp_path / "config").mkdir()
    lines = ["0" * 40 + "  build/us/SLUS_006.03", "0" * 40 + "  build/us/ROCK_NEO.EXE",
             *("0" * 40 + f"  build/us/ovl/st{i:02}.bin" for i in range(44)), "0" * 40 + "  build/us/disc/CDDATA/DAT/A.BIN"]
    (tmp_path / "config" / "check.us.sha1").write_text("\n".join(lines) + "\n")
    r = subprocess.run(["bash", "-o", "pipefail", "-c", dict(gate.COMMIT_CODE)["code payloads"]], cwd=tmp_path,
                       capture_output=True, text=True, env={"PATH": "/usr/bin:/bin", "TMPDIR": str(tmp_path)})
    assert r.returncode != 0          # the files are missing: never a pass
    sel = (tmp_path / "gate-code-payloads.sha1").read_text().splitlines()
    assert len(sel) == 45 and not any("SLUS" in x or "DAT" in x for x in sel)


@pytest.mark.parametrize("kind", ["tip", "final"])
def test_tip_and_final_split_by_route(kind):
    got, why = halves(kind)
    assert [h for h, _c in got] == (["home", "code"] + (["suite"] if kind == "final" else [])) and why.startswith("gate: route: split")
    home, code = (dict(c) for _h, c in got[:2])
    assert list(code)[:1] == ["code build"]
    assert set(code) == {"code build", "make pc-check", "git diff --check", "claimslint", "branchclash", "pytest (code)"}
    assert "make check" in home and "make mergetests-range" in home and "tools/routelint.py" in home
    # m7-homeshrink1: hygiene is code-only but needs the published verdict files (image jobs only): home in a tip gate, the
    # suite half (an image job) in a final gate, never the portable code half (MJS 261211-175301-209541)
    assert ("make hygiene" in home) == (kind == "tip")
    if kind == "final":
        suite = dict(got[2][1])
        assert list(home)[-2:] == ["make pc-san", "pc-san part disc"] and list(suite)[:2] == ["code build", "make hygiene"]
        assert SUITE_PARTS <= set(suite) and not set(suite) & HOME_ONLY


@pytest.mark.parametrize("kind", ["commit", "tip", "final"])
def test_a_disc_reading_check_is_never_on_the_code_route(kind):
    got, _why = halves(kind)
    for half, part in got:
        if half == "code":
            assert not {n for n, _c in part} & HOME_ONLY


def test_pytest_files_split_by_their_gate_class():
    got, _why = halves("tip")
    home, code = (dict(c) for _h, c in got)
    assert "tests/test_farm_a.py" in code["pytest (code)"] and "tests/test_local_b.py" not in code["pytest (code)"]
    assert "tests/test_local_b.py" in home["pytest"] and "tests/test_farm_a.py" not in home["pytest"]


def test_every_check_runs_exactly_once_across_the_halves():
    import tip_test
    for kind in ("tip", "final"):
        whole = [n for n, _c in checks(kind)]
        got, _why = halves(kind)
        split = [n for _h, part in got for n, _c in part if n not in ("code build", "pytest", "pytest (code)")]
        want = [n for n in whole if n != "pytest" and n not in gate.SUITES]
        if kind == "final":       # the two suites as their parts: tip_test.routed's, the host batches in the job
            sh, sc, host = tip_test.routed(["pc-test", "pc-san-test"])
            want += [n for n, _c in sh + sc if n != "code build"] + ["pc-functest", "pc-functest (san)"]
            assert [h for h, _t in host] == ["functest", "functest-san"]
        assert sorted(split) == sorted(want)


@pytest.mark.parametrize("found,reason", [(None, "no code-only snapshot"), (ValueError("bad manifest"), "unusable")])
def test_no_matching_snapshot_falls_back_to_one_home_job(found, reason):
    def resolve(_sha):
        if isinstance(found, Exception):
            raise found
        return found
    got, why = gate.plan("tip", checks("tip"), R, "auto", resolve=resolve, farm=FARM)
    assert [h for h, _c in got] == [None] and reason in why
    assert got[0][1] == checks("tip")


def test_route_home_forces_one_job():
    got, why = halves("tip", route="home")
    assert [h for h, _c in got] == [None] and "--route home" in why


def test_code_half_uses_the_code_only_route_and_priority():
    argv = gate.run_argv("tip", "m7-x-r1", R, "true", "code", 90)
    assert "--code-portable" in argv and "--code-only" not in argv and "--game-data" not in argv  # m7-gatefarm2
    assert argv[argv.index("--priority") + 1] == "90" and argv[argv.index("-c") + 1] == "4"
    assert argv[argv.index("-n") + 1] == "mml-m7-x-r1-gate-tip-code"
    home = gate.run_argv("tip", "m7-x-r1", R, "true", "home", None)
    assert "--game-data" in home and "--code-only" not in home and "--priority" not in home
    # the single home job keeps today's name and key shape
    one = gate.run_argv("commit", "m7-x-r1", R, "true")
    assert one[one.index("-n") + 1] == "mml-m7-x-r1-gate-commit" and "--game-data" in one


def log(*lines):
    return "\n".join(lines) + "\n"


# --- plans and the combined verdict (finding 1 of the m7-gatecode1 r1 review) ---

import gateplan  # noqa: E402


def two_half_plan(task="m7-x-r1", kind="tip", rev=R, jobs=("J1", "J2"), complete=True):
    halves = [("home", [("make check", "true")]), ("code", [gate.CODE_BUILD, ("make pc-check", "true")])]
    rec, argvs = gate.build_plan(task, kind, rev, halves, "gate: route: split", 90)
    for h, j in zip(rec["halves"], jobs):
        h["job"] = j
    rec["complete"] = complete
    return rec, argvs


def good_log(rec, h):
    head = gateplan.header(rec["plan"], rec["task"], rec["kind"], rec["rev"], h["half"])
    n = len(h["checks"])
    return log(head, *(f"gate: {c}: PASS" for c in h["checks"]), f"gate: {n}/{n} passed")


def fake_mjs(rec, override=None):
    """FETCH for REC: every half done, exit 0, its own key and a passing log; OVERRIDE {job: (record, log)}."""
    table = {}
    for h in rec["halves"]:
        if h.get("job"):
            table.setdefault(h["job"], ({"id": h["job"], "key": h["key"], "state": "done", "exit": 0}, good_log(rec, h)))
    table.update(override or {})
    return lambda job: table.get(job, (None, ""))


def test_plan_passes_when_every_half_passed():
    rec, argvs = two_half_plan()
    rc, lines = gateplan.evaluate(rec, fake_mjs(rec))
    assert rc == 0 and lines[-1] == f"gate: combined: PASS (plan {rec['plan']} tip {R[:10]}, 2 half(s); 3 checks)"
    # each job script prints the plan line first, and each half's key is the one its run.py argv carries
    for h, (_half, _part, argv) in zip(rec["halves"], argvs):
        assert argv[-1].splitlines()[0] == "echo " + gate.shlex.quote(gateplan.header(rec["plan"], "m7-x-r1", "tip", R, h["half"]))
        assert argv[argv.index("--key") + 1] == h["key"]


def test_one_job_home_plan_is_its_own_explicit_plan():
    rec, argvs = gate.build_plan("m7-x-r1", "commit", R, [(None, [("make check", "true")])], "gate: route: home (x)")
    assert [h["half"] for h in rec["halves"]] == ["single"] and "--game-data" in argvs[0][2]
    rec["halves"][0]["job"], rec["complete"] = "J1", True
    rc, lines = gateplan.evaluate(rec, fake_mjs(rec))
    assert rc == 0 and lines[-1].startswith("gate: combined: PASS (plan ") and "1 half(s); 1 checks" in lines[-1]


def test_reviewer_example_code_half_alone_never_passes():
    """The review's case: the home half failed (or never ran) while the code half passed."""
    rec, _a = two_half_plan()
    home = rec["halves"][0]
    failed = log(gateplan.header(rec["plan"], "m7-x-r1", "tip", R, "home"), "gate: make check: FAIL (exit 2)", "gate: 0/1 passed")
    rc, lines = gateplan.evaluate(rec, fake_mjs(rec, {"J1": ({"id": "J1", "key": home["key"], "state": "failed", "exit": 1}, failed)}))
    assert rc == 1 and lines[-1].startswith("gate: combined: FAIL") and "FAIL: make check" in lines[0]
    running = fake_mjs(rec, {"J1": ({"id": "J1", "key": home["key"], "state": "running", "exit": None}, "")})
    rc, lines = gateplan.evaluate(rec, running)
    assert rc == 2 and lines[-1].startswith("gate: combined: NO VERDICT") and "running (no verdict yet)" in lines[0]


def test_omitted_half_is_no_verdict():
    rec, _a = two_half_plan()
    rec["halves"][0]["job"] = None                      # the home half never recorded
    rc, lines = gateplan.evaluate(rec, fake_mjs(rec))
    assert rc == 2 and "gate: plan problem: a half has no job ID" in lines and lines[-1].startswith("gate: combined: NO VERDICT")


def test_duplicate_id_is_no_verdict():
    rec, _a = two_half_plan(jobs=("J2", "J2"))
    rc, lines = gateplan.evaluate(rec, fake_mjs(rec, {"J2": ({"id": "J2", "key": rec["halves"][1]["key"], "state": "done", "exit": 0},
                                                             good_log(rec, rec["halves"][1]))}))
    assert rc != 0 and "gate: plan problem: one job ID is named for two halves" in lines


def test_half_of_another_revision_is_no_pass():
    rec, _a = two_half_plan()
    other, _b = two_half_plan(rev="c" * 40, jobs=("K1", "K2"))
    home = rec["halves"][0]
    # the job of the other revision's home half, named under this plan: its key and plan line are the other plan's
    rc, lines = gateplan.evaluate(rec, fake_mjs(rec, {"J1": ({"id": "J1", "key": other["halves"][0]["key"], "state": "done", "exit": 0},
                                                             good_log(other, other["halves"][0]))}))
    assert rc == 2 and "is not the plan's" in lines[0]
    # same key text forged: the plan line still names the other revision
    rc, lines = gateplan.evaluate(rec, fake_mjs(rec, {"J1": ({"id": "J1", "key": home["key"], "state": "done", "exit": 0},
                                                             good_log(other, other["halves"][0]))}))
    assert rc == 2 and "plan line" in lines[0]


def test_half_of_another_plan_is_no_pass():
    rec, _a = two_half_plan()
    other, _b = two_half_plan(task="m7-y-r1")          # same revision, another plan
    assert other["plan"] != rec["plan"]
    rc, lines = gateplan.evaluate(rec, fake_mjs(rec, {"J2": ({"id": "J2", "key": rec["halves"][1]["key"], "state": "done", "exit": 0},
                                                             good_log(other, other["halves"][1]))}))
    assert rc == 2 and "plan line" in lines[1] and lines[-1].startswith("gate: combined: NO VERDICT")


def test_missing_half_after_partial_submission_is_no_verdict(tmp_path, monkeypatch, capsys):
    """gate.py main: the second submit fails; the saved plan stays incomplete and its verdict is NO VERDICT."""
    import codesnap
    monkeypatch.setattr(codesnap, "resolve", lambda *_a, **_k: SNAP)
    monkeypatch.setattr(gate, "publish_tips", lambda tips: [])
    monkeypatch.setattr(gate, "ROOT", tmp_path)
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    real_run, calls = subprocess.run, []

    def fake(args, *a, **k):
        if args[:2] == [gate.PY, "tools/mjs/run.py"]:
            calls.append(args)
            ok = len(calls) == 1
            return subprocess.CompletedProcess(args, 0 if ok else 1, stdout="261209-000000-aaaaaa\n" if ok else "")
        kw = dict(k)
        # a Path or its text: tools/rangebase.py hands the root on as os.path.abspath(root) once the integration ref
        # resolves (at home, or in a gate's --also step, which exports MML_RANGE_INTEGRATION: MJS 261224-084903-2a325f)
        if kw.get("cwd") is not None and os.fspath(kw["cwd"]) == os.fspath(tmp_path):
            kw["cwd"] = ROOT
        return real_run(args, *a, **kw)
    monkeypatch.setattr(gate.subprocess, "run", fake)
    monkeypatch.setattr(gate, "git", lambda *args, check=True: real_run(["git", *args], cwd=ROOT, capture_output=True,
                                                                        text=True).stdout.strip() or None)
    # the split route (two halves) is opt-in since m7-dualpath1: the plain default submits one job
    rc = gate.main(["--task", "mml-m7-x-r1", "--kind", "tip", "--base", "HEAD~1", "--rev", head, "--route", "split"])
    out = capsys.readouterr()
    assert rc == 2 and len(calls) == 2 and "the plan stays incomplete" in out.err
    path = next((tmp_path / ".team" / "gate-plans").glob("*.json"))
    rec = gateplan.load(path)
    assert rec["complete"] is False and [h["job"] for h in rec["halves"]] == ["261209-000000-aaaaaa", None]
    rc, lines = gateplan.evaluate(rec, fake_mjs(rec))
    assert rc == 2 and "gate: plan problem: the plan is incomplete (a submit did not return; partial submission)" in lines
    assert gate.verdict(path, fake_mjs(rec)) == 2


def test_verdict_refuses_a_free_job_list(capsys):
    assert gate.verdict("261209-095053-ce6a36") == 2
    assert "give the plan file" in capsys.readouterr().err


@pytest.mark.parametrize("record,body,want", [
    (None, "", 2),                                                       # unreadable record
    ({"state": "lost", "exit": None}, None, 2),                          # lost after a full log: no verdict
    ({"state": "done", "exit": 0}, "nosummary", 1),                      # no summary line
    ({"state": "done", "exit": 0}, "extra", 1),                          # a check the plan does not name
])
def test_neighbour_forms_are_never_pass(record, body, want):
    rec, _a = two_half_plan()
    code = rec["halves"][1]
    if record is not None:
        record = dict(record, id="J2", key=code["key"])
    text = good_log(rec, code)
    if body == "nosummary":
        text = "\n".join(x for x in text.splitlines() if "passed" not in x) + "\n"
    elif body == "extra":
        text = text.replace("gate: 2/2 passed", "gate: other: PASS\ngate: 3/3 passed")
    rc, lines = gateplan.evaluate(rec, fake_mjs(rec, {"J2": (record, text)}))
    assert rc == want and not lines[-1].startswith("gate: combined: PASS")


def test_host_half_needs_a_strict_pass_line_for_the_plan_revision():
    rec = gateplan.new("m7-x-r1", "tip-test", R, "x", [("functest", None, ["pc-functest"], True)], "p" * 12)
    rec["complete"] = True
    rec["halves"][0]["result"] = {"exit": 0, "line": f"pc-functest MJS: PASS (10 checks, 3 function(s); groups g1; rev {R})"}
    assert gateplan.evaluate(rec, lambda j: (None, ""))[0] == 0
    rec["halves"][0]["result"] = {"exit": 0, "line": f"pc-functest MJS: PASS (10 checks, 3 function(s); groups g1; rev {'c' * 40})"}
    assert gateplan.evaluate(rec, lambda j: (None, ""))[0] == 2
    rec["halves"][0]["result"] = {"exit": 1, "line": "pc-functest MJS: FAIL (group g; job j; rev x)"}
    assert gateplan.evaluate(rec, lambda j: (None, ""))[0] == 1


def test_gate_pytest_classes_are_read_from_the_table(tmp_path):
    table = tmp_path / "g.tsv"
    table.write_text("# note\nfile\tclass\treason\tseconds\ntests/test_a.py\tfarm\tx\t1\ntests/test_b.py\tlocal\ty\t2\n")
    assert gate.farm_tests(table) == {"tests/test_a.py"}


# --- split snapshots (codesnap) ---

def elf():
    body = bytearray(52)
    body[:6] = b"\x7fELF\x01\x01"
    struct.pack_into("<HH", body, 16, 1, 8)
    return bytes(body)


SPLIT_FILES = {"asm/us/main/code.s": b".text\n.word 0\n", "asm/us/main/.splat-stamp": b"[]\n",
               "expected/split/main/asm/code.s": b".text\n.word 0\n", "expected/split/main/.splat-stamp": b"[]\n",
               "build/us/main.ld": b"SECTIONS {}\n", "build/us/main.undefined_funcs_auto.txt": b"",
               "build/us/ovl/st00.ld": b"SECTIONS {}\n"}
LEFT_OUT = {"expected/us/main/src/code.c.o": elf(), "build/us/main.elf": elf(), "build/us/main/src/a.c.o": elf(),
            "build/us/main.aliases.ld": b"A = 1;\n", "build/us/main.symbols.ld": b"B = 2;\n",
            "build/us/ovl/st00.undefined.ld": b"C = 3;\n", "build/us/ovl/st00.bin": b"raw"}


def repo(tmp_path):
    """A git repository with split inputs and source; returns (root, rev)."""
    root = tmp_path / "repo"
    for name, body in {"config/splat.us.main.yaml": "options: {}\n", "config/symbols.us.main.txt": "a = 0x1;\n",
                       "config/units.us.yaml": "units: {}\n", "tools/split_asm.py": "#\n", "requirements.txt": "x\n",
                       "src/main/a.c": "int a;\n"}.items():
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        (root / name).write_text(body)
    for name, body in {**SPLIT_FILES, **LEFT_OUT}.items():
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        (root / name).write_bytes(body)
    git = ["git", "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false"]
    subprocess.run(["git", "init", "-q", str(root)], check=True)
    subprocess.run([*git, "-C", str(root), "add", "config", "tools", "requirements.txt", "src"], check=True)
    subprocess.run([*git, "-C", str(root), "commit", "-q", "-m", "a"], check=True)
    return root, git


def commit(root, git, name, body):
    (root / name).write_text(body)
    subprocess.run([*git, "-C", str(root), "commit", "-q", "-am", name], check=True)
    return subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()


def test_split_digest_follows_split_inputs_not_source(tmp_path):
    root, git = repo(tmp_path)
    first = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    d0 = cs.split_digest(first, root)
    source = commit(root, git, "src/main/a.c", "int a = 1;\n")
    assert cs.split_digest(source, root) == d0
    symbols = commit(root, git, "config/symbols.us.main.txt", "a = 0x2;\n")
    assert cs.split_digest(symbols, root) != d0


def test_split_digest_follows_splats_c_scan(tmp_path):
    """m7-codesnapkey1: splat writes a nonmatchings/*.s only for an INCLUDE_ASM target, so the INCLUDE_ASM set (and the
    INCLUDE_RODATA and defined-function sets splat's C scan reads) is part of the key; the rest of the C text is not."""
    root, git = repo(tmp_path)
    asm = commit(root, git, "src/main/a.c", 'INCLUDE_ASM("asm/us/main/nonmatchings/a", f);\n')
    d0 = cs.split_digest(asm, root)
    body = commit(root, git, "src/main/a.c", '/* INCLUDE_ASM("x", g); */\nINCLUDE_ASM("asm/us/main/nonmatchings/a", f);\n')
    assert cs.split_digest(body, root) == d0  # a comment is not scanned
    promoted = commit(root, git, "src/main/a.c", "void f(void) {\n}\n")
    assert cs.split_digest(promoted, root) != d0  # one INCLUDE_ASM became C: a different key
    edited = commit(root, git, "src/main/a.c", "void f(void) {\n    int x = 1;\n}\n")
    assert cs.split_digest(edited, root) == cs.split_digest(promoted, root)  # a body edit is not
    rodata = commit(root, git, "src/main/a.c", 'void f(void) {\n}\nINCLUDE_RODATA("asm/us/main/nonmatchings/a", D_1);\n')
    assert cs.split_digest(rodata, root) != cs.split_digest(promoted, root)
    (root / "src/pc").mkdir(parents=True)
    (root / "src/pc/p.c").write_text("void p(void) {\n}\n")
    subprocess.run([*git, "-C", str(root), "add", "src/pc"], check=True)
    subprocess.run([*git, "-C", str(root), "commit", "-q", "-m", "pc"], check=True)
    pc = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    assert cs.split_digest(pc, root) == cs.split_digest(rodata, root)  # src/pc is no splat segment


def test_c_scan_reads_what_splat_reads():
    text = ('// INCLUDE_ASM("a", commented);\nstatic s32 helper(s32 x) {\n    return x;\n}\n'
            'INCLUDE_ASM("asm/us/main/nonmatchings/a", Sound_stop_used_slots);\n'
            'INCLUDE_ASM("asm/us/main/nonmatchings/a", f(1));\nINCLUDE_RODATA("asm/us/main/nonmatchings/a", D_2);\n')
    defined, asm, rodata = cs.c_scan(text)
    assert defined == ["helper"] and asm == ["Sound_stop_used_slots", "f(1"] and rodata == ["D_2"]


def test_c_scan_patterns_equal_the_pinned_splats():
    c = pytest.importorskip("splat.segtypes.common.c")
    assert (cs.SPLAT_STRIP_C_COMMENTS.pattern, cs.SPLAT_STRIP_C_COMMENTS.flags) == (
        c.STRIP_C_COMMENTS_RE.pattern, c.STRIP_C_COMMENTS_RE.flags)
    assert (cs.SPLAT_C_FUNC.pattern, cs.SPLAT_C_FUNC.flags) == (c.C_FUNC_RE.pattern, c.C_FUNC_RE.flags)
    sample = 'INCLUDE_ASM("a/b", f);\nvoid g(void) {\n}\nINCLUDE_RODATA("a/b", D_1);\n'
    seg = c.CommonSegC

    class Opts:
        use_legacy_include_asm = False
    import splat.util.options as options
    had = hasattr(options, "opts")
    old = getattr(options, "opts", None)
    options.opts = Opts()
    try:
        expect = (sorted(m.group(1) for m in c.C_FUNC_RE.finditer(seg.strip_c_comments(sample))),
                  sorted(seg.find_include_asm(seg.strip_c_comments(sample))),
                  sorted(seg.find_include_rodata(seg.strip_c_comments(sample))))
    finally:
        if had:
            options.opts = old
        else:
            del options.opts
    assert cs.c_scan(sample) == tuple(expect)


def test_every_splat_yaml_uses_the_scanned_form_and_folders():
    import yaml
    for path in sorted((ROOT / "config").glob("splat.us.*.yaml")):
        opts = yaml.safe_load(path.read_text())["options"]
        assert opts.get("use_legacy_include_asm") is False, path.name
        assert (opts["src_path"].rstrip("/") + "/").startswith(cs.SPLIT_C_DIRS), path.name


def test_a_split_snapshot_never_serves_another_include_asm_set(tmp_path, monkeypatch):
    """The 2026-12-17 failure: a snapshot produced where Sound_stop_used_slots was already C (no nonmatchings .s) was reused
    for a revision that still INCLUDE_ASMs it. Now the two revisions have different keys: no reuse, and install refuses."""
    root, git = repo(tmp_path)
    still_asm = commit(root, git, "src/main/a.c", 'INCLUDE_ASM("asm/us/main/nonmatchings/a", Sound_stop_used_slots);\n')
    producer = commit(root, git, "src/main/a.c", "void Sound_stop_used_slots(void) {\n}\n")
    folder = cs.publish(root, producer, tmp_path / "snaps", split=cs.split_digest(producer, root))
    _, digest = cs.verify(folder, producer, split=cs.split_digest(producer, root))
    monkeypatch.setattr(cs, "SNAPSHOTS", tmp_path / "snaps")
    assert cs.resolve(producer, root) == (folder, digest, "split")
    assert cs.resolve(still_asm, root) is None  # falls back home until its own split snapshot exists
    checkout = tmp_path / "checkout"
    subprocess.run(["git", "clone", "-q", str(root), str(checkout)], check=True)
    subprocess.run(["git", "-C", str(checkout), "checkout", "-q", still_asm], check=True)
    with pytest.raises(ValueError, match="does not match the checkout"):
        cs.install(folder, checkout, still_asm, digest, split=True)


def test_a_format_1_split_snapshot_is_retired(tmp_path):
    root, _git = repo(tmp_path)
    rev = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    split = cs.split_digest(rev, root)
    folder = cs.publish(root, rev, tmp_path / "snaps", split=split)
    manifest = json.loads((folder / "manifest.json").read_text())
    assert cs.SPLIT_FORMAT == 2 and manifest["split_format"] == 2
    manifest["split_format"] = 1
    with pytest.raises(ValueError, match="digest mismatch"):
        cs.check_manifest(manifest, rev, split)


def test_split_snapshot_holds_splat_outputs_only_and_resolves_for_a_matching_revision(tmp_path, monkeypatch):
    root, git = repo(tmp_path)
    rev = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    split = cs.split_digest(rev, root)
    folder = cs.publish(root, rev, tmp_path / "snaps", split=split)
    assert folder.name == "split-" + split
    manifest, digest = cs.verify(folder, rev, split=split)
    assert set(manifest["files"]) == set(SPLIT_FILES) and manifest["split"] == split
    # a later revision with the same split inputs reuses it; its own revision snapshot would win
    later = commit(root, git, "src/main/a.c", "int a = 2;\n")
    monkeypatch.setattr(cs, "SNAPSHOTS", tmp_path / "snaps")
    assert cs.resolve(later, root) == (folder, digest, "split")
    # a symbol change is a new digest: no snapshot, the gate falls back home
    moved = commit(root, git, "config/symbols.us.main.txt", "a = 0x3;\n")
    assert cs.resolve(moved, root) is None


def test_split_install_recomputes_the_digest_in_the_checkout(tmp_path):
    root, git = repo(tmp_path)
    rev = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    folder = cs.publish(root, rev, tmp_path / "snaps", split=cs.split_digest(rev, root))
    _, digest = cs.verify(folder, rev, split=cs.split_digest(rev, root))
    checkout = tmp_path / "checkout"
    subprocess.run(["git", "clone", "-q", str(root), str(checkout)], check=True)
    later = commit(root, git, "src/main/a.c", "int a = 3;\n")
    subprocess.run(["git", "-C", str(checkout), "pull", "-q"], check=True)
    cs.install(folder, checkout, later, digest, split=True)
    marker = json.loads((checkout / "build/us/.codesnap.json").read_text())
    assert marker["rev"] == later and marker["split"] == folder.name[6:]
    assert all((checkout / p).read_bytes() == b for p, b in SPLIT_FILES.items())
    moved = commit(root, git, "config/symbols.us.main.txt", "a = 0x4;\n")
    subprocess.run(["git", "-C", str(checkout), "pull", "-q"], check=True)
    with pytest.raises(ValueError, match="does not match the checkout"):
        cs.install(folder, checkout, moved, digest, split=True)


def test_a_split_manifest_is_no_revision_snapshot_and_back(tmp_path):
    root, _git = repo(tmp_path)
    rev = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    split = cs.split_digest(rev, root)
    folder = cs.publish(root, rev, tmp_path / "snaps", split=split)
    with pytest.raises(ValueError):
        cs.verify(folder, rev)  # a split snapshot never passes as REV's full snapshot
    with pytest.raises(ValueError, match="digest mismatch"):
        cs.verify(folder, rev, split="e" * 64)


def test_code_entry_accepts_only_the_two_snapshot_folders(monkeypatch):
    monkeypatch.setattr(code_entry.os, "geteuid", lambda: 1000)
    monkeypatch.setenv("MJS_CPUS", "0")  # stop right after the folder check
    for folder in ("/mjs/runs/mml-codesnap/" + R, "/mjs/runs/mml-codesnap/split-" + "c" * 64):
        with pytest.raises(ValueError, match="MJS_CPUS"):
            code_entry.main([R, folder, "d" * 64, "ninja"])
    for folder in ("/mjs/runs/mml-codesnap/split-xyz", "/mjs/runs/other/split-" + "c" * 64,
                   "/mjs/runs/mml-codesnap/" + B):
        with pytest.raises(ValueError, match="invalid pinned snapshot"):
            code_entry.main([R, folder, "d" * 64, "ninja"])


# --- code-only commit gates as commit-check evidence (GATECODE-Q1 (b); commitorder, commitgate) ---

sys.path.insert(0, str(ROOT / "tools"))
import commitgate  # noqa: E402
import commitorder  # noqa: E402


def code_gate_argv(sha=R, body=None):
    head = gateplan.header("e" * 12, "m7-x-r1", "commit", sha, "code")
    body = body if body is not None else gate.script([gate.CODE_BUILD, *gate.COMMIT_CODE], head)
    return code_entry.bootstrap(sha, "/mjs/runs/mml-codesnap/split-" + "c" * 64, "d" * 64, ["bash", "-c", body])


def test_code_commit_gate_argv_is_recognised_exactly():
    assert gate.code_commit_gate(code_gate_argv()) == R
    argv = code_gate_argv()
    assert gate.code_commit_gate(argv[:-1] + [argv[-1] + "\nexit 0"]) is None                 # anything appended
    assert gate.code_commit_gate(argv[:-1] + [argv[-1].replace("dualentry", "true", 1)]) is None
    assert gate.code_commit_gate(code_gate_argv(sha=R, body=gate.script([gate.CODE_BUILD], gateplan.header(
        "e" * 12, "t", "commit", R, "code")))) is None                                           # fewer checks
    other = code_gate_argv(sha="c" * 40)
    assert gate.code_commit_gate(other[:3] + [R] + other[4:]) is None                           # plan line of another SHA
    tip = gate.script([gate.CODE_BUILD, *gate.COMMIT_CODE], gateplan.header("e" * 12, "t", "tip", R, "code"))
    assert gate.code_commit_gate(code_gate_argv(body=tip)) is None                              # not a commit gate
    head = gateplan.header("e" * 12, "m7-x-r1", "commit", R, "code")
    guarded = gate.script([gate.CODE_BUILD, *gate.COMMIT_CODE, gate.GUARD_STEP], head)
    assert gate.code_commit_gate(code_gate_argv(body=guarded)) == R                             # with the tab-split guard
    assert gate.code_commit_gate(code_gate_argv(body=guarded.replace("sys.exit(bool(bad))", "sys.exit(0)", 1))) is None
    merge = lambda sha: gate.script([gate.CODE_BUILD, *gate.COMMIT_CODE, gate.GUARD_STEP, gate.merge_step(sha)], head)  # noqa: E731
    assert gate.code_commit_gate(code_gate_argv(body=merge(R))) == R                            # a merge, with its mergeloss check
    assert gate.code_commit_gate(code_gate_argv(body=merge("c" * 40))) is None                  # the check of another commit


def test_a_tip_s_mergeloss_check_runs_in_the_code_half():
    step = ("mergeloss", "x")
    assert gate.split_routes([step, ("make hygiene", "y")]) == ([("make hygiene", "y")], [gate.CODE_BUILD, step])


def test_a_merge_commit_s_mergeloss_check_runs_in_the_code_half():
    checks = [("make check", gate.MAKE_CHECK), gate.GUARD_STEP, gate.merge_step(R), ("x", "x")]
    got, _why = gate.plan("commit", checks, R, "auto", resolve=lambda _r: SNAP, paths=["tools/x.py"], headers=[], entry=lambda _r: ENTRY_NOW)
    assert dict(got)["code"][-2:] == [gate.GUARD_STEP, gate.merge_step(R)] and dict(got)["home"] == [("x", "x")]


def test_home_commit_gate_with_the_guard_is_recognised(monkeypatch):
    monkeypatch.setattr(gate, "has_guard", lambda _rev: True)
    argv = home_gate_argv(also=["make pc-check"])
    assert "tab-split guard" in argv[-1] and gate.home_commit_gate(argv) == R


def gate_job(state, rc, jid="J9"):
    return {"id": jid, "state": state, "exit": rc, "argv": code_gate_argv(), "cmd": " ".join(code_gate_argv()),
            "submitted": 1.0, "started": 2.0}


@pytest.mark.parametrize("state,rc,summary,want", [("done", 0, "gate: 7/7 passed", 0), ("failed", 1, "gate: 6/7 passed", 1),
                                                   ("done", 0, "", None), ("failed", 1, "", None)])
def test_commitgate_counts_a_code_commit_gate_by_its_summary(state, rc, summary, want):
    job = gate_job(state, rc)
    assert commitgate.candidates([job], {R}, ("done", "failed")) == [job]
    runs, notes = commitgate.job_runs([job], {R}, lambda _j: summary + "\n")
    if want is None:
        assert runs == [] and "without a finished summary" in notes[0]
    else:
        assert [(r["rev"], r["exit"], r["via"]) for r in runs] == [(R, want, "code gate")] and notes == []


def test_commitgate_drops_a_code_gate_at_a_packer_commit():
    run = {"rev": R, "exit": 0, "via": "code gate", "job": "J9"}
    kept, notes = commitgate.drop_packer_code_gates([run, {"rev": R, "exit": 0, "via": "log line"}],
                                                    lambda sha: ["tools/build_arc.py"])
    assert kept == [{"rev": R, "exit": 0, "via": "log line"}] and "needs the full make check" in notes[0]
    assert commitgate.drop_packer_code_gates([run], lambda sha: [])[0] == [run]


@pytest.mark.parametrize("packer,want", [([], True), (["config/disc.us.yaml"], False)])
def test_commitorder_accepts_a_code_gate_only_off_packer_commits(monkeypatch, packer, want):
    monkeypatch.setattr(commitgate, "packer_commit", lambda sha: packer)
    record = {"kind": "submit", "rev": R, "argv": code_gate_argv()}
    assert commitorder.proves_check(record, R) is want
    assert commitorder.proves_check(dict(record, rev="c" * 40), "c" * 40) is False
    # the neighbouring form it already supported still counts
    assert commitorder.proves_check({"kind": "submit", "rev": R, "argv": ["/opt/mml/entry.sh", R, "make", "check"]}, R)


# --- m7-homegate1: the home commit gate (packer-input commits, no snapshot, `--route home`) as commit-check evidence ---

def home_gate_argv(sha=R, also=(), task="m7-x-r1"):
    """The job argv gate.py submits today for a one-job home commit gate at SHA (plan() + build_plan(); run.py prefixes
    `/opt/mml/entry.sh SHA` to the command after `--`)."""
    checks = gate.steps("commit", task, None, sha, [], [], list(also))
    halves, _why = gate.plan("commit", checks, sha, route="home")
    _rec, out = gate.build_plan(task, "commit", sha, halves, _why)
    (half, _part, argv), = out
    assert half == "single"
    return ["/opt/mml/entry.sh", sha, *argv[argv.index("--") + 1:]]


# the form gate.py built before m7-gatecode1 (MJS 261209-075713-eeb080): no plan line; parked lanes hold only these
OLD_HOME = ["/opt/mml/entry.sh", R, "bash", "-c", gate.script([("make check", gate.MAKE_CHECK)])]


def test_home_commit_gate_argv_is_recognised_exactly():
    assert gate.home_commit_gate(home_gate_argv()) == R
    assert gate.home_commit_gate(home_gate_argv(also=["make pc-check 2>&1 | tail -n 30", "echo a\necho b"])) == R
    assert gate.home_commit_gate(OLD_HOME) == R                                                  # the old form counts
    argv = home_gate_argv()
    assert gate.home_commit_gate(argv[:1] + ["c" * 40] + argv[2:]) is None                      # plan line of another SHA
    assert gate.home_commit_gate(OLD_HOME[:1] + ["c" * 40] + OLD_HOME[2:]) == "c" * 40          # old form: entry.sh binds
    assert gate.home_commit_gate(argv[:-1] + [argv[-1] + "\nexit 0"]) is None                    # anything appended
    assert gate.home_commit_gate(argv[:-1] + [argv[-1].replace("make check >", "make -n check >", 1)]) is None
    assert gate.home_commit_gate(argv[:-1] + [argv[-1].replace("fail=$((fail+1))", "true", 1)]) is None
    assert gate.home_commit_gate(argv[:-1] + [argv[-1].replace(" half single", " half home", 1)]) is None
    assert gate.home_commit_gate(argv[:-1] + [argv[-1].replace("kind commit", "kind tip", 1)]) is None
    plan_ = gate.HOME_HEADER_RE.search(argv[-1])[1]
    assert gate.home_commit_gate(argv[:-1] + [argv[-1].replace(plan_, "f" * 12, 1)]) is None    # plan id of another plan
    assert gate.home_commit_gate(home_gate_argv(also=["git checkout HEAD~1 -- src"])) is None    # a check moving the tree
    assert gate.home_commit_gate(home_gate_argv(also=["git -C x reset --hard"])) is None
    assert gate.home_commit_gate(["/opt/mml/entry.sh", R, "bash", "-c",                          # make check not first
                                  gate.script([("x", "true"), ("make check", gate.MAKE_CHECK)])]) is None
    assert gate.home_commit_gate(["/opt/mml/entry.sh", R, "bash", "-c", gate.script([("x", "true")])]) is None
    assert gate.home_commit_gate(["/usr/bin/entry.sh", *argv[1:]]) is None
    assert gate.home_commit_gate(argv[:2] + ["bash", "-ec", argv[4]]) is None
    tip = gate.script([("make check", gate.MAKE_CHECK)], gateplan.header("e" * 12, "t", "tip", R, "single"))
    assert gate.home_commit_gate(argv[:4] + [tip]) is None                                     # header kind tip
    assert gate.home_commit_gate(code_gate_argv()) is None and gate.code_commit_gate(argv) is None
    assert gate.MOVES_RE.pattern == commitgate.MOVES_RE.pattern


def home_job(state, rc, argv=None, jid="J8"):
    argv = argv or home_gate_argv()
    return {"id": jid, "state": state, "exit": rc, "argv": argv, "cmd": " ".join(argv), "submitted": 1.0, "started": 2.0}


@pytest.mark.parametrize("argv", [None, OLD_HOME])
@pytest.mark.parametrize("state,rc,summary,want", [("done", 0, "gate: 1/1 passed", 0), ("failed", 1, "gate: 0/1 passed", 1),
                                                   ("done", 1, "gate: 1/2 passed", 1), ("done", 0, "", None)])
def test_commitgate_counts_a_home_commit_gate_by_its_summary(argv, state, rc, summary, want):
    job = home_job(state, rc, argv)
    assert commitgate.home_gate_rev(job) == R and commitgate.gate_rev(job) == (R, "home gate")
    assert commitgate.propagates(job) is False                  # what refused it before m7-homegate1
    assert commitgate.candidates([job], {R}, ("done", "failed")) == [job]
    runs, notes = commitgate.job_runs([job], {R}, lambda _j: summary + "\n")
    if want is None:
        assert runs == [] and "home commit gate" in notes[0] and "without a finished summary" in notes[0]
    else:
        assert [(r["rev"], r["exit"], r["via"]) for r in runs] == [(R, want, "home gate")] and notes == []


def test_commitgate_keeps_a_home_gate_at_a_packer_commit():
    run = {"rev": R, "exit": 0, "via": "home gate", "job": "J8"}
    assert commitgate.drop_packer_code_gates([run], lambda sha: ["tools/build_arc.py"]) == ([run], [])


def test_commitgate_refuses_a_home_gate_of_another_sha():
    other = home_job("done", 0, home_gate_argv(sha="c" * 40))
    assert commitgate.candidates([other], {R}, ("done", "failed")) == []
    runs, _notes = commitgate.job_runs([other], {R}, lambda _j: "gate: 1/1 passed\n")
    assert runs == []


@pytest.mark.parametrize("packer", [[], ["config/disc.us.yaml"]])
def test_commitorder_accepts_a_home_gate_at_any_commit(monkeypatch, packer):
    monkeypatch.setattr(commitgate, "packer_commit", lambda sha: packer)
    for argv in (home_gate_argv(), OLD_HOME):
        assert commitorder.proves_check({"kind": "submit", "rev": R, "argv": argv}, R) is True
        assert commitorder.proves_check({"kind": "submit", "rev": "c" * 40, "argv": argv}, "c" * 40) is False
    edited = home_gate_argv()
    edited = edited[:-1] + [edited[-1] + "\ntrue"]
    assert commitorder.proves_check({"kind": "submit", "rev": R, "argv": edited}, R) is False
    # the code-only gate keeps its packer rule
    assert commitorder.proves_check({"kind": "submit", "rev": R, "argv": code_gate_argv()}, R) is (not packer)


# --- m7-gatecode1fix2: LOGO's packaging and assembly inputs (review m7-gatecode1fix1-r1 [P2]) ---

import ast  # noqa: E402
import re  # noqa: E402

import configure  # noqa: E402

HEAD = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()
# configure.py's function-local imports and path mentions that are not LOGO's build graph (each with its reason). A new one
# fails test_every_tool_configure_names_is_classified until it is classified or listed here.
NOT_LOGO_MODULES = {"progress": "non-matching tree only (the progress report's configure)",
                    "codesnap": "code-only snapshot configure only (--code-only)"}
NOT_LOGO_PATHS = {"tools/progress.py": "named in a docstring (cpp flags it shares)",
                  "tools/permute.py": "named in a docstring (permuter's compile.sh)",
                  "tools/gprobe.py": "named in comments: the -G tripwire, a check of the code half (COMMIT_CODE gprobe); builds nothing"}


def real_plan(paths, found=SNAP):
    """gate.plan of a commit gate at this checkout's HEAD with the real per-revision LOGO inputs (headers=None)."""
    return gate.plan("commit", checks("commit"), HEAD, "auto", resolve=lambda _sha: found, farm=FARM, paths=list(paths))


@pytest.mark.parametrize("path", ["tools/psxexe.py", "include/macro.inc", "include/gte_macros.inc", "tools/mergedeps.py",
                                  "tools/extern_absolute.py", "tools/split_asm.py", "tools/ovl_symbols.py",
                                  "tools/maspsx/maspsx.py", "include/psyq/libcd.h"])
def test_a_real_logo_input_commit_runs_the_full_home_make_check(path):
    """The reviewer's paths (tools/psxexe.py, include/macro.inc and its nested gte_macros.inc) and their neighbours from the
    same build graph: one home job with the full make check, the path named in the route line."""
    got, why = real_plan(["src/main/a.c", path])
    assert [h for h, _c in got] == [None]
    assert why.startswith("gate: route: home (the commit touches a packer input, full make check: ") and path in why
    assert [n for n, _c in got[0][1]] == ["make check", "tools/routelint.py"]


@pytest.mark.parametrize("path", ["src/main/main_80011940.c", "tools/discord.py", "docs/mjs.md", "include/game/stage.h",
                                  "tools/mjs/gate.py"])
def test_an_ordinary_commit_at_the_real_revision_stays_on_the_code_route(path):
    got, why = real_plan([path])
    assert [h for h, _c in got] == ["home", "code"] and why.startswith("gate: route: split (code half on the split snapshot ")
    assert "make check" not in dict(got[1][1]) and list(dict(got[1][1]))[:2] == ["code build", "code payloads"]


def test_a_real_logo_input_commit_without_snapshot_still_goes_home():
    got, why = real_plan(["tools/psxexe.py"], found=None)
    assert [h for h, _c in got] == [None] and "packer input" in why      # the packer test comes first
    got, why = real_plan(["src/main/a.c"], found=None)
    assert [h for h, _c in got] == [None] and "no code-only snapshot" in why


def test_logo_headers_follow_assembler_includes():
    files = {"src/logo/start.s": '.include "macro.inc"\n', "include/macro.inc": '.include "gte_macros.inc"\n',
             "include/gte_macros.inc": "", "src/logo/main.c": '#include "include_asm.h"\n', "include/include_asm.h": ""}
    got = gate.logo_headers("x", show=files.get, listing=["src/logo/start.s", "src/logo/main.c"])
    assert got == ["include/gte_macros.inc", "include/include_asm.h", "include/macro.inc"]


def test_macro_includes_are_the_top_level_inc_files():
    got = gate.macro_includes("x", listing=["include/macro.inc", "include/gte_macros.inc", "include/psyq/x.inc", "include/a.h"])
    assert got == ["include/gte_macros.inc", "include/macro.inc"]


def test_configure_tools_reads_the_graph_from_configure_py():
    files = {"configure.py": 'import sys\nimport build_arc\nPSXEXE = "tools/psxexe.py"\nSUB = "tools/maspsx/maspsx.py"\n'
                             'NOTE = "not a tool"\ndef f():\n    import progress\n',
             "tools/build_arc.py": "import mmlarc\n", "tools/mmlarc.py": "def g():\n    import helper\n",
             "tools/helper.py": "", "tools/psxexe.py": "from elftools.elf.elffile import ELFFile\n", "tools/progress.py": ""}
    got = gate.configure_tools("x", show=files.get)
    assert got == ["tools/build_arc.py", "tools/helper.py", "tools/maspsx/maspsx.py", "tools/mmlarc.py", "tools/psxexe.py"]
    assert gate.configure_tools("x", show={"configure.py": "def (:\n"}.get) is None      # unparsable: the caller fails closed
    assert gate.configure_tools("x", show={}.get) == []


def test_an_unparsable_configure_sends_every_commit_home(monkeypatch):
    monkeypatch.setattr(gate, "configure_tools", lambda rev, show=None: None)
    extra = gate.logo_inputs(HEAD)
    assert extra == [""] and gate.packer_input("docs/mjs.md", extra) and gate.packer_input("src/main/a.c", extra)


def test_every_tool_configure_names_is_classified():
    """Drift guard: every tools/ script or module configure.py names (constants, imports anywhere, path mentions) and every
    include/*.inc its macro_includes() makes a dependency is a packer input at HEAD, or listed above with its reason."""
    extra = gate.logo_inputs(HEAD)
    text = (ROOT / "configure.py").read_text()
    named = set(re.findall(r"tools/[A-Za-z0-9_./-]+\.py", text))
    mods = {m for node in ast.walk(ast.parse(text)) for m in gate.top_imports(node) if (ROOT / "tools" / f"{m}.py").exists()}
    assert mods >= {"build_arc", "expected", "extract_ovl", "shift"}
    missing = sorted(p for p in named if p not in NOT_LOGO_PATHS and not gate.packer_input(p, extra))
    missing += sorted(f"tools/{m}.py" for m in mods if m not in NOT_LOGO_MODULES and not gate.packer_input(f"tools/{m}.py", extra))
    incs = configure.macro_includes()
    missing += sorted(p for p in incs if not gate.packer_input(p, extra))
    assert incs and missing == []
    assert gate.packer_input("tools/psxexe.py", extra) and gate.packer_input("include/macro.inc", extra)


@pytest.mark.parametrize("path,packer", [("tools/psxexe.py", True), ("include/macro.inc", True),
                                         ("include/gte_macros.inc", True), ("src/main/a.c", False)])
def test_commitorder_and_commitgate_use_the_real_classifier(monkeypatch, path, packer):
    """commitorder refuses, and commitgate drops, a code-only commit gate at a commit touching a real LOGO input; an
    ordinary commit's code gate still counts (the classifier is gate.py's, with only the changed paths faked)."""
    monkeypatch.setattr(gate, "commit_paths", lambda sha: [path])
    assert commitgate.packer_commit(HEAD) == ([path] if packer else [])
    record = {"kind": "submit", "rev": HEAD, "argv": code_gate_argv(sha=HEAD)}
    assert commitgate.code_gate_rev(record) == HEAD
    assert commitorder.proves_check(record, HEAD) is (not packer)
    run = {"rev": HEAD, "exit": 0, "via": "code gate", "job": "J9"}
    kept, notes = commitgate.drop_packer_code_gates([run], commitgate.packer_commit)
    if packer:
        assert kept == [] and len(notes) == 1 and path in notes[0] and "needs the full make check" in notes[0]
    else:
        assert kept == [run] and notes == []
    # the neighbouring form: a full home make check at the same SHA proves it either way
    assert commitorder.proves_check({"kind": "submit", "rev": HEAD, "argv": ["/opt/mml/entry.sh", HEAD, "make", "check"]}, HEAD)


# --- m7-gateroute1: the code job runs the gated revision's own code_entry.py ---
REV_SNAP = (Path("/mjs/runs/mml-codesnap/" + R), "d" * 64, "revision")
# a code_entry.py from before m7-gatecode1 (5b5ed505c6): its main() accepts only the revision's own snapshot folder
ENTRY_OLD = """def main(argv):
    rev, folder, digest, *command = argv
    if folder != '/mjs/runs/mml-codesnap/' + rev or not re.fullmatch('[0-9a-f]{64}', digest):
        raise ValueError('code-entry: invalid pinned snapshot')
"""


def routed(kind, found, entry):
    seen = []

    def read(sha):
        seen.append(sha)
        return entry
    got, why = gate.plan(kind, checks(kind), R, "auto", resolve=lambda _sha: found, farm=FARM, paths=["src/main/a.c"],
                         headers=[], entry=read)
    return got, why, seen


@pytest.mark.parametrize("kind", ["commit", "tip", "final"])
def test_a_revision_whose_code_entry_predates_split_snapshots_goes_home(kind, monkeypatch):
    """MJS 261209-152534-ada8b1: a split snapshot at a revision without gatecode1 failed `invalid pinned snapshot` in 8 s."""
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "some-int")   # the message names the configured branch
    got, why, seen = routed(kind, SNAP, ENTRY_OLD)
    assert [h for h, _c in got] == [None] and got[0][1] == checks(kind) and seen == [R]
    assert why == f"gate: route: home ({R[:10]}'s code_entry.py predates split snapshots; merge some-int)"


@pytest.mark.parametrize("kind", ["commit", "tip"])
def test_an_old_code_entry_still_takes_its_own_revision_snapshot(kind):
    got, why, _s = routed(kind, REV_SNAP, ENTRY_OLD)
    assert [h for h, _c in got][-1] == "code" and "on the revision snapshot" in why


@pytest.mark.parametrize("kind", ["commit", "tip", "final"])
def test_a_code_entry_with_the_split_form_takes_the_split_snapshot_as_today(kind):
    got, why, _s = routed(kind, SNAP, ENTRY_NOW)
    # a final gate's last half is its suite half (m7-homeshrink1); the code half comes before it
    assert "code" in [h for h, _c in got] and [h for h, _c in got][-1] == ("suite" if kind == "final" else "code")
    assert "on the split snapshot" in why


@pytest.mark.parametrize("found", [SNAP, REV_SNAP])
@pytest.mark.parametrize("text", [None, ""])
def test_a_missing_or_unreadable_code_entry_goes_home(found, text):
    got, why, _s = routed("tip", found, text)
    assert [h for h, _c in got] == [None] and why == f"gate: route: home ({R[:10]} has no readable tools/mjs/code_entry.py)"


def test_the_static_forms_are_the_ones_code_entry_main_tests():
    """A refactor of code_entry.py's folder test must update gate.ENTRY_FORMS, or every code gate would silently go home."""
    for form in ("split", "revision"):
        assert gate.ENTRY_FORMS[form] in ENTRY_NOW
        assert gate.entry_refusal(R, form, lambda _s: ENTRY_NOW) is None
    assert gate.entry_refusal(R, "revision", lambda _s: ENTRY_OLD) is None
    assert gate.ENTRY_FORMS["split"] not in ENTRY_OLD


def test_the_default_entry_reader_is_the_revision_in_git():
    """At this checkout's HEAD the default reader (git show HEAD:tools/mjs/code_entry.py) accepts both forms; an unknown
    revision reads nothing and refuses."""
    assert gate.entry_refusal(HEAD, "split") is None
    assert "has no readable" in gate.entry_refusal("f" * 40, "split")


# --- m7-homeshrink1: the final gate's suites on the split route ---

def test_final_gate_runs_no_whole_suite_at_home():
    """The final gate's home half no longer runs `make pc-test` or the whole `make pc-san-test`: only pc-san-test's disc part
    (and the sanitized build it runs on). Fails before m7-homeshrink1 (both suites were the home half's last checks)."""
    got, _why = halves("final")
    rec, argvs = gate.build_plan("m7-x-r1", "final", R, got, "gate: route: split")
    home = next(argv for h, _p, argv in argvs if h == "home")[-1]
    assert "make pc-test" not in home and "make pc-san-test" not in home and "functest_farm" not in home
    assert "tools/mjs/sanparts.py disc" in home
    suite = next(argv for h, _p, argv in argvs if h == "suite")[-1]
    for part in ("nice make pc ", "build/pc/pc_cardtest", "nice make pc-san ", "tools/mjs/sanparts.py code",
                 "tools/pc/functest_farm.py --local -j", "functest_farm.py --local --san --binary build/pc-san/pc_functest"):
        assert part in suite, part
    assert [h["half"] for h in rec["halves"]] == ["home", "code", "suite"]


def test_final_gate_halves_take_their_routes_and_sizes():
    got, _why = halves("final")
    _rec, argvs = gate.build_plan("m7-x-r1", "final", R, got, "gate: route: split")
    by = {h: argv for h, _p, argv in argvs}
    size = lambda a: tuple(a[a.index(o) + 1] for o in ("-c", "-m", "-t"))   # noqa: E731
    assert "--code-only" in by["suite"] and "--home-only" not in by["suite"] and "--code-portable" not in by["suite"]
    assert size(by["suite"]) == gate.SUITE_SIZE and size(by["home"]) == gate.FINAL_HOME_SIZE
    assert "--game-data" in by["home"] and "--code-portable" in by["code"]
    assert by["suite"][by["suite"].index("-n") + 1] == "mml-m7-x-r1-gate-final-suite"
    # the one home job without a snapshot, and --route home, keep today's size and both whole suites
    for found, route in ((None, "auto"), (SNAP, "home")):
        one, _w = halves("final", found=found, route=route)
        assert [h for h, _c in one] == [None] and [n for n, _c in one[0][1]][-2:] == ["make pc-test", "make pc-san-test"]
        _r, (single,) = gate.build_plan("m7-x-r1", "final", R, one, "x")
        assert size(single[2]) == gate.SIZES["final"]


def test_tip_gate_has_no_suite_half():
    got, _why = halves("tip")
    assert "suite" not in [h for h, _c in got]


def test_split_final_plan_passes_only_when_every_half_passed():
    """The verdict of a three-half plan: PASS only with all three; a failed or missing suite half never passes."""
    got, _why = halves("final")
    rec, argvs = gate.build_plan("m7-x-r1", "final", R, got, "gate: route: split")
    for h, job in zip(rec["halves"], ("J1", "J2", "J3")):
        h["job"] = job
    rec["complete"] = True
    def fetch_with(fail=None):
        def fetch(job):
            i = ["J1", "J2", "J3"].index(job)
            half, part, argv = argvs[i]
            head = gateplan.header(rec["plan"], "m7-x-r1", "final", R, half)
            lines = [head] + [f"gate: {n}: {'FAIL (exit 1)' if (half, n) == fail else 'PASS'}" for n, _c in part]
            k = len(part) - (1 if fail and fail[0] == half else 0)
            lines.append(f"gate: {k}/{len(part)} passed")
            return ({"id": job, "key": argv[argv.index("--key") + 1], "state": "done", "exit": 0 if k == len(part) else 1},
                    log(*lines))
        return fetch
    rc, lines = gateplan.evaluate(rec, fetch_with())
    assert rc == 0 and lines[-1].startswith("gate: combined: PASS")
    rc, _l = gateplan.evaluate(rec, fetch_with(("suite", "pc-functest (san)")))
    assert rc == 1
    rec["halves"][2]["job"] = None
    rc, _l = gateplan.evaluate(rec, fetch_with())
    assert rc == 2


# Pre-WARN merge scripts, frozen independently of gate.script and its step definitions.
OLD_START = """fail=0; n=0
run() { n=$((n+1)); echo "gate: >>> $1"; if bash -o pipefail -c "$2"; then echo "gate: $1: PASS"; else e=$?; echo "gate: $1: FAIL (exit $e)"; fail=$((fail+1)); fi; }"""
OLD_CODE = r"""run 'code build' 'ninja -j"$(( ${MJS_CPUS:-4} < 16 ? ${MJS_CPUS:-4} : 16 ))" 2>&1 | tail -n 20'
run 'code payloads' 't="${TMPDIR:-/tmp}/gate-code-payloads.sha1"; grep -E " build/us/(ROCK_NEO\.EXE|ovl/[^/ ]+\.bin)$" config/check.us.sha1 >"$t"; n=$(grep -c . "$t"); [ "$n" -ge 45 ] && sha1sum -c --quiet "$t" && echo "make check (code): all $n code payloads byte-identical (ROCK_NEO.EXE, overlays)"'
run gprobe 'ninja -j"$(( ${MJS_CPUS:-4} < 16 ? ${MJS_CPUS:-4} : 16 ))" gprobe 2>&1 | tail -n 5 && .venv/bin/python tools/gprobe.py --version us --summary'
run absrefs '.venv/bin/python tools/absrefs.py --version us --check --summary 2>&1 | tail -n 5'
run functest_names '.venv/bin/python tools/pc/functest_names.py'
run dataclash '.venv/bin/python tools/dataclash.py --version us'
run dualentry '.venv/bin/python tools/dualentry.py --version us --quiet'"""
OLD_SINGLE = """run 'make check' 'f="${TMPDIR:-/tmp}/gate-make-check.log"; make check >"$f" 2>&1; rc=$?; grep -E "^make check: all [0-9]+ files" "$f"; tail -n 30 "$f" | grep -v -E "^make check: all [0-9]+ files"; exit $rc'"""
OLD_END = r"""run 'tab-split guard' '.venv/bin/python -c '"'"'import sys; sys.path.insert(0, "tests"); import test_gitrec_guard as g; bad = g.findings(g.scan(g.ROOT), g.ALLOWED); print(*bad or ["tab-split guard: clean"], sep="\n"); sys.exit(bool(bad))'"'"''
run mergeloss '.venv/bin/python tools/mergeloss.py --commit aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa'
echo "gate: $((n-fail))/$n passed"; [ "$fail" -eq 0 ]"""


@pytest.mark.parametrize("half,steps,reader", [("code", OLD_CODE, gate.code_commit_gate),
                                               ("single", OLD_SINGLE, gate.home_commit_gate)])
def test_legacy_merge_body(half, steps, reader):
    script = "\n".join([OLD_START, steps, OLD_END])
    plan = gateplan.plan_id("test", "commit", R, [(half, script)])
    body = f"echo 'gate: plan {plan} task test kind commit rev {R} half {half}'\n{script}"
    argv = code_gate_argv(body=body) if half == "code" else ["/opt/mml/entry.sh", R, "bash", "-c", body]
    assert reader(argv) == R
    argv[-1] = body.replace("-eq 0", "-eq 1")
    assert reader(argv) is None

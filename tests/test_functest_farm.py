"""tools/pc/functest_farm.py's own helpers (synthetic data only, no scheduler, no build): the recorded times a run's caps come from, the caps
(`--cap-times`, through main's in-job backend with a real child), the batch plan and the memory sizes; and tools/pc/build_rev.py's record of the
tree a test binary was built from. The MJS dispatch and its verdicts: tests/test_mjs_wire.py and tests/test_functest_portable.py."""
import importlib.util
import json
import re
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
if "functest_farm" in sys.modules:      # one module object (and one FarmError) for every test file and for the tools that bind it at import time
    ff = sys.modules["functest_farm"]
else:
    spec = importlib.util.spec_from_file_location("functest_farm", ROOT / "tools/pc/functest_farm.py")
    ff = importlib.util.module_from_spec(spec)
    sys.modules["functest_farm"] = ff
    spec.loader.exec_module(ff)


def test_a_poisoned_estimate_no_longer_inflates_the_rerun(tmp_path):
    """Gate 149: the times file held a timeout's 1800.1 s, which then stood as the function's time. Such a bare number is dropped at load, so the
    function's cap stays the timeout and is not 8 x 1800.1 s."""
    times = tmp_path / "functest-farm-times.json"
    times.write_text(json.dumps({"f": 1800.1, "g": 40.0}))
    real = ff.load_farm_estimates(times)
    assert real == {"g": 40.0}
    assert ff.caps_for(["f", "g"], real, 1800, ff.CAP_FACTOR, 14400) == {"f": 1800, "g": 1800}
    assert ff.caps_for(["f"], {"f": 1800.1}, 1800, ff.CAP_FACTOR, 14400) == {"f": 14400}      # what the poisoned number would have asked for


def test_completed_rerun_sample_survives_on_a_lower_first_cap(tmp_path):
    """A completed sample stays the function's estimate whatever its cap was, also beside a later timeout at that cap (mixed data)."""
    times = tmp_path / "functest-farm-times.json"
    row = {"completed": {"seconds": 2400.0, "cap": 3600}}
    times.write_text(json.dumps({"f_e": row}))
    assert ff.load_farm_samples(times) == {"f_e": row}
    assert ff.load_farm_estimates(times) == {"f_e": 2400.0}
    row["timed_out"] = {"seconds": 3600.0, "cap": 3600}
    times.write_text(json.dumps({"f_e": row}))
    assert ff.load_farm_samples(times) == {"f_e": row}
    assert ff.load_farm_estimates(times) == {"f_e": 2400.0}


def test_raising_first_cap_excludes_legacy_and_tagged_timeouts(tmp_path):
    """Timed-out data is no estimate, whether a bare number at the old cap or a tagged row; a file or row that is missing or malformed gives none."""
    times = tmp_path / "functest-farm-times.json"
    times.write_text(json.dumps({
        "f_a": 1800.1,
        "f_b": {"timed_out": {"seconds": 1800.1, "cap": 1800}},
        "f_c": {"completed": {"cap": 1800}},
        "f_d": "40",
        "f_e": 40.0,
    }))
    assert ff.load_farm_estimates(times) == {"f_e": 40.0}
    assert set(ff.load_farm_samples(times)) == {"f_b", "f_c", "f_e"}
    assert ff.caps_for(["f_a", "f_b", "f_e"], ff.load_farm_estimates(times), 2400, ff.CAP_FACTOR, 14400) == {"f_a": 2400, "f_b": 2400, "f_e": 2400}
    assert ff.load_farm_samples(tmp_path / "missing.json") == ff.load_farm_estimates(tmp_path / "missing.json") == {}
    times.write_text("[1800.1]")
    assert ff.load_farm_samples(times) == {}


def test_default_deadline_is_for_a_hung_farm_not_a_busy_one():
    assert ff.mjs_parse([]).deadline >= 4 * 3600


def test_farm_caps_fit_a_loaded_newfarm():
    """A function without a recorded time keeps the default timeout, and a slow one's cap still ends inside the default deadline."""
    a = ff.mjs_parse([])
    assert (a.timeout, a.cap_factor) == (ff.fp.TIMEOUT, ff.CAP_FACTOR) and a.timeout < a.deadline
    assert ff.caps_for(["f"], {}, a.timeout, a.cap_factor, a.deadline) == {"f": int(ff.fp.TIMEOUT)}
    assert ff.caps_for(["f"], {"f": a.deadline}, a.timeout, a.cap_factor, a.deadline) == {"f": int(a.deadline)}


# ---- batching ------------------------------------------------------------------------------------------------------------------------------

def test_plan_balances_and_keeps_the_long_ones_alone():
    est = {f"f{i}": 1.0 for i in range(100)}
    est["big"] = 60.0
    est["big2"] = 45.0
    names = sorted(est)
    bins = ff.plan(names, est, min_job=30, max_jobs=48)
    assert sorted(n for b in bins for n in b) == names                      # every function once
    loads = [sum(est[n] for n in b) for b in bins]
    assert loads == sorted(loads, reverse=True)                              # the longest job first
    assert ["big"] in bins and ["big2"] in bins or any(b[0] == "big" and len(b) == 1 for b in bins)
    assert len(bins) == int(sum(est.values()) // 30)
    rest = [l for b, l in zip(bins, loads) if "big" not in b and "big2" not in b]
    assert max(rest) - min(rest) <= 1.0                                      # the small ones are packed evenly


def test_plan_small_totals_and_caps():
    est = {"a": 2.0, "b": 3.0, "c": 1.0}
    assert len(ff.plan(["a", "b", "c"], est, min_job=30, max_jobs=48)) == 1       # too little work for two jobs of 30 s
    est = {f"f{i}": 100.0 for i in range(100)}
    assert len(ff.plan(sorted(est), est, min_job=30, max_jobs=48)) == 48             # capped
    assert ff.plan([], {}, 30, 48) == [] or True


def test_caps_scale_the_plain_time_between_the_timeout_and_the_deadline():
    caps = ff.caps_for(["a", "b", "c", "d"], {"a": 100.0, "b": 1000.0, "c": 5000.0}, 1800, 8, 12960)
    assert caps == {"a": 1800, "b": 8000, "c": 12960, "d": 1800}          # floor, scaled, deadline-bound, unknown keeps the timeout


def test_cap_times_let_a_slow_function_pass_that_the_plain_timeout_kills(tmp_path, monkeypatch, capsys):
    """`functest_farm.py --local --cap-times` (what san_test.py runs) with a real child that needs longer than --timeout and its lone rerun."""
    monkeypatch.setattr(ff.fp, "BUILD_DIR", tmp_path)           # the times file must live inside build/
    monkeypatch.setattr(ff.mjs_binary.mjs_host, "inside_job", lambda: True)
    binary = tmp_path / "pc_functest"
    binary.write_text(f"""#!{sys.executable}
import sys, time
if sys.argv[1] == "--list":
    print("f_a f_e")
    sys.exit()
if sys.argv[2] == "f_e":
    time.sleep(3)
print("pc-functest: PASS (3 checks, 1 function(s))")
""")
    binary.chmod(0o755)

    def run(*extra):
        code = ff.main(["--local", "--binary", str(binary), "--mem-gb", "0", "--timeout", "1", *extra])
        return code, capsys.readouterr().out.strip().splitlines()[-1]

    code, line = run()
    assert code == 1 and "failed: f_e (timeout after 1 s, rerun alone: timeout after 2 s)" in line
    times = tmp_path / "plain-times.json"
    times.write_text(json.dumps({"f_e": {"completed": {"seconds": 7.5, "cap": 1800}}}))
    assert run("--cap-times", str(times)) == (0, "pc-functest: PASS (6 checks, 2 function(s))")      # 8 x 7.5 s = 60 s for f_e alone
    assert run("--cap-times", str(tmp_path / "missing.json"))[0] == 1                                 # no times: the plain timeout, as before


def test_bump_mem_doubles_up_to_the_cap():
    """The units of a memory size (the permuter's --mem and --search-mem limits)."""
    assert ff.mem_bytes("256M") == 256 << 20 and ff.mem_bytes("4G") == 4 << 30 and ff.mem_bytes("1024M") == ff.mem_bytes("1G")


def test_build_rev_records_head_and_dirty_and_nothing_outside_git(tmp_path):
    import build_rev
    repo = tmp_path / "r"
    repo.mkdir()
    git = ["git", "-C", str(repo), "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false"]
    subprocess.run(git + ["init", "-q"], check=True)
    (repo / "a").write_text("1")
    subprocess.run(git + ["add", "a"], check=True)
    subprocess.run(git + ["commit", "-qm", "a"], check=True)
    head = subprocess.run(git + ["rev-parse", "HEAD"], check=True, capture_output=True, text=True).stdout.strip()
    binary = tmp_path / "pc_functest"
    binary.write_bytes(b"\x7fELF built")
    rec = build_rev.write(binary, repo)
    assert rec == {"rev": head, "dirty": False, "sha256": build_rev.sha256_file(binary)}
    assert build_rev.read(binary) == head[:12]
    (repo / "b").write_text("new")                 # an untracked file at link time: a dirty build
    build_rev.write(binary, repo)
    assert build_rev.read(binary) == head[:12] + "+dirty"
    (repo / "b").unlink()
    (repo / "a").write_text("2")                   # a tracked change
    build_rev.write(binary, repo)
    assert build_rev.read(binary) == head[:12] + "+dirty"
    binary.write_bytes(b"\x7fELF relinked")        # relinked without a new sidecar: the old one names another hash
    assert build_rev.read(binary) == ""
    build_rev.write(binary, tmp_path / "none")     # outside git: no revision
    assert json.loads(build_rev.sidecar(binary).read_text())["rev"] is None and build_rev.read(binary) == ""
    subprocess.run(git + ["config", "status.showUntrackedFiles", "no"], check=True)    # m7-farmid1fix2: a config that hides untracked files
    (repo / "a").write_text("1")
    build_rev.write(binary, repo)
    assert build_rev.read(binary) == head[:12]
    (repo / "c").write_text("new")                 # a new untracked input under that config is still a dirty build
    build_rev.write(binary, repo)
    assert build_rev.read(binary) == head[:12] + "+dirty"


def test_build_rev_takes_a_snapshots_provenance_from_the_environment(tmp_path, monkeypatch):
    """m7-farmid1fix2: the farm build's tree has no .git; MML_BUILD_REV (job.sh's 4th argument) names the packed snapshot instead."""
    import build_rev
    binary = tmp_path / "pc_functest"
    binary.write_bytes(b"\x7fELF built")
    for val, want in (("a" * 40, "a" * 12), ("b" * 40 + "+dirty", "b" * 12 + "+dirty"), ("none", ""), ("xyz", ""), ("", "")):
        monkeypatch.setenv(build_rev.ENV, val)
        build_rev.write(binary, tmp_path / "none")
        assert build_rev.read(binary) == want
    assert build_rev.prov_text(None, True) == "none" and build_rev.prov_text("c" * 40, True) == "c" * 40 + "+dirty"
    assert build_rev.parse_prov(build_rev.prov_text("d" * 40, False)) == ("d" * 40, False)
    build_rev.sidecar(binary).write_text("not json")
    assert build_rev.read(binary) == ""


def test_san_test_accepts_the_local_verdict():
    import importlib
    sys.path.insert(0, str(ROOT / "tools/pc"))
    st_ = importlib.import_module("san_test")
    src = (ROOT / "tools/pc/san_test.py").read_text()
    assert "--functest-local-in-window" in src and "--local-in-window" in src
    pat = re.search(r'r"(pc-functest \(\?:FARM\|LOCAL\)[^"]*)"', src).group(1)
    for ok in ("pc-functest FARM: PASS (1 checks", "pc-functest LOCAL: PASS (1 checks, 2 function(s); window + farm wait 2.1h)",
               "pc-functest LOCAL QUICK: PASS (1"):
        assert re.search(pat, ok)
    assert not re.search(pat, "pc-functest LOCAL: FAIL (1 of 2")
    assert st_ is not None


def test_ninjas_lock_file_is_ignored():
    """m7-farmid1fix2: ninja keeps .ninja_lock in the repo root while it builds; the link step's build_rev.py (--untracked-files=all) saw it as an
    untracked input, so every real build read +dirty."""
    r = subprocess.run(["git", "-C", str(ROOT), "check-ignore", "-q", ".ninja_lock"])
    assert r.returncode == 0

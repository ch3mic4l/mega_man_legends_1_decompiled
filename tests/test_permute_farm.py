"""tools/permute_farm.py's result handling through `main --collect` with synthetic scheduler records (no scheduler, no game data, no build): the
result files landing in the function's folder (a hit, no output, --out), a clash labelled instead of overwritten, a local write failure that keeps
the retained runs, and the argument checks. Submission, workers and seeds: tests/test_mjs_wire.py and tests/test_permute_portable.py."""
import importlib.util
import json
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


def load(name, rel):
    if name in sys.modules:             # one module object per name: the other test files bind it at import time
        return sys.modules[name]
    spec = importlib.util.spec_from_file_location(name, ROOT / rel)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


pf = load("permute_farm", "tools/permute_farm.py")

JOB, JOB2 = "261201-123456-abcdef", "261201-123457-abcdef"


@pytest.fixture
def results(tmp_path, monkeypatch):
    """`results(JOB, scores)`: a finished MJS permuter job with its retained run folder; the scheduler's records are synthetic. Returns its result folder."""
    records = {}
    monkeypatch.setattr(pf, "MJS_RUNS", tmp_path / "mjs-runs")
    monkeypatch.setattr(pf, "mjs_status", records.__getitem__)
    monkeypatch.setattr(pf.mjs_host, "require_caller", lambda *a: None)

    def add(job, scores, body="return 0;"):
        token = f"{len(records) + 1:016x}"
        run, rev = pf.MJS_RUNS / ("pf-" + token), "b" * 40
        out = run / "result"
        out.mkdir(parents=True)
        (run / "request.json").write_text(json.dumps(dict(rev=rev, func="func_X", version="us")))
        (out / "result.json").write_text(json.dumps(dict(rev=rev, func="func_X", rc=0)))
        for name in pf.FILES:
            (out / name).write_text("package\n")
        (out / "job.txt").write_text(f"job={job}\n")
        (out / "stray.txt").write_text("not a result\n")
        for n in scores:
            (out / f"output-{n}-1").mkdir()
            (out / f"output-{n}-1/source.c").write_text(f"int f(void) {{ {body} }}\n")
            (out / f"output-{n}-1/score.txt").write_text(f"{n}\n")
        records[job] = dict(id=job, key=f"mml-pm-{rev}-{token}", argv=["--mjs-worker", str(run)], state="done", exit=0)
        return out
    return add


def test_hit_lands_in_the_prepared_folder(results, tmp_path, capsys):
    results(JOB, [30, 0])
    assert pf.main(["--collect", JOB], root=tmp_path) == 0
    pkg = tmp_path / f"build/us/permute/func_X/mjs-{JOB}"
    assert f"permute: best result: {pkg}/output-0-1/source.c (permuter score 0)" in capsys.readouterr().out
    assert (pkg / "output-0-1/source.c").read_text() == "int f(void) { return 0; }\n"
    assert (pkg / "output-30-1/score.txt").exists() and (pkg / "job.txt").exists()
    assert not (pkg / "stray.txt").exists() and not (pkg / "settings.toml").exists()      # only the result names come back


def test_no_output_and_out_dir(results, tmp_path, capsys):
    results(JOB, [])
    out_dir = tmp_path / "answer"
    assert pf.main(["--collect", JOB, "--out", str(out_dir)], root=tmp_path) == 0
    assert "permute: no output written" in capsys.readouterr().out
    assert (out_dir / "job.txt").exists() and not (tmp_path / "build").exists()
    assert pf.best_of({"job.txt": b"", "output-7-1/score.txt": b"7"}) is None              # a score without its source is no result


@pytest.mark.parametrize("bad", [["--cores", "17"], ["--cores", "0"], ["--mem", "25G"], ["--time", "0s"], ["--queue-wait", "0"], ["--where", "nfs"], ["--search-mem", "7G"]])
def test_bad_arguments(bad):
    assert pf.mjs_parse(["func_X", "--time", "1s", "--cores", "16", "--mem", "24G", "--search-mem", "6G"]).seconds == 1
    with pytest.raises(SystemExit):
        pf.mjs_parse(["func_X", *bad])


# ---- --collect: a result outlives the client ----


def test_collect_out_dir_and_a_clash_is_labelled_not_overwritten(results, tmp_path):
    results(JOB, [30, 0])
    results(JOB2, [0], body="return 99;")
    out = tmp_path / "answers"
    assert pf.main(["--collect", JOB, JOB2, "--out", str(out)], root=tmp_path) == 0
    assert (out / "output-0-1/source.c").read_text() == "int f(void) { return 0; }\n"
    assert (out / f"output-0-1.{JOB2}/source.c").read_text() == "int f(void) { return 99; }\n"
    assert (out / "job.txt").read_text() == f"job={JOB}\n" and (out / f"job.{JOB2}.txt").read_text() == f"job={JOB2}\n"
    before = {p: p.read_bytes() for p in out.rglob("*") if p.is_file()}
    assert pf.main(["--collect", JOB, "--out", str(out)], root=tmp_path) == 0             # the same bytes again: nothing new
    assert {p: p.read_bytes() for p in out.rglob("*") if p.is_file()} == before
    got = {"permuter.log": b"first\n", "output-0-1/source.c": b"int f(void) { return 0; }\n"}
    assert pf.write_results(got, out, label=JOB2) == [out / "permuter.log"]
    assert pf.write_results({"permuter.log": b"second\n"}, out, label=JOB2) == [out / f"permuter.{JOB2}.log"]
    assert (out / "permuter.log").read_bytes() == b"first\n"


# ---- --collect: errors that leave the result incomplete, local failures, the recovery line ----

def test_a_local_write_failure_keeps_both_remote_run_folders(results, tmp_path, capsys, monkeypatch):
    kept = [results(JOB, [0]), results(JOB2, [5])]
    real = pf.write_results

    def full_disk(got, dest, label=None):
        raise OSError(28, "No space left on device")
    monkeypatch.setattr(pf, "write_results", full_disk)
    for job in (JOB, JOB2):
        assert pf.main(["--collect", job], root=tmp_path) == 2
        assert "cannot write the results" in (err := capsys.readouterr().err) and "No space left" in err
    assert (kept[0] / "output-0-1/source.c").exists() and (kept[1] / "output-5-1/source.c").exists()
    monkeypatch.setattr(pf, "write_results", real)
    assert pf.main(["--collect", JOB, JOB2], root=tmp_path) == 0                            # the kept folders still give the results
    out = capsys.readouterr().out
    assert "score 0" in out and "score 5" in out


def test_out_naming_a_file_keeps_the_run_folder_and_exits_2(results, tmp_path, capsys):
    kept = results(JOB, [0])
    blocker = tmp_path / "afile"
    blocker.write_text("x")
    assert pf.main(["--collect", JOB, "--out", str(blocker)], root=tmp_path) == 2
    assert "cannot write the results" in capsys.readouterr().err
    assert (kept / "output-0-1/source.c").exists() and blocker.read_text() == "x"

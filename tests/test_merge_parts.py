"""Adversarial merge controller tests. The scheduler is synthetic, pytest is real."""
import io
import json
from pathlib import Path
import random
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import mjs_job
import merge_dispatch as host
import merge_parts as parts

FILE = "tests/test_cases.py"
A, B = FILE + "::test_a", FILE + "::test_b"
MANIFEST = ["selected", [A, B]]
FIRST = ["done", A, "passed", "", 1.]
SECOND = ["done", B, "skipped", "missing GPU", 2.]
JOB = "261224-100000-aabbcc"
RECORD = dict(id=JOB, key="key", state="done", active=False, exit=0)


@pytest.fixture(autouse=True)
def healthy_transport(monkeypatch):
    # Unit cases inject replies directly. Never call a real scheduler in a worker.
    monkeypatch.setattr(mjs_job, "probe", lambda: 0)


def stream(*rows):
    return "".join("mt-row " + json.dumps(r) + "\n" for r in rows) + "mt-complete 2\n"


@pytest.mark.parametrize("rows", [
    [], [MANIFEST, FIRST], [MANIFEST, FIRST, FIRST], [FIRST, MANIFEST], [MANIFEST, ["partial"]],
    [MANIFEST, SECOND, ["done", A, "unknown", "", 1]], [MANIFEST, SECOND, FIRST[:-1]],
    [MANIFEST, SECOND, [*FIRST[:-1], -1]], [MANIFEST, MANIFEST, SECOND, FIRST],
])
def test_green_with_incomplete_or_damaged_journal_is_red(rows):
    with pytest.raises(ValueError):
        host.reconcile([FILE], [], stream(*rows), True)


def test_out_of_order_finishes_and_truncated_log():
    log = stream(MANIFEST, SECOND, FIRST)
    rows, missing = host.reconcile([FILE], [], log, True)
    assert not missing and parts.summary(parts.read_rows(rows)[1]) == {FILE: 3}
    for corrupt in (log.replace("mt-complete", "?"), log + "mt-row [", log.replace(FILE, "tests/test_else.py")):
        with pytest.raises(ValueError):
            host.reconcile([FILE], [], corrupt, True)


@pytest.mark.parametrize("change", [dict(id="wrong"), dict(key="wrong"), dict(active=True), dict(exit=1),
                                    dict(state="failed"), dict(state="queued"), dict(state="unknown"),
                                    dict(state="starting"), dict(state="running"), dict(exit=None)])
def test_wrong_scheduler_evidence(change):
    with pytest.raises(ValueError):
        host.terminal({**RECORD, **change}, JOB, "key")


def test_whole_file_greedy_balance():
    files = [f"tests/test_{i}.py" for i in range(7)]
    assert parts.split(files[::-1], dict(zip(files, [100, 70, 65, 60, 4, 2, 1]))) == [
        [files[0]], [files[1]], [files[2], files[6]], [files[3], files[4], files[5]]]


@pytest.mark.parametrize("fault", ["submit", "wait", "status", "logs", "lost", "cancelled", "timeout", "missing"])
def test_only_interrupted_parts_continue(monkeypatch, fault, tmp_path):
    monkeypatch.chdir(tmp_path)
    keys = []

    def submit(cmd, key, **kw):
        keys.append(key)
        return subprocess.CompletedProcess(cmd, int(fault == "submit"), JOB + "\n")

    def checked(_, what, *args):
        if what == fault:
            raise subprocess.CalledProcessError(1, what)
        interrupted = fault in ("lost", "timeout")
        if what == "status":
            data = dict(RECORD, key=keys[-1])
            if fault == "cancelled":
                data.update(state="cancelled", active=False, exit=None, reason="cancelled")
            elif interrupted and len(keys) == 1:
                data.update(state="failed" if fault == "timeout" else fault, exit=None, reason=fault)
            return json.dumps(data)
        if fault == "cancelled":
            return ""
        if len(keys) == 2:
            return stream(["selected", [B]], SECOND)
        return stream(MANIFEST, FIRST) if interrupted or fault in ("missing", "cancelled") else stream(MANIFEST, FIRST, SECOND)

    monkeypatch.setattr(host, "submit", submit)
    monkeypatch.setattr(host, "checked", checked)
    monkeypatch.setattr(host, "call", lambda *a, **k: subprocess.CompletedProcess(a, int(fault == "wait")))
    args = (0, [FILE], ("a"*40, "b"*40, "a"*40, "task", 1), "runner", io.StringIO(), False)
    if fault in ("lost", "timeout"):
        _, rows, _ = host.run_part(*args)
        assert len(set(keys)) == 2 and parts.read_rows(rows)[1] == {A: FIRST, B: SECOND}
        assert "mt-row " not in args[-2].getvalue()
        assert "mt-complete 2" in args[-2].getvalue()
    elif fault == "cancelled":
        with pytest.raises(ValueError, match=f"{JOB} cancelled"):
            host.run_part(*args)
        assert len(set(keys)) == 2
    elif fault == "wait":
        assert host.run_part(*args)[0] == JOB  # terminal status and complete evidence supersede the waiter
    else:
        with pytest.raises((ValueError, subprocess.CalledProcessError)):
            host.run_part(*args)
        assert len(keys) == 1


def test_key_inputs(monkeypatch, tmp_path):
    monkeypatch.chdir(tmp_path)
    keys = []
    def submit(cmd, key, **kw):
        keys.append(key)
        return subprocess.CompletedProcess(cmd, 1, "")
    monkeypatch.setattr(host, "submit", submit)
    original = ["a"*40, "b"*40, "a"*40, "task", 1]
    for n in range(8):
        identity = original.copy()
        if n < 5:
            identity[n] = 2 if n == 4 else str(identity[n])[:-1] + "c"
        with pytest.raises(ValueError):
            host.run_part(int(n == 5), [FILE] if n != 6 else ["tests/test_x.py"], identity, "", io.StringIO(), False)
    assert len(set(keys)) == 8
    payload = [[FILE], "", "a"*64]
    checkpoint = [[FILE], "f"*64, "a"*64]
    key = host.part_key(original, 0, payload, 0, False)
    assert key == host.part_key(original, 0, payload, 0, False)
    assert key != host.part_key(original, 0, checkpoint, 0, False)
    assert key != host.part_key(original, 0, [[FILE], "", "b"*64], 0, False)
    assert key != host.part_key(original, 0, payload, 1, False)
    assert key != host.part_key(original, 0, payload, 0, True)


@pytest.mark.parametrize("collect_error", [False, True])
def test_real_killed_part_or_collection_error(tmp_path, monkeypatch, collect_error):
    monkeypatch.chdir(tmp_path)
    monkeypatch.setenv("MERGETESTS_WORKERS", "0")
    monkeypatch.setenv("MML_TMPDIR", str(tmp_path / "scratch"))
    monkeypatch.delenv("MERGETESTS_PYTEST", raising=False)
    for name in (".venv", "tools"):
        Path(name).symlink_to(ROOT / name)
    Path("tests").mkdir()
    Path(FILE).write_text("raise RuntimeError('cannot collect')" if collect_error else """
from pathlib import Path
import os, signal
def test_a():
    with open('marks','a') as f:
        f.write('a')
def test_b():
    if not Path('retry').exists():
        os.kill(os.getpid(), signal.SIGKILL)
    with open('marks','a') as f:
        f.write('b')
""")
    mt = parts.mt
    monkeypatch.setattr(mt, "git", lambda *args: FILE)
    for name in ("PART", "JOURNAL", "PRIOR"):
        monkeypatch.setattr(mt, name, getattr(mt, name))
    journal = tmp_path / "journal"
    with pytest.raises(ValueError, match="not run"):
        parts.worker("base", [FILE], [], journal)
    if collect_error:
        return
    prior = [json.loads(line) for line in journal.read_text().splitlines()]
    assert set(parts.read_rows(prior, False)[1]) == {A}
    Path("retry").touch()
    assert parts.worker("base", [FILE], prior, journal) == 0
    assert Path("marks").read_text() == "ab"


def test_random_completion_orders_against_uninterrupted_result():
    """At every cut, the resumed verdict must equal the complete run for this seed."""
    import random
    rng = random.Random(711034)
    ids = [f"{FILE}::test_case[case {i}]@same" for i in range(30)]
    expected = {n: ["done", n, rng.choice(["passed", "skipped", "failed"]), "", rng.random()] for n in ids}
    for cut in range(len(ids) + 1):
        order = rng.sample(ids, len(ids))
        first = [["selected", ids], *(expected[n] for n in order[:cut])]
        prior, missing = host.reconcile([FILE], [], stream(*first), False)
        assert missing == sorted(order[cut:]), cut
        rest = [["selected", missing], *(expected[n] for n in order[cut:])]
        log = stream(*rest).replace("mt-complete 2", "mt-complete 30")
        rows, left = host.reconcile([FILE], prior, log, True)
        assert not left and parts.read_rows(rows)[1] == expected, cut
        if missing:
            with pytest.raises(ValueError, match="not run"):
                host.reconcile([FILE], prior, log.replace(stream(rest[-1]).splitlines()[0], ""), True)


@pytest.mark.parametrize("name", ["build/us/MML.cue", "build/us/MML.bin", "build/pc/pc_game",
                                  "expected/us/a.o", "asm/us/a.s", "assets/us/a"])
def test_missing_merge_product(tmp_path, monkeypatch, name):
    monkeypatch.chdir(tmp_path)
    for root in parts.ROOTS:
        Path(root).mkdir()
    product = Path(name)
    product.parent.mkdir(parents=True, exist_ok=True)
    product.touch()
    before = parts.products()
    parts.verify_products(before)
    product.unlink()
    with pytest.raises(ValueError, match="missing 1 merge products: " + name):
        parts.verify_products(before)


def test_real_redux_argv_and_file(tmp_path, monkeypatch):
    """Run the old submit across exec with pytest's actual ids, then the file transport."""
    import base64
    import errno
    import os
    import zlib
    import mjs_job
    file = "tests/test_redux_ramhash.py"
    env = {k: v for k, v in os.environ.items() if not k.startswith(("MT_", "PYTEST_", "MERGETESTS_"))}
    output = subprocess.check_output([sys.executable, "-m", "pytest", "--collect-only", "-q",
                                      "-p", "no:cacheprovider", file], cwd=ROOT, env=env, text=True)
    ids = [line for line in output.splitlines() if line.startswith(file + "::")]
    assert len(ids) > 1 and max(map(len, ids)) > 1_000_000
    prior = [["selected", ids], *(["done", n, "passed", "", 1.] for n in ids[:-1])]
    payload = json.dumps(dict(files=[file], prior=prior), separators=(",", ":"))
    spec = base64.b64encode(zlib.compress(payload.encode())).decode()
    cmd = [sys.executable, "-c", "pass", "--key", "old"]
    with pytest.raises(OSError) as exc:
        mjs_job.submit(cmd + [spec[i:i+64000] for i in range(0, len(spec), 64000)], "old")
    assert exc.value.errno == errno.E2BIG
    runner = tmp_path / "runner.py"
    runner.write_text("import sys\nfrom pathlib import Path\n"
                      "p=Path(sys.argv[sys.argv.index('--merge-checkpoint')+1])\n"
                      "assert p.stat().st_size > 2000000\nprint('" + JOB + "')\n")
    monkeypatch.setattr(sys, "argv", ["audit", "--submit"])
    assert host.run_part(0, [file], ("a"*40, "b"*40, "c"*40, "task", 1),
                         str(runner), io.StringIO(), True, prior=prior, folder=tmp_path) == JOB
    path, = tmp_path.glob("merge-*.json")
    digest = path.stem[6:]
    assert parts.checkpoint(path, digest)["prior"] == prior
    path.write_text("[]")
    with pytest.raises(ValueError, match="digest"):
        parts.checkpoint(path, digest)
    path.unlink()
    with pytest.raises(FileNotFoundError):
        parts.checkpoint(path, digest)


def test_only_failed_key_replaced(monkeypatch):
    keys = ["mml-mergetests-" + str(i)*64 + "-0" for i in range(3)]
    passed, failed, running = keys
    monkeypatch.setenv("MML_ORCH_PART_RERUN", failed)
    new = host.replacement(failed)
    assert new != failed
    assert list(map(host.replacement, keys)) == [passed, new, running]
    monkeypatch.setenv("MML_ORCH_PART_RERUN", failed + "," + new)
    assert host.replacement(failed) not in (failed, new)
    assert host.replacement(passed) == passed and host.replacement(running) == running


def test_extra_files_and_missing_list(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    for root in ("asm", "expected", "build"):
        Path(root).mkdir()
    Path("build/us").mkdir()
    Path("build/pc/obj").mkdir(parents=True)
    Path("build/us/MML.cue").touch()
    # Nearest cases to METADATA (`pytest-times.tsv`, `build/pc_check_cache.json`): real products must stay required.
    Path("build/pc/obj/cpu_time.o").touch()
    Path("build/pc/SDL_time.h").touch()
    expected = sorted(["build/us/MML.cue", "build/pc/obj/cpu_time.o", "build/pc/SDL_time.h"])
    for path in ("build/pc_check_cache.json", "expected/.splat-stamp", "build/.ninja_log",
                 "build/pytest-times.tsv", "build/configure.log"):
        Path(path).touch()
    assert parts.products() == expected
    Path("build/unrelated.o").touch()
    parts.verify_products(expected)
    missing = [f"build/{i:02}.o" for i in range(23)]
    with pytest.raises(ValueError) as exc:
        parts.verify_products(missing + expected)
    assert str(exc.value) == "missing 23 merge products: " + ", ".join(missing[:20])
    Path("build/pc/obj/cpu_time.o").unlink()
    with pytest.raises(ValueError, match="missing 1 merge products: build/pc/obj/cpu_time.o"):
        parts.verify_products(expected)
    Path("build/pc/obj/cpu_time.o").touch()
    Path("build/us/MML.cue").unlink()
    with pytest.raises(ValueError, match="missing 1 merge products: build/us/MML.cue"):
        parts.verify_products(expected)


def test_dispatch_two_bad_parts_names_both(tmp_path, monkeypatch):
    """Repair 3: when two parts of a merge are bad (exceptions or overlapping parts), the message names both parts and jobs."""
    monkeypatch.chdir(tmp_path)
    f0, f1, f2 = "tests/test_p0.py", "tests/test_p1.py", "tests/test_p2.py"
    j0, j1, j2 = "261224-100001-aaaaaa", "261224-100002-bbbbbb", "261224-100003-cccccc"
    times = {f0: 5000.0, f1: 5000.0, f2: 5000.0}
    ident = ("a" * 40, "b" * 40, "a" * 40, "task", 1)
    # Case 1: two parts raise exceptions (one succeeds)
    def run_two_fail(index, group, identity, runner, log, replay, products="", submitted=None, **kw):
        jid = [j0, j1, j2][index]
        if submitted is not None:
            submitted.append(jid)
        if index in (0, 2):
            raise ValueError(f"missing after retry: {' '.join(group)}")
        node = f"{group[0]}::test_ok"
        return jid, [["selected", [node]], ["done", node, "passed", "", 1.0]], ""
    monkeypatch.setattr(host, "run_part", run_two_fail)
    log = io.StringIO()
    with pytest.raises(host.PartFailure) as exc:
        host.dispatch([f0, f1, f2], ident, "runner", log, dict(times), products=["build/us/MML.cue"])
    msg = str(exc.value)
    assert exc.value.job == j0 and exc.value.jobs == (j0, j2)
    assert f"part 0 ({j0})" in msg and f"part 2 ({j2})" in msg
    assert f0 in msg and f2 in msg and f1 not in msg
    assert "mergetests: FAILED " + msg in log.getvalue()
    # Case 2: one part raises an exception and another returns overlapping nodes
    def run_fail_and_overlap(index, group, identity, runner, log, replay, products="", submitted=None, **kw):
        jid = [j0, j1, j2][index]
        if submitted is not None:
            submitted.append(jid)
        if index == 0:
            raise ValueError(f"failed part 0: {' '.join(group)}")
        node = f"{f1}::test_dup"
        return jid, [["selected", [node]], ["done", node, "passed", "", 1.0]], ""
    monkeypatch.setattr(host, "run_part", run_fail_and_overlap)
    log2 = io.StringIO()
    with pytest.raises(host.PartFailure) as exc2:
        host.dispatch([f0, f1, f2], ident, "runner", log2, dict(times), products=["build/us/MML.cue"])
    msg2 = str(exc2.value)
    assert exc2.value.job == j0 and exc2.value.jobs == (j0, j2)
    assert f"part 0 ({j0})" in msg2 and f"part 2 ({j2})" in msg2 and "overlapping parts" in msg2


@pytest.mark.parametrize("bad", [None, [], ["build/a", "build/a"], ["asm/b", "asm/a"],
                                 ["../build/a"], ["build/../a"], [1], "asm/x"])
def test_invalid_inventory(bad):
    with pytest.raises(ValueError, match="invalid merge products"):
        parts.verify_products(bad)


@pytest.mark.parametrize("part,failed", [(p, n) for p in (0, 1) for n in range(7 - p)])
def test_shared_build_order_and_failure(part, failed):
    checks = ["ninja disc gprobe ninja -j8 disc gprobe"] if part else ["make check make check", "make pc-check make pc-check"]
    steps = ["configure .venv/bin/python configure.py --version us --force-splat",
             "ninja ninja -j8", "ninja expected ninja -j8 expected", *checks, "make pc make pc"]
    result = subprocess.run(["bash", "-ec", """
        force=1 MJS_CPUS=8 n=0 fail=$1
        [[ $2 == 0 ]] || products_only=1
        step() { echo "$*"; n=$((n+1)); [[ $n != "$fail" ]]; }
        source tools/orch/merge_build.sh
    """, "build", str(failed), str(part)], cwd=ROOT, text=True, capture_output=True)
    assert result.stdout.splitlines() == steps[:failed or None]
    assert result.returncode == int(bool(failed))


def real_selection(name):
    rows = [line.split(maxsplit=2) for line in (ROOT / "tests/data/merge_times.tsv").read_text().splitlines() if line[0] != "#"]
    return [f for n, _, f in rows if n == name], {f: float(s) for n, s, f in rows if n == name and s != "-"}


def test_part_count_of_the_two_real_selections():
    files, times = real_selection("lane4")
    assert len(files) == 52 and parts.count(files, times) == 0
    files, times = real_selection("all")
    n = parts.count(files, times)
    assert len(files) == 164 and 2 <= n <= 4
    groups = parts.split(files, times, n)
    assert len(groups) == n and sorted(sum(groups, [])) == files


def test_part_count_boundary():
    speed = parts.mt.speedup(parts.mt.DEFAULT_WORKERS)
    files = [f"tests/test_{i}.py" for i in range(6)]
    def n(secs, files=files):
        return parts.count(files, {f: secs * speed / len(files) for f in files})
    assert n(parts.INLINE_SECS - 1) == 0 and n(parts.INLINE_SECS + 1) >= 2
    assert n(100 * parts.INLINE_SECS) == parts.MAX_PARTS and n(100 * parts.INLINE_SECS, files[:1]) == 1
    # Whatever the times are, no file is lost or doubled on the way into the parts.
    rng = random.Random(1225)
    for _ in range(300):
        some = [f"tests/test_{i}.py" for i in range(rng.randint(1, 60))]
        times = {f: rng.choice([0, .01, 5, 90, 4000]) * rng.random() for f in some if rng.random() < .7}
        groups = parts.split(some, times, max(1, parts.count(some, times)))
        assert all(groups) and sorted(sum(groups, [])) == sorted(some)
    # A file nobody has timed costs the default, never nothing.
    many = [f"tests/test_{i}.py" for i in range(1000)]
    assert parts.count(many, None) == parts.count(many, {}) == parts.MAX_PARTS


@pytest.mark.parametrize("override,expected", [
    (None, "2400.0"), ("", "2400.0"), ("3600", "2400.0"), ("12.5", "12.5"),
])
def test_inline_worker_cap(tmp_path, monkeypatch, override, expected):
    if override is None:
        monkeypatch.delenv("MERGETESTS_CAP", raising=False)
    else:
        monkeypatch.setenv("MERGETESTS_CAP", override)
    calls = []

    def worker(*args):
        calls.append(args[-1])
        return 0

    monkeypatch.setattr(parts, "worker", worker)
    monkeypatch.setattr(parts.mt, "STREAM", True)
    failed = tmp_path / "failed"
    assert parts.inline("base", [FILE], {}, tmp_path / "journal", failed) == 0
    assert calls == [["--cap", expected, "--failed", str(failed)]]


@pytest.mark.parametrize("line,cut", [
    ("cut off running tests/test_a.py::test_b", True), ("pytest exit 137 without comparable results", True),
    ("pytest exit -9", True), ("pytest exit 3 without comparable results", False), ("tests/test_a.py::test_b", False),
    ("setup: no memory cap could be set", False), ("", False)])
@pytest.mark.parametrize("also", [None, "tests/test_a.py::test_c"])
@pytest.mark.parametrize("finished", [False, True])
def test_only_a_clean_cut_off_goes_on_to_parts(tmp_path, monkeypatch, line, cut, also, finished):
    """A failed test beside the cut-off is a red merge at once. FINISHED: the running test ended after the cap, so no result is missing."""
    failed = tmp_path / "failed"
    def worker(*args):
        failed.write_text("\n".join(x for x in (line, also) if x is not None) + "\n")
        if finished:
            return 1
        raise ValueError("not run=1")
    monkeypatch.setattr(parts, "worker", worker)
    monkeypatch.setattr(parts.mt, "STREAM", True)
    want = parts.NEEDS_PARTS if cut and not also else 1
    assert parts.inline("base", [FILE], {}, tmp_path / "journal", failed) == want


@pytest.mark.parametrize("rows,files,why", [
    ([MANIFEST, FIRST, SECOND], [FILE], None), ([MANIFEST, FIRST], [FILE], "not run=1"), ([], [FILE], "missing collection"),
    ([MANIFEST, FIRST, SECOND], [FILE, "tests/test_lost.py"], "not run: tests/test_lost.py"), (None, [FILE], "journal")])
def test_host_confirms_tests_of_the_build_job(tmp_path, monkeypatch, rows, files, why):
    monkeypatch.chdir(tmp_path)
    journal = tmp_path / "journal"
    if rows is not None:
        journal.write_text("".join(json.dumps(r) + "\n" for r in rows))
    log = io.StringIO()
    if why:
        with pytest.raises((ValueError, OSError), match=why):
            host.confirm_inline(files, journal, log, {})
        assert not Path(".team").exists()
    else:
        host.confirm_inline(files, journal, log, {"tests/test_kept.py": 7.})
        assert "selected=2 passed=1 skipped=1" in log.getvalue()
        assert parts.mt.load_times(".team/orch/pytest-times.tsv") == {FILE: 3., "tests/test_kept.py": 7.}


def test_manifest_transport_and_key(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    monkeypatch.setenv("GAME_WORK", str(tmp_path))
    for root in ("asm", "expected", "build"):
        Path(root).mkdir()
    cue = Path("build/MML.cue")
    cue.touch()
    cmd = [sys.executable, str(ROOT / "tools/orch/merge_parts.py"), "--products"]
    digest = subprocess.check_output(cmd, text=True).strip()
    file = tmp_path / "merge-products.json"
    assert parts.checkpoint(file, digest) == [str(cue)]
    file.write_text("[]")
    with pytest.raises(ValueError, match="digest"):
        parts.checkpoint(file, digest)
    file.unlink()
    with pytest.raises(FileNotFoundError):
        parts.checkpoint(file, digest)
    Path("asm").rmdir()
    assert subprocess.run(cmd, capture_output=True).returncode != 0
    keys = []
    def refuse(cmd, key, **kw):
        keys.append(key)
        return subprocess.CompletedProcess(cmd, 1, "")
    monkeypatch.setattr(host, "submit", refuse)
    for path, force in [(str(cue), "0"), (str(cue), "1"), ("build/other", "0")]:
        with pytest.raises(ValueError, match="^submission refused: submit exit 1$"):
            host.run_part(0, [FILE], ("a"*40, "b"*40, "a"*40, "task", 1),
                          "runner", io.StringIO(), False, products=[path], force=force)
    assert len(set(keys)) == 3


@pytest.mark.parametrize("verdict", ["", "mergetests: FAILED collection: broken", "mergetests: SETUP FAILED: no cap",
                                     "mergetests: NO VERDICT vs BASE", "mt-complete 2"])
def test_cancelled_part_through_dispatch(tmp_path, monkeypatch, verdict):
    """Real cancelled status shape for 261225-152752-dcb489. Retry only without a verdict."""
    monkeypatch.chdir(tmp_path)
    real_job = "261225-152752-dcb489"
    keys = []

    def submit(cmd, key, **kw):
        keys.append(key)
        return subprocess.CompletedProcess(cmd, 0, real_job + "\n")

    def checked(_, what, *args):
        if what == "status":
            return json.dumps({
                "id": real_job, "group": None, "name": "mml-batch-part2", "cancel_requested": False,
                "state": "cancelled", "active": False, "node": None, "ran_on": None,
                "key": keys[-1], "exit": None, "reason": "cancelled",
            })
        return verdict

    monkeypatch.setattr(host, "submit", submit)
    monkeypatch.setattr(host, "checked", checked)
    monkeypatch.setattr(host, "call", lambda *a, **k: subprocess.CompletedProcess(a, 1))
    log = io.StringIO()
    with pytest.raises(host.PartFailure) as exc:
        host.dispatch([FILE], ("a"*40, "b"*40, "a"*40, "batch", ""), "runner", log, {}, products=["build/us/MML.cue"])
    assert len(keys) == len(set(keys)) == (1 if verdict else 2)
    assert exc.value.job == real_job and real_job in str(exc.value) and "cancelled" in str(exc.value)
    assert f"mergetests: FAILED part 0 ({real_job}): {real_job} cancelled" in log.getvalue()


@pytest.mark.parametrize("record_patch", [
    {"state": "lost", "exit": None, "reason": "node lost"},
    {"state": "failed", "exit": 137, "reason": "exit code 137"},
    {"state": "failed", "exit": 143, "reason": "killed on host"},
])
def test_lost_or_killed_part_still_retries_once(tmp_path, monkeypatch, record_patch):
    monkeypatch.chdir(tmp_path)
    keys = []

    def submit(cmd, key, **kw):
        keys.append(key)
        return subprocess.CompletedProcess(cmd, 0, JOB + "\n")

    def checked(_, what, *args):
        if what == "status":
            data = dict(RECORD, key=keys[-1])
            if len(keys) == 1:
                data.update(record_patch)
            return json.dumps(data)
        return stream(["selected", [B]], SECOND) if len(keys) == 2 else stream(MANIFEST, FIRST)

    monkeypatch.setattr(host, "submit", submit)
    monkeypatch.setattr(host, "checked", checked)
    monkeypatch.setattr(host, "call", lambda *a, **k: subprocess.CompletedProcess(a, 0))
    _, rows, _ = host.run_part(0, [FILE], ("a"*40, "b"*40, "a"*40, "batch", ""), "runner", io.StringIO(), False)
    assert len(set(keys)) == 2 and parts.read_rows(rows)[1] == {A: FIRST, B: SECOND}

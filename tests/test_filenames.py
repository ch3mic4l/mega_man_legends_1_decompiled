"""tools/filenames.py: generated names stay within 180 bytes, an input MJS could not copy is refused at submit (m7-toolfix20a)."""
import argparse
import os
import random
import re
import subprocess
import sys
from pathlib import Path

import pytest
import _pytest.config
import _pytest.terminal

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools" / "mjs"), str(ROOT / "tools" / "pc" / "win")]
import checksummary  # noqa: E402
import commitgate  # noqa: E402
import filenames  # noqa: E402
import mjs_win  # noqa: E402
import pytestargs  # noqa: E402
import reportlint_job  # noqa: E402
import run as mjs_run  # noqa: E402

LONG = "n" * 246        # MJS's temporary `.NAME.mjs-copy` would be 256 bytes
TESTS = "pytest " + " ".join(f"tests/test_module_number_{i}.py" for i in range(20))


def test_a_short_name_is_unchanged_up_to_the_cap():
    assert filenames.cap("a" * 176, ".txt") == "a" * 176 + ".txt"
    assert filenames.cap("a" * 177, ".txt") != "a" * 177 + ".txt"


def test_a_capped_name_is_stable_distinct_and_keeps_its_ends():
    one, two = filenames.cap("task-" + "x" * 300 + "1", "-tip.txt"), filenames.cap("task-" + "x" * 300 + "2", "-tip.txt")
    assert filenames.size(one) == 180
    assert one == filenames.cap("task-" + "x" * 300 + "1", "-tip.txt") and one != two
    assert one.startswith("task-x") and one.endswith("-tip.txt")


def test_the_cap_counts_bytes_and_cuts_no_character():
    name = filenames.cap("é" * 150, ".txt")
    assert filenames.size(name) <= 180 and name.encode().decode() == name and name.startswith("é")


def test_a_tail_that_leaves_no_room_is_an_error():
    with pytest.raises(ValueError, match="no room"):
        filenames.cap("a", "t" * 200)


def test_evidence_records_are_capped_and_found_again(tmp_path):
    (tmp_path / ".team").mkdir()
    path = checksummary.record_path(tmp_path, "m7-x-r1", TESTS)
    assert path.name == checksummary.output_name("m7-x-r1", TESTS) and filenames.size(path.name) <= 180
    assert path != checksummary.record_path(tmp_path, "m7-x-r1", TESTS + " tests/test_other.py")
    assert path != checksummary.record_path(tmp_path, "m7-x-r1", TESTS, "base")
    path.write_text("x\n")
    assert path in list(checksummary.retained_files(tmp_path, "m7-x-r1", ""))


LONG_TASK = "m7-" + "x" * 190 + "-r1"


@pytest.mark.parametrize("label", [None, "tip"])
@pytest.mark.parametrize("check", ["make check", TESTS])
@pytest.mark.parametrize("task", [LONG_TASK, "mml-" + LONG_TASK, "m7-" + "é" * 100 + "-r1", "m7-" + "x" * 154 + "-r1", "m7-" + "x" * 155 + "-r1"])
def test_a_long_task_finds_its_records_again(tmp_path, task, check, label):
    (tmp_path / ".team").mkdir()
    path = checksummary.record_path(tmp_path, task, check, label)
    path.write_text("x\n")
    assert filenames.size(path.name) <= 180
    assert checksummary.retained_files(tmp_path, task) == [path]


def test_long_tasks_with_one_beginning_stay_apart(tmp_path):
    (tmp_path / ".team").mkdir()
    tasks = [LONG_TASK, LONG_TASK[:-1] + "2", LONG_TASK + "-more", LONG_TASK[:150]]
    paths = [checksummary.record_path(tmp_path, t, "make check") for t in tasks]
    for p in paths:
        p.write_text("x\n")
    assert len(set(paths)) == 4
    assert [checksummary.retained_files(tmp_path, t) for t in tasks] == [[p] for p in paths]


def write_old(tmp_path, task, check, label=""):
    """A record named as before task_key: only the whole name was capped."""
    path = tmp_path / ".team" / filenames.cap(f"{task}-{check.replace(' ', '-')}", f"-{label}.txt" if label else ".txt", limit=200)
    path.write_text(f"{checksummary.HEADER}\n# check: {check}\n# label: {label}\n{checksummary.HEADER_END}\n")
    return path


@pytest.mark.parametrize("label", ["", "tip", "l" * 60])
@pytest.mark.parametrize("task", ["m7-" + "x" * 165 + "-r1", LONG_TASK])
def test_records_named_before_the_task_key_are_still_found(tmp_path, task, label):
    (tmp_path / ".team").mkdir()
    path = write_old(tmp_path, task, "make check", label)
    write_old(tmp_path, task[:-1] + "2", "make check", label)       # another task's, the same up to the cut
    assert checksummary.retained_files(tmp_path, task) == [path]


def test_an_uncut_record_name_from_before_the_cap_is_still_found(tmp_path):
    (tmp_path / ".team").mkdir()
    path = tmp_path / ".team" / f"{LONG_TASK}-make-check-tip.txt"
    path.write_text("x\n")
    assert checksummary.retained_files(tmp_path, LONG_TASK) == [path]


def test_the_commit_gate_snapshot_name_is_capped(tmp_path):
    assert commitgate.default_snapshot(tmp_path, "m7-x-r1").name == "commitgate-m7-x-r1.txt"
    assert filenames.size(commitgate.default_snapshot(tmp_path, "m7-" + "x" * 250).name) <= 180


# --- names of 254 to 256 bytes (m7-smalltools20a) -----------------------------------------------------------------------------

def filled(start, size, char):
    """START, then CHAR up to SIZE bytes (`x` where no whole CHAR fits)."""
    room = size - len(start.encode())
    return start + char * (room // len(char.encode())) + "x" * (room % len(char.encode()))


@pytest.mark.parametrize("char", ["x", "é", "中", "😀"])
@pytest.mark.parametrize("n", [254, 255, 256])
def test_the_file_system_limit_keeps_what_fits(tmp_path, n, char):
    stem = filled("m7-start-", n - len("-1.txt"), char)
    names = [filenames.cap(f"{stem}-{end}", ".txt", limit=255) for end in "12"]
    for end, name in zip("12", names):
        assert (name == f"{stem}-{end}.txt") == (n <= 255) and len(name.encode()) <= 255
        assert name.startswith("m7-start-" + char) and name.endswith(".txt")
        (tmp_path / name).write_text(end)
    assert sorted(p.read_text() for p in tmp_path.iterdir()) == ["1", "2"]          # neither replaced the other
    if n == 256:
        with pytest.raises(OSError):
            (tmp_path / f"{stem}-1.txt").write_text("")


def record_pair(tree, task):
    return checksummary.record_path(tree, task, "make check"), lambda: checksummary.retained_files(tree, task)


def snapshot_pair(tree, task):
    return commitgate.default_snapshot(tree, task, writing=True), lambda: [commitgate.default_snapshot(tree, task)]


def brief_pair(tree, task):
    return tree / ".team" / filenames.team_file(task, "task"), lambda: [checksummary.find_brief(tree, task)]


def report_pair(tree, task):
    path = tree / ".team" / filenames.team_file(task, "report")
    import reportlint
    return path, lambda: [path] if reportlint.task_stem_of(f"# {task[:-3]} r1: title\n", path) == task else []


# tool: (the file it writes and the reader that finds it again, the bytes the uncut name has beside the task's)
TASK_FILES = {"record": (record_pair, len("-make-check.txt")), "snapshot": (snapshot_pair, len("commitgate-.txt")),
              "brief": (brief_pair, len("-task.md")), "report": (report_pair, len("-report.md"))}


@pytest.mark.parametrize("tool", TASK_FILES)
@pytest.mark.parametrize("n", [180, 254, 255, 256])
def test_every_tool_reads_back_a_long_task_and_keeps_two_apart(tmp_path, tool, n):
    pair, beside = TASK_FILES[tool]
    (tmp_path / ".team").mkdir()
    size = n - beside - len("1-r1")
    tasks = [filled("m7-long-", size, "x") + end + "-r1" for end in "12"]
    made = [pair(tmp_path, t) for t in tasks]
    for (path, _read), task in zip(made, tasks):
        path.write_text(task)
        assert len(path.name.encode()) <= 180 and "m7-long-xxx" in path.name
    assert made[0][0] != made[1][0]
    for (path, read), task in zip(made, tasks):
        assert read() == [path] and path.read_text() == task


@pytest.mark.parametrize("tool", ["brief", "report", "snapshot"])
def test_a_task_that_fits_keeps_its_plain_name(tmp_path, tool):
    pair, beside = TASK_FILES[tool]
    task = filled("m7-long-", 180 - beside - 3, "x") + "-r1"
    want = {"brief": f"{task}-task.md", "report": f"{task}-report.md", "snapshot": f"commitgate-{task}.txt"}[tool]
    assert len(want) == 180 and pair(tmp_path, task)[0].name == want


@pytest.mark.parametrize("n", [20, 250])
@pytest.mark.parametrize("change", ["name", "attempt", "kind"])
def test_each_input_alone_changes_a_team_file_name(n, change):
    first = ("m7-" + "x" * n + "1-r1", "task")
    other = {"name": ("m7-" + "x" * n + "2-r1", "task"), "attempt": ("m7-" + "x" * n + "1-r2", "task"), "kind": (first[0], "report")}[change]
    assert filenames.team_file(*first) != filenames.team_file(*other) and filenames.team_file(*first) == filenames.team_file(*first)


def test_a_long_report_of_another_task_is_the_lanes(tmp_path):
    import reportlint
    subprocess.run(["git", "init", "-q", "-b", "lane", str(tmp_path)], check=True)
    subprocess.run(["git", "-C", str(tmp_path), "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", "x"], check=True)
    (tmp_path / ".team").mkdir()
    for end in "12":
        task = "m7-" + "x" * 250 + end
        (tmp_path / ".team" / filenames.team_file(task + "-r1", "report")).write_text(
            f"Worktree: {tmp_path}, branch lane, tip abc\n# {task} r1: title\nSTATUS: DONE\n")
    reports, branch = reportlint.lane_reports(tmp_path, None, "m7-own r1")
    assert branch == "lane" and sorted(r[0] for r in reports) == ["m7-" + "x" * 250 + f"{end} r1" for end in "12"]


@pytest.mark.parametrize("state, words", [("no heading", "no heading that makes it"), ("another task's heading", "no heading that makes it"),
                                          ("unreadable", "cannot be read")])
def test_a_cut_report_without_its_task_is_named_and_not_guessed(tmp_path, capsys, state, words):
    import reportlint
    subprocess.run(["git", "init", "-q", "-b", "lane", str(tmp_path)], check=True)
    (tmp_path / ".team").mkdir()
    path = tmp_path / ".team" / filenames.team_file("m7-" + "x" * 250 + "-r1", "report")
    if state == "unreadable":
        path.mkdir()                    # read_text raises, for any user
    else:
        path.write_text(f"Worktree: {tmp_path}, branch lane, tip abc\n" + ("# m7-other r1: title\n" if "another" in state else ""))
    assert reportlint.lane_reports(tmp_path, None, "m7-own r1")[0] == []
    err = capsys.readouterr().err
    assert str(path) in err and words in err


BUILT = re.compile(r"""\}[-\w]*-(?:review-task|task|report|review)\.md""")


def unshared_names(text):
    """Lines that build a task's `.team/` file name themselves; a line of messages about `m7-<name>` is none."""
    return [line.strip() for line in text.splitlines() if BUILT.search(line) and not line.lstrip().startswith("#")]


def test_no_tool_builds_a_team_file_name_itself():
    assert unshared_names('p = team / f"{stem}-task.md"') and unshared_names('p = team / f"m7-{name}-r1-review-task.md"')
    found = {str(p.relative_to(ROOT)): lines for p in sorted((ROOT / "tools").rglob("*.py"))
             if (lines := unshared_names(p.read_text(errors="replace")))}
    assert found == {}


def test_the_shell_callers_check():
    tool = [sys.executable, str(ROOT / "tools/filenames.py")]
    assert subprocess.run([*tool, "check", "m7-x-r1-review-task.md", "x" * 180]).returncode == 0
    for args, words in ((["check", "ok", "é" * 91], "182 bytes"), (["check"], "usage"), (["cut", "x"], "usage"), ([], "usage")):
        r = subprocess.run([*tool, *args], capture_output=True, text=True)
        assert r.returncode == 2 and words in r.stderr


# --- refusal at submit ------------------------------------------------------------------------------------------------------

def test_the_limit_leaves_room_for_the_temporary_name():
    filenames.check("/x/" + "n" * 180)
    with pytest.raises(filenames.NameTooLong, match="input name of 246 bytes, over the 180 byte limit"):
        filenames.check("/x/" + LONG + "/y")


@pytest.mark.parametrize("argv", [["mjs", "run", "--input", "/x/" + LONG, "--", "true"], ["mjs", "run", "--input=/x/" + LONG]])
def test_check_inputs_reads_both_option_forms(argv):
    with pytest.raises(filenames.NameTooLong):
        filenames.check_inputs(argv)


def test_check_inputs_reads_options_only_and_every_name_of_a_folder(tmp_path):
    filenames.check_inputs(["mjs", "run", "--input", str(tmp_path), "--", "x", "--input", "/x/" + LONG])
    (tmp_path / "sub").mkdir()
    (tmp_path / "sub" / LONG).write_text("")
    with pytest.raises(filenames.NameTooLong):
        filenames.check_inputs(["mjs", "run", "--input", str(tmp_path), "--", "true"])
    with pytest.raises(ValueError, match="without a path"):
        filenames.check_inputs(["mjs", "run", "--input"])


def test_an_unreadable_folder_is_an_error(monkeypatch, tmp_path):
    def walk(_path, onerror):
        onerror(PermissionError("no"))
        return []
    monkeypatch.setattr(filenames.os, "walk", walk)
    with pytest.raises(PermissionError):
        filenames.check_inputs(["mjs", "run", "--input", str(tmp_path)])


@pytest.fixture
def no_child(monkeypatch):
    def refuse(*args, **_kw):
        raise AssertionError(f"submitted: {args}")
    monkeypatch.setattr(subprocess, "run", refuse)


def test_run_submits_nothing_and_says_why(no_child, capsys):
    assert mjs_run.timed_submit(["mjs", "run", "-d", "--input", "/x/" + LONG, "--", "true"], True) == (2, "", False)
    err = capsys.readouterr().err
    assert "input name of 246 bytes" in err and "nothing submitted" in err


@pytest.mark.parametrize("job, inputs", [({"files": ["/w/.team/" + LONG]}, []), ({}, [Path("/w/.team") / LONG])])
def test_the_report_lint_job_refuses_a_long_team_file(monkeypatch, tmp_path, job, inputs):
    monkeypatch.setattr(reportlint_job, "STAGE_ROOT", tmp_path / "stage")
    with pytest.raises(reportlint_job.Refused, match="246 bytes"):
        reportlint_job.stage(job, inputs, "k")
    assert not (tmp_path / "stage").exists()


def test_a_windows_step_refuses_a_long_input(monkeypatch, no_child, tmp_path):
    monkeypatch.setenv("MML_TMPDIR", str(tmp_path / "tmp"))
    source = tmp_path / LONG
    source.write_text("")
    with pytest.raises(mjs_win.SetupError, match="246 bytes"):
        mjs_win.step("x", r"C:\MML1\mml-x", ["ver"], inputs={"in.txt": source})


@pytest.mark.parametrize("n", [180, 181, 255, 256])
@pytest.mark.parametrize("prefix", ["x", "é"])
def test_byte_boundary_before_submit(n, prefix, no_child, capsys, monkeypatch):
    name = prefix + "x" * (n - len(prefix.encode()) - 4) + ".txt"
    original = name[:-4]
    capped = filenames.cap(original, ".txt")
    assert len(capped.encode()) <= 180 and (capped == name) == (n == 180)
    if n == 180:
        filenames.check(name)
        return
    assert mjs_run.timed_submit(["mjs", "run", "--input", name], True) == (2, "", False)
    assert name in capsys.readouterr().err
    with pytest.raises(reportlint_job.Refused) as exc:
        reportlint_job.stage({"aliases": {name: "short.txt"}}, [], "key")
    assert name in str(exc.value)
    with pytest.raises(filenames.NameTooLong) as exc:
        mjs_run.verdicts.named_reviews(f'- review: "{name}"')
    assert name in str(exc.value)


@pytest.mark.parametrize("ending", list("=/'()!<>-"))
def test_trigraph_before_tokenization(ending):
    import renamescope
    with pytest.raises(renamescope.Unread, match="trigraph"):
        list(renamescope.c_tokens("/* ??" + ending + " */ int value;"))
    assert list(renamescope.c_tokens("/* ??x */ int value;"))


def test_original_label_survives_lossy_display(tmp_path):
    labels = ["a_b", "a-b", "a.b", "é", "中", "pytest a/test_x.py", "pytest b/test_x.py", "a/tests/test_x.py", "b/tests/test_x.py",
              "pytest " + "a" * 255 + ".py", "pytest " + "a" * 255 + "b.py"]
    paths = set()
    for label in labels:
        path = checksummary.record_path(tmp_path, LONG_TASK, label, "base")
        assert path == checksummary.record_path(tmp_path, LONG_TASK, label, "base")
        assert len(path.name.encode()) <= 180 and path not in paths
        paths.add(path)
        assert checksummary.write_record(tmp_path, LONG_TASK, label, {"state": "done", "exit": 0, "id": "j"},
                                         "ok", "a" * 40, "job", label="base") == 0
        assert checksummary.read_header(path.read_text())[0]["input"] == label
    assert set(checksummary.retained_files(tmp_path, LONG_TASK)) == paths


def test_previous_key_and_snapshot_remain_readable(tmp_path):
    team = tmp_path / ".team"
    team.mkdir()
    key = filenames.cap(LONG_TASK, limit=160)
    old = team / filenames.cap(key + "-" + "x" * 120, ".txt", limit=200)
    old.write_text("old")
    assert checksummary.retained_files(tmp_path, LONG_TASK) == [old]
    legacy = team / filenames.cap("commitgate-" + LONG_TASK, ".txt", limit=200)
    legacy.write_text("legacy")
    assert commitgate.default_snapshot(tmp_path, LONG_TASK) == legacy
    current = commitgate.default_snapshot(tmp_path, LONG_TASK, writing=True)
    assert len(current.name.encode()) <= 180
    current.write_text("current")
    assert commitgate.default_snapshot(tmp_path, LONG_TASK) == current and legacy.read_text() == "legacy"


def test_plan_reserves_temporary_suffix(tmp_path):
    import gateplan
    rec = gateplan.new(LONG_TASK, "tip", "1" * 40, "plain", [], "a" * 12)
    path = gateplan.path_for(rec, tmp_path)
    assert len((path.name + ".tmp").encode()) <= 180
    assert path != gateplan.path_for(dict(rec, task=LONG_TASK + "2"), tmp_path)
    gateplan.save(rec, path)
    assert LONG_TASK in path.read_text()


@pytest.mark.parametrize("client", ["reportlint_job", "namepreflight_job", "fnlcensus_job", "portable_pytest"])
def test_nested_input_never_reaches_client(client, tmp_path, no_child):
    import importlib
    target = tmp_path / ("z" * 181)
    target.touch()
    submit = importlib.import_module(client).submit
    if client == "portable_pytest":
        assert submit(["mjs", "run", "--input", str(tmp_path)], tmp_path, "k") == 2
    else:
        with pytest.raises(filenames.NameTooLong) as exc:
            submit(tmp_path, "k", "image", *([] if client == "fnlcensus_job" else ["job"]))
        assert str(target) in str(exc.value)


@pytest.mark.parametrize("check", ["", " ", "x\n# exit: 0", "x\0y", "x\n"])
def test_no_header_injection(check):
    with pytest.raises(ValueError):
        checksummary.output_name("m7-x-r1", check)


def test_verdict_before_portable_preparation(monkeypatch):
    path = "x" * 181
    monkeypatch.setattr(mjs_run.codesnap, "resolve", lambda *_: ("snap", "digest", "split"))
    monkeypatch.setattr(mjs_run, "git", lambda *args: mjs_run.verdicts.LIST if args[0] == "ls-tree"
                        else f'- review: "{path}"')
    opts = ["-c", "1", "-m", "1G", "-t", "1m", "--key", "review-name-test"]
    monkeypatch.setattr(mjs_run, "prep_submit", lambda *a, **kw: pytest.fail("unexpected prep submit"))
    with pytest.raises(filenames.NameTooLong, match=path):
        mjs_run.code_portable_prepare("a" * 40, opts, ["true"], [])


@pytest.mark.parametrize("failure", ["ls-tree", "show", "malformed", "unexpected"])
def test_verdict_lookup_fails_closed(monkeypatch, failure):
    def lookup(*args):
        if args[0] == failure:
            raise subprocess.CalledProcessError(1, args)
        if args[0] == "ls-tree":
            return "wrong" if failure == "unexpected" else mjs_run.verdicts.LIST
        return "broken yaml"
    monkeypatch.setattr(mjs_run, "git", lookup)
    with pytest.raises(ValueError, match="lint_accepted.yaml"):
        mjs_run.check_review_names("b" * 40)


def test_verdict_lookup_uses_submitted_revision(monkeypatch):
    sha = "c" * 40
    listing = mjs_run.verdicts.LIST
    calls = []
    def lookup(*args):
        calls.append(args)
        return listing if args[0] == "ls-tree" else '- review: "ok"'
    monkeypatch.setattr(mjs_run, "git", lookup)
    mjs_run.check_review_names(sha)
    assert calls == [("ls-tree", "--name-only", sha, "--", listing), ("show", sha + ":" + listing)]


@pytest.mark.parametrize("alias,canonical", checksummary.CHECK_ALIASES.items())
@pytest.mark.parametrize("reverse", [False, True])
def test_latest_alias_verdict(tmp_path, monkeypatch, capsys, alias, canonical, reverse):
    # Isolate exactly one requirement, including retired farm spellings.
    monkeypatch.setattr(checksummary, "brief_required", lambda _: [(canonical, canonical)])
    monkeypatch.setattr(checksummary, "git", lambda *_: "a" * 40)
    monkeypatch.setattr(checksummary, "is_ancestor", lambda *_: True)
    brief = tmp_path / "brief.md"
    brief.touch()
    task = "m7-x-r1"
    names = (canonical, alias) if reverse else (alias, canonical)
    for status, name in enumerate(names):
        job = {"state": "failed" if status else "done", "exit": status, "id": str(status)}
        assert checksummary.write_record(tmp_path, task, name, job, "probe", "a" * 40, "job") == status
        path, = (tmp_path / ".team").iterdir()
        fields, _ = checksummary.read_header(path.read_text())
        assert (fields["input"], fields["check"], fields["exit"]) == (name, canonical, str(status))
        assert checksummary.main(["summary", "--task", task, "--tree", str(tmp_path), "--brief", str(brief)]) == status
        assert f"1 output(s) read; {status} failed" in capsys.readouterr().out


@pytest.mark.parametrize("version", ["current", "previous", "cut", "uncut"])
def test_long_task_readers(tmp_path, version, capsys):
    import namepreflight
    team = tmp_path / ".team"
    team.mkdir()
    report = team / "report.md"
    report.write_text("- formlint: 0 findings\n")
    if version == "cut":
        path = write_old(tmp_path, LONG_TASK, "formlint")
    else:
        key = {"current": filenames.cap(LONG_TASK, limit=136), "previous": filenames.cap(LONG_TASK, limit=160),
               "uncut": LONG_TASK}[version]
        path = team / (key + "-formlint.txt")
        path.write_text("formlint: 0 functions in the range: clean\n")
    task = "mml-" + LONG_TASK
    assert not namepreflight.unmeasured_lint_lines(report, task, tmp_path)
    args = ["summary", "--tree", str(tmp_path), "--report", str(report), "--task", task]
    assert checksummary.main(args) == 0
    result = capsys.readouterr().out
    assert path.name in result and "another task" not in result
    path.rename(team / "other-formlint.txt")
    assert namepreflight.unmeasured_lint_lines(report, task, tmp_path)[0][0] == "W1"
    report.write_text(".team/other-formlint.txt\n")
    assert checksummary.main(args) == 0
    assert "another task's output" in capsys.readouterr().out


def test_lint_header_overrides_filename(tmp_path):
    import namepreflight
    team = tmp_path / ".team"
    team.mkdir()
    report = team / "report.md"
    report.write_text("- formlint: 0 findings\n")
    path = checksummary.record_path(tmp_path, LONG_TASK, "formlint")
    path.write_text(f"{checksummary.HEADER}\n# check: devicelint\n{checksummary.HEADER_END}\n")
    warns = namepreflight.unmeasured_lint_lines(report, LONG_TASK, tmp_path)
    assert "cites formlint as passing with no retained output" in warns[0][1]


@pytest.mark.parametrize("bad", ["", " pc-check", "pc-check ", "a\nb", "x\0y"])
def test_invalid_check_before_child(tmp_path, bad, monkeypatch, capsys):
    monkeypatch.setattr(subprocess, "run", lambda *a, **kw: pytest.fail("child started"))
    args = ["--tree", str(tmp_path), "--task", "m7-x-r1", "--check", bad]
    assert checksummary.main(["run", *args, "--", "true"]) == 2
    assert "command not started" in capsys.readouterr().err
    assert checksummary.main(["record", *args, "--mjs-job", "probe"]) == 2
    assert "nothing recorded" in capsys.readouterr().err
    assert not (tmp_path / ".team").exists()


PAIRS = [
    ("tools/formlint.py", "formlint", "formlint", 1),
    ("tests/test_x.py", "pytest test_x", "pytest test_x", 1),
    ("pytest tests/test_x.py", "tests/test_x.py", "pytest test_x", 1),
    ("a/tests/test_x.py", "b/tests/test_x.py", "pytest test_x", 2),
]
TIP = "a" * 40


def summary_args(tree, monkeypatch, kind):
    monkeypatch.setattr(checksummary, "brief_required", lambda _: [(kind, kind)])
    monkeypatch.setattr(checksummary, "git", lambda _, *args: TIP if args[-1] == "HEAD" else "" if args[0] == "status" else None)
    monkeypatch.setattr(checksummary, "is_ancestor", lambda *_: True)
    brief = tree / "brief.md"
    brief.touch()
    return ["summary", "--tree", str(tree), "--task", "m7-x-r1", "--brief", str(brief)]


def historical(tree, index, kind, name, status, rev=TIP, label="tip"):
    # Reverse lexical order. No writer or filename helper participates.
    team = tree / ".team"
    team.mkdir(exist_ok=True)
    path = team / f"m7-x-r1-{999-index}.txt"
    path.write_text(f"# checksummary: record v1\n# check: {kind}\n# input: {name}\n"
                    f"# label: {label}\n# rev: {rev}\n# exit: {status}\n# ---\nprobe\n")
    os.utime(path, (100 + index, 100 + index))
    return path


@pytest.mark.parametrize("left,right,kind,count", PAIRS)
@pytest.mark.parametrize("reverse", [False, True])
@pytest.mark.parametrize("legacy", [False, True])
def test_path_pairs(tmp_path, monkeypatch, capsys, left, right, kind, count, reverse, legacy):
    args = summary_args(tmp_path, monkeypatch, kind)
    for status, name in enumerate((right, left) if reverse else (left, right)):
        if legacy:
            historical(tmp_path, status, kind, name, status)
        else:
            job = {"state": "failed" if status else "done", "exit": status, "id": str(status)}
            assert checksummary.write_record(tmp_path, "m7-x-r1", name, job, "probe", TIP, "job") == status
    assert checksummary.main(args) == 1
    assert f"{2 if legacy else count} output(s) read; 1 failed" in capsys.readouterr().out


def test_random_histories(tmp_path, monkeypatch, capsys):
    rng = random.Random(20261222)
    names = ["pytest test_x", "tests/test_x.py", "pytest tests/test_x.py", "a/tests/test_x.py", "b/tests/test_x.py"]
    for trial in range(300):
        tree = tmp_path / str(trial)
        tree.mkdir()
        args = summary_args(tree, monkeypatch, "pytest test_x")
        history = [(rng.choice(names), rng.randrange(2)) for _ in range(rng.randint(1, 18))]
        for i, (name, status) in enumerate(history):
            historical(tree, i, "pytest test_x", name, status)
        # Independent oracle: replay writes in generation order. A red file of that name in any folder fails; a pass needs a
        # green run of tests/test_x.py itself, not only of another folder's.
        last = dict(history)
        expected = int(any(last.values()))
        assert checksummary.main(args) == int(expected or not {*names[:3]} & {*last}), (trial, history)
        assert f"; {expected} failed" in capsys.readouterr().out, (trial, history)


def test_revision_and_order(tmp_path, monkeypatch, capsys):
    args = summary_args(tmp_path, monkeypatch, "formlint")
    first = historical(tmp_path, 0, "formlint", "formlint", 1)
    historical(tmp_path, 1, "formlint", "formlint", 0, rev="b" * 40)
    historical(tmp_path, 2, "formlint", "formlint", 0, label="base")
    assert checksummary.main(args) == 1
    assert "; 1 failed" in capsys.readouterr().out
    historical(tmp_path, 3, "formlint", "formlint", 0)
    assert checksummary.main(args) == 0
    os.utime(first, (103, 103))
    assert checksummary.main(args) == 1
    first.write_text(first.read_text().replace("# exit: 1", "# exit: ?"))
    assert checksummary.main(args) == 1
    assert "GAP" in capsys.readouterr().out
    first.write_text(first.read_text().split("# ---")[0])
    assert checksummary.main(args) == 1
    assert "incomplete record" in capsys.readouterr().err


@pytest.mark.parametrize("lint,suffix", [("fakematch", " --check"), ("claimslint", "-range")])
def test_lint_suffix(tmp_path, lint, suffix):
    import namepreflight
    report = tmp_path / ".team/report.md"
    path = historical(tmp_path, 0, lint + suffix, lint, 0)
    report.write_text(f"- {lint}: 0 findings\n")
    assert not namepreflight.unmeasured_lint_lines(report, "m7-x-r1", tmp_path)
    path.write_text(path.read_text().replace(lint + suffix, lint + "x" + suffix))
    assert namepreflight.unmeasured_lint_lines(report, "m7-x-r1", tmp_path)[0][0] == "W1"


@pytest.mark.parametrize("rev,label", [("", "tip"), ("HEAD", "tip"), (TIP, "unknown")])
def test_inconclusive_record(tmp_path, monkeypatch, capsys, rev, label):
    args = summary_args(tmp_path, monkeypatch, "formlint")
    historical(tmp_path, 0, "formlint", "formlint", 0)
    historical(tmp_path, 1, "formlint", "tools/formlint.py", 1, rev, label)
    assert checksummary.main(args) == 1
    assert "GAP" in capsys.readouterr().out


def test_summary_missing_inputs(tmp_path, monkeypatch, capsys):
    args = summary_args(tmp_path, monkeypatch, "formlint")
    historical(tmp_path, 0, "formlint", "formlint", 0)
    assert checksummary.main(args + ["--range", "missing..unknown"]) == 1
    assert "GAP" in capsys.readouterr().out
    assert checksummary.main(args + ["--report", str(tmp_path / "gone")]) == 1
    assert "missing requested" in capsys.readouterr().err
    monkeypatch.setattr(checksummary, "retained_files", lambda *_: [tmp_path / "vanished"])
    assert checksummary.main(args) == 1
    assert "GAP" in capsys.readouterr().err


def _stub_record_env(monkeypatch, jobs, logs, rev=TIP):
    monkeypatch.setattr(checksummary, "mjs_job", lambda jid: jobs.get(jid))
    monkeypatch.setattr(checksummary, "mjs_out", lambda *args: logs.get(args[1]) if args[:1] == ("logs",) else None)
    monkeypatch.setattr(checksummary, "git", lambda _, *args: rev if args[-1] in ("HEAD", f"{rev}^{{commit}}") else None)
    monkeypatch.setattr(checksummary, "is_ancestor", lambda *_: True)


def test_record_keeps_later_job_and_orders_by_job_id(tmp_path, monkeypatch, capsys):
    jobs = {
        "261222-120000-aaaaaa": {"id": "261222-120000-aaaaaa", "state": "failed", "exit": 1, "cmd": "formlint"},
        "261222-110000-bbbbbb": {"id": "261222-110000-bbbbbb", "state": "done", "exit": 0, "cmd": "formlint"},
        "261222-120000-cccccc": {"id": "261222-120000-cccccc", "state": "done", "exit": 0, "cmd": "formlint"},
        "261222-130000-dddddd": {"id": "261222-130000-dddddd", "state": "done", "exit": 0, "cmd": "formlint"},
    }
    logs = {jid: f"mjs-entry: rev={TIP}\nformlint: 0 functions in the range: clean\n" for jid in jobs}
    args = summary_args(tmp_path, monkeypatch, "formlint")
    _stub_record_env(monkeypatch, jobs, logs)
    # Probe 1a: same name, later red recorded first, then older green refused.
    assert checksummary.main(["record", "--tree", str(tmp_path), "--task", "m7-x-r1", "--check", "formlint",
                              "--mjs-job", "261222-120000-aaaaaa"]) == 1
    assert checksummary.main(["record", "--tree", str(tmp_path), "--task", "m7-x-r1", "--check", "formlint",
                              "--mjs-job", "261222-110000-bbbbbb"]) == 2
    assert "is later than 261222-110000-bbbbbb" in capsys.readouterr().err
    assert checksummary.main(args) == 1
    assert "1 output(s) read; 1 failed" in capsys.readouterr().out
    # Same-second tie where existing record failed is also kept.
    assert checksummary.main(["record", "--tree", str(tmp_path), "--task", "m7-x-r1", "--check", "formlint",
                              "--mjs-job", "261222-120000-cccccc"]) == 2
    assert "shares submit second" in capsys.readouterr().err
    # Strictly later job replaces the older red.
    assert checksummary.main(["record", "--tree", str(tmp_path), "--task", "m7-x-r1", "--check", "formlint",
                              "--mjs-job", "261222-130000-dddddd"]) == 0
    assert checksummary.main(args) == 0
    assert "1 output(s) read; 0 failed" in capsys.readouterr().out


def test_latest_verdict_orders_mjs_jobs_over_mtime(tmp_path, monkeypatch, capsys):
    jobs = {
        "261222-120000-aaaaaa": {"id": "261222-120000-aaaaaa", "state": "failed", "exit": 1, "cmd": "formlint"},
        "261222-110000-bbbbbb": {"id": "261222-110000-bbbbbb", "state": "done", "exit": 0, "cmd": "formlint"},
        "261222-120000-cccccc": {"id": "261222-120000-cccccc", "state": "done", "exit": 0, "cmd": "formlint"},
    }
    logs = {jid: f"mjs-entry: rev={TIP}\nformlint: 0 functions in the range: clean\n" for jid in jobs}
    args = summary_args(tmp_path, monkeypatch, "formlint")
    _stub_record_env(monkeypatch, jobs, logs)
    # Probe 1b: red with --label tip (older mtime), green unlabeled (newer mtime) -> later job ID wins (red).
    assert checksummary.main(["record", "--tree", str(tmp_path), "--task", "m7-x-r1", "--check", "formlint",
                              "--label", "tip", "--mjs-job", "261222-120000-aaaaaa"]) == 1
    assert checksummary.main(["record", "--tree", str(tmp_path), "--task", "m7-x-r1", "--check", "formlint",
                              "--mjs-job", "261222-110000-bbbbbb"]) == 0
    tip_path = checksummary.record_path(tmp_path, "m7-x-r1", "formlint", "tip")
    plain_path = checksummary.record_path(tmp_path, "m7-x-r1", "formlint")
    os.utime(tip_path, (100, 100))
    os.utime(plain_path, (200, 200))
    assert checksummary.main(args) == 1
    assert "2 output(s) read; 1 failed" in capsys.readouterr().out
    # Same submit second in two files: tie keeps both so red still fails even with older mtime.
    assert checksummary.main(["record", "--tree", str(tmp_path), "--task", "m7-x-r1", "--check", "formlint",
                              "--mjs-job", "261222-120000-cccccc"]) == 0
    os.utime(plain_path, (300, 300))
    assert checksummary.main(args) == 1
    assert "2 output(s) read; 1 failed" in capsys.readouterr().out


def test_record_fails_closed_on_ancestry_error(tmp_path, monkeypatch, capsys):
    import gitrec
    other_rev = "b" * 40
    jobs = {"261222-120000-aaaaaa": {"id": "261222-120000-aaaaaa", "state": "done", "exit": 0, "cmd": "formlint"}}
    logs = {"261222-120000-aaaaaa": f"mjs-entry: rev={TIP}\nformlint: 0 functions in the range: clean\n"}
    _stub_record_env(monkeypatch, jobs, logs)
    monkeypatch.setattr(checksummary, "resolve", lambda _, r: r)
    existing = checksummary.record_path(tmp_path, "m7-x-r1", "formlint")
    existing.parent.mkdir(exist_ok=True)
    existing.write_text(f"# checksummary: record v1\n# check: formlint\n# rev: {other_rev}\n# exit: 1\n# ---\nfail\n")
    def boom(*_a, **_kw):
        raise gitrec.GitRecordError("git failed")
    monkeypatch.setattr(gitrec, "is_ancestor", boom)
    assert checksummary.main(["record", "--tree", str(tmp_path), "--task", "m7-x-r1", "--check", "formlint",
                              "--mjs-job", "261222-120000-aaaaaa"]) == 2
    assert "GAP: kept" in capsys.readouterr().err
    assert "# exit: 1" in existing.read_text()


def test_run_without_check_keeps_test_directory(tmp_path, monkeypatch, capsys):
    args = summary_args(tmp_path, monkeypatch, "pytest test_x")
    def fake_run(cmd, **_kw):
        rc = 1 if any("a/tests/" in w for w in cmd) else 0
        out = b"1 failed\n" if rc else b"1 passed\n"
        return subprocess.CompletedProcess(cmd, rc, out)
    monkeypatch.setattr(checksummary.subprocess, "run", fake_run)
    # Probe 2a: run without --check on a/tests/test_x.py (red), then b/tests/test_x.py (green).
    assert checksummary.main(["run", "--tree", str(tmp_path), "--task", "m7-x-r1", "--", "pytest", "a/tests/test_x.py"]) == 1
    assert checksummary.main(["run", "--tree", str(tmp_path), "--task", "m7-x-r1", "--", "pytest", "b/tests/test_x.py"]) == 0
    files = checksummary.retained_files(tmp_path, "m7-x-r1")
    assert len(files) == 2
    inputs = {checksummary.read_header(p.read_text())[0]["input"] for p in files}
    assert inputs == {"pytest a/tests/test_x.py", "pytest b/tests/test_x.py"}
    assert checksummary.main(args) == 1
    assert "2 output(s) read; 1 failed" in capsys.readouterr().out


@pytest.mark.parametrize("selection", [
    "-k one",
    "-k=one",
    "-m fast",
    "-m=fast",
    "--deselect tests/test_x.py::test_a",
    "--deselect=tests/test_x.py::test_a",
])
def test_pytest_selection_identity_and_no_full_coverage(tmp_path, monkeypatch, capsys, selection):
    args = summary_args(tmp_path, monkeypatch, "pytest test_x")
    full_check = "pytest tests/test_x.py"
    part_check = f"pytest tests/test_x.py {selection}"
    # Probe 2b: full red, then selected green -> two files, red stays failed.
    assert checksummary.write_record(tmp_path, "m7-x-r1", full_check, {"state": "failed", "exit": 1, "id": "0"},
                                     "1 failed\n", TIP, "job") == 1
    assert checksummary.write_record(tmp_path, "m7-x-r1", part_check, {"state": "done", "exit": 0, "id": "1"},
                                     "1 passed\n", TIP, "job") == 0
    assert len(checksummary.retained_files(tmp_path, "m7-x-r1")) == 2
    assert checksummary.main(args) == 1
    assert "2 output(s) read; 1 failed" in capsys.readouterr().out
    # Partial run alone never answers for the full check.
    checksummary.record_path(tmp_path, "m7-x-r1", full_check).unlink()
    assert checksummary.main(args) == 1
    out = capsys.readouterr().out
    assert "MISSING" in out and "1 missing" in out


def test_python_m_pytest_keeps_marker_selection():
    assert checksummary.kind_of_command("python3 -m pytest tests/test_x.py -m slow") == "pytest test_x -m slow"
    assert checksummary.kind_of_command("python3 -m pytest tests/test_x.py") == "pytest test_x"
    assert checksummary.covers("pytest test_x", "pytest test_x -m slow") is False
    assert checksummary.covers("pytest test_x -m slow", "pytest test_x -m slow") is True
    assert checksummary.covers("pytest test_x", "pytest test_x::test_one") is False


def test_empty_and_unrecognized_retained_files(tmp_path, monkeypatch, capsys):
    args = summary_args(tmp_path, monkeypatch, "formlint")
    historical(tmp_path, 0, "formlint", "formlint", 0)
    # Probe 3: empty retained file beside green record is a GAP and exits 1.
    empty = tmp_path / ".team" / "m7-x-r1-zz.txt"
    empty.write_text("")
    assert checksummary.main(args) == 1
    out = capsys.readouterr().out
    assert "GAP: empty retained file" in out and "m7-x-r1-zz.txt" in out
    # Unknown record format version is also a GAP and exits 1.
    empty.write_text("# checksummary: record v99\n# check: formlint\n# ---\n")
    assert checksummary.main(args) == 1
    out = capsys.readouterr().out
    assert "GAP: unknown record format" in out and "m7-x-r1-zz.txt" in out
    # Other non-empty unrecognized retained file prints a note (never silence).
    empty.write_text("plain scratch log without a known summary line\n")
    assert checksummary.main(args) == 0
    out = capsys.readouterr().out
    assert "note: unrecognized retained file" in out and "m7-x-r1-zz.txt" in out


def test_summary_wording_inconclusive(tmp_path, monkeypatch, capsys):
    args = summary_args(tmp_path, monkeypatch, "formlint")
    historical(tmp_path, 0, "formlint", "formlint", 0, rev="b" * 40)
    assert checksummary.main(args) == 1
    out = capsys.readouterr().out
    assert "1 inconclusive" in out and "with no recorded exit status" not in out


# --- the pytest argument table (m7-evidnamep3afix1). Expected scopes are written here by hand from `pytest --help`, never taken
# from pytestargs.OPTIONS.
FULL = "pytest tests/test_x.py"
SAME_ARGS = ["-q", "-qq", "-v", "-vv", "-s", "-l", "--quiet", "--verbose", "--tb=short", "--tb short", "-n 4", "-n4", "-n=4", "-n auto",
             "--numprocesses=4", "--dist loadgroup", "-p no:cacheprovider", "-pno:cacheprovider", "-p no:xdist",
             "--basetemp=/x/tests/test_y.py", "--basetemp /x/tests/test_y.py", "--durations=5", "--durations 0", "-rs", "-r s", "-ra",
             "--junitxml=a/tests/test_y.py", "--junitxml a/tests/test_y.py", "--color=no", "--no-header", "-qsv", "-qn4", "-qn 4",
             "-x", "--exitfirst", "--maxfail=1", "--maxfail 2", "-qx", "-xq", "--ff", "--failed-first", "--nf", "--cache-clear"]
PARTS = {"--lf": "--lf", "--last-failed": "--lf", "-k one": "-k one", "-k=one": "-k one", "-kone": "-k one", "-qk one": "-k one",
         "-xkone": "-k one", "-k 'a or b'": "-k 'a or b'", "-k tests/test_y.py": "-k tests/test_y.py", "-m fast": "-m fast",
         "-m=fast": "-m fast", "--deselect tests/test_x.py::a": "--deselect tests/test_x.py::a",
         "--deselect=tests/test_x.py::a": "--deselect tests/test_x.py::a", "--ignore tests/test_y.py": "--ignore tests/test_y.py",
         "--ignore=a": "--ignore a", "--ignore-glob='a*'": "--ignore-glob 'a*'", "--sw": "--sw", "--stepwise": "--sw",
         "--sw-skip": "--sw-skip", "--lfnf=none": "--lfnf none", "--last-failed-no-failures all": "--lfnf all",
         "--ff --lf": "--lf", "--lf --cache-clear": "--lf"}
UNKNOWN = {"--frobnicate": "--frobnicate", "--frobnicate=1": "--frobnicate=1", "-Z": "-Z", "-qZ": "-qZ", "-o addopts=--lf": "-o",
           "--override-ini=addopts=--lf": "--override-ini=addopts=--lf", "-c other.ini": "-c", "--rootdir=a": "--rootdir=a",
           "-p other": "-p other", "-p no:python": "-p no:python", "-W error": "-W", "--collect-only": "--collect-only", "--co": "--co",
           "--pyargs": "--pyargs", "--runxfail": "--runxfail", "--setup-only": "--setup-only", "--lf=1": "--lf=1", "-q=1": "-q=1",
           "-k": "-k", "-k -x": "-k", "--tb": "--tb", "--tb --lf": "--tb", "--maxfail=one": "--maxfail=one", "-n many": "-n many",
           "--dist=each": "--dist=each", "--durations=x": "--durations=x", "--": "--", "@args.txt": "@args.txt", "--last": "--last",
           "a/tests::t": "a/tests::t", "tests/test_x.py::": "tests/test_x.py::", "''": "", "--tb -x @f": "@f", "env:x": "env:x", "twice:-q": "twice:-q"}


@pytest.mark.parametrize("arg", SAME_ARGS)
def test_arguments_that_change_nothing(arg):
    for text in (f"{FULL} {arg}", f"pytest {arg} tests/test_x.py", f"python3 -m pytest {arg} tests/test_x.py"):
        assert checksummary.check_name(text) == "pytest test_x"
        assert checksummary.output_name("m7-x-r1", text) == checksummary.output_name("m7-x-r1", FULL)
        assert checksummary.covers("pytest test_x", text) and not pytestargs.scope_of(text).gaps


@pytest.mark.parametrize("arg,kept", PARTS.items())
def test_a_selection_is_kept_everywhere(arg, kept):
    text = f"{FULL} {arg}"
    name = checksummary.check_name(text)
    assert name == f"pytest test_x {kept}" and checksummary.check_name(name) == name
    assert checksummary.output_name("m7-x-r1", text) != checksummary.output_name("m7-x-r1", FULL)
    assert not checksummary.covers("pytest test_x", text) and checksummary.covers(text, text)
    assert checksummary.covers(text, FULL)                   # the full run ran the part too
    assert checksummary.covers("pytest test_y", f"{text} tests/test_y.py") is False


@pytest.mark.parametrize("arg,word", UNKNOWN.items())
def test_an_unknown_word_is_named_and_answers_nothing(tmp_path, monkeypatch, capsys, arg, word):
    text = f"{FULL} {arg}"
    assert word in [w.removesuffix("=") for w, _why in pytestargs.scope_of(text).gaps]
    name = checksummary.check_name(text)
    assert pytestargs.scope_of(name).gaps and checksummary.check_name(name) == name          # still unknown when read again
    assert not checksummary.covers("pytest test_x", text) and not checksummary.covers(text, FULL) and not checksummary.covers(text, text)
    assert checksummary.output_name("m7-x-r1", text) != checksummary.output_name("m7-x-r1", FULL)
    monkeypatch.setattr(checksummary.subprocess, "run", lambda *a, **kw: pytest.fail("child started"))
    for argv in (["--", *checksummary.shlex.split(text)], ["--check", FULL, "--", *checksummary.shlex.split(text)], ["--check", text, "--", "true"]):
        assert checksummary.main(["run", "--tree", str(tmp_path), "--task", "m7-x-r1", *argv]) == 2
        err = capsys.readouterr().err
        assert "GAP" in err and word in err and "not started" in err
    monkeypatch.setattr(checksummary, "git", lambda *_: TIP)        # the writer reads HEAD before it refuses
    job = {"state": "done", "exit": 0, "id": "1"}
    assert checksummary.write_record(tmp_path, "m7-x-r1", text, job, "1 passed", TIP, "job") == 2
    assert checksummary.write_record(tmp_path, "m7-x-r1", FULL, {**job, "cmd": text}, "1 passed", TIP, "job") == 2
    assert "GAP" in capsys.readouterr().err and not (tmp_path / ".team").exists()


@pytest.mark.parametrize("arg", ["--lf", "-k one", "-m fast", "--deselect=tests/test_x.py::a", "--ignore=tests/test_x.py", "--sw", "NODE", "PARAM"])
@pytest.mark.parametrize("partial_last", [False, True])
@pytest.mark.parametrize("how", ["run", "record", "summary only"])
def test_a_partial_green_never_answers_a_full_red(tmp_path, monkeypatch, capsys, arg, partial_last, how):
    args = summary_args(tmp_path, monkeypatch, "pytest test_x")
    part = {"NODE": FULL + "::test_one", "PARAM": FULL + "::test_one[a-1]"}.get(arg, f"{FULL} {arg}")
    child = lambda cmd, **_kw: subprocess.CompletedProcess(cmd, int(cmd == FULL.split()), b"1 passed\n")
    for i, text in enumerate([FULL, part] if partial_last else [part, FULL]):
        red = int(text == FULL)
        if how == "run":
            with monkeypatch.context() as m:
                m.setattr(checksummary.subprocess, "run", child)
                assert checksummary.main(["run", "--tree", str(tmp_path), "--task", "m7-x-r1", "--", *checksummary.shlex.split(text)]) == red
        elif how == "record":
            job = {"state": "failed" if red else "done", "exit": red, "id": f"261222-12000{i}-aaaaaa", "cmd": text}
            assert checksummary.write_record(tmp_path, "m7-x-r1", text, job, "1 passed", TIP, "job") == red
        else:
            historical(tmp_path, i, checksummary.check_name(text), text, red)
    assert checksummary.main(args) == 1
    assert "2 output(s) read; 1 failed" in capsys.readouterr().out
    for p in checksummary.retained_files(tmp_path, "m7-x-r1"):          # the part alone: the full check is missing, not green
        if "# exit: 1" in p.read_text():
            p.unlink()
    assert checksummary.main(args) == 1 and "1 missing" in capsys.readouterr().out


@pytest.mark.parametrize("flag", ["-x", "--maxfail=1", "--ff"])
@pytest.mark.parametrize("green_last", [False, True])
def test_a_run_that_may_stop_early(tmp_path, monkeypatch, capsys, flag, green_last):
    """A green one is the full run and replaces an earlier red; a red one is red for each file it names, never a pass of one."""
    args = summary_args(tmp_path, monkeypatch, "pytest test_y")
    for i in range(2):
        red = int(bool(i) != green_last)
        job = {"state": "failed" if red else "done", "exit": red, "id": f"261222-12000{i}-aaaaaa"}
        assert checksummary.write_record(tmp_path, "m7-x-r1", f"pytest tests/test_x.py tests/test_y.py {flag}", job, "1 passed", TIP, "job") == red
    capsys.readouterr()                                              # the writer's own lines
    assert checksummary.main(args) == int(not green_last)
    out = capsys.readouterr().out
    assert f"1 output(s) read; {int(not green_last)} failed" in out
    assert ("it stops at a failure" in out) == (not green_last and flag != "--ff")


def test_folders_and_nodes_are_targets(tmp_path):
    names = ["pytest a/tests", "pytest b/tests", "pytest", "pytest .", FULL, f"{FULL}::t", f"{FULL}::t[1]", f"{FULL}::t[2]",
             "pytest ./test_x", f"{FULL} a/tests"]
    assert len({checksummary.output_name("m7-x-r1", n) for n in names}) == len(names)
    for i, one in enumerate(names):
        for j, two in enumerate(names):
            ran = i == j or (one, two) in [(FULL, names[9]), ("pytest a/tests", names[9]), *((f"{FULL}::{t}", full) for t in ("t", "t[1]", "t[2]")
                                                                                             for full in (FULL, names[9]))]
            assert checksummary.covers(one, two) == ran, (one, two)
    assert checksummary.check_name("pytest a/tests/ ./b/../b/tests") == "pytest a/tests b/tests"


def test_green_run_of_another_folder_is_no_pass(tmp_path, monkeypatch, capsys):
    args = summary_args(tmp_path, monkeypatch, "pytest test_x")
    path = historical(tmp_path, 0, "pytest test_x", "a/tests/test_x.py", 0)
    assert checksummary.main(args) == 1 and "no conclusive result" in capsys.readouterr().out
    monkeypatch.setattr(checksummary, "brief_required", lambda _: [("pytest test_x", "a/tests/test_x.py")])
    assert checksummary.main(args) == 0
    path.write_text(path.read_text().replace("input: a/", "input: "))
    assert checksummary.main(args) == 1


COMMANDS = [("pytest tests/test_x.py -q", None), ("nice -n 10 env TMPDIR=/x python3 -u -m pytest tests/test_x.py", None),
            ("timeout 900 pytest tests/test_x.py tests/test_y.py", None), ("pytest tests/test_y.py", "does not run the whole"),
            ("pytest tests/test_x.py -k a", "does not run the whole"), ("pytest a/tests/test_x.py", "does not run the whole"),
            ("pytest test_x", "short name"), ("env -u A pytest tests/test_x.py", "cannot place"),
            ("MML_A=1 pytest tests/test_x.py", "does not run the whole"), ("PYTEST_ADDOPTS=--lf pytest tests/test_x.py", "PYTEST_ADDOPTS"),
            ("env PYTEST_PLUGINS=a pytest tests/test_x.py", "PYTEST_PLUGINS"), ("make other", None),
            ("bash -ec 'pytest tests/test_y.py; pytest tests/test_x.py'", None),
            ("bash -ec 'pytest tests/test_x.py --lf'", "does not run the whole"), ("MML_A=1 bash -c 'pytest tests/test_x.py'", "does not run the whole"),
            ("bash -ec 'PYTEST_ADDOPTS=--lf pytest tests/test_x.py'", "PYTEST_ADDOPTS"),
            (f"/opt/mml/entry.sh {TIP} pytest tests/test_x.py --lf", "does not run the whole"), (f"/opt/mml/entry.sh {TIP} {FULL}", None)]
FALLBACK = "\n".join([".venv/bin/python configure.py --version us", *mjs_run.FALLBACK_EXPECTED, 'exec "$@"'])     # as run.py submits it
# scripts of `bash -ec`: the accepted forms, each once
PLAIN = [FULL, "ninja\n" + FULL, f"ninja; {FULL}; make", f"ninja && {FULL}", f"set -e\n{FULL}\nmake\n", f"set -euo pipefail; {FULL}",
         f"set -o pipefail\n{FULL} 2>&1 | tail -3", f"set -o pipefail; {FULL} 2>&1 | tail -n 30; make 2>&1|tail -n5", f"nice {FULL} \\\n -q",
         f"set -o pipefail\nset -o pipefail; A=1 make\nTMPDIR=/x {FULL} -k 'a or b'; {FULL}", "python3 -m pytest 'tests/test_x.py' \"-q\";"]
# and the refused ones: script, the word or reason the GAP names
REFUSED = [(f"true || {FULL}; {FULL} --lf", "||"), (f"{FULL} || true", "||"), (f"{FULL} | cat", "|"), (f"{FULL} | tail -3", "|"),
           (f"{FULL} |& tail -3", "|&"), (f"{FULL} 2>&1 | tail -3", "pipefail"), (f"set -o pipefail; {FULL} 2>&1 | tail -3 | cat", ">&1"),
           (f"set -o pipefail; {FULL} 2>&1 | tail -3 a", ">&1"), (f"set -o pipefail; {FULL}; 2>&1 | tail -3", "no command before"),
           (f"if {FULL}; then make; fi", "`if`"), (f"for i in 1; do {FULL}; done", "`for`"), (f"while {FULL}; do make; done", "`while`"),
           (f"until {FULL}; do make; done", "`until`"), (f"case a in a) {FULL};; esac", ")"), (f"f() {{ {FULL}; }}", "()"),
           (f"function f {{ {FULL}; }}", "{"), (f"{{ {FULL}; }}", "{"), (f"! {FULL}", "!"), (f"! make; {FULL}", "`!`"), (f"{FULL}; }}", "`}`"),
           (f"({FULL})", "(pytest"), (f"{FULL} & make", "&"),
           (f"exit; {FULL}", "`exit`"), (f"exec {FULL}", "`exec`"), (f"exec true; {FULL}", "`exec`"), (f"set +e; {FULL}", "`set`"),
           (f"make; set +e; {FULL}", "`set`"), (f"make; set -e; {FULL}", "`set`"), (f"set -x; {FULL}", "`set`"), (f"cd a; {FULL}", "`cd`"),
           (f"eval {FULL}", "`eval`"), (f". a; {FULL}", "`.`"), (f"trap true EXIT; {FULL}", "`trap`"), (f"time {FULL}", "`time`"),
           (f"alias pytest=true; {FULL}", "`alias`"), (f"export PYTEST_ADDOPTS=--lf; {FULL}", "`export`"), (f"A=1; {FULL}", "`A=1`"),
           (f"{FULL} $MORE", "$MORE"), (f"{FULL} \"$MORE\"", "$MORE"), (f"{FULL} `cat a`", "`cat"), (f"{FULL} \"`cat a`\"", "`cat"),
           (f"{FULL} tests/test_*.py", "*.py"), (f"{FULL} tests/test_?.py", "?.py"), (f"{FULL} tests/test_[xy].py", "[xy]"),
           (f"{FULL} ~/a.py", "~/a.py"), (f"{FULL} # tests/test_y.py", "#"), (f"{FULL} tests/a\\\nb.py", "\\"), (f"{FULL} \\-q", "\\-q"),
           (f"{FULL} > a", ">"), (f"{FULL} < a", "<"), (f"cat <<A\n{FULL}\nA", "<<A"), (f"{FULL}; make > a", ">"), (f"{FULL};; make", ";;"),
           (f"{FULL} && make; make", "after the `&&` list"), (f"&& {FULL}", "&&"), (f"{FULL} &&", "&&"), (f"make && \n{FULL}", "&&"),
           ("echo ' pytest", "'"), (f"bash -c '{FULL}'", "cannot be read"), (f"make {FULL}", "cannot be read")]
q = checksummary.shlex.quote
COMMANDS += [(f"bash -ec {q(t)}", None) for t in PLAIN] + [(f"bash -ec {q(t)}", why) for t, why in REFUSED]
COMMANDS += [(f"bash -c {q(FULL)}", None), (f"bash -o pipefail -ec {q('make; ' + FULL + ' 2>&1 | tail -3')}", None),
             (f"bash -c {q('make; ' + FULL)}", "without `set -e`"), (f"bash -c {q('make && ' + FULL)}", "without `set -e`"),
             (f"bash -c {q(chr(39) + 'set -e' + chr(39) + '; ' + FULL + '; make')}", "without `set -e`"),
             (f"bash -ec {q(FULL)} a", "cannot be read"), (f"bash a.sh {FULL}", "cannot be read"), (f"xargs {FULL}", "cannot be read"),
             (f"./game/entry.sh {TIP} bash -ec {q(FALLBACK)} snapshot-fallback {FULL}", None),
             (f"./game/entry.sh {TIP} bash -ec {q('git fetch origin ' + TIP + chr(10) + FALLBACK)} snapshot-fallback bash -ec {q(PLAIN[6])}", None),
             (f"./game/entry.sh {TIP} bash -ec {q(FALLBACK)} snapshot-fallback bash -ec {q(REFUSED[0][0])}", "||"),
             (f"./game/entry.sh {TIP} bash -ec {q('exit' + chr(10) + FALLBACK)} snapshot-fallback {FULL}", "cannot be read"),
             (f"./game/entry.sh {TIP} bash -ec {q(FALLBACK)} other {FULL}", "cannot be read")]


@pytest.mark.parametrize("command,why", COMMANDS)
def test_the_command_must_run_what_the_check_says(tmp_path, monkeypatch, capsys, command, why):
    job = {"state": "done", "exit": 0, "id": "1", "cmd": command}
    args = summary_args(tmp_path, monkeypatch, "pytest test_x")
    assert checksummary.write_record(tmp_path, "m7-x-r1", FULL, job, "1 passed", TIP, "job") == (2 if why else 0)
    assert (why or "") in capsys.readouterr().err
    if not why:                 # and the record it wrote reads back as that evidence
        assert checksummary.main(args) == 0
    # a record from before this rule, whose header says more than its command ran
    path = historical(tmp_path, 1, "pytest test_x", FULL, 0)
    path.write_text(path.read_text().replace("# label", f"# command: {checksummary.script_line(command)}\n# label"))
    assert checksummary.main(args) == int(bool(why))
    out = capsys.readouterr().out
    assert ("GAP" in out and "1 failed" in out) == bool(why), out


def test_the_fallback_wrapper_is_the_one_run_py_writes():
    assert """'.venv/bin/python configure.py --version us', *FALLBACK_EXPECTED, 'exec "$@"']""" in (ROOT / "tools/mjs/run.py").read_text()


@pytest.fixture
def bash(tmp_path):
    """bash(FLAG, SCRIPT, FAIL) -> (exit status, the files its stub programs got): real bash; the program that gets the file FAIL fails."""
    stub = tmp_path / "bin"
    stub.mkdir()
    for name in ("pytest", "other"):
        (stub / name).write_text('#!/bin/sh\necho "$1" >> log\n[ "$1" != "$FAIL" ]\n')
        (stub / name).chmod(0o755)

    def run(flag, script, fail=""):
        (tmp_path / "log").write_text("")
        r = subprocess.run(["bash", flag, script], cwd=tmp_path, env={"PATH": f"{stub}:/usr/bin:/bin", "FAIL": fail}, capture_output=True, timeout=20)
        return r.returncode, (tmp_path / "log").read_text().split()
    return run


# (bash's flag, script with TAIL after one `set`): without TAIL the script is accepted, with it bash loses pytest's failure
PIPED_SET = [("-ec", f"set -o pipefail TAIL; {FULL} 2>&1 | tail -3"), ("-c", f"set -e TAIL; {FULL}; other a"),
             ("-c", f"set -euo pipefail TAIL\n{FULL}\nother a"), ("-c", f"set -e; set -o pipefail TAIL; {FULL} 2>&1 | tail -3"),
             ("-c", f"set -o pipefail TAIL; set -e; {FULL} 2>&1 | tail -3"), ("-c", f"set -o pipefail; set -e TAIL; {FULL}; other a"),
             ("-c", f"set -e TAIL; set -o pipefail; {FULL}; other a")]


@pytest.mark.parametrize("tail", ["2>&1 | tail -3", "2>&1|tail -n 1"])
@pytest.mark.parametrize("flag,script", PIPED_SET)
def test_a_piped_set_sets_nothing(tmp_path, monkeypatch, capsys, bash, flag, script, tail):
    plain, piped = script.replace(" TAIL", ""), script.replace("TAIL", tail)
    assert bash(flag, plain, "tests/test_x.py")[0] != 0 and bash(flag, piped, "tests/test_x.py")[0] == 0       # what bash does
    assert not any(r.gaps for r in pytestargs.runs_of(["bash", flag, plain]))
    command, why = f"bash {flag} {q(piped)}", "a `set` in a pipeline sets nothing"
    assert why in pytestargs.runs_of(["bash", flag, piped])[0].why()
    name = checksummary.check_name(command)                                         # naming, coverage: it is no pytest check
    assert name != checksummary.check_name(FULL) and not checksummary.covers(FULL, command) and not checksummary.covers(FULL, name)
    args = summary_args(tmp_path, monkeypatch, "pytest test_x")                     # record
    job = {"state": "done", "exit": 0, "id": "1", "cmd": command}
    assert checksummary.write_record(tmp_path, "m7-x-r1", FULL, job, "1 passed", TIP, "job") == 2
    assert why in capsys.readouterr().err
    path = historical(tmp_path, 1, "pytest test_x", FULL, 0)                        # summary, of an older writer's record
    assert checksummary.main(args) == 0
    path.write_text(path.read_text().replace("# label", f"# command: {checksummary.script_line(command)}\n# label"))
    capsys.readouterr()
    assert checksummary.main(args) == 1
    out = capsys.readouterr().out
    assert "GAP" in out and why in out
    monkeypatch.setattr(checksummary.subprocess, "run", lambda *a, **kw: pytest.fail("child started"))           # run
    assert checksummary.main(["run", "--tree", str(tmp_path), "--task", "m7-x-r1", "--check", FULL, "--", "bash", flag, piped]) == 2
    assert why in capsys.readouterr().err


def test_bash_agrees_that_an_accepted_script_ran_all_it_claims(bash):
    """Random scripts run by the real bash with stub programs: what the reader accepts ran every file it claims when it exits 0, and
    exits non-zero when any one of its commands fails."""
    rng, accepted, refused, piped_sets = random.Random(20261222), 0, 0, 0
    forms = ["pytest {}", "other {}", "TMPDIR=/x pytest {}", "pytest {}", "other {}"] * 4 + [
        "! pytest {}", "(pytest {})", "if pytest {}; then true; fi", "exit", "echo ';' pytest {}", "# pytest {}", "pytest {} | cat", "cd ."]
    tail = lambda odds: rng.choice([" 2>&1 | tail -3", " 2>&1 | tail -n 1"]) if rng.random() < odds else ""      # after ANY command
    for _ in range(2000):
        ids = [f"tests/test_{i}.py" for i in range(rng.randint(1, 4))]
        script = ""
        for _ in range(rng.choice([0, 1, 1, 2])):
            piped = tail(.3)
            piped_sets += bool(piped)
            script += rng.choice(["set -e", "set -o pipefail", "set -o pipefail", "set -euo pipefail", "set +e"]) + piped + rng.choice(["; ", "\n"])
        for i, one in enumerate(ids):
            script += (rng.choice(["; ", "\n", " && ", "; ", "\n", " && ", " || ", " & "]) if i else "") + rng.choice(forms).format(one) + tail(.3)
        flag = rng.choice(["-c", "-ec", "-ec"])
        runs = pytestargs.runs_of(["bash", flag, script])
        if not runs or any(r.gaps for r in runs):
            refused += 1
            continue
        accepted += 1
        rc, log = bash(flag, script)
        assert rc == 0 and log == ids and {f for r in runs for f in r.files} <= set(log), script
        for one in ids:
            assert bash(flag, script, one)[0] != 0, (script, one)
    assert accepted > 60 and refused > 60 and piped_sets > 200, (accepted, refused, piped_sets)


TWICE = [("-k alpha", "-k beta"), ("-kalpha", "-k=beta"), ("-m alpha", "-m beta"), ("--lfnf all", "--lfnf=none"), ("--lf", "--last-failed"),
         ("--sw", "--stepwise"), ("-n 2", "--numprocesses=4"), ("--tb short", "--tb=long"), ("--maxfail=1", "--maxfail 2"),
         ("--junitxml=a.xml", "--junit-xml=b.xml"), ("--junitxml a.xml", "--junitxml=b.xml"), ("-x", "--maxfail=2"), ("--exitfirst", "--maxfail 2"),
         ("-s", "--capture=fd"), ("-l", "--no-showlocals"), ("-q", "--verbosity=2"), ("--verbose", "--verbosity 0"),
         ("MML_A=1", "MML_A=2"), ("TMPDIR=/a", "TMPDIR=/b")]


@pytest.mark.parametrize("one,two", [*TWICE, *((b, a) for a, b in TWICE)])
def test_an_option_or_setting_written_twice_is_a_gap(tmp_path, monkeypatch, capsys, one, two):
    build = lambda a, b: f"{a} {b} {FULL}" if a[0] != "-" else f"{FULL} {a} -q {b}"
    text, other = build(one, two), build(two, one)
    name = checksummary.check_name(text)                                             # naming: the order stays in the name
    assert "is written twice" in pytestargs.scope_of(text).why() and pytestargs.scope_of(name).gaps and checksummary.check_name(name) == name
    single = build(one, "").strip()
    for a, b in ((text, text), (text, other), (other, text), (single, text), (FULL, text), (text, FULL)):       # coverage
        assert not checksummary.covers(a, b)
    assert name != checksummary.check_name(other)
    args = summary_args(tmp_path, monkeypatch, checksummary.check_name(single))
    for i, status in ((0, 1), (1, 0)):                                               # summary: red, then green, from an older writer
        historical(tmp_path, i, checksummary.check_name(text if status else other), text if status else other, status)
    path = historical(tmp_path, 2, checksummary.check_name(single), single, 0)
    path.write_text(path.read_text().replace("# label", f"# command: {text}\n# label"))
    assert checksummary.main(args) == 1
    out = capsys.readouterr().out
    assert "GAP" in out and "is written twice" in out
    before = sorted(p.name for p in (tmp_path / ".team").iterdir())
    job = {"state": "done", "exit": 0, "id": "1"}                                    # record
    for check, cmd in ((text, text), (single, text), (FULL, f"bash -c {q(text)}")):
        assert checksummary.write_record(tmp_path, "m7-x-r1", check, {**job, "cmd": cmd}, "1 passed", TIP, "job") == 2
        assert "is written twice" in capsys.readouterr().err
    monkeypatch.setattr(checksummary.subprocess, "run", lambda *a, **kw: pytest.fail("child started"))           # run
    for argv in (["--", *checksummary.shlex.split(text)], ["--check", single, "--", *checksummary.shlex.split(text)]):
        assert checksummary.main(["run", "--tree", str(tmp_path), "--task", "m7-x-r1", *argv]) == 2
        assert "is written twice" in capsys.readouterr().err
    assert sorted(p.name for p in (tmp_path / ".team").iterdir()) == before


@pytest.mark.parametrize("one,two", [("--deselect a", "--deselect b"), ("--ignore a", "--ignore=b"), ("--ignore-glob a", "--ignore-glob b"),
                                     ("-p no:xdist", "-p no:randomly"), ("-q", "-q"), ("-x", "-x"),
                                     ("-q", "--verbose"), ("-x", "--exitfirst"), ("-l", "--showlocals"), ("--ff", "--failed-first"), ("-s", "-s")])
def test_an_option_pytest_collects_may_be_repeated(one, two):
    a, b = f"{FULL} {one} {two}", f"{FULL} {two} {one}"
    assert not pytestargs.scope_of(a).gaps and checksummary.check_name(a) == checksummary.check_name(b) and checksummary.covers(a, b)


def pytest_parser():
    """The parser of the installed pytest with its installed plugins (xdist), whatever the running pytest was started with."""
    config = _pytest.config.get_config()
    config.pluginmanager.load_setuptools_entrypoints("pytest11")
    return config._parser.optparser


# argparse's and pytest's own classes of an option -> how it is stored; a class that is not here fails the comparison
STORES = {argparse._StoreAction: "once", argparse._AppendAction: "repeat", argparse._CountAction: "count", _pytest.terminal.MoreQuietAction: "count",
          **{c: "constant" for c in (argparse._StoreConstAction, argparse._StoreTrueAction, argparse._StoreFalseAction)}}


def table_faults(table, actions):
    """Where TABLE (pytestargs.OPTIONS) and the parser's ACTIONS disagree."""
    of, out = {spelling: a for a in actions for spelling in a.option_strings}, []
    for option, (_kind, rule, _identity, how) in table.items():
        a = of.get(option)
        store = a and STORES.get(type(a))
        if not a:
            out.append(f"{option}: pytest does not know it")
        elif not store or a.nargs not in (None, 0):
            out.append(f"{option}: a kind this test does not know: {type(a).__name__}, nargs {a.nargs}")
        elif how != (f"={a.const}" if store == "constant" else store) or (rule is None) != (a.nargs == 0 or store == "count"):
            out.append(f"{option}: the table says {how}, pytest {store} {a.const}")
    known = [o for o in table if o in of]
    return out + [f"{a} {b}: one option in {'pytest' if of[a].dest == of[b].dest else 'the table'} only" for i, a in enumerate(known)
                  for b in known[i + 1:] if (of[a].dest == of[b].dest) != (table[a][2] == table[b][2])]


def test_the_option_table_is_pytests_own():
    assert table_faults(pytestargs.OPTIONS, pytest_parser()._actions) == []


@pytest.mark.parametrize("option,change,says", [
    ("--junit-xml", {2: "--junit-xml"}, "--junitxml --junit-xml: one option in pytest only"), ("-x", {2: "-x"}, "-x --maxfail: one option in pytest only"),
    ("--tb", {2: "--color"}, "--tb --color: one option in the table only"), ("-k", {3: "repeat"}, "-k: the table says repeat, pytest once"),
    ("--ignore", {3: "once"}, "--ignore: the table says once, pytest repeat"), ("-v", {3: "=True"}, "-v: the table says =True, pytest count"),
    ("--no-showlocals", {3: "=True"}, "--no-showlocals: the table says =True"), ("--tb", {1: None}, "--tb: the table says once"),
    ("--frobnicate", {}, "--frobnicate: pytest does not know it"), ("--debug", {}, "--debug: a kind this test does not know"),
    ("--help", {}, "--help: a kind this test does not know"), ("--strict", {}, "--strict: a kind this test does not know")])
def test_a_wrong_option_table_is_found(option, change, says):
    row = list(pytestargs.OPTIONS.get(option, ("same", None, option, "=True")))
    for i, value in change.items():
        row[i] = value
    assert any(f.startswith(says) for f in table_faults({**pytestargs.OPTIONS, option: tuple(row)}, pytest_parser()._actions))


# two ways to write every option of the table, by hand
TWO = {**{o: (o, o) for o in """-q --quiet -v --verbose -s -l --showlocals --no-showlocals --no-header --no-summary --full-trace --cache-clear
          --disable-warnings --disable-pytest-warnings --ff --failed-first --nf --new-first -x --exitfirst --lf --last-failed --sw --stepwise --sw-skip
          --stepwise-skip""".split()},
       **{o: (f"{o}=1", f"{o}=2") for o in """--verbosity --basetemp --junitxml --junit-xml --durations --durations-min -n --numprocesses
          --maxprocesses --maxfail -k -m --deselect --ignore --ignore-glob""".split()},
       "--tb": ("--tb=short", "--tb=long"), "--color": ("--color=yes", "--color=no"), "--capture": ("--capture=fd", "--capture=sys"),
       "--show-capture": ("--show-capture=no", "--show-capture=all"), "-r": ("-ra", "-rs"), "--dist": ("--dist=load", "--dist=loadfile"),
       "-p": ("-pno:xdist", "-pno:randomly"), "--lfnf": ("--lfnf=all", "--lfnf=none"),
       "--last-failed-no-failures": ("--last-failed-no-failures=all", "--last-failed-no-failures=none")}


def test_two_options_whose_order_matters_to_pytest_are_a_gap():
    """Every pair of options, parsed by pytest itself in both orders: when the results differ, the pair is a gap."""
    parser, differ = pytest_parser(), 0
    parsed = lambda *words: {k: sorted(v) if isinstance(v, list) else v for k, v in vars(parser.parse_args(words)).items()}
    assert TWO.keys() == pytestargs.OPTIONS.keys()
    for a, b in ((TWO[x][0], TWO[y][1]) for x in TWO for y in TWO):
        if parsed(a, b) != parsed(b, a):
            differ += 1
            assert "is written twice" in pytestargs.scope_of(f"{FULL} {a} {b}").why(), (a, b)
    assert differ > 40, differ


@pytest.mark.parametrize("name", ["PYTEST_ADDOPTS", "PYTEST_PLUGINS"])
def test_options_of_the_environment_start_nothing(tmp_path, monkeypatch, capsys, name):
    monkeypatch.setattr(checksummary.subprocess, "run", lambda *a, **kw: pytest.fail("child started"))
    monkeypatch.setenv(name, "-q")
    for argv in (["--", *FULL.split()], ["--check", FULL, "--", "true"], ["--check", "other", "--", *FULL.split()]):
        assert checksummary.main(["run", "--tree", str(tmp_path), "--task", "m7-x-r1", *argv]) == 2
        assert name in capsys.readouterr().err


@pytest.mark.parametrize("check,typed", [("pytest test_x", FULL + " --lf"), ("pytest test_x", FULL + " --frob"), ("pytest test_x --frob", ""),
                                         ("pytest test_x", "tests/test_y.py"), ("pytest test_x", "pytest 'tests/test_x.py")])
def test_an_old_header_that_dropped_a_word_is_a_gap(tmp_path, monkeypatch, capsys, check, typed):
    args = summary_args(tmp_path, monkeypatch, "pytest test_x")
    historical(tmp_path, 0, "pytest test_x", FULL, 0)
    assert checksummary.main(args) == 0
    capsys.readouterr()
    historical(tmp_path, 1, check, typed, 0)
    assert checksummary.main(args) == 1 and "checksummary: GAP: `.team/" in capsys.readouterr().out


def test_an_environment_setting_is_part_of_the_check():
    one = "MML_A=1 pytest tests/test_x.py"
    assert checksummary.check_name(one) == "pytest test_x env:MML_A=1" == checksummary.check_name(checksummary.check_name(one))
    assert not checksummary.covers(FULL, one) and not checksummary.covers(one, FULL) and checksummary.covers(one, "env " + one)
    assert checksummary.covers(FULL, "TMPDIR=/x " + FULL)


@pytest.mark.parametrize("status,rc,why", [("", 0, None), (" M a.txt", 0, "1 uncommitted file(s)"), (None, 1, "`git status` failed")])
def test_a_failed_git_status_is_no_clean_tree(tmp_path, monkeypatch, capsys, status, rc, why):
    args = summary_args(tmp_path, monkeypatch, "formlint")
    monkeypatch.setattr(checksummary, "git", lambda _, *a: TIP if a[-1] == "HEAD" else status if a[0] == "status" else None)
    monkeypatch.setattr(checksummary.subprocess, "run", lambda cmd, **_kw: subprocess.CompletedProcess(cmd, 0, b"ok\n"))
    assert checksummary.main(["run", "--tree", str(tmp_path), "--task", "m7-x-r1", "--check", "formlint", "--", "true"]) == rc
    assert checksummary.main(args) == rc
    out = capsys.readouterr().out
    assert f"; {rc} failed" in out and (why or "0 failed") in out and ("FAILED CLOSED" in out) == bool(rc)


@pytest.mark.parametrize("fails", [False, True])
def test_a_failed_worktree_list_is_no_list_of_lanes(tmp_path, monkeypatch, fails):
    def child(cmd, **_kw):
        out = "branch refs/heads/lane9\n" if "worktree" in cmd else TIP
        return subprocess.CompletedProcess(cmd, int(fails and "worktree" in cmd), out)
    monkeypatch.setattr(checksummary.subprocess, "run", child)
    refs = checksummary.lane_refs_now(tmp_path)
    assert refs == "unknown" if fails else f"lane9 {TIP[:10]}" in refs
    assert bool(checksummary.lane_refs_of("lane refs: " + refs)) != fails


@pytest.mark.parametrize("fails", [False, True])
def test_a_job_whose_log_cannot_be_read_is_not_recorded(tmp_path, monkeypatch, capsys, fails):
    job = {"id": "261222-120000-aaaaaa", "state": "done", "exit": 0, "cmd": "formlint"}
    monkeypatch.setattr(checksummary, "mjs_job", lambda _: job)
    monkeypatch.setattr(checksummary, "git", lambda _, *a: TIP if a[0] == "rev-parse" else None)
    monkeypatch.setattr(checksummary, "is_ancestor", lambda *_: True)
    log = f"mjs-entry: rev={TIP}\nformlint: 0 functions in the range: clean\n"
    monkeypatch.setattr(checksummary.subprocess, "run", lambda cmd, **_kw: subprocess.CompletedProcess(cmd, int(fails), log))
    args = ["record", "--tree", str(tmp_path), "--task", "m7-x-r1", "--check", "formlint", "--mjs-job", job["id"]]
    assert checksummary.main(args) == (2 if fails else 0)
    assert ("cannot be read" in capsys.readouterr().err) == fails == (not (tmp_path / ".team").exists())

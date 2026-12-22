"""tools/filenames.py: generated names stay within 200 bytes, an input MJS could not copy is refused at submit (m7-toolfix20a)."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools" / "mjs"), str(ROOT / "tools" / "pc" / "win")]
import checksummary  # noqa: E402
import commitgate  # noqa: E402
import filenames  # noqa: E402
import mjs_win  # noqa: E402
import reportlint_job  # noqa: E402
import run as mjs_run  # noqa: E402

LONG = "n" * 246        # MJS's temporary `.NAME.mjs-copy` would be 256 bytes
TESTS = "pytest " + " ".join(f"tests/test_module_number_{i}.py" for i in range(20))


def test_a_short_name_is_unchanged_up_to_the_cap():
    assert filenames.cap("a" * 196, ".txt") == "a" * 196 + ".txt"
    assert filenames.cap("a" * 197, ".txt") != "a" * 197 + ".txt"


def test_a_capped_name_is_stable_distinct_and_keeps_its_ends():
    one, two = filenames.cap("task-" + "x" * 300 + "1", "-tip.txt"), filenames.cap("task-" + "x" * 300 + "2", "-tip.txt")
    assert filenames.size(one) == 200
    assert one == filenames.cap("task-" + "x" * 300 + "1", "-tip.txt") and one != two
    assert one.startswith("task-x") and one.endswith("-tip.txt")


def test_the_cap_counts_bytes_and_cuts_no_character():
    name = filenames.cap("é" * 150, ".txt")
    assert filenames.size(name) <= 200 and name.encode().decode() == name and name.startswith("é")


def test_a_tail_that_leaves_no_room_is_an_error():
    with pytest.raises(ValueError, match="no room"):
        filenames.cap("a", "t" * 200)


def test_evidence_records_are_capped_and_found_again(tmp_path):
    (tmp_path / ".team").mkdir()
    path = checksummary.record_path(tmp_path, "m7-x-r1", TESTS)
    assert path.name == checksummary.output_name("m7-x-r1", checksummary.check_name(TESTS)) and filenames.size(path.name) <= 200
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
    assert filenames.size(path.name) <= 200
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
    path = tmp_path / ".team" / filenames.cap(f"{task}-{check.replace(' ', '-')}", f"-{label}.txt" if label else ".txt")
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
    assert filenames.size(commitgate.default_snapshot(tmp_path, "m7-" + "x" * 250).name) <= 200


# --- refusal at submit ------------------------------------------------------------------------------------------------------

def test_the_limit_leaves_room_for_the_temporary_name():
    filenames.check("/x/" + "n" * 245)
    with pytest.raises(filenames.NameTooLong, match="input name of 246 bytes, over the 245 MJS can copy"):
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

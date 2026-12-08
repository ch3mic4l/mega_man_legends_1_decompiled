"""tools/orch/answer.py: a user answer is saved at once (task m7-sluser1, session-log review 2026-12-07 item 8)."""
import json
import subprocess
import sys
from datetime import datetime
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools/orch/answer.py"
sys.path.insert(0, str(TOOL.parent))
import answer  # noqa: E402

QUESTIONS = """## OPEN 2026-12-06 (2.0, not urgent)
- something

## LIVE LIST (kept current). Every question carries a recommendation.
- **FOO-Q1 OPEN 10:00 12-08**: (a) or (b)? Rec: (a).

## ANSWERED earlier
- old
"""


def run(root, *args):
    return subprocess.run([sys.executable, str(TOOL), "--root", str(root), *args], capture_output=True, text=True, timeout=60)


def setup(tmp_path, text=QUESTIONS):
    orch = tmp_path / ".team/orch"
    orch.mkdir(parents=True)
    (orch / "questions-next.md").write_text(text)
    return orch


def test_saves_live_list_decision_log_and_stamp(tmp_path):
    orch = setup(tmp_path)
    r = run(tmp_path, "FOO-Q1", 'go with your "recommendation"', "--at", "2026-12-08 10:05", "--note", "= (a)")
    assert r.returncode == 0, r.stderr
    lines = (orch / "questions-next.md").read_text().splitlines()
    i = lines.index("## LIVE LIST (kept current). Every question carries a recommendation.")
    assert lines[i + 1] == ('- **FOO-Q1 ANSWERED 10:05 2026-12-08 (user): "go with your \\"recommendation\\""** '
                            "(saved by tools/orch/answer.py) = (a)")
    assert lines[i + 2].startswith("- **FOO-Q1 OPEN")              # the open question's line stays
    assert "## ANSWERED earlier" in lines and "- something" in lines
    log = (orch / "decisions/2026-12-08.md").read_text()
    assert log.startswith("# User answers 2026-12-08")
    assert log.endswith('- 10:05 FOO-Q1: "go with your \\"recommendation\\"" = (a)\n')
    stamp = json.loads((orch / "last-answer.json").read_text())
    assert stamp["qid"] == "FOO-Q1" and stamp["at"] == "2026-12-08 10:05"
    assert stamp["time"] == datetime(2026, 12, 8, 10, 5).timestamp()


# m7-sluser1fix1 (review of m7-sluser1 r1, P2 #1): the user's words are kept verbatim, never rewritten.
VERBATIM = [
    'run   echo "$HOME"  then\n  "stop"',                          # double quotes, repeated spaces, a newline
    'a\\b "c"\t\n\nlast line  ',                                  # a backslash, a tab, blank lines, trailing spaces
    "  leading spaces, unicode \u00e9 \u2014 and 'single' quotes",
]


@pytest.mark.parametrize("words", VERBATIM)
def test_words_are_recovered_exactly_from_every_record(tmp_path, words):
    orch = setup(tmp_path)
    r = run(tmp_path, "FOO-Q1", words, "--at", "2026-12-08 10:05", "--note", "= (a)")
    assert r.returncode == 0, r.stderr
    live = [x for x in (orch / "questions-next.md").read_text().splitlines() if x.startswith("- **FOO-Q1 ANSWERED")]
    assert len(live) == 1 and answer.words_in(live[0]) == words
    assert live[0].endswith("** (saved by tools/orch/answer.py) = (a)")
    log = (orch / "decisions/2026-12-08.md").read_text().splitlines()
    assert log[-1].startswith("- 10:05 FOO-Q1: ") and log[-1].endswith(" = (a)")    # still one line per answer
    assert answer.words_in(log[-1]) == words
    assert json.loads(log[-1][len("- 10:05 FOO-Q1: "):-len(" = (a)")]) == words
    assert json.loads((orch / "last-answer.json").read_text())["words"] == words


def test_words_in_reads_only_saved_lines():
    assert answer.words_in('- 10:05 X-Q1: "a \\"b\\"  c" = (a)') == 'a "b"  c'
    assert answer.words_in("- **X-Q1 OPEN 10:00 12-08**: (a)?") is None
    assert answer.words_in('- 10:05 X-Q1: "unterminated') is None


def test_second_answer_appends_and_goes_on_top(tmp_path):
    orch = setup(tmp_path)
    assert run(tmp_path, "A-Q1", "yes", "--at", "2026-12-08 10:05").returncode == 0
    assert run(tmp_path, "B-Q2", "no", "--at", "2026-12-08 10:07").returncode == 0
    text = (orch / "questions-next.md").read_text()
    assert text.index("B-Q2 ANSWERED") < text.index("A-Q1 ANSWERED") < text.index("FOO-Q1 OPEN")
    log = (orch / "decisions/2026-12-08.md").read_text().splitlines()
    assert log[-2:] == ['- 10:05 A-Q1: "yes"', '- 10:07 B-Q2: "no"']
    assert json.loads((orch / "last-answer.json").read_text())["qid"] == "B-Q2"


def test_no_live_list_refuses_and_writes_nothing(tmp_path):
    orch = setup(tmp_path, "## OPEN\n- x\n")
    r = run(tmp_path, "FOO-Q1", "yes")
    assert r.returncode == 2 and "LIVE LIST" in r.stderr
    assert (orch / "questions-next.md").read_text() == "## OPEN\n- x\n"
    assert not (orch / "decisions").exists() and not (orch / "last-answer.json").exists()


def test_bad_qid_or_empty_words_refused(tmp_path):
    setup(tmp_path)
    assert run(tmp_path, "bad id", "yes").returncode == 2
    assert run(tmp_path, "FOO-Q1", "   ").returncode == 2


def test_heading_at_end_of_file(tmp_path):
    orch = setup(tmp_path, "## LIVE LIST")
    assert run(tmp_path, "X-Q1", "ok", "--at", "2026-12-08 09:00").returncode == 0
    assert (orch / "questions-next.md").read_text() == (
        '## LIVE LIST\n- **X-Q1 ANSWERED 09:00 2026-12-08 (user): "ok"** (saved by tools/orch/answer.py)\n')

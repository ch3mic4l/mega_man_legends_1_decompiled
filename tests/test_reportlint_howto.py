"""tools/reportlint.py prints one "how to clear" line per finding code (m7-slpre1, sesslog 2026-12-07 item 3)."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))

import reportlint as rp  # noqa: E402

TOP = ["U1", "S1", "T1", "C1", "O4", "E1", "H1", "X1"]


def test_top_codes_have_a_line_in_order():
    assert list(rp.HOW_TO_CLEAR)[:len(TOP)] == TOP
    assert all(len(rp.HOW_TO_CLEAR[c].split()) >= 8 for c in TOP)


def test_findings_print_one_line_per_code_after_the_findings(capsys):
    found = [("T1", 3, "no Tested line"), ("U1", 5, "a PASS"), ("U1", 9, "another PASS"), ("Z9", 1, "a code without a line")]
    assert rp.print_findings("r.md", found) == 1
    out = capsys.readouterr().out.splitlines()
    how = [line for line in out if line.startswith("reportlint: how to clear")]
    assert [line.split("[")[1].split("]")[0] for line in how] == ["U1", "T1"]
    assert out.index(how[0]) > max(i for i, line in enumerate(out) if line.startswith("reportlint: [")), "after the findings"
    assert out[-1] == "reportlint: 4 findings"


def test_pre_review_prints_lines_only_for_codes_left(capsys):
    report = "# r\n- reportlint ack [S1] `the last line is not`: a draft run before the final STATUS line is written\n"
    found = [("S1", 2, "the last line is not exactly `STATUS: DONE`"), ("H1", 4, "commit abc has no make check")]
    rp.print_pre_review("r.md", found, report)
    out = capsys.readouterr().out
    assert "how to clear [H1]" in out
    assert "how to clear [S1]" not in out


def test_clean_run_prints_none(capsys):
    assert rp.print_findings("r.md", []) == 0
    assert "how to clear" not in capsys.readouterr().out


def test_the_last_step_is_one_foreground_command_in_c12_and_the_dispatch_text():
    """[C12] and the tracked dispatch text name the same last step: the pre-review lint and `servbot done` in one command."""
    import yaml
    step = "tools/mjs/reportlint_job.py REPORT --brief BRIEF --pre-review --wait && servbot done ID --report REPORT"
    rules = (ROOT / "docs/lane-rules.md").read_text()
    c12 = rules[rules.index("- [C12]"):rules.index("- Route and release-entry ranges")]
    assert step in c12
    extra = yaml.safe_load((ROOT / "config/servbot.yaml").read_text())["prompt_extra"]
    assert step in extra and "never end your turn between writing `STATUS:` and `servbot done`" in extra
    end = (ROOT / "config/servbot-templates/_coder-end.md").read_text()
    assert "--pre-review --wait && servbot done {{id}} --report {{report}}" in end

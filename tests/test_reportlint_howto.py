"""tools/reportlint.py prints one "how to clear" line per finding code (m7-slpre1, sesslog 2026-12-07 item 3)."""
import ast
import re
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
    found = [("T1", 3, "no Tested line"), ("U1", 5, "a PASS"), ("U1", 9, "another PASS")]
    assert rp.print_findings("r.md", found) == 1
    out = capsys.readouterr().out.splitlines()
    how = [line for line in out if line.startswith("reportlint: how to clear")]
    assert [line.split("[")[1].split("]")[0] for line in how] == ["U1", "T1"]
    assert out.index(how[0]) > max(i for i, line in enumerate(out) if line.startswith("reportlint: [")), "after the findings"
    assert out[-1] == "reportlint: 3 findings"


# m7-slpre1fix1 (review of m7-slpre1 r1, finding 1): a line for EVERY code reportlint can emit, derived from the source.
CODE_RE = re.compile(r"^[A-Z][0-9]{1,2}$")
# Modules whose finding tuples reportlint passes on into its own findings (each one's whole source is scanned).
FORWARDED = {"retrypool", "recipelint", "reportaudit", "reporttime"}
# Imported modules that build finding tuples of their own which never reach reportlint's findings, with the only names
# reportlint takes from them: a new use of such a module fails test_imported_code_modules_are_classified until judged.
NOT_FORWARDED = {
    "namepreflight": {"main", "covers", "deferral_lines", "row_patterns"},  # main()'s printed output is parsed ([M1]/[E1])
    "routelint": {"report_range"},  # only the review-range parser
}


def _tree(name):
    return ast.parse((ROOT / "tools" / f"{name}.py").read_text())


def _tuple_codes(tree):
    """The codes a module's finding tuples are emitted with: every tuple whose first element is a code literal."""
    return {n.elts[0].value for n in ast.walk(tree)
            if isinstance(n, ast.Tuple) and n.elts and isinstance(n.elts[0], ast.Constant)
            and isinstance(n.elts[0].value, str) and CODE_RE.match(n.elts[0].value)}


def _local_imports(tree):
    names = set()
    for n in ast.walk(tree):
        if isinstance(n, ast.Import):
            names |= {a.name.split(".")[0] for a in n.names}
        elif isinstance(n, ast.ImportFrom) and n.module and not n.level:
            names.add(n.module.split(".")[0])
    return {m for m in names if (ROOT / "tools" / f"{m}.py").is_file()}


def emitted_codes():
    codes = _tuple_codes(_tree("reportlint"))
    for name in FORWARDED:
        codes |= _tuple_codes(_tree(name))
    return codes


def test_imported_code_modules_are_classified():
    """Fail closed: every tools/ module reportlint imports that builds code tuples is either forwarded (scanned above) or
    listed as not forwarded with the exact names reportlint takes from it."""
    tree = _tree("reportlint")
    for name in sorted(_local_imports(tree)):
        if not _tuple_codes(_tree(name)) or name in FORWARDED:
            continue
        assert name in NOT_FORWARDED, f"tools/{name}.py builds finding tuples: add it to FORWARDED or NOT_FORWARDED"
        used = {n.attr for n in ast.walk(tree)
                if isinstance(n, ast.Attribute) and isinstance(n.value, ast.Name) and n.value.id == name}
        used |= {a.name for n in ast.walk(tree) if isinstance(n, ast.ImportFrom) and n.module == name for a in n.names}
        assert used <= NOT_FORWARDED[name], f"reportlint now uses {sorted(used - NOT_FORWARDED[name])} of tools/{name}.py"


def test_every_emitted_code_has_a_how_to_clear_line():
    codes = emitted_codes()
    assert {"K4", "O12", "H8", "P1", "W2", "L1"} <= codes, "the derivation finds the known codes"
    missing = sorted(codes - set(rp.HOW_TO_CLEAR))
    assert not missing, f"codes with no HOW_TO_CLEAR line: {missing}"
    assert all(len(rp.HOW_TO_CLEAR[c].split()) >= 8 for c in codes), "each line says what to change"


def test_the_rest_follow_the_first_eight():
    rest = list(rp.HOW_TO_CLEAR)[len(TOP):]
    assert rest and not set(rest) & set(TOP)


K4_MSG = "the line says `make hygiene ... exit 2`, but the retained run(s) of make hygiene recorded exit 0"


def test_k4_gets_one_line_in_normal_output(capsys):
    found = [("K4", 68, K4_MSG), ("K4", 70, K4_MSG + " too"), ("S1", 90, "the last line is not exactly `STATUS: DONE`")]
    assert rp.print_findings("r.md", found) == 1
    out = capsys.readouterr().out.splitlines()
    how = [line for line in out if line.startswith("reportlint: how to clear")]
    assert how == [f"reportlint: how to clear [S1]: {rp.HOW_TO_CLEAR['S1']}",
                   f"reportlint: how to clear [K4]: {rp.HOW_TO_CLEAR['K4']}"]


def test_k4_gets_one_line_in_pre_review_output(capsys):
    found = [("K4", 68, K4_MSG), ("K4", 70, K4_MSG + " too")]
    assert rp.print_pre_review("r.md", found, "# r\n") == 1
    out = capsys.readouterr().out.splitlines()
    assert [line for line in out if line.startswith("reportlint: how to clear")] == [
        f"reportlint: how to clear [K4]: {rp.HOW_TO_CLEAR['K4']}"]
    assert out[-1].startswith("reportlint: pre-review: 2 not accounted for")


def test_a_code_without_a_line_still_gets_one(capsys):
    rp.print_findings("r.md", [("Z9", 1, "a code no table names")])
    assert "reportlint: how to clear [Z9]: no guidance line yet" in capsys.readouterr().out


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
    # m7-slmjs1 (SESSLOG-Q1): the report lint runs in the pane, no MJS job and no --wait
    step = "tools/reportlint.py REPORT --brief BRIEF --pre-review && servbot done ID --report REPORT"
    rules = (ROOT / "docs/lane-rules.md").read_text()
    c12 = rules[rules.index("- [C12]"):rules.index("- Route and release-entry ranges")]
    assert step in c12
    extra = yaml.safe_load((ROOT / "config/servbot.yaml").read_text())["prompt_extra"]
    assert step in extra and "never end your turn between writing `STATUS:` and `servbot done`" in extra
    end = (ROOT / "config/servbot-templates/_coder-end.md").read_text()
    assert "tools/reportlint.py {{report}} --brief BRIEF --pre-review && servbot done {{id}} --report {{report}}" in end
    assert "reportlint_job.py" not in c12 and "reportlint_job.py" not in extra and "reportlint_job.py" not in end


def test_g1_names_the_configured_integration_branch():
    """m7-switch20a: the hint is built from tools/branches.py's setting at import."""
    import os
    import subprocess
    root = Path(__file__).resolve().parents[1]
    code = "import sys; sys.path.insert(0, 'tools'); import reportlint; print(reportlint.HOW_TO_CLEAR['G1'])"
    out = subprocess.run([sys.executable, "-c", code], cwd=root, env={**os.environ, "MML_INTEGRATION_BRANCH": "some-int"},
                         capture_output=True, text=True, check=True).stdout
    assert "`git merge --no-edit some-int`" in out and "mml1-" not in out
